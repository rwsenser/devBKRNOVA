/************************************************************************/
/*									*/
/*		             F I L E N A M E . C			*/
/*									*/
/************************************************************************/
/*									*/
/*	             Copyright (C) 1987-2008  SimuLogics		*/
/*			All rights reserved worldwide			*/
/*									*/
/*	These  coded  instructions,  statements and computer programs	*/
/*	contain unpublished proprietary information of SimuLogics,	*/
/*	and are protected by United States of America Copyright Law.	*/
/*	They may NOT be disclosed to third parties, or copied, or 	*/
/*	duplicated in any form,	in whole or part,  without the prior 	*/
/*	written consent of SimuLogics.					*/
/*									*/
/************************************************************************/

#define	_FILENAME_C_

//### #include "whport.h"

#include "nova_defs.h"

	// determine modern environment...

#ifdef	_WIN32
#undef	_WH_UNIX_
#else
#define	_WH_UNIX_	1
#endif

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>

#include "logtran.h"
#include "whstring.h"

#include "filename.h"

/*
controlling macro defs:

	_WH_DOS_
	_OS_2_
	_WH_UNIX_
	_WH_VMS_
	_WH_AOS_

compiler specific:

	MSDOS
	__TURBOC__

 */

/*
2008-Jul-42
	- two path list separator characters (';' and ',') may now be used rather than just
	  the previous ';' character. 
 */


#if	! defined(_WH_UNIX_)

#define	FILE_CONIN	"CON"
#define	FILE_CONOUT	"CON"
#define	FILE_PRINTER1	"LPT1"
#define	FILE_PRINTER2	"LPT2"
#define	FILE_PRINTER3	"LPT3"
#define	FILE_NULL	"NUL"

#define	_DIR_PATH_CHR_	';'		/*  path separator characters  */
#define	_DIR_PATH_CHR2_	','

#define	_DIR_SEP_CHR_	'\\'		/*  native OS directory separator characters  */
#define	_DIR_SEP_CHR2_	'/'

#if	! defined(_WH_CONSOLE_)

#define	FN_DEFAULT	FN_DOS | FN_NO_COLONS

#else

#define	FN_DEFAULT	FN_NO_COLONS

#endif


#else		/*  _WH_UNIX_  */

#define	FILE_CONIN	"/dev/tty"
#define	FILE_CONOUT	"/dev/tty"
#define	FILE_PRINTER1	"/dev/lp0"
#define	FILE_PRINTER2	"/dev/lp1"
#define	FILE_PRINTER3	"/dev/lp2"
#define	FILE_NULL	"/dev/null"

#define	FN_DEFAULT	FN_NO_COLONS

#define	_DIR_PATH_CHR_	':'
#define	_DIR_PATH_CHR2_	','

#define	_DIR_SEP_CHR_	'/'
#define	_DIR_SEP_CHR2_	'/'

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

#endif	/*  ! _WH_UNIX_  */


#undef	FN_DEFAULT
#define	FN_DEFAULT	0			/*#### do nothing in this rev ###*/



PRIVATE	Boolean		fn_debug = FALSE ;	/*  for debugging	*/


	/*==============================================================*/
	/*			  global variables			*/
	/*==============================================================*/

#ifndef	FN_DEFAULT

[ ERROR:  FN_DEFAULT file name control word not defined ]

#endif

PUBLIC	L_word	fn_control	= FN_DEFAULT ;	/*  global file name	*/
						/*  conversions/trans-	*/
						/*  lation/manipulation	*/
						/*  control flags	*/

						/*----------------------*/
PUBLIC	char *	fn_lastname ;			/*  for external debug	*/
						/*----------------------*/

	/*--------------------------------------------------------------*/
	/*			  local variables			*/
	/*--------------------------------------------------------------*/

PRIVATE struct
	{
	String		base ;
	char *		path ;
	String		pathStorage ;
	int		deviceType ;
	}    searchContext ;


	/*--------------------------------------------------------------*/
	/*		native OS special file name table		*/
	/*--------------------------------------------------------------*/

PRIVATE struct
	{
	char *		name ;		/*  native special OS file name	*/
	short 		trans_value ;	/*  type of file		*/
	}    native_names [] =
		{
		/*------------------------------------------------------*/
		/*	file name		file type		*/
		/*	------------		---------		*/
		/*------------------------------------------------------*/

		{	FILE_CONIN,		FT_TTY			} ,
		{	FILE_CONOUT,		FT_TTY			} ,
		{	FILE_PRINTER1,		FT_PRINTER		} ,
		{	FILE_PRINTER2,		FT_PRINTER		} ,
		{	FILE_PRINTER3,		FT_PRINTER		} ,
		{	FILE_NULL,		FT_TTY			} ,
		{	NULL,			0			}

		} ;

	/*--------------------------------------------------------------*/
	/*	DG filename to native OS  file name conversion table	*/
	/*--------------------------------------------------------------*/

PRIVATE struct
	{
	char *		log_name ;	/*  original USER file name	*/
	char *		trans_name ;	/*  converted file name		*/
	short 		trans_value ;	/*  type of file		*/
	}    AOS_names [] =
		{
	/*--------------------------------------------------------------*/
	/*	Logical name	translated name		file type	*/
	/*	------------	---------------		---------	*/
	/*--------------------------------------------------------------*/

		/*	AOS generic file names	*/

	{	"@CONSOLE",	FILE_CONIN,		FT_TTY		} ,
	{	"@INPUT",	FILE_CONIN,		FT_TTY		} ,
	{	"@OUTPUT",	FILE_CONOUT,		FT_TTY		} ,
	{	"@DATA",	FILE_CONOUT,		FT_DISK		} ,
	{	"@NULL",	FILE_NULL,		FT_DISK		} ,
	{	"@LPT",		FILE_PRINTER1,		FT_PRINTER	} ,
	{	"@LPT1",	FILE_PRINTER2,		FT_PRINTER	} ,
	{	"@LPT2",	FILE_PRINTER3,		FT_PRINTER	} ,
	{	(char*)NULL,	(char*)NULL,		0		}
		} ;


PRIVATE struct
	{
	char *		log_name ;
	char *		trans_name ;
	short		trans_value ;
	}    RDOS_names [] =
		{
	/*--------------------------------------------------------------*/
	/*	Logical name	translated name		file type	*/
	/*	------------	---------------		---------	*/
	/*--------------------------------------------------------------*/

	{	"$TTI",		FILE_CONIN,		FT_TTY		} ,
	{	"$TTO",		FILE_CONOUT,		FT_TTY		} ,
	{	"$TTI1",	FILE_CONIN,		FT_TTY		} ,
	{	"$TTO1",	FILE_CONOUT,		FT_TTY		} ,
	{	"$LPT",		FILE_PRINTER1,		FT_PRINTER	} ,
	{	"$LPT1",	FILE_PRINTER2,		FT_PRINTER	} ,
	{	"$LPT2",	FILE_PRINTER3,		FT_PRINTER	} ,
	{	(char*)NULL,	(char*)NULL,		0		}
		} ;


	/*--------------------------------------------------------------*/
	/*  DG RDOS (10-character) file name extension to DOS special	*/
	/*  file name extension character conversion table...		*/
	/*								*/
	/*  WARNING:	If any of the converted characters are alpha-	*/
	/*		betic, then the replacement code must be	*/
	/*		modified to make the update case sensitive.	*/
	/*--------------------------------------------------------------*/

PRIVATE	char DG_xlate [][3] =
		{
		/*--------------------------------------*/
		/*	   DG		 MS-DOS		*/
		/*	extension	extension	*/
		/*--------------------------------------*/

		{	'X','D',	'('	} ,	/*  ISAM files	*/
		{	'N','X',	')'	} ,

		{	'P','D',	'{'	} ,	/*  program files */
		{	'D','D',	'}'	} ,

		{	'C','F',	'_'	} ,	/*  combined files */

		{	'\0','\0',	'\0'	} 	/*  end of table  */
		} ;

PRIVATE	String		fn_name ;		/*  last name of	*/
						/*  'fn_find' target.	*/

						/*  Expect routines from WHSTRING.<C,H> and LOGTRAN.<C,H>, plus the	*/
/*  'C' routine 'access', and 'debug' Boolean to properly work.		*/


