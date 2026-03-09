/************************************************************************/
/*                                                                      */
/*                           N O V A _ T T 1 . C                         */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2024, Wild Hare Computer Systems, Inc.,           */
/*                          Bruce K. Ray                                */
/*                                                                      */
/* Copyright (c) 1993-2008, Robert M. Supnik                            */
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

/* nova_tt1.c: NOVA secondary terminal simulator

   tti1         second terminal, input
   tto1         second terminal, output


chg	device initially disabled.
int	tti1_dib ---> tti1_ctx
int	tto1_dib ---> tto1_ctx
fix	TTO1/TTI1 now invokes TTI1 svc polling; the connection logic must be
	cleaned up for better OpenSimH/SimH 3.8+ compatiblity.  Current code
	works "good enough" for casual use, but...
chg	DEV_DG_REG_DEF used for common DG register def.
chg	DEV_DIB_DEF used for DIB def.
chg	common char_mod_tab now used for modifiers.

	dramatic rewrite

   19-Nov-08    RMS     Revised for common TMXR show routines
   09-May-03    RMS     Added network device flag
   05-Jan-03    RMS     Fixed calling sequence for setmod
   03-Oct-02    RMS     Added DIBs
   22-Aug-02    RMS     Updated for changes in sim_tmxr
   30-May-02    RMS     Widened POS to 32b
   06-Jan-02    RMS     Revised enable/disable support
   30-Dec-01    RMS     Added show statistics, set disconnect
   30-Nov-01    RMS     Added extended SET/SHOW support
   17-Sep-01    RMS     Changed to use terminal multiplexor library
   07-Sep-01    RMS     Moved function prototypes
   31-May-01    RMS     Added multiconsole support
   26-Apr-01    RMS     Added device enable/disable support
*/

/*
	- added DEVNM to verify device code
	- POLL_WAIT used for input timing,
	  unit's wait value used for output timing
	- enabling one device will automatically enable the other
	  (i.e. ENABLE TTI1 also enables TTO1)
	- setting DASHER attribute to one device also sets it for other device.

To do:
	- should tmxr_poll_tx call be in here or external?
	- should we have separate/combined tto1_detach routine?
	- add $TTR1 support.
*/

#define	_NOVA_TT1_C_

#include "nova_defs.h"

#include "nova_cpu.h"
#include "nova_char.h"
#include "nova_d200.h"

#include "sim_sock.h"
#include "sim_tmxr.h"


	/* if we define TTI1/TTO1 unit wait value use it, else use tmxr_poll value */

#define	RX_POLL_DELAY	((unitp->wait <= 0) ? tmxr_poll : unitp->wait)
#define	TX_OUT_DELAY	((unitp->wait  < 0) ? tmxr_poll : unitp->wait)


int32	tti1_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC) ;
t_stat	tti1_svc	(UNIT * unitp) ;
t_stat	tti1_reset	(DEVICE * devp) ;

int32	tto1_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC) ;
t_stat	tto1_svc	(UNIT * unitp) ;
t_stat	tto1_reset	(DEVICE * devp) ;

t_stat	tty1_attach	(UNIT * unitp, CONST char * cptr) ;
t_stat	tty1_detach	(UNIT * unitp) ;

void	tty1_enbdis	(int32 dis) ;


extern int32	tmxr_poll ;                             /* calibrated poll */



TMLN	tt1_ldsc	= { 0 }; 		/* only single line descriptor */
TMXR	tt1_desc	= { 1,			/* mux descriptor with only 1 line */
			    0,
			    0,
			  &tt1_ldsc
			  } ;


/* TTI1 data structures
**
**	tti1_dev 	TTI1 device descriptor
**	tti1_ctx	TTI1 "context" block (device information block)
**	tti1_unit	TTI1 unit descriptor
**	tti1_mod	TTI1 modifier list
**	tti1_reg	TTI1 register list
**	tty1_d200	TTI1 D200 emulation control table
*/


