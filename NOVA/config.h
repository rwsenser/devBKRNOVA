/************************************************************************/
/*									*/
/*			       C O N F I G . H				*/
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


#ifndef	_CONFIG_H_

#define	_CONFIG_H_

	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/

#ifndef	C_NAME_BEGIN
							/*  namespace  */
#ifdef	__cplusplus
#define	C_NAME_BEGIN	extern "C" {    		/*  inhibit C++ name mangling  */
#define	C_NAME_END		   }
#else
#define	C_NAME_BEGIN
#define	C_NAME_END
#endif	/*  __cplusplus  */

#endif	/*  C_NAME_BEGIN  */


#undef	GBL_DEF
#undef	GBL_INIT
							/*  internal/external access  */
#ifdef	_CONFIG_C_

#define	GBL_DEF						/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x				/*  and initialization is done	*/

#else

#define	GBL_DEF		extern				/* globals are extern variables	*/
#define	GBL_INIT( x )					/* and no initialization exists	*/

#endif	/*  _CONFIG_C_  */


	/*--------------------------------------------------------------*/
	/*			CONFIG data types			*/
	/*--------------------------------------------------------------*/

#ifndef	FALSE
#define	FALSE		(  0)
#define	TRUE		(! 0)
#endif


		/*--------------------------------------*/
		/*	       cfgStatusCodes		*/
		/*--------------------------------------*/
static enum
	{
	  CFG_S_GOOD		= 0	/*  good event status		*/
	, CFG_S_BAD_OPEN		/*  file open error		*/
	, CFG_S_BAD_ARG			/*  no item specified		*/
	, CFG_S_NO_SECTION		/*  section not found		*/
	, CFG_S_NO_ITEM			/*  item    not found		*/
	, CFG_S_BAD_SECTION		/*  bad section format		*/
	, CFG_S_BAD_ITEM		/*  bad item    format		*/
	, CFG_S_BAD_DEF			/*  bad item definition		*/
	, CFG_S_NOT_FOUND		/*  item / section not found	*/
	, CFG_S_NO_REQUIRED		/*  required item not found	*/
	, CFG_S_INTERNAL_ERR		/*  internal subsystem error	*/
					/*  or inconsistency		*/
	}  cfgStatusCodes ;


		/*--------------------------------------*/
		/*	          CfgEntry		*/
		/*--------------------------------------*/

typedef struct
	{
	int		cfgType ;	/*  entry type (CFG_T_xxx)	*/
	char *		cfgName  ;	/*  text name			*/
	void *		cfgPtr ;	/*  ptr to target datum		*/
	int		cfgFlags ;	/*  entry attributes & flags	*/
	void *		cfgDefault ;	/*  ptr to default value	*/
					/*  (next rev?)			*/
	}    CfgEntry ;


		/*--------------------------------------*/
		/*	        cfgTypeCodes		*/
		/*--------------------------------------*/

static enum
	{
	  CFG_T_SECTION		= 1	/*  section name [default]	*/
	, CFG_T_BOOLEAN			/*  boolean			*/
	, CFG_T_INT			/*  integer			*/
	, CFG_T_STRING			/*  string			*/
	, CFG_T_STRPTR			/*  [malloc'ed] string		*/
	}  cfgTypeCodes ;


		/*--------------------------------------*/
		/*	       cfgOptionCodes		*/
		/*--------------------------------------*/

#define	CFG_O_REQUIRED		0x0000	/*  required is default this rev*/
#define	CFG_O_OPTIONAL		0x0040	/*  optional parameter		*/
#define	CFG_O_NO_DEFAULT	0x0020	/*  do not use default value	*/
#define	CFG_O_UNASSIGNED	0x0010	/*  unassigned keyword (no '=')	*/


		/*------------------------------------------------------*/
		/*  Static configuration table macro definitions...	*/
		/*------------------------------------------------------*/

		/*  (Ignore the default value for now)  */

#define	CFG_TABLE_BEGIN			{

#define	CFG_SECTION( s  )		{ CFG_T_SECTION	,    s,           NULL, -1, NULL },

#define	CFG_BOOLEAN( s, v, f )		{ CFG_T_BOOLEAN	,    s,    (void *) &v,  f, NULL },
#define	CFG_INTEGER( s, v, f )		{ CFG_T_INT	,    s,    (void *) &v,  f, NULL },
#define	CFG_STRING(  s, v, f )		{ CFG_T_STRING	,    s,    (void *) &v,  f, NULL },
#define	CFG_STRPTR(  s, v, f )		{ CFG_T_STRPTR	,    s,    (void *) &v,  f, NULL },

