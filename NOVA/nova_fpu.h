/************************************************************************/
/*                                                                      */
/*                           N O V A _ F P U . H                        */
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

#ifndef	_NOVA_FPU_H_

#define	_NOVA_FPU_H_	


/* WARNING: be cautious of macro expansion side-effects in any [re-]definition
**          (memory get/set routines are safest implementation)
*/
#if	defined(GETMEM)

#define	FPU_GETMEM( x )		GETMEM( x )		/*  MV  */
#define	FPU_SETMEM( x, y )	SETMEM( x, y )

#else

#define	FPU_GETMEM( x )		PMEM_READ( x )		/*  Nova and Eclipse  */
#define	FPU_SETMEM( x, y )	PMEM_WRITE( x, y )

#endif	/* GETMEM */


	/*--------------------------------------*/
	/*	      struct FPU_reg		*/
	/*--------------------------------------*/

typedef struct
	{
	L_word		dg_hi ;		/*  DG FPU packed value		*/
	L_word		dg_lo ;	
	int		u_sign ;	/*  DG unpacked value		*/
	int		u_exp ;
	L_word		u_hi ;
	L_word		u_lo ;
	}    FPU_reg ;



#define	SIGN_BIT	0x80000000	/*  sign bit of 32-bit number	*/
#define	EXPONENT_BITS	0x7F000000	/*  exponent bits of 32-bit #	*/
#define	MANTISSA_BITS	0x00FFFFFF	/*  mantissa of 32-bit (single	*/
					/*  precision) DG number	*/

		/*--------------------------------------*/
		/*	   common FPU status bits	*/
		/*--------------------------------------*/

#define	FPU_ANY		0x8000		/*  any bits 1-4 set		*/
#define	FPU_OVF		0x4000		/*  overflow indicator		*/
#define	FPU_UNF		0x2000		/*  underflow indicator		*/
#define	FPU_DVZ		0x1000		/*  divide by zero		*/
#define	FPU_MOF		0x0800		/*  mantissa overflow		*/
#define	FPU_EQZ		0x0200		/*  Equal to Zero		*/
#define	FPU_LTZ		0x0100		/*  Less Than Zero		*/


		/*--------------------------------------*/
		/*	   common FPU macro defs	*/
		/*--------------------------------------*/

#define	FPU_CLEAR_BITS( flags )		fpu_status  = (fpu_status & ~(flags)) ;
#define	FPU_SET_BITS( flags )		fpu_status |= flags ;
#define	FPU_ADD_BITS( flags )		fpu_status |= flags ;
#define	FPU_FORCE_STATUS( x )		fpu_status  = x ;

#define	FPU_SKIP_ANY_SET( p, flags )	if (  fpu_status & flags           )  { INCREMENT_PC }
#define	FPU_SKIP_ANY_ZERO( p, flags )	if ( (fpu_status & flags) != flags )  { INCREMENT_PC }
#define	FPU_SKIP_ALL_SET( p, flags )	if ( (fpu_status & flags) == flags )  { INCREMENT_PC }
#define	FPU_SKIP_ALL_ZERO( p, flags)	if ( (fpu_status & flags) == 0     )  { INCREMENT_PC }

#define	FPU_REG_STATUS( r )		fpu_reg_status( &r ) ;
#define	FPU_SET_STATUS( x )		fpu_set_status( (S_word) x ) ;

#define	FPU_CLEAR_REG( x )		{ x.dg_hi = x.dg_lo = 0 ; FPU_SET_STATUS( FPU_EQZ ) }
#define	FPU_TRUE_ZERO( r )		if ( (r.dg_lo == 0L) && ((r.dg_hi & MANTISSA_BITS) == 0L) ) \
						{ r.dg_lo = r.dg_hi = 0L ; FPU_SET_BITS( FPU_EQZ ) ; }

#define	FPU_RETURN( x, d )	return ( (x << 16) + (d & 0x0FFFF) )


	/*  internal 'fpu_cpu' computer types  */