DEV_DIB_DEF( tti1_ctx, DEV_TTI1, DG_MSK_BIT_TTI1, INT_TTI1, tti1_instr )


UNIT tti1_unit =
	{
	  UDATA (tti1_svc, (UNIT_ATTABLE | UNIT_ROABLE | UNIT_DISABLE | UNIT_IDLE | UNIT_7B | UNIT_SPACE)
	, 0) /*### , KBD_POLL_WAIT ###*/
	} ;


MTAB tti1_mod[] =
	{
	CHAR_MOD_BITS
	CHAR_MOD_D200
	CHAR_MOD_COMMON
#if	(SIM_MAJOR != 3)
	{ UNIT_ATT                        , UNIT_ATT, "SUMMARY"    , NULL        , NULL       , &tmxr_show_summ , (void *) &tt1_desc },
	{ (MTAB_XTD | MTAB_VDV)           , 0       , NULL         , "DISCONNECT", &tmxr_dscln, NULL            , (void *) &tt1_desc },
	{ (MTAB_XTD | MTAB_VDV | MTAB_NMO), 1       , "CONNECTIONS", NULL        , NULL       , &tmxr_show_cstat, (void *) &tt1_desc },
	{ (MTAB_XTD | MTAB_VDV | MTAB_NMO), 0       , "STATISTICS" , NULL        , NULL       , &tmxr_show_cstat, (void *) &tt1_desc },
#endif	// ! (SIM_MAJOR != 3)
	CHAR_MOD_END
	} ;


XLT_INFO tty1_d200 = 		// TTI1/TTO1 D200 control table - use subsystem defaults
	{
	0
	} ;


REG tti1_reg[] =
	{
	DEV_DG_REG_DEF( tti1_ctx, INT_V_TTI1 )

	{ ORDATAD ( BUF     , tti1_unit.buf    , 8         , "input buffer"      ) },
	{ DRDATAD ( POS     , tt1_ldsc.rxcnt   , T_ADDR_W  , "output byte count" ), PV_LEFT },
	{ FLDATAD ( STOP_IOE, tti1_unit.STOPIOE, 0         , "stop on error flag") },

	{ DRDATAD ( RXPOLL  , tmxr_poll        , 24       , "input polling frequency"  ), PV_LEFT },
	{ DRDATAD ( TIME    , tti1_unit.wait   , 24       , "alternate input polling frequency"  ), PV_LEFT },
	{ DRDATAD ( TRACE   , tti1_unit.TRACE  , 32       , "device trace options" ), PV_LEFT },
	//
	{ DRDATAD ( D200_cnt    , tty1_d200.in_cnt , 32, "D200 input character chount"), PV_LEFT },
	{ DRDATAD ( D200_col    , tty1_d200.col    , 32, "D200 column"                ), PV_LEFT },
	{ DRDATAD ( D200_row    , tty1_d200.row    , 32, "D200 row"                   ), PV_LEFT },
	{ DRDATAD ( D200_col_max, tty1_d200.col_max, 32, "D200 column max"            ), PV_LEFT },
	{ DRDATAD ( D200_row_max, tty1_d200.row_max, 32, "D200 row max"               ), PV_LEFT },
	{ DRDATAD ( D200_mode   , tty1_d200.mode   , 32, "D200 output mode"           ), PV_LEFT },
	{ NULL }
	} ;


DEVICE tti1_dev =
	{
	"TTI1",			/* device name */
	&tti1_unit,		/* device unit table pointer */
	tti1_reg,		/* device registers */
	tti1_mod,		/* device modifiers */
	 1,			/* number of units */
	10,			/* address radix */
	31,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	 8,			/* data width */
	tmxr_ex,		/* exam    routine */
	tmxr_dep,		/* deposit routine */
	tti1_reset,		/* reset   routine */
	NULL,			/* boot    routine */
	tty1_attach,		/* attach  routine */
	tty1_detach,		/* detach  routine */
	&tti1_ctx,		/* 'context' pointer */
	(DEV_MUX | DEV_DISABLE | DEV_DIS)/* flags - device initially disabled */
	} ;


	/*------------------------------------------------------*/
	/*			 tti1_instr			*/
	/*------------------------------------------------------*/

