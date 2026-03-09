/************************************************************************/
/*									*/
/*			     W H S T R I N G . C			*/
/*									*/
/************************************************************************/
/*									*/
/*		     Copyright (C) 1985-2013  SimuLogics		*/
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

/*----------------------------------------------------------------------*/
/*  Globally-used string routines have found a nice home in here...	*/
/*  some may be defined by the native operating system, others may	*/
/*  be used here.							*/
/*----------------------------------------------------------------------*/
/*									*/
/*	DO_STRXXXX	determines if conditionally defined routines	*/
/*			are included.					*/
/*									*/
/*	DO_MEMMOVE	if memmove routine is to be included		*/
/*									*/
/*  conditionally defined routines:					*/
/*									*/
/*	strstr								*/
/*	stricmp								*/
/*	strnicmp							*/
/*	strupr								*/
/*	strlwr								*/
/*	strncpy								*/
/*	strdup								*/
/*	strerror							*/
/*	memmove								*/
/*									*/
/*  unconditionally defined routines:					*/
/*									*/
/*	strechr		find first non-escaped character specified	*/
/*	stristr								*/
/*	strindex							*/
/*	strinsrt							*/
/*	strsinsrt							*/
/*	strdel								*/
/*	stredel		delete/compress "escaped" characters in string	*/
/*	strrplc								*/
/*	strexpand							*/
/*	strislwr							*/
/*	strnonempty							*/
/*	strisinteger							*/
/*	strclean							*/
/*	strquote							*/
/*	strparam							*/
/*	strparam							*/
/*	strliteral							*/
/*	strlword							*/
/*	strnumber							*/
/*	strdate								*/
/*	strlookup							*/
/*	strilookup							*/
/*	strdelsuffix							*/
/*	straddsuffix							*/
/*	strrmv								*/
/*	strsrch								*/
/*	strisrch							*/
/*	strprint							*/
/*	strenv								*/
/*	uint64str							*/
/*	uint64strs							*/
/*----------------------------------------------------------------------*/
/*
    controlling or defined 'external' macros

	TEST_WHSTRING		defined to compile test program
					[defaults to undefined]
	CONST			ANSI or pre-ANSI CONST qualifier
					[defaults to 'const']
	FALSE			boolean false
					[defaults to '0']
	TRUE			boolean true
					[defaults to '(! FALSE)']
	STRING_SIZE		max size of string
					[defaults to '2000']

	_WIN32			MS Windows environment,
			else	UNIX/Linux environment assumed

	whsInt64		typedef'ed for internal 64-bit integer use
	whsUint64


release:
	- removed 'register' hints from some routines
	- removed use of 'String' data type, changed to char xxx[STRING_SIZE]
	- removed last '_FL'-using common constructs
	  (compatibility with 1984 C compilers not required now?)
	- added 'whsInt64' type (for sign coersion in some routines)

01.02.02,  2013-05-21
	- atoi64() added and fixed.

01.02.01,  2012-02-19
	- uint64strs existance acknowledged.
	- removed unused static buffer defined in uint64str.
 
01.02.00,  2010-May-05
	- added uint64str().

01.01.00,  2008-Dec-13
	- removed PUBLIC references
	- removed PRIVATE references
	- changed EOS to standard '\0'
	- changed 'strlword(L_word)' to 'strlword(unsigned long)' for compatibility
	- replaced VOID with void
	- replaced Boolean with 'int' (its defined data type anyway)
	- removed duplicate 'stricmp()' definition in .h file
	- replaced Boolean with 'int' (its defined data type anyway)
	- added C_NAME_BEGIN/C_NAME_END to .h file

01.00.01,  2008-Feb-04
	- Added function 'strdate()'

01.00.00, prior rev baseline


to do:
	. "harmonize" with SimH data types and conversions
 */

#define	_WHSTRING_C_


//### #include "whport.h"
//### #include "nova_defs.h"

#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>


#include "whstring.h"


#ifdef	DO_STRSTR
	/*==============================================================*/
	/*			     strstr				*/
	/*==============================================================*/

char * strstr( CONST char * s1, CONST char * s2 )
	{
	register CONST char	* p, * q ;

	/*--------------------------------------------------------------*/
	/*  Find first occurence of 's2' in string 's1', returning	*/
	/*  char pointer to said position, else a NULL pointer.		*/
	/*  This test is case sensitive.				*/
	/*--------------------------------------------------------------*/

	if ( (s1 != NULL) && (s2 != NULL )
	    do	{
		if ((s1=strchr(s1,*s2)) == (char *)NULL)
			{ return ( NULL ) ; }
		for ( p = s1, q = s2 ; *q != '\0' ; p++, q++ )
		    if (((unsigned)*q != (unsigned)*p) || (*p == '\0' )
			{ break ; }
		if (*q == '\0')
			{ return ( (char *) s1 ) ; }
		s1++ ;
		}
	  while ( *s1 != '\0' ) ;
	return ( NULL ) ;		/*  just in case "" s1...	*/
	}	/*  end of 'strstr'  */
#endif	/*  DO_STRSTR  */


	/*==============================================================*/
	/*			     stristr				*/
	/*==============================================================*/

char * stristr( CONST char * s1, CONST char * s2 )
	{
	register CONST char	* p, * q ;

	/*--------------------------------------------------------------*/
	/*  Find first occurance of 's2' in string 's1', returning	*/
	/*  char pointer to said position, else a NULL pointer.		*/
	/*  This test is case INsensitive.				*/
	/*--------------------------------------------------------------*/

	if ( (s1 != NULL) && (s2 != NULL) )
	    do	{
		p = s1 ;
		if ( (s1=strchr(s1,toupper(*s2))) == (char *) NULL )
		    if ( (s1=strchr(p,tolower(*s2))) == (char *) NULL )
			{ return ( NULL ) ; }
		for ( p = s1, q = s2 ; *q != '\0' ; p++, q++ )
		    if ( ((unsigned)toupper(*q) != (unsigned)toupper(*p)) || (*p == '\0') )
			{ break ; }
		if ( *q == '\0' )
			{ return ( (char *) s1 ) ; }
		s1++ ;
		}
	  while ( *s1 != '\0' ) ;
	return ( NULL ) ;		/*  just in case "" s1...	*/
	}	/*  end of 'stristr'  */


#ifdef	DO_STRICMP
	/*==============================================================*/
	/*			      stricmp				*/
	/*==============================================================*/

int stricmp( CONST char * s1, CONST char * s2 )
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
			{ t1 = (unsigned)toupper( (int) t1 ) ; }
		if ( isalpha( (int)t2 ) )
			{ t2 = (unsigned)toupper( (int) t2 ) ; }
		if ( t1 != t2 )
			{ return( (int) (t1 - t2) ) ; }	/*  not equal	*/
		else if ( t1 == (unsigned)('\0') )
			{ return( (int) 0 ) ; }		/*  equal up to end of string	*/
		}
	 while ( 1 ) ;
	}	/*  end of 'stricmp'  */
#endif	/*  DO_STRICMP  */


#ifdef	DO_STRNICMP
	/*==============================================================*/
	/*			     strnicmp				*/
	/*==============================================================*/

int strnicmp( CONST char * s1, CONST char * s2, size_t n )
	{
	register unsigned	t1, t2 ;

	/*--------------------------------------------------------------*/
	/* strnicmp --	compare first n bytes of s1 with s2 without	*/
	/*		regard to case.  Returns:			*/
	/*			-1	s1 < s2				*/
	/*			 0	s1 = s2				*/
	/*			+1	s1 > s2				*/
	/*		Not needed for MS-DOS.				*/
	/*--------------------------------------------------------------*/

	if ( (s1 == NULL) || (s2 == NULL ) )
		{ return ( -1 ) ; }
	while( (int) (n--) > 0 )
		{
		t1 = (unsigned) (*(s1++)) ;
		t2 = (unsigned) (*(s2++)) ;
		if ( isalpha( (int)t1 ) )
			{ t1 = (unsigned) toupper( (int) t1 ) ; }
		if ( isalpha( (int)t2 ) )
			{ t2 = (unsigned) toupper( (int) t2 ) ; }
		if ( t1 != t2 )
			{ return( (int) (t1 - t2) ) ; }	/*  not equal	*/
		else if ( t1 == (unsigned)('\0') )
			{ return( (int) 0 ) ; }		/*  equal up to end of string	*/
		}
	return ( 0 ) ;			/*  equal for all n bytes	*/
	}	/*  end of 'strnicmp'  */
#endif	/*  DO_STRNICMP  */


#ifdef	DO_STRUPR
	/*==============================================================*/
	/*			      strupr				*/
	/*==============================================================*/

char * strupr( char * s )
	{
	register char *		p ;
	register unsigned	t ;

	/*--------------------------------------------------------------*/
	/*  convert string s to upper case  				*/
	/*--------------------------------------------------------------*/

	if ( s )
	    for ( p = s ; (unsigned) (t=(unsigned)*p) != (unsigned) '\0' ; p++ )
		{
		if ( isalpha( (int) t ) )
			{ t = toupper( (int) t ) ; }
		*p = (char) t ;
		}
	return ( s ) ;
	}	/*  end of 'strupr'  */
#endif	/*  DO_STRUPR  */


#ifdef	DO_STRLWR
	/*==============================================================*/
	/*			      strlwr				*/
	/*==============================================================*/

char * strlwr( char * s )
	{
	register char *		p ;
	register unsigned	t ;

	/*--------------------------------------------------------------*/
	/*  convert string s to lower case  				*/
	/*--------------------------------------------------------------*/

	if ( s )
	    for ( p = s ; (unsigned) (t=(unsigned)(*p)) != (unsigned) '\0' ; p++ )
		{
		if ( isalpha( (int) t ) )
			{ t = tolower( (int) t ) ; }
		*p = (char) t ;
		}
	return ( s ) ;
	}	/*  end of 'strlwr'  */
#endif	/*  DO_STRLWR  */


#ifdef	DO_STRNCPY
	/*==============================================================*/
	/*			     strncpy				*/
	/*==============================================================*/

char * strncpy( char * d, CONST char * s, size_t c )
	{
	/*--------------------------------------------------------------*/
	/*  copy up to 'c' bytes in a string (or until '\0').		*/
	/*--------------------------------------------------------------*/

	if ( (d != NULL) && (s != NULL) )
	    if ( c > 0 )
		{
		while ( (*(d++) = *(s++)) && (c--) )
			;
		}
	return ( d ) ;
	}	/*  end of 'strncpy'  */
#endif	/*  DO_STRNCPY  */


#ifdef	DO_STRDUP
	/*==============================================================*/
	/*			      strdup				*/
	/*==============================================================*/

