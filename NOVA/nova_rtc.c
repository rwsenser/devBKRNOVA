/************************************************************************/
/*                                                                      */
/*                           N O V A _ R T C . C                        */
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

/* nova_rtc.c: NOVA real-time clock simulator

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

   rtc          real-time clock


int	SIM_MAJOR test replaces __SIMH_3__ macro use
enh	rtc_deb_freq feature added
int	new_rtc skeleton code
enh	rtc_fixed added for fixed-event clock rates for diagnostics

chg	simplified MIPS display text string
------------
00.00.07
chg	default MIPSEC changed from 0 to 5 [seconds]
chg	DIA/DIB/DIC now return (global, machine-dependent) IObus value
	(undriven I/O bus value)
int	changed instruction switch statement to simpler if construct
int	rtc_dib ---> rtc_ctix.
chg	DIA/DIB/DIC now return global I/O Bus value.
int	clk module renamed to rtc to better conform to Data General standards
int	local procedures given static attribute
chg	DEV_DG_REG_DEF used for common DG register def.
chg	DEV_DIB_DEF used for DIB def.

   04-Jul-07    BKR	DEV_SET/CLR macros now used,
                        changed CLK name to RTC for DG compatiblity,
                        device may now bw DISABLED
			added MIPS information skeleton
   01-Mar-03    RMS     Added SET/SHOW CLK FREQ support
   03-Oct-02    RMS     Added DIB
   17-Sep-01    RMS     Added terminal multiplexor support
   17-Mar-01    RMS     Moved function prototype
   05-Mar-01    RMS     Added clock calibration
   24-Sep-97    RMS     Fixed bug in unit service (Charles Owen)


WARNING:
	-external value 'tmxr_poll' modified by this code.

Notes:
	- selected freq: 0 = AC line frequency (50 or 60 Hz), 1 = 10 Hz, 2 = 100 Hz, 3 = 1000 Hz.
	- IORST clears frequency register to 0 (AC line frequency).
	- RTC can not be disabled if MIPS function is active ('rtc_mips_secs' is != 0).
	- 'tmxr_poll' is updated by this code; ~ 50 - 60 Hz clock is its desired baseline
	- '__SIMH_37__' must be defined if compiling for SimH rev. 3.7.

To do:
	- MIPS display text override(?)
	- better MIPS register value (KIPS? actual IPS?)
*/

#define	_NOVA_CLK_C_

#include "nova_defs.h"

#include "nova_cpu.h"


#if	defined(WIN32) || defined(_WIN32)
							/*----------------------*/
							/*        Windows	*/
							/*----------------------*/
#if	(SIM_MAJOR == 3)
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


#define	TRC_RTC_INST		(rtc_trace & (1 << 0))
#define	TRC_RTC_REQUEST		(rtc_trace & (1 << 1))
#define	TRC_RTC_TICK		(rtc_trace & (1 << 2))

#define	TRC_RTC_FP		stderr


extern	char *	cpu_name ;				/* current CPU model (in 'nova_cpu.c') */

static	int32	rtc_sel		= 0 ;				/* selected freq: 0 = line, 1 = 10 Hz, 2 = 100 Hz, 3 = 1000 Hz */
static	int32	rtc_time[4]	= { 16000, 100000, 10000, 1000 } ; /* freq table */
static	int32	rtc_tps [4]	= {    60,     10,   100, 1000 } ; /* ticks per sec */
static	int32	rtc_adj [4]	= {     1,     -5,     2,   20 } ; /* tmxr adjust (SimH extern timing code) */
/*--*/	int32	tmxr_poll	= 16000 ;			/* tmxr poll      (SimH extern timing code) */

static	int32	rtc_mips_secs	= 5 ;				/* seconds between MIPS display update: default 5 seconds */
static	time_t	rtc_last_sec	= 0 ;
static	int32	rtc_last_mips	= 0 ;
static	uint64	rtc_last_insts	= 0 ;
static	int32	rtc_fixed	= 0 ;				/* fixed # events between RTC ticks */
								/* (for diagnostics/debugging)  */
static	int32	rtc_trace	= 0 ;				/* instruction debug/trace flag */
static	int32	rtc_deb_freq	= -1 ;				/* debug: override RTC rate */


