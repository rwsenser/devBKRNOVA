/************************************************************************/
/*									*/
/*			       C O N F I G . C				*/
/*									*/
/************************************************************************/
/*									*/
/*	  Copyright (C) 2004-2022  Wild Hare Computer Systems, Inc.	*/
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


#define	_CONFIG_C_

#define	CONFIG_VERSION	"0.02.04"

#include <ctype.h>
#include <errno.h>
#include <memory.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "config.h"


/*
	- removed '/' character as a comment character to eliminate conflict with
	  *IX file names containing '/'(s).
	- added 'strnicmp()' for Linux systems.
	- cfg_error() now properly return CFG_S_xxxx code instead of 0 or -1;
	- cfg_full_error() added;
	- cfg_display() added;
	- cfg_getLine() now trims trailing ' ' in section names;
	- h file minor reorganization;
	- CFG_SECTION definition updated;
	- changed #defines back to enum's; must use 'static' since some Linux
	  C compilers/loaders give multiple-definition conflicts.  ('static' is the key)
	- Linux now has its own stricmp() routine;
	- _CFG_TEST_ now used for including embedded test program;
	- changed enum's to #defines to eliminate GCC compiler/loader conflicts. (<sigh>)

00.02.00,  2012-Jan-11
	- fixed 'cfg_getString()' and 'cfg_getLine()' close of NULL fp if section name pointer is NULL.
	- dynamic versus static configuration now determined; original CFG_BEGIN..END macros
	  are static setup and remain compatible with previous code; dynamic items start to
	  bring consistency to init code requiring dynamically-created/accessed data structures
	- unassigned keyword option added (no "=<value>") but not yet supported.
	- 'cfg_errorStr()' now returns either last full error string or error text associated with code.
	- removed possible multiple 'fclose()' on error in 'cfg_getString()' and 'cfg_getLine()'.
	- 'cfg_errorStr()' now has CFG_S_NOT_FOUND and CFG_S_INTERNAL_ERR strings.
	- hook for future logging subfunction 'cfg_logfile()' added.
	- "T", "Y", "F", "N" added to accepted Boolean values (same as VC.C in emulator products).
		"ENABLE" , "ENABLED" , "Y", "YES", "T", "TRUE" , "ON"	
		"DISABLE", "DISABLED", "N", "NO" , "F", "FALSE","OFF"

00.01.03,  2008-Mar-14
	- 'cfg_radix' was put back as DISMgen uses it.

00.01.02,  2008-Feb-04
	- 'cfg_getInteger()' now calls new internal 'cfg_clean()', 'cfg_quote()'
	  and 'cfg_clean()' routines.
	- 'cfg_getBoolean()' now calls new internal 'cfg_clean()', 'cfg_quote()'
	  and 'cfg_clean()' routines.
	- 'cfg_getString()' now calls new internal 'cfg_clean()' and 'cfg_quote()'.
	- 'cfg_getLine()' now calls new internal 'cfg_clean()' and 'cfg_quote()'.
	- 'cfg_clean()', 'cfg_del()' and 'cfg_quote()' code copied from
	  'whstring.c' so CONFIG module is self-contained.
	- corrected return status code description in 'cfg_getString()'
	- Removed 'cfg_radix()' due to lack of interest and appropriateness.
	- fixed 'cfg_process()'s CFG_STRSTR() argument handler that misused target pointer.

00.01.01,  2007-Jan-29
	- added default radix to cfg_getInteger(), (default is 10)
	- added new routine cfg_radix() to maintain new radix

00.01.00,  2007-Jan-22
	- Added cfg_process() routine
	- Added new status code for non-existant required item in entry table
	- cfg_getString() now supports section name checking without item specification
	- fixed cfg_getString() problem whereby item with NULL section name was not found

notes:
	Integer format is:

		[+|-|~]0[<octal_digits>]*[.] (note that a '.' means decimal number)
		[+|-|~]1-9[<dec_digits>]*[.]
		[+|-|~]0x[<hex_digits>]+
		[+|-|~]0b[<binary_digits>]+
		[+|-|~]'<characters>'

	Boolean format is:

		<true>  = ENABLE  ENABLED  YES Y TRUE  T ON  1
		<false> = DISABLE DISABLED NO  N FALSE F OFF 0

	define macro TEST_CONFIG for stand-alone testing

	Comment lines start with '#', ';' or '/' characters as first non-whitespace characters.

	Maximum string / line size is currently 4096 bytes.

	Error strings are not currently threadsafe.


Macros:
	_WIN32
	__linux__
	_CFG_TEST_


questions:
	allow anything in string definition even without quotes?
	boolean allow integers to be specified: zero versus non-zero?

todo:
	test true single- or double-quote string support, plus escaped quoting
	support "\\" type (registry-type) names
	finish cfg_setXxxx() routines
	add section name def post-']' checking
	add item definition post def checking
	add cfg_getDouble() routine or getFloat()
	add string length protection to section, item and def handling
	add [+|-|~][0-9]+. decimal character support
	simple expression support?
	use string-safe vsprintf in cfg_error
	harmonize/synchronize cfg_integer with other module's same code,
		add 'U' or 'L' suffix support?
	multi-word section and item name handling
	resolve '/' or '//'  comment handling in items (current '/' supported)
	support ('/'|';'|'#') comments after entry in line
	add cfg_getStringPtr()?
	add cfg_getLine() data type to 'cfg_process()'?
 */


/*
sample configuration table:

static CfgEntry cfg_table[] =

	CFG_TABLE_BEGIN
	CFG_SECTION( "[DIO]" )
	CFG_BOOLEAN(	"DCHcheck"	, dio_DCHchk		, CFG_O_OPTIONAL	, <default_value>	)
	CFG_INTEGER(	"DEBUG"		, dio_debug		, CFG_O_OPTIONAL	, <default_value>	)
	CFG_INTEGER(	"ENABLE"	, dio_enabled		, CFG_O_OPTIONAL	, <default_value>	)
	CFG_INTEGER(	"FAKE"		, dio_fake		, CFG_O_OPTIONAL	, <default_value>	)
	CFG_INTEGER(	"TICK"		, dio_intr_tick		, CFG_O_OPTIONAL	, <default_value>	)
	CFG_TABLE_END

	name
	type	CFG_BOOLEAN
		CFG_INT
		CFG_STRING
		CFG_STRPTR

	pointer
	flags:	CFG_REQUIRED	required
		CFG_OPTIONAL	optional

	Cfg_entries	cfg_table[] =
		CFG_TABLE_BEGIN
		CFG_INT(	DEBUG		, regen_debug		, CFG_OPTIONAL	)
		CFG_INT(	CONTROL		, regen_control		, CFG_OPTIONAL	)
		CFG_STRING(	???		, regen_???		, CFG_OPTIONAL	)
		CFG_BOOLEAN(	MVMODE		, regen_xxx		, CFG_OPTIONAL	)
		CFG_TABLE_END

	a = cfg_process( cfg_table, 0 ) ;
	if ( a < 0 )
		{
		printf( "\nregen configuration error: %s \n", cfg_lastError() ) ;
		REGEN_ERROR_RETURN ( ??? )
		}

*/

#ifdef _WIN32

		/*------------------------------------------------------*/
		/*			   Windows			*/
		/*------------------------------------------------------*/

				/* <nothing> */

#elif	__linux__

		/*------------------------------------------------------*/
		/*			   Linux			*/
		/*------------------------------------------------------*/


#endif	/*  ! _WIN32  */


#define	IS_WHITESPACE( x )	(strchr(" \t\r\n\v\f",(x)))
#define	IS_COMMENT_CHAR( x )	(strchr("#;",(x)))

