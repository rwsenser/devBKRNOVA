/************************************************************************/
/*									*/
/*			      L O G T R A N . C				*/
/*									*/
/************************************************************************/
/*                                                                      */
/*        Copyright (C) 1987-2025  Wild Hare Computer Systems, Inc.	*/
/*                             Bruce K. Ray                             */
/*                      All rights reserved worldwide                   */
/*                                                                      */
/*     These coded instructions,  statements and  computer programs     */
/*     contain  unpublished proprietary  information of  Wild Hare,     */
/*     and are protected by United States of America Copyright Law.     */
/*     They may NOT be  disclosed  to  third parties, or copied, or     */
/*     duplicated in any form, in whole or part,  without the prior     */
/*     written consent of Wild Hare Computer Systems, Inc.		*/
/*                                                                      */
/************************************************************************/

/*----------------------------------------------------------------------*/
/*									*/
/*	external routines/macros used:					*/
/*									*/
/*		strcpy		fopen		isspace			*/
/*		strlen		fclose		printf			*/
/*		strnicmp	getc					*/
/*		strchr		ungetc					*/
/*		strcat		getchar (non-DOS) or getch (DOS)	*/
/*		strimtch						*/
/*		strclean						*/
/*		getenv							*/
/*									*/
/*	definitions and includes used:					*/
/*									*/
/*		FUNCTION_PROTOTYPES		globaldf.h		*/
/*						args.h			*/
/*		TEST_LOG						*/
/*		FILE				only need standard	*/
/*		VOID				include files:		*/
/*		VOID_PROTO						*/
/*		NULL					<stdio.h>	*/
/*		PRIVATE					<ctype.h>	*/
/*		STRING_SIZE				<string.h>	*/
/*		EOS					<errno.h>	*/
/*----------------------------------------------------------------------*/
/*									*/
/* NOTES:								*/
/*									*/
/*  1)	Currently uses 'fopen/fclose/fgets' for input, not open/close/	*/
/*	read which may be used in future release.  This may be required	*/
/*	by OSes which don't have good "open" to "fopen" handle cap-	*/
/*	abilities, especially since we now can redefine or reload the	*/
/*	logical name translations from a new file dynamically.		*/
/*									*/
/*  2)	Default logical name testing is case SENSITIVE, translation may	*/
/*	be upper or lower case (i.e. case sensitive) for full match.	*/
/*									*/
/*  3)	Directory substitution is NOT currently case sensitive, as is	*/
/*	'%' environment testing...but getenv may be depending upon OS	*/
/*									*/
/*  4)	'getenv' environment variable features (i.e. '%' stuff) may be	*/
/*	case sensitive, depending upon OS				*/
/*									*/
/*  5)	logical and translated names must be LOG_LEN or less in length	*/
/*	(currently set to STRING_SIZE length)				*/
/*									*/
/*  6)	regular logical names are simply checked for in their entirety	*/
/*	(sub)string substitution is done throughout logical names	*/
/*									*/
/*  8)	Token evaluation in 'log_token' uses internally-fixed sep-	*/
/*	arators rather than variables (maybe some later release)	*/
/*									*/
/*  9)	Recursive processing of string or substring may be inhibited	*/
/*	by using the '~' character on a particular entry.		*/
/*									*/
/* 10)	Wild card testing and substitution controlled by ((...))-	*/
/*	enclosed string definition.					*/
/*----------------------------------------------------------------------*/

/*
Releases:
	- logtran.c display format cosmetic cleanup,
	  has new argument to optionally display specific log name.
	- log_error() uses 'line' to determine if error details are displayed.
	- log_init() now allows NULL file name specifier;
	  new corresponding LOG_NO_TRANS status code added
	---------
	prior revision from 1980s-2020s

Notes:
	whport.h		(or equivilent)
	whstring.<c,h>
*/

#define	_LOGTRAN_C_

#include "nova_defs.h"
//### #include "whport.h"

#include "logtran.h"
#include "whstring.h"

#ifndef	EACCES
#include <errno.h>			/*  in case not defined		*/
#endif


#define	LOG_SIZE_CHECK( x, y )		if ( (strlen( (x) ) + strlen( (y) )) >= LOG_LEN )  return ( LOG_SIZE ) ;




		/*--------------------------------------*/
		/* log_entry - logical error table entry*/
		/*--------------------------------------*/
typedef	struct
	{
	short	log_value ;		/*  error code value		*/
	char *	log_string ;		/*  error message text pointer	*/
	}    log_entry ;


		/*--------------------------------------*/
		/*	log_state  -  for future use	*/
		/*--------------------------------------*/
typedef	struct
	{
	char *	log_head ;
	}    log_state ;


		/*--------------------------------------*/
		/*  LNE - logical name entry structure	*/
		/*--------------------------------------*/
struct LNE
	{
	struct LNE *	fwdlink ;	/*  link to next entry	*/
	int		flags	;	/*  attribute flags	*/
	char *		logname ;	/*  logical name	*/
	char *		eqvname ;	/*  equivalance name	*/
	} ;


		/*--------------------------------------*/
		/*	  flag word bit definitions	*/
		/*--------------------------------------*/

#define	LOG_F_NAME	0x01		/*  assume full NAME compare	*/
#define	LOG_F_SUB	0x02		/*  substring compare		*/
#define	LOG_F_WILD	0x04		/*  wildcard compare		*/

#define	LOG_F_CASE	0x08		/*  explicit case sensitive,	*/
#define	LOG_F_NOCASE	0x10		/*  explicit case INsensitive,	*/
					/*  else assume insensitive	*/

#define	LOG_F_NORECURSE	0x20		/*  no recursion on match	*/
#define	LOG_F_STOP	0x40		/*  stop xlation after match	*/


		/*--------------------------------------*/
		/*	simplify test operations	*/
		/*--------------------------------------*/

#define	LOG_IS_NAME( p )	((p->flags & LOG_F_NAME) != 0)
#define	LOG_IS_SUBSTR( p )	((p->flags & LOG_F_SUB ) != 0)
#define	LOG_IS_WILD( p )	((p->flags & LOG_F_WILD) != 0)