char * strdup( CONST char * str )
	{
	register char *		a ;

	/*--------------------------------------------------------------*/
	/*  Allocate memory for and then duplicate the input string.	*/
	/*  Memory (string) should "free"able.				*/
	/*--------------------------------------------------------------*/

	a = NULL ;
	if ( str )
	    if ( (a=(char *)malloc(strlen(str)+1)) != NULL )
		{ strcpy(a,str) ; }
	return ( a ) ;
	}	/*  end of 'strdup'  */
#endif	/*  DO_STRDUP  */


#ifdef	DO_STRERROR
	/*==============================================================*/
	/*			    strerror				*/
	/*==============================================================*/

char *  strerror( int errnum )
	{
	static char	line [ 46 ] ;

	/*--------------------------------------------------------------*/
	/*  Substitute for the standard system error string handler	*/
	/*  with a generic message.  This is required only by real old	*/
	/*  (or anemic) systems since this routine is now UNIX and ANSI	*/
	/*  standard.							*/
	/*--------------------------------------------------------------*/

	sprintf( line, "operating system error code %d \n", errno ) ;
	return ( (char *) &line[0] ) ;
	}	/*  end of 'strerror'  */
#endif	/*  DO_STRERROR  */


#ifdef	DO_MEMMOVE
	/*==============================================================*/
	/*			    memmove				*/
	/*==============================================================*/

void * memmove( void * dst, CONST void * src, size_t count )
	{
	register CONST char *	s ;
	register char *		d ;

	/*
	 *  move memory bytes from src to dst areas, allowing overlap of
	 *  src and dst areas.
	 */

	d = dst ;
	s = src ;
	if ( (s < d) && (d < (s + count)) )
		{
		for ( d += count, s += count ; (count--) != 0 ; *(--d) = *(--s) )
			;
		}
	else if ( s != d )
		{
		for ( ; (count--) != 0 ; *(d++) = *(s++) )
			;
		}
	return ( dst ) ;
	}	/*  end of 'memmove'  */
#endif	/*  DO_MEMMOVE  */


	/*==============================================================*/
	/*			      strechr				*/
	/*==============================================================*/

char * strechr( CONST char * src, int c )
	{
	register char *		s ;

	/*--------------------------------------------------------------*/
	/*  Find first occurrence of character 'c' in string 'src'.	*/
	/*  This is the same as 'strchr' except that no match is found	*/
	/*  the character found in string 'src' is "escaped", i.e. 	*/
	/*  preceded with a '\' character.				*/
	/*								*/
	/*  enter:	src		string to search		*/
	/*		c		character to search for		*/
	/*								*/
	/*  return:	NULL		src was NULL, character 'c'	*/
	/*				was not found, or was prefixed	*/
	/*				with a '\' (i.e. a \c)		*/
	/*		char *		if found match			*/
	/*--------------------------------------------------------------*/

	if ( src )
	    for ( ; ; )
		{
		s = strchr( src, c ) ;
		if (s == NULL)
			{ return ( NULL ) ; }	/*  none found  */
		if (s == src)
			{ return ( (char*)src ) ; } /*  first character!  */
		if (*(s-1) != '\\')
			{ return ( s ) ; }	/*  found one  */
		src = s + 1 ;			/*  "\c" seen  */
		}
	return ( NULL ) ;
	}	/*  end of 'strechr'  */


	/*==============================================================*/
	/*			      strlchr				*/
	/*==============================================================*/

char * strlchr( CONST char * src, int c, CONST char * base )
	{
	register char *		p ;

	/*--------------------------------------------------------------*/
	/*  Find first occurrence of character 'c' in string 'base'	*/
	/*  searching from the char position 'src' to the "left" to	*/
	/*  address 'base'.						*/
	/*								*/
	/*  This is similar to'strchr' except that the string is 	*/
	/*  searched backwards from 'src' down to 'base'.		*/
	/*								*/
	/*  enter:	src		starting string pos to search	*/
	/*		c		character to search for		*/
	/*		base		base address of string (i.e.	*/
	/*				address of 1st character)	*/
	/*								*/
	/*  return:	NULL		src was NULL, 'base' was	*/
	/*				> src, or character 'c'		*/
	/*				was not found			*/
	/*		char *		if found match			*/
	/*--------------------------------------------------------------*/

	if ( (src != NULL) && (base != NULL) )
	   for ( p = (char *) src ; p >= base ; p-- )
	      if ( *p == (char) c )
		{ return ( p ) ; }	/*  tallyho!	*/
	return ( NULL ) ;		/*  not found!  */
	}	/*  end of 'strlchr'  */


	/*==============================================================*/
	/*			      strachr				*/
	/*==============================================================*/

char * strachr( char * src, char * chrs )
	{
	register char *		p1 ;
	register char *		p2 ;

	/*--------------------------------------------------------------*/
	/*  Find first occurrence of any character in string 'chrs' in	*/
	/*  string 'src'.						*/
	/*								*/
	/*  This is similar to'strchr' except that a group of search	*/
	/*  characters is used rather than just one character.		*/
	/*								*/
	/*  enter:	src		string to search		*/
	/*		chrs		list of matching chars to test	*/
	/*								*/
	/*  return:	NULL		no char in 'chrs' found in	*/
	/*				string 'src'			*/
	/*		char *		if found match			*/
	/*--------------------------------------------------------------*/

	if ( (src != NULL) && (chrs != NULL) )
	  for ( p1 = chrs ; *p1 != '\0' ; p1++ )
	    for ( p2 = src ; *p2 != '\0' ; p2++ )
	      if ( *p1 == *p2 )
		{ return ( p2 ) ; }
	return ( NULL ) ;		/*  no match found!  */
	}	/*  end of 'strachr'  */


	/*==============================================================*/
	/*			      strnachr				*/
	/*==============================================================*/

char * strnachr( char * src, char * chrs )
	{
	register char *		p1 ;
	register char *		p2 ;

	/*--------------------------------------------------------------*/
	/*  Find first occurrence of any character in string 'src' that	*/
	/*  does not occur in string 'chrs'				*/
	/*								*/
	/*  This is similar to'strchr' except that a group of search	*/
	/*  characters is used rather than just one character.		*/
	/*								*/
	/*  enter:	src		string to search		*/
	/*		chrs		list of matching chars to test	*/
	/*								*/
	/*  return:	NULL		no char in 'chrs' found in	*/
	/*				string 'src'			*/
	/*		char *		if found match			*/
	/*--------------------------------------------------------------*/

	p1 = chrs ;
	if ( (src != NULL) && (chrs != NULL) )
	  for (  ; *p1 != '\0' ; p1++ )
	    for ( p2 = src ; *p2 != '\0' ; p2++ )
	      if ( *p1 != *p2 )
		{ return ( p2 ) ; }
	return ( p1 ) ;		/*  no match found!  */
	}	/*  end of 'strnachr'  */


	/*==============================================================*/
	/*			      strindex				*/
	/*==============================================================*/

int strindex( char c, char * s )
	{
	register char *	p ;

	/*--------------------------------------------------------------*/
	/* strindex -- return index of char c in string s, else -1 	*/
	/*--------------------------------------------------------------*/

	if ( (p=strchr(s,c)) == NULL )
		{ return ( -1 ) ; }
	return ( (int) (p - s) ) ;
	}	/*  end of 'strindex'  */


	/*==============================================================*/
	/*			      strinsrt				*/
	/*==============================================================*/

char * strinsrt( char c, char * s, int p )
	{
	register int	ls ;

	/*--------------------------------------------------------------*/
	/*  Insert char c into string s at position p  			*/
	/*								*/
	/*  enter:	c		character to insert		*/
	/*		s		affected string			*/
	/*		p		position to insert		*/
	/*								*/
	/*  return:	NULL		s was NULL, size of final	*/
	/*				string would have been		*/
	/*				>= STRING_SIZE or position to	*/
	/*				start was > size of s.		*/
	/*		ptr		value of s if good operation.	*/
	/*								*/
	/*  notes:	insert position must be within the original	*/
	/*		string's size					*/
	/*								*/
	/*		the inserted character may be appended to the	*/
	/*		original string by specifying the last (NULL)	*/
	/*		byte position as the insert point parameter	*/
	/*								*/
	/*		total resulting string must be smaller than	*/
	/*		STRING_SIZE long				*/
	/*								*/
	/*		no operation is done if not valid; null pointer	*/
	/*		is returned					*/
	/*								*/
	/*		no testing of the insertion character is	*/
	/*		performed, so <null> byte can be stuffed.	*/
	/*--------------------------------------------------------------*/

	if ( s )
	   if ( ((ls=strlen(s)) + 1) < STRING_SIZE )
	      if ( (p >= 0) && (p <= ls) )
		{
		memmove( (char *) &s[p+1], (char *) &s[p], (ls - p + 1) ) ;
		s[p] = c ;
		return ( s ) ;
		}
	return ( NULL ) ;
	}	/*  end of 'strinsrt'  */


	/*==============================================================*/
	/*			     strsinsrt				*/
	/*==============================================================*/

char * strsinsrt( char * s, char * s1, int p  )
	{
	register int	ls ;
	register int	il ;

	/*--------------------------------------------------------------*/
	/*  Insert string s1 into string s at position p  		*/
	/*								*/
	/*  enter:	s		final/destination string	*/
	/*		s1		string to be inserted		*/
	/*		p		position to insert		*/
	/*								*/
	/*  return:	NULL		s or s1 was NULL, size of	*/
	/*				final string would have been	*/
	/*				>= STRING_SIZE or position to	*/
	/*				start was > size of s.		*/
	/*		ptr		value of s if good operation.	*/
	/*								*/
	/*  notes:	insert position must be within the original	*/
	/*		string's size					*/
	/*								*/
	/*		the inserted string may be appended to the	*/
	/*		original string by specifying the last (NULL)	*/
	/*		byte position as the insert point parameter	*/
	/*								*/
	/*		total resulting string must be smaller than	*/
	/*		STRING_SIZE long				*/
	/*								*/
	/*		no operation is done if not valid; null pointer	*/
	/*		is returned					*/
	/*--------------------------------------------------------------*/

	if ( (s != NULL) && (s1 != NULL) )
	   if ((ls=strlen(s)) + (il=strlen(s1)) < STRING_SIZE )
	      if ( (p >= 0) && (p <= ls) )
		{
		if ( ls == 0 )
			{
			strcpy( s, s1 ) ;	/*  take shortcut operation	*/
			}
		else if ( il != 0 )
			{
			memmove( (char *) &s[p+il], (char *) &s[p], (ls - p + 1) ) ;
			memmove( (char *) &s[p]   , (char *) s1,     il    ) ;
			}
		return ( s ) ;
		}
	return ( NULL ) ;
	}	/*  end of 'strsinsrt'  */


	/*==============================================================*/
	/*			       strdel				*/
	/*==============================================================*/

