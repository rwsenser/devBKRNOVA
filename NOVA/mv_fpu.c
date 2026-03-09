/************************************************************************/
/*									*/
/*			       M V _ F P U . C				*/
/*									*/
/************************************************************************/
/*									*/
/*		     Copyright (C) 1996-2006  SimuLogics		*/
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

#define	_MV_FPU_C_

#include "nova_defs.h"
#include "mv_cpu.h"
#include "mv_fpu.h"
//%%% #include "map.h"

#include <math.h>


/*		"Official" DG Floating Point Format Info

	"True Zero":	mantissa is all zeros
	decimal range:	5.4E-78 to 7.2E+75
	exponent:	"excess 64(10)" format - i.e. exponent of 0 = 64(10)
			7 binary bits, 2 hex digits
	mantissa:	single precision: 24 bits,  6 hex digits,
			double precision: 56 bits, 14 hex digits

	original DG FPU operation (documented):
			Eclipse:	4 bit guard digit (1 hex digit)
			Nova:		8 bit guard digit (2 hex digits)


	---------------------------------------------------------------

	Data General floating point implementation is different between various systems,
	but may be categorized into one of four main groups:

					Nova	    Nova 4	Eclipse (S/120)    MV (preliminary)
					------	    -------	---------------    ----------------
	S.P. shift right mask		32 bits	    28 bits	28 bits		   28 bits	
	D.P. shift right mask		56 bits	    60 bits	60 bits		   60 bits
	scaling				no zero	    zero check	zero check	   zero check
					check
	rounding			no	    no		no		   optional
										  (EFPU_RND flag)

	The low-level, core floating point routines need the following definitions:

	FPU_reg			structure of internal FPU register (has provisions for
				nifty high-speed enhancements, but only DG-compatible
				routines, code and algorithms used now)

	FPU_GETMEM		read  word from user program memory	(MAP.H)
	FPU_SETMEM		write word to   user program memory
				(32-bit operations are not used in this rev)

	FPU_SP_RT_MASK		bits masked after single-precision right shift alignment
	FPU_DP_RT_MASK		bits masked after double-precision right shift alignment
	FPU_SP_DIV_MASK		bits masked after single-precision division dividend alignment
	FPU_DP_DIV_MASK		bits masked after double-precision division dividend alignment

	FPU_ANY			these status bits are assumed common and identical through
	FPU_OVF			all DG floating point units (Nova, Nova 4 and Eclipse)
	FPU_UNF
	FPU_DVZ
	FPU_MOF


	Eclipse [S/140] FPU notes (from manual):

	1)	results are "undefined" if the input is not normalized
	2)	FPU trap return address is the address of the -next-
		FPU instruction to be executed.  The address of the
		instruction that caused the fault is in the FPU status register.
	3)	When FPU fault occurs and the trap enable bit is 1, the trap
		enable bit is set to 0 before control is transferred to the
		FPU error handler.  The trap enable bit should be set to 1
		before normal processing resumes.
	4)	when fault occurs, the fault state is saved until the next FPU
		instruction that is -not- a Push Floating Point State (FPSH)
		or a Pop Floating Point State (FPOP).


	MV FPU notes (from manual):

	1)	Rounding action is main difference between MV and 16-bit Eclipse ops.
	2)	Second FPU status word contains info on "intrinsic instruction set"
		(transcendental and "advanced" math FPU operations)

	Code is 64-bit int "aware" but not 64-bit int [ab]usive.  When 64-bit
	integers are supported we can use them for faster shifting.  Currently
	dual 32-bit datums are used for shifting as they seem to be a bit
	faster than the 64-bit int "emulator" routines, but maybe next year
	that balance will change.  DP normalization routine and in-line code
	could benefit substantially with faster testing and shifting.

to do:
	- FPU status display routine
	- test 'int' for >= 4 bytes as sanity check
	- optimise for 64-bit CPUs
	- separate DG FPU functions into separate module;
	  FPU device into device-dependent stuff;
	  dgfp_ or dgfpu_ or fp_ prefixes(?)
	- external UNF/OVF/MOV/DVZ pre-clear
	- add fpu rounding code
	- add MV rounding tests
	- FPU internal L_word --> int iff int >= 4 bytes
	- fpu conversion to/from decimal strings (for VC etc.)
	- EFPU_EXT_ADDRESS remove/replace function for FFMD
	- remove GETMEM/PMEM_READ defs when integrated
	- FPU module comment cleanup - production version
	- optimise PRE/POST checks
	- refactor SP, DP rounding and repacking code
	- refactor repack code (part of above)
	- common EFPU_EXT_ADDRESS INCREMENT_PC for Eclipse handling
	- speed up/optimise shifting during normalize operations
	- WFFAD fix
	- _FIX & _LFIX ==> _FIX16 and _FIX32 for better discrimination
	- WFLAD problem
	- XFAMS, XFAMD, XFMMS, XFMMD, LFAMD, LFAMS, LFSMD, XFSMS, XFSMD,
	  XFDMS and XFDMD implementation!
	- all set/get status should go through common fpu_set/get_status()
	- MUL/DIV use 64-bit multiplication for optimized code(?)
  */



#if	defined(TARGET_MV)
#define	MVFPU_ROUND_SP( r, x )		if ( (FPSR.status & EFPU_RND) && CPU_IS_ANY_MV ) { if ( fpu_round_sp( r, & x )      ) { FPU_ERROR( OVF ) /* overflow */ } }
#define	MVFPU_ROUND_DP( r, h, l )	if ( (FPSR.status & EFPU_RND) && CPU_IS_ANY_MV ) { if ( fpu_round_dp( r, & h, & l ) ) { FPU_ERROR( OVF ) /* overflow */ } }
#define	MVFPU_NORMAL_CHECK( r, b )	if ( (r & b) == 0 ) { FPU_ERROR( DVZ ) /* invalid input */ return ( -1 ) ; }
#else
#define	MVFPU_ROUND_SP( r. x )		/*  <no rounding on Novas or Eclipses>  */
#define	MVFPU_ROUND_DP( r. h, l )	/*  <no rounding on Novas or Eclipses>  */
#define	MVFPU_NORMAL_CHECK( r, b )
#endif


#if	defined(WIN32) || defined(_WIN32)

#define	FPU_UINT64	unsigned _int64		/* $$$ unsigned long long for GCC?  */

#else

#define	FPU_UINT64	unsigned long long

#endif



			/*--------------------------------------*/
			/*		MV  definitions		*/
			/*--------------------------------------*/

#define	MVFPU_NO_RND_MASK	0xFFFFFFF0		/*  no-rounding MV/Eclipse mask	*/
#define	MVFPU_RND_MASK		0xFFFFFFFF		/*  rounding MV/Eclipse mask	*/
							/*  (changes with EFPU_RND bit)	*/


			/*--------------------------------------*/
			/*	     Eclipse definitions	*/
			/*--------------------------------------*/

#define	EFPU_SP_RT_MASK		0xFFFFFFF0		/*  S.P. add/sub shift mask - Eclipse masks 1 hex digit	*/
#define	EFPU_DP_RT_MASK		0xFFFFFFF0		/*  Eclipse uses 60-bit mantissa for DP right shifts	*/
#define	EFPU_SP_DIV_MASK	0xFFFFFFF0		/*  S.P. dividend shift mask - Eclipse masks 1 hex digit*/
#define	EFPU_DP_DIV_MASK	0xFFFFFFF0		/*  D.P. dividend shift mask - Eclipse masks 60 bits	*/


			/*--------------------------------------*/
			/*	       Nova definitions		*/
			/*--------------------------------------*/

#define	NFPU_SP_RT_MASK		0xFFFFFFFF		/*  S.P. add/sub shift mask - Nova keeps all bits	*/
#define	NFPU_DP_RT_MASK		0xFFFFFF00		/*  Nova uses 56-bit mantissa for DP right shifts	*/
#define	NFPU_SP_DIV_MASK	0xFFFFFFFF		/*  S.P. dividend shift mask - Nova masks 1 hex digit	*/
#define	NFPU_DP_DIV_MASK	0xFFFFFF00		/*  D.P. dividend shift mask - Nova doesn't mask	*/


			/*--------------------------------------*/
			/*	    Nova 3 & 4 definitions	*/
			/*--------------------------------------*/

#define	N4FPU_SP_RT_MASK	0xFFFFFFF0		/*  S.P. add/sub shift mask - Nova 4 masks 1 hex digit	*/
#define	N4FPU_DP_RT_MASK	0xFFFFFFF0		/*  Nova 4  uses 60-bit mantissa for DP right shifts	*/
#define	N4FPU_SP_DIV_MASK	0xFFFFFFF0		/*  S.P. dividend shift mask - Nova 4 masks 1 hex digit	*/
#define	N4FPU_DP_DIV_MASK	0xFFFFFFF0		/*  D.P. dividend shift mask - Nova 4 masks 1 hex digit	*/



			/*--------------------------------------*/
			/*	     Generic definitions	*/
			/*--------------------------------------*/

#define	FPU_SP_RT_MASK		sp_rt_mask		/*  S.P. add/sub shift mask - Eclipse masks 1 hex digit	*/
#define	FPU_DP_RT_MASK		dp_rt_mask		/*  Eclipse uses 60-bit mantissa for DP right shifts	*/
#define	FPU_SP_DIV_MASK		sp_div_mask		/*  S.P. dividend shift mask - Eclipse masks 1 hex digit*/
#define	FPU_DP_DIV_MASK		dp_div_mask		/*  D.P. dividend shift mask - Eclipse masks 60 bits	*/



	/*--------------------------------------------------------------*/
	/*			  FPU local variables			*/
	/*--------------------------------------------------------------*/

PRIVATE	L_word	sp_rt_mask	= EFPU_SP_RT_MASK ;	/*  assume Eclipse FPU	*/
PRIVATE	L_word	dp_rt_mask	= EFPU_DP_RT_MASK ;	/*  masks default, Nova	*/
PRIVATE	L_word	sp_div_mask	= EFPU_SP_DIV_MASK ;	/*  init routine mods	*/
PRIVATE	L_word	dp_div_mask	= EFPU_DP_DIV_MASK ;	/*  these as needed	*/
							/*  (changing cpu from	*/
							/*   Eclipse to Nova 	*/
							/*   back to Eclipse	*/
							/*   might be problem!)	*/


/*#define	FPU_ERROR( x )	FPU_ADD_BITS( (FPU_ANY | x) )
*/
	/*  Nova FPU device int bit changes depending upon whether interrupts
	 *  are allowed and controlled by mask bit, or are inhibited by FPSR
	 *  flag - but BZ/DN still needs to be honoured.  We reserve two DEV_INT
	 *  bits to play the game of whether interrupts are honoured or not based
	 *  on the FPU status bit 'NFPU_IOF'.
	 */

#define	NFPU_SET_INTBIT	{ int b, d ;				\
			b = DEV_IS_BUSY( &fpu3_dev ) ;		\
			d = DEV_IS_DONE( &fpu3_dev ) ;		\
			DEV_CLEAR_BUSY( &fpu3_dev )		\
			DEV_CLEAR_DONE( &fpu3_dev )		\
			DEV_UPDATE_INTR				\
			fpu3_dev.intbit = (FPSR.status & NFPU_IOF)? \
					  INT_FPU_MASKED	\
					: INT_FPU ;		\
			DEV_CLEAR_BUSY( &fpu3_dev )		\
			DEV_CLEAR_DONE( &fpu3_dev )		\
			if ( b )  { DEV_SET_BUSY( &fpu3_dev ) }	\
			if ( d )  { DEV_SET_DONE( &fpu3_dev ) }	\
			DEV_UPDATE_INTR				\
			}


#define	GUARD_MASK	0x000000FF
#define	MANTISSA_MASK	0xFFFFFF00


	/*==============================================================*/
	/*			   fpu_round_sp				*/
	/*==============================================================*/

/* PRIVATE */ int fpu_round_sp( FPU_reg * r, L_word * pmant )
	{
	register L_word		mant ;
	int			overflow ;

	/*--------------------------------------------------------------*/
	/*  Round single-precision mantissa based on MV-defined round-	*/
	/*  ing rules and guard digits.					*/
	/*								*/
	/*  enter:	r		FPAC register structure pointer	*/
	/*		pmant		L_word * to mantissa		*/
	/*								*/
	/*  return:	0		no mantissa overflow;		*/
	/*		1		mantissa overflow from rounding	*/
	/*								*/
	/*  Notes:	assumes mantissa is left-justified in '*pmant'	*/
	/*		(mantissa in B0-B23, guard in B24-B31)		*/
	/*								*/
	/*		mantissa guard digits are masked according to	*/
	/*		the rounding flag (none if clear else 2 guards)	*/
	/*								*/
	/*		assumes .u_exp is properly set up		*/
	/*--------------------------------------------------------------*/

	overflow = 0 ;
	if ( ((mant = *pmant) & GUARD_MASK) >= 0x80 )  /*  no change if guard < 0x80  */
		{
		register L_word		adjust ;

		adjust = 0x00000100 ;	/*  assume guard > 0x80  */
		if ( (mant & GUARD_MASK) == 0x80 )
			{
			/*  guard == 0x80  */

			adjust = mant & 0x00000100 ;
			}
		if ( (L_word) (adjust + mant) >= (L_word) mant )
			{
			mant += adjust ;
			}
		else
			{
			/*  mantissa overflow  */

			mant += adjust ;
			mant  = (mant >> 4) | 0x10000000 ;
			if ( (++r->u_exp) > 127 )
				{
				overflow = 1 ;
				}
			}
		}
	overflow = 0 ;	/*  FIXME - never say overflow  */
	*pmant = (L_word) (mant & FPU_SP_RT_MASK) ;
	return ( overflow ) ;
	}	/*  end of 'fpu_round_sp'  */


	/*==============================================================*/
	/*			   fpu_round_dp				*/
	/*==============================================================*/