/*
	{ F | P | T }<file_name>
	[ '{' [ ] '}' ] [ <file_name> ]
 */

		/*--------------------------------------*/
		/*		fn_return		*/
		/*--------------------------------------*/

	PRIVATE int fn_return _FL( ( name, tipe ) )
	    char *	name	_DL
	    int		tipe	_EL
		{
		register char *	p ;

		/*------------------------------------------------------*/
		/* 		       (debug routine)			*/
		/*  display the resulting file name and type if the	*/
		/*  debug option has been set by the user.  Output 	*/
		/*  goes to 'stderr' in this incarnation.		*/
		/*------------------------------------------------------*/

		if ( fn_debug )
			{
			if ( tipe == FT_DISK )
				p = "DISK" ;
			else if ( tipe == FT_TTY )
				p = "TTY" ;
			else if ( tipe == FT_PRINTER )
				p = "PRINTER" ;
			else if ( tipe == FT_PIPE )
				p = "PIPE" ;
			else
				p = "UNKNOWN" ;

			fprintf( stderr, "%s, %s ] \r\n", name, p ) ;
			fflush ( stderr ) ;
			}
		return ( tipe ) ;
		}	/*  end of 'fn_return'  */


		/*--------------------------------------*/
		/*		  fn_vowel		*/
		/*--------------------------------------*/

	PRIVATE char * fn_vowel _FL( ( p ) )
	    char *	p	_EL
		{
		char *		p1 ;
		char *		p2 ;
		char		t ;
		int		a ;
		int		b ;

		/*
		 *  Convert long filename to DOS-oriented file name if possible
		 *  by eliminating vowels in file name.
		 *
		 *  enter:	p		ptr to file name string
		 *
		 *  return:	char *		NULL if name > 8 characters but
		 *				vowel translation not possible,
		 *				ptr to input string that has
		 *				been translated if good trans-
		 *				lation.
		 *
		 *  Last '.' in filename is searched for, so multiple '.' may
		 *  exist in name (although should not be present for true
		 *  MS-DOS systems).
		 *
		 *  Vowels in file name are stripped from end to beginning of
		 *  string.
		 *
		 *  Only enough vowels are stripped to shrink the filename to
		 *  8 characters.
		 */

		p1 = strrchr(p,'.') ;		/*  find last '.'		*/
		if ( p1 != NULL )
			a = (int) (p1 - p) ;	/*  calculate basename size	*/
		else
			{
			a  = strlen(p) ;
			p1 = p + a ;
			}
		if ( a > 8 )
			{
			/*  base name > 8 characters - this will be a 	*/
			/*  problem for DOS.				*/

			t = *p1 ;
			for ( p2 = p, b = 0 ; *p2 != '\0' ; p2++ )
				{
				if ( strchr("aeiouAEIOU",*p2) != NULL )
					b++ ;
				}
			*p1 = t ;
			a -= 8 ;
			if ( b < a )
				{
				/*  can't do vowel magic!	*/

				return ( NULL ) ;
				}

			for ( p1-- ; a > 0 ; p1-- )
			    if ( strchr("aeiouAEIOU",*p1) != NULL )
				{
				strdel(p1,0,1) ;
				a-- ;
				}
			}
		return ( p ) ;	/*  return converted string	*/
		}	/*  end of 'fn_vowel'  */


		/*--------------------------------------*/
		/*		  fn_links		*/
		/*--------------------------------------*/

	PRIVATE char * fn_links _FL( ( p ) )
	    char *	p	_EL
		{
		int		a ;
		String		tmp ;
		FILE *		fp ;

		/*
		 *  Search for <filename>.lnk and use its contents as the
		 *  file name.  This implements a cheap "link" facility
		 *  on systems that don't support links.
		 *
		 *  enter:	p		ptr to file name string
		 *
		 *  return:	char *		NULL if string size overflow,
		 *				or link name overflow or
		 *				indirect chain too long,
		 *				else ptr to either original
		 *				name or modified name.
		 *
		 *		Passed string may be MODIFIED with new
		 *		filename.
		 *
		 *		File name has ".lnk" simply append to original
		 *		name.
		 *
		 *		Recursive or indirect "link chains" are
		 *		supported, may be up to FN_LINK_MAX iterations.
		 *
		 *		If intermediate file name is too long, it
		 *		will be truncated to STRING_SIZE-1.
		 *
		 *		Intermediate file names are 'strclean'ed.
		 *
		 *		An incomplete indirect chain will leave the
		 *		parameter with the ".lnk" extension.
		 */

		for ( a = 0 ; a < FN_LINK_MAX ; a++ )
			{
			if ( (strlen(p) + 3) > STRING_SIZE )
				{
				return ( NULL ) ;	/*  string too long  */
				}
			strcpy ( tmp, p ) ;		
			straddsuffix ( tmp, FN_LINK_EXT ) ;
			fp = fopen( tmp, "r" ) ;
			if ( fp == NULL )
				{
				return ( p ) ;
				}
			if ( fgets(tmp,sizeof(tmp)-1,fp) != NULL )
				{
				tmp[strlen(tmp)-1] = EOS ;
				strclean( tmp ) ;
				strcpy ( p, tmp ) ;
				}
			fclose ( fp ) ;
			}
		return ( NULL ) ;

		}	/*  end of 'fn_link'  */

	/*==============================================================*/
	/*			       fn_prefix			*/
	/*==============================================================*/

PUBLIC int fn_prefix _FL( ( fname, fntable ) )
    char *	fname	_DL
    FN_entry *	fntable	_EL
	{
	char *		pe ;
	char *		p1 ;
	char *		p ;
	char 		t ;
	int		result ;
	FN_entry *	ep ;

	result = FN_PRE_NOPREFIX ;	/*  assume no prefix found	*/
	
	strclean ( fname ) ;
	strquote ( fname ) ;
	strclean ( fname ) ;

	if ( fname[0] == '{' )
	    if ( (pe=strchr(fname,'}')) != NULL )
		{
		/*  found { } pair in the beginning of the file name	*/

		*pe = EOS ;			/* end of our string	*/
		for ( p = &fname[1] ; *p != EOS ; p++ )
			{
			while ( isspace( *p ) )
				p++ ;

			/*  p == 1st char of next token or EOS  */

			for ( p1 = p ; (*p1 != EOS) && (*p1 != ',') && (! isspace(*p1)) ; p1++ )
				;
			/*  p1 == last char of our token, or EOS  */

			t = *p1 ;
			*p1 = EOS ;

			/*  p == 1st char,  p1 == last char  */

			/*
			 * printf( "token: [%s] \n", p ) ;
			 */

			for ( ep = fntable ; ep->fn_option != NULL ; ep++ )
			    if ( stricmp(ep->fn_option,p) == 0 )
				{
				/*  match!  */

				if ( result == FN_PRE_NOMATCH )
					result = 0 ;

				switch ( ep->fn_action )
					{
				case 1:	result  = ep->fn_value ;	break ;
				case 2:	result |= ep->fn_value ;	break ;
					}
				}
			*p1 = t ;
			if ( *(p = p1) == EOS )
				p-- ;
			}
		*pe = '}' ;	/*  restore '}' so 'strdel' works right  */
		strdel( fname, 0, (int)(pe-fname) + 1 ) ;
		}
	return ( result ) ;
	}	/*  end of 'fn_prefix'  */

#ifdef	_SOME_LATER_REV_

	use this table some later rev instead of special char testing,
	part of general file name modification capability (including
	file system specification feature)

PRIVATE FN_entry fn_defaults [] =
		{
		FN_ENTRY_VALUE( "F",	FT_DISK 	)
		FN_ENTRY_VALUE( "P",	FT_PRINTER	)
		FN_ENTRY_VALUE( "T",	FT_TTY		)
		/*  what about pipes?  */
		FN_ENTRY_TERMINATOR
		} ;
#endif

	/*==============================================================*/
	/*			     fn_convert				*/
	/*==============================================================*/

