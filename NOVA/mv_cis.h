/************************************************************************/
/*									*/
/*			       M V _ C I S . H				*/
/*									*/
/************************************************************************/
/*									*/
/*		     Copyright (C) 2002-2007  SimuLogics		*/
/*			all rights reserved worldwide			*/
/*									*/
/*	These coded instructions,  statements and  computer programs	*/
/*	contain  unpublished proprietary  information of SimuLogics,	*/
/*	and are protected by United States of America Copyright Law.	*/
/*	They may NOT be  disclosed  to  third parties, or copied, or	*/
/*	duplicated in any form, in whole or part,  without the prior	*/
/*	written consent of SimuLogics.					*/
/*									*/
/************************************************************************/

#ifndef	_CIS_H_

#define	_CIS_H_


	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/

#undef	GBL_DEF
#undef	GBL_INIT
#undef	GBL_EXTERN

#ifdef	_CIS_C_

#define	GBL_DEF		PUBLIC		/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/
#define	GBL_EXTERN( x )

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/
#define	GBL_EXTERN( x )	extern x ;

#endif	/*  _CIS_C_  */


C_NAME_BEGIN

	/*==============================================================*/
	/*			 CIS global variables			*/
	/*==============================================================*/

			/*  <none in this release>  */


	/*==============================================================*/
	/*			CIS global prototypes			*/
	/*==============================================================*/

GBL_DEF	void	cis_ldi		( int acc				) ;
GBL_DEF	void	cis_sti		( int acc				) ;
GBL_DEF	void	cis_ldix	( void					) ;
GBL_DEF	void	cis_stix	( void					) ;
GBL_DEF	void	cis_lsn		( void					) ;
GBL_DEF	void	cis_edit	( Boolean wide				) ;

GBL_DEF void	cis_wdcmp	( void					) ;
GBL_DEF void	cis_wdmov	( void					) ;
GBL_DEF void	cis_wdinc	( void					) ;
GBL_DEF void	cis_wddec	( void					) ;

C_NAME_END

#endif	/*  _CIS_H_  */


/************************************************************************/
/*				end of MV_CIS.H				*/
/************************************************************************/
