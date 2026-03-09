/************************************************************************/
/*									*/
/*			     W H T H R E A D . C			*/
/*									*/
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2005-2023, Wild Hare Computer Systems, Inc.,           */
/*                          Bruce K. Ray                                */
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
/* Except as contained in this notice, the name of the author shall     */
/* not be used in advertising or otherwise to promote the sale, use or  */
/* other dealings in this Software without prior written authorization  */
/* from	the author.                                                     */
/*									*/
/************************************************************************/


#define	_WHTHREAD_C_

#define	WHTHREAD_VERSION	"0.01.01"



/* #include "initialize.h"	required for full WHTHREAD version */

#include <errno.h>
#include <memory.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "whthread.h"


/*

release:

00.01.01  2023-Feb-23
	- simplified Linux pthread_create() call p_id handling.
	- added Linux '_GNU_SOURCE' macro per official Linux pthread standard.
	- added Linux '__USE_GNU' macro for non-standard Linux pthread versions.
	- Linux thread creation now correctly passes 'param' value to new thread.
	- simple thread creation test added to stand-alone test code.

00.01.00  2021-Jan-05
	- minimal WHTHREAD subset created for thread creation and critical section support.
	- initial Linux support of minimal subset.
	- WHT_delay() removed due to significant inaccurate support for Windows and Linux.

00.00.02  2012-Jan-26
	- WHT_Delay now returns WH_BAD_PARAM if options supplied.

00.00.01  2011-Nov-22
	- WHT_THREAD_AFFINITY added to 'whthread.h'.
	- WHT_THREAD_AFFINITY support added 'WHT_ThreadCreate()'.
	  (no error/sanity checking done on the value provided,
	   64-bit support outlined, and 32-bit support enabled, if/when 64-bit support
	   thread must have THREAD_SET_INFORMATION or THREAD_SET_LIMITED_INFORMATION
	   access right and THREAD_QUERY_INFORMATION or THREAD_QUERY_LIMITED_INFORMATION
	   access right.  0 value means do not change affinity.
	   currently only handles 32 processors)
	- placed '_WIN32_WINNT' macro in Windows conditional section.

00.00.00  2010-Jun-10 (baseline)


to do:
	- fix Linux error handling memory leak;
	- complete Linux support for thread priority(?);
	- Linux CPU affinity mask for more than 32 or 64 processors;
	- expand test program
	- harmonize Linux pthread 'restrict' attribute with WH_OPAQUE

macros:
	_WIN32			MS Windows environment
	__linux__		Linux environment
	_GNU_SOURCE		macro per official Linux pthread standard.
	__USE_GNU		macro for non-standard Linux pthread versions.

	_64_BIT_CALLS_		defined if 64-bit system with 64-bit CPU/thread affinity argument
				(else 32-bit assumed)  (Windows only in this rev)

	_WHTHREAD_TEST_		defined to create simple stand-alone test program

	_WHTHREAD_C_		header file include control


Development Environments:

	Create stand-alone test whthread program: 

	Windows, Cygwin, CL
		Linux common thread support broken

	Windows, MSVC++ 6, IDE [, Boundschecker]
		<TBD>

	Windows, MSVC++ 6, CL
		cl  /O2  /D _WHTHREAD_TEST_  whthread.c

	Windows, Visual Studio 2019, IDE
		<TBD>

	Windows, Visual Studio 2019, CL
		invoke the "Developer Command Prompt for VS 20xx"
		cl  /O2  /D _WHTHREAD_TEST_   whthread.c 

	Windows 10, WLS 2, GCC (Debian) (64-bit)_
		gcc  -o regen  -O2 whthread  -O2  -D _WHTHREAD_TEST_  whthread.c -lpthread

	Linux,RaPi, GCC, CL (32-bit)
		gcc  -o whthread  -O2  -D _WHTHREAD_TEST_  whthread.c -lpthread

	Linux, Debian, CL (64-bit)
		gcc  -o whthread  -O2  -D _WHTHREAD_TEST_  whthread.c -lpthread

*/