#define	CFG_STRING_SIZE		4096

#define	CFG_RETURN_ERROR( code, msg )	return( cfg_full_error(code,fname,section,item,entry,msg) ) ;


	/*--------------------------------------------------------------*/
	/*			  local variables			*/
	/*--------------------------------------------------------------*/

static	int	cfg_errno	= -1 ;		/*  'last' error code	*/
static	int	cfg_defRadix	= 10 ;		/*  default radix	*/
static	char *	cfg_lastStr	= NULL ;	/*  last error string	*/
static	char *	cfg_logname	= NULL ;	/*  log file name	*/
static	char *	last_file	= NULL ;	/*  log file info	*/
static	char *	last_section	= NULL ;	/*  log file info also	*/


static struct					/*  error code table	*/
	{
	int	c_code ;
	char *	c_msg ;
	}    cfg_status_info[] =
		{
		{ CFG_S_GOOD		, "good status"			},
		{ CFG_S_BAD_OPEN	, "bad file open"		},
		{ CFG_S_BAD_ARG		, "bad argument"		},
		{ CFG_S_NO_SECTION	, "section not found"		},
		{ CFG_S_NO_ITEM		, "item not found"		},
		{ CFG_S_BAD_SECTION	, "bad section format"		},
		{ CFG_S_BAD_ITEM	, "bad item format"		},
		{ CFG_S_BAD_DEF		, "bad item definition"		},
		{ CFG_S_NOT_FOUND	, "section/item not found"	},
		{ CFG_S_NO_REQUIRED	, "required item not found"	},
		{ CFG_S_INTERNAL_ERR	, "internal error"		},
		{ -1			,  NULL				}
		} ;


	/*--------------------------------------------------------------*/
	/*			local prototypes			*/
	/*--------------------------------------------------------------*/

			/*  <none in this release>  */



		/*----------------------------------------------*/
		/*		      cfg_del			*/
		/*----------------------------------------------*/

	static char * cfg_del( char * s, int p, int n )
		{
		register int	ls ;

		/*--------------------------------------------------------------*/
		/*  Remove n chars from string s at position p.			*/
		/*								*/
		/*  enter:	s		affected string			*/
		/*		p		position to start delete	*/
		/*		n		number of bytes to delete	*/
		/*								*/
		/*  return:	NULL		s was NULL, p was not in	*/
		/*				string size, n was zero		*/
		/*		ptr		value of s if good operation.	*/
		/*								*/
		/*  notes:	delete position must be within the original	*/
		/*		string's size					*/
		/*								*/
		/*		no operation is done if not valid; null pointer	*/
		/*		is returned					*/
		/*								*/
		/*		if number of characters deleted exceeds the	*/
		/*		length of string, then only length of string	*/
		/*		will be deleted					*/
		/*--------------------------------------------------------------*/

		if ( s )
		    if ( (p >= 0) && (p < (ls=strlen(s))) && (n > 0) )
			{
			if ( (p + n ) >= ls )
				{
				s[ p ] = '\0' ;
				}
			else
				{
				/* move tail of string to position including	*/
				/* the '\0' character.				*/
				memmove( (char *) &s[p], (char *) &s[p+n], (ls - (p+n) + 1) ) ;
				}
			return ( s ) ;
			}
		return ( NULL ) ;
		}	/*  end of 'cfg_del'  */


		/*----------------------------------------------*/
		/*		      cfg_clean			*/
		/*----------------------------------------------*/

	static char * cfg_clean( char * str )
		{
		register char *	p ;
		register int	a ;

		/*------------------------------------------------------*/
		/*  Remove leading and trailing whitespace.		*/
		/*------------------------------------------------------*/

		if ( str )
			{
			for ( p = str ; ((isspace(*p)) || (*p == '\r') || (*p == '\n')) ; p++ )
				;
			if ( (a=(int)(p - str)) != 0 )
				{
				cfg_del( str, 0, a ) ;
				}
			if ( (a = (int)strlen(str)) != 0 )
			    for ( p = &str[ a-1 ] ; p != str ; p-- )
				{
				if ( (isspace(*p)) || (*p == '\r') || (*p == '\n') )
					{
					*p = '\0' ;	/*  remove trailing whitespace	*/
					}
				else
					{
					break ;
					}
				}
			}
		return ( str ) ;
		}	/*  end of 'cfg_clean'  */


		/*----------------------------------------------*/
		/*		      cfg_quote			*/
		/*----------------------------------------------*/

	static char * cfg_quote( char * s )
		{
		register int	a ;
		register char	t ;

		/*--------------------------------------------------------------*/
		/*  If the passed string is enclosed in double quotes ("),	*/
		/*  single quotes (') or reverse single quotes (`), then	*/
		/*  remove the quotes.  In either case, return the string's	*/
		/*  pointer.  This function is helpful when a parameter (string)*/
		/*  contains embedded spaces or other "white characters".	*/
		/*--------------------------------------------------------------*/

		if ( s )
			{
			t = *s ;
			if ( (t == '"') || (t == '\'') || (t == '`') )
				{
				a = (int) strlen( s ) - 1 ;
				if ( s[a] == t )
					{
					s[a] = '\0' ;
					cfg_del( s, 0, 1 ) ;
					}
				}
			}
		return ( s ) ;
		}	/*  end of 'cfg_quote'  */



	/*==============================================================*/
	/*			    cfg_radix				*/
	/*==============================================================*/

int cfg_radix( int radix )
	{
	int	old_radix ;

	/*--------------------------------------------------------------*/
	/*  Set and return value of default radix.			*/
	/*  (-1 probably means none set)				*/
	/*								*/
	/*  Warning: no sanity check performed on new radix.		*/
	/*--------------------------------------------------------------*/

	old_radix = cfg_defRadix ;
	if (radix > 0)
		{ cfg_defRadix = radix ; }
	return	( old_radix ) ;
	}	/*  end of 'cfg_radix'  */



#define	UNKNOWN_CODE_STRING	"<unknown config error code>" 

	/*==============================================================*/
	/*			    cfg_errorStr			*/
	/*==============================================================*/

char * cfg_errorStr( int code )
	{
	char *		p ;
	int		a ;

	/*--------------------------------------------------------------*/
	/*  Return either last error string or text associated with	*/
	/*  specified config error code.				*/
	/*								*/
	/*  enter:	code		 < 0, return last error string;	*/
	/*				>= 0, return string for 'code'	*/
	/*								*/
	/*  return:	char *		last error string (or NULL),	*/
	/*				description string of 'code',	*/
	/*				or UNKNOWN_CODE_STRING value	*/
	/*--------------------------------------------------------------*/

	p = (code < 0) ? cfg_lastStr : UNKNOWN_CODE_STRING ;
	if ( code >= 0 )
	   for ( a = 0 ; (cfg_status_info[a].c_msg) ; ++a )
	      if ( cfg_status_info[a].c_code == code )
		{
		return ( cfg_status_info[a].c_msg ) ;
		}
	return ( p ) ;
	}	/*  end of 'cfg_errorStr'  */


	/*==============================================================*/
	/*			    cfg_lastError			*/
	/*==============================================================*/

