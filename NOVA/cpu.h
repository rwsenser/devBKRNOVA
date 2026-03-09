/************************************************************************/
/*									*/
/*				  C P U . H				*/
/*									*/
/************************************************************************/
/*									*/
/*		     Copyright (C) 1985-2006  SimuLogics		*/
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


#ifndef	_CPU_H_

#define	TARGET_MV	1		//###


#define	_CPU_H_

#include "cpuio.h"

	/*------------------------------------------------------*/
	/*	     common I/O instructions for all CPUs	*/
	/*------------------------------------------------------*/

#define	HALT		063077
#define	INTA		061477
#define	INTDS		060277
#define	INTEN		060177
#define	IORST		062677
#define	MSKO		062077
#define	READS		060477


	/*------------------------------------------------------*/
        /*		       Nova instructions		*/
	/*------------------------------------------------------*/

#define	N_UMUL		0073301			/*  Nova unsigned MUL	*/
#define	N_UDIV		0073101			/*  Nova unsigned DIV	*/


	/*------------------------------------------------------*/
        /*		    Nova 3 & 4 instructions		*/
	/*------------------------------------------------------*/

#define	PSHA		0061401			/*  Nova 4 extensions	*/
#define	POPA		0061601
#define	SAV		0062401
#define	RET		0062601
#define	LDB		0060401
#define	STB		0062001
#define	MTSP		0061001
#define	MTFP		0060001
#define	MFSP		0061201
#define	MFFP		0060201
#define	TRAP		0100010

#define	N_SMUL		0077201			/*  Nova 4 signed MUL	*/
#define	N_SDIV		0077001			/*  Nova 4 signed DIV	*/

#define	PSHN		00?????			/*  secret Nova 4 push	*/
						/*  ac with stack limit	*/
#define	SAVN		00?????			/*  secret Nova 4 save	*/
						/*  block with stack	*/
#define	SVC		0127510			/*  Eclipse/Nova 3-4	*/
#define	SCL		0103510			/*  Eclipse/Nova 3-4	*/


	/*------------------------------------------------------*/
        /*		      Eclipse instructions		*/
	/*------------------------------------------------------*/

#define	VCT		0061777			/*  Eclipse VCT		*/
#define	XCT		0123370			/*  XCT 0		*/


	/*------------------------------------------------------*/
        /*		   Eclipse + MV instructions		*/
	/*------------------------------------------------------*/

#define NCLID		064077			/*  0x683F	*/


	/*------------------------------------------------------*/
        /*		     cpu configuration flags		*/
	/*------------------------------------------------------*/

#define	_CPU_NOVA_		0x00000001	/*  Nova		*/
#define	_CPU_NOVA_3_		0x00000002	/*  Nova 3		*/
#define	_CPU_NOVA_4_		0x00000004	/*  Nova 4		*/
#define	_CPU_microNOVA_		0x00000008	/*  microNova		*/

#define _CPU_BYTRONIX_		0x00000010	/*  Bytronix extensions?*/
#define	_CPU_ROLM_160X_		0x00000020	/*  ROLM 160x (original)*/
#define	_CPU_ROLM_166X_		0x00000040	/*  ROLM 166x (enhanced)*/

#define	_CPU_64KW_		0x00000100	/*  support 64KW memory	*/
						/*  Boolean 'mem64KW'	*/
/*
#define	_CPU_ECLIPSE_300_	?support original Eclipse map someday?
#define	_CPU_ECLIPSE_330_	(why?)
major types:
	old S/200 - C/300
	S/230 - C/330
	S/130 [with and without WCS]
	S/140/280/380
	S/120/Desktop Generation
 */
#define	_CPU_ECLIPSE_120_	0x00001000	/*  Eclipse S/120	*/
						/*  (includes Desktop Generation?)  */
#define	_CPU_ECLIPSE_130_	0x00002000	/*  Eclipse S/130	*/
#define	_CPU_ECLIPSE_150_	0x00002000	/*  Eclipse C/150 <temporary Q & D fix 'til reintegrated with reNOVAte> */
#define	_CPU_ECLIPSE_140_	0x00004000	/*  Eclipse S/140	*/
#define	_CPU_ECLIPSE_280_	0x00008000	/*  Eclipse S/280	*/
						/*  (not yet used)	*/
#define	_CPU_ECLIPSE_380_	0x00010000	/*  Eclipse C/380	*/
						/*  (not yet used)	*/
#define _CPU_MV_		0x00020000	/*  MV of some type	*/

#define	_CPU_MODEL_MASK_	(_CPU_NOVA_ | _CPU_NOVA_3_ | _CPU_NOVA_4_ | _CPU_microNOVA_ | _CPU_64KW_ | _CPU_ECLIPSE_120_ | _CPU_ECLIPSE_140_ | _CPU_ECLIPSE_280_ | _CPU_ECLIPSE_380_ | _CPU_MV_)


#define	_CPU_FPU_PRETRAP_
#define	_CPU_BIG_MAP_
#define	_CPU_TRAP_UNIMP_
#define	_CPU_BREAK_UNIMP_
#define	_CPU_CIS_		0x00100000	/*  character inst's?	*/
#define	_CPU_EIS_		0x00200000	/*  commercial inst's?	*/
#define _CPU_IIS_		0x00400000	/*  MV intrinsic insts	*/
#define _CPU_GIS_		0x00800000	/*  MV graphic insts	*/
#define	_CPU_WCS_		0x01000000	/*  S/130 WCS inst's?	*/
#define	_CPU_AUTOINDEX_		0x02000000	/*  support autoindex	*/
#define	_CPU_HAWK_		0x04000000	/*  support Hawk stuff?	*/
#define	_CPU_MAPPED_		0x08000000	/*  mapped system?	*/

