/************************************************************************/
/*                                                                      */
/*                            N O V A _ P T . C                         */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2023, Wild Hare Computer Systems, Inc.,           */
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

/* nova_pt.c: NOVA paper tape read/punch simulator

   ptr          paper tape reader
   ptp          paper tape punch


chg	- ptr_boot() now takes device code from table.
chg	- DEV_DG_REG_DEF used for common DG register def.
chg	- DEV_DIB_DEF used for DIB def.
chg	- common char_mod_tab now used for modifiers.

   13-May-16    RMS     Lengthened wait time for DCC BASIC timing error
   28-Mar-15    RMS     Revised to use sim_printf
   04-Jul-07    BKR     added PTR and PTP device DISABLE capability,
                        added 7B/8B support PTR and PTP (default is 8B),
                        DEV_SET/CLR macros now used,
                        PTR and PTP can now be DISABLED
   25-Apr-03    RMS     Revised for extended file support
   03-Oct-02    RMS     Added DIBs
   30-May-02    RMS     Widened POS to 32b
   29-Nov-01    RMS     Added read only unit support


Notes:
    - data masked to 7- or 8- bits, based on 7B or 8B, default is 8-bits
    - device register TIME is the delay between character read or write operations
    - device register POS show the number of characters read from or sent to the PTR or PTP
    - device register STOPIOE determines return value issued if output to unattached PTR or PTP is attempted
*/

#define	_NOVA_PT_C_

#include "nova_defs.h"

#include "nova_cpu.h"
#include "nova_char.h"
#include "nova_d200.h"


extern	t_stat	cpu_boot(int32 unitno, DEVICE * dptr ) ;

t_stat		ptr_boot (int32 unitno, DEVICE *dptr);



/* PTR data structures
**
**	ptr_dev		PTR device descriptor
**	ptr_dib		PTR device information block
**	ptr_unit	PTR unit descriptor
**	ptr_mod		PTR modifier list
**	ptr_reg		PTR register list
*/

//### #define	_ORIG_CODE_	1

#ifdef	_ORIG_CODE_

	/* $$$ Original PTR handler $$$ */

int32	ptr_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC) ;
t_stat	ptr_svc		(UNIT * uptr) ;
t_stat	ptr_reset	(DEVICE * dptr) ;

int32	ptr_stopioe	= 0 ;


DEV_DIB_DEF( ptr_dib, DEV_PTR, PI_PTR, INT_PTR, ptr_instr )


UNIT ptr_unit =
	{
	  UDATA (ptr_svc, (UNIT_SEQ | UNIT_ATTABLE | UNIT_DISABLE | UNIT_RO | UNIT_8B), 0)
	, 300 /* arbitrary input delay */
	};

MTAB ptr_mod[] =    /* 2007-May-30, bkr */
	{
	{ UNIT_8B,       0, "7b", "7B", NULL },
	{ UNIT_8B, UNIT_8B, "8b", "8B", NULL },
	{       0,       0, NULL, NULL, NULL }
	} ;

REG ptr_reg[] =
	{
	DEV_DG_REG_DEF( ptr_dib, INT_PTR )

	{ ORDATAD ( BUF     , ptr_unit.buf    , 8        , "input buffer (after any conversions)") },
	{ DRDATAD ( POS     , ptr_unit.pos    , T_ADDR_W , "input byte count"), PV_LEFT },
	{ FLDATAD ( STOPIOE , ptr_unit.STOPIOE, 0        , "stop on error flag") },
	{ DRDATAD ( TIME    , ptr_unit.wait   , 24       , "input done delay"), PV_LEFT },
	{ DRDATAD ( TRACE   , ptr_unit.TRACE  , 32       , "device trace options" ), PV_LEFT },
	{ NULL }
	} ;


DEVICE ptr_dev =
	{
	"PTR",			/* device name */
	&ptr_unit,		/* device unit table pointer */
	ptr_reg,		/* device registers */
	ptr_mod,		/* device modifiers */
	 1,			/* number of units */
	10,			/* address radix */
	31,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	 8,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	ptr_reset,		/* reset   routine */
	ptr_boot,		/* boot    routine */
	NULL,			/* attach  routine */
	NULL,			/* detach  routine */
	&ptr_dib,		/* 'context' pointer */
	DEV_DISABLE		/* flags */
	} ;




/* Paper tape reader: IOT routine */

int32 ptr_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	int32   iodata;

	iodata = (ioDIA == code)
			? ptr_unit.buf				/* DIA only PIO instruction used, */
			: 0 ;					/* all other instructions */
	switch (pulse)
		{						/* decode IR<8:9> */
	case iopS:						/* start */
		DEV_SET_BUSY( INT_PTR ) ;
		DEV_CLR_DONE( INT_PTR ) ;
		DEV_UPDATE_INTR ;
		sim_activate (&ptr_unit, ptr_unit.wait);	/* activate unit */
		break;
	
	case iopC:						/* clear */
		DEV_CLR_BUSY( INT_PTR ) ;
		DEV_CLR_DONE( INT_PTR ) ;
		DEV_UPDATE_INTR ;
		sim_cancel (&ptr_unit);				/* deactivate unit */
		break;
		}
	return ( iodata ) ;
	}


	/* Unit service */