#ifdef	_WIN32

/************************************************************************/
/*				MS Windows support			*/
/************************************************************************/

/*
**  Under Windows Sever 2003, a problem has been observed.
**
**  Occasionally, the priority of a NORMAL/NORMAL thread (base priority 8) will go
**  to 13 and stay there.
**
**  This is higher than the priority of an ABOVE_NORMAL thread in the same process.
**
**  So far, this has only been observed in a multi CPU configuration.  In a single
**  CPU configuration, the priority of a NORMAL/NORMAL thread seems to stay at 8 and
**  has not been observed to receive a boost at all.
**
**  (Personally, I have only observed this behavior when there are 3 or more CPUs, but
**  there are anecdotal reports (which do not have a high degree of confidence) that
**  this can happen with 2 CPUs.)
**
**  Ordinarily, this priority inversion is not a problem as the ABOVE_NORMAL thread
**  can run on another CPU.  However, when affinity is set to a single CPU, if this
**  priority inversion occurs, the ABOVE_NORMAL thread can be blocked by the NORMAL
**  thread.  This has most often been observed as sluggish IAC response.  The IAC
**  servicing thread (ABOVE_NORMAL) is blocked by the main execution thread (NORMAL)
**  and only gets time when it is boosted to priority 13 or above.
**
**  It appears that this may be a Win2003 performance optimization that is based on
**  the number of CPUs present and does not correctly take into account the actual
**  number of CPUs available (as modified by affinity).
**
**  At this time, this has only been observed on Win2003.  In particular, it has NOT
**  been observed on Vista.
**
**  To correct this problem, the WHThread package now explicitly manages the priority
**  boosts of threads via SetThreadPriorityBoost.
**
**  Threads with priority LOW or NORMAL have priority boosts disabled.  Threads with
**  priority HIGH have boosts enabled.  This allows HIGH priority threads to get the
**  usual boosts to help them compete with each other while LOW and NORMAL threads
**  can not block the HIGH threads.
**
**  Currently, NORMAL threads are only used for CPU emulation and do not need priority
**  boosts.  There are currently no LOW priority thread.
**
**  NOTE: The main execution thread is not created by WHThread, but must have its
**  priority boost disabled.  This is done via an initialization call.
**
**  NOTE: Contrary to what would seem to make sense, SetThreadPriorityBoost(TRUE)
**  disables priority boosts.  FALSE enables them.
*/

/*$$$	only required for full WHTHREAD version

INITIALIZE_BEGIN (WHThread)

    SetThreadPriorityBoost (GetCurrentThread(), TRUE);

INITIALIZE_END (WHThread)

$$$*/


#include <windows.h>

#if	! defined(Boolean)
#define	Boolean		int		/*  should be at least 'int' size  */
#endif


		/*--------------------------------------*/
		/*	    struct _WHT_SECTION		*/
		/*--------------------------------------*/

struct _WHT_SECTION
	{
	CRITICAL_SECTION	critSection;
	} ;


		/*--------------------------------------*/
		/*	    struct _WHT_THREAD		*/
		/*--------------------------------------*/

struct _WHT_THREAD
	{
	HANDLE			hTask;
	int			priority ;
	Boolean			priorityBoost;
	long			affinity ;
	} ;



	/*==============================================================*/
	/*			   WHT_SectionCreate			*/
	/*==============================================================*/

WH_STATUS WHT_SectionCreate (WHT_SECTION * section)
	{
	WHT_SECTION lSection;
	
	lSection = (WHT_SECTION) malloc (sizeof *lSection);
	if (!lSection)
		return WH_FAILURE;
	
	memset (lSection, 0, sizeof *lSection);
	
	InitializeCriticalSection (&lSection->critSection);
	
	*section = lSection;
	
	return WH_OK;
	}	/*  end of 'WHT_SectionCreate'  */


	/*==============================================================*/
	/*			  WHT_SectionDestroy			*/
	/*==============================================================*/