#define	FPU_CPU_NOVA		1	/* Model 8020 hardware FPU for Nova, 12xx, 8xx, 2, 3 */
#define	FPU_CPU_NOVA_4		2	/* hardware and firmware Nova 4 */
#define	FPU_CPU_ECLIPSE_S120	3	/* microECLIPSE chip-based systems: S/20, S/120, Desktop Generation 10/20/30, and DG/500 */
#define	FPU_CPU_ECLIPSE_S130	4
#define	FPU_CPU_ECLIPSE_C150	5
#define	FPU_CPU_ECLIPSE_S140	6	/* keep S/140..C380 in this order */
#define	FPU_CPU_ECLIPSE_S280	7
#define	FPU_CPU_ECLIPSE_C380	8

#define	FPU_IS_NOVA			 (fpu_cpu == FPU_CPU_NOVA)
#define	FPU_IS_NOVA_4			 (fpu_cpu == FPU_CPU_NOVA_4)
#define	FPU_IS_ANY_NOVA			((fpu_cpu == FPU_CPU_NOVA) || (fpu_cpu == FPU_CPU_NOVA_4))

#define	FPU_IS_ANY_ECLIPSE		( ! FPU_IS_ANY_NOVA)
#define	FPU_IS_ECLIPSE_S120		 (fpu_cpu == FPU_CPU_ECLIPSE_S120)
#define	FPU_IS_ECLIPSE_S140		 (fpu_cpu == FPU_CPU_ECLIPSE_S140)
#define	FPU_IS_ECLIPSE_S140_S280_C380	((fpu_cpu >= FPU_CPU_ECLIPSE_S140) && (fpu_cpu <= FPU_CPU_ECLIPSE_C380))


	/*------------------------------------------------------*/
	/*		     Eclipse definitions		*/
	/*------------------------------------------------------*/

		/*--------------------------------------*/
		/*	   Eclipse FPU status bits	*/
		/*--------------------------------------*/

#define	EFPU_ANY	FPU_ANY		/*  any bits 1-4 set		*/
#define	EFPU_OVF	FPU_OVF		/*  overflow indicator		*/
#define	EFPU_UNF	FPU_UNF		/*  underflow indicator		*/
#define	EFPU_DVZ	FPU_DVZ		/*  divide by zero		*/
#define	EFPU_MOF	FPU_MOF		/*  mantissa overflow		*/

#define	EFPU_TE		0x0400		/*  Trap Enable			*/
#define EFPU_INV	FPU_DVZ		/*  invalid argument		*/
#define	EFPU_Z		FPU_EQZ		/*  Equal to Zero		*/
#define	EFPU_N		FPU_LTZ		/*  Non-zero			*/

#define EFPU_RND	0x0080		/*  round flag			*/
#define	EFPU_RES	0x0040		/*  Resume microcode flag	*/
#define	EFPU_FPMOD	0x000F		/*  FPU implementation code	*/

#define EFPU_MODEL_130	001		/*  S/130 FPU, firmware 	*/
#define EFPU_MODEL_150	006		/*  C/150 FPU, firmware 	*/
#define EFPU_MODEL_120	010		/*  S/120 FPU, firmware (Desktop Generation also(?)) */
#define EFPU_MODEL_140	017		/*  S/140 FPU, firmware 	*/
#define EFPU_MODEL_280	013		/*  S/280 FPU, firmware		*/
#define EFPU_MODEL_380	013		/*  C/380 FPU, firmware		*/

/*
*/
#define	FPU_MODEL_NOVA		0
#define	FPU_MODEL_NOVA_4	1


#if	defined(_DOCUMENTATION_)

FPU Models
----------

Model	status	CPU

8413	000	??? (S/200, C/300, S/230, C/330)
8613	001	S/130 (S/250 standard FPU)
8641	002	Nova 3, Nova 4 (S/250, C/350, M/600 optional FPU)
8663	003	S/140 hardware
	004	"<reserved for future use>"
8660	005	SP
8661	005	SP
	005	S/280 hardware (?)
8622	006	C/150 (S/250 standard EAU)
	007	MV ("<reserved>")
8731	010	S/120 firmware
	013	S/120 hardware
	013	S/280 firmware
	013	C/380 firmware (?)
8662	017	S/140 firmware


ADES 4.01 COMSZ (CPU sizer)

	0	S/200, S/230
	1	S/130, S/250
	2	S/250
	3	- (MV?)
	4	- (MV?)
	5	SP
	6	S/250

	Higher numbers seem to be given to firmware
	FPU implementations vs hardware


#endif	/*  _DOCUMENTATION_  */