int32 tti1_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	return ( char_in_instr_ex(devp,pulse,code,AC,0 /* do not use queue */ ) ) ;
	}


		/*--------------------------------------*/
		/*		tti1_gchar		*/
		/*--------------------------------------*/

	t_stat tti1_gchar( UNIT * unitp)
		{
		int32	kar ;

		/* return:	0			no key ready
		**		TMXR_VALID + character	key ready,
		**					SCPE_BREAK may also be set
		*/
		tmxr_poll_rx (&tt1_desc) ;		/* poll for input */
		if ( (kar = tmxr_getc_ln (&tt1_ldsc)) )	/* get char */
			{ kar = (kar & 0377) | SCPE_KFLAG ; }
		return ( kar  ) ;
		}


	/*------------------------------------------------------*/
	/*			  tti1_svc			*/
	/*------------------------------------------------------*/

t_stat tti1_svc (UNIT * unitp)
	{
	int32	r ;
	int32	ln ;

	r = SCPE_OK ;					/* assume OK */
	sim_activate (unitp, RX_POLL_DELAY) ;		/* continue poll */

//### original code (?)
	if (unitp->flags & UNIT_ATT)			/* attached? */
		{
		ln = tmxr_poll_conn (&tt1_desc);	/* poll connect */
		if (ln >= 0)				/* got one? */
			{
			tt1_ldsc.rcve = 1;		/* rcv enabled */
			}
		}
	if (tt1_ldsc.conn)				/* connected? */
		{
		r = char_in_svc_ex(unitp,tti1_gchar,0) ;
//###		r = char_in_svc_ex(unitp,tti1_gchar) ;
		}

//### new code (?)
#ifdef _NOT_YET_

	if (unitp->flags & UNIT_ATT)			/* attached? */
		{

	tt1_ldsc.rcve =  0 ;				//### assume nobody home
	tt1_ldsc.xmte =  0 ;				//###

	ln = tmxr_poll_conn( &tt1_desc ) ;
	if (ln >= 0)
		{
		// somebody wants to connect
		tt1_ldsc.rcve = 1 ;			// indicate we are active
		tt1_ldsc.xmte = 1 ; //###
		// check modem other status changes
		// something already sent to him?
		}

//###	tmxr_poll_rx (&tt1_desc) ;			// check all mux lines for input

//###	if (tt1_ldsc.conn)				/* connected? */
	if (tt1_ldsc.rcve)				/* connected? */
		{
		r = char_in_svc_ex(unitp,tti1_gchar,0) ;
		}
#ifdef	_NOT_NOW_

	if (unitp->flags & UNIT_ATT)			/* attached? */
		{
		ln = tmxr_poll_conn (&tt1_desc);	/* poll connect */
		if (ln >= 0)				/* got one? */
			{
			tt1_ldsc.rcve = 1 ;		/* rcv enabled */
			}
		}
#endif	// _NOT_NOW_
		}

#endif // _NOT_YET_

	return ( r ) ;
	}


	/*------------------------------------------------------*/
	/*			tti1_reset			*/
	/*------------------------------------------------------*/