int cfg_lastError( void )
	{
	/*--------------------------------------------------------------*/
	/*  Return value of last cfg error code.			*/
	/*								*/
	/*  return:	-1   undefined string value			*/
	/*		 0   one of the FALSE-type strings		*/
	/*		 1   one of the TRUE-type  strings		*/
	/*--------------------------------------------------------------*/

	return ( cfg_errno ) ;
	}	/*  end of 'cfg_lastError'  */


		/*----------------------------------------------*/
		/*		    cfg_logentry		*/
		/*----------------------------------------------*/

	static int cfg_logentry( char * file, char * section, char * item, const char * msg, ... )
		{
		int		a ;
		va_list		va ;
		char		tmp[ CFG_STRING_SIZE ] ;
		FILE *		fp ;

		a = 0 ;
		if ( cfg_logname )
			{
			fp = fopen( cfg_logname, "at" ) ;
			if ( fp )
				{
				/* check against last file / section */
				fprintf( fp, "[%s: %s | %s ] ",
					(file)    ? file    : "<NULL>",
					(section) ? section : "<NULL>",
					(item)    ? item    : "<NULL>"
					) ;
				tmp[ 0 ] = '\0' ;
				va_start( va, msg ) ;
				/*  (need string-safe version)  */
				a = vsprintf( tmp, msg, va ) ;
				va_end( va ) ;

				fprintf( fp, tmp ) ;

				fprintf( fp, " \n" ) ;

				fclose( fp ) ;
				if ( last_file )	free( last_file ) ;
				if ( last_section )	free( last_section ) ;
				last_file = last_section = NULL ;
				if ( file )		last_file    = strdup( file ) ;
				if ( section )		last_section = strdup( section ) ;
				}
			}
		return ( a ) ;
		}	/*  end of 'cfg_logentry'  */


		/*----------------------------------------------*/
		/*		      cfg_error			*/
		/*----------------------------------------------*/

	static int cfg_error( int code, const char * msg, ... )
		{
		va_list		va ;
		char		tmp[ CFG_STRING_SIZE ] ;

		if ( cfg_lastStr )
			{
			free( cfg_lastStr ) ;
			cfg_lastStr = NULL ;
			}
		cfg_errno = code ;
		tmp[ 0 ] = '\0' ;
		va_start( va, msg ) ;
		/*  (need string-safe version)  */
		vsprintf( tmp, msg, va ) ;
		va_end( va ) ;
		cfg_lastStr = strdup( tmp ) ;
		return ( code ) ;
		}	/*  end of 'cfg_error'  */


		/*----------------------------------------------*/
		/*		    cfg_full_error		*/
		/*----------------------------------------------*/

	static int cfg_full_error( int code, char * fname, char * section, char * item, char * entry, char * msg )
		{
		char		tmp[ CFG_STRING_SIZE ] ;

		tmp[0] = '\0' ;
		if ( (NULL != msg) && ('\0' != *msg) )
			{ sprintf( &tmp[strlen(tmp)], "%s:", msg ) ; }
		if ( (NULL != fname) && ('\0' != *fname) )
			{ sprintf( &tmp[strlen(tmp)], " file '%s',", fname ) ; }
		if ( (NULL != section) && ('\0' != *section) )
			{ sprintf( &tmp[strlen(tmp)], " section [%s],", section ) ; }
		if ( (NULL != item) && ('\0' != *item) )
			{ sprintf( &tmp[strlen(tmp)], " item '%s',", item ) ; }
		if ( (NULL != entry) && ('\0' != *entry) )
			{ sprintf( &tmp[strlen(tmp)], " entry '%s',", entry ) ; }
		return ( cfg_error( code, tmp ) ) ;
		}


		/*----------------------------------------------*/
		/*		    boolean_value		*/
		/*----------------------------------------------*/

	static int boolean_value( char * str )
		{
		int		a ;

		/*------------------------------------------------------*/
		/*  Return boolean value associated with string 'str'.	*/
		/*							*/
		/*  enter:	str  char * to string to test		*/
		/*							*/
		/*  return:	-1   undefined string value		*/
		/*		 0   one of the FALSE-type strings	*/
		/*		 1   one of the TRUE-type  strings	*/
		/*------------------------------------------------------*/

		static struct
			{
			char *		text ;
			short		value ;
			}    boolTable[] =
			{
			  { "ENABLE"	,  1	}	, { "ENABLED"	,  1	}
			, { "Y"		,  1	}	, { "YES"	,  1	}
			, { "T"		,  1	}	, { "TRUE"	,  1	}
			, { "ON"	,  1	}	, { "1"		,  1	}
			, { "DISABLE"	,  0	}	, { "DISABLED"	,  0	}
			, { "N"		,  0	}	, { "NO"	,  0	}
			, { "F"		,  0	}	, { "FALSE"	,  0	}
			, { "OFF"	,  0	}	, { "0"		,  0	}
			, {  NULL	, -1	}
			} ;

		for ( a = 0 ; (boolTable[a].text) ; ++a )
		    if ( stricmp(boolTable[a].text,str) == 0 )
			{
			return ( boolTable[a].value ) ;
			}
		/*  should boolean allow zero versus non-zero integer
		**  values to be recognized?
		*/
		return ( -1 ) ;
		}	/*  end of 'boolean_value'  */


		/*----------------------------------------------*/
		/*		   ignoreWhitespace		*/
		/*----------------------------------------------*/

	static char * ignoreWhitespace( char * p )
		{
		/*----------------------------------------------*/
		/*  ignore leading whitespace in string 'p'.	*/
		/*----------------------------------------------*/

		if ( p )
		    for ( ; (*p) && IS_WHITESPACE(*p) ; ++p )
			{
			/*  move past any whitespace  */
			}
		return ( p ) ;
		}	/*  end of 'ignoreWhitespace'  */


		/*----------------------------------------------*/
		/*		   isNotCommentLine		*/
		/*----------------------------------------------*/

	static char * isNotCommentLine( char * p )
		{
		/*------------------------------------------------------*/
		/*  If comment line then return NULL, else point to	*/
		/*  start of the first non-whitespace character.	*/
		/*							*/
		/*  Comment lines are those whose first non-whitespace	*/
		/*  is a '#', ';' or '/'.				*/
		/*  ("Blank" lines are considered comment lines.)	*/
		/*------------------------------------------------------*/

		if ( p )
			{
			p = ignoreWhitespace( p ) ;
			if ( (*p == '\0') || (*p == '#') || (*p == ';') || (*p == '/') )
				{
				p = NULL ;
				}
			}
		return ( p ) ;
		}	/*  end of 'isNotCommentLine'  */


		/*----------------------------------------------*/
		/*		    isSectionEntry		*/
		/*----------------------------------------------*/

	static int isSectionEntry( char * p )
		{
		/*------------------------------------------------------*/
		/*  Is this a section entry?				*/
		/*							*/
		/*  This version only checks if the leading character	*/
		/*  is a '['.						*/
		/*------------------------------------------------------*/

		return ( (*p == '[')  ) ;
		}	/*  end of 'isSectionEntry'  */


		/*----------------------------------------------*/
		/*		   getSectionEntry		*/
		/*----------------------------------------------*/

	static int getSectionEntry( char * p, char * sectp )
		{
		char *		p1 ;

		/*------------------------------------------------------*/
		/*  Get section name defined in current line.		*/
		/*							*/
		/*  return:	-1	NULL 'p' pointer, or		*/
		/*			first char is not a '['		*/
		/*		 1	trailing char is not a ']'.	*/
		/*		 0	good return.			*/
		/*							*/
		/*		*sectp	name of found section		*/
		/*							*/
		/* WARNINGS:	No target string overflow checking	*/
		/*		currently done!				*/
		/*							*/
		/*		No comments currently allowed in the	*/
		/*		section name '[' ... ']'		*/
		/*------------------------------------------------------*/

		p1 = sectp ;
		if ( p )
		  if ( *(p++) == '[' )
			{
			p = ignoreWhitespace( p ) ;
			for ( ; (*p) && (*p != ']') && (! IS_WHITESPACE(*p)) ; ++p )
				{
				/*  copy our possible section name  */
				*(p1++) = *p ;
				}
			*p1 = '\0' ;
			p = ignoreWhitespace( p ) ;
			if ( *p == ']' )
				{
				/*  what about checking after ']'?  */
				return ( 0 ) ;		/*  found trailing ']'  */
				}
			}
		return ( 1 ) ;		/*  no or invalid section name or bad format!  */
		}	/*  end of 'getSectionEntry'  */


		/*----------------------------------------------*/
		/*		     getItemName		*/
		/*----------------------------------------------*/

	static int getItemName( char ** pptr, char * namep )
		{
		char *		p ;
		char *		p1 ;

		/*------------------------------------------------------*/
		/*  Get item name defined in current line.		*/
		/*							*/
		/*  return:	-1	NULL 'p' pointer, or		*/
		/*			first char is not a '[', or	*/
		/*			trailing char is not a ']'.	*/
		/*		 0	good return.			*/
		/*							*/
		/*		*namep	name of found section		*/
		/*------------------------------------------------------*/

		p = *pptr ;
		p1 = namep ;
		if ( p )
		    if ( namep )
			{
			p = ignoreWhitespace( p ) ;
			for ( ; (*p) && (*p != '=') && (! IS_WHITESPACE(*p)) ; ++p )
			    if ( ! IS_COMMENT_CHAR(*p) )
				{
				/*  copy possible item name  */
				*(p1++) = *p ;
				}
			*p1 = '\0' ;
			p = ignoreWhitespace( p ) ;
			*pptr = p ;
			return ( 0 ) ;	
			}
		return ( -1 ) ;
		}	/*  end of 'getItemName'  */


		/*----------------------------------------------*/
		/*		     getItemDef			*/
		/*----------------------------------------------*/

	static int getItemDef( char * p, char * defp )
		{
		char *		p1 ;
		char		quote ;
		int		a ;

		/*------------------------------------------------------*/
		/*  Get item definition in current line.		*/
		/*							*/
		/*  return:	-1	NULL 'p' pointer, or		*/
		/*			NULL 'defp' pointer, or		*/
		/*			first non-whitespace char is	*/
		/*			not a '='			*/
		/*		 0	good return.			*/
		/*							*/
		/*		*defp	name of found section		*/
		/*							*/
		/* WARNINGS:	No target string overflow checking	*/
		/*		currently done!				*/
		/*							*/
		/*------------------------------------------------------*/

		if ( (p) && (defp) )
		    if ( *(p=ignoreWhitespace(p)) == '=' )
			{
			/*
			** current version (after '=' character):
			** 	skip leading whitespace 
			** 	if quote
			** 		scan/copy to next quote
			** 	else
			** 		scan/copy to next whitespace
			** 
			** new version (after '=' character):
			** 	p  = 1st  non-whitespace character
			** 	p1 = last non-whitespace character
			*/
			p = ignoreWhitespace( p+1 ) ;
			for ( p1 = p, quote = 0 ; (*p1) ; ++p1 )
				{
				if ( quote && (*p1 != quote) )
					{
					/*  in single or double quote and have not found terminator  */
					/*  do nothing  */
					}
				else if ( ((*p1 == '"') || (*p1 == '\'')) && (! (*(p1-1) != '\\')) )
					{
					/*  not already in quote and not escaped quote character
					 *  so start of single or double quote
					 */
					quote = *p1 ;
					}
				/* else if ( (*p1 == '/') && (*(p1-1) == '/') )
				** 	{
				**	}
				*/
				else if ( IS_COMMENT_CHAR(*p1) && IS_WHITESPACE(*(p1-1)) )
					{
					/* not in quote, we are comment character
					** and previous character was whitespace
					** so terminate the line
					*/
					break ;
					}
				}

			/*  trim trailing whitespace  */

			for ( ; (p1 > p) && (IS_WHITESPACE(*(p1-1))) ; --p1 )
				{
				}

			/*  copy string (if any) to user buffer  */

			a = (p1 - p) ;
			if ( a > 0 )
				{
				strncpy( defp, p, a ) ;
				}
			defp[ a ] = '\0' ;
			return ( 0 ) ;
			}
		return ( -1 ) ;
		}	/*  end of 'getItemDef'  */



	/*  possible prefix modifier  */
