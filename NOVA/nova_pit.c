/************************************************************************/
/*                                                                      */
/*                           N O V A _ P I T . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2024, Wild Hare Computer Systems, Inc.,           */
/*                          Bruce K. Ray                                */
/*                                                                      */
/* Copyright (c) 1993-2012, Charles E. Owen                             */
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

/* nova_pit.c: Programmed Interval Timer (PIT) simulator

chg	now initially disabled
int	pit_dib ---> pit_ctx.
chg	DEV_DG_REG_DEF used for common DG register def.
chg	DEV_DIB_DEF used for DIB def.


	Model	Controller
	-----	----------
	4068	DIO board with DIOT (Digital I/O Timer)
	4217	DCH LPT board
	xxxx	integrated with CPU board on some Eclipses

device code:	043
mask bit:	 11			S/120, S/250, C/350
		  6			S/130, S/20, S/140, S/280 (default)
		0-7			4068 PIT, all Novas


		    Model 4068 Programmed Interval Timer (PIT)
		    ==========================================

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           : 
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|                          register value                       |  DIA:  Read counter register
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|                          register value                       |  DOA:  Set initial value register
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0 |  DIB:  <ignored>
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   - |  DOB:  <ignored>
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0 |  DIC:  <ignored>
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   - |  DOC:  <ignored>
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15

	STRT:	set busy
		clear done
		clear interrupt
		start counting cycle

	CLEAR:	clear busy
		clear done
		clear interrupt
		stop counting cycle

	IOPLS:	<ignored> officially,
			enter diagnostic mode,
			increment counter

	IORST:	same as 'CLEAR', plus:
		clear initial count register
		clear output buffer register
		clear mask register



	- DG OS software assumes 10 KHz default interrupt frequency.
	- PIT is internal to S/20, S/120, Desktop Generation (microBird chip), and S/250.
	- Model 4217 PIT exists on LPT controller.
	- Model 4068 PIT exists on separate DIO interface assemblies.
	- Diagnostic mode 'IOPLS' pulse diagnostic feature not currently supported.
	- Fixed 10KHz frequency supported.
	- Bit 6 interrupt mask bit used for compatibility with Digital I/O card's timer (DIOT),
	  bit 11 used for some integrated Eclipse PITs.  (No definitive consistency seemed to exist.)
	- MV/8000: fixed 100 microsecond resolution (12 bit counter?)

to do:
	. Bit 6 or bit 11 interrupt mask?
	. different interrupt rates?
	. check on SimH clock timer/timing support.
*/

#define	_NOVA_PIT_C_

#include "nova_defs.h"

#include "nova_cpu.h"



int32	pit_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC) ;
t_stat	pit_svc		(UNIT *uptr) ;
t_stat	pit_reset	(DEVICE *dptr) ;


int32	pit_time	=   100 ;			/* 100 microseconds timebase */			
int32	pit_tps		= 10000 ;			/* ticks per sec */
int32	pit_adj		=    20 ;			/* adjust */
int32	pit_poll	= 16000 ;			/* poll */
int32	pit_initial	=     0 ;			/* initial count register */
int32	pit_counter	=     0 ;			/* Counting register */
int32	pit_trace	=     0 ;			/* trace/debug flags */
int32	pit_fixed	=     0 ;			/* fixed-rate interrupt option */


#define	TRC_PIT_INST		(pit_trace & (1u << 0))	/* 0001 trace instructions */
#define	TRC_PIT_INTRP		(pit_trace & (1u << 1))	/* 0002 trace PIT interrupts */

#define	TRC_PIT_FP		stderr


/* PIT data structures
**
**	pit_ctx		device information block
**	pit_dev		device descriptor
**	pit_unit	unit descriptor
**	plt_reg		register list
**	plt_deb		debug command table
**	char_mod_tab	modifier list
*/

DEV_DIB_DEF( pit_ctx, DEV_PIT, DG_MSK_BIT_PIT, INT_PIT, pit_instr )


UNIT pit_unit =
	{
	UDATA (&pit_svc, 0, 0)
	} ;


REG pit_reg[] =
	{
	DEV_DG_REG_DEF( pit_ctx, INT_V_PIT )

	{ ORDATAD ( INIT , pit_initial, 16, "initial value") },
	{ ORDATAD ( COUNT, pit_counter, 16, "counter"      ) },
	{ ORDATAD ( TIME0, pit_time   , 24, "time0"        ) },
	{ DRDATAD ( TRACE, pit_fixed  , 32, "fixed-rate frequency" ), PV_LEFT },
	{ DRDATAD ( FIXED, pit_trace  , 32, "device trace options" ), PV_LEFT },
	{ NULL }
	} ;