t_stat tti1_reset (DEVICE * devp)
	{
	UNIT *	unitp	= devp->units ;
	DIB *	dibp	= devp->ctxt ;
	t_stat	r	= SCPE_OK ;

	tty1_enbdis (devp->flags & DEV_DIS);		/* sync devices */

	DEV_CLR_BUSY( dibp->mask ) ;
	DEV_CLR_DONE( dibp->mask ) ;
	DEV_UPDATE_INTR ;

	if (D200_INFO_PTR == NULL)
		{  D200_INFO_PTR = &tty1_d200 ; }
	if (char_ring_init(unitp) < 0)
		{ r = SCPE_MEM ; }
	if (d200_init(unitp) < 0)
		{ r = SCPE_MEM ; }

	if (tt1_ldsc.conn) { 				/* if conn, */
		sim_activate (&tti1_unit, RX_POLL_DELAY) ;/* activate, */
		tt1_ldsc.rcve = 1 ; 			/* enable */
		}
	else if (tti1_unit.flags & UNIT_ATT)		/* if attached, */
		sim_activate (&tti1_unit, RX_POLL_DELAY) ; /* activate */
	else
		sim_cancel (&tti1_unit); 		/* else stop */
	return ( r ) ;
	}


/* TTO1 data structures
**	
**	tto1_dev	TTO1 device descriptor
**	tti1_ctx	TTO1 "context" block (device information block)
**	tto1_unit	TTO1 unit descriptor
**	tto1_mod	TTO1 modifier list
**	tto1_reg	TTO1 register list
**	tty1_d200	TTI1 D200 emulation control table
*/

DEV_DIB_DEF( tto1_ctx, DEV_TTO1, DG_MSK_BIT_TTO1, INT_TTO1, tto1_instr )


UNIT tto1_unit = 
	{
	  UDATA (tto1_svc, (UNIT_ATTABLE | UNIT_DISABLE | UNIT_7B | UNIT_SPACE), 0)
	, SERIAL_OUT_WAIT /* TMLN_SPD_9600_BPS? */
	} ;


MTAB tto1_mod[] =
	{
	CHAR_MOD_BITS
	CHAR_MOD_D200
	CHAR_MOD_COMMON
	{ (MTAB_XTD | MTAB_VUN | MTAB_NC), 0, "LOG", "LOG"  , &tmxr_set_log  , &tmxr_show_log, &tt1_desc },
	{ (MTAB_XTD | MTAB_VUN | MTAB_NC), 0,  NULL, "NOLOG", &tmxr_set_nolog, NULL          , &tt1_desc },
	CHAR_MOD_END
	} ;


REG tto1_reg[] =
	{
	DEV_DG_REG_DEF( tto1_ctx, INT_V_TTO1 )

	{ ORDATAD ( BUF     , tto1_unit.buf    , 8         , "output buffer" ) },
	{ DRDATAD ( POS     , tt1_ldsc.txcnt   , T_ADDR_W  , "output byte count" ), PV_LEFT },
	{ FLDATAD ( STOPIOE , tto1_unit.STOPIOE, 0         , "stop-on-error flag") },

	{ DRDATAD ( TIME    , tto1_unit.wait   , 24       , "alternate input polling frequency"  ), PV_LEFT },
	{ DRDATAD ( TXPOLL  , tmxr_poll        , 24       , "input polling frequency"  ), PV_LEFT },
	{ DRDATAD ( TRACE   , tto1_unit.TRACE  , 32       , "device trace options" ), PV_LEFT },

	{ DRDATAD ( D200_cnt    , tty1_d200.in_cnt , 32, "D200 input character chount"), PV_LEFT },
	{ DRDATAD ( D200_col    , tty1_d200.col    , 32, "D200 column"                ), PV_LEFT },
	{ DRDATAD ( D200_row    , tty1_d200.row    , 32, "D200 row"                   ), PV_LEFT },
	{ DRDATAD ( D200_col_max, tty1_d200.col_max, 32, "D200 column max"            ), PV_LEFT },
	{ DRDATAD ( D200_row_max, tty1_d200.row_max, 32, "D200 row max"               ), PV_LEFT },
	{ DRDATAD ( D200_mode   , tty1_d200.mode   , 32, "D200 output mode"           ), PV_LEFT },
	{ NULL }
	} ;