enum	{
	pre_plus,		/*  '+'  */
	pre_minus,		/*  '-'  */
	pre_not			/*  '~'  */
	}    Int_prefix ;


	/*==============================================================*/
	/*			     cfg_integer			*/
	/*==============================================================*/

int cfg_integer( char ** sptr, long * value )
	{
	unsigned long		t ;
	int			radix ;
	int			digits ;
	char *			p ;
	char			c ;
	int			prefix ;
	char *			firstDigit ;

	/*--------------------------------------------------------------*/
	/*  Convert character string to native integer.			*/
	/*								*/
	/*  enter:	sptr	pointer to string's char *		*/
	/*		value	pointer to returned 'long' value	*/
	/*								*/
	/*  return:	-1	no numeric digits seen			*/
	/*		-2	invalid binary digit			*/
	/*		-3	invalid octal digit			*/
	/*		-4	unterminated character constant (')	*/
	/*		 0	radix specifier seen but no digits(!)	*/
	/*		>0	number of valid digits			*/
	/*								*/
	/*		value	updated value (init'ed to 0)		*/
	/*		sptr	updated char pointer's pointer		*/
	/*								*/
	/*								*/
	/*  format:	[+|-|~] <integer>				*/
	/*								*/
	/*		<integer>	<binary_int>			*/
	/*				<octal_int>			*/
	/*				<decimal_int>			*/
	/*				<hexadecimal_int>		*/
	/*				<character_int>			*/
	/*								*/
	/*		<binary_int>	0b[<binary_digits>]+		*/
	/*		<octal_int>	0[<octal_digits>]*		*/
	/*		<decimal_int>	1-9[<dec_digits>]*[.]		*/
	/*		<hexadecimal_int> 0x[<hex_digits>]+		*/
	/*		<character_int>	'<characters>'			*/
	/*								*/
	/*								*/
	/*		<binary_digits>	{01_}				*/
	/*		<octal_digits>	{0..7_}				*/
	/*		<dec_digits>	{0..9_}				*/
	/*		<hex_digits>	{0..9a..fA..F_}			*/
	/*		<characters>	{!'}				*/
	/*								*/
	/*  notes:							*/
	/*	Null byte terminates string/conversion.  (duh)		*/
	/*	Allow and ignore '_' in numbers for human convenience.	*/
	/*	Escape sequences not currently supported in char	*/
	/*	 strings.						*/
	/*--------------------------------------------------------------*/

	digits	= -1 ;		/*  initially "no digits seen"		*/
	radix	= cfg_defRadix ; /*  assume the default radix		*/
	t	= 0L ;		/*  initialize value			*/
	prefix	= pre_plus ;	/*  assume positive number		*/
	firstDigit = NULL ;	/*  ptr to first digit character seen	*/
	p	= *sptr ;	/*  easier to use temp for byte pointer	*/

	if ( (c=*p) == '-' )	/*  allow leading +, - or ~ character	*/
		{
		prefix = pre_minus ;
		c = *(++p) ;
		}
	else if ( c == '+' )
		{
		prefix = pre_plus ;
		c = *(++p) ;
		}
	else if ( c == '~' )
		{
		prefix = pre_not ;
		c = *(++p) ;
		}

	if ( isdigit(c) )
		{
		digits = 0 ;
		firstDigit = p ;		/*  save our first digit pointer  */
		if ( c == '0' )
			{
			radix = 8 ;
			c = *(++p) ;
			if ( toupper(c) == 'X' )
				{
				/*  hex number  */
				radix = 16 ;
				c = *(++p) ;
				}
			else if ( toupper(c) == 'B' )
				{
				/*  binary number  */
				radix = 2 ;
				c = *(++p) ;
				}
			else
				{
				++digits ;	/*  we've seen a single '0' so far  */
				}
			}
		for ( ; (c == '_') || ((radix==16)? isxdigit(c) : isdigit(c)) ; )
			{
			if ( c == '_' )
				{
				c = *(++p) ;
				}
			else
				{
				if ( (radix == 2) && (c > '1') )
					{
					digits = -2 ;
					break ;
					}
				if ( (radix == 8) && ((c == '8') || (c == '9')) )
					{
					digits = -3 ;
					break ;
					}
				if ( (radix == 16) && (c > '9') )
					{
					c = (char) ('0' + 10 + (toupper(c) - 'A')) ;
					}
				t = (t * radix) + (c - '0') ;
				c = *(++p) ;
				++digits ;
				}
			}
		}
	else if ( c == '\'' )
		{
		/*  character constant  */
		digits = 0 ;
		for ( ; (c=*(++p)) && (c != '\'') ; ++digits )
			{
			if ( c == '\\' )
				{
				/*  full escaped characters not yet supported
				** if ( *(++p) )
				**	save raw escaped character
				** else
				**	can't escape terminating NULL character - error the guy?
				**
				*/
				}
			t = (t << 8) | (c & 0x00FF) ;
			}
		if ( c != '\'' )
			{
			/*  unmatched '\''  */
			digits = -4 ;
			}
		}
	if ( *p == '.' )
		{
		if ( (radix == 8) && (firstDigit) )
			{
			/*  radix 8 string really radix 10 with at least 1 digit seen,
			 *  re-convert to base 10 with Q & D code
			 */
			for ( t = 0 ; firstDigit != p ; ++firstDigit )
			    if ( (c=*firstDigit) != '_' )
				{
				t = (t * 10) + (c - '0') ;
				}
			++p ;	/*  move past terminating '.'  */
			}
		else if ( radix == 10 )
			{
			/*  '.' suffix on decimal integer is okay  */
			++p ;	/*  move past terminating '.'  */
			}
		}
	*sptr = p ;
	if ( prefix == pre_not )
		{
		t = ~ (long) t ;  /*  adjust for leading - or ~ character seen  */
		}
	else if ( prefix == pre_minus )
		{
		t = - (long) t ;
		}
	*value	= (long) t ;
	return ( digits ) ;
	}	/*  end of 'cfg_integer'  */


	/*==============================================================*/
	/*			     cfg_getBoolean			*/
	/*==============================================================*/

