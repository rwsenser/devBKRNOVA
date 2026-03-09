/************************************************************************/
/*                                                                      */
/*                           N O V A _ C L K . C                        */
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

/* nova_clk.c: NOVA real-time clock simulator

   Copyright (c) 1993-2008, Robert M. Supnik

   Permission is hereby granted, free of charge, to any person obtaining a
   copy of this software and associated documentation files (the "Software"),
   to deal in the Software without restriction, including without limitation
   the rights to use, copy, modify, merge, publish, distribute, sublicense,
   and/or sell copies of the Software, and to permit persons to whom the
   Software is furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included in
   all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
   ROBERT M SUPNIK BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   Except as contained in this notice, the name of Robert M Supnik shall not be
   used in advertising or otherwise to promote the sale, use or other dealings
   in this Software without prior written authorization from Robert M Supnik.

   clk          real-time clock

chg	- DEV_DG_REG_DEF used for common DG register def.
chg	- DEV_DIB_DEF used for DIB def.

   04-Jul-07    BKR     DEV_SET/CLR macros now used,
                        changed CLK name to RTC for DG compatiblity,
                        device may now bw DISABLED
			added MIPS information skeleton
   01-Mar-03    RMS     Added SET/SHOW CLK FREQ support
   03-Oct-02    RMS     Added DIB
   17-Sep-01    RMS     Added terminal multiplexor support
   17-Mar-01    RMS     Moved function prototype
   05-Mar-01    RMS     Added clock calibration
   24-Sep-97    RMS     Fixed bug in unit service (Charles Owen)


Notes:
	-  selected freq: 0 = AC line frequency (50 or 60 Hz), 1 = 10 Hz, 2 = 100 Hz, 3 = 1000 Hz.
	- IORST clears frequency register to 0 (AC line frequency).
	- RTC can not be disabled if MIPS function is active ('clk_mips_secs' is != 0).
	- 'tmxr_poll' is updated by this code; ~ 50 - 60 Hz clock is its desired baseline
	- '__SIMH_37__' must be defined if compiling for SimH rev. 3.7.
*/

#define	_NOVA_CLK_C_

#include "nova_defs.h"
#include "nova_cpu.h"



#if	defined(WIN32) || defined(_WIN32)
							/*----------------------*/
							/*        Windows	*/
							/*----------------------*/
if	(SIM_MAJOR == 3)
#include <windows.h>					/* for Supnik SimH rev 3 */
#endif

#define	UPDATE_MIPS_DISPLAY( tmp )	{ SetConsoleTitle( tmp ) ; }

#else
							/*----------------------*/
							/*	   U*IX		*/
							/*----------------------*/

#define	UPDATE_MIPS_DISPLAY( tmp )	{ printf( "\033]2;%s      \007", tmp ) ; fflush( stdout ) ; }
						/* Note: trailing \007 is required to force text to window title bar */
#endif	/*  WIN32 || _WIN32  */

#include "sim_rev.h"

#include "nova_defs.h"

#include <time.h>

extern	char *	cpu_name ;				/* current CPU model (in 'nova_cpu.c') */

int32	clk_sel	    = 0 ;				/* selected freq: 0 = line, 1 = 10 Hz, 2 = 100 Hz, 3 = 1000 Hz */
int32	clk_time[4] = { 16000, 100000, 10000, 1000 } ;	/* freq table */
int32	clk_tps[4]  = { 60, 10, 100, 1000 } ;		/* ticks per sec */
int32	clk_adj[4]  = { 1, -5, 2, 20 } ;		/* tmxr adjust */
int32	tmxr_poll   = 16000 ;				/* tmxr poll */

int32	clk_mips_secs	= 0 ;
time_t	clk_last_sec	= 0 ;
int32	clk_last_mips	= 0 ;
t_int64	clk_last_insts	= 0 ;


int32	clk_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC);
t_stat	clk_svc		(UNIT * unitp);
t_stat	clk_reset	(DEVICE * devp);
t_stat	clk_set_freq	(UNIT * unitp, int32 val, CONST char * cptr, void * desc);
t_stat	clk_show_freq	(FILE * st, UNIT * unitp, int32 val, CONST void * desc);
t_stat	clk_set_secs	(UNIT * unitp, int32 val, CONST char * cptr, void * desc) ;
t_stat	clk_show_secs	(FILE * st, UNIT * unitp, int32 val, CONST void * desc) ;