char * strdel( char * s, int p, int n )
	{
	register int	ls ;

	/*--------------------------------------------------------------*/
	/*  remove n chars from string s at position p			*/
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
			{ s[ p ] = '\0' ; }
		else
			{
			/* move tail of string to position including	*/
			/* the '\0' character.				*/

			memmove( (char *) &s[p], (char *) &s[p+n], (ls - (p+n) + 1) ) ;
			}
		return ( s ) ;
		}
	return ( NULL ) ;
	}	/*  end of 'strdel'  */


	/*==============================================================*/
	/*			      stredel				*/
	/*==============================================================*/

char * stredel( char * s, char c )
	{
	register char *		p ;

	/*--------------------------------------------------------------*/
	/*  Process any "escaped" sequences in string 's' of character	*/
	/*  'c'.  Compress sequences of "\c" to "c" in passed string,	*/
	/*  where 'c' is the character passed to us.			*/
	/*								*/
	/*  enter:	s		affected string			*/
	/*		c		escape character to check for	*/
	/*								*/
	/*  return:	char *		pointer to original string	*/
	/*								*/
	/*		no operation is done if not valid; null pointer	*/
	/*		is returned					*/
	/*								*/
	/*		"\\" may be supported by translating each "\\"	*/
	/*		to a single "\".				*/
	/*--------------------------------------------------------------*/

	if ( s )
	    for ( p = strchr(s,'\\') ; p != NULL ; p = strchr(p,'\\') )
		{
		if ( *(p+1) == (char) c )
			{ strdel( p, 0, 1 ) ; }	/*  remove '\' char	*/
		p++ ;				/*  move past '\'	*/
		}
	return ( s ) ;
	}	/*  end of 'stredel'  */


	/*==============================================================*/
	/*			     strexpand				*/
	/*==============================================================*/

char * strexpand( char * str1, char * str2 )
	{
	register char *		p ;
	register int		a ;

	/*--------------------------------------------------------------*/
	/*  Append 'str2' to 'str1', creating new string whose pointer	*/
	/*  is returned to the caller.  If no problems, 'free' 'str1'	*/
	/*  pointer.							*/
	/*								*/
	/*  enter:	str1		initial string - may not be	*/
	/*				altered if 'str2' is null	*/
	/*		str2		string to be appended		*/
	/*								*/
	/*  return:	NULL		str1 or str2 was NULL, size	*/
	/*				final string would have been	*/
	/*				>= STRING_SIZE			*/
	/*		ptr		value of s if good operation,	*/
	/*				initial 'str1' pointer 'free'd	*/
	/*				if 'str2' was null string	*/
	/*								*/
	/*  notes:	total resulting string must be smaller than	*/
	/*		STRING_SIZE long				*/
	/*								*/
	/*		no operation is done if not valid; null pointer	*/
	/*		is returned					*/
	/*--------------------------------------------------------------*/

	p = NULL ;
	if ( (str1 != NULL) && (str2 != NULL) )
		{
		a = 0 ;
		if ( str1 != NULL )
			{ a = strlen( str1 ) ; }
		if ( str2 != NULL )
			{ a = a + strlen( str2 ) ; }
		p = malloc( a + 1 ) ;
		if ( p == NULL )
			{ return ( NULL ) ; }
		*p = '\0' ;
		if ( str1 != NULL )
			{
			strcpy( p, str1 ) ;
			free( str1 ) ;
			}
		if ( str2 != NULL )
			{ strcat( p, str2 ) ; }
		}
	return ( p ) ;
	}	/*  end of 'strexpand'  */


	/*==============================================================*/
	/*			      strrplc				*/
	/*==============================================================*/

char * strrplc( char * str, char fchar, char rchar )
	{
	register char *	wstr ;

	/*--------------------------------------------------------------*/
	/* replace every 'fchar' character in string 'str' with 'rchar'	*/
	/*--------------------------------------------------------------*/

	if ( str )
	   for ( wstr = str ; *wstr != '\0' ; wstr++ )
	      if ( *wstr == fchar )
		{ *wstr = rchar ; }
	return ( str ) ;
	}	/*  end of 'strrplc'  */


	/*==============================================================*/
	/*			     strislwr				*/
	/*==============================================================*/

int strislwr( char * s )
	{
	/*--------------------------------------------------------------*/
	/*  Return FALSE if any character in string 's' happens to be	*/
	/*  an upper case alphabetic character [A-Z].			*/
	/*--------------------------------------------------------------*/

	if ( s == NULL )
		{ return ( FALSE ) ; }
	while ( *s )
		{
		/*  change to use ANSI stuff later on...		*/
		if ( isupper( *s ) )
			{ return ( (int) FALSE ) ; }
		s++ ;
		}
	return ( (int) TRUE ) ;
	}	/*  end of 'strislwr'  */


	/*==============================================================*/
	/*			     strempty				*/
	/*==============================================================*/

int strempty( char * s )
	{
	/*--------------------------------------------------------------*/
	/*  Return TRUE if string 's' is a NULL pointer or contains	*/
	/*  only whitespace.						*/
	/*--------------------------------------------------------------*/

	if ( s )
	   for ( ; *s != '\0' ; s++ )
	      if ( ! isspace(*s) )
		{ return ( FALSE ) ; }
	return ( (int) TRUE ) ;
	}	/*  end of 'strempty'  */


	/*==============================================================*/
	/*			   strisinteger				*/
	/*==============================================================*/

int strisinteger( char * s )
	{
	register char *	p ;

	/*--------------------------------------------------------------*/
	/*  Return TRUE if parameter is all integer digit characters,	*/
	/*  FALSE if a non-digit character is found.			*/
	/*--------------------------------------------------------------*/
	/*  (what about +- characters?  */

	if ( s == NULL )
		{ return ( (int) FALSE ) ; }
	for ( p = s ; *p != '\0' ; p++ )
	    if ( ! isdigit( *p ) )
		{ return ( (int) FALSE ) ; }
	return ( (int) TRUE ) ;
	}	/*  end of 'strisinteger'  */


	/*==============================================================*/
	/*			     strclean				*/
	/*==============================================================*/

char * strclean( char * s )
	{
	register char *	p ;
	register int	a ;

	/*--------------------------------------------------------------*/
	/*  remove leading and trailing whitespace from the string,	*/
	/*  return char pointer to passed string.			*/
	/*  Note we don't completely trust the 'isspace' routine since	*/
	/*  some implementations don't trap out \r and \n characters.	*/
	/*--------------------------------------------------------------*/

	if ( s )
		{
		for ( p = s ; ((isspace(*p)) || (*p == '\r') || (*p == '\n')) ; p++ )
			;
		if ( (a=(int)(p - s)) != 0 )
			{ strdel( s, 0, a ) ; }
		if ( (a = (int)strlen(s)) != 0 )
		    for ( p = &s[ a-1 ] ; p != s ; p-- )
			{
			if ( (isspace(*p)) || (*p == '\r') || (*p == '\n') )
				{ *p = '\0' ; }	/*  remove trailing whitespace	*/
			else
				{ break ; }
			}
		}
	return ( s ) ;
	}	/*  end of 'strclean'  */


	/*==============================================================*/
	/*			       strquote				*/
	/*==============================================================*/

char * strquote( char * s )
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

	if (s)
		{
		t = *s ;
		if ( (t == '"') || (t == '\'') || (t == '`') )
			{
			a = (int) strlen( s ) - 1 ;
			if ( s[a] == t )
				{
				s[a] = '\0' ;
				strdel( s, 0, 1 ) ;
				}
			}
		}
	return ( s ) ;
	}	/*  end of 'strquote'  */


	/*==============================================================*/
	/*			     strparam				*/
	/*==============================================================*/

char * strparam( char * src, char * dst, char delimiter, strptable * table )
	{
	register char		t ;
	register char *		d ;
	register char *		ptr ;
	register strptable *	p ;

	/*--------------------------------------------------------------*/
	/*  Given a source string which may contain imbedded		*/
	/*  "parameter substitution" commands, create a destination	*/
	/*  string with all defined substitutions performed.  The	*/
	/*  parameter delimiter character is 'delimiter', and the	*/
	/*  supported parameters - along with the corresponding text	*/
	/*  for substitution - are defined in 'table'.  Return NULL	*/
	/*  if string length exceeded (and memory probably corrupted)	*/
	/*  or char * to destination string if all OK.			*/
	/*								*/
	/*  'table' is assumed to be type 'strptable' as defined in	*/
	/*  the WHSTRING.H header file.					*/
	/*--------------------------------------------------------------*/

	d = dst ;
	while ( (t = *(src++)) != '\0' )
		{
		if (t != delimiter)
			{
			/*----------------------------------------------*/
			/*  not '\0' or delimiter, so copy char across	*/
			/*----------------------------------------------*/

			*(d++) = t ;
			}
		else
			{
			/*----------------------------------------------*/
			/*  delimiter character found, see if a real	*/
			/*  parameter match exists, though.		*/
			/*----------------------------------------------*/

			if ((t = *(src++)) == '\0')
				{
				}
			for ( p = table ; (p->match != '\0') && (p->match != t) ; p++ )
				;
			if (p->match == '\0')
				{
				/*--------------------------------------*/
				/*  delimiter found, but no valid	*/
				/*  parameter specifier...simply copy	*/
				/*  delimiter across and continue	*/
				/*--------------------------------------*/

				*(d++) = delimiter ;
				*(d++) = t ;
				}
			else
				{
				/*--------------------------------------*/
				/*  delimiter PLUS parameter specifier	*/
				/*  found, so substitute our text for	*/
				/*  the parameter itself, OK?		*/
				/*--------------------------------------*/

				if ((ptr=p->substitute) != NULL)
				    for ( ; *ptr != '\0' ; *(d++) = *(ptr++) )
					;
				}
			}
		}
	*d = '\0' ;
	if (strlen(dst) > STRING_SIZE)
		{ return ( NULL ) ; }
	return ( dst ) ;
	}	/*  end of 'strparam'  */


	/*==============================================================*/
	/*			     strliteral				*/
	/*==============================================================*/

char * strliteral( char * src, char * dst )
	{
	register char *	sp ;
	register char *	dp ;

	/*--------------------------------------------------------------*/
	/*  Copy the 'src' string to the 'dst' string, converting any	*/
	/*  possible "escape" or "control" sequences (no more trigraphs)*/
	/*  according to the standard UNIX-type/ANSI-type rules.	*/
	/*								*/
	/*  Note:	src and dst strings may be the same		*/
	/*--------------------------------------------------------------*/

	if ((src != NULL) && (dst != NULL))
	  for ( sp = src, dp = dst ; (*dp = *sp) != '\0' ; sp++, dp++ )
	    if ((*sp == '\\') || (*sp == '^') /* maybe not want ^ handling? */)
		{
		int	a ;			/*  returned value	*/

		sp = strnumber( sp, &a ) ;
		sp-- ;				/*  backup to last char  */
		if (a < 0)
			{
			/*  ignore errors in this version since	*/
			/*  we have no way of returning status	*/

			/*
			 * if ( a == -1 )
			 *	bad format or number
			 * else
			 *	number conversion overflow
			 */
			}
		*dp = (char) a ;
		}
	return ( dst ) ;
	}	/*  end of 'strliteral'  */


	/*==============================================================*/
	/*			      strlword				*/
	/*==============================================================*/

