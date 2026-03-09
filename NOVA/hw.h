/************************************************************************/
/*									*/
/*				   H W . H				*/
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

/************************************************************************/


#ifndef	_HW_H_

#define	_HW_H_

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
#ifdef	_HW_C_

#define	GBL_DEF						/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x				/*  and initialization is done	*/

#else

#define	GBL_DEF		extern				/* globals are extern variables	*/
#define	GBL_INIT( x )					/* and no initialization exists	*/

#endif	/*  _HW_C_  */


	/*--------------------------------------------------------------*/
	/*			   HW data types			*/
	/*--------------------------------------------------------------*/

#ifdef	_WIN32

		/*------------------------------------------------------*/
		/*			   Windows			*/
		/*------------------------------------------------------*/

typedef		short		int16 ;			/* 16-bit integer */
typedef		int		int32 ;			/* 32-bit integer */
typedef		__int64		int64 ;			/* 64-bit integer */

typedef	unsigned short		uint16 ;		/* 16-bit unsigned integer */
typedef	unsigned int		uint32 ;		/* 32-bit unsigned integer */
typedef	unsigned __int64	uint64 ;		/* 64-bit unsigned integer */

#elif	__linux__

		/*------------------------------------------------------*/
		/*			   Linux			*/
		/*------------------------------------------------------*/

typedef		short		int16 ;			/* 16-bit integer */
typedef		int		int32 ;			/* 32-bit integer */
typedef		long long	int64 ;			/* 64-bit integer */

typedef	unsigned short		uint16 ;		/* 16-bit unsigned integer */
typedef	unsigned int		uint32 ;		/* 32-bit unsigned integer */
typedef	unsigned long long	uint64 ;		/* 64-bit unsigned integer */

#else
	[HW ERROR: _WIN32 or __linux__ not defined]	/* a modicum of self-protection */
#endif	/*  _WIN32  */


		/*----------------------------------------------*/
		/* 	     'hw_options' properties		*/
		/*----------------------------------------------*/

#define	HW_O_INIT		(1u <<  0)		/* hw_init()/hw_term() calls		*/
#define	HW_O_ERRORS	 	(1u <<  1)		/* display error messages		*/
#define	HW_O_DATA	 	(1u <<  2)		/* display P1 data written, P2 data read */
#define	HW_O_FILE_IO		(1u <<  3)		/* low-level USB/file I/O communications */
#define	HW_O_SIGS		(1u <<  4)		/* trace RAW mode signals with HWT_DATA  */
#define	HW_O_AUTOREPLY		(1u <<  5)		/* USB-specific configuration features...*/
#define	HW_O_REQREPLY		(1u <<  6)
#define	HW_O_OPTREPLY		(1u <<  7)
#define	HW_O_INITSYNC		(1u <<  8)		/* synchronize USB with board on open	*/
#define	HW_O_P2INVERT		(1u <<  9)		/* invert (complement) P2 results	*/
#define	HW_O_P2MASK		(1u << 10)		/* P2 mask				*/

#define	HW_O_ALWAYS		(-1)			/* always print message */


		/*----------------------------------------------*/
		/* 	      HW stats and last source		*/
		/*----------------------------------------------*/

#define	HW_W_P1			(       0)		/* P1 (data to   reGenerate) */
#define	HW_W_P2			(~HW_W_P1)		/* P2 (data from reGenerate) */



	/*----------------------------------------------*/
	/*	      RAW mode bit definitions		*/
	/*----------------------------------------------*/

#define	R_MODE		( 0u << 30)			/* RAW mode indicator */

#define	R_NONE		(R_MODE | ( 0u << 22))

#define	R_LED1		(R_MODE | ( 1u << 23))
#define	R_LED2		(R_MODE | ( 1u << 22))

#define	R_DATIA		(R_MODE | ( 1u << 24))
#define	R_DATOA		(R_MODE | ( 2u << 24))
#define	R_DATIB		(R_MODE | ( 3u << 24))
#define	R_DATOB		(R_MODE | ( 4u << 24))
#define	R_DATIC		(R_MODE | ( 5u << 24))
#define	R_DATOC		(R_MODE | ( 6u << 24))
#define	R_STRT		(R_MODE | ( 7u << 24))
#define	R_CLR		(R_MODE | ( 8u << 24))
#define	R_IOPLS		(R_MODE | ( 9u << 24))