PUBLIC int fn_convert _FL( ( name, tipe ) )
    char *	name	_DL
    int 	tipe	_EL
	{
	register char *		p ;
	register char *		p1 ;
	register char *		p2 ;
	register int 		a ;
	register int		b ;

	/*--------------------------------------------------------------*/
	/*  Convert the passed filename with unspecified type to a	*/
	/*  resultant filename with set file type.			*/
	/*								*/
	/*  If 'tipe' of file(name) already known, then don't convert	*/
	/*  the filename again.  This (correctly) means that only	*/
	/*  'FT_UNKNOWN' files will be converted in this code.		*/
	/*  This allows redundant calls this this routine without doing	*/
	/*  unnecessary conversions.					*/
	/*								*/
	/*  enter:	name		char * to file name (it MAY	*/
	/*				get modified in this code since	*/
	/*				it is passed by REFERENCE, not	*/
	/*				by value, and LOGTRAN is done)	*/
	/*		tipe		type of file this guy really is	*/
	/*								*/
	/*  return:	tipe		type of filename determined	*/
	/*								*/
	/*  NOTE:	'stderr' receives debug information if the	*/
	/*		global Boolean 'debug' is TRUE.			*/
	/*								*/
	/*  WARNING:	The passed 'name' parameter will probably be	*/
	/*		changed by this code in the various tests and	*/
	/*		translations done herein.			*/
	/*								*/
	/*		The passed name's size may also be changed, so	*/
	/*		don't make any assumptions!!!			*/
	/*--------------------------------------------------------------*/
	/*  The steps taken in here are:				*/
	/*								*/
	/*	1)  if tipe is already known, then exit			*/
	/*	2)  strip leading and trailing spaces + quotes		*/
	/*	3)  if string size >= STRING_SIZE			*/
	/*		exit without translation			*/
	/*	4)  truncate the name down to STRING_SIZE characters	*/
	/*	5)  perform filename logical translation		*/
	/*	    (LOGTRAN includes %...% translation as well)	*/
	/*	6)  if name starts with "{x}", check for special	*/
	/*			type designator F/P/T			*/
	/*		a) set tipe to corresponding type		*/
	/*		b) dequote and clean remaining name		*/
	/*		c) return to caller				*/
	/*	7)  if name is "/dev/tty" (case insensitive)		*/
	/*		set type to console				*/
	/*		return to caller				*/
	/*	8)  if name starts with "/dev/tty" or "/dev/lp" or	*/
	/*	    "/dev/" (case insensitive)				*/
	/*		set type to printer				*/
	/*		return to caller				*/
	/*	9)  if file is a special OS file name			*/
	/*		return type to caller				*/
	/*	10) if FN_LINKS specified				*/
	/*		use ".lnk" name to find resolution name		*/
	/*		use partial or full resolution name for rest	*/
	/*		of file name processing				*/
	/*	11) if FN_ALL_UPPER specified				*/
	/*		convert filename to uppercase			*/
	/*	12) if FN_ALL_LOWER specified				*/
	/*		convert filename to lower case			*/
	/*	13) if FN_NO_DOLLAR specified				*/
	/*		convert all '$' characters in name to '_'	*/
	/*	14) if FN_NO_HYPHEN specified				*/
	/*		convert all '-' characters to '_'		*/
	/*	15) if FN_NO_SPACES specified				*/
	/*		convert all ' ' characters to '_'		*/
	/*	16) if name matches a special AOS[/VS] name (*), then	*/
	/*		a) set name to corresponding name		*/
	/*		b) set type to corresponding type		*/
	/*		c) return to caller				*/
	/*	17) if FN_QTY specified and name			*/
	/*	    is in form of RDOS "QTY:x[y]"			*/
	/*		a) modify name to form of "qtyx[y]"		*/
	/*		b) set type to printer				*/
	/*		c) perform filename logical translation		*/
	/*		d) return to caller				*/
	/*	18) if FN_QTY specified and name			*/
	/*	    is in form of AOS[/VS] "@CONx[y[z]]"		*/
	/*		a) modify name to form of "conx[y[z]]"		*/
	/*		b) set type to printer				*/
	/*		c) perform filename logical translation		*/
	/*		d) return to caller				*/
	/*	19) if FN_NO_DIR and file is disk file			*/
	/*		remove ':'-delimited DG directory specifer(s)	*/
	/*	20) if FN_NO_COLONS					*/
	/*	    replace all ':' in file name with '/', except for	*/
	/*	    initial "x:" that is assumed to be DOS disk names	*/
	/*	    if FN_DOS specified					*/
	/*	21) check for special RDOS filenames (+) (even after	*/
	/*	    any final ':' characters)				*/
	/*	22) if FN_UPPER specified, convert BASE filename to	*/
	/*	    upper case						*/
	/*	23) if FN_LOWER specified, convert BASE filename to	*/
	/*	    lower case						*/
	/*	24) if FN_NO_DOTS specified				*/
	/*		change any except last '.' in name (NOT dirs)	*/
	/*		to '_'.						*/
	/*	25) if FN_TRUNC_8 (8-byte truncation)			*/
	/*		truncate file to 8/3 characters			*/
	/*	26) if FN_RDOS (10-byte truncation)			*/
	/*		truncate file to 10/2 characters		*/
	/*	27) if FN_VOWELS (vowel name compression)		*/
	/*		attempt vowel removal, tail to head of string	*/
	/*	28) if FN_DOS (special WH filename DOS handling)	*/
	/*		do special WH file name translation		*/
	/*		(9-10 character file name mangling)		*/
	/*	29) return to caller, filename is assumed a disk file	*/
	/*								*/
	/*  (*)	AOS[/VS] names include:  @CONSOLE, @INPUT, @OUTPUT,	*/
	/*		@DATA, @NULL, @LPT and @LPT1			*/
	/*  (+)	RDOS names include: $TTI, $TTO, $TTI1, $TTO1, $LPT	*/
	/*		and $LPT1					*/
	/*--------------------------------------------------------------*/

	if ( fn_debug )	fprintf( stderr, "fn_convert: [ %s ---> ", name ) ;
	fn_lastname = name ;			/*  save for debugging	*/
	if ( tipe != FT_UNKNOWN )
		{
		if ( fn_debug )	fprintf( stderr, "<none> " ) ;
		return ( fn_return( name, tipe ) ) ;
		}

	strquote( name ) ;		/*  remove '"'/''' characters	*/
	strclean( name ) ;		/*  remove lead/trail blanks	*/
	a = (int)strlen( name ) ;

	if ( a >= STRING_SIZE )
		{
		/*  protect against possible string corruption...	*/

		if ( fn_debug ) fprintf( stderr, "<string too long> " ) ;
		return ( fn_return( name, tipe ) ) ;
		}

	log_tran( name, name ) ;	/*  LOGTRAN the silly name	*/
					/*  (with %...% as well)	*/
	strquote( name ) ;
	strclean( name ) ;		/*  clean up logtran'ed name	*/

	if ( strlen(name) > 3 )
	    if ( (name[0] == '{') && (name[2] == '}') )
		{
		switch ( toupper( name[1] ) )
			{
			case 'F' :	tipe	= FT_DISK	;	break ;
			case 'P' :	tipe	= FT_PRINTER	;	break ;
			case 'T' :	tipe	= FT_TTY	;	break ;
			 default :					break ;
			}
		if ( tipe != FT_UNKNOWN )
			{
			strdel( name, 0, 3 ) ;
			strclean( name ) ;
			return ( fn_return( name, tipe ) ) ;
			}
		}

	/*--------------------------------------------------------------*/
	/*  make some special device file names unique to UNIX[-like]	*/
	/*  systems:  /dev/tty, /dev/tty..., /dev/lp... and /dev/...	*/
	/*								*/
	/*  NOTE:	/dev/tty is assumed a FT_TTY,			*/
	/*		/dev/xxx is assumed a FT_PRINTER (which means	*/
	/*		all other /dev/'s are printers)			*/
	/*--------------------------------------------------------------*/

	if ( stricmp( name, "/dev/tty" ) == 0 )
		{ return ( fn_return( name, FT_TTY ) ) ; }
	else if ( strnicmp( name, "/dev/", 5 ) == 0 )
		{ return ( fn_return( name, FT_PRINTER ) ) ; }

	/*--------------------------------------------------------------*/
	/*  Search through the native OS special file name table for	*/
	/*  something matching our original beauty.  An exact match	*/
	/*  is done for initial version.				*/
	/*--------------------------------------------------------------*/

	for ( a = 0 ; native_names[a].name != NULL ; a++ )
	    if ( stricmp( name, native_names[a].name ) == 0 )
		{
		/*------------------------------------------------------*/
		/*	we have found a match with the native name	*/
		/*------------------------------------------------------*/

		return ( fn_return( name, native_names[a].trans_value ) ) ;
		}

	/*--------------------------------------------------------------*/
	/*		perform special link file resolution test	*/
	/*--------------------------------------------------------------*/

	if ( fn_control & FN_LINKS )
		{ fn_links ( name ) ; }
	/*
	not yet, guys...  not too many AOS fans left around to do this
	with high priority, but maybe someday...

	if ( fn_control & FN_LEAD_CHAR )
	    if ( *name == '=' )
		{
		prefix current directory name
		}
	    else if ( *name == '^' )
		{
		prefix next higher directory name
		}
	    else if ( *name == '@' )
		{
		prefix :PER:
		}
	 */

	/*--------------------------------------------------------------*/
	/*  Convert the whole name to upper or lower case if the user	*/
	/*  has specified such desires...				*/
	/*--------------------------------------------------------------*/

	if ( fn_control & FN_ALL_UPPER )
		{ strupr ( name ) ; }
	if ( fn_control & FN_ALL_LOWER )
		{ strlwr ( name ) ; }

	/*--------------------------------------------------------------*/
	/*  convert all '$' (dollar signs) to '_' if user wants us to	*/
	/*--------------------------------------------------------------*/

	if ( fn_control & FN_NO_DOLLAR )
	    while ( (p=strchr(name,'$')) != NULL )
		{ *p = '_' ; }

	/*--------------------------------------------------------------*/
	/*  convert all '-' (hyphens/minus) to '_' if user wants us to	*/
	/*--------------------------------------------------------------*/

	if ( fn_control & FN_NO_HYPHEN )
	    while ( (p=strchr(name,'-')) != NULL )
		{ *p = '_' ; }

	/*--------------------------------------------------------------*/
	/*    convert all ' ' (imbedded spaces) to '_' if user wants 	*/
	/*--------------------------------------------------------------*/

	if ( fn_control & FN_NO_SPACES )
	    while ( (p=strchr(name,' ')) != NULL )
		{ *p = '_' ; }

	/*--------------------------------------------------------------*/
	/*  search through our magic AOS-to-UNIX special file name	*/
	/*  translation table to see if we have a special name which	*/
	/*  needs to be converted.  RDOS special file names are checked	*/
	/*  below, since directory specifiers may be involved.		*/
	/*--------------------------------------------------------------*/

	for ( a = 0 ; AOS_names[a].log_name != NULL ; a++ )
	    if ( stricmp( name, AOS_names[a].log_name ) == 0 )
		{
		/*------------------------------------------------------*/
		/*	we have found a match with the AOS name		*/
		/*------------------------------------------------------*/

		strcpy ( name, AOS_names[a].trans_name ) ;
		return ( fn_return( name, AOS_names[a].trans_value ) ) ;
		}

	/*--------------------------------------------------------------*/
	/*  see if this is a name in the form of "@CONxxx" or "QTY:XX"	*/
	/*  which needs	to be translated by removing the leading @[CON]	*/
	/*  or the [QTY]:.						*/
	/*--------------------------------------------------------------*/

	if ( fn_control & FN_QTY )
	    if ( (strnicmp( name, "QTY:", 4 ) == 0) || (strnicmp( name, "@CON", 4 ) == 0) )
		{
		/*------------------------------------------------------*/
		/*	possible "QTY:xx" or "@CONxxx" file name  	*/
		/*------------------------------------------------------*/

		for ( p = &name[4] ; *p != EOS ; p++ )
		    if ( ! isdigit( *p ) )
			{ break ; }
		if ( *p == EOS )
			{
			p = name ;
			if ( *p != '@' )
				p = &name[3] ;	/*  QTY:x[x] gets ':' deleted  */
			strdel( p, 0, 1 ) ;
			log_tran( name, name ) ;/*  translate name  */
			return ( fn_return( name, FT_PRINTER ) ) ;
			}
		}	/*  end of @CON/QTY check  */

	/*--------------------------------------------------------------*/
	/*  if this is a disk file of some type (or so we think), then	*/
	/*  see if the user wants us to strip all DG prefixing direct-	*/
	/*  ory specifiers delimited with a ':'.			*/
	/*--------------------------------------------------------------*/

	if ( (fn_control & FN_NO_DIRS) != 0 )
	    if ( tipe == FT_UNKNOWN )
		{
		/*------------------------------------------------------*/
		/*   remove any DG ':'-delimited directory prefixe(s)	*/
		/*------------------------------------------------------*/

		for ( p = NULL, p1 = name ; (p=strchr(p1,':')) != NULL ; p1 = p+1 )
			;
		if ( p1 != name )
			{ strdel( name, 0, (int) (p1 - name) ) ; }
		}

	/*--------------------------------------------------------------*/
	/*  If we want to change colon (':') characters, then		*/
	/*  replace all ':' Data General directory specifiers with	*/
	/*  '/' for UNIX[-like] systems.  Record last '/', '\' ']' or	*/
	/*  ':' position.						*/
	/*  ..But don't change DOS directory specifiers in the form of	*/
	/*  'x:' if DOS filename support wanted, where 'x' is a letter	*/
	/*  (A-Z) for a disk drive.					*/
	/*--------------------------------------------------------------*/

	{
	register char	t ;

	for ( p = p1 = name ; (t = *p1) != EOS ; p1++ )
		{
		if ( (t == '/') || ( t == '\\' ) || (t == ']') || (t == ':') )
			p = p1 ;
		if ( t == ':' )
		  if ( fn_control & FN_NO_COLONS )
		     if ( ! ((p1 == (name+1)) && ( 1 /* fn_control & FN_DOS */ )) )
			*p1 = '/' ;
		}
	p1 = NULL ;		/*  p1 == NULL or last dir sep	*/
	if ( p != name )
		p1 = p ;
	}

	/*--------------------------------------------------------------*/
	/*  check for RDOS special names (which may be prefixed with	*/
	/*  directory specifiers, i.e. "DP0:$LPT").			*/
	/*								*/
	/*  Note:	p  = last directory separator or start of	*/
	/*		     filename when we leave this section	*/
	/*								*/
	/*		p1 = NULL or ptr to last dir separator	*/
	/*--------------------------------------------------------------*/

	if ( p != name )		/*  point to file name itself,	*/
		p++ ;			/*  past any directory spec	*/

	for ( a = 0 ; RDOS_names[a].log_name != NULL ; a++ )
	    if ( stricmp( p, RDOS_names[a].log_name ) == 0 )
		{
		/*------------------------------------------------------*/
		/*	we have found an RDOS special name match !	*/
		/*------------------------------------------------------*/

		strcpy ( name, RDOS_names[a].trans_name ) ;
		return ( fn_return( name, RDOS_names[a].trans_value ) ) ;
		}

	/*--------------------------------------------------------------*/
	/*	convert only BASE filename to upper case if specified	*/
	/*--------------------------------------------------------------*/

	if ( fn_control & FN_UPPER )
		{ strupr( p ) ; }

	/*--------------------------------------------------------------*/
	/*	convert only BASE filename to lower case if specified	*/
	/*--------------------------------------------------------------*/

	if ( fn_control & FN_LOWER )
		{ strlwr( p ) ; }

	/*--------------------------------------------------------------*/
	/*	find the last period ('.') in the rest of file name	*/
	/*	(p -MUST- point to filename after directory specs)	*/
	/*--------------------------------------------------------------*/

	for ( p2 = p, p = NULL ; *p2 != EOS ; p2++ )
	    if ( *p2 == '.' )
		p = p2 ;

	/*--------------------------------------------------------------*/
	/*  Right now:	name	= start of full file name		*/
	/*		p	= last '.' seen or NULL		*/
	/*		p1	= last ':' seen or NULL		*/
	/*		p2	= (EOS) of end of string		*/
	/*--------------------------------------------------------------*/

	if ( p1 != NULL )		/*  make p1 --> file name	*/
		p1++ ;
	else
		p1 = name ;
	if ( p == NULL )		/*  p --> last '.' or EOS	*/
		p = p2 ;
					/*  p2 --> EOS+1		*/

	a = (int) (p - p1) ;		/*  a = length of file name	*/
					/*  (without extension)		*/

	b = (int) (p2 - p) - 1 ;	/*  b = length of extension	*/

	/*--------------------------------------------------------------*/
	/*  and now:	a	= size of base file name		*/
	/*		b	= size of extension			*/
	/*		p1	= start of file name (after any dirs)	*/
	/*		p	= start of extension (or ptr to EOS)	*/
	/*			  (i.e. --->'.' of extension)		*/
	/*		p2	= end of string   (i.e. * EOS)		*/
	/*--------------------------------------------------------------*/

	if ( (fn_control & FN_NO_DOTS) != 0 )
		{
		register char *	p3 ;

		/*------------------------------------------------------*/
		/*	change all basename '.'s except the last one	*/
		/*------------------------------------------------------*/

		for ( p3 = p1 ; p3 < p ; p3++ )
		    if ( *p3 == '.' )
			*p3 = '_' ;
		}

	if ( (fn_control & FN_RDOS) && ((a > 10) || (b > 2)) )
		{
		register int	c ;

		/*------------------------------------------------------*/
		/* - RDOS-based 10-byte filename truncation requested -	*/
		/*  trucate base name at 10 characters, extension at 2	*/
		/*------------------------------------------------------*/

		if ( a > 10 )
			{
			c   = a - 10 ;		/*  truncate filename	*/
			strdel( p1, 10, c ) ;
			p  -= c ;		/*  at 10 characters,	*/
			p2 -= c ;		/*  new extension ptr	*/
			a   = 10 ;		/*  new file name size	*/
			}
		if ( b > 2 )			/*  2 characters for	*/
			{			/*  extension 		*/
			c   = b - 2 ;		/*  truncate extension	*/
			strdel( p+1, 2, c ) ;	/*  at 2 characters	*/
			b   = 2 ;
			p2 -= c ;
			}
		}

	if ( (fn_control & FN_VOWELS) && ((a > 8) || (b > 3)) )
		{
		/*  do vowel control in here  */

		/*  we need to adjust pointers/counters after vowel mod	*/

		if ( fn_vowel(p1) != NULL )
			{
			p = strrchr(p1,'.') ;
			if ( p == NULL )
				{
				/*  no extension seen  */

				a  = strlen(p1) ;
				p  = p1 + a ;
				p2 = p ;
				}
			else
				{
				/*  extension seen  */

				a  = (int) (p1 - p) ;
				p2 = p1 + strlen(p1) ;
				}
			}
		}

	if ( (fn_control & FN_TRUNCATE) && ((a > 8) || (b > 3)) )
		{
		register int	c ;

		/*------------------------------------------------------*/
		/*  - DOS-based 8-byte filename truncation requested -	*/
		/*  trucate base name at 8 characters, extension at 3	*/
		/*------------------------------------------------------*/

		if ( a > 8 )
			{
			c   = a - 8 ;
			strdel( p1, 8, c ) ;	/*  truncate filename	*/
			p  -= c ;		/*  at 8 characters,	*/
			p2 -= c ;		/*  and extension at	*/
			a   = 8 ;		/*  new file name size	*/
			}
		if ( b > 3 )			/*  3 characters	*/
			{
			c   = b - 3 ;
			strdel( p+1, 3, c ) ;
			b   = 3 ;		/*  new extension size	*/
			p2 -= c ;
			}
		}

	if ( (fn_control & FN_DOS) && ((a > 8) || (b > 3)) )
		{
		register int	c ;

		/*------------------------------------------------------*/
		/*  Special Wild Hare DOS-based > 8 char base name or	*/
		/*  > 3 char extension, will do the following deed(s):	*/
		/*							*/
		/*  1)	truncate any extension > 3 chars to 3 chars	*/
		/*  2)	truncate any base name > 11 chars to 11 chars	*/
		/*  3)	try to minimize file name mangling damage	*/
		/*	by performing the actions according to this	*/
		/*	chart:						*/
		/*							*/
		/*		|	# chars in extension		*/
		/*  # chars	|					*/
		/* in base name	|  0	  1	  2	  3		*/
		/*	     +------	-----	-----	-----		*/
		/*	 9   |	shift	shift	shift	btrunc		*/
		/*	     |						*/
		/*	10   |	shift	shift	xtest	btrunc		*/
		/*	     |			shift or		*/
		/*	     |			btrunc			*/
		/*	     |						*/
		/*	11   |	shift	btrunc	btrunc	btrunc		*/
		/*	     |		shift	xtest			*/
		/*	     |			shift or		*/
		/*	     |			btrunc			*/
		/*							*/
		/*    Warning:	We assume that all special DOS exten-	*/
		/*		sion tranlsations take 2 characters	*/
		/*		of source to 1 character new target	*/
		/*							*/
		/*	Notes:	btrunc means truncate base name at	*/
		/*		8 characters.				*/
		/*							*/
		/*		shift means move filename "over" to 	*/
		/*		allow [re]placement of '.' character	*/
		/*							*/
		/*		xtest means test 2-byte extension for	*/
		/*		DOS conversion match, and replace	*/
		/*------------------------------------------------------*/

		if ( a > 11 )
			{			/*  truncate filename	*/
			c   = a - 11 ;
			strdel( p1, 11, c ) ;
			p  -= c ;		/*  at 11 characters,	*/
			p2 -= c ;
			a   = 11 ;		/*  new file name size	*/
			}
		if ( b > 3 )
			{			/*  truncate to 3 chars	*/
			c   = b - 3 ;
			strdel( p+1, 3, c ) ;
			p2 -= c ;
			b   = 3 ;		/*  new extension size	*/
			}

		/*------------------------------------------------------*/
		/*  The base file name is now <= 11 characters, and	*/
		/*  the extension is <= 3 characters.			*/
		/*------------------------------------------------------*/
		/*  WARNING:	after this point 'a', 'b', 'p1', 'p2'	*/
		/*  ========	may NOT reflect current filename size	*/
		/*		and ptr due to manipulations done below	*/
		/*------------------------------------------------------*/

		if ( b < 1 /* i.e. is 0 || -1 */ )
			{
			/*----------------------------------------------*/
			/*		0 character extension		*/
			/*----------------------------------------------*/
			/*  but up to 11 characters exist in base name.	*/
			/*  ...shuffle all possible base name char-	*/
			/*  acters up one from position 8, then stuff	*/
			/*  in a '.'					*/
			/*  (Note - no prior name truncation needed)	*/
			/*----------------------------------------------*/

			if ( a > 8 )
				{
				p1[12] = EOS ;		p1[11] = p1[10] ;
				p1[10] = p1[ 9] ;	p1[ 9] = p1[ 8] ;
				p1[ 8] = '.' ;
				}
			}
		else if ( b == 1 )
			{
			/*----------------------------------------------*/
			/*		1 character extension		*/
			/*----------------------------------------------*/
			/*  only 1 character extension found, so chop	*/
			/*  base name down to 10 characters or less,	*/
			/*  then shift as needed.			*/
			/*----------------------------------------------*/

			if ( a > 10 )
				{		/*  truncate filename	*/
				c   = a - 10 ;
				strdel ( p1, 10, c ) ;
				p  -= c ;	/*  at 10 characters,	*/
				p2 -= c ;
				a   = 10 ;	/*  new file name size	*/
				}
			if ( a == 10 )
				{
				p1[10] = p1[ 9] ;	p1[ 9] = p1[ 8] ;
				p1[ 8] = '.' ;
				}
			else if ( a == 9 )
				{
				p1[ 9] = p1[ 8] ;	p1[ 8] = '.' ;
				}
			}
		else if ( b == 2 )
			{
			/*----------------------------------------------*/
			/*		2 character extension		*/
			/*----------------------------------------------*/
			/*  truncate base name to 10 characters		*/
			/*  try to perform extension xlation		*/
			/*  then handle as in case 1 if xlate match,	*/
			/*  else truncate (if 10 char) and shift	*/
			/*----------------------------------------------*/

			if ( a > 10 )
				{		/*  truncate filename	*/
				c   = a - 10 ;
				strdel( p1, 10, c ) ;
				p  -= c ;	/*  at 10 characters,	*/
				p2 -= c ;
				a   = 10 ;	/*  new file name size	*/
				}

			if ( a == 9 )
				{
				/*  9 base chars plus 2 extension we	*/
				/*  can handle easily - move the '.'	*/

				p1[ 9] = p1[ 8] ;
				p1[ 8] = '.' ;
				}
			else if ( a == 10 )
				{
				register char		t, t1, t2 ;
				register int		z ;

				/*  10 base chars plus 2 extension -	*/
				/*  try to fold the extension first.	*/
				/*  If can do, then swap at end, else	*/
				/*  truncate filename to 9 and swap	*/

				t1 = (char)( toupper ( *(p2 - 2) ) ) ;
				t2 = (char)( toupper ( *(p2 - 1) ) ) ;

				/*  search down our list of special characters	*/
				/*  to see if we can reduce this file name	*/
				/*						*/
				/*  WARNING:	Table MUST be upper case!	*/

				for ( z = 0 ; (t=DG_xlate[z][2]) != EOS ; z++ )
				    if ( (t1 == DG_xlate[z][0]) && (t2 == DG_xlate[z][1]) )
					break ;

				/*  WARNING:	If any of the converted chars	*/
				/*		are alphabetic, then the re-	*/
				/*		placement code must be modified	*/
				/*		to make the new case sensitive.	*/

				if ( t != EOS )
					{
					/*  a match was found, so now	*/
					/*  we should have 10 char name	*/
					/*  and 1 char extension	*/

					p1[11] = t ;		p1[10] = p1[ 9] ;
					}
				else
					{
					/*  no match found, we should	*/
					/*  have 10 char name with	*/
					/*  2-char extension		*/

					p1[10] = p1[11] ;	p1[11] = p1[12] ;
					}
				p1[ 9] = p1[ 8] ;	p1[ 8] = '.' ;
				p1[12] = EOS ;
				}	/*  end of 10 char base name	*/
			}
		else if ( b == 3 )
			{
			/*----------------------------------------------*/
			/*		3 character extension		*/
			/*----------------------------------------------*/
			/*  full 3 char extension exists - truncate	*/
			/*  base filename down to 8 characters		*/
			/*  (Note - no prior truncation needed)		*/
			/*----------------------------------------------*/

			if ( a > 8 )
				{
				c   = a - 8 ;	/*  # chars to remove	*/
				strdel( p1, 8, c ) ;
				p  -= c ;	/*  at 11 characters,	*/
				p2 -= c ;
				a   = 8 ;	/*  new file name size	*/
				}
			}
		}

	/*--------------------------------------------------------------*/
	/*  if we passed through this whole code once without any	*/
	/*  special files being found we assume we are a data file.	*/
	/*--------------------------------------------------------------*/


	return ( fn_return( name, FT_DISK ) ) ;
	}	/*  end of 'fn_convert'  */

	/*==============================================================*/
	/*			     fn_append				*/
	/*==============================================================*/

