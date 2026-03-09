/************************************************************************/
/*									*/
/*			       M V _ C I S . C				*/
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

#define	_MV_CIS_C_


#include "nova_defs.h"
#include "mv_cpu.h"
#include "mv_fpu.h"

#define	DIO_INTR_DCHR		/* <do nothing> */		//%%% non-interruptable in this rev


#define	CIS_ATTR_SIZE( x )	(((x)       & 0x001F) + 1)
#define	CIS_ATTR_TYPE( x )	(((x) >> 5) & 0x0007)
#define CIS_ATTR_SCAL( x )	(((L_int)(x)) >> 24)
#define	CIS_BPTR( x )		((bytePtrMask == 0xFFFF) ? ((x) & bytePtrMask) | (EA_CURRENT_RING*2) : (x))

#define BYTE_PTR_MASK		const unsigned bytePtrMask = INST_BP_MASK

//#define	INCREMENT_BPTR( x )	x = (x + 1) & 0xFFFF /* byte_mask */ ;
#define	INCREMENT_BPTR( x )	x = (x + 1)  /* byte_mask */ ;

#define CIS_GETMEM(x)		GETMEMxx(x)
#define CIS_SETMEM(x,y)		SETMEMxx(x,y)

#define CIS_GETBYTE(p)		GETBYTExx(p)
#define CIS_SETBYTE(p,d)	SETBYTExx(p,(Byte)d)

#define	GET_NEXT_BYTE( p, d )	{ d = CIS_GETBYTE( p ) ; INCREMENT_BPTR( p ) }  /* watch out for side-effects if 'get_byte' is a macro! */
#define	PUT_NEXT_BYTE( p, d )	{ SETBYTExx( p, (Byte) d )  ; INCREMENT_BPTR( p ) }  /* watch out for side-effects if 'get_byte' is a macro! */

/*
	Commercial Instruction Set "Attribute Specifier Word"
	
	+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
	|  0 |  1 |  2 |  3 |  4 |  5 |  6 |  7 |  8 |  9 | 10 | 11 | 12 | 13 | 14 | 15 |
	+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
	\ ------------------+-------------------/\------+-----/\------------+-----------/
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
	 5	  -	-		<reserved for future use>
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
	/*			CIS local prototypes			*/
	/*--------------------------------------------------------------*/

			/*  <none in this release>  */


	/*--------------------------------------------------------------*/
	/*			CIS local variables			*/
	/*--------------------------------------------------------------*/

union	{
	Byte		byte[ 8 ] ;
	L_word		lword[ 2 ] ;
	}    value ;