/* PRIVATE */ int fpu_round_dp( FPU_reg * r, L_word * pmantH, L_word * pmantL )
	{
	register L_word		mant ;
	int			overflow ;

	/*--------------------------------------------------------------*/
	/*  Round double-precision mantissa based on MV-defined round-	*/
	/*  ing rules and guard digits.					*/
	/*								*/
	/*  enter:	r		FPAC register structure pointer	*/
	/*		pmantH		L_word * to mantissa high-order	*/
	/*		pmantL		L_word * to mantissa low-order	*/
	/*								*/
	/*  return:	0		no mantissa overflow;		*/
	/*		1		mantissa overflow from rounding	*/
	/*								*/
	/*  Notes:	assumes mantissa low order is left-justified in	*/
	/*		'*pmantL' (mantissa in B0-B23, guard in		*/
	/*		 B24-B31), mantissa high order occupies entire	*/
	/*		*pmantH.					*/
	/*								*/
	/*		mantissa guard digits are masked according to	*/
	/*		the rounding flag (none if clear else 2 guards)	*/
	/*								*/
	/*		assumes .u_exp is properly set up		*/
	/*--------------------------------------------------------------*/

	overflow = 0 ;
	if ( ((mant = *pmantL) & GUARD_MASK) >= 0x80 )  /*  no change if guard < 0x80  */
		{
		register L_word		adjust ;

		adjust = 0x00000100 ;	/*  assume guard > 0x80  */
		if ( (mant & GUARD_MASK) == 0x80 )
			{
			/*  guard == 0x80  */

			adjust = mant & 0x00000100 ;
			}
		if ( (L_word) (adjust + mant) >= (L_word) mant )
			{
			mant += adjust ;
			}
		else
			{
			/*  low-order mantissa overflow  */

			mant += adjust ;
			if ( (L_word) (++(*pmantH)) == (L_word) 0 )
				{
 				mant = (mant >> 4) ;
				*pmantH = 0x10000000L ;
				if ( (++r->u_exp) > 127 )
					{
					overflow = 1 ;
					}
			}
			}
		}
	overflow = 0 ;	/*  FIXME - never say overflow  */
	*pmantL = (L_word) (mant & FPU_SP_RT_MASK) ;
	return ( overflow ) ;
	}	/*  end of 'fpu_round_dp'  */


		/*----------------------------------------------*/
		/*		   fpu_return_sp		*/
		/*----------------------------------------------*/

	PRIVATE int fpu_return_sp( FPU_reg * reg, L_word mant )
		{
		/*------------------------------------------------------*/
		/*  Perform post-operation cleanup functions, single P.	*/
		/*							*/
		/*  enter:	reg	pointer to target FPU_reg	*/
		/*		mant	high-order mantissa		*/
		/*							*/
		/*  return:	 0	true zero or otherwise okay	*/
		/*		 1	exponent underflow		*/
		/*		-1	exponent overflow		*/
		/*							*/
		/*	test mantissa for true zero			*/
		/*	perform rounding as required			*/
		/*	test for exponent underflow and overflow	*/
		/*		(and add or subtract 128 accordingly)	*/
		/*	[re]pack mantissa into DG format		*/
		/*	clear low-order mantissa			*/
		/*------------------------------------------------------*/

		if ( ! mant )
			{
			reg->u_sign = reg->u_exp = 0 ;
			reg->dg_hi  = reg->dg_lo = 0 ;
			/*  (set Z flag in some rev?)  */
			return ( 0 ) ;
			}

		MVFPU_ROUND_SP( reg, mant )

		reg->dg_lo = 0 ;
		if ( reg->u_exp < 0 )
			{	/*  exponent underflow!  */
			reg->u_exp += 128 ;
			reg->dg_hi  = (L_word) ((L_word) (reg->u_sign << 31) | (L_word) ((reg->u_exp & 0x07F) << 24) | (L_word) (mant >> 8)) ;
			FPU_ERROR( UNF )
			return ( -1 ) ;
			}
		if ( reg->u_exp > 127 )
			{	/*  exponent overflow  */
			reg->u_exp -= 128 ;
			reg->dg_hi  = (L_word) ((L_word) (reg->u_sign << 31) | (L_word) ((reg->u_exp & 0x07F) << 24) | (L_word) (mant >> 8)) ;
			FPU_ERROR( OVF )
			return ( 1 ) ;
			}
		reg->dg_hi = (L_word) ((L_word) (reg->u_sign << 31) | (L_word) (reg->u_exp << 24) | (L_word) (mant >> 8)) ;
		return ( 0 ) ;
		}	/*  end of 'fpu_common_return_sp'  */


		/*----------------------------------------------*/
		/*		   fpu_return_dp		*/
		/*----------------------------------------------*/

	PRIVATE int fpu_return_dp( FPU_reg * reg, L_word mantH, L_word mantL )
		{
		/*------------------------------------------------------*/
		/*  Perform post-operation cleanup functions, double P.	*/
		/*							*/
		/*  enter:	reg	pointer to target FPU_reg	*/
		/*		mantH	high-order mantissa		*/
		/*		mantL	 low-order mantissa		*/
		/*							*/
		/*  return:	 0	true zero or otherwise okay	*/
		/*		 1	exponent underflow		*/
		/*		-1	exponent overflow		*/
		/*							*/
		/*	test mantissa for true zero			*/
		/*	perform rounding as required			*/
		/*	test for exponent underflow and overflow	*/
		/*		(and add or subtract 128 accordingly)	*/
		/*	[re]pack high + low mantissa into DG format	*/
		/*------------------------------------------------------*/

		if ( ! (mantH | mantL) )
			{
			reg->u_sign = reg->u_exp = 0 ;
			reg->dg_hi  = reg->dg_lo = 0 ;
			/*  (set Z flag in some rev?)  */
			return ( 0 ) ;
			}

		MVFPU_ROUND_DP( reg, mantH, mantL )

		reg->dg_lo = (L_word) ((L_word) (mantH << 24) | (L_word) (mantL >> 8)) ;
		if ( reg->u_exp < 0 )
			{	/*  exponent underflow!  */
			reg->u_exp += 128 ;
			reg->dg_hi  = (L_word) ((L_word) (reg->u_sign << 31) | (L_word) ((reg->u_exp & 0x07F) << 24) | (L_word) (mantH >> 8)) ;
			FPU_ERROR( UNF )
			return ( -1 ) ;
			}
		if ( reg->u_exp > 127 )
			{	/*  exponent overflow  */
			reg->u_exp -= 128 ;
			reg->dg_hi  = (L_word) ((L_word) (reg->u_sign << 31) | (L_word) ((reg->u_exp & 0x07F) << 24) | (L_word) (mantH >> 8)) ;
			FPU_ERROR( OVF )
			return ( 1 ) ;
			}
		reg->dg_hi = (L_word) ((L_word) (reg->u_sign << 31) | (L_word) (reg->u_exp << 24) | (L_word) (mantH >> 8)) ;
		return ( 0 ) ;
		}	/*  end of 'fpu_return_dp'  */


	/*==============================================================*/
	/*			    fpu_load_sp				*/
	/*==============================================================*/

PUBLIC void fpu_load_sp( FPU_reg * r, unsigned int loc )
	{
	/*--------------------------------------------------------------*/
	/*  Load Data General SP floating point number from user memory	*/
	/*  into internal FPU register.  This is simple enough to make	*/
	/*  into a macro for speed and convenience.			*/
	/*--------------------------------------------------------------*/

	r->dg_hi = (L_word) (((L_word) FPU_GETMEM( loc ) << 16) + (L_word) FPU_GETMEM( (loc+1) ) ) ;
	r->dg_lo = 0 ;
	}	/*  end of 'fpu_load_sp'  */


	/*==============================================================*/
	/*			    fpu_load_dp				*/
	/*==============================================================*/

PUBLIC void fpu_load_dp( FPU_reg * r, unsigned int loc )
	{
	/*--------------------------------------------------------------*/
	/*  Load Data General DP floating point number from user memory	*/
	/*  into internal FPU register.  This is simple enough to make	*/
	/*  into a macro for speed and convenience.			*/
	/*--------------------------------------------------------------*/

	r->dg_hi = (L_word) (((L_word) FPU_GETMEM( (loc  ) ) << 16) + (L_word) FPU_GETMEM( (loc+1) ) ) ;
	r->dg_lo = (L_word) (((L_word) FPU_GETMEM( (loc+2) ) << 16) + (L_word) FPU_GETMEM( (loc+3) ) ) ;
	}	/*  end of 'fpu_load_dp'  */


	/*==============================================================*/
	/*			   fpu_store_sp				*/
	/*==============================================================*/

PUBLIC void fpu_store_sp( FPU_reg * r, unsigned int loc )
	{
	/*--------------------------------------------------------------*/
	/*  Store Data General SP floating point number from internal	*/
	/*  FPU register to user memory.  This is simple enough to make	*/
	/*  into a macro if we want.					*/
	/*								*/
	/*  Note: Any memory access errors are assumed handled by	*/
	/*	  whatever method externally chosen .			*/
	/*--------------------------------------------------------------*/

	FPU_SETMEM( (loc  ), (S_word) (r->dg_hi >> 16) );
	FPU_SETMEM( (loc+1), (S_word) (r->dg_hi      ) );
	}	/*  end of 'fpu_store_sp'  */


	/*==============================================================*/
	/*			   fpu_store_dp				*/
	/*==============================================================*/

PUBLIC void fpu_store_dp( FPU_reg * r, unsigned int loc )
	{
	/*--------------------------------------------------------------*/
	/*  Store Data General DP floating point number from internal	*/
	/*  FPU register to user memory.  This is simple enough to make	*/
	/*  into a macro if we want.					*/
	/*								*/
	/*  Note: Any memory access errors are assumed handled by	*/
	/*	  whatever method externally chosen.			*/
	/*--------------------------------------------------------------*/

	FPU_SETMEM( (loc  ), (S_word) (r->dg_hi >> 16) );
	FPU_SETMEM( (loc+1), (S_word) (r->dg_hi      ) );
	FPU_SETMEM( (loc+2), (S_word) (r->dg_lo >> 16) );
	FPU_SETMEM( (loc+3), (S_word) (r->dg_lo      ) );
	}	/*  end of 'fpu_store_dp'  */


	/*==============================================================*/
	/*			     fpu_add_sp				*/
	/*==============================================================*/

PUBLIC int fpu_add_sp( FPU_reg * src, FPU_reg * dst )
	{
	int			a ;
	register L_word		sh ;
	L_word			dh ;	/*  rounding needs stack variable  */

	/*--------------------------------------------------------------*/
	/*  Add SP src FPU register to dst FPU register, leave result	*/
	/*  in dst FPU register.					*/
	/*								*/
	/*  FPU_OVF, FPU_UNF, FPU_DVZ and FPU_MOV are not cleared.	*/
	/*								*/
	/*  return:	 0	no mantissa overflow			*/
	/*		-1	mantissa overflow 			*/
	/*								*/
	/*  FPU status set:	FPU_OVF					*/
	/*			FPU_UNF					*/
	/*			FPU_ANY					*/
	/*--------------------------------------------------------------*/

	src->u_sign = (src->dg_hi >> 31) ;
	src->u_exp  = (src->dg_hi >> 24) & 0x7F ;
	sh          = (L_word) ((src->dg_hi << 8L) & 0xFFFFFF00L) ;

	dst->u_sign = (dst->dg_hi >> 31) ;
	dst->u_exp  = (dst->dg_hi >> 24) & 0x7F ;
	dh          = (L_word) ((dst->dg_hi << 8L) & 0xFFFFFF00L) ;

	if ( (a=(src->u_exp - dst->u_exp)) != 0 )
		{
		if ( a < 0 )
			{
			/*  src magnitude (exponent) is < dst magnitude (exponent)  */

			if ( a < -7 )
				{
				src->u_sign = dst->u_sign ;	/*  too small - make zero  */
				sh = 0 ;
				}
			else
				{
				sh >>= (4 * -a) ;
				sh  &= FPU_SP_RT_MASK ;	/*  no masking on Nova,		*/
							/*  0xFFFFFFF0 on Nova 4s and	*/
							/*  Eclipse and MVs		*/
				}
			src->u_exp = dst->u_exp ;
			}
		else  /*  src is > dst  */
			{
			if ( a > 7  )
				{
				dst->u_sign = 0 ;	/*  too small - make zero  */
				dh = 0 ;
				}
			else
				{
				dh >>= (4 * a) ;
				dh  &= FPU_SP_RT_MASK ;	/*  no masking on Nova,		*/
							/*  0xFFFFFFF0 on Nova 4s and	*/
							/*  Eclipse and MVs		*/
				}
			dst->u_exp = src->u_exp ;
			}
		}
	if ( src->u_sign == dst->u_sign )
		{
		/*  same sign - add numbers together  */

		if ( (dh + sh) >= dh )
			{
			dh += sh ;	/*  no overflow  */
			}
		else
			{
			/*  overflow - shift right and adjust exponent  */

			dh = ((dh + sh) >> 4) + 0x10000000 ;
			/*
			 * nobody masks at this point(?)
			 */
			if ( (++dst->u_exp) > 127 )
				{
				/*  (can't be true zero, so don't test for it)
				/*  common exit can't be used since it adjusts
				 *  bad exponents and we can't allow that in
				 *  this specific case
				 */

				MVFPU_ROUND_SP( dst, dh )	/*  possibly round MV results  */

				dst->dg_hi = (L_word) ((L_word) (dst->u_sign << 31) | (L_word) ((dst->u_exp & 0x07F) << 24) | (L_word) (dh >> 8)) ;
				dst->dg_lo = (L_word) 0 ;
				FPU_ERROR( OVF )
				return ( -1 ) ;		/*  exponent overflow!  */
				}
			}
		}
	else
		{
		/*  different signs - subtract src from dst  */

		if ( (dh - sh) <= dh )
			{
			/*  no underflow  */

			dh -= sh ;
			}
		else
			{
			/*  underflow  */

			dh = (sh - dh) ;
			dst->u_sign = src->u_sign ;
			}
		/*  normalize result (non-zero hex digit in left-most mantissa position)  */

		if ( dh )		/*  normalize a non-zero result  */
		   if ( ! (dh & 0xF0000000) )
		      while ( ! (dh & 0xF0000000) )
			{
			dh <<= 4 ;
			--dst->u_exp ;
			}
		}

	return ( fpu_return_sp(dst,dh) ) ;
	}	/*  end of 'fpu_add_sp'  */


	/*==============================================================*/
	/*			     fpu_add_dp				*/
	/*==============================================================*/

PUBLIC int fpu_add_dp( FPU_reg * src, FPU_reg * dst )
	{
	int			a ;
	register L_word		sh ;
	register L_word		sl ;
	L_word			dh ;	/*  rounding needs stack variable  */
	L_word			dl ;	/*  rounding needs stack variable  */

	/*--------------------------------------------------------------*/
	/*  Add DP src FPU register to dst FPU register, leave result	*/
	/*  in dst FPU register.					*/
	/*								*/
	/*  FPU_OVF, FPU_UNF, FPU_DVZ and FPU_MOV are not cleared.	*/
	/*								*/
	/*  return:	 0	no mantissa overflow			*/
	/*		-1	mantissa overflow			*/
	/*								*/
	/*  FPU status set:	FPU_OVF					*/
	/*			FPU_UNF					*/
	/*			FPU_ANY					*/
	/*--------------------------------------------------------------*/

	src->u_sign =  (src->dg_hi >> 31) ;
	src->u_exp  = ((src->dg_hi >> 24) & 0x7F) ;
	sh = (src->dg_hi << 8) | (src->dg_lo >> 24) ;
	sl = (src->dg_lo << 8) ;

	dst->u_sign =  (dst->dg_hi >> 31) ;
	dst->u_exp  = ((dst->dg_hi >> 24) & 0x7F) ;
	dh = (dst->dg_hi << 8) | (dst->dg_lo >> 24) ;
	dl = (dst->dg_lo << 8) ;

	if ( (a=(src->u_exp - dst->u_exp)) != 0 )
		{
		if ( a < 0 )
			{
			/*  src magnitude (exponent) is < dst magnitude (exponent)  */

			if ( a < -15 )
				{
				src->u_sign = dst->u_sign ;	/*  too small - make zero  */
				sh = sl = 0 ;
				}
			else for ( ; a != 0 ; ++a )
				{
				/*  (this can be optimized, eh?)  */

				sl   = (L_word) (sl >> 4) | (L_word) ((sh & 0x0000000F) << 28) ;
				sh >>= 4 ;
				}
			sl &= FPU_DP_RT_MASK ;	/*  Nova keeps 56 bits, Nova 4 & Eclipse & MV keeps 60 bits  */
			src->u_exp   = dst->u_exp ;
			}
		else  /*  src is > dst  */
			{
			if ( a > 15  )
				{
				dst->u_sign = src->u_sign ;	/*  too small - make zero  */
				dh = dl = 0 ;
				}
			else for ( ; a != 0 ; a-- )
				{
				/*  (this can be optimized, eh?)  */

				dl   = (L_word) (dl >> 4) | (L_word) ((dh & 0x0000000F) << 28) ;
				dh >>= 4 ;
				}
			dl &= FPU_DP_RT_MASK ;	/*  Nova keeps 56 bits, Nova 4 & Eclipse & MV keeps 60 bits  */
			dst->u_exp   = src->u_exp ;
			}
		}
	if ( src->u_sign == dst->u_sign )
		{
		L_word	carry ;

		/*  same sign - add numbers together  */

		carry = 0 ;	/*  optimize these tests someday  */
		if ( ((L_int) dl < 0) && ((L_int) sl < 0) )
			{
			carry = 1 ;
			}
		else if ( (dl + sl) < dl )
			{
			carry = 1 ;
			}
		dl += sl ;
		sl = 0 ;
		if ( carry != 0 )
			{
			if ( dh == 0xFFFFFFFF )
				{
				sl = 1 ;
				}
			++dh ;
			}
		if ( ((L_int) dh < 0) && ((L_int) sh < 0) )
			{
			sl = 1 ;
			}
		else if ( (dh + sh) < dh )
			{
			sl = 1 ;
			}
		dh += sh ;
		if ( sl != 0 )
			{
			/*  overflow - shift right and adjust exponent  */

			dl  = (L_word) (dl >> 4) | (L_word) ((dh & 0x0000000F) << 28) ;
			dh  = (dh >> 4) | 0x10000000 ;
			if (  (++dst->u_exp) >  127 )
				{
				/*  can't be true zero, so don't test for it  */

				dst->u_exp -= 128 ;

				MVFPU_ROUND_DP( dst, dh, dl )	/*  possibly round MV results  */

				dst->dg_hi = (L_word) ((L_word) (dst->u_sign << 31) | (L_word) ((dst->u_exp & 0x07F) << 24) | (L_word) (dh >> 8)) ;
				dst->dg_lo = (L_word) ((L_word) (dh << 24) | (L_word) (dl >> 8)) ;

				FPU_ERROR( OVF )
				return ( -1 ) ;		/*  exponent overflow!  */
				}
			}
		}
	else
		{
		/*  different signs - subtract src from dst  */

		/*  determine which sign to use  */

		if ( (dh - sh) <= dh )
			{
			/*  src <= dst  */

			if ( dh	!= sh )
				{
				/*  dst > src  -  no underflow  */

				sh = ~sh ;
				if ( (sl = -(L_int) sl) == 0 )
					{
					++sh ;
					}
				}
			else
				{
				/*  dst_h == src_h, so test low order  */

				if ( (dl - sl) <= dl )
						{
					/*  src <= dst  -  no underflow  */

					sh = ~sh ;
					if ( (sl = -(L_int) sl) == 0 )
						{
						++sh ;
						}
					}
				else
					{
					/*  underflow  */

					dh = ~dh ;
					if ( (dl=-(L_int)dl) == 0 )
						{
						++dh ;
						}
					dst->u_sign = src->u_sign ;
					}
				}
			}
		else
			{
			/*  dst < src - underflow  */

			dh = ~dh ;
			if ( (dl=-(L_int)dl) == 0 )
				{
				++dh ;
				}
			dst->u_sign = src->u_sign ;
			}

		/*  add final result  */

		if ( (dl + sl) >= dl )
			{
			dl += sl ;
			}
		else
			{
			dl += sl ;
			++dh ;
			}
		dh += sh ;
		}

	if ( (dh & 0xF0000000) == 0 )	/*  normalize if needed  */
		{
		dl &= FPU_DP_RT_MASK ;	/*  Nova keeps 56 bits, Nova 4 & Eclipse and MV keeps 60 bits  */
		if ( dh | dl )		/*  normalize a non-zero result  */
		   if ( ! (dh & 0xF0000000) )
		      while ( ! (dh & 0xF0000000) )
			{
			dh   = (dh <<= 4) | (dl >> 28) ;
			dl <<= 4 ;
			dst->u_exp-- ;
			}
		}

	return ( fpu_return_dp(dst,dh,dl) ) ;
	}	/*  end of 'fpu_add_dp'  */


	/*==============================================================*/
	/*			     fpu_sub_sp				*/
	/*==============================================================*/

