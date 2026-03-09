/************************************************************************/
/*									*/
/*				  D I O . H				*/
/*									*/
/************************************************************************/
/*									*/
/*	  Copyright (C) 2000-2024  Wild Hare Computer Systems, Inc.	*/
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

#ifndef	_DIO_H_

#define	_DIO_H_

	/*==============================================================*/
	/*			     SimH version			*/
	/*==============================================================*/

/*
**  Controlling macro:
**
**	_WH_DIO_	defined to support reGenerate hardware subsystem interface
**
**
**  Macros used by external modules:
**
**	DIO_IORST			IORST instruction
**	DIO_MSKO( mask )		MSKO instruction
**	DIO_INTA			INTA instruction
**	DIO_INSTRUCTION( inst, ac )	PIO instruction (may include skip)
**	DIO_INTEN			INTEN instruction
**	DIO_INTDS			INTDS instruction
**	DIO_ION				processor enabled  interrupts (i.e. VCT instruction, stack trap side-effects)
**	DIO_IOF				processor disabled interrupts (i.e. device hardware or map interrupt acknowledged)
**	DIO_INTR_DCHR( immediate )	check for hardware interrupts and DCH requests according to tick/tock or immediately;
**	DIO_INIT( fname )		initialize the DIO subsystem
**	DIO_TERM			terminate  the DIO subsystem
**
**
**  Notes:
**
**	this code is currently SimH-specific;
**	add DCH memory address and other data for asynch operations(?);
**	native 'int's should be at least 32-bits;
**	semicolons should be safely usable after macro routine invocations;
**	define 'WH_DIO' to compile hardware direct I/O support code;
**	requires use of 'whtypes.h' or other module defining common data types;
**	'DEVICE' data type dependent upon target environment;
*/
/*
**	dio_active now tested before major instructions
**	(dio_inta() 
*/

	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/

#undef	GBL_DEF
#undef	GBL_INIT
							/*  internal/external access  */
#ifdef	_DIO_C_

#define	GBL_DEF						/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x				/*  and initialization is done	*/

#else

#define	GBL_DEF		extern				/* globals are extern variables	*/
#define	GBL_INIT( x )					/* and no initialization exists	*/

#endif	/*  _DIO_C_  */


	/*----------------------------------------------*/
	/*		    DIO interface		*/
	/*----------------------------------------------*/

#ifdef	_WH_DIO_
					/*------------------------------*/
					/*	DIO hardware support	*/
					/*------------------------------*/

#define	DIO_IORST			if (dio_active) dio_iorst()
#define	DIO_MSKO( mask )		if (dio_active) dio_msko( mask )
#define	DIO_INTA			(dio_active) ? dio_inta() : -1
#define	DIO_INSTRUCTION( inst, ac )	if (dio_active) dio_instr( inst, ac )
#define	DIO_INTEN			if (dio_active) dio_inten(1)
#define	DIO_INTDS			if (dio_active) dio_intds(1)
#define	DIO_ION				if (dio_active) dio_inten(0)
#define	DIO_IOF				if (dio_active) dio_intds(0)
#define	DIO_INTR_DCHR( immediate )	if (dio_active) { if (immediate != 0)  \
								{ dio_intr_dch() ; } \
							else if (dio_intr_tick != 0) \
							    if ( (--dio_intr_tick) == 0 ) \
								{ \
								dio_intr_dch() ; \
								dio_intr_tick = dio_intr_tock ; /*  reset # instructions between DCH+INTR checks*/ \
								} \
							}

//### #define	DIO_INTR_DCHR( immediate )	dio_intr_dch( immediate )
#define	DIO_INIT( fname )		dio_init( fname )
#define	DIO_TERM			dio_term()

#define	EXTERN_DIO_DEV( x )		extern DEVICE dio_dev_##devcode ; 

#else
					/*------------------------------*/
					/*     no DIO hardware support	*/
					/*------------------------------*/

#define	DIO_IORST			/*  <nothing>  */
#define	DIO_MSKO( mask )		/*  <nothing>  */
#define	DIO_INTA		(-1)	/*  (-1) indicates no hardware support */
#define	DIO_INSTRUCTION( inst, ac )	/*  <nothing>  */
#define	DIO_INTEN			/*  <nothing>  */
#define	DIO_INTDS			/*  <nothing>  */
#define	DIO_ION				/*  <nothing>  */
#define	DIO_IOF				/*  <nothing>  */
#define	DIO_INTR_DCHR( immediate )	/*  <nothing>  */
#define	DIO_INIT( fname )	(0)	/*  (0) indicates no hardware support - good return though */
#define	DIO_TERM			/*  <nothing>  */

#define	EXTERN_DIO_DEV( x )		/*  <nothing>  */

#endif	/*  _WH_DIO_  */



C_NAME_BEGIN

	/*==============================================================*/
	/*			  DIO global variables			*/
	/*==============================================================*/