FPU_reg	fpu_reg ;
static unsigned char	cis_digits[ 33 ] ;
static int		cis_sign ;



	/****************************************************************/
	/*		    Commercial Instruction Set			*/
	/****************************************************************/



				/*----------------------*/
				/*   cis_fp_to_digits	*/
				/*----------------------*/

			int cis_fp_to_digits( FPU_reg * freg )
				{
				int		a ;
				Byte		datum ;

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
					datum = (Byte) (freg->dg_hi % 10) ;
					freg->dg_hi /= 10 ;
					freg->dg_lo |= ((datum << 28) & 0xF0000000) ;
					datum = (Byte) (freg->dg_lo % 10) ;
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

				for ( a = 31 ; a >= 0 ; a-- )
				    if ( cis_digits[a] != '0' )
					{
					break ;
					}
				return ( (++a) ) ;
				}	/*  end of 'cis_digit_count'  */


			/*------------------------------*/
			/*	  cis_store_display	*/
			/*------------------------------*/

		int cis_store_display( int size, int * ubpp, FPU_reg * freg, int leading, int separate )
			{
			int		a ;	/*  -must- be int  */
			Byte		datum ;
			static const Byte pos[ 16 ] = { '{', 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', '?', '?', '?', '?', '?', '?' } ;
			static const Byte neg[ 16 ] = { '}', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', '?', '?', '?', '?', '?', '?' } ;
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
			if ( freg != NULL )
				{
				a = cis_fp_to_digits( freg ) ;
				}
			else
				{
				a = cis_digit_count() ;
				}
			orig_ubpp = *ubpp ;
			if ( leading )
			    if ( separate )
				{
				size-- ;
				if ( leading > 0)
					{
					++(*ubpp) ;
					}
				}

			if ( a > size )
				{
				code = 8 ;	/*  dest field too small  */
				}
			if ( a > 16 )
			    if ( freg != NULL )
				{
				/*  FP register is > 10^16-1, so DG says error!  */
				code = 4 ;
				}

			/* WARNING: post-decrement of 'size' is needed for proper 
			/*		array address and comparisons!
			 */

			for ( ; (size--) != 0 ; )
				{
				datum = (size < a)? cis_digits[size] : '0' ;
				PUT_NEXT_BYTE( *ubpp, datum )
				}
			if ( leading < 0 )
				{
				/*  trailing  */
				if ( separate )
					{
					PUT_NEXT_BYTE( *ubpp, ((cis_sign)? '-' : '+') )
					}
				else /*  display sign  */
					{
					datum = (cis_digits[0] & 0x0F) ;
					datum = (cis_sign)? neg[ datum ] : pos[ datum ] ;
					CIS_SETBYTE( ((*ubpp) - 1), datum ) ;
					}
				}
			else if ( leading > 0 )
				{
				/*  leading  */
				if ( separate )
					{
					CIS_SETBYTE( orig_ubpp, ((cis_sign)? '-' : '+') ) ;
					}
				else
					{
					datum = (CIS_GETBYTE(orig_ubpp) & 0x0F) ;
					datum = (cis_sign)? neg[ datum ] : pos[ datum ] ;
					CIS_SETBYTE( (orig_ubpp), datum ) ;
					}
				}
			return ( code ) ;
			}	/*  end of 'cis_store_display'  */


		/*----------------------------------------------*/
		/*		      cis_store			*/
		/*----------------------------------------------*/

	int cis_store( int attribute, int * ubpp, FPU_reg * freg )
		{
		int			size ;
		unsigned		type ;
		unsigned char		datum ;
		int			a ;	/*  <must be signed int>  */
		int			code ;
		int			sign ;
		unsigned char		signChar ;
		FPSR_type		saveFPSR;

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
		saveFPSR = FPSR;
		FPSR.status = 0;	/*  turn off TE and MOF	*/

		if ( freg != NULL )
			{
			if ( freg->dg_hi | freg->dg_lo )
			     if ( type != 7 /* FP */ )
				{
				fpu_integerize( freg ) ;

				/*  scale if not destination type 7...  */

				if ( (freg->dg_hi | freg->dg_lo) != 0 )
					{
					fpu_scale( freg, 0x4E00 );
					}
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
			if ( freg != NULL )
				{
				a = cis_fp_to_digits( freg ) ;
				}
			else
				{
				a = cis_digit_count() ;
				}
			if ( size <= a )
				{
				code = 8 ;
				/*  still do partial conversion  */
				}
			if ( a > 16 )
			    if ( freg != NULL )
				{
				code = 4 ;
				break ;
				}

/*
**  For type 5, the specified length should be odd.  Since we added 1 to it, it
**  should now be even.  If it is not, ie., it is odd, the following statement will
**  bump it to the next higher even count.
*/
//  NOTE: I don't see where we incremented it.
//			size = (size + 1) & ~1;

			for ( datum = 0, size-- ; size ; size--  )
				{
				unsigned char kar;

				kar = (size <= a)? (cis_digits[size-1] & 0x0F) : 0 ;
				if ( size & 1 )
					{
					datum = (kar << 4) ;
					}
				else
					{
					datum = (datum & 0xF0) | kar ;
					PUT_NEXT_BYTE( *ubpp, datum )
					}
				}
			datum = (datum & 0xF0) | ((cis_sign)? 0x0D : 0x0C) ;
			PUT_NEXT_BYTE( *ubpp, datum ) ;  /*  (DG diags want this to point after sign byte)  */
			break ;

		case 6:	/*  two's-complement integer [byte aligned]  */

			signChar = 0 ;
			if ( freg != NULL )
				{
				if ( freg->dg_hi & 0x80000000 )
					{
					signChar = 0xFF ;
					freg->dg_hi &= 0x00FFFFFF ;
					freg->dg_hi = ~freg->dg_hi ;
					freg->dg_lo = ~freg->dg_lo + 1 ;
					if ( freg->dg_lo == 0 )
						{
						freg->dg_hi++ ;
						}
					}
				else
					{
					value.lword[0] &= 0x00FFFFFF ;
					}

				value.byte[0] = signChar; // (Byte) (freg->dg_hi >> 24) ;
				value.byte[1] = (Byte) (freg->dg_hi >> 16) ;
				value.byte[2] = (Byte) (freg->dg_hi >>  8) ;
				value.byte[3] = (Byte) (freg->dg_hi      ) ;

				value.byte[4] = (Byte) (freg->dg_lo >> 24) ;
				value.byte[5] = (Byte) (freg->dg_lo >> 16) ;
				value.byte[6] = (Byte) (freg->dg_lo >>  8) ;
				value.byte[7] = (Byte) (freg->dg_lo      ) ;
				}

//			for (a = 0; a < 8 - size; a++)
//			    if (value.byte[a] != signChar)
//				code = 8;

			for (a = 0; a < size - 8; a++)
			    PUT_NEXT_BYTE (*ubpp, signChar);

			for (a = 0 ; a < 8 ; a++ )
				{
				datum = value.byte[a] ;
				if (a < 8 - size) {
				    if (datum != signChar)
					code = 8;
				} else {
				    if ((a == (8 - size)) && ((datum ^ signChar) & 0x80))
					code = 8;
				    PUT_NEXT_BYTE( *ubpp, datum )
				}
				}
			break ;

		case 7:	/*  floating point [byte aligned]  */

			fpu_normalize (freg);

			value.byte[0] = (Byte) (freg->dg_hi >> 24) ;
			value.byte[1] = (Byte) (freg->dg_hi >> 16) ;
			value.byte[2] = (Byte) (freg->dg_hi >>  8) ;
			value.byte[3] = (Byte) (freg->dg_hi      ) ;

			value.byte[4] = (Byte) (freg->dg_lo >> 24) ;
			value.byte[5] = (Byte) (freg->dg_lo >> 16) ;
			value.byte[6] = (Byte) (freg->dg_lo >>  8) ;
			value.byte[7] = (Byte) (freg->dg_lo      ) ;
#if 0
			a = 0 ;
			if ( size < 8 )
				{
				code = 4 ;		/*  dest field too small  */
				a = (8 - size) ;	/*  move low-order bytes  */
				size = 8 ;
				}
#endif
			for (a = 0 ; a < size ; a++ )
				{
				datum = (a < 8)? datum = value.byte[a] : 0 ;
				PUT_NEXT_BYTE( *ubpp, datum )
				}
/*
**  Now check to see if we missed any significant bytes.
*/
			for ( ; a < 8 ; a++ )
				{
				if (value.byte[a]) code = 8;
				}
			break ;
			}
		switch (code) {
		case 0:
		case 8:
		    if (FPSR.status & FPU_MOF)
			code = 4;	/*  number too big  */
		    break;
		}

//		if (code == 0 && (FPSR.status & FPU_MOF) != 0) code = 4;	/*  number too big  */
		FPSR = saveFPSR;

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

			kar = CIS_GETBYTE( bptr ) ;

			/*  (common signed, overpunch code test code...) */

			if ( ((kar >= 'A') && (kar <= 'I')) || ((kar >= '1') && (kar <= '9'))
					   ||
			     (kar == ' ') || (kar == '0') || (kar == '{') || (kar == '+') )
				{
				return ( 0 ) ;
				}
			if ( ((kar >= 'J') && (kar <= 'R'))
					   ||
			     (kar == '}') || (kar == '-') )
				{
				return ( 1 ) ;
				}
			return ( -1 ) ;
 
		case 2:	/* signed, trailing, separate  */

			bptr = bptr + size - 1 ;

		case 3:	/*  signed, leading, separate  */

			kar = CIS_GETBYTE( bptr ) ;
			if ( kar == '+' )
				{
				return ( 0 ) ;
				}
			if ( kar == '-' )
				{
				return ( 1 ) ;
				}
			return ( -1 ) ;

		case 4:	/*  unsigned  */
			return ( 0 ) ;	/*  what does DG test?  */

		case 5:	/*  packed decimal (BCD)  */
			kar = CIS_GETBYTE( (bptr + ((size-1) >> 1)) ) ;
#if 0
			if ( ! (size & 1) )
				{
				kar = kar >> 4 ;  /* left nibble */
				}
#endif
			kar = (kar & 0x0F) ;
			if ( kar == 0x0C )
				{
				return ( 0 ) ;
				}
			if ( kar == 0x0D )
				{
				return ( 1 ) ;
				}
#if defined(TARGET_MV)
			/*  MV - 'F' for positive  */
			if ( kar == 0x0F )
				{
				return ( 0 ) ;
				}
#endif
			return ( -1 ) ;

		case 6:	/*  binary (implicitly signed)  */
			return ( (CIS_GETBYTE(bptr) & 0x80)? 1 : 0 ) ;

		case 7:	/*  floating point  */
			if ( size > 1 )
				{
				/*  1st mantissa byte has sign bit  */
				return ( (CIS_GETBYTE(bptr) & 0x80)? 1 : 0 ) ;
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
				{
				return ( kar ) ;
				}

			/*  what about an unsigned ' ' <space> code?  */
			/*  do this... */
			if ( kar == ' ' )
				{
				return ( '0' ) ;
				}
			 /**/
			if ( type == 4 )
				{
				return ( -1 ) ;	/*  unsigned and not a digit char  */
				}
			if ( (kar >= 'J') && (kar <= 'R') )
				{
				return ( (kar - 'J') + '1' ) ;
				}
			if ( (kar >= 'A') && (kar <= 'I') )
				{
				return ( (kar - 'A') + '1' ) ;
				}
			if ( (kar == '+') || (kar == '{') || (kar == ' ') )
				{
				return ( '0' ) ;
				}
			if ( (kar == '-') || (kar == '}') )
				{
				return ( '0' ) ;
				}
			/*  drop through to return a -1  */
			}
		else if ( type == 5 )
			{
			if ( (kar >= 0) && (kar <= 9) )
				{
				return ( (kar + '0') ) ;
				}
#if 0
			if ( (kar == 0x0C) || (kar == 0x0D) )
				{
				return ( '0' ) ;
				}
			/*  MV - 'F' for positive  */
			if ( kar == 0x0F )
				{
				return ( 0 ) ;
				}
#endif
			/*  drop through to return a -1  */
			}
		return ( -1 ) ;
		}	/*  end of 'cis_valid_digit'  */


			/*------------------------------*/
			/*	  cis_load_display	*/
			/*------------------------------*/

		int cis_load_display( int size, int * ubpp, int * sign, int leading, int separate,
		    Boolean checksz, Boolean exitNonZero )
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
/*
** Validate the sign.
*/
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
					datum = CIS_GETBYTE( (*ubpp + size) ) ;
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
				else
				{
					if (leading) {
/*
** Check an overpunched sign.
*/
						datum = CIS_GETBYTE ( *ubpp + (leading > 0 ? 0 : size -1 ));
						switch (datum) {
							case ' ':
							case '+':
							case '{':
							case '0':
							case '1':
							case '2':
							case '3':
							case '4':
							case '5':
							case '6':
							case '7':
							case '8':
							case '9':
							case 'A':
							case 'B':
							case 'C':
							case 'D':
							case 'E':
							case 'F':
							case 'G':
							case 'H':
							case 'I':
								break;

							case '-':
							case '}':
								*sign = -2;
								cis_sign = 1;
								break;

							case 'J':
							case 'K':
							case 'L':
							case 'M':
							case 'N':
							case 'O':
							case 'P':
							case 'Q':
							case 'R':
								*sign = -1;
								cis_sign = 1;
								break;

							default:
								return 6;
						}
					}
				}
#if 0
			if ( checksz )
			    if ( size > 16 )
				{
				return ( 4 ) ;
				}
#endif
			for ( x = 31, a = 0 ; a < size ; a++ )
				{
//				if (checksz && (a > 15)) return 4;

				GET_NEXT_BYTE( *ubpp, datum )
				if ( datum == ' ' )
					{
					datum = '0' ;
					}
				if ( (datum >= '0') && (datum <= '9') )
					{
					datum = (unsigned char) (datum - '0') ;
					}
				else if ( leading == 0 )
					{
					return ( 7 ) ;	/*  unsigned - illegal character  */
					}
				else if ( separate )
					{
					return ( 7 ) ;	/*  separate - illegal character (sign already checked)  */
					}
				else if ( (leading < 0) /* trailing */ && (a != (size-1)) )
					{
					return ( 7 ) ;	/*  not trailing sign position - illegal character  */
					}
				else if ( (leading > 0) /* leading */ && (a != 0) )
					{
					return ( 7 ) ;	/*  not leading sign position - illegal character  */
					}
				else if ( (datum >= 'A') && (datum <= 'I') )
					{
					datum = (unsigned char) (datum - '@') ;
					}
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

				if (checksz && (datum != 0) && ((size - a) > 16))
				    return 4;

				cis_digits[ (x--) ] = datum ;
				value.lword[1]  = (value.lword[1] * 10) + datum ;
				value.lword[0]  = (value.lword[0] * 10) + ((value.lword[1] >> 28) & 0x000F) ;
				value.lword[1] &= 0x0FFFFFFF ;
				if ( value.lword[0] & 0xF0000000 )
				    if ( checksz )
					{
					return ( 4 ) ;	/*  number overflow  */
					}
				if (datum && exitNonZero) break;
				}

			/*  Make sure that we account for a trailing separate sign	*/
			/*  when incrementing past the value.				*/

			if (CPU_IS_ANY_MV && separate && (leading < 0)) (*ubpp)++;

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

	int cis_load( int attribute, int * ubpp, int * sign, Boolean checksz, Boolean exitNonZero )
		{
		unsigned		size ;
		unsigned		type ;
		unsigned char		datum ;
		unsigned		a ;
		int			code ;
		int			x ;
		unsigned char		signByte;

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
			code = cis_load_display( size, ubpp, sign, -1, 0, checksz, exitNonZero ) ;
			break ;

		case 1:	/*  unpacked decimal, leading sign  */
			code = cis_load_display( size, ubpp, sign, 1, 0, checksz, exitNonZero ) ;
			break ;

		case 2:	/*  unpacked decimal, trailing sign, separate  */
			code = cis_load_display( size, ubpp, sign, -1, 1, checksz, exitNonZero ) ;
			break ;

		case 3:	/*  unpacked decimal, leading sign, separate  */
			code = cis_load_display( size, ubpp, sign, 1, 1, checksz, exitNonZero ) ;
			break ;

		case 4:	/*  unpacked decimal, unsigned  */
			code = cis_load_display( size, ubpp, sign, 0, 0, checksz, exitNonZero ) ;
			break ;

		case 5:	/*  packed decimal  */
/*
**  Fetch and validate the sign.  This also touches the byte at the end of the value,
**  triggering any postential page faults.  This is required to correctly pass the
**  MVSYSTEMX test of MV/ADES.
**
**  The tests require that an invalid sign (6) fault be returned before an invalid
**  size (4) fault.
*/
                    if (CPU_IS_ANY_MV)
			switch (CIS_GETBYTE (*ubpp + ((size-1) >> 1)) & 0x0F) {
                    case 0x0D:
                        *sign = -2;
                        cis_sign = 1;
                        break;

                    case 0x0C:
		    case 0x0F:
                        break;
                        
                    default:
                        return 6;       /*  illegal sign  */
                    }
#if 0
                        if ( checksz )
			    if ( size > 16 )
				{
//				code = 4 ;
//				break ;		/*  return without conversion  */
//                                return 4;
				}
#endif
			/*  get the first (and possibly only) byte, at least
			 *  one byte obtained even if just for the sign
			 *  (i.e. size == 0 which should not happen)
			 */
			GET_NEXT_BYTE( *ubpp, datum )
			if ( size & 1 )
				{
				datum &= 0x0F ;  /* odd size, clear hi-order nibble  */
//				size++;
				}

			for ( x = 31 ; --size ; )
				{
				a = datum >> 4 ;
				if ( (size & 1) == 0 )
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
				if (checksz && a && size > 16)
				    code = 4;

				value.lword[1]  = (value.lword[1] * 10) + a ;
				value.lword[0]  = (value.lword[0] * 10) + ((value.lword[1] >> 28) & 0x000F) ;
				value.lword[1] &= 0x0FFFFFFF ;
				if ( value.lword[0] & 0xF0000000 )
				    if ( checksz )
					{
					code = 4 ;	/*  overflow  */
					}
				}
			datum &= 0x0F ;
			switch (datum) {
			case 0x0D:
			    *sign = -2 ;
			    cis_sign = 1 ;
			    break;
			case 0x0C:
			case 0x0F:
			    break;
			default:
			    return ( 6 ) ;	/*  illegal sign nibble  */
			}
			value.lword[1] |= ((value.lword[0] << 28) & 0xF0000000) ;
			value.lword[0] >>= 4 ;
			if ( value.lword[0] | value.lword[1] )
				{
				*sign = (*sign == 0)? 1 /* positive, non-zero */ : -1 /* negative, non-zero */ ;
				}
			break ;

		case 6:	/*  two's-complement integer [byte aligned]  */
			datum = CIS_GETBYTE( *ubpp ) ;  /* $$ temporary for debug */
			signByte = 0;
			if ( datum & 0x80 )
				{
				/*  number is negative and assume non-zero  */
				value.lword[0] = value.lword[1] = 0xFFFFFFFF ;
				*sign = -1 ;
				signByte = 0xFF;
				}

			/*  Skip leading "zero" bytes.  */

			while (size && CIS_GETBYTE(*ubpp) == signByte) {
			    if ((CIS_GETBYTE(*ubpp + 1) ^ signByte) & 0x80)
				break;
			    --size;
			    ++*ubpp;
			}

			if ( size > 8 )
				{
				if (checksz) {
				    code = 4;
				    break;
				}
//				*ubpp += (size - 8) ;
				size = 8 ;
				}
			for ( a = (8 - size) ; a < 8 ; a++ )
				{
				datum = CIS_GETBYTE( *ubpp ) ;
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
					{
					value.lword[0]++ ;
					}
				}

			break ;

		case 7:	/*  floating point [byte aligned]  */
			/*  (assume normalized)  */

			/*
			**  Even if the size is too large and we will be
			**  generating an EIS fault, and there is not really
			**  a point to loading the value, MVSYSTEMX wants to
			**  see the page/protection fault before the EIS fault.
			**  To accomodate this, we will load the value even
			**  if we know we are going to fault.
			*/

			if ( size > 8 )
				{
				size = 8 ;
				if (checksz)
				    code = 4;
				}

			for ( a = 0 ; a < size ; a++ )
				{
				datum = CIS_GETBYTE( *ubpp ) ;
				value.byte[ 7 - a ] = datum ;
				++(*ubpp) ;
				}

			if (code)
			    break;  /*  Honor the EIS fault we detected above.  */

			/*  Normalize the value  */

			{
			    FPU_reg fp;

			    fp.dg_hi = value.lword[1];
			    fp.dg_lo = value.lword[0];

//			    fpu_normalize( &fp ) ;	/*  sets true zero in any event  */

			    value.lword[0] = fp.dg_hi;
			    value.lword[1] = fp.dg_lo;
			}

			*sign = 1 ;	/*  assume positive, non-zero  */

			x = (value.byte[0] & 0x7F) - 64;
//			if (checksz && x > 16) {
//			    code = 4;		/*  number too large  */
//			    break;
//			}
#if 0
			value.lword[1] = (L_word) ( ((value.byte[7] << 24) & 0xFF000000)
						  | ((value.byte[6] << 16) & 0x00FF0000)
						  | ((value.byte[5] <<  8) & 0x0000FF00)
						  | ((value.byte[4]      ) & 0x000000FF)
						  ) ;
			value.lword[0] = (L_word) ( ((value.byte[3] << 24) & 0xFF000000)
						  | ((value.byte[2] << 16) & 0x00FF0000)
						  | ((value.byte[1] <<  8) & 0x0000FF00)
						  | ((value.byte[0]      ) & 0x000000FF)
						  ) ;
#endif
			if ( (value.lword[0] & 0x00FFFFFF) == 0 && value.lword[1] == 0 )
				{
				/*  Get the sign
				 */
				*sign = (value.lword[0] & 0x80000000)? -2 : 0 ;
				}
			else if ( value.lword[0] & 0x80000000 )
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
			{
			size = (size + 1) >> 1 ;
			}
		for ( a = 0 ; a < size ; a++ )
			{
			int datum;
			
			datum = CIS_GETBYTE(bptr+a) & 0xFF;
			if ( (type < 5) && isprint(datum) )
				{
				printf( "%c", (CIS_GETBYTE( (bptr+a) ) & 0xFF) ) ;
				}
			else
				{
				printf( ((type == 5)? "%c%c" : "<%c%c>"),
						hex_dig[ (CIS_GETBYTE( (bptr+a) ) >> 4) & 0x0F ],
						hex_dig[  CIS_GETBYTE( (bptr+a) )       & 0x0F ] ) ;
				} 
			}
		printf( "] \n" ) ;
		}	/*  end of 'cis_display_datum'  */


	/*==============================================================*/
	/*			     cis_ldi				*/
	/*==============================================================*/

PUBLIC void cis_ldi( int acc )
	{
	int			attrib ;
	int			bptr ;
	int			sign ;
	int			code ;
	BYTE_PTR_MASK;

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
		EIS_FAULT ( 3 )
		}

	attrib	= AC1 ;
	bptr	= CIS_BPTR( WAC(3) ) ;
//	SET_WAC(2, bptr)  /* = AC3 */ ;

	/*  the 'code' checking needs to be consistent with EDIT codes  */

	{
	static int	debug_me = 0 ;

	if ( debug_me )
		{
		printf("@%o/%d: ", ((unsigned) bptr)>>1, bptr & 1);
		cis_display_datum( attrib, bptr ) ;
		}
	}

	code = cis_load( attrib, &bptr, &sign, TRUE, FALSE ) ;
	SET_WAC(2, WAC(3));

	if ( code != 0 )
		{
		/*  the 'code' checking needs to be consistent with EDIT codes  */
		EIS_FAULT (code)
		}

	if ( (attrib & 0xE0) != 0xE0 /* floating point data type */ )
		{

		if (value.lword[0] & EXPONENT_BITS)
		    EIS_FAULT (4);

		/*  (check for true zero to speed things up?)  */
		fpu_reg.dg_hi = (L_word) ( 0x4E000000 /* 12 digit integer max */
					 | value.lword[0]
					 ) ;
		if ( sign == -1 /* negative non-zero */ )
			{
			fpu_reg.dg_hi |= 0x80000000 ;	/*  negative number  */
			}
		fpu_reg.dg_lo = (L_word) value.lword[1] ;
		fpu_normalize( &fpu_reg ) ;	/*  sets true zero in any event  */
		}
	else
		{
		fpu_reg.dg_hi = value.lword[0] ;
		fpu_reg.dg_lo = value.lword[1] ;
		}
	FPU_REG_STATUS( fpu_reg ) ;
	fpu_accs[ acc ] = fpu_reg ;
	SET_WAC(3, CIS_BPTR( bptr ) );
	return;
	}	/*  end of 'cis_ldi'  */


	/*==============================================================*/
	/*			     cis_ldix				*/
	/*==============================================================*/

PUBLIC void cis_ldix( void )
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
	BYTE_PTR_MASK;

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
	bptr = CIS_BPTR( WAC(3) ) ;
	SET_WAC(2,bptr);	/* = AC3 */ ;

	if (type > 5)
		EIS_FAULT (1);	/*  bad data type (6 or 7)  */

	{
	static int	debug_me = 0 ;

	if ( debug_me )
		{
		cis_display_datum( attrib, bptr ) ;
		}
	}

	code = cis_load( attrib, &bptr, &sign, FALSE, FALSE ) ;

	if ( code == 0 )
		{
		if ( (type == 2) || (type == 3) || (type == 5))
			{
			size-- ;  /*  signed separate leading or trailing  */
			}
		memmove( &cis_digits[0], &cis_digits[32-size], size ) ;
		memset( &cis_digits[size], 0, (32 - size) ) ;

		for ( x = 31, a = 0 ; a < 4 ; a++ )
			{
			L_int		t ;

			t = 0 ;
			for ( b = 0 ; b < 8 ; b++ )
				{
				t = (t * 10) + (cis_digits[(x--)]) ;
				}
			if ( cis_sign )
				{
				t = -t ;
				}
			fpu_accs[ a ].dg_hi = t ;
			fpu_accs[ a ].dg_lo = 0 ;
			fpu_float( &fpu_accs[a] ) ;
			}
		SET_WAC(3, CIS_BPTR( bptr ) );
		}


	if ( code != 0 )
		{
		EIS_FAULT (code)
		}
	return;
	}	/*  end of 'cis_ldix'  */


	/*==============================================================*/
	/*			     cis_sti				*/
	/*==============================================================*/

PUBLIC void cis_sti( int acc )
	{
	int			attrib ;
	int			bptr ;
	int			code ;
	BYTE_PTR_MASK;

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
		EIS_FAULT (3)
		}
	attrib	= AC1 ;
	bptr	= CIS_BPTR( WAC(3) ) ;
	SET_WAC(2, bptr) /* = AC3 */ ;
	fpu_reg = fpu_accs[ acc ] ;
	SET_CARRY(0);

	code = cis_store( attrib, &bptr, &fpu_reg ) ;

	SET_WAC(3, CIS_BPTR( bptr ));
	if ( code != 0 )
		{
		SET_CARRY(1);
		if ( code != 8 )
			{
			EIS_FAULT (code)
			}
		}
	return;
	}	/*  end of 'cis_sti'  */


	/*==============================================================*/
	/*			     cis_stix				*/
	/*==============================================================*/