static	int32	rtc_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC);
static	t_stat	rtc_svc		(UNIT * unitp);
static	t_stat	rtc_reset	(DEVICE * devp);
static	t_stat	rtc_set_freq	(UNIT * unitp, int32 val, CONST char * cptr, void * desc);
static	t_stat	rtc_show_freq	(FILE * st, UNIT * unitp, int32 val, CONST void * desc);
static	t_stat	rtc_set_secs	(UNIT * unitp, int32 val, CONST char * cptr, void * desc) ;
static	t_stat	rtc_show_secs	(FILE * st, UNIT * unitp, int32 val, CONST void * desc) ;



/* CLK data structures
**
**	rtc_dev		CLK device descriptor
**	rtc_ctx		CLK device information (context) block 
**	rtc_unit	CLK unit descriptor
**	rtc_mod		CLK modifier list
**	rtc_reg		CLK register list
*/


DEV_DIB_DEF( rtc_ctx, DEV_CLK, DG_MSK_BIT_CLK, INT_CLK, rtc_instr )


UNIT rtc_unit =
	{
	UDATA (&rtc_svc, UNIT_DISABLE, 0)
	} ;


REG rtc_reg[] = 
	{
	DEV_DG_REG_DEF( rtc_ctx, INT_V_CLK )

	{ ORDATAD( RATE  , rtc_sel      ,  2  , "RTC rate (0 = line, 1 = 10 Hz, 2 = 100 Hz, 3 = 1000 Hz)" ) },
	{ DRDATA ( TIME0 , rtc_time[0]  , 24 ), REG_NZ + PV_LEFT },
	{ DRDATA ( TIME1 , rtc_time[1]  , 24 ), REG_NZ + PV_LEFT },
	{ DRDATA ( TIME2 , rtc_time[2]  , 24 ), REG_NZ + PV_LEFT },
	{ DRDATA ( TIME3 , rtc_time[3]  , 24 ), REG_NZ + PV_LEFT },
	{ DRDATA ( TPS0  , rtc_tps[0]   ,  6 ), PV_LEFT + REG_HRO },
	{ DRDATA ( MIPSEC, rtc_mips_secs, 32 ), PV_LEFT },
	{ DRDATA ( IPSEC , rtc_last_mips, 32 ), PV_LEFT },
	{ DRDATA ( FIXED , rtc_fixed    , 32 ), PV_LEFT },
	{ DRDATA ( DEBFRQ, rtc_deb_freq , 32 ), PV_LEFT },
	{ DRDATA ( TRACE , rtc_trace    , 32 ), PV_LEFT },
	{ NULL }
	} ;


MTAB rtc_mod[] =
	{
	{ (MTAB_XTD | MTAB_VDV), 50, NULL  , "50HZ", &rtc_set_freq, NULL          , NULL },
	{ (MTAB_XTD | MTAB_VDV), 60, NULL  , "60HZ", &rtc_set_freq, NULL          , NULL },
	{ (MTAB_XTD | MTAB_VDV),  0, "LINE", NULL  , NULL         , &rtc_show_freq, NULL },
	{ (MTAB_XTD | MTAB_VDV /*### | MTAB_VALR */), 0, "display MIPS", "MIPSSEC", &rtc_set_secs, &rtc_show_secs },
	{ 0 }
	} ;


DEVICE rtc_dev =
	{
	"RTC",			/* device name */
	&rtc_unit,		/* device unit table pointer */
	rtc_reg,		/* device registers */
	rtc_mod,		/* device modifiers */
	1,			/* number of units */
	0,			/* address radix */
	0,			/* address width */
	0,			/* address increment */
	0,			/* data radix */
	0,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	&rtc_reset,		/* reset   routine */
	NULL,			/* boot    routine */
	NULL,			/* attach  routine */
	NULL,			/* detach  routine */
	&rtc_ctx,		/* 'context' pointer */
	(DEV_DISABLE | DEV_DIS)	/* flags - default disabled */
	} ;


	/*--------------------------------------------------------------*/
	/*			   rtc_instruction			*/
	/*--------------------------------------------------------------*/