WH_STATUS WHT_SectionDestroy (WHT_SECTION section)
	{
	if (section)
		{
		DeleteCriticalSection (&section->critSection);
		free (section);
		}
	return WH_OK;
	}	/*  end of 'WHT_SectionDestroy'  */


	/*==============================================================*/
	/*			   WHT_SectionEnter			*/
	/*==============================================================*/

void WHT_SectionEnter (WHT_SECTION section)
	{
	EnterCriticalSection (&section->critSection);
	}	/*  end of 'WHT_SectionEnter'  */


	/*==============================================================*/
	/*			   WHT_SectionLeave			*/
	/*==============================================================*/

void WHT_SectionLeave (WHT_SECTION section)
	{
	LeaveCriticalSection (&section->critSection);
	}	/*  end of 'WHT_SectionLeave'  */



	/*==============================================================*/
	/*			  WHT_ThreadCreate			*/
	/*==============================================================*/

WH_STATUS WHT_ThreadCreate (WHT_THREAD *thread, void (*entry)(WH_OPAQUE param),
			    WH_OPAQUE param, const WH_OPTIONS * options)
{
    WHT_THREAD lThread;

    lThread = (WHT_THREAD) calloc (sizeof * lThread, 1);
    if (!lThread)
	return WH_FAILURE;

    lThread->priority = THREAD_PRIORITY_NORMAL;
    lThread->priorityBoost = FALSE;

	WH_OPTIONS_DISPATCH

	WH_OPTIONS_HANDLER (WHT_THREAD_PRIORITY)
		lThread->priority = options->value;
		switch ( options->value )
			{
		case WHT_THREAD_PRIORITY_NORMAL : lThread->priority = THREAD_PRIORITY_NORMAL	  ; break;
		case WHT_THREAD_PRIORITY_LOW    : lThread->priority = THREAD_PRIORITY_BELOW_NORMAL; break;
		case WHT_THREAD_PRIORITY_HIGH	: lThread->priority = THREAD_PRIORITY_ABOVE_NORMAL;
						  lThread->priorityBoost = TRUE;                    break;
		default: 			  free (lThread); return WH_BADPARAM;
			}
		break;

	WH_OPTIONS_HANDLER (WHT_THREAD_AFFINITY)
		lThread->affinity = options->value ;
		break ;

	WH_OPTIONS_DISPATCH_END (free (lThread); return WH_BADPARAM;)

	lThread->hTask = CreateThread (NULL, 0, (LPTHREAD_START_ROUTINE) entry, (void *) param, CREATE_SUSPENDED, NULL);

	if (!lThread->hTask)
		{
		free (lThread);
		return WH_FAILURE;
		}
/*
**  No error checks are done on the following routines because there
**  is not a lot we can do if an error occurs.
*/

    if ( lThread->affinity )
	{
#if	defined(_64_BIT_CALLS_)
							/*----------------------*/
							/*    64-bit affinity	*/
							/*----------------------*/
	DWORD		mask[ 2 ] ;

/*	get current mask, clear high DWORD ("upper" 32 processors),
**	"logical and" specified affinity value with current value,
**	if non-zero then set new mask
*/
	GetThreadAffinityMask( lThread->hTask, &mask[0] ) ;
	mask[0] = 0 ;
	mask[1] = mask[1] & lThread->affinity ;
	if ( mask[1] )
		{
		SetThreadAffinityMask( lThread->hTask, &mask[0] ) ;
		}
#else
							/*----------------------*/
							/*    32-bit affinity	*/
							/*----------------------*/
	DWORD		threadMask ;
	DWORD		procMask ;
	DWORD		sysMask ;

/*	get current process process and system affinity masks,
**	"and" them with thread's affinity mask,
**	if non-zero then set new mask
*/

	GetProcessAffinityMask( GetCurrentProcess(), &procMask, &sysMask ) ;
	threadMask = procMask & sysMask & lThread->affinity ;
	if ( threadMask )
		{
		SetThreadAffinityMask( lThread->hTask, threadMask ) ;
		}
#endif	/* 64/32 bit thread affinity support */
	}

    SetThreadPriority (lThread->hTask, lThread->priority);
    SetThreadPriorityBoost (lThread->hTask, !lThread->priorityBoost);
    ResumeThread (lThread->hTask);

    *thread = lThread;
    return WH_OK;
}	/*  end of 'WHT_Create'  */