int cfg_getBoolean( char * fname, char * section, char * item, int * valuep, int defValue )
	{
	char		entry[ CFG_STRING_SIZE ] ;
	int		result ;
	int		a ;

	/*--------------------------------------------------------------*/
	/*  Get boolean value from configuration file.			*/
	/*								*/
	/*  return:	CFG_S_GOOD	item found and good,		*/
	/*		CFG_S_BAD_DEF	bad boolean format,		*/
	/*		CFS_S_xxxx	other config error		*/
	/*								*/
	/*  Note:	*valuep is updated ONLY if file/section/item	*/
	/*		found and boolean conversion is good.		*/
	/*--------------------------------------------------------------*/

	/*  (check for embedded spaces?)  */

	entry[ 0 ] = '\0' ;		/*  (for error messages)  */
	result = cfg_getString( fname, section, item, &entry[0], (sizeof(entry)-2) ) ;
	if ( result == CFG_S_GOOD )
		{
		cfg_clean( entry ) ;
		cfg_quote( entry ) ;
		cfg_clean( entry ) ;
		if ( entry[0] == '\0' )
			{
			if ( valuep == NULL )
				{ CFG_RETURN_ERROR(CFG_S_BAD_DEF,"invalid boolean definition") }
			*valuep = defValue ;
			}
		else
			{
			a = boolean_value( entry ) ;
			if ( a < 0 )
				{ CFG_RETURN_ERROR(CFG_S_BAD_DEF,"invalid boolean definition") }
			if ( valuep )
				{ *valuep = (a == 1) ; }
			}
		}
	return ( result ) ;
	}	/*  end of 'cfg_getBoolean'  */


	/*==============================================================*/
	/*			    cfg_getInteger			*/
	/*==============================================================*/

int cfg_getInteger( char * fname, char * section, char * item, int * valuep )
	{
	char		entry[ CFG_STRING_SIZE ] ;
	int		result ;
	int		a ;
	long		v ;
	char *		p ;

	/*--------------------------------------------------------------*/
	/*  Get integer value from configuration file	.		*/
	/*								*/
	/*  return:	CFG_S_GOOD	item found and good,		*/
	/*		CFG_S_BAD_DEF	bad integer format,		*/
	/*		CFS_S_xxxx	other config error		*/
	/*								*/
	/*  Note:	*valuep is updated ONLY if file/section/item	*/
	/*		found and int conversion is good.		*/
	/*--------------------------------------------------------------*/

	/*  (check for embedded spaces?)  */

	entry[ 0 ] = '\0' ;		/*  (for error messages)  */
	result = cfg_getString( fname, section, item, &entry[0], (sizeof(entry)-2) ) ;
	if ( result == CFG_S_GOOD )
		{
		cfg_clean( entry ) ;
		cfg_quote( entry ) ;
		cfg_clean( entry ) ;
		if ( entry[0] == '\0' )
			{ CFG_RETURN_ERROR(CFG_S_BAD_DEF,"invalid integer definition") }
		p = &entry[0] ;
		a = cfg_integer( &p, &v ) ;
		if ( a <= 0 )
			{ CFG_RETURN_ERROR(CFG_S_BAD_DEF,"invalid integer definition") }
		if ( valuep )
			{ *valuep = (int) v ; }
		}
	return ( result ) ;
	}	/*  end of 'cfg_getInteger'  */


	/*==============================================================*/
	/*			     cfg_getString			*/
	/*==============================================================*/