char * strlword( unsigned long num )
	{
	static char		result [ 20 ] ;
	register char *		p ;
	register int		a ;

	/*--------------------------------------------------------------*/
	/*  Create a comma-delimited ASCII string of the L_word passed	*/
	/*  to us.							*/
	/*								*/
	/*  enter:	num		unsigned long number to convert	*/
	/*								*/
	/*  return:	char *		ptr to static area with our	*/
	/*				converted ASCII string.		*/
	/*								*/
	/*  Notes:	returned string is variable length ASCII text	*/
	/*		string that has embedded commas as needed.	*/
	/*								*/
	/*		Internal static area is used for string storage	*/
	/*		so return data should be copied if this code	*/
	/*		is called multiple times.  String is up to	*/
	/*		14 characters long.				*/
	/*--------------------------------------------------------------*/

	sprintf( result, "%10lu", (unsigned long) num ) ;

	/*
	 *  example:
	 *
	 *	input:  1000000000
	 *	output: 1,000,000,000
	 */

	strinsrt( (char) (isdigit(result[6]) ? ',' : ' '), result,  7 ) ;
	strinsrt( (char) (isdigit(result[3]) ? ',' : ' '), result,  4 ) ;
	strinsrt( (char) (isdigit(result[0]) ? ',' : ' '), result,  1 ) ;
	for ( p = &result[0] ; *p == ' ' ; p++ )
		;
	if ( (a= (int) (p - &result[0])) > 0 )
		{ strdel( result, 0, a ) ; }	/*  remove leading spaces  */
	return ( result ) ;
	}	/*  end of 'strlword'  */


	/*==============================================================*/
	/*			    uint64str				*/
	/*==============================================================*/

char * uint64str( whsUint64 arg, int comma_kar )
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
		if (comma_kar > 0)
		    if (! (comma_count--))
			{
			*(--p) = (char) comma_kar ;
			comma_count = 2 ;
			}
		*(--p)  = (char) ((arg % 10) + '0') ;
		arg /= 10 ;
		}
	    while ( (whsUint64) arg ) ;
	return ( (char *) p ) ;
	}	/*  end of 'uint64str'  */


	/*==============================================================*/
	/*			    uint64strs				*/
	/*==============================================================*/

char * uint64strs( whsUint64 arg, int comma_kar, char * buffptr, int size )
	{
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
	/*		size		actual size of buffer (we	*/
	/*				subtract one from size!		*/
	/*								*/
	/*  return:	char *		char * to ASCII string in	*/
	/*				passed buffer buffer.		*/
	/*								*/
	/*--------------------------------------------------------------*/

	comma_count = 3 ;
	if ( (! buffptr) || (size < 2) )
		{ return ( NULL ) ; }
	p = buffptr + size - 1 ;
	*p = '\0' ;
	do	{
		if (comma_kar > 0)
		    if (! (comma_count--))
			{
			*(--p) = (char) comma_kar ;
			if ((--size) <= 0)
				{ break ; }
			comma_count = 2 ;
			}
		*(--p)  = (char) ((arg % 10) + '0') ;
		arg /= 10 ;
		}
	    while ( ((whsUint64) arg) && ((--size) > 0) ) ;
	return ( p ) ;
	}	/*  end of 'uint64strs'  */


	/*==============================================================*/
	/*			       atoi64				*/
	/*==============================================================*/

int atoi64( char * str, whsUint64 * value )
	{
	whsUint64		t ;
	char		c ;
	int		digCnt ;
	int		minus ;
	int		comp ;
	int		radix ;
	char *		goodDigits ;
	int		pos ;

	/*--------------------------------------------------------------*/
	/*  Convert ASCII string to 64-bit integer.			*/
	/*								*/
	/*  enter:	str		char * to ASCII string,		*/
	/*		value		* to 64-bit integer or		*/
	/*				NULL				*/
	/*								*/
	/*  return:	-1		str is NULL,			*/
	/*				bad digit for radix,		*/
	/*				no digits seen,			*/
	/*		 0		good conversion,		*/
	/*				* value has number if		*/
	/*				specified.			*/
	/*								*/
	/*	handle '+', '-', '~' prefixes				*/
	/*	ignore embedded '_', ',' and '.' characters		*/
	/*	handle "0x" hex numbers					*/
	/*	handle "0b" binary numbers				*/
	/*	handle "0." octal numbers				*/
	/*	handle "[1-9]". decimal numbers				*/
	/*--------------------------------------------------------------*/

	comp	= minus = digCnt = 0 ;
	t	= (whsUint64) 0 ;
	radix	= 10 ;		/*  assume decimal number  */
	goodDigits = "0123456789" ;

	if ( ! (str) )
		{ return ( -1 ) ; }
	c = *str ;
	if (c == '+')
		{
		minus = 0 ;
		++str ;
		}
	else if (c == '-')
		{
		minus = 1 ;
		++str ;
		}
	else if (c == '~')
		{
		comp = 1 ;
		++str ;
		}
	else if ((c == '0') && ((*(str+1) == 'X') || (*(str+1) == 'x')))
		{
		/*  hex number  */
		radix = 16 ;
		goodDigits = "0123456789ABCDEF" ;
		str += 2 ;
		/*  (no digits seen yet though)  */
		}
	else if ((c == '0') && ((*(str+1) == 'B') || (*(str+1) == 'b')))
		{
		/*  binary number  */
		radix = 2 ;
		goodDigits = "01" ;
		str += 2 ;
		/*  (no digits seen yet though)  */
		}
	else if (c == '0')
		{
		/*  octal number  */
		radix = 8 ;
		goodDigits = "01234567" ;
		++digCnt ;				/* digit seen */
		++str ;
		}
	for ( ; (c=*str) ; ++str )
	    if ((c != ',') && (c != '.') && (c != '_'))
		{
		if (isalpha(c))
			{ c = (char) toupper( c ) ; }	/*  convert to upper case  */
		if (strchr(goodDigits,c) == NULL)
			{ return ( -1 ) ; }		/*  illegal number character  */
		/* the following works with dynamic string vars but not
		 * guaranteed if string constants are used:
		 * ('goodDigits' is a var)
		 */ 
		pos = (int) (strchr(goodDigits,c) - goodDigits) ;
		t = (whsUint64) ((whsUint64)(t * radix) + (whsUint64)(pos)) ;
		++digCnt ;
		}

	if (! (digCnt))
		{ return ( -1 ) ; }		/*  no digits seen */
	if (minus)
		{
//###		t = (whsUint64) (- (tInt64)    t) ;
                t = (whsUint64) (- (whsInt64)  t) ;
		}
	if (comp)
		{ t = ~ t ; }
	if (value)
		{ *value = t ; }
	return ( 0 ) ;
	}	/*  end of 'atoi64'  */


	/*==============================================================*/
	/*			     strnumber				*/
	/*==============================================================*/

