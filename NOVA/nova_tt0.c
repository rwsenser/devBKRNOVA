/************************************************************************/
/*                                                                      */
/*                           N O V A _ T T 0 . C                         */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2024, Wild Hare Computer Systems, Inc.,           */
/*                          Bruce K. Ray                                */
/*                                                                      */
/* Copyright (c) 2000-2015, Robert M. Supnik                            */
/*                                                                      */
/*                                                                      */
/* Permission is hereby granted, free of charge, to any person          */
/* obtaining a copy of this software and associated documentation files */
/* (the "Software"), to deal in the Software without restriction,       */
/* including without limitation the rights to use, copy, modify, merge, */
/* publish, distribute, sublicense, and/or sell copies of the Software, */
/* and to permit persons to whom the Software is furnished to do so,    */
/* subject to the following conditions:                                 */
/*                                                                      */
/* The above copyright notice and this permission notice shall be       */
/* included in all copies or substantial portions of the Software.      */
/*                                                                      */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,      */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF   */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND                */
/* NONINFRINGEMENT.  IN NO EVENT SHALL ROBERT M SUPNIK BE LIABLE FOR    */
/* ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF       */
/* CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION   */
/* WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.      */
/*                                                                      */
/* Except as contained in this notice, the name of the authors shall    */
/* not be used in advertising or otherwise to promote the sale, use or  */
/* other dealings in this Software without prior written authorization  */
/* from	the authors.                                                    */
/*                                                                      */
/************************************************************************/

/* nova_tt0.c: NOVA primary console terminal simulator

   tti          primary terminal, input
   tto          primary terminal, output


int	- tti_dib ---> tti_ctx
int	- tto_dib ---> tto_ctx

chg	- DEV_DG_REG_DEF used for common DG register def.
chg	- DEV_DIB_DEF used for DIB def.
chg	- added common char_mod_tab_d200 and char_mod_tab for common character devices.

			substantial rewrite to conform to new common TTI/TTO 
			routines; many new character I/O features added
   31-Mar-15    RMS     Backported parity capability from GitHub master
   04-Jul-07    BKR     fixed Dasher CR/LF swap function in 'tti_svc()',
                        DEV_SET/CLR macros now used,
                        TTO device may now be DISABLED
   29-Dec-03    RMS     Added console backpressure support
   25-Apr-03    RMS     Revised for extended file support
   05-Jan-02    RMS     Fixed calling sequence for setmod
   03-Oct-02    RMS     Added DIBs
   30-May-02    RMS     Widened POS to 32b
   30-Nov-01    RMS     Added extended SET/SHOW support
   17-Sep-01    RMS     Removed multiconsole support
   07-Sep-01    RMS     Moved function prototypes
   31-May-01    RMS     Added multiconsole support

   Notes:
	- TTO may be disabled
	- TTI may NOT be disabled
	- POLL_WAIT used for input timing,
	  unit's wait value used for output timing
	- setting DASHER attribute to one device also sets it for other device.

"new" common character I/O routines used:

	char_set_dasher
	char_set_par
	char_attach
	char_in_instr_ex
	char_in_svc_ex
	char_ring_init
	char_in_reset
	char_out_instr
	char_out_svc_ex
	char_out_reset

questions:
	should TTI be detachable, disableable?
	should TTO be detachable, disableable?
	what about TTR (ASR-33 tape reader attached to TTI)?

to do:
	- add $TTR support:

	TTI poll

	if STRT active && TTR file active // test TTR for character to read from file
		{
		get input from TTR (TTI.unit[1]) file
		if (! EOF)
			return input
			[?change poll interval to shorter time?]
			exit
		else
			?close file?
			[?restore poll interval?]
		}
	// <standard TTI input here>

*/

#define	_NOVA_TT0_C_

#include "nova_defs.h"

#include "nova_cpu.h"
#include "nova_char.h"
#include "nova_d200.h"

#include "sim_sock.h"
#include "sim_tmxr.h"



	/* if we define TTI/TTO unit wait value  use it, else use tmxr_poll value */

#define	RX_POLL_DELAY	((unitp->wait <= 0) ? tmxr_poll : unitp->wait)
#define	TX_OUT_DELAY	((unitp->wait  < 0) ? tmxr_poll : unitp->wait)


int32	tti_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC) ;
t_stat	tti_svc		(UNIT * unitp) ;
t_stat	tti_reset	(DEVICE * devp) ;

t_stat	tto_svc		(UNIT * unitp) ;
t_stat	tto_reset	(DEVICE * devp) ;


extern	int32	tmxr_poll ;				/* calibrated poll */