EXTERN_DIO_DEV( 00 )	EXTERN_DIO_DEV( 01 )	EXTERN_DIO_DEV( 02 )	EXTERN_DIO_DEV( 03 )	EXTERN_DIO_DEV( 04 )
EXTERN_DIO_DEV( 05 )	EXTERN_DIO_DEV( 06 )	EXTERN_DIO_DEV( 07 )	EXTERN_DIO_DEV( 10 )	EXTERN_DIO_DEV( 11 )
EXTERN_DIO_DEV( 12 )	EXTERN_DIO_DEV( 13 )	EXTERN_DIO_DEV( 14 )	EXTERN_DIO_DEV( 15 )	EXTERN_DIO_DEV( 16 )
EXTERN_DIO_DEV( 17 )	EXTERN_DIO_DEV( 20 )	EXTERN_DIO_DEV( 21 )	EXTERN_DIO_DEV( 22 )	EXTERN_DIO_DEV( 23 )
EXTERN_DIO_DEV( 24 )	EXTERN_DIO_DEV( 25 )	EXTERN_DIO_DEV( 26 )	EXTERN_DIO_DEV( 27 )	EXTERN_DIO_DEV( 30 )
EXTERN_DIO_DEV( 31 )	EXTERN_DIO_DEV( 32 )	EXTERN_DIO_DEV( 33 )	EXTERN_DIO_DEV( 34 )	EXTERN_DIO_DEV( 35 )
EXTERN_DIO_DEV( 36 )	EXTERN_DIO_DEV( 37 )	EXTERN_DIO_DEV( 40 )	EXTERN_DIO_DEV( 41 )	EXTERN_DIO_DEV( 42 )
EXTERN_DIO_DEV( 43 )	EXTERN_DIO_DEV( 44 )	EXTERN_DIO_DEV( 45 )	EXTERN_DIO_DEV( 46 )	EXTERN_DIO_DEV( 47 )
EXTERN_DIO_DEV( 50 )	EXTERN_DIO_DEV( 51 )	EXTERN_DIO_DEV( 52 )	EXTERN_DIO_DEV( 53 )	EXTERN_DIO_DEV( 54 )
EXTERN_DIO_DEV( 55 )	EXTERN_DIO_DEV( 56 )	EXTERN_DIO_DEV( 57 )	EXTERN_DIO_DEV( 60 )	EXTERN_DIO_DEV( 61 )
EXTERN_DIO_DEV( 62 )	EXTERN_DIO_DEV( 63 )	EXTERN_DIO_DEV( 64 )	EXTERN_DIO_DEV( 65 )	EXTERN_DIO_DEV( 66 )
EXTERN_DIO_DEV( 67 )	EXTERN_DIO_DEV( 70 )	EXTERN_DIO_DEV( 71 )	EXTERN_DIO_DEV( 72 )	EXTERN_DIO_DEV( 73 )
EXTERN_DIO_DEV( 74 )	EXTERN_DIO_DEV( 75 )	EXTERN_DIO_DEV( 76 )	EXTERN_DIO_DEV( 77 )

GBL_DEF	int32	dio_active	GBL_INIT(  0 ) ;
GBL_DEF	int32	dio_intr_tick	GBL_INIT( 10 ) ;
GBL_DEF	int32	dio_intr_tock	GBL_INIT( 10 ) ;
GBL_DEF	int32	dio_DCHchk	GBL_INIT(  1 ) ;
GBL_DEF	int32	dio_IntrCnt	GBL_INIT(  0 ) ;
GBL_DEF	int32	dio_spuriousCnt	GBL_INIT(  0 ) ;
GBL_DEF	int32	dio_DCHinCnt	GBL_INIT(  0 ) ;
GBL_DEF	int32	dio_DCHoutCnt	GBL_INIT(  0 ) ;
GBL_DEF	int32	dio_DCHlmapCnt	GBL_INIT(  0 ) ;


	/*==============================================================*/
	/*			  DIO global prototypes			*/
	/*==============================================================*/

GBL_DEF	int	dio_iorst	( void					) ;
GBL_DEF	int	dio_msko	( int datum				) ;
GBL_DEF	int	dio_inta	( void					) ;
GBL_DEF	void	dio_inten	( int which				) ;		
GBL_DEF	void	dio_intds	( int which				) ;		
GBL_DEF	int32	dio_instr	( DEVICE * devp, int32 pulse, int32 code, int32 AC ) ;
GBL_DEF	int32	dio_skp		( DEVICE * devp				) ;
GBL_DEF	int	dio_intr_dch	( void					) ;
GBL_DEF	int	dio_init	( char * fname				) ;
GBL_DEF	int	dio_term	( void					) ;

C_NAME_END


#endif	/*  _DIO_H_  */


/************************************************************************/
/*				end of DIO.H				*/
/************************************************************************/
