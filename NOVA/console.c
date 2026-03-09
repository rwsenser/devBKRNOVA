/************************************************************************/
/*									*/
/*			      C O N S O L E . C				*/
/*									*/
/************************************************************************/
/*									*/
/*		     Copyright (C) 1995-2008  SimuLogics		*/
/*			All rights reserved worldwide			*/
/*									*/
/*	These coded instructions,  statements and  computer programs	*/
/*	contain  unpublished proprietary  information of SimuLogics,	*/
/*	and are protected by United States of America Copyright Law.	*/
/*	They may NOT be  disclosed  to  third parties, or copied, or	*/
/*	duplicated in any form, in whole or part,  without the prior	*/
/*	written consent of SimuLogics.					*/
/*									*/
/************************************************************************/




//### #include "renovate.h"

#include "nova_defs.h"

#include "console.h"
#include "whstring.h"

#include <signal.h>

	// Q & D environment determination and definition...

#ifdef	_WIN32

#define	_CONSOLE_C_
#undef	_WH_UNIX_

#include <io.h>

#else

#undef	_CONSOLE_C_
#define	_WH_UNIX_		1

#endif	// ! _WIN32



//### #include "async.h"
//### #include "event.h"

#ifdef PRODUCT_IAC
//### #include "vc.h"
#include "idle.h"
#endif	/*  PRODUCT_IAC  */
//### #include "vc.h"


	// dummies

#define	VC_BREAK	1
#define	VC_EXIT		2
#define	VC_INT		3

static	int	async_event	= 0 ;
static	int	vc_break_seen	= 0 ;

	// dummies


/*  controlling macros:
 *
 *	_WH_DOS_
 *	_WH_CONSOLE_	(please deprecate)
 *	_WH_UNIX_
 *	_WH_WINDOWS_
 *	__WATCOMC__
 *
 *	_WIN
 *	_WIN32
 */

/*  Notes:
 *
 *	O_NDELAY is System V vestige, POSIX, Linux and new U*IX standard
 *	is O_NONBLOCK.
 */
/*
last modified:

2017-Apr-01, bkr
	- addded 'tty_linestate()' for better console .RDL (read line) handling.

2007-Aug-18, bkr
	- stdio_init() now uses _WIN and _WIN32 in addition to _WH_CONSOLE_ to
	  determine MS Windows environment; added more comments to the routine;


PRODUCT_IAC conditional used for idle detection


2005-Sep-17  bkr

To do:
	- What is <ctrl/break> key on Linux - then support it.
	- U*IX tto (STDOUT_FILENO) blocking and append flag restoration
	  (and does it really matter due to process closing the file(s)?)
	- clean up/fix/isolate OS-dependent and application dependent code

Fix:
	tty_kready() for Win console apps, fd not used!

Future:
	- DOS support re-stored.
	- remove external vc, event, <other> dependencies.
	- config file options (through tty_init())
	- upgrade to newer signal routines
	- TTY output post-processing support


Externals:

	'stop_cpu' referenced by console signal handler code.



Notes/quirks:
	<nothing yet>

Warnings:
	<nothing yet>

Regression tests:

 */

	/*--------------------------------------------------------------*/
	/*			  local variables			*/
	/*--------------------------------------------------------------*/

static	Boolean	tty_inited	= FALSE ;	/*  subsystem init'ed?	*/
static	int	orig_stdin_fd	=    -1 ;	/*  original stdxxx	*/
static	int	orig_stderr_fd	=    -1 ;	/*  file descriptors,	*/
static	int	orig_stdout_fd	=    -1 ;	/*  -1 == not init'ed	*/


							/*  'sig_action_xxxx' values:	*/
							/*	-1 = enter VC,		*/
							/*	 0 = ignore		*/
							/*	 1 = terminate		*/

static	int	sig_action_int	GBL_INIT( -1 ) ;	/*  console "interrupt" action:	*/
static	int	sig_char_int	GBL_INIT( -1 ) ;	/*  default console "interrupt"	*/

static	int	sig_action_break GBL_INIT( 0 ) ;	/*  console "break" action:	*/
static	int	sig_char_break	 GBL_INIT( 3 ) ;	/*  "break" character		*/

static	int	sig_action_quit	GBL_INIT( -1 ) ;	/*  console "quit" action:	*/
static	int	sig_char_quit	GBL_INIT( -1 ) ;	/*  default console "quit" 	*/

static	int	sig_action_abort GBL_INIT( -1 ) ;	/*  console "abort" action:	*/
static	int	sig_action_close GBL_INIT(  0 ) ;	/*  Win/32 "close window"	*/
static	int	sig_action_logoff GBL_INIT(  0 ) ;	/*  Win/32 "logoff"		*/



	/*--------------------------------------------------------------*/
	/*			local prototypes			*/
	/*--------------------------------------------------------------*/

			/*  <none in this verseion>  */


#if	! defined(STDIN_FILENO)

# define	STDIN_FILENO	0
# define	STDOUT_FILENO	1
# define	STDERR_FILENO	3

