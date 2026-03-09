/************************************************************************/
/*									*/
/*			      C O N S O L E . H				*/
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

#ifndef	_CONSOLE_H_

#define	_CONSOLE_H_


#undef	GBL_DEF
#undef	GBL_INIT


#ifdef	_CONSOLE_C_

#define	GBL_DEF		PUBLIC		/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _CONSOLE_C_  */


C_NAME_BEGIN

	/*==============================================================*/
	/*		       CONSOLE global variables			*/
	/*==============================================================*/

			/* <none in this release> */


	/*==============================================================*/
	/*		       CONSOLE global prototypes		*/
	/*==============================================================*/

GBL_DEF int	tty_init	( void					) ;
GBL_DEF	int	tty_term	( void					) ;
GBL_DEF int	tty_runstate	( void					) ;
GBL_DEF int	tty_cmdstate	( void					) ;
GBL_DEF	int	tty_linestate	( void					) ;
GBL_DEF int	tty_restore	( void					) ;
GBL_DEF int	tty_kready	( int fd				) ;
GBL_DEF int	tty_gchar	( int fd				) ;
GBL_DEF	int	tty_title	( char *				) ;

#if	! defined(WIN32) && ! defined(_WIN32)

GBL_DEF int	kbhit		( void					) ;
GBL_DEF int	putch		( int kar				) ;
GBL_DEF int	getch		( void					) ;
GBL_DEF int	getche		( void					) ;

#endif	/*  ! WIN32 && ! _WIN32  */

C_NAME_END


#endif	/*  _CONSOLE_H_  */


/************************************************************************/
/*				end of CONSOLE.H			*/
/************************************************************************/