PUBLIC int fpu_sub_sp( FPU_reg * src, FPU_reg * dst )
	{
	FPU_reg			tmp_src ;
	register L_word		hi_tmp ;

	/*--------------------------------------------------------------*/
	/*  Subtract SP sr FPU register from dst FPU register, leave	*/
	/*  result in dst FPU register.					*/
	/*								*/
	/*  FPU_OVF, FPU_UNF, FPU_DVZ and FPU_MOV are not cleared.	*/
	/*								*/
	/*  return:	 0	no mantissa overflow			*/
	/*		-1	mantissa overflow			*/
	/*								*/
	/*  FPU status set:	FPU_OVF					*/
	/*			FPU_UNF					*/
	/*			FPU_ANY					*/
	/*--------------------------------------------------------------*/

	/*  copy source to temporary in case we are the same register	*/
	/*  for both 'src' and 'dst', and we muck around with the sign	*/
	/*  bit.							*/

	tmp_src.dg_lo = src->dg_lo ;		/*  copy source to tmp	*/
	hi_tmp = src->dg_hi ;
	if ( (hi_tmp & SIGN_BIT) != 0 )	/*  invert sign	  */
		{
		hi_tmp &= 0x7FFFFFFF ;	/*  clear high bit  */
		}
	else
		{
		hi_tmp |= SIGN_BIT ;	/*  nope - need 1 bit  */
		}
	tmp_src.dg_hi = hi_tmp ;
	return ( fpu_add_sp( &tmp_src, dst ) ) ;
	}	/*  end of 'fpu_sub_sp'  */


	/*==============================================================*/
	/*			     fpu_sub_dp				*/
	/*==============================================================*/

PUBLIC int fpu_sub_dp( FPU_reg * src, FPU_reg * dst )
	{
	FPU_reg			tmp_src ;
	register L_word		hi_tmp ;

	/*--------------------------------------------------------------*/
	/*  Subtract DP src FPU register from dst FPU register, leave	*/
	/*  result in dst FPU register.					*/
	/*								*/
	/*  FPU_OVF, FPU_UNF, FPU_DVZ and FPU_MOV are not cleared.	*/
	/*								*/
	/*  return:	 0	no mantissa overflow			*/
	/*		-1	mantissa overflow			*/
	/*								*/
	/*  FPU status set:	FPU_OVF					*/
	/*			FPU_UNF					*/
	/*			FPU_ANY					*/
	/*--------------------------------------------------------------*/

	/*  copy source to temporary in case we are the same register	*/
	/*  for both 'src' and 'dst', and we muck around with the sign	*/
	/*  bit.							*/

	tmp_src.dg_lo = src->dg_lo ;		/*  copy source to tmp	*/
	hi_tmp = src->dg_hi ;
	if ( (hi_tmp & SIGN_BIT) != 0 )	/*  invert sign	  */
		{
		hi_tmp &= 0x7FFFFFFF ;	/*  clear high bit  */
		}
	else
		{
		hi_tmp |= SIGN_BIT ;	/*  nope - need 1 bit  */
		}
	tmp_src.dg_hi = hi_tmp ;
	return ( fpu_add_dp( &tmp_src, dst ) ) ;
	}	/*  end of 'fpu_sub_dp'  */


	/*==============================================================*/
	/*			     fpu_mul_sp				*/
	/*==============================================================*/

PUBLIC int fpu_mul_sp( FPU_reg * src, FPU_reg * dst )
	{
	FPU_UINT64		tm ;
	L_word			sl, dl ;

	/*--------------------------------------------------------------*/
	/*  Multiply Single-Precision source register by destination	*/
	/*  register, leave result in destination FPU register.		*/
	/*								*/
	/*  enter:	src	FPU_reg * to multiplier			*/
	/*		dst	FPU_reg * to multiplicand and result	*/
	/*								*/
	/*  return:	-1	exponent underflow			*/
	/*		 0	OK					*/
	/*		 1	exponent overflow			*/
	/*								*/
	/*		dst	contains result				*/
	/*								*/
	/*  Notes:	fpu status is not cleared upon entry		*/
	/*								*/
	/*		FPU_OVF and FPU_UNF are set upon corresponding	*/
	/*		error condition					*/
	/*--------------------------------------------------------------*/

	src->u_sign = (src->dg_hi >> 31) ;
	src->u_exp  = (src->dg_hi >> 24) & 0x7F ;
	sl	    = (L_word) (src->dg_hi & 0x00FFFFFFL) ;
	/*
	MVFPU_NORMAL_CHECK( sl, 0x00F00000L )
	 */

	dst->u_sign = (dst->dg_hi >> 31) ;
	dst->u_exp  = (dst->dg_hi >> 24) & 0x7F ;
	dl	    = (L_word) (dst->dg_hi & 0x00FFFFFFL) ;
	/*
	MVFPU_NORMAL_CHECK( dl, 0x00F00000L )
	 */

	if ( (sl == 0) || (dl == 0) )
		{
		/*  somebody is zero so result is 0  */

		dst->u_exp = dst->u_sign = 0 ;
		dst->dg_hi = dst->dg_lo  = 0 ;
		return ( 0 ) ;
		}

	/*  set sign  */

	dst->u_sign = ((dst->u_sign + src->u_sign) & 1) ;

	/*  calculate initial exponent  */

	dst->u_exp = (src->u_exp + dst->u_exp) - 64 ;

	/*  calculate initial mantissa  */

	tm = (FPU_UINT64) ((FPU_UINT64) sl * (FPU_UINT64) dl) ;
	dl = (L_word) ((FPU_UINT64) tm >> 16) ;	/*  place left-justified in L_word  */

	/*  (DG ignores the lower 32 bits of the result during normalization)  */

	if ( dl )		/*  normalize a non-zero result  */
	   if ( ! (dl & 0xF0000000) )
	      while ( ! (dl & 0xF0000000) )
		{
		dl   = (dl <<= 4) ;
		dst->u_exp-- ;
		}

	return ( fpu_return_sp(dst,dl) ) ;
	}	/*  end of 'fpu_mul_sp'  */


	/*==============================================================*/
	/*			     fpu_mul_dp				*/
	/*==============================================================*/

PUBLIC int fpu_mul_dp( FPU_reg * src, FPU_reg * dst )
	{
	FPU_UINT64	t, r2, r1 ;
	L_word		sl, sh, dl, dh ;

	/*--------------------------------------------------------------*/
	/*  Multiply DP src FPU register by dst FPU register, leave	*/
	/*  result in dst FPU register.					*/
	/*								*/
	/*  FPU_OVF, FPU_UNF, FPU_DVZ and FPU_MOV are not cleared.	*/
	/*								*/
	/*  return:	 0	no mantissa overflow			*/
	/*		-1	mantissa overflow			*/
	/*								*/
	/*  FPU status set:	FPU_OVF					*/
	/*			FPU_UNF					*/
	/*			FPU_ANY					*/
	/*								*/
	/*  56 x 56 = 112 bit mantissa (= 4 words special case) DP 	*/
	/*  format.							*/
	/*								*/
	/*  return:	-1	underflow				*/
	/*		 0	all OK					*/
	/*		 1	overflow				*/
	/*								*/
	/*  In-line this code for more speed, otherwise arrays and	*/
	/*  loops will be needed for implementation.			*/
	/*								*/
	/*  Ref. to D. Knuth's Seminumerical Algorithms (Vol 2)		*/
	/*  page 213 (original ["classic"] edition).			*/
	/*--------------------------------------------------------------*/

	src->u_sign =  (src->dg_hi >> 31) ;
	src->u_exp  = ((src->dg_hi >> 24) & 0x7F) ;
	sh	    = (L_word) (src->dg_hi & 0x0000FFFFFFL) ;
	sl	    = (L_word)  src->dg_lo ;

	dst->u_sign =  (dst->dg_hi >> 31) ;
	dst->u_exp  = ((dst->dg_hi >> 24) & 0x7F) ;
	dh	    = (L_word) (dst->dg_hi & 0x0000FFFFFFL) ;
	dl	    = (L_word)  dst->dg_lo ;

	if ( ((sh | sl) == 0) || ((dh | dl) == 0) )
		{
		/*  somebody is zero so result is 0  */

		dst->u_exp = dst->u_sign = 0 ;
		dst->dg_hi = dst->dg_lo  = 0 ;
		return ( 0 ) ;
		}

	/*  set sign  */

	dst->u_sign = ((dst->u_sign + src->u_sign) & 1) ;

	/*  calculate initial resulting exponent  */

	dst->u_exp = (src->u_exp + dst->u_exp) - 64 ;

	/*  calculate initial new mantissa  */

	t  = ((FPU_UINT64) sl * (FPU_UINT64) dl) ;
			/*  (low-order 32-bits are tossed)  */
	t  = ((FPU_UINT64) sl * (FPU_UINT64) dh) + (t >> 32L) ;
	r1 = (t >> 32) ;
	t  = ((FPU_UINT64) sh * (FPU_UINT64) dl) + (t & 0x0000FFFFFFFF) ;
	r2 = (t & 0x0000FFFFFFFF) ;
	t  = ((FPU_UINT64) sh * (FPU_UINT64) dh) + (t >> 32) + r1 ;

	dh = (L_word) ((FPU_UINT64) t >> 16L) ;
	dl = (L_word) ((FPU_UINT64) t << 16L) | (L_word) (r2 >> 16) ;

	/*  normalize in 2 32-bit L_words until 64-bit int processors are more common...  */
	/*  ("register"ize a L_word for performance?)  */

	if ( (dh & 0xF0000000) == 0 )	/*  normalize if needed  */
		{
		dl &= FPU_DP_RT_MASK ;	/*  Nova keeps 56 bits, Nova 4 & Eclipse and MV keeps 60 bits  */
		if ( dh | dl )		/*  normalize a non-zero result  */
		   if ( ! (dh & 0xF0000000) )
		      while ( ! (dh & 0xF0000000) )
			{
			dh   = (dh <<= 4) | (dl >> 28) ;
			dl <<= 4 ;
			dst->u_exp-- ;
			}
		}

	return ( fpu_return_dp(dst,dh,dl) ) ;
	}	/*  end of 'fpu_mul_dp'  */


	/*==============================================================*/
	/*			     fpu_div_sp				*/
	/*==============================================================*/

PUBLIC int fpu_div_sp( FPU_reg * dvd, FPU_reg * dvs )
	{
	L_word		dvd_l, dvs_l ;
	FPU_UINT64	dvd_m ;

	/*--------------------------------------------------------------*/
	/*  Divide SP dividend FPU register by divisor FPU register,	*/
	/*  leave result in dividend FPU register.			*/
	/*								*/
	/*  enter:	dvd	FPU_reg * to dividend			*/
	/*		dvs	FPU_reg * to divisor			*/
	/*								*/
	/*  return:	-1	underflow				*/
	/*		 0	OK					*/
	/*		 1	overflow				*/
	/*		 2	divisor is 0				*/
	/*								*/
	/*  FPU status set:	FPU_OVF					*/
	/*			FPU_UNF					*/
	/*			FPU_DVZ					*/
	/*			FPU_ANY					*/
	/*								*/
	/*  In-line this code for more speed, otherwise arrays and	*/
	/*  loops will be needed for implementation.			*/
	/*								*/
	/*  DG uses a non-standard "nonrestoring" division algorithm	*/
	/*  implementation for enhanced hardware speed.			*/
	/*  Ref. pp 273, Computer Organization and Design, Patterson	*/
	/*  and Hennesy, for additional hints and comments.		*/
	/*								*/
	/*  We use faster 64-bit math capability of more modern (?)	*/
	/*  CPUs to make this more efficient that repeating a bit-	*/
	/*  bumping loop ~14 times a la DG.				*/
	/*								*/
	/*  WARNING:	DG documentation lies - guard digits come from	*/
	/*		low-order 32-bits of FPU reg, -not- set to 0	*/
	/*		as stated.  Result is still single precision.	*/
	/*--------------------------------------------------------------*/

	dvd->u_sign = (dvd->dg_hi >> 31) ;
	dvd->u_exp  = (dvd->dg_hi >> 24) & 0x7F ;
	dvd_l       = (L_word) ((dvd->dg_hi << 8L) & 0xFFFFFF00L) ;

	dvs->u_sign = (dvs->dg_hi >> 31) ;
	dvs->u_exp  = (dvs->dg_hi >> 24) & 0x7F ;
	dvs_l       = (L_word) ((dvs->dg_hi << 8L) & 0xFFFFFF00L) ;

	/*  (shift both mantissas left by 8 bits so we don't loose significant
	 *   digits if the dividend is shifted right in the test below.  DG
	 *   forces the dividend to be less that the divisor to force the
	 *   result to be less that 1.
	 */

	if ( dvs_l == 0 )
		{
		FPU_ERROR( DVZ )
		return ( 2 ) ;
		}

	/*  zero divided by <anything> is still zero  */

	if  ( dvd_l == 0 )
		{
		dvd->dg_hi = dvd->dg_lo = 0 ;
		return ( 0 ) ;
		}

	dvd->u_exp  = (dvd->u_exp - dvs->u_exp) + 64 ;	/*  calculate exponent  */
	dvd->u_sign = (dvs->u_sign + dvd->u_sign) & 1 ;  /*  set sign  */

	if ( dvd_l >= dvs_l )
		{
		/*  DG wants dividend < divisor, so shift dividend right one hex digit  */

		dvd_l >>= 4 ;
		dvd_l &= FPU_SP_DIV_MASK ;
		dvd->u_exp++ ;
		}

	/*  shift dividend another 32 bits left (8 + 32 total) so 8 extra
	 *  guard digits are maintained for the 24 bit size division.
	 */

	dvd_m = (FPU_UINT64) ((FPU_UINT64) dvd_l << 32L) ;
	dvd_m = (FPU_UINT64) dvd_m / (FPU_UINT64) dvs_l ;

	dvd_l = (L_word) dvd_m ;

	if ( ! (dvd_l & 0xF0000000) )
		{
		while ( (dvd_l != 0) && ((dvd_l & 0xF0000000) == 0) )
			{
			dvd_l  = (dvd_l <<= 4) ;
			--dvd->u_exp ;
			}
		}

	return ( fpu_return_sp(dvd,dvd_l) ) ;
	}	/*  end of 'fpu_div_sp'  */



	/*==============================================================*/
	/*			     fpu_div_dp				*/
	/*==============================================================*/