int cfg_getString( char * fname, char * section, char * item, char * buffptr, int buffsz )
	{
	FILE *		fp ;
	int		result ;
	char *		p ;
	char *		pi ;
	char		line[ CFG_STRING_SIZE ] ;
	char		this_section[ CFG_STRING_SIZE ] ;
	char		this_item[ CFG_STRING_SIZE ] ;
	char		this_def[ CFG_STRING_SIZE ] ;
	int		lineNumber ;
	char *		entry ;

	/*--------------------------------------------------------------*/
	/*  Search for and return information file definition for	*/
	/*  specified item.						*/
	/*  (Similar to MS getPrivateProfileString() routine)		*/
	/*								*/
	/*  enter:	fname		char ptr to full file name	*/
	/*		section		char ptr to section name, or	*/
	/*				NULL if no section check (first	*/
	/*				matching item name will be used)*/
	/*		item		char ptr to item name, or	*/
	/*				NULL if no item check to be done*/
	/*				(section name will be checked)	*/
	/*		buffptr		optional char ptr to buffer to	*/
	/*				receive any item definition	*/
	/*		buffsz		char size of buffer 'buffptr'	*/
	/*								*/
	/*  return:	CFG_S_NOT_FOUND		(usual error codes)	*/
	/*		CFG_S_BAD_OPEN					*/
	/*		CFG_S_BAD_ARG					*/
	/*		CFG_S_BAD_SECTION				*/
	/*		CFG_S_BAD_ITEM					*/
	/*		CFG_S_BAD_DEF					*/
	/*		CFG_S_GOOD		item found!		*/
	/*								*/
	/*  if section and item are NULL, test file existence		*/
	/*  if section and no item, section existence tested		*/
	/*  if no section and item, first item found tested		*/
	/*  if section and item, exact section/item match needed	*/
	/*								*/
	/*  Note:	*buffptr is updated ONLY if file/section/item	*/
	/*		found.						*/
	/*--------------------------------------------------------------*/

	/*  

	Configuration file format:

	non-comment, non-blank line:

		<section_entry>
		<definition_entry>


	<section_entry>		[ <section_name> ]
	<section_name>		<word>

	<definition_entry>	<definition_name> = <definition_string>
	<definition_name>	<word>
	<definition_string>	<word>
				<string_literal>

	<string_literal>	<single_quote_entry>
				<double_quote_entry>

	<single_quote_entry>	' <non_quote_text> '
	<double_quote_entry>	" <non_quote_text> "


	comments	initial # or ; not in <string_literal>

	all definitions contained on single line (no continuation via '\)
	\r, \f, \n, \t, ' ' are treated as whitespace

	accept '=' along with non-'=' entries in this release

	section name and item name testing are case insensitive.
	 */

	result	= CFG_S_NOT_FOUND ;
	fp	= NULL ;
	entry	= NULL ;				/* (for CFG_RETURN_ERROR routine) */
	if ( ! (fname) )
		{ CFG_RETURN_ERROR(CFG_S_BAD_OPEN,"no file name specified") }
 	if ( ! (fp=fopen(fname,"rt")) )
		{ CFG_RETURN_ERROR(CFG_S_BAD_OPEN,"error opening configuration file") }

	/*  search for specified section in optional section  */
	/*  if no section then search for first item without section  */

	this_def[0] = this_item[0] = this_section[0] = '\0' ;
	result = CFG_S_BAD_ARG ;
	if ( (section) || (item) )
		{
		if ( ! (section) )
			{ section = "" ; }	/*  no section specified - default to "no section" name  */
		result = CFG_S_NOT_FOUND ;
		this_def[0] = '\0' ;
		for ( lineNumber = 1 ; (pi=p=fgets(line,(sizeof(line)-1),fp)) ; ++lineNumber )
		    if ( (p=isNotCommentLine(p)) )
			{
			if ( isSectionEntry(p) )
				{
				if ( getSectionEntry(p,this_section) )
					{
					fclose( fp ) ;
					fp = NULL ;
					CFG_RETURN_ERROR(CFG_S_BAD_SECTION,"bad section entry")
 					}
				if ( (section[0] != 0) && (item == NULL) )
					{
					/* user section name specified, but no item number - user is 
					** checking for section name existance
					*/
					if ( stricmp(section,this_section) == 0 )
						{
						result = CFG_S_GOOD ;	/*  we match - so return good return  */
						break ;
						}
					}
				if ( (this_section[0]) && (section[0] == '\0') )
					{
					/*  some config section now found and section none wanted - so exit  */
					break ;
					}
				}
			else if ( getItemName(&p,this_item) < 0 )
				{
				fclose( fp ) ;
				fp = NULL ;
				CFG_RETURN_ERROR(CFG_S_BAD_ITEM,"bad item entry")
 				}
			else if (  (this_item) /* WARNING: eval order assumed */
				&& (stricmp(this_section,section) == 0)
				&& (stricmp(this_item,item) == 0)
				)
				{
				this_def[0] = '\0' ;
				if ( getItemDef(p,this_def) < 0 )
					{
					fclose( fp ) ;
					fp = NULL ;
					CFG_RETURN_ERROR(CFG_S_BAD_DEF,"bad item definition")
					}
				if ( buffptr )
				    if ( buffsz )
					{
					cfg_clean( this_def ) ;
					cfg_quote( this_def ) ;
					strncpy( buffptr, this_def, buffsz ) ;
					}
				result = CFG_S_GOOD ;	/* Whoopee! */
				break ;
				}
			}
		}
	if ( fp )
		{ fclose( fp ) ; }
	return ( result ) ;
	}	/*  end of 'cfg_getString'  */


	/*==============================================================*/
	/*			     cfg_getLine			*/
	/*==============================================================*/

int cfg_getLine( char * fname, char * section, int lineNum, char * buffptr, int buffsz )
	{
	FILE *		fp ;
	int		result ;
	char *		p ;
	char *		pi ;
	char		line[ CFG_STRING_SIZE ] ;
	char		this_section[ CFG_STRING_SIZE ] ;
	int		lineNumber ;
	int		thisSectionLine ;
	char *		item	= NULL ;	/* (dummy for CFG_RETURN_ERROR macro) */
	char *		entry	= NULL ;	/* (dummy for CFG_RETURN_ERROR macro) */

	/*--------------------------------------------------------------*/
	/*  Return text line corresponding to the relative line number	*/
	/*  specified for the section specified.			*/
	/*								*/
	/*  enter:	fname		char ptr to full file name	*/
	/*		section		char ptr to section name, or	*/
	/*				NULL if no section check (first	*/
	/*				matching item name will be used)*/
	/*		lineNum		line number within current	*/
	/*				section name to obtain		*/
	/*				(1-based)			*/
	/*				(section name with be checked)	*/
	/*		buffptr		optional char ptr to buffer to	*/
	/*				receive any item definition	*/
	/*		buffsz		char size of buffer 'buffptr'	*/
	/*								*/
	/*  return:	CFG_S_GOOD					*/
	/*		CFG_S_NOT_FOUND					*/
	/*		CFG_S_BAD_OPEN					*/
	/*		CFG_S_BAD_SECTION				*/
	/*								*/
	/*  notes:	trailing \r's and \n's are removed from string;	*/
	/*		user string parameter is set to null string	*/
	/*		 before most of routine is run			*/
	/*--------------------------------------------------------------*/

/*
** printf( "\nfname: %s, section: %s, line: %d, buffsz: %d \n",
**	fname,
**	(section)? section : "<NULL>"
**	, lineNum
**	, buffsz ) ;
*/
	result	= CFG_S_NOT_FOUND ;
	this_section[0] = '\0' ;
	fp	= NULL ;
	if ( NULL == fname )
		{ CFG_RETURN_ERROR(CFG_S_BAD_OPEN,"no file name specified") }
	if ( ! (fp=fopen(fname,"rt")) )
		{ CFG_RETURN_ERROR(CFG_S_BAD_OPEN,"error opening file") }

	/*  search for specified section in optional section  */
	/*  if no section then search for first item without section  */

	if ( ! (section) )
		{
		/*  no section specified - force to "no section" name  */
		section = "" ;
		}
	if ( section ) /* always set in this rev) */
		{
		thisSectionLine  = 0 ;
		if ( buffptr )
		    if ( buffsz )
			{ *buffptr = '\0' ; }
		for ( lineNumber = 1 ; (pi=p=fgets(line,(sizeof(line)-1),fp)) ; ++lineNumber )
		    if ( (p=isNotCommentLine(p)) )
			{
			if ( isSectionEntry(p) )
				{
				if ( getSectionEntry(p,this_section) )
					{
					fclose( fp ) ;
					fp = NULL ;
					result = cfg_error( CFG_S_BAD_SECTION, "file '%s', line %d,bad section entry: '%s' ", fname, lineNumber, pi ) ;
					break ;
					}
				if ( (this_section[0]) && (section[0] == '\0') )
					{
					/*  some config section now found and section none wanted - so exit  */
					break ;
					}
				}
			else if ( stricmp(this_section,section) == 0 )
				{
				/*  this is the section we wanted...  */
				if ( (++thisSectionLine) == lineNum )
					{
					if ( buffptr )
					    if ( buffsz )
						{
						int		a ;
						char *		tp ;

						if ( (a = (int)strlen(line)) != 0 )
						  for ( tp = &line[ a-1 ] ; tp != line ; --tp )
							{
							if ( (*tp != '\r') && (*tp != '\n') && (*tp != ' ') )
								{ break ; }
							*tp = '\0' ; /* remove trailing whitespace */
							}
						cfg_clean( line ) ;
						cfg_quote( line ) ;
						strncpy( buffptr, line, buffsz ) ;
						}
					result = CFG_S_GOOD ; /* (should already be set, but...) */
					break ;
					}
				}
			}
		}
	if ( fp )
		{ fclose( fp ) ; }
	return ( result ) ;
	}	/*  end of 'cfg_getLine'  */