#define	CFG_TABLE_END			{ -1		, NULL,           NULL, -1, NULL } } ;


		/*------------------------------------------------------*/
		/*  Dynamic configuration lookups macro definitions...	*/
		/*------------------------------------------------------*/

		/*  (Ignore the options and default value for now)  */

#define	CFG_D_FILENAME(	f )		__cfg_fname	= f ;
#define	CFG_D_SECTION( section )	__cfg_section	= section ;

#define	CFG_D_INTEGER( I, V, O )	if ( 1 /* ! __cfg_error */ )		\
						{				\
						__cfg_result = cfg_getInteger( __cfg_fname, __cfg_section, I, &__cfg_integer ) ;  \
						if ( CFG_D_GOOD )				{  V = __cfg_integer ; }	\
						else if ( __cfg_result != CFG_S_NO_ITEM )	{ __cfg_error = 1 ; }		\
						}

#define	CFG_D_BOOLEAN( I, V, O )	if ( 1 /* ! __cfg_error */ )		\
						{				\
						__cfg_result = cfg_getBoolean( __cfg_fname, __cfg_section, I, &__cfg_integer, FALSE ) ;  \
						if ( CFG_D_GOOD )				{  V = __cfg_integer ; }	\
						else if ( __cfg_result != CFG_S_NO_ITEM )	{ __cfg_error = 1 ; }		\
						}

#define	CFG_D_STRING( I, V, O )		if ( 1 /* ! __cfg_error */ )		\
						{				\
						__cfg_result = cfg_getString( __cfg_fname, __cfg_section, I, V, (sizeof(V)-1) ) ;  \
						if ( CFG_D_GOOD )				{  }			\
						else if ( __cfg_result != CFG_S_NO_ITEM )	{ __cfg_error = 1 ; }	\
						}

#define	CFG_D_GOOD			(CFG_S_GOOD == __cfg_result) /* good result? */

#define	CFG_D_BEGIN			{	/*  start of dynamic configuration  */	\
					int	__cfg_integer ;				\
					int	__cfg_result ;				\
					int	__cfg_error	= 0 ;			\
					char *	__cfg_fname	= NULL ;		\
					char *	__cfg_section	= NULL ;		\
					__cfg_integer ;	/* (keep compiler quiet) */	\
					__cfg_result = cfg_init() ;

#define	CFG_D_END			cfg_term() ;					\
					}	/*  end of dynamic configuration */

#define	CFG_D_ERRORTXT( msg )		__cfg_error = 1 ; // set config error text 


C_NAME_BEGIN

	/*==============================================================*/
	/*			CONFIG global variables			*/
	/*==============================================================*/

				/*  <none>  */

	/*==============================================================*/
	/*			CONFIG global prototypes		*/
	/*==============================================================*/

GBL_DEF	int	cfg_radix	( int radix				) ;
GBL_DEF	char *	cfg_errorStr	( int code				) ;
GBL_DEF	int	cfg_lastError	( void					) ;
GBL_DEF	int	cfg_integer	( char ** sptr, long * value		) ;
GBL_DEF	int	cfg_getBoolean	( char * fname, char * section, char * item, int  * valuep, int defValue ) ;
GBL_DEF	int	cfg_getInteger	( char * fname, char * section, char * item, int  * valuep ) ;
GBL_DEF	int	cfg_getString	( char * fname, char * section, char * item, char * buffptr, int buffsz ) ;
GBL_DEF	int	cfg_getLine	( char * fname, char * section, int lineNum, char * buffptr, int buffsz ) ;
GBL_DEF	int	cfg_process	( char * fname, CfgEntry * table	) ;
GBL_DEF	int	cfg_display	( char * fname, CfgEntry * table, FILE * logfp ) ;
GBL_DEF	char *	cfg_logfile	( char * logname			) ;

GBL_DEF	int	cfg_term	( void					) ;
GBL_DEF	int	cfg_init	( void					) ;

C_NAME_END

#endif	/*  _CONFIG_H_  */


/************************************************************************/
/*				end of CONFIG.H				*/
/************************************************************************/