#define	EFPACS( x )		fpu_accs[ x ]	/*  Eclipse FPAC		*/


#define	EFPU_EXT_ADDRESS( i, d ) { d = ext_mem_ref( i ) ; INCREMENT_PC }

#define	EFPU_EXT_LOAD_SP( x )	{ \
				EFPU_EXT_ADDRESS( srcAC, src )	\
				x.dg_hi = (L_word) ((L_word) (FPU_GETMEM(src) << 16) | (L_word) (FPU_GETMEM( (src+1) )) ) ;  \
				x.dg_lo = (L_word) 0 ;  \
				}

#define	EFPU_LOAD_FPAC( x, loc ) x.dg_hi = ( (L_word) (FPU_GETMEM(loc ) << 16) | (L_word) (FPU_GETMEM( (loc+1) )) ) ;  \
				x.dg_lo = ( (L_word) (FPU_GETMEM(loc+2) << 16) | (L_word) (FPU_GETMEM( (loc+3) )) ) ;

#define	EFPU_EXT_LOAD_DP( x )	{ \
				EFPU_EXT_ADDRESS( (inst >> 13), src ) \
				x.dg_hi = (L_word) ( (L_word) (FPU_GETMEM( src   ) << 16) | (L_word) (FPU_GETMEM( (src+1) )) ) ;  \
				x.dg_lo = (L_word) ( (L_word) (FPU_GETMEM((src+2)) << 16) | (L_word) (FPU_GETMEM( (src+3) )) ) ;  \
				}


#define	EFPU_EXT_STORE_SP( x )	{ \
				EFPU_EXT_ADDRESS( srcAC, src )			 \
				FPU_SETMEM( (src  ), (S_word) (x.dg_hi >> 16) ); \
				FPU_SETMEM( (src+1), (S_word) (x.dg_hi      ) ); \
				}

#define	EFPU_STORE_FPAC( x, loc) FPU_SETMEM((loc  ), (S_word) (x.dg_hi >> 16) ); \
				FPU_SETMEM( (loc+1), (S_word) (x.dg_hi      ) ); \
				FPU_SETMEM( (loc+2), (S_word) (x.dg_lo >> 16) ); \
				FPU_SETMEM( (loc+3), (S_word) (x.dg_lo      ) );

#define	EFPU_EXT_STORE_DP( x )	{ \
				EFPU_EXT_ADDRESS( srcAC, src )			 \
				FPU_SETMEM( (src  ), (S_word) (x.dg_hi >> 16) ); \
				FPU_SETMEM( (src+1), (S_word) (x.dg_hi      ) ); \
				FPU_SETMEM( (src+2), (S_word) (x.dg_lo >> 16) ); \
				FPU_SETMEM( (src+3), (S_word) (x.dg_lo      ) ); \
				}

#define	EFPU_EXT_STORE_LW( h, l ) { \
				EFPU_EXT_ADDRESS( dstAC, src )		\
				FPU_SETMEM( (src  ), (S_word) (h) ) ;	\
				FPU_SETMEM( (src+1), (S_word) (l) ) ;	\
				}

#define	EFPU_EXT_LOAD_LW( h, l ) { \
				EFPU_EXT_ADDRESS( dstAC, src )		\
				h = FPU_GETMEM( (src  ) ) ;		\
				l = FPU_GETMEM( (src+1) ) ;		\
				}


	/*  Eclipse 100/200/130/140/150/280[/380?] all use deferred fault handling;
	 *  M/600, S/120, Desktop Generation (microBird chipset) use
	 *  immediate fault handling
	 *
	 *  (pre- and post- checking evolved from painful testing with various
	 *   DG diagnostics; undocumented behaviour and trial and error...)
	 */

/*	Eclipse FPU instruction macros

EFPU_PRE_CHECK		common FPU instruction  pre-processing (all models)
EFPU_POST_CHECK		common FPU instruction post-processing (all models)
EFPU_PRE_CHECK_1	single-word FPU instruction pre-processing-
			test if FPU supported, then do pre-check
EFPU_PRE_CHECK_2	double-word FPU instruction pre-processing
			test if FPU supported, then do pre-check

The xxxCHECK_1/2 macros could be NO-OPed if FPU support always exist
(for performance or other purposes)
 */

	/*  WARNING: do not use EFPU_PRE_CHECK alone - should only be used by EFPU_PRE_CHECK_1 or EFPU_PRE_CHECK_2 */

