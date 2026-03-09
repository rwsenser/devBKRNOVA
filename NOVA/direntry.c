/************************************************************************/
/*									*/
/*			     D I R E N T R Y . C			*/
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

#define	_DIRENTRY_C_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "direntry.h"


/*

	- U*IX/Linux default directory fix for 'dir_open()' - "./"
	- protection checks for other U*IX/Linux routines
	- note _WIN32 determines compilation for MS Windows, else <other OS>
	- removed OS2, MS-DOS and VMX support due to lack of interest.

00.00.00,  2008-Feb-05
	- initial release.

notes:
	- only string to directory entry name returned as many U*IXes
	  do not return other information(!), so get next name and
	  use 'access()' to get full entry info.
	- Initial implementation is not thread-safe.
	- 'strnicpy()' may not exist in some u*ixes, so local
	  'dir_strncpy()' used to eliminate annoyances.
	- current directory is assumed.

todo:
	- <nothing?>


macros:
	WIN32			environment-defined if MS Windows
	_WIN32			or environment-defined if MS Windows
	C_NAME_BEGIN		environment-defined if C++ compiler

	_DIRENTRY_H_
	_DIRENTRY_C_

	DIR_NAME_MAX		defined in .h file for max string length

	_TEST_DIRENTRY_		define to compile integral test program

	PUBLIC			vestigal Wild Hare compatilibity defines
	STATIC
	GBL_DEF
	GBL_INIT
 */


	/*--------------------------------------------------------------*/
	/*			local prototypes			*/
	/*--------------------------------------------------------------*/

			/*  <none in this version>  */


#if	defined(WIN32) || defined(_WIN32)
							/*----------------------*/
							/*        Windows	*/
							/*----------------------*/


typedef struct
	{
	int			dFirstRead ;
	long			dFile ;
	struct _finddata_t	dLast ;
	}    Dir_file ;


	/*==============================================================*/
	/*			      dir_open				*/
	/*==============================================================*/

PUBLIC DIR_FILE * dir_open( const char * fileName )
	{
	long			hFile ;
	struct _finddata_t	c_file ;
	Dir_file *		dp ;

	/*	A NULL name pointer by default opens the current	*/
	/*	directory.						*/

	if (! (fileName) )
		{ fileName = "*" ; }
	hFile = _findfirst( fileName, &c_file ) ;
	if ( hFile == -1L )
		{ return ( NULL ) ; }
	dp = malloc( sizeof(Dir_file) ) ;
	if ( ! (dp) )
		{
		_findclose( hFile ) ;
		return ( NULL ) ;
		}
	dp->dFile	= hFile ;
	dp->dLast	= c_file ;
	dp->dFirstRead	= 0 ;
	dp->dLast	= c_file ;
	return ( (DIR_FILE *) dp ) ;
	}	/*  end of 'dir_open'  */


	/*==============================================================*/
	/*			      dir_close				*/
	/*==============================================================*/

PUBLIC int dir_close( DIR_FILE * dp )
	{
	int			a ;

	a = -1 ;			/*  (assume invalid DIR_FILE *)  */
	if (dp)
		{
		a = _findclose( ((Dir_file *)dp)->dFile ) ;
		if ( a == 0 )
			{ free( dp ) ; }
		}
	return ( a ) ;
	}	/*  end of 'dir_close'  */


	/*==============================================================*/
	/*			      dir_read				*/
	/*==============================================================*/

PUBLIC char * dir_read( DIR_FILE * dp, char * namePtr, int nameSize )
	{
	int		a ;

	if (! (dp))
		{ return ( NULL ) ; }
	if ( ((Dir_file *)dp)->dFirstRead )
		{
		a = _findnext( ((Dir_file *)dp)->dFile , & ((Dir_file *)dp)->dLast ) ;
		if ( a != 0 )
			{ return ( NULL ) ; }
		}
	((Dir_file *)dp)->dFirstRead = 1 ;
	strncpy( namePtr, & ((Dir_file *)dp)->dLast.name[0], ((nameSize < DIR_NAME_MAX)? nameSize : DIR_NAME_MAX) ) ;
	return ( namePtr ) ;
	}	/*  end of 'dir_read'  */

#else
							/*----------------------*/
							/*	  U*IX'es	*/
							/*----------------------*/


		/*----------------------------------------------*/
		/*		      dir_strncpy		*/
		/*----------------------------------------------*/

	static char * dir_strncpy( char * dst, char * src, size_t max )
		{
		/*------------------------------------------------------*/
		/*  copy up to 'max' bytes in a string (or until EOS).	*/
		/*------------------------------------------------------*/

		if ((dst != NULL) && (src != NULL))
		    if (max > 0)
			{
			while ( (*(dst++) = *(src++)) && (max--) )
				;
			}
		return ( dst ) ;
		}	/*  end of 'strncpy'  */


	/*==============================================================*/
	/*			      dir_open				*/
	/*==============================================================*/

PUBLIC DIR_FILE * dir_open( const char * fileName )
	{
	if (! (fileName) )
		{ fileName = "./" ; }	/* (default U*IX/Linux current directory) */
	return ( (DIR_FILE *) opendir(fileName) ) ;
	}	/*  end of 'dir_open'  */


	/*==============================================================*/
	/*			      dir_close				*/
	/*==============================================================*/

PUBLIC int dir_close( DIR_FILE * dp )
	{
	if (dp)
		{ closedir((DIR *)dp) ; }
	return ( 0 ) ;
	}	/*  end of 'dir_close'  */


	/*==============================================================*/
	/*			      dir_read				*/
	/*==============================================================*/

PUBLIC char * dir_read( DIR_FILE * dp, char * namePtr, int nameSize )
	{
	int		a ;
	struct dirent *	dirp ;
	if (namePtr)
		{
		dirp = readdir( (DIR *) dp ) ;
		if (! (dirp))
			{ return ( NULL ) ; }
		dir_strncpy( namePtr, &dirp->d_name[0], ((nameSize < DIR_NAME_MAX)? nameSize : DIR_NAME_MAX) ) ;
		}
	return ( namePtr ) ;
	}	/*  end of 'dir_read'  */

#endif	/*  defined(WIN32) || defined(_WIN32)  */


#if	defined(_TEST_DIRENTRY_)

	/*==============================================================*/
	/*				main				*/
	/*==============================================================*/

int main( int argc, char * argv[] )
	{
	DIR_FILE *	dp ;
	char		entry[DIR_NAME_MAX];

	printf( "DIR_NAME_MAX: %d \n", DIR_NAME_MAX ) ;
	dp = dir_open( "./" ) ;
	if (dp)
		{
		while ( dir_read(dp,entry,(sizeof(entry)-1)) )
			{ printf( "%s \n", entry ) ; }
		dir_close( dp ) ;
		}
	return ( 0 ) ;
	}	/*  end of 'main'  */

#endif	/*  _TEST_DIRENTRY_  */


/************************************************************************/
/*			      end of DIRENTRY.C				*/
/************************************************************************/
