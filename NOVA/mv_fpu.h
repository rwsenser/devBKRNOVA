/************************************************************************/
/*									*/
/*			       M V _ F P U . H				*/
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

#ifndef	_MV_FPU_H_

#define	_MV_FPU_H_


#ifdef	GETMEMxx				/*  <temporary until unified environment>  */

#define	FPU_GETMEM( x )		GETMEMxx( x )		/*  MV development  */
#define	FPU_SETMEM( x, y )	SETMEMxx( x, y )

#else

#define	FPU_GETMEM( x )		PMEM_READ( x )		/*  current production  */
#define	FPU_SETMEM( x, y )	PMEM_WRITE( x ) = y ;

#endif	// GETMEMxx


	/*--------------------------------------*/
	/*	      struct FPU_reg		*/
	/*--------------------------------------*/

typedef struct
	{
	L_word		dg_hi ;		/*  DG FPU packed value		*/
	L_word		dg_lo ;	
	int		u_sign ;	/*  DG unpacked value		*/
	int		u_exp ;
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

#define FPU_ERROR_BITS	(FPU_OVF | FPU_UNF | FPU_DVZ | FPU_MOF)


		/*--------------------------------------*/
		/*	   common FPU macro defs	*/
		/*--------------------------------------*/

#define	FPU_CLEAR_BITS( flags )		FPSR.status &= ~(flags) ;
#define	FPU_SET_BITS( flags )		FPSR.status |= flags ;
#define	FPU_ADD_BITS( flags )		FPSR.status |= flags ;
#define	FPU_FORCE_STATUS( x )		FPSR.status  = x ;

#define	FPU_SKIP_ANY_SET( p, flags )	if (  FPSR.status & flags           )  { INCREMENT_PC }
#define	FPU_SKIP_ANY_ZERO( p, flags )	if ( (FPSR.status & flags) != flags )  { INCREMENT_PC }
#define	FPU_SKIP_ALL_SET( p, flags )	if ( (FPSR.status & flags) == flags )  { INCREMENT_PC }
#define	FPU_SKIP_ALL_ZERO( p, flags)	if ( (FPSR.status & flags) == 0     )  { INCREMENT_PC }

#define	FPU_REG_STATUS( r )		fpu_reg_status( &r ) ;
#define	FPU_SET_STATUS( x )		fpu_set_status( (S_word) x ) ;
#define	FPU_GET_STATUS			fpu_get_status()

#define	FPU_CLEAR_REG( x )		{ x.dg_hi = x.dg_lo = 0 ; FPU_SET_STATUS( FPU_EQZ ) }
#define	FPU_TRUE_ZERO( r )		if ( (r.dg_lo == 0L) && ((r.dg_hi & MANTISSA_BITS) == 0L) ) { r.dg_lo = r.dg_hi = 0L ; FPU_SET_BITS( FPU_EQZ ) ; }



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
#define	EFPU_INV	FPU_DVZ		/*  (MV expanded Invalid Input	*/
#define	EFPU_MOF	FPU_MOF		/*  mantissa overflow		*/

#define	EFPU_TE		0x0400		/*  Trap Enable			*/
#define EFPU_INV	FPU_DVZ		/*  invalid argument		*/
#define	EFPU_Z		FPU_EQZ		/*  Equal to Zero		*/
#define	EFPU_N		FPU_LTZ		/*  Non-zero			*/

#define EFPU_RND	0x0080		/*  round flag			*/
#define	EFPU_RES	0x0040		/*  Resume microcode flag	*/
#define	EFPU_FPMOD	0x000F		/*  FPU implementation code	*/

#define EFPU_ERROR_BITS	(EFPU_OVF | EFPU_UNF | EFPU_DVZ | EFPU_MOF)


#define	EFPU_MODEL_120	010		/*  S/120 FPU			*/
#define	EFPU_MODEL_140	017		/*  S/140 FPU, firmware version	*/

#define MVFPU_INP	0x000F		/*  MV INP field		*/

#if	defined(_DOCUMENTATION_)
					/*  FPU version numbers:	*/
					/*				*/
			000		/*  S/200, C/300, S/230, C/330	*/
			001		/*  S/130, S/250 standard FPU	*/
			002		/*  S/250 optional FPU, C/350,	*/
					/*  M/600			*/
			003		/*  S/140 hardware FPU		*/
			004		/*  <reserved for future use>	*/
			005		/*  8660 SP, 8661 SP		*/
			006		/*  C/150, S/250 standard EAU	*/
			007		/*  MV				*/
			010		/*  S/120 firmware		*/
			013		/*  S/120 hardware		*/
			017		/*  S/140 firmware FPU		*/
					/*  [what is C/380 number?]	*/
#endif	/*  _DOCUMENTATION_  */


#define	EFPACS( x )	fpu_accs[ x ]	/*  Eclipse FPAC		*/


#define	FPU_LOAD_SP( r, l )	fpu_load_sp( &r, l ) ;		/*  (Note '&' helps detect errors)  */
#define	FPU_LOAD_DP( r, l )	fpu_load_dp( &r, l ) ;
#define	FPU_STORE_SP( r, l )	fpu_store_sp( &r, l ) ;
#define	FPU_STORE_DP( r, l )	fpu_store_dp( &r, l ) ;

#define	FPU_ROUND_DP_SP( s, d )	fpu_round_dp_sp( &s, &d ) ;


	/* (should the following be put in CPU.C?)  */


#define	EFPU_EXT_ADDRESS( i, d ) { d = ext_mem_ref( i ) ; /* INCREMENT_PC  */ }


#define	EFPU_EXT_LOAD_SP( x )	{				\
				EFPU_EXT_ADDRESS( srcAC, src )	\
				FPU_LOAD_SP( x, src ) ;		\
				}

