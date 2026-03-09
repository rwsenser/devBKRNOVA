/************************************************************************/
/*									*/
/*			     D I R E N T R Y . H			*/
/*									*/
/************************************************************************/
/*									*/
/*		     Copyright (C) 2007-2008  SimuLogics		*/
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

#ifndef	_DIRENTRY_H_

#define	_DIRENTRY_H_


#if	defined(WIN32) || defined(_WIN32)
						/*----------------------*/
						/*        Windows	*/
						/*----------------------*/
#include <io.h>


#else
						/*----------------------*/
						/*	U*IX/Linux	*/
						/*----------------------*/
#include <sys/types.h>
#include <dirent.h>


#endif	/*  defined(WIN32) || defined(_WIN32)  */


		/*--------------------------------------*/
		/*	Directory information sizes	*/
		/*--------------------------------------*/

#define	DIR_FILE	void			/*  our cookie's type	*/

#if	defined(MAXNAMLEN)			/*  max name length	*/
#define	DIR_NAME_MAX	MAXNAMLEN
#elif	defined(NAME_MAX)
#define	DIR_NAME_MAX	NAME_MAX
#elif	defined(STRING_SIZE)
#define	DIR_NAME_MAX	STRING_SIZE
#else
#define	DIR_NAME_MAX	4096
#endif


	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/

#define	PUBLIC
#define	PRIVATE		static


#ifndef	C_NAME_BEGIN

#ifdef	__cplusplus
#define	C_NAME_BEGIN	extern "C" {    /*  inhibit C++ name mangling  */
#define	C_NAME_END		   }
#else
#define	C_NAME_BEGIN
#define	C_NAME_END
#endif	/*  __cplusplus  */

#endif	/*  C_NAME_BEGIN  */


#undef	GBL_DEF
#undef	GBL_INIT


#ifdef	_DIRENTRY_C_

#define	GBL_DEF		PUBLIC		/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _DIRENTRY_C_  */


C_NAME_BEGIN

	/*==============================================================*/
	/*		      DIRENTRY global variables			*/
	/*==============================================================*/

			/*  <none in this version>  */


	/*==============================================================*/
	/*		      DIRENTRY global prototypes		*/
	/*==============================================================*/

GBL_DEF DIR_FILE * dir_open	( const char * fileName			) ;
GBL_DEF int	dir_close	( DIR_FILE * dp				) ;
GBL_DEF	char *	dir_read	( DIR_FILE * dp, char * namePtr, int nameSize ) ;

C_NAME_END


#endif	/*  _DIRENTRY_H_  */


/************************************************************************/
/*			      end of DIRENTRY.H				*/
/************************************************************************/