#define	LOG_IS_CASE( p )	(p->flags & LOG_F_CASE)
#define	LOG_IS_NOCASE( p )	(p->flags & LOG_F_NOCASE)
#define	LOG_IS_DEFCASE( p )	((p->flags & (short)(LOG_F_CASE | LOG_F_NOCASE)) == 0)
#define	LOG_IS_NORECURSE( p )	(p->flags & LOG_F_NORECURSE)
#define	LOG_IS_STOP( p )	(p->flags & LOG_F_STOP)


	/*--------------------------------------------------------------*/
	/*			local function prototypes		*/
	/*--------------------------------------------------------------*/

PRIVATE	int	log_environ	_DEF_ARGS_( ( char *, char *		) ) ;


	/*--------------------------------------------------------------*/
	/*		private LOGTRAN.C variables and stuff		*/
	/*--------------------------------------------------------------*/

PRIVATE	log_entry log_messages [] =
	{
	{ LOG_OK,		"OK"				} ,
	{ LOG_NO_TRANS,		"no logtran file specified"	} ,
	{ LOG_NO_FILE,		"no such file"			} ,
	{ LOG_NO_ACCESS,	"access violation"		} ,
	{ LOG_NO_MEM,		"no more memory"		} ,
	{ LOG_SIZE,		"string too long"		} ,
	{ LOG_DUP,		"duplicate entry"		} ,
	{ LOG_TOO_DEEP,		"too many translations"		} ,
	{ LOG_NO_MATCH,		"no match"			} ,
	{ -1,  /* terminator */	"unknown logtran error"		}
	} ;


struct LNE *		log_chain	= NULL ;	// initialize definition chain

PRIVATE	char *	(* log_userenv ) _DEF_ARGS_( ( char * ) ) = NULL ;

	/*==============================================================*/
	/*			    log_error				*/
	/*==============================================================*/

PUBLIC VOID log_error _FL( ( fname, line, text, code ) )
    char *	fname	_DL		/*  filename			*/
    int		line	_DL		/*  line count (0 = none)	*/
    char *	text	_DL		/*  line text (or NULL string)	*/
    int	 	code	_EL		/*  LOGTRAN status code		*/
	{
	register int		a ;
	register log_entry *	p ;

	/*--------------------------------------------------------------*/
	/*  Issue fatal error message then return to caller		*/
	/*  internal routine to print error message specified		*/
	/*  by passed warning/fatal text and args error code		*/
	/*--------------------------------------------------------------*/

	for ( a = 0 ; (p=(log_entry *)&log_messages[a])->log_value != -1 ; a++ )
	    if (p->log_value == code)
		{ break ; }
	if (line > 0)
		{
		fprintf( stderr, " --- logical name error" ) ;
		if (fname != NULL)
			{ fprintf( stderr, " in definition file '%s' ", fname ) ; }
		if (line > 0)
			{ fprintf(  stderr, "at line %d ", line ) ; }
		fprintf( stderr, "--- \n     status: %s \n", p->log_string ) ;
		if (line > 0)
		    if (*text != EOS)
			{ fprintf( stderr, "     [%s] \n", text ) ; }
		}
	else
		{ fprintf( stderr, "%s:  %s ", p->log_string, (fname) ? fname : "" ) ; }
	fprintf ( stderr, "\n" ) ;
	}	/*  end of 'log_error'  */

		/*----------------------------------------------*/
		/*		    log_environ			*/
		/*----------------------------------------------*/

	PRIVATE int log_environ _FL( ( dst, src ) )
	    char *	dst	_DL
	    char *	src	_EL
		{
		register char *		p ;
		register char *		p1 ;
		register char *		p2 ;
		register int		a ;
		register char		t ;

		/*------------------------------------------------------*/
		/*  Copy source (src) string to destination (dst)	*/
		/*  string, performing any environment variable sub-	*/
		/*  stitution required.  Source and destination may	*/
		/*  be same string.					*/
		/*							*/
		/*  Return:	LOG_OK		translation done OK	*/
		/*		LOG_SIZE	log name(s) too big	*/
		/*		LOG_TOO_DEEP	too many '%...%' subs	*/
		/*							*/
		/*  If substitution environment does not exist, then	*/
		/*  corresponding '%...%' will just be removed.		*/
		/*							*/
		/*  User environment variables have priority over 	*/
		/*  possibly-defined user definitions.			*/
		/*							*/
		/*  This version always starts at beginning of string	*/
		/*  to test for next '%...%' iteration.			*/
		/*							*/
		/*  Initial source string size is assumed to be OK, but	*/
		/*  substitutions are size tested.			*/
		/*------------------------------------------------------*/

		strcpy( dst, src ) ;		/*  assume string size OK  */
		for ( a = 0, p = dst ; ((p=strchr(dst,'%')) != NULL) && (a < LOG_TRAN_MAX) ; a++ )
			{
			if ( (p1=strchr(p+1,'%')) == NULL )
				{
				break ;
				}
			t   = *p1 ;
			*p1 = EOS ;
			if ( (p2=getenv( p+1 )) == NULL )
			    if ( log_userenv != NULL )
				p2 = (* log_userenv )( (char *) (p+1) ) ;
			*p1 = t ;
			strdel( p, 0, (int)(p1-p) + 1 ) ;
			if ( p2 != NULL )
				{
				if ( strlen(dst) + strlen(p2) >= STRING_SIZE )
					{
					return ( LOG_SIZE ) ;
					}
				strsinsrt( p, p2, 0 ) ;
				}
			}
		return ( (a > LOG_TRAN_MAX) ? LOG_TOO_DEEP : LOG_OK ) ;
		}	/*  end of 'log_environ'  */

	/*==============================================================*/
	/*			     log_tran				*/
	/*==============================================================*/