#define	EFPU_PRE_CHECK		{					\
				fpu_tmp_pc = (PC - 1) & 0x7FFF ;	\
				  if ( ! CPU_IS_ECLIPSE_S140_S280_C380 )   \
					{				\
					fpu_pc = (fpu_status & FPU_ANY)?  \
						  fpu_pc		\
						: fpu_tmp_pc ;		\
					}				\
				EFPU_TRAP_CHECK				\
				}

#define	EFPU_POST_CHECK		{ if (CPU_IS_ECLIPSE_S140_S280_C380)	\
					{ fpu_pc = fpu_tmp_pc ; }	\
				  else if (CPU_IS_ECLIPSE_S120)		\
					{ EFPU_TRAP_CHECK }		\
				}

#define EFPU_PRE_CHECK_1	if ( ! ECL_FPU_SUPPORT )		\
					{ NEXT }			\
				EFPU_PRE_CHECK

#define	EFPU_PRE_CHECK_2	if ( ! ECL_FPU_SUPPORT )		\
					{ INCREMENT_PC ; NEXT }		\
				EFPU_PRE_CHECK



#define	EFPU_LOAD_SP( r, l )	fpu_load_sp( &r, l ) ;
#define	EFPU_LOAD_DP( r, l )	fpu_load_dp( &r, l ) ;
#define	EFPU_STORE_SP( r, l )	fpu_store_sp( &r, l ) ;
#define	EFPU_STORE_DP( r, l )	fpu_store_dp( &r, l ) ;

#define	EFPU_ADD_SP( s, d )	fpu_add_sp( &s, &d ) ;
#define	EFPU_ADD_DP( s, d )	fpu_add_dp( &s, &d ) ;
#define	EFPU_SUB_SP( s, d )	fpu_sub_sp( &s, &d ) ;
#define	EFPU_SUB_DP( s, d )	fpu_sub_dp( &s, &d ) ;
#define	EFPU_MUL_SP( s, d )	fpu_mul_sp( &s, &d ) ;
#define	EFPU_MUL_DP( s, d )	fpu_mul_dp( &s, &d ) ;
#define	EFPU_DIV_SP( s, d )	fpu_div_sp( &s, &d ) ;
#define	EFPU_DIV_DP( s, d )	fpu_div_dp( &s, &d ) ;
#define	EFPU_NORMALIZE( r )	fpu_normalize( &r )  ;
#define	EFPU_SCALE( x, y )	fpu_scale( x, y )    ;
#define	EFPU_FIX( x, y )	fpu_fix( x, y )      ;
#define	EFPU_LFIX( x, y )	fpu_lfix( x, y )     ;
#define	EFPU_FLOAT( x )		fpu_float( &x ) ;
#define	EFPU_COMPARE( x1, x2 )	fpu_compare( &x1, &x2 ) ;
#define	EFPU_HALVE( x )		fpu_halve( &x )      ;
#define	EFPU_INTEGERIZE( x )	fpu_integerize( &x ) ;

#define	EFPU_MOVE( s, d )	d = s ;

/*  make EFPU_TRUE_ZERO part of the 'fpu_reg_status' routine sometime?
 *  (no, DG has different rules for different machines...)
 */
/*  EFPU_TRAP_CHECK currently uses _ANY/_OVF/_UNF/_DVZ/_MOF rather than just _ANY for
 *  self-defense, but only _ANY should be needed
 */

#define	EFPU_TRAP_CHECK		{ if ( (fpu_status & (FPU_ANY | FPU_OVF | FPU_UNF | FPU_DVZ | FPU_MOF)) && (fpu_status & EFPU_TE) ) goto fpu_fault ; }

				/*  WARNING: assumes our "model" FPU status and Eclipse status match
				 *	     bit for bit but model number is invariant
				 */
#define	EFPU_GET_ESTATUS	((fpu_status & 0xFFF0 /* save all except FPU model # bits */) | (fpu_model & EFPU_FPMOD))

				/*  ($$$ S/120 may have this call FPU_SET_STATUS?)  */