DEVICE tto1_dev =
	{
	"TTO1",			/* device name */
	&tto1_unit,		/* device unit table pointer */
	tto1_reg,		/* device registers */
	tto1_mod,		/* device modifiers */
	 1,			/* number of units */
	10,			/* address radix */
	31,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	 8,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	tto1_reset,		/* reset   routine */
	NULL,			/* boot    routine */
	tty1_attach,		/* attach  routine */
	tty1_detach,		/* detach  routine */
	&tto1_ctx,		/* 'context' pointer */
	(DEV_MUX | DEV_DISABLE | DEV_DIS)/* flags - device initially disabled */
	} ;


	/*------------------------------------------------------*/
	/*			 tto1_instr			*/
	/*------------------------------------------------------*/

int32 tto1_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	UNIT *	unitp	= devp->units ;

	return ( char_out_instr_ex(devp,pulse,code,AC,TX_OUT_DELAY) ) ;
	}


		/*--------------------------------------*/
		/*		 tto_pchar		*/
		/*--------------------------------------*/

	t_stat tto1_pchar( UNIT * unitp, int32 kar)
		{
		int32	r ;

		r = tmxr_putc_ln (&tt1_ldsc, kar) ;	/* output char */
		tmxr_poll_tx (&tt1_desc) ;		/* poll xmt */
		//### should tmxr_poll_tx be outside this statement? ###//
		return ( r ) ;
		}


	/*------------------------------------------------------*/
	/*			  tto_svc			*/
	/*------------------------------------------------------*/

t_stat tto1_svc (UNIT * unitp)
	{
	int32		r ;
	int32		ln ;

	ln = tmxr_poll_conn( &tt1_desc ) ;
	if (ln >= 0)
		{
		// somebody wants to connect
		tt1_ldsc.rcve = 1 ;			// enable receiver
		tt1_ldsc.xmte = 1 ; //###
		// check modem other status changes
		// something already sent to him?
		}
//###	tmxr_poll_rx (&tt1_desc) ;			// check all mux lines for input

	r = SCPE_OK ;
	if (tt1_ldsc.conn)
		{					/* connected? */
		if (tt1_ldsc.xmte) 			/* tx enabled? */
			{
			r = char_out_svc_ex(unitp,tto1_pchar,TX_OUT_DELAY) ;
			}
		else
			{
			tmxr_poll_tx (&tt1_desc);	/* poll xmt */
			sim_activate (unitp, tmxr_poll) ; /* wait (slower) */
			}
		}
	else
		{
		sim_activate (unitp, tmxr_poll) ;	/* wait (slower) */
		}
	return ( r ) ;
	}


	/*------------------------------------------------------*/
	/*			tto1_reset			*/
	/*------------------------------------------------------*/

t_stat tto1_reset (DEVICE * devp)
	{
	UNIT *	unitp	= devp->units ;
	int32	r	= SCPE_OK ;
	
	if (D200_INFO_PTR == NULL)
		{  D200_INFO_PTR = &tty1_d200 ; }
	if (char_ring_init(unitp) < 0)
		{ r = SCPE_MEM ; }
	if (d200_init(unitp) < 0)
		{ r = SCPE_MEM ; }

	tty1_enbdis (devp->flags & DEV_DIS) ;		/* sync devices */
	sim_cancel (unitp) ;				/* deactivate unit */
	return ( char_in_reset(devp,-1) ) ;
	}



	/*------------------------------------------------------*/
	/*			tty1_attach			*/
	/*------------------------------------------------------*/