#endif	/*  STDIN_FILENO  */


/*
	reNOVAte/eMV "interrupt" handling actions [options]:

		-1	send 'char' value to ReNOVAte event handler,
			corresponding 'char' value is event code;

		 0	ignore signal but send 'char' value to
			console keyboard input (-1 == do nothing,
			 else keycode is passed as input code);

		 1	send signal to OS for default OS handling
			(usually process is terminated at OS level)


	POSIX	  POSIX		ReNOVAte	Win/32
	termios	  Signal	definition	keystroke(s)
	-------	  ------	----------	-------------
	VQUIT	  SIGQUIT	VC_BREAK	<control/break>	

	VINTR	  SIGINTR	VC_INT		<control/C>



		 signal	|   operating system	| reNOVAte
		  name	|			| /eMV
			|  DOS	|Win/32	| LINUX	| interrupt
		--------+-------+-------+-------+----------+
		SIGINT	|   *	|   *	|   *	| VC_INT   |
		--------+-------+-------+-------+----------+
		SIGBREAK|   *	|   *	|   -	| VC_BREAK |
		--------+-------+-------+-------+----------+
		SIGQUIT	|   -	|   -	|   *	| VC_BREAK |
		--------+-------+-------+-------+----------+
		SIGABRT	|   -	|   -	|   *	| VC_BREAK |
		--------+-------+-------+-------+----------+

	Notes:	SIGINT has priority over SIGBREAK if a system has both defined
		as the same value.
 */

#define	GCHAR	getch()		/*  or getchar()  */

#define	SIG_UNDEF	-2
#define	SIG_VC		-1
#define	SIG_IGNORE	 0
#define	SIG_EXIT	 1


		/*----------------------------------------------*/
		/*		     int_handler		*/
		/*----------------------------------------------*/

	static void /* _USERENTRY */ int_handler( int sig )
		{
		int		action ;
		int		break_type ;

		/*------------------------------------------------------*/
		/*  Lower-level 'signal' handler for controlling	*/
		/*  console for this process.				*/
		/*							*/
		/*  If process SIGBREAK or SIGINT encountered, check	*/
		/*  the corresponding global system variable to see if	*/
		/*  we should pass the interrupt to the VC or terminate	*/
		/*  the current process.				*/
		/*							*/
		/*  Win/32 console app window close is VC_BREAK signal.	*/
		/*							*/
		/*  In addition, if SIGQUIT or SIGABRT are see then we	*/
		/*  exit the reNOVAte/eMV system at next chance.	*/
		/*							*/
		/*  Four signals explicitly supported if defined by a	*/
		/*  given system:  SIGBREAK, SIGINT, SIGABRT and	*/
		/*  SIGQUIT.						*/
		/*							*/
		/*  Each signal is controllable with individual		*/
		/*  'sig_action_xxxx' variable with common actions:	*/
		/*							*/
		/*		  0 = ignore signal			*/
		/*		 -1 = VC_BREAK or VC_INT		*/
		/*		  1 = VC_EXIT				*/
		/*------------------------------------------------------*/

		action = SIG_UNDEF ;		/*  assume undefined	*/
		break_type = VC_BREAK ;		/*  default to VC_BREAK	*/
		switch ( sig )			/*  rather than VC_INT	*/
			{
#if	defined(SIGBREAK)
		case SIGBREAK :	action = sig_action_break ;
				break ;
#endif	/*  SIGBREAK  */
#if	defined(SIGINT)
		case SIGINT :	action = sig_action_int ;
				break_type = VC_INT ;
				break ;
#endif	/*  SIGINT  */
#if	defined(SIGABRT)
		case SIGABRT :	action = sig_action_abort ;
				break ;
#endif	/*  SIGABRT  */
#if	defined(SIGQUIT)
		case SIGQUIT :	action = sig_action_quit ;
				break ;
#endif	/*  SIGQUIT  */
		default :	/*  ignore all others  */
				action = SIG_UNDEF ;
			}
		if ( action != SIG_UNDEF )
			{
			vc_break_seen = TRUE ;
			if ( action != 0 )
				{
				stop_cpu = (action == -1)? break_type : VC_EXIT ;
				async_event = 1 ;
				}
			}
		signal( sig, int_handler ) ;	/*  set signal again	*/
		}	/*  end of 'int_handler'  */

#if	defined(_WH_DOS_)

#if	defined(_NOT_READY_FOR_PRIME_TIME_)

/************************************************************************/
/*				DOS tty routines			*/
/************************************************************************/

#include <conio.h>

	/*==============================================================*/
	/*			      tty_init				*/
	/*==============================================================*/