/* CLK data structures
**
**   clk_dev	CLK device descriptor
**   clk_ctx	CLK "context" block device information block
**   clk_unit	CLK unit descriptor
**   clk_mod	CLK modifier list
**   clk_reg	CLK register list
*/


DEV_DIB_DEF( clk_ctx, DEV_CLK, DG_MSK_BIT_CLK, INT_CLK, clk_instr )


UNIT clk_unit =
	{
	  UDATA (&clk_svc, UNIT_DISABLE, 0)
	} ;


REG clk_reg[] = 
	{
	DEV_DG_REG_DEF( clk_ctx, INT_V_CLK )

	{ ORDATAD ( RATE    , clk_sel         ,  2, "RTC rate (0 = line, 1 = 10 Hz, 2 = 100 Hz, 3 = 1000 Hz)" ) },

	{ DRDATA ( TIME0  , clk_time[0]  , 24), REG_NZ + PV_LEFT },
	{ DRDATA ( TIME1  , clk_time[1]  , 24), REG_NZ + PV_LEFT },
	{ DRDATA ( TIME2  , clk_time[2]  , 24), REG_NZ + PV_LEFT },
	{ DRDATA ( TIME3  , clk_time[3]  , 24), REG_NZ + PV_LEFT },
	{ DRDATA ( TPS0   , clk_tps[0]   ,  6), PV_LEFT + REG_HRO },
	{ DRDATA ( MIPSSEC, clk_mips_secs, 32), PV_LEFT },
	{ DRDATA ( MIPS   , clk_last_mips, 32), PV_LEFT },
	{ NULL }
	} ;


MTAB clk_mod[] =
	{
	{ (MTAB_XTD | MTAB_VDV), 50, NULL  , "50HZ", &clk_set_freq, NULL          , NULL },
	{ (MTAB_XTD | MTAB_VDV), 60, NULL  , "60HZ", &clk_set_freq, NULL          , NULL },
	{ (MTAB_XTD | MTAB_VDV),  0, "LINE", NULL  , NULL         , &clk_show_freq, NULL },
	{ (MTAB_XTD | MTAB_VDV /*### | MTAB_VALR */), 0, "display MIPS", "MIPSSEC", &clk_set_secs, &clk_show_secs },
	{ 0 }
	} ;


DEVICE clk_dev =
	{
	"RTC", &clk_unit, clk_reg, clk_mod,
	1, 0, 0, 0, 0, 0,
	NULL, NULL, &clk_reset,
	NULL, NULL, NULL,
	&clk_ctx, DEV_DISABLE
	} ;



	/* IOT routine */

int32 clk_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	if (code == ioDOA)
		{ 						/* DOA */
		clk_sel = AC & 3 ; 				/* save select */
		sim_rtc_init( clk_time[clk_sel] ) ;		/* init calibr */
		}
	
	switch (pulse)						/* decode IR<8:9> */
		{
	case iopS:						/* start */
		DEV_SET_BUSY( INT_CLK ) ;
		DEV_CLR_DONE( INT_CLK ) ;
		DEV_UPDATE_INTR ;
		if (! sim_is_active(&clk_unit))			/* not running? */
			{
			sim_activate (
				&clk_unit,			/* activate */
				sim_rtc_init(clk_time[clk_sel]) /* init calibr */
				) ;
			}
		break;
	
	case iopC:   						/* clear */
		DEV_CLR_BUSY( INT_CLK ) ;
		DEV_CLR_DONE( INT_CLK ) ;
		DEV_UPDATE_INTR ;
		if (0 == clk_mips_secs)				/* MIPS display active? */
			{ sim_cancel( &clk_unit ) ; }		/* no  - cancel clock */
		else if (! sim_is_active(&clk_unit))		/* yes - RTC not running? */
			{
			sim_activate (
				&clk_unit,			/* yup - activate it */
				sim_rtc_init (clk_time[clk_sel])) ; /* init calibr */
			}
		break;
		}						/* end switch */
	
	return ( 0 ) ;
	}


int clk_show_mips (int32 secs, t_int64 count)
	{
	char	tmp[ 250 ] ;
	int	m ;
	int	t ;
	long	a ;
	long	clk_ips ;

	clk_ips = (long) (count / ((secs)? secs : 1)) ;
	m = (int) (clk_ips / 1000000L) ;
	a = (long) (clk_ips - (((long) m) * 1000000L)) ;
	t = (int) (a / 1000L) ;
	sprintf(
		tmp,
		"SimH [rev %d.%d-%d]   %s  (%02d.%02d.%02d)    MIPS: %d.%03d ",
		SIM_MAJOR, SIM_MINOR, SIM_PATCH,
		cpu_name,
		NOVA_REV_MAJOR, NOVA_REV_MINOR, NOVA_REV_STEP,
		m,
		t
		) ;
	clk_last_mips = (m * 1000) + t ;			/*  save for posterity  */
	UPDATE_MIPS_DISPLAY( tmp )
	return ( 0 ) ;
	}


	/* Unit service */

