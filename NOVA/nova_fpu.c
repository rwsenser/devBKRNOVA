/************************************************************************/
/*                                                                      */
/*                           N O V A _ F P U . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2023, Wild Hare Computer Systems, Inc.,           */
/*                          Bruce K. Ray                                */
/*                                                                      */
/*                                                                      */
/* Permission is hereby granted, free of charge, to any person          */
/* obtaining a copy of this software and associated documentation files */
/* (the "Software"), to deal in the Software without restriction,       */
/* including without limitation the rights to use, copy, modify, merge, */
/* publish, distribute, sublicense, and/or sell copies of the Software, */
/* and to permit persons to whom the Software is furnished to do so,    */
/* subject to the following conditions:                                 */
/*                                                                      */
/* The above copyright notice and this permission notice shall be       */
/* included in all copies or substantial portions of the Software.      */
/*                                                                      */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,      */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF   */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND                */
/* NONINFRINGEMENT.  IN NO EVENT SHALL ROBERT M SUPNIK BE LIABLE FOR    */
/* ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF       */
/* CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION   */
/* WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.      */
/*                                                                      */
/* Except as contained in this notice, the name of the author shall     */
/* not be used in advertising or otherwise to promote the sale, use or  */
/* other dealings in this Software without prior written authorization  */
/* from	the author.                                                     */
/*                                                                      */
/************************************************************************/

#define	_NOVA_FPU_C


#include "nova_defs.h"

#include "nova_cpu.h"
#include "nova_fpu.h"
#include "nova_map.h"

#include <math.h>


/*		"Official" Data General Floating Point Format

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

	Data General floating point implementation is different between various systems
	but may be categorized into four main groups:

					Nova	    Nova 4	Eclipse (S/120)    MV
					------	    -------	---------------    ----------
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

	FPU_GETMEM		read  word from user program memory
	FPU_SETMEM		write word to   user program memory
				(32-bit operations are used in this rev rather than requiring
				 64-bit support)

	FPU_SP_RT_MASK		bits masked after single-precision right shift alignment
	FPU_DP_RT_MASK		bits masked after double-precision right shift alignment
	FPU_SP_DIV_MASK		bits masked after single-precision division dividend alignment
	FPU_DP_DIV_MASK		bits masked after double-precision division dividend alignment

	FPU_ANY			these status bits are assumed common and identical through
	FPU_OVF			all DG floating point units (Nova, Nova 4 and Eclipse)
	FPU_UNF
	FPU_DVZ
	FPU_MOF


	Eclipse [S/140] FPU notes:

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

	Other (16-bit) Eclipses have quirks and subtle differences described herein.


	MV notes:

	1)	Rounding action is main difference between MV and 16-bit Eclipse functions..
	2)	Second FPU status word contains info on "intrinsic instruction set"
		(transcendental and "advanced" math FPU operations)

2007-Jun-18
	- DOAC x,FPU3 instruction acts in PRIOR_X as DOAC x,FPU1(!),
	  either undocumented DG side-effect/behaviour or DG diagnostic error;
	  user programs not affected if they follow DG documentation.

to do:
	- FPU status display routine
	- test 'int' for >= 4 bytes as sanity check(?)
	- optimise for 64-bit CPUs (or at least uint64 support)
	- ?separate DG FPU functions into separate module;
	  FPU device into device-dependent stuff;
	  dgfp_ or dgfpu_ or fp_ prefixes(?)
	- fpu conversion to/from decimal strings (for FC etc.)
	- EFPU_EXT_ADDRESS remove/replace function for FFMD
	- remove GETMEM/PMEM_READ defs when integrated
	- FPU module comment cleanup - production version
  */



			/*--------------------------------------*/
			/*	       Nova definitions		*/
			/*--------------------------------------*/

#define	NFPU_SP_RT_MASK		0xFFFFFFFF		/*  S.P. add/sub shift mask - Nova keeps all bits	*/
#define	NFPU_DP_RT_MASK		0xFFFFFF00		/*  Nova uses 56-bit mantissa for D.P. right shifts	*/
#define	NFPU_SP_DIV_MASK	0xFFFFFFFF		/*  S.P. dividend shift mask - Nova masks 1 hex digit	*/
#define	NFPU_DP_DIV_MASK	0xFFFFFF00		/*  D.P. dividend shift mask - Nova doesn't mask	*/


			/*--------------------------------------*/
			/*	    Nova 3 & 4 definitions	*/
			/*--------------------------------------*/

#define	N4FPU_SP_RT_MASK	0xFFFFFFF0		/*  S.P. add/sub shift mask - Nova 4 masks 1 hex digit	*/
#define	N4FPU_DP_RT_MASK	0xFFFFFFF0		/*  Nova 4  uses 60-bit mantissa for D.P. right shifts	*/
#define	N4FPU_SP_DIV_MASK	0xFFFFFFF0		/*  S.P. dividend shift mask - Nova 4 masks 1 hex digit	*/
#define	N4FPU_DP_DIV_MASK	0xFFFFFFF0		/*  D.P. dividend shift mask - Nova 4 masks 1 hex digit	*/


			/*--------------------------------------*/
			/*	     Eclipse definitions	*/
			/*--------------------------------------*/

#define	EFPU_SP_RT_MASK		0xFFFFFFF0		/*  S.P. add/sub shift mask - Eclipse masks 1 hex digit	*/
#define	EFPU_DP_RT_MASK		0xFFFFFFF0		/*  Eclipse uses 60-bit mantissa for D.P. right shifts	*/
#define	EFPU_SP_DIV_MASK	0xFFFFFFF0		/*  S.P. dividend shift mask - Eclipse masks 1 hex digit*/
#define	EFPU_DP_DIV_MASK	0xFFFFFFF0		/*  D.P. dividend shift mask - Eclipse masks 60 bits	*/


			/*--------------------------------------*/
			/*		MV  definitions		*/
			/*--------------------------------------*/

#define	MVFPU_SP_RT_MASK	0xFFFFFFF0		/*  S.P. add/sub shift mask - Eclipse masks 1 hex digit	*/
#define	MVFPU_DP_RT_MASK	0xFFFFFFF0		/*  MVs use 60-bit mantissa for D.P. right shifts	*/
#define	MVFPU_SP_DIV_MASK	0xFFFFFFF0		/*  S.P. dividend shift mask - Eclipse masks 1 hex digit*/
#define	MVFPU_DP_DIV_MASK	0xFFFFFFF0		/*  D.P. dividend shift mask - Eclipse masks 60 bits	*/


			/*--------------------------------------*/
			/*	     Generic definitions	*/
			/*--------------------------------------*/