PUBLIC int fpu_div_dp( FPU_reg * dvd, FPU_reg * dvs )
	{
	int		a ;
	L_word		quo_h, quo_l ;
	L_word		rem_h, rem_l ;
	L_word		dvs_h, dvs_l ;
	L_word		ndvs_h, ndvs_l ;
	L_word		LSBnot ;		/*  0 or 1	*/
	L_word		prevB0 ; 		/*  0 or 1	*/

	/*--------------------------------------------------------------*/
	/*  Divide DP dvd FPU register by dvs FPU register, leave	*/
	/*  result in ?? FPU register.					*/
	/*								*/
	/*  Divide SP dividend FPU register by divisor FPU register,	*/
	/*  leave result in dividend FPU register.			*/
	/*								*/
	/*  enter:	dvd	FPU_reg * to dividend			*/
	/*		dvs	FPU_reg * to divisor			*/
	/*								*/
	/*  return:	-1	underflow				*/
	/*		 0	OK					*/
	/*		 1	overflow				*/
	/*		 2	divisor is 0				*/
	/*								*/
	/*  FPU_OVF, FPU_UNF, FPU_DVZ and FPU_MOV are not cleared.	*/
	/*								*/
	/*  FPU status set:	FPU_OVF					*/
	/*			FPU_UNF					*/
	/*			FPU_DVZ					*/
	/*			FPU_ANY					*/
	/*								*/
	/*  In-line this code for more speed, otherwise arrays and	*/
	/*  loops will be needed for implementation.			*/
	/*								*/
	/*  DG uses a non-standard "nonrestoring" division algorithm	*/
	/*  implementation for enhanced hardware speed.			*/
	/*  Ref. pp 273, Computer Organization and Design, Patterson	*/
	/*  and Hennesy, for additional hints and comments.		*/
	/*--------------------------------------------------------------*/

	dvd->u_sign =  (dvd->dg_hi >> 31) ;
	dvd->u_exp  = ((dvd->dg_hi >> 24) & 0x7F) ;
	rem_h = (L_word) (dvd->dg_hi << 8) | (dvd->dg_lo >> 24) ;
	rem_l = (L_word) (dvd->dg_lo << 8) ;

	dvs->u_sign =  (dvs->dg_hi >> 31) ;
	dvs->u_exp  = ((dvs->dg_hi >> 24) & 0x7F) ;
	dvs_h = (L_word) (dvs->dg_hi << 8) | (dvs->dg_lo >> 24) ;
	dvs_l = (L_word) (dvs->dg_lo << 8) ;

	/*  don't alter any registers yet...  */

	if ( dvs_h == 0 )	/*  assume normalized!  */
		{
		FPU_ERROR( DVZ )
		return ( 2 ) ;
		}

	/*  check for division into 0  */

	if  ( (rem_h | rem_l) == 0 )
		{
		dvd->dg_hi = dvd->dg_lo = 0 ;
		return ( 0 ) ;			/*  say we are OK  */
		}

	dvd->u_exp  = ((dvd->u_exp - dvs->u_exp) + 64) ;	/*  calculate exponent  */
	dvd->u_sign = ((dvs->u_sign + dvd->u_sign) & 0x0001) ;  /*  set sign  */

	if ( rem_h >= dvs_h )
		{
		/*  DG wants dividend < divisor, so shift dividend right one hex digit  */

		if ( rem_h != dvs_h )
			{
			/*  dividend > divisor, so do shift  */

			rem_l = (rem_l >> 4) | (rem_h << 28) ;
			rem_h >>= 4 ;
			++dvd->u_exp ;
			rem_l &= FPU_DP_DIV_MASK ;/*  mask to 56 or 60 bits  */
			}
		else if ( rem_l >= dvs_l /* old: dvs_l >= rem_l */ )
			{
			/*  divisor >= dividend, so do shift  */

			rem_l = (rem_l >> 4) | (rem_h << 28) ;
			rem_h >>= 4 ;
			++dvd->u_exp ;
			rem_l &= FPU_DP_DIV_MASK ;/*  mask to 56 or 60 bits  */
			}
		}

	/*  perform divide here  */

	ndvs_h = ~dvs_h ;	/*  make 2's complement of divisor  */
	if ( (ndvs_l = -(L_int)dvs_l) == 0 )
		{
		++ndvs_h ;
		}

	for ( quo_l = quo_h = LSBnot = prevB0 = a = 0 ; a < 65 /* 61 */ ; ++a )
		{
	        L_word		carry ;		/*  0 or 1	*/
		L_word		t_h, t_l ;
	        L_word		thisB0 ;	/*  0 or 1	*/
	
		t_h = dvs_h ;
		t_l = dvs_l ;
		if ( LSBnot == 0 )
			{
			t_h = ndvs_h ;
			t_l = ndvs_l ;
			}

		thisB0 = 0 ;	/*  optimize these tests someday  */
		if ( ((L_int) rem_l < 0) && ((L_int) t_l < 0) )
			{
			thisB0 = 1 ;
			}
		else if ( (rem_l + t_l) < rem_l )
			{
			thisB0 = 1 ;
			}
		rem_l += t_l ;
		carry = 0 ;  /*  assume no carry from high-order  */
		if ( thisB0 != 0 )
			{
			/*  carry from low-order to high-order  */
			if ( rem_h == 0xFFFFFFFF )
				{
				carry = 1 ;
				}
			++rem_h ;
			}
		if ( ((L_int) rem_h < 0) && ((L_int) t_h < 0) )
			{
			carry = 1 ;
			}
		else if ( (rem_h + t_h) < rem_h )
			{
			carry = 1 ;
			}

		rem_h += t_h ;

		thisB0 = (rem_h >> 31) ;
		rem_h = (rem_h << 1) + (rem_l >> 31) ;
		rem_l = (rem_l << 1) ;

		carry = (prevB0 + carry + LSBnot) & 0x01 ;
		quo_h =  (quo_h << 1) + (quo_l >> 31) ;
		quo_l = ((quo_l << 1) + carry) ;

		LSBnot = 0 ;
		if ( carry == 0 )
			{
			LSBnot = 1 ;
			}
		prevB0 = thisB0 ;
		}

#if	defined(_ORIGINAL_CODE_)
	if ( (quo_h & 0xF0000000) == 0 )	/*  normalize if needed  */
		{
		while ( ((quo_h | quo_l) != 0) && ((quo_h & 0x0F000000) == 0) )
			{
			quo_h  = (quo_h <<= 4) | (quo_l >> 28) ;
			quo_l <<= 4 ;
			dvd->u_exp-- ;
			}
		}
	/*  (what about guard digit masking for Nova 4 & Eclipse and MV?)  */
#endif
	if ( (quo_h & 0xF0000000) == 0 )	/*  normalize if needed  */
		{
		quo_l &= FPU_DP_RT_MASK ;	/*  Nova keeps 56 bits, Nova 4 & Eclipse and MV keeps 60 bits  */
		if ( quo_h | quo_l )		/*  normalize a non-zero result  */
		   if ( ! (quo_h & 0xF0000000) )
		      while ( ! (quo_h & 0xF0000000) )
			{
			quo_h   = (quo_h <<= 4) | (quo_l >> 28) ;
			quo_l <<= 4 ;
			dvd->u_exp-- ;
			}
		}

	return ( fpu_return_dp(dvd,quo_h,quo_l) ) ;
	}	/*  end of 'fpu_div_dp'  */


	/*==============================================================*/
	/*			    fpu_normalize			*/
	/*==============================================================*/

PUBLIC int fpu_normalize( FPU_reg * reg )
	{
	int		exp ;
	L_word		h ;
	L_word		l ;

	/*--------------------------------------------------------------*/
	/*  Normalize a double-precision DG floating point register.	*/
	/*								*/
	/*  FPU_OVF, FPU_UNF, FPU_DVZ and FPU_MOV are not cleared.	*/
	/*								*/
	/*  enter:	reg		ptr to FPU register		*/
	/*								*/
	/*  exit:	 0		normalized OK			*/
	/*		-1		underflow occurred		*/
	/*								*/
	/*  FPU status set:	FPU_UNF					*/
	/*			FPU_ANY					*/
	/*								*/
	/*  Note:	original values updated with normalized	value	*/
	/*--------------------------------------------------------------*/

	h = (reg->dg_hi << 8) | (reg->dg_lo >> 24) ;
	l = (reg->dg_lo << 8) ;

	if ( (h & 0xF0000000) == 0 )
		{
		if ( (h | l) == 0 )
			{
			/*  set number to "true zero"  */

			reg->dg_hi = reg->dg_lo = 0 ;
			}
		else
			{
			exp  =  ((reg->dg_hi >> 24) & 0x7F) ;
			while ( ((h | l) != 0) && ((h & 0xF0000000) == 0) )
				{
				h  = (h <<= 4) | (l >> 28) ;
				l <<= 4 ;
				exp-- ;
				}
			if ( exp < 0 )
				{
				exp += 128 ;

				reg->dg_hi = (reg->dg_hi & SIGN_BIT) | (exp << 24) | (h >> 8) ;
				reg->dg_lo = (h << 24) | (l >> 8) ;

				FPU_ERROR( UNF )
				return ( -1 ) ;
				}
			reg->dg_hi = (reg->dg_hi & SIGN_BIT) | (exp << 24) | (h >> 8) ;
			reg->dg_lo = (h << 24) | (l >> 8) ;
			}
		}
	return ( 0 ) ;
	}	/*  end of 'fpu_normalize'  */


	/*==============================================================*/
	/*			       fpu_scale			*/
	/*==============================================================*/

PUBLIC int fpu_scale( FPU_reg * reg, S_word ac )
	{
	S_word		e1, e2 ;
	S_word		statum ;
	int		result ;

	/*--------------------------------------------------------------*/
	/*  "Scale" the floating point register specified by the	*/
	/*  exponent contained in the S_word (register?) ac.		*/
	/*								*/
	/*  return:	 0		no overflow			*/
	/*		-1		mantissa overflow encountered	*/
	/*								*/
	/*  FPU status set:	FPU_MOF					*/
	/*								*/
	/*  Note:	Nova does not check for true zero,  Nova 4 and	*/
	/*		Eclipse hardware do.				*/
	/*--------------------------------------------------------------*/

	result = 0 ;				/*  assume no error	*/
	e1 = (S_word) ((reg->dg_hi >> 24) & 0x7F) ;
	e2 = (S_word) ((ac >> 8) & 0x7F) ;
	statum = (S_word) (FPSR.status & ~FPU_MOF) ;
	if ( e1 != e2 )
		{
		if (  (e2 - e1) > 0 )
			{
			/*  shift FPAC mantissa right  */

			for ( e1 = (S_word) (e2 - e1) ; e1 > 0 ; e1-- )
				{
				reg->dg_lo >>= 4L ;
				reg->dg_lo  |= (L_word)((reg->dg_hi & 0x0F) << 28L) ;
				reg->dg_hi   = ((reg->dg_hi & MANTISSA_BITS) >> 4L) | (reg->dg_hi & SIGN_BIT) ;
				}
			}
		else
			{
			/*  shift FPAC mantissa left  */

			for ( e1 = (S_word) (e1 - e2) ; e1 > 0 ; e1-- )
				{
				reg->dg_hi =
					(L_word) (reg->dg_hi & SIGN_BIT) |
					(L_word) ((reg->dg_hi & (MANTISSA_BITS >> 4)) << 4) ;
				reg->dg_hi |= (L_word) (reg->dg_lo >> 28) ;
				reg->dg_lo <<= 4 ;
				}
			FPU_ERROR( MOF )
			result = -1 ;		/*  return MOF error flag  */
			}
		/*  update new exponent value  */
	
		reg->dg_hi = (L_word) (reg->dg_hi & (SIGN_BIT | MANTISSA_BITS)) | (L_word)( (L_word) e2 << 24) ;
		}
	/*  Nova does -not- check true zero and status, Nova 4 & Eclipse do  */
	/*  let caller follow up on whatever is required...		*/
	/*  should we "inline" this code in a future rev? ... we now know
	 *  what different DG systems do...
	 */
	return ( result ) ;	/*  tell caller our final status  */
	}	/*  end of 'fpu_scale'  */


	/*==============================================================*/
	/*			      fpu_lfix				*/
	/*==============================================================*/

PUBLIC int fpu_lfix( FPU_reg * reg, L_word * value )
	{
	int		exp ;
	L_word		h ;
	L_word		l ;
	int		r ;

	/*--------------------------------------------------------------*/
	/*  Create 32-bit signed 'L_int' from FPU register value.	*/
	/*								*/
	/*  enter:	reg		internal reg structure ptr	*/
	/*		value		ptr to returned 16-bit 'S_word'	*/
	/*								*/
	/*  return:	-1		number is fraction, value is 0	*/
	/*		 0		number in range and OK		*/
	/*		 1		4-digit number but high bit set	*/
	/*				(FPU_MOF set)			*/
	/*		 2		number > 16^21, value is 0	*/
	/*				and FPU_MOF set			*/
	/*		 3		number > 16^4 and <= 16^21,	*/
	/*				value is low-order 31 bits,	*/
	/*				FPU_MOF set			*/
	/*								*/
	/*  FPU status set:	FPU_OVF					*/
	/*			FPU_UNF					*/
	/*			FPU_MOF					*/
	/*			FPU_ANY					*/
	/*								*/
	/*  WARNINGS:	FPU_EQZ, FPU_LTZ status flags are		*/
	/*		cleared, then FPU_LTZ set when negative.	*/
	/*		(DG does this but says it doesn't do this!)	*/
	/*								*/
	/*		FPU_MOF (& FPU_ANY) set if 31-bit number has	*/
	/*		high-order bit (bit 32) set.			*/
	/*								*/
	/*		OK, so this code could be optimized better!	*/
	/*								*/
	/*		32-bit signed number is -2,147,483,648 ...	*/
	/*		+2,147,483,647 (unlike some DG documentation!)	*/
	/*--------------------------------------------------------------*/

	*value = 0 ;
	exp = (((reg->dg_hi >> 24) & 0x7F) -  64) ;
	if ( exp <= 0 )
		{
		/*  number is fraction - no integer!  */

		return ( -1 ) ;
		}
	if (!CPU_IS_ANY_MV) {
	FPSR.status &= (S_word) ~(FPU_EQZ | FPU_LTZ) ;	/*  clear result flags */
	if ( (reg->dg_hi & SIGN_BIT) != 0 )
		{
		FPSR.status |= (S_word) FPU_LTZ ;
		}
	}
	if ( exp <= 8 )
		{
		/*  32 bits - probably will fit  */

		r = 0 ;					/*  assume good result	*/
		h =  (L_word) ((reg->dg_hi >> 20) & 0x0000000F) ;
		l =  (L_word) ((L_word) (reg->dg_hi << 12) | (L_word) (reg->dg_lo >> 20)) ;
		for ( ; (--exp) > 0 ; )
			{
			/*  shift left one hex digit at a time  */

			h = (h << 4) | (l >> 28) ;
			l = (l << 4) ;
			}

		if ( h & SIGN_BIT )
			{
			if ( reg->dg_hi & SIGN_BIT )
				{
				if ( h != 0x80000000 )
					{
					h &= 0x7FFFFFFF ;
					h  = - (L_int) h ;
					FPU_ERROR(MOF);
					r = 1 ;
					}
				}
			else  /*  number is positive  */
				{
				h &= 0x7FFFFFFF ;
				FPU_ERROR(MOF);
				r = 1 ;
				}
			}
		else /* only 31 bits */ if ( reg->dg_hi & SIGN_BIT )
			{
			h = - (L_int) h ;
			}

		*value = h ;
		return ( r ) ;
		}

	if ( exp > 21 )
		{
		/*  number alignment too large for 32-bit L_word, so	*/
		/*  set MOF and return (value already set to 0)		*/

		FPU_ERROR(MOF);
		return ( 2 ) ;
		}

	/*  exponent between 5-21, so some (hex) digits may survive...	*/

	h =  (reg->dg_hi << 8) | (reg->dg_lo >> 24) ;
	l =  (reg->dg_lo << 8) ;

	for ( exp -= 8 ; exp > 0 ; exp-- )
		{
		h  = (h <<= 4) | (l >> 28) ;
		l <<= 4 ;
		}

	h &= 0x7FFFFFFF ;			/* mask down to 31 bits	*/
	if ( reg->dg_hi & SIGN_BIT )
		{
		/*  negate value  */

		h = - (L_int) h ;
		}
	*value = h ;
	FPU_ERROR(MOF);
	return ( 3 ) ;
	}	/*  end of 'fpu_lfix'  */


	/*==============================================================*/
	/*			       fpu_fix				*/
	/*==============================================================*/

