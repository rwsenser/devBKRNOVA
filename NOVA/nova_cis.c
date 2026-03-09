/************************************************************************/
/*                                                                      */
/*                           N O V A _ C I S . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 1985-2023, Wild Hare Computer Systems, Inc.,           */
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


/*
//%%% 2024-Aug-16, 008

'fpu_reg' changed to 'fpu_cis' to eliminate name conflict during Nova/Eclipse/MV
code integration ['fpu_tmp' was also a conflict] 

//%%%
should add [CPU} option to support interruptable instruction versus non-interruptable
code to accommodate DG diagnostics.
use I/O system or CPU system ion_defer definitions

//%%%
Global C is now CARRY 

*/

#define	_NOVA_CIS_C_

#include "nova_defs.h"

#include "nova_cpu.h"
#include "nova_cis.h"
#include "nova_fpu.h"



#define	CIS_ATTR_TYPE( x )	(((x) >> 5) & 0x0007)
#define	CIS_ATTR_SIZE( x )	(((x)       & 0x001F) + ((CIS_ATTR_TYPE(x) == 5)? 0 : 1))
#define	CIS_BPTR( x )		( x & 0xFFFF ) /* 16-bit */

#define	INCREMENT_BPTR( x )	x = (x + 1) & 0xFFFF ;	/* (16-bit byte pointer) */
#define	DECREMENT_BPTR( x )	x = (x - 1) & 0xFFFF ;	/* (16-bit byte pointer) */

#define	GET_NEXT_BYTE( p, d )	{ d = get_byte( p ) ; INCREMENT_BPTR( p ) }  /* watch out for side-effects if 'get_byte' is a macro! */
#define	PUT_NEXT_BYTE( p, d )	{ put_byte( p, d )  ; INCREMENT_BPTR( p ) }  /* watch out for side-effects if 'get_byte' is a macro! */

#define	CARRY_ZERO	0
#define	CARRY_ONE	0x10000


	/* CROCK: interruptable instruction test included to make obscure DG diagnostic "happy" */

#define	ion_defer	(INT_NO_ION_PENDING | INT_ION_MAP)	/*     interruptable in this rev */
//###  #define	ion_defer	0						/* non-interruptable in this rev */

/*
	Commercial Instruction Set "Attribute Specifier Word"
	
	+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
	|  0 |  1 |  2 |  3 |  4 |  5 |  6 |  7 |  8 |  9 | 10 | 11 | 12 | 13 | 14 | 15 |
	+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
	\-------------------+------------------/ \------+-----/ \-----------+-----------/
                            |                           |                   |
                       "reserved"                      type                size

	 0- 7	reserved for future use
	 8-10	data type specifier:

		0 - unpacked decimal, trailing sign
		1 - unpacked decimal, leading  sign
		2 - unpacked decimal, trailing sign, separate
		3 - unpacked decimal, leading  sign, separate
		4 - unpacked decimal, unsigned
		5 - packed decimal
		6 - two's complement integer, byte aligned
		7 - floating point, byte aligned

	11-15	size of data item:
		for all data types except data type 5 -
			number of bytes in the number, including leading or
			trailing signs, minus 1;
		for data type 5 -
			the number of digits (odd or even) in the number



				CIS Fault Summary

		words
	code	pushed	instruction(s)	reason					AC2		AC3
	----	------	--------------	------					---		---
	 0	  9	EDIT		invalid digit or alphabetic		SI to digit	DI	
					character found by DMVA or DMVN;
					AC2 = SI
	 1	  5	EDIT		invalid data type (6 or 7);		orig SI		orig DI
					AC3 = SI
	 2	  9	EDIT		data type 5 for DMVA or DMVC;		orig SI		orig DI
					AC2 = SI
	 3	  9	EDIT		invalid EDIT sub-opcode (> 27(8));	orig SI		orig DI
					AC2 = SI (what about P?)
					(also used for internal assert or
					 fatal conditions)
	 4	  5	LDI,STI,STIX	number too large to convert to
					specified data type;
					SI/DI is in AC2
	 5	  ?	<none>		<"reserved for future use">
	 6	  5	LSN, LDI, LDIX,	invalid sign code for data type;
			EDIT		AC3 = SI
	 7	  5	LSN, LDI, LDIX	invalid digit;
					AC2 = SI

	AC0 = -1 (0xFFFF) during fault
	AC1 = fault code



Notes:	EDIT is interruptable in current release but could be speeded up if this
	test is removed.

	EDIT initial sign test could be dramatically speeded up by dedicated
	code rather than generic "load" routine.

	EDIT CIS fault stack extra 4 pushed items should match that of DG's
	fault stack; we only guess at what is in those extra 4 words.

	MV WEDIT BCD sign can be 0x0F in addition to 0x0C, Eclipse [16-bit]
	does not supposedly support this (but diagnostics don't seem to care
	 if it is unconditionally checked for in our code).

cleanups:
	- 'cis_load()' status code standards cleanup
	- EDIT
		. WEDIT vs. EDIT setup
		. restart test - emulate or remove keyed off -1 AC0
		. DMVA type 5 DI/SI swap question
		. J_ADDRESS() masking to 16 or 32 bits?
		. simplified temp variable use
		. DAPU and others change OPPC to same value for infinite
		  loop; diagnostics okay but possibly fatal in production!
		  (lastop == thisop testing?)
		. eliminate interrupt test to make EDIT atomic operation
	- general comments: fault codes, signed values, BCD quirks
	- CIS_BPTR tests for 16- vs. 32- bit instructions
	- 16- vs. 32- bit CIS fault
	- what happens on a minus zero load display (i.e. "}0000" or
	   -0000 for EDIT; anything that uses 'cis_valid_sign()' rather
	   than doing a complete numeric load?)  This could be -big-
	  issue of incompatibility
	- separation and communication between main CPU and this CIS module
	- parameterize CIS fault codes
 */

	/*--------------------------------------------------------------*/
	/*			NOVA_CIS local prototypes		*/
	/*--------------------------------------------------------------*/

			/*  <none in this release>  */


	/*--------------------------------------------------------------*/
	/*			NOVA_CIS local variables		*/
	/*--------------------------------------------------------------*/

union	{
	unsigned char	byte [ 8 ] ;
	L_word		lword[ 2 ] ;
	}	
	value ;

	FPU_reg		fpu_cis ;			/* local FPU register */