PUBLIC Boolean fn_append _FL( ( fname ) )
    char *	fname	_EL
	{
	register Boolean	result ;

	/*--------------------------------------------------------------*/
	/*  Determine if the filename specified is prefixed with	*/
	/*  ">[>...]" character(s), and return TRUE or FALSE as		*/
	/*  indicator.  If TRUE, then remove the leading '>' 		*/
	/*  character(s) from the filename.				*/
	/*								*/
	/*  enter:	fname		char * to filename		*/
	/*								*/
	/*  return:	Boolean		TRUE if append prefix seen,	*/
	/*				FALSE if no leading '>'		*/
	/*				character(s) seen.		*/
	/*								*/
	/*		All leading '>' character(s) are deleted from	*/
	/*		filename parameter (and TRUE is returned).	*/
	/*								*/
	/*  WARNINGS:	'fname' may get modified by this code!		*/
	/*								*/
	/*		A "null" string may result if filename is all	*/
	/*		'>' character(s) (!).				*/
	/*								*/
	/*		A valid file name may -NOT- begin with leading	*/
	/*		'>' character(s).				*/
	/*--------------------------------------------------------------*/

	result = FALSE ;
	while ( *fname == '>' )
		{
		result = TRUE ;
		strdel( fname, 0, 1 ) ;
		}
	return ( result ) ;
	}	/*  end of 'fn_append'  */


	/*==============================================================*/
	/*			    fn_append_ptr			*/
	/*==============================================================*/