PUBLIC int fpu_fix( FPU_reg * reg, S_word * value )
	{
	int		exp ;
	L_word		h ;
	L_word		l ;
	S_word		v ;
	int		r ;

	/*--------------------------------------------------------------*/
	/*  Create 16-bit signed S_int from FPU register value.		*/
	/*								*/
	/*  enter:	reg		internal reg structure ptr	*/
	/*		value		ptr to returned 16-bit 'S_word'	*/
	/*								*/
	/*  return:	-1		number < 0, value is 0 and OK	*/
	/*		 0		number in range and OK		*/
	/*		 1		4-digit number but high bit set	*/
	/*				(FPU_MOF set)			*/
	/*		 2		number > 16 ^ 15, value is 0	*/
	/*				and FPU_MOF set			*/
	/*		 3		number > 16^4 and <= 16^15,	*/
	/*				value is low-order 15 bits,	*/
	/*				FPU_MOF set			*/
	/*								*/
	/*  WARNINGS:	FPU_EQZ, FPU_LTZ status flags are		*/
	/*		cleared, then FPU_LTZ set when negative.	*/
	/*		(DG does this but says it doesn't do this!)	*/
	/*								*/
	/*		The MV requires that the Z and N flags be	*/
	/*		left alone!					*/
	/*								*/
	/*		FPU_MOF (& FPU_ANY) set if 4-digit number has	*/
	/*		high-order bit set.				*/
	/*								*/
	/*		OK, so this code could be optimized better!	*/
	/*								*/
	/*		16-bit signed number is -32,768 ... +32,767	*/
	/*		(unlike some DG documentation!)			*/
	/*--------------------------------------------------------------*/

	*value = 0 ;					/*  init value	*/
	exp = (((reg->dg_hi >> 24) & 0x7F) -  64) ;
	if ( exp <= 0 )
		{
		/*  number is less than zero, so return with flag and 0	*/

		return ( -1 ) ;
		}
	if (!CPU_IS_ANY_MV)
		{
		FPSR.status &= (S_word) ~(FPU_EQZ | FPU_LTZ) ; /*  clear flags */
		if ( reg->dg_hi & SIGN_BIT )
			{
			FPSR.status |= (S_word) FPU_LTZ ;		/*  # is neg	*/
			}
		}
	if ( exp <= 4 )
		{
		/*  all digits might fit into 16-bit register (except sign?)  */

		r = 0 ;					/*  assume good result	*/
		h = (reg->dg_hi >> 8) & 0x0000FFFF ;	/*  isolate 4 digits	*/
		h = (h << (exp << 2) ) ;		/*  shift left # digits	*/
		v = (S_word) (h >> 16) ;		/*  move to 16 bits	*/
		if ( (v & 0x8000) != 0 )
			{
			if ( reg->dg_hi & SIGN_BIT )
				{
				if ( v != 0x8000 )
					{
					v &= 0x7FFF ;
					v  = (S_word) ( - (S_int) v ) ;
					FPU_ERROR(MOF);
					r = 1 ;
					}
				}
			else  /*  number is positive  */
				{
				v &= 0x7FFF ;
				FPU_ERROR(MOF);
				r = 1 ;
				}
			}
		else /* only 15 bits */ if ( reg->dg_hi & SIGN_BIT )
			{
			v = (S_word) ( - (S_int) v ) ;
			}

		*value = v ;
		return ( r ) ;
		}
	if ( exp > 21 )
		{
		/*  number alignment too large for 32-bit L_word, so	*/
		/*  set MOF and return (value already set to 0)		*/

		FPU_ERROR(MOF);
		return ( 2 ) ;
		}

	/*  exponent between 5-21, so some (hex) digits may survive...	*/

	h = (reg->dg_hi << 8) | (reg->dg_lo >> 24) ;
	l = (reg->dg_lo << 8) ;

	for ( exp -= 4 ; exp > 0 ; exp-- )
		{
		h  = (h <<= 4) | (l >> 28) ;
		l <<= 4 ;
		}

	v  = (S_word) (h >> 16) ;		/*  move to 16 bits	*/
	v &= 0x7FFF ;				/*  mask down to 15 bits*/
	if ( reg->dg_hi & SIGN_BIT )
		{
		/*  negate value  */

		v = (S_word) - (S_int) v ;
		}
	*value = v ;
	FPU_ERROR(MOF);

	return ( 3 ) ;
	}	/*  end of 'fpu_fix'  */


	/*==============================================================*/
	/*			     fpu_integerize			*/
	/*==============================================================*/

PUBLIC int fpu_integerize( FPU_reg * reg )
	{
	int		exp ;
	static L_word	hi_mask[ 13 ] =
		{
		0xFFF00000,  0xFFFF0000,  0xFFFFF000,  0xFFFFFF00,  0xFFFFFFF0,
		0xFFFFFFFF,  0xFFFFFFFF,  0xFFFFFFFF,  0xFFFFFFFF,  0xFFFFFFFF,
		0xFFFFFFFF,  0xFFFFFFFF,  0xFFFFFFFF
		} ;
	static L_word	lo_mask[ 13 ] = 
		{
		0x00000000,  0x00000000,  0x00000000,  0x00000000,  0x00000000,
		0x00000000,  0xF0000000,  0xFF000000,  0xFFF00000,  0xFFFF0000,
		0xFFFFF000,  0xFFFFFF00,  0xFFFFFFF0
		} ;

	/*--------------------------------------------------------------*/
	/*								*/
	/*  enter:	reg		ptr to FPU register		*/
	/*								*/
	/*  exit:	 0		normalized OK (always for now)	*/
	/*								*/
	/*  Note:	Original values updated with normalized	value.	*/
	/*		FPU register is normalized.			*/
	/*		Set FPU_ANY and FPU_UNF flags if underflow.	*/
	/*--------------------------------------------------------------*/

	exp = ((reg->dg_hi >> 24) & 0x7F) ;

	if ( exp <= 64 )
		{
		/*  only fraction - force register to true zero  */

		reg->dg_hi = reg->dg_lo = 0 ;
		FPSR.status = (S_word) ((FPSR.status & ~(FPU_EQZ | FPU_LTZ)) | FPU_EQZ) ;
		return ( 0 ) ;
		}
	exp -= 65 ;		/*  adjust for offset  */
	if ( exp < 13 )
		{
		/*   exponent in range of 0 - 12, mask off fraction part  */

		reg->dg_hi &= (L_word) hi_mask[exp] ;
		reg->dg_lo &= (L_word) lo_mask[exp] ;
		}

	fpu_normalize( reg ) ;
	FPSR.status = (S_word) (FPSR.status & ~(FPU_EQZ | FPU_LTZ)) ;
	if ( (reg->dg_hi & MANTISSA_BITS) == 0 )
		{
		FPSR.status |= (S_word) FPU_EQZ ;
		}
	if ( (reg->dg_hi & SIGN_BIT) != 0 )
		{
		FPSR.status |= (S_word) FPU_LTZ /* $$$ */ ;
		}
	return ( 0 ) ;
	}	/*  end of 'fpu_integerize'  */



	/*==============================================================*/
	/*			      fpu_float				*/
	/*==============================================================*/

PUBLIC int fpu_float( FPU_reg * reg )
	{
	L_word		h ;
	int		exp ;
	L_word		sign ;

	/*--------------------------------------------------------------*/
	/*  Convert fixed-point, signed 32-bit number (integer) in	*/
	/*  'reg->dg_hi' to double-precision floating point number.	*/
	/*								*/
	/*  enter:	reg		internal reg structure ptr,	*/
	/*				'dg_hi' contains 32-bit signed	*/
	/*				integer				*/
	/*								*/
	/*  return:	0		always good return at this time	*/
	/*								*/
	/*  WARNING(s):	OK, so this code could be optimized better!	*/
	/*--------------------------------------------------------------*/

	FPSR.status &= (S_word) ~(FPU_EQZ | FPU_LTZ) ;	/*  clear flags	*/
	reg->dg_lo = 0 ;
	if ( (h=reg->dg_hi) != 0 )
		{
		if ( (sign = (L_word) (h & SIGN_BIT)) != 0 )
			{
			h = - (L_int) h ;
			}

		/*  normalize the result  */

		for ( exp = 0110 ; (h & 0xF0000000) == 0 ; )
			{
			exp-- ;
			h <<= 4 ;
			}
		reg->dg_hi = (L_word) (h >>  8) | (L_word) (exp << 24) | (L_word) sign ;
		reg->dg_lo = (L_word) (h << 24) ;
		}
	return ( 0 ) ;
	}	/*  end of 'fpu_float'  */


	/*==============================================================*/
	/*			     fpu_compare			*/
	/*==============================================================*/

PUBLIC int fpu_compare( FPU_reg * reg1, FPU_reg * reg2 )
	{
	/*--------------------------------------------------------------*/
	/*  Compare two FPU accumulators, return our determination.	*/
	/*								*/
	/*  enter:	reg1		first accumulator pointer	*/
	/*		reg2		second accumulator pointer	*/
	/*								*/
	/*  return:	-1		reg1 < reg2			*/
	/*		 0		reg1 = reg2			*/
	/*		 1		reg1 > reg2			*/
	/*								*/
	/*  Notes:	Of course, standard assumption of normalized	*/
	/*		register info exists.				*/
	/*--------------------------------------------------------------*/

	if ( ((L_word) (reg1->dg_hi & SIGN_BIT) + (L_word) (reg2->dg_hi & SIGN_BIT)) != (L_word) 0 )
		{
		/*  signs are different (above code XORs signs)  */

		if ( ! (reg1->dg_hi & SIGN_BIT) )
			{
			/*  reg1 > reg2  */

			return ( 1 ) ;
			}
		return ( -1 ) ;
		}
	/*  same signs, check exponents  */
	/*  (maybe swap reg pointers depending upon sign, eh?)  */

	if ( (reg1->dg_hi & SIGN_BIT) != 0 )
		{
		register FPU_reg *	tmp ;

		/*  reg1 is negative, so swap registers for testing  */

		tmp  = reg1 ;
		reg1 = reg2 ;
		reg2 = tmp ;
		}

	if ( (reg1->dg_hi & EXPONENT_BITS) < (reg2->dg_hi & EXPONENT_BITS) )
		{
		/*  'reg1' exponent < 'reg2' exponent  */

		return ( -1 ) ;
		}
	if ( (reg1->dg_hi & EXPONENT_BITS) > (reg2->dg_hi & EXPONENT_BITS) )
		{
		/*  'reg1' exponent > 'reg2' exponent  */

		return ( 1 ) ;
		}

	/*  same sign, same exponent, check mantissas  */

	if ( (reg1->dg_hi & MANTISSA_BITS) < (reg2->dg_hi & MANTISSA_BITS) )
		{
		/*  'reg1' mantissa < 'reg2' mantissa  */

		return ( -1 ) ;
		}
	if ( (reg1->dg_hi & MANTISSA_BITS) > (reg2->dg_hi & MANTISSA_BITS) )
		{
		/*  'reg1' mantissa > 'reg2' mantissa  */

		return ( 1 ) ;
		}

	/*  same sign, same exponent, same high-order mantissas  */

	if ( reg1->dg_lo < reg2->dg_lo )
		{
		/*  'reg1' mantissa < 'reg2' mantissa  */

		return ( -1 ) ;
		}
	if ( reg1->dg_lo > reg2->dg_lo )
		{
		/*  'reg1' mantissa > 'reg2' mantissa  */

		return ( 1 ) ;
		}

	/*  everything is identical!  */

	return ( 0 ) ;
	}	/*  end of 'fpu_compare'  */


	/*==============================================================*/
	/*			       fpu_halve			*/
	/*==============================================================*/

PUBLIC int fpu_halve( FPU_reg * reg )
	{
	int		exp ;
	L_word		h ;
	L_word		l ;

	/*--------------------------------------------------------------*/
	/*  Divide a double-precision DG floating point register by 2.	*/
	/*								*/
	/*  enter:	reg		ptr to FPU register		*/
	/*								*/
	/*  exit:	 0		normalized OK			*/
	/*		-1		underflow occurred, FPU_UNF set	*/
	/*								*/
	/*  Note:	original values updated with normalized	value	*/
	/*								*/
	/*		Sets FPU_ANY and FPU_UNF if underflow		*/
	/*--------------------------------------------------------------*/

	h   = (L_word) (reg->dg_hi << 8) | (L_word) (reg->dg_lo >> 24) ;
	l   = (L_word) (reg->dg_lo << 8) ;
	exp = ((reg->dg_hi >> 24) & 0x7F) ;

	/*  divide by two  */

	l   = (L_word) ((L_word) (l >> 1) | (L_word) (h << 31)) ;
	h >>= 1 ;

	/*  now normalize the whole thing  */

	if ( (h & 0xF0000000) == 0 )
		{
		if ( (h | l) == 0 )
			{
			/*  set number to "true zero"  */

			reg->dg_hi = reg->dg_lo = 0 ;
			}
		else
			{
			while ( ((h | l) != 0) && ((h & 0xF0000000) == 0) )
				{
				h  = (h <<= 4) | (l >> 28) ;
				l <<= 4 ;
				exp-- ;
				}
			if ( exp < 0 )
				{
				exp += 128 ;

				reg->dg_hi = (reg->dg_hi & SIGN_BIT) | (exp << 24) | (h >> 8) ;
				reg->dg_lo = (h << 24) | (l >> 8) ;

				FPU_ERROR( UNF )
				return ( -1 ) ;
				}
			}
		}

	MVFPU_ROUND_DP (reg, h, l);

	reg->dg_hi = (reg->dg_hi & SIGN_BIT) | (exp << 24) | (h >> 8) ;
	reg->dg_lo = (h << 24) | (l >> 8) ;
	return ( 0 ) ;
	}	/*  end of 'fpu_halve'  */



	/*==============================================================*/
	/*			   fpu_round_dp_sp			*/
	/*==============================================================*/

