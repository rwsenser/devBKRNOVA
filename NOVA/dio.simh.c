/************************************************************************/
/*									*/
/*				  D I O . C				*/
/*									*/
/************************************************************************/
/*									*/
/*	  Copyright (C) 2000-2022  Wild Hare Computer Systems, Inc.	*/
/*			All rights reserved worldwide			*/
/*									*/
/*	These coded instructions,  statements and  computer programs	*/
/*	contain  unpublished proprietary  information of  Wild Hare,	*/
/*	and are protected by United States of America Copyright Law.	*/
/*	They may NOT be  disclosed  to  third parties, or copied, or	*/
/*	duplicated in any form, in whole or part,  without the prior	*/
/*	written consent of Wild Hare Computer Systems, Inc.		*/
/*									*/
/************************************************************************/


	/*==============================================================*/
	/*			     SimH version			*/
	/*==============================================================*/

#define	_DIO_C_

//$$$ #define		_WH_DIO_	/* force DIO support for now */

#include "whtypes.h"		/* updated Wild Hare cross-platform definitions */

#include "nova_defs.h"

#include "nova_char.h"		/* for TRACE and possibly other unit definitions */

#include "dio.simh.h"
#include "regen.new.h"

#include "nova_map.h"		/* Huh - was not included previously? */
#include "nova_cpu.h"		/* [ditto] */


/*
- added trace call to funtions a dio_msg() for support;

	trace as macro(?)
	set masks as macros rather than procedures(?)

To do:
- keep DOx/DIx registers per device (or is event queue sufficient?)
- simplify dio_instr()
- DCH stat's (64-bit)
- other stat's (64-bit)
- what to do about dio_init() and dio_term()?
- lower-level modules: regen.<c,h> and hw.<c,h>
- strnicmp() and stricmp() fix
- decide how to handle init and lower-level init 
- FIX set mask value routine - return separate parameter and status!

- ENABLE/DISABLE should activate device ++ and -- dio_active counter
- init regen module from init - maybe check on each dio_xxxx() invocation?
- test dio_active count before each DIO_xxx() action?
- change dio_count to 64 bits from 32 bits


Future:
- add dynamic BUSY, DONE and maybe other items to DIO device register info

Notes:
- add show history with # parameter should show only last # entries (or first # entries if negative?)
- negative numbers not allowed by SimH in show history
- min and max history values; range is arbitrary (0 - 10,000,000)
- added totalInstrs to event queue in addition to timeStamp
- added DEVNM to device state display
- TICK is current countdown value
- TOCK is countdown value
- added dio_stricmp()
- added uint64str()
- debug trace exists on per-device basis
- IOF is where CPU disables interrupts, i.e. when device interrupt hits CPU
- set masks tokens case insensitive
- commas terminate SimH parameters in event mask setting
- WARNING: SimH converts parameters to uppercase!!!
  we created our own stricmp to cover the bases
- commas terminate SimH parameters in event mask setting
- traceMask    determines which     events get put into history (default is everything)
- traceMaskPIO determines which PIO events get put into history (default to everything except SKPxx) 
- displayMask    determines which     events get displayed (default is everything)
- displayMaskPIO determines which PIO events get displayed (default is everything)
- set DIO_0xx EVENTMASK=<parameter> parameter does not allow spaces (?SimH SCP issue?)
- IOF is where CPU disables interrupts, i.e. when device interrupt hits CPU
- add DIO_INTEN() and DIO_INTDS() back in for tracing purposes
- optimize DIO_EVENT macro
- set dio_0xx <mask>=<param> accepts number also
- init TSC base when first history display done (delays a second or so)
- SET DIO_0xx eventmask=PIO or -PIO controls instruction history


ARRRGGGGGG!  SimH deposit and examine register commands requires UPPERCASE text name in definition
	unconditionally!!!
ARRRGGGGGG!


show dio_0xx eventMask
show dio_0xx eventPIOmask

show dio_0xx displayMask
show dio_0xx displayPIOmask

set  dio_0xx eventMask={{'+'|'-'|'|'|'_'}<event_item>}...
set  dio_0xx eventPIOmask{{'+'|'-'|'|'|'_'}<PIO_item>}...

set  dio_0xx displayMask{{'+'|'-'|'|'|'_'}<event_item>}...
set  dio_0xx displayPIOmask{{'+'|'-'|'|'|'_'}<PIO_item>}...

set  dio_0xx history=<integer>  (0 = clear history, else 1 - 1000000)
show dio_0xx history[=<integer>]


dio_active
dio_tick
dio_tock

*/


#define	TRC_DIO_INST	(trace & (1u << 0))	/* trace all instructions */
#define	TRC_DIO_OUT	(trace & (1u << 1))
#define	TRC_DIO_IN	(trace & (1u << 2))

#define	TRC_DIO_FP	stderr

#define IO_RETURN( status, data )   (int32)(((status) << IOT_V_REASON) | ((data) & 0x0FFFF) )


//### static	int		dio_active	= 0 ;		/* DIO subsystem active? */


extern	t_int64	totalInsts ;			/* total number of instructions executed */

static	t_stat	dio_reset	( DEVICE * ) ;
static	t_stat	dio_boot	( int32 unitno, DEVICE * dptr ) ;




#define	DIO_TRACE( flag, msg )	dio_msg( flag, msg ) ;

#ifndef	TRUE

#define	FALSE		0		/* (if boolean values not defined) */
#define	TRUE		(! FALSE)	/* (perhaps should be in nova_defs.h)  */

#endif


		/*----------------------------------------------*/
		/*		      dio_msg			*/
		/*----------------------------------------------*/

	static int dio_msg( int flag, char * msg )
		{
		int		a ;

		a = 0 ;
		if ( (flag < 0) /*$$$ || DIO_TRACE(flag)) $$$*/ && (NULL != msg) )
			{ 
			printf( "\r\n\t\t\tDIO  %s \r\n", msg ) ;
			fflush( stdout ) ;
			}
		return ( a ) ;
		}

	/*==============================================================*/
	/*			    uint64str				*/
	/*==============================================================*/