#define	_CPU_MICROBUS_		0x10000000	/*  microbus		*/
#define	_CPU_OS_		0x20000000	/*  OS emulation	*/


#define	CPU_SET_CPU( x )	cpu_cpu = (cpu_cpu & ~(_CPU_MODEL_MASK_)) | x ;
#define	CPU_SET_BITS( x )	cpu_cpu = (cpu_cpu | (x)) ;
#define	CPU_CLEAR_BITS( x )	cpu_cpu = (cpu_cpu & ~(x)) ;

#define	CPU_IS_NOVA		(cpu_cpu & _CPU_NOVA_)
#define	CPU_IS_NOVA_3		(cpu_cpu & _CPU_NOVA_3_)
#define	CPU_IS_NOVA_4		(cpu_cpu & _CPU_NOVA_4_)
#define	CPU_IS_NOVA_3_OR_4	(cpu_cpu & (_CPU_NOVA_3_ | _CPU_NOVA_4_))
#define	CPU_IS_microNOVA	(cpu_cpu & _CPU_microNOVA_)
#define	CPU_IS_ANY_NOVA		(cpu_cpu & (_CPU_NOVA_ | _CPU_NOVA_3_ | _CPU_NOVA_4_|_CPU_microNOVA_))

#define	CPU_IS_ANY_ECLIPSE	(cpu_cpu & (_CPU_ECLIPSE_120_ | _CPU_ECLIPSE_130_ | _CPU_ECLIPSE_140_ | _CPU_ECLIPSE_280_ | _CPU_ECLIPSE_380_ | _CPU_MV_))
#define	CPU_IS_ECLIPSE_S120	(cpu_cpu & _CPU_ECLIPSE_120_)
#define	CPU_IS_ECLIPSE_S130	(cpu_cpu & _CPU_ECLIPSE_130_)
#define	CPU_IS_ECLIPSE_S150	(cpu_cpu & _CPU_ECLIPSE_130_)	/* <temporary Q & D fix 'til reintegrated with reNOVAte> */
#define	CPU_IS_ECLIPSE_S140	(cpu_cpu & _CPU_ECLIPSE_140_)
#define	CPU_IS_ECLIPSE_S280	(cpu_cpu & _CPU_ECLIPSE_280_)
#define	CPU_IS_ECLIPSE_S380	(cpu_cpu & _CPU_ECLIPSE_380_)

#define	CPU_IS_ECLIPSE_S130_C150	(cpu_cpu & (_CPU_ECLIPSE_130_ | _CPU_ECLIPSE_150_))
#define	CPU_IS_ECLIPSE_S280_C380	(cpu_cpu & (_CPU_ECLIPSE_280_ | _CPU_ECLIPSE_380_))
#define	CPU_IS_ECLIPSE_S140_S280_C380	(cpu_cpu & (_CPU_ECLIPSE_280_ | _CPU_ECLIPSE_380_ | CPU_IS_ECLIPSE_S140))

#define	CPU_IS_ANY_MV		(cpu_cpu & _CPU_MV_)

#define	CPU_IS_MAPPED		(cpu_cpu & _CPU_MAPPED_)
#define	CPU_IS_OS_MODE		(cpu_cpu & _CPU_OS_)
#define	CPU_IS_AUTOINDEX	(cpu_cpu & _CPU_AUTOINDEX_)
#define	CPU_IS_64KW		(cpu_cpu & _CPU_64KW_)
#define	CPU_HAWK_SUPPORT	(cpu_cpu & _CPU_HAWK_)
#define	CPU_CIS_SUPPORT		(cpu_cpu & _CPU_CIS_)
#define	CPU_EIS_SUPPORT		(cpu_cpu & _CPU_EIS_)
#define CPU_IIS_SUPPORT		(cpu_cpu & _CPU_IIS_)
#define CPU_GIS_SUPPORT		(cpu_cpu & _CPU_GIS_)

#define	AC0			AC(0)
#define	AC1			AC(1)
#define	AC2			AC(2)
#define	AC3			AC(3)

#define	INDIRECT_BIT( x )	x & 0x8000

#define SET_CARRY(x)	(carry = (x))
#define IF_CARRY	if (carry)
#define IF_NCARRY	if (!carry)
#define SET_CARRY16(x)	(carry =  (x) & 0x10000)
#define SET_NCARRY16(x)	(carry = ~(x) & 0x10000)

#define CARRY_VALUE(x,y) (carry ? (x) : (y))

#define HW_MASK		0xFFFF0000
#define LW_MASK		0x0000FFFF
#define MSB16		0x00008000
#define MSB32		0x80000000



#define	NEW_SET_CARRY16( x )	SET_CARRY16( x )

#define	NEW_CARRY_VALUE( x, y )	CARRY_VALUE( x, y )

#define NEW_SET_CARRY	(carry = 0x10000)
#define NEW_CLEAR_CARRY	(carry = 0)


/*  $$$  Chris - conditional header code -  */

#ifdef TARGET_MV	/*   arbitrary MV-only target	*/

			/*------------------------------*/
			/*          MV definitions	*/
			/*------------------------------*/

#if	defined(WIN32) || defined(_WIN32)

typedef __int64		int64;

#else

typedef	long long	int64 ;

#endif

typedef unsigned	MVREG32;

/*
**  32 bit MV/Eclipse definitions
*/

/*
** Define the machine context.
*/

#define	MASK_AC( x )		((x) & 0xFFFFFFFF)
#define	MASK_MEM( x )		((x) & 0x7FFFFFFF)

#define PROBE_WRITE(x,y)
#define PROBE_READ(x,y)


/*
**  Define the macros used to access the machine context.
**
**  NOTE: The machine context is never accessed directly!
*/