PUBLIC int fpu_round_dp_sp( FPU_reg * src, FPU_reg * dst )
	{
	L_word		h, l ;
	int		exp ;
	int		sign ;

	/*--------------------------------------------------------------*/
	/*  Truncate or round the DP src number to the SP destination.	*/
	/*								*/
	/*  Rounding only takes place if an MV processor and the FPU	*/
	/*  status RND (round) flag is set, otherwise the result is	*/
	/*  truncated.							*/
	/*								*/
	/*	current rev only returns '0', UNF or OVF flag may	*/
	/*	be set.							*/
	/*								*/
	/*		set FPU_UNF if exponent underflow		*/
	/*		set FPU_OVF if exponent overflow		*/
	/*--------------------------------------------------------------*/

	sign = (src->dg_hi >> 31) ;
	exp  = (src->dg_hi >> 24) & 0x7F ;
	h    = (L_word) (src->dg_hi & MANTISSA_BITS) ;
	l    = (L_word)  src->dg_lo ;

	FPSR.status &= ~(EFPU_Z | EFPU_N);

	if ( (h & 0x00F00000) == 0 )
		{
		if ( (h | l) == 0 )
			{
			/*  set number to "true zero"  */

			dst->dg_hi = dst->dg_lo = 0 ;
			FPSR.status |= EFPU_Z;
			return ( 0 ) ;
			}

		/*  not zero - normalize DP mantissa  */

		while ( ((h | l) != 0) && ((h & 0x00F00000) == 0) )
			{
			h  = (h <<= 4) | (l >> 28) ;
			l <<= 4 ;
			exp-- ;
			}
		}

	if ( (FPSR.status & EFPU_RND) && CPU_IS_ANY_MV )
		{
		/*  don't adjust if low-order is < 0x80000000L  */

		if ( (L_word) l == 0x80000000L )
			{
			h = (L_word) (h + (h & 0x00000001L)) ;
			}
		else if ( (L_word) l > 0x80000000L )
			{
			h = (L_word) (h + 0x00000001L) ;
			}
		if ( h & 0x0F000000L )
			{
			/*  mantissa overflow  */

			h >>= 4 ;
			++exp ;
			}
		if ( exp < 0 )
			{
			exp += 128 ;
			FPU_ERROR( UNF )
			}
		if ( exp > 127 )
			{
			exp -= 128 ;
			FPU_ERROR( OVF )
			}
		}
	dst->dg_hi = (L_word) ((sign << 31) | (exp << 24) | (h & MANTISSA_BITS)) ;
	dst->dg_lo = 0L ;

	if ((h & MANTISSA_BITS) == 0)	FPSR.status |= EFPU_Z;
	if (sign)			FPSR.status |= EFPU_N;

	return ( 0 ) ;
	}	/*  end of 'fpu_round_dp_sp'  */


#if ! defined(TARGET_MV)

#define	NFPU_UPDATE_DONE	if ( CPU_IS_ANY_NOVA ) \
				    if ( FPSR.status & (FPU_OVF | FPU_UNF | FPU_DVZ) ) \
					{ \
					DEV_CLEAR_BUSY( &fpu3_dev ) \
					DEV_SET_DONE( &fpu3_dev ) \
					DEV_UPDATE_INTR \
					}
#else

#define	NFPU_UPDATE_DONE	

#endif


	/*==============================================================*/
	/*			   fpu_reg_status			*/
	/*==============================================================*/

PUBLIC S_word fpu_reg_status( FPU_reg * r )
	{
	/*--------------------------------------------------------------*/
	/*  Common routine to set the Nova or Eclipse FPU status bits	*/
	/*  reflecting the state of the FPU register passed.		*/
	/*								*/
	/*  Set common FPU_EQZ | FPU_LTZ status flags based on the	*/
	/*  value of the FPU register specified.  If we are any type	*/
	/*  of Nova then set the Nova-specific NFPU_GTZ flag as needed.	*/
	/*  [OVF|UNF|DVZ|MOF] flags remain unmodified, as are other	*/
	/*  unused bits.						*/
	/*								*/
	/*  Set FPU_ANY according to the [OVF|UNF|DVZ|MOF] flags.	*/
	/*  If any Nova and fault exists, then set the various FPU	*/
	/*  device flags as appropriate					*/
	/*--------------------------------------------------------------*/

	FPSR.status &= (CPU_IS_ANY_NOVA)?
			/* Nova    */   ~(NFPU_GTZ | FPU_EQZ | FPU_LTZ)
			/* Eclipse */ : ~(FPU_EQZ            | FPU_LTZ) ;
	if ( r->dg_hi & SIGN_BIT )
		{
		FPSR.status |= FPU_LTZ ;
		}
	if ( (r->dg_lo == 0L) && ((r->dg_hi & MANTISSA_BITS) == 0L) )
		{
		FPSR.status |= FPU_EQZ ;
		}
	else if ( CPU_IS_ANY_NOVA )
		{
		/*  (Eclipses don't have this flag)  */
		FPSR.status |= NFPU_GTZ ;
		}

	/*  set FPU_ANY if any of [OVF | UNF | DVZ | MOF] flags set  */

	FPSR.status &= ~FPU_ANY ;
	if ( FPSR.status & (FPU_OVF | FPU_UNF | FPU_DVZ | FPU_MOF) )
		{
		/*  exponent overflow, exponent underflow, divide by zero or
		 *  mantissa overflow set:  say that Done should be set
		 */

		FPSR.status |= FPU_ANY ;
		NFPU_UPDATE_DONE
		}
	return ( FPSR.status ) ;
	}	/*  end of 'fpu_reg_status'  */


	/*==============================================================*/
	/*			   fpu_get_status			*/
	/*==============================================================*/

PUBLIC S_word fpu_get_status( void )
	{
	if ( CPU_IS_ANY_MV )
		{
		return( (S_word) ((FPSR.status & ~EFPU_FPMOD) | (fpu_model & EFPU_FPMOD)) ) ;
		}
	if ( CPU_IS_ANY_ECLIPSE )
		{
		}
	else
		{
		}
	return ( FPSR.status ) ;	/*  FIXME  */
	}	/*  end of 'fpu_get_status'  */


	/*==============================================================*/
	/*			   fpu_set_status			*/
	/*==============================================================*/

PUBLIC S_word fpu_set_status( S_word statum )
	{
	/*  check/set EQZ/GTZ/LTZ bits  */

	if (CPU_IS_ANY_MV)
		{
		/*------------------------------------------------------*/
		/*			     MV				*/
		/*------------------------------------------------------*/

		statum = (S_word) ((statum & (EFPU_ERROR_BITS | EFPU_TE | EFPU_Z | EFPU_N | EFPU_RND | EFPU_RES)) | (fpu_model & EFPU_FPMOD)) ;
							/*  B9-B11 <--- 0  */
		/* FPSR.status2 = 0 ;  /*  ($$$: should this really be here?)  */

		sp_rt_mask	=	/*  set FPU masks based on rounding flag  */
		dp_rt_mask	=
		sp_div_mask	=
		dp_div_mask	= (statum & EFPU_RND)? MVFPU_RND_MASK : MVFPU_NO_RND_MASK ;
		/*  EFPU_ANY gets checked/set below  */
		}
	else if (CPU_IS_ANY_ECLIPSE)
		{
		/*------------------------------------------------------*/
		/*			  Eclipse			*/
		/*------------------------------------------------------*/

		if ( (statum & FPU_EQZ) != 0 )
			{
			/*
			if ( (statum & NFPU_GTZ) != 0 )
				{
				vc_error( "FPU EQZ and GTZ both set" ) ;
				}
			if ( (statum & NFPU_LTZ) != 0 )
				{
				vc_error( "FPU EQZ and LTZ both set" ) ;
				}
			 */
			/*  S/120 lets N & Z flags be set simultaneously
			statum = (S_word) ((statum & ~(FPU_Z | FPU_N)) | FPU_Z) ;
			 */
			}
		else /* EQZ = 0 */  if ( (statum & FPU_LTZ) != 0 )
			{
			/*
			if ( (statum & NFPU_GTZ) != 0 )
				{
				vc_error( "FPU LTZ and GTZ both set" ) ;
				}
			 */
			statum = (S_word) ((statum & ~(FPU_EQZ | FPU_LTZ)) | FPU_LTZ) ;
			}

		/*  check/set OVF/UNF/DVZ/MOF flags  */

		if ( (statum & FPU_OVF) != 0 )
			{
			if ( (statum & (FPU_UNF | FPU_DVZ | FPU_MOF)) != 0 )
				{
				/*
				vc_error( "FPU OVF and other flags set" ) ;
				 */
				}
			}
		else if ( (statum & FPU_UNF) != 0 )
			{
			if ( (statum & (FPU_OVF | FPU_DVZ | FPU_MOF)) != 0 )
				{
				/*
				vc_error( "FPU UNF and other flags set" ) ;
				 */
				}
			}
		else if ( (statum & FPU_DVZ) != 0 )
			{
			if ( (statum & (FPU_UNF | FPU_OVF | FPU_MOF)) != 0 )
				{
				/*
				vc_error( "FPU DVZ and other flags set" ) ;
				 */
				}
			}
		else if ( (statum & FPU_MOF) != 0 )
			{
			if ( (statum & (FPU_UNF | FPU_DVZ | FPU_OVF)) != 0 )
				{
				/*
				vc_error( "FPU MOF and other flags set" ) ;
				 */
				}
			}
		}
	else
		{
		/*------------------------------------------------------*/
		/*			    Nova			*/
		/*------------------------------------------------------*/

		statum &= NFPU_MASK ;
		if ( statum & NFPU_EQZ )
			{
			/*
			if ( (statum & NFPU_GTZ) != 0 )
				{
				vc_error( "FPU EQZ and GTZ both set" ) ;
				}
			if ( (statum & NFPU_LTZ) != 0 )
				{
				vc_error( "FPU EQZ and LTZ both set" ) ;
				}
			 */
			statum = (S_word) ((statum & ~(NFPU_GTZ | NFPU_LTZ)) | NFPU_EQZ) ;
			}
		else /* EQZ = 0 */  if ( statum & NFPU_LTZ )
			{
			/*
			if ( (statum & NFPU_GTZ) != 0 )
				{
				vc_error( "FPU LTZ and GTZ both set" ) ;
				}
			 */
			statum = (S_word) ((statum & ~(NFPU_GTZ | NFPU_EQZ)) | NFPU_LTZ) ;
			}
		else /* LTZ = 0 */ if ( ! (statum & NFPU_GTZ) )
			{	/*  all zeros  */
			statum |= NFPU_GTZ ;	/*  force to GTZ  */
			}

		/*  check/set OVF/UNF/DVZ/MOF flags  */

		if ( statum & NFPU_OVF )
			{
			if ( (statum & (NFPU_UNF | NFPU_DVZ | NFPU_MOF)) != 0 )
				{
				/*
				vc_error( "FPU OVF and other flags set" ) ;
				 */
				}
			}
		else if ( statum & NFPU_UNF )
			{
			if ( (statum & (NFPU_OVF | NFPU_DVZ | NFPU_MOF)) != 0 )
				{
				/*
				vc_error( "FPU UNF and other flags set" ) ;
				 */
				}
			}
		else if ( statum & NFPU_DVZ )
			{
			if ( statum & (NFPU_UNF | NFPU_OVF | NFPU_MOF) )
				{
				/*
				vc_error( "FPU DVZ and other flags set" ) ;
				 */
				}
			}
		else if ( statum & NFPU_MOF )
			{
			if ( statum & (NFPU_UNF | NFPU_DVZ | NFPU_OVF) )
				{
				/*
				vc_error( "FPU MOF and other flags set" ) ;
				 */
				}
			}
		}

	/*  set ANY if (OVF | UNF | DVZ | MOF) set  */

	statum &= (S_word) ~FPU_ANY ;
	if ( (statum & (FPU_OVF | FPU_UNF | FPU_DVZ | FPU_MOF)) != 0 )
		{
		/*  exponent overflow, exponent underflow, divide by zero or
		 *  mantissa overflow set:  say that Done should be set
		 */

		statum |= FPU_ANY ;
		NFPU_UPDATE_DONE
		}
	FPSR.status = statum ;
	return ( FPSR.status ) ;
	}	/*  end of 'fpu_set_status'  */


	/*==============================================================*/
	/*			   fpu_error				*/
	/*==============================================================*/

PUBLIC void fpu_error( unsigned flag )
	{
	/*--------------------------------------------------------------*/
	/*  Common routine to set the FPU error bits.			*/
	/*								*/
	/*  If an MV, the FPPC is set, if appropriate.			*/
	/*--------------------------------------------------------------*/

	if ( CPU_IS_ANY_MV )
	    {
/*
**  On the MV FPU, if the INV (Input Argument Error) bit gets set,
**  the INP field also gets set to indicate the type of input argument.
**
**  For non-intrinsic instructions, this is the Nova/Eclipse divide by
**  zero error and INP is set to zero.
**
**  For intrinsic instructions, the INP field can receive various codes.
**
**  NOTE: Since we don't implement the intrinsic instructions yet, we just
**  set INP to zero.  This will have to be changed when intrinsic instructions
**  are implemented.
*/
	    if (flag == EFPU_INV && !(FPSR.status & EFPU_INV))
		{
		FPSR.status2 &= ~MVFPU_INP;
		}
	    if ( ((FPSR.status & FPU_ANY) == 0) || (FPSR.fppc == 0) )
		{
		FPSR.fppc = lastPC ;
		if (FPSR.status & EFPU_TE)
			{
			FPU_FaultPending = TRUE ;
			FPSR.status &= (~EFPU_TE) ;	//bkr - clear TE flag
			}
		}
	    }
	FPSR.status |= (FPU_ANY | flag);
	}


#if defined(TARGET_MV)

	/*==============================================================*/
	/*			   fpu_load_status			*/
	/*==============================================================*/

PUBLIC void mvfpu_load_status( unsigned address )
	{

	/*  Note: calling code is responsible for checking for FPU trap after
	 *        status is updated; i.e. use EFPU_TRAP_CHECK
	 */

	FPU_SET_STATUS(GETMEM16( address +0 )) ;
	FPSR.status2 = GETMEM16( address +1 ) & 0x000F ;
	FPSR.fppc    = GETMEM32( address +2 ) & ~MSB32 ;
	}


	/*==============================================================*/
	/*			   fpu_store_status			*/
	/*==============================================================*/

PUBLIC void mvfpu_store_status ( unsigned address )
	{
	SETMEM16( address + 0, FPSR.status  ) ;
	SETMEM16( address + 1, FPSR.status2 ) ;
	SETMEM32( address + 2, FPSR.fppc    ) ;
	}


#endif	/*  TARGET_MV  */

	/*==============================================================*/
	/*			       fpu_reset			*/
	/*==============================================================*/

PUBLIC int fpu_reset( void )
	{
	/*  currently same as Eclipse FCLE instruction  */

#if	defined(TARGET_MV)

	if ( CPU_IS_ANY_MV )
		{
		/*--------------------------------------*/
		/*		  MV momma		*/
		/*--------------------------------------*/

		fpu_set_status( (S_word) fpu_model ) ;	/*  set guard masks as required	*/
		}
#else
	else if ( CPU_IS_ANY_ECLIPSE )
		{
		/*--------------------------------------*/
		/*		Eclipse setup		*/
		/*--------------------------------------*/

		if ( fpu_model < 0 )
			{
			fpu_model = (CPU_IS_ECLIPSE_S120)? EFPU_MODEL_120 : EFPU_MODEL_140 ;
			}
		{
		/*  Eclipse S/120 doesn't clear all bits, S/140 does (?) */
		FPSR.status &= (CPU_IS_ECLIPSE_S120)?
				 (FPSR.status & (FPU_ANY | FPU_OVF | FPU_UNF | FPU_DVZ | FPU_MOF | FPU_EQZ | FPU_LTZ))
				: 0 ;
		FPSR.status |= (fpu_model & EFPU_FPMOD) ;
		}

		sp_rt_mask	= EFPU_SP_RT_MASK ;	/*  assume Eclipse FPU	*/
		dp_rt_mask	= EFPU_DP_RT_MASK ;	/*  masks default, Nova	*/
		sp_div_mask	= EFPU_SP_DIV_MASK ;	/*  init routine mods	*/
		dp_div_mask	= EFPU_DP_DIV_MASK ;	/*  these as needed	*/
		fpu3_dev.intbit	= 02000 ;		/*  reset bit in case	*/
							/*  Nova as last used	*/
		}
	else if ( CPU_IS_NOVA )
		{
		/*--------------------------------------*/
		/*		standard Nova		*/
		/*--------------------------------------*/

		FPSR.status	= 0 ;
		sp_rt_mask	= NFPU_SP_RT_MASK ;	/*  assume Nova		*/
		dp_rt_mask	= NFPU_DP_RT_MASK ;
		sp_div_mask	= NFPU_SP_DIV_MASK ;
		dp_div_mask	= NFPU_DP_DIV_MASK ;
		NFPU_SET_INTBIT				/*  reset FPU int bit	*/
		}
	else  /*  ($$$ should we explicitly check for Nova 3, 4?)  */
		{
		/*--------------------------------------*/
		/*	     Nova 3 or Nova 4		*/
		/*--------------------------------------*/

		FPSR.status	= 0 ;
		sp_rt_mask	= N4FPU_SP_RT_MASK ;	/*  assume Nova 3 or 4	*/
		dp_rt_mask	= N4FPU_DP_RT_MASK ;
		sp_div_mask	= N4FPU_SP_DIV_MASK ;
		dp_div_mask	= N4FPU_DP_DIV_MASK ;
		NFPU_SET_INTBIT				/*  reset FPU int bit	*/
		}

#endif	/*  TARGET_EMV  */

	return ( 0 ) ;
	}	/*  end of 'fpu_reset'  */


	/*==============================================================*/
	/*			       fpu_term				*/
	/*==============================================================*/