PUBLIC int log_tran _FL( ( log, equiv ) )
    char *      log	_DL
    char *	equiv	_EL
	{
	register struct LNE *	p ;
	register char *		p1 ;
	register int		a ;
	register int		s ;
	Boolean			xlate ;
	Boolean			found_one ;
	char *			l ;

	/*--------------------------------------------------------------*/
	/*  Translate given "log"ical name to its "equiv"alence		*/
	/*  name, or else just transfer name to target if no match	*/
	/*  found.                        				*/
	/*                                                      	*/
	/*  "cleanup" initial log name (may change source name),	*/
	/*  test final log name,					*/
	/*								*/
	/*  The special '%' (LOG_ENV) prefix character is used to in-	*/
	/*  dicate system environment table search/substitution, and	*/
	/*  special user substitution will be searched secondarily.	*/
	/*								*/
	/*  Other special prefixes may indicate upper, lower and in-	*/
	/*  sensitive case testing of each name.			*/
	/*								*/
	/*  Recursive handling inhibited on a per-entry basis by using	*/
	/*  the special '~' character.					*/
	/*								*/
	/*  Up to LOG_TRAN_MAX (recursive and/or circular) translations	*/
	/*  will be attempted before an error is returned to caller.	*/
	/*								*/
	/*  Log name may be same string as Equiv string!		*/
	/*								*/
	/*  All default text comparisons are case sensitive in this	*/
	/*  rev unless overridden by the user/caller/definition.	*/
	/*								*/
	/*  return:	LOG_OK		name translated			*/
	/*		LOG_TOO_DEEP	name translated, but too many	*/
	/*				translations recursed, or in-	*/
	/*				finite reference seen		*/
	/*		LOG_NO_MATCH	no logical name match, but	*/
	/*				possible envir var xlation done	*/
	/*		LOG_SIZE	0-length logical name or length	*/
	/*				> LOG_LEN or resulting equiv	*/
	/*				name > LOG_LEN			*/
	/*--------------------------------------------------------------*/

	found_one = FALSE ;			/*  assume no match	*/
	if ( strlen(log) > LOG_LEN )
		{
		return ( LOG_SIZE ) ;
		}
	strcpy( equiv, log ) ;
	strclean( equiv ) ;			/*  cleanup equiv name	*/
	for ( a = 0, xlate = TRUE ; (a < LOG_TRAN_MAX) && xlate ; a++ )
		{
		/*------------------------------------------------------*/
		/*  search the entire defined entry list for up to the	*/
		/*  maximum "recursion" value supported...		*/
		/*------------------------------------------------------*/

		xlate = FALSE ;			/*  assume no xlation	*/
		for ( p = log_chain ; p != NULL ; p = p->fwdlink )
		    {
		    for ( p1 = equiv ; *p1 != EOS ; )
			{
			/*----------------------------------------------*/
			/*  test "current" item for each entry defined	*/
			/*  for whole string (if substring and not	*/
			/*  special 1st match only)...			*/
			/*----------------------------------------------*/

			l = NULL ;
			if ( LOG_IS_NAME(p) )
				{
				/*--------------------------------------*/
				/*	   full string comparision	*/
				/*--------------------------------------*/


				if ( LOG_IS_CASE(p) )
					s = strcmp( p1, p->logname ) ;
				else if ( LOG_IS_NOCASE(p) )
					s = stricmp( p1, p->logname ) ;
				else	/*  default is now case -SENSITIVE-  */
					s = strcmp( p1, p->logname ) ;

				if ( s == 0 )
					{
					l = p1 ;
					}
				}
			else if ( LOG_IS_SUBSTR(p) )
				{
				/*--------------------------------------*/
				/*	   substring substitution	*/
				/*--------------------------------------*/

				if ( LOG_IS_CASE(p) )
					l =  strstr( p1, p->logname ) ;
				else if ( LOG_IS_NOCASE(p) )
					l = stristr( p1, p->logname ) ;
				else
					l = strstr( p1, p->logname ) ;
				}

			else if ( LOG_IS_WILD(p) )
				{
				/*--------------------------------------*/
				/*	   wildcard substitution	*/
				/*--------------------------------------*/

				if ( strtmatch(p->logname,p1,(LOG_IS_NOCASE(p)? FALSE : TRUE)) )
					{
					/*  template match was found!	*/
					/*  'l' should already be NULL,	*/
					/*  copy resolution to current	*/
					/*  location			*/

					/*  this code is similar to the	*/
					/*  code below, but dup'ed here	*/
					/*  to eliminate any compat-	*/
					/*  ibility problems(!)		*/

					*p1 = EOS ;
					LOG_SIZE_CHECK( equiv, p->eqvname ) ;
					strcpy( p1, p->eqvname ) ;
					s = (int) strlen(p->eqvname) ;
					p1 = (char *) (p1 + s) ;
					found_one = xlate = TRUE ;
					}
				}
			else
				{
				/*  should we do some error handlign?	*/
				/*  l already = NULL			*/
				}

			if ( l == NULL )
				{
				break ;		/*  no more this line	*/
				}

			/*----------------------------------------------*/
			/*	  string or substring match found	*/
			/*----------------------------------------------*/

			strdel( l, 0, strlen(p->logname) ) ;
			LOG_SIZE_CHECK( equiv, p->eqvname ) ;
			strsinsrt( l, p->eqvname, 0 ) ;
			s = (int) strlen(p->eqvname) ;
			p1 = (char *) (l + s) ;

			found_one = xlate = TRUE ;
			if ( LOG_IS_STOP(p) )
				{
				break ;
				}
			}  /*  end of changing current entry  */

		s = log_environ( equiv, equiv ) ;
		if ( s != LOG_OK )
			{
			return ( s ) ;
			}
		if ( LOG_IS_NORECURSE(p) && xlate )
			{
			xlate = FALSE ;	/*  stop our activity after	*/
					/*  with this round of xlation	*/
			}
		else if ( LOG_IS_STOP(p) && xlate )
			{
			xlate = FALSE ;	/*  stop our activity without	*/
			break ;		/*  looking at rest of log names*/
			}
		}  /*  end of searching through all logtran entries  */
	}  /*  end of logical translation loop  */

	if ( ! found_one )
		{
		/*  no match in found in source string - so just copy	*/
		/*  original string to target string, OK?		*/

		strcpy( equiv, log ) ;
		a = log_environ( equiv, equiv ) ;
		if ( a != LOG_OK )
			{
			return ( a ) ;		/*  LOG_SIZE?  */
			}
		return ( LOG_NO_MATCH ) ;
		}
	return ( (a >= LOG_TRAN_MAX) ? LOG_TOO_DEEP : LOG_OK ) ;
	}	/*  end of 'log_tran'  */

#define	LOG_SEP( l )		(strchr(" \t;,",*l) != NULL)

	/*==============================================================*/
	/*			    log_token				*/
	/*==============================================================*/