PUBLIC int tty_init( void )
	{
	if ( tty_inited )
		{
		return ( -1 ) ;
		}

	/*  set up console interrupts  */

	if ( (int) signal(SIGINT,int_handler) == -1 )
		{
		printf( "error %d defining console interrupt handler\n", errno ) ;
		return ( -1 ) ;
		}

	/*  maybe clean this up for DOS-only systems since we now have
	 *  separate U*IX, Win/32 and DOS code segments.
	 */

#if	defined(SIGBREAK)

	/*  [what about situation where SIGBREAK == SIGINT?]  */

	if ( (int) signal(SIGBREAK,int_handler) == -1 )
		{
		printf( "error %d defining console break handler\n", errno ) ;
		return ( -1 ) ;
		}

#endif	/*  SIGBREAK  */

	setbuf( stdout, NULL ) ;	/*  Watcom:  don't buffer console output  */
	return ( 0 ) ;
	}	/*  end of 'tty_init'  */


	/*==============================================================*/
	/*			      tty_term				*/
	/*==============================================================*/

PUBLIC int tty_term( void )
	{
	return ( 0 ) ;
	}	/*  end of 'tty_term'  */


	/*==============================================================*/
	/*			     tty_runstate			*/
	/*==============================================================*/

PUBLIC int tty_runstate( void )
	{
	return ( 0 ) ;
	}


	/*==============================================================*/
	/*			     tty_cmdstate			*/
	/*==============================================================*/

PUBLIC int tty_cmdstate( void )
	{
	return ( 0 ) ;
	}

	/*==============================================================*/
	/*			     tty_linestate			*/
	/*==============================================================*/

PUBLIC int tty_linestate( void )
	{
	return ( 0 ) ;
	}


	/*==============================================================*/
	/*			     tty_restore			*/
	/*==============================================================*/

PUBLIC int tty_restore( void )
	{
	return ( 0 ) ;
	}


	/*==============================================================*/
	/*			     tty_kready				*/
	/*==============================================================*/

PUBLIC int tty_kready( int fd )
	{
	register int	a ;

	/*--------------------------------------------------------------*/
	/* Is a character ready on a TTY file?				*/
	/*								*/
	/* Assume that specified channel is a TTY-type device, and do	*/
	/* an "instantaneous" read of the device/file.  If no character	*/
	/* is ready, some type of system call error or if a disk file	*/
	/* at EOF, return -1; otherwise return character (8-bit).	*/
	/*								*/
	/* enter:	fd		UNIX-style channel to test	*/
	/*								*/
	/*  return:	 -1		error [read protected?]		*/
	/*		  0		no character ready		*/
	/*		char + 0x0100	character returned		*/
	/*								*/
	/* Notes:	MS-DOS systems must have main console set to	*/
	/*		"raw" mode, or else a whole line may be read	*/
	/*		in by DOS just to get a single character(!).	*/
	/*--------------------------------------------------------------*/


#define	REGS_X( r )	regs.w.r
#define	REGS_H( r )	regs.h.r

	union REGS	regs ;

	a = -1 ;				/*  assume no char	*/
	REGS_X( ax ) = 0x4406 ;			/*  DOS input ready?	*/
	REGS_X( bx ) =     fd ;
	REGS_X( dx ) =      0 ;
	intdos( &regs, &regs ) ;
	if ( REGS_H( al ) == 0xFF )
		{
#ifndef	__WATCOMC__
		unsigned char		c ;

		a = read( fd, (char *) &c, (int) 1 ) ;
		if ( a != 1 )
			{
			a = -1 ;
			}
		else
			{
			a = (int)(unsigned) c ;
			}
#else

/*----		REGS_X( ax ) = 0x0800 ;		/-  Watcom 32 crock	*/
		REGS_X( ax ) = 0x0700 ;		/*  Watcom 32 crock	*/
		intdos( &regs, &regs ) ;
		a = (unsigned char) REGS_H( al ) ;
#ifdef	NEW_STUFF
		unsigned char	c ;

		c = (int)(unsigned) a ;
		a = read( fd, (char *) &c, (int) 1 ) ;
		if ( a != 1 )
			{ a = -1 ; }
		else
			{ a = (int)(unsigned) c ; }
#endif	/* NEW_STUFF */

#endif	/*  __WATCOMC__  */

		}
	return ( a ) ;				/*  return the result !  */
	}	/*  end of 'tty_kready'  */


	/*==============================================================*/
	/*			      tty_gchar				*/
	/*==============================================================*/

PUBLIC int tty_gchar( int fd )
	{
	int		c ;
	int		a ;

	/*--------------------------------------------------------------*/
	/* Wait for and read next character from an assumed TTY-type.	*/
	/*								*/
	/* enter:	fd		UNIX-style channel to test	*/
	/*								*/
	/* return:	-1		error in read			*/
	/*		!= -1		next character from file	*/
	/*--------------------------------------------------------------*/

	a = 1 ;
	if ( fd != 0 )
		{ a = read( fd, (char *) &c, (int) 1 ) ; }
	else
		{ c = (int) ( GCHAR & 0x00FF ) ; }
	if ( a != 1 )
		{ c = -1 ; }
	return ( c ) ;
	}	/*  end of 'tty_gchar'  */

#endif	/* _NOT_READY_FOR_PRIME_TIME_  */


#elif	defined(WIN32) || defined(_WIN32)

/************************************************************************/
/*				Win/32 tty routines			*/
/************************************************************************/