PUBLIC int fpu_term( void )
	{
	return ( 0 ) ;
	}	/*  end of 'fpu_term'  */


	/*==============================================================*/
	/*			       fpu_init				*/
	/*==============================================================*/

PUBLIC int fpu_init( void )
	{
	fpu_reset() ;
	return ( 0 ) ;
	}	/*  end of 'fpu_init'  */

#if	defined(_DOCUMENTATION_)

	- Data General Nova parameter tapes -

.DFLS	floating load or store using index
.DFLM	floating load or store using index and field
.DISD	instruction using ACs and ACd
.DIAC	instruction using AC
.DUSR	constant


;*******************************************************************
;		NFPID.SR:
;		NOVA AND ECLIPSE FLOATING POINT INSTRUCTION DEFINITIONS
;	REV 01	12/27/79
;COPYRIGHT (C) DATA GENERAL CORPORATION, 1979, 1980 ALL RIGHTS RESERVED
;**********************************************************************

;******************************************************************
;		FLOATING POINT INSTRUCTIONS FOR REAL NOVAS
;******************************************************************
;		I/O DEVICE CODES FOR FPU

.DUSR	FPU=		76	;FLOATING POINT PRIMARY CONTROL
.DUSR	FPU1=		74	;FLOATING POINT SINGLE PRECISION
.DUSR	FPU2=		75	;FLOATING POINT DOUBLE PRECISION
	AC=		0	;DUMMY AC NUMBER

;		MEMORY REFERENCE INSTRUCTIONS

.DIAC	.FLDS=	DOBP	AC,FPU1	;LOAD SINGLE
.DIAC	.FLDD=	DOBP	AC,FPU2	;LOAD DOUBLE
.DIAC	.FSRS=	DOBS	AC,FPU1	;STORE SINGLE
.DIAC	.FSRD=	DOBS	AC,FPU2	;STORE DOUBLE

;		ARITHMETIC INSTRUCTIONS

.DIAC	.FAS=	DOA	AC,FPU1	;ADD SINGLE
.DIAC	.FAD=	DOA	AC,FPU2	;ADD DOUBLE
.DIAC	.FSS=	DOAS	AC,FPU1	;SUBRACT SINGLE
.DIAC	.FSD=	DOAS	AC,FPU2	;SUBTRACT DOUBLE
.DIAC	.FMS=	DOAP	AC,FPU1	;MULTIPLY SINGLE
.DIAC	.FMD=	DOAP	AC,FPU2	;MULTIPLY DOUBLE
.DIAC	.FDS=	DOAC	AC,FPU1	;DIVIDE SINGLE
.DIAC	.FDD=	DOAC	AC,FPU2	;DIVIDE DOUBLE

;		TEMP INSTRUCTIONS

.DUSR	.FMFT=	NIOP	FPU2	;MOVE FPAC TO TEMP
.DUSR	.FMTF=	NIOC	FPU2	;MOVE TEMP TO FPAC
.DUSR	.FATS=	DOC	0,FPU1	;ADD TEMP SINGLE
.DUSR	.FATD=	DOC	0,FPU2	;ADD TEMP DOUBLE
.DUSR	.FSTS=	DOCS	0,FPU1	;SUBTRACT TEMP SINGLE
.DUSR	.FSTD=	DOCS	0,FPU2	;SUBTRACT TEMP DOUBLE
.DUSR	.FMTS=	DOCP	0,FPU1	;MULTIPLY TEMP SINGLE
.DUSR	.FMTD=	DOCP	0,FPU2	;MULTIPLY TEMP DOUBLE
.DUSR	.FDTS=	DOCC	0,FPU1	;DIVIDE TEMP SINGLE
.DUSR	.FDTD=	DOCC	0,FPU2	;DIVIDE TEMP DOUBLE

;		SHIFT AND LOGICAL INSTRUCTIONS

.DUSR	.FABS=	NIOP	FPU1	;MAKE ABSOLUTE VALUE
.DUSR	.FCLR=	NIOS	FPU1	;CLEAR FPAC
.DIAC	.FLDX=	DOBC	AC,FPU2	;LOAD EXPONENT
.DUSR	.FNEG=	NIOC	FPU1	;NEGATE
.DUSR	.FNRM=	NIOS	FPU2	;NORMALIZE
.DIAC	.FSCL=	DOB	AC,FPU2	;SCALE
.DIAC	.FHWD=	DIA	AC,FPU1	;READ HIGH WORD

;		STATUS INSTRUCTIONS

.DIAC	.FRST=	DIAC	AC,FPU	;READ STATUS
.DIAC	.FWST=	DOA	AC,FPU	;WRITE STATUS

	.EOT


	---------------------------------------------------------------

				Nova FPU functions
				==================

	      { 2 }
	load  { 4 } words from @mem[acc]

	      { 2 }
	store { 4 } words to   @mem[acc]

	    { FTEMP       }
	add { { 2 }       } to FPAC
	    { { 4 } words }

	    { FTEMP       }
	sub { { 2 }       } from FPAC
	    { { 4 } words }

	    { FTEMP       }
	mul { { 2 }       } by FPAC
	    { { 4 } words }

	    { FTEMP       }
	div { { 2 }       } into FPAC
	    { { 4 } words }

	move FTEMP <-----> FPAC
	abs FPAC
	clear FPAC
	load exp to FPAC
	normalize FPAC
	negate FPAC
	read high word FPAC
	scale FPAC
	read/write FPSR status


				Nova FPU functions
				==================

				      single	      double
	load
	store
	add memory
	subtract memory
	multiply memory
	divide memory

	move FPAC to TEMP		---
	move TEMP to FPAC		---

	add TEMP to FPAC
	subtract TEMP from FPAC
	multiply TEMP by FPAC
	divide TEMP by FPAC
				---------------------------------------
	absolute
	clear
	load exponent
	negate
	normalize
	read high word
	scale
	read status
	write status
	---------------------------------------------------------------

#endif	/*  _DOCUMENTATION_  */


#define	NFPU_GETDIAG( x )	if ( CPU_IS_NOVA_4 ) { DEV_RETURN( dev_stop, ac  ) ;  } ac = (S_word) (x) ;  break ;
#define	NFPU_CLOCK		if ( CPU_IS_NOVA_4 ) { DEV_RETURN( dev_stop, ac  ) ;  } \
				if ( fpu_diagmode )  \
					{  \
					DEV_CLEAR_DONE( (&fpu3_dev) )  /*  set busy, clear done  */  \
					DEV_SET_BUSY( (&fpu3_dev) )  \
					DEV_UPDATE_INTR  \
					}  \
				break ; 


#define	NFPU_UNSUPPORTED	DEV_RETURN( dev_stop, ac  ) ;

#define	NFPU_LOAD_SP( r, l )	fpu_load_sp( &r, l ) ;
#define	NFPU_LOAD_DP( r, l )	fpu_load_dp( &r, l ) ;
#define	NFPU_STORE_SP( r, l )	fpu_store_sp( &r, l ) ;
#define	NFPU_STORE_DP( r, l )	fpu_store_dp( &r, l ) ;

#define	NFPU_ADD_SP( s, d )	fpu_add_sp( &s, &d ) ;
#define	NFPU_ADD_DP( s, d )	fpu_add_dp( &s, &d ) ;
#define	NFPU_SUB_SP( s, d )	fpu_sub_sp( &s, &d ) ;
#define	NFPU_SUB_DP( s, d )	fpu_sub_dp( &s, &d ) ;
#define	NFPU_MUL_SP( s, d )	fpu_mul_sp( &s, &d ) ;
#define	NFPU_MUL_DP( s, d )	fpu_mul_dp( &s, &d ) ;
#define	NFPU_DIV_SP( s, d )	fpu_div_sp( &s, &d ) ;
#define	NFPU_DIV_DP( s, d )	fpu_div_dp( &s, &d ) ;
#define	NFPU_NORMALIZE( r )	fpu_normalize( &r ) ;

#define	NFPU_PREP_REG( r )

#define	NFPU_MOVE( s, d )	d = s ;


#if	! defined(TARGET_MV)

	/*--------------------------------------------------------------*/
	/*			local FPU variables			*/
	/*--------------------------------------------------------------*/

PRIVATE	Boolean	fpu_microcheck	= FALSE ;	/*  start microcode test*/
PRIVATE	Boolean	fpu_diagmode	= FALSE ;	/*  in Nova diag mode?	*/

	/*  put the following stuff in FPU.<C,H> someday?  */

PRIVATE struct
	{					/*  table for showing/	*/
	char *		s_name ;		/*  entering status bits*/
	S_word		s_bit ;
	}    fpu_flags [] =

		{
	/*
		{ "ANY",	FPU_ANY		},
		{ "OVF",	FPU_OVF		},
		{ "UNF",	FPU_UNF		},
		{ "DVZ",	FPU_DVZ		},
		{ "MOF",	FPU_MOF		},
		{ "GTZ",	FPU_GTZ		},
		{ "EQZ",	FPU_EQZ		},
		{ "LTZ",	FPU_LTZ		},
		{ "IOF",	FPU_IOF		},
		{ "PPM",	FPU_PPM		},
		{ "DIAG",	FPU_DIAG	},
	*/
		{  NULL,	0		}
	 	} ;


	/*--------------------------------------------------------------*/
	/*			FPU local prototypes			*/
	/*--------------------------------------------------------------*/

PRIVATE L_word	fpu1_instruction	( Dev_def * p, S_word instr, S_word ac	) ;
PRIVATE L_word	fpu2_instruction	( Dev_def * p, S_word instr, S_word ac	) ;
PRIVATE L_word	fpu3_instruction	( Dev_def * p, S_word instr, S_word ac	) ;
PRIVATE	int	fpu3_reset		( Dev_def * p				) ;
PRIVATE int	fpu3_term		( Dev_def * p				) ;
PRIVATE int	fpu3_init		( Dev_def * p				) ;



	/*==============================================================*/
	/*				fpu1_dev			*/
	/*==============================================================*/

PUBLIC Dev_def fpu1_dev =
	{
	"FPU1",			/*  device file name		*/
	   074,			/*  device code			*/
	000000,			/*  hardware interrupt mask	*/
	0,			/*  internal busy/done/intr bit	*/
	NULL,			/*  pointer to unit table	*/
	0,			/*  how many unit tables?	*/
	0,			/*  device flags		*/
	NULL,			/*  register info table pointer	*/
	fpu3_init,		/*  device init routine		*/
	fpu3_term,		/*  device term routine		*/
	NULL,			/*  device reset routine	*/
	NULL,			/*  attach file to device	*/
	NULL,			/*  detach file from device	*/
	NULL,			/*  boot-from-device routine	*/
	fpu1_instruction	/*  instruction handler routine	*/
	} ;


	/*==============================================================*/
	/*				fpu2_dev			*/
	/*==============================================================*/

PUBLIC Dev_def fpu2_dev =
	{
	"FPU2",			/*  device file name		*/
	   075,			/*  device code			*/
	000000,			/*  hardware interrupt mask	*/
	0,			/*  internal busy/done/intr bit	*/
	NULL,			/*  pointer to unit table	*/
	0,			/*  how many unit tables?	*/
	0,			/*  device flags		*/
	NULL,			/*  register info table pointer	*/
	fpu3_init,		/*  device init routine		*/
	fpu3_term,		/*  device term routine		*/
	NULL,			/*  device reset routine	*/
	NULL,			/*  attach file to device	*/
	NULL,			/*  detach file from device	*/
	NULL,			/*  boot-from-device routine	*/
	fpu2_instruction	/*  instruction handler routine	*/
	} ;

#endif	/*  ! _TARGET_EMV_  */


//%%%
#ifdef	_NOT_YET_

	/*--------------------------------------------------------------*/
	/*				plt_regs			*/
	/*--------------------------------------------------------------*/

PRIVATE Reg_def	plt_regs[] =
	REG_BEGIN

#if !defined(TARGET_MV)
	REG_BOOLEAN(	diagMode,	fpu_diagmode					)
	REG_BOOLEAN(	microCheck,	fpu_microcheck					)
#endif
	REG_O_LWORD(	pc,		FPSR.fppc					)
	REG_O_SWORD(	status,		FPSR.status					)
	REG_SWORD(	ANY,		FPSR.status,		 2,	EFPU_ANY	)
	REG_SWORD(	OVF,		FPSR.status,		 2,	EFPU_OVF	)
	REG_SWORD(	UNF,		FPSR.status,		 2,	EFPU_UNF	)
	REG_SWORD(	INV,		FPSR.status,		 2,	EFPU_INV	)
	REG_SWORD(	MOF,		FPSR.status,		 2,	EFPU_MOF	)
	REG_SWORD(	TE,		FPSR.status,		 2,	EFPU_TE		)
	REG_SWORD(	Z,		FPSR.status,		 2,	EFPU_Z		)
	REG_SWORD(	N,		FPSR.status,		 2,	EFPU_N		)
	REG_SWORD(	RND,		FPSR.status,		 2,	EFPU_RND	)
	REG_SWORD(	ID,		FPSR.status,		 8,	EFPU_FPMOD	)

#if defined(TARGET_MV)
	REG_O_SWORD(	status2,	FPSR.status2					)
	REG_SWORD(	PAR,		FPSR.status2,		 2,	0x0200		)
	REG_SWORD(	INP,		FPSR.status2,		 8,	0x000F		)
#endif  /*  TARGET_MV  */

	REG_O_SWORD(	tmpPC,		fpu_tmp_pc					)

	REG_O_INT(	model,		fpu_model					)
	REG_D_INT(	results,	fpu_return					)

	REG_H_LWORD(	fpacc,		fpu_tmp						)
	REG_H_LWORD(	ftemp,		fpu_tmp						)
	REG_H_LWORD(	tmp,		fpu_tmp						)

	REG_H_LWORD(	fpac0h,		fpu_accs[0].dg_hi				)
	REG_H_LWORD(	fpac0l,		fpu_accs[0].dg_lo				)
	REG_H_LWORD(	fpac1h,		fpu_accs[1].dg_hi				)
	REG_H_LWORD(	fpac1l,		fpu_accs[1].dg_lo				)
	REG_H_LWORD(	fpac2h,		fpu_accs[2].dg_hi				)
	REG_H_LWORD(	fpac2l,		fpu_accs[2].dg_lo				)
	REG_H_LWORD(	fpac3h,		fpu_accs[3].dg_hi				)
	REG_H_LWORD(	fpac3l,		fpu_accs[3].dg_lo				)

#if !defined(TARGET_MV)

	REG_LWORD(	intBit,		fpu3_dev.intbit,	 16,	0xFFFFFFFF	)

	/*  [can't do this with dynamic bit but assume static for now]  */
	REG_LWORD(	devBusy,	dev_busy,		 2,	INT_FPU		)
	REG_LWORD(	devDone,	dev_done,		 2,	INT_FPU		)
	REG_LWORD(	devIntr,	dev_intr,		 2,	INT_FPU		)
	REG_LWORD(	devMask,	dev_mask,		 2,	INT_FPU		)
	/*  */
#endif
	REG_END


	/*==============================================================*/
	/*				fpu3_dev			*/
	/*==============================================================*/

PUBLIC Dev_def fpu3_dev =
	{
	"FPU",			/*  device file name		*/
	   076,			/*  device code			*/
	002000,			/*  hardware interrupt mask	*/
				/*  (changes dynamically based	*/
				/*   on other bit)		*/
#if defined(TARGET_MV)
	0,
#else
	INT_FPU,		/*  internal busy/done/intr bit	*/
#endif
	NULL,			/*  pointer to unit table	*/
	0,			/*  how many unit tables?	*/
	0,			/*  device flags		*/
	plt_regs,		/*  register info table pointer	*/

#if	! defined(TARGET_MV)

	fpu3_init,		/*  device init routine		*/
	fpu3_term,		/*  device term routine		*/
	fpu3_reset,		/*  device reset routine	*/
	NULL,			/*  attach file to device	*/
	NULL,			/*  detach file from device	*/
	NULL,			/*  boot-from-device routine	*/
	fpu3_instruction	/*  instruction handler routine	*/
#endif
	} ;