PUBLIC int log_token _FL( ( log, equiv ) )
    char *      log	_DL
    char *	equiv	_EL
	{
	char *			l ;
	char *			le ;
	char *			e ;
	int			a ;
	char			temp [ LOG_LEN+1 ] ;
	char			item [ LOG_LEN+1 ] ;
	char			t ;

	/*--------------------------------------------------------------*/
	/*  Translate the "tokens" in the source line (log) according	*/
	/*  to the current 'log_chain' list and place in destination	*/
	/*  line (equiv).						*/
	/*								*/
	/*  This version is special designed to handle CLI-type arg-	*/
	/*  ument and parameter text, so tokens are broken up from	*/
	/*  the line and translated individually.  Token delimiters	*/
	/*  are currently "<space><tab>;,".				*/
	/*                                                      	*/
	/*  "cleanup" initial log name (may change source name),	*/
	/*  test final log name,					*/
	/*								*/
	/*  The special '%' (LOG_ENV) prefix character is used to in-	*/
	/*  dicate system environment table search/substitution.	*/
	/*								*/
	/*  Other special prefixes may indicate upper, lower and in-	*/
	/*  sensitive case testing of each name.			*/
	/*								*/
	/*  Up to LOG_TRAN_MAX (recursive and/or circular) translations	*/
	/*  will be attempted before an error is returned to caller.	*/
	/*								*/
	/*  Log name may be same string as Equiv string!		*/
	/*								*/
	/*  return:	LOG_OK		name translated			*/
	/*		LOG_TOO_DEEP	name translated, but too many	*/
	/*				translations recursed, or in-	*/
	/*				finite reference seen		*/
	/*		LOG_NO_MATCH	no logical name match		*/
	/*		LOG_SIZE	0-length logical name or length	*/
	/*				> LOG_LEN or resulting equiv	*/
	/*				name > LOG_LEN			*/
	/*--------------------------------------------------------------*/

	strclean( log ) ;			/*  cleanup log name	*/
	a = (int) strlen(log) ;
	if ( a > LOG_LEN )
		return ( LOG_SIZE ) ;

	temp[0] = EOS ;
	for ( l = log, e = &temp[0] ; *l != EOS ; e++, l++ )
	    if ( ! LOG_SEP( l ) )
		{
		/*------------------------------------------------------*/
		/*	Handle the next token in the line...		*/
		/*------------------------------------------------------*/

		for ( le = l ; (*le != EOS) && (! LOG_SEP( le )) ; le++ )
			;
		t	= *le ;
		*le	= EOS ;
		a	= log_tran( l, &item[0]) ;
		*le	= t ;
		l	= le ;
		if ( a == LOG_SIZE )
			{
			return ( a ) ;
			}
		LOG_SIZE_CHECK( &temp[0], &item[0] )
		strcat( &temp[0], &item[0] ) ;
		e = &temp[ strlen(temp) ] ;
		l-- ;
		e-- ;
		}
	   else
		{
		/*------------------------------------------------------*/
		/*  found separator - copy it to destination and repeat	*/
		/*------------------------------------------------------*/

		*e	= *l ;
		*(e+1)	= EOS ;
		}
	LOG_SIZE_CHECK( &temp[0], "" )
	strcpy( equiv, &temp[0] ) ;
	return ( LOG_OK ) ;
	}	/*  end of 'log_token'  */

	/*==============================================================*/
	/*			      log_def				*/
	/*==============================================================*/