#define	PMEM_READ_VALID( x )	(1)	/*  PMEM read reference valid?	*/
#define	PMEM_WRITE_VALID( x )	(1)	/*  PMEM write reference valid?	*/
#define	DMEM_READ_VALID( x )	(1)	/*  DMEM read reference valid?	*/
#define	DMEM_WRITE_VALID( x )	(1)	/*  DMEM write reference valid?	*/

//#define PMEM_READ RD_PMEM
//#define PMEM_WRITE WR_PMEM

#define MEM(x,y)	mem[ATU_MAP(y,(x))]
#define MEM_READ(x)	MEM((x),ATU_DATA_RD)
#define MEM_WRITE(x)	MEM((x),ATU_DATA_WR)

#define AC(x)		((S_word) accs[x])
#define SET_AC(x,y)	(accs[x] = SEXT(y))

#define WAC(x)		accs[x]
#define SET_WAC(x,y)	(accs[x] = (y))

#define SEXT(x)		((int)(S_int)(x))
#define SEXT64(x)	((int64)(int)(x))

/* $$$ */
#define SP		GETMEM16(PZ_REF(PZ_SP))
#define SET_SP(x)	SETMEM16(PZ_REF(PZ_SP),(x))

#define FP		GETMEM16(PZ_REF(PZ_FP))
#define SET_FP(x)	SETMEM16(PZ_REF(PZ_FP),(x))

#define SL		GETMEM16(PZ_REF(PZ_SL))
#define SET_SL(x)	SETMEM16(PZ_REF(PZ_SL),(x))

#define GETMEM32(x)	(((MEM_READ(x)) << 16) | MEM_READ(EA+1))
#define SETMEM32(x,y)	{MEM_WRITE(x) = (S_word) ((y) >> 16) ; MEM_WRITE(EA+1) = (S_word) (y) ; }

#define GETMEM16(x)	(MEM_READ(x))
#define SETMEM16(x,y)	(MEM_WRITE(x) = (S_word) (y))

#define MVEA16(x)	(((x) & addrMask_EA16) | EA_CURRENT_RING)

#define GETMEM(x)	GETMEM16(MVEA16(x))
#define SETMEM(x,y)	SETMEM16(MVEA16(x), (y))

/*#define GETBYTE(x,y)	{ EA=(x); (y) = GETMEM16(EA>>1); (y) = (EA & 1) ? (y) & 0xFF : (y) >> 8; }
*/
#define GETBYTE32(x)	getByte(x)
#define SETBYTE32(x,y)	{ register MVREG32 tmpEA=(x); SETMEM16((tmpEA) >> 1, (tmpEA & 1) ? (GETMEM16(tmpEA >> 1) & 0xFF00) | (y) : (GETMEM16(tmpEA >> 1) & 0x00FF) | ((y) << 8)); }

#define EA_DISP15(x)	EAdisp15(x)
#define EA_DISP16(x)	EAdisp16(x)
#define EA_DISP31(x)	EAdisp31(x)
#define EA_DISP32(x)	EAdisp32(x)
#define EA_INDIRECT(x)	EAindirect(x)

/*
**  Page zero definitions
*/

#define PZ_IntLevel	000
#define PZ_IOhandler	001
#define PZ_IOreturn	002
#define PZ_VecSP	004
#define PZ_CurrentMask	005
#define PZ_VecSLimit	006
#define PZ_VecFault	007
#define PZ_Breakpoint	010
#define PZ_WXOP		012
#define PZ_WStackFault	014
#define PZ_UIT		015
#define PZ_WFP		020
#define PZ_WSP		022
#define PZ_WSL		024
#define PZ_WSB		026
#define PZ_PageFault	030
#define PZ_ContextBlock	032
#define PZ_WGP		034
#define PZ_ProtectFault	036
#define PZ_FixedFault	037
#define PZ_SP		040
#define PZ_FP		041
#define PZ_SL		042
#define PZ_StackFault	043
#define PZ_XOP0		044
#define PZ_FPfault	045
#define PZ_DecimalFault	046
#define PZ_DERRhandler	047

#define PZ_REF(x)	(EA_CURRENT_RING | (x))

#else
			/*------------------------------*/
			/* Nova and Eclipse definitions	*/
			/*------------------------------*/
/*
**  Define the macros used to access the machine context.
**
**  NOTE: The machine context is never accessed directly!
*/

//#define	PMEM_READ( x )	(S_word) *(S_word *)(((mmpu_t=mmpu_prd[ ((x) >> 10) ])? mmpu_t : mmpu_prd_violation(x)) + ((x) & 01777))
//#define	PMEM_WRITE( x )	(S_word) *(S_word *)(((mmpu_t=mmpu_pwr[ ((x) >> 10) ])? mmpu_t : mmpu_pwr_violation(x)) + ((x) & 01777))

#define GETMEM16(x)	PMEM_READ(x)

#define	PMEM_READ_VALID( x )	(mmpu_prd[ ((x) >> 10) ] != NULL)	/*  PMEM read reference valid?	*/
#define	PMEM_WRITE_VALID( x )	(mmpu_pwr[ ((x) >> 10) ] != NULL)	/*  PMEM write reference valid?	*/
#define	DMEM_READ_VALID( x )	(mmpu_drd[ ((x) >> 10) ] != NULL)	/*  DMEM read reference valid?	*/
#define	DMEM_WRITE_VALID( x )	(mmpu_dwr[ ((x) >> 10) ] != NULL)	/*  DMEM write reference valid?	*/

#define	MASK_AC( x )		((x) & 0xFFFF)
#define	MASK_MEM( x )		((x) & 0x7FFF)

#define AC(x)		accs[x]
#define SET_AC(x,y)	(accs[x] = ((y) & 0xFFFF))

//#define PC		pc
//#define SET_PC(x)	(pc = (x) & mem_mask)