#endif	//%%% _NOT_YET_

#if	! defined(TARGET_MV)


	/*--------------------------------------------------------------*/
	/*			   fpu1_instruction			*/
	/*--------------------------------------------------------------*/

PRIVATE L_word fpu1_instruction( Dev_def * devp, S_word inst, S_word ac )
	{
	/*--------------------------------------------------------------*/
	/*			Nova - FPU1, single precision		*/
	/*--------------------------------------------------------------*/

	_WH_UNUSED_( devp )

	switch ( (inst >> 6) & 0x1F )
		{
	case 0x01 :	/*	.FCLR		*/
			FPU_CLEAR_REG( FPAC )
			break ;

	case 0x02 :	/*	.FNEG		*/
			NFPU_PREP_REG( FPAC )
			if ( (FPAC.dg_hi & SIGN_BIT) != 0 )
				{
				FPAC.dg_hi &= (L_word) ~SIGN_BIT ;
				}
			else
				{
				FPAC.dg_hi |= (L_word)  SIGN_BIT ;
				}
			FPU_TRUE_ZERO( FPAC )	/* ?? COMBINE WITH FPU_REG_STATUS?? */
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x03 :	/*	.FABS		*/
			NFPU_PREP_REG( FPAC )
			FPAC.dg_hi &= (L_word) ~SIGN_BIT ;
			FPU_TRUE_ZERO( FPAC )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x04 :	/*	.FHWD		*/
			NFPU_PREP_REG( FPAC )
			ac = (S_word) (FPAC.dg_hi >> 16) ;	/*  also Nova diagnostic mode DIA  */
			break ;

	case 0x08 :	/*	.FAS		*/
			NFPU_LOAD_SP( fpu_tmp, ac )
			NFPU_ADD_SP( fpu_tmp, FPAC ) 
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x09 :	/*	.FSS		*/
			NFPU_LOAD_SP( fpu_tmp, ac )
			NFPU_SUB_SP( fpu_tmp, FPAC )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x0A :	/*	.FDS		*/
			NFPU_LOAD_SP( fpu_tmp, ac )
			NFPU_DIV_SP( FPAC, fpu_tmp )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x0B :	/*	.FMS		*/
			NFPU_LOAD_SP( fpu_tmp, ac )
			NFPU_MUL_SP( fpu_tmp, FPAC )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x0C :	/*  DIB x, FPU1  */
			/*  DIB is ignored since it may be	*/
			/*  secondary cassette cassette		*/
			/*  checking instructions.		*/
			/*  Nope - not ignored in this case,	*/
			/*	Nova DIA/DIB diagnostics read	*/
			/*	in special FPAC registers	*/
			NFPU_GETDIAG( FPAC.dg_hi )

	case 0x10 :	/*	DOB x, FPU1  -  secret Nova 4 start FPU microcode test instruction  */
			/*  start "microcode diagnostics, next .FSRD will read in
			 *  4-word results into memory area.
			 *
			 *  WARNING:	DOB x, 74 may also be a secondary cassette instruction,
			 *		hence used by some DG diagnostics!
			 */
			if ( CPU_IS_NOVA )
				{
				NFPU_UNSUPPORTED
				}
			fpu_microcheck = TRUE ;
			break ;

	case 0x11 :	/*	.FSRS		*/
			NFPU_STORE_SP( FPAC, ac )
			break ;

	case 0x13 :	/*	.FLDS		*/
			NFPU_LOAD_SP( FPAC, ac )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x18 :	/*	.FATS		*/
			NFPU_ADD_SP( FTEMP, FPAC )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x19 :	/*	.FSTS		*/
			NFPU_SUB_SP( FTEMP, FPAC )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x1A :	/*	.FDTS		*/
			NFPU_DIV_SP( FPAC, FTEMP )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x1B :	/*	.FMTS		*/
			NFPU_MUL_SP( FTEMP, FPAC )
			FPU_REG_STATUS( FPAC )
			break ;


	default :	/*  unsupported Nova FPU instruction  */
			NFPU_UNSUPPORTED
			}
	DEV_RETURN( fpu_return, ac ) ;
	}	/*  end of 'fpu1_instruction'  */


	/*--------------------------------------------------------------*/
	/*			   fpu2_instruction			*/
	/*--------------------------------------------------------------*/

PRIVATE L_word fpu2_instruction( Dev_def * p, S_word inst, S_word ac )
	{
	/*--------------------------------------------------------------*/
	/*			Nova - FPU2, double precision		*/
	/*--------------------------------------------------------------*/

	_WH_UNUSED_( p )

	switch ( (inst >> 6) & 0x1F )
		{
	case 0x01 :	/*	.FNRM		*/
			NFPU_NORMALIZE( FPAC )
			FPU_TRUE_ZERO( FPAC )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x02 :	/*	.FMTF		*/
			NFPU_MOVE( FTEMP, FPAC )
			break ;

	case 0x03 :	/*	.FMFT		*/
			NFPU_MOVE( FPAC, FTEMP )
			break ;

	case 0x04 :	/*	DIA x, FPU1  */
			/*	Nova DIA/DIB diagnostics read	*/
			/*	in special FPAC registers	*/
			NFPU_GETDIAG( (FPAC.dg_lo>>16) )

	case 0x08 :	/*	.FAD		*/
			NFPU_LOAD_DP( fpu_tmp, ac )
			NFPU_ADD_DP( fpu_tmp, FPAC )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x09 :	/*	.FSD		*/
			NFPU_LOAD_DP( fpu_tmp, ac )
			NFPU_SUB_DP( fpu_tmp, FPAC )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x10 :	/*	.FSCL		*/
			fpu_scale( &FPAC, ac ) ;
			if ( CPU_IS_NOVA_4 )	/*  original Novas don't check for true zero on .FSCL  */
				{
				FPSR.status = (S_word) ( (FPSR.status & ~(FPU_EQZ | FPU_LTZ | NFPU_GTZ)) | NFPU_GTZ ) ;
				if ( ((FPAC.dg_hi & MANTISSA_BITS) | FPAC.dg_lo) == 0L )					\
					{
					FPU_CLEAR_BITS( NFPU_GTZ )
					FPU_SET_BITS( FPU_EQZ )
					FPAC.dg_hi = FPAC.dg_lo = 0 ;
					}
				else if ( FPAC.dg_hi & SIGN_BIT )
					{
					FPU_CLEAR_BITS( NFPU_GTZ )
					FPU_SET_BITS( FPU_LTZ )
					}
				}
               		break ;

	case 0x0A :	/*	.FDD		*/
			NFPU_LOAD_DP( fpu_tmp, ac )
			NFPU_DIV_DP( FPAC, fpu_tmp )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x0B :	/*	.FMD		*/
			NFPU_LOAD_DP( fpu_tmp, ac )
			NFPU_MUL_DP( fpu_tmp, FPAC )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x0C :	/*  DIB x, FPU2  */
			/*	Nova DIA/DIB diagnostics read	*/
			/*	in special FPAC registers	*/
			NFPU_GETDIAG( FPAC.dg_lo )

	case 0x11 :	/*	.FSRD		*/
			if ( fpu_microcheck )
				{
				/*  secret Nova 4 DOB x, FPU1 was executed to initiate
				 *  internal microcode check - say that all is OK
				 *  by reading all zeros status into memory
				 */
				FPU_SETMEM( (ac  ), 0 );
				FPU_SETMEM( (ac+1), 0 );
				FPU_SETMEM( (ac+2), 0 );
				FPU_SETMEM( (ac+3), 0 );
				fpu_microcheck = FALSE ;
				break ;
				}
			NFPU_STORE_DP( FPAC, ac )
			break ;

	case 0x12 :	/*	.FLDX		*/
			NFPU_PREP_REG( FPAC )
			FPAC.dg_hi = (L_word)(FPAC.dg_hi & (MANTISSA_BITS + SIGN_BIT)) +
			             (L_word)((L_word)((L_word)ac << 16) & (L_word) ~(MANTISSA_BITS + SIGN_BIT)) ;
			break ;

	case 0x13 :	/*	.FLDD		*/
			NFPU_LOAD_DP( FPAC, ac )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x18 :	/*	.FATD		*/
			NFPU_ADD_DP( FTEMP, FPAC )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x19 :	/*	.FSTD		*/
			NFPU_SUB_DP( FTEMP, FPAC )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x1A :	/*	.FDTD		*/
			NFPU_DIV_DP( FPAC, FTEMP )
			FPU_REG_STATUS( FPAC )
			break ;

	case 0x1B :	/*	.FMTD		*/
			NFPU_MUL_DP( FTEMP, FPAC )
			FPU_REG_STATUS( FPAC )
			break ;

	default :	/*  unsupported Nova FPU instruction  */
			NFPU_UNSUPPORTED
		}
	DEV_RETURN( fpu_return, ac ) ;
	}	/*  end of 'fpu2_instruction'  */


	/*--------------------------------------------------------------*/
	/*			   fpu3_instruction			*/
	/*--------------------------------------------------------------*/

PRIVATE L_word fpu3_instruction( Dev_def * p, S_word inst, S_word ac )
	{
	/*--------------------------------------------------------------*/
	/*			Nova - FPU3, miscellaneous		*/
	/*--------------------------------------------------------------*/

	switch ( (inst >> 6) & 0x1F )
		{
	case 0x02 :	/*	NIOC FPU  -  secret Nova FPU clear FPU instruction  */
			DEV_CLEAR_DONE( p )
			DEV_CLEAR_BUSY( p )
			DEV_UPDATE_INTR
			break ;

	case 0x03 :	/*	NIOP FPU  -  secret Nova FPU "clock" instruction  */
			NFPU_CLOCK

	case 0x04 :	/*	DIA x, FPU  -  secret Nova FPU retrieve status instruction  */
			ac = (S_word) (FPSR.status & NFPU_MASK) ;
			ac |= 0x03 ;	/*  for NFPU TEST (rev. 05)  */
			break ;

	case 0x06 :	/*	.FRST <ac>	*/
			ac = (S_word) NFPU_GET_NSTATUS ;
			FPU_CLEAR_BITS( ~NFPU_CLEAR )
			DEV_CLEAR_DONE( p )
			DEV_CLEAR_BUSY( p )
			DEV_UPDATE_INTR
			break ;

	case 0x08 :	/*	.FWST <ac>	*/
			NFPU_SET_NSTATUS( ac )		/*  set BZ/DN/INTR  */
			if ( (ac & ~NFPU_DIAG) == 0 )
				{
				/*  set only if no other flags set  */

				fpu_diagmode = ((ac & NFPU_DIAG) != 0)? TRUE : FALSE ;
				}
			if ( (ac & ~NFPU_PPM) == 0 )
				{
				/*  set only if no other flags set  */
				}
			NFPU_SET_INTBIT
			break ;

	default :	/*  unsupported Nova FPU instruction  */
			NFPU_UNSUPPORTED
		}
	DEV_RETURN( fpu_return, ac ) ;
	}	/*  end of 'fpu3_instruction'  */


	/*--------------------------------------------------------------*/
	/*			     fpu3_reset				*/
	/*--------------------------------------------------------------*/

PRIVATE int fpu3_reset( Dev_def * p )
	{
	/*--------------------------------------------------------------*/
	/*  Reset up the Nova-specific FPU (device) emulation sub-	*/
	/*  system.							*/
	/*--------------------------------------------------------------*/

	fpu_reset() ;
	FPAC.dg_hi  = FPAC.dg_lo  = (L_word) 0 ;
	FTEMP.dg_hi = FTEMP.dg_lo = (L_word) 0 ;

	fpu_microcheck = FALSE ;	/*  reset secret DG Nova 4 FPU micro-code check flag  */
	FPU_SET_STATUS( FPU_EQZ )

	DEV_CLEAR_BUSY( p )		/*  clear busy, done and interrupt  */
	DEV_CLEAR_DONE( p )
	DEV_UPDATE_INTR
	return ( 0 ) ;
	}	/*  end of 'fpu3_reset'  */


	/*--------------------------------------------------------------*/
	/*			      fpu3_term				*/
	/*--------------------------------------------------------------*/

PRIVATE int fpu3_term( Dev_def * devp )
	{
	int		a ;

	/*--------------------------------------------------------------*/
	/*  Clean up the Nova-specific FPU emulation subsystem.		*/
	/*  Restore any	under/over-flow and/or exception handler(s).	*/
	/*								*/
	/*  WARNING:	'io_disable()' code co-ordinated with this code	*/
	/*		to modify 'dev_active[]' table, so if this code	*/
	/*		changes so must the Nova FPU disable code in	*/
	/*		FPU.C module.					*/
	/*--------------------------------------------------------------*/

	fpu3_reset( devp ) ;

	/*  (bypass standard handling in this single case - maybe clean
	 *   this up later if/when we find another way of doing this
	 *   without recursion problems)
	 *  Force FPU1, FPU2 and FPU3 to be init'ed all at once.
	 */

	dev_table[ fpu1_dev.code ] = &null_dev[ fpu1_dev.code ] ;
	dev_table[ fpu2_dev.code ] = &null_dev[ fpu2_dev.code ] ;
	dev_table[ fpu3_dev.code ] = &null_dev[ fpu3_dev.code ] ;

	/*  (maybe leave the default operation alone?)  */

	DEV_UNSUPPORTED_IO( dev_table[ fpu1_dev.code ] ) = -1 ;	/*  set to default 'dev_stop' operation  */
	DEV_UNSUPPORTED_IO( dev_table[ fpu2_dev.code ] ) = -1 ;	/*  set to default 'dev_stop' operation  */
	DEV_UNSUPPORTED_IO( dev_table[ fpu3_dev.code ] ) = -1 ;	/*  set to default 'dev_stop' operation  */

	for ( a = 0 ; dev_active[a] != NULL ; ++a )
	    if ( dev_active[a] == &fpu3_dev )
		{
		dev_active[a] = devp ;  /*  we will get deactivated  */
		break ;
		}
	return ( 0 ) ;
	}	/*  end of 'fpu3_term'  */


	/*--------------------------------------------------------------*/
	/*			       fpu3_init			*/
	/*--------------------------------------------------------------*/

PRIVATE int fpu3_init( Dev_def * devp )
	{
	/*--------------------------------------------------------------*/
	/*  Nova-specific FPU initialization (as device).		*/
	/*								*/
	/*  Only FPU3 should be defined in the 'dev_init[]' table that	*/
	/*  contains all possible devices, so ignore any enable/disable	*/
	/*  requests to FPU1 and FPU2.					*/
	/*								*/
	/*  The standard 'io_enable()' routine also enters the 'devp'	*/
	/*  guy into the 'dev_active[]' table, but only one of the	*/
	/*  three (3) FPU codes should be entered: FPU3.		*/
	/*--------------------------------------------------------------*/

	if (devp != &fpu3_dev )
		{
		return ( -1 ) ;		/*  not the other devices, eh?	*/
		}

	dev_table[ fpu1_dev.code ] = &fpu1_dev ;
	dev_table[ fpu2_dev.code ] = &fpu2_dev ;
	dev_table[ fpu3_dev.code ] = &fpu3_dev ;

	/*  fpu3 stuff gets init'ed by 'io_enable' code, so don't
	 *  set him up automatically...
	 */
	fpu_diagmode = FALSE ;	/*  reset secret DG diagnostic mode  */
	fpu3_reset( devp ) ;

	/*  WARNING: assume called by 'io_enable' which will set the device
	 *  table entry with our device definition pointer after a sanity
	 *  check, so clear our table entry before it gets checked...
	 */

	dev_table[ devp->code ] = &null_dev[ devp->code ] ;
	return ( 0 ) ;
	}	/*  end of 'fpu3_init'  */


#endif	/*  _TARGET_EMV_  */


/************************************************************************/
/*				end of MV_FPU.C				*/
/************************************************************************/