static int32 rtc_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	IO_TRACE_INST( TRC_RTC_INST, TRC_RTC_FP )
	if ((code == ioDIA) || (code == ioDIB) || (code == ioDIC))
		{ AC = IObus ; }			/* DIA/DIB/DIC - only I/O bus noise returned! */
	else if (code == ioDOA)
		{ 					/* DOA */
		rtc_sel = (rtc_deb_freq >= 0)
				? rtc_deb_freq		/* debug probably, fixed RTC frequency */
				: AC ;			/* set standard RTC frequency rate */
		rtc_sel &= 3 ;				/* (insure value is in range) */
		sim_rtc_init( rtc_time[rtc_sel] ) ;	/* init calibr */
		}
	IO_TRACE_RETURN_AC( TRC_RTC_INST, TRC_RTC_FP )
	/* check for STRT or CLR pulse... */
	if (pulse == iopS)
		{					/* start */
		/* UPDATE_BUSY_DONE_INTR( 1, 0 ) ? */
		DEV_SET_BUSY( INT_CLK ) ;
		DEV_CLR_DONE( INT_CLK ) ;
		DEV_UPDATE_INTR ;
		if (rtc_trace & TRC_RTC_TICK)
			{ printf( "*" ) ; fflush( stdout ) ; }
		if (! sim_is_active(&rtc_unit))		/* not running? */
			{
			sim_activate
				(
				&rtc_unit,		/* activate */
//%%%				sim_rtc_init(rtc_time[rtc_sel]) /* init calibr */
				(rtc_fixed != 0)
					? rtc_fixed	/* fixed # events/clock tick */
					: sim_rtc_init(rtc_time[rtc_sel]) /* real clock init calibr */
				) ;
			}
		// trace here...
		}
	else if (pulse == iopC)
		{					/* clear */
		/* UPDATE_BUSY_DONE_INTR( 0, 0 ) ? */
		DEV_CLR_BUSY( INT_CLK ) ;
		DEV_CLR_DONE( INT_CLK ) ;
		DEV_UPDATE_INTR ;
		if (0 == rtc_mips_secs)			/* MIPS display active? */
			{ sim_cancel( &rtc_unit ) ; }	/* no  - cancel clock */
		else if (! sim_is_active(&rtc_unit))	/* yes - RTC not running? */
			{
			sim_activate
				(
				&rtc_unit,		/* yup - activate it */
//%%%				sim_rtc_init (rtc_time[rtc_sel]) /* init calibr */
				(rtc_fixed != 0)
					? rtc_fixed	/* fixed # events/clock tick */
					: sim_rtc_init(rtc_time[rtc_sel]) /* real clock init calibr */
				) ;
			}
		}					/* end switch */
	IO_TRACE_RESULT( TRC_RTC_INST, TRC_RTC_FP, SCPE_OK )
	return ( 0 ) ;
	}


	/*
	** SimH revision:
	**	SIM_MAJOR
	**	SIM_MINOR
	**	SIM_PATCH
	**
	** CPU name
	** Emulator version number
	**	NOVA_REV_MAJOR
	**	NOVA_REV_MINOR
	**	NOVA_REV_STEP
	** MIPS
	**	MIPS
	**	KIPS
	**
	**	IPS
	*/

/*
init target string
for each input character
  if special character
	lookup special char in table
	if not found
		copy character(s)
	else
		sprintf corresponding  value
  else
	copy to target
*/


static	char *	rtc_mips_format	= "%s  [%02d.%02d.%02d]    MIPS: %d.%03d " ;
	//###	"SimH [rev %d.%d-%d]   %s  (%02d.%02d.%02d)    MIPS: %d.%03d ",
	//###	SIM_MAJOR, SIM_MINOR, SIM_PATCH,



	/*--------------------------------------------------------------*/
	/*			   rtc_show_mips			*/
	/*--------------------------------------------------------------*/

static void rtc_show_mips (int32 secs, uint64 count)
	{
	char	tmp[ 250 ] ;
	int	m ;
	int	t ;
	long	a ;
	long	rtc_ips ;

	if (rtc_mips_secs) //### rtc_last_mips)
		{
		rtc_ips	= (long) (count / ((secs)? secs : 1)) ;
		m	= (int)  (rtc_ips / 1000000L) ;
		a	= (long) (rtc_ips - (((long) m) * 1000000L)) ;
		t	= (int)  (a / 1000L) ;
		sprintf(
			tmp,
			rtc_mips_format,
			cpu_name,
			NOVA_REV_MAJOR, NOVA_REV_MINOR, NOVA_REV_STEP,
			m,
			t
			) ;
		rtc_last_mips = rtc_ips ; //### (m * 1000) + t ;		/*  save for posterity  */
		UPDATE_MIPS_DISPLAY( tmp )
		}
	}


	/*--------------------------------------------------------------*/
	/*			   	rtc_svc				*/
	/*--------------------------------------------------------------*/