char * strnumber( char * p, int * num )
	{
	register char	t ;		/*  temp character(!)		*/
	register int	a ;		/*  temp accumulator		*/
	register int	digs ;		/*  max # digits in number	*/
	register int	base ;		/*  input number's radix	*/
	register int	digs_seen ;	/*  # digits in number		*/

	/*--------------------------------------------------------------*/
	/*  Convert text string to integer, using supposed ANSI and	*/
	/*  UNIX constant conversion standards.				*/
	/*								*/
	/*  Handle regular digit sequences, "escape" sequences and	*/
	/*  "control" sequences.					*/
	/*  								*/
	/*  escape sequences:						*/
	/*	numeric sequences					*/
	/*		octal		\{0-7}[0-7]...	octal (3 digs)	*/
	/*		hex		\x{0-9,A-F}...	hex (2 digs)	*/
	/*	special character	\{a,b,f,n,r,t,v,\,',",?}	*/
	/*				a	0x07	audible bell	*/
	/*				b	0x08	backspace	*/
	/*				f	0x0C	form feed	*/
	/*				l	0x0A	newline		*/
	/*				n	0x0A	line feed	*/
	/*				r	0x0D	carriage return	*/
	/*				s	0x20	space		*/
	/*				t	0x09	tab (horizontal)*/
	/*				v	0x0B	tab (vertical)	*/
	/*				\	0x5C	backslash	*/
	/*				'	0x27	single quote	*/
	/*				"	0x22	double quote	*/
	/*				?	0x3F	question mark	*/
	/*		WH extension	E, e	0x1B	escape code	*/
	/*		WH extension	^	'^'	up arrow (caret)*/
	/*		WH extension	%	'%'	percent		*/
	/*								*/
	/*  control sequences:						*/
	/*	character control	^{<character>}			*/
	/*								*/
	/*								*/
	/*  Source string assumed to point to an ASCII text string that	*/
	/*  will be converted to an unsigned integer based on the 	*/
	/*  almost-standard "U*IX-style" literal/constant conversions.	*/
	/*								*/
	/*  We also only allow a certain number of characters per	*/
	/*  number to be processed before we assume no more number.	*/
	/*  Octal numbers can have up to 3 digits and hex numbers have	*/
	/*  only 2 digits.						*/
	/*								*/
	/*  WARNING:	SunOS / Solaris compiler does not handle hex	*/
	/*		escape sequences properly, so DON'T even think	*/
	/*		about using 'em - use octal escape sequences	*/
	/*		only.						*/
	/*--------------------------------------------------------------*/

	base =  -1 ;			/*  no radix set yet		*/
	*num =  -1 ;			/*  default result to -1 (assume*/
					/*  no conversion (error!)	*/
	digs = 1000 ;			/*  assume large(!) decimal #	*/
	t = *p ;			/*  get first char in string	*/
	if (t == '^')
		{
		/*------------------------------------------------------*/
		/*		       control character		*/
		/*------------------------------------------------------*/

		if ((t = *(++p)) != '\0')
			{
			*num = (int)(unsigned) (((unsigned)toupper(t) & (unsigned)0x03F) & 0x00FF) ;
			p++ ;	/*  point to next char  */
			}
		else
			{
			p-- ;	/*  '\0'! - don't convert anything, pt to '\0'  */
			}
		return ( p ) ;	/*  return to caller  */
		}
	if (t == '\\')
		{
		/*------------------------------------------------------*/
		/*		 escaped character or number		*/
		/*------------------------------------------------------*/

		t = *(++p) ;		/*  char after '\'	*/
		if (toupper(t) == 'X')
			{
			/*--------------------------------------*/
			/*		   hex			*/
			/*--------------------------------------*/

			base = 16 ;		/*  base!	*/
			digs =  2 ;		/*  max digits	*/
			p++ ;			/*  move past X	*/
			/*  continue on with digit conversion below	*/
			}
		else if (isdigit(t))
			{
			/*--------------------------------------*/
			/*	    should/may be octal		*/
			/*--------------------------------------*/

			base = 8 ;		/*  base	*/
			digs = 3 ;		/*  max digits	*/

			if ( (t == '8') || (t == '9') )
				{
				/*  return -1 value and back up over	*/
				/*  the '8'/'9'				*/

				return ( (--p) ) ;  /*  return!  */
				}
			/*  continue on with digit conversion below	*/
			}
		else
			{
			/*--------------------------------------*/
			/*	     character literal		*/
			/*--------------------------------------*/

			switch ( t )
				{
		case '^' :	t = '^' ;		break ;
		case '\\' :	t = '\\' ;		break ;
		case '\'' :	t = '\'' ;		break ;
		case '"' :	t = '"' ;		break ;
		case '?' :	t = '?' ;		break ;
		case 'a' :	t = '\007' ;		break ;
		case 'b' :	t = '\010' ;		break ;
		case 'E' :
		case 'e' :	t = '\033' ;		break ;
		case 'f' :	t = '\014' ;		break ;
		case 'l' :
		case 'n' :	t = '\012' ;		break ;
		case 'r' :	t = '\015' ;		break ;
		case 's' :	t = '\040' ;		break ;
		case 't' :	t = '\011' ;		break ;
		case 'v' :	t = '\013' ;		break ;

		 default :	/*  return current byte unmodified  */
				break ;
				}

			*num = (int) ( (int) t & (int) 0x0FF ) ;
			return ( (++p) ) ;	/*  return to caller  */
			}
		}

	/*--------------------------------------------------------------*/
	/*  a number of some type should be converted, and the base (or	*/
	/*  radix) is contained in 'base'.  Non-numeric literals should	*/
	/*  not make it this far!					*/
	/*			     --------				*/
	/*  Octal, decimal and hexadecimal numbers are all supported	*/
	/*  in here without character count limits.			*/
	/*--------------------------------------------------------------*/

	/*  'base' (or radix) may already be set by the time we get	*/
	/*  here, so test only if we have previously determined our base*/

	if (base == -1)
		{
		/*  not an escape sequence already pre-set...find out	*/
		/*  what type of number the guys is trying to give us.	*/

		base =   10 ;
		if (*p == '0')
			{
			base= 8 ;		/*  now assume octal...	*/
			if (toupper( *(p+1) ) == 'X')
				{
				base = 16 ;	/*  make us base 16!	*/
				p++ ;		/*  move past the 'x'	*/
				}
			}
		}

	for ( a = digs_seen = 0 ; (*p != '\0') && ((digs--) > 0) ; p++, digs_seen++ )
	    switch ( toupper( *p ) )
		{
		case '8' :  case '9' :
			if (base == 8)
				{
				if (digs_seen != 0)
					{ *num = a ; }
				return ( p ) ;
				}
			/*  fall through to the 0-7 digit translation	*/
			/*  code below...				*/

		case '0' :  case '1' :  case '2' :  case '3' :
		case '4' :  case '5' :  case '6' :  case '7' :
			a = (int)(unsigned) ((a * base) + (*p - '0')) ;
			break ;

		case 'A': case 'B': case 'C': case 'D': case 'E': case 'F':
			if (base != 16)
				{
				if (digs_seen != 0)
					{ *num = a ; }
				return ( p ) ;
				}
			a = (int)(unsigned) ((a * base) + ( (toupper(*p) - 'A') + 10 )) ;
			break ;

		default :
			if (digs_seen != 0)
				{ *num = a ; }
			return ( p ) ;
		}
	if (digs_seen != 0)
		{
		*num = a ;
		}
	return ( p ) ;
	}	/*  end of 'strnumber'  */


#define	DATE_DELIMITER_STR	"-/ \t"

	/*==============================================================*/
	/*			      strdate				*/
	/*==============================================================*/

int strdate( char * str, int * monthp, int * dayp, int * yearp )
	{
	char		tmp[ STRING_SIZE ] ;
	static char *	monthName [ 12 ] =
			{
			"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
			"JUL", "AUG", "SEP", "OCT", "NOV", "DEC"
			} ;
	static int	monthDays [12] =  { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 } ;

	int		month, day, year ;

	/*--------------------------------------------------------------*/
	/*  Convert string to date integers.				*/
	/*  Perform crude error checking on input string.		*/
	/*								*/
	/*  return:	 0		converted okay			*/
	/*		-1		error in format, or		*/
	/*				value range error		*/
	/*								*/
	/*  format:							*/
	/*								*/
	/*	MM<sep>DD<sep>YYYY					*/
	/*		or						*/
	/*	<MonthName><sep>DD<sep>YYYY				*/
	/*								*/
	/*  where:							*/
	/*	<sep>      := { '-' | '/' | ' ' | 't' }			*/
	/*	<MonthName>:= { JAN | FEB | MAR | APR | MAY | JUN	*/
	/*		      | JUL | AUG | SEP | OCT | NOV | DEC }	*/
	/*								*/
	/*  Notes:							*/
	/*	- No leap year adjustments done in here.		*/
	/*	- Days per month checked.				*/
	/*	- Year must be between 1968 and 3000, inclusive		*/
	/*--------------------------------------------------------------*/

	strncpy( tmp, str, (STRING_SIZE-1) ) ;
	strclean( tmp ) ;
	strquote( tmp ) ;
	strclean( tmp ) ;
	month = day = year = -1 ;
	if ( ! (str) )
		{
		return ( -1 ) ;
		}
	if ( isalpha(*str) )
		{
		for ( month = 0 ; month < 12 ; ++month )
		    if ( strnicmp(str,monthName[month],3) == 0 )
			{
			++month ;
			str += 3 ;
			break ;
			}
		}
	else if ( isdigit(*str) )
		{
		/*  numeric month  */
		for ( month = 0 ; isdigit(*str) ; ++str )
			{
			month = (month * 10) + (*str - '0') ;
			}
		}
	if ( (month < 1) || (month > 12) )
		{ return ( -1 ) ; }
	if ( ! (strchr(DATE_DELIMITER_STR,*str)) )
		{ return ( -1 ) ; }
	for ( ; (strchr(DATE_DELIMITER_STR,*str)) ; ++str )
		{}
	if ( ! (isdigit(*str)) )
		{ return ( -1 ) ; }

	/*  numeric month  */

	for ( day = 0 ; (isdigit(*str)) ; ++str )
		{ day = (day * 10) + (*str - '0') ; }
	if ( ! (strchr(DATE_DELIMITER_STR,*str)) )
		{ return ( -1 ) ; }
	for ( ; (strchr(DATE_DELIMITER_STR,*str)) ; ++str )
		{}
	if ( (day < 1) || (day > monthDays[(month-1)]) )
		{ return ( -1 ) ; }

	if ( ! (isdigit(*str)) )
		{ return ( -1 ) ; }

	/*  numeric year  */

	for ( year = 0 ; (isdigit(*str)) ; ++str )
		{ year = (year * 10) + (*str - '0') ; }
	if ( *str != '\0' )
		{ return ( -1 ) ; }
	if ( (year < 1968) || (year > 3000) )
		{ return ( -1 ) ; }
	if ( monthp )	*monthp = month ;
	if ( dayp   )   *dayp   = day ;
	if ( yearp  )   *yearp  = year ;
	return ( 0 ) ;
	}	/*  end of 'strdate'  */


	/*==============================================================*/
	/*			    strlookup				*/
	/*==============================================================*/

int strlookup( char * p, char * tp[] )
	{
	register int	a ;

	/*--------------------------------------------------------------*/
	/*  Compare string against strings in a table, returning table	*/
	/*  index of match, or a -1.  Test case is SENSITIVE.		*/
	/*								*/
	/*  String comparison array is simple array of char *'s to make	*/
	/*  things easy.						*/
	/*								*/
	/*  enter:	p		ptr to comparison string	*/
	/*		tp		ptr to table of strings,	*/
	/*				NULL terminated.		*/
	/*								*/
	/*  return:	 -1		entry not found			*/
	/*		>=0		entry number of match,		*/
	/*				positionally valued.		*/
	/*--------------------------------------------------------------*/

	for ( a = 0 ; tp[a] != NULL ; a++ )
	    if (strcmp( tp[a], p) == 0)
		{ return ( a ) ; }
	return ( -1 ) ;
	}	/*  end of 'strlookup'  */


	/*==============================================================*/
	/*			   strilookup				*/
	/*==============================================================*/

int strilookup( char * p, char * tp[] )
	{
	register int	a ;

	/*--------------------------------------------------------------*/
	/*  Compare string against strings in a table, returning table	*/
	/*  index of match, or a -1.  Test case is INsensitive.		*/
	/*								*/
	/*  String comparison array is simple array of char *'s to make	*/
	/*  things easy.						*/
	/*								*/
	/*  enter:	p		ptr to comparison string	*/
	/*		tp		ptr to table of strings,	*/
	/*				NULL terminated.		*/
	/*								*/
	/*  return:	 -1		entry not found			*/
	/*		>=0		entry number of match,		*/
	/*				positionally valued.		*/
	/*--------------------------------------------------------------*/

	for ( a = 0 ; tp[a] != NULL ; a++ )
	    if (stricmp( tp[a], p ) == 0)
		{ return ( a ) ; }
	return ( -1 ) ;
	}	/*  end of 'strilookup'  */


	/*==============================================================*/
	/*			    strdelsuffix			*/
	/*==============================================================*/

char * strdelsuffix( char * p, char * sp )
	{
	char *		p2 ;
	char *		p1 ;
	size_t		sz ;
	int		a ;
	char		t ;
	char		sufftmp[STRING_SIZE] ;
	
	/*--------------------------------------------------------------*/
	/*  Delete possible suffix from a string.			*/
	/*								*/
	/*  Original name is modified by the deletion of specified	*/
	/*  suffix.  Suffix specifier may be a list of suffixes 	*/
	/*  separated by ' ', ',' or ';' characters.			*/
	/*  (Useful for filename processing.)				*/
	/*								*/
	/*  enter:	p		delete suffix from this string	*/
	/*		sp		suffix list			*/
	/*								*/
	/*  return:	NULL		if name or suffix a NULL ptr,	*/
	/*				or no suffix deletion performed	*/
	/*		char *		to start of string if suffix	*/
	/*				found and deleted properly	*/
	/*--------------------------------------------------------------*/

	if ((p == NULL) || (sp == NULL))
		{ return ( NULL ) ; }
	if (strlen(sp) >= STRING_SIZE)
		{ return ( NULL ) ; }
	strcpy( sufftmp, sp ) ;
	sp = &sufftmp[0] ;
	sz = strlen( p ) ;
	for ( p1 = sp ; *p1 != '\0' ; p1++ )
	    if ((*p1 != ',') && (*p1 != ' ') && (*p1 != ';'))
		{
		for ( p2 = p1 + 1 ; (*p2 != ',') && (*p2 != ' ') && (*p2 != ';') && (*p2 != '\0') ; p2++ )
			;
		t = *p2 ;
		a = (int) (p2 - p1) ;
		if ((unsigned) sz > (unsigned) a)
		    if (strcmp(p1,&p[sz-a]) == 0)
			{
			*p2 = t ;
			p[sz-a] = '\0' ;
			return ( p ) ;
			}
		p1 = p2 ;
		if ((*p2 = t) == '\0')
			p1-- ;
		}
	return ( NULL ) ;
	}	/*  end of 'strdelsuffix'  */


	/*==============================================================*/
	/*			    strdelsuffix			*/
	/*==============================================================*/