t_stat ptr_svc (UNIT * uptr)
	{
	int32   temp;

	if ((ptr_unit.flags & UNIT_ATT) == 0)                   /* attached? */
		{ return IORETURN (ptr_unit.STOPIOE, SCPE_UNATT) ; }
	if ( (temp = getc (ptr_unit.fileref)) == EOF )
		{
		/* end of file? */
		if (feof (ptr_unit.fileref))
			{
			if (ptr_unit.STOPIOE)
				{
				sim_printf ("PTR end of file\n") ;
				}
			else
				{ return ( SCPE_OK ) ; }
			}
		else
			{ perror ("PTR I/O error") ; }

		clearerr (ptr_unit.fileref);
		return ( SCPE_IOERR ) ;
		}

	DEV_CLR_BUSY( INT_PTR ) ;
	DEV_SET_DONE( INT_PTR ) ;
	DEV_UPDATE_INTR ;
	ptr_unit.buf = temp & ((ptr_unit.flags & UNIT_8B)? 0377: 0177) ;
	++(ptr_unit.pos) ;
	return ( SCPE_OK ) ;
	}


	/* Reset routine */

t_stat ptr_reset (DEVICE * dptr)
	{
	ptr_unit.buf = 0 ;					/* <not DG compatible> */
	DEV_CLR_BUSY( INT_PTR ) ;				/* clear BUSY and DONE */
	DEV_CLR_DONE( INT_PTR ) ;
	DEV_UPDATE_INTR ;
	sim_cancel (&ptr_unit) ;				/* deactivate unit */
	return ( SCPE_OK ) ;
	}



#else

DEV_DIB_DEF( ptr_dib, DEV_PTR, DG_MSK_BIT_PTR, INT_PTR, char_in_instr )


UNIT ptr_unit =
	{
	  UDATA (char_in_svc, (UNIT_SEQ | UNIT_ATTABLE | UNIT_DISABLE | UNIT_RO | UNIT_8B), 0)
	, 300 /* arbitrary input delay */
	};


REG ptr_reg[] =
	{
	DEV_DG_REG_DEF( ptr_dib, INT_PTR )

	{ ORDATAD ( BUF     , ptr_unit.buf    , 8        , "input buffer (after any conversions)") },
	{ DRDATAD ( POS     , ptr_unit.pos    , T_ADDR_W , "input byte count"), PV_LEFT },
	{ FLDATAD ( STOPIOE , ptr_unit.STOPIOE, 0        , "stop on error flag") },
	{ DRDATAD ( TIME    , ptr_unit.wait   , 24       , "input done delay"), PV_LEFT },
	{ DRDATAD ( TRACE   , ptr_unit.TRACE  , 32       , "device trace options" ), PV_LEFT },
	{ NULL }
	} ;


DEVICE ptr_dev =
	{
	"PTR",			/* device name */
	&ptr_unit,		/* device unit table pointer */
	ptr_reg,		/* device registers */
	char_mod_tab,		/* device modifiers */
	 1,			/* number of units */
	10,			/* address radix */
	31,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	 8,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	char_reset,		/* reset   routine */
	ptr_boot,		/* boot    routine */
	char_attach,		/* attach  routine */
	NULL,			/* detach  routine */
	&ptr_dib,		/* 'context' pointer */
	DEV_DISABLE		/* flags */
	} ;

#endif	// _ORIG_CODE_

	/* Boot routine */

t_stat ptr_boot (int32 unitno, DEVICE * devp)
	{
	DIB  *	dibp ;

/* Change device to 8-bit mode?
*/
	dibp = devp->ctxt ;
	if (dibp == NULL)
		{ return ( SCPE_ARG ) ; }	/* what?  no context pointer? */
	char_reset( devp ) ;
	/* (use dibp->dnum in case user has changed our original device code) */
	boot_device( devp, /* "low speed device" */ ((dibp->dnum) & 077) /* device code */ ) ;
	return ( SCPE_OK ) ;
	}



/* PTP data structures
**
**	ptp_dev		PTR device descriptor
**	ptp_dib		PTR device information block
**	ptp_unit	PTR unit descriptor
**	ptp_mod		PTR modifier list
**	ptp_reg		PTR register list
*/

DEV_DIB_DEF( ptp_dib, DEV_PTP, DG_MSK_BIT_PTP, INT_PTP, char_out_instr )


UNIT ptp_unit =
	{
	  UDATA (char_out_svc, (UNIT_SEQ | UNIT_ATTABLE | UNIT_DISABLE | UNIT_8B), 0)
	, 300 /* arbitrary input delay */
	};


REG ptp_reg[] =
	{
	DEV_DG_REG_DEF( ptp_dib, INT_V_PTP )

//###	{ FLDATAD ( INTRQ   , int_req         , INT_V_PTP, "device is requesting interrupt" ) },

	{ ORDATAD ( BUF     , ptp_unit.buf    , 8        , "output buffer (before any conversions)") },
	{ DRDATAD ( POS     , ptp_unit.pos    , T_ADDR_W , "output byte count"), PV_LEFT },
	{ FLDATAD ( STOPIOE , ptp_unit.STOPIOE, 0        , "stop on error flag") },
	{ DRDATAD ( TIME    , ptp_unit.wait   , 24       , "output done delay"), PV_LEFT },
	{ DRDATAD ( TRACE   , ptp_unit.TRACE  , 32       , "device trace options" ), PV_LEFT },
	{ NULL }
	} ;


DEVICE ptp_dev =
	{
	"PTP",			/* device name */
	&ptp_unit,		/* device unit table pointer */
	ptp_reg,		/* device registers */
	char_mod_tab,		/* device modifiers */
	 1,			/* number of units */
	10,			/* address radix */
	31,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	 8,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	char_out_reset,	 	/* reset   routine */
	NULL,			/* boot    routine */
	char_attach,		/* attach  routine */
	NULL,			/* detach  routine */
	&ptp_dib,		/* 'context' pointer */
	DEV_DISABLE		/* flags */
	} ;


/************************************************************************/
/*                            end of NOVA_PT.C                          */
/************************************************************************/