PUBLIC void cis_stix( void )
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
	FPSR_type		saveFPSR;
	BYTE_PTR_MASK;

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
	SET_CARRY(0);
	bptr = CIS_BPTR( WAC(3) ) ;
	SET_WAC(2,bptr);	/* = AC3 */ ;

	if (type > 5)
		EIS_FAULT (1);	/*  bad data type (6 or 7)  */

	saveFPSR = FPSR;
	FPSR.status = 0;	/*  disable TE and MOF  */

	for ( sign = a = 0 ; a < 4 ; a++ )
		{
		fpu_reg = fpu_accs[ a ] ;
		fpu_integerize( &fpu_reg ) ;
		fpu_scale( &fpu_reg, 0x4E00 ) ;
		cis_fp_to_digits( &fpu_reg ) ;
		sign |= cis_sign ;
		for ( b = 0 ; b < 8 ; b++ )
			{
			tmp[ (((3-a) * 8) + b) ] = cis_digits[ b ] ;
			}
		}

	if (FPSR.status & FPU_MOF)
		{
		FPSR = saveFPSR;
		EIS_FAULT(4);
		}
	FPSR = saveFPSR;

	memmove( &cis_digits[0], &tmp[0], 32 ) ;
	cis_sign = sign ;

	code = cis_store( attrib, &bptr, NULL ) ;
	SET_WAC(3, CIS_BPTR( bptr ) );

	if ( code != 0 )
		{
		SET_CARRY(1);
		if ( code != 8 )
			{
			EIS_FAULT (code)
			}
		}
	return;
	}	/*  end of 'cis_stix'  */


	/*==============================================================*/
	/*			     cis_lsn				*/
	/*==============================================================*/