/* TTI data structures
**	
**	tti_dev  		TTI device descriptor
**	tti_ctx			TTI "context" block (device information block)
**	tti_unit 		TTI unit descriptor
**	char_mod_tab_d200	TTI modifier list
**	ttix_reg		TTI register list
**	tty_d200		TTI D200 emulation control table
*/


DEV_DIB_DEF( tti_ctx, DEV_TTI, DG_MSK_BIT_TTI, INT_TTI, tti_instr )


#ifdef	_NOT_UNTIL_TTR_SUPPORT_ADDED_
UNIT tti_unit[2] =
	{
	{ UDATA (tti_svc, (UNIT_ROABLE | UNIT_IDLE | UNIT_7B | UNIT_SPACE), 0) }, /*### , KBD_POLL_WAIT ###*/
	{ UDATA (tti_svc, (UNIT_ROABLE | UNIT_IDLE | UNIT_8B             ), 0) }  /*### , 10 CPS ASR-33 WAIT? ###*/
	// ^ for anticipated $TTR support - file input simulating ASR-33 paper tape reader
	} ;
#endif	// _NOT_UNTIL_TTR_SUPPORT_ADDED_

UNIT tti_unit =
	{
	  UDATA (tti_svc, (UNIT_ROABLE | UNIT_IDLE | UNIT_7B | UNIT_SPACE), 0) /*### , KBD_POLL_WAIT ###*/
	} ;


XLT_INFO tty_d200 = 		// TTI/TTO D200 control table - use subsystem defaults
	{
	0
	} ;


REG tti_reg[] =
	{
	DEV_DG_REG_DEF( tti_ctx, INT_V_TTI )

	{ ORDATAD( BUF    , tti_unit.buf    , 8       , "input register"                   )          },
	{ DRDATAD( POS    , tti_unit.pos    , T_ADDR_W, "output byte count"                ), PV_LEFT },
	{ FLDATAD( STOPIOE, tti_unit.STOPIOE, 0       , "stop-on-error flag"               )          },
	{ DRDATAD( TIME   , tti_unit.wait   , 24      , "alternate input polling frequency"), PV_LEFT },
	{ DRDATAD( POLL   , tmxr_poll          , 24      , "input polling frequency"          ), PV_LEFT },
	{ DRDATAD( TRACE  , tti_unit.TRACE  , 32      , "device trace options"             ), PV_LEFT },
	//
	// expose $TTR register here if/when ASR-33 reader support added(?)
	//
	{ DRDATAD( D200_cnt    , tty_d200.in_cnt , 32, "D200 input character count"), PV_LEFT },
	{ DRDATAD( D200_col    , tty_d200.col    , 32, "D200 column"               ), PV_LEFT },
	{ DRDATAD( D200_row    , tty_d200.row    , 32, "D200 row"                  ), PV_LEFT },
	{ DRDATAD( D200_col_max, tty_d200.col_max, 32, "D200 column max"           ), PV_LEFT },
	{ DRDATAD( D200_row_max, tty_d200.row_max, 32, "D200 row max"              ), PV_LEFT },
	{ DRDATAD( D200_mode   , tty_d200.mode   , 32, "D200 output mode"          ), PV_LEFT },
	{ NULL }
	};


DEVICE tti_dev =
	{
	"TTI",			/* device name */
	&tti_unit,		/* device unit table pointer */
	tti_reg,		/* device registers */
	char_mod_tab_d200,	/* device modifiers */
	 1,			/* number of units */
	10,			/* address radix */
	31,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	 8,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	tti_reset,		/* reset   routine */
	NULL,			/* boot    routine */
	char_attach,		/* attach  routine */
	NULL,			/* detach  routine */
	&tti_ctx,		/* 'context' pointer */
	0 //### DEV_DISABLE?	/* flags * /
	} ;


	/*------------------------------------------------------*/
	/*			 tti_instr			*/
	/*------------------------------------------------------*/

int32 tti_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	return ( char_in_instr_ex(devp,pulse,code,AC,0 /* do not use queue */ ) ) ;
	}


		/*--------------------------------------*/
		/*		 tti_gchar		*/
		/*--------------------------------------*/

	t_stat tti_gchar( UNIT * unitp)
		{
		/* return:	SCPE_OK			no key ready
		**		SCPE_KFLAG + character	key ready,
		**					SCPE_BREAK may also be set
		*/
		return ( sim_poll_kbd() ) ;
		}

	/*------------------------------------------------------*/
	/*			  tti_svc			*/
	/*------------------------------------------------------*/

t_stat tti_svc (UNIT * unitp)
	{
	/* (in future?:	if device BUSY flag set and $TTR file active
	**		then get byte from TTR [or timeout],
	**		else poll for input as usual)
	*/
	sim_activate (unitp, RX_POLL_DELAY) ;		/* continue poll */
	return ( char_in_svc_ex(unitp,tti_gchar,0) ) ;
	}


	/*------------------------------------------------------*/
	/*			 tti_reset			*/
	/*------------------------------------------------------*/