#define FETCH(x)	((x) = PMEM_READ(pc), SKIP )

#define SP		sp
#define SET_SP(x)	(sp = (x) & mem_mask /* for 64KW Novas */)

#define FP		fp
#define SET_FP(x)	(fp = (x) & mem_mask /* for 64KW Novas */)


/*
**  Various 16/32 bit compatibiity macros.
*/

#define SET_WPC(x)	SET_PC(x)
#define SET_WAC(x,y)	SET_AC(x,y)
#define WAC(x)		AC(x)

#endif	/*  _CPU_MV_  */

/*  Helper routines  */

#define GETBYTExx(x)	CPU_GETBYTExx(x)
#define SETBYTExx(x,y)	CPU_SETBYTExx(x,y)
#define GETMEMxx(x)	CPU_GETMEMxx(x)
#define SETMEMxx(x,y)	CPU_SETMEMxx(x,y)
#define EA_CURRENT_RING	CPU_EA_CURRENT_RING()
#define INST_BP_MASK	CPU_INST_BP_MASK()
#define lastPC		CPU_lastPC()
#define PC		CPU_PC()
#define SET_PC(x)	CPU_SET_PC(x)
#define SET_WPC(x)	CPU_SET_WPC(x)
#define SKIP		CPU_SKIP()
#define WFP		CPU_WFP()
#define WSP		CPU_WSP()

#define	INCREMENT_PC	SKIP;

#define EIS_FAULT_SETUP		EIS_FaultSetup();
#define EIS_FAULT_SETUP_T2	EIS_FaultSetupT2(SI,DI,J);
#define EIS_FAULT_END(code,sp)	EIS_Fault(code,sp);
#define EIS_FAULT(code)		{ EIS_FAULT_END(code, EIS_FaultSetup()) }

/*  $$$  */



#undef	GBL_DEF
#undef	GBL_INIT


#ifdef	_CPU_C_

#define	GBL_DEF		PUBLIC		/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _CPU_C_  */


	/*==============================================================*/
	/*			  CPU global variables			*/
	/*==============================================================*/

/*
**  CPU context for external routines
*/

GBL_DEF struct {
	unsigned ac0;
	unsigned ac1;
	unsigned ac2;
	unsigned ac3;
	unsigned pc;
	Boolean  carry;
#if defined(TARGET_MV)
	unsigned wsp;
	unsigned wfp;
	unsigned wsb;
	unsigned wsl;
	unsigned psr;
	Boolean  ATUenabled;
	int	 TLBsize;
#endif
} CPUstate;


			/*  Nova CPU definition  */

GBL_DEF	int	mem_size	GBL_INIT(  32768 ) ;	/*  main memory # words	*/
GBL_DEF	S_word *mem		GBL_INIT(   NULL ) ;	/*  main memory ptr	*/
#if defined(TARGET_MV)
GBL_DEF Byte *memRef		GBL_INIT(   NULL ) ;	/*  memory ref. bits	*/
GBL_DEF Byte *memMod		GBL_INIT(   NULL ) ;	/*  memory write bits	*/
#endif  /*  TARGET_MV  */
GBL_DEF	unsigned mem_mask	GBL_INIT( 077777 ) ;	/*  memory mask:	*/
							/*  (0077777 = 32KW,	*/
							/*   0177777 = 64KW,	*/
							/*   changed by I/O if	*/
							/*   Fairchild 9445,or	*/
							/*   NIOP in Point 4,	*/
							/*   Keronix, Bytronix;	*/
/*
**  These masks are used to mask address bits in various architecture specific
**  manners.  For the most part, Eclipse and Nova masks are 077777 (32KW), unless
**  64KW support is present, in which case the masks are 177777 (64KW).
**  For the MV, these masks may take on a wondrous variety of values.
*/

GBL_DEF unsigned addrMask_DCH	GBL_INIT( 0 );		/*  DCH address bits	*/
GBL_DEF unsigned addrMask_EA16	GBL_INIT( 0 );		/*  16 bit EA bits	*/
GBL_DEF unsigned addrMask_PC	GBL_INIT( 0 );		/*  valid PC bits	*/

							/*   fixed if Nova)	*/
GBL_DEF	int	autoIndexTop	GBL_INIT(   040 ) ;	/*  040 if supported,	*/
							/*  000 if not supported*/
							/*  (i.e. Eclipse)	*/
GBL_DEF	unsigned accs[ 4 ]	GBL_INIT( {0}) ;
GBL_DEF	unsigned carry		GBL_INIT(  0 ) ;/*  0 = zero carry, 0200000 = one carry  */
GBL_DEF	unsigned sp		GBL_INIT(  0 );
GBL_DEF	unsigned fp		GBL_INIT(  0 );

GBL_DEF	int	switchRegister	GBL_INIT(  0 ) ;
GBL_DEF	int	cpuID		GBL_INIT(  0 ) ;	/*  Eclipse only 	*/


#if defined(TARGET_MV)					/*  MV-only code	*/

GBL_DEF	unsigned modelNumber	GBL_INIT(  0 ) ;	/* 16 bit model number */
GBL_DEF	unsigned microcodeRev	GBL_INIT(  0 ) ;	/* 8 bit microcode revision */

#endif	/*  TARGET_MV  */


GBL_DEF	int	ioIntMask	GBL_INIT(  0 ) ;	/*  <this stuff is not	*/
GBL_DEF	VOID *	ioTable[ 64 ]	GBL_INIT(  { NULL } ) ;	/*   used yet...>	*/
GBL_DEF	int	ioBusy		GBL_INIT(  0 ) ;
GBL_DEF	int	ioDone		GBL_INIT(  0 ) ;
GBL_DEF	int	ioIntrp		GBL_INIT(  0 ) ;