#define	FPU_SP_RT_MASK		sp_rt_mask		/*  S.P. add/sub shift mask - Eclipse masks 1 hex digit	*/
#define	FPU_DP_RT_MASK		dp_rt_mask		/*  Eclipse uses 60-bit mantissa for D.P. right shifts	*/
#define	FPU_SP_DIV_MASK		sp_div_mask		/*  S.P. dividend shift mask - Eclipse masks 1 hex digit*/
#define	FPU_DP_DIV_MASK		dp_div_mask		/*  D.P. dividend shift mask - Eclipse masks 60 bits	*/


	/*--------------------------------------------------------------*/
	/*			  FPU local variables			*/
	/*--------------------------------------------------------------*/

PRIVATE	L_word	sp_rt_mask	= EFPU_SP_RT_MASK ;	/*  assume Eclipse FPU	*/
PRIVATE	L_word	dp_rt_mask	= EFPU_DP_RT_MASK ;	/*  masks default, Nova	*/
PRIVATE	L_word	sp_div_mask	= EFPU_SP_DIV_MASK ;	/*  init routine mods	*/
PRIVATE	L_word	dp_div_mask	= EFPU_DP_DIV_MASK ;	/*  these as needed	*/


#define	FPU_ERROR( x )	FPU_SET_BITS( (FPU_ANY | (x)) )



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
	register L_word		dh ;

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

	src->u_sign =  (src->dg_hi >> 31) ;		/*  sign bit is DG's B0	*/
	src->u_exp  = ((src->dg_hi >> 24) & 0x7F) ;	/*  exponent is B1-B7	*/
	sh = (src->dg_hi << 8) ;			/*  shift mantissa left	*/
							/*  8 so is left-justified  */

	dst->u_sign =  (dst->dg_hi >> 31) ;		/*  <ditto>	*/
	dst->u_exp  = ((dst->dg_hi >> 24) & 0x7F) ;
	dh = (dst->dg_hi << 8) ;

	/*  (should FPU_OVF, FPU_UNF and any other error status flags	*/
	/*   be cleared at this point?)					*/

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
			src->u_exp   = dst->u_exp ;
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
			dst->u_exp   = src->u_exp ;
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
			dh  += sh ;
			dh >>= 4 ;
			dh  += 0x10000000 ;
			/*
			 * nobody masks at this point?
			 */
			if ( (++dst->u_exp) > 127 )
				{
				/*  can't be true zero, so don't test for it  */
				dst->dg_hi = (L_word) (dst->u_sign << 31) | (L_word) ((dst->u_exp & 0x07F) << 24) | (L_word) (dh >> 8) ;
				dst->dg_lo = (L_word) 0 ;
				FPU_ERROR( FPU_OVF )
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
		while ( (dh != 0) && ((dh & 0xF0000000) == 0) )
			{
			dh <<= 4 ;
			--dst->u_exp ;
			}
		}

	if ( dh == 0 )		/*  FPU_TRUE_ZERO  */
		{
		dst->u_sign = dst->u_exp = 0 ;
		dst->u_hi = dst->u_lo = 0 ;	/*  set true zero  */
		dst->dg_hi  = dst->dg_lo = 0 ;
		}

	/*  check for underflow  */

	if ( dst->u_exp < 0 )
		{
		dst->u_exp += 128 ;	/*  correct exponent per DG  */

		dst->dg_hi = (L_word) (dst->u_sign << 31) | (L_word) ((dst->u_exp & 0x07F) << 24) | (L_word) (dh >> 8) ;
		dst->dg_lo = (L_word) 0 ;

		FPU_ERROR( FPU_UNF )
		return ( -1 ) ;		/*  exponent overflow!  */
		}

	/*  sign should already be set up  */

	dst->dg_hi = (L_word) (dst->u_sign << 31) | (L_word) ((dst->u_exp & 0x07F) << 24) | (L_word) (dh >> 8) ;
	dst->dg_lo = (L_word) 0 ;
	return ( 0 ) ;		
	}	/*  end of 'fpu_add_sp'  */


	/*==============================================================*/
	/*			     fpu_add_dp				*/
	/*==============================================================*/