#include <conio.h>

static	int		tty_int		= -1 ;
/*
#include <conio.h>
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#define RAW_MODE 0
static HANDLE std_input;
static DWORD saved_mode;
 */

static	HANDLE	tty_std_input	= 0 ;
static	DWORD	tty_saved_mode	= (DWORD) INVALID_HANDLE_VALUE ;

#define	TTY_RAW_MODE	0

/*

Win/32 Console Input Mode options:

ENABLE_ECHO_INPUT		Characters read by the ReadFile or ReadConsole function are written to the active screen buffer as they are read. This mode can be used only if the ENABLE_LINE_INPUT mode is also enabled.
ENABLE_INSERT_MODE		(not available on older MS Win/32 systems?)
ENABLE_LINE_INPUT		The ReadFile or ReadConsole function returns only when a carriage return character is read. If this mode is disabled, the functions return when one or more characters are available.
ENABLE_MOUSE_INPUT
ENABLE_PROCESSED_INPUT		CTRL+C is processed by the system and is not placed in the input buffer. If the input buffer is being read by ReadFile or ReadConsole, other control keys are processed by the system and are not returned in the ReadFile or ReadConsole buffer. If the ENABLE_LINE_INPUT mode is also enabled, backspace, carriage return, and linefeed characters are handled by the system.
ENABLE_QUICK_EDIT_MODE
ENABLE_WINDOW_INPUT

Initial window has all values except ENABLE_WINDOW_INPUT enabled.


Win/32 Console Output Mode options:

ENABLE_PROCESSED_OUTPUT		Characters written by the WriteFile or WriteConsole function or echoed by the ReadFile or ReadConsole function are examined for ASCII control sequences and the correct action is performed. Backspace, tab, bell, carriage return, and linefeed characters are processed.
ENABLE_WRAP_AT_EOL_OUTPUT	When writing with WriteFile or WriteConsole or echoing with ReadFile or ReadConsole, the cursor moves to the beginning of the next row when it reaches the end of the current row. This causes the rows displayed in the console window to scroll up automatically when the cursor advances beyond the last row in the window. It also causes the contents of the console screen buffer to scroll up (discarding the top row of the console screen buffer) when the cursor advances beyond the last row in the console screen buffer. If this mode is disabled, the last character in the row is overwritten with any subsequent characters.

ENABLE_INSERT_MODE

 */

		/*----------------------------------------------*/
		/*		tty_handler_routine		*/
		/*----------------------------------------------*/

	static BOOL WINAPI tty_handler_routine( DWORD dwCtrlType )
		{
		int	action ;
		int	break_type ;

		/*------------------------------------------------------*/
		/*  Each signal is controllable with individual		*/
		/*  'sig_action_xxxx' variable with common actions:	*/
		/*							*/
		/*		  0 = ignore signal			*/
		/*		 -1 = VC_BREAK or VC_INT		*/
		/*		  1 = VC_EXIT				*/
		/*------------------------------------------------------*/

		action = SIG_UNDEF ;		/*  assume undefined	*/
		break_type = VC_BREAK ;		/*  default to VC_BREAK	*/
		switch( dwCtrlType )
			{
#ifdef	_WTF_
		case CTRL_C_EVENT:
			action = sig_action_break ;
			break_type = sig_char_break ;
			break ;

		case CTRL_BREAK_EVENT:
			action = sig_action_int ;
			break_type = sig_char_int ;
			break ;

		case CTRL_CLOSE_EVENT:
			action = sig_action_close ;
			break ;

		case CTRL_LOGOFF_EVENT:
			action = sig_action_logoff ;
			break ;

		case CTRL_SHUTDOWN_EVENT:
			action = sig_action_quit ;
#endif	// _WTF_

		default:
			action = action ;	/*  <for debug $$$>  */
			}

		switch ( action )
			{
		case SIG_UNDEF :
			break ;

		case SIG_VC:
			vc_break_seen = TRUE ;
			stop_cpu = break_type ;	/* $$$ force to <break>? */
			stop_cpu = VC_BREAK ;
			async_event = 1 ;
			break ;

		case SIG_IGNORE:
			tty_int = break_type ;  /*  save possible keyboard fake char  */
			/*
			 * event_save = event_left ;
			 * event_left = 1L ;
			 */
			break ;

		case SIG_EXIT:
			vc_break_seen = TRUE ;
			stop_cpu = VC_EXIT ;
			async_event = 1 ;

		default:
			stop_cpu = stop_cpu ;	/*  <for debug $$$>  */
			}
#ifdef PRODUCT_IAC
		if (async_event)
			{
			idle_eventOccurred( 1, NULL ) ;
			}
#endif	/*  PRODUCT_IAC  */

		return( (action == SIG_EXIT)? FALSE : TRUE ) ;
		}	/*  end of 'tty_handler_routine'  */


	/*==============================================================*/
	/*			      tty_init				*/
	/*==============================================================*/