PUBLIC int log_def _FL( ( log, equiv ) )
    register char *	log	_DL
    register char *	equiv	_EL
	{
	register char		* ep, * lp ;
	register struct LNE  	* p, * t ;
	register size_t		sze, szl ;
	int			flags ;

	/*--------------------------------------------------------------*/
	/*  Given the logical name 'log' and its equivalence string	*/
	/*  'equiv', with possible log type and case specification	*/
	/*  contained in 'log', 					*/
	/*								*/
	/*  return:							*/
	/*								*/
	/*	LOG_OK		everything set up OK			*/
	/*	LOG_SIZE	log or equiv length > max		*/
	/*	LOG_DUP		duplicate logical name			*/
	/*	LOG_NO_MEM	no more memory available		*/
	/*--------------------------------------------------------------*/
	/*  remove leading/trailing whitespace from both log and equiv	*/
	/*	strings,						*/
	/*  test for comparison case specifier,				*/
	/*	and test for duplicate log and equiv name		*/
	/*  test for translation type,					*/
	/*  test for null-sized log string (null equiv is OK),		*/
	/*  search for duplicate log name (case insensitive),		*/
	/*  allocate memory for all new structures,			*/
	/*  finally, copy items to new entry structure			*/
	/*								*/
	/*  Logical name syntax summary:				*/
	/*								*/
	/*	[ ~ | ` ] [ " | - ] [ "  ] <logical_name> [  " ]	*/
	/*			    [ (( ]                [ )) ]	*/
	/*								*/
	/*  where:	~	inhibit recursion after a match		*/
	/*		`	stop translating in log string		*/
	/*		-	no case sensitivity			*/
	/*		=	case sensitivity			*/
	/*		"	(if enclosed) define substring		*/
	/*		+	define wildcard match			*/
	/*--------------------------------------------------------------*/
	/*  NOTE:	Case sensitivity is significant in this rev,	*/
	/*		and is explicitly used to control string	*/
	/*		pattern matching.				*/
	/*--------------------------------------------------------------*/

	strclean(   log ) ;		/*  clean up both logical and	*/
	strclean( equiv ) ;		/*  equivalence names		*/
	flags = LOG_F_NAME ;		/*  assume only full NAME now	*/

	/*--------------------------------------------------------------*/
	/*  set up case sensitivity parameter first...			*/
	/*  (currently '=' = case sensitive, '-' = case INsensitive)	*/
	/*  ...and also test for recursion-inhibiting requests.		*/
	/*  Both permutations of '~-"' and '-~"' are supported by doing	*/
	/*  tests up front along with down below.			*/
	/*--------------------------------------------------------------*/

	if ( *log == LOG_NO_RECURSE )
		{
		log++ ;				/*  move to next char	*/
		flags |= LOG_F_NORECURSE ;	/*  set our flag bit	*/
		}
	else if ( *log == LOG_STOP )
		{
		log++ ;				/*  move to next char	*/
		flags |= LOG_F_STOP ;		/*  and set our flag	*/
		}
	if ( *log == LOG_CASE_CHR )
		{
		/*------------------------------------------------------*/
		/*  		   explicit case sensitive		*/
		/*------------------------------------------------------*/

		log++ ;				/*  move to next char	*/
		flags |= LOG_F_CASE ;		/*  set our flag bit	*/
		if ( (int)strcmp( log, equiv ) == 0 )
			{ return ( LOG_DUP ) ; }
		}
	else if ( *log == LOG_NOCASE_CHR )
		{
		/*------------------------------------------------------*/
		/*		explicity case INsensitive		*/
		/*------------------------------------------------------*/

		log++ ;				/*  move to next char	*/
		flags |= LOG_F_NOCASE ;		/*  set our flag bit	*/
		if ( (int)stricmp( log, equiv ) == 0 )
			{ return ( LOG_DUP ) ; }
		}
	else
		{
		/*------------------------------------------------------*/
		/*		default to OS filename convention	*/
		/*------------------------------------------------------*/

		if ( (int) strcmp( log, equiv ) == 0 )
			{ return ( LOG_DUP ) ; }
		}

	if ( *log == LOG_NO_RECURSE )
		{
		log++ ;				/*  move to next char	*/
		flags |= LOG_F_NORECURSE ;	/*  and set our flag	*/
		}
	else if ( *log == LOG_STOP )
		{
		log++ ;				/*  move to next char	*/
		flags |= LOG_F_STOP ;		/*  and set our flag	*/
		}

	/*--------------------------------------------------------------*/
	/*  next set up type of logical entry...			*/
	/*  (currently '"' = substring, default is full name)		*/
	/*--------------------------------------------------------------*/

	if ( *log == LOG_STR_CHR )
		{
		/*------------------------------------------------------*/
		/*  if no trailing, accept as full literal, else use	*/
		/*  as simple string substitution anywhere.		*/
		/*------------------------------------------------------*/

		for ( lp = (log+1) ; *lp != EOS ; lp++ ) ; /* find end	*/
		if ( (*(lp-1) == LOG_STR_CHR) && (lp-log > 1) )
			{ flags = (flags & ~(LOG_F_NAME | LOG_F_WILD)) | LOG_F_SUB ; }
		}
	else if ( *log == LOG_WILD_CHR )
		{
		/*------------------------------------------------------*/
		/*  possible wildcard specification; check for next '('	*/
		/*  and trailing "))" characters.			*/
		/*------------------------------------------------------*/

		for ( lp = (log+1) ; *lp != EOS ; lp++ ) ; /* find end	*/
		if ( (lp - log) > 2 )
			{
			log++ ;			/*  point to real stuff	*/
			flags = (flags & ~(LOG_F_SUB | LOG_F_NAME)) | LOG_F_WILD ;
			}
		}

	strquote(   log ) ;			/*  clean up any quotes	*/
	strquote( equiv ) ;
	szl = (size_t) strlen(   log ) ;
	sze = (size_t) strlen( equiv ) ;

	if ( (szl >= LOG_LEN) || (sze >= LOG_LEN) || (szl == 0) )
		{ return ( LOG_SIZE ) ; }

	/*  now search for a duplicate definition...	*/

	for ( t = log_chain ; t != NULL ; t = t->fwdlink )
	    if ( strcmp(log,t->logname) == 0 )
		{ return ( LOG_DUP ) ; }

	lp = strdup( log ) ;		/*  make sure all allocations	*/
	ep = strdup( equiv ) ;		/*  are attempted		*/
	p  = (struct LNE *) (malloc( (size_t)sizeof(struct LNE))) ;
	if ( (lp == NULL) || (ep == NULL) || (p == NULL) )
		{
		if ( lp != NULL )	free ( (char*)lp ) ;
		if ( ep != NULL )	free ( (char*)ep ) ;
		if (  p != NULL )	free ( (char*)p ) ;
		return ( LOG_NO_MEM ) ;
		}

	/*  not a duplicate, so finally create a new entry for him...  	*/

	p->fwdlink = log_chain ;		/*  we become new first	*/
	log_chain  = p ;			/*  entry in the chain	*/
	p->logname = lp ;			/*  move our temp info	*/
	p->eqvname = ep ;			/*  to the final resting*/
	p->flags   = flags ;			/*  place in the LNE	*/
	return ( LOG_OK ) ;			/*  Good boy, Ubu!	*/
	}	/*  end of 'log_def'  */

	/*==============================================================*/
	/*			      log_rmv				*/
	/*==============================================================*/

PUBLIC int log_rmv _FL( ( log ) )
    char * log _EL
	{
	register struct LNE *	p ;
	register struct LNE *	p1 ;

	/*--------------------------------------------------------------*/
	/*  return:							*/
	/*								*/
	/*	LOG_OK		logical name removed			*/
	/*	LOG_NO_MATCH	no such logical name found		*/
	/*--------------------------------------------------------------*/

	for ( p1 = p = log_chain ; p != NULL ; p = (p1=p)->fwdlink )
	    if ( stricmp( log, p->logname ) == 0 )
		{
		if ( p == log_chain )
			{	/*  first one in line !		*/
			log_chain = p->fwdlink ;
			}
		else
			{	/*  somewhere down the line	*/
			p1->fwdlink = p->fwdlink ;
			}
		free( (char*) p->logname ) ;
		free( (char*) p->eqvname ) ;
		free( (char*) p ) ;
		return ( LOG_OK ) ;
		}
	return ( LOG_NO_MATCH ) ;
	}	/*  end of 'log_rmv'  */

	/*==============================================================*/
	/*			      log_mod				*/
	/*==============================================================*/

