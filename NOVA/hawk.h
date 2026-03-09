/************************************************************************/
/*									*/
/*				 H A W K . H				*/
/*									*/
/************************************************************************/
/*									*/
/*		      Copyright (C) 1998-2008  SimuLogics		*/
/*			 all rights reserved worldwide			*/
/*									*/
/*	These coded instructions,  statements and  computer programs	*/
/*	contain  unpublished proprietary  information of SimuLogics,	*/
/*	and are protected by United States of America Copyright Law.	*/
/*	They may NOT be  disclosed  to  third parties, or copied, or	*/
/*	duplicated in any form, in whole or part,  without the prior	*/
/*	written consent of SimuLogics.					*/
/*									*/
/************************************************************************/

#ifndef	_HAWK_H_

#define	_HAWK_H_


	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/

#undef	GBL_DEF
#undef	GBL_INIT


#ifdef	_HAWK_C_

#define	GBL_DEF		PUBLIC		/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _HAWK_C_  */


C_NAME_BEGIN

	/*==============================================================*/
	/*			  HAWK global variables			*/
	/*==============================================================*/

extern	Dev_def	hawkun1_dev ;		/*  Hawk unknown    - <003>	*/
extern	Dev_def	hawkun2_dev ;		/*  Hawk unknown    - <004>	*/
extern	Dev_def	hawkhyp_dev ;		/*  Hawk hyperspace - <005>	*/
extern	Dev_def	hawkwcm_dev ;		/*  Hawk WCM device - <013>	*/
extern	Dev_def	hawkdos_dev ;		/*  Hawk DOS device - <015>	*/
extern	Dev_def	hawkdsf_dev ;		/*  Hawk DSF device - <021>	*/
GBL_DEF	Boolean	hawk_enable	GBL_INIT( FALSE ) ;	/*  support subsystem?	*/


	/*==============================================================*/
	/*			  HAWK global prototypes		*/
	/*==============================================================*/

GBL_DEF	Boolean	hawk_instruction( S_word inst				) ;

C_NAME_END

#endif	/*  _HAWK_H_  */


/************************************************************************/
/*			      end of HAWK.H				*/
/************************************************************************/