t_stat tty1_attach (UNIT * unitp, CONST char * cptr)
	{
	t_stat	r ;

	/* (non-common routine needed due to TXMR_xxx setup) */
	/* Note: unit 'filename' value is assigned an allocated string in this code */

	if ((tti1_unit.flags & UNIT_DIS) != (tto1_unit.flags & UNIT_DIS))
		{ return ( SCPE_UDIS ) ; }		/* Whoa! TTI1/TTO1 ENABLE states different! */
	if (unitp->flags & UNIT_DIS)			/* TTI1/TTO1 disabled? */
		{ return ( SCPE_UDIS ) ; }		/* yes - tell the caller */
	if ((tti1_unit.flags & UNIT_ATT) || (tto1_unit.flags & UNIT_ATT))
		{ return ( SCPE_ALATT ) ; }		/* at least one of 'em already attached! */
							/* (this is our problem - should never happen!) */
	// both TTI1 and TTO1 are enabled and not attached 
	// use TTI1 unit for common TTI1/TTO1 attach point

	r = tmxr_attach (&tt1_desc, &tti1_unit, cptr) ;	/* attach */
	if (SCPE_OK == r)				/* error */
		{
		unitp = &tti1_unit ;
		if (D200_INFO_PTR == NULL)
			{  D200_INFO_PTR = &tty1_d200 ; }
		if ( char_ring_init(unitp) < 0 )
			{ r = SCPE_MEM ; }
		if ( d200_init(unitp) < 0)
			{ r = SCPE_MEM ; }

		unitp = &tto1_unit ;
		if (D200_INFO_PTR == NULL)
			{  D200_INFO_PTR = &tty1_d200 ; }
		if (char_ring_init(unitp) < 0)
			{ r = SCPE_MEM ; }
		if (d200_init(unitp) < 0)
			{ r = SCPE_MEM ; }

		/* 'unitp' is clobbered at this point (really points to 'tto1_unit') */
		/* indicate both devices as ATTACHed and set special attached file name */

		tti1_unit.flags = (tti1_unit.flags & (~UNIT_ATT)) | UNIT_ATT ;
		tto1_unit.flags = (tto1_unit.flags & (~UNIT_ATT)) | UNIT_ATT ;
		if (tti1_unit.filename == NULL)
			{ tti1_unit.filename = strdup( "TTI1" ) ; }
		if (tto1_unit.filename == NULL)
			{ tto1_unit.filename = strdup( "TTO1" ) ; }

		sim_cancel (&tti1_unit) ;		/* cancel any current input (just in case) */
		sim_activate ( &tti1_unit, tmxr_poll ) ;
//###		sim_cancel (&tto1_unit) ;		/* cancel any current input (just in case) */
//###		sim_activate ( &tto1_unit, tmxr_poll ) ;
		}
	return ( r ) ;
	}


	/*------------------------------------------------------*/
	/*			tty1_detach			*/
	/*------------------------------------------------------*/

t_stat tty1_detach (UNIT * unitp)
	{
	t_stat	r;

	if ((tti1_unit.flags & UNIT_DIS) != (tto1_unit.flags & UNIT_DIS))
		{ return ( SCPE_UDIS ) ; }		/* Whoa! TTI1/TTO1 ENABLE states different! */
	if (unitp->flags & UNIT_DIS)			/* TTI1/TTO1 disabled? */
		{ return ( SCPE_UDIS ) ; }		/* yes - tell the caller */
	if ((tti1_unit.flags & UNIT_ATT) == 0)
		{ return ( SCPE_UNATT ) ; }		/* not attached! */

	r = tmxr_detach (&tt1_desc, &tti1_unit) ;	/* detach */
	tt1_ldsc.rcve = 0;				/* disable rcv */
	sim_cancel (&tti1_unit) ;			/* stop polling */
	sim_cancel (&tto1_unit) ;			/* stop possible output */
	tti1_unit.flags = tti1_unit.flags & (~UNIT_ATT) ;
	tto1_unit.flags = tto1_unit.flags & (~UNIT_ATT) ;
	return ( r ) ;
	}


	/*------------------------------------------------------*/
	/*			tty1_enbdis			*/
	/*------------------------------------------------------*/

void tty1_enbdis (int32 val)
	{
	tti1_dev.flags = (tti1_dev.flags & ~DEV_DIS) | val ;
	tto1_dev.flags = (tto1_dev.flags & ~DEV_DIS) | val ;
	}


/************************************************************************/
/*                           end of NOVA_TT1.C                          */
/************************************************************************/