t_stat clk_svc (UNIT * unitp)
	{
	int32 t;
	
  	if (DEV_IS_BUSY(INT_CLK))
		{
		DEV_CLR_BUSY( INT_CLK ) ;
		DEV_SET_DONE( INT_CLK ) ;
		DEV_UPDATE_INTR ;
		}
	t = sim_rtc_calb (clk_tps[clk_sel]);			/* calibrate delay */
	sim_activate_after (unitp, 1000000/clk_tps[clk_sel]) ;	/* reactivate unit */
	if (clk_adj[clk_sel] > 0)				/* clk >= 60Hz? */
		{ tmxr_poll = t * clk_adj[clk_sel] ; }		/* poll is longer */
	else
		{ tmxr_poll = t / (-clk_adj[clk_sel]) ;	}	/* poll is shorter */
	
	/*  check for MIPS calculation and display  */
	
	if (clk_mips_secs)
		{
		time_t	secs ;
	
		secs = time( NULL ) ;	/*  get our current time  */
		if (secs >= (time_t)(clk_last_sec + (time_t)clk_mips_secs))
			{
			t_int64	t ;

			if ((t=(totalInsts - clk_last_insts)))
				{ clk_show_mips( (int32)(secs - clk_last_sec), t ) ; }
			clk_last_sec   = secs ;  /* or 'time(NULL)' if debugging */
			clk_last_insts = totalInsts ;
			}
		}
	return ( SCPE_OK ) ;
	}


	/* Reset routine */

t_stat clk_reset (DEVICE * devp)
	{
	sim_register_clock_unit (&clk_unit);			/* declare clock unit */
	clk_sel = 0;
	DEV_CLR_BUSY( INT_CLK ) ;
	DEV_CLR_DONE( INT_CLK ) ;
	DEV_UPDATE_INTR ;
	
	// sim_cancel (&clk_unit);				/* deactivate unit */
	if (! (clk_mips_secs))
		{ sim_cancel( &clk_unit ) ; }
	else if (! sim_is_active (&clk_unit))			/* not running? */
		{
		sim_activate
			(
			&clk_unit,				/* activate */
			sim_rtc_init (clk_time[clk_sel])	/* init calibr */
			) ;
		}
	tmxr_poll = clk_time[0] ;				/* poll is default */
	return ( SCPE_OK ) ;
	}


	/* Set line frequency */

t_stat clk_set_freq (UNIT * unitp, int32 val, CONST char *cptr, void *desc)
	{
	if (cptr)
		{ return ( SCPE_ARG ) ; }
	if ((val != 50) && (val != 60))
		{ return ( SCPE_IERR ) ; }
	clk_tps[0] = val;
	return ( SCPE_OK ) ;
	}


	/* Show line frequency */

t_stat clk_show_freq (FILE *st, UNIT * unitp, int32 val, CONST void *desc)
	{
	fprintf( st, (clk_tps[0] == 50)? "50Hz": "60Hz" ) ;
	return ( SCPE_OK ) ;
	}


	/* set MIPS display interval value */

t_stat clk_set_secs (UNIT * unitp, int32 val, CONST char * cptr, void * desc)
	{
	int32	v ;
	t_stat	r ;

	if (cptr == NULL)
		{ return ( SCPE_ARG ) ; }
	v = (int32) get_uint( cptr, 10, 61, &r ) ;
	if ((r != SCPE_OK) || (v < 0) || (v > 60))
		{ return ( SCPE_ARG ) ; }
	clk_mips_secs = v ;
	return ( SCPE_OK ) ;
	}


	/* show MIPS display interval value */

t_stat clk_show_secs (FILE *st, UNIT * unitp, int32 val, CONST void *desc)
	{
	fprintf( st, "MIPS: " ) ;
	if (clk_mips_secs == 0)
		{ fprintf( st, "disabled " ) ; }
	else
		{ fprintf( st, "%d second%s ", clk_mips_secs, ((clk_mips_secs > 1) ? "s" : "") ) ; }
	return ( SCPE_OK ) ;
	}


/************************************************************************/
/*                           end of NOVA_CLK.C                          */
/************************************************************************/