#define	EFPU_SET_ESTATUS( x )	(   (x & 0x7FF0 /* save all except FPU_ANY and FPU model # bits */) \
				 | ((x & (FPU_OVF | FPU_UNF | FPU_DVZ | FPU_MOF))? FPU_ANY : 0) \
				 |  (fpu_model & EFPU_FPMOD) )

#define MVFPU_LOAD_STATUS( x )	mvfpu_load_status( x )
#define MVFPU_STORE_STATUS( x )	mvfpu_store_status( x )

#define	FPAC0	fpu_accs[0]
#define	FPAC1	fpu_accs[1]
#define	FPAC2	fpu_accs[2]
#define	FPAC3	fpu_accs[3]



	/*------------------------------------------------------*/
	/*		       Nova definitions			*/
	/*------------------------------------------------------*/

#define	FPAC		fpu_accs[ 0 ]	/*  2 predefined NOVA	*/
#define	FTEMP		fpu_accs[ 1 ]	/*  registers		*/

		/*--------------------------------------*/
		/*	    Nova FPU status bits	*/
		/*--------------------------------------*/

#define	NFPU_ANY	FPU_ANY		/*  any bits 1-4 set		*/
#define	NFPU_OVF	FPU_OVF		/*  overflow indicator		*/
#define	NFPU_UNF	FPU_UNF		/*  underflow indicator		*/
#define	NFPU_DVZ	FPU_DVZ		/*  divide by zero		*/
#define	NFPU_MOF	FPU_MOF		/*  mantissa overflow		*/

#define	NFPU_GTZ	0x0400		/*  Greater Than Zero		*/
#define	NFPU_EQZ	FPU_EQZ		/*  Equal to Zero		*/
#define	NFPU_LTZ	FPU_LTZ		/*  Less Than Zero		*/

#define	NFPU_IOF	0x0004		/*  Interrupt Off		*/
#define	NFPU_PPM	0x0002		/*  parallel processing mode?	*/
#define	NFPU_DIAG	0x0001		/*  diagnostic mode?		*/

#define	NFPU_MASK	0xFF07		/*  status word mask		*/
#define	NFPU_CLEAR	0xF800		/*  status word clear mask	*/


#define	NFPU_GET_NSTATUS	(fpu_status & NFPU_MASK)
#define	NFPU_SET_NSTATUS( x )	FPU_SET_STATUS( (x) ) ; NFPU_UPDATE_DONE


#undef	GBL_DEF
#undef	GBL_INIT

#ifdef	_NOVA_FPU_C

#define	GBL_DEF				/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _NOVA_FPU_C  */

C_NAME_BEGIN

	/*==============================================================*/
	/*			FPU global variables			*/
	/*==============================================================*/

GBL_DEF	S_word	fpu_status	GBL_INIT( 0 ) ;
					/*  FPU status			*/
GBL_DEF S_word	fpu_status2	GBL_INIT( 0 );
					/*  FPU status word 2 (MV)	*/

GBL_DEF	L_word	fpu_pc ;		/*  FPU program counter		*/
					/*  (must be 32-bit register)	*/
GBL_DEF	FPU_reg	fpu_accs[4] ;		/*  FPU registers:		*/
					/*	Nova:     2		*/
					/*	Eclipse:  4		*/
					/*	MV:	  4		*/

					/*------------------------------*/
					/*	    Eclipse only	*/
					/*------------------------------*/
GBL_DEF	int	fpu_acc_cnt	GBL_INIT(  4 ) ;/* assume Eclipse	*/
GBL_DEF	FPU_reg	fpu_tmp ;		/*  temporary FPU reg		*/
					/*###	 (make this local?)	*/
GBL_DEF	L_word	fpu_model	GBL_INIT( -1 ) ;
					/* Eclipse FPU model/rev #	*/
					/* (masked with EFPU_FPMOD later)*/
					/* (-1 means not yet init'ed)	*/
					/* (not used for Nova)		*/
GBL_DEF	L_word	fpu_tmp_pc	GBL_INIT( 0 ) ;
					/* (make this local?)		*/
GBL_DEF	L_word	fpu_return	GBL_INIT( 0 ) ;	/*  default return	*/
					/*  status code	code		*/
					/* (make this local?)		*/

	/*--------------------------------------------------------------*/