PUBLIC char * fn_append_ptr ( char * p )
	{
	/*--------------------------------------------------------------*/
	/*  Determine if the filename specified is prefixed with	*/
	/*  ">[>...]" character(s), and return NULL or valid char * as	*/
	/*  indicator.  If != NULL, then point to first character	*/
	/*  past all leading '>' characters in the filename (making	*/
	/*  this non-destructive).					*/
	/*								*/
	/*  enter:	fname		char * to filename		*/
	/*								*/
	/*  return:	char *		char * if append prefix seen,	*/
	/*				NULL if no leading '>'		*/
	/*				character(s) seen.		*/
	/*								*/
	/*		All leading '>' character(s) are passed over	*/
	/*		in filename parameter (and TRUE is returned).	*/
	/*								*/
	/*  WARNINGS:	A "null" string may result if filename is all	*/
	/*		'>' character(s) (!).				*/
	/*								*/
	/*		A valid file name may -NOT- begin with leading	*/
	/*		'>' character(s).				*/
	/*--------------------------------------------------------------*/

	if ( *p != '>' )
		{
		return ( NULL ) ;
		}
	for ( ; *p == '>' ; p++ )
		;
	return ( p ) ;
	}	/*  end of 'fn_append_ptr'  */

/*
  Simplified [new?] logic for EXISTS and OPEN
  -------------------------------------------

   exists ( orig_name, final_name, extension, fn_control_flags [, open_mode] )

	{
	logtran original name ;
	for ( each possible path item )
	    for ( each case option )
		{
		set file type to unknown ;
		convert filename (includes logtran) ;
		if ( open mode )
			{
			if ( open OK )
				{
				copy file name ;
				return ( name, chan ) ;
				}
			}
		else if ( file exists )
			{
			return ( name, exists ) ;
			}
		}
	return ( file not found ) ;
	}
 */

	/*==============================================================*/
	/*			    fn_find				*/
	/*==============================================================*/