#define	EFPU_LOAD_FPAC( x, loc ) fpu_load_dp( & x, loc ) ;	


#define	EFPU_EXT_LOAD_DP( x )	{					\
				EFPU_EXT_ADDRESS( (inst >> 13), src )	\
				FPU_LOAD_DP( x, src ) ;			\
				}


#define	EFPU_EXT_STORE_SP( x )	{				\
				EFPU_EXT_ADDRESS( srcAC, src )	\
				FPU_STORE_SP( x, src ) ;	\
				}


#define	EFPU_STORE_FPAC( x, loc) FPU_STORE_DP( x, loc ) ;


#define	EFPU_EXT_STORE_DP( x )	{				\
				EFPU_EXT_ADDRESS( srcAC, src )	\
				FPU_STORE_DP( x, src ) ;	\
				}

		/*  (should be in CPU.C)  */

#define	EFPU_EXT_STORE_LW( h, l ) {					\
				EFPU_EXT_ADDRESS( dstAC, src )		\
				FPU_SETMEM( (src  ), (S_word) (h) ) ;	\
				FPU_SETMEM( (src+1), (S_word) (l) ) ;	\
				}

		/*  (should be in CPU.C)  */

#define	EFPU_EXT_LOAD_LW( h, l ) {				\
				EFPU_EXT_ADDRESS( dstAC, src )	\
				h = FPU_GETMEM( (src  ) ) ;	\
				l = FPU_GETMEM( (src+1) ) ;	\
				}


	/*  S/C/100/200/130/140/280[/380?] all use deferred fault handler;
	 *  M/600, S/120, Desktop Generation (microBird chipset) use
	 *  immediate fault handling
	 *
	 *  (pre- and post- checking evolved from painful testing with various
	 *   DG diagnostics; undocumented behaviour and trial and error...)
	 */

	/*  $$$ optimize these PRE/POST checks with combined CPU bits  */

#define	FPU_PC_MASK		((CPU_IS_ANY_MV)? 0x7FFFFFFFL : mem_mask)

#define	EFPU_PRE_CHECK		if ( CPU_IS_ECLIPSE_S120 || CPU_IS_ANY_MV ) { fpu_tmp_pc = (FPSR.status & FPU_ANY)? FPSR.fppc : (PC - 1) & 0x7FFF ; } else { fpu_tmp_pc = lastPC & 0x7FFF ; EFPU_TRAP_CHECK }
#define	EFPU_POST_CHECK		{ if (!CPU_IS_ANY_MV) FPSR.fppc = fpu_tmp_pc ; if ( CPU_IS_ECLIPSE_S120 ) EFPU_TRAP_CHECK if (FPU_FaultPending) goto fpu_fault ; }


	/*  (these should be just FPU_xxx, eh?)  */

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