PUBLIC void cis_lsn( void )
	{
	int			attrib ;
	unsigned		size ;
	unsigned		type ;
	int			bptr ;
	int			sign ;
	int			code ;
	BYTE_PTR_MASK;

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
	type	= CIS_ATTR_TYPE( attrib ) ;
	size	= CIS_ATTR_SIZE( attrib ) ;
	bptr	= CIS_BPTR( WAC(3) ) ;
	SET_WAC(2, bptr) /* = AC3 */ ;

	/*  really can't use the simpler 'cis_valid_sign()' routine since
	 *  a positive and negative zero test/return is possible, so use
	 *  the full load option at this point...
	 */
	code = cis_load( attrib, &bptr, &sign, FALSE, CPU_secretCONTESTfix ) ;

//	sign = getSign (type, size, bptr, &value);

	SET_WAC(3, CIS_BPTR( bptr ) );

	if ( code != 0 ) EIS_FAULT (code)

	SET_WAC(1, sign );
	return;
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

#if defined(TARGET_MV)
#define EDIT_STACK_GETMEM_SP(s,x) (wide ? GETMEM32((s) + 2*(x)) : GETMEM((s) + (x)))
#define EDIT_STACK_SETMEM_SP(s,x,y) { if (wide) { SETMEM32((s) + 2*(x), (y)); } else { SETMEM((s) + (x), (y)); } }
#else
#define EDIT_STACK_GETMEM_SP(s,x) GETMEM((s) + (x))
#define EDIT_STACK_SETMEM_SP(s,x,y) SETMEM((s) + (x), (y));
#endif  /*  TARGET_MV  */

#define EDIT_STACK_GETMEM(x)	EDIT_STACK_GETMEM_SP((x) < 0 ? editSP : editFP, (x))
#define EDIT_STACK_SETMEM(x,y)	EDIT_STACK_SETMEM_SP((x) < 0 ? editSP : editFP, (x), (y))

#define	J_ADDRESS( x )		if ( x & 0x80 ) { x = EDIT_STACK_GETMEM_SP(editSP,(x) | -0x80); }
#define	MAKE_SIGNED_BYTE( x )	x |= ((x & 0x80)? (-1 - 0x00FF) : 0) ;

#define	SI_LIMIT_CHECK		if ( (SI < SI_lower) || (SI >= SI_upper) ) \
					{ SI_OOB = TRUE ; }

#define	SI_GET_CHAR		SI_LIMIT_CHECK \
				kar = ((type == 5)? 0 : '0') ; \
				if ( ! SI_OOB ) \
				    if ( a < size ) \
					{ \
					kar = CIS_GETBYTE( SI ) ; \
					if ( type != 5 ) \
						{ INCREMENT_BPTR( SI ) \
						if (SI == SI_upper-1 && type == 2) \
							{ INCREMENT_BPTR(SI) /*  skip the trailing sign  */} \
						} \
					else /* type == 5 */ \
						{ \
						if ( highNyble ) \
							{ kar = (kar >> 4) ; } \
						else \
							{ INCREMENT_BPTR( SI ) } \
						highNyble = !highNyble; \
						kar = (kar & 0x0F) ; \
						} \
					}

				/*  WARNING: note the 'goto' in here... */
#define	CIS_EDIT_FAULT( x )	{ code = x ; goto edit_fault_loc ; }


	/*==============================================================*/
	/*			     cis_edit				*/
	/*==============================================================*/

PUBLIC void cis_edit( Boolean wide )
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
	Boolean		highNyble ;
	int		a ;
	int		kar ;
	int		SI_upper ;	/*  SI upper and lower bounds	*/
	int		SI_lower ;	/*  based on attribute's size	*/
	int		SI_OOB ;	/*  SI Out Of Bounds flag	*/
	int		SI_orig ;	/*  SI's original value		*/
	int		DI_orig ;	/*  DI's original value		*/
	unsigned	editSP;
	unsigned	editFP;
	MVREG32		sp;
	BYTE_PTR_MASK;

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

#if defined(TARGET_MV)
	if (wide) {
		editSP = WSP + 2;
		editFP = WFP + 2;
	} else
#endif
	{
		editSP = SP + 1;
		editFP = FP + 1;
	}

	P  = CIS_BPTR( WAC(0) ) ;
	DI = CIS_BPTR( WAC(2) ) ;
	SI = CIS_BPTR( WAC(3) ) ;
	T  = 0 ;
	J  = 0 ;

	attrib	= AC1 ;
	type	= CIS_ATTR_TYPE( attrib ) ;
	size	= CIS_ATTR_SIZE( attrib ) ;

	highNyble = (size & 1) == 0;

	/*  Eclipse restart?  (What is MV restart?)  */

	if ( (S_word) AC0 == (S_word) 0xFFFF )
		{
		/*  restart after interrupt test?  */
		printf( " \r\n  <<< EDIT restart - not supported! >>> \r\n" ) ;
		}

	if ( (type == 6) || (type == 7) )
		{
		EIS_FAULT ( 1 )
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
		EIS_FAULT ( 6 )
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
		 *  interruptability.  This could be removed for production
		 *  use but then testing would be annoying (to change this
		 *   back...)
		 */
		if ( (dev_intr | ion_defer) > INT_PENDING ) 
			{
			/*  (put in here for DG diagnostics)  */
			dev_intr |= ion_defer ;
			SET_WPC(PC-1);
			SET_AC(0, 0xFFFF) ;
			return;
			}

		DIO_INTR_DCHR

		SET_WAC(0,P);
		GET_NEXT_BYTE( P, opcode )		/*  Note P is incremented  */
		switch ( opcode )
			{

		case EDIT_DADI:	GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( P0 )
				DI = (DI + P0) /*& byte_mask */;
				break ;

		case EDIT_DAPS:	GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( P0 )
				if ( S == 0 )
					{
					P = (P + P0 - 2 /* point to opcode */) /*& byte_mask */;
					}
				break ;

		case EDIT_DAPT:	GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( P0 )
				if ( T )
					{
					P = (P + P0 - 2 /* point to opcode */) /*& byte_mask */;
					}
				break ;

		case EDIT_DAPU:	GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( P0 )
				if ( P0 == 0 )
					{
					/*  WARNING:  diagnostics in control, waiting for interrupt?  */
					/*		make this a trap for some other rev?	*/
					/*		check for multiple P's of 0?		*/
					}
				P = (P + P0 - 2 /* point to opcode */) /*& byte_mask */;
				break ;

		case EDIT_DASI:	GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( P0 )
				if ( type == 5 )
					{
					P0 = (P0 >> 1) ;  /*  diags do -not- like ((P0+1) >> 1)  */
					}
				SI = (SI + P0) /*& byte_mask */;
				SI_LIMIT_CHECK
				break ;

		case EDIT_DDTK:	GET_NEXT_BYTE( P, K  )
				GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( K  )
				MAKE_SIGNED_BYTE( P0 )
				a = EDIT_STACK_GETMEM (K) - 1;
				EDIT_STACK_SETMEM (K,a)
				if ( a != 0 )
					{
					P = (P + P0 - 3 /* point to opcode */) /*& byte_mask */;
					}
				break ;

		case EDIT_DEND:	more = 0 ;
				break ;

		case EDIT_DICI:	GET_NEXT_BYTE( P, J )
				/*
				 *  diagnostics say J is just literal -
				 *  no SP reference mode used.
				 */
				for ( ; (J--) != 0 ; )
					{
					GET_NEXT_BYTE( P, P0 )
					CIS_SETBYTE( DI, P0 ) ;
					INCREMENT_BPTR( DI )
					}
				break ;

		case EDIT_DIMC:	GET_NEXT_BYTE( P, J )
				J_ADDRESS( J )
				GET_NEXT_BYTE( P, P0 )
				for ( ; (J--) != 0 ; )
					{
					CIS_SETBYTE( DI, P0 ) ;
					INCREMENT_BPTR( DI )
					}
				break ;

		case EDIT_DINC:	GET_NEXT_BYTE( P, P0 )
				CIS_SETBYTE( DI, P0 ) ;
				INCREMENT_BPTR( DI )
				break ;

		case EDIT_DINS:	GET_NEXT_BYTE( P, P0 )
				GET_NEXT_BYTE( P, P1 )
				CIS_SETBYTE( DI, ((S)? P1 : P0) ) ;
				INCREMENT_BPTR( DI )
				break ;

		case EDIT_DINT:	GET_NEXT_BYTE( P, P0 )
				GET_NEXT_BYTE( P, P1 )
				CIS_SETBYTE( DI, ((T)? P1 : P0) ) ;
				INCREMENT_BPTR( DI )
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
					kar = CIS_GETBYTE( SI ) ;
					INCREMENT_BPTR( SI )
					if ( cis_valid_alpha(type,kar) == 0 )
						{
						/*  commercial fault  */
						SI_orig =  SI ;
						SI_orig = (SI - 1) /*& byte_mask */;
						DI_orig =  DI ;
						CIS_EDIT_FAULT( 0 )
						}
					CIS_SETBYTE( DI, kar ) ;
					INCREMENT_BPTR( DI )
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
					P0 = CIS_GETBYTE( SI ) ;
					INCREMENT_BPTR( SI )
					CIS_SETBYTE( DI, P0 ) ;
					INCREMENT_BPTR( DI )
					}
				break ;

		case EDIT_DMVF:	GET_NEXT_BYTE( P, J )
				J_ADDRESS( J )
				GET_NEXT_BYTE( P, P0 )
				GET_NEXT_BYTE( P, P1 )
				GET_NEXT_BYTE( P, P2 )
				if ( (type == 3) && (J > 0) && (SI == SI_orig) )
					{
					INCREMENT_BPTR( SI )
					}
				for ( a = 0 ; a < J ; a++ )
					{
					SI_GET_CHAR
					if ( (kar=cis_valid_digit(type,kar)) < 0 )
						{
						CIS_EDIT_FAULT( 0 )
						}
					if ( T == 0 )
						{
						if ( (kar == '0') || (kar == ' ') )
							{
							kar = P0 ;
							}
						else
							{
							T = 1 ;
							CIS_SETBYTE( DI, ((S)? P2 : P1) ) ;
							INCREMENT_BPTR( DI )
							}
						}

					CIS_SETBYTE( DI, kar ) ;
					INCREMENT_BPTR( DI )
					}

				break ;

		case EDIT_DMVN:	GET_NEXT_BYTE( P, J )
				J_ADDRESS( J )
				if ( (type == 3) && (J > 0) && (SI == SI_orig))
					{
					INCREMENT_BPTR( SI )
					}
				T = 1 ;
				for ( a = 0 ; a < J ; a++ )
					{
					SI_GET_CHAR
					if ( (kar=cis_valid_digit(type,kar)) < 0 )
						{
						/*  commercial fault  */
						SI_orig =  SI ;
						SI_orig = (SI - 1) /*& byte_mask */;
						DI_orig =  DI ;
						CIS_EDIT_FAULT( 0 )
						}
					CIS_SETBYTE( DI, kar ) ;
					INCREMENT_BPTR( DI )
					}
#if 0
				if ( type == 5 )
					{
					INCREMENT_BPTR( SI )
					/*  (correct this by matching DG's point of INC SI)  */
					}
#endif
				break ;

		case EDIT_DMVO:	GET_NEXT_BYTE( P, P0 )
				GET_NEXT_BYTE( P, P1 )
				GET_NEXT_BYTE( P, P2 )
				GET_NEXT_BYTE( P, P3 )
				if ( (type == 3) && (SI == SI_orig) )
					{
					INCREMENT_BPTR( SI )
					}
				a = 0;	/*  make SI_GET_CHAR work  */
				SI_GET_CHAR
				if ( (kar=cis_valid_digit(type,kar)) < 0 )
					{
					CIS_EDIT_FAULT( 0 )
					}
				if ( kar == '0' )
					{
					kar = (S)? P1 : P0 ;
					}
				else /*  kar != '0' */
					{
					kar = kar + ((S)? P3 : P2) - '0' ;
					T = 1;
					}
				CIS_SETBYTE( DI, kar ) ;
				INCREMENT_BPTR( DI )
				break ;

		case EDIT_DMVS:	GET_NEXT_BYTE( P, J )
				J_ADDRESS( J )
				GET_NEXT_BYTE( P, P0 )
				if ( (type == 3) && (J > 0) && (SI == SI_orig) )
					{
					INCREMENT_BPTR( SI )
					}
				for ( a = 0 ; a < J ; a++ )
					{
					SI_GET_CHAR
					if ( (kar=cis_valid_digit(type,kar)) < 0 )
						{
						CIS_EDIT_FAULT( 0 )
						}
					if ( T == 0 )
						{
						if ( kar == '0' /* ' ' converted to '0' by 'cis_valid_digit()' */ )
							{
							kar = P0 ;
							}
						else
							{
							T = 1 ;
							}
						}
					CIS_SETBYTE( DI, kar ) ;
					INCREMENT_BPTR( DI )
					}
#if 0
				if ( type == 5 )
					{
					/*  Hmmm, looks like we don't emulate exactly enough... */
					INCREMENT_BPTR( SI )
					}
#endif
				break ;

		case EDIT_DNDF:	GET_NEXT_BYTE( P, P0 )
				GET_NEXT_BYTE( P, P1 )
				if ( T == 0 )
					{
					CIS_SETBYTE( DI, ((S)? P1 : P0) ) ;
					INCREMENT_BPTR( DI )
					}
				T = 1 ;
				break ;

		case EDIT_DSSO:	S = 1 ;
				break ;

		case EDIT_DSSZ:	S = 0 ;
				break ;

		case EDIT_DSTK:	GET_NEXT_BYTE( P, K )
				GET_NEXT_BYTE( P, P0 )
				MAKE_SIGNED_BYTE( K )
				EDIT_STACK_SETMEM (K, P0);
				break ;

		case EDIT_DSTO:	T = 1 ;
				break ;

		case EDIT_DSTZ:	T = 0 ;
				break ;

		default :
			sp = EIS_FAULT_SETUP_T2
			SET_WAC(2, DI);
			EIS_FAULT_END (3,sp)
			}
		}

