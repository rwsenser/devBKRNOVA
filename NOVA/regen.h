/************************************************************************/
/*									*/
/*				R E G E N . H				*/
/*									*/
/************************************************************************/
/*									*/
/*	  Copyright (C) 2005-2022  Wild Hare Computer Systems, Inc.	*/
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


#ifndef	_REGEN_H_

#define	_REGEN_H_

	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/

#ifndef	C_NAME_BEGIN
							/* namespace  */
#ifdef	__cplusplus
#define	C_NAME_BEGIN	extern "C" {    		/* inhibit C++ name mangling  */
#define	C_NAME_END		   }
#else
#define	C_NAME_BEGIN
#define	C_NAME_END
#endif	/*  __cplusplus  */

#endif	/*  C_NAME_BEGIN  */


#undef	GBL_DEF
#undef	GBL_INIT
							/* internal/external access  */
#ifdef	_REGEN_C_

#define	GBL_DEF						/* globals are real variables,	*/
#define	GBL_INIT( x )	= x				/* and initialization is done	*/

#else

#define	GBL_DEF		extern				/* globals are extern variables	*/
#define	GBL_INIT( x )					/* and no initialization exists	*/

#endif	/*  _REGEN_C_  */


		/*----------------------------------------------*/
		/* common P2 status bits for RAW and PIO modes	*/
		/* (must match reGenerate rev B.2 or later)	*/
		/*----------------------------------------------*/

#define	REGEN_S_BUSY		0x80000000		/* 31 returned reGen status	*/
#define	REGEN_S_DONE		0x40000000		/* 30 */
#define	REGEN_S_XMAPSEL		0x20000000		/* 29 returned DG signals	*/
#define	REGEN_S_HSDCH		0x10000000		/* 28 */
#define	REGEN_S_INTR		0x08000000		/* 27 */						
#define	REGEN_S_DCHR		0x04000000		/* 26 */						
#define	REGEN_S_DCHM0		0x02000000		/* 25 */						
#define	REGEN_S_DCHM1		0x01000000		/* 24 */						

#define	REGEN_S_SELB		0x00800000		/* 23 DG SELB & SELD are part	*/
#define	REGEN_S_SELD		0x00400000		/* 22 of device select byte	*/
#define	REGEN_S_DS0		0x00200000		/* 21 DS0 (for MV DCH code use)	*/

#define	REGEN_S_DS_MASK		0x003F0000		/* 21-16 Device Select bus mask	*/
#define	REGEN_S_DATA_MASK	0x0000FFFF		/* 15- 0 Data bus mask		*/


		/*----------------------------------------------*/
		/*	P1 command bits for RAW and PIO modes	*/
		/*----------------------------------------------*/

#define	REGEN_S_LED1		0x00800000		/* user LED 1		*/
#define	REGEN_S_LED2		0x00400000		/* user LED 2		*/


		/*----------------------------------------------*/
		/*	regenStatus	reGen status codes	*/
		/*----------------------------------------------*/

static enum
	{
	  REGEN_S_CONFIG	= 0x0100		/* internal REGEN config error	*/
							/* (int's smaller than 32 bits	*/
							/*  or void *'s != address sz)	*/
	, REGEN_S_LOG_ERR				/* error opening/writing log	*/
	, REGEN_S_CFG_ERR				/* no config file/access/data	*/
	, REGEN_S_CFG_OPT				/* bad configuration option	*/
	, REGEN_S_BAD_DEF				/* bad signal step definition	*/
	, REGEN_S_BAD_HW				/* hardware init error		*/
	, REGEN_S_TIMEOUT				/* hardware timeout error	*/
	, REGEN_S_ALREADY				/* regen already initialized	*/
	}    regenStatus ;


		/*----------------------------------------------*/
		/*	regenDCHmode	major DCH functions	*/
		/*----------------------------------------------*/

static enum
	{
	  REGEN_DCH_INPUT	= 0			/* input				*/
	, REGEN_DCH_OUTPUT				/* output				*/
	, REGEN_DCH_INC					/* increment  (Nova,12xx/800/SuperNova)	*/
	, REGEN_DCH_ADD					/* add to mem (Nova,12xx/800/SuperNova)	*/
	, REGEN_DCH_LMAP				/* load map   (MV only)			*/
	, REGEN_DCH_RMW					/* (secret MV read/modify/write -	*/
							/*  not yet supported)			*/
	}    regenDCHmode ;


		/*----------------------------------------------*/
		/*	regenCallbacks	callback functions	*/
		/*----------------------------------------------*/
static enum
	{
	  REGEN_CB_DCH_READ	= 1			/* low-level DCH read  routine		*/
	, REGEN_CB_DCH_WRITE				/* low-level DCH write routine 		*/
	, REGEN_CB_DCH_LMAP				/* low-level DCH load DCH map routine	*/
	, REGEN_CB_DCH_DONE				/* low-level 'DCH is done' routine	*/
	}    regenCallbacks ;


		/*----------------------------------------------*/
		/* 	'regen_options' debug/trace options	*/
		/*----------------------------------------------*/

#define	REGEN_T_DEBUG_INIT	(1u << 0)	
#define	REGEN_T_DEBUG_MICRO	(1u << 1)		/* single-step through uCode		*/
#define	REGEN_T_DEBUG_DCH	(1u << 2)		/* trace DCH read/write ops		*/
#define	REGEN_T_PAUSE		(1u << 3)		/* pause between each micro-instruction */
#define	REGEN_T_TRACE_HW	(1u << 4)		/* trace low-level 'hw_xxx'		*/
#define	REGEN_T_DCH_TRACE	(1u << 5)		/* trace DCH operations			*/ 
#define	REGEN_T_ALWAYS		(-1)			/* always print message			*/



C_NAME_BEGIN

	/*==============================================================*/
	/*			 REGEN global variables			*/
	/*==============================================================*/

GBL_DEF	int	regen_threaded	GBL_INIT(     0 ) ;	/* multi-thread	support?*/
GBL_DEF	int	regen_thrdintr	GBL_INIT(     0 ) ;	/* thread's INTR value	*/


	/*==============================================================*/
	/*			REGEN global prototypes			*/
	/*==============================================================*/

GBL_DEF	int	regen_inta	( void					) ;
GBL_DEF	int	regen_iorst	( void					) ;
GBL_DEF	int	regen_msko	( int datum				) ;
GBL_DEF	int	regen_instruction( int instr, int datum			) ;
GBL_DEF	int	regen_intds	( void					) ;
GBL_DEF	int	regen_inten	( void					) ;
GBL_DEF	int	regen_intr_dch	( int count				) ;
GBL_DEF	void *	regen_setCallback( int which, void * routine		) ;
GBL_DEF	char *	regen_errorStr	( int code				) ;
GBL_DEF	int	regen_lastError	( void					) ;
GBL_DEF	int	regen_options	( int new_options			) ;
GBL_DEF	int	regen_init	( char * fileName			) ;
GBL_DEF	int	regen_term	( void					) ;

GBL_DEF	int	regen_delay	( int count				) ;

C_NAME_END


#endif	/*  _REGEN_H_  */


/************************************************************************/
/*				end of REGEN.H				*/
/************************************************************************/