char * uint64str( t_uint64 arg, int comma_kar )
	{
	static char		strbuff[ 30 ] ;
	char *			p ;
	int			comma_count ;

	/*--------------------------------------------------------------*/
	/*  Convert the specified 'arg'ument to an ASCII string.	*/
	/*  Comma (or other character) insertion is done by passing	*/
	/*  the desired separator character as 'comma_kar', or else	*/
	/*  pass a number <= 0 for no separator character insertion.	*/
	/*								*/
	/*  enter:	arg		number to convert		*/
	/*		comma_kar	character to use as delimiter,	*/
	/*				<= 0 for no delimiter.		*/
	/*								*/
	/*  return:	char *		char * to ASCII string in	*/
	/*				internal static buffer.		*/
	/*								*/
	/*  Warning:	static buffer used for returned string;		*/
	/*		is NOT thread-safe!				*/
	/*--------------------------------------------------------------*/

	comma_count = 3 ;
	p = &strbuff[ (sizeof(strbuff)-1) ] ;
	*p = '\0' ;
	do	{
		if ( comma_kar > 0 )
		    if ( ! (comma_count--) )
			{
			*(--p) = (char) comma_kar ;
			comma_count = 2 ;
			}
		*(--p)  = (char) ((arg % 10) + '0') ;
		arg /= 10 ;
		}
	    while ( (t_uint64) arg ) ;
	return ( (char *) p ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    dio_stricmp				*/
	/*--------------------------------------------------------------*/

static int dio_stricmp( CONST char * s1, CONST char * s2 )
	{
	register unsigned	t1, t2 ;

	/*--------------------------------------------------------------*/
	/* stricmp --	compare s1 with s2 without			*/
	/*		regard to case.  Returns:			*/
	/*			-1	s1 < s2				*/
	/*			 0	s1 = s2				*/
	/*			+1	s1 > s2				*/
	/*		Not needed for MS-DOS.				*/
	/*--------------------------------------------------------------*/

	if ( (s1 == NULL) || (s2 == NULL ) )
		{
		return ( -1 ) ;
		}
	do	{
		t1 = (unsigned)(*(s1++)) ;
		t2 = (unsigned)(*(s2++)) ;
		if ( isalpha( (int)t1 ) )
			{
			t1 = (unsigned)toupper( (int) t1 ) ;
			}
		if ( isalpha( (int)t2 ) )
			{
			t2 = (unsigned)toupper( (int) t2 ) ;
			}
		if ( t1 != t2 )
			{
			return( (int) (t1 - t2) ) ;  /*  not equal	*/
			}
		else if ( t1 == (unsigned)('\0') )
			{
			return( (int) 0 ) ;	/*  equal up to end of string	*/
			}
		}
	 while ( 1 ) ;
	}




typedef t_uint64	TimeStampType ;		/*  common time stamp data type	*/

static	TimeStampType	timingBase	= 1 ;		/* this gets updated by timeStampInit() */
							/* and only used by timeInterval(); */
							/* can be init'ed by timeInterval() */
							/* rather than in DIO_EVENT macro */
static	int		timeInited	= 0 ;		/* start out uninitialized */
static	int32		timeScale	= 1000000 ;	/* default time scale */

static void timeStampInit( void ) ;


		/*----------------------------------------------*/
		/*		    timeInterval		*/
		/*----------------------------------------------*/

static double timeInterval( TimeStampType start, TimeStampType end, int scale )
	{
	if (! timeInited )
		{ timeStampInit() ; }
	return ( (double)
		( (timingBase)
		  ? ((double) ((t_uint64) (end - start) * scale)) / (t_uint64) timingBase
		  : 0.0
		)
	       ) ;
	}


#if	defined(WIN32) || defined(_WIN32)

				/*==============================================*/
				/*			Windows			*/
				/*==============================================*/


		/*----------------------------------------------*/
		/*		     timeStamp			*/
		/*----------------------------------------------*/

static __declspec (naked) inline TimeStampType timeStamp( void )
	{
	__asm
		{
		rdtsc
		ret
		}
	}


		/*----------------------------------------------*/
		/*		    timeStampInit		*/
		/*----------------------------------------------*/

static void timeStampInit( void )
	{
	TimeStampType	start ;
	LARGE_INTEGER	QPtime ;
	LARGE_INTEGER	QPend ;
	LARGE_INTEGER	QPfreq ;

	QueryPerformanceFrequency( &QPfreq ) ;		/* get counts-per-second of the performance-counter; */
							/* will always succeed on Win XP or later... */
							/* (Note that we also test internally on Win NT and Win 2K!) */
	QueryPerformanceCounter( &QPtime ) ;		/* get current performance-counter value */
							/* will always succeed on Win XP or later but... */
	start = timeStamp();				/* get current counter value */
	QPtime.QuadPart += QPfreq.QuadPart ;		/* calculate counter value for 1 second from now */
	do	{
		QueryPerformanceCounter( &QPend ) ;	/* wait for approximately 1 second */
		}
	    while ( QPend.QuadPart < QPtime.QuadPart ) ;
	timingBase = timeStamp() - start ;		/* calculate counter ticks per 1 second */
	if ( ! (timingBase) )
		{
		/* Huh - zero count for one second? */
		}
	timeInited = 1 ;
	}

#else
				/*==============================================*/
				/*			 Linux			*/
				/*==============================================*/


		/*----------------------------------------------*/
		/*		     timeStamp			*/
		/*----------------------------------------------*/

static inline TimeStampType timeStamp( void )
	{
#ifdef	_NOT_YET_
	//###  for Linux x86?
	unsigned int	count_lo ;
	unsigned int	count_hi ;

	__asm__ volatile( "RDTSC" : "=a" (count_lo), "=d" (count_hi) ) ;
	return ( ((TimeStampType) count_hi << 32) | count_lo ) ;
#endif
	/* use this Linux generic code until we get smarter
	** (much, much smarter)
	*/
	static struct timespec	ts ;
	clock_gettime( CLOCK_MONOTONIC_RAW, &ts ) ;
	return ((TimeStampType)( ((TimeStampType)ts.tv_sec * (TimeStampType)1000000000) + (TimeStampType)ts.tv_nsec ) ) ;
	}


		/*----------------------------------------------*/
		/*		    timeStampInit		*/
		/*----------------------------------------------*/

void timeStampInit( void )
	{
	if ( ! timeInited )
		{
		struct timespec         t1 ;
		struct timespec         t2 ;
		uint64_t                start_tick ;
		uint64_t                stop_tick ;
		//$$$	unsigned long cpuMask;
		//$$$
		//$$$	cpuMask = 2; // bind to cpu 1
		//$$$	sched_setaffinity(0, sizeof(cpuMask), &cpuMask);

		clock_gettime( CLOCK_MONOTONIC_RAW, &t1 ) ; /* start at beginning of next second... */
		do      {
			clock_gettime( CLOCK_MONOTONIC_RAW, &t2 ) ;
			}
		    while ( t1.tv_sec == t2.tv_sec ) ;

		start_tick = timeStamp() ;		/* wait for one second... */
		do      {
			clock_gettime( CLOCK_MONOTONIC_RAW, &t1 ) ;
			}
		    while ( t1.tv_sec == t2.tv_sec ) ;
		timingBase = timeStamp() - start_tick ;	/* need to test/compensate for backward time */
		timeInited = 1 ;			/* set timingBase to # counter ticks per second */
		}
	}

#endif	/*  WIN32 || _WIN32  */




	/*--------------------------------------------------------------*/
	/*			DIO event queue	subsystem		*/
	/*--------------------------------------------------------------*/

		/*--------------------------------------*/
		/*		  DIO_entry		*/
		/*--------------------------------------*/

typedef struct
	{
	int		dEvent ;	/*  entry type (DIO_T_xxxx)	*/
	uint32		dAddress ;	/*  full address (up to 32 bits)*/
	uint16		dDatum ;	/*  16-bit data			*/
	TimeStampType	dTime ;		/*  event "time" stamp		*/
	t_uint64	dInsts ;	/*  instruction counter		*/
	}  DIO_entry ;


		/*--------------------------------------*/
		/*	DIO event trace mask bits	*/
		/*--------------------------------------*/

#define	DIO_T_IORST	 1	/*  0x00000002  */
#define	DIO_T_MSKO	 2	/*  0x00000004  */
#define	DIO_T_INTA	 3	/*  0x00000008  */
#define	DIO_T_INTR	 4	/*  0x00000010  */
#define	DIO_T_INTC	 5	/*  0x00000020  */
#define	DIO_T_DCHI	 6	/*  0x00000040  */
#define	DIO_T_DCHO	 7	/*  0x00000080  */
#define	DIO_T_DCHADD	 8	/*  0x00000100  */
#define	DIO_T_DCHINC	 9	/*  0x00000200  */
#define	DIO_T_DCHLMP	10	/*  0x00000400  */
#define DIO_T_PIO	11	/*  0x00000800  */
#define  DIO_T_PIO_BASE	100	/*  larger than non-PIO events mask bit range */
#define	DIO_T_INTEN	12	/*  0x00001000  */
#define	DIO_T_INTDS	13	/*  0x00002000  */
#define	DIO_T_ION	14	/*  0x00004000	*/
#define	DIO_T_IOF	15	/*  0x00008000	*/


#define	INIT_MASK	( (1u << DIO_T_IORST) | (1u << DIO_T_MSKO  ) | (1u << DIO_T_INTA  ) | (1u << DIO_T_INTR  ) | (1u << DIO_T_INTC    ) | (1u << DIO_T_DCHI )  \
			| (1u << DIO_T_DCHO ) | (1u << DIO_T_DCHADD) | (1u << DIO_T_DCHINC) | (1u << DIO_T_DCHLMP) | (1u << DIO_T_PIO     ) | (1u << DIO_T_INTEN) \
			| (1u << DIO_T_INTDS) | (1u << DIO_T_ION   ) | (1u << DIO_T_IOF   ) )	

#define	INIT_PIO_MASK	( \
			(1u <<  0) | (1u <<  1) | (1u <<  2) | (1u <<  3) | \
			(1u <<  4) | (1u <<  5) | (1u <<  6) | (1u <<  7) | \
			(1u <<  8) | (1u <<  9) | (1u << 10) | (1u << 11) | \
			(1u << 12) | (1u << 13) | (1u << 14) | (1u << 15) | \
			(1u << 16) | (1u << 17) | (1u << 18) | (1u << 19) | \
			(1u << 20) | (1u << 21) | (1u << 22) | (1u << 23) | \
			(1u << 24) | (1u << 25) | (1u << 26) | (1u << 27) | \
			(1u << 28) | (1u << 29) | \
			(1u << 30) | (1u << 31) )




						/*  DIO queue feature data	*/