/*
**  If we are type 5 (packed BCD), and are looking at the last nyble of the value, we
**  are looking at the trailing sign byte.  Skip past it
*/
	if (type == 5 && !highNyble && (SI == (SI_orig + ((size-1) >> 1)))) {
		INCREMENT_BPTR(SI)
	}

	if ( code < 0 )
		{
		/*  no CIS fault - good return  */
		SET_CARRY(T);
		SET_WAC(0, P)  ;
		SET_WAC(2, DI) ;
		SET_WAC(3, SI) ; 
		}
	else
		{
		/*  CIS fault - push return block after optional other 4 items...  */

edit_fault_loc:				/*  Sorry 'bout the label, but the	*/
					/*  various 'break's would not get out	*/
					/*  of the various loops without side-	*/
					/*  effects, so a 'goto' is now used.	*/

		if (code != -1) {
			if (code == 1)
				sp = EIS_FAULT_SETUP
			else
				sp = EIS_FAULT_SETUP_T2
		}

		SET_AC(0, 0xFFFF) ;		/*  for restart (what about MV WEDIT?)  */
		SET_WAC(1, code) ;
		SET_WAC(2, SI_orig) ;
		SET_WAC(3, DI_orig) ;
		/*  code should already be to CIS fault value  */
		}

	if (code != -1) EIS_FAULT_END (code,sp)
	return;
	}	/*  end of 'cis_edit'  */