#elif __linux__

/************************************************************************/
/*				U*IX/Linux support			*/
/************************************************************************/

#ifndef	_GNU_SOURCE
#define	_GNU_SOURCE		// Note:  meet the official documented standard
#endif	// _GNU_SOURCE

#ifndef	__USE_GNU
#define __USE_GNU		// WARNING:  use undocumented macro required by some systems
#endif	// __USE_GNU



#include <pthread.h>
#include <unistd.h>
#include <sched.h>



		/*--------------------------------------*/
		/*	    struct _WHT_SECTION		*/
		/*--------------------------------------*/

struct _WHT_SECTION
	{
	pthread_mutex_t 	critSection ;
	} ;


		/*--------------------------------------*/
		/*	    struct _WHT_THREAD		*/
		/*--------------------------------------*/

struct _WHT_THREAD
	{
	pthread_t  		hTask;
	int			priority ;
//###    Boolean		priorityBoost;
	long			affinity ;
	} ;



	/*==============================================================*/
	/*			   WHT_SectionCreate			*/
	/*==============================================================*/

WH_STATUS WHT_SectionCreate( WHT_SECTION * section )
	{
	WHT_SECTION		lSection ;
	pthread_mutexattr_t	m_attr ;

	lSection = (WHT_SECTION) calloc (sizeof *lSection, 1);
	if (NULL == lSection)
		{ return WH_FAILURE ; }

	//### memory leak if any errors occur below... ###//

	/* create a recursive-enabled MUTEX */

	if (pthread_mutexattr_init(&m_attr) != 0)
		{ perror("pthread_mutex_attr_init() error"); exit( 1 ) ; }

	if (pthread_mutexattr_settype(&m_attr,PTHREAD_MUTEX_RECURSIVE) != 0)
		{ perror("pthread_mutexattr_settype() error"); exit( 1 ) ; }

	if (pthread_mutex_init(&lSection->critSection,&m_attr) != 0)
		{ perror("pthread_mutex_init() error"); exit( 1 ) ; }

	if ( pthread_mutexattr_destroy(&m_attr) != 0)
		{ perror(" pthread_mutexattr_destroy() error"); exit( 1 ) ; }

	*section = lSection;

	return WH_OK;
	}	/*  end of 'WHT_SectionCreate'  */


	/*==============================================================*/
	/*			  WHT_SectionDestroy			*/
	/*==============================================================*/

WH_STATUS WHT_SectionDestroy( WHT_SECTION section )
	{
	if (section)
		{
		pthread_mutex_destroy(&section->critSection);
		free (section);
		}
	return WH_OK;
	}	/*  end of 'WHT_SectionDestroy'  */


	/*==============================================================*/
	/*			   WHT_SectionEnter			*/
	/*==============================================================*/

void WHT_SectionEnter( WHT_SECTION section )
	{
//### printf( "         pthread_mutex_lock() called \n" ) ; fflush( stdout ) ;
	pthread_mutex_lock( &section->critSection ) ;
	}	/*  end of 'WHT_SectionEnter'  */


	/*==============================================================*/
	/*			   WHT_SectionLeave			*/
	/*==============================================================*/