#define FPU_ERROR(flag)		fpu_error(FPU_##flag) ;


/*  make EFPU_TRUE_ZERO part of the 'fpu_reg_status' routine sometime?  */
/*  (nah, DG has different rules for different machines...)  */

#define	EFPU_TRAP_CHECK		{ if ((FPSR.status & FPU_ANY) && (FPSR.status & EFPU_TE)) goto fpu_fault ; }

				/*  WARNING: assumes our "model" FPU status and Eclipse status match
				 *	     bit for bit but model number is invariant
				 */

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
#define	NFPU_CLEAR	0x0707		/*  status word clear mask	*/


#define	NFPU_GET_NSTATUS	(FPSR.status & NFPU_MASK)
#define	NFPU_SET_NSTATUS( x )	fpu_set_status( x ) ; NFPU_UPDATE_DONE


#undef	GBL_DEF
#undef	GBL_INIT


#ifdef	_MV_FPU_C_

#define	GBL_DEF		PUBLIC		/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _FPU_C_  */


C_NAME_BEGIN

	/*==============================================================*/
	/*			FPU global variables			*/
	/*==============================================================*/

extern	Dev_def	fpu1_dev ;		/*  Nova-type FPU1 device table	*/
extern	Dev_def	fpu2_dev ;		/*  Nova-type FPU2 device table	*/
extern	Dev_def	fpu3_dev ;		/*  Nova-type FPU3 device table	*/


typedef struct
	{
	S_word	status ;		/*  FPU status			*/
#ifdef	TARGET_MV
	S_word	status2 ;		/*  FPU status word 2 (MV)	*/
	L_word	fppc ;			/*  FPU program counter		*/
#else
	S_word	fppc ;
#endif	// TARGET_MV
	}   FPSR_type;

GBL_DEF FPSR_type FPSR		GBL_INIT( { 0 } );

GBL_DEF Boolean	FPU_FaultPending GBL_INIT( FALSE );

#if 0	//$$$
GBL_DEF	S_word	fpu_status	GBL_INIT( 0 ) ;
					/*  FPU status			*/
GBL_DEF S_word	fpu_status2	GBL_INIT( 0 );
					/*  FPU status word 2 (MV)	*/

GBL_DEF	L_word	fpu_pc ;		/*  FPU program counter		*/
					/*  (must be 32-bit register)	*/
#endif	//$$$
GBL_DEF	FPU_reg	fpu_accs[4] ;		/*  FPU registers:		*/
					/*	Eclipse & MV: 4		*/
					/*	Nova:	      2		*/

					/*------------------------------*/
					/*	    Eclipse only	*/
					/*------------------------------*/
GBL_DEF	int	fpu_acc_cnt	GBL_INIT(  4 ) ;/* assume Eclipse	*/
GBL_DEF	FPU_reg	fpu_tmp ;			/* temporary FPU reg	*/
GBL_DEF	uint32	fpu_model	GBL_INIT( -1 ) ;
					/*  Eclipse FPU model/rev #	*/
					/*  (masked with EFPU_FPMOD later)*/
					/*  (-1 means not yet init'ed)	*/
					/*  (not used for Nova)		*/

GBL_DEF	L_word	fpu_tmp_pc	GBL_INIT(      0 ) ;
GBL_DEF	int	fpu_return	GBL_INIT( RET_OK ) ;	/*  default return	*/
							/*  status code	code	*/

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
GBL_DEF	int	fpu_round_dp_sp	( FPU_reg * src, FPU_reg * dst		) ;
GBL_DEF	S_word	fpu_get_status	( void					) ;
GBL_DEF	S_word	fpu_reg_status	( FPU_reg * r				) ;
GBL_DEF void	fpu_error	( unsigned flag				) ;

GBL_DEF	int	fpu_reset	( void					) ;
GBL_DEF	int	fpu_term	( void					) ;
GBL_DEF	int	fpu_init	( void					) ;

#ifdef	TARGET_MV
GBL_DEF	void	mvfpu_load_status( unsigned address			) ;
GBL_DEF	void	mvfpu_store_status( unsigned address			) ;
#endif	// TARGET_MV

C_NAME_END


#endif	/*  _MV_FPU_H_  */


/************************************************************************/
/*				end of MV_FPU.H				*/
/************************************************************************/