PUBLIC int log_mod _FL( ( log, neweqv ) )
    char *	log 	_DL
    char *	neweqv	_EL
	{
	register struct LNE *	p ;
	size_t			a ;
	char *			n ;

	/*------------------------------------------------------*/
	/*  Modify a logical name's equivalence definition	*/
	/*							*/
	/*  return:						*/
	/*							*/
	/*	LOG_OK		logical name removed		*/
	/*	LOG_SIZE	new equivalence name too long	*/
	/*	LOG_NO_MEM	no memory for new definition	*/
	/*	LOG_NO_MATCH	no such logical name found	*/
	/*------------------------------------------------------*/

	if ( (a=(size_t)(strlen(neweqv)+1)) > LOG_LEN )
		{
		return ( LOG_SIZE ) ;
		}
	for ( p = log_chain ; p != NULL ; p = p->fwdlink )
	    if ( strcmp( log, p->logname ) == 0 )
		{
		if ( (n=(char *)malloc( a )) == NULL )
			{
			return ( LOG_NO_MEM ) ;
			}
		free( (char*) p->eqvname ) ;
		strcpy( n, neweqv ) ;
		p->eqvname = n ;
		return ( LOG_OK ) ;
		}
	return ( LOG_NO_MATCH ) ;
	}	/*  end of 'log_mod'  */

	/*==============================================================*/
	/*			   log_extract				*/
	/*==============================================================*/

	PUBLIC char * log_extract _FL( ( pptr ) )
	    char **	pptr _EL
		{
		register char *	p ;		/*  ptr to 1st byte	*/
		register char * n ;		/*  ptr to last byte	*/
		register char	t ;		/*  temp character	*/
		register int	m ;		/*  special match char	*/

		/*------------------------------------------------------*/
		/*  Extract the next "token" in the passed text string	*/
		/*							*/
		/*  return:	char * to 1st byte of next argument	*/
		/*		(which we null-terminate)		*/
		/*			(or * to EOS)			*/
		/*		parameter points to 1st byte after	*/
		/*		argument we return, ready for next call	*/
		/*							*/
		/*  "White space" between parameters is ignored.  Comma	*/
		/*  (,) characters are no longer considered whitespace.	*/
		/*							*/
		/*  Slashes '\' are NOT translated due to DOS-specific	*/
		/*  translations which may be want these characters.	*/
		/*							*/
		/*  Double-quoted strings are supported, which let any	*/
		/*  character be contained in the string.  However,	*/
		/*  a "" is supported which represents a <NULL> string.	*/
		/*  A " character may be embedded in a string if no	*/
		/*  EOS or whitespace follows it.			*/
		/*							*/
		/*  Single-quoted strings are supported in the same	*/
		/*  fashion as double-quoted strings.			*/
		/*							*/
		/*  This code may be called by other routines which	*/
		/*  want to have input lines "parsed".			*/
		/*------------------------------------------------------*/

		for ( p = *pptr ; (isspace(*p)) && (*p != EOS) ; p++ )
			;	/*  move past "whitespace"  */

		/*  m = in quote value					*/
		/*  n = current bptr					*/
		/*  t = current character				*/

		m = -1 ;			/*  assume no beginning	*/
		n = p ;				/*  first byte of guy	*/
		if ( (*p == '"') || (*p == '\'') ) /* quote, but see if	*/
			{
			m = *p ;		/*  that's true.	*/
			n++ ;
			}
		else if ( (*p == LOG_NOCASE_CHR) || (*p == LOG_CASE_CHR) )
		    if ( (*(p+1) == '"') || (*(p+1) == '\'') )
			{
			m = *p ;
			n++ ;
			n++ ;
			}
		for ( ; (t = *n) != EOS ; n++ )
			{
			if ( (isspace(t)) && (m == -1) )
				break ;	/*  found end and not in quotes	*/

			if ( (unsigned) m == (unsigned)(Byte) t )
				{
				/*  in quotes and found 1st trailing 	*/
				/*  matching quote:  if no characters	*/
				/*  after ", then assume end of string,	*/
				/*  else keep " in string		*/

				t = *(++n) ;
				if ( (t == EOS) || (isspace(t)) )
					break ;
				}
			}

		if ( *n != EOS )
			{
			*n = EOS ;
			++n ;
			}

		*pptr = n ;			/*  update new start	*/
		return ( p ) ;
		}	/*  end of 'log_extract'  */

	/*==============================================================*/
	/*			     log_get				*/
	/*==============================================================*/

PUBLIC VOID * log_get ( VOID_PROTO )
	{
	/*--------------------------------------------------------------*/
	/*  Get the head of our currently-active logical translation	*/
	/*  chain.							*/
	/*								*/
	/*  Next rev:	return current logtran state to user in 	*/
	/*		black-box structure; should contain at least	*/
	/*		head of current log chain plus user environment	*/
	/*		processing routine pointer.  Other items may	*/
	/*		added in next release.				*/
	/*--------------------------------------------------------------*/

	return ( (VOID *) log_chain ) ;
	}	/*  end of 'log_get'  */


	/*==============================================================*/
	/*			     log_set				*/
	/*==============================================================*/

PUBLIC VOID * log_set _FL( ( newptr ) )
    VOID *	newptr	_EL
	{
	register struct LNE *	p ;

	/*--------------------------------------------------------------*/
	/*  Unconditionally set the head of our currently-active	*/
	/*  logical translation	chain to the address specified....	*/
	/*  and return original 'log_chain' value to caller.		*/
	/*								*/
	/*  Next rev:	restore current logtran state to system in 	*/
	/*		black-box structure; should contain at least	*/
	/*		head of current log chain plus user environment	*/
	/*		processing routine pointer.  Other items may	*/
	/*		added in next release.				*/
	/*--------------------------------------------------------------*/

	p	  = log_chain ;
	log_chain = (struct LNE *) newptr ;
	return ( (VOID *) p ) ;
	}	/*  end of 'log_set'  */


	/*==============================================================*/
	/*			    log_clear				*/
	/*==============================================================*/

PUBLIC VOID * log_clear ( VOID_PROTO )
	{
	register struct LNE *	p ;

	/*--------------------------------------------------------------*/
	/*  Unconditionally clear the head of our currently-active	*/
	/*  logical translation	chain, 					*/
	/*  and return original 'log_chain' value to caller.		*/
	/*								*/
	/*  Next rev:	return current logtran state to system in 	*/
	/*		black-box structure; should contain at least	*/
	/*		head of current log chain plus user environment	*/
	/*		processing routine pointer.  Other items may	*/
	/*		added in next release.				*/
	/*--------------------------------------------------------------*/

	p	  = log_chain ;
	log_chain = NULL ;
	return ( (VOID *) p ) ;
	}	/*  end of 'log_clear'  */

	/*==============================================================*/
	/*			     log_display			*/
	/*==============================================================*/