GBL_DEF	int	nonExistant	GBL_INIT(  0 ) ;	/*  = 0 for 16-bit bus, = 0xFFFF for microBus  */

GBL_DEF	int	lastINTA	GBL_INIT( -1 ) ;	/*  for debugging  */
GBL_DEF	int	lastMSKO	GBL_INIT( -1 ) ;
GBL_DEF	int	nullINTA	GBL_INIT(  0 ) ;	/*  device code returned*/
							/*  if no intr in INTA	*/
							/*  (MicroNova    = -1,	*/
							/*   MicroEclipse =  0,	*/
							/*   Nova	  =  0,	*/
							/*   others       =  ?)	*/
GBL_DEF	int	ion_defer	GBL_INIT( INT_NO_ION_PENDING | INT_NO_ION_MAP_DEFER ) ;
							/*  interrupt defer flag*/
							/*  (mod'ed by MAP)	*/


GBL_DEF	int	swr		GBL_INIT(  0 ) ;	/*  switch register	*/
GBL_DEF	int	pmask		GBL_INIT(  0 ) ;	/*  device priority mask*/
GBL_DEF	int	indirect_max	GBL_INIT( 14 ) ;	/*  max indirect refs	*/
							/*  (set for Nova 4/X)	*/

GBL_DEF	int	cpu_cpu		GBL_INIT(  (_CPU_NOVA_ | _CPU_AUTOINDEX_) ) ;
							/*  cpu configuration	*/
							/*  flags		*/
GBL_DEF	S_word	inst		GBL_INIT(  0 ) ;	/*  (make this 'int'?)	*/
GBL_DEF	S_word	xct_inst	GBL_INIT(  0 ) ;	/*  Eclipse XCT inst	*/
							/*  outstanding		*/

							/*----------------------*/
							/*    emulator stuff	*/
							/*----------------------*/

GBL_DEF	Boolean	rdos_mode	GBL_INIT( FALSE ) ;	/*  emulating RDOS (or	*/
							/*  AOS) system calls?	*/
							/*  (Eclipse only?)	*/
GBL_DEF	L_word	insts_mill	GBL_INIT( 0L ) ;	/*  est. insts/milli's	*/
GBL_DEF	clock_t	clock_start	GBL_INIT( 0  ) ;	/*  start and stop	*/
GBL_DEF	clock_t	clock_stop	GBL_INIT( 0  ) ;	/*	clock times	*/
extern	Dev_def	cpu_dev ;				/*  CPU device def	*/
GBL_DEF	Boolean	cpu_trace	GBL_INIT( FALSE ) ;	/*  trace CPU execution?*/
GBL_DEF	unsigned EA		GBL_INIT( 0 ) ;		/*  global variable	*/


/*
**  This variable is a magic number.  It indicates the current iteration of the
**  execution of "emulate".
**
**  The only defined operation on this value is to compare it with a saved copy of
**  itself.  If the values match, the saved iteration of emulate is still active.
**
**  Currently it is odd if emulate() is running, else it is even (since it is
**  incremented upon emulate() entry and incremented again upon exit).
*/

GBL_DEF long emulateMagic	GBL_INIT( 0 ) ;		

							/* instruction throttle	*/
GBL_DEF	int	instAvgTime	GBL_INIT( 0 ) ;		/*   0 = no throttling	*/
							/*  >0 = # ticks avg	*/
							/*  <0 = # ticks between*/
							/*  (could be private)	*/
/*
**  An issue was found running AOS/VS CONTEST where the Commercial Test
** would fail. 
**
**  The problem was caused by passing malformed values to the LSN instruction.  For
**  example, this value is passed:
**
**  Type byte: 44
**  Type 1 (unpacked, leading sign)
**  Bytes: B1<NUL>%<FF> (42 31 00 25 FF)
**
**  When eMV validates this value, it generates a decimal fault 7 because of the
**  illegal digits.  It appears that the CONTEST test assumes that the invalid digits
**  will not be tested once a legal, non-zero digit is scanned.
**
**  The following flag will be set during a [W]LSN instruction if the CPU VC variable
**  "secretCONTESTfix" is set.
**
**  This flag tells the CIS code to emulate the CONTEST expected behavior.
*/

GBL_DEF Boolean	CPU_secretCONTESTfix	GBL_INIT (FALSE);
GBL_DEF Boolean	CPU_secretDUARTfix	GBL_INIT (FALSE);




C_NAME_END



	/*--------------------------------------------------------------*/
	/*			memory map subsystem			*/
	/*--------------------------------------------------------------*/

		/*----------------------------------------------*/
		/*		 MMPU page attributes		*/
		/*----------------------------------------------*/

#define	MMPU_A_RP		0x80000000		/*  read protected		*/
							/*  (unused by DG)		*/
#define	MMPU_A_WP		0x40000000		/*  write protected		*/
#define	MMPU_A_VP		0x20000000		/*  validity protected		*/
#define	MMPU_A_EP		0x10000000		/*  execute protected		*/
							/*  (unused by DG)		*/

		/*----------------------------------------------*/
		/*		   MMPU violations		*/
		/*----------------------------------------------*/
							/*--------  protection  --------*/
#define	MMPU_S_READ		0x00000001		/*  read protect		*/
#define	MMPU_S_WRITE		0x00000002		/*  write protect		*/
#define	MMPU_S_VALIDITY		0x00000004		/*  validity protect		*/
#define	MMPU_S_EXECUTE		0x00000008		/*  execute protect (DG unused)	*/
#define	MMPU_S_INDIRECT		0x00000010		/*  indirect protect		*/
#define	MMPU_S_AUTOINDEX	0x00000020		/*  autoindex protect		*/
#define	MMPU_S_IO		0x00000040		/*  I/O access protect		*/
#define	MMPU_S_DREAD		0x00000080		/*  DCH read violation		*/
#define	MMPU_S_DWRITE		0x00000100		/*  DCH write violation		*/
#define	MMPU_S_ECLIPSE		0x00000200		/*  16-bit Eclipse instruction	*/
#define	MMPU_S_MV		0x00000400		/*  32-bit MV instruction	*/

							/*--------  violations	--------*/