#ifdef	TARGET_MV

	/*==============================================================*/
	/*			     cis_wdcmp				*/
	/*==============================================================*/

PUBLIC void cis_wdcmp( void )
	{
	int			bptr ;
	int			sign1 ;
	int			sign2 ;
	int			code ;
	int			size ;
	int			type ;
	int			i;
	unsigned char		cis_digits1[ sizeof cis_digits ] ;

	/*--------------------------------------------------------------*/
	/*  Wide Decimal Compare					*/
	/*								*/
	/*  enter:	AC0	data type indicator for string 1	*/
	/*		AC1	data type indicator for string 2	*/
	/*		AC2	byte pointer to decimal string 1	*/
	/*		AC3	byte pointer to decimal string 2	*/
	/*								*/
	/*  return:	AC0	<unchanged>				*/
	/*		AC1	value code	(if no fault)		*/
	/*		AC2	<unchaged>				*/
	/*		AC3	<unchanged>				*/
	/*								*/
	/*  value code:	-1	string 1 < string 2			*/
	/*		 0	string 1 = string 2			*/
	/*		 1	string 1 > string 2			*/
	/*--------------------------------------------------------------*/

	if (CIS_ATTR_TYPE(AC0) > 5 || CIS_ATTR_TYPE(AC1) > 5)
		EIS_FAULT (1);

	bptr = WAC(2);
	code = cis_load( AC0, &bptr, &sign1, FALSE, FALSE ) ;
	if (code) EIS_FAULT(code);

	size = CIS_ATTR_SIZE(AC0);
	type = CIS_ATTR_TYPE(AC0);
	if ( (type == 2) || (type == 3) || ((type == 5) /* && ((size & 1) == 0) */))
		{ size-- ; }	/*  signed separate leading or trailing  */
	memmove( &cis_digits[0], &cis_digits[32-size], size ) ;
	memset( &cis_digits[size], 0, (32 - size) ) ;
	memmove (cis_digits1, cis_digits, sizeof cis_digits);

	bptr = WAC(3);
	code = cis_load( AC1, &bptr, &sign2, FALSE, FALSE ) ;
	if (code) EIS_FAULT(code);

	size = CIS_ATTR_SIZE(AC1);
	type = CIS_ATTR_TYPE(AC1);
	if ( (type == 2) || (type == 3) || ((type == 5) /* && ((size & 1) == 0) */))
		{
		size-- ;  /*  signed separate leading or trailing  */
		}
	memmove( &cis_digits[0], &cis_digits[32-size], size ) ;
	memset( &cis_digits[size], 0, (32 - size) ) ;

/*
**  First, check to see if both strings are zero.  If so, we don't care about the signs.
*/
	for (i= 0, type = 0; i < 32; i++) {
	    type |= cis_digits[i] | cis_digits1[i];
	}

	if (type) {

	    if (sign1 < 0) sign1 = -1;
	    if (sign2 < 0) sign2 = -1;

	    if (sign1 != sign2) {
		    SET_WAC(1, (sign1 < sign2) ? -1 : 1 );
		    return;
	    }

	    for (i = 31; i >= 0; i--) {
		    type = cis_digits1[i] - cis_digits[i];
		    if (type)
			break;
	    }
	}
	if (type < 0) {
		SET_WAC(1, -sign1);
	} else if (type > 0) {
		SET_WAC(1, sign1);
	} else {
		SET_WAC(1, 0);
	}
	}	/*  end of 'cis_wdcmp'  */



	/*==============================================================*/
	/*			     cis_wdmov				*/
	/*==============================================================*/