GBL_DEF	L_word	fpu_cpu		GBL_INIT( FPU_CPU_NOVA ) ;
							/* CPU type:		*/
							/*   FPU_CPU_NOVA	*/
							/*   FPU_CPU_NOVA_4	*/
							/*   and Eclipses...	*/

#define	FPU_CLR_BUSY		DEV_CLR_BUSY( INT_FPU )	/*### more "glue" to eventually remove */
#define	FPU_SET_BUSY		DEV_SET_BUSY( INT_FPU )
#define	FPU_CLR_DONE		DEV_CLR_DONE( INT_FPU )	
#define	FPU_SET_DONE		DEV_SET_DONE( INT_FPU )
#define	FPU_CLR_INHIB		DEV_CLR_NOINT( INT_FPU )
#define	FPU_SET_INHIB		DEV_SET_NOINT( INT_FPU )
#define	FPU_CLR_PPM		/* <nothing> */
#define	FPU_SET_PPM		/* <nothing> */

#define	FPU_IS_INTR		(fpu_intr)

#define	FPU_UPDATE_INTR		DEV_UPDATE_INTR /* fpu_intr = 0 ; if ( fpu_done ) fpu_intr = (fpu_status & FPU_IOF) ? 0 : 1 */


	/*==============================================================*/
	/*			FPU global prototypes			*/
	/*==============================================================*/

GBL_DEF	void	fpu_load_sp	( FPU_reg * r, unsigned int loc		) ;
GBL_DEF	void	fpu_load_dp	( FPU_reg * r, unsigned int loc		) ;
GBL_DEF	void	fpu_store_sp	( FPU_reg * r, unsigned int loc		) ;
GBL_DEF	void	fpu_store_dp	( FPU_reg * r, unsigned int loc		) ;
GBL_DEF	int	fpu_add_sp	( FPU_reg * src, FPU_reg * dst		) ;
GBL_DEF	int	fpu_add_dp	( FPU_reg * src, FPU_reg * dst		) ;
GBL_DEF	int	fpu_sub_sp	( FPU_reg * src, FPU_reg * dst		) ;
GBL_DEF	int	fpu_sub_dp	( FPU_reg * src, FPU_reg * dst		) ;
GBL_DEF	int	fpu_mul_sp	( FPU_reg * src, FPU_reg * dst		) ;
GBL_DEF	int	fpu_mul_dp	( FPU_reg * src, FPU_reg * dst		) ;
GBL_DEF	int	fpu_div_sp	( FPU_reg * dvd, FPU_reg * dvs		) ;
GBL_DEF	int	fpu_div_dp	( FPU_reg * dvd, FPU_reg * dvs		) ;
GBL_DEF	int	fpu_normalize	( FPU_reg * reg				) ;
GBL_DEF	int	fpu_scale	( FPU_reg * reg, S_word ac		) ;
GBL_DEF	int	fpu_lfix	( FPU_reg * reg, L_word * value		) ;
GBL_DEF	int	fpu_fix		( FPU_reg * reg, S_word * value		) ;
GBL_DEF	int	fpu_integerize	( FPU_reg * reg				) ;
GBL_DEF	int	fpu_float	( FPU_reg * reg				) ;
GBL_DEF	int	fpu_compare	( FPU_reg * reg1, FPU_reg * reg2	) ;
GBL_DEF	int	fpu_halve	( FPU_reg * reg				) ;
GBL_DEF	S_word	fpu_set_status	( S_word statum				) ;
GBL_DEF	S_word	fpu_reg_status	( FPU_reg * r				) ;

GBL_DEF	int	fpu_reset	( void					) ;
GBL_DEF	int	fpu_term	( void					) ;
GBL_DEF	int	fpu_init	( void					) ;


GBL_DEF L_word	fpu1_instruction( S_word instr, S_word ac	) ;
GBL_DEF L_word	fpu2_instruction( S_word instr, S_word ac	) ;
GBL_DEF L_word	fpu3_instruction( S_word instr, S_word ac	) ;
GBL_DEF	int	fpu3_reset	( void				) ;
GBL_DEF int	fpu3_term	( void				) ;
GBL_DEF int	fpu3_init	( void				) ;

C_NAME_END


#endif	/*  _NOVA_FPU_H_  */


/************************************************************************/
/*                           end of NOVA_MAP.H                          */
/************************************************************************/