#define	MMPU_V_READ		0x00001000		/*  read       violation	*/
#define	MMPU_V_WRITE		0x00002000		/*  write      violation	*/
#define	MMPU_V_DREAD		0x00004000		/*  DCH read   violation	*/
#define	MMPU_V_DWRITE		0x00008000		/*  DCH write  violation	*/
#define	MMPU_V_VALIDITY		0x00010000		/*  validity   violation	*/
#define	MMPU_V_EXECUTE		0x00020000		/*  execute    violation	*/
#define	MMPU_V_INDIRECT		0x00040000		/*  indirect   violation	*/
#define	MMPU_V_AUTOINDEX	0x00080000		/*  autoindex  violation	*/
#define	MMPU_V_IO		0x00100000		/*  I/O access violation	*/
#define	MMPU_V_ECLIPSE		0x00200000		/*  16-bit Eclipse violation	*/
							/*  (not yet used)		*/
#define	MMPU_V_MV		0x00400000		/*  32-bit MV  violation	*/
							/*  (not yet used)		*/

							/*-----------   flags   --------*/
#define	MMPU_S_INT_IN_USER	0x02000000		/*  interrupt was in user mode	*/
#define	MMPU_S_LEF		0x04000000		/*  LEF mode			*/

#define	MMPU_V_SVC		0x08000000		/*  SVC (Nova 840?)		*/



#define	MMPU_V_MASK	(MMPU_V_READ | MMPU_V_WRITE | MMPU_V_DREAD | MMPU_V_DWRITE | MMPU_V_VALIDITY | MMPU_V_EXECUTE | MMPU_V_INDIRECT | MMPU_V_AUTOINDEX | MMPU_V_IO | MMPU_V_ECLIPSE | MMPU_V_MV)

#define	MMPU_PHYS_MASK	1023				/*  intra-page mask		*/
#define	MMPU_PHYS_SHIFT	  10				/*  # bits for page shifts	*/

#define	MMPU_DCH_OFFSET	   5				/*  first DCH map offset in map table	*/

#define	MMPU_NON_READ	 mmpu_mem_size			/*  non-existant memory  read page	*/
#define	MMPU_NON_WRITE	(mmpu_mem_size+1)		/*  non-existant memory write page	*/


GBL_DEF	int	mmpu_status		GBL_INIT( 0 ) ;	/*  current map meta-status		*/

GBL_DEF	int	mmpu_maps[ 10 ][ 64 ]	GBL_INIT( {0} ) ;/*  real map info			*/
								/*  (0-4 = program maps,		*/
								/*   5-9 = DCH maps)			*/

GBL_DEF	int	mmpu_pnum_max		GBL_INIT( 2 ) ;	/*  last program map number		*/
GBL_DEF	int	mmpu_dnum_max		GBL_INIT( 2 ) ;	/*  last DCH map number			*/

GBL_DEF	int	mmpu_pnum		GBL_INIT( 0 ) ;	/*  current active program map # active	*/
GBL_DEF	int	mmpu_dnum		GBL_INIT( 0 ) ;	/*  current active DCH map #		*/

GBL_DEF	int	mmpu_log_pages		GBL_INIT( 32 ) ;/*  32 or 64				*/
GBL_DEF	int	mmpu_mem_size		GBL_INIT( -1 ) ;/*  # 1KW pages in physical memory	*/

GBL_DEF	S_word * mmpu_mapsrd[10][64]	GBL_INIT( {NULL} ) ; /*  read  addresses		*/
GBL_DEF	S_word * mmpu_mapswr[10][64]	GBL_INIT( {NULL} ) ; /*  write addresse			*/

GBL_DEF	S_word ** mmpu_prd		GBL_INIT( NULL ) ;
GBL_DEF	S_word ** mmpu_pwr		GBL_INIT( NULL ) ;
GBL_DEF	S_word ** mmpu_drd		GBL_INIT( NULL ) ;
GBL_DEF	S_word ** mmpu_dwr		GBL_INIT( NULL ) ;

GBL_DEF	int	mmpu_nonExistant	GBL_INIT( 0 ) ;		/*  0 == 16-bit interface, -1 = microBus  */
GBL_DEF	S_word * mmpu_t ;

GBL_DEF	int	mmpu_v_pc		GBL_INIT( -1 ) ;	/*  last violation PC	*/
GBL_DEF	int	mmpu_v_addr		GBL_INIT( -1 ) ;	/*  last violation address	*/
GBL_DEF	int	mmpu_v_code		GBL_INIT( -1 ) ;	/*  last violation code	*/

GBL_DEF	int	mmpu_deferEnable	GBL_INIT( 0 ) ;		/*  # mem accesses before map is enabled	*/
GBL_DEF int	mmpu_singleCycleEnable	GBL_INIT( 0 ) ;		/*  # mem accesses before single cycle is enabled */
								/*	-1 = in single cycle memory mapping	*/
								/*	 0 = single cycle not active		*/
								/*	>0 = # mem accesses before single cycle enabled */
GBL_DEF Boolean	mmpu_io_prot[ 64 ]	GBL_INIT( {FALSE} ) ;	/*  I/O device protection state			*/

