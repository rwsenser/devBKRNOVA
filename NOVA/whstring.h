/************************************************************************/
/*									*/
/*			     W H S T R I N G . H			*/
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

#ifndef	_WHSTRING_H_

#define	_WHSTRING_H_

/*
compiler internal environment macros assumed

	_WIN32		MS Windows environment
		else	modern UNIX/Linux environment

	controlling '#ifdef' parameters externally defined:

		DO_STRSTR
		DO_STRICMP
		DO_STRNICMP
		DO_STRUPR
		DO_STRLWR
		DO_STRNCPY
		DO_STRDUP
		DO_STRERROR
		DO_MEMMOVE
 */

		/*--------------------------------------*/
		/*  parameter substitution table entry	*/
		/*--------------------------------------*/
typedef struct
	{
	char	match ;			/*  parameter character		*/
	char *	substitute ;		/*  string to substitute	*/
	}    strptable ;


#if	defined(WIN32) || defined(_WIN32)
							/*----------------------*/
							/*        Windows	*/
							/*----------------------*/
typedef	unsigned __int64	whsUint64 ;		/*  (MSC compiler)	*/
typedef	         __int64	whsInt64 ;

#else
							/*----------------------*/
							/*	   U*IX		*/
							/*----------------------*/
typedef	unsigned long long	whsUint64 ;		/*  (GCC compiler?)	*/
typedef	         long long	whsInt64 ;

#define	DO_STRICMP
#define	DO_STRNICMP
#define	DO_STRUPR
#define	DO_STRLWR

#endif	/*  WIN32 || _WIN32  */

#ifndef	CONST
#define	CONST		const
#endif

#ifndef	FALSE
#define	FALSE		0
#endif

#ifndef	TRUE
#define	TRUE		(! FALSE)
#endif

#ifndef	STRING_SIZE
#define	STRING_SIZE	2000
#endif


	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/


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

#ifdef	_WHSTRING_C_

#define	GBL_DEF				/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _WHSTRING_C_  */


C_NAME_BEGIN

	/*==============================================================*/
	/*		     WHSTRING global prototypes			*/
	/*==============================================================*/

#ifdef	DO_STRSTR
GBL_DEF	char *	strstr		( CONST char *, CONST char *		) ;
#endif
#ifdef	DO_STRICMP
GBL_DEF	int stricmp		( CONST char *, CONST char *		) ;
#endif
#ifdef	DO_STRNICMP
GBL_DEF	int strnicmp		( CONST char *, CONST char *, size_t	) ;
#endif
#ifdef	DO_STRUPR
GBL_DEF	char * strupr		( char *				) ;
#endif
#ifdef	DO_STRLWR
GBL_DEF	char * strlwr		( char *				) ;
#endif
#ifdef	DO_STRNCPY
GBL_DEF	char * strncpy		( char *, CONST char *, size_t		) ;
#endif
#ifdef	DO_STRDUP
GBL_DEF	char * strdup		( CONST char *				) ;
#endif
#ifdef	DO_STRERROR
GBL_DEF	char * strerror		( CONST int				) ;
#endif
#ifdef	DO_MEMMOVE
GBL_DEF	void * memmove		( void *, CONST void *, size_t		) ;
#endif
GBL_DEF	char *	strexpand	( char *, char *			) ;
GBL_DEF	char *	strechr		( CONST char *, int			) ;
GBL_DEF	char *	strlchr		( CONST char *, int, CONST char	*	) ;
GBL_DEF	char *	strachr		( char *, char *			) ;
GBL_DEF	char *	strnachr	( char *, char *			) ;
GBL_DEF	int	strindex	( char, char * 				) ;
GBL_DEF	char *	strinsrt	( char, char *, int 			) ;
GBL_DEF	char *	stristr		( CONST char *, CONST char *		) ;
GBL_DEF	char *	strsinsrt	( char *, char *, int			) ;
GBL_DEF	char *	strdel		( char *, int, int			) ;
GBL_DEF	char *	stredel		( char *, char				) ;
GBL_DEF	char *	strrplc		( char *, char, char			) ;
GBL_DEF	int	strislwr	( char *				) ;
GBL_DEF	int	strempty	( char *				) ;
GBL_DEF	int	strisinteger	( char *				) ;
GBL_DEF	char *	strclean	( char *				) ;
GBL_DEF	char *	strquote	( char *				) ;
GBL_DEF	char *	strparam	( char *, char *, char, strptable *	) ;
GBL_DEF	char *	strliteral	( char *, char *			) ;
GBL_DEF	char *	strlword	( unsigned long				) ;
GBL_DEF	char *	uint64str	( whsUint64 arg, int comma_kar		) ;
GBL_DEF	char *	uint64strs	( whsUint64 arg, int comma_kar, char *, int ) ;
GBL_DEF	int	atoi64		( char * str, whsUint64 * value		) ;
GBL_DEF	char *	strnumber	( char *, int *				) ;
GBL_DEF	int	strlookup	( char *, char **			) ;
GBL_DEF	int	strilookup	( char *, char **			) ;
GBL_DEF	int	strdate		( char * str, int * monthp, int * dayp, int * yearp ) ;
GBL_DEF	char *	strdelsuffix	( char *, char *			) ;
GBL_DEF	char *	strdelisuffix	( char *, char *			) ;
GBL_DEF	char *	straddsuffix	( char *, char *			) ;
GBL_DEF	char *	strrmv		( char *, char				) ;
GBL_DEF	char *	strsrch		( char *, char *			) ;
GBL_DEF	char *	strisrch	( char *, char *			) ;
GBL_DEF	int	strtmatch 	( char *, char *, int			) ;
GBL_DEF	char *	strprint	( char * buff, char * str		) ;
GBL_DEF	int	strenv		( char *, char *			) ;

C_NAME_END

#endif	/*  _WHSTRING_H_  */


/************************************************************************/
/*			     end of WHSTRING.H				*/
/************************************************************************/