t_stat tti_reset(DEVICE * devp)
	{
	UNIT *	unitp	= devp->units ;		/* (for POLL_WAIT macro) */
	int32	r	= SCPE_OK ;

	if (D200_INFO_PTR == NULL)
		{  D200_INFO_PTR = &tty_d200 ; }
	if (char_ring_init(unitp) < 0)
		{ r = SCPE_MEM ; }
	if (d200_init(unitp) < 0)
		{ r = SCPE_MEM ; }
	return ( char_in_reset(devp,RX_POLL_DELAY) ) ;
	}


/* TTO data structures
**	
**	tto_dev			TTO device descriptor
**	tti_ctx			TTO "context" block (device information block)
**	tto_unit		TTO unit descriptor
**	char_mod_tab_d200	TTO modifier list
**	ttox_reg		TTO register list
**	tty_d200		TTI D200 emulation control table
*/


DEV_DIB_DEF( tto_ctx, DEV_TTO, DG_MSK_BIT_TTO, INT_TTO, char_out_instr )


UNIT tto_unit =
	{
	UDATA (tto_svc, (TT_MODE_7B), 0), SERIAL_OUT_WAIT
	} ;


REG tto_reg[] =
	{
	DEV_DG_REG_DEF( tto_ctx, INT_V_TTO )

	{ ORDATAD( BUF     , tto_unit.buf        , 8        , "output buffer" ) },
	{ DRDATAD( POS     , tto_unit.pos        , T_ADDR_W , "output byte count"    ), PV_LEFT },
	{ FLDATAD( STOPIOE , tto_unit.STOPIOE    , 0        , "stop-on-error flag"   ), PV_LEFT },
	{ DRDATAD( TIME    , tto_unit.wait       , 24       , "output done delay"    ), PV_LEFT },
	{ DRDATAD( TRACE   , tto_unit.TRACE      , 32       , "device trace options" ), PV_LEFT },
	//
	{ DRDATAD( D200_cnt    , tty_d200.in_cnt , 32, "D200 input character count"), PV_LEFT },
	{ DRDATAD( D200_col    , tty_d200.col    , 32, "D200 column"               ), PV_LEFT },
	{ DRDATAD( D200_row    , tty_d200.row    , 32, "D200 row"                  ), PV_LEFT },
	{ DRDATAD( D200_col_max, tty_d200.col_max, 32, "D200 column max"           ), PV_LEFT },
	{ DRDATAD( D200_row_max, tty_d200.row_max, 32, "D200 row max"              ), PV_LEFT },
	{ DRDATAD( D200_mode   , tty_d200.mode   , 32, "D200 output mode"          ), PV_LEFT },
	{ NULL }
	};


DEVICE tto_dev =
	{
	"TTO",			/* device name */
	&tto_unit,		/* device unit table pointer */
	tto_reg,		/* device registers */
	char_mod_tab_d200,	/* device modifiers */
	 1,			/* number of units */
	10,			/* address radix */
	31,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	 8,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	tto_reset,		/* reset   routine */
	NULL,			/* boot    routine */
	char_attach,		/* attach  routine */
	NULL,			/* detach  routine */
	&tto_ctx,		/* 'context' pointer */
	DEV_DISABLE		/* flags */
	} ;


		/*--------------------------------------*/
		/*		 tto_pchar		*/
		/*--------------------------------------*/

	t_stat tto_pchar( UNIT * unitp, int32 kar)
		{
		return ( sim_putchar_s(kar) ) ;
		}


	/*------------------------------------------------------*/
	/*			  tto_svc			*/
	/*------------------------------------------------------*/

t_stat tto_svc (UNIT * unitp)
	{
	return ( char_out_svc_ex(unitp,tto_pchar,TX_OUT_DELAY) ) ;
	}


	/*------------------------------------------------------*/
	/*			 tto_reset			*/
	/*------------------------------------------------------*/

t_stat tto_reset (DEVICE * devp)
	{
	UNIT *	unitp	= devp->units ;
	int32	r	= SCPE_OK ;
	
	if (D200_INFO_PTR == NULL)
		{  D200_INFO_PTR = &tty_d200 ; }
	if (char_ring_init(unitp) < 0)
		{ r = SCPE_MEM ; }
	if (d200_init(unitp) < 0)
		{ r = SCPE_MEM ; }
	return ( char_out_reset(devp) ) ;
	}


/************************************************************************/
/*                            end of NOVA_TT0.C                         */
/************************************************************************/