PUBLIC char * fn_find _FL( ( name, ext, path, mode, chan ) )
    char *	name	_DL
    char *	ext	_DL
    char *	path	_DL
    int		mode	_DL
    int *	chan	_EL
	{
	register char *		p ;
	register int		a ;
	String			fname1 ;
	String			fname2 ;
	Boolean			lower ;

	/*--------------------------------------------------------------*/
	/*  See if a file exists, given a base name, optional extension	*/
	/*  and	path.							*/
	/*								*/
	/*  enter:	name		base name of file to find	*/
	/*		extension	optional extension or NULL	*/
	/*		path		optional path or NULL		*/
	/*		mode		FN_OPEN_xxx mode or		*/
	/*				FN_ACCESS_xx mode		*/
	/*		chan		ptr to chan if open wanted,	*/
	/*				NULL if no open wanted		*/
	/*								*/
	/*  exit:	NULL		if file not found, or		*/
	/*		char *		to fully qualified found name	*/
	/*		chan		if not NULL, -1 if error,	*/
	/*				else channel if successful	*/
	/*								*/
	/*  Determine if the file name should be considered initially	*/
	/*  upper or lower case and set 'lower' flag accordingly.	*/
	/*  Look at first trailing alpha character for determination,	*/
	/*  default to lower case just for grins.			*/
	/*								*/
	/*  Notes:	code assumes 'access' returns 0 for good,	*/
	/*		-1 for bad, with ENOENT == no entry, EACCESS ==	*/
	/*		no permission(s) or file in exclusive use	*/
	/*								*/
	/*		code assumes 'open' > 0 for good (channel),	*/
	/*		-1 for bad, with errno set to usual error codes	*/
	/*								*/
	/*  WARNING:	no string size overflow checking is currently	*/
	/*		done - maybe next revision?			*/
	/*--------------------------------------------------------------*/

	lower = TRUE ;				/*  assume lowercase	*/
	if ((a=(int)strlen( name )) != 0)
		a-- ;
	for ( p = &name[a] ; p != name ; p-- )
	  if (isascii( (int)*p ))
	     if (isalpha( *p ))
		{
		if (isupper( *p ))
			lower = FALSE ;
		break ;
		}

	/*--------------------------------------------------------------*/
	/*  find out if file name extensions should be converted to	*/
	/*  upper or lower case automatically, OK?  This assumes that	*/
	/*  an extension has been supplied.				*/
	/*--------------------------------------------------------------*/

	if (path == NULL)			/*  NULL path changes	*/
		path = "" ;			/*  to null string	*/
	if (ext == NULL)			/*  NULL extension goes	*/
		ext = "" ;			/*  to null string too	*/
	if (chan != NULL)
		*chan = -1 ;			/*  assume bad open	*/
	fname2[0] = EOS ;			/*  assume no extension	*/
	if (*ext != EOS)
		{
		/*------------------------------------------------------*/
		/*	extension was supplied - do auto conversion	*/
		/*------------------------------------------------------*/

		strcpy( fname2, ext ) ;
		if (lower)
			strlwr( fname2 ) ;
		else
			strupr( fname2 ) ;
		}	/*  end of extension case determination  */

	/*--------------------------------------------------------------*/
	/*  create the final file name from base plus extension...	*/
	/*--------------------------------------------------------------*/

	strcpy( fname1, name ) ;		/*  copy base name	*/
	strcat( fname1, fname2 ) ;		/*  then extension	*/
	if (fn_convert( fname1, FT_UNKNOWN ) != FT_DISK)
		{
		/*------------------------------------------------------*/
		/*  special file name found - no path checking wanted	*/
		/*------------------------------------------------------*/

		path = "" ;
		}

	p = path ;
	do	{
		register char *		p1 ;
		register char *		p2 ;

		/*------------------------------------------------------*/
		/*  for each possible extension do...set up [next]	*/
		/*  extension for the filename?				*/
		/*------------------------------------------------------*/

		/*------------------------------------------------------*/
		/*  for each possible path entry do...set up [next]	*/
		/*  path entry plus our file name...			*/
		/*------------------------------------------------------*/

		for ( p1 = p, p2 = fn_name ;
		    (*p != EOS) && (*p != _DIR_PATH_CHR_) && (*p != _DIR_PATH_CHR2_) ;
			*(p2++) = *(p++) ) ;
		if (p1 != p)
			{
			/*  some path at least exists...		*/

			if ((*(p-1) != _DIR_SEP_CHR_) && (*(p-1) != _DIR_SEP_CHR2_))
				*(p2++) = _DIR_SEP_CHR_ ;
			}
		if (*p != EOS)
			p++ ;		/*  no path, but not at end	*/
		*p2 = EOS ;

		/*------------------------------------------------------*/
		/*  first path + filename + extension now created,	*/
		/*  p2 points to end of first string.			*/
		/*------------------------------------------------------*/

		strcat( fn_name, fname1 ) ;
		if (chan != NULL)
			a = open( fn_name, mode ) ;
		else
			a = access( fn_name, mode ) ;
		if (a < 0)
		    if ((unsigned) fn_control & (unsigned) FN_NO_CASE)
			{
			/*----------------------------------------------*/
			/*  file not found in original base name case,	*/
			/*  so try the "other" case			*/
			/*----------------------------------------------*/

			if (lower)
				strupr( p2 ) ;
			else
				strlwr( p2 ) ;
			if (chan != NULL)
				a = open( fn_name, mode ) ;
			else
				a = access( fn_name, mode ) ;
			}
		if (a >= 0)
			{
			/*----------------------------------------------*/
			/*  file has been found in some fashion...	*/
			/*  return file name to the nice caller		*/
			/*----------------------------------------------*/

			if (chan != NULL)
				*chan = a ;
			return ( fn_name ) ;
			}
		}
	    while ( *p != EOS ) ;
	return ( NULL ) ;
	}	/*  end of 'fn_find'  */

