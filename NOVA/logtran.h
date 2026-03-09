/************************************************************************/
/*									*/
/*			      L O G T R A N . H				*/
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

#ifndef	_LOGTRAN_H_

#define	_LOGTRAN_H_


	/*------------------------------------------------------*/
	/*	   global system parameter definitions...	*/
	/*------------------------------------------------------*/

#define	LOG_LEN		STRING_SIZE	/*  max length of logical	*/
					/*  translation string		*/
#define	LOG_TRAN_MAX	20		/*  max number of translations	*/
					/*  done for each name before	*/
					/*  error is returned		*/

					/*  comment line start bytes:	*/
#define	LOG_COMMENT_CHRS "!;#"		/*  (! for VMS fans)		*/
					/*  (; for DG fans)		*/
					/*  (# for UNIX/XENIX fans)	*/

#define	LOG_ENV_CHR	'%'		/*  environment variable prefix	*/
#define	LOG_STR_CHR	'"'		/*  substring substitution	*/
#define	LOG_WILD_CHR	'+'		/*  wildcard substitution	*/

#define	LOG_NOCASE_CHR	'-'		/*  no case sensitivity		*/
#define	LOG_CASE_CHR	'='		/*  case sensitivity		*/
#define	LOG_NO_RECURSE	'~'		/*  inhibit recursion on match	*/
#define	LOG_STOP	'`'		/*  stop xlation after match	*/

#define	LOG_S_SPECIAL	"-=~`"		/*  string version of above	*/
#define	LOG_S_CASE	"-="		/*  case control characters	*/


	/*------------------------------------------------------*/
	/*	logical name translation global definitions	*/
	/*------------------------------------------------------*/

#define	LOG_OK		 0		/*  operation OK		*/
#define	LOG_NO_TRANS	 1		/*  no file specified		*/
#define	LOG_NO_FILE	 2		/*  file not found		*/
#define	LOG_NO_ACCESS	 3		/*  file exists, but I can't	*/
					/*  open it(!)			*/
#define	LOG_NO_MEM	 4		/*  not enough memory (init)	*/
#define	LOG_SIZE	 5		/*  bad equiv or log length	*/
#define	LOG_DUP		 6		/*  duplicate log entry		*/
#define	LOG_TOO_DEEP	 7		/*  > 20 log trans performed	*/
#define	LOG_NO_MATCH	 8		/*  no logical match found	*/


#undef	GBL_DEF
#undef	GBL_INIT

#ifdef	_LOGTRAN_C_

#define	GBL_DEF		PUBLIC		/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _LOGTRAN_C_  */


C_NAME_BEGIN

	/*==============================================================*/
	/*		        LOGTRAN global variables		*/
	/*==============================================================*/

			/*  none in this version  */


	/*==============================================================*/
	/*		 function prototype definitions...		*/
	/*==============================================================*/

GBL_DEF	VOID	log_error	_DEF_ARGS_( ( char *, int, char *, int	) ) ;
GBL_DEF	int	log_tran	_DEF_ARGS_( ( char *, char *		) ) ;
GBL_DEF	int	log_token	_DEF_ARGS_( ( char *, char *		) ) ;
GBL_DEF	int	log_def		_DEF_ARGS_( ( char *, char *		) ) ;
GBL_DEF	int	log_rmv		_DEF_ARGS_( ( char *			) ) ;
GBL_DEF	int	log_mod		_DEF_ARGS_( ( char *, char *		) ) ;
GBL_DEF	char *	log_extract	_DEF_ARGS_( ( char **			) ) ;
GBL_DEF	VOID *	log_get		_DEF_ARGS_( ( VOID_PROTO		) ) ;
GBL_DEF	VOID *	log_set		_DEF_ARGS_( ( VOID *			) ) ;
GBL_DEF	VOID *	log_clear	_DEF_ARGS_( ( VOID_PROTO		) ) ;
GBL_DEF	VOID	log_display	_DEF_ARGS_( ( FILE *, char *		) ) ;
GBL_DEF	VOID	log_cleanup	_DEF_ARGS_( ( VOID_PROTO		) ) ;
GBL_DEF	int	log_init	_DEF_ARGS_( ( char *, Boolean, int, char * (*) _DEF_ARGS_( (char *) ) ) ) ;

C_NAME_END

#endif	/*  _LOGTRAN_H_  */


/************************************************************************/
/*			   end of LOGTRAN.H				*/
/************************************************************************/