void WHT_SectionLeave( WHT_SECTION section )
	{
//### printf( "         pthread_mutex_unlock() called \n" ) ; fflush( stdout ) ;
	pthread_mutex_unlock( &section->critSection ) ;
	}	/*  end of 'WHT_SectionLeave'  */



	/*==============================================================*/
	/*			   WHT_ThreadCreate			*/
	/*==============================================================*/

WH_STATUS WHT_ThreadCreate (WHT_THREAD *thread, void (*entry)(WH_OPAQUE param),
			    WH_OPAQUE param, const WH_OPTIONS * options)
	{
	WHT_THREAD		lThread ;
	pthread_attr_t		p_attr ;
	void *			p_param ;
	void * (*p_start) (void * ) ;

	/* Note: Thread priority control not supported in this rev */

	/* set up for creating thread */

	if (pthread_attr_init(&p_attr) != 0)
		{ return ( WH_FAILURE ) ; }	//### LEAK!

	lThread = (WHT_THREAD) calloc (sizeof * lThread, 1);
	if (!lThread)
		{ return ( WH_FAILURE ) ; }

	p_start = (void * (*)(void * )) entry ;
	p_param = (void *) param ;

#ifdef	_NOT_YET_
	lThread->priority	= THREAD_PRIORITY_NORMAL;
	lThread->priorityBoost	= FALSE;
#endif

	WH_OPTIONS_DISPATCH

	WH_OPTIONS_HANDLER (WHT_THREAD_PRIORITY)
		lThread->priority = options->value;
	//###	switch ( options->value )
	//		{
	//	case WHT_THREAD_PRIORITY_NORMAL : lThread->priority = THREAD_PRIORITY_NORMAL	  ; break;
	//	case WHT_THREAD_PRIORITY_LOW    : lThread->priority = THREAD_PRIORITY_BELOW_NORMAL; break;
	//	case WHT_THREAD_PRIORITY_HIGH	: lThread->priority = THREAD_PRIORITY_ABOVE_NORMAL;
	//					  lThread->priorityBoost = TRUE;                    break;
	//	default: 			  free (lThread); return WH_BADPARAM;
	//###		}
		break;

	WH_OPTIONS_HANDLER (WHT_THREAD_AFFINITY)
		lThread->affinity = options->value ;
		break ;

	WH_OPTIONS_DISPATCH_END (free (lThread); return WH_BADPARAM;)

	if ( 0 != pthread_create(&lThread->hTask,&p_attr,p_start,(void * restrict) param /*NULL*/) )
		{
		printf( "pthread_create errno = %d \n", errno ) ; fflush(stdout) ;
		free (lThread);
			{ return ( WH_FAILURE ) ; }	//### LEAK!
		return WH_FAILURE;
		}

/*
**  No error checks are done on the following routines because there
**  is not a lot we can do if an error occurs.
*/
	if ( lThread->affinity )
		{
		cpu_set_t	cpuset ;
		long		i ;

		CPU_ZERO(&cpuset) ;
		for ( i = 0 ; i < (int)(sizeof(lThread->affinity) * 8) ; ++i )
			{
			if ( (1ul << i) & lThread->affinity )
				{
				CPU_SET( i, &cpuset) ;
		//###		printf( "\n   CPU %d ", i ) ;
				}
			}
		
//###		CPU_SET(lThread->affinity,&cpuset) ;
		if (pthread_setaffinity_np(pthread_self(), sizeof(cpuset), &cpuset) != 0)
			{
			perror("pthread_attr_setaffinity_np() error");
			exit( 1 ) ;
			}
		}

//###	SetThreadPriority (lThread->hTask, lThread->priority);
//###	SetThreadPriorityBoost (lThread->hTask, !lThread->priorityBoost);
//###	ResumeThread (lThread->hTask);

	if (pthread_attr_destroy(&p_attr) != 0)
		{ return ( WH_FAILURE ) ; }	//### LEAK!

	*thread = lThread;
	return WH_OK;
	}	/*  end of 'WHT_Create'  */

#else