#define	CFG_PROCESS_ERROR( code, msg )	{ CFG_RETURN_ERROR( code, msg ) return ( -1 ) ; }


	/*==============================================================*/
	/*			    cfg_process				*/
	/*==============================================================*/

GBL_DEF	int cfg_process( char * fname, CfgEntry * cfgTable )
	{
	int		a ;
	int		tmpInt ;
	CfgEntry *	cp ;
	char		section[ CFG_STRING_SIZE ] ;
	char		strTmp [ CFG_STRING_SIZE ] ;
	int		result ;
	char *		item	= NULL ;		/* (for CFG_PROCESS_ERROR/CFG_RETURN_ERROR macro) */
	char *		entry	= NULL ;		/* (for CFG_PROCESS_ERROR/CFG_RETURN_ERROR macro) */

	/*--------------------------------------------------------------*/
	/*  Process a configuration definition table.			*/
	/*								*/
	/*  enter:	fname		char ptr to full file name	*/
	/*		cfgTable	table of entries to process	*/
	/*								*/
	/*  return:	-1		file/format/def error of some	*/
	/*				type				*/
	/*		 0		processing all okay		*/
	/*--------------------------------------------------------------*/

	result		=  -1  ;
	section[0]	= '\0' ;
	if ( (NULL == cfgTable) || (NULL == fname) )
		{ return ( cfg_error(CFG_S_BAD_ARG,"no config table or file specified") ) ; }
	for ( cp = cfgTable ; cp->cfgName ; ++cp )
		{
		item	= cp->cfgName ;
		switch ( cp->cfgType )
			{
		case CFG_T_SECTION :
			strncpy( section, cp->cfgName , (sizeof(section) - 1) ) ;
			if ( section[0] == '[' )
			    if ( section[ strlen(section) - 1 ] == ']' )
				{
				/*  strip surrounding [...] from section name  */
				section[ strlen(section) - 1 ] = '\0' ;
				strcpy( section, &section[1] ) ;
				}
			break ;

		case CFG_T_BOOLEAN :
			a = cfg_getBoolean( fname, section, item, &tmpInt, cp->cfgType ) ;
			if ( CFG_S_GOOD != a )
				{
				if ( CFG_S_NOT_FOUND != a )
					{ return ( -1 ) ;	/*  error string and code already set up  */ }
				if ( ! (cp->cfgFlags & CFG_O_OPTIONAL) )
					{ CFG_PROCESS_ERROR(CFG_S_NO_REQUIRED,"required entry not found") }
				}
			else if ( cp->cfgPtr )
				{ * (int *) cp->cfgPtr = tmpInt ; }
			break ;

		case CFG_T_INT :
			a = cfg_getInteger( fname, section, cp->cfgName, &tmpInt ) ;
			if ( CFG_S_GOOD != a )
				{
				if ( CFG_S_NOT_FOUND != a )
					{ return ( -1 ) ; }		/*  error string and code already set up  */
				if ( ! (cp->cfgFlags & CFG_O_OPTIONAL) )
					{ CFG_PROCESS_ERROR(CFG_S_NO_REQUIRED,"required entry not found") }
				}
			else  if ( cp->cfgPtr )
				{ * (int *) cp->cfgPtr = tmpInt ; }
			break ;

		case CFG_T_STRING :
			a = cfg_getString( fname, section, cp->cfgName, strTmp, (sizeof(strTmp) - 1) ) ;
			if ( CFG_S_GOOD != a )
				{
				if ( CFG_S_NOT_FOUND != a )
					{ return ( -1 ) ;	/*  error string and code already set up  */ }
				if ( ! (cp->cfgFlags & CFG_O_OPTIONAL) )
					{ CFG_PROCESS_ERROR(CFG_S_NO_REQUIRED,"required entry not found") }
				}
			else if ( cp->cfgPtr )
				{ strncpy( cp->cfgPtr, strTmp, (CFG_STRING_SIZE - 1) ) ; }
			break ;

		case CFG_T_STRPTR :
			a = cfg_getString( fname, section, cp->cfgName, strTmp, (sizeof(strTmp) - 1) ) ;
			if ( CFG_S_GOOD != a )
				{
				if ( CFG_S_NOT_FOUND != a )
					{ return ( -1 ) ;	/*  error string and code already set up  */ }
				if ( ! (cp->cfgFlags & CFG_O_OPTIONAL) )
					{ CFG_PROCESS_ERROR(CFG_S_NO_REQUIRED,"required entry not found") }
				}
			else  if ( cp->cfgPtr )
				{
				if ( *(char **)(cp->cfgPtr) )
					{
					free( *(char **)(cp->cfgPtr) ) ;	/*  free any previous item  */
					* (char **) cp->cfgPtr = NULL ;
					}
				* (char **) cp->cfgPtr = strdup( strTmp ) ;
				}
			break ;

		default :
			CFG_PROCESS_ERROR(CFG_S_BAD_ARG,"invalid table entry type")
			}
		result = 0 ;
		}
	return ( result ) ;
	}	/*  end of 'cfg_process'  */


	/*==============================================================*/
	/*			    cfg_display				*/
	/*==============================================================*/

GBL_DEF	int cfg_display( char * fname, CfgEntry * cfgTable, FILE * logfp )
	{
	CfgEntry *	cp ;

	/*--------------------------------------------------------------*/
	/*  Display a configuration definition table results.		*/
	/*								*/
	/*  enter:	fname		char ptr to full file name	*/
	/*		cfgTable	table of entries to process	*/
	/*		logfp		FILE * of printout		*/
	/*								*/
	/*  return:	-1		file/format/def error of some	*/
	/*				type				*/
	/*		 0		processing all okay		*/
	/*--------------------------------------------------------------*/

	if ( (NULL == cfgTable) || (NULL == fname) || (NULL == logfp) )
		{ return ( -1 ) ; }
	for ( cp = cfgTable ; cp->cfgName ; ++cp )
		{
		switch ( cp->cfgType )
			{
		case CFG_T_SECTION:
			fprintf( logfp, "%s\n", cp->cfgName ) ;
			break ;

		case CFG_T_BOOLEAN:
			fprintf( logfp, "    %-15s  %s\n", cp->cfgName, (cp->cfgPtr) ? (* (int *) cp->cfgPtr) ? "TRUE" : "FALSE" : "<undefined>" ) ;
			break ;

		case CFG_T_INT:
			fprintf( logfp, "    %-15s  ", cp->cfgName ) ;
			if ( NULL == cp->cfgPtr )
				{ fprintf( logfp, "<undefined>\n" ) ; }
			else
				{ fprintf( logfp, "%10d    [x%08x]\n", (* (int *) cp->cfgPtr), (* (int *) cp->cfgPtr) ) ; }
			break ;

		case CFG_T_STRING:
			fprintf( logfp, "    %-15s  '%s'\n", cp->cfgName, (cp->cfgPtr) ? (char *) cp->cfgPtr : "<undefined>" ) ;
			break ;

		case CFG_T_STRPTR :
			fprintf( logfp, "    %-15s  '%s'\n", cp->cfgName, (cp->cfgPtr) ? *(char **)(cp->cfgPtr) : "<undefined>" ) ;
			break ;

		default :
			fprintf( logfp, "    %-15s  %s\n", cp->cfgName, "<invalid table entry>" ) ;
			}
		}
	return ( 0 ) ;
	}	/*  end of 'cfg_display'  */


	/*==============================================================*/
	/*			      cfg_logfile			*/
	/*==============================================================*/