/*
**  The ATU facility is based on the following rule:
**
**  if (addressLog & ATU_MASK) == ATU[x].tag) then addressPhy = addressLog ^ ATU[x].magic
**
**  That is, if the upper bits of the tag match the upper bits of the logical address, the
**  logical address can be mapped to the physical address by XORing with the magic number.
**  (which is just the XOR of the logical and physical base addresses of the page.)
**
**  If the tag bits do not match, the address translation code must be run to translate the
**  address.  A side effect of this code should be to update the ATU.
**
**  The ATU entry can be "purged" by ensuring that the tag can not match.  One easy way to
**  do this is by setting low order bits of the tag.
*/

typedef enum {
	ATU_INST,
	ATU_DATA_RD,
	ATU_DATA_WR,
	ATU_STACK_RD,
	ATU_STACK_WR,
	ATU_PROBE,
	ATU_MAX
} ATU_TYPE;

typedef struct {
	unsigned tag;
	unsigned magic;
	unsigned access;
} ATU_ENTRY;

#define ATU_M_PURGE	1
#define ATU_M_BREAK	2
#define ATU_MASK (-(1<<10))
#define ATU_MAP(x,addr) (EA=(addr),ATUcount++,((EA & ATU_MASK)==ATU[x].tag)?(EA^ATU[x].magic):ATUlookup(x,EA))

GBL_DEF ATU_ENTRY ATU[ATU_MAX];
#if	defined(_OLD_CODE_)
GBL_DEF int ATUcount;
#endif	/*  _OLD_CODE_  */

GBL_DEF tUint64	ATUcount	GBL_INIT( 0 ) ;


		/*	Mapped system capability is now default		*/
		/*  (Note: order/when 'mmpu_log_addr' assignment done affects performance on Intel x86)  */
		/*  (      'mmpu_xxx_violation(x,MMPU_V_READ)' construct slows stuff down ~10%!!! )	*/

#if 0
#define	PMEM_READ( x )		(S_word) *(S_word *)(((mmpu_t=mmpu_prd[ ((x) >> 10) ])? mmpu_t : mmpu_prd_violation(x)) + ((x) & 01777))
#define	PMEM_WRITE( x )		(S_word) *(S_word *)(((mmpu_t=mmpu_pwr[ ((x) >> 10) ])? mmpu_t : mmpu_pwr_violation(x)) + ((x) & 01777))
#endif

#define	PMEM_READ_Z( x )	GETMEM( x )		/*  optimized page zero access  */
#define	PMEM_WRITE_Z( x )	PMEM_WRITE( x )
#define	PMEM_EXECUTE( x )	PMEM_READ( x )

#define	DMEM_READ( x )		(S_word) *(S_word *)(((mmpu_t=mmpu_drd[ ((x) >> 10) ])? mmpu_t : mmpu_drd_violation(x)) + ((x) & 01777))
#define	DMEM_WRITE( x )		(S_word) *(S_word *)(((mmpu_t=mmpu_dwr[ ((x) >> 10) ])? mmpu_t : mmpu_dwr_violation(x)) + ((x) & 01777))

#define	PMEM_XCREMENT( x, op )	(SETMEM( x, (S_word) GETMEM( x ) op 1) )

#if 0
#define	PMEM_READ_VALID( x )	(mmpu_prd[ ((x) >> 10) ] != NULL)	/*  PMEM read reference valid?	*/
#define	PMEM_WRITE_VALID( x )	(mmpu_pwr[ ((x) >> 10) ] != NULL)	/*  PMEM write reference valid?	*/
#define	DMEM_READ_VALID( x )	(mmpu_drd[ ((x) >> 10) ] != NULL)	/*  DMEM read reference valid?	*/
#define	DMEM_WRITE_VALID( x )	(mmpu_dwr[ ((x) >> 10) ] != NULL)	/*  DMEM write reference valid?	*/
#endif

#define	GETBYTE( x )		get_byte( x )
#define	SETBYTE( x, d )		put_byte( x, d )

		/*  (remove later on)  */

//#define	RD_PMEM( x, pc )	PMEM_READ( x )		/*  program memory access  */
//#define	WR_PMEM( x, pc )	PMEM_WRITE( x )
#define	RD_DMEM( x )		DMEM_READ( x )		/*  data channel access    */
#define	WR_DMEM( x )		DMEM_WRITE( x )

#define	RD_PMEM_Z( x, pc )	PMEM_READ( x )		/*  quick 1K page zero macros  */
#define	WR_PMEM_Z( x, pc )	PMEM_WRITE( x )

	/*  for VC.C  */

#define	MMPU_NOT_VALID( x )	FALSE
#define	MMPU_LOG_SIZE		mmpu_log_pages

	/*  for RDOS.C  */

#define	WR_PHYSW( x )		PMEM_WRITE( x )
#define	RD_PHYSW( x )		GETMEM( x )


#define	MMPU_GET_PMAP( x )	x = mmpu_pnum ;

#define	MMPU_GET_DMAP( x )	x = mmpu_dnum ;

#define	MMPU_SET_PMAP( x )	if ( (x >= 0) && (x <= mmpu_pnum_max) )		\
					{					\
					mmpu_pnum= x ;				\
					mmpu_prd = &mmpu_mapsrd[ mmpu_pnum ][0] ; \
					mmpu_pwr = &mmpu_mapswr[ mmpu_pnum ][0] ; \
					}

#define	MMPU_SET_DMAP( x )	if ( (x >= 0) && (x <= mmpu_dnum_max) )		\
					{					\
					mmpu_dnum= x ;				\
					mmpu_drd = &mmpu_mapsrd[ mmpu_dnum + MMPU_DCH_OFFSET ][0] ; \
					mmpu_dwr = &mmpu_mapswr[ mmpu_dnum + MMPU_DCH_OFFSET ][0] ; \
					}