PUBLIC int fpu_add_dp( FPU_reg * src, FPU_reg * dst )
	{
	int			a ;
	register L_word		sh ;
	register L_word		sl ;
	register L_word		dh ;
	register L_word		dl ;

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

	src->u_sign =   (src->dg_hi >> 31) ;
	src->u_exp  =  ((src->dg_hi >> 24) & 0x7F) ;
	sh = (src->dg_hi << 8) | (src->dg_lo >> 24) ;
	sl = (src->dg_lo << 8) ;

	dst->u_sign =   (dst->dg_hi >> 31) ;
	dst->u_exp  =  ((dst->dg_hi >> 24) & 0x7F) ;
	dh = (dst->dg_hi << 8) | (dst->dg_lo >> 24) ;
	dl = (dst->dg_lo << 8) ;

	/*  (should FPU_OVF, FPU_UNF and any other error status flags	*/
	/*   be cleared at this point?)					*/

	if ( (a=(src->u_exp - dst->u_exp)) != 0 )
		{
		if ( a < 0 )
			{
			/*  src magnitude (exponent) is < dst magnitude (exponent)  */
			if ( a < -14 )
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
			if ( a > 14  )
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

				dst->dg_hi = (dst->u_sign << 31) | (dst->u_exp << 24) | (dh >> 8) ;
				dst->dg_lo = (dh << 24) | (dl >> 8) ;

				FPU_ERROR( FPU_OVF )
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

	if ( (dh == 0) && (dl == 0) )		/*  FPU_TRUE_ZERO  */
		{
		dst->u_sign = dst->u_exp = 0 ;
		dst->u_hi = dst->u_lo = 0 ;	/*  set true zero $$$ another flag set? FPU_TZERO?  */
		dst->dg_hi  = dst->dg_lo = 0 ;
		}
	else if ( (dh & 0xF0000000) == 0 )
		{
		while ( ((dh | dl) != 0) && ((dh & 0xF0000000) == 0) )
			{
			dh  = (dh <<= 4) | (dl >> 28) ;
			dl <<= 4 ;
			dst->u_exp-- ;
			}

		/*  check for underflow  */

		if ( dst->u_exp < 0 )
			{
			dst->u_exp += 128 ;

			dst->dg_hi = (dst->u_sign << 31) | (dst->u_exp << 24) | (dh >> 8) ;
			dst->dg_lo = (dh << 24) | (dl >> 8) ;

			FPU_ERROR( FPU_UNF )
			return ( -1 ) ;
			}
		}

	/*  sign should already be set up  */

	dst->dg_hi = (dst->u_sign << 31) | (dst->u_exp << 24) | (dh >> 8) ;
	dst->dg_lo = (dh << 24) | (dl >> 8) ;
	return ( 0 ) ;		
	}	/*  end of 'fpu_add_dp'  */


	/*==============================================================*/
	/*			     fpu_sub_sp				*/
	/*==============================================================*/

PUBLIC int fpu_sub_sp( FPU_reg * src, FPU_reg * dst )
	{
	FPU_reg		tmp_src ;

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

	memcpy( &tmp_src, src, sizeof(FPU_reg) ) ;	/*  copy reg	*/
	if ( (tmp_src.dg_hi & SIGN_BIT) != 0 )	/*  invert sign	*/
		{
		tmp_src.dg_hi &= 0x7FFFFFFF ;	/*  clear high bit	*/
		}
	else
		{
		tmp_src.dg_hi |= SIGN_BIT ;	/*  nope - need 1 bit	*/
		}
	return ( fpu_add_sp( &tmp_src, dst ) ) ;
	}	/*  end of 'fpu_sub_sp'  */


	/*==============================================================*/
	/*			     fpu_sub_dp				*/
	/*==============================================================*/

PUBLIC int fpu_sub_dp( FPU_reg * src, FPU_reg * dst )
	{
	FPU_reg		tmp_src ;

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

	memcpy( &tmp_src, src, sizeof(FPU_reg) ) ;	/*  copy reg	*/
	if ( (tmp_src.dg_hi & SIGN_BIT) != 0 )	/*  invert sign	*/
		{
		tmp_src.dg_hi &= 0x7FFFFFFF ;	/*  clear high bit	*/
		}
	else
		{
		tmp_src.dg_hi |= SIGN_BIT ;	/*  nope - need 1 bit	*/
		}
	return ( fpu_add_dp( &tmp_src, dst ) ) ;
	}	/*  end of 'fpu_sub_dp'  */


	/*==============================================================*/
	/*			     fpu_mul_sp				*/
	/*==============================================================*/

PUBLIC int fpu_mul_sp( FPU_reg * src, FPU_reg * dst )
	{
	register L_word		t ;
	register L_word		A0, A1 ;
	register L_word		B0, B1 ;
	L_word			r1, r2, r3 ;

	/*--------------------------------------------------------------*/
	/*  Multiply SP src FPU register by dst FPU register, leave	*/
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

	/*--------------------------------------------------------------*/
	/*  24 x 24 = 48 bit mantissa (= 3 words special case) SP 	*/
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

	src->u_sign =   (src->dg_hi >> 31) ;
	src->u_exp  =  ((src->dg_hi >> 24) & 0x7F) ;
	A0 = ((src->dg_hi >> 16) & 0x00FF) ;
	A1 =  (src->dg_hi & 0x0000FFFF) ;

	dst->u_sign =   (dst->dg_hi >> 31) ;
	dst->u_exp  =  ((dst->dg_hi >> 24) & 0x7F) ;
	B0 = ((dst->dg_hi >> 16) & 0x00FF) ;
	B1 =  (dst->dg_hi & 0x0000FFFF) ;

	/*  check for multiply by zero to speed things up?  */

	/*  set sign  */

	dst->u_sign =  ((dst->u_sign + src->u_sign) & 0x00001) ;

	/*  (this could be -HIGHLY- simplified with a 32 x 32 = 64 bit	*/
	/*   native instruction or RTL routine!)			*/

	r1 = r2 = r3 = 0 ;

	t  = (B1 * A1) ;
	r3 = (t & 0x0000FFFF) ;
	t  = (B1 * A0) + (t >> 16) ;
	r2 = (t & 0x0000FFFF) ;
	r1 = (t >> 16) ;
	t  = (B0 * A1) + r2 ;
	r2 = (t & 0x0000FFFF) ;
	t  = (B0 * A0) + (t >> 16) + r1 ;
	r1 = (t & 0x0000FFFF) ;

	if ( (r1 & 0xFFFF0000) != 0 )
		{
		/* printf( "\nfpu_mul_sp overflow! \n"  );
		 */
		FPU_ERROR( FPU_OVF )
		return ( 1 ) ;
		}

	dst->u_exp =  ((src->u_exp + dst->u_exp) - 64) ;

	r1 = (r1 << 16) | r2 ;
	r2 = (r2 << 16) ;

	r2 = 0 ;  /*  FIXME - no precision for low-order  */

	/*  test for true zero  */

	if ( (r1 & 0xF0000000) == 0 )
		{
		while ( ((r1 | r2) != 0) && ((r1 & 0xF0000000) == 0) )
			{
			r1 <<= 4 ;
			r1  |= (r2 >> 28) ;
			r2 <<= 28 ;
			dst->u_exp-- ;
			}
		}

	/*  check for real zero  */

	if ( (r1 == 0) && (r2 == 0) )
		{
		dst->u_exp  = 0 ;
		dst->u_sign = 0 ;
		}

	/*  check for underflow  */

	if ( dst->u_exp < 0 )
		{
		dst->u_exp += 128 ;

		dst->dg_hi = (dst->u_sign << 31) | (dst->u_exp << 24) | (r1 >> 8) ;
		dst->dg_lo = 0 ;
		FPU_ERROR( FPU_UNF )
		return ( -1 ) ;		/*  exponent underflow!  */
		}

	/*  check for overflow  */

	if ( dst->u_exp > 127 )
		{
		dst->u_exp -= 128 ;

		dst->dg_hi = (dst->u_sign << 31) | (dst->u_exp << 24) | (r1 >> 8) ;
		dst->dg_lo = 0 ;
		FPU_ERROR( FPU_OVF )
		return ( 1 ) ;		/*  exponent overflow  */
		}

	/*  repack into DG format  */

	dst->dg_hi = (dst->u_sign << 31) | (dst->u_exp << 24) | (r1 >> 8) ;
	dst->dg_lo = 0 ;
	return ( 0 ) ;		
	}	/*  end of 'fpu_mul_sp'  */


	/*==============================================================*/
	/*			     fpu_mul_dp				*/
	/*==============================================================*/

PUBLIC int fpu_mul_dp( FPU_reg * src, FPU_reg * dst )
	{
	register L_word		t ;
	register L_word		A0, A1, A2, A3 ;
	register L_word		B0, B1, B2, B3 ;
	L_word			r0, r1, r2, r3, r4, r5, r6 ;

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
	/*--------------------------------------------------------------*/

	/*--------------------------------------------------------------*/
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


	/*  (this could be -HIGHLY- simplified with a 32 x 32 = 64 bit	*/
	/*   native instruction or RTL routine!)			*/

	src->u_sign =   (src->dg_hi >> 31) ;
	src->u_exp  =  ((src->dg_hi >> 24) & 0x7F) ;
	A0 = ((src->dg_hi >> 16) & 0x000000FF) ;
	A1 =  (src->dg_hi & 0x0000FFFF) ;
	A2 = ((src->dg_lo >> 16) & 0x0000FFFF) ;
	A3 =  (src->dg_lo  & 0x0000FFFF) ;

	dst->u_sign =   (dst->dg_hi >> 31) ;
	dst->u_exp  =  ((dst->dg_hi >> 24) & 0x7F) ;
	B0 = ((dst->dg_hi >> 16) & 0x000000FF) ;
	B1 =  (dst->dg_hi & 0x0000FFFF) ;
	B2 = ((dst->dg_lo >>  16) & 0x0000FFFF) ;
	B3 =  (dst->dg_lo & 0x0000FFFF) ;

	/*  check for multiply by zero to speed things up?  */

	/*  set sign  */

	dst->u_sign = ((dst->u_sign + src->u_sign) & 0x0001) ;

	r1 = r2 = r3 = r4 = r5 = r6 = 0 ;

	t  = (B3 * A3) ;
	r6 = (t & 0x0000FFFF) ;		/*  this could be possibly optimized out  */
	t  = (B3 * A2) + (t >> 16) ;
	r5 = (t & 0x0000FFFF) ;
	t  = (B3 * A1) + (t >> 16) ;
	r4 = (t & 0x0000FFFF) ;
	t  = (B3 * A0) + (t >> 16) ;
	r3 = (t & 0x0000FFFF) ;
	r2 = (t >> 16) ;

	t  = (B2 * A3) + r5 ;
	r5 = (t & 0x0000FFFF) ;
	t  = (B2 * A2) + r4 + (t >> 16) ;
	r4 = (t & 0x0000FFFF) ;
	t  = (B2 * A1) + r3 + (t >> 16) ;
	r3 = (t & 0x0000FFFF) ;
	t  = (B2 * A0) + r2 + (t >> 16) ;
	r2 = (t & 0x0000FFFF) ;
	r1 = (t >> 16) ;

	t  = (B1 * A3) + r4 ;
	r4 = (t & 0x0000FFFF) ;
	t  = (B1 * A2) + r3 + (t >> 16) ;
	r3 = (t & 0x0000FFFF) ;
	t  = (B1 * A1) + r2 + (t >> 16) ;
	r2 = (t & 0x0000FFFF) ;
	t  = (B1 * A0) + r1 + (t >> 16) ;
	r1 = (t & 0x0000FFFF) ;
	r0 = (t >> 16) ;

	t  = (B0 * A3) + r3 ;
	r3 = (t & 0x0000FFFF) ;
	t  = (B0 * A2) + r2 + (t >> 16) ;
	r2 = (t & 0x0000FFFF) ;
	t  = (B0 * A1) + r1 + (t >> 16) ;
	r1 = (t & 0x0000FFFF) ;
	t  = (B0 * A0) + r0 + (t >> 16) ;
	r0 = (t & 0x0000FFFF) ;

	if ( (r0 & 0xFFFF0000) != 0 )
		{
		/* printf( "\nfpu_mul_dp overflow! \n"  );
		 */
		FPU_ERROR( FPU_OVF )
		return ( 1 ) ;
		}

	dst->u_exp =  ((src->u_exp + dst->u_exp) - 64) ;

	r0 = (r0 << 16) | (r1) ;
	r1 = (r2 << 16) | (r3) ;
	r2 = (r4 << 16) | (r5) ;
	r3 = (r6 << 16) ;

	if ( (r0 & 0xF0000000) == 0 )
		{
		r1 &= FPU_DP_RT_MASK ;	/*  Nova keeps 56 bits, Nova 4 & Eclipse and MV keeps 60 bits  */
		while ( ((r0 | r1) != 0) && ((r0 & 0xF0000000) == 0) )
			{
			r0 = (r0 << 4) | (r1 >> 28) ;
			r1 = (r1 << 4) ;
			dst->u_exp-- ;
			}
		}

	/*  check for real zero  */

	if ( (r0 == 0) && (r1 == 0) )
		{
		dst->u_exp  = 0 ;
		dst->u_sign = 0 ;
		}

	/*  check for underflow  */

	if ( dst->u_exp < 0 )
		{
		dst->u_exp += 128 ;

		dst->dg_hi = (dst->u_sign << 31) | (dst->u_exp << 24) | (r0 >> 8) ;
		dst->dg_lo = (r0 << 24) | (r1 >> 8) ;
		FPU_ERROR( FPU_UNF )
		return ( -1 ) ;		/*  exponent overflow!  */
		}

	/*  check for overflow  */

	if ( dst->u_exp > 127 )
		{
		dst->u_exp -= 128 ;

		dst->dg_hi = (dst->u_sign << 31) | (dst->u_exp << 24) | (r0 >> 8) ;
		dst->dg_lo = (r0 << 24) | (r1 >> 8) ;
		FPU_ERROR( FPU_OVF )
		return ( 1 ) ;		/*  exponent overflow!  */
		}

	/*  repack into DG format  */

	dst->dg_hi = (dst->u_sign << 31) | (dst->u_exp << 24) | (r0 >> 8) ;
	dst->dg_lo = (r0 << 24) | (r1 >> 8) ;
	return ( 0 ) ;		
	}	/*  end of 'fpu_mul_dp'  */


	/*==============================================================*/
	/*			     fpu_div_sp				*/
	/*==============================================================*/

PUBLIC int fpu_div_sp( FPU_reg * dvd, FPU_reg * dvs )
	{
	int		a ;
	L_word		quo ;
	L_word		rem_h, rem_l ;
	L_word		dvs_h, dvs_l ;
	L_word		ndvs_h, ndvs_l ;
	L_word		LSBnot ;		/*  0 or 1	*/
	L_word		prevB0 ; 		/*  0 or 1	*/

	/*--------------------------------------------------------------*/
	/*  Divide SP dvd FPU register by dvs FPU register, leave	*/
	/*  result in ?? FPU register.					*/
	/*								*/
	/*  return:	-1	underflow				*/
	/*		 0	all OK					*/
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
	/*  WARNING:	DG documentation lies - guard digits come from	*/
	/*		low-order 32-bits of FPU reg, -not- set to 0	*/
	/*		as stated.  Result is still single precision.	*/
	/*--------------------------------------------------------------*/

	dvd->u_sign =  (dvd->dg_hi >> 31) ;
	dvd->u_exp  = ((dvd->dg_hi >> 24) & 0x7F) ;
	rem_h = (dvd->dg_hi << 8) | (dvd->dg_lo >> 24) ;  /*  note guard digits from low-order FPU register  */
	rem_l = 0 ;

	dvs->u_sign =   (dvs->dg_hi >> 31) ;
	dvs->u_exp  =  ((dvs->dg_hi >> 24) & 0x7F) ;
	dvs_h = (dvs->dg_hi << 8) ;
	dvs_l = 0 ;

	/*  don't alter any registers yet...  */

	if ( dvs_h == 0 )	/*  assume normalized!  */
		{
		FPU_ERROR( FPU_DVZ )
		return ( 2 ) ;
		}

	/*  check for division into 0  */

	if  ( rem_h == 0 )
		{
		dvd->dg_hi = dvd->dg_lo = 0 ;
		return ( 0 ) ;			/*  say we are OK  */
		}

	dvd->u_exp  =  ((dvd->u_exp - dvs->u_exp) + 64) ;	/*  calculate exponent  */
	dvd->u_sign =  ((dvs->u_sign + dvd->u_sign) & 0x0001) ;  /*  set sign  */

	if ( rem_h >= dvs_h )
		{
		/*  DG wants dividend < divisor, so shift dividend right one hex digit  */

		rem_h >>= 4 ;
		rem_h &= FPU_SP_DIV_MASK ;
		++dvd->u_exp ;
		}

	/*  perform divide here  */

	ndvs_h = ~dvs_h ;	/*  make 2's complement of divisor  */
	if ( (ndvs_l = -(L_int)dvs_l) == 0 )
		{
		++ndvs_h ;
		}

	for ( quo = LSBnot = prevB0 = a = 0 ; a < 29 ; ++a )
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

		carry  = (prevB0 + carry + LSBnot) & 0x01 ;
		quo    = ((quo << 1) + carry) ;
		LSBnot = 0 ;
		if ( carry == 0 )
			{
			LSBnot = 1 ;
			}
		prevB0 = thisB0 ;
		}

	if ( (quo & 0x0F000000) == 0 )
		{
		while ( (quo != 0) && ((quo & 0x0F000000) == 0) )
			{
			quo  = (quo <<= 4) ;
			dvd->u_exp-- ;
			}
		/*  what about guard digit masking for Nova 4 & Eclipse and MV?  */
		}

	/*  check for exponent underflow/overflow problem  */

	if ( dvd->u_exp < 0 )
		{
		dvd->u_exp += 128 ;

		dvd->dg_hi = (dvd->u_sign << 31) | (dvd->u_exp << 24) | (quo >> 4) ;
		dvd->dg_lo = 0 ;
		FPU_ERROR( FPU_UNF )
		return ( -1 ) ;
		}
	if ( dvd->u_exp > 127 )
		{
		dvd->u_exp -= 128 ;

		dvd->dg_hi = (dvd->u_sign << 31) | (dvd->u_exp << 24) | (quo >> 4) ;
		dvd->dg_lo = 0 ;
		FPU_ERROR( FPU_OVF )
		return ( 1 ) ;
		}

	/*  repack into DG format  */

	dvd->dg_hi = (dvd->u_sign << 31) | (dvd->u_exp << 24) | (quo >> 4) ;
	dvd->dg_lo = 0 ;
	return ( 0 ) ;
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
	/*  result in dvd FPU register.					*/
	/*								*/
	/*  FPU_OVF, FPU_UNF, FPU_DVZ and FPU_MOV are not cleared.	*/
	/*								*/
	/*  return:	-1	underflow				*/
	/*		 0	all OK					*/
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
	/*--------------------------------------------------------------*/

	dvd->u_sign =  (dvd->dg_hi >> 31) ;
	dvd->u_exp  = ((dvd->dg_hi >> 24) & 0x7F) ;
	rem_h = (dvd->dg_hi << 8) | (dvd->dg_lo >> 24) ;
	rem_l = (dvd->dg_lo << 8) ;

	dvs->u_sign =  (dvs->dg_hi >> 31) ;
	dvs->u_exp  = ((dvs->dg_hi >> 24) & 0x7F) ;
	dvs_h = (dvs->dg_hi << 8) | (dvs->dg_lo >> 24) ;
	dvs_l = (dvs->dg_lo << 8) ;

	/*  don't alter any registers yet...  */

	if ( dvs_h == 0 )	/*  assume normalized!  */
		{
		FPU_ERROR( FPU_DVZ )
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
		else if ( rem_l >= dvs_l /* bkr : old code: dvs_l >= rem_l */ )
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

	for ( quo_l = quo_h = LSBnot = prevB0 = a = 0 ; a < 61 ; ++a )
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

	if ( (quo_h & 0x0F000000) == 0 )
		{
		while ( ((quo_h | quo_l) != 0) && ((quo_h & 0x0F000000) == 0) )
			{
			quo_h  = (quo_h <<= 4) | (quo_l >> 28) ;
			quo_l <<= 4 ;
			dvd->u_exp-- ;
			}
		/*  what about guard digit masking for Nova 4 & Eclipse and MV?  */
		}

	/*  check for exponent underflow  */

	if ( dvd->u_exp < 0 )
		{
		dvd->u_exp += 128 ;

		dvd->dg_hi = (dvd->u_sign << 31) | (dvd->u_exp << 24) | (quo_h >> 4) ;
		dvd->dg_lo = (quo_h << 28) | (quo_l >> 4) ;
		FPU_ERROR( FPU_UNF )
		return ( -1 ) ;
		}

	/*  check for exponent underflow  */

	if ( dvd->u_exp > 127 )
		{
		dvd->u_exp -= 128 ;

		dvd->dg_hi = (dvd->u_sign << 31) | (dvd->u_exp << 24) | (quo_h >> 4) ;
		dvd->dg_lo = (quo_h << 28) | (quo_l >> 4) ;
		FPU_ERROR( FPU_OVF )
		return ( 1 ) ;
		}

	/*  repack into DG format  */

	dvd->dg_hi = (dvd->u_sign << 31) | (dvd->u_exp << 24) | (quo_h >> 4) ;
	dvd->dg_lo = (quo_h << 28) | (quo_l >> 4) ;
	return ( 0 ) ;		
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

				FPU_ERROR( FPU_UNF )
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
	statum = (S_word) (fpu_status & ~FPU_MOF) ;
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
			FPU_ERROR( FPU_MOF )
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
	fpu_status &= (S_word) ~(FPU_EQZ | FPU_LTZ) ;	/*  clear result flags */
	if ( (reg->dg_hi & SIGN_BIT) != 0 )
		{
		fpu_status |= (S_word) FPU_LTZ ;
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
					fpu_status |= (S_word) (FPU_ANY | FPU_MOF) ;
					r = 1 ;
					}
				}
			else  /*  number is positive  */
				{
				h &= 0x7FFFFFFF ;
				fpu_status |= (S_word) (FPU_ANY | FPU_MOF) ;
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

		fpu_status |= (S_word) (FPU_ANY | FPU_MOF) ;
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
	fpu_status |= (S_word) (FPU_ANY | FPU_MOF) ;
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
	fpu_status &= (S_word) ~(FPU_EQZ | FPU_LTZ) ; /*  clear flags */
	if ( reg->dg_hi & SIGN_BIT )
		{
		fpu_status |= (S_word) FPU_LTZ ;		/*  # is neg	*/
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
			/*  Warning:  S/130 and C/150 (and maybe others) use -32767 rather than -32768 as limit!  */
			if ( reg->dg_hi & SIGN_BIT )
				{
				if ( v != 0x8000 )
					{
					v &= 0x7FFF ;
					v  = (S_word) ( - (S_int) v ) ;
					fpu_status |= (S_word) (FPU_ANY | FPU_MOF) ;
					r = 1 ;
					}
				}
			else  /*  number is positive  */
				{
				v &= 0x7FFF ;
				fpu_status |= (S_word) (FPU_ANY | FPU_MOF) ;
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

		fpu_status |= (S_word) (FPU_ANY | FPU_MOF) ;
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
	fpu_status |= (S_word) (FPU_ANY | FPU_MOF) ;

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

	exp =  ((reg->dg_hi >> 24) & 0x7F) ;

	if ( exp <= 64 )
		{
		/*  only fraction - force register to true zero  */

		reg->dg_hi = reg->dg_lo = 0 ;
		fpu_status = (S_word) ((fpu_status & ~(FPU_EQZ | FPU_LTZ)) | FPU_EQZ) ;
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
	fpu_status = (S_word) (fpu_status & ~(FPU_EQZ | FPU_LTZ)) ;
	if ( (reg->dg_hi & MANTISSA_BITS) == 0 )
		{
		fpu_status |= (S_word) FPU_EQZ ;
		}
	if ( (reg->dg_hi & SIGN_BIT) != 0 )
		{
		fpu_status |= (S_word) FPU_LTZ /* $$$ */ ;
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

	fpu_status &= (S_word) ~(FPU_EQZ | FPU_LTZ) ;	/*  clear flags	*/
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

				FPU_ERROR( FPU_UNF )
				return ( -1 ) ;
				}
			}
		}
	reg->dg_hi = (reg->dg_hi & SIGN_BIT) | (exp << 24) | (h >> 8) ;
	reg->dg_lo = (h << 24) | (l >> 8) ;
	return ( 0 ) ;
	}	/*  end of 'fpu_halve'  */


#define	NFPU_UPDATE_DONE	if ( FPU_IS_ANY_NOVA )		\
				    if ( fpu_status & (FPU_OVF | FPU_UNF | FPU_DVZ | FPU_MOF) ) \
					{			\
					FPU_CLR_BUSY ;		\
					FPU_SET_DONE ;		\
					FPU_UPDATE_INTR ;	\
					}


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

	fpu_status &= (FPU_IS_ANY_NOVA)?
			/* Nova    */   ~(NFPU_GTZ | FPU_EQZ | FPU_LTZ)
			/* Eclipse */ : ~(           FPU_EQZ | FPU_LTZ) ;

	if ( (r->dg_lo == 0L) && ((r->dg_hi & MANTISSA_BITS) == 0L) )
		{
		fpu_status |= FPU_EQZ ;
		}
	else if ( r->dg_hi & SIGN_BIT )
		{
		fpu_status |= FPU_LTZ ;
		}
	else if ( FPU_IS_ANY_NOVA )
		{
		/*  (Eclipses don't have this flag)  */
		fpu_status |= NFPU_GTZ ;
		}

	/*  set FPU_ANY if any of [OVF | UNF | DVZ | MOF] flags set  */

	fpu_status &= ~FPU_ANY ;

//### ?clear done in here?

	if ( fpu_status & (FPU_OVF | FPU_UNF | FPU_DVZ | FPU_MOF) )
		{
		/*  exponent overflow, exponent underflow, divide by zero or
		 *  mantissa overflow set:  say that Done should be set
		 */
		fpu_status |= FPU_ANY ;
		NFPU_UPDATE_DONE
		}
	return ( fpu_status ) ;
	}	/*  end of 'fpu_reg_status'  */


	/*==============================================================*/
	/*			   fpu_set_status			*/
	/*==============================================================*/

PUBLIC S_word fpu_set_status( S_word statum )
	{
	/*  check/set EQZ/GTZ/LTZ bits  */

	if ( FPU_IS_ANY_ECLIPSE )
		{
		/*------------------------------------------------------*/
		/*			  Eclipse			*/
		/*------------------------------------------------------*/

		if ( (statum & FPU_EQZ) != 0 )
			{
			}
		else /* EQZ = 0 */  if ( (statum & FPU_LTZ) != 0 )
			{
			statum = (S_word) ((statum & ~(FPU_EQZ | FPU_LTZ)) | FPU_LTZ) ;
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
			statum = (S_word) ((statum & ~(NFPU_GTZ | NFPU_LTZ)) | NFPU_EQZ) ;
			}
		else /* EQZ = 0 */  if ( statum & NFPU_LTZ )
			{
			statum = (S_word) ((statum & ~(NFPU_GTZ | NFPU_EQZ)) | NFPU_LTZ) ;
			}
		else /* LTZ = 0 */ if ( ! (statum & NFPU_GTZ) )
			{	/*  all zeros  */
			statum |= NFPU_GTZ ;	/*  force to GTZ  */
			}
		}

	/*  set ANY if (OVF | UNF | DVZ | MOF) set  */

	statum &= (S_word) ~FPU_ANY ;

//### ?clear done in here?

	if ( (statum & (FPU_OVF | FPU_UNF | FPU_DVZ | FPU_MOF)) != 0 )
		{
		/*  exponent overflow, exponent underflow, divide by zero or
		 *  mantissa overflow set:  say that Done should be set
		 */
		statum |= FPU_ANY ;
		NFPU_UPDATE_DONE
		}
	fpu_status = statum ;
	return ( fpu_status ) ;
	}	/*  end of 'fpu_set_status'  */


	/*==============================================================*/
	/*			       fpu_reset			*/
	/*==============================================================*/

PUBLIC int fpu_reset( void )
	{
	/*  currently same as Eclipse FCLE instruction  */
	int	i ;

	struct t_cpu_model
		{
		int	cpu ;
		int	model ;
		}  cpu_model[] =
			{
			{ FPU_CPU_NOVA	,		  0 },
			{ FPU_CPU_NOVA_4,		  0 },
			{ FPU_CPU_ECLIPSE_S120,		010 },	/* and Desktop Generation(?) */
			{ FPU_CPU_ECLIPSE_S130,		010 },
			{ FPU_CPU_ECLIPSE_C150,		006 },
			{ FPU_CPU_ECLIPSE_S140,		017 },
			{ FPU_CPU_ECLIPSE_S280,		013 },
			{ FPU_CPU_ECLIPSE_C380,		013 },
			{ -1, 				 -1 }
			} ;

/* ### move model determination to higher-level code !  $### */

	/* set 'fpu_model' to appropriate value based on 'fpu_cpu' value
	** (init or track any subsequent changes)
	*/
//###	fpu_model = -1 ;
	for ( i = 0 ; cpu_model[i].cpu >= 0 ; ++i )
	    if (cpu_model[i].cpu == fpu_cpu )
		{
//###		fpu_model = cpu_model[i].model ;
		break ;
		}

	/* reset based on 'fpu_cpu' value */

	if ( FPU_IS_ANY_ECLIPSE )
		{
		/*  Eclipse setup  */
		if ( fpu_model < 0 )
			{
//###			fpu_model = (FPU_IS_ECLIPSE_S120)
//###					? EFPU_MODEL_120
//###					: EFPU_MODEL_140 ;
			}
		/*  Eclipse S/120 doesn't clear all bits, S/140 does (?) */
		fpu_status &= (FPU_IS_ECLIPSE_S120)
				? (fpu_status & (FPU_ANY | FPU_OVF | FPU_UNF | FPU_DVZ | FPU_MOF | FPU_EQZ | FPU_LTZ))
				: 0 ;
		fpu_status |= (fpu_model & 0x000F) ;

		sp_rt_mask	= EFPU_SP_RT_MASK ;	/*  assume Eclipse FPU	*/
		dp_rt_mask	= EFPU_DP_RT_MASK ;	/*  masks default, Nova	*/
		sp_div_mask	= EFPU_SP_DIV_MASK ;	/*  init routine mods	*/
		dp_div_mask	= EFPU_DP_DIV_MASK ;	/*  these as needed	*/
		}
	else if ( FPU_IS_NOVA )
		{
		/*  standard Nova  */
		fpu_status	= 0 ;
		sp_rt_mask	= NFPU_SP_RT_MASK ;	/*  assume Nova		*/
		dp_rt_mask	= NFPU_DP_RT_MASK ;
		sp_div_mask	= NFPU_SP_DIV_MASK ;
		dp_div_mask	= NFPU_DP_DIV_MASK ;
		/*  reset FPU int bit	*/
		FPU_SET_STATUS( FPU_EQZ )
		}
	else
		{
		/*  Nova 3 or Nova 4  */
		fpu_status	= 0 ;
		sp_rt_mask	= N4FPU_SP_RT_MASK ;	/*  assume Nova 3 or 4	*/
		dp_rt_mask	= N4FPU_DP_RT_MASK ;
		sp_div_mask	= N4FPU_SP_DIV_MASK ;
		dp_div_mask	= N4FPU_DP_DIV_MASK ;
		FPU_SET_STATUS( FPU_EQZ )
		}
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

	load  { 2 } words from mem[acc]
	      { 4 }

	store { 2 } words to   mem[acc]
	      { 4 }

	    { FTEMP       }
	add { { 2 }       } to   FPAC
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
	load				 X		 X
	store				 X		 X
	add memory			 X		 X
	subtract memory			 X		 X
	multiply memory			 X		 X
	divide memory			 X		 X

	move FPAC to TEMP		---		 X
	move TEMP to FPAC		---		 X

	add TEMP to FPAC		 X		 X		 
	subtract TEMP from FPAC		 X		 X
	multiply TEMP by FPAC		 X		 X
	divide TEMP by FPAC		 X		 X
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


#define	NFPU_GETDIAG( x )	if ( FPU_IS_NOVA_4 ) { FPU_RETURN( fpu_diagmode, ac  ) ;  } ac = (S_word) (x) ;

#define	NFPU_CLOCK		if ( FPU_IS_NOVA_4 )			\
					{ FPU_RETURN( fpu_diagmode, ac  ) ;  }  \
				if ( fpu_diagmode )			\
					{				\
					/* FPU_CLR_DONE ; */			\
					/* FPU_SET_BUSY ; */			\
					/* FPU_UPDATE_INTR ; */		\
					}

#define	NFPU_UNSUPPORTED	FPU_RETURN( fpu_return, ac  ) ;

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
	/*			   fpu1_instruction			*/
	/*--------------------------------------------------------------*/

PUBLIC L_word fpu1_instruction( S_word inst, S_word ac )
	{
	/*--------------------------------------------------------------*/
	/*			Nova - FPU1, single precision		*/
	/*--------------------------------------------------------------*/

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
			break ;

	case 0x10 :	/*  DOB x, FPU1  -  secret Nova 4 start FPU microcode test instruction  */
			/*  start "microcode diagnostics, next .FSRD will read in
			 *  4-word results into memory area.
			 *
			 *  WARNING:	DOB x, 74 may also be a secondary cassette instruction,
			 *		hence used by some DG diagnostics!
			 */
			if ( FPU_IS_NOVA )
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
	FPU_RETURN( fpu_return, ac ) ;
	}	/*  end of 'fpu1_instruction'  */


	/*--------------------------------------------------------------*/
	/*			   fpu2_instruction			*/
	/*--------------------------------------------------------------*/

PUBLIC L_word fpu2_instruction( S_word inst, S_word ac )
	{
	/*--------------------------------------------------------------*/
	/*			Nova - FPU2, double precision		*/
	/*--------------------------------------------------------------*/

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
			break ;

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
			if ( FPU_IS_NOVA_4 )	/*  original Novas don't check for true zero on .FSCL  */
				{
				fpu_status = (S_word) ( (fpu_status & ~(FPU_EQZ | FPU_LTZ | NFPU_GTZ)) | NFPU_GTZ ) ;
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
			break ;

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
	FPU_RETURN( fpu_return, ac ) ;
	}	/*  end of 'fpu2_instruction'  */


	/*--------------------------------------------------------------*/
	/*			   fpu3_instruction			*/
	/*--------------------------------------------------------------*/

PUBLIC L_word fpu3_instruction( S_word inst, S_word ac )
	{
	/*--------------------------------------------------------------*/
	/*			Nova - FPU3, miscellaneous		*/
	/*--------------------------------------------------------------*/

	switch ( (inst >> 6) & 0x1F )
		{
	case 0x02 :	/*	NIOC FPU  -  secret Nova FPU clear FPU instruction  */
			/*  ?clear status also?  */
			FPU_CLR_DONE ;
			FPU_CLR_BUSY ;
			FPU_UPDATE_INTR ;
			break ;

	case 0x03 :	/*	NIOP FPU  -  secret Nova FPU "clock" instruction  */
			NFPU_CLOCK
			break ;

	case 0x04 :	/*	DIA x, FPU  -  secret Nova FPU retrieve status instruction  */
			ac  = (S_word) (fpu_status & NFPU_MASK) ;
			ac |= 0x03 ;	/*  for NFPU TEST (rev. 05)  */
			break ;

	case 0x06 :	/*	.FRST <ac>	*/
			ac = (S_word) NFPU_GET_NSTATUS ;
			FPU_CLEAR_BITS( NFPU_CLEAR )
			FPU_CLR_DONE ;
			FPU_CLR_BUSY ;
			FPU_UPDATE_INTR ;
			break ;

	case 0x08 :	/*	.FWST <ac>	*/
			NFPU_SET_NSTATUS( ac )		/*  set BZ/DN/INTR  */
			if ( (ac & ~NFPU_DIAG) == 0 )
				{
				/*  set only if no other flags set  */
				fpu_diagmode = ((ac & NFPU_DIAG) != 0)? TRUE : FALSE ;
				}
			FPU_CLR_PPM ;
			if ( (ac & NFPU_PPM) && (! FPU_IS_NOVA_4))
				{
				FPU_SET_PPM ;
				}
			FPU_CLR_INHIB ;
			if ( ac & NFPU_IOF )
				{
				FPU_SET_INHIB ;
				}
			break ;

	case 0x0A :	/*	.DOAC FPU3  -  secret Nova FPU behaviour  */
			/*  This is either secret DG FPU behaviour or
			 *  problem with many DG diags:  DOAC FPU3 is expected
			 *  to do a DOAC FPU1 (.FDS - Divide Single) for error
			 *  detection and Busy/Done purposes by DG PRIOR_X rev 6 and later.
			 *  ADES/ADEX sizer uses proper .FDS instruction for same purpose,
			 *  however.
			 */
			fpu1_instruction( inst, ac ) ;
			break ;

	default :	/*  unsupported Nova FPU instruction  */
			NFPU_UNSUPPORTED
		}
	FPU_RETURN( fpu_return, ac ) ;
	}	/*  end of 'fpu3_instruction'  */


	/*--------------------------------------------------------------*/
	/*			     fpu3_reset				*/
	/*--------------------------------------------------------------*/

PUBLIC int fpu3_reset( void )
	{
	/*--------------------------------------------------------------*/
	/*  Reset up the Nova-specific FPU (device) emulation sub-	*/
	/*  system.							*/
	/*--------------------------------------------------------------*/

	fpu_accs[0].dg_hi = fpu_accs[0].dg_lo = 0 ;	/* clear FPACs first,	*/
	fpu_accs[1].dg_hi = fpu_accs[1].dg_lo = 0 ;	/* then update status	*/
	fpu_accs[2].dg_hi = fpu_accs[2].dg_lo = 0 ;	/* using fpu_reset()	*/
	fpu_accs[3].dg_hi = fpu_accs[3].dg_lo = 0 ;

	fpu_reset() ;
	fpu_microcheck = FALSE ;	/*  reset secret DG Nova 4 micro-code check flag  */
	fpu_diagmode   = FALSE ;	/*  reset secret DG Nova 840 diagnostic mode  */
	FPU_CLR_BUSY ;			/*  clear busy, done and interrupts  */
	FPU_CLR_DONE ;
	FPU_CLR_INHIB ;
	FPU_UPDATE_INTR ;
	return ( 0 ) ;
	}	/*  end of 'fpu3_reset'  */


	/*--------------------------------------------------------------*/
	/*			      fpu3_term				*/
	/*--------------------------------------------------------------*/

PUBLIC int fpu3_term( void )
	{
	/*--------------------------------------------------------------*/
	/*  Clean up the Nova-specific FPU emulation subsystem.		*/
	/*  Restore any	under/over-flow and/or exception handler(s).	*/
	/*								*/
	/*--------------------------------------------------------------*/

	fpu3_reset() ;
	return ( 0 ) ;
	}	/*  end of 'fpu3_term'  */


	/*--------------------------------------------------------------*/
	/*			       fpu3_init			*/
	/*--------------------------------------------------------------*/

PUBLIC int fpu3_init( void )
	{
	/*--------------------------------------------------------------*/
	/*  Nova-specific FPU initialization (as device).		*/
	/*--------------------------------------------------------------*/

	/*  fpu3 stuff gets init'ed by 'io_enable' code, so don't
	 *  set him up automatically...
	 */
	fpu3_reset() ;
	return ( 0 ) ;
	}	/*  end of 'fpu3_init'  */


/************************************************************************/
/*				end of FPU.C				*/
/************************************************************************/