#define	R_IORST		(R_MODE | (10u << 24))
#define	R_MSKO		(R_MODE | (11u << 24))
#define	R_INTA		(R_MODE | (12u << 24))

#define	R_DCHI		(R_MODE | (13u << 24))
#define	R_DCHO		(R_MODE | (14u << 24))
#define	R_OVFLO		(R_MODE | (15u << 24))

#define	R_DCHA		(R_MODE | ( 1u << 28))
#define	R_RQENB		(R_MODE | ( 1u << 29))

#define	R_SIG_MASK	(15u << 24)			// mask of RAW mode I/O signals


	/*----------------------------------------------*/
	/*	      PIO mode bit definitions		*/
	/*----------------------------------------------*/

#define	P_MODE		( 1u << 30)			/* PIO [smart] mode indicator */

#define	P_IO		( 0u << 29)			/* PIO I/O instruction */
#define	P_CMD		( 1u << 29)			/* PIO mode command (not I/O instruction) */


#define	P_NIO		(P_MODE | P_IO | (0u << 26))
#define	P_DIA		(P_MODE | P_IO | (1u << 26))
#define	P_DOA		(P_MODE | P_IO | (2u << 26))
#define	P_DIB		(P_MODE | P_IO | (3u << 26))
#define	P_DOB		(P_MODE | P_IO | (4u << 26))
#define	P_DIC		(P_MODE | P_IO | (5u << 26))
#define	P_DOC		(P_MODE | P_IO | (6u << 26))
  #define	P_STRT	(1u << 24)
  #define	P_CLR	(2u << 24)
  #define	P_IOPLS	(3u << 24)
#define	P_SKP		(P_MODE | P_IO | (7u << 26))
  #define	P_BN	(0u << 24)
  #define	P_BZ	(1u << 24)
  #define	P_DN	(3u << 24)
  #define	P_DZ	(3u << 24)

#define	P_GET		(P_MODE | P_CMD | (0 << 24))
#define	P_SET		(P_MODE | P_CMD | (1 << 24))

#define	P_DCH_PRE	(P_MODE | P_CMD | (2 << 24))
#define	P_DCH_POST	(P_MODE | P_CMD | (3 << 24))

#define	P_BAD_CMD	(P_MODE | P_CMD | (4 << 24))	/* for testing */

#define	P_MODE_MASK	(~0x00FFFFFF)

	/* convenience defines */

#define P_IORST		(P_DIC | (077 << 16))
#define P_MSKO		(P_DOB | (077 << 16))
#define P_INTA		(P_DIB | (077 << 16))
#define	P_GET_STATUS	P_GET				/* get current INTR and DCHR status */
#define	P_GET_REV	P_GET				/* get PIO mode firmware revision (item 0) */



	/*----------------------------------------------*/
	/*	      P2 status bit definitions		*/
	/*----------------------------------------------*/

#define	P2_DONE		(1u << 31)
#define	P2_RES		(1u << 30)
#define	P2_XMAP		(1u << 29)
#define	P2_HSDCH	(1u << 28)
#define	P2_INTR		(1u << 27)
#define	P2_DCHR		(1u << 26)
#define	P2_DCHM0	(1u << 25)
#define	P2_DCHM1	(1u << 24)
#define	P2_SELB		(1u << 23)
#define	P2_SELD		(1u << 22)



C_NAME_BEGIN

	/*==============================================================*/
	/*			 HW global variables			*/
	/*==============================================================*/

				/*  <none>  */

	/*==============================================================*/
	/*			HW global prototypes			*/
	/*==============================================================*/

GBL_DEF	int	hw_init		( char * fname, FILE * log_fp		) ;
GBL_DEF	int	hw_term		( void					) ;
GBL_DEF	int	hw_options	( int new_options			) ;
GBL_DEF	char *	hw_options_str	( int options, char * buffr, int buffsz	) ;
GBL_DEF	uint64	hw_stats	( int which				) ;
GBL_DEF	uint32	hw_last		( int which				) ;
GBL_DEF	int	hw_p1_write	( uint32   datum			) ;
GBL_DEF	int	hw_p2_read	( uint32 * datum			) ;

C_NAME_END


#endif	/*  _REGEN_H_  */


/************************************************************************/
/*				end of HW.H				*/
/************************************************************************/