char * strdelisuffix( char * p, char * sp )
	{
	char *		p2 ;
	char *		p1 ;
	size_t		sz ;
	int		a ;
	char		t ;
	char		sufftmp[STRING_SIZE] ;
	
	/*--------------------------------------------------------------*/
	/*  Delete possible suffix from a string.			*/
	/*								*/
	/*  Original name is modified by the deletion of specified	*/
	/*  suffix.  Suffix specifier may be a list of suffixes 	*/
	/*  separated by ' ', ',' or ';' characters.			*/
	/*  This version is case in-sensitive.				*/
	/*  (Useful for filename processing.)				*/
	/*								*/
	/*  enter:	p		delete suffix from this string	*/
	/*		sp		suffix list			*/
	/*								*/
	/*  return:	NULL		if name or suffix a NULL ptr,	*/
	/*				or no suffix deletion performed	*/
	/*		char *		to start of string if suffix	*/
	/*				found and deleted properly	*/
	/*--------------------------------------------------------------*/

	if ((p == NULL) || (sp == NULL))
		{ return ( NULL ) ; }
	if (strlen(sp) >= STRING_SIZE)
		{ return ( NULL ) ; }
	strcpy( sufftmp, sp ) ;
	sp = &sufftmp[0] ;
	sz = strlen( p ) ;
	for ( p1 = sp ; *p1 != '\0' ; p1++ )
	    if ((*p1 != ',') && (*p1 != ' ') && (*p1 != ';'))
		{
		for ( p2 = p1 + 1 ; (*p2 != ',') && (*p2 != ' ') && (*p2 != ';') && (*p2 != '\0') ; p2++ )
			;
		t = *p2 ;
		a = (int) (p2 - p1) ;
		if ((unsigned) sz > (unsigned) a)
		    if (stricmp(p1,&p[sz-a]) == 0)
			{
			*p2 = t ;
			p[sz-a] = '\0' ;
			return ( p ) ;
			}
		p1 = p2 ;
		if ((*p2 = t) == '\0')
			p1-- ;
		}
	return ( NULL ) ;
	}	/*  end of 'strdelisuffix'  */


	/*==============================================================*/
	/*			    straddsuffix			*/
	/*==============================================================*/

char * straddsuffix( char * p, char * sp )
	{
	register int	a ;
	register char *	d ;

	/*--------------------------------------------------------------*/
	/*  Add a suffix to a string, match suffix case to original	*/
	/*  string (useful for filename processing).			*/
	/*								*/
	/*  enter:	p		ptr to original string		*/
	/*		sp		ptr to suffix string		*/
	/*								*/
	/*  return:	NULL		if string or suffix a NULL ptr,	*/
	/*				or if STRING_SIZE exceeded	*/
	/*		char *		to start of string upon success	*/
	/*--------------------------------------------------------------*/

	if ((p == NULL) || (sp == NULL))
		{ return ( NULL ) ; }
	a = strlen( p ) ;
	if ((a + strlen(sp)) >= STRING_SIZE)
		{ return ( NULL ) ; }
	strcat( p, sp ) ;
	d = p + a ;
	while ( d != p )
		{
		d-- ;
		if (isalpha( *d ))
			{
			if (isupper( *d ))
				{ strupr( d+1 ) ; }
			else
				{ strlwr( d+1 ) ; }
			break ;
			}
		}
	return ( p ) ;
	}	/*  end of 'straddsuffix'  */


	/*==============================================================*/
	/*			      strrmv				*/
	/*==============================================================*/

char * strrmv( char * s, char c )
	{
	register char *		p ;

	/*--------------------------------------------------------------*/
	/*  Remove all occurrances of character 'c' from string 's'.	*/
	/*								*/
	/*  enter:	s		affected string			*/
	/*		c		character to remove		*/
	/*								*/
	/*  return:	char *		pointer to original string,	*/
	/*		NULL	if original string is NULL	*/
	/*								*/
	/*		no operation is done if not valid; null pointer	*/
	/*		is returned					*/
	/*--------------------------------------------------------------*/

	if (s != NULL)
	    while ( (p=strchr(s,c)) != NULL )
		{ strdel( p, 0, 1 ) ; }
	return ( s ) ;
	}	/*  end of 'strrmv'  */

		/*----------------------------------------------*/
		/*		   strsrch_common		*/
		/*----------------------------------------------*/

	char * strsrch_common ( char * word_list, char * word, int case_sensitive )
		{
		register char *		p ;
		register int		a ;

		/*------------------------------------------------------*/
		/*  Is 'word' contained in the string of words		*/
		/*  'word_list'?  Search is case sensitive.		*/
		/*							*/
		/*  enter:	word_list	string of ',' or ';'-	*/
		/*				separated		*/
		/*				words to search		*/
		/*		word		word to search for	*/
		/*							*/
		/*  return:	NULL		word not found in string*/
		/*				or one of the input	*/
		/*				parameters is NULL	*/
		/*		char *		position of 'word' in	*/
		/*				list if found in list	*/
		/*------------------------------------------------------*/

		if ((word_list == NULL) || (word == NULL))
			{ return ( NULL ) ; }	/*  guard the gates (hello, Bill?)  */
		if (case_sensitive != 0)
			{ p = strstr(  word_list, word ) ; }
		else
			{ p = stristr( word_list, word ) ; }
		if (p != NULL)
			{
			if (p != word_list)
			    if ((*(p-1) != ',') && (*(p-1) != ';'))
				{ return ( NULL ) ; }	/*  no match - header not right  */
			a = strlen( word ) ;
			if ((p[a] == ',') || (p[a] == ';') || (p[a] == '\0'))
				{ return ( p ) ; }	/*  MATCH!  return ptr  */
			}
		return ( NULL ) ;		/*  no match - tail not right  */
		}	/*  end of 'strsrch_common'  */


	/*==============================================================*/
	/*			     strsrch				*/
	/*==============================================================*/

char * strsrch( char * word_list, char * word )
	{
	/*--------------------------------------------------------------*/
	/*  Is 'word' contained in the string of words 'word_list'?	*/
	/*  Search is case sensitive.					*/
	/*								*/
	/*  enter:	word_list	string of ',' or ';'-separated	*/
	/*				words to search			*/
	/*		word		word to search for		*/
	/*								*/
	/*  return:	NULL		word not found in string or one	*/
	/*				of the input parameters is NULL	*/
	/*		char *		position of 'word' in list	*/
	/*				if found in list		*/
	/*--------------------------------------------------------------*/

	return ( strsrch_common(word_list,word,1) ) ;
	}	/*  end of 'strsrch'  */


	/*==============================================================*/
	/*			     strisrch				*/
	/*==============================================================*/

char * strisrch( char * word_list, char * word )
	{
	/*--------------------------------------------------------------*/
	/*  Is 'word' contained in the string of words 'word_list'?	*/
	/*  Search is case INsensitive.					*/
	/*								*/
	/*  enter:	word_list	string of ',' or ';'-separated	*/
	/*				words to search			*/
	/*		word		word to search for		*/
	/*								*/
	/*  return:	NULL		word not found in string or one	*/
	/*				of the input parameters is NULL	*/
	/*		char *		position of 'word' in list	*/
	/*				if found in list		*/
	/*--------------------------------------------------------------*/

	return ( strsrch_common(word_list,word,0) ) ;
	}	/*  end of 'strisrch'  */


	/*==============================================================*/
	/*			     strtmatch				*/
	/*==============================================================*/

int strtmatch( char * template, char * name, int sensitive )
	{
	char		t ;		/*  current template character	*/
	char		c ;		/*  current name character	*/
	int		neg ;		/*  negative comparisons?	*/
	int		mtch ;		/*  "[...]" content match?	*/

	/*--------------------------------------------------------------*/
	/*  Determine if a "string" matches a "template".  Currently	*/
	/*  a 'DOS-like' approach to the universe is taken with '.'	*/
	/*  characters having special meaning.  Special template	*/
	/*  characters currently honored are:				*/
	/*								*/
	/*	'*'		matches none or more characters	unless	*/
	/*			unless corresponding '.' seen.		*/
	/*	'?'		matches single character		*/
	/*	'['		start of sequence			*/
	/*	'[!'		start of negative seqence		*/
	/*								*/
	/*  enter:	template	template to match		*/
	/*		name		string or name to match		*/
	/*		sensitive	alpha char test case sensitive?	*/
        /*				TRUE  if case sensitive,	*/
	/*				FALSE if case insensitive	*/
	/*								*/
	/*  exit:	TRUE		match (!)			*/
	/*		FALSE		no match			*/
	/*								*/
	/*  Notes:	'?' template char matches single filename	*/
	/*		char unless name char is a '.'.			*/
	/*								*/
	/*		'*' template char matches multiple filename	*/
	/*		chars up to a '.' filename char; then next	*/
	/*		template char takes over			*/
	/*								*/
	/*		'[...]' match specification supported, where	*/
	/*		individual characters plus range formats 	*/
	/*		(i.e. a-zA-Z) can be specified.			*/
	/*								*/
	/*		'[!...]' indicates negative matching.		*/
	/*								*/
	/*		'[]' gives FALSE return status.			*/
	/*								*/
	/*		Errors in template specification will force	*/
	/*		a FALSE return value.				*/
	/*--------------------------------------------------------------*/

	for ( ; (*template != '\0') && (*name != '\0') ; )
		{
		t = *(template++) ;
		c = *(name++) ;   /*  'c' contains current string char	*/
		if ( ! sensitive )  /*  't' has the template character	*/
			{
			if ( isascii(c) )
				{ c = (char) toupper( c ) ; }
			if ( isascii(t) )
				{ t = (char) toupper( t ) ; }
			}
		if ( t == '*' )
			{
			if ( c != '.' )
				{ template-- ; }	/*  string char not a '.', consider match  */
			else if ( *template == '\0' )
				{ template-- ; }	/*  '*' last template char - match string '.' char  */
			else
				{ name-- ; }		/*  '*' not last template char - check next char (?)  */
			}
		else if ( t == '?' )
			{
			if ( c == '.' )
				{ return ( FALSE ) ; }
			}
		else if ( t == '[' )
			{
			neg  = FALSE ;
			mtch = FALSE ;
			if ( *template == '!' )
				{
				template++ ;
				neg = TRUE ;
				}
			for ( ; (*template != ']') && (*template != '\0') ; )
				{
				t = *(template++) ;
				if ( sensitive )
				    if ( isascii(t) )
					t = (char) toupper( t ) ;
				if ( *template == '-' )
					{
					char		t1 ;

					t1 = *(++template) ;
					template++ ;
					if ( (t1 == '\0') || (t1 == ']') )
						{ return ( FALSE ) ; }
					if ( sensitive )
					    if ( isascii(t1) )
						{ t1 = (char) toupper( t1 ) ; }
					if ( t1 < t )
						{ return ( FALSE ) ; }
					if ( ((c & 0x00FF) >= (t & 0x00FF)) && ((c & 0x00FF) <= (t1 & 0x00FF)) )
						{ mtch = TRUE ; }
					}
				else if ( t == c )
					{ mtch = TRUE ; }
				}
			if ( *template == ']' )
				{ template++ ; }
			if ( neg )	/*  if neg, complement result (do this way as FALSE assumed above)  */
				{ mtch = ! mtch ; }
			if ( ! mtch )
				{ return ( FALSE ) ; }
			}
		else if ( t != c )
			{ return ( FALSE ) ; }
		}
	if ( *name == '\0' )
		{
		/*  name is done - what is template doing?	*/

		if ( *template == '\0' )
			{ return ( TRUE ) ; }	/*  match	*/
		if ( *template == '*' )
		    if ( *(template+1) == '\0' )
			{ return ( TRUE ) ; }	/*  match	*/
		}
	return ( FALSE ) ;			/*  no match	*/
	}	/*  end of 'strtmatch'  */


	/*==============================================================*/
	/*			      strprint				*/
	/*==============================================================*/