PUBLIC int tty_init( void )
	{
	if ( tty_inited )
		{
		return ( -1 ) ;
		}
	
	tty_int = -1 ;
	tty_std_input = GetStdHandle( STD_INPUT_HANDLE ) ;
	if ( tty_std_input == INVALID_HANDLE_VALUE )
		{
		return ( -1 ) ;
		}
	if ( ! GetConsoleMode(tty_std_input,&tty_saved_mode) )
		{
		return ( -1 ) ;
		}
	/*  set up console interrupts  */
	if ( ! SetConsoleCtrlHandler(tty_handler_routine,TRUE) )
		{
		return ( -1 ) ;
		}
//###	tty_wincursor( FALSE ) ;
	setbuf( stdout, NULL ) ;	/*  Watcom:  don't buffer console output  */
	tty_inited = TRUE ;
	return ( 0 );
	}	/*  end of 'tty_init'  */


	/*==============================================================*/
	/*			      tty_term				*/
	/*==============================================================*/

PUBLIC int tty_term( void )
	{
	if (! tty_inited)
		{ return ( -1 ) ; }
	tty_inited = 0 ;
	if (! SetConsoleMode(tty_std_input,tty_saved_mode))
		{ return ( -1 ) ; }
	tty_std_input = INVALID_HANDLE_VALUE ;
	/*  what about TTY output?  */
	return ( 0 ) ;
	}	/*  end of 'tty_term'  */


	/*==============================================================*/
	/*			     tty_runstate			*/
	/*==============================================================*/

PUBLIC int tty_runstate( void )
	{
#if	defined(_NOT_YET_)
	if ( ! tty_init )
		{ return ( -1 ) ; }
	if ( ! GetConsoleMode(tty_std_input,&tty_saved_mode) )
		{ return ( -1 ) ; }
	mode &= ~(ENABLE_PROCESSED_INPUT) ;	/*  assume no <control/C> handling  */
	if ( sig_action_break != 0 )
		{
		/*  we want <control/C> breaks to be signalled		*/

		mode |= (DWORD) (ENABLE_PROCESSED_INPUT) ;
		}
	SetConsoleMode( GetStdHandle(STD_INPUT_HANDLE),  mode ) ;
//	if ( ! SetConsoleMode(tty_std_input,TTY_RAW_MODE) )
		{ return ( -1 ) ; }
	if ( ! SetConsoleCtrlHandler(tty_handler_routine,TRUE) )
		{ return ( -1 ) ; }
#endif	/*  _NOT_YET_  */
	DWORD		mode ;

	/*
	check	sig_action_break in case changed by user in VC
	 */
	GetConsoleMode( GetStdHandle(STD_INPUT_HANDLE), &mode ) ;
//bkr	mode &= ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT) ;

	mode &= ~(ENABLE_PROCESSED_INPUT) ;	/*  assume no <control/C> handling  */
	if ( sig_action_break != 0 )
		{
		/*  we want <control/C> breaks to be signalled		*/

		mode |= (DWORD) (ENABLE_PROCESSED_INPUT) ;
		}
	SetConsoleMode( GetStdHandle(STD_INPUT_HANDLE),  mode ) ;
	return ( 0 );
	}	/*  end of 'tty_runstate'  */


	/*==============================================================*/
	/*			     tty_cmdstate			*/
	/*==============================================================*/

PUBLIC int tty_cmdstate( void )
	{
#if	defined(_NOT_YET_)
	if ( ! tty_init )
		{ return ( -1 ) ; }
	if ( ! SetConsoleMode(tty_std_input,tty_saved_mode) )
		{ return ( -1 ) ; }
	if ( ! SetConsoleCtrlHandler(tty_handler_routine,TRUE) )
		{ return ( -1 ) ; }
#endif	/*  _NOT_YET_  */
	DWORD		mode ;

	if ( ! tty_init )
		{ return ( -1 ) ; }
	SetConsoleCtrlHandler( tty_handler_routine, TRUE ) ;
	GetConsoleMode( GetStdHandle(STD_INPUT_HANDLE), &mode ) ;
//bkr	mode &= ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT) ;
//bkr	mode |=  (ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT) ;
 
	mode |= (ENABLE_PROCESSED_INPUT) ;	/*  assume <control/C> handling  */
	SetConsoleMode( GetStdHandle(STD_INPUT_HANDLE),  mode ) ;
	return ( 0 );
	}	/*  end of 'tty_cmdstate'  */


	/*==============================================================*/
	/*			     tty_linestate			*/
	/*==============================================================*/

PUBLIC int tty_linestate( void )
	{
	DWORD		mode ;

	if (! tty_init)
		{ return ( -1 ) ; }
	SetConsoleCtrlHandler( tty_handler_routine, TRUE ) ;
	GetConsoleMode( GetStdHandle(STD_INPUT_HANDLE), &mode ) ;
	mode |= (ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT) ;
 	mode |= (ENABLE_PROCESSED_INPUT) ;	/*  assume <control/C> handling  */
	SetConsoleMode( GetStdHandle(STD_INPUT_HANDLE),  mode ) ;
	return ( 0 );
	}	/*  end of 'tty_linestate'  */


	/*==============================================================*/
	/*			     tty_restore			*/
	/*==============================================================*/