static	unsigned char	cis_digits[ 33 ] ;
static	int		cis_sign ;


	/****************************************************************/
	/*		    Commercial Instruction Set			*/
	/****************************************************************/


				/*----------------------*/
				/*   cis_fp_to_digits	*/
				/*----------------------*/

			int cis_fp_to_digits( FPU_reg * freg )
				{
				int		a ;
				unsigned char	datum ;

				/*--------------------------------------*/
				/*  Convert FPU register mantissa to	*/
				/*  ASCII digits.  Mantissa assumed to	*/
				/*  be an integer.			*/
				/*					*/
				/*  enter:	freg	FP register	*/
				/*					*/
				/*  return:	int	# digits	*/
				/*					*/
				/*		'cis_digits' set;	*/
				/*		'cis_sign' set		*/
				/*--------------------------------------*/

				/*  convert binary to ASCII, [0] = low-order digit, [a] = high-order digit  */

				cis_sign = (freg->dg_hi & 0x80000000)? 1 : 0 ;
				fpu_scale( freg, 0x4E00 ) ;
				freg->dg_hi = ((freg->dg_hi & 0x00FFFFFF) << 4) | ((freg->dg_lo >> 28) & 0x000F);
				freg->dg_lo &= 0x0FFFFFFF ;
				memset( &cis_digits, '0', sizeof(cis_digits) ) ;

				for ( a = 0 ; (freg->dg_hi | freg->dg_lo) ; a++ )
					{
					datum = freg->dg_hi % 10 ;
					freg->dg_hi /= 10 ;
					freg->dg_lo |= ((datum << 28) & 0xF0000000) ;
					datum = freg->dg_lo % 10 ;
					freg->dg_lo /= 10 ;
					freg->dg_lo &= 0x0FFFFFFF ;
					cis_digits[a] = (datum + '0') ;
					}
				return ( a ) ;
				}	/*  end of 'cis_fp_to_digits'  */


				/*----------------------*/
				/*   cis_fp_to_digits	*/
				/*----------------------*/

			int cis_digit_count( void )
				{
				int		a ;

				/*--------------------------------------*/
				/*  return # of significant digits in	*/
				/*  'cis_digits', but always return at	*/
				/*  least '1'.				*/
				/*--------------------------------------*/

				for ( a = 31 ; a != 0 ; a-- )
				    if (cis_digits[a] != '0')
					{ break ; }
				return ( (++a) ) ;
				}	/*  end of 'cis_digit_count'  */


			/*------------------------------*/
			/*	  cis_store_display	*/
			/*------------------------------*/

		int cis_store_display( int size, int * ubpp, FPU_reg * freg, int leading, int separate )
			{
			int		a ;	/*  -must- be int  */
			unsigned char	datum ;
			unsigned char	pos[ 16 ] = { '{', 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', '?', '?', '?', '?', '?', '?' } ;
			unsigned char	neg[ 16 ] = { '}', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', '?', '?', '?', '?', '?', '?' } ;
			int		orig_ubpp ;
			int		code ;

			/*----------------------------------------------*/
			/*  Load CIS display datum into our binary	*/
			/*  accumulator.				*/
			/*						*/
			/*  enter:	size	size of item		*/
			/*		ubpp	ptr to first user byte	*/
			/*		freg	ptr to FP register -or-	*/
			/*			NULL if in 'cis_digits'	*/
			/*		leading	 0 = no sign		*/
			/*			-1 = trailing		*/
			/*			 1 = leading		*/
			/*		separate 0 = not separate	*/
			/*			 1 = separate		*/
			/*		checksz	check for size overflow?*/
			/*						*/
			/*						*/
			/*  return:	0	good conversion		*/
			/*			(0 != DG fault code)	*/
			/*		5	number overflow		*/
			/*		6	illegal sign		*/
			/*		7	illegal character	*/
			/*						*/
			/*	sign	 1  positive, non-zero		*/
			/*		 0  positive, zero		*/
			/*		-1  negative, non-zero		*/
			/*		-2  negative, zero		*/
			/*						*/
			/*		value	58-bit number right-	*/
			/*			justified		*/
			/*						*/
			/*		cis_digits			*/
			/*		cis_sign			*/
			/*						*/
			/*	Note:	Return codes match DG CIS	*/
			/*		fault values.			*/
			/*						*/
			/*		Fault returns may not set	*/
			/*		sign properly.			*/
			/*----------------------------------------------*/

			code = 0 ;
			if (freg != NULL)
				{ a = cis_fp_to_digits( freg ) ; }
			else
				{ a = cis_digit_count() ; }
			orig_ubpp = *ubpp ;
			if (leading)
			    if (separate)
				{
				size-- ;
				if (leading > 0)
					{ ++(*ubpp) ; }
				}

			if (a > size)
				{ code = 8 ; }		/*  dest field too small  */
			if (a > 16)
			    if (freg != NULL)
				{
				/*  FP register is > 10^16-1, so DG says error!  */
				code = 4 ;
				}

			/* WARNING: post-decrement of 'size' is needed for proper 
			**		array address and comparisons!
			*/

			for ( ; (size--) != 0 ; )
				{
				datum = (size < a)? cis_digits[size] : '0' ;
				PUT_NEXT_BYTE( *ubpp, datum )
				}
			if (leading < 0)
				{
				/*  trailing  */
				if (separate)
					{
					PUT_NEXT_BYTE( *ubpp, ((cis_sign)? '-' : '+') )
					}
				else /*  display sign  */
					{
					datum = (cis_digits[0] & 0x0F) ;
					datum = (cis_sign)? neg[ datum ] : pos[ datum ] ;
					put_byte( ((*ubpp) - 1), datum ) ;
					}
				}
			else if (leading > 0)
				{
				/*  leading  */
				if (separate)
					{
					put_byte( orig_ubpp, ((cis_sign)? '-' : '+') ) ;
					}
				else
					{
					datum = (get_byte(orig_ubpp) & 0x0F) ;
					datum = (cis_sign)? neg[ datum ] : pos[ datum ] ;
					put_byte( (orig_ubpp), datum ) ;
					}
				}
			return ( code ) ;
			}	/*  end of 'cis_store_display'  */


		/*----------------------------------------------*/
		/*		      cis_store			*/
		/*----------------------------------------------*/

	int cis_store( int attribute, int * ubpp, FPU_reg * freg )
		{
		unsigned		size ;
		unsigned		type ;
		unsigned char		datum ;
		int			a ;	/*  <must be signed int>  */
		int			code ;
		int			sign ;
		unsigned char		signChar ;

		/*------------------------------------------------------*/
		/*  Store CIS datum of specified type into our binary	*/
		/*  accumulator.					*/
		/*							*/
		/*  enter:	attribute  CIS attribute specifier	*/
		/*		ubbp	user byte pointer's pointer	*/
		/*		FPU_reg	pointer to FP register -or-	*/
		/*			NULL if input in 'cis_digits'!	*/
		/*							*/
		/*  return:	code	0  loaded okay			*/
		/*			5  number overflow		*/
		/*			6  illegal sign			*/
		/*			7  illegal character		*/
		/*			8  target field too small for	*/
		/*			   number, but still do some	*/
		/*			   partial conversion		*/
		/*------------------------------------------------------*/

		code = 0 ;		/*  assume loaded okay	*/
		sign = 0 ;		/*  assume positive, 0	*/
		type = CIS_ATTR_TYPE( attribute ) ;
		size = CIS_ATTR_SIZE( attribute ) ;
		if ( freg != NULL )
			{
			if (freg->dg_hi | freg->dg_lo)
			     if (type != 7 /* FP */)
				{
				fpu_integerize( freg ) ;

				/*  scale if not destination type 7...  */

				if ((freg->dg_hi | freg->dg_lo) != 0)
					{ fpu_scale( freg, 0x4E00 ) ; }
				}
			value.lword[0] = freg->dg_hi ;
			value.lword[1] = freg->dg_lo ;
			}

		switch ( type )
			{
		case 0:	/*  unpacked decimal, trailing sign  */
			code = cis_store_display( size, ubpp, freg, -1, 0 ) ;
			break ;

		case 1:	/*  unpacked decimal, leading sign  */
			code = cis_store_display( size, ubpp, freg, 1, 0 ) ;
			break ;

		case 2:	/*  unpacked decimal, trailing sign, separate  */
			code = cis_store_display( size, ubpp, freg, -1, 1 ) ;
			break ;

		case 3:	/*  unpacked decimal, leading sign, separate  */
			code = cis_store_display( size, ubpp, freg, 1, 1 ) ;
			break ;

		case 4:	/*  unpacked decimal, unsigned  */
			code = cis_store_display( size, ubpp, freg, 0, 0 ) ;
			break ;

		case 5:	/*  packed decimal  */
			if (freg != NULL)
				{ a = cis_fp_to_digits( freg ) ; }
			else
				{ a = cis_digit_count() ; }
			if (size < a)
				{
				code = 8 ;
				/*  still do partial conversion  */
				}
			if (a > 16)
			    if (freg != NULL)
				{
				code = 4 ;
				break ;
				}

			for ( get_byte(*ubpp) ; (size--) > 0 ;  )
				{
				signChar = (size < a)? (cis_digits[size] & 0x0F) : 0 ;
				if (size & 1)
					{
					datum = (datum & 0xF0) | signChar ;
					PUT_NEXT_BYTE( *ubpp, datum )
					datum = get_byte( *ubpp ) ;
					}
				else
					{ datum = (signChar << 4) ; }
				}
			datum = (datum & 0xF0) | ((cis_sign)? 0x0D : 0x0C) ;
			PUT_NEXT_BYTE( *ubpp, datum ) ;  /*  (DG diags want this to point after sign byte)  */
			break ;

		case 6:	/*  two's-complement integer [byte aligned]  */

			signChar = 0 ;
			if (freg != NULL)
				{
				if (freg->dg_hi & 0x80000000)
					{
					signChar = 0xFF ;
					freg->dg_hi &= 0x00FFFFFF ;
					freg->dg_hi = ~freg->dg_hi ;
					freg->dg_lo = ~freg->dg_lo + 1 ;
					if ( freg->dg_lo == 0 )
						{ freg->dg_hi++ ; }
					}
				else
					{ value.lword[0] &= 0x00FFFFFF ; }

				value.byte[0] = (freg->dg_hi >> 24) ;
				value.byte[1] = (freg->dg_hi >> 16) ;
				value.byte[2] = (freg->dg_hi >>  8) ;
				value.byte[3] = (freg->dg_hi      ) ;

				value.byte[4] = (freg->dg_lo >> 24) ;
				value.byte[5] = (freg->dg_lo >> 16) ;
				value.byte[6] = (freg->dg_lo >>  8) ;
				value.byte[7] = (freg->dg_lo      ) ;
				}

			a = 8 - size ;
			for ( ; a < 8 ; a++ )
				{
				datum = ((a >= 0) && (a < 8)) ? value.byte[a] : signChar ;
				PUT_NEXT_BYTE( *ubpp, datum )
				}
			break ;

		case 7:	/*  floating point [byte aligned]  */

			value.byte[0] = (freg->dg_hi >> 24) ;
			value.byte[1] = (freg->dg_hi >> 16) ;
			value.byte[2] = (freg->dg_hi >>  8) ;
			value.byte[3] = (freg->dg_hi      ) ;

			value.byte[4] = (freg->dg_lo >> 24) ;
			value.byte[5] = (freg->dg_lo >> 16) ;
			value.byte[6] = (freg->dg_lo >>  8) ;
			value.byte[7] = (freg->dg_lo      ) ;

			a = 0 ;
			if (size < 8)
				{
				code = 4 ;		/*  dest field too small  */
				a = (8 - size) ;	/*  move low-order bytes  */
				size = 8 ;
				}
			for ( ; a < size ; a++ )
				{
				datum = (a < 8) ? value.byte[a] : 0 ;
				PUT_NEXT_BYTE( *ubpp, datum )
				}
			break ;
			}
		return ( code ) ;
		}	/*  end of 'cis_store'  */



		/*----------------------------------------------*/
		/*		  cis_valid_alpha		*/
		/*----------------------------------------------*/

	PRIVATE int cis_valid_alpha( int type, int kar )
		{
		return ( (kar == ' ')
				||
			((kar >= 'A') && (kar <= 'Z'))
				||
			((kar >= 'a') && (kar <= 'z')) ) ;
		}	/*  end of 'cis_valid_alpha'  */


		/*----------------------------------------------*/
		/*		  cis_valid_sign		*/
		/*----------------------------------------------*/

	PRIVATE int cis_valid_sign( int type, int size, int bptr  )
		{
		int		kar ;

		/*------------------------------------------------------*/
		/* Use brute force tests to check sign validity for	*/
		/* given data item.					*/
		/*							*/
		/*  enter:	type	data type nibble		*/
		/*		size	data size			*/
		/*		bptr	byte pointer of data item in	*/
		/*			user memory			*/
		/*							*/
		/*  return:	-1	invalid sign digit for type;	*/
		/*		 0	positive number			*/
		/*		 1	negative number			*/
		/*------------------------------------------------------*/

		switch ( type )
			{
		case 0:	/*  signed, trailing	*/

			bptr = bptr + size - 1 ;

			/*  (drop throught to following code...)  */

		case 1:	/*  signed, leading	*/

			kar = get_byte( bptr ) ;

			/*  (common signed, overpunch code test code...) */

			if ( ((kar >= 'A') && (kar <= 'I'))
					   ||
			     (kar == ' ') || (kar == '0') || (kar == '{') || (kar == '+') )
				{ return ( 0 ) ; }
			if ( ((kar >= 'J') && (kar <= 'R'))
					   ||
			     (kar == '}') || (kar == '-') )
				{ return ( 1 ) ; }
			return ( -1 ) ;
 
		case 2:	/* signed, trailing, separate  */

			bptr = bptr + size - 1 ;

		case 3:	/*  signed, leading, separate  */

			kar = get_byte( bptr ) ;
			if (kar == '+')
				{ return ( 0 ) ; }
			if (kar == '-')
				{ return ( 1 ) ; }
			return ( -1 ) ;

		case 4:	/*  unsigned  */
			return ( 0 ) ;	/*  what does DG test?  */

		case 5:	/*  packed decimal (BCD)  */
			kar = get_byte( (bptr + (size >> 1)) ) ;
			if (! (size & 1))
				{ kar = kar >> 4 ; }  /* left nibble */
			kar = (kar & 0x0F) ;
			if (kar == 0x0C)
				{ return ( 0 ) ; }
			if (kar == 0x0D)
				{ return ( 1 ) ; }
			/*  MV - 'F' for positive  */
			if (kar == 0x0F)
				{ return ( 0 ) ; }
			return ( -1 ) ;

		case 6:	/*  binary (implicitly signed)  */
			return ( (get_byte(bptr) & 0x80)? 1 : 0 ) ;

		case 7:	/*  floating point  */
			if (size > 1)
				{
				/*  1st mantissa byte has sign bit  */
				return ( (get_byte(bptr) & 0x80)? 1 : 0 ) ;
				}
			return ( -1 ) ;
			}
		return ( -1 ) ;	/*  (just in case anything slips through)  */
		}	/*  end of 'cis_valid_sign'  */


		/*----------------------------------------------*/
		/*		  cis_valid_digit		*/
		/*----------------------------------------------*/

	PRIVATE int cis_valid_digit( int type, int kar )
		{
		if ( type < 5 )
			{
			if ( (kar >= '0') && (kar <= '9') )
				{ return ( kar ) ; }

			/*  what about an unsigned ' ' <space> code?  */
			/*  do this...
			if ( kar == ' ' )
				{ return ( '0' ) ; }
			 */
			if ( type == 4 )
				{ return ( -1 ) ; }	/*  unsigned and not a digit char  */
			if ( (kar >= 'J') && (kar <= 'R') )
				{ return ( (kar - 'J') + '1' ) ; }
			if ( (kar >= 'A') && (kar <= 'I') )
				{ return ( (kar - 'A') + '1' ) ; }
			if ( (kar == '+') || (kar == '{') || (kar == ' ') )
				{ return ( '0' ) ; }
			if ( kar == '}' )
				{ return ( '0' ) ; }
			/*  drop through to return a -1  */
			}
		else if ( type == 5 )
			{
			if ( (kar >= 0) && (kar <= 9) )
				{ return ( (kar + '0') ) ; }
			if ( (kar == 0x0C) || (kar == 0x0D) )
				{ return ( '0' ) ; }
			/*  MV - 'F' for positive  */
			if ( kar == 0x0F )
				{ return ( 0 ) ; }
			/*  drop through to return a -1  */
			}
		return ( -1 ) ;
		}	/*  end of 'cis_valid_digit'  */


			/*------------------------------*/
			/*	  cis_load_display	*/
			/*------------------------------*/

		int cis_load_display( int size, int * ubpp, int * sign, int leading, int separate, Boolean checksz )
			{
			int		a ;
			unsigned char	datum ;
			int		x ;

			/*----------------------------------------------*/
			/*  Load CIS display datum into our binary	*/
			/*  accumulator.				*/
			/*						*/
			/*  enter:	size	size of item		*/
			/*		ubpp	ptr to first user byte	*/
			/*		sign	ptr to sign indicator	*/
			/*		leading	 0 = no sign		*/
			/*			-1 = trailing		*/
			/*			 1 = leading		*/
			/*		separate 0 = not separate	*/
			/*			 1 = separate		*/
			/*		checksz	check for size overflow?*/
			/*						*/
			/*						*/
			/*  return:	0	good conversion		*/
			/*			(0 != DG fault code)	*/
			/*		4	number overflow		*/
			/*		6	illegal sign		*/
			/*		7	illegal character	*/
			/*						*/
			/*		sign	 1  positive, non-zero	*/
			/*			 0  positive, zero	*/
			/*			-1  negative, non-zero	*/
			/*			-2  negative, zero	*/
			/*						*/
			/*		value	58-bit number right-	*/
			/*			justified		*/
			/*						*/
			/*	Note:	Return codes match DG CIS	*/
			/*		fault values.			*/
			/*						*/
			/*		Fault returns may not set	*/
			/*		sign properly.			*/
			/*						*/
			/*		'cis_digits' updated		*/
			/*		'cis_sign' set if negative	*/
			/*----------------------------------------------*/

			value.lword[0] = value.lword[1] = 0 ;
			*sign	 = 0 ;	/*  assume positive, zero  */
			datum	 = 0 ;
			cis_sign = 0 ;
			if ( separate )	
				{
				if ( leading == 0 )
					{
					/*  sanity check failed - unsigned separate is impossible  */

					printf( "CIS error: leading = %d and separate = %d \n", leading, separate ) ;
					return ( 6 ) ;
					}
				--size ;	/*  one less data digit  */
				if ( leading > 0 )
					{
					GET_NEXT_BYTE( *ubpp, datum ) ;
					}
				else
					{
					datum = get_byte( (*ubpp + size) ) ;
					}
				if ( datum == '-' )
					{
					*sign = -2 ;	/*  negative, zero  */
					cis_sign = 1 ;
					}
				else if ( datum != '+' )
					{
					return ( 6 ) ;	/*  illegal sign  */
					}
				}

			if ( checksz )
			    if ( size > 16 )
				{
				return ( 4 ) ;
				}
			for ( x = 31, a = 0 ; a < size ; a++ )
				{
				GET_NEXT_BYTE( *ubpp, datum )
				if ( datum == ' ' )
					{ datum = '0' ; }
				if ( (datum >= '0') && (datum <= '9') )
					{ datum = (unsigned char) (datum - '0') ; }
				else if ( leading == 0 )
					{ return ( 7 ) ; }	/*  unsigned - illegal character  */
				else if ( separate )
					{ return ( 7 ) ; }	/*  separate - illegal character (sign already checked)  */
				else if ( (leading < 0) /* trailing */ && (a != (size-1)) )
					{ return ( 7 ) ; }	/*  not trailing sign position - illegal character  */
				else if ( (leading > 0) /* leading */ && (a != 0) )
					{ return ( 7 ) ; }	/*  not leading sign position - illegal character  */
				else if ( (datum >= 'A') && (datum <= 'I') )
					{ datum = (unsigned char) (datum - '@') ; }
				else if ( (datum == '+') || (datum == '{') || (datum == ' ') )
					{
					datum = 0 ;
					*sign = 0 ;
					}
				else if ( (datum >= 'J') && (datum <= 'R') )
					{
					datum = (unsigned char) (datum - ('J' - 1)) ;
					*sign = 1 ;
					}
				else if ( (datum == '-') || (datum == '}') )
					{
					datum = 0 ;
					*sign = -2 ;	/*  negative, zero  */
					cis_sign = 1 ;
					}
				else
					{
					return ( 6 ) ;	/*  illegal sign  */
					}
				cis_digits[ (x--) ] = datum ;
				value.lword[1]  = (value.lword[1] * 10) + datum ;
				value.lword[0]  = (value.lword[0] * 10) + ((value.lword[1] >> 28) & 0x000F) ;
				value.lword[1] &= 0x0FFFFFFF ;
				if ( value.lword[0] & 0xF0000000 )
				    if ( checksz )
					{
					return ( 4 ) ;	/*  number overflow  */
					}
				}

			/*  Make sure that we account for a trailing separate sign	*/
			/*  when incrementing past the value.				*/

			/* $$$
			if (separate && (leading < 0)) (*ubpp)++;
			 */
			value.lword[1] |= ((value.lword[0] << 28) & 0xF0000000) ;
			value.lword[0] >>= 4 ;
			if ( value.lword[0] | value.lword[1] )
				{
				*sign = (*sign == 0)? 1 /* positive, non-zero */ : -1 /* negative, non-zero */ ;
				}
			{
			/*static int debug_me = 0 ; */

			if ( 0/*debug_me*/ )
				{
				printf( " <%08x %08x> ", (unsigned) value.lword[0], (unsigned) value.lword[1] ) ;
				}
			}
			return ( 0 ) ;
			}	/*  end of 'cis_load_display'  */


		/*----------------------------------------------*/
		/*		      cis_load			*/
		/*----------------------------------------------*/

	int cis_load( int attribute, int * ubpp, int * sign, Boolean checksz )
		{
		unsigned		size ;
		unsigned		type ;
		unsigned char		datum ;
		unsigned		a ;
		int			code ;
		int			x ;

		/*------------------------------------------------------*/
		/*  Load CIS datum of specified type into our binary	*/
		/*  accumulator.					*/
		/*							*/
		/*  enter:	attrib	CIS attribute specifier		*/
		/*		ubpp	user byte pointer's pointer	*/
		/*		sign	pointer to returned CIS sign	*/
		/*		checksz	check size/field overflow?	*/
		/*							*/
		/*  return:	code	0  loaded okay			*/
		/*			5  number overflow		*/
		/*			6  illegal sign			*/
		/*			7  illegal character		*/
		/*							*/
		/*		sign	 1  positive, non-zero		*/
		/*			 0  positive, zero		*/
		/*			-1  negative, non-zero		*/
		/*			-2  negative, zero		*/
		/*							*/
		/*		for types 0 - 5:			*/
		/*							*/
		/*		'cis_digits' set to decoded value;	*/
		/*		'cis_sign' set to positive/negative	*/
		/*------------------------------------------------------*/

		code  = 0 ;		/*  assume loaded okay	*/
		*sign = 0 ;		/*  assume positive, 0	*/
		value.lword[0] = value.lword[1] = 0 ;
		type = CIS_ATTR_TYPE( attribute ) ;
		size = CIS_ATTR_SIZE( attribute ) ;
		memset( &cis_digits, 0xFF, sizeof(cis_digits) ) ;
		cis_sign = 0 ;

		switch ( type )
			{
		case 0:	/*  unpacked decimal, trailing sign  */
			code = cis_load_display( size, ubpp, sign, -1, 0, checksz ) ;
			break ;

		case 1:	/*  unpacked decimal, leading sign  */
			code = cis_load_display( size, ubpp, sign, 1, 0, checksz ) ;
			break ;

		case 2:	/*  unpacked decimal, trailing sign, separate  */
			code = cis_load_display( size, ubpp, sign, -1, 1, checksz ) ;
			break ;

		case 3:	/*  unpacked decimal, leading sign, separate  */
			code = cis_load_display( size, ubpp, sign, 1, 1, checksz ) ;
			break ;

		case 4:	/*  unpacked decimal, unsigned  */
			code = cis_load_display( size, ubpp, sign, 0, 0, checksz ) ;
			break ;

		case 5:	/*  packed decimal  */
			/* $$$ check size after initial leading non-zero BCD #?
			 */
			if ( checksz )
			    if ( size > 16 )
				{
				code = 4 ;
				break ;		/*  return without conversion  */
				}

			/*  get the first (and possibly only) byte, at least
			 *  one byte obtained even if just for the sign
			 *  (i.e. size == 0 which should not happen)
			 */
			GET_NEXT_BYTE( *ubpp, datum )
			if ( ! (size & 1) )
				{ datum &= 0x0F ; }  /* even size, clear hi-order nibble  */

			for ( x = 31 ; (size--) > 0 ; )
				{
				a = datum >> 4 ;
				if ( size & 1 )
					{
					a = datum ;
					GET_NEXT_BYTE( *ubpp, datum )
					}
				a &= 0x0F ;
				if ( a > 9 )
					{
					return ( 7 ) ;
					}
				cis_digits[ (x--) ] = a ;
				value.lword[1]  = (value.lword[1] * 10) + a ;
				value.lword[0]  = (value.lword[0] * 10) + ((value.lword[1] >> 28) & 0x000F) ;
				value.lword[1] &= 0x0FFFFFFF ;
				if ( value.lword[0] & 0xF0000000 )
				    if ( checksz )
					{
					return ( 4 ) ;	/*  overflow  */
					}
				}
			datum &= 0x0F ;
			if ( datum == 0x0D )
				{
				*sign = -2 ;
				cis_sign = 1 ;
				}
			else if ( (datum != 0x0C) && (datum != 0x0F) /* MV 0x0F "only" */ )
				{
				return ( 6 ) ;	/*  illegal sign nibble  */
				}
			value.lword[1]  |= ((value.lword[0] << 28) & 0xF0000000) ;
			value.lword[0] >>= 4 ;
			if ( value.lword[0] | value.lword[1] )
				{
				*sign = (*sign == 0)? 1 /* positive, non-zero */ : -1 /* negative, non-zero */ ;
				}
			break ;

		case 6:	/*  two's-complement integer [byte aligned]  */
			datum = get_byte( *ubpp ) ;  /* $$ temporary for debug */
			if ( datum & 0x80 )
				{
				/*  number is negative and assume non-zero  */
				value.lword[0] = value.lword[1] = 0xFFFFFFFF ;
				*sign = -1 ;
				}
			if ( size > 8 )
				{
				*ubpp += (size - 8) ;
				size = 8 ;
				}
			for ( a = (8 - size) ; a < 8 ; a++ )
				{
				datum = get_byte( *ubpp ) ;
				value.byte[ a ] = datum ;
				++(*ubpp) ;
				}

			value.lword[0] = (L_word) ( ((value.byte[0] << 24) & 0xFF000000)
						  | ((value.byte[1] << 16) & 0x00FF0000)
						  | ((value.byte[2] <<  8) & 0x0000FF00)
						  | ((value.byte[3]      ) & 0x000000FF)
						  ) ;
			value.lword[1] = (L_word) ( ((value.byte[4] << 24) & 0xFF000000)
						  | ((value.byte[5] << 16) & 0x00FF0000)
						  | ((value.byte[6] <<  8) & 0x0000FF00)
						  | ((value.byte[7]      ) & 0x000000FF)
						  ) ;

			if ( (value.lword[0] | value.lword[1]) != 0 )
				{
				/*  no such thing as "negative zero" in 2's
				 *  complement, so  must be positive or negative
				 *  non-zero
				 */
				*sign = (value.lword[0] & 0x80000000)? -1 : 1 ;
				}
			/*  $$$ should this really be here?  $$$  */
			if ( value.lword[0] & 0x80000000 )
				{
				value.lword[0] = ~value.lword[0] ;
				value.lword[1] = ~value.lword[1] + 1 ;
				if ( value.lword[1] == 0 )
					{ value.lword[0]++ ; }
				}

			break ;

		case 7:	/*  floating point [byte aligned]  */
			/*  (assume normalized)  */
			if ( size > 8 )
				{ size = 8 ; }
			for ( a = 0 ; a < size ; a++ )
				{
				datum = get_byte( *ubpp ) ;
				value.byte[ a ] = datum ;
				++(*ubpp) ;
				}
			*sign = 1 ;	/*  assume positive, non-zero  */

			value.lword[0] = (L_word) ( ((value.byte[0] << 24) & 0xFF000000)
						  | ((value.byte[1] << 16) & 0x00FF0000)
						  | ((value.byte[2] <<  8) & 0x0000FF00)
						  | ((value.byte[3]      ) & 0x000000FF)
						  ) ;
			value.lword[1] = (L_word) ( ((value.byte[4] << 24) & 0xFF000000)
						  | ((value.byte[5] << 16) & 0x00FF0000)
						  | ((value.byte[6] <<  8) & 0x0000FF00)
						  | ((value.byte[7]      ) & 0x000000FF)
						  ) ;

			if ( (value.lword[0] & 0x00FFFFFF) == 0 )
			    if ( value.lword[1] == 0 )
				{
				/*  force to true zero
				 */
				*sign = (value.lword[0] & 0x80000000)? -2 : 0 ;
				value.lword[0] = 0 ;
				}
			if ( value.lword[0] & 0x80000000 )
				{
				/*  negative, non-zero  */
				*sign = -1 ;
				}
			}
		cis_sign = (*sign < 0)? 1 : 0 ;
		return ( code ) ;
		}	/*  end of 'cis_load'  */


		/*----------------------------------------------*/
		/*		 cis_display_datum		*/
		/*----------------------------------------------*/

	void cis_display_datum( int attrib, int bptr )
		{
		int		type ;
		int		size ;
		int		a ;
		static char	hex_dig[16] = "0123456789ABCDEF" ;

		type = CIS_ATTR_TYPE( attrib ) ;
		size = CIS_ATTR_SIZE( attrib ) ;
		printf( "type: %2d,  size: %2d, [", type, size ) ;
		if ( type == 5 )
			{ size = (size + 1) >> 1 ; }
		for ( a = 0 ; a < size ; a++ )
			{
			int	datum ;

			datum = get_byte( (bptr+a) ) & 0x0FF ;
			if ( (type < 5) && isprint(datum) )
				{
				printf( "%c", datum ) ;
				}
			else
				{
				printf( ((type == 5)? "%c%c" : "%c%c "),
						hex_dig[ (datum >> 4) & 0x0F ],
						hex_dig[  datum       & 0x0F ] ) ;
				} 
			}
		printf( "] \n" ) ;
		}	/*  end of 'cis_display_datum'  */


	/*==============================================================*/
	/*			     cis_ldi				*/
	/*==============================================================*/

PUBLIC int cis_ldi( int acc )
	{
	int			attrib ;
	int			bptr ;
	int			sign ;
	int			code ;

	/*--------------------------------------------------------------*/
	/*  Load Integer.						*/
	/*								*/
	/*  enter:	acc	which FPU acc to load			*/
	/*								*/
	/*		AC0	<unused>				*/
	/*		AC1	number attribute specifier		*/
	/*		AC2	<unused>				*/
	/*		AC3	number's high-order byte pointer	*/
	/*								*/
	/*  return:	AC0	<unchanged>				*/
	/*		AC1	<unchanged>				*/
	/*		AC2	original AC3				*/
	/*		AC3	<"unpredictable">			*/
	/*			(really points to byte after last byte	*/
	/*			 in source bytes)			*/
	/*--------------------------------------------------------------*/

	if ( (acc < 0) || (acc > 3) )
		{
		printf( "\r\n <<< cis_ldi failure: acc = %d >>> \r\n", acc ) ;
		return ( 3 ) ;
		}

	attrib	= AC1 ;
	bptr	= CIS_BPTR( AC3 ) ;
	AC2	= bptr  /* = AC3 */ ;

	/*  the 'code' checking needs to be consistent with EDIT codes  */

	{
	static int	debug_me = 0 ;

	if ( debug_me )
		{
		cis_display_datum( attrib, bptr ) ;
		}
	}

	code = cis_load( attrib, &bptr, &sign, TRUE ) ;

	if ( code != 0 )
		{
		/*  the 'code' checking needs to be consistent with EDIT codes  */
		return ( code ) ;
		}

	if ( (attrib & 0xE0) != 0xE0 /* floating point data type */ )
		{
		/*  (check for true zero to speed things up?)  */
		fpu_cis.dg_hi = (L_word) ( 0x4E000000 /* 12 digit integer max */
					 | value.lword[0]
					 ) ;
		if ( sign == -1 /* negative non-zero */ )
			{
			fpu_cis.dg_hi |= 0x80000000 ;	/*  negative number  */
			}
		fpu_cis.dg_lo = (L_word) value.lword[1] ;
		fpu_normalize( &fpu_cis ) ;	/*  sets true zero in any event  */
		}
	else
		{
		fpu_cis.dg_hi = value.lword[0] ;
		fpu_cis.dg_lo = value.lword[1] ;
		}
	fpu_reg_status( &fpu_cis ) ;
	fpu_accs[ acc ] = fpu_cis ;
	AC3 = CIS_BPTR( bptr ) ;
	return ( -1 ) ;
	}	/*  end of 'cis_ldi'  */


	/*==============================================================*/
	/*			     cis_ldix				*/
	/*==============================================================*/

PUBLIC int cis_ldix( void )
	{
	int			attrib ;
	int			bptr ;
	int			type ;
	int			code ;
	int			sign ;
	int			a ;
	int			b ;
	int			x ;
	int			size ;

	/*--------------------------------------------------------------*/
	/*  Load Integer eXtended.					*/
	/*								*/
	/*  enter:	AC0	<unused>				*/
	/*		AC1	number attribute specifier		*/
	/*		AC2	<unused>				*/
	/*		AC3	number's high-order byte pointer	*/
	/*								*/
	/*  return:	AC0	<unchanged>				*/
	/*		AC1	<unchanged>				*/
	/*		AC2	original AC3				*/
	/*		AC3	<"unpredictable">			*/
	/*			(really points to byte after last byte	*/
	/*			 in source bytes)			*/
	/*--------------------------------------------------------------*/

	attrib = AC1 ;
	type = CIS_ATTR_TYPE( attrib ) ;
	size = CIS_ATTR_SIZE( attrib ) ;
	code = 1 ;		/*  assume bad data type (6 or 7)  */
	if ( type <= 5 )
		{
		bptr = CIS_BPTR( AC3 ) ;
		AC2  = bptr /* = AC3 */ ;

		code = cis_load( attrib, &bptr, &sign, FALSE ) ;

		if ( code == 0 )
			{
			if ( (type == 2) || (type == 3) )
				{ size-- ; } /*  signed separate leading or trailing  */
			memmove( &cis_digits[0], &cis_digits[32-size], size ) ;
			memset( &cis_digits[size], 0, (32 - size) ) ;

			for ( x = 31, a = 0 ; a < 4 ; a++ )
				{
				L_int		t ;

				t = 0 ;
				for ( b = 0 ; b < 8 ; b++ )
					{ t = (t * 10) + (cis_digits[(x--)]) ; }
				if ( cis_sign )
					{ t = -t ; }
				fpu_accs[ a ].dg_hi = t ;
				fpu_accs[ a ].dg_lo = 0 ;
				fpu_float( &fpu_accs[a] ) ;
				}
			AC3 = CIS_BPTR( bptr ) ;
			}
		}

	if ( code == 0 )
		{ code = -1 ; }
	return ( code ) ;
	}	/*  end of 'cis_ldi'  */


	/*==============================================================*/
	/*			     cis_sti				*/
	/*==============================================================*/

PUBLIC int cis_sti( int acc )
	{
	int			attrib ;
	int			bptr ;
	int			code ;

	/*--------------------------------------------------------------*/
	/*  Store Integer.						*/
	/*								*/
	/*  enter:	acc	which FPU acc to store			*/
	/*								*/
	/*		AC0	<unused>				*/
	/*		AC1	number attribute specifier		*/
	/*		AC2	<unused>				*/
	/*		AC3	number's high-order byte pointer	*/
	/*								*/
	/*  return:	AC0	<undefined> [unchanged]			*/
	/*		AC1	<unchanged>				*/
	/*		AC2	original AC3				*/
	/*		AC3	first byte beyond destination item	*/
	/*								*/
	/*		Carry set to 0 if no error,			*/
	/*		set to one if destination field too small	*/
	/*								*/
	/*  Note:	We 'integerize', DG does not.			*/
	/*--------------------------------------------------------------*/

	if ( (acc < 0) || (acc > 3) )
		{
		printf( "\r\n <<< cis_sti failure: acc = %d >>> \r\n", acc ) ;
		return ( 3 ) ;
		}
	attrib	= AC1 ;
	bptr	= CIS_BPTR( AC3 ) ;
	AC2	= bptr /* = AC3 */ ;
	fpu_cis = fpu_accs[ acc ] ;
	CARRY   = CARRY_ZERO ;

	code = cis_store( attrib, &bptr, &fpu_cis ) ;

	AC3 = CIS_BPTR( bptr );
	attrib = -1 ;	/*  assume "good" return (reuse 'attrib')  */
	if ( code != 0 )
		{
		CARRY = CARRY_ONE ;
		if ( code != 8 )
			{ attrib = code ; }
		}
	return ( attrib ) ;
	}	/*  end of 'cis_sti'  */


	/*==============================================================*/
	/*			     cis_stix				*/
	/*==============================================================*/

PUBLIC int cis_stix( void )
	{
	int			attrib ;
	int			bptr ;
	int			type ;
	int			code ;
	int			sign ;
	int			a ;
	int			b ;
	int			size ;
	unsigned char		tmp[32] ;

	/*--------------------------------------------------------------*/
	/*  Store Integer eXtended.					*/
	/*								*/
	/*  enter:	acc	which FPU acc to load			*/
	/*								*/
	/*		AC0	<unused>				*/
	/*		AC1	number attribute specifier		*/
	/*		AC2	<unused>				*/
	/*		AC3	number's high-order byte pointer	*/
	/*								*/
	/*  return:	AC0	<unchanged>				*/
	/*		AC1	<unchanged>				*/
	/*		AC2	original AC3				*/
	/*		AC3	first byte beyond destination item	*/
	/*								*/
	/*		Carry set to 0 if no error,			*/
	/*		set to one if destination field too small	*/
	/*--------------------------------------------------------------*/

	attrib	= AC1 ;
	type	= CIS_ATTR_TYPE( attrib ) ;
	size	= CIS_ATTR_SIZE( attrib ) ;
	CARRY	= CARRY_ZERO ;
	code	= 1 ;
	if ( type <= 5 )
		{
		bptr = CIS_BPTR( AC3 ) ;
		AC2  = bptr /* = AC3 */ ;
		for ( sign = a = 0 ; a < 4 ; a++ )
			{
			fpu_cis = fpu_accs[ a ] ;
			fpu_integerize( &fpu_cis ) ;
			fpu_scale( &fpu_cis, 0x4E00 ) ;
			cis_fp_to_digits( &fpu_cis ) ;
			sign |= cis_sign ;
			for ( b = 0 ; b < 8 ; b++ )
				{ tmp[ (((3-a) * 8) + b) ] = cis_digits[ b ] ; }
			}

		memmove( &cis_digits[0], &tmp[0], 32 ) ;
		cis_sign = sign ;

		code = cis_store( attrib, &bptr, NULL ) ;
		AC3 = CIS_BPTR( bptr ) ;
		}

	a = -1 ;	/*  assume "good" return  */
	if ( code != 0 )
		{
		CARRY = CARRY_ONE ;
		if ( code != 8 )
			{ a = code ; }
		}
	return ( a ) ;
	}	/*  end of 'cis_stix'  */


	/*==============================================================*/
	/*			     cis_lsn				*/
	/*==============================================================*/

PUBLIC int cis_lsn( void )
	{
	int			attrib ;
	int			bptr ;
	int			sign ;
	int			code ;

	/*--------------------------------------------------------------*/
	/*  Load Sign.							*/
	/*								*/
	/*  enter:	AC0	<unused>				*/
	/*		AC1	number attribute specifier		*/
	/*		AC2	<unused>				*/
	/*		AC3	number's high-order byte pointer	*/
	/*								*/
	/*  return:	AC0	<unchanged>				*/
	/*		AC1	value code	(if no fault)		*/
	/*		AC2	original AC3				*/
	/*		AC3	<"unpredictable">			*/
	/*			(really points to byte after last byte	*/
	/*			 in source bytes)			*/
	/*								*/
	/*  value code:	-2	negative zero				*/
	/*		-1	negative non-zero			*/
	/*		 0	positive zero				*/
	/*		 1	positive non-zero			*/
	/*--------------------------------------------------------------*/

	attrib	= AC1 ;
	bptr	= CIS_BPTR( AC3 ) ;
	AC2	= bptr /* = AC3 */ ;

	/*  really can't use the simpler 'cis_valid_sign()' routine since
	 *  a positive and negative zero test/return is possible, so use
	 *  the full load option at this point...
	 */
	code = cis_load( attrib, &bptr, &sign, FALSE ) ;
	AC3 = CIS_BPTR( bptr ) ;
	if ( code == 0 )
		{
		code = -1 ;
		AC1 = sign ;
		}
	return ( code ) ;
	}	/*  end of 'cis_lsn'  */


	/*------------------------------*/
	/*	  EDIT sub-opcodes	*/
	/*------------------------------*/

#define	EDIT_DEND	0x00
#define	EDIT_DNDF	0x01
#define	EDIT_DSTK	0x02
#define	EDIT_DDTK	0x03
#define	EDIT_DSSZ	0x04
#define	EDIT_DSSO	0x05
#define	EDIT_DSTZ	0x06
#define	EDIT_DMVO	0x07
#define	EDIT_DMVN	0x08
#define	EDIT_DSTO	0x09
#define	EDIT_DINT	0x0A
#define	EDIT_DAPT	0x0B
#define	EDIT_DMVC	0x0C
#define	EDIT_DMVA	0x0D
#define	EDIT_DINS	0x0E
#define	EDIT_DAPS	0x0F
#define	EDIT_DINC	0x10
#define	EDIT_DICI	0x11
#define	EDIT_DADI	0x12
#define	EDIT_DASI	0x13
#define	EDIT_DMVF	0x14
#define	EDIT_DIMC	0x15
#define	EDIT_DMVS	0x16
#define	EDIT_DAPU	0x17


/* optimized page 0 access...
#define	GET_SP			PMEM_READ_Z( 040 )
#define	GET_FP			PMEM_READ_Z( 041 )
 */

//### #define	GET_SP			PMEM_READ( 040 )
#define	GET_FP			PMEM_READ( 041 )

#define	MAKE_SIGNED_BYTE( x )	x |= ((x & 0x80)? (-1 - 0x00FF) : 0) ;
#define	J_ADDRESS( x )		if ( x & 0x80 )	\
					{ x = (E_GET_SP + sp_adj /* 1 = 16-bit, 2 = 32-bit */ + (x | (-1 - 0xFF))) & AMASK ; x = PMEM_READ( x ) ; } 

#define	SI_LIMIT_CHECK		if ( (SI < SI_lower) || (SI >= SI_upper) ) \
					{ SI_OOB = TRUE ; }

#define	SI_GET_CHAR		SI_LIMIT_CHECK \
				kar = ((type == 5)? 0 : '0') ; \
				if ( ! SI_OOB ) \
				    if ( a < size ) \
					{ \
					kar = get_byte( SI ) ; \
					if ( type != 5 ) \
						{ INCREMENT_BPTR( SI ) } \
					else /* type == 5 */ \
						{ \
						if ( a & 1 ) \
							{ INCREMENT_BPTR( SI ) } \
						else \
							{ kar = (kar >> 4) ; } \
						kar = (kar & 0x0F) ; \
						} \
					}

				/*  WARNING: note the 'goto' in here... */
#define	CIS_EDIT_FAULT( x )	{ code = x ; goto edit_fault_loc ; }


	/*==============================================================*/
	/*			     cis_edit				*/
	/*==============================================================*/

PUBLIC int cis_edit( void )
	{
	int		P ;		/*  opcode (P)C			*/
	int		SI ;		/*  (S)ource (I)ndex register	*/
	int		DI ;		/*  (D)estination (I)ndex reg	*/
	
	int		T ;		/*  (T)rigger flag		*/
	int		S ;		/*  (S)ign flag			*/
	int		J ;		/*  (J) value [in DG's docs]	*/
	int		K ;
	int		P0 ;		/*  various sub-op constants	*/
	int		P1 ;
	int		P2 ;
	int		P3 ;
	int		ptr ;
	unsigned char	opcode ;
	int		more ;
	int		code ;		/*  -1 = no commercial fault,	*/
					/*	 else fault code value	*/
	int		attrib ;
	int		type ;
	int		size ;
	int		sp_adj ;	/*  J stack calc adjustment	*/
	int		byte_mask ;
	int		a ;
	int		kar ;
	int		SI_upper ;	/*  SI upper and lower bounds	*/
	int		SI_lower ;	/*  based on attribute's size	*/
	int		SI_OOB ;	/*  SI Out Of Bounds flag	*/
	int		SI_orig ;	/*  SI's original value		*/
	int		DI_orig ;	/*  DI's original value		*/

	/*--------------------------------------------------------------*/
	/*  Edit.							*/
	/*								*/
	/*  enter:	AC0	pointer to Edit subprogram		*/
	/*		AC1	number attribute specifier		*/
	/*		AC2	address of destination field		*/
	/*		AC3	address of source field			*/
	/*								*/
	/*  return:	AC0	pointer to next Edit opcode		*/
	/*		AC1	<"unpredictable">			*/
	/*		AC2	next destination byte			*/
	/*		AC3	next source byte			*/
	/*								*/
	/*		Carry set to value of "significance trigger",	*/
	/*		set to one if destination field too small	*/
	/*								*/
	/*--------------------------------------------------------------*/

	sp_adj    = 1 ;		/*  1 = Eclipse, 2 = MV	Wide EDIT	*/
	byte_mask = 0xFFFF ;	/*  0xFFFF = Eclipse, 0x0FFFFFFF = MV	*/
				/*			    Wide EDIT?	*/
	P  = CIS_BPTR( AC0 ) ;
	DI = CIS_BPTR( AC2 ) ;
	SI = CIS_BPTR( AC3 ) ;
	T  = 0 ;

	attrib	= AC1 ;
	type	= CIS_ATTR_TYPE( attrib ) ;
	size	= CIS_ATTR_SIZE( attrib ) ;

	/*  Eclipse restart?  (What is MV restart?)  */

	if ( (S_word) AC0 == (S_word) 0xFFFF )
		{
		/*  restart after interrupt test?  */
		printf( " \r\n  <<< EDIT restart - not supported! >>> \r\n" ) ;
		}

	if ( (type == 6) || (type == 7) )
		{
		return ( 1 ) ;
		}

	/*  check sign character for validity  */

	ptr = SI ;

	/* $$$  sign check is valid but not 100% accurate -
	 *      (i.e. minus zero?) what does DG do?
	 *	This still passes all DG diagnostics, though.
	 * code = cis_load( attrib, &ptr, &sign, FALSE ) ;
	 * if ( code == 6 )
	 * cis_display_datum( attrib, ptr ) ;
	 */
	if ( (S=cis_valid_sign(type,size,ptr)) < 0 )
		{
		return ( 6 ) ;
		}
	/*
	 * S = (sign < 0)? 1 : 0 ;
	 */
	SI_orig  = SI ;		/*  original DI/SI values for fault handler	*/
	DI_orig  = DI ;

	SI_lower = SI ;
	SI_upper = SI + size ;	/*  (must be done *after* 'size' is assigned)  */
	SI_OOB   = FALSE ;
	code     = -1 ;		/*  -1 = no fault, else (>= 0) fault code	*/

	for ( more = 1 ; more ; )
		{
		/*  DG diagnostics interrupt EDIT instruction to test for
		**  interruptability.  This could be removed for production
		**  use but then testing would be annoying (to change this
		**   back...)
		*/
#ifdef	_NO_MORE_
		if ((dev_intr | ion_defer) > INT_PENDING) 
			{
			/*  (put in here for DG diagnostics)  */
			dev_intr |= ion_defer ;
			DECREMENT_PC
			AC0 = 0xFFFF ;
			return ( -1 ) ;
			}
#endif
		GET_NEXT_BYTE( P, opcode )		/*  Note P is incremented  */
		switch ( opcode )
			{

		case EDIT_DSTO:	T = 1 ;
				break ;

		case EDIT_DSTZ:	T = 0 ;
				break ;

		case EDIT_DSSO:	S = 1 ;
				break ;

		case EDIT_DSSZ:	S = 0 ;
				break ;

		case EDIT_DASI:	GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( P0 )
				if ( type == 5 )
					{
					P0 = (P0 >> 1) ;  /*  diags do -not- like ((P0+1) >> 1)  */
					}
				SI = (SI + P0) & byte_mask ;
				SI_LIMIT_CHECK
				break ;

		case EDIT_DADI:	GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( P0 )
				if ( type == 5 )
					{
					P0 = (P0 >> 1) ;  /*  diags do -not- like ((P0+1) >> 1)  */
					}
				DI = (DI + P0) & byte_mask ;
				break ;

		case EDIT_DAPU:	GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( P0 )
				if ( P0 == 0 )
					{
					/*  WARNING:  diagnostics in control, waiting for interrupt?  */
					/*		make this a trap for some other rev?	*/
					/*		check for multiple P's of 0?		*/
//### #ifdef	_NO_MORE_
					if ((--sim_interval) <= 0)
						{
						int32	reason ;

						if ((reason = sim_process_event()))
							{ continue ; }
						}

					if ((dev_intr | ion_defer) > INT_PENDING) 
						{
						/*  (put in here for DG diagnostics)  */
						dev_intr |= ion_defer ;
						DECREMENT_PC
						AC0 = 0xFFFF ;
						return ( -1 ) ;
						}
//### #endif
					}
				P = (P + P0 - 2 /* point to opcode */) & byte_mask ;
				break ;

		case EDIT_DAPT:	GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( P0 )
				if ( T )
					{ P = (P + P0 - 2 /* point to opcode */) & byte_mask ; }
				break ;

		case EDIT_DAPS:	GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( P0 )
				if ( S == 0 )
					{ P = (P + P0 - 2 /* point to opcode */) & byte_mask ; }
				break ;

		case EDIT_DSTK:	GET_NEXT_BYTE( P, K )
				GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( K )
				ptr = GET_FP ;
				if ( K < 0 )
					{ ptr = E_GET_SP ; }
				ptr = (ptr + (K + sp_adj)) & AMASK ;
			//	PMEM_WRITE( ptr ) = (S_word) P0 ;
				PMEM_WRITE( ptr, P0 ) ;
				break ;

		case EDIT_DDTK:	GET_NEXT_BYTE( P, K  )
				GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( K  )
				MAKE_SIGNED_BYTE( P0 )
				ptr = GET_FP ;
				if ( K < 0 )
					{ ptr = E_GET_SP ; }
				ptr = (ptr + (K + sp_adj)) & AMASK ;
				if ( PMEM_XCREMENT( ptr, - ) != 0 )
					{ P = (P + P0 - 3 /* point to opcode */) & byte_mask ; }
				break ;

		case EDIT_DINS:	GET_NEXT_BYTE( P, P0 )
				GET_NEXT_BYTE( P, P1 )
				put_byte( DI, ((S)? P1 : P0) ) ;
				INCREMENT_BPTR( DI )
				break ;

		case EDIT_DINT:	GET_NEXT_BYTE( P, P0 )
				GET_NEXT_BYTE( P, P1 )
				put_byte( DI, ((T)? P1 : P0) ) ;
				INCREMENT_BPTR( DI )
				break ;

		case EDIT_DINC:	GET_NEXT_BYTE( P, P0 )
				put_byte( DI, P0 ) ;
				INCREMENT_BPTR( DI )
				break ;

		case EDIT_DIMC:	GET_NEXT_BYTE( P, J )
				J_ADDRESS( J )
				GET_NEXT_BYTE( P, P0 )
				for ( ; (J--) != 0 ; )
					{
					put_byte( DI, P0 ) ;
					INCREMENT_BPTR( DI )
					}
				break ;

		case EDIT_DICI:	GET_NEXT_BYTE( P, J )
				/*
				 *  diagnostics say J is just literal -
				 *  no SP reference mode used.
				 */
				for ( ; (J--) != 0 ; )
					{
					GET_NEXT_BYTE( P, P0 )
					put_byte( DI, P0 ) ;
					INCREMENT_BPTR( DI )
					}
				break ;

		case EDIT_DMVA:	if ( type == 5 )
					{
					/*  what about SI/DI swap?  */
					CIS_EDIT_FAULT( 2 )
					}
				GET_NEXT_BYTE( P, J )
				J_ADDRESS( J )
				T = 1 ;
				for ( ; (J--) != 0 ; )
					{
					kar = get_byte( SI ) ;
					INCREMENT_BPTR( SI )
					if ( cis_valid_alpha(type,kar) == 0 )
						{
						/*  commercial fault  */
						SI_orig =  SI ;
						SI_orig = (SI - 1) & byte_mask ;
						DI_orig =  DI ;
						CIS_EDIT_FAULT( 0 )
						}
					put_byte( DI, kar ) ;
					INCREMENT_BPTR( DI )
					}
				break ;

		case EDIT_DMVN:	GET_NEXT_BYTE( P, J )
				J_ADDRESS( J )
				if ( (type == 3) && (J > 0) && (SI == SI_orig) )
				/*	if ( (type == 3) && (J > 0) ) */
					{ INCREMENT_BPTR( SI ) }
				T = 1 ;
				for ( a = 0 ; a < J ; a++ )
					{
					SI_GET_CHAR
					if ( (kar=cis_valid_digit(type,kar)) < 0 )
						{
						/*  commercial fault  */
						SI_orig =  SI ;
						SI_orig = (SI - 1) & byte_mask ;
						DI_orig =  DI ;
						CIS_EDIT_FAULT( 0 )
						}
					put_byte( DI, kar ) ;
					INCREMENT_BPTR( DI )
					}
				if ( type == 5 )
					{
					INCREMENT_BPTR( SI )
					/*  (correct this by matching DG's point of INC SI)  */
					}
				break ;

		case EDIT_DMVC:	if ( type == 5 )
					{
					/*  what about SI/DI swap?  */
					CIS_EDIT_FAULT( 2 )
					}
				GET_NEXT_BYTE( P, J )
				J_ADDRESS( J )
				T = 1 ;
				for ( ; (J--) != 0 ; )
					{
					P0 = get_byte( SI ) ;
					INCREMENT_BPTR( SI )
					put_byte( DI, P0 ) ;
					INCREMENT_BPTR( DI )
					}
				break ;

		case EDIT_DMVS:	GET_NEXT_BYTE( P, J )
				J_ADDRESS( J )
				GET_NEXT_BYTE( P, P0 )
				if ( (type == 3) && (J > 0) && (SI == SI_orig) )
					{ INCREMENT_BPTR( SI ) }
				for ( a = 0 ; a < J ; a++ )
					{
					SI_GET_CHAR
					if ( (kar=cis_valid_digit(type,kar)) < 0 )
						{ CIS_EDIT_FAULT( 0 ) }
					if ( T == 0 )
						{
						if ( kar == '0' /* ' ' converted to '0' by 'cis_valid_digit()' */ )
							{ kar = P0 ; }
						else
							{ T = 1 ; }
						}
					put_byte( DI, kar ) ;
					INCREMENT_BPTR( DI )
					}
				if ( type == 5 )
					{
					/*  Hmmm, looks like we don't emulate exactly enough... */
					INCREMENT_BPTR( SI )
					}
				break ;

		case EDIT_DMVO:	GET_NEXT_BYTE( P, P0 )
				GET_NEXT_BYTE( P, P1 )
				GET_NEXT_BYTE( P, P2 )
				GET_NEXT_BYTE( P, P3 )
				if ( (type == 3) && (SI == SI_orig) )
					{ INCREMENT_BPTR( SI ) }
				a = (size - 1) ;  /*  (make sure SI_GET_CHAR macro works by setting 'a' < 'size')  */
				SI_GET_CHAR
				if ( (kar=cis_valid_digit(type,kar)) < 0 )
					{ CIS_EDIT_FAULT( 0 ) }
				if ( kar == '0' )
					{ kar = (S)? P1 : P0 ; }
				else /*  kar != '0' */
					{ kar = kar + ((S)? P3 : P2) - '0' ; }
				put_byte( DI, kar ) ;
				INCREMENT_BPTR( DI )
				break ;

		case EDIT_DMVF:	GET_NEXT_BYTE( P, J )
				J_ADDRESS( J )
				GET_NEXT_BYTE( P, P0 )
				GET_NEXT_BYTE( P, P1 )
				GET_NEXT_BYTE( P, P2 )
				if ( (type == 3) && (J > 0) && (SI == SI_orig) )
					{ INCREMENT_BPTR( SI ) }
				for ( a = 0 ; a < J ; a++ )
					{
					SI_GET_CHAR
					if ( (kar=cis_valid_digit(type,kar)) < 0 )
						{ CIS_EDIT_FAULT( 0 ) }
					if ( T == 0 )
						{
						if ( (kar == '0') || (kar == ' ') )
							{ kar = P0 ; }
						else
							{
							T = 1 ;
							put_byte( DI, ((S)? P2 : P1) ) ;
							INCREMENT_BPTR( DI )
							}
						}

					put_byte( DI, kar ) ;
					INCREMENT_BPTR( DI )
					}
				break ;

		case EDIT_DNDF:	GET_NEXT_BYTE( P, P0 )
				GET_NEXT_BYTE( P, P1 )
				if ( T == 0 )
					{
					put_byte( DI, ((S)? P1 : P0) ) ;
					INCREMENT_BPTR( DI )
					}
				T = 1 ;
				break ;

		case EDIT_DEND:	more = 0 ;
				break ;

		default :
			AC2 = DI ;
			CIS_EDIT_FAULT( 3 )
			break ;
			}
		}

	if ( code < 0 )
		{
		/*  no CIS fault - good return  */
		CARRY = ((T)? CARRY_ONE : CARRY_ZERO) ;
		AC0 = P  ;
		AC2 = DI ;
		AC3 = SI ; 
		}
	else
		{
		/*  CIS fault - push return block after optional other 4 items...  */

edit_fault_loc:				/*  Sorry 'bout the label, but 'break's	*/
					/*  would not get out of the various	*/
					/*  loops without sideeffects, so a	*/
					/* 'goto' is now used.			*/

		AC0 = 0xFFFF ;		/*  for restart (what about MV WEDIT?)  */
		AC1 = code ;
		AC2 = SI_orig ;
		AC3 = DI_orig ;
		if ( code != 1 )	/*  non-data attribute type errors push 4 extra words  */
			{
			E_PUSH( SI )
			E_PUSH( DI )
			E_PUSH(  J )
			E_PUSH(  0 )   /*  (what else does DG push use or push on the stack?)  */
			}
		/*  code should already be set to CIS fault value  */
		}

	return ( code ) ;
	}	/*  end of 'cis_edit'  */


/************************************************************************/
/*                            end of NOVA_CIS.C                         */
/************************************************************************/