char * strprint( char * buff, char * str )
	{
	int		s ;
	int		d ;

	/*--------------------------------------------------------------*/
	/*  "print" specified string to buffer, expanding any control	*/
	/*  characters to three-digit octal numbers enclosed in "<.>".	*/
	/*--------------------------------------------------------------*/

	strcpy( buff, "<null>" ) ;
	if ( str != NULL )
		{
		buff[ 0 ] = '"' ;
		for ( s = 0, d = 1 ; (buff[d]=str[s]) != '\0' ; s++, d++ )
		    if ( buff[d] < 040 )
			{
			sprintf( &buff[d], "<%03o>", (str[s] & 0xFF) ) ;
			d = d + 4 ;	/*  + 1 more for d++ */
			}
		buff[ d   ] = '"' ;
		buff[ d+1 ] = '\0' ;
		}
	return ( buff ) ;
	}	/*  end of 'strprint'  */


#define	STRENV_MAX	20	/*  max # times through string  */

	/*==============================================================*/
	/*			      strenv				*/
	/*==============================================================*/

int strenv( char * dst, char * src )
	{
	char *	p ;
	char *	p1 ;
	char *	p2 ;
	int	c ;
	char	t ;

	/*--------------------------------------------------------------*/
	/*  Translate any "...${...}..." environment variable references*/
	/*  in specified string.					*/
	/*								*/
	/*  enter:	src		source user string		*/
	/*		dst		destination user string		*/
	/*								*/
	/*  return:	  -3		src or dst NULL ptr		*/
	/*		  -2		dst string too long		*/
	/*		  -1		too many translations done	*/
	/*		>= 0		number of translations done	*/
	/*--------------------------------------------------------------*/
	/*  (What about "escaped" ${ sequences, eh?)			*/
	/*  (What about nested ${...${...}...} sequences, eh?)		*/
	/*  (What about literals "'" [single quote] that enclose ${?	*/

	if ( (src == NULL) || (dst == NULL) )
		{ return ( -3 ) ; }		/*  bad pointer of some type	*/
	if ( strlen(src) >= STRING_SIZE )
		{
		*dst = '\0' ;		/*  bad src string size		*/
		return ( -2 ) ;
		}
	strcpy( dst, src ) ;
	/*

	*dst = '\0' ;
	inQuote = FALSE ;
	for ( p = src, d = dst ; (t=*p) != '\0' ; p++ )
	    switch ( t )
		{
	'\'' :	inQuote = ! inQuote ;
		break ;

	'\\' :	*(d++) = *(p+1) ;
		if ( *(p+1) )
			{
			++p ;
			}
		could do fancy U*IX literal processing
		break ;

${BOBBY${FINELINE}GIRL}

	'$' :	if ( inQuote || (*(p+1) != '{' )
			{
			*(d++) = t ;
			}
		else 
			{
			d = strenv_name( p, size calc ) ;
			}
		break ;

	default :
		*(d++) = t ;
		break ;
		}

	if ( inQuote )
		{
		}

	if ( ! STRING_SIZE error )
		{
		*(d) = '\0' ;
		}

		if ( inQuote >= 0 )
			{
			if ( 
			}
		if ( (t == '$') && *(p+1) == '{' )
			{
			for ( p1 = (p+2) ; (t=*p1) != '\0' ; p1++ )
				{
				if ( (t == '$') && *(p1+1) == '{' )
					{
					process 
					}
				else if ( t == '}' )
					{
					break ;
					}
				}
			if ( t == '}' )
				{
				convert ;
				delete
				getenv
				insert
				}
			else if '\0'
				return
			else
				{
				nothing, eh?
				}
			}
		else
			{
			*(d++) = t ;
			}
		}
	 */

	for ( c = 0, p = dst ; ((c++) < STRENV_MAX) && ((p=strstr(p,"${")) != NULL) ; )
		{
		if ( (p1=strchr(p+2,'}')) == NULL )
			{ break ; }		/*  "${" without trailing "}" seen  */
		c++ ;
		t	= *p1 ;
		*p1	= '\0' ;
		p2	= getenv( (p + 2) ) ;
		*p1	= t ;
		strdel( p, 0, (int) (p1-p) + 1 ) ;
		if ( p2 != NULL )
			{
			if ( (strlen(dst)+strlen(p2)) >= STRING_SIZE )
				{ return ( -2 ) ; }
			strsinsrt( p, p2, 0 ) ;
			p += strlen( p2 ) ;
			}
		if ( strstr(p,"${") == NULL )
			{ p = dst ; }		/*  start at beginning again  */
		}
	return ( (c >= STRENV_MAX) ? -1 : c ) ;
	}	/*  end of 'strenv'  */

#if	defined(_SOME_LATER_REV_EH_)

		/*--------------------------------------*/
		/*	       log_substitute		*/
		/*--------------------------------------*/

	int log_substitute( char * src )
		{
		/*------------------------------------------------------*/
		/*  Implement new U*IX-shell-style environment variable	*/
		/*  substitution facility - more powerful than simpler	*/
		/*  '%...%' type of substitution (a la MS-DOS).		*/
		/*							*/
		/*  general pattern format:				*/
		/*							*/
		/*		${<var>[[:]{=+-?}<value>]}		*/
		/*							*/
		/*	${<var>}		substitute if defined,	*/
		/*				else null		*/
		/*	${<var>=<value>}	if var non-null		*/
		/*				  then var		*/
		/*				  else value and set 	*/
		/*				  var to value)		*/
		/*	${<var>+<value>}	if var non-null		*/
		/*				  then value else null	*/
		/*	${<var>-<value>}	if var non-null		*/
		/*				  then var else value	*/
		/*	${<var>?<value>}	if var non-null		*/
		/*				  then var		*/
		/*				  else print error value*/
		/*							*/
		/*	${<var>:=<value>}	if var set		*/
		/*				  then var		*/
		/*				  else value and set 	*/
		/*				  var to value)		*/
		/*	${<var>:+<value>}	if var set		*/
		/*				  then value else null	*/
		/*	${<var>:-<value>}	if var set		*/
		/*				  then var else value	*/
		/*	${<var>:?<value>}	if var set		*/
		/*				  then var		*/
		/*				  else print error value*/
		/*							*/
		/*  enter:	src		string to check/modify	*/
		/*							*/
		/*  return:	LOG_OK		substitution OK!	*/
		/*		LOG_SIZE	string is too big	*/
		/*		LOG_SIZE	replace would exceed	*/
		/*				default STRING_SIZE, or	*/
		/*				original string too big	*/
		/*		src		all replacements done	*/
		/*							*/
		/*  notes:	No way to tell if > LOG_TRAN_MAX passes	*/
		/*		made.					*/
		/*							*/
		/*		No way to tell if substitution done	*/
		/*							*/
		/*		If string size exceeded upon substi-	*/
		/*		tution, def area is null.		*/
		/*							*/
		/*		Environment variable lookup is OS	*/
		/*		dependent...usually case sensitive for	*/
		/*		U*IX and INsensitive for DOS/OS2/Win!	*/
		/*							*/
		/*		'getenv' used in here!			*/
		/*------------------------------------------------------*/

		int			a ;
		register char *		s1 ;
		register char *		s2 ;
		String                  var ;
		String			value ;
		char *			p ;
		int			set_flag ;
		char			t ;

		if ( strlen(src) >= STRING_SIZE )
			{ return ( LOG_SIZE ) ; }	/*  source string too large  */
		for ( a = 0 ; a < LOG_TRAN_MAX ; a++ )
			{
			/*
			 * s1 = 1st  char of new ${...} string (--> $)
			 * s2 = last char of new ${...} string (--> })
			 *
			 * make one pass through entire string...
			 */
			if ( (s1 = strchr(src,'$')) == NULL )
				{
				break ;	/*  no more ${... in our string	*/
					/*  so exit out of entire loop	*/
				}
			for ( ; s1 != NULL ; s1 = strchr((char*)(s1+1),'$') )
			    if ( *(s1+1) == '{' )
				{
				if ( (s2=strchr((s1+2),'}')) == NULL )
					{
					break ;  /*  start next iteration  */
					}
				/*
				 * s1 --> ${
				 * s2 -->  }
				 */
				*s2 = '\0' ;
				strcpy( var, (s1 + 2) ) ;
				*s2 = '}' ;
				strdel( s1, 0, (int) (s2 - s1) + 1 ) ;
				value[0] = '\0' ;

				/*  s1 --> possible insertion point now  */

				t = ' ' ;  /*  assume simple substitution  */
				if ( (s2=strchr(var,'=')) == NULL )
				   if ( (s2=strchr(var,'+')) == NULL )
				      if ( (s2=strchr(var,'-')) == NULL )
					{
					s2 = strchr( var, '?' ) ;
					}
				/*
				 *  s2 == NULL if simple substitution,
				 *  else ptr to special char
				 */

				set_flag = FALSE ;
				if ( s2 != NULL )
					{
					t = *s2 ;
					if ( *(s2-1) == ':' )
						{
						*(s2-1) = '\0' ;
						set_flag = TRUE ;
						}
					*(s2++) = '\0' ;
					strcpy( value, s2 ) ;
					}
				p = getenv( var ) ;

				/*  if no_null var test wanted, check	*/
				/*  env var for non-null string...	*/

				if ( ! set_flag )
				   if ( p != NULL )
				      if ( *p == '\0' )
					{
					p = NULL ;
					}
				/*
				 *  var = environment variable,
				 *  p   = environment variable value (if any)
				 *  s2  = ptr to <value>, if special condition
				 */
				switch ( t )
					{
				case '=' :	/*  [:]=  */
					if ( p == NULL )
						{
						strcat( var, "=" ) ;
						strcat( var, value ) ;
						if ( 1 ??? /* ARG_PUTENV(var) != 0 */ )
							{
							return ( LOG_SIZE ) ;
							}
						p = value ;
						}
					break ;

				case '+' :	/*  [:]+  */
					if ( p != NULL )
						{ p = s2 ; }
					break ;
				case '-' :	/*  [:]-  */
					if ( p == NULL )
						{ p = s2 ; }
					break ;

				case '?' :	/*  [:]?  */
					if ( p == NULL )
						{
						if ( *s2 == '\0' )
							{ s2 = "parameter null or not set" ; }
						printf( "\r\n'strenv' error - %s: %s \r\n", s2, var ) ;
						return ( LOG_SIZE ) ;
						}
					break ;

				 default :	/*  simple substitution	*/
						/*  p is already set	*/
						/*  for default insert	*/
					break ;
					}
				if ( p != NULL )
					{
					register int	b ;

					b = strlen(p) ;
					if ( (strlen(src) + b) >= STRING_SIZE )
						{ return ( LOG_SIZE ) ; }
					p = strsinsrt( s1, p, 0 ) ;
					if ( p == NULL )
						{ return ( LOG_SIZE ) ; }
					s1 += (b - 1) ;
					}
				}  /*  end of found ${  */
			}  /*  end of for each possible recursion  */
		return ( LOG_OK ) ;		/*  return result  */
		}	/*  end of 'log_substitute'  */