static	int	dio_qCount	= 0 ;		/*  number of buffer entries	*/
static	int	dio_qNext	= 0 ;		/*  circular buffer 'next' ptr	*/
						/*  entry [0-(dio_qCount-1)]	*/
static	DIO_entry * dio_queue	= NULL ;	/*  pointer to buffer area	*/
static	int32	dio_queueMask	 = INIT_MASK;	/*  what to put in queue	*/
						/*  do not use -1 for "all"	*/
static	int32	dio_queueMaskPIO = INIT_PIO_MASK; /*  (default to everything except SKPxx) */
						/*  do not use -1 for "all"	*/
static	int32	dio_displayMask  = INIT_MASK ;	/*  what to print from queue	*/
						/*  do not use -1 for "all"	*/
static	int32	dio_displayMaskPIO = INIT_PIO_MASK ; /*  (default to everything)	*/
						/*  do not use -1 for "all"	*/


#define	DIO_HIST_MIN	       0
#define	DIO_HIST_MAX	10000000

						/*----------------------*/
						/*  Nova and Eclipse	*/
						/*----------------------*/

static	int32	dio_debug	= 0 ;

#define	DIO_DCH_WRITE_VALID( addr )	DMEM_WRITE_VALID( 0, addr )
#define	DIO_DCH_WRITE( addr, datum )	(DMEM_WRITE( addr ) = (S_word) datum)
#define	DIO_DCH_READ_VALID( addr )	DMEM_READ_VALID( 0, addr )
#define	DIO_DCH_READ( addr )		DMEM_READ( addr )
#define	DIO_DCH_LMAP( addr, datum )	/* <non-existant (should we display error?)>  */


#define	DIO_DEBUG( devp )	 (DEV_DEBUG(devp) & 0x0001)
#define	DIO_NONSKP( devp )	((DEV_DEBUG(devp) & 0x0002) && (((instr >> 8) & 0x007) != 7))
#define	DIO_DEBDCH		 (dio_debug & 0x0004)	/*  WARNING: this is the global flag rathter than
							 *	     device specific flag since DCH has no 'device';
							 *	     This is controled by global dio_debug variable!
							 */

#define	DIO_DEBUG_FP( devp )	(stderr)		/* (...until debug subsystem done)  */



	/*  place event into DIO event queue if queue is active and we want this event type... */
	/* (could be slightly optimized - move 'ev' calculation to before dp->dEvent assignment) */
	// (watch out for implied conditional testing in if (e...) statement)
	// 
	// e = major event type (DIO_T_IORST .. DIO_T_IOF, but not DIO_T_PIO)
	//	(PIO instruction sets event to PIO_BASE+(DG I/instruction value))
	// p = minor event type (PIO instruction)
	// a = possible "address"
	// d = possible "datum"

#define DIO_EVENT( e, p, a, d )	 {					\
	if ( dio_queue )						\
	   if (dio_queueMask & (1u << (e)))				\
	      if (((e) != DIO_T_PIO) || (dio_queueMaskPIO & (1u << (p)))) \
		{							\
		const int ev = ((e) == DIO_T_PIO) ? DIO_T_PIO_BASE + (p) : (e); \
		DIO_entry *  dp = &dio_queue[ dio_qNext ] ;		\
		dp->dEvent	= ev ;					\
		dp->dAddress	= a ;					\
		dp->dDatum	= (S_word) (d) ;			\
		dp->dTime	= timeStamp() ;				\
		dp->dInsts	= (t_uint64) totalInsts ;		\
		if ( (++dio_qNext) >= dio_qCount) dio_qNext = 0 ;	\
		}							\
	}

		/*--------------------------------------*/
		/*	      dio_eventStrType		*/
		/*--------------------------------------*/

typedef struct
	{
	int	tValue ;
	char *	tName ;
	int	tFormat ;
	}    dio_eventStrType ;

/*
	stricmp used?

	{['+'|'-'|'|']<item>}...
	<item> = { "ALL" | <StrTable_entry> }
*/