PUBLIC int tty_restore( void )
	{
	if (! tty_inited)
		{ return ( -1 ) ; }
	if (SetConsoleMode(tty_std_input,tty_saved_mode))
		{ return ( -1 ) ; }
	SetConsoleCtrlHandler( tty_handler_routine, FALSE ) ;
	ShowCursor( TRUE ) ;
	return ( 0 );
	}	/*  end of 'tty_restore'  */


/*
#define PERR( bSuccess, api )	{ if (!(bSuccess)) perr(__FILE__, __LINE__, api, GetLastError()) ; }
 */

#define	PERR( bSuccess, api )

extern void perr( char *szFileName, int line, char *szApiName, DWORD dwError ) ;


	/*==============================================================*/
	/*			     tty_kready				*/
	/*==============================================================*/

PUBLIC int tty_kready( int fd )
	{
	/*--------------------------------------------------------------*/
	/* Is a character ready on a TTY file?				*/
	/*								*/
	/* Assume that specified channel is a TTY-type device, and do	*/
	/* an "instantaneous" read of the device/file.  If no character	*/
	/* is ready, some type of system call error or if a disk file	*/
	/* at EOF, return -1; otherwise return character (8-bit).	*/
	/*								*/
	/*  enter:	fd		UNIX-style channel to test	*/
	/*								*/
	/*  return:	 -1		error [read protected?]		*/
	/*		  0		no character ready		*/
	/*		char + 0x0100	character returned		*/
	/*								*/
	/* Notes:	MS-DOS systems must have main console set to	*/
	/*		"raw" mode, or else a whole line may be read	*/
	/*		in by DOS just to get a single character(!).	*/
	/*--------------------------------------------------------------*/

	_WH_UNUSED_( fd )

	if (fd == 0)
		{
		if (tty_int != -1)
			{
			int	a ;

			a = tty_int ;			/*  console interrupt	*/
			tty_int = -1 ;			/*  of some type	*/
			return ( ((a & 0x00FF) | 0x0100) ) ;
			}
		if (kbhit() == 0)
			{ return ( 0 ) ; }		/*  nothing ready for us*/
		return ( (int) ( ((GCHAR & 0x00FF) | 0x0100) ) ) ;  /*  return waiting char  */
		}
	/*  not console - I don't know what to do in this version yet  */

	return ( 0 ) ;
	}	/*  end of 'tty_kready'  */


	/*==============================================================*/
	/*			      tty_gchar				*/
	/*==============================================================*/

PUBLIC int tty_gchar( int fd )
	{
	int		c ;
	int		a ;

	/*--------------------------------------------------------------*/
	/* Wait for and read next character from an assumed TTY-type.	*/
	/*								*/
	/* enter:	fd		UNIX-style channel to test	*/
	/*								*/
	/* return:	-1		error in read			*/
	/*		!= -1		next character from file	*/
	/*--------------------------------------------------------------*/

	a = 1 ;
	if (fd != 0)
		{ a = read( fd, (char *) &c, (int) 1 ) ; }
	else if (tty_int != -1)
		{
		c = tty_int ;		/*  console interrupt of some	*/
		a = 1 ;			/*  type or another		*/
		tty_int = -1 ;
		}
	else
		{
		c = (int) ( GCHAR & 0x00FF ) ;
		}
	if ( c != 1)
		{ c = -1 ; }
	return ( c ) ;
	}	/*  end of 'tty_gchar'  */

#elif	defined(_WH_UNIX_)

	/****************************************************************/
	/*			POSIX (U*IX) tty routines		*/
	/****************************************************************/

#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <termios.h>

static struct termios	org_state	= { 0 } ;	/* original TTY state		*/
static struct termios	cmd_state	= { 0 } ;	/* virtual console state	*/
static struct termios	run_state	= { 0 } ;	/* emulator state (raw mode)	*/
static struct termios	rdl_state	= { 0 } ;	/* line input state (processed)	*/


	/*==============================================================*/
	/*			      tty_init				*/
	/*==============================================================*/

//### #define	TTY_INIT_ERROR( SIG, MSG )	if ((int)signal(SIG,int_handler) == -1) \
//### 					{ \
//### 					printf("\n>>> CONSOLE subsystem tty_init(): error %d defining console  \
//### 						" MSG " handler <<< \n", errno ) ; \
//### 					return ( -1 ) ; \
//### 					}
 

#define	TTY_INIT_ERROR( SIG, MSG )	signal(SIG,int_handler) ;  /* post-1980 systems do not have consistent error return */