#ifdef	DO_WHFS		/*  only if WHFS Choice! system for now...  */
/*
**++
**  FUNCTIONAL DESCRIPTION:
**
**      This routine initializes the context used when searching a
**	directory path.
**
**  FORMAL PARAMETERS:
**
**      filename:
**          A pointer to the base name of the file.
**
**	mode:
**	    Options that affect how the search is processed.
**	    Possible values are:
**
**	    FN_SEARCH_PROGRAM
**		Search the program path.
**
**	    FN_SEARCH_DATA
**		Search the data path.
**
**  RETURN VALUE:
**
**      None
**
**  SIDE EFFECTS:
**
**      The search context is initialized.
**
**	The search context is recorded in static memory, so only one search
**	can be active at a time.
**
**  DESIGN:
**
**	The search context is initialized so that subsequent calls to
**	"fn_search" will work correctly.  This includes:
**
**	1) Record the base name.
**
**	2) Do DG UNIX $ expansion.  This is only done once, on the raw
**	   untranslated name.
**
**	3) Do an initial "fn_convert" on the name to get the actual base
**	   name which we will use.
**
**	4) If the result is a special name, flag it so that we can return
**	   the special name later.
**
**	5) Calculate the path to use.  This is based on the "mode" argument.
**--
*/
	/*==============================================================*/
	/*			   fn_search_init			*/
	/*==============================================================*/

PUBLIC VOID fn_search_init _FL( ( filename, mode ) )
    char *	filename	_DL
    int		mode		_EL
	{
	memset ( (char *) &searchContext, 0, sizeof(searchContext) ) ;
/*
**  Record the base name.
*/
	strcpy ( searchContext.base, filename ) ;
/*
**  Do DG UNIX $ expansion.
**
**  If the name begins with a "$" and does not contain any path delimiters,
**  evaluate the entire name (less the $) as an environment variable.  If
**  a match is found, use it in place of the name.  Otherwise, keep the
**  original name.
**
**  This emulates DG's facility on AViiON systems, but not many people use it.
*/
	if ( (*filename == '$') && flag_dgenviron )
		{
		if (
		   (strchr(filename,'/' ) == NULL) and
		   (strchr(filename,'\\') == NULL) and
		   (strchr(filename,':' ) == NULL) and
		   (strchr(filename,'[' ) == NULL) )
			{
			char * ptr ;
			if ( (ptr = getenv(&filename[1])) != NULL )
			    strcpy ( searchContext.base, ptr ) ;
			}
		}
/*
**  Do an initial convert so that we have the actual base name which we
**  will use.
*/
	searchContext.deviceType = fn_convert (searchContext.base, FT_UNKNOWN);
/*
**  Compute the path to use.
**
**  If the explicit path (data or program) that was requested is not
**  available, use the common Choice! path.
*/
	searchContext.path = &searchContext.pathStorage[0];

	switch ( mode )
		{
	case FN_SEARCH_PROGRAM:
		fn_pathcopy ( searchContext.pathStorage, choice_progpath ) ;
		if ( *searchContext.path == EOS )
			fn_pathcopy (searchContext.path, choice_path) ;
		break;

	case FN_SEARCH_DATA:
		fn_pathcopy ( searchContext.pathStorage, choice_datapath ) ;
		if ( *searchContext.path == EOS )
			fn_pathcopy ( searchContext.path, choice_path ) ;
		break ;
		}
/*
**  If there is no path, use a path consisting of just the current, i.e.,
**  default, directory.
*/
	if ( *searchContext.path == EOS )
		searchContext.path = _DIR_PATH_STR_ ;

	TRACE_PRINTF ( TRC_SEARCH|TRC_NO_TRAIL,
		"    initializing search: %s => %s", filename, searchContext.base ) ;

	}	/*  end of fn_search_init  */

/*
**++
**  FUNCTIONAL DESCRIPTION:
**
**      This routine searches a pre-initialized path, returning candidate
**	file names.
**
**  FORMAL PARAMETERS:
**
**      deviceType:
**          A pointer to an integer that receives the FT_xxx type of the
**	    file as decided by "fn_convert".
**
**  RETURN VALUE:
**
**      A pointer to a candidate file name.
**
**	If a null pointer is returned, there are no more candidates.
**
**	The candidate file name is stored in local, static memory so, if it
**	is used, it must be copied elsewhere before this routine is called
**	again.
**
**  SIDE EFFECTS:
**
**	The search context is updated.
**
**  DESIGN:
**
**	If a special file was found during initialization, return it.
**
**	The base name of the file (recorded by "fn_search_init") is
**	prepended with the next element of the path.
**
**	The result is fed to "fn_convert" to do any of the various
**	fixups that might be required.
**
**	The result of this is returned to the caller.
**--
*/
	/*==============================================================*/
	/*			      fn_search				*/
	/*==============================================================*/