DEVICE pit_dev =
	{
	"PIT",			/* device name */
	&pit_unit,		/* device unit table pointer */
	pit_reg,		/* device registers */
	NULL,			/* device modifiers */
	 1,			/* number of units */
	10,			/* address radix */
	31,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	 8,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	pit_reset,		/* reset   routine */
	NULL,			/* boot    routine */
	NULL	,		/* attach  routine */
	NULL,			/* detach  routine */
	&pit_ctx,		/* 'context' pointer */
	(DEV_DISABLE | DEV_DIS),/* flags - default is disabled */
	} ;


	/* IOT routine */

int32 pit_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	int32 iodata = IObus ;

	IO_TRACE_INST( TRC_PIT_INST, TRC_PIT_FP )
	if (code == ioDIA)				/* DIA */
		{ iodata = pit_counter; }
	else if (code == ioDOA) {			/* DOA */
		pit_initial = AC;			/* Load Counter */
		if (pit_fixed == 0)
			{ sim_rtcn_init(pit_time,1) ; }	/* init calibr */
		}
	IO_TRACE_RETURN_AC( TRC_PIT_INST, TRC_PIT_FP )
	switch (pulse) 					/* decode IR<8:9> */
		{
	    case iopS:					/* start */
		pit_counter = pit_initial;		/* Set the counter */
		DEV_SET_BUSY( INT_PIT ) ;		/* set   busy    */
		DEV_CLR_DONE( INT_PIT ) ;		/* clear done    */
		DEV_UPDATE_INTR ;        		/* update ints   */
		if (! sim_is_active (&pit_unit))	/* not running? */
			sim_activate (&pit_unit,		/* activate */
				(pit_fixed) ? pit_fixed
					    : sim_rtcn_init (pit_time, 1));	/* init calibr */
		break;

	    case iopC:					/* clear */
		DEV_CLR_BUSY( INT_PIT ) ;		/* clear busy    */
		DEV_CLR_DONE( INT_PIT ) ;		/* clear done    */
		DEV_UPDATE_INTR ;        		/* update ints   */
		sim_cancel (&pit_unit);			/* deactivate unit */
		break;
		}					/* end switch */
	IO_TRACE_RESULT( TRC_PIT_INST, TRC_PIT_FP, iodata )
	return ( iodata ) ;  
	}


	/* Unit service */

t_stat pit_svc (UNIT *uptr)
	{
	int32	t;

	t = (pit_fixed)
		? pit_fixed
		: sim_rtcn_calb (pit_tps, 1) ;		/* calibrate delay */
	pit_poll = t / (-pit_adj);     			/* adjust poll */
	sim_activate (&pit_unit, t);   			/* reactivate unit */
	if (DEV_IS_BUSY(INT_PIT))			/* only count and possibly interrupt */
		{					/* if BUSY is set */
		pit_counter = (++pit_counter & 0xFFFF);	/* Increment counter */
		if (pit_counter == 0) {  		/* Has counter reached limit ? */
			DEV_CLR_BUSY( INT_PIT ) ;	/* clear busy    */
			DEV_SET_DONE( INT_PIT ) ;	/* set   done    */
			DEV_UPDATE_INTR ;        	/* update ints    */
			if (TRC_PIT_INTRP)
				{ fprintf( TRC_PIT_FP, "$" ) ; fflush( TRC_PIT_FP ) ; }
			}
		}
	return ( SCPE_OK ) ;
	}


	/* Reset routine */

t_stat pit_reset (DEVICE *dptr)
	{
	DEV_CLR_BUSY( INT_PIT ) ;			/* clear busy    */
	DEV_CLR_DONE( INT_PIT ) ;			/* clear done    */
	DEV_UPDATE_INTR ;        			/* update ints   */
	sim_cancel (&pit_unit);				/* deactivate unit */
	pit_counter = 0;                 		/* clear counter */
	pit_poll    = pit_time;             		/* poll is default */
	return ( SCPE_OK ) ;
	}


/************************************************************************/
/*                           end of NOVA_PIT.C                          */
/************************************************************************/