PUBLIC int tty_init( void )
	{
	int		result ;

	/*--------------------------------------------------------------*/
	/*  return:	-1		system already initialized,	*/
	/*				error getting init'l TTY state	*/
	/*		 0		good status			*/
	/*--------------------------------------------------------------*/

	result = -1 ;
	if (tty_inited)
		{ return ( -1 ) ; }

	/*  set up console interrupts  */


//#	TTY_INIT_ERROR( SIGINT  , "interrupt" )
//#	TTY_INIT_ERROR( SIGQUIT , "quit" )
//#	TTY_INIT_ERROR( SIGABRT , "abort" )
#if	defined(SIGBREAK)
//#	TTY_INIT_ERROR( SIGBREAK, "break" )  /* [what about situation where SIGBREAK == SIGINT?] */
#endif	/*  SIGBREAK  */

	if ( tcgetattr(STDIN_FILENO,&org_state) >= 0 )
		{
		run_state = org_state ;			/* init 'run' state	*/
		rdl_state = org_state ;			/* and 'rdl' state	*/

							/*--- rdl state */
		rdl_state.c_lflag |=  (ECHO  | ECHOE | ICANON | IEXTEN | ISIG) ;
		rdl_state.c_iflag &= ~(ICRNL | IGNCR | INLCR) ;
		rdl_state.c_lflag |=  (ICRNL) ;		/* translate <CR> to <NL> */
		// (what about IGNBRK, BRKINT, etc.?)

							/*--- run state */
		run_state.c_lflag &= ~(ECHO | ICANON | IEXTEN) ;
		run_state.c_lflag |=  (ISIG) ;

		run_state.c_oflag &= ~(OPOST) ;

		run_state.c_iflag &= ~(IGNBRK | ICRNL | IGNCR | INLCR) ;
		run_state.c_iflag |=  (BRKINT) ;
								/* no cr conversion */
		run_state.c_cc[VINTR]	= sig_char_int ;	/* interrupt	*/
		run_state.c_cc[VQUIT]	= sig_char_quit ;	/* quit		*/
		run_state.c_cc[VERASE]	= 0377 ;
		run_state.c_cc[VKILL]	= 0377 ;
		run_state.c_cc[VEOF]	= 0377 ;
		run_state.c_cc[VEOL]	= 0377 ;
#if	defined(VEOL2)
		run_state.c_cc[VEOL2]	= 0377 ;		/* 2nd EOL code  */
#endif
#if	defined(VSTART)
		run_state.c_cc[VSTART]	= 0377 ;		/* no host sync */
#endif
#if	defined(VSUSP)
		run_state.c_cc[VSUSP]	= 0377 ;
#endif
#if	defined(VSTOP)
		run_state.c_cc[VSTOP]	= 0377 ;
#endif
#if	defined(VREPRINT)
		run_state.c_cc[VREPRINT]= 0377 ;		/* no specials */
		run_state.c_cc[VDISCARD]= 0377 ;
		run_state.c_cc[VWERASE]	= 0377 ;
		run_state.c_cc[VLNEXT]	= 0377 ;
#endif
		run_state.c_cc[VMIN]	= 0 ;			/* no waiting */
		run_state.c_cc[VTIME]	= 0 ;
#if	defined(VDSUSP)
		run_state.c_cc[VDSUSP]	= 0377 ;
#endif
#if	defined(VSTATUS)
		run_state.c_cc[VSTATUS]	= 0377 ;
#endif
							/*--- cmd state */
		cmd_state		= rdl_state ;	/*  VC command state	*/
		cmd_state.c_cc[VMIN]	= 1 ;		/*  is synchronous, one	*/
							/*  character		*/

		tty_inited	= TRUE ;		/*  we're alive!	*/
		result		= 0 ;			/*  return good status	*/
		}	
	return ( result ) ;				/*  return final answer	*/
	}	/*  end of 'tty_init'  */


	/*==============================================================*/
	/*			      tty_term				*/
	/*==============================================================*/

PUBLIC int tty_term( void )
	{
	if (tty_inited)
		{
		tty_restore() ;
		tty_inited = FALSE ;
		}
	return ( 0 ) ;
	}	/*  end of 'tty_term'  */


	/*==============================================================*/
	/*			     tty_runstate			*/
	/*==============================================================*/

PUBLIC int tty_runstate( void )
	{
	/*--------------------------------------------------------------*/
	/*  return:	-1		system already initialized,	*/
	/*				error getting init'l TTY state	*/
	/*		 0		good status			*/
	/*--------------------------------------------------------------*/

	run_state.c_cc[VINTR] = sig_char_int ;	/* (in case changed by user) */
	run_state.c_cc[VQUIT] = sig_char_quit ;	/* (in case changed by user) */

	if ( tcsetattr(STDIN_FILENO,TCSAFLUSH,&run_state) < 0 )
		{ return ( -1 ) ; }
	fcntl( STDIN_FILENO, F_SETFL, (fcntl(STDIN_FILENO,F_GETFL,0) | O_NONBLOCK) ) ;
	return ( 0 ) ;
	}	/*  end of 'tty_runstate'  */


	/*==============================================================*/
	/*			     tty_cmdstate			*/
	/*==============================================================*/