PUBLIC char * fn_search _FL( ( deviceType ) )
    int *	deviceType	_EL
	{
	static String	working ;  /*  working storage for the candidate  */
	static String	before ;
	register char *	path ;
	register char *	result ;
/*
**  If we found a special file during initialization, return it.  Also,
**  fix up our context so that we don't return it again.
*/
	if ( searchContext.deviceType != FT_DISK )
		{
		*deviceType = searchContext.deviceType ;
		strcpy ( working, searchContext.base ) ;
		*searchContext.base = 0;
		return ( working ) ;
		}
/*
**  If we have exhausted the path, there is nothing left to do.
*/
	path = searchContext.path ;
	if ( ! *path )
		{
		*deviceType = FT_UNKNOWN ;
		return ( "" ) ;
		}
/*
**  If it wasn't a special name, it is a possible candidate.
**
**  Get the next element of the path and give it a try.
**
**  If there are no more elements in the path, we have exhausted the
**  possibilities.  Give up.
*/
	for ( result = working ; *path != _DIR_PATH_CHR_ ; *(result++) = *(path++) )
		;
/*
**  Skip the path delimiter.
*/
	path++ ;
/*
**  Append the base name to create the next candidate.
*/
	strcpy ( result, searchContext.base ) ;
/*
**  Restore the path so that it is available for the next attempt.
*/
	searchContext.path = path ;
/*
**  Run this candidate through "fn_convert" and return the result.
*/
	if ( trc_active )
		strcpy ( before, working ) ;
	*deviceType = fn_convert ( working, FT_UNKNOWN ) ;
	TRACE_PRINTF (TRC_SEARCH|TRC_NO_TRAIL,
		"    search: %s => %s", before, working ) ;
	return ( working ) ;
	}	/*  end of 'fn_search'  */

/*
**++
**  FUNCTIONAL DESCRIPTION:
**
**      This routine copies a directory path. During the copy, the path
**	is normalized to a standard format.
**
**  FORMAL PARAMETERS:
**
**	destination:
**	    A pointer to the "String" variable which is to recieve the
**	    normalized directory path.
**
**	source:
**	    A pointer to the original directory path.
**
**  RETURN VALUE:
**
**      None
**
**  SIDE EFFECTS:
**
**	None
**
**  DESIGN:
**
**	Each element of the directory path is copied to the destination.
**
**	The copy normalizes the path such that:
**
**	1)  Each element is terminated by a valid directory delimiter.
**	    This means that the path may be prepended to a base file
**	    name with no other processing.
**
**	2)  The path is terminated by a path delimiter. This means that
**	    there is exactly one path delimiter per element and each
**	    element is terminated with a delimiter.  This simplifies
**	    parsing the path.
**
**	There is one special case which must be handled.  If the path
**	specification ends with a null element, i.e., the current
**	directory, the path will end with a path delimiter.
**
**	Since a normalized path has a delimiter after each element, the
**	normalized path must end with a double delimiter to represent a
**	null element as the last element.
**
**	Because of this, a normalized path that does not end with a null
**	element may not be distinguishable from an unnormalized path that
**	does end with a null element.  As a result, renormalizing an
**	already normalized path will result in an extraneous null element
**	at the end of the path.
**
**	This is a long winded way of saying:  Don't renormalize an already
**	normalized path!
**--
*/
	/*==============================================================*/
	/*			     fn_pathcopy			*/
	/*==============================================================*/

PUBLIC VOID fn_pathcopy	_FL( ( destination, source ) )
    String	destination	_DL
    char *	source		_EL
	{
	register char *	src  = source ;
	register char *	dest = destination ;
/*
**  If the source path is null, the destination is also null.
*/
	if ( (src == NULL) || (*src == EOS) )
		{
		*dest = EOS ;
		return ;
		}
/*
**  Copy each element of the source path to the destination path.
*/
	do	{
		while ( (*src != _DIR_PATH_CHR_) && (*src != EOS) )
			*(dest++) = *(src++) ;
/*
**  If the element is not null, ensure that it ends with a directory
**  delimiter.
*/
		if ( (src != source) and
		     (*(src-1) != _DIR_SEP_CHR_) &&
		     (*(src-1) != _DIR_SEP_CHR2_) )
			*(dest++) = _DIR_SEP_CHR_ ;
/*
**  Terminate the path element with the path delimiter.
*/
		*(dest++) = _DIR_PATH_CHR_ ;
/*
**  Update the source pointer and try again.
*/
		if ( *src == _DIR_PATH_CHR_ )  src++ ;
		source = src ;
		}   while ( *src != EOS ) ;

/*
**  If the source path ended in a path delimiter, it represents a
**  terminating null path element.  In this case, we need to add
**  one more delimiter.
*/
	if (*(src-1) == _DIR_PATH_CHR_)  *dest++ = _DIR_PATH_CHR_ ;
/*
**  Terminate the destination path.
*/
	*dest = EOS ;
	}	/*  end of 'fn_pathcopy'  */

/*
**++
**  FUNCTIONAL DESCRIPTION:
**
**      This routine maps a file name without using a directory path.
**	directory path.
**
**  FORMAL PARAMETERS:
**
**      filename:
**          A pointer to the base name of the file.
**
**      deviceType:
**          A pointer to an integer that receives the FT_xxx type of the
**	    file as decided by "fn_convert".
**
**  RETURN VALUE:
**
**      A pointer to the resultant file name.
**
**	The resultant file name is stored in local, static memory so, if it
**	is used, it must be copied elsewhere before this routine is called
**	again.
**
**  SIDE EFFECTS:
**
**      This routine calls "fn_search_init" and "fn_search", so the search
**	context is modified.
**
**	The search context is recorded in static memory, so only one search
**	can be active at a time.
**
**  DESIGN:
**
**	"fn_search_init" is called to initialize the search, but without
**	a directory path.
**
**	"fn_search" is then called to retrieve the result.
**--
*/
	/*==============================================================*/
	/*			 fn_map_filename			*/
	/*==============================================================*/

PUBLIC char * fn_map_filename _FL( ( filename, deviceType ) )
    char *	filename	_DL
    int	*	deviceType	_EL
	{
/*
**  Initialize the search.
*/
	fn_search_init ( filename, FN_SEARCH_NOPATH ) ;
/*
**  And return the result.
*/
	return ( fn_search(deviceType) ) ;
	}	/*  end of 'fn_map_filename'  */
#endif	/*  DO_WHFS  */

#ifdef	TEST_FILENAME

	/*==============================================================*/
	/*			    debug code				*/
	/*==============================================================*/

	/*  MSC quick test line: CL /AL /Zi /D_FN_DEBUG_ filename.c whstring.obj  */


FN_entry	ftest [] =
	{
	FN_ENTRY_VALUE(	"disk",		100	)
	FN_ENTRY_VALUE(	"printer",	101	)
	FN_ENTRY_VALUE(	"tty",		102	)
	FN_ENTRY_TERMINATOR
	} ;


int log_tran ( char * j, char * k ) { return ( 0 ) ; }
String		name ;
String		namec ;
String		path ;

main ()
	{
	int		ret ;
	int		tiipe ;
	char *		p ;
	int		chan ;
	int		mode ;

	fn_control |= FN_VOWELS ;

	do	{
		printf("name: " ) ;
		scanf( "%s", &name[0] ) ;
		printf("tipe: " ) ;
		scanf( "%d", &tiipe ) ;
		printf("path: " ) ;
		scanf( "%s", path ) ;
		ret = fn_prefix( name, &ftest[0] ) ;
		printf( "fn_prefix value: %d \n", ret ) ;
		ret = fn_convert( name, tiipe ) ;
		printf( "fn_convert name: %s \ntipe: %d \n", &name[0], ret ) ;
		strcpy( namec, name ) ;
		chan = -2 ;
		mode = FN_ACCESS_RW ;
		p = fn_find( name, "", path, mode, NULL ) ;
		if ( p == 0 )
			printf("fn_find [access] didn't find name\n" ) ;
		else
			printf("fn_find [access]: %s \n", p ) ;

		chan = -2 ;
		mode = FN_OPEN_RW ;
		p = fn_find( name, "", path, mode, &chan ) ;
		if ( p == 0 )
			printf("fn_find [open] didn't find name (chan = %d)\n", chan ) ;
		else
			printf("fn_find [open]: %s,  chan = %d \n", p, chan ) ;
		if ( chan >= 0 )
			close( chan ) ;
		}
	    while ( (stricmp(name,"done") != 0) && (stricmp(name,"end") != 0) ) ;
	return ( 0 ) ;
	}
#endif


/************************************************************************/
/*			    end of FILENAME.C				*/
/************************************************************************/
