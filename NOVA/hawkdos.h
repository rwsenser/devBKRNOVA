/************************************************************************/
/*									*/
/*			      H A W K D O S . H				*/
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

#ifndef	_HAWKDOS_H_

#define	_HAWKDOS_H_


	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/

#undef	GBL_DEF
#undef	GBL_INIT


#ifdef	_HAWKDOS_C_

#define	GBL_DEF		PUBLIC		/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _HAWKDOS_C_  */


C_NAME_BEGIN

	/*==============================================================*/
	/*			HAWK DOS global variables		*/
	/*==============================================================*/

extern	Dev_def	hawkdos_dev ;		/*  Hawk DOS device - <015>	*/


	/*==============================================================*/
	/*			HAWK DOS global prototypes		*/
	/*==============================================================*/

GBL_DEF	Boolean	hawkdos_instr( S_word inst				) ;

C_NAME_END

#endif	/*  _HAWKDOS_H_  */


/************************************************************************/
/*			      end of HAWKDOS.H				*/
/************************************************************************/