static t_stat rtc_svc (UNIT * unitp)
	{
	int32 t;
	
	/* Unit service */

  	if (DEV_IS_BUSY(INT_CLK))
		{
		DEV_CLR_BUSY( INT_CLK ) ;
		DEV_SET_DONE( INT_CLK ) ;
		DEV_UPDATE_INTR ;
		}
//%%%
	if (rtc_fixed != 0)
		{
		sim_activate_after(unitp, rtc_fixed) ;	/* fixed # events/clock tick */
		}
	else
		{
		t = sim_rtc_calb (rtc_tps[rtc_sel]) ;			/* calibrate delay */
		sim_activate_after (unitp, 1000000/rtc_tps[rtc_sel]) ;	/* reactivate unit */
		tmxr_poll = (rtc_adj[rtc_sel] > 0)			/* rtc >= 60Hz? */
			? t *   rtc_adj[rtc_sel]		/* poll is longer */
			: t / (-rtc_adj[rtc_sel]) ;		/* poll is shorter */
		}

	/*  check for MIPS calculation and display  */
	
	if (rtc_mips_secs)
		{
		time_t		secs ;
		uint64		t ;
	
		secs = time( NULL ) ;	/*  get our current time  */
		if (secs >= (time_t)(rtc_last_sec + (time_t)rtc_mips_secs))
			{
			if ((t=(totalInsts - rtc_last_insts)))
				{ rtc_show_mips( (int32)(secs - rtc_last_sec), t ) ; }
			rtc_last_sec   = secs ;  /* or 'time(NULL)' if debugging */
			rtc_last_insts = totalInsts ;
			}
		}
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			   	rtc_reset			*/
	/*--------------------------------------------------------------*/

static t_stat rtc_reset (DEVICE * devp)
	{
	sim_register_clock_unit (&rtc_unit);			/* declare clock unit */
	rtc_sel = 0;
	DEV_CLR_BUSY( INT_CLK ) ;
	DEV_CLR_DONE( INT_CLK ) ;
	DEV_UPDATE_INTR ;
	
	// sim_cancel (&rtc_unit);				/* deactivate unit */
	if (! (rtc_mips_secs))
		{ sim_cancel( &rtc_unit ) ; }
	else if (! sim_is_active (&rtc_unit))			/* not running? */
		{
		sim_activate
			(
			&rtc_unit,				/* activate */
//%%%			sim_rtc_init (rtc_time[rtc_sel])	/* init calibr */
			(rtc_fixed != 0)
				? rtc_fixed	/* fixed # events/clock tick */
				: sim_rtc_init(rtc_time[rtc_sel]) /* real clock init calibr */
			) ;
		}
	tmxr_poll = rtc_time[0] ;				/* poll is default */
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			   	rtc_set_freq			*/
	/*--------------------------------------------------------------*/
	/* Set line frequency */

static t_stat rtc_set_freq (UNIT * unitp, int32 val, CONST char * cptr, void * desc)
	{
	if (cptr)		{ return ( SCPE_ARG ) ; }
	if ((val != 50) && (val != 60))
		{ return ( SCPE_IERR ) ; }
	rtc_tps[0] = val ;
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			   rtc_show_freq			*/
	/*--------------------------------------------------------------*/

static t_stat rtc_show_freq (FILE * st, UNIT * unitp, int32 val, CONST void * desc)
	{
	/* Show line frequency */

	fprintf( st, (rtc_tps[0] == 50)? "50Hz": "60Hz" ) ;
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			   rtc_set_secs				*/
	/*--------------------------------------------------------------*/

static t_stat rtc_set_secs (UNIT * unitp, int32 val, CONST char * cptr, void * desc)
	{
	int32	v ;
	t_stat	r ;

	/* set MIPS display interval value */

	if (cptr == NULL)
		{ return ( SCPE_ARG ) ; }
	v = (int32) get_uint( cptr, 10, 61, &r ) ;
	if ( (r != SCPE_OK) || (v < 0) || (v > 60) )
		{ return ( SCPE_ARG ) ; }
	rtc_mips_secs = v ;
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    rtc_show_secs			*/
	/*--------------------------------------------------------------*/

static t_stat rtc_show_secs (FILE * st, UNIT * unitp, int32 val, CONST void * desc)
	{
	/* show MIPS display interval value */

	fprintf( st, "MIPS: " ) ;
	if (rtc_mips_secs == 0)
		{ fprintf( st, "disabled " ) ; }
	else
		{ fprintf( st, "%d second%s ", rtc_mips_secs, ((rtc_mips_secs > 1) ? "s" : "") ) ; }
	return ( SCPE_OK ) ;
	}


/************************************************************************/
/*                           end of NOVA_RTC.C                          */
/************************************************************************/