PUBLIC int tty_cmdstate( void )
	{
	if (! tty_inited)
		{ return ( -1 ) ; }
	if (tcsetattr(STDIN_FILENO,TCSANOW,&cmd_state) < 0)
		{ return ( -1 ) ; }
	fcntl( STDIN_FILENO, F_SETFL, (fcntl(STDIN_FILENO,F_GETFL,0) & ~O_NONBLOCK) ) ;
	return ( 0 ) ;
	}	/*  end of 'tty_cmdstate'  */


	/*==============================================================*/
	/*			     tty_linestate			*/
	/*==============================================================*/

PUBLIC int tty_linestate( void )
	{
	// ECHO | ICANON | IEXTEN
	// ISIG
	// OPOST
	if (! tty_inited)
		{ return ( -1 ) ; }
	if (tcsetattr(STDIN_FILENO,TCSANOW,&rdl_state) < 0)
		{ return ( -1 ) ; }
	fcntl( STDIN_FILENO, F_SETFL, (fcntl(STDIN_FILENO,F_GETFL,0) & ~O_NONBLOCK) ) ;
	return ( 0 ) ;
	}


	/*==============================================================*/
	/*			     tty_restore			*/
	/*==============================================================*/

PUBLIC int tty_restore( void )
	{
	if (! tty_inited)
		{ return ( -1 ) ; }
	return ( tcsetattr(STDIN_FILENO,TCSANOW,&org_state) ) ;
	}	/*  end of 'tty_restore'  */


	/*==============================================================*/
	/*			     tty_kready				*/
	/*==============================================================*/

PUBLIC int tty_kready( int fd )
	{
	register int		a ;
	int			flags ;
	unsigned char		c ;

	/*--------------------------------------------------------------*/
	/* Is a character ready on a TTY file?				*/
	/*								*/
	/* Assume that specified channel is a TTY-type device, and do	*/
	/* an "instantaneous" read of the device/file.  If no character	*/
	/* is ready, some type of system call error or if a disk file	*/
	/* at EOF, return -1; otherwise return character (8-bit).	*/
	/*								*/
	/*  enter:	fd		UNIX-style channel to test	*/
	/*								*/
	/*  return:	 -1		error [read protected?]		*/
	/*		  0		no character ready		*/
	/*		char + 0x0100	character returned		*/
	/*--------------------------------------------------------------*/

	flags  = fcntl( fd, F_GETFL, 0 ) ;	/*  get original flags	*/
	fcntl( fd, F_SETFL, (flags & (~O_NONBLOCK) ) ) ;
	a = read( fd, (char *) &c, 1 ) ;	/*  try to read 1 char	*/
	fcntl( fd, F_SETFL, flags ) ;		/*  restore prev flags	*/
	if (a == 1)
		{ a = (c & 0x00FF) | 0x0100 ; }	/*  got our character!	*/
	return ( a ) ;				/*  return the result !  */
	}	/*  end of 'tty_kready'  */


	/*==============================================================*/
	/*			      tty_gchar				*/
	/*==============================================================*/

PUBLIC int tty_gchar( int fd )
	{
	int		c ;
	int		a ;

	/*--------------------------------------------------------------*/
	/* Wait for and read next character from an assumed TTY-type.	*/
	/*								*/
	/* enter:	fd		UNIX-style channel to test	*/
	/*								*/
	/* return:	-1		error in read			*/
	/*		!= -1		next character from file	*/
	/*--------------------------------------------------------------*/

	a = read( fd, (char *) &c, (int) 1 ) ;
	if (a != 1)
		{ c = -1 ; }
	return ( c ) ;
	}	/*  end of 'tty_gchar'  */


	/*  emulate DOS/Win console char I/O routines	*/


	/*==============================================================*/
	/*				putch				*/
	/*==============================================================*/

PUBLIC int putch( int kar )
	{
	int	a ;
	char	t ;

	t = (char) kar ;
	a = write( fileno(stdout), &t, 1 ) ;
	if ( a != 1 )
		{ a = -1 ; }
	else
		{ a = (int)(unsigned)(unsigned char) t ; }
	return ( a ) ;
	}	/*  end of 'putch'  */


	/*==============================================================*/
	/*				getch				*/
	/*==============================================================*/

PUBLIC int getch( void )
	{
	int	a ;
	char	t ;


	a = read( fileno(stdin), &t, 1 ) ;
	if (a == 1)
		{ a = (int)(unsigned)(unsigned char) t ; }
	else
		{ a = -1 ; }
	return ( a ) ;
	}	/*  end of 'getch'  */


	/*==============================================================*/
	/*				getche				*/
	/*==============================================================*/

PUBLIC int getche( void )
	{
	int	kar ;
	/*  not yet implemented  */

	kar = getch() ;
	if (kar >= 0)
		{ putch( kar ) ; }
	return ( kar ) ;
	}	/*  end of 'getche'  */


	/*==============================================================*/
	/*				kbhit				*/
	/*==============================================================*/

PUBLIC int kbhit( void )
	{
	return ( tty_kready(STDIN_FILENO) ) ;
	}	/*  end of 'kbhit'  */


#endif	/*  _WH_UNIX_  */


/************************************************************************/
/*				end of CONSOLE.C			*/
/************************************************************************/