static dio_eventStrType dio_eventStrTable[] =
	{
	  { DIO_T_IORST		, "IORST"   , 0	}
	, { DIO_T_MSKO		, "MSKO"    , 1	}
	, { DIO_T_INTA		, "INTA"    , 1	}
	, { DIO_T_INTR		, "INTR"    , 0	}
	, { DIO_T_INTC		, "INTC"    , 0	}
	, { DIO_T_DCHI		, "DCHI"    , 2	}
	, { DIO_T_DCHO		, "DCHO"    , 2	}
	, { DIO_T_DCHADD	, "DCHADD"  , 2	}
	, { DIO_T_DCHINC	, "DCHINC"  , 2	}
	, { DIO_T_DCHLMP	, "DCHLMP"  , 2	}
	, { DIO_T_PIO		, "PIO"	    , 0 }
	, { DIO_T_PIO_BASE +  0	, "NIO"	    , 1	}	// (DG I/O instruction command order: 0..31)
	, { DIO_T_PIO_BASE +  1	, "NIOS"    , 1	}
	, { DIO_T_PIO_BASE +  2	, "NIOC"    , 1	}
	, { DIO_T_PIO_BASE +  3	, "NIOP"    , 1	}
	, { DIO_T_PIO_BASE +  4	, "DIA"	    , 2	}
	, { DIO_T_PIO_BASE +  5	, "DIAS"    , 2	}
	, { DIO_T_PIO_BASE +  6	, "DIAC"    , 2	}
	, { DIO_T_PIO_BASE +  7	, "DIAP"    , 2	}
	, { DIO_T_PIO_BASE +  8	, "DOA"	    , 2	}
	, { DIO_T_PIO_BASE +  9	, "DOAS"    , 2	}
	, { DIO_T_PIO_BASE + 10	, "DOAC"    , 2	}
	, { DIO_T_PIO_BASE + 11	, "DOAP"    , 2	}
	, { DIO_T_PIO_BASE + 12	, "DIB"	    , 2	}
	, { DIO_T_PIO_BASE + 13	, "DIBS"    , 2	}
	, { DIO_T_PIO_BASE + 14	, "DIBC"    , 2	}
	, { DIO_T_PIO_BASE + 15	, "DIBP"    , 2	}
	, { DIO_T_PIO_BASE + 16	, "DOB"	    , 2	}
	, { DIO_T_PIO_BASE + 17	, "DOBS"    , 2	}
	, { DIO_T_PIO_BASE + 18	, "DOBC"    , 2	}
	, { DIO_T_PIO_BASE + 19	, "DOBP"    , 2	}
	, { DIO_T_PIO_BASE + 20	, "DIC"	    , 2	}
	, { DIO_T_PIO_BASE + 21	, "DICS"    , 2	}
	, { DIO_T_PIO_BASE + 22	, "DICC"    , 2	}
	, { DIO_T_PIO_BASE + 23	, "DICP"    , 2	}
	, { DIO_T_PIO_BASE + 24	, "DOC"	    , 2	}
	, { DIO_T_PIO_BASE + 25	, "DOCS"    , 2	}
	, { DIO_T_PIO_BASE + 26	, "DOCC"    , 2	}
	, { DIO_T_PIO_BASE + 27	, "DOCP"    , 2	}
	, { DIO_T_PIO_BASE + 28	, "SKPBN"   , 2	}
	, { DIO_T_PIO_BASE + 29	, "SKPBZ"   , 2	}
	, { DIO_T_PIO_BASE + 30	, "SKPDN"   , 2	}
	, { DIO_T_PIO_BASE + 31	, "SKPDZ"   , 2	}
	, { DIO_T_INTEN		, "INTEN"   , 0 }
	, { DIO_T_INTDS		, "INTDS"   , 0 }
	, { DIO_T_ION		, "ION"     , 0 }
	, { DIO_T_IOF		, "IOF"     , 0 }
	, { 0			, NULL		}
	} ;


		/*----------------------------------------------*/
		/*		    dio_eventStr		*/
		/*----------------------------------------------*/

	static char * dio_eventStr( int event, int * format )
		{
		dio_eventStrType *	t ;
		static char		buffer[100] ;

		for ( t = dio_eventStrTable ; t->tValue ; t++ )
			{
			if ( t->tValue == event )
				{
				if (format)
					{ *format = t->tFormat ; }
				return ( t->tName ) ;
				}
			}
		sprintf( buffer, "<%d>", event ) ;
		if ( format )
			{ *format = 2 ; }
		return ( buffer ) ;
		}


		/*----------------------------------------------*/
		/*		    dio_eventNum		*/
		/*----------------------------------------------*/

	static int32 dio_eventNum( CONST char * item, int32 * datum, int32 pio )
		{
		dio_eventStrType *	t ;
		int32			v ;
		int32			remove ;
		char *			p ;
		char			token[ 100 ] ;	//### 
		int			i ;
		int			all ;

		/* does not handle PIO instructions			*/
		/*							*/
		/* return:	-1	if invalid mask item name(s)	*/
		/*		 0	updated initial value if okay	*/

		v = *datum ;
		for ( p = (char *) item ; (*p) ; )
			{
			/*  for each possible token...  */
			remove	= 0 ;
			// handle any leading character
			if ( (*p == '+') || (*p == '|') || (*p == '_') )
				{
				++p ;
				}
			else if ( *p == '-' )
				{
				remove = 1 ;
				++p ;
				}
			// now isolate next text token (each less than sizeof(token) long)
			for ( i = 0 ; i < (sizeof(token)-1) ; token[i++] = *(p++) )
			    if ( ! isalpha(*p) )
				{ break ; }
			token[i] = '\0' ;
			// search for match
			all = ! dio_stricmp("ALL",token) ;
			for ( t = dio_eventStrTable ; (t->tValue) ; t++ )
			    if (
				(all || (0 == dio_stricmp(t->tName,token)) /* name match? */)
							&&
				((pio && (t->tValue >= DIO_T_PIO_BASE)) || ((! pio) && (t->tValue < DIO_T_PIO_BASE) /* our type? */))
			       )
				{
				int32	j ;

				j = (pio) ? (1u << (t->tValue - DIO_T_PIO_BASE))
					  : (1u <<  t->tValue) ;
				v = (remove)
					? v & (~ j )
					: v |    j ;
				if (! all)
					{ break ; }
				}

			if ( (! all) && (t->tValue == 0) )
				{
			//$$$	printf( "unknown DIO mask name: %s \r\n", token ) ;
				return ( -1 ) ;
				}
			}
		*datum = v ;
		return ( 0 ) ;
		}


		/*----------------------------------------------*/
		/*		    dio_show_mask		*/
		/*----------------------------------------------*/

	static t_stat dio_show_mask( FILE * fp, int32 mask, int pio )
		{
		dio_eventStrType *	t ;
		int32			b, v ;

		/* show event mask or PIO mask */
		if ( NULL == fp )
			{  fp = stdout ; }

		for ( t = dio_eventStrTable ; (t->tValue) ; ++t )
		    if ( (pio && (t->tValue >= DIO_T_PIO_BASE)) || ((! pio) && (t->tValue < DIO_T_PIO_BASE)) )
			{
			v = (pio) ? (t->tValue - DIO_T_PIO_BASE)
				  :  t->tValue ;
			b = (1u <<  v) ;
			if ( mask & b )
				{
				fprintf( fp, "    %-10s  %2d  0x%08x    %9u. \r\n", t->tName, v, b, b ) ;
				}
			}
		if ( NULL != fp )
			{
			fflush( fp ) ;
			if ( (fp != stdout) && (fp != stderr) )
				{ fclose( fp ) ; }
			}
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		    dio_show_emask		*/
		/*----------------------------------------------*/

static t_stat dio_show_emask( FILE * fp, UNIT * unitp, int32 val, CONST void * desc )
	{
	return ( dio_show_mask(fp,dio_queueMask,0) ) ;
	}


		/*----------------------------------------------*/
		/*		    dio_show_dmask		*/
		/*----------------------------------------------*/

static t_stat dio_show_dmask( FILE * fp, UNIT * unitp, int32 val, CONST void * desc )
	{
	return ( dio_show_mask(fp,dio_displayMask,0) ) ;
	}


		/*----------------------------------------------*/
		/*		    dio_show_epmask		*/
		/*----------------------------------------------*/

static t_stat dio_show_epmask( FILE * fp, UNIT * unitp, int32 val, CONST void * desc )
	{
	return ( dio_show_mask(fp,dio_queueMaskPIO,1) ) ;
	}


		/*----------------------------------------------*/
		/*		    dio_show_dpmask		*/
		/*----------------------------------------------*/

static t_stat dio_show_dpmask( FILE * fp, UNIT * unitp, int32 val, CONST void * desc )
	{
	return ( dio_show_mask(fp,dio_displayMaskPIO,1) ) ;
	}

		/*----------------------------------------------*/
		/*		    dio_set_mask		*/
		/*----------------------------------------------*/

	static t_stat dio_set_mask( CONST char * cptr, uint32 * datum, int32 pio )
		{
		uint32	v ;
		int32	r ;

		if ( (NULL == cptr) || (*cptr == '\0') )
			{
			/* (we could just display the current mask value, eh?) */
			printf( "no mask value specified \r\n" ) ;
			return ( SCPE_ARG ) ;
			}
		r= dio_eventNum( cptr, datum, pio ) ;
		if ( r == -1 )
			{
			// not recognized as words, try number
			v = (int32) get_uint(cptr, 10, (uint32) -1, &r) ;
			if ( r != SCPE_OK )
				{
				printf( "invalid event name or number specified \r\n" ) ;
				return ( SCPE_ARG ) ;
				}
			*datum = v ;
			}
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		    dio_set_emask		*/
		/*----------------------------------------------*/

static t_stat dio_set_emask( UNIT * unitp, int32 val, CONST char * cptr, void * desc )
	{
	return ( dio_set_mask(cptr,&dio_queueMask,0) ) ;
	}


		/*----------------------------------------------*/
		/*		    dio_set_dmask		*/
		/*----------------------------------------------*/

static t_stat dio_set_dmask( UNIT * unitp, int32 val, CONST char * cptr, void * desc )
	{
	return ( dio_set_mask(cptr,&dio_displayMask,0) ) ;
	}

		/*----------------------------------------------*/
		/*		    dio_set_epmask		*/
		/*----------------------------------------------*/

static t_stat dio_set_epmask( UNIT * unitp, int32 val, CONST char * cptr, void * desc )
	{
	return ( dio_set_mask(cptr,&dio_queueMaskPIO,1) ) ;
	}


		/*----------------------------------------------*/
		/*		    dio_set_dpmask		*/
		/*----------------------------------------------*/

static t_stat dio_set_dpmask( UNIT * unitp, int32 val, CONST char * cptr, void * desc )
	{
	return ( dio_set_mask(cptr,&dio_displayMaskPIO,1) ) ;
	}



		/*----------------------------------------------*/
		/*		      dio_qInit			*/
		/*----------------------------------------------*/

	static int dio_qInit( int entries )
		{
		/*------------------------------------------------------*/
		/*  Release any current DIO event queue and optionally	*/
		/*  allocate a new queue.				*/
		/*							*/
		/*	release any current entry area			*/
		/*	if # entries > 0				*/
		/*		allocate new area			*/
		/*		clear memory				*/
		/*		reset internal entry counters		*/
		/*------------------------------------------------------*/

		if ( dio_queue )
			{
			free( dio_queue ) ;
			dio_queue  = NULL ;
			dio_qCount = 0 ;
			dio_qNext  = 0 ;
			}
		if ( entries > 0 )
			{
			/*  allocate DIO memory buffer area  */
			dio_qCount = entries ;
			dio_qNext  = 0 ;
			dio_queue = malloc( dio_qCount * sizeof(DIO_entry) ) ;
			if ( ! (dio_queue) )
				{
				dio_qCount = 0 ;
				return ( -1 ) ;
				}
			memset( dio_queue, 0, (dio_qCount * sizeof(DIO_entry)) ) ;
			}
		return ( 0 ) ;
		}


		/*----------------------------------------------*/
		/*		    dio_set_hist		*/
		/*----------------------------------------------*/

static t_stat dio_set_hist( UNIT * unitp, int32 val, CONST char * cptr, void * desc )
	{
	int	entries ;
	int32	r ;

	/* must specify history count to prevent incomplete command lines
	** from deleting entire queue;
	** maybe ask for confirmation in next rev (if new count == 0)?
	*/
	if (NULL == cptr)
		{
		printf( "no history count specified \r\n" ) ;
		return ( SCPE_ARG ) ;
		}
	entries = (int32) get_uint(cptr, 10, DIO_HIST_MAX, &r) ;
	if ( (r != SCPE_OK) || (entries < DIO_HIST_MIN) || (entries > DIO_HIST_MAX) )
		{
		return ( SCPE_ARG ) ;
		}
	r = dio_qInit( entries ) ;
	if ( 0 == r )
		{
		if (entries)
			{ /*$$$ printf( "event history set to %d entries \n", entries ) ; */ }
		else
			{ printf( "event history cleared \n" ) ; }
		}
	else //### if ( r < 0 )
		{
		printf( "error allocating history nmemory \n" ) ;
		}
	return ( SCPE_OK ) ;
	}


		/*----------------------------------------------*/
		/*		    dio_show_hist		*/
		/*----------------------------------------------*/

static t_stat dio_show_hist( FILE * fp, UNIT * unitp, int32 val, CONST void * desc )
	{
	int32		cnt ;
	int32		r ;
	CONST char *    cptr = (CONST char *) desc ;
	TimeStampType	previousTime ;
	int		i, s ;

	if (dio_qCount == 0)
		{
		printf( "history not active \r\n" ) ;
		return ( SCPE_NOFNC ) ;
		}
	if ( ! fp )
		{  fp = stdout ; }
	s   = 0 ;
	cnt = dio_qCount ;
	if ( cptr )
		{					/*  number of entries specified  */
		cnt = (int32) get_uint( cptr, 10, DIO_HIST_MAX, &r ) ;
		if ( (r != SCPE_OK) || (cnt == 0) )
			{
			printf( "invalid history argument: '%s' \r\n", cptr ) ;
			return ( SCPE_ARG ) ;
			}
		s = cnt ;
		if (cnt > dio_qCount)
			{
			cnt = dio_qCount ;
			s   = 0 ;
			}
		}
	/*
	next rev:
		  count = last  <count> entries
		- count = first <count> entries
		<do output here>
	 */

	for ( i = 0, previousTime = 0 ; i < cnt ; ++i )
		{
		int		j  ;
		DIO_entry *	dp ;
		int		event;

		if ( (j=(i + dio_qNext - s)) < 0 )
			{ j = j + dio_qCount ; }
		j = j % dio_qCount ;
		dp = &dio_queue[j] ;
		if ( dp->dEvent /* entry actually used */ )
		    {
		    event = dp->dEvent;
		    if (event >= DIO_T_PIO_BASE)
			{ event = DIO_T_PIO ; }

		    if ( (1u << event) & dio_displayMask /* (dp->dType & dio_displayMask) == dp->dType */ /* this is an event to display */)
			if ( (event != DIO_T_PIO) || ((1u << (dp->dEvent - DIO_T_PIO_BASE)) & dio_displayMaskPIO) )
			    {
			    int format;
			    char *label;
			    label = dio_eventStr (dp->dEvent, &format);

			    if ( ! previousTime )
				{ previousTime = dp->dTime ; }

			/* (should we display the ':' if no arguments follow?) */
			    fprintf
				(
				fp,
				"\r\n  %16s   %11.4f  %-6s:",
				uint64str( (t_uint64) dp->dInsts,','),
				timeInterval( previousTime, dp->dTime, timeScale /* 1000000 */),
				label
				) ;

			    switch (format)
				{
			    case 0:
				break;

			    case 1:
				fprintf( fp, "  %06o", dp->dAddress ) ;
				break;

			    default:
				fprintf( fp, "  %06o / %06o", dp->dAddress, (dp->dDatum & 0xFFFF) ) ;
				}
			    previousTime = dp->dTime ;
			    }
		    }
		}
	fprintf( fp, "\r\n\r\n" ) ;
	fprintf( fp, "\r\ntimingBase:  %-10s \r\n", uint64str( (t_uint64)timingBase,',') ) ;
	fprintf( fp, "\r\nentries:     %-10s \r\n", uint64str( (t_uint64)dio_qCount,',') ) ;
	if ( NULL != fp )
		{
		fflush( fp ) ;
		if ( (fp != stdout) && (fp != stderr) )
			{ fclose( fp ) ; }
		}
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			     dio_DCHread			*/
	/*--------------------------------------------------------------*/

static int dio_DCHread( int address )
	{
	register int	datum ;

	/*--------------------------------------------------------------*/
	/*  DCHO - DCH read from CPU's memory.				*/
	/*--------------------------------------------------------------*/

	++dio_DCHoutCnt ;	/*  (note direction is DG-centric -	*/
				/*   ...read from DG memory.)		*/
	datum = 0 ;
//%%%	if ( DIO_DCH_READ_VALID(address) )
		{
//%%%		datum = (unsigned int)(S_word) DIO_DCH_READ( address ) ;
		datum = (unsigned int)(uint16) DMEM_READ(  0 /*%%% dzp_map %%%*/, (address & 077777) );
		}
	return ( datum ) ;
	}	/*  end of 'dio_DCHread'  */


	/*--------------------------------------------------------------*/
	/*			     dio_DCHwrite			*/
	/*--------------------------------------------------------------*/

static int dio_DCHwrite( int address, int datum )
	{
	/*--------------------------------------------------------------*/
	/*  DCHI - DCH write to CPU's memory.				*/
	/*--------------------------------------------------------------*/

	++dio_DCHinCnt ;	/*  (note direction is DG-centric -	*/
				/*   ...write to DG memory.)		*/

//%%%	if ( DIO_DCH_WRITE_VALID(address) )
		{
		DMEM_WRITE( 0 /*%%% dzp_map %%%*/, (address & 077777), datum);
	//%%%	DIO_DCH_WRITE( address, datum ) ;
		}
	return ( (int)(unsigned int)(S_word) datum ) ;
	}	/*  end of 'dio_DCHwrite'  */


	/*--------------------------------------------------------------*/
	/*			     dio_DCHlmap			*/
	/*--------------------------------------------------------------*/

static int dio_DCHlmap( int address, int datum )
	{
	/*--------------------------------------------------------------*/
	/*  DCH modify map (MV only).					*/
	/*--------------------------------------------------------------*/

	++dio_DCHlmapCnt ;
//%%%	DIO_DCH_LMAP( address, (S_word) datum ) ;
	return ( (int)(unsigned int)(S_word) datum ) ;
	}	/*  end of 'dio_DCHlmap'  */



		/*  (simplify common DCH trace routine logic)  */

#define	DCH_DONE( c, t )	case ( c ) :	/*  c = case value,  t = trace event */	\
					DIO_EVENT( t, 0, address, datum ) ;				\
					if ( DIO_DEBDCH ) { dio_DCHdone_display( dio_eventStr (t, NULL), address, datum ) ; } \
					break ;

		/*----------------------------------------------*/
		/*		dio_DCHdone_display		*/
		/*----------------------------------------------*/

	static void dio_DCHdone_display( char * label, int address, int datum )
		{
		printf( "\r\n%s:  %06o / %06o ", label, address, datum ) ;
		fflush( stdout ) ;
		}	/*  end of 'dio_DCHdone_display'  */


	/*--------------------------------------------------------------*/
	/*			     dio_DCHdone			*/
	/*--------------------------------------------------------------*/

static int dio_DCHdone( int dchType, int address, int datum )
	{
	/*--------------------------------------------------------------*/
	/*  Perform DCH transfer post-processing.			*/
	/*								*/
	/*  A separate post-process routine is desired to handle	*/
	/*  DCH tracing rather than the routines above since the above	*/
	/*  routines get called _during_ the DCH transfer and would	*/
	/*  therefore affect the timing of transfers to do trace	*/
	/*  output.  This keeps the intra-transfer timing consistent	*/
	/*								*/
	/*--------------------------------------------------------------*/

	switch ( dchType )
		{
	DCH_DONE(  REGEN_DCH_INPUT	,  DIO_T_DCHI	)
	DCH_DONE(  REGEN_DCH_OUTPUT	,  DIO_T_DCHO	)
	DCH_DONE(  REGEN_DCH_INC	,  DIO_T_DCHINC	)
	DCH_DONE(  REGEN_DCH_ADD	,  DIO_T_DCHADD	)
	DCH_DONE(  REGEN_DCH_LMAP	,  DIO_T_DCHLMP )
	/*
	 * DCH_DONE(  REGEN_DCH_RMW	,  DIO_T_DCHRWM	)
	 */
	default :		/*  ?huh?  */
		printf( "\r\nDIO: invalid DCH mode = %d \n", dchType ) ;
		fflush( stdout ) ;
		break ;
		}
	return ( (int)(unsigned int)(S_word) datum ) ;
	}	/*  end of 'dio_DCHdone'  */



/*
DIA
DOA
DIB
DOB
DIC
DOC

set unit initially disabled

*/
	/* per-device information */

static	uint32		dio_dia  [64]	= { 0 } ;
static	uint32		dio_doa  [64]	= { 0 } ;
static	uint32		dio_dib  [64]	= { 0 } ;
static	uint32		dio_dob  [64]	= { 0 } ;
static	uint32		dio_dic  [64]	= { 0 } ;
static	uint32		dio_doc  [64]	= { 0 } ;
static	uint32		dio_trace[64]	= { 0 } ;
static	uint32		dio_count[64]	= { 0 } ;	//### t_uint64


#define	DIO_DEV_DEF( devcode )			\
						\
	/*--- DIB ---*/				\
						\
	DIB dio_dib_##devcode =			\
		{				\
		  0##devcode			\
		, INT_DIO 			\
		, 0 /* int mask bit */		\
		, dio_instr			\
		} ;				\
						\
						\
	/*--- UNIT ---*/			\
						\
	UNIT dio_unit_##devcode =		\
		{				\
		UDATA (NULL, UNIT_ATTABLE, 0)	\
		} ;				\
						\
						\
	/*--- REG ---*/				\
						\
	REG dio_reg_##devcode[] =		\
		{				\
		{ ORDATAD ( DEVNUM, dio_dib_##devcode.dnum, 8, "device code" ) }, \
		{ ORDATAD ( DIA   , dio_dia  [0##devcode], 16, "last DIA value") }, \
		{ ORDATAD ( DOA   , dio_doa  [0##devcode], 16, "last DOA value") }, \
		{ ORDATAD ( DIB   , dio_dib  [0##devcode], 16, "last DIB value") }, \
		{ ORDATAD ( DOB   , dio_dob  [0##devcode], 16, "last DOB value") }, \
		{ ORDATAD ( DIC   , dio_dic  [0##devcode], 16, "last DIC value") }, \
		{ ORDATAD ( DOC   , dio_doc  [0##devcode], 16, "last DOC value") }, \
		{ DRDATAD ( TRACE , dio_trace[0##devcode], 32, "device trace options" ), PV_LEFT }, \
		{ DRDATAD ( COUNT , dio_count[0##devcode], 32, "device instruction count"       ), PV_LEFT }, \
		{ DRDATAD ( TICK  , dio_intr_tick         , 32, "tick - current countdown value" ), PV_LEFT }, \
		{ DRDATAD ( TOCK  , dio_intr_tock         , 32, "tock - countdown value"         ), PV_LEFT }, \
		{ DRDATAD ( DCHCHECK      , dio_DCHchk        , 32, "DCH repeat check count" ), PV_RSPC }, \
		{ DRDATAD ( DIOINTERRUPTS , dio_IntrCnt       , 32, "DIO device interrupts"  ), PV_LEFT }, \
		{ DRDATAD ( DIOSPURIOUS   , dio_spuriousCnt   , 32, "DIO spurious interrupts"), PV_LEFT }, \
		{ DRDATAD ( TRACEMASK     , dio_queueMask     , 32, "event queue mask"      ), PV_RSPC }, \
		{ DRDATAD ( TRACEPIOMASK  , dio_queueMaskPIO  , 32, "event queue PIO mask"  ), PV_RSPC }, \
		{ DRDATAD ( DISPLAYMASK   , dio_displayMask   , 32, "event display mask"    ), PV_RSPC }, \
		{ DRDATAD ( DISPLAYPIOMASK, dio_displayMaskPIO, 32, "event PIO display mask"), PV_RSPC }, \
		{ DRDATAD ( TIMESCALE     , timeScale         , 32, "event TSC time scale"  ), PV_RSPC }, \
		{ NULL }			\
		} ;				\
						\
	/*--- MTAB [MOD] ---*/			\
						\
	MTAB dio_mod_##devcode[] =		\
		{				\
		{ (MTAB_XTD | MTAB_VDV |MTAB_NMO | MTAB_SHP), 0, "history"       , "history"       , &dio_set_hist  , &dio_show_hist  , NULL, "set DIO event history size" }, \
		{ (MTAB_XTD | MTAB_VDV |MTAB_NMO | MTAB_SHP), 0, "eventMask"     , "eventMask"     , &dio_set_emask , &dio_show_emask , NULL, "set event     trace   mask" }, \
		{ (MTAB_XTD | MTAB_VDV |MTAB_NMO | MTAB_SHP), 0, "eventPIOmask"  , "eventPIOmask"  , &dio_set_epmask, &dio_show_epmask, NULL, "set event PIO trace   mask" }, \
		{ (MTAB_XTD | MTAB_VDV |MTAB_NMO | MTAB_SHP), 0, "displayMask"   , "displayMask"   , &dio_set_dmask , &dio_show_dmask , NULL, "set event     display mask" }, \
		{ (MTAB_XTD | MTAB_VDV |MTAB_NMO | MTAB_SHP), 0, "displayPIOmask", "displayPIOmask", &dio_set_dpmask, &dio_show_dpmask, NULL, "set event PIO display mask" }, \
		{ 0 }				\
		} ;				\
						\
						\
	/*--- DEVICE ---*/			\
						\
	DEVICE dio_dev_##devcode[] =		\
		{				\
		  "DIO_"#devcode		\
		, &dio_unit_##devcode		\
		,  dio_reg_##devcode		\
		,  dio_mod_##devcode		\
		,  1				\
		, 10				\
		, 31				\
		,  1				\
		,  8				\
		,  8				\
		, NULL /* exam */		\
		, NULL /* deposit */		\
		, dio_reset /* reset */		\
		, dio_boot /* boot */		\
		, NULL /* attach */		\
		, NULL /* detach */		\
		, &dio_dib_##devcode		\
		, (DEV_DISABLE | DEV_DIS)	\
		} ;				\



	/*==============================================================*/
	/*		   define all possible DIO devices		*/
	/*==============================================================*/

	/* Yes, all possible device codes are defined (in octal <xxx>) to simplify things;
	**   each device has the folowing tables:
	**	dio_dib_<xxx>
	**	dio_unit_<xxx>
	**	dio_reg_<xxx>
	**	dio_mod_<xxx>
	**	dio_dev_<xxx>
	*/

DIO_DEV_DEF( 00 )	DIO_DEV_DEF( 01 )	DIO_DEV_DEF( 02 )	DIO_DEV_DEF( 03 )	DIO_DEV_DEF( 04 )
DIO_DEV_DEF( 05 )	DIO_DEV_DEF( 06 )	DIO_DEV_DEF( 07 )	DIO_DEV_DEF( 10 )	DIO_DEV_DEF( 11 )
DIO_DEV_DEF( 12 )	DIO_DEV_DEF( 13 )	DIO_DEV_DEF( 14 )	DIO_DEV_DEF( 15 )	DIO_DEV_DEF( 16 )
DIO_DEV_DEF( 17 )	DIO_DEV_DEF( 20 )	DIO_DEV_DEF( 21 )	DIO_DEV_DEF( 22 )	DIO_DEV_DEF( 23 )
DIO_DEV_DEF( 24 )	DIO_DEV_DEF( 25 )	DIO_DEV_DEF( 26 )	DIO_DEV_DEF( 27 )	DIO_DEV_DEF( 30 )
DIO_DEV_DEF( 31 )	DIO_DEV_DEF( 32 )	DIO_DEV_DEF( 33 )	DIO_DEV_DEF( 34 )	DIO_DEV_DEF( 35 )
DIO_DEV_DEF( 36 )	DIO_DEV_DEF( 37 )	DIO_DEV_DEF( 40 )	DIO_DEV_DEF( 41 )	DIO_DEV_DEF( 42 )
DIO_DEV_DEF( 43 )	DIO_DEV_DEF( 44 )	DIO_DEV_DEF( 45 )	DIO_DEV_DEF( 46 )	DIO_DEV_DEF( 47 )
DIO_DEV_DEF( 50 )	DIO_DEV_DEF( 51 )	DIO_DEV_DEF( 52 )	DIO_DEV_DEF( 53 )	DIO_DEV_DEF( 54 )
DIO_DEV_DEF( 55 )	DIO_DEV_DEF( 56 )	DIO_DEV_DEF( 57 )	DIO_DEV_DEF( 60 )	DIO_DEV_DEF( 61 )
DIO_DEV_DEF( 62 )	DIO_DEV_DEF( 63 )	DIO_DEV_DEF( 64 )	DIO_DEV_DEF( 65 )	DIO_DEV_DEF( 66 )
DIO_DEV_DEF( 67 )	DIO_DEV_DEF( 70 )	DIO_DEV_DEF( 71 )	DIO_DEV_DEF( 72 )	DIO_DEV_DEF( 73 )
DIO_DEV_DEF( 74 )	DIO_DEV_DEF( 75 )	DIO_DEV_DEF( 76 )	DIO_DEV_DEF( 77 )



	/*==============================================================*/
	/*			     dio_intr_dch			*/
	/*==============================================================*/

int dio_intr_dch( void )
	{
	register int	r ;

	/*--------------------------------------------------------------*/
	/*  Check for and handle hardware DCHR and INTR requests.	*/
	/*								*/
	/*  enter:	<no parameters>					*/
	/*								*/
	/*  return:	int		status of reGenerate hardware	*/
	/*				world:				*/
	/*				    REGEN_S_INTR + REGEN_S_DCHR	*/
	/*								*/
	/*	dio_intr_tick	count-down variable (init'ed to 'tock')	*/
	/*	dio_intr_tock	# of instructions between checks	*/
	/*	dio_DCHchk	# time to re-check for DCHR if DCHR	*/
	/*			encountered and handled			*/
	/*								*/
	/*	This code also sets INT_DIO in global system 'interrupt	*/
	/*	seen' flag if INTR line is set so CPU.C knows to run	*/
	/*	interrupt handling code.				*/
	/*--------------------------------------------------------------*/

	r = 0 ;
	DIO_TRACE( 0, "dio_intr_dch() " )
	r = regen_intr_dch( dio_DCHchk ) ;	/*  handle any DCH requests, return INTR + DCHR */
	if ( r & REGEN_S_INTR )			/*  if any INTR (interrupt) outstanding...	*/
		{
		if ( DIO_T_INTR & dio_queueMask )
		    if ( ! (INT_DIO & dev_intr) )
			{
			/*  only post event the first time we check for INTR to be set
			**  or else we can have buffer fulls of events for programs
			**  that are not interrupt driven(!)
			*/
			DIO_EVENT( DIO_T_INTR, 0, 0, 0 )
			}
		DEV_SET_INTR( INT_DIO )	;	/*  set our internal software interrupt flag	*/
		++dio_IntrCnt ;
		}
	else if (dev_intr & INT_DIO)
		{
		DIO_EVENT( DIO_T_INTC, 0, 0, 0 )
		DEV_CLR_INTR( INT_DIO ) ;	/*  clear our internal software interrupt flag	*/
		++dio_spuriousCnt ;
		}
	return ( r ) ;
	}



	/*==============================================================*/
	/*			       dio_inta				*/
	/*==============================================================*/

int dio_inta( void )
	{
	int	r ;

	DIO_TRACE( 0, "dio_inta() " )
	r = -1 ;
	DIO_INTR_DCHR( 1 )			/*  synchronize internal DIO interrupt flag with hardware  */
	r = regen_inta() ;
	if ( r != -1 )
		{
//$$$		r = r & 077 ;
		r = r & 0x0FFFF ;
		}
	DIO_EVENT( DIO_T_INTA, 0, r, 0 )
	return ( r ) ;
	}


	/*==============================================================*/
	/*			       dio_iorst			*/
	/*==============================================================*/

int dio_iorst( void )
	{
	int	r ;

	DIO_TRACE( 0, "dio_iorst() " )
	r = 0 ;
	DIO_EVENT( DIO_T_IORST, 0, 0, 0 )
	r = regen_iorst() ;
	DIO_INTR_DCHR( 1 )			/*  synchronize internal DIO interrupt flag with hardware  */
	return ( r ) ;
	}


	/*==============================================================*/
	/*			       dio_msko				*/
	/*==============================================================*/

int dio_msko( int datum )
	{
	int		r ;

	DIO_TRACE( 0, "dio_msko() " )
	r = 0 ;
	DIO_EVENT( DIO_T_MSKO, 0, datum, 0 )
	r = regen_msko(datum) ;
	DIO_INTR_DCHR( 1 )			/*  synchronize internal DIO interrupt flag with hardware  */
	return ( r ) ;
	}


	/*==============================================================*/
	/*			      dio_inten				*/
	/*==============================================================*/

void dio_inten( int which )
	{
	DIO_TRACE( 0, "dio_inten() " )
	DIO_INTR_DCHR( 1 )			/*  synchronize internal DIO interrupt flag with hardware  */
	DIO_EVENT( ((which) ? DIO_T_INTEN : DIO_T_ION), 0, 0, 0 )
	}


	/*==============================================================*/
	/*			      dio_intds				*/
	/*==============================================================*/

void dio_intds( int which )
	{
	DIO_TRACE( 0, "dio_intds() " )
	DIO_EVENT( ((which) ? DIO_T_INTDS : DIO_T_IOF), 0, 0, 0 )
	DIO_INTR_DCHR( 1 )			/*  synchronize internal DIO interrupt flag with hardware  */
						/*  (may not be needed here but be defensive)  */
	}


	static int xstrt( DEVICE * devp )
		{
		return ( SCPE_OK ) ;
		}

	static int xclr( DEVICE * devp )
		{
		return ( SCPE_OK ) ;
		}

	static int xiopls( DEVICE * devp )
		{
		return ( SCPE_OK ) ;
		}

	static int xskp( DEVICE * devp, int32 AC )
		{
		/* return 0 if skip should not be taken
		** return 1 if skip should     be taken
		*/
		return ( 0 ) ;
		}


	/*==============================================================*/
	/*			      dio_instr				*/
	/*==============================================================*/

int32 dio_instr( DEVICE * devp, int32 pulse, int32 code, int32 AC )
/*###
L_word	dio_instr( Dev_def * devp, S_word instr, S_word ac )
 */
	{
	/*--------------------------------------------------------------*/
	/*  Handle DIO_xx device hardware I/O instructions.		*/
	/*								*/
	/*  Notes:	Instruction trace support is provided for these	*/
	/*		devices just like the software drivers.		*/
	/*								*/
	/*		Future revs may have .DLL or dynamic load lib	*/
	/*		or log file or other options (input file,	*/
	/*		 output file, stimulus file, <whatever>).	*/
	/*		Device attributes could control actions.	*/
	/*--------------------------------------------------------------*/

	DIB *	dibp	= devp->ctxt ;
	int	devcode = dibp->dnum & 077 ;
	int	trace	= dio_trace[ devcode ] ;
	int	result ;

	// keep device total instruction stats
	// keep last DOx/DIX values
	// conditionally trace SKP instructions
	// keep trace history
	//	set history
	//	show history
	// better handle results, errors, any other tracing/handling
	// dynamic changing target/source depending upon ATTACH status?

	DIO_TRACE( 0, "dio_instr() " )
	result = SCPE_OK ;
	IO_TRACE_INST( TRC_DIO_INST, TRC_DIO_FP )
	++dio_count[devcode] ;			/* one more instruction statistic */
	AC = (S_word) regen_instruction( (((code << 2) | pulse) << 6) +  devcode /* full DG instruction */, AC ) ;
	switch ( code )
		{
	case ioNIO: 					break ;
	case ioDIA:	dio_dia[devcode] = AC ;		break ;
	case ioDOA:	dio_doa[devcode] = AC ;		break ;
	case ioDIB:	dio_dib[devcode] = AC ;		break ;
	case ioDOB:	dio_dob[devcode] = AC ;		break ;
	case ioDIC:	dio_dic[devcode] = AC ;		break ;
	case ioDOC:	dio_doc[devcode] = AC ;		break ;
	case ioSKP:					break ;
		}
	IO_TRACE_RETURN_AC( TRC_DIO_INST, TRC_DIO_FP )
	DIO_EVENT( DIO_T_PIO, ((code & 07) << 2) | (pulse & 03), devcode, AC ) ;
	DIO_INTR_DCHR( 1 )			/*  synchronize internal DIO interrupt flag with hardware  */
	result = IO_RETURN (result, AC) ;
	IO_TRACE_RESULT( TRC_DIO_INST, TRC_DIO_FP, result )
	return ( result ) ;
	}



	/*==============================================================*/
	/*			       dio_init				*/
	/*==============================================================*/

int dio_init( char * fname )
	{
	/*--------------------------------------------------------------*/
	/*  Initialize the DIO module.					*/
	/*								*/
	/*  enter:	fname		char * to .ini configuration	*/
	/*				file, or NULL for default file.	*/
	/*								*/
	/*  return:	-1		dio system not enabled,		*/
	/*				dio system already active, or	*/
	/*				reGenerate system init error	*/
	/*		 0		good initialization or		*/
	/*				already initialized		*/
	/*								*/
	/*  Notes:	stats not cleared				*/
	/*		if fname is NULL then 'regenerate.cfg' file is	*/
	/*		used for initialization.			*/
	/*								*/
	/*  previous DIO incarnation comments are (but may not apply	*/
	/*		to our new cross-platform version):		*/
	/*								*/
	/*		Current default filename is 'regenerate.cfg'.	*/
	/*		regen subsystem determines file contents	*/
	/*		(refer to that section for details)		*/
	/*--------------------------------------------------------------*/

	static int	inited	= 0 ;			// !=0 if init'ed

	// dio_active = 0 
	// for each device in dev_table
	//	if device is DIO and if enabled
	//		set dio_active
	{
	int		i ;
	DEVICE *	dptr;
	DIB *		dibp;

	// dio_active = 0 ;
	for ( i = 0 ; i < 64 ; ++i )
//	  if (dev_table[i] != NULL)
//	    if (dev_table[i]
	    {}
	}
	if (inited)
		{ return ( 0 ) ; }

	DIO_TRACE( 0, "dio_init() " )
	if ( sizeof(int) < 4 /* bytes, 32-bits */ )
		{ printf( "dio_init() error: sizeof(int) = %d, < 4 \n", (int) sizeof(int) ) ; return ( -1 ) ; }

	fname = (fname != NULL)
			? fname
			: "regenerate.cfg" ;

//%%%	return ( regen_init(fname) ) ;
//%%%		if ( dio_enabled )
//%%%		    if (regen_init(fname) < 0)
//%%%			{ return ( -1 ) ; }

	if (regen_init(fname) < 0)
		{ return ( -1 ) ; }

	/*
	** enable DCH read/write memory routines
	*/
	regen_setCallback( REGEN_CB_DCH_READ , (void *) dio_DCHread  ) ;
	regen_setCallback( REGEN_CB_DCH_WRITE, (void *) dio_DCHwrite ) ;
	regen_setCallback( REGEN_CB_DCH_LMAP,  (void *) dio_DCHlmap  ) ;
	regen_setCallback( REGEN_CB_DCH_DONE,  (void *) dio_DCHdone  ) ;
	if (dio_qInit(dio_qCount) < 0)
		{
		printf( "\ndio_init() ERROR: DIO DCH data malloc() error \n" ) ;
		dio_term() ;
		return ( -1 ) ;
		}
	//### we should do better error checking / recovery here...
	inited = 1 ;
	return ( 0 ) ;
	}


	/*==============================================================*/
	/*			       dio_term				*/
	/*==============================================================*/

int dio_term( void )
	{
	/*--------------------------------------------------------------*/
	/*  Terminate the DIO subsystem.				*/
	/*								*/
	/*  Note:	statistics are not cleared			*/
	/*--------------------------------------------------------------*/

	DIO_TRACE( 0, "dio_term() " )
	if (dio_active)
		{
		// issue CLR pulse to all devices?  Maybe IORST?
		// disable each device from active device table?
		dio_active = 0 ;
		return ( 0 ) ;
		}
	return ( -1 ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    dio_reset				*/
	/*--------------------------------------------------------------*/

static t_stat dio_reset(DEVICE * devp)
	{
	DIB *	dibp	= devp->ctxt ;
	int	devcode = dibp->dnum & 077 ;

	DIO_TRACE( 0, "dio_reset() " )
	if (! (devp->flags & DEV_DIS) )
	      if (0 == dio_active)
		{
		// do init stuff here
		// if successful then do good stuff
		//	else display error message do bad stuff
		dio_active = 1 ;
		}
//###	printf( "\r\n  dio_reset( %03o )  dio_active = %d \r\n", devcode, dio_active ) ;
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			     dio_boot				*/
	/*--------------------------------------------------------------*/

static t_stat dio_boot( int32 unitno, DEVICE * dptr )
	{
	DIB *	dibp	= dptr->ctxt ;
	int	devcode = dibp->dnum & 077 ;

	DIO_TRACE( 0, "dio_boot() " )
	if (! (dptr->flags & DEV_DIS) )
	      if (0 != dio_active)
		{
		/*  WARNING: assume DCH device  */
//###		boot_device( dptr, (0100000 + devcode) ) ;
cpu_boot_dch( 0, dptr ) ;
		}
	printf( "\r\n  dio_boot( %03o )  dio_active = %d \r\n", devcode, dio_active ) ;
	return ( SCPE_OK ) ;
	}


/************************************************************************/
/*				end of DIO.C				*/
/************************************************************************/