#endif	/*  other code  */

#ifdef	TEST_WHSTRING

	/*==============================================================*/
	/*		  main  (debugging/test code only)		*/
	/*==============================================================*/

#include <conio.h>
#include <stdlib.h>
#include <stdio.h>

	char * print_literal( char * s )
		{
		register char * 	p ;

		for ( p = s ; *p != 0 ; p++ )
			{
			if ( isprint( *p ) && (*p > ' ') )
				printf ( "%c", (unsigned)(unsigned char) *p ) ;
			else
				printf ( "<%03o>", (unsigned)(unsigned char) *p ) ;
			}
		return ( s ) ;
		}

int main( int argc, char * argv[] )
	{
	int		a ;
	char		s  [ STRING_SIZE ] ;
	char		sf [ STRING_SIZE ] ;
	int		sensitive ;
	char *		p ;

	printf ( "WHSTRING test \n" ) ;

	printf( "strtmatch tests \n" ) ;
	printf( "case sensitive (0=no,1=yes): " ) ;
	scanf( "%d", &sensitive ) ;
	for ( ; ; )
		{
		printf ( "template: " ) ;
		scanf( "%s", &s[0] ) ;
		printf ( "string:   " ) ;
		scanf( "%s", &sf[0] ) ;
		printf ( "result:   %s \n", (strtmatch(s,sf,sensitive)) ? "TRUE" : "FALSE" ) ;
		}
	printf ( "strenv tests \n" ) ;

	a = strenv( NULL, NULL ) ;
	a = strenv( s, NULL ) ;
	a = strenv( NULL, s ) ;
	s[0] = '\0' ;
	a = strenv( sf, s ) ;
	strcpy( s, "abcdefghijklmnop" ) ;
	a = strenv( sf, s ) ;
	strcpy( s, "no_match_${bleen}env" ) ;
	a = strenv( sf, s ) ;
	strcpy( s, "abc_${TMP}_def" ) ;
	a = strenv( sf, s ) ;

	strcpy( s, "abc_${TMP}_def_${ROOTDIR}" ) ;
	a = strenv( sf, s ) ;

	strcpy( s, "${bleen}abc_${TMP}_def_${ROOTDIR}" ) ;
	a = strenv( sf, s ) ;

	strcpy( s, "${TMP}abc_${TMP}_def_${ROOTDIR}" ) ;
	a = strenv( sf, s ) ;

	strcpy( s, "${TMP}${TMP}${TMP}" ) ;
	a = strenv( sf, s ) ;

	strcpy( s, "infinite_${RECURSE}_ion" ) ;
	a = strenv( sf, s ) ;

	printf ( "strsrch tests \n" ) ;

	p = strsrch ( "abc,def,hij,klmnop;xyz", "abc" ) ;
	printf ( "%sfound\n", (p == NULL) ? "not " : "" ) ;
	p = strsrch ( "abc,def,hij,klmnop;xyz", "xyz" ) ;
	printf ( "%sfound\n", (p == NULL) ? "not " : "" ) ;
	p = strsrch ( "abc,def,hij,klmnop;xyz", "ab" ) ;
	printf ( "%sfound\n", (p == NULL) ? "not " : "" ) ;
	p = strsrch ( "abc,def,hij,klmnop;xyz", "xy" ) ;
	printf ( "%sfound\n", (p == NULL) ? "not " : "" ) ;
	p = strsrch ( "abc,def,hij,klmnop;xyz", "def" ) ;
	printf ( "%sfound\n", (p == NULL) ? "not " : "" ) ;
	p = strsrch ( "abc,def,hij,klmnop;xyz", "hijk" ) ;
	printf ( "%sfound\n", (p == NULL) ? "not " : "" ) ;
	p = strsrch ( "abc,def,hij,klmnop;xyz", "bc" ) ;
	printf ( "%sfound\n", (p == NULL) ? "not " : "" ) ;

	p = strisrch ( "abc,def,hij,klmnop;xyz", "ABC" ) ;
	printf ( "%sfound\n", (p == NULL) ? "not " : "" ) ;
	p = strisrch ( "abc,def,hij,klmnop;xyz", "XYZ" ) ;
	printf ( "%sfound\n", (p == NULL) ? "not " : "" ) ;
	p = strisrch ( "abc,def,hij,klmnop;xyz", "KLMNOP" ) ;
	printf ( "%sfound\n", (p == NULL) ? "not " : "" ) ;

	/*
	printf ( "strliteral subtest: \n" ) ;
	 */
	for ( ; ; )
		{
		/*  strsinsrt test  */

		printf("'strsinsrt' test... \n" ) ;
		p = strcpy( s, "abefg" ) ;
		p = strsinsrt( s, "cd", -1 ) ;
		if ( p != NULL )
			printf( "  'strsinsrt' error # 1 \n" ) ;
		p = strsinsrt( s, "cd", 300 ) ;
		if ( p != NULL )
			printf( "  'strsinsrt' error # 2 \n" ) ;
		p = strsinsrt( s, "cd", 5 ) ;
		if ( p == NULL )
			printf( "  'strsinsrt' error # 3 \n" ) ;

		p = strcpy( s, "abefg" ) ;
		strsinsrt( s, "cd", 2 ) ;
		printf ( "s = [%s] \n", s ) ;

		p = strcpy( s, "cdefg" ) ;
		p = strsinsrt( s, "ab", 0 ) ;
		printf ( "s = [%s] \n", s ) ;

		p = strcpy( s, "abcde" ) ;
		p = strsinsrt( s, "fg", 5 ) ;
		printf ( "s = [%s] \n", s ) ;

		/*  strinsrt test  */

		printf("'strinsrt' test... \n" ) ;
		p = strcpy( s, "abcefg" ) ;
		p = strinsrt( 'd', s, -1 ) ;
		if ( p != NULL )
			printf( "  'strinsrt' error # 1 \n" ) ;
		p = strinsrt( 'd', s, 300 ) ;
		if ( p != NULL )
			printf( "  'strinsrt' error # 2 \n" ) ;
		p = strinsrt( 'x', s, 6 ) ;
		if ( p == NULL )
			printf( "  'strinsrt' error # 3 \n" ) ;

		p = strcpy( s, "abcefg" ) ;
		strinsrt( 'd', s, 3 ) ;
		printf ( "s = [%s] \n", s ) ;

		p = strcpy( s, "bcdefg" ) ;
		p = strinsrt( 'a', s, 0 ) ;
		printf ( "s = [%s] \n", s ) ;

		p = strcpy( s, "abcdef" ) ;
		p = strinsrt( 'g', s, 6 ) ;
		printf ( "s = [%s] \n", s ) ;

		/*  strdel test  */

		printf("'strdel' test... \n" ) ;
		p = strcpy( s, "abcefg" ) ;
		p = strdel( s, -1, 1 ) ;
		if ( p != NULL )
			printf( "  'strdel' error # 1 \n" ) ;
		p = strdel( s, 600, 1 ) ;
		if ( p != NULL )
			printf( "  'strdel' error # 2 \n" ) ;
		p = strdel( s, 1, -1 ) ;
		if ( p != NULL )
			printf( "  'strdel' error # 3 \n" ) ;
		p = strdel( s, 1, 0 ) ;
		if ( p != NULL )
			printf( "  'strdel' error # 4 \n" ) ;

		p = strcpy( s, "aabcdefg" ) ;
		strdel( s, 0, 1 ) ;
		printf ( "s = [%s] \n", s ) ;

		p = strcpy( s, "aaabcdefg" ) ;
		strdel( s, 0, 2 ) ;
		printf ( "s = [%s] \n", s ) ;

		p = strcpy( s, "abbcdefg" ) ;
		strdel( s, 1, 1 ) ;
		printf ( "s = [%s] \n", s ) ;

		p = strcpy( s, "abcdefgg" ) ;
		p = strdel( s, 7, 1 ) ;
		printf ( "s = [%s] \n", s ) ;

		p = strcpy( s, "abcdefgghijklmnopqrs" ) ;
		p = strdel( s, 7, 100 ) ;
		printf ( "s = [%s] \n", s ) ;

		printf( "string: " ) ;
		scanf ( "%s", &s ) ;
		printf( "suffix list: " ) ;
		scanf ( "%s", &sf ) ;
		/*
		p = strdelsuffix( s, sf ) ;
		 */
		p = straddsuffix( s, sf ) ;
		printf( "final: [%s]\n", (p == NULL) ? "<null>" : p ) ;
		/*
		strliteral ( s, s ) ;
		printf ( "    [%s]\n", print_literal( s ) ) ;
		 */
		}
	return ( 0 ) ;
	}

#endif


/************************************************************************/
/*			     end of WHSTRING.C				*/
/************************************************************************/