/************************************************************************/
/*				unknown environment			*/
/************************************************************************/

	[WHTHREAD ERROR: _WIN32 or __linux__ not defined]

#endif	/*  _WIN32  */



#ifdef	_WHTHREAD_TEST_

/*======================================================================*/
/*			     main - whthread_test			*/
/*======================================================================*/

static	time_t		endTime		= 0 ;
static	time_t		startTime	= 0 ;
static	time_t		elapsedTime 	= 0 ;

static	WHT_SECTION	section ;
static	WHT_THREAD	thread_1 ;

static	unsigned int	loopy		= 1000000000 ;

#define	DELAY_SECS	10
#define	TCOUNT		5


	static void test_error( char * msg )
		{
		printf( "\nWHTHREAD ERROR: %s \n", msg ) ;
		exit ( -1 ) ;
		}


	static time_t print_stats( void )
		{
		endTime = time( NULL ) ;
		elapsedTime = endTime - startTime ;
		printf( "\n%3d:%02d:%02d  (%5d) \n",
			(int)  (elapsedTime / 3600),
			(int) ((elapsedTime % 3600) / 60),
			(int)  (elapsedTime % 60),
			(int)   elapsedTime
			) ;
		return ( elapsedTime ) ;
		}



	static void tst_thread( WH_OPAQUE param )
		{
		int	my_num	= *((int *) param) ;

		for ( ; ; )
			{
			printf( "    task param = %d \n", my_num ) ;
			fflush( stdout ) ;
			sleep( 2 ) ;
			}
		}


	/*==============================================================*/
	/*			  main - for debugging			*/
	/*==============================================================*/

int main( int argc, char * argv[] )
	{
	WH_STATUS	status ;
	int		i ;
	time_t		t ;
	int		r ;
	WHT_THREAD	this_thread[TCOUNT] ;
	WH_OPAQUE	tnum       [TCOUNT] ;
	static const WH_OPTIONS opts[] =
		{
		/*  add thread affinity  */
		{ WHT_THREAD_PRIORITY, WHT_THREAD_PRIORITY_HIGH, NULL },
		  WH_OPTIONS_END
		} ;


	printf( "WHTHREAD.C subsystem [rev " WHTHREAD_VERSION "] internal test program \n" ) ;

	status = WHT_SectionCreate( &section ) ;
	if ( status != WH_OK )
		{ test_error("creating critical section") ; }

	status = WHT_SectionDestroy( section ) ;
	if ( status != WH_OK )
		{ test_error("destroying critical section") ; }

	status = WHT_SectionCreate( &section ) ;
	if ( status != WH_OK )
		{ test_error("creating critical section again") ; }

	printf( "%d EnterSection/LeaveSection calls...", loopy ) ;
	startTime = time( NULL ) ;
	for ( i = 0 ; i < loopy ; ++i )
		{
		WHT_SectionEnter (section) ;
		WHT_SectionLeave (section) ;
		}
	t = print_stats() ;
	printf( "...or about %u per second \n", loopy/(unsigned int)t ) ;
	printf( "...or about %u nanoseconds per Enter/Leave \n", (1000000000u / (loopy/(unsigned int)t)) ) ;
	fflush(stdout) ;

	for ( i = 0 ; i < TCOUNT ; ++i )
		{
		tnum[i] = (WH_OPAQUE) i ;
		r = WHT_ThreadCreate( &this_thread[i], tst_thread, (WH_OPAQUE) &tnum[i], opts ) ;
		if ( r != WH_OK )
			{
			test_error("creating thread via WHT_ThreadCreate()" ) ;
			}
		}

	printf( "\nsleep( %d ) ", DELAY_SECS ) ;
	fflush(stdout) ;
	sleep( DELAY_SECS ) ;

	printf( "\ndone \n" ) ;
	return ( 0 ) ;
	}


#endif	/*  _WHTHREAD_TEST_  */


/************************************************************************/
/*				end of WHTHREAD.C			*/
/************************************************************************/