char * cfg_logfile( char * logname )
	{
	char *		old_name ;

	/*--------------------------------------------------------------*/
	/*  Control log file functions.					*/
	/*								*/
	/*	logname		NULL	retrieve current log filename;	*/
	/*			""	clear current log filename;	*/
	/*			!= ""	set new log filename		*/
	/*								*/
	/*	return old log filename					*/
	/*								*/
	/*--------------------------------------------------------------*/

	old_name = cfg_logname ;
	if ( logname != NULL )
		{
		if ( old_name != NULL )
			{
			free( cfg_logname ) ;
			cfg_logname = NULL ;
			}
		if ( *logname != '\0' )
			{
			cfg_logname = strdup( logname ) ;
			}
		}
	return ( old_name ) ;
	}	/*  end of 'cfg_logfile'  */


	/*==============================================================*/
	/*			       cfg_term				*/
	/*==============================================================*/

int cfg_term( void )
	{
	/*--------------------------------------------------------------*/
	/*  Terminate the configuration system.				*/
	/*								*/
	/*  Release any last error string, reset error value and	*/
	/*  default radix.						*/
	/*--------------------------------------------------------------*/

	if ( cfg_lastStr )
		{
		free( cfg_lastStr ) ;
		cfg_lastStr = NULL ;
		}
	if ( last_file )	free( last_file ) ;
	if ( last_section )	free( last_section ) ;
	last_file = last_section = NULL ;
	cfg_errno	= -1 ;			/*  'last' error code	*/
	cfg_defRadix	= 10 ;			/*  default radix	*/
	return ( 0 ) ;
	}	/*  end of 'cfg_term'  */


	/*==============================================================*/
	/*			       cfg_init				*/
	/*==============================================================*/

int cfg_init( void )
	{
	/*--------------------------------------------------------------*/
	/*  Initialize the configuration system.			*/
	/*								*/
	/*  reset any previous error value, error string and default	*/
	/*  radix.							*/
	/*--------------------------------------------------------------*/

	return ( cfg_term() ) ;
	}	/*  end of 'cfg_init'  */



/*======================================================================*/
/*				main - cfg_test				*/
/*======================================================================*/

#ifdef	_CFG_TEST_

	/*--------------------------------------------------------------*/
	/*			   global variables			*/
	/*--------------------------------------------------------------*/

int	dio_DCHchk ;
int	dio_debug ;
int	dio_enabled ;
int	dio_fake ;
int	dio_intr_tick ;

char	dio_name[ CFG_STRING_SIZE ] ;
char *	dio_stringPtr		= NULL ;
char *	dio_not_defined		= NULL ;


	/*  sample static configuration table  */

static CfgEntry cfg_table[] =
	CFG_TABLE_BEGIN
	CFG_SECTION( "[DIO]" )
	CFG_BOOLEAN(	"DCHcheck"	, dio_DCHchk		, CFG_O_OPTIONAL	)
	CFG_INTEGER(	"DEBUG"		, dio_debug		, CFG_O_OPTIONAL	)
	CFG_INTEGER(	"ENABLE"	, dio_enabled		, CFG_O_OPTIONAL	)
	CFG_INTEGER(	"FAKE"		, dio_fake		, CFG_O_OPTIONAL	)
	CFG_INTEGER(	"TICK"		, dio_intr_tick		, CFG_O_OPTIONAL	)
	CFG_STRING(	"NAME"		, dio_name		, CFG_O_OPTIONAL	)
	CFG_STRPTR(	"STRINGPTR"	, dio_stringPtr		, CFG_O_OPTIONAL	)
	CFG_STRPTR(	"NOT_DEFINED"	, dio_not_defined	, CFG_O_REQUIRED	)
	CFG_TABLE_END


static char * test_data[] =
	{
	  "; semicolon comment line"
	, "# hash (pound sign) comment line"
	, "/ forward-slash comment line"
	, ""
	, "[DIO]"
	, "	dchcheck	= yes	# sample DCH item with comment"
	} ;


	void write_test_file( void )
		{
		int		a ;

		for ( a = 0 ; (test_data[a]) ; ++a )
			{
			printf( "%s\n", test_data[a] ) ;
			}
		}



static char * help_full =
		"usage: \n"
		" \n"
		"    %s  <function>  [<argument>...] \n"
		" \n"
		"where: \n"
		" \n"
		"    <function> = PCI, SIM, SPI or <filename> \n"
		"    <argument> = auto, interactive, nocheck, random or sequential \n"
		" \n"
		;


	/*==============================================================*/
	/*			   main (for debug)			*/
	/*==============================================================*/

int main( int argc, char * argv[] )
	{
	int		a ;
	char *		filep ;
	int		r ;
	int		model ;

	printf( "CONFIG subsystem [rev " CONFIG_VERSION "] internal test program \n" ) ;

	if ( argc == 1 )
		{
		printf( help_full, argv[0] ) ;
		return ( -1 ) ;
		}

	write_test_file() ;
	for ( a = 1 ; a < argc ; ++a )
		{
		filep = argv[a] ;
		printf( "test file '%s' \n", filep ) ;
		printf( "        static configuration table setup tests... " ) ;
		// test log file
		// test each data type
		// test each data option
		// (overwrite (free,re-strdup?) stringPtr data types without error message?)
		r = cfg_init() ;

		r = cfg_process( filep, cfg_table ) ;
		if ( r < 0 )
			{
			int		e ;

			e = cfg_lastError() ;
			printf( "\nreturn code      = %d \ncfg_lastError()  = %d \ncfg_errorStr(%2d) = '%s' \ncfg_errorStr(-1) = '%s' \n",
				r, e, e, cfg_errorStr(e), cfg_errorStr(-1)
				) ;
			}
		r = cfg_term() ;

		printf( "        dynamic configuration setup tests... " ) ; fflush( stdout ) ;

		CFG_D_BEGIN
		CFG_D_FILENAME( filep ) 
		CFG_D_SECTION( "[DIO]" )
		CFG_D_INTEGER(		"MODEL"	, model		, CFG_O_OPTIONAL )
		if ( CFG_D_GOOD )
			{
			if ( (model == 23) || (model == 17) )
				{
				}
			else
				{
				CFG_D_ERRORTXT( "invalid or unknown model" )
				}
			}
		CFG_D_END
		}
	return ( 0 ) ;
	}	/*  end of 'main'  */

#endif	/*  _CFG_TEST_  */


/************************************************************************/
/*				end of CONFIG.C				*/
/************************************************************************/