PUBLIC VOID log_display _FL( ( fp, match ) )
    FILE *      fp	_DL
    char *	match	_EL
	{
	register int		a ;
	register struct LNE *	p ;
	char *			c1 ;
	char *			c2 ;
	char *			c3 ;
	char *			c4 ;
	int			s ;

	if (fp == NULL)
		{ fp = stderr ; }

	if (log_chain == NULL)
		{
		fprintf( fp, "no logical names defined \r\n" ) ;
		fflush( fp ) ;
		return ;
		}
	if (match == NULL)
		{ fprintf( fp, "logical name list: \r\n" ) ; }

	/* get max logname string size */

	for ( s = 0, p = log_chain ; p != NULL ; p = p->fwdlink )
		{
		int	l ;
		if ((l=strlen(p->logname)) > s)
			{ s = l ; }
		}

	/* 's' = max logname size */

	if (match == NULL)
		{ match = "" ; }	/* make coding/test easier */
	for ( a = 0, p = log_chain ; p != NULL ; p = p->fwdlink )
	    if ((*match == 0) || (stricmp(p->logname,match) == 0))
		{
		String		t ;

		a++ ;
		c1 = "<unknown>" ;
		if ( LOG_IS_NAME(p) )
			{ c1 = "string" ; }
		else if ( LOG_IS_SUBSTR(p) )
			{ c1 = "substring" ; }
		else if ( LOG_IS_WILD(p) )
			{ c1 = "template" ; }
		c2 = (char*) ((LOG_IS_DEFCASE(p)) ? "default" : ((LOG_IS_CASE(p)) ? "sense  " : "insense")) ;
		c3 = (char*) ((LOG_IS_NORECURSE(p)) ? "norecurse" : "recurse  " ) ;
		c4 = (char*) ((LOG_IS_STOP(p)) ? "stop   " : "no stop" ) ;

	//###	fprintf( fp, "%3d: [%-9s %-7s %-9s %-7s] [%s] ---> [%s] \r\n",a,c1,c2,c3,c4,p->logname,p->eqvname) ;
		fprintf( fp, "%3d: [%-9s %-7s %-9s %-7s] ",a,c1,c2,c3,c4) ;
		fprintf( fp, "[%s]", p->logname ) ;
		sprintf( t, "%%-%ds ---> ", (int)(s - strlen(p->logname)) + 1 ) ;
		fprintf( fp, t, " " ) ;
		fprintf( fp, " [%s] \n", p->eqvname) ;
		}
	fflush( fp ) ;
	}	/*  end of 'log_display'  */

	/*==============================================================*/
	/*			  log_cleanup				*/
	/*==============================================================*/

PUBLIC VOID log_cleanup ( VOID_PROTO )
	{
	register struct LNE *	p ;

	/*--------------------------------------------------------------*/
	/*  Clear all of the logical name translation entries for the	*/
	/*  (current) logtran chain...use the common 'log_rmv' code	*/
	/*  to do the dirty deed for consistencies sake.		*/
	/*--------------------------------------------------------------*/

	while ( (p=log_chain) != NULL )
		{ log_rmv ( p->logname ) ; }
	}	/*  end of 'log_cleanup'  */


	/*==============================================================*/
	/*			    log_init				*/
	/*==============================================================*/

PUBLIC int log_init _FL( ( fname, clear, sense, user_env ) )
    char *      fname 	        _DL     /*  log tran file name		*/
    Boolean	clear	        _DL	/*  clear current entries?	*/
    int		sense	        _DL	/*  case sensitivity control:	*/
					/*  0 = default, 1 = sensitive,	*/
					/*  2 = insensitive		*/
    char *      (* user_env) _DEF_ARGS_( (char *) ) _EL	/*  user environment string  */
					/*  translation routine		*/
					/*  (or NULL)		*/
	{
	FILE *			f ;
	char			line [ STRING_SIZE+1 /* +1 just in case! */ ] ;
	char			orig [ STRING_SIZE+1 ] ;
	char *			log ;
	char *			eqv ;
	char *			l ;
	int             	s ;
	int			linecount ;
	int			a ;
	char *			t ;

	/*--------------------------------------------------------------*/
	/*  If we currently have active lognames and caller wants us to	*/
	/*  'clear' them all, then remove all current definitions.	*/
	/*								*/
	/*  Init our internal variables, then try to open up the passed	*/
	/*  logical name translation file.				*/
	/*								*/
	/*  If we open up the file, read and process each input		*/
	/*  line, return a final status code if a problem is found,	*/
	/*  else return LOG_OK status.  Errors automatically display	*/
	/*  error information to stderr before returning to caller.	*/
	/*								*/
	/*  return:	LOG_OK		if everything went fine		*/
	/*		LOG_NOFILE	couldn't open log file		*/
	/*		LOG_xxxxx	appropriate log error code	*/
	/*--------------------------------------------------------------*/

	if (clear)
		{ log_cleanup() ; }	/* remove current log names	*/
	s  = LOG_NO_TRANS ;		/*  assume the worst		*/
	linecount = 0 ;			/*  current line count		*/
	orig [0]  = EOS ;		/*  no error line yet		*/
	if (fname != NULL)
		{ s = LOG_NO_FILE ; }
	if (fname != NULL)
	    if ((f=fopen(fname,"r")) != NULL)
		{
		for ( s = LOG_OK ; (s == LOG_OK) ; )
			{
			if ((l = fgets(&line[0],(int)STRING_SIZE,f)) == NULL)
				{ break ; }	/*  - assume EOF - 	*/
			linecount++ ;
			a = (int) strlen( l ) ;	/* strip trailing \n	*/
			if ( (line[a-1] == '\n') || (line[a-1] == '\r') )
				{ line[ (--a) ] = EOS ; }
			strcpy( &orig[0], &line[0] ) ;	/*  save orig	*/

			if (a >= (STRING_SIZE-1))
				{ s = LOG_SIZE ; }
			else
				{
				/*  line is within our size limitations	*/

				log = log_extract( &l ) ;
				if (strchr( LOG_COMMENT_CHRS, *log ) == NULL)
					{
					/*  not a comment line - process it	*/

					eqv = log_extract( &l ) ;
					if ( sense != 0 )
						{
						/*  see if we should force   */
						/*  any case [in]sensitivity */

						/*  insert extra byte in     */
						/*  case log ptr gets extra  */
						/*  character stuffed in it  */

						strinsrt( 0, eqv, 0 ) ;
						eqv++ ;
						t = NULL ;
						if ( strchr(LOG_S_SPECIAL,*log) == NULL )
							{ t = log ; }
						else if ( strchr(LOG_S_CASE,*log) == NULL )
						    if ( strchr(LOG_S_CASE,*(log+1)) == NULL )
							{ t = log ; }
						if ( t != NULL )
							{ strinsrt( (char)( (sense == 1) ? LOG_CASE_CHR : LOG_NOCASE_CHR ), log, 0 ) ; }
						}
					s = log_def( log, eqv ) ;
					}
				}
			}
		fclose( f ) ;
		}
	if (s != LOG_OK)
		{ log_error ( fname, linecount, &orig[0], s ) ; }
	log_userenv = user_env ;	/*  user translation routine  */
	return ( s ) ;
	}	/*  end of 'log_init'  */