PUBLIC void cis_wdmov( void )
	{
	int	bptr ;
	int	sign ;
	int	code ;
	int	size ;
	int	type ;
	int	shift;
	int	a;

	/*--------------------------------------------------------------*/
	/*  Wide Decimal Move						*/
	/*								*/
	/*  enter:	AC0	data type indicator for string 1	*/
	/*		AC1	data type indicator for string 2	*/
	/*		AC2	byte pointer to decimal string 1	*/
	/*		AC3	byte pointer to decimal string 2	*/
	/*								*/
	/*  return:	AC0	<unchanged>				*/
	/*		AC1	<unchanged>				*/
	/*		AC2	<unchanged>				*/
	/*		AC3	<unchanged>				*/
	/*--------------------------------------------------------------*/

	if (CIS_ATTR_TYPE(AC0) > 5 || CIS_ATTR_TYPE(AC1) > 5)
		EIS_FAULT (1);

	bptr = WAC(2);
	code = cis_load( AC0, &bptr, &sign, FALSE, FALSE ) ;
	if (code) EIS_FAULT(code);

	size = CIS_ATTR_SIZE(AC0);
	type = CIS_ATTR_TYPE(AC0);
	if ( (type == 2) || (type == 3) || ((type == 5) /* && ((size & 1) == 0) */ ))
		{ size-- ; }	/*  signed separate leading or trailing  */
	memmove( &cis_digits[0], &cis_digits[32-size], size ) ;
	memset( &cis_digits[size], 0, (32 - size) ) ;

	shift = CIS_ATTR_SCAL(WAC(0)) - CIS_ATTR_SCAL(WAC(1));

	if (shift) {
		if (shift > 31 || shift < -31) {
			memset (&cis_digits[0], 0, sizeof cis_digits);
			if (shift < 0 && (sign == 1 || sign == -1))
			    SET_CARRY(TRUE);
		} else {
			if (shift > 0) {
				memmove (&cis_digits[0], &cis_digits[shift], 32 - shift);
				memset (&cis_digits[32-shift], 0, shift);
			} else {
			    for (a = 32 + shift; a < 32; a++)
				if (cis_digits[a]) {
				    SET_CARRY(TRUE);
				    break;
				}
				memmove (&cis_digits[-shift], &cis_digits[0], 32 + shift);
				memset (&cis_digits[0], 0, -shift);
			}
		}
	}

	for (a = 0; a < 32; a++)
		cis_digits[a] += '0';

	bptr = WAC(3);
	code = cis_store( AC1, &bptr, NULL ) ;
	if (code) {
		if (code == 8) {
			SET_CARRY(1);
		} else {
			EIS_FAULT(code);
		}
	}
	}	/*  end of 'cis_wdmov'  */