#define	MMPU_PMAP_ENABLED	(mmpu_pnum != 0)		/*  program map enabled? (mmpu_pnum should have which one)  */
#define	MMPU_DMAP_ENABLED	(mmpu_dnum != 0)		/*  data channel map enabled? (mmpu_dnum should have which one)  */
#define	MMPU_LEF_ENABLED	(mmpu_status & MMPU_S_LEF)	/*  Eclipse LEF mode enabled?	*/

#define	MMPU_IO_PROTECTED	(mmpu_status & MMPU_S_IO)	/*  I/O access prohibited?	*/
#define	MMPU_DEFER_PROTECTED	(mmpu_status & MMPU_S_INDIRECT)	/*  indirect chains limited?	*/
#define	MMPU_AUTOINDEX_PROTECTED (mmpu_status & MMPU_S_AUTOINDEX) /*  autoindex prohibited?	*/ 
#define	MMPU_ECLIPSE_PROTECTED	(mmpu_status & MMPU_S_ECLIPSE)	/*  Eclipse inst's prohibited?	*/
#define	MMPU_MV_PROTECTED	(mmpu_status & MMPU_S_MV)	/*  MV instructions prohibited?	*/

#define	MMPU_SET_BITS( x )	mmpu_status |=  (x) ;		/*  easy MMPU status bit set	*/
#define	MMPU_CLEAR_BITS( x )	mmpu_status &= ~(x) ;		/*  easy MMPU status bit clear	*/


	/*==============================================================*/
	/*			  CPU global prototypes			*/
	/*==============================================================*/

GBL_DEF	int	memInit		( int size				) ;

GBL_DEF	int	async_add	( Dev_def * devp			) ;
GBL_DEF	int	async_remove	( Dev_def * devp			) ;
GBL_DEF	int	async_find	( Dev_def * devp			) ;
GBL_DEF	Dev_def * async_next	( Dev_def * start			) ;
GBL_DEF	unsigned char get_byte	( int bp				) ;
GBL_DEF	unsigned char put_byte	( int bp, int datum			) ;
GBL_DEF	int	indirect	( int addr				) ;
GBL_DEF	unsigned ext_indirect	( unsigned addr				) ;
GBL_DEF	int	short_EA	( int inst				) ;
GBL_DEF	unsigned ext_indirect	( unsigned addr				) ;
GBL_DEF	int	ext_mem_ref	( int index				) ;
GBL_DEF	int	emulate		( void					) ;
GBL_DEF	int	cpu_setup	( char * name				) ;

GBL_DEF MVREG32	EIS_FaultSetup	( void					) ;
GBL_DEF MVREG32	EIS_FaultSetupT2( unsigned x1, unsigned x2, unsigned x3	) ;
GBL_DEF void	EIS_Fault	( int code, MVREG32 sp			) ;

GBL_DEF void	getCPUstate	( void					) ;
GBL_DEF void	setCPUstate	( void					) ;
GBL_DEF unsigned ATUlookup	( int slot, unsigned addr		) ;

//GBL_DEF S_word	RD_PMEM		( unsigned addr				) ;
//GBL_DEF void	WR_PMEM		( unsigned addr, S_word data		) ;
GBL_DEF	void	EIS_fault	( int code, Boolean wide		) ;



	/*==============================================================*/
	/*			MMPU global prototypes			*/
	/*==============================================================*/

GBL_DEF	void	mmpu_display_status( FILE * fp				) ;
GBL_DEF	Boolean	mmpu_dev_protect( int device, int new_value		) ;
GBL_DEF	S_word * mmpu_violation	( int code, int addr			) ;
GBL_DEF	S_word * mmpu_prd_violation( int addr				) ;
GBL_DEF	S_word * mmpu_pwr_violation( int addr				) ;
GBL_DEF	S_word * mmpu_drd_violation( int addr				) ;
GBL_DEF	S_word * mmpu_dwr_violation( int addr				) ;
GBL_DEF	int	mmpu_set_map	( int mapNum				) ;
GBL_DEF	int	mmpu_load_map	( int mapNum, int logPage, int physPage ) ;
GBL_DEF	int	mmpu_read_map	( int mapNum, int logPage		) ;
GBL_DEF	int	mmpu_reset	( VOID_PROTO				) ;
GBL_DEF	int	mmpu_init	( int size, int init_value 		) ;


	/*==============================================================*/
	/*			CPU helper prototypes			*/
	/*==============================================================*/

GBL_DEF unsigned CPU_EA_CURRENT_RING (void				) ;
GBL_DEF Byte	 CPU_GETBYTExx	( unsigned address			) ;
GBL_DEF S_word	 CPU_GETMEMxx	( unsigned address			) ;
GBL_DEF unsigned CPU_INST_BP_MASK(void					) ;
GBL_DEF unsigned CPU_lastPC	( void					) ;
GBL_DEF unsigned CPU_PC		( void					) ;
GBL_DEF void	 CPU_SET_PC	( unsigned pc				) ;
GBL_DEF void	 CPU_SET_WPC	( unsigned pc				) ;
GBL_DEF void	 CPU_SETBYTExx	( unsigned address, Byte datum		) ;
GBL_DEF void	 CPU_SETMEMxx	( unsigned address, S_word datum	) ;
GBL_DEF void	 CPU_SKIP	( void					) ;
GBL_DEF MVREG32  CPU_WFP	( void					) ;
GBL_DEF MVREG32  CPU_WSP	( void					) ;

GBL_DEF S_word * CPU_IOC_mapBMC (int channel, unsigned address		) ;
GBL_DEF S_word * CPU_IOC_mapDCH	( int channel, unsigned address		) ;
GBL_DEF	void	IOC_Write	( int cmd, S_word value			) ;

GBL_DEF unsigned CPU_VAtoPN	(unsigned address, L_word sbrValue	) ;

C_NAME_BEGIN


#endif	/*  _CPU_H_  */


/************************************************************************/
/*				end of CPU.H				*/
/************************************************************************/