#ifdef	TEST_LOGTRAN

	/*==============================================================*/
	/*		      stand alone debugging code		*/
	/*==============================================================*/

/*
 *	needs WHSTRING.C
 */

PUBLIC	char * spacey		_DEF_ARGS_( ( char * ) ) ;
PUBLIC	char *	special_names	_DEF_ARGS_( ( char * ) ) ;


int	hot_level	= 1 ;
String	COBOL_name	= "TEST_PROG" ;
int	console_number	= 13 ;



typedef struct
	{
	char *  match ;		/*  text string to match on	*/
	short   kind ;		/*  type of argument		*/
	char *  address ;	/*  address of argument		*/
	}
		Name_entry ;

#define NAME_STRING( M, S )	{  M,        (short) 0, (char *)S  } ,
#define NAME_NUMBER( M, N )	{  M,        (short) 1, (char *)&N } ,
#define NAME_TERMINATOR		{  NULL, (short)-1,  NULL  }


PUBLIC Name_entry name_table [] =
	{
	NAME_NUMBER( "hot_level",	hot_level       )
	NAME_STRING( "program_name",	COBOL_name      )
	NAME_NUMBER( "console_number",	console_number  )
	NAME_TERMINATOR
	} ;


PUBLIC char * special_names _FL( ( name ) )
    char *	name	_EL
	{
	register Name_entry *   p ;
	register char *		r ;
	static char		tmp [20] ;

	r = NULL ;
	for ( p = &name_table[0] ; p->match != NULL ; p++ )
	    if ( stricmp( p->match, name ) == 0 )
		switch ( p->kind )
			{
		case 0: /*  standard string return, OK?  */
			return ( (char *)p->address ) ;

		case 1: /*  decimal number  */
			sprintf ( tmp, "%d", *(int*)p->address ) ;
			return ( (char *)tmp ) ;

		default:/*  what the hell, over?  */
			return ( NULL ) ;
			}
	return ( r ) ;
	}       /*  end of 'special_names'  */


PUBLIC char * spacey _FL( ( name ) )
    char *	name	_EL
	{
	register char * p ;

	for ( p = name ; *p != EOS ; p++ )
		if ( *p == '!' )
			*p = ' ' ;
	return ( name ) ;
	}


void check_results ( int code )
	{
	if ( code == LOG_OK )
		{
		printf ( "status is OK [LOG_OK]\n" ) ;
		}
	else
		{
		log_error( NULL, -1, NULL, code ) ;
		}
	}


String	transname, logname ;
int	sense ;

main ()
	{
	int	s ;

	printf ("logtran test routine \nnote: a '!' is a space \nLOG_LEN = %d \n",(int)LOG_LEN) ;
	for (;;)
		{
		printf ("\n-> ") ;
		switch ( getch() )
			{
		case 'A':
		case 'a':
		case 'D':
		case 'd':	/*  define a name  */
				printf ("define\n") ;
				printf ("logical name: ") ;
				scanf  ("%s",logname) ;
				printf ("translated name: ") ;
				scanf  ("%s",transname) ;
				spacey( logname ) ;
				spacey( transname ) ;
				if ( stricmp(transname,"NULL") == 0 )
					transname[0] = '\0' ;
				s = log_def(logname,transname) ;
				check_results( s ) ;
				/*
				printf ( "result: %d \n", s ) ;
				 */
				break ;

		case 'F':	/*  load new logical file  */
		case 'f':
				printf ("file\n\n") ;
				printf ("file name: ") ;
				scanf  ("%s",logname) ;
				printf ("clear current definitions? ") ;
				scanf  ("%s",transname) ;
				transname[0] = (char)toupper(transname[0]) ;
				if ( (transname[0] == 'Y') || (transname[0] == 'N') )
					{
					printf("force case sensitivity (0=no, 1=sensitive, 2=not sensitive): " ) ;
					scanf ("%i",&sense) ;
					s = log_init(logname,(Boolean)(transname[0]=='Y'), sense, special_names ) ;
					printf ( "result: %d \n", s ) ;
					}
				else
					printf ("bad response\n") ;
				break ;
		case '?':
		case '/':
		case 'H':
		case 'h':	/*  help  */
				printf ("help\n\n") ;
				printf ("\tD)efine\n\tF)ile\n\tH)elp\n\tL)ist\n\tQ)uit\n\tR)emove\n\tT)ranslate\n") ;
				break ;
		case 'L':
		case 'l':	/*  list  */
				log_display() ;
				break ;

		case 'M':
		case 'm':	/*  modify  */
				{
				printf ( "Modify \n") ;
				printf ("logical name: ") ;
				scanf  ("%s",logname) ;
				printf ("new name: ") ;
				scanf  ("%s",transname) ;
				spacey( logname ) ;
				spacey( transname ) ;
				if ( stricmp(transname,"NULL") == 0 )
					transname[0] = '\0' ;
				s = log_mod(logname,transname) ;
				check_results( s ) ;
				/*
				 * printf ( "result: %d \n", s ) ;
				 */
				}
				break ;

		case 'Q':
		case 'q':	/*  quit  */
				printf ("quit...bye y'all !\n\n") ;
				exit (0) ;
				break ;
		case 'R':
		case 'r':	/*  remove  */
				printf ("remove\n") ;
				printf ("logical name: ") ;
				scanf  ("%s",logname) ;
				spacey( logname ) ;
				s = log_rmv(logname) ;
				check_results( s ) ;
				/*
				 * printf ( "result: %d \n", s ) ;
				 */
				break ;
		case 'T':
		case 't':	/*  translate  */
				printf ("translate\n") ;
				printf ("logical name: ") ;
				scanf  ("%s",logname) ;
				spacey( logname ) ;
				s = log_tran(logname,transname) ;
				printf ("translated: [%s] \n",transname) ;
				check_results( s ) ;
				/*
				 * printf ( "result: %d \n", s ) ;
				 */
				s = log_tran(transname,transname) ;
				printf ("  2nd call: [%s] \n",transname) ;
				check_results( s ) ;
				/*
				 * printf ( "result: %d \n", s ) ;
				 */
				break ;

		case ' ':
				break ;
		default:
				printf ("?") ;
				break ;
			}
		}
	}
#endif	/*  TEST_LOGTRAN  */


/************************************************************************/
/*			  end of LOGTRAN.C				*/
/************************************************************************/