PRIVATE void incdec ( const Boolean increment, const int size  )
{
	int a;
	int digits;

/*
**  Check for zero.  When zero, the sign isn't really important.  The result will
**  be one with the sign dependent on whether we are incrementing or decrementing.
*/
	for (digits = 32; digits; digits--) {
		if (cis_digits[digits-1])
			break;
	}

	if (digits == 0) {
		cis_digits[0] = 1;
		cis_sign = increment ? 0 : 1;
		if (size == 0) SET_CARRY(1);
		return;
	}

	if (increment ^ cis_sign) {
		for (a = 0; a < 32; a++) {
			if (cis_digits[a] < 9) {
				cis_digits[a]++;
//				if (a == 0 && cis_digits[0] == 1 && increment == 0)
//					cis_sign = 1;
				if (a >= size)
					SET_CARRY(1);
				break;
			} else {
				cis_digits[a] = 0;
			}
		}
	} else {
		for (a = 0; a < 32; a++) {
			if (cis_digits[a] > 0) {
				cis_digits[a]--;
//				if (a == 0 && cis_digits[0] == 0 && digits == 1)
//					cis_sign = 0;
				if (a >= size)
					SET_CARRY(1);
				break;
			} else {
				cis_digits[a] = 9;
			}
		}
	}
}		


	/*==============================================================*/
	/*			     cis_wdinc				*/
	/*==============================================================*/

PUBLIC void cis_wdinc( void )
	{
	int	bptr ;
	int	sign ;
	int	code ;
	int	size ;
	int	type ;
	int	a;

	/*--------------------------------------------------------------*/
	/*  Wide Decimal Increment					*/
	/*								*/
	/*  enter:	AC0	<unused>				*/
	/*		AC1	data type indicator for string		*/
	/*		AC2	<unused>				*/
	/*		AC3	byte pointer to decimal string		*/
	/*								*/
	/*  return:	AC0	<unchanged>				*/
	/*		AC1	<unchanged>				*/
	/*		AC2	<unchanged>				*/
	/*		AC3	<unchanged>				*/
	/*--------------------------------------------------------------*/

	if (CIS_ATTR_TYPE(AC1) > 5)
		EIS_FAULT (1);

	bptr = WAC(3);
	code = cis_load( AC1, &bptr, &sign, FALSE, FALSE ) ;
	if (code) EIS_FAULT(code);

	size = CIS_ATTR_SIZE(AC1);
	type = CIS_ATTR_TYPE(AC1);
	if ( (type == 2) || (type == 3) || ((type == 5) /* && ((size & 1) == 0) */))
		{ size-- ; }	/*  signed separate leading or trailing  */
	memmove( &cis_digits[0], &cis_digits[32-size], size ) ;
	memset( &cis_digits[size], 0, (32 - size) ) ;

	incdec(1, size);

	for (a = 0; a < 32; a++)
		{ cis_digits[a] += '0'; }

	bptr = WAC(3);
	code = cis_store( AC1, &bptr, NULL ) ;
	}	/*  end of 'cis_wdinc'  */



	/*==============================================================*/
	/*			     cis_wddec				*/
	/*==============================================================*/

PUBLIC void cis_wddec( void )
	{
	int	bptr ;
	int	sign ;
	int	code ;
	int	size ;
	int	type ;
	int	a;

	/*--------------------------------------------------------------*/
	/*  Wide Decimal Decrement					*/
	/*								*/
	/*  enter:	AC0	<unused>				*/
	/*		AC1	data type indicator for string		*/
	/*		AC2	<unused>				*/
	/*		AC3	byte pointer to decimal string		*/
	/*								*/
	/*  return:	AC0	<unchanged>				*/
	/*		AC1	<unchanged>				*/
	/*		AC2	<unchanged>				*/
	/*		AC3	<unchanged>				*/
	/*--------------------------------------------------------------*/

	if (CIS_ATTR_TYPE(AC1) > 5)
		EIS_FAULT (1);

	bptr = WAC(3);
	code = cis_load( AC1, &bptr, &sign, FALSE, FALSE ) ;
	if (code) EIS_FAULT(code);

	size = CIS_ATTR_SIZE(AC1);
	type = CIS_ATTR_TYPE(AC1);
	if ( (type == 2) || (type == 3) || ((type == 5) /* && ((size & 1) == 0) */ ))
		{ size-- ; }	/*  signed separate leading or trailing  */
	memmove( &cis_digits[0], &cis_digits[32-size], size ) ;
	memset( &cis_digits[size], 0, (32 - size) ) ;

	incdec(0, size);

	for (a = 0; a < 32; a++)
		{ cis_digits[a] += '0'; }

	bptr = WAC(3);
	code = cis_store( AC1, &bptr, NULL ) ;
	}	/*  end of 'cis_wddec'  */

#endif  /*  TARGET_MV  */


/************************************************************************/
/*				end of MV_CIS.C				*/
/************************************************************************/
