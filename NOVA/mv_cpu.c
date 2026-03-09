/************************************************************************/
/*                                                                      */
/*                             M V _ C P U . C                          */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 1985-2024, Wild Hare Computer Systems, Inc.            */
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
/* Except as contained in this notice, the name of the authors shall    */
/* not be used in advertising or otherwise to promote the sale, use or  */
/* other dealings in this Software without prior written authorization  */
/* from	the authors.                                                    */
/*                                                                      */
/************************************************************************/

/*
** MV CPU define/options
**
**	_FAULT_SANITY_CHECKING_		debugging/tracing for special faults
**
**	_NEW_FETCH_			define if Instruction Prefectch option is desired
**
**	_LAST_SBR_			enable additional debugging/tracing
**
*/

//### #define _FAULT_SANITY_CHECKING_
#define _NEW_FETCH_
#define _LAST_SBR_

#define	_MV_CPU_C_

#include <fcntl.h>
#include <setjmp.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

/*%%%

#include "renovate.h"

#include "async.h"
#include "cis.h"
#include "cpu.h"
#include "dio.h"
#include "dssemble.h"
#include "vc.h"
#include "event.h"
#include "map.h"
#include "rdos.h"
#include "fpu.h"
#include "point4.h"
#include "rtc.h"	// $$$ temporary for mips calcs
#include "stats.h"
#include "timing.h"
#include "user.h"
#include "usercode.h"
#include "wcs.h"
#include "whstring.h"

  %%%*/

//%%%

#include "nova_defs.h"		/* must be before mv_cpu.h */
#include "mv_cpu.h"
#include "mv_cis.h"
#include "mv_fpu.h"

//%%%
#define	MAP_CHECK_CHANGE	/* <no map change check for MV?> */


/*

Warning:

	MMPU_MEM_MAX_PAGES	defines maximum number of physical memory pages supported
 */


/*

if 64-bit machine, use 'long long' for events, else use 32-bit 'long' for shorter events
and 'long long' for cummulative total

#define	S_word		unsigned short
#define	L_word		unsigned long

 */

#define	EXTENDED_ADDRESS( x )	FETCH (srcAC); dstAC = srcAC;	\
				if ( dstAC & 0x4000 ) {  dstAC |= 0x8000 ; }	\
				dstAC = LW_MASK & ( dstAC + x ) ;
//#define	EXTENDED_ADDRESS( x )	dstAC = srcAC = MASK_AC( GETMEM( PC ) ) ;	\
//				dstAC = MASK_AC( dstAC + x ) ;

#undef lastPC

//#define RESTORE_PC		uSET_WPC(lastPC)
//#define RESTORE_PC		(PC = lastPC)

#define ABORT_INSTRUCTION		{ longjmp (cpu_jmp_fault,-1); }
#define ABORT_INSTRUCTION_NO_INTERRUPT	{ longjmp (cpu_jmp_fault,-2); }
#define RESTART_INSTRUCTION		{ RESTORE_PC; instRestarts++; /*%%%  vc_hist_interrupt (-2); */ }

#define HONOR_PENDING_INTERRUPT \
        { dev_intr |= ion_defer ; if ( dev_intr > INT_PENDING ) { RESTORE_PC; NEXT } }

#define PENDING_EVENT       (async_event)

//%%%
#define	UNIT_V_CPU		(UNIT_V_UF +  0)	/* (use 4-bits for CPU model) */

//%%% use these in future rev for better SimH integration...	

#define	UNIT_V_MEMORY		(UNIT_V_UF +  4)
#define	OPT_V_CIS		(UNIT_V_UF +  5)	/* Nova only: 64KW support	*/
#define	OPT_V_DIS		(UNIT_V_UF +  6)	/* Nova only: unsigned MUL/DIV	*/
#define	OPT_V_EIS		(UNIT_V_UF +  7)	/* Nova only:   signed MUL/DIV	*/
#define	OPT_V_IIS		(UNIT_V_UF +  8)	/* Nova and Eclipse: memory map	*/
#define	OPT_V_GIS		(UNIT_V_UF +  9)	/* Nova and Eclipse: floating point */
#define	OPT_V_JP		(UNIT_V_UF + 10)	/* Eclipse: character instructions  */
#define	OPT_V_WCS		(UNIT_V_UF + 11)	/* Eclipse: commercial instructions */
#define	OPT_V_OS		(UNIT_V_UF + 12)	/* (if other Wild Hare features injected here) */


#define	UNIT_MEMORY		(1 << UNIT_V_MEMORY)
#define	OPT_CIS			(1 << OPT_V_CIS)
#define	OPT_DIS			(1 << OPT_V_DIS)
#define	OPT_EIS			(1 << OPT_V_EIS)
#define	OPT_IIS			(1 << OPT_V_IIS)
#define	OPT_GIS			(1 << OPT_V_GIS)
#define	OPT_JP			(1 << OPT_V_JP )
#define	OPT_OS			(1 << OPT_V_OS )

#define OPTS_MASK_MV		(OPT_CIS | OPT_DIS  | OPT_EIS  |  OPT_IIS  |  OPT_GIS  |  OPT_JP)
#define	UNIT_OPTS_MASK		OPTS_MASK_MV


#define CIS_INSTRUCTION	    if (! CISenabled) UNIMPLEMENTED
#define DIS_INSTRUCTION	    if (! DISenabled) UNIMPLEMENTED
#define EIS_INSTRUCTION	    if (! EISenabled) UNIMPLEMENTED
#define IIS_INSTRUCTION	    if (! IISenabled) { acd = EA_DISP31(acd); WPUSH_BEGIN(PC+1); SET_WPC(acd); WPUSH_END; NEXT; }
#define GIS_INSTRUCTION	    if (! GISenabled) { acd = EA_DISP31(acd); WPUSH_BEGIN(PC+1); SET_WPC(acd); WPUSH_END; NEXT; }
#define JP_INSTRUCTION	    if (! JPenabled ) UNIMPLEMENTED

#if defined(TARGET_MV)

#define WAC0	WAC(0)
#define WAC1	WAC(1)
#define WAC2	WAC(2)
#define WAC3	WAC(3)

#define	OPTS_DEF_MV_8000	(OPT_CIS | OPT_DIS  | OPT_EIS  |  OPT_IIS  |  OPT_GIS  |  OPT_JP)
#define	OPTS_DEF_MV_7800	(OPT_CIS | OPT_DIS  | OPT_EIS  |  OPT_IIS  |  OPT_GIS  |  OPT_JP)
#define	OPTS_DEF_MV_10000	(OPT_CIS | OPT_DIS  | OPT_EIS  |  OPT_IIS  |  OPT_GIS  |  OPT_JP)


	/*--------------------------------------------------------------*/
	/*		MV MAP/IOC/DCH/BMC structures			*/
	/*--------------------------------------------------------------*/

#define IOCD_M_ICE	0x8000
#define IOCD_M_BVE	0x1000
#define IOCD_M_DVE	0x0800
#define IOCD_M_DCH	0x0400
#define IOCD_M_BMC	0x0200
#define IOCD_M_BAP	0x0100
#define IOCD_M_BDP	0x0080
#define IOCD_M_DIS	0x0040
#define IOCD_M_IOC	0x003C
#define IOCD_S_IOC	2
#define IOCD_M_DME	0x0002

#define IOCS_M_ERR	0x8000
#define IOCS_M_DTO	0x0020
#define IOCS_M_MPE	0x0010
#define IOCS_M_CMB	0x0002
#define IOCS_M_INT	0x0001

typedef struct
	{
	L_word	slots[03000] ;
	S_word	definition ;
	S_word	status ;
	S_word	CPUdedication ;
	Boolean	enabled ;
	}   IOC_type ;

#define IOC_COUNT 	7

PRIVATE IOC_type IOC[IOC_COUNT] ;
PRIVATE int	IOC_count	= 1;
PRIVATE Boolean IOC_extDCH	= TRUE ;
PRIVATE S_word	IOC_channelMask ;

//%%%
int32	pcq[PCQ_SIZE]	= { 0 } ;			/* PC queue */
int32	pcq_p		= 0 ;				/* PC queue ptr */
REG *	pcq_r		= NULL ;			/* PC queue reg ptr */


	/* history subsystem */

static  int32	hist_p		= 0 ;			/* history pointer */
static	int32	hist_cnt	= 0 ;			/* history count   */
static  void *	hist		= NULL ;		/* instruction history */

static	t_stat	hist_set	(UNIT * uptr, int32 val, CONST char * cptr, void * desc) ;
static	t_stat	hist_show	(FILE * st, UNIT * uptr, int32 val, CONST void * desc) ;
static	int	hist_save	(int32 pc, int32 our_ir) ;


//### 	uint64	ATUcount	= 0 ;	// is global variable
static	uint64	TLBhit		= 0 ;
static	uint64	TLBmiss		= 0 ;
static	uint64	TLBunmapped	= 0 ;


PRIVATE struct
	{
	enum	{
		CTX_MV8000  = 1,
		CTX_MV7800  = 2,
		CTX_MV10000 = 3
		}   code ;
	int	regOffset ;
	int	faultCode ;
	int	PCoffset ;
	int	eMV ;
	Boolean deferJmpPageFault ;
	}   context ;

PRIVATE int32 CTXcontrol;

PRIVATE unsigned MVdefer ;
PRIVATE unsigned MVdeferCount ;
PRIVATE unsigned MVdeferATUoff	= 30 ;

#define DEFER_FAULT_CHECK		{ if (!--MVdefer ) PROTECTION_FAULT (5, addr) }
#define INWARD_FAULT_CHECK(addr)	{ if ((addr) < EA_EFFECTIVE_RING) PROTECTION_FAULT (4, (addr)) }
#define SUPPRESS_INWARD_FAULT		{ EA_EFFECTIVE_RING = 0; }
#define EA_NON_MEMORY			{ CPU.flags |= CPU_FLAG_NON_MEMORY; }

PRIVATE struct
	{
	enum	{
		noFault	= 0,
		WBLM_fault,
		WCMP_fault,
		WCMT_fault,
		WCMV_fault,
		WCST_fault,
		WCTR_fault
		}  reason ;
	enum 	{
		noFaultType,
		pageFaultType,
		protectionFaultType,
//		ignoreFaultType
		}  type;
	unsigned pc;
	int	 code;
	unsigned addr;
	uint64	 hits ;
	unsigned lastPC;

#ifdef _FAULT_SANITY_CHECKING_
        struct	{
		unsigned modified;
		unsigned saved;
		}   faultSanity;

#define FAULT_SANITY_WSP    0x0001
#define FAULT_SANITY_WFP    0x0002
#define FAULT_SANITY_RING   0x0004

#endif
	}  MVfaultContext ;


#ifdef _FAULT_SANITY_CHECKING_

#define FAULT_SANITY_CHECK          if (FAULT_SANITY_STATUS) faultSanityReport();
#define FAULT_SANITY_MODIFIED(x)    FAULT_SANITY_STATUS |= FAULT_SANITY_##x
#define FAULT_SANITY_UNMODIFIED(x)  FAULT_SANITY_STATUS &= ~FAULT_SANITY_##x
#define FAULT_SANITY_RESTORE        FAULT_SANITY_STATUS = MVfaultContext.faultSanity.saved;
#define FAULT_SANITY_SAVE           MVfaultContext.faultSanity.saved = FAULT_SANITY_STATUS;
#define FAULT_SANITY_SETUP          FAULT_SANITY_STATUS = 0;
#define FAULT_SANITY_STATUS         MVfaultContext.faultSanity.modified

#else

#define FAULT_SANITY_CHECK
#define FAULT_SANITY_MODIFIED(x)    0
#define FAULT_SANITY_UNMODIFIED(x)
#define FAULT_SANITY_RESTORE
#define FAULT_SANITY_SAVE
#define FAULT_SANITY_SETUP
#define FAULT_SANITY_STATUS         0

#endif


#if 0

#define CHECK_DEFER_FAULT(x1,x2,x3) { if (MVfaultContext.reason) \
					{ MVfaultContext.type = x1##FaultType; MVfaultContext.code = (x2); \
					MVfaultContext.addr = (x3); MVfaultContext.hits++; ABORT_INSTRUCTION } }

#else

#define CHECK_DEFER_FAULT(x1,x2,x3) { MVfaultContext.pc = lastPC; MVfaultContext.type = x1##FaultType; MVfaultContext.code = (x2); \
MVfaultContext.addr = (x3); if (MVfaultContext.reason) \
{ MVfaultContext.hits++; ABORT_INSTRUCTION } }

#endif

#define RESUME_FAULT			resumeFault();
#define CLEAR_FAULT_REASON		MVfaultContext.reason = noFault;

#define BEGIN_FAULT_CONTEXT(inst)	MVfaultContext.reason = inst##_fault;
#define END_FAULT_CONTEXT		CLEAR_FAULT_REASON
#define BEGIN_FAULT_HANDLER(inst)	CLEAR_FAULT_REASON inst##_faultHandler:
#define END_FAULT_HANDLER		{ if (MVfaultContext.reason != noFault) RESUME_FAULT else NEXT }

#define CHECK_WIDE_STACK_OVERFLOW_SP(sp,code)	{ if ((sp) > WSL) wideStackFault(code); }
#define CHECK_WIDE_STACK_OVERFLOW_SAVE(sp)	CHECK_WIDE_STACK_OVERFLOW_SP(sp, 1)
#define CHECK_WIDE_STACK_OVERFLOW		CHECK_WIDE_STACK_OVERFLOW_SP(WSP,0)
#define CHECK_WIDE_STACK_OVERFLOW_FAULT		CHECK_WIDE_STACK_OVERFLOW_SP(WSP,4)
#define CHECK_WIDE_STACK_UNDERFLOW		{ if (WSP < WSB) wideStackFault(3); }

#define WPUSH_BEGIN(x)			{ register MVREG32 newSP = WSP+2; SETMEM32(newSP, (x));
#define WPUSH_END			SET_WSP(newSP); CHECK_WIDE_STACK_OVERFLOW }
#define WPUSH(x)			WPUSH_BEGIN(x) WPUSH_END

#define PUSH_BLOCK(sp,pc,args)		pushBlock(sp,pc,args)
#define PUSH_BLOCK_SAVE(sp,pc,args)	SET_WSP(PUSH_BLOCK(sp,pc,args))
#define PUSH_SHORT_BLOCK(offset)	pushShortBlock(offset)

#define POP_BLOCK			popBlock();

PRIVATE VOID ATUenable	(Boolean enable);
PRIVATE VOID ATUpurge	(Boolean purgeTLB);
PRIVATE VOID ATUprobeRange (unsigned start, unsigned length, unsigned access);
PRIVATE VOID TLBsetup	(int size);

PRIVATE void IOC_Reset	(void);


#define PAGE_FAULT(code,addr)		pageFault(code,addr);
#define PROTECTION_FAULT(code,addr)	{ /* printf( "\r\n>>> protection fault: pc %08X, code %03o,  addr %08X,  line %d <<< \r\n", \
						pc, code, addr, __LINE__ ) ; */ protectionFault(code,addr); }
//%%%  #define PROTECTION_FAULT(code,addr)	{ /*%%% printf("\r\nFAULT: file %s,  line %d,  pc %11o,  lastPC %11o \r\n", __FILE__, __LINE__, PC, lastPC ) ; %%%*/ protectionFault(code,addr) ; }
#define PRIVILEGED			{ if (EA_CURRENT_RING) PROTECTION_FAULT(011,0) }
#define MV_ONLY				{ if (! CPU_IS_ANY_MV) UNIMPLEMENTED }

/*
**  Is the current instruction a MV or wide instruction?
*/
#define IS_MV_INSTRUCTION(x)		(((x) & 0x800F) == 0x8009)
#define WIDE_INSTRUCTION		(inst & 1)

#define WIDE_USKIP(op) if ((unsigned)WAC(acs) op ((acs == acd) ? 0 : (unsigned)WAC(acd))) SKIP;
#define WIDE_SKIP(op)  if ((  signed)WAC(acs) op ((acs == acd) ? 0 : (  signed)WAC(acd))) SKIP;


/*
**  Define the macros for setting the carry and overflow flags.
*/

/*
**  General case for addition.
*/

#define SET_CARRY_ADD(M,A,B,S) SET_CARRY (M & ((A&B) | ((A^B) & ~S)));
#define SET_OVERF_ADD(M,A,B,S) if (M & ~(A^B) & (A^S)) SET_OVERFLOW;

#define SET_FLAGS_ADD(M,A,B,S) { SET_CARRY_ADD(M,A,B,S); SET_OVERF_ADD(M,A,B,S); }

/*
**  Simplified case when we know that B is positive.
*/

#define SET_CARRY_ADD_BPOS(M,T,A,S) SET_CARRY (M & A & ~S);
#define SET_OVERF_ADD_BPOS(M,T,A,S) if ((T)A > (T)S) SET_OVERFLOW;

#define SET_FLAGS_ADD_BPOS(M,T,A,S) { SET_CARRY_ADD_BPOS(M,T,A,S); SET_OVERF_ADD_BPOS(M,T,A,S); }

/*
**  General case for subtraction.
*/

#define SET_CARRY_SUB(M,A,B,S) SET_CARRY (M & ((A & (B^S)) | ~(B|S)));
#define SET_OVERF_SUB(M,A,B,S) if (M & (A^B) & (A^S)) SET_OVERFLOW;

#define SET_FLAGS_SUB(M,A,B,S) { SET_CARRY_SUB(M,A,B,S); SET_OVERF_SUB(M,A,B,S); }

/*
**  Simplified case when we know that B is positive.
*/

#define SET_CARRY_SUB_BPOS(M,T,A,S) SET_CARRY (M & (A | ~S));
#define SET_OVERF_SUB_BPOS(M,T,A,S) if ((T)A < (T)S) SET_OVERFLOW;

#define SET_FLAGS_SUB_BPOS(M,T,A,S) { SET_CARRY_SUB_BPOS(M,T,A,S); SET_OVERF_SUB_BPOS(M,T,A,S); }

#define OVERFLOW64(x)		(((x) > 0x7FFFFFFF) || ((x) < /* bkr -(signed) 0x80000000 */ (-1 - 0x7FFFFFFF) ))
#define SET_OVERFLOW64(x)	if OVERFLOW64(x) SET_OVERFLOW;


#define QUEUE_HEAD 0xFFFFFFFF

#define SET_BIT(ptr,bit)	(*(((Byte *)(ptr))+((bit)>>3))|=(1<<(bit&7)))
#define CLEAR_BIT(ptr,bit)	(*(((Byte *)(ptr))+((bit)>>3))&=~(1<<(bit&7)))
#define TEST_BIT(ptr,bit)	(*(((Byte *)(ptr))+((bit)>>3))&(1<<(bit&7)))

#define GETFLD(block,field,value) (((value) & block##_M_##field) >> block##_S_##field)
#define SETFLD(block,field,value) ((value) << block##_S_##field)

#define PROBE_MODIFY(address,size) ATUprobeRange (address, size, MV_PTE_M_R | MV_PTE_M_W)
#define PROBE_EXECUTE(address)     ATUprobeRange (address, 1, MV_PTE_M_E)


/*
**  The MV does funny things when resolving an indirect chain.
**
**  One of the odd things is that the context for inward address fault detection
**  changes with each step of the chain.
**
**  Because of these issues, various parts of the indirection machine must be
**  reset at instruction decode.
**
**  For optimization, it may be best to move this code before next_instruction and
**  add another entry point to be used by any instructions which may have initiated
**  an indirect chain resolution.
**
**  Note that the indirection chain issues do not affect Eclipse instructions as their
**  chain is restricted to the current ring.
*/

#define INSTRUCTION_SETUP {                     \
	FAULT_SANITY_SETUP                      \
	MVdefer           = MVdeferCount ;      \
	EA_EFFECTIVE_RING = EA_CURRENT_RING ;   \
	CPU.flags         = 0 ;                 \
	lastPC            = PC ;                \
	FETCH (inst) ;                          \
	}

static	void	mask_out	( int32 mask ) ;
static	int32	inta		( void ) ;
static	int	io_reset	( Boolean clear_ion ) ;


/*
**  The entire CPU volatile context is defined here.
**
**  If multiple CPUs are implemented, each CPU is defined by an instance of this context.
**
**  This context includes such things as registers, memory management registers, etc.
*/

typedef struct
	{
	unsigned raw ;
	unsigned PTF ;
	unsigned V	: 1 ;
	unsigned L	: 1 ;
	unsigned LEF	: 1 ;
	unsigned IO	: 1 ;
	}  SBRtype ;


/*--------------------------------------------------------------*/
/*			CPUcontextType				*/
/*--------------------------------------------------------------*/

typedef struct
	{
	/*--------------------------------------------------------------*/
	/*		MV Address Translation Unit (ATU)		*/
	/*--------------------------------------------------------------*/
	struct {
		Boolean		enabled;
		unsigned	currentRing;
		unsigned	effectiveRing;
		unsigned	lastPTE;
		Boolean		faultInProgress;
		Boolean		ignorePageFaults;
#ifdef _LAST_SBR_
		struct {
			unsigned	address;
			unsigned	sbr;
			unsigned	L1PTE;
			unsigned	L1PTEaddress;
			unsigned	L2PTE;
			unsigned	L2PTEaddress;
			} last;
#endif
		}  ATU ;


	/*--------------------------------------------------------------*/
	/*		MV memory mapper structures (SBR & PTE)		*/
	/*--------------------------------------------------------------*/

#define MV_SBR_M_V	0x80000000
#define MV_SBR_M_L	0x40000000
#define MV_SBR_M_LEF	0x20000000
#define MV_SBR_M_IO	0x10000000

#define MV_SBR_M_PTF	0x001FFFFF

#define LOAD_SBR(sbr,value) ( \
	sbr.raw	= value, \
	sbr.V	= ((value) & MV_SBR_M_V	 ) != 0, \
	sbr.L	= ((value) & MV_SBR_M_L	 ) != 0, \
	sbr.LEF	= ((value) & MV_SBR_M_LEF) != 0, \
	sbr.IO	= ((value) & MV_SBR_M_IO ) != 0, \
	sbr.PTF	= ((value) & MV_SBR_M_PTF) << 10 )

#define MV_PTE_M_V	0x80000000
#define MV_PTE_M_M	0x40000000
#define MV_PTE_M_R	0x20000000
#define MV_PTE_M_W	0x10000000
#define MV_PTE_M_E	0x08000000
//#define MV_PTE_M_PPA	0x001FFFFF
#define MV_PTE_M_PPA	0x0007FFFF

#define MV_VA_S_RING	28
#define MV_VA_M_RING	(7 << MV_VA_S_RING)
#define MV_VA_RING(x) 	(((x) & MV_VA_M_RING) >> MV_VA_S_RING)

#define MV_VA_S_PL2	19
#define MV_VA_M_PL2	(0x1FF << MV_VA_S_PL2)

#define MV_VA_S_PL1	10
#define MV_VA_M_PL1	(0x1FF << MV_VA_S_PL1)

#define MV_VA_M_OFFSET	0x3FF

#define EA_M_ADDRESS	((1 << MV_VA_S_RING) - 1)

#define EA_M_PFN	0x3FFFF

#define SET_SBR(x)	CPU.currentSBR = CPU.SBR + MV_VA_RING(x)

	SBRtype		SBR[8] ;
	SBRtype *	currentSBR ;


	/*--------------------------------------------------------------*/
	/*		MV Translation Lookaside Buffers (TLB)		*/
	/*--------------------------------------------------------------*/

#define TLB_SIZE	5	/*  must be odd for VC code to work correctly  */

	struct	{
		int	    size;
		unsigned    mask;
		int	    index;
		ATU_ENTRY   entry[1 << TLB_SIZE];
		}  TLB;


/*--------------------------------------------------------------*/
/*		MV Instruction Pipeline (IP)			*/
/*--------------------------------------------------------------*/
/*								*/
/*  The purpose of this structure is to optimize access to the	*/
/*  instruction stream.  Specifically, the intent is to avoid	*/
/*  unnecessary trips through the ATU.				*/
/*								*/
/*  "next" points to the next word in the instruction stream.	*/
/*  "words" is the number of sequential words that can be	*/
/*  loaded without going back to the ATU.			*/
/*								*/
/*  Normally these are a physical address pointer into "mem"	*/
/*  and the number of words to the end of the page.  However,	*/
/*  for special situations, these values may be directed	*/
/*  elsewhere.							*/
/*								*/
/*  The routine "reloadIP()" sets these values as necessary	*/
/*  for the current PC.						*/
/*								*/
/*--------------------------------------------------------------*/

	struct	{
		S_word *	next;
		int		words;
		}  IP;

#undef SKIP

#ifdef _NEW_FETCH_

#define PURGE_IP    (CPU.IP.words = 0)
#define FETCH1	    ((CPU.IP.words > 0) ? (pc++, CPU.IP.words--, *CPU.IP.next++) : reloadIP())
#define FETCH(x)    {(x) = FETCH1;}
#define FETCH32(x)  {(x) = (FETCH1 << 16) | FETCH1;}
#define SKIP	    (CPU.IP.words--, CPU.IP.next++, pc++)
//#define SKIP	    (CPU.IP.words--, CPU.IP.next++, PC=EA_CURRENT_RING | ((PC+1) & addrMask_PC))
#define RESTORE_PC  (PURGE_IP, PC = lastPC)

#else

#define PURGE_IP
#define FETCH(x)    ((x) = MEM(pc,ATU_INST), SKIP )
#define FETCH32(x)  ((x) = (MEM(pc,ATU_INST) << 16) | MEM(pc+1,ATU_INST), pc += 2)
#define SKIP	    (PC=EA_CURRENT_RING | ((PC+1) & addrMask_PC))
#define RESTORE_PC  (PC = lastPC)

#endif


	/*--------------------------------------------------------------*/
	/*		MV wide stack					*/
	/*--------------------------------------------------------------*/

#undef WFP
#undef WSP

#define WFP		CPU.wfp
#define WSB		CPU.wsb
#define WSL		CPU.wsl
#define WSP		CPU.wsp

#define SET_WFP(x)	(WFP = (x), FAULT_SANITY_MODIFIED(WFP))
#define SET_WSB(x)	(WSB = (x))
#define	SET_WSL(x)	(WSL = (x))
#define SET_WSP(x)	(WSP = (x), FAULT_SANITY_MODIFIED(WSP))


	MVREG32		wfp ;
	MVREG32		wsb ;
	MVREG32		wsl ;
	MVREG32		wsp ;

	    
	/*--------------------------------------------------------------*/
	/*		PSR (Program Status Register)			*/
	/*--------------------------------------------------------------*/

#define PSR_OVK		0x8000
#define PSR_OVR		0x4000
#define PSR_IRES	0x2000
#define PSR_IXCT	0x1000
#define PSR_FFP		0x0800

#define PSR_MEM_MASK	(PSR_OVK|PSR_OVR|PSR_IRES|PSR_IXCT|PSR_FFP)

#define PSR		CPU.psr
#define PSR_MEM		(PSR & PSR_MEM_MASK)

#define SET_PSR(x)	{ PSR = (x); }

#define CLEAR_OVK	(PSR &= ~PSR_OVK)
#define SET_OVK		(PSR |= PSR_OVK)

#define CLEAR_OVR	(PSR &= ~PSR_OVR)
#define SET_OVERFLOW	fixedPointOverflowFault();

	S_word  psr;

	/*--------------------------------------------------------------*/
	/*		fault context					*/
	/*--------------------------------------------------------------*/

	struct	{
		enum	{
			CTX_FIP_NONE = 0,
			CTX_FIP_FIXED,
			CTX_FIP_STACK,
			CTX_FIP_FLOAT,
			CTX_FIP_EIS,
			CTX_FIP_WEDIT
			}   fip ;	    	    /*  fault in progress indicator  */

#define CTX_S_FIP	0
#define CTX_M_FIP	(0x0007 << CTX_S_FIP)

#define CTX_S_FIP_ARG	3
#define CTX_M_FIP_ARG	(0x0007 << CTX_S_FIP_ARG)

		S_word	fipArg;

#define	CTX_M_BUMPPC	0x8000
		}    CTX;

/*
**  Define various flags which may get set as the execution of the instruction
**  progresses.  This value is zeroed at the beginning of each instruction.
*/

#define CPU_FLAG_PIO		0x0001	/*  the current instruction is a PIO		    */
#define CPU_FLAG_NON_MEMORY	0x0002	/*  indirection chain not used for memory access    */

	unsigned flags;

	}   CPUcontextType ;		/* CPU context structure */


PRIVATE CPUcontextType	CPU ;		/*%%% CPU structure */

/*
**  Define the static FIP context.
*/

struct	{
	int	fixed;
	int	stack;
	int	fp;
	int	decimal;
	int	mask;
	int	offset;
	Boolean	trace;
	}  FIP;

/*
**  This macro sets up the FIP environment (any arguments must be saved before).
**
**  If FIP.mask is set, a test probe may be done beyond the stack to stress
**  the FIP system.
*/

#define SETUP_FIP(x) \
    CPU.CTX.fip = CTX_FIP_##x;	\
    if (FIP.mask & (1 << (CTX_FIP_##x - 1))) \
	PROBE_MODIFY(WSP + FIP.offset, 1);

#define END_FIP		memset (&CPU.CTX, 0, sizeof CPU.CTX);


#else   /*  TARGET_MV  */

#define SET_WAC(x,y)	SET_AC(x,y)

#endif  /*  TARGET_MV  */


	/*--------------------------------------------------------------*/
	/*			CPU local prototypes			*/
	/*--------------------------------------------------------------*/

PRIVATE Byte	getByte		( unsigned address			) ;
PRIVATE VOID	setupAddrMasks	( VOID_PROTO				) ;
PRIVATE VOID	setupCTXcontrol ( int code				) ;


static	int32	rev_major	= NOVA_REV_MAJOR ;
static	int32	rev_minor	= NOVA_REV_MINOR ;
static	int32	rev_step	= NOVA_REV_STEP ;


extern	t_stat	set_dev_enbdis	(DEVICE *dptr, UNIT *uptr, int32 flag, CONST char *cptr) ;

static	t_stat	cpu_reset	(DEVICE * dptr) ;
static	t_stat	cpu_ex		(t_value *vptr, t_addr addr, UNIT *uptr, int32 sw) ;
static	t_stat	cpu_dep		(t_value   val, t_addr addr, UNIT *uptr, int32 sw) ;
static	t_stat	cpu_set_size	(UNIT *uptr, int32 val, CONST char *cptr, void *desc) ;
static	t_stat	cpu_set_model	(UNIT *uptr, int32 val, CONST char *cptr, void *desc) ;
static	t_stat	cpu_set_opt	(UNIT *uptr, int32 val, CONST char *cptr, void *desc) ;
static	t_stat	cpu_clr_opt	(UNIT *uptr, int32 val, CONST char *cptr, void *desc) ;
static	t_stat	cpu_dsp_opt	(FILE * fp, UNIT *uptr, int32 value, CONST void * desc) ;
static	t_stat	cpu_dsp_size	(FILE * fp, UNIT *uptr, int32 value, CONST void * desc) ;
static	t_stat	cpu_dsp_model	(FILE * fp, UNIT *uptr, int32 value, CONST void * desc) ;

	t_stat	build_devtab 	(void);

static	int	cpu_iorst	( void ) ;
static	int	cpu_init	( void ) ;


	/*--------------------------------------------------------------*/
	/*			  CPU local variables			*/
	/*--------------------------------------------------------------*/

PRIVATE	S_word	ebits [ 16 ] =
	{
	0x8000,	0x4000,	0x2000,	0x1000,	0x0800,	0x0400,	0x0200,	0x0100,
	0x0080,	0x0040,	0x0020,	0x0010,	0x0008,	0x0004,	0x0002,	0x0001
	} ;

PRIVATE	jmp_buf	cpu_jmp_fault ;
PRIVATE	int32	cpu_jmp_fault_code	= RET_OK ;

PRIVATE	Boolean	cpu_trap_mv		= FALSE ;
PRIVATE	Boolean	cpu_trap_eclipse	= FALSE ;


PRIVATE	int32	cpu_trace_trap		= 0 ;
PRIVATE	int32	cpu_trace_map		= -1 ;
PRIVATE	int32	cpu_trace_pmask		= -1 ;
PRIVATE	int32	cpu_trace_loc1		= -1 ;
PRIVATE	FILE *	cpu_trace_fp		= NULL ;
PRIVATE	int32	cpu_trace2file		= 0 ;
PRIVATE	Boolean	cpu_traceUnimp		= FALSE ;
PRIVATE	Boolean	cpu_traceIOC		= FALSE ;
PRIVATE Boolean cpu_traceFaults		= FALSE ;
PRIVATE Boolean cpu_tracePageFaults	= FALSE ;
PRIVATE Boolean cpu_traceSysCalls	= FALSE ;

PRIVATE int32	CISenabled		= TRUE  ;
PRIVATE int32	CISmask			= 0xFF  ;
PRIVATE int32	DISenabled		= TRUE  ;
PRIVATE int32	EISenabled		= TRUE  ;
PRIVATE int32	IISenabled		= FALSE ;
PRIVATE int32	GISenabled		= FALSE ;
PRIVATE int32	JPenabled		= FALSE ;
PRIVATE int32	SYCenabled		= TRUE  ;
PRIVATE int32	SSPT_pages		= -1 ;

PRIVATE int clock_change( int milli_interval ) ;
#if defined(TARGET_MV)
PRIVATE unsigned PZ16Vector (unsigned pzAddress);
#endif

PRIVATE	uint32	pc;
PRIVATE uint32	lastPC;
PRIVATE uint32	physicalMemorySize;
PRIVATE Boolean	NEXTonFault		= FALSE ;

static	uint64	instRestarts		= 0 ;

PRIVATE unsigned SBR[8];

#define NEXT_ON_FAULT	if (NEXTonFault) { NEXTonFault = FALSE; ABORT_INSTRUCTION }

//%%% static	TimeStampType		lastStamp = 0 ;		/*  used by target time	*/
//%%% static	TimeStampType		nextStamp = 0 ;		/*  subsystem.		*/


PRIVATE void emulate_trace( S_word inst );



typedef struct
	{
	int32		o_model ;		/* CPU model (UNIT_NOVA_xxxx/UNIT_ECLIPSE_xxx values) */
	int32		o_cpu_model ;		/* DG product number */
	int32		o_firmware ;		/* DG firmware rev number */
	int32		o_fpu_model ;		/* (Different models for SFP and HFP) */
	int32		o_optmask ;		/* mask of possible options */
	int32		o_optdflt ;		/* CPU model's default options */
	int32		o_memsize ;		/* default memory size */
	int32		o_autotop ;		/* autoindex value (0 = not supported [i.e. MV], 037 = yes) */
	int32		o_pmax ;		/* number of program memory maps */
	int32		o_dmax ;		/* number of DCH (Data Channel) memory maps */
	int32		o_unimp ;		/* support unimplemented instruction trap */
	int32		o_cpu_id ;		/* (only last Eclipse models had these) */
	int32		o_fpu_cpu ;		/* remove me when sanity prevails! */
	int32		o_ctx ;			/* context block type (CTX_MV8000 etc.) */
	}  CPU_TAB_ENTRY ;


CPU_TAB_ENTRY cpu_table[] = 
	{
#ifdef	TARGET_MV
	/*                  DG    firm	FPU  Possible      Default                    Max         Auto USR DCH  Un-  CPU  FPU     fault     */
	/*  SimH Type    Product  ware  num  CPU Options   CPU Options               Memory       Indx Map Map  Imp   ID   ID    context    */
	/* ------------	 -------  ----  ---  ------------  -----------------  ------------------  ---- --- ---  ---  --- ----  -----------  */
	{ UNIT_MV_8000 ,    9340,   50,   7, OPTS_MASK_MV, OPTS_DEF_MV_8000 , (  8 * 1024 * 1024),   0,  0,  0,   0,   0,   7, CTX_MV8000  },
	{ UNIT_MV_7800 ,    8930,   50,   7, OPTS_MASK_MV, OPTS_DEF_MV_7800 , ( 16 * 1024 * 1024),   0,  2,  4,   0,   0,   7, CTX_MV7800  }, 
	{ UNIT_MV_10000,    8780,   50,   7, OPTS_MASK_MV, OPTS_DEF_MV_10000, (512 * 1024 * 1024),   0,  2,  4,   0,   0,   7, CTX_MV10000 },
#endif

	{ 0, 0, 0, 0 }			/* Warning: model numbers should NOT be '0' ['get_model_entry()'] */
	} ;




#ifdef	_NO_MORE_		//%%%

	/*--------------------------------------------------------------*/
	/*			      cpu_regs				*/
	/*--------------------------------------------------------------*/

PRIVATE Reg_def	cpu_regs[] =
	REG_BEGIN
//###	{ ORDATA( PC      , PC            , 32 ) },
//###	{ ORDATA( SAVED_PC, saved_PC      , 32 ) },
	{ ORDATA( PC      , saved_PC      , 32 ) },
	{ ORDATA( AC0     , CPUstate.ac0  , 32 ) },
	{ ORDATA( AC1     , CPUstate.ac1  , 32 ) },
	{ ORDATA( AC2     , CPUstate.ac2  , 32 ) },
	{ ORDATA( AC3     , CPUstate.ac3  , 32 ) },
	{ FLDATA( CARRY   , CPUstate.carry, 32 ) },
	{ ORDATA( WSP     , CPUstate.wsp  , 32 ) },
	{ ORDATA( WFP     , CPUstate.wfp  , 32 ) },
	{ ORDATA( WSB     , CPUstate.wsb  , 32 ) },
	{ ORDATA( WSL     , CPUstate.wsl  , 32 ) },
	{ ORDATA( PSR     , CPUstate.psr  , 32 ) },

	{ ORDATA( NAC0    , CPUstate.ac0  , 16 ) },
	{ ORDATA( NAC1    , CPUstate.ac1  , 16 ) },
	{ ORDATA( NAC2    , CPUstate.ac2  , 16 ) },
	{ ORDATA( NAC3    , CPUstate.ac3  , 16 ) },
	{ ORDATA( NWSP    , CPUstate.wsp  , 16 ) },
	{ ORDATA( NWFP    , CPUstate.wfp  , 16 ) },
	{ ORDATA( NWSL    , CPUstate.wsl  , 16 ) },

	{ ORDATA( SR      , sr            , 16 ) },
	{ ORDATA( PI      , pimask        , 16 ) },

	{ FLDATA( ION      , dev_intr,  INT_V_ION           ) },
	{ FLDATA( ION_DELAY, dev_intr,  INT_V_NO_ION_PENDING) },
	{ FLDATA( ION_MAP  , dev_intr,  INT_V_ION_MAP       ) },

	{ FLDATA( STKOVF   , dev_intr,  INT_V_STK ) },
	{ FLDATA( TRAP     , dev_intr,  INT_V_TRAP) },
	{ FLDATA( MAP      , dev_intr,  INT_V_MAP ) },

	{ FLDATA( PWR	   , pwr_low, 0) },

	{ HRDATA( BUSY    , dev_busy   , 32), REG_RO },
	{ HRDATA( DONE    , dev_done   , 32), REG_RO },
	{ HRDATA( NOINT   , dev_noint  , 32), REG_RO },
	{ HRDATA( MASKED  , dev_masked , 32), REG_RO },
	{ HRDATA( INTRQ   , dev_intr   , 32), REG_RO },

	{ ORDATA( SBR0    , SBR[0]        , 32 ) },
	{ ORDATA( SBR1    , SBR[1]        , 32 ) },
	{ ORDATA( SBR2    , SBR[2]        , 32 ) },
	{ ORDATA( SBR3    , SBR[3]        , 32 ) },
	{ ORDATA( SBR4    , SBR[4]        , 32 ) },
	{ ORDATA( SBR5    , SBR[5]        , 32 ) },
	{ ORDATA( SBR6    , SBR[6]        , 32 ) },
	{ ORDATA( SBR7    , SBR[7]        , 32 ) },

	{ ORDATA( CISenabled, CISenabled  ,  1 ) },
	{ ORDATA( CISmask   , CISmask     ,  1 ) },
	{ ORDATA( DISenabled, DISenabled  ,  1 ) },
	{ ORDATA( EISenabled, EISenabled  ,  1 ) },
	{ ORDATA( IISenabled, IISenabled  ,  1 ) },
	{ ORDATA( GISenabled, GISenabled  ,  1 ) },
	{ ORDATA( JPenabled , JPenabled   ,  1 ) },
	{ ORDATA( SYCenabled, SYCenabled  ,  1 ) },


//%%%
#ifdef	_NOT_YET_

#if defined(TARGET_MV)

#else
	REG_O_SWORD(	AC0,		CPUstate.ac0		)
	REG_O_SWORD(	AC1,		CPUstate.ac1		)
	REG_O_SWORD(	AC2,		CPUstate.ac2		)
	REG_O_SWORD(	AC3,		CPUstate.ac3		)
	REG_O_SWORD(	PC,		CPUstate.pc		)
#endif
	REG_BOOLEAN(	carry,		CPUstate.carry		)
	REG_D_INT  (	deferMax,	indirect_max		)
#if defined(TARGET_MV)
	REG_D_INT  (	deferMaxATUoff,	MVdeferATUoff		)
	REG_H_LWORD(	CTXcontrol,	CTXcontrol		)
#endif
	REG_H_LWORD(	devBusy,	dev_busy		)
	REG_H_LWORD(	devDone,	dev_done		)
	REG_H_LWORD(	devIntr,	dev_intr		)
	REG_H_LWORD(	devMask,	dev_masked		)
	REG_D_INT  (	devStop,	dev_stop		)
	REG_O_SWORD(	FP,		fp			)
	REG_O_INT  (	indexTop,	autoIndexTop		)
	REG_O_SWORD(	inst,		inst			)
	REG_O_SWORD(	intmask,	pmask			)
	REG_D_INT  (	IOinst,		dev_stop		)
	REG_H_LWORD(	IONdefer,	ion_defer		)
	REG_O_SWORD(	lastINTA,	lastINTA		)
	REG_O_SWORD(	lastMSKO,	lastMSKO		)
	REG_BOOLEAN(	littleEndian,	little_endian		)
	REG_O_SWORD(	memMask,	mem_mask		)
	REG_D_INT  (	memSize,	mem_size		)
	REG_D_INT  (	modelCPU,	cpu_model		)
	REG_D_INT  (	modelFPU,	fpu_model		)
	REG_D_SWORD(	firmware,	firmware		)
	REG_O_SWORD(	nullINTA,	nullINTA		)

	REG_BOOLEAN(	traceCPU,	cpu_trace		)
	REG_BOOLEAN(	traceToFile,	cpu_trace2file		)
	REG_D_INT  (	traceLoc1,	cpu_trace_loc1		)
	REG_D_INT  (	traceMap,	cpu_trace_map		)
	REG_D_INT  (	tracePmask,	cpu_trace_pmask		)
	REG_H_INT  (	traceTrap,	cpu_trace_trap		)
	REG_BOOLEAN(	traceUnimp,	cpu_traceUnimp		)
	REG_BOOLEAN(	traceDevice,	dev_io_trace		)
#if defined(TARGET_MV)
	REG_BOOLEAN(	traceIOC,	cpu_traceIOC		)
	REG_BOOLEAN(	traceFaults,	cpu_traceFaults		)
	REG_BOOLEAN(	tracePageFaults,cpu_tracePageFaults	)
	REG_BOOLEAN(	traceSysCalls,	cpu_traceSysCalls	)
	REG_BOOLEAN(	IOCextDCH,	IOC_extDCH		)
	REG_BOOLEAN(	ATU,		CPUstate.ATUenabled	)
	REG_INT    (	TLB,		CPUstate.TLBsize, 10, 5	)
	REG_D_INT  (	IOCs,		IOC_count		)
#endif
	REG_BOOLEAN(	CIS,		CISenabled		)
	REG_H_INT  (	CISmask,	CISmask			)
#if defined(TARGET_MV)
	REG_BOOLEAN(	DIS,		DISenabled		)
#endif
	REG_BOOLEAN(	EIS,		EISenabled		)
#if defined(TARGET_MV)
	REG_BOOLEAN(	GIS,		GISenabled		)
	REG_BOOLEAN(	IIS,		IISenabled		)
	REG_BOOLEAN(	JPIS,		JPenabled		)
	REG_BOOLEAN(	SYC,		SYCenabled		)

	REG_D_INT  (	SSPT,		SSPT_pages		)
#endif
	REG_O_INT  (	pmask,		pmask			)
	REG_O_SWORD(	SP,		sp			)
	REG_O_SWORD(	switches,	swr			)

//$$$	REG_INT    (	Nova,		cpu_cpu,	 2,	_CPU_NOVA_		)
//$$$	REG_INT    (	S120,		cpu_cpu,	 2,	_CPU_ECLIPSE_120_	)
//$$$	REG_INT    (	S140,		cpu_cpu,	 2,	_CPU_ECLIPSE_140_	)
#if defined(TARGET_MV)
	REG_INT    (	MV,		cpu_cpu,	 2,	_CPU_MV_		)
#endif
	REG_INT    (	mem64KW,	cpu_cpu,	 2,	_CPU_64KW_		)
	REG_INT    (	OSmode,		cpu_cpu,	 2,	_CPU_OS_		)
	REG_INT    (	HawkSupport,	cpu_cpu,	 2,	_CPU_HAWK_		)
	REG_INT    (	CharacterIS,	cpu_cpu,	 2,	_CPU_CIS_		)
	REG_INT    (	CommercialIS,	cpu_cpu,	 2,	_CPU_EIS_		)
	REG_INT    (	mapped,		cpu_cpu,	 2,	_CPU_MAPPED_		)

	REG_BOOLEAN(	trapEclipse,	cpu_trap_eclipse	)
	REG_BOOLEAN(	trapMV,		cpu_trap_mv		)

	REG_D_INT  (	dnum,		mmpu_dnum		)
	REG_D_INT  (	pnum,		mmpu_pnum		)
	REG_D_INT  (	dmax,		mmpu_dnum_max		)
	REG_D_INT  (	pmax,		mmpu_pnum_max		)
	REG_H_INT  (	mmpuStatus,	mmpu_status		)
	REG_D_INT  (	mmpuMemSize,	mmpu_mem_size		)
	REG_O_INT  (	mmpuAddress,	mmpu_v_addr		)
	REG_H_INT  (	mmpuCode,	mmpu_v_code		)
	REG_O_INT  (	mmpuPC,		mmpu_v_pc		)


#define	REG_D_UINT64( name, var )	, { DRDATAD( name, var, 64, NULL ) }

	REG_D_UINT64(	TLB.count,	ATUcount		)
	REG_D_UINT64(	TLB.unmapped,	TLBunmapped		)
	REG_D_UINT64(	TLB.hit,	TLBhit			)
	REG_D_UINT64(	TLB.miss,	TLBmiss			)

	REG_D_UINT64(	instFaultsHits,	MVfaultContext.hits	)

	REG_BOOLEAN(	FIP.trace,	FIP.trace		)
	REG_D_INT   (	FIP.fixed,	FIP.fixed		)
	REG_D_INT   (	FIP.stack,	FIP.stack		)
	REG_D_INT   (	FIP.float,	FIP.fp			)
	REG_D_INT   (	FIP.decimal,	FIP.decimal		)
	REG_H_INT   (	FIP.mask,	FIP.mask		)
	REG_D_INT   (	FIP.offset,	FIP.offset		)

	REG_O_LWORD(	SBR0,		SBR[0]			)
	REG_O_LWORD(	SBR1,		SBR[1]			)
	REG_O_LWORD(	SBR2,		SBR[2]			)
	REG_O_LWORD(	SBR3,		SBR[3]			)
	REG_O_LWORD(	SBR4,		SBR[4]			)
	REG_O_LWORD(	SBR5,		SBR[5]			)
	REG_O_LWORD(	SBR6,		SBR[6]			)
	REG_O_LWORD(	SBR7,		SBR[7]			)

        REG_D_UINT64(   restarts,       instRestarts            )
	REG_D_UINT64(	instTime	, instAvgTime		)

	SREG_BOOLEAN(	SECRETCONTESTFIX, CPU_secretCONTESTfix	)
	SREG_BOOLEAN(	SECRETDUARTFIX  , CPU_secretDUARTfix	)

#endif	// _NOT_YET_

	REG_END


#endif	//%%%

/*--------------------------------------------------------------------------------------*/
/*  The following macros are defined in CPU.H to allow external routines to safely		*/
/*  access the internal machine state.													*/
/*																						*/
/*  Redefine them as necessary for internal access in this module.						*/
/*--------------------------------------------------------------------------------------*/
	
#undef EA_CURRENT_RING
#if defined TARGET_MV
#define EA_CURRENT_RING		CPU.ATU.currentRing
#define EA_EFFECTIVE_RING	CPU.ATU.effectiveRing
#else
#define EA_CURRENT_RING		0
#endif

#undef PC
#define PC pc

#undef SET_WPC
#define SET_WPC(x) CPU_SET_WPC(x)


/*--------------------------------------------------------------------------------------*/
/*  The following routines allow external routines to safely access the machine state.	*/
/*--------------------------------------------------------------------------------------*/

PUBLIC Byte CPU_GETBYTExx (unsigned address)
	{ return WIDE_INSTRUCTION ? GETBYTE32(address) : GETBYTE(address); }

PUBLIC void CPU_SETBYTExx (unsigned address, Byte datum) 
	{ if WIDE_INSTRUCTION { SETBYTE32(address,datum); } else { SETBYTE(address,datum); } }

PUBLIC S_word CPU_GETMEMxx (unsigned address)
	{ return WIDE_INSTRUCTION ? GETMEM16(address) : GETMEM(address); }

PUBLIC void CPU_SETMEMxx (unsigned address, S_word datum) 
	{ if WIDE_INSTRUCTION { SETMEM16(address,datum); } else { SETMEM(address,datum); } }

PUBLIC unsigned CPU_INST_BP_MASK (void)
	{ return WIDE_INSTRUCTION ? 0xFFFFFFFF : 0x0000FFFF; }

PUBLIC MVREG32	CPU_WFP		    (void)  { return WFP; }
PUBLIC MVREG32	CPU_WSP		    (void)  { return WSP; }
PUBLIC void	CPU_SKIP	    (void)  { SKIP; }
PUBLIC unsigned CPU_EA_CURRENT_RING (void)  { return EA_CURRENT_RING; }
PUBLIC unsigned CPU_PC		    (void)  { return PC; }
PUBLIC unsigned CPU_lastPC	    (void)  { return lastPC; }

#define uSET_WPC(x)	{ PC = ((x) & addrMask_PC) | EA_CURRENT_RING; PURGE_IP; }

PUBLIC void	CPU_SET_WPC	    (unsigned x)
	{
#if 0
	if ((x & MV_VA_M_RING) != EA_CURRENT_RING)
		printf ("\n\r<<<< WARNING: ring violation in SET_WPC @ %o [%d/%d] >>>>\n\r", lastPC,
	MV_VA_RING(EA_CURRENT_RING), MV_VA_RING(x));
#endif
	MVfaultContext.lastPC = lastPC;
	uSET_WPC (x);
/*
**  Touch the location to force any protection faults.  This is necessary so that the
**  fault information reflects the address of the jump instruction.
**
**  Page faults, on the other hand, should reflect the address of the next instruction,
**  so those may or may not be deferred, depending on the host architecture.  Weird.
*/
	CPU.ATU.ignorePageFaults = context.deferJmpPageFault;
	ATU_MAP (ATU_INST, PC);
	CPU.ATU.ignorePageFaults = FALSE;
	}

#if 0
#undef  SET_PC
#define SET_PC(x)	SET_WPC(((x) & addrMask_EA16) | EA_CURRENT_RING)

PUBLIC void	CPU_SET_PC (unsigned x)		{ SET_PC(x); }
#else

PUBLIC void	CPU_SET_PC (unsigned x)
	{
	if ((x & ~addrMask_EA16) != 0)
		printf ("\n\r<<<< WARNING: Large address in SET_PC @%o [%x] >>>>\n\r", lastPC, x);

//	SET_WPC((x & addrMask_EA16) | EA_CURRENT_RING);
	SET_WPC((x) & addrMask_EA16);
	}
#endif

	/*----------------------------------------------*/
	/*		   reloadIP			*/
	/*----------------------------------------------*/

static S_word reloadIP( void )
	{
	unsigned physAddr;

	PC           = EA_CURRENT_RING | (PC & addrMask_PC) ;
	physAddr     = ATU_MAP(ATU_INST, PC) ;
	CPU.IP.next  = mem + physAddr ;
	CPU.IP.words = ~physAddr & MV_VA_M_OFFSET ;
	PC           = EA_CURRENT_RING | ((PC+1) & addrMask_PC) ; /*  handle wrap-around in ring  */
	return *CPU.IP.next++ ;
	}

	/*----------------------------------------------*/
	/*		   getCPUstate			*/
	/*----------------------------------------------*/

PUBLIC void getCPUstate ( void )
	{
	CPUstate.ac0 = WAC(0);
	CPUstate.ac1 = WAC(1);
	CPUstate.ac2 = WAC(2);
	CPUstate.ac3 = WAC(3);
	CPUstate.wsp = WSP;
	CPUstate.wfp = WFP;
	CPUstate.wsb = WSB;
	CPUstate.wsl = WSL;
	CPUstate.psr = PSR;
	CPUstate.ATUenabled = CPU.ATU.enabled;
	CPUstate.TLBsize    = CPU.TLB.size;
	CPUstate.pc  = PC;
	CPUstate.carry = CARRY_VALUE(1,0);
	}

	/*----------------------------------------------*/
	/*		   setCPUstate			*/
	/*----------------------------------------------*/

PUBLIC void setCPUstate ( VOID )
	{
	int i;

	setupAddrMasks ();
	SET_WAC(0, CPUstate.ac0);
	SET_WAC(1, CPUstate.ac1);
	SET_WAC(2, CPUstate.ac2);
	SET_WAC(3, CPUstate.ac3);
	SET_WSP(   CPUstate.wsp);
	SET_WFP(   CPUstate.wfp);
	SET_WSB(   CPUstate.wsb);
	SET_WSL(   CPUstate.wsl);
	SET_PSR(   CPUstate.psr);
	ATUenable (CPUstate.ATUenabled);
	TLBsetup(  CPUstate.TLBsize);
	EA_CURRENT_RING = EA_EFFECTIVE_RING = CPUstate.pc & MV_VA_M_RING;
	SET_SBR(EA_CURRENT_RING);
	setupCTXcontrol (CTXcontrol);

	if (IOC_count < 1) IOC_count = 1;
	if (IOC_count > IOC_COUNT) IOC_count = IOC_COUNT;
	for (i = 0        ; i < IOC_count; i++) IOC[i].enabled = TRUE ;
	for (i = IOC_count; i < IOC_COUNT; i++) IOC[i].enabled = FALSE ;
	uSET_WPC(CPUstate.pc);
	SET_CARRY(CPUstate.carry);
	physicalMemorySize = mmpu_mem_size << 10;
	}


	/*--------------------------------------------------------------*/
	/*			 setupCTXcontrol			*/
	/*--------------------------------------------------------------*/

PRIVATE VOID setupCTXcontrol ( int code )
	{
	if (code != context.code)
		{
		memset ( &context, 0, sizeof context);
		context.code = code;

		switch (code)
			{

		case CTX_MV8000:
			context.regOffset = 2;
			context.faultCode = 0;
			context.PCoffset  = 24;
			context.eMV	  = 20;
			context.deferJmpPageFault = TRUE;
			break;

		case CTX_MV7800:
		case CTX_MV10000:
		default:
			context.regOffset = 0;
			context.faultCode = 0;
			context.PCoffset  = 12;
			context.eMV	  = 18;
			break;
			}
		}
	}


	/*--------------------------------------------------------------*/
	/*			 setupAddrMasks				*/
	/*--------------------------------------------------------------*/

PRIVATE VOID setupAddrMasks ( void )
	{
	if (CPU_IS_ANY_MV) {
		addrMask_DCH	= 0x0000FFFF;
		addrMask_EA16	= 0x00007FFF;
		addrMask_PC	= EA_M_ADDRESS;
	} else if (CPU_IS_ANY_NOVA && CPU_IS_64KW) {
		addrMask_DCH	= 0177777;	/*  64KW  */
		addrMask_EA16	= 0177777;
		addrMask_PC	= 0177777;
	} else {
		addrMask_DCH	= 0077777;	/*  32KW  */
		addrMask_EA16	= 0077777;
		addrMask_PC	= 0077777;
		}
	}


/************************************************************************/
/*	secret Nova 4 and Eclipse S/140 diagnostic instruction code	*/
/************************************************************************/


	/*--------------------------------------------------------------*/
	/*			     cpu_blink				*/
	/*--------------------------------------------------------------*/

PRIVATE void cpu_blink( VOID_PROTO )
	{
	/*--------------------------------------------------------------*/
	/*  Blink console light for approximately 26 milliseconds	*/
	/*--------------------------------------------------------------*/

	}	/*  end of 'cpu_blink'  */


	/*--------------------------------------------------------------*/
	/*			     cpu_psmar				*/
	/*--------------------------------------------------------------*/

PRIVATE void cpu_psmar( VOID_PROTO )
	{
	/*--------------------------------------------------------------*/
	/*  Nova 4 and Eclipse S/140 load power supply margin register	*/
	/*--------------------------------------------------------------*/
	/*
		enter:   accumulator value:

		0	must be one
		1:7	must be zeros
		8	margin +5 volts -10 %
		9	margin +5 volts + 5 %
		10	margin +12 volds -1 volt
		11	margin +12 volts +1 volt
		12	margin -5 volts -10 %
		13	margin -5 volts + 5 %
		14	disable the power ok detector
		15	shut down power supply for 2 seconds

		accumulators unchanged
	 */
	}	/*  end of 'cpu_psmar'  */


	/*--------------------------------------------------------------*/
	/*			  cpu_memory_size			*/
	/*--------------------------------------------------------------*/

PRIVATE void cpu_memory_size( VOID_PROTO )
	{
	S_word		tmp ;
	/*
		enter:

		AC0	first logical address
		AC1	second logical address
		AC2	repeat count (count down to zero)

		exit:

		AC0	<unchanged>
		AC1	<unchanged>
		AC2	zero

	 */

	for ( ; AC2 != 0 ; SET_AC(2, MASK_AC( (AC2 - 1) ) ) )
		{
		tmp = GETMEM( AC0 ) ;
		tmp = GETMEM( AC1 ) ;
		}
	}	/*  end of 'cpu_memory_size'  */


	/*--------------------------------------------------------------*/
	/*			     cpu_gallop				*/
	/*--------------------------------------------------------------*/

PRIVATE void cpu_gallop( VOID_PROTO )
	{
	/*
		enter:

		AC0	<unused>
		AC1	<unused>
		AC2	number of elements upon entry
		AC3	complement of background data upon entry

		SP	used by microcode but is preserved

		good exit:

		AC0	<unchanged>
		AC1	<unchanged>
		AC2	complement of background data
		AC3	complement of background data

		bad exit:

		AC0	<unchanged>
		AC1	<unchanged>
		AC2	bad data
		AC3	expected data value

		called from MAP A, uses MAP B
	 */
	}	/*  end of 'cpu_gallop'  */


	/*--------------------------------------------------------------*/
	/*			      cpu_cntst				*/
	/*--------------------------------------------------------------*/

PRIVATE void cpu_cntst( VOID_PROTO )
	{
	/*
		AC2	000040
		AC3	assembly language return address(?)
	 */
	}	/*  end of 'cpu_cntst'  */



/************************************************************************/
/*				  MAP code				*/
/************************************************************************/

/*
	Minimalist memory mapping and protection subsystem
	==================================================

	  memory access attribute determination:					
									
		   RP		   WP		attributes		
		-------		-------		----------		
		   NULL		   NULL		validity protected	
		   NULL		!= NULL		read protected		
		!= NULL		   NULL		write protected		
		!= NULL		!= NULL		read/write access	

	Map interface routines:

	mmpu_dev_protect()
	mmpu_violation()
	mmpu_read_map()
	mmpu_load_map()
	mmpu_set_map()
	mmpu_reset()
	mmpu_init()


	Map interface macros:

	GETMEM( x )
	SETMEM( x, y )
	PMEM_XCREMENT( x, op )
      [ PMEM_EXECUTE( x ) ]
	DMEM_READ( x )
	DMEM_WRITE( x )

	MMPU_GET_PMAP( x )
	MMPU_SET_PMAP( x )
	MMPU_GET_DMAP( x )
	MMPU_SET_DMAP( x )

	PMEM_READ_VALID( x )
	PMEM_WRITE_VALID( x )
	DMEM_READ_VALID( x )
	DMEM_WRITE_VALID( x )

	MMPU_PMAP_ENABLED
	MMPU_DMAP_ENABLED

	MMPU_LEF_ENABLED
	MMPU_IO_PROTECTED
	MMPU_DEFER_PROTECTED
	MMPU_AUTOINDEX_PROTECTED
	MMPU_ECLIPSE_PROTECTED
	MMPU_MV_PROTECTED
	

	MMPU_SET_BITS( x )
	MMPU_CLEAR_BITS( x )

 */


#define	MMPU_ENTRY( f, d )	{ f, d },

static struct	{
		int		flag ;
		char *		desc ;
		}    mmpu_display_status_table [] =
			{
			MMPU_ENTRY( -1,			"protection" )
			MMPU_ENTRY( MMPU_S_READ,	"R" )
			MMPU_ENTRY( MMPU_S_WRITE,	"W" )
			MMPU_ENTRY( MMPU_S_VALIDITY,	"V" )
			MMPU_ENTRY( MMPU_S_EXECUTE,	"X" )
			MMPU_ENTRY( MMPU_S_INDIRECT,	"Ind" )
			MMPU_ENTRY( MMPU_S_AUTOINDEX,	"Auto" )
			MMPU_ENTRY( MMPU_S_IO,		"IO" )
			MMPU_ENTRY( MMPU_S_ECLIPSE,	"Ecl" )
			MMPU_ENTRY( MMPU_S_MV,		"MV" )
			MMPU_ENTRY( -1,			"violation" )
			MMPU_ENTRY( MMPU_V_READ,	"R" )
			MMPU_ENTRY( MMPU_V_WRITE,	"W" )
			MMPU_ENTRY( MMPU_V_DREAD,	"DR" )
			MMPU_ENTRY( MMPU_V_DWRITE,	"DW" )
			MMPU_ENTRY( MMPU_V_VALIDITY,	"V" )
			MMPU_ENTRY( MMPU_V_EXECUTE,	"X" )
			MMPU_ENTRY( MMPU_V_INDIRECT,	"Ind" )
			MMPU_ENTRY( MMPU_V_AUTOINDEX,	"Auto" )
			MMPU_ENTRY( MMPU_V_IO,		"IO" )
			MMPU_ENTRY( MMPU_V_ECLIPSE,	"Ecl" )
			MMPU_ENTRY( MMPU_V_MV,		"MV" )
			MMPU_ENTRY( -1,			"flags" )
			MMPU_ENTRY( MMPU_S_INT_IN_USER,	"IU" )
			MMPU_ENTRY( MMPU_S_LEF,		"LEF" )
			MMPU_ENTRY( -1,			NULL )
			} ;



void map_disable ( void )
	{
	// MAP_CLEAR_BITS( EMAP_S_MPN )
	MMPU_SET_PMAP( 0 ) ;
	DEV_SET_INTR( INT_NO_ION_PENDING ) ;
	ion_defer = INT_NO_ION_PENDING ;
	}

int map_violation( int code )
	{
	int		map_bit ;
	int		map_pbit ;
	int		map_pc ;

	map_bit	= 0 ;
#ifdef _NOT_YET_
	map_status &= ~(EMAP_S_SC | EMAP_S_LEF) ;
	if ( CPU_IS_ANY_ECLIPSE )
		{
		/*------------------------------------------------------*/
		/*			E c l i p s e			*/
		/*------------------------------------------------------*/

		map_status  &= ~(EMAP_S_SC | EMAP_S_LEF);
		if ( dev_intr & INT_SINGLE_CYCLE )
			{
			MAP_SET_BITS( EMAP_S_SC )
			}

		switch ( code )
			{
		case MMPU_V_IO :
			map_bit = EMAP_V_IO ;
			if ( ! (mmpu_status & MMPU_S_IO) )
				{
				MMPU_CLEAR_BITS( code )
				return ( 0 ) ;
				}
			break ;

		case MMPU_V_WRITE:
			map_bit = EMAP_V_WP ;
			if ( ! (mmpu_status & MMPU_S_WRITE) )
				{
				MMPU_CLEAR_BITS( code )
				return ( 0 ) ;
				}
			break ;

		case (MMPU_V_VALIDITY | MMPU_V_WRITE) :
			if ( CPU_IS_ECLIPSE_S280_C380 )
				{
				map_bit = EMAP_V_WP ;
				MAP_CLEAR_BITS( (EMAP_S_LEF | EMAP_S_IO | EMAP_S_WP | EMAP_S_INDIRECT) )
				MMPU_CLEAR_BITS( (MMPU_S_LEF | MMPU_S_IO | MMPU_S_WRITE | MMPU_S_VALIDITY | MMPU_S_INDIRECT) )

				MAP_CLEAR_BITS( (EMAP_V_IO | EMAP_V_WP | EMAP_V_INDIRECT | EMAP_S_LEF) )
				MAP_SET_BITS( map_bit )
				return ( 1 ) ;
				}
		case (MMPU_V_VALIDITY | MMPU_V_READ) :
		case MMPU_V_VALIDITY :
			if ( map_status & EMAP_S_SC )
				{
				return ( 0 ) ;
				}
			/*  no bit for this - absence of bit indicates validity fault  */
			MAP_CLEAR_BITS( (EMAP_S_LEF | EMAP_S_IO | EMAP_S_WP | EMAP_S_INDIRECT) )
			MMPU_CLEAR_BITS( (MMPU_S_LEF | MMPU_S_IO | MMPU_S_WRITE | MMPU_S_VALIDITY | MMPU_S_INDIRECT) )
			break ;

		case MMPU_V_DREAD:
			MMPU_CLEAR_BITS( code )
			return ( 0 ) ;		/*  ignore DCH map errors  */

		case MMPU_V_DWRITE :
			MMPU_CLEAR_BITS( code )
			return ( 0 ) ;		/*  ignore DCH map errors  */

		case MMPU_V_INDIRECT :
			map_bit = EMAP_V_INDIRECT ;
			if ( ! MMPU_PMAP_ENABLED )
				{
				/*  unmapped mode: force return from 'emulate'  */
				return ( -1 ) ;
				}
			if ( ! (mmpu_status & MMPU_S_INDIRECT) )
				{
				MMPU_CLEAR_BITS( code )
				return ( 0 ) ;
				}
			break ;

		default :
			/*  display error message!  */
			printf( "\r\n<<< invalid 'map_violation' code: 0x%08x >>> \r\n", code ) ;
			if ( dev_intr & INT_SINGLE_CYCLE )
				{
				return ( 0 ) ;
				}
			return ( -1 ) ;		/*  Tell the operator!  */
			}
		if ( ! MMPU_PMAP_ENABLED )
			{
			/*  how can this be - is this a valid condition?  */
			printf( "\r\n<<< map not enabled - violation code: 0x%08x >>> \r\n", code ) ;
			return ( 0 ) ;
			}

		/*  clear other status bits
		 *  add in ours
		 *  violation clears LEF mode according to diagnostics
		 */

		MAP_CLR_BITS( (EMAP_V_IO | EMAP_V_WP | EMAP_V_INDIRECT | EMAP_S_LEF) ) ;
		MAP_SET_BITS( map_bit ) ;
		}
#endif	// _NOT_YET_
	return(1);  /*  abort current instruction, set MMPU violation flag, resume execution  */
	}

	/*==============================================================*/
	/*			    mmpu_display_status			*/
	/*==============================================================*/

PUBLIC void mmpu_display_status( FILE * fp )
	{
	int			a ;

	fp = (fp)? fp : stdout ;
	fprintf( fp, "pnum: %d,  dnum: %d ", mmpu_pnum, mmpu_dnum ) ;
	for ( a = 0 ; mmpu_display_status_table[a].desc != NULL ; a++ )
		{
		if (mmpu_display_status_table[a].flag == -1)
			{ fprintf( fp, "\n%s: ", mmpu_display_status_table[a].desc ) ; }
		else if (mmpu_status & mmpu_display_status_table[a].flag)
			{
			fprintf( fp, " " ) ;
			fprintf( fp, mmpu_display_status_table[a].desc ) ;
			}
		}
	}


	/*==============================================================*/
	/*			    mmpu_violation			*/
	/*==============================================================*/

PUBLIC S_word * mmpu_violation( int code, int addr )
	{
	int		a ;

	/*--------------------------------------------------------------*/
	/*  Low-level MMPU violation handler.				*/
	/*								*/
	/*  Macros do not "know" about validity violations, so check	*/
	/*  read and write errors for validity protect errors and	*/
	/*  change the incoming code accordingly.			*/
	/*								*/
	/*  WARNING: original 'code' value needs to be retained so we	*/
	/*	     don't overwrite phantom non-existant 'read' area.	*/
	/*--------------------------------------------------------------*/

	/*  determine if read or write error is really validity error	*/

	mmpu_v_code = code ;			/*  set internal code	*/
	mmpu_status |= MMPU_S_VALIDITY ;	/*  force VP check	*/
	a = 0 ;					/*  assume no error	*/

	if ((code == MMPU_V_WRITE) || (code == MMPU_V_READ))
	   if (! PMEM_WRITE_VALID(addr))
	      if (! PMEM_READ_VALID(addr))
		{ mmpu_v_code = MMPU_V_VALIDITY ; }

	switch ( mmpu_v_code )
		{
	case MMPU_V_READ :	a = MMPU_S_READ ;
				mmpu_t = mmpu_pwr[ (addr >> 10) ] ;	break ;
	case MMPU_V_WRITE :	a = MMPU_S_WRITE ;
				mmpu_t = mmpu_prd[ (addr >> 10) ] ;	break ;
	case MMPU_V_DREAD :	a = MMPU_S_DREAD ;
				mmpu_t = &mem[ MMPU_NON_READ  << MMPU_PHYS_SHIFT ] ;	break ;
	case MMPU_V_DWRITE :	a = MMPU_S_DWRITE ;
				mmpu_t = &mem[ MMPU_NON_WRITE << MMPU_PHYS_SHIFT ] ;	break ;
	case MMPU_V_VALIDITY :	a = MMPU_S_VALIDITY ;			break ;
	case MMPU_V_EXECUTE :	a = MMPU_S_EXECUTE ;			break ;
	case MMPU_V_INDIRECT :	a = MMPU_S_INDIRECT ;			break ;
	case MMPU_V_AUTOINDEX :	a = MMPU_S_AUTOINDEX ;			break ;
	case MMPU_V_IO :	a = MMPU_S_IO ;				break ;
		}

	if (! (code & MMPU_V_MASK))		/*  unknown event?	*/
		{ printf( "\r\n<<< illegal MMPU violation code: 0x%08x >>> \r\n", code ) ; }

	if (mmpu_status & a)
		{
		mmpu_status = (mmpu_status & ~MMPU_V_MASK) | mmpu_v_code ;	/*  set updated violation flag  */

		mmpu_v_addr = MASK_AC( addr ) ;		/*  save violation info	*/
		mmpu_v_pc   = MASK_AC( PC   ) ;

		if (! MMPU_PMAP_ENABLED)		/*  WTF - unmmapped!	*/
			{
			/*  tell user in all cases  */
			longjmp( cpu_jmp_fault, RET_MAP_VIOLATION ) ;
			}

		/*  call appropriate CPU's map violation handler, if return is:
		 *
		 *    < 0	stop CPU execution, return RET_MAP_VIOLATION
		 *	0	continue execution; return S_word * to wp or rp area based
		 *		on violation code
		 *    > 0	abort current instruction; restart at start of
		 *		instruction execution loop; set MMPU violation flag;
		 *		inhibit interrupts via MAP defer
		 */

//%%%
		a = MAP_VIOLATION( mmpu_v_code ) ;

		DEV_CLEAR_INTR( INT_SINGLE_CYCLE ) ;	/*  clear any single-cycle mode	*/

		if (a < 0)
			{ 
			longjmp( cpu_jmp_fault, RET_MAP_VIOLATION ) ;	/*  exit 'execute' - with return code  */
			}
		if (a > 0)
			{
			DEV_CLEAR_INTR( INT_NO_ION_MAP_DEFER ) ;/*  set MAP defer ints flag	*/
			DEV_SET_INTR( INT_MAP ) ;		/*  set trap flag for CPU.C	*/
			DEV_UPDATE_INTR ;			/*  update interrupt system	*/
			ABORT_INSTRUCTION			/*  abort current instruction - start again  */
			}
		mmpu_t = (S_word *) &mem[ ((code & (MMPU_V_WRITE | MMPU_V_DWRITE))? MMPU_NON_WRITE : MMPU_NON_READ) << MMPU_PHYS_SHIFT ] ;
		}
	return ( mmpu_t ) ;
	}	/*  end of 'mmpu_violation'  */


	/*==============================================================*/
	/*			  mmpu_prd_violation			*/
	/*==============================================================*/

PUBLIC S_word * mmpu_prd_violation( int addr )
	{
	return ( mmpu_violation(MMPU_V_READ,addr) ) ;
	}


	/*==============================================================*/
	/*			  mmpu_pwr_violation			*/
	/*==============================================================*/

PUBLIC S_word * mmpu_pwr_violation( int addr )
	{
	return ( mmpu_violation(MMPU_V_WRITE,addr) ) ;
	}	/*  end of 'mmpu_pwr_violation'  */


	/*==============================================================*/
	/*			  mmpu_drd_violation			*/
	/*==============================================================*/

PUBLIC S_word * mmpu_drd_violation( int addr )
	{
	return ( mmpu_violation(MMPU_V_DREAD,addr) ) ;
	}


	/*==============================================================*/
	/*			  mmpu_dwr_violation			*/
	/*==============================================================*/

PUBLIC S_word * mmpu_dwr_violation( int addr )
	{
	return ( mmpu_violation(MMPU_V_DWRITE,addr) ) ;
	}


	/*==============================================================*/
	/*			     mmpu_set_map			*/
	/*==============================================================*/

PUBLIC int mmpu_set_map( int mapNum )
	{
	/*--------------------------------------------------------------*/
	/*  Set the current program or data channel map to the map	*/
	/*  whose number is specified.					*/
	/*--------------------------------------------------------------*/

	if ( ((mapNum >= 0) && (mapNum <= mmpu_pnum_max))
				||
	     ((mapNum >= MMPU_DCH_OFFSET) && (mapNum <= (MMPU_DCH_OFFSET + mmpu_dnum_max))) )
		{
		if (mapNum < MMPU_DCH_OFFSET)
			{ MMPU_SET_PMAP( mapNum ) }
		else
			{ MMPU_SET_DMAP( (mapNum - MMPU_DCH_OFFSET) ) }
		return ( mapNum ) ;
		}
	return ( -1 ) ;
	}


	/*==============================================================*/
	/*			    mmpu_read_map			*/
	/*==============================================================*/

PUBLIC int mmpu_read_map( int mapNum, int logPage )
	{
	int		physPage ;

	/*--------------------------------------------------------------*/
	/*  Get physical page and attributes of logical page and map	*/
	/*  specified.							*/
	/*								*/
	/*  enter:	mapNum	map number (0-mmpu_pnum_max or		*/
	/*			MMPU_DCH_OFFSET-(mmpu_dnum_max+OFFSET))	*/
	/*		logPage	logical page number (0 - (31 or 63))	*/
	/*								*/
	/*  return:	   -1	invalid map number,			*/
	/*			invalid logical page number, or		*/
	/*			invalid physical page number		*/
	/*		!= -1	page attributes + number		*/
	/*								*/
	/*								*/
	/*								*/
	/*  Note that RP or WP might point to the "dummy" pages, not	*/
	/*  "real" user memory pages, in case non-existant memory	*/
	/*  is referenced.						*/
	/*--------------------------------------------------------------*/

	physPage = -1 ;
	if ( ((mapNum >= 0) && (mapNum <= mmpu_pnum_max))
				||
	     ((mapNum >= MMPU_DCH_OFFSET) && (mapNum <= (MMPU_DCH_OFFSET + mmpu_dnum_max))) )
	    if ((logPage >= 0) && (logPage < mmpu_log_pages))
		{ physPage = mmpu_maps[ mapNum ][ logPage ] ; }  /*  attributes + physical page #  */
	return ( physPage ) ;
	}


	/*==============================================================*/
	/*			    mmpu_load_map			*/
	/*==============================================================*/

PUBLIC int mmpu_load_map( int mapNum, int logPage, int physPage )
	{
	S_word *	rp ;
	S_word *	wp ;

	/*--------------------------------------------------------------*/
	/*  Set logical page to physical page map with attributes.	*/
	/*								*/
	/*  enter:	mapNum	map number (0-mmpu_pnum_max or		*/
	/*			MMPU_DCH_OFFSET-(mmpu_dnum_max+OFFSET))	*/
	/*		logPage	logical page number (0 - 31 or 63)	*/
	/*		physPage physical page number (0-(mmpu_size-1))	*/
	/*			plus page attributes			*/
	/*								*/
	/*  return:	-1	invalid map number,			*/
	/*			invalid logical page number,		*/
	/*			invalid physical page number		*/
	/*		!= -1	operation performed okay, 'physPage'	*/
	/*			with page attributes returned 		*/
	/*								*/
	/*  Notes:	Allow unmapped pages to be modified(!)		*/
	/*								*/
	/*		Non-existant memory check is performed here	*/
	/*		and pointers adjusted to point to dummy read	*/
	/*		or write memory areas as needed.  No indicator	*/
	/*		given just [like real hardware(!)].		*/
	/*								*/
	/*		Page attributes checked in the following order:	*/
	/*								*/
	/*		MMPU_A_VP	validity protected		*/
	/*		MMPU_A_WP	write protected			*/
	/*		MMPU_A_RP	read protected			*/
	/*		MMPU_A_EP	execute protected		*/
	/*								*/
	/*		Only one attribute will be set even though	*/
	/*		multiple attributes specified.			*/
	/*								*/
	/*		Return values of < 0 may occur if 32-bit ints	*/
	/*		are used and MMPU_A_RP is 0x80000000, so test	*/
	/*		explictly for -1 error condition not just < 0.	*/
	/*--------------------------------------------------------------*/

	if ( ((mapNum >= 0) && (mapNum <= mmpu_pnum_max))
				||
	     ((mapNum >= MMPU_DCH_OFFSET) && (mapNum <= (MMPU_DCH_OFFSET + mmpu_dnum_max))) )
	   if ((logPage >= 0) && (logPage < mmpu_log_pages))
	      if (CPU_IS_ANY_MV || ! (physPage & ~(MMPU_A_VP | MMPU_A_WP | MMPU_A_RP | MMPU_PHYS_MASK)) )
		{
		if ((physPage & MMPU_PHYS_MASK) >= mmpu_mem_size)
			{
			/*  physical memory does NOT exist - point to	*/
			/*  dummy read and write pages			*/

			rp = &mem[ MMPU_NON_READ  << MMPU_PHYS_SHIFT ] ;
			wp = &mem[ MMPU_NON_WRITE << MMPU_PHYS_SHIFT ] ;
			}
		else
			{
			/*  physical memory exists - point to real mem	*/

			wp = rp = &mem[ (physPage & MMPU_PHYS_MASK) << MMPU_PHYS_SHIFT ] ;
			if (CPU_IS_ANY_MV) wp = rp = &mem[ physPage << MMPU_PHYS_SHIFT ] ;
			}

		/*  insure only one attribute - WP, VP, RP or EP - gets set  */

		if (physPage & MMPU_A_VP)
			{
			physPage &= ~(MMPU_A_WP | MMPU_A_RP | MMPU_A_EP) ;
			rp = wp = NULL ;
			}
		else if (physPage & MMPU_A_WP)
			{
			physPage &= ~(MMPU_A_VP | MMPU_A_RP | MMPU_A_EP) ;
			wp = NULL ;
			}
		else if (physPage & MMPU_A_RP)
			{
			physPage &= ~(MMPU_A_WP | MMPU_A_WP | MMPU_A_EP) ;
			rp = NULL ;
			}
		else if (physPage & MMPU_A_EP)
			{
			physPage &= ~(MMPU_A_VP | MMPU_A_WP | MMPU_A_RP) ;
			/*  (how do we indicate execute protect in our "fast" pointer-based system?)  */
			}

		mmpu_mapsrd[ mapNum ][  logPage                        ] = rp ;		/*  set read array pointers	*/
		mmpu_mapsrd[ mapNum ][ (logPage + mmpu_log_pages) % 64 ] = rp ;		/*  (and 64KW/indirect trick)	*/

		mmpu_mapswr[ mapNum ][  logPage                        ] = wp ;		/*  set write array pointers	*/
		mmpu_mapswr[ mapNum ][ (logPage + mmpu_log_pages) % 64 ] = wp ;		/*  (and 64KW/indirect trick)	*/

		mmpu_maps[ mapNum ][  logPage                        ] = physPage ;	/*  attributes + physical page #  */
		mmpu_maps[ mapNum ][ (logPage + mmpu_log_pages) % 64 ] = physPage ;	/*  attributes + physical page #  */
		return ( physPage ) ;
		}
	return ( -1 ) ;
	}	/*  end of 'mmpu_load_map'  */


	/*==============================================================*/
	/*			    mmpu_dev_protect			*/
	/*==============================================================*/

PUBLIC Boolean mmpu_dev_protect( int device, int new_value ) 
	{
	/*--------------------------------------------------------------*/
	/*  get/set I/O protection for specific device.			*/
	/*								*/
	/*  enter:	device		device code in question		*/
	/*		new_value	< 0 == don't modify value;	*/
	/*				  0 == set to FALSE;		*/
	/*				> 0 == set to TRUE		*/
	/*								*/
	/*  return:	-1		invalid device code		*/
	/*		Boolean		old device protect value	*/
	/*--------------------------------------------------------------*/

	if ( (device >= 0) && (device <= 63) )
		{
		register Boolean	tmp ;

		tmp = mmpu_io_prot[ device ] ;
		if (new_value >= 0)
			{ mmpu_io_prot[ device ] = (new_value > 0)? TRUE : FALSE ; }
		return ( tmp ) ;
		}
	return ( -1 ) ;		/*  invalid device code  */
	}

		/*----------------------------------------------*/
		/*		 mmpu_reset_unmapped		*/
		/*----------------------------------------------*/

	PRIVATE void mmpu_reset_unmapped( void )
		{
		int	a ;

		/*------------------------------------------------------*/
		/*  [re]set unmapped memory map pages based on		*/
		/*  'mmpu_log_pages' logical size.			*/
		/*							*/
		/*  Used by mmpu_reset routine and by NIOP CPU 32/64KW	*/
		/*  logical memory size change code.			*/
		/*------------------------------------------------------*/

		for ( a = 0 ; a < 64 ; a++ )
			{
			mmpu_load_map(               0, (a % mmpu_log_pages), (a % mmpu_log_pages) ) ;
			mmpu_load_map( MMPU_DCH_OFFSET, (a % mmpu_log_pages), (a % mmpu_log_pages) ) ;
			}
		}


	/*==============================================================*/
	/*			      mmpu_reset			*/
	/*==============================================================*/

PUBLIC int mmpu_reset( VOID_PROTO )
	{
	/*
	log 31 --> phys 31
	set unmapped PMAP mode
	set unmapped DCH  mode

			pmax	dmax
			----	----
	Nova 840	  1	  1
	Nova 3 & 4	  2	  2
	S/140		  2	  4
	S/120		  4	  4

	Also update the unmapped map values in case we are unmapped system
	transitioning from 32KW to 64KW mode, or vise versa.
	 */
	/*  what about if non-existant changes - change automatically?  */

#ifdef	TARGET_MV
	if (CPU_IS_ANY_MV) {
		ATUenable (FALSE);
		MVdeferCount = MVdeferATUoff;
		mmpu_pnum_max  = 1;
		mmpu_dnum_max  = 1;
		mmpu_log_pages = 64;
		setupAddrMasks ();
	} else
#endif  /*  TARGET_MV  */

	if (CPU_IS_ANY_ECLIPSE)
		{
		mmpu_status &= (MMPU_S_IO | MMPU_S_WRITE | MMPU_S_INDIRECT | MMPU_S_VALIDITY) ;
		mmpu_status = MMPU_S_VALIDITY ;
		mmpu_pnum_max = (CPU_IS_ECLIPSE_S140)? 2 : 4 ;
		mmpu_dnum_max =  4 ;
		indirect_max  = 13 ;
		mmpu_log_pages= 32 ;
		if (! CPU_IS_MAPPED)
			{
			mmpu_pnum_max = 0 ;
			mmpu_dnum_max = 0 ;
			}
		}
	else if (CPU_IS_ANY_NOVA)
		{
		mmpu_status = 0 ;		/*  Eclipse needs to restore certain bits depending upon model #  */
		mmpu_pnum_max =  1 ;
		mmpu_dnum_max =  1 ;
		indirect_max  = 14 ;
		mmpu_log_pages= 32 ;	/*  maybe don't set this if Bytronix 64K or Fairchild 9445 map?  */
		if ( ! CPU_IS_MAPPED )
			{
			mmpu_pnum_max = 0 ;
			mmpu_dnum_max = 0 ;
			}
		}
	else
		{
		/*  WTF - unknown CPU configuration!  */
		return ( -1 ) ;
		}

	MMPU_SET_PMAP( 0 )
	MMPU_SET_DMAP( 0 )

	mmpu_load_map(  0 /* unmapped */, 31 /* log page */, 31 /* phys page */) ;
	mmpu_reset_unmapped() ;			/*  reset unmapped bits	*/

	DEV_CLEAR_INTR( INT_MAP ) ;		/*  clear any PMI state	*/
	DEV_CLEAR_INTR( INT_SINGLE_CYCLE ) ;	/*  clear single cycle	*/
	DEV_SET_INTR( INT_NO_ION_MAP_DEFER ) ;	/*  allow device interrupts  */
	DEV_UPDATE_INTR ;

	return ( 0 ) ;
	}	/*  end of 'mmpu_reset'  */

//bkr #define	MMPU_MEM_MAX_PAGES	((CPU_IS_ANY_MV)? 16384 /* 16MW max for MV */ : 1024 /* 1MW max for 16-bitters */)
//bkr #define	MMPU_MEM_MAX_PAGES	((CPU_IS_ANY_MV)? 32768 /* 32MW max for MV */ : 1024 /* 1MW max for 16-bitters */)
//bkr #define	MMPU_MEM_MAX_PAGES	((CPU_IS_ANY_MV)? 65536 /* 64 MW max for MV */ : 1024 /* 1MW max for 16-bitters */)

#define	MMPU_MEM_MAX_PAGES	((CPU_IS_ANY_MV)? 524288 /* 131072 */ /* 64 MW max for MV */ : 1024 /* 1MW max for 16-bitters */)


	static int init_memory( int32 size )
		{
		uint32		a ;

		/*
		** size		new memory size (in S_words)
		** MEMSIZE	current user memory size (in S_words)
		** MAXMEMSIZE	maximum user memory size (in S_words)
		** 
		** errors	size specified < 1 or > MAXMEMSIZE
		** 		malloc() error - darn OS environment
		** 
		** do nothing if new size equals current size
		** (is this what we want?)
		*/

		if ((size < 1) || (size > MAXMEMSIZE))
			{ return ( -1 ) ; }
		if ((MEMSIZE == 0) || (MEMSIZE != size) || (NULL == mem))
			{
			a = size + (1024 + 1024);		  	/* add 2 1KW pages for MMPU dummy read & write pages */
			if (NULL != mem) free( mem ) ;			/* release current memory area */
//%%% printf( "\r\n>>> malloc( %8d ): main memory <<< \r\n", (a+a) ) ;
			mem = (S_word *) malloc( (size_t) (a + a)) ;	/* (remember, 2 bytes per word) */	
			if (NULL == mem)
				{ return ( -1 ) ; }			/* Oops - no memory */
			MEMSIZE = size  ;				/* we are now new memory size */

			/*  initialize program memory to user-controlled initial value,  */
			/*  then continue init'ing the two fake memory 1K pages  */

			mem_size = MEMSIZE ;
			for (a = 0 ; a < mem_size ; a++)
				{  mem[ a ] = (S_word) (mem_none) ; }

			/*  allocate the data to track the memory usage bits  */
			{
			const size_t refBitSize = (size_t) ((size + 7) / 8) ;

			if (memRef) free (memRef);
			memRef = malloc (refBitSize);
			if (memMod) free (memMod);
			memMod = malloc (refBitSize);
			if ((memMod == NULL) || (memRef == NULL))
				{ 
				printf( "\r\n*** ERROR: could not allocate memory reference bit memory *** \r\n" ) ;
				return ( -1 ) ;
				}
			memset (memRef, 0, refBitSize) ;
			memset (memMod, 0, refBitSize) ;
//%%% 			printf(">>> malloc( %8d ): memRef      <<< \r\n", refBitSize ) ;
//%%% 			printf(">>> malloc( %8d ): memMod      <<< \r\n", refBitSize ) ;
			}

			/*  set up the ATU structures  */

			for (a=0; a < ATU_MAX; a++)
				{
				ATU[a].tag = ATU_M_PURGE;;
				switch (a)
					{
				case ATU_INST	 : ATU[a].access = MV_PTE_M_E	; break;
				case ATU_DATA_RD : ATU[a].access = MV_PTE_M_R	; break;
				case ATU_DATA_WR : ATU[a].access = MV_PTE_M_W	; break;
				case ATU_STACK_RD: ATU[a].access = MV_PTE_M_R	; break;
				case ATU_STACK_WR: ATU[a].access = MV_PTE_M_W	; break;
				case ATU_PROBE   : ATU[a].access = 0		; break;
				default:
		//%%%			init_error_code( ERR_PANIC, "undefined ATU slot in initialization", NULL ) ;
					return ( -1 ) ;
					}
				}
			}
		return ( 0 ) ;
		}


	/*==============================================================*/
	/*			      mmpu_init				*/
	/*==============================================================*/

PUBLIC int mmpu_init( int size, int init_value )
	{
	int		a ;
	int		b ;

	/*--------------------------------------------------------------*/
	/*  Initialize the CPU MMPU subsystem.				*/
	/*								*/
	/*  enter:	size		total size of main memory	*/
	/*				(in 1K words);			*/
	/*								*/
	/*		mem		ptr to new S_word memory area	*/
	/*		mem_size	size of logical address area	*/
	/*				(limited to 32KW or 64KW user	*/
	/*				 address size, or size of mem	*/
	/*				 if smaller)			*/
	/*		mmpu_mem_size	word size of entire memory area	*/
	/*								*/
	/*  Notes:	If our CPU is not an MV, then			*/
	/*  Notes:	if size is < 1 or > 1024 then it is set to 32	*/
	/*		or 64 [KW];					*/
	/*								*/
	/*		Next rev copy old mem if exists into new mem?	*/
	/*--------------------------------------------------------------*/

	if (init_memory(size) < 0)
		{ return ( -1 ) ; }
	/*
	**  mem_size		total # of 16-bit words in memory
	**  mmpu_mem_size	# of 1 KW pages
	*/
	mmpu_mem_size = size >> 10 ;
	mem_size      = (size > ((CPU_IS_64KW)? 64 : 32))? ((CPU_IS_64KW)? 64 : 32) * 1024 : size * 1024 ;

	/*  initialize P/D map tables  */

	for ( a = 0 ; a <= (MMPU_DCH_OFFSET+4) ; a++ )
	   for ( b = 0 ; b < 64 ; b++ )
		{ mmpu_load_map( a, (b % mmpu_log_pages), (b % mmpu_log_pages) ) ; }

	mmpu_reset() ;		/*  now 'reset' the MMPU  */
	return ( 0 ) ;
	}


	/*==============================================================*/
	/*			      dmem_rd				*/
	/*==============================================================*/

PUBLIC S_word dmem_rd( int32 addr )
		{
		S_word 	t ;

		t = *(S_word *)(((mmpu_t=mmpu_drd[ ((addr) >> 10) ])? mmpu_t : mmpu_drd_violation(addr)) + ((addr) & 01777)) ;
		return ( t ) ;
		}


	/*==============================================================*/
	/*			      dmem_wr				*/
	/*==============================================================*/

PUBLIC S_word dmem_wr( int32 addr, S_word data )
		{
		S_word *	t ;

		 t = (S_word *)(((mmpu_t=mmpu_dwr[ ((addr) >> 10) ])? mmpu_t : mmpu_dwr_violation(addr)) + ((addr) & 01777)) ;
		*t = data ;
		return ( data ) ;
		}

	/*  Eclipse stack macros  */

//#define	E_PUSH( x )		{ register int t ; /* $$$ PMEM_WRITE_Z */ PMEM_READ_Z(040) = (S_word) (t=((PMEM_READ_Z(040) + 1) & 0xFFFF)) ; PMEM_WRITE( t & mem_mask ) = (S_word) ( x ) ; }
#define	E_PUSH( x )		{ register int t ; SET_SP(t=((SP + 1) & 0xFFFF)) ; SETMEM( t, (S_word) ( x )) ; }
//#define	E_POP( x )		{ register int t ;        x = (S_word) GETMEM( (t=PMEM_READ_Z(040) & 0xFFFF) & mem_mask)  ; /* $$$ PMEM_WRITE_Z */ PMEM_READ_Z(040) = (S_word)((t - 1) & 0xFFFF) ; }
//#define	E_POP_AC( x )		{ register int t ; SET_AC(x,  (S_word) GETMEM( (t=PMEM_READ_Z(040) & 0xFFFF) & mem_mask)) ; /* $$$ PMEM_WRITE_Z */ PMEM_READ_Z(040) = (S_word)((t - 1) & 0xFFFF) ; }
#define	E_POP( x )		{ register int t ;        x = (S_word) GETMEM( (t=SP & 0xFFFF) & mem_mask)  ; SET_SP ((S_word)((t - 1) & 0xFFFF)) ; }
#define	E_POP_AC( x )		{ register int t ; SET_WAC(x,  LW_MASK & GETMEM( (t=SP & 0xFFFF) & mem_mask)) ; SET_SP ((S_word)((t - 1) & 0xFFFF)) ; }

#define	E_OVERFLOW_CHECK	if ( SP > SL ) e_stack_over() ;
#define	E_UNDERFLOW_CHECK	if ( ! CPU_IS_ECLIPSE_S120 ) if ( SP < (S_word) 0400 ) if ( (SL & 0x8000) == 0 ) goto e_stack_under ;

#define	FOLLOW_INDIRECT_BIT( x )	if ( INDIRECT_BIT(x) ) { x = ext_indirect( x ) ; }
#define	FOLLOW_INDIRECT_BIT_AC( x )	if ( INDIRECT_BIT(AC(x)) ) { SET_AC(x,ext_indirect( AC(x) ) ); }


#define	IF_NOT_64KW_MODE( x )	if ( (S_word) x > (S_word) mem_mask )


#define	MASK_AC16( x )	((x) & 0xFFFF)	/*  needed to compensate/adjust for incorrect type casting by different compilers :-(  */


		/*  Optimized system: use inline macros  */
/*
 */
#define	SHORT_EA_PZ		((inst & 0377) | EA_CURRENT_RING)
#define	SHORT_EA_PC		(( (((signed int)(signed char)inst) - 1 + PC) & addrMask_EA16) | EA_CURRENT_RING)
#define	SHORT_EA_AC2		(( (((signed int)(signed char)inst) + AC2)    & addrMask_EA16) | EA_CURRENT_RING)
#define	SHORT_EA_AC3		(( (((signed int)(signed char)inst) + AC3)    & addrMask_EA16) | EA_CURRENT_RING)

#define	SHORT_EA_PZ_INDIRECT	indirect( SHORT_EA_PZ )
#define	SHORT_EA_PC_INDIRECT	indirect( SHORT_EA_PC )
#define	SHORT_EA_AC2_INDIRECT	indirect( SHORT_EA_AC2 )
#define	SHORT_EA_AC3_INDIRECT	indirect( SHORT_EA_AC3 )
/*
 */


	/*  perform setup sanity checks  */


/*  future stuff:


	- memory size:

		unmmapped: 32 KW [or 64KW if extra memory support wanted]

		mapped:  anything > 1KW
			1 extra 1KW page for "nonexistant" memory write area
			1 extra 1KW page for "nonexistant" memory read  area
			[if < 1024 KW allocated]

	- memory write to nonexistant memory is ignored
	- memory read from nonexistant memory returns 'mem_nonExistant' value
		*  0 for 16-bit bus systems
		* -1 for microNova/microEclipse bus systems


	A) unmapped (32 KW or 64 KW):

		PMEM_RD( x )		mem[ x & mem_mask ]
		PMEM_WR( x )		mem[ x & mem_mask ]



	B) memory mapped (software validity checked):

	i)	PMEM_RD( x )		*((mmpu_prd[ (x >> 10) ])? (mmpu_prd[ (x >> 10) ] | (x & 01777)) : mmpu_prd_violation( x ))
		PMEM_WR( x )		*((mmpu_pwr[ (x >> 10) ])? (mmpu_pwr[ (x >> 10) ] | (x & 01777)) : mmpu_pwr_violation( x ))


	ii)	PMEM_RD( x )		*((mmpu_t=mmpu_prd[ (x >> 10) ])? (mmpu_t | (x & 01777)) : mmpu_prd_violation( x ))
		PMEM_WR( x )		*((mmpu_t=mmpu_pwr[ (x >> 10) ])? (mmpu_t | (x & 01777)) : mmpu_pwr_violation( x ))



	C) memory mapped and protected (hardware validity checked):

	i)	PMEM_RD( x )		*(mmpu_prd[ (x >> 10) ] | (x & 01777))
		PMEM_RD( x )		*(mmpu_pwr[ (x >> 10) ] | (x & 01777))

	ii)	PMEM_RD( x )		*(mmpu_prd[ (x >> 10) ] | ((mmpu_log_addr=x) & 01777))
		PMEM_RD( x )		*(mmpu_pwr[ (x >> 10) ] | ((mmpu_log_addr=x) & 01777))

	Note that the hardware validity checking version (C) is not any faster under
	Win/32 with MSVC++ 6.0 than software checking (B).  How'bout that
	----------------------------------------------------------------------

 */

#define NEXT		    goto next_instruction ;
#define NEXT_NO_INTERRUPT   goto no_interrupt;
#define UNIMPLEMENTED	    goto unimplemented_instruction ;


#define	JMP_CODE( x )	{ register int tmp ;  tmp = x & addrMask_EA16 ; if (! PMEM_READ_VALID(tmp)) { RESTORE_PC ; GETMEM(tmp) ; NEXT }  SET_PC(tmp) ; }  NEXT
#if defined(TARGET_MV)
#define	JSR_CODE( x )	{ register int tmp ;  tmp = x & addrMask_EA16 ; if (! PMEM_READ_VALID(tmp)) { RESTORE_PC ; GETMEM(tmp) ; NEXT } ; if (CPU_IS_ANY_MV) SET_WAC(3, PC); else SET_AC(3, PC & mem_mask); SET_PC(tmp) ; }  NEXT
#else
#define	JSR_CODE( x )	{ register int tmp ;  tmp = x & mem_mask ; if (! PMEM_READ_VALID(tmp)) { RESTORE_PC ; GETMEM(tmp) ; NEXT } ; SET_AC(3, PC & mem_mask) ; SET_PC(tmp) ; }  NEXT
#endif

#define	LDA_SHORT_EA_PZ( x )		{ register int tmp = SHORT_EA_PZ ;           SET_AC(x, GETMEM( tmp )) ; }	NEXT
#define	LDA_SHORT_EA_PC( x )		{ register int tmp = SHORT_EA_PC ;           SET_AC(x, GETMEM( tmp )) ; }	NEXT
#define	LDA_SHORT_EA_AC2( x )		{ register int tmp = SHORT_EA_AC2 & mem_mask;SET_AC(x, GETMEM( tmp )) ; }	NEXT
#define	LDA_SHORT_EA_AC3( x )		{ register int tmp = SHORT_EA_AC3 & mem_mask;SET_AC(x, GETMEM( tmp )) ; }	NEXT
#define	LDA_SHORT_EA_PZ_INDIRECT( x )	{ register int tmp = SHORT_EA_PZ_INDIRECT ;  SET_AC(x, GETMEM( tmp )) ; }	NEXT
#define	LDA_SHORT_EA_PC_INDIRECT( x )	{ register int tmp = SHORT_EA_PC_INDIRECT ;  SET_AC(x, GETMEM( tmp )) ; }	NEXT
#define	LDA_SHORT_EA_AC2_INDIRECT( x )	{ register int tmp = SHORT_EA_AC2_INDIRECT ; SET_AC(x, GETMEM( tmp )) ; }	NEXT
#define	LDA_SHORT_EA_AC3_INDIRECT( x )	{ register int tmp = SHORT_EA_AC3_INDIRECT ; SET_AC(x, GETMEM( tmp )) ; }	NEXT

#define	STA_SHORT_EA_PZ( x )		{ register int tmp = SHORT_EA_PZ ;	     SETMEM( tmp, (S_word) AC(x)) ; }	NEXT
#define	STA_SHORT_EA_PC( x )		{ register int tmp = SHORT_EA_PC ;	     SETMEM( tmp, (S_word) AC(x)) ; }	NEXT
#define	STA_SHORT_EA_AC2( x )		{ register int tmp = SHORT_EA_AC2 & mem_mask;SETMEM( tmp, (S_word) AC(x)) ; }	NEXT
#define	STA_SHORT_EA_AC3( x )		{ register int tmp = SHORT_EA_AC3 & mem_mask;SETMEM( tmp, (S_word) AC(x)) ; }	NEXT
#define	STA_SHORT_EA_PZ_INDIRECT( x )	{ register int tmp = SHORT_EA_PZ_INDIRECT ;  SETMEM( tmp, (S_word) AC(x)) ; }	NEXT
#define	STA_SHORT_EA_PC_INDIRECT( x )	{ register int tmp = SHORT_EA_PC_INDIRECT ;  SETMEM( tmp, (S_word) AC(x)) ; }	NEXT
#define	STA_SHORT_EA_AC2_INDIRECT( x )	{ register int tmp = SHORT_EA_AC2_INDIRECT ; SETMEM( tmp, (S_word) AC(x)) ; }	NEXT
#define	STA_SHORT_EA_AC3_INDIRECT( x )	{ register int tmp = SHORT_EA_AC3_INDIRECT ; SETMEM( tmp, (S_word) AC(x)) ; }	NEXT

#define	XSZ_SHORT_EA_PZ( x )		{ register int tmp = SHORT_EA_PZ ;	     if ( PMEM_XCREMENT( tmp, x ) == 0 ) INCREMENT_PC	}	NEXT
#define	XSZ_SHORT_EA_PC( x )		{ register int tmp = SHORT_EA_PC ;	     if ( PMEM_XCREMENT( tmp, x ) == 0 ) INCREMENT_PC	}	NEXT
#define	XSZ_SHORT_EA_AC2( x )		{ register int tmp = SHORT_EA_AC2;	     if ( PMEM_XCREMENT( tmp, x ) == 0 ) INCREMENT_PC	}	NEXT
#define	XSZ_SHORT_EA_AC3( x )		{ register int tmp = SHORT_EA_AC3;           if ( PMEM_XCREMENT( tmp, x ) == 0 ) INCREMENT_PC	}	NEXT
#define	XSZ_SHORT_EA_PZ_INDIRECT( x )	{ register int tmp = SHORT_EA_PZ_INDIRECT ;  if ( PMEM_XCREMENT( tmp, x ) == 0 ) INCREMENT_PC	}	NEXT
#define	XSZ_SHORT_EA_PC_INDIRECT( x )	{ register int tmp = SHORT_EA_PC_INDIRECT ;  if ( PMEM_XCREMENT( tmp, x ) == 0 ) INCREMENT_PC	}	NEXT
#define	XSZ_SHORT_EA_AC2_INDIRECT( x )	{ register int tmp = SHORT_EA_AC2_INDIRECT ; if ( PMEM_XCREMENT( tmp, x ) == 0 ) INCREMENT_PC	}	NEXT
#define	XSZ_SHORT_EA_AC3_INDIRECT( x )	{ register int tmp = SHORT_EA_AC3_INDIRECT ; if ( PMEM_XCREMENT( tmp, x ) == 0 ) INCREMENT_PC	}	NEXT


	/*  NOTE:  'EMULATE_TRACE' calls 'vc_hist_sample()' in this rev	*/
	/*	   for debugging purposes, but may be set to a null	*/
	/*	   macro definition for performance purposes.		*/

#define	EMULATE_FP		((cpu_trace_fp == NULL)? stderr : cpu_trace_fp)
#define	EMULATE_TRACE		{ if ( vc_handler_active ) { int r ; if ( (r=vc_handler(inst)) != RET_OK ) { RESTORE_PC ; EMULATE_EXIT( r ) /* return ( r ) ; */ } } ; EMULATE_TRACE_CPU }
#define	EMULATE_OS_TRACE	if ( cpu_trace_trap ) { emulate_os_trace() ; }
#define	EMULATE_TRACE_MSG( x )	if ( cpu_trace ) { fprintf( EMULATE_FP, x ) ; }


//%%% vc_hist_fault() defined in old vc
//%%%
//%%% #if 1
#if 0

#define HIST_FAULT(x,code,addr) vc_hist_fault (x, code, addr);

#else

#define HIST_FAULT(x,code,addr)

#endif

#define EMULATE_TRACE_FAULT(x,code) \
{ HIST_FAULT (x, code, 0 ) if (cpu_traceFaults || FAULT_SANITY_STATUS) \
    fprintf (EMULATE_FP,"\n<%s fault [%o] @ %o : %s>\n", x, code, lastPC, dismPC()); }

#define EMULATE_TRACE_FAULT_ADDR(x,code,addr) \
{ HIST_FAULT (x, code, addr ) if (cpu_traceFaults || FAULT_SANITY_STATUS) \
    fprintf (EMULATE_FP,"\n<%s fault [%o] @ %o : %s [EA=%o]>\n", x, code, lastPC, dismPC(), addr); }

#define EMULATE_TRACE_FAULT_PAGE(x,code,addr) \
{ HIST_FAULT (x, code, addr ) if (cpu_tracePageFaults || FAULT_SANITY_STATUS) \
    fprintf (EMULATE_FP,"\n<%s fault [%o] @ %o : %s [EA=%o]>\n", x, code, lastPC, dismPC(), addr); }

#define	EMULATE_TRACE_FILE	if ( (cpu_trace_fp == NULL) && (cpu_trace2file != 0) ) \
					{  cpu_trace_fp = fopen( "bkr.wtf", "w" ) ;  }


#define RECORD_HISTORY  	vc_hist_sample (inst);
#define EMULATE_TRACE_CPU       { if ( cpu_trace ) emulate_trace(inst) ; }

#ifdef TARGET_MV		/* $$$ */

	/*==============================================================*/
	/*                 dismPC	                                */
	/*==============================================================*/

PRIVATE char * dismPC (void)
	{
//	S_word opcodes[4];
//	int count = dism_load_opcodes (opcodes, lastPC, 4);

//%%%	return  dissemble( &inst, 1, lastPC, WAC(2), WAC(3) );
	return  "nobody home" ;
	}



#ifdef _FAULT_SANITY_CHECKING_

	/*==============================================================*/
	/*                 faultSanityReport                            */
	/*==============================================================*/

static void faultSanityReport(void)
	{
	fprintf (EMULATE_FP,"\n<FAULT_SANITY_CHECKING: Fault occurred with modified context @ %o : %s [ctx=%o]>\n",
	lastPC, dismPC(), MVfaultContext.faultSanity.modified);
	}

#endif	// _FAULT_SANITY_CHECKING_


	/*==============================================================*/
	/*                 changeRing                                   */
	/*==============================================================*/

/*
**  This routine is the only "supported" way to change the current ring.
**  (It is also possible to change the current ring by changing the PC in the VC.)
**
**  This routine saves the current WSP and WSP in the current ring, then loads
**  the stack environment from the new ring.
**
**  When changing rings, this routine should be called before doing a SET_WPC
**  into the new ring.
*/

PRIVATE Boolean changeRing (unsigned ring, Boolean loadFP)
	{
	unsigned newRing = ring & MV_VA_M_RING;

	if (EA_CURRENT_RING == newRing) return FALSE;

	// printf("changeRing (%d, PC=%o)\n", newRing >> MV_VA_S_RING, lastPC);

	SETMEM32 (PZ_REF(PZ_WFP), WFP);
	SETMEM32 (PZ_REF(PZ_WSP), WSP);

	if (newRing > EA_CURRENT_RING) ATUpurge(FALSE);	/* force redetection of inward references */

	SUPPRESS_INWARD_FAULT

	if (loadFP) SET_WFP (GETMEM32(newRing|PZ_WFP));
	SET_WSP (GETMEM32(newRing|PZ_WSP));
	SET_WSL (GETMEM32(newRing|PZ_WSL));
	SET_WSB (GETMEM32(newRing|PZ_WSB));

	EA_CURRENT_RING = EA_EFFECTIVE_RING = newRing;
	SET_SBR(newRing);

        FAULT_SANITY_MODIFIED(RING);

	return TRUE;
	}


	/*==============================================================*/
	/*                 pushShortBlock                               */
	/*==============================================================*/

PRIVATE void pushShortBlock (unsigned offset)
	{
	register const	MVREG32	sp  = WSP + offset;
	register 	MVREG32	cpc = WAC(3);

	IF_CARRY cpc |= MSB32;

	SETMEM32 (sp+ 2, WAC(0));
	SETMEM32 (sp+ 4, WAC(1));
	SETMEM32 (sp+ 6, WAC(2));
	SETMEM32 (sp+ 8, WFP);
	SETMEM32 (sp+10, cpc);
	}

	/*==============================================================*/
	/*                 pushBlock                                    */
	/*==============================================================*/

PRIVATE MVREG32 pushBlock (MVREG32 sp, MVREG32 pc, int args)
	{
	register MVREG32 cpc = pc;

	IF_CARRY cpc |= MSB32;

	SETMEM32 (sp+ 2, (PSR_MEM << 16) | args);
	SETMEM32 (sp+ 4, WAC(0));
	SETMEM32 (sp+ 6, WAC(1));
	SETMEM32 (sp+ 8, WAC(2));
	SETMEM32 (sp+10, WAC(3));
	SETMEM32 (sp+12, cpc);
	return sp+12;
	}


	/*==============================================================*/
	/*                 wideStackFault                               */
	/*==============================================================*/

PRIVATE void wideStackFault (int code)
	{
	MVREG32 sp;

	FAULT_SANITY_UNMODIFIED(WSP);	/*  we rather expect the WSP to be changed here  */
	FAULT_SANITY_SAVE

	CPU.CTX.fipArg = code;
	SETUP_FIP(STACK)		/*  we are now processing a stack fault  */

	sp = ~MSB32 & ((code == 3) ? WSL : WSP);	/*  check for stack underflow  */
	sp = PUSH_BLOCK(sp, (code==1) ? lastPC : PC, 0);
	SET_PSR(PSR & ~(PSR_OVK|PSR_OVR|PSR_IRES));
	SET_WSL(WSL |  MSB32);
	SETMEM32 (PZ_REF(PZ_WSP), WSP);	/*  save the stack parameters  */
	SETMEM32 (PZ_REF(PZ_WSL), WSL);
	SETMEM32 (PZ_REF(PZ_WSB), WSB);
	SETMEM32 (PZ_REF(PZ_WFP), WFP);
	SET_WAC(0, lastPC);
	SET_WAC(1, code);
	SET_WSP(sp);
	uSET_WPC (PZ16Vector(PZ_WStackFault));
	FAULT_SANITY_RESTORE
	EMULATE_TRACE_FAULT ("wide stack", code)
	ABORT_INSTRUCTION_NO_INTERRUPT
	}


	/*--------------------------------------------------------------*/
	/*			     pageFault				*/
	/*--------------------------------------------------------------*/

static void pageFault(int code, unsigned addr)
	{
	unsigned	CTX ;
	unsigned	cpc	= lastPC ;
	unsigned	eMVctx ;

	CHECK_DEFER_FAULT (page, code, addr)

        FAULT_SANITY_CHECK

/*
**  If a fault occured during a ring crossing, it is possible that the
**  wrong SBR is selected.  Make sure it is correct.
*/
	SET_SBR(EA_CURRENT_RING);

	NEXT_ON_FAULT

	EMULATE_TRACE_FAULT_PAGE("page",code,addr)

#if 0
    if (cpu_tracePageFaults) {
        fprintf (EMULATE_FP,
            "<WSP=%o WFP=%o WSB=%o WSL=%o size=%d>\n", WSP, WFP, WSB, WSL, WSP-WSB);
    }
#endif

	if (CPU.ATU.faultInProgress) longjmp (cpu_jmp_fault, RET_DOUBLE_FAULT);

	CPU.ATU.faultInProgress = TRUE;

	changeRing (0, TRUE);			/*  Go to ring 0  */

	CTX = GETMEM32(PZ_ContextBlock);

	IF_CARRY cpc |= MSB32;

	SETMEM32 (CTX+ 0, PSR << 16);	/*  Should this be PSR_MEM?  */
	SETMEM32 (CTX+ 2 + context.regOffset, WAC(0));
	SETMEM32 (CTX+ 4 + context.regOffset, WAC(1));
	SETMEM32 (CTX+ 6 + context.regOffset, WAC(2));
	SETMEM32 (CTX+ 8 + context.regOffset, WAC(3));
	SETMEM32 (CTX+10 + context.regOffset, cpc);
	SETMEM32 (CTX+14 + context.regOffset, addr);

	SETMEM32 (CTX + context.PCoffset,  PC);
	if (context.faultCode	) SETMEM16 (CTX + context.faultCode, code);

	eMVctx = SETFLD(CTX, FIP, CPU.CTX.fip);

	switch (CPU.CTX.fip) {
	case CTX_FIP_NONE:
	    break;

	case CTX_FIP_FIXED:
	    break;

	case CTX_FIP_FLOAT:
	    break;

	case CTX_FIP_STACK:
	    eMVctx |= SETFLD(CTX, FIP_ARG, CPU.CTX.fipArg);
	    break;

	default:
	    printf ("FIP: page fault: %d/%d\n", CPU.CTX.fip, CPU.CTX.fipArg);
	    break;
	}

/*
**  The following is a crock required by ADEX 8 tests E80ATUV5 and V6.
**  These tests check to see if the saved address for a WSEQ that skips
**  is actually the address of the skipped instruction.  !!! CROCK !!!
**
**  In addition, it is important that WDPOP NOT restore this address, as
**  it is incorrect.  So we set a bit in the eMV part of the context block
**  to indicate what we did.
**
**  NOTE: This code should probably be executed for all wide skips (narrow skips
**  too?), but WSEQ is enough to get ADEX to pass for now.
*/
	if (context.code == CTX_MV7800 && (inst & 0103777) == 0100271 /* WSEQ */) {
	    eMVctx |= CTX_M_BUMPPC;
	}

	SETMEM16 (CTX + context.eMV, eMVctx);

/*
**  Do any platform specific stuff.
*/
	switch (context.code) {

	case CTX_MV8000:
	    SETMEM32 (CTX+14, 0);		/*  ATUO		*/
	    SETMEM32 (CTX+18, 8 | code);	/*  ATUF		*/
	    SETMEM32 (CTX+30, 0);		/*  micro stack count	*/
	    break;

	case CTX_MV7800:
	    SETMEM32 (CTX+16, MSB32);
	    break;

	case CTX_MV10000:
	    SETMEM32 (CTX+18, 0);		/*  CB state		*/
	    break;
	}

	CPU.ATU.faultInProgress = FALSE;

	SET_WAC(1, code);
	uSET_WPC(GETMEM32(PZ_PageFault));
	ABORT_INSTRUCTION_NO_INTERRUPT
	}


	/*--------------------------------------------------------------*/
	/*			   protectionFault			*/
	/*--------------------------------------------------------------*/

static void protectionFault(int code, unsigned addr)
	{
#ifdef _LAST_SBR_
    unsigned sbr = CPU.ATU.last.sbr;
#endif
    MVREG32 newSP;

#if 0
    switch (code) {

    case 3:
	printf ("\ninvalid page\n");
	stop_cpu = 1;
	break;

    case 4:
	printf("\nInward fault\n");
	stop_cpu = 1;
	break;
	}
#endif


/*
**  Note that a protection fault does NOT use the FIP facility.
**
**  Like a page fault, a protection fault is generated by a memory
**  access and occurs mid-instruction.  After resolving a protection
**  fault, the instruction should be RESTARTed.
*/
	CHECK_DEFER_FAULT (protection, code, addr)

	FAULT_SANITY_CHECK

/*
**  If a fault occured during a ring crossing, it is possible that the
**  wrong SBR is selected.  Make sure it is correct.
*/
	SET_SBR(EA_CURRENT_RING);

	NEXT_ON_FAULT

#if 0
	if (CPU.ATU.faultInProgress) longjmp (cpu_jmp_fault, RET_DOUBLE_FAULT);

	CPU.ATU.faultInProgress = TRUE;
#endif

        FAULT_SANITY_SAVE

        changeRing (0, TRUE);		//  Transition to ring 0

	newSP = PUSH_BLOCK(WSP, PC, 0);

        FAULT_SANITY_RESTORE

	SET_PSR(0);
	SET_WAC(0, lastPC);
	SET_WAC(1, code);

	if (code <= 010) {
	    SET_WAC(2, addr);
	    EMULATE_TRACE_FAULT_ADDR ("protection", code, addr);
	} else {
	    EMULATE_TRACE_FAULT      ("protection", code);
	}

	uSET_WPC(PZ16Vector(PZ_ProtectFault));
	SET_WSP(newSP);
	CHECK_WIDE_STACK_OVERFLOW_FAULT;
#if 0
	CPU.ATU.faultInProgress = FALSE;
#endif
	ABORT_INSTRUCTION
	}


	/*==============================================================*/
	/*                 resumeFault					*/
	/*==============================================================*/

PRIVATE void resumeFault (void)
	{
	int type = MVfaultContext.type;

	CLEAR_FAULT_REASON
	MVfaultContext.type = noFaultType;

	switch (type) {
	case       pageFaultType:	PAGE_FAULT(MVfaultContext.code, MVfaultContext.addr)
	case protectionFaultType:	PROTECTION_FAULT(MVfaultContext.code, MVfaultContext.addr)
	default: ABORT_INSTRUCTION
	}
	}


	/*==============================================================*/
	/*                 fixedPointOverflowFault                      */
	/*==============================================================*/

PRIVATE void fixedPointOverflowFault(void)
	{
	if (PSR & PSR_OVK) {
		MVREG32 newSP;

		EMULATE_TRACE_FAULT ("fixed-point overflow", 0);

		SETUP_FIP(FIXED)

		newSP = PUSH_BLOCK(WSP, PC, 0);

/*
**  If a page fault occurs while pushing the fixed point fault,
**  the FIP facility will cause the fixed point fault to be
**  reexecuted.
**
**  Once the fixed point fault has been pushed, we can modify
**  the machine state to reflect the fault.
**
**  Subsequently, if there is a wide stack overflow fault,
**  the FIP facility will cause the wide stack fault to be
**  reexecuted.  The fixed point fault will NOT be reexecuted.
**
**  This ensures that the machine state remains consistent
**  no matter where a page fault occurs.
*/
		SET_WAC(0, lastPC);
		SET_PSR(0);
		uSET_WPC(PZ16Vector(PZ_FixedFault));
		SET_WSP(newSP);
		CHECK_WIDE_STACK_OVERFLOW_FAULT;
		ABORT_INSTRUCTION
	} else {
		PSR |= PSR_OVR;
		}
	}


	/*==============================================================*/
	/*                 popBlock                                     */
	/*==============================================================*/

PRIVATE void popBlock (void)
{
	register const int sp = WSP;
	register int temp;
	register unsigned newPC;
	register unsigned args;

/*
**  Get the first and last words of the block to resolve any potential
**  memory faults.
*/
	newPC = GETMEM32 (sp- 0);
	temp  = GETMEM32 (sp-10);

	if ((newPC & MV_VA_M_RING) < EA_CURRENT_RING)
            PROTECTION_FAULT(8, newPC); /* an inward return is illegal */

	SET_CARRY(newPC & MSB32);
	SET_WAC(3, GETMEM32(sp-2));
	SET_WAC(2, GETMEM32(sp-4));
	SET_WAC(1, GETMEM32(sp-6));
	SET_WAC(0, GETMEM32(sp-8));
	SET_PSR(temp >> 16);
	args = (temp & 0x7FFF) * 2;

	FAULT_SANITY_SAVE
	SET_WSP(sp - (args + 12));
	FAULT_SANITY_RESTORE

//	uSET_WPC(newPC & ~MSB32);
	uSET_WPC(newPC);
	CHECK_WIDE_STACK_UNDERFLOW;

/*
**  Change to the destination ring.
**
**  If we actually changed rings, also pop the arguments from the
**  destination ring's stack.
*/
	if (changeRing (newPC, TRUE) && args) {
	    SET_WSP (WSP - args);
	    CHECK_WIDE_STACK_UNDERFLOW;
	}

/*
**  It is possible that newPC points to a page that is not valid.
**  To prevent generating a fault during this intruction, use uSET_WPC
**  instead of SET_WPC.  The fault will be deferred until the fetch of
**  the instruction at newPC.
*/
//	uSET_WPC(newPC & ~MSB32);
	uSET_WPC(newPC);
}


	/*==============================================================*/
	/*                 EAindirect                                   */
	/*==============================================================*/

PRIVATE unsigned EAindirect (unsigned address)
	{
	register unsigned addr = address;
	register unsigned newAddr;

	if ((addr & MSB32) == 0) return addr;

	addr &= ~MSB32;
	DEFER_FAULT_CHECK

	for (;;) {
		newAddr = GETMEM32(addr);
		EA_EFFECTIVE_RING = addr & MV_VA_M_RING;
		addr = newAddr;
		if (addr & MSB32) {
			addr &= ~MSB32;
			DEFER_FAULT_CHECK
			INWARD_FAULT_CHECK (addr)
		} else {
			if ((CPU.flags & CPU_FLAG_NON_MEMORY) == 0)
			    INWARD_FAULT_CHECK (addr)
			return addr;
			}
	}
	}


	/*==============================================================*/
	/*                 PZ16Vector                                   */
	/*==============================================================*/

PRIVATE unsigned PZ16Vector (unsigned pzAddress)
	{
	register unsigned addr = pzAddress;

	for (;;) {
		addr = GETMEM16(PZ_REF(addr & ~MSB16));
		if (addr & MSB16) {
			if (!--MVdefer) {
				if (pzAddress == 036)
					longjmp( cpu_jmp_fault, RET_INFINITE ) ;
				PROTECTION_FAULT (5, addr)
			}
		} else {
			return addr | EA_CURRENT_RING;
			}
		}
	}



	/*==============================================================*/
	/*                 PZ32Vector                                   */
	/*==============================================================*/

/*
**  This function of this routine is very similar to normal indirection.
**  However, any ring specified in any of the addresses in the chain is
**  ignored and the current ring is used instead.
*/

PRIVATE unsigned PZ32Vector (unsigned pzAddress)
	{
	register unsigned addr = pzAddress;

	do {
		DEFER_FAULT_CHECK
		addr = GETMEM32((addr & EA_M_ADDRESS) | EA_CURRENT_RING);
	} while (addr & MSB32);

	return (addr & EA_M_ADDRESS) | EA_CURRENT_RING;
	}


	/*==============================================================*/
	/*                 EAdisp15                                     */
	/*==============================================================*/

#define MEM15MSB 0x4000

PRIVATE int EAdisp15 (int index)
	{
	register int addr;
	register int disp;

	FETCH(disp);
	addr = disp & ~MSB16;

	if ((addr & MEM15MSB) && index) addr |= -MEM15MSB;

	switch (index) {
		case 0: addr |= EA_CURRENT_RING; break;
		case 1: addr += PC - 1; break;
		case 2: addr += WAC(2);	break;
		case 3: addr += WAC(3);	break;
	}

	addr &= ~MSB32;
	if (disp & MSB16) addr = EA_INDIRECT(addr | MSB32);

	return addr;
	}


	/*==============================================================*/
	/*                 EAdisp16                                     */
	/*==============================================================*/

PRIVATE int EAdisp16 (int index)
	{
	register int addr;
	register int disp;

	FETCH(disp);

	switch (index) {
		case 0: return EA_CURRENT_RING*2 | disp;
		case 1: addr = PC - 1; break;
		case 2: addr = WAC(2); break;
		case 3: addr = WAC(3); break;
		}

	return addr*2 + SEXT(disp);
	}


	/*==============================================================*/
	/*                 EAdisp31                                     */
	/*==============================================================*/

#define MEM31MSB 0x40000000

PRIVATE int EAdisp31 (int index)
	{
	register int addr;
	register int disp;

	FETCH32(disp);
	addr = disp & ~MSB32;

	if ((addr & MEM31MSB) && index) addr |= -MEM31MSB;

	switch (index) {
		case 1: addr += PC - 2; break;
		case 2: addr += WAC(2);	break;
		case 3: addr += WAC(3);	break;
	}

	addr = (disp & MSB32) ? EA_INDIRECT(addr | MSB32) : addr & ~MSB32;

	return addr;
	}


	/*==============================================================*/
	/*                 EAdisp32                                     */
	/*==============================================================*/

PRIVATE int EAdisp32 (int index)
	{
	register int addr;
	register int disp;

	FETCH32(disp);

	switch (index) {
		case 0: return disp;
		case 1: addr = PC - 2; break;
		case 2: addr = WAC(2); break;
		case 3: addr = WAC(3); break;
	}

	return addr*2 + disp;
	}


	/*==============================================================*/
	/*                 getByte                                      */
	/*==============================================================*/

PRIVATE Byte getByte (unsigned address)
	{
	register unsigned datum = GETMEM16(address >> 1);

	return (address & 1) ? datum & 0xFF : datum >> 8;
	}


	/*==============================================================*/
	/*                 ATUlocatePTE                                 */
	/*==============================================================*/

#define mem32(x) ((L_word) ((mem[x] << 16) | mem[(x)+1]))
/*#define mem32(x) (*(L_word *) (mem+x))	endiness affects this */

PRIVATE unsigned ATUlocatePTE (unsigned address, SBRtype *sbr)
	{
	unsigned PTE;

#ifdef _LAST_SBR_
CPU.ATU.last.address = address;
CPU.ATU.last.sbr = sbr->raw;
#endif
	if (!sbr->V) PROTECTION_FAULT(3,address);

	if (sbr->L) {
		CPU.ATU.lastPTE = sbr->PTF | ((address & MV_VA_M_PL2) >> (MV_VA_S_PL2 - 1));
		if (CPU.ATU.lastPTE >= physicalMemorySize) PAGE_FAULT(0,address)
#ifdef _LAST_SBR_
CPU.ATU.last.L1PTEaddress = CPU.ATU.lastPTE;
#endif
		PTE = mem32(CPU.ATU.lastPTE);
#ifdef _LAST_SBR_
CPU.ATU.last.L1PTE = PTE;
#endif
		if (!(PTE & MV_PTE_M_V))
		    PROTECTION_FAULT(3,address)
		if (!(PTE & MV_PTE_M_M))
		    PAGE_FAULT(2,address)
		if ((PTE & MV_PTE_M_PPA) >= (unsigned)mmpu_mem_size) PAGE_FAULT(0,address)
		CPU.ATU.lastPTE = ((PTE & MV_PTE_M_PPA) << 10) | ((address & MV_VA_M_PL1) >> (MV_VA_S_PL1 - 1));

#ifdef _LAST_SBR_
CPU.ATU.last.L2PTEaddress = CPU.ATU.lastPTE;
CPU.ATU.last.L2PTE = mem32(CPU.ATU.lastPTE);
#endif
	} else {
		if (address & MV_VA_M_PL2) PROTECTION_FAULT(3,address)
		CPU.ATU.lastPTE = sbr->PTF + ((address & MV_VA_M_PL1) >> (MV_VA_S_PL1 - 1));
	}
	if (CPU.ATU.lastPTE >= physicalMemorySize)
            PAGE_FAULT(0,address)
	return mem32(CPU.ATU.lastPTE);
	}


	/*==============================================================*/
	/*                 CPU_VAtoPN					*/
	/*==============================================================*/

/*
**  This routine is essentially the same as ATUlocatePTE, but it is guaranteed not to
**  generate any faults.  This is mostly used by external I/O devices where there is
**  no meaningful context for handling faults.
**
**  If no SBR is available, pass 0 for sbrValue.  This will use the appropriate SBR (as
**  determined by the ring).
*/

PUBLIC unsigned CPU_VAtoPN (unsigned address, L_word sbrValue)
	{
	SBRtype sbr;
	unsigned PTE;

	if (sbrValue)
		LOAD_SBR (sbr, sbrValue);
	else
		sbr = CPU.SBR[MV_VA_RING(address)];

	if (sbr.L) {
		PTE = sbr.PTF | ((address & MV_VA_M_PL2) >> (MV_VA_S_PL2 - 1));
		PTE = mem32(PTE);
		PTE = ((PTE & MV_PTE_M_PPA) << 10) | ((address & MV_VA_M_PL1) >> (MV_VA_S_PL1 - 1));
	} else {
		PTE = sbr.PTF + ((address & MV_VA_M_PL1) >> (MV_VA_S_PL1 - 1));
	}
	return mem32(PTE) & MV_PTE_M_PPA;
	}

//#undef mem32


	/*==============================================================*/
	/*                 ATUcheckAccess                               */
	/*==============================================================*/

PRIVATE VOID ATUcheckAccess (unsigned allowed, unsigned address, unsigned access)
	{
	if ((allowed & access) != access) {
		const unsigned disallowed = access & ~allowed;

		if (disallowed & MV_PTE_M_R) PROTECTION_FAULT(0,address);
		if (disallowed & MV_PTE_M_W) PROTECTION_FAULT(1,address);
		if (disallowed & MV_PTE_M_E) PROTECTION_FAULT(2,address);
		}
	}


	/*==============================================================*/
	/*                 ATUprobeRange                                 */
	/*==============================================================*/

PRIVATE void ATUprobeRange (unsigned start, unsigned length, unsigned access)
	{
	const unsigned end = start + length - 1;

	ATU[ATU_PROBE].access = access;
	ATUlookup (ATU_PROBE, start);

	if (((start^end) & ~MV_VA_M_OFFSET) != 0)
		ATUlookup (ATU_PROBE, end);
	}

	/*==============================================================*/
	/*                 TLBsetup                                     */
	/*==============================================================*/

PRIVATE VOID TLBsetup (int size)
	{
	int i;

	if (size == CPU.TLB.size) return;

	CPU.TLB.mask  = (1 << size) - 1 ;
	CPU.TLB.index = 0 ;

	for (i=0; i < 1<<TLB_SIZE; i++)
		CPU.TLB.entry[i].tag = ATU_M_PURGE;

	CPU.TLB.size = size;
	}



	/*==============================================================*/
	/*                 ATUenable                                    */
	/*==============================================================*/

PRIVATE VOID ATUenable (Boolean enable)
	{
	if (CPU.ATU.enabled == enable) return;

	if (enable) {
		MVdeferCount = 16;
	} else {
/*
**  When turning the ATU off, just force ring zero.  In particular, do not do
**  a normal ring transition because we want to leave the stack parameters
**  unaffected.
*/
		MVdeferCount = MVdeferATUoff;
		EA_CURRENT_RING = 0;
		SET_SBR(0);
		PC &= EA_M_ADDRESS;
		}

	CPU.ATU.enabled = enable;
	}


	/*==============================================================*/
	/*                 ATUpurge                                     */
	/*==============================================================*/

PRIVATE VOID ATUpurge (Boolean purgeTLB)
	{
    int i;

/*  Purge the primary ATU slots  */

    for (i=0; i < ATU_MAX; i++)
	ATU[i].tag = ATU_M_PURGE;

/*  Purge the TLB  */

    if (purgeTLB)
	for (i=0; i < 1<<TLB_SIZE; i++)
	    CPU.TLB.entry[i].tag = ATU_M_PURGE;

/*  Purge the IP  */

    PURGE_IP;
	}


	/*==============================================================*/
	/*			    ATUlookup				*/
	/*==============================================================*/

PUBLIC unsigned ATUlookup (int slot, unsigned address)
	{
	unsigned phys;
	unsigned PTE;

	if (! CPU.ATU.enabled)
		 { TLBunmapped++; return address & EA_M_ADDRESS; }
/*
**  Check for an inward reference before we even validate anything.
**
**  NOTE: This only reason for masking the address with the ring mask is to handle
**  the case of a multiword access past the last word of ring 7.  This should wrap to
**  ring 0 and cause an inward access fault.
**
**  Is it better to do the masking here or wherever a subsequent address is generated
**  for a multiword access?
*/
	INWARD_FAULT_CHECK (address & (MV_VA_M_RING | EA_M_ADDRESS))

/*
**  Check the TLB to see if we can find a match.
**
**  Note that a TLB size of zero disables this logic.
*/
	if (CPU.TLB.size) {
		const unsigned tag = address & ATU_MASK;
		int i;
		int index;

		for (i = CPU.TLB.mask+1, index = CPU.TLB.index; i; i--, index = (index-1) & CPU.TLB.mask) {
			if (tag == CPU.TLB.entry[index].tag) {
				/*  check the access bits  */
				ATUcheckAccess (CPU.TLB.entry[index].access, address, ATU[slot].access);
				ATU[slot].tag	= tag;
				ATU[slot].magic	= CPU.TLB.entry[index].magic;
				TLBhit++;
/*
**  Make sure that the ref/mod bits are set correctly.  Just because an entry is in the TLB
**  does not guarantee that it is being accessed the same way that it was when it was cached.
**  Also, it is possible that a ref bit has been cleared.
**
**  Assuming that clearing of ref bits is fairly rare (LMRF/SMRF), would it be better
**  to flush the TLB when clearing a ref bit?
*/
									SET_BIT(memRef,CPU.TLB.entry[index].access & MV_PTE_M_PPA);
				if (ATU[slot].access & MV_PTE_M_W)	SET_BIT(memMod,CPU.TLB.entry[index].access & MV_PTE_M_PPA);

				return address ^ ATU[slot].magic;
			}
		}
	}

/*
**  The TLB lookup failed, map the address and store the result.
*/
	TLBmiss++;
	PTE = ATUlocatePTE (address, CPU.SBR + MV_VA_RING(address));

	if (! PTE)
	    PTE = PTE;

	if (! (PTE & MV_PTE_M_V))
			 PROTECTION_FAULT(3,address)
	ATUcheckAccess (PTE, address, ATU[slot].access);

	phys = ((PTE & MV_PTE_M_PPA) << 10) | (address & MV_VA_M_OFFSET);

/*
**  If the "ignorePageFaults" flag is set, the memory access should check for
**  protection violations, but not page fault (M) violations.
**
**  In this case, if we do get a page fault, we will ignore it.  But if we
**  ignore it, we must also abort the rest of processing.  That is, we must
**  not store the page information in the TLB.
**
**  The presense of a page in the TLB effectively validates the page, preventing
**  further checks on the page.  In particular, no more (M) checks will be done
**  on the page.  If we allowed the page to be entered into the TLB, a subsequent
**  memory access could use the TLB information, even though it is not valid and
**  should raise a page fault!
**
**  NOTE: Even if page faults should be ignored, a page fault on the intermediate
**  table of a 2-level page table will still occur!  Otherwise, there would not be
**  any way to get to the protection information.
*/

        if (!(PTE & MV_PTE_M_M)) {
            if (CPU.ATU.ignorePageFaults) {
                return phys;
            } else {
                PAGE_FAULT(4,address)
            }
        }
	if ((PTE & MV_PTE_M_PPA) >= (unsigned)mmpu_mem_size) PAGE_FAULT(0,address)

						SET_BIT(memRef,PTE & MV_PTE_M_PPA);
	if (ATU[slot].access & MV_PTE_M_W)	SET_BIT(memMod,PTE & MV_PTE_M_PPA);

	ATU[slot].tag   = address & ATU_MASK;
	ATU[slot].magic = address ^ phys;

/*
**  Save the mapping info in a TLB slot.
*/
	CPU.TLB.index = (CPU.TLB.index + 1) & CPU.TLB.mask;

	CPU.TLB.entry[CPU.TLB.index].tag   = ATU[slot].tag;
	CPU.TLB.entry[CPU.TLB.index].magic = ATU[slot].magic;
	CPU.TLB.entry[CPU.TLB.index].access= PTE;

	return phys;
	}


	/*==============================================================*/
	/*			IOC_Read				*/
	/*==============================================================*/

PRIVATE S_word IOC_Read ( int cmd )
	{
	const int	channel = (cmd >> 12) & 7;
	const int	reg	= cmd & 0x0FFF;
	S_word		value;

	if (cpu_traceIOC) {
		printf ("  IOC%d:%04o  read: ", channel, reg);

		if (reg >= 06000) switch (reg) {
			case 06000: printf ("definition"); break;
			case 07700: printf ("status"	); break;
			case 07701: printf ("mask"	); break;
			case 07702: printf ("CPU dedication"); break;
			default:    printf ("{undefined}\n"); return 0; /*  For an undefined register, return 0 (?)  */
		} else {
			const Boolean BMC = reg < 04000;

			printf ("%s %04o%c", BMC ? "BMC" : "DCH", (BMC ? reg : reg - 04000) >> 1,
				(reg & 1) ? 'L' : 'H');
			}
		}

	 /*  For a non-existant IOC, return 0 (?)  */
	if (! IOC[channel].enabled) {
		if (cpu_traceIOC) printf ("  (IOC not active)\n");
		return 0;
		}

	if (reg >= 06000) switch (reg) {
		case 06000: value = IOC[channel].definition | 1	;
			value &= 0x9FC3;
			value |= channel << 2;
			break;

		case 07700: value = IOC[channel].status	| 4	;
			if (IOC_extDCH) value |= 8;
			if ((channel == 0) && (dev_intr & INT_DEV)) value |= 1;
			break;

		case 07701: value = IOC_channelMask		; break;
		case 07702: value = IOC[channel].CPUdedication	; break;
	} else {
		L_word slotValue = IOC[channel].slots[reg >> 1];
		if (!(reg & 1)) slotValue >>= 16;
		value = (S_word) slotValue;
		}
	if (cpu_traceIOC) printf ("  [%04X]\n", value);
	return value;
	}


	/*==============================================================*/
	/*			IOC_mapDCH				*/
	/*==============================================================*/

PRIVATE void IOC_mapDCH (int channel, int slot)
	{
	int DCHslot = slot - 02000;
	int IOCmap;
	int DCHmap;

	if (DCHslot >= mmpu_log_pages)
		return;

	IOCmap = IOC[channel].slots[slot];
	DCHmap = IOCmap & 0x3FFF;

	if (IOCmap & MSB32) DCHmap |= MMPU_A_VP;
	mmpu_load_map (MMPU_DCH_OFFSET, DCHslot, DCHmap);
	}


	/*==============================================================*/
	/*			IOC_WriteDefinition			*/
	/*==============================================================*/

PRIVATE void IOC_WriteDefinition (int channel, S_word value)
	{
	S_word changes;
	int i;
	static const unsigned errorBits = 0x1980;

	value &= 0x1FC2;
	value ^= IOC[channel].definition & errorBits;

	if (value & errorBits) value |= 0x8000;

	changes = IOC[channel].definition ^ value;
	IOC[channel].definition	= value;

#define REPORT(bit,msg) if (changes & bit) \
	printf ("     %s %s\n", (value & bit) ? "Set" : "Clear", msg);


	if (cpu_traceIOC) {
		REPORT (IOCD_M_BVE, "BMC validity error")
		REPORT (IOCD_M_DVE, "DCH validity error")
		REPORT (IOCD_M_BAP, "BMC address error")
		REPORT (IOCD_M_BDP, "BMC data error")
		if (changes & IOCD_M_DIS)
			printf ("     %sable BMC block transfers\n", (value & IOCD_M_DME) ? "Dis" : "En");
		}
#undef REPORT

	if (changes & IOCD_M_DME) {
		if (cpu_traceIOC)
			printf ("     %sable DCH mapping\n", (value & IOCD_M_DME) ? "En" : "Dis");

		for (i = 0; i < mmpu_log_pages; i++)
			if (value & IOCD_M_DME)
				IOC_mapDCH (channel, i);
			else
				mmpu_load_map (MMPU_DCH_OFFSET, i, i);
		}
	}


	/*==============================================================*/
	/*			IOC_WriteMask				*/
	/*==============================================================*/

PRIVATE void IOC_WriteMask (S_word value)
	{
	S_word mask;
	int i;

	if (cpu_traceIOC)
		printf ("     Mask channels: ");

	for (i = 0, mask = 0x80; i < IOC_COUNT; i++, mask >>= 1) {
		if (value & mask) {
			IOC[i].status |= IOCS_M_CMB;
			if (cpu_traceIOC)
				printf ("%d ",i);
		} else {
			IOC[i].status &= ~IOCS_M_CMB;
		}
	}
	if (cpu_traceIOC)
		printf ("\n");

	if (value & 0x80) {		/*  Make the interrupt enable match IOC 0  */
		{ DEV_CLR_INTR( INT_ION_IOC_ENABLE ) ; }
	} else {
		{ DEV_SET_INTR( INT_ION_IOC_ENABLE ) ; } /*  update interrupt system	*/
	DEV_UPDATE_INTR ;
	}

	IOC_channelMask = value;
	}


	/*==============================================================*/
	/*			IOC_Write				*/
	/*==============================================================*/

//  NOTE: IOC #7 is a special case.  Set all defined channels.

PUBLIC void IOC_Write ( int cmd, S_word value )
	{
	const int channel = (cmd >> 12) & 7;
	const int reg = cmd & 0x0FFF;

	if (cpu_traceIOC) {
		printf ("  IOC%d:%04o write: ", channel, reg);

		if (reg >= 06000) switch (reg) {
			case 06000: printf ("definition"); break;
			case 07700: printf ("status (RO)"); break;
			case 07701: printf ("mask"	); break;
			case 07702: printf ("CPU dedication"); break;
			default:    printf ("{undefined}");
		} else {
			const Boolean BMC = reg < 04000;

			printf ("%s %04o%c", BMC ? "BMC" : "DCH", (BMC ? reg : reg - 04000) >> 1,
				(reg & 1) ? 'L' : 'H');
		}
		if (channel != 7 && !IOC[channel].enabled) {
			printf ("  (IOC not active)  [%04X]\n", value);
			return;
			}

		printf ("  [%04X]\n", value);
		}

	if (channel == 7) {
		const Boolean traceIOC = cpu_traceIOC;
		int i;
		cpu_traceIOC = FALSE;
		for (i=0; i < IOC_COUNT; i++) IOC_Write ((i << 12) | reg, value);
		cpu_traceIOC = traceIOC;
		return;
		}

	if (! IOC[channel].enabled) return;

	if (reg >= 06000) switch (reg) {
		case 06000: IOC_WriteDefinition (channel, value); break;
//		case 07700: IOC[channel].status		= value ; break;
		case 07701: IOC_WriteMask (value)		; break;
		case 07702: IOC[channel].CPUdedication	= value ; break;
	} else {
		IOC[channel].slots[reg >> 1] = (reg & 1)
			? (IOC[channel].slots[reg >> 1] & HW_MASK) | (value & LW_MASK)
			: (IOC[channel].slots[reg >> 1] & LW_MASK) | (value << 16);

		if (reg >= 04000)
			IOC_mapDCH (channel, reg >> 1);
		}
	}


PUBLIC S_word *CPU_IOC_mapBMC (int channel, unsigned address)
	{
	return mem + ((IOC[channel].slots[address >> 10] << 10) | (address & 0x3FF));
	}


PUBLIC S_word *CPU_IOC_mapDCH (int channel, unsigned address)
	{
	return mem + ((IOC[channel].definition & IOCD_M_DME) ?
		((IOC[channel].slots[02000 + (address >> 10)] << 10) | (address & 0x3FF))
		: address);
	}


	/*==============================================================*/
	/*			IOC_LMP					*/
	/*==============================================================*/

//  NOTE: IOC #7 is a special case.  Set all defined channels.

PRIVATE void IOC_LMP ( int slot, int channel, L_word map )
	{
	const Boolean BMC = slot < 02000;

	if (cpu_traceIOC) {
		printf ("  IOC%d:%04o   LMP: %s %04o", channel, slot, BMC ? "BMC" : "DCH",
			(BMC ? slot : slot - 02000));

		if (channel != 7 && !IOC[channel].enabled) {
			printf ("  (IOC not active)  [%04X]\n", map);
			return;
		}

		printf ("  [%08X]\n", map);
	}

	if (channel == 7) {
		const Boolean traceIOC = cpu_traceIOC;
		int i;
		cpu_traceIOC = FALSE;
		for (i=0; i < IOC_COUNT; i++) IOC_LMP (slot, i, map);
		cpu_traceIOC = traceIOC;
	} else {

		if (! IOC[channel].enabled) return;

		IOC[channel].slots[slot] = map;

		if (BMC) {
			;
		} else {
			IOC_mapDCH (channel, slot);
			}
		}
	}


	/*==============================================================*/
	/*			IOC_Reset				*/
	/*==============================================================*/

PRIVATE void IOC_Reset ( void )
	{
	int	i;
	Boolean	traceIOC;

	traceIOC = cpu_traceIOC;
	cpu_traceIOC = FALSE;

#if 1
	if (traceIOC) printf ("  Reset IOCs\n");
#endif

	IOC_WriteMask (0x7E);
	for (i = 0; i < IOC_COUNT; i++) {
		IOC[i].definition &=
			~(IOCD_M_ICE|IOCD_M_BVE|IOCD_M_DVE|IOCD_M_BAP|
			  IOCD_M_BDP|IOCD_M_DIS|IOCD_M_DME);
		}
	cpu_traceIOC = traceIOC;
	}


#endif	/*  TARGET_MV  */

	/*==============================================================*/
	/*			   e_stack_over				*/
	/*==============================================================*/

PRIVATE void e_stack_over (void)
	{
	/*--------------------------------------*/
	/*  stack overflow handling...		*/
	/*  common stack under/over-flow error	*/
	/*  handler, push return block onto	*/
	/*  current stack			*/

	SET_SP(SP & 0x7FFF );
	SET_SL(SL | 0x8000 );
	E_PUSH( AC0 )
	E_PUSH( AC1 )
	E_PUSH( AC2 )
	E_PUSH( AC3 )
	E_PUSH( (PC & 0x7FFF) | CARRY_VALUE(0x8000, 0x0000) )
	SET_PC(ext_indirect( 043 )) ;
	ABORT_INSTRUCTION
	}


	/*==============================================================*/
	/*			   EIS_FaultSetup			*/
	/*==============================================================*/

PUBLIC MVREG32 EIS_FaultSetup (void)
	{
    MVREG32 sp;

	FAULT_SANITY_SAVE

	SETUP_FIP(EIS)

#if defined(TARGET_MV)
	if WIDE_INSTRUCTION {
		sp = PUSH_BLOCK(WSP, lastPC, 0);
	} else
#endif  /*  TARGET_MV  */
	{
		E_PUSH( AC0 )
		E_PUSH( AC1 )
		E_PUSH( AC2 )
		E_PUSH( AC3 )
		E_PUSH( ((PC - 1) & 0x7FFF) | CARRY_VALUE(0x8000, 0x0000) )
		sp = 0;
	}
	FAULT_SANITY_RESTORE
	return sp;
	}


	/*==============================================================*/
	/*			   EIS_FaultSetupT2			*/
	/*==============================================================*/

PUBLIC MVREG32 EIS_FaultSetupT2 (unsigned x1, unsigned x2, unsigned x3)
	{
	FAULT_SANITY_SAVE
#if defined(TARGET_MV)
	if (!WIDE_INSTRUCTION)
#endif  /*  TARGET_MV  */
		{
		E_PUSH( x1 )
		E_PUSH( x2 )
		E_PUSH( x3 )
		E_PUSH(  0 )   /*  (what else does DG push use or push on the stack?)  */
		}
	FAULT_SANITY_RESTORE
	return EIS_FAULT_SETUP;
	}


	/*==============================================================*/
	/*			      EIS_Fault				*/
	/*==============================================================*/

PUBLIC void EIS_Fault (int code, MVREG32 sp)
	{

#if defined(TARGET_MV)

	if WIDE_INSTRUCTION {
	    code |= MSB16;
	    SET_PSR(0);
	    uSET_WPC(PZ16Vector(PZ_DecimalFault));
	    EMULATE_TRACE_FAULT ("EIS32", code);
	} else
#endif  /*  TARGET_MV  */
	{
		uSET_WPC(ext_indirect( 046 ) & addrMask_EA16) ;
		EMULATE_TRACE_FAULT ("EIS16", code);
	}

	SET_WAC(0, lastPC);
	SET_WAC(1, code);

#if defined(TARGET_MV)
	if WIDE_INSTRUCTION {
		SET_WSP(sp);
		CHECK_WIDE_STACK_OVERFLOW_FAULT;
	} else
#endif  /*  TARGET_MV  */
		{
		E_OVERFLOW_CHECK
		}
	ABORT_INSTRUCTION
	}


	/*==============================================================*/
	/*			      put_byte				*/
	/*==============================================================*/

PUBLIC unsigned char put_byte( int bp, int datum )
	{
	register S_word	t ;

	/*--------------------------------------------------------------*/
	/*  Put byte to DG byte pointer 'bp' - this might be a bit	*/
	/*  faster than previous implementation(?), but can be made a	*/
	/*  macro in later rev, eh?					*/
	/*--------------------------------------------------------------*/

	/*  temporary slower code due to new map scheme - needs to be	*/
	/*  updated some later time and speeded up!!!			*/

	bp &= 0xFFFF ;
	t = GETMEM( bp >> 1 ) ;	/* $$$ needs to be in-lined to allow 'pc' to work?  */
	if (bp & 0x0001)
		{ t = (S_word) ((datum & 0x00FF) | (t & 0xFF00)) ; }
	else
		{ t = (S_word) ((datum << 8) | (t & 0x00FF)) ; }
	SETMEM( (bp >> 1), (S_word) t );
	return ( (unsigned char) datum ) ;
	}	/*  end of 'put_byte'  */


	/*==============================================================*/
	/*			       get_byte				*/
	/*==============================================================*/

PUBLIC unsigned char get_byte( int bp )
	{
	register S_word	t ;

	/*--------------------------------------------------------------*/
	/*  Get byte at DG byte pointer 'bp' - this might be a bit	*/
	/*  faster than previous implementation(?), but can be made a	*/
	/*  macro in later rev, eh?					*/
	/*--------------------------------------------------------------*/

	t = GETMEM( (bp & 0xFFFF) >> 1 ) ;	/* $$$ needs to be in-lined to allow 'pc' to work?  */
	if (! (bp & 0x0001))
		{ t >>= 8 ; }
	return ( (unsigned char) t ) ;
	}	/*  end of 'get_byte'  */


#define	AUTOINDEX( ADDR )	if (ADDR < autoIndexTop)					\
				    if (ADDR > 017)						\
					{							\
					if (MMPU_PMAP_ENABLED && MMPU_AUTOINDEX_PROTECTED)	\
						{ mmpu_violation(MMPU_V_AUTOINDEX,ADDR) ; }	\
					if (ADDR < 030)						\
						{ SETMEM( ADDR, (S_word) ++inter ) ; }  /* auto-increment: 020-027 */ \
					else							\
						{ SETMEM( ADDR, (S_word) --inter ) ; }  /* auto-decrement: 030-037 */ \
					}


	/*==============================================================*/
	/*			      indirect				*/
	/*==============================================================*/

PUBLIC int indirect( int addr )
	{
	unsigned	inter ;
	unsigned	orig ;
	int		deferMax ;
	int		i ;

	/*--------------------------------------------------------------*/
	/*  enter:	addr		first level indirect address	*/
	/*				(user program address)		*/
	/*								*/
	/*  return:	char		final address resolved		*/
	/*								*/
	/*  exception:	MapException for user program memory reference	*/
	/*		MapException for infinite defer			*/
	/*								*/
	/*  Notes:							*/
	/*								*/
	/*  Initial test for defer reference could be:			*/
	/*								*/
	/*	if ( (char) address > (char) mem_mask )			*/
	/*		{						*/
	/*		address = indirect( address ) ;			*/
	/*		}						*/
	/*								*/
	/*  If mapped systems, 'defer_max' should be set to map value,	*/
	/*  else unmapped systems could be reeeaaal large number.	*/
	/*								*/
	/*  Some DG diagnostics test thousands of defers per reference	*/
	/*  since the unmapped systems allow infinite.			*/
	/*								*/
	/*  'indexTop' should be 040 if autoindexing is supported,	*/
	/*  else 0 if autoindexing is NOT supported (i.e. S/120 or	*/
	/*   microEclipse chip).					*/
	/*								*/
	/*  Assumes 'pmem_read' handles memory address wrapping, so	*/
	/*  masking down to 15-bits if standard Nova not required.	*/
	/*								*/
	/*  Single-level indirect is unrolled out of the loop to speed	*/
	/*  up typical operations, plus help handle MAP quirks.		*/
	/*								*/
	/*	MAP_CHECK_CHANGE used to test for pending map change.	*/
	/*--------------------------------------------------------------*/

	addr &= addrMask_EA16 ;	/*  mask for autoindex testing  */
	orig = inter = (unsigned)(S_word) GETMEM( addr ) ;
	MAP_CHECK_CHANGE		/*  release any pending map change  */
//%%%	AUTOINDEX( addr )

	if (addr < autoIndexTop)
	    if (addr > 017)
		{
		if (MMPU_PMAP_ENABLED && MMPU_AUTOINDEX_PROTECTED)
			{ mmpu_violation(MMPU_V_AUTOINDEX,addr) ; }
		if (addr < 030)
			{ SETMEM( addr, (S_word) ++inter ) ; }  /* auto-increment: 020-027 */
		else
			{ SETMEM( addr, (S_word) --inter ) ; }  /* auto-decrement: 030-037 */
		}

	addr = inter & addrMask_EA16 ;

	/*  WARNING:	DG performs test on original location contents, some
	 *		other vendors use possibly-modified-by-auto-indexing
	 *		contents to determine whether to indirect again...
	 */

	if ( (S_word) orig /* original value */ <= (S_word) addrMask_EA16 /* for 32/64KW testing */ )
		{
		return ( addr ) ;
		}

	deferMax = (CPU_IS_ANY_MV || (MMPU_PMAP_ENABLED && MMPU_DEFER_PROTECTED)) ?
		indirect_max : 65535 ;

	for ( i = 0 ; i < deferMax ; i++ )
		{
		orig = inter = GETMEM( addr /* masked above and belo */ ) ;

		if (addr < autoIndexTop)
		    if (addr > 017)
			{
			if (MMPU_PMAP_ENABLED && MMPU_AUTOINDEX_PROTECTED)
				{ mmpu_violation(MMPU_V_AUTOINDEX,addr) ; }
			if (addr < 030)
				{ SETMEM( addr, (S_word) ++inter ) ; }  /* auto-increment: 020-027 */
			else
				{ SETMEM( addr, (S_word) --inter ) ; }  /* auto-decrement: 030-037 */
			}
		addr = inter & addrMask_EA16 ;

		/*  WARNING:	DG performs test on original location contents, some
		 *		other vendors use possibly-modified-by-auto-indexing
		 *		contents to determine whether to indirect again...
		 */

		if ( (S_word) orig /* original value */ <= (S_word) addrMask_EA16 /* for 32/64KW testing */ )
			{ return ( addr ) ; }
		}
	/*  This should call the VC to tell of error condition  */

#if defined(TARGET_MV)
	if (CPU_IS_ANY_MV) PROTECTION_FAULT (5, MVEA16(addr))
#endif

	if (MMPU_PMAP_ENABLED)
		{ mmpu_violation( MMPU_V_INDIRECT, (PC - 1) ) ; }
	/*  force return with RET_INDIRECT to VC  */

	longjmp( cpu_jmp_fault, RET_INFINITE ) ;
	return ( 0 ) ;			/*  (keep compiler happy)  */
	}	/*  end of 'indirect'  */


	/*==============================================================*/
	/*			    ext_indirect			*/
	/*==============================================================*/

PUBLIC unsigned ext_indirect( unsigned addr )
	{
	unsigned	next_addr ;
	int		deferMax ;
	int		i ;

	/*--------------------------------------------------------------*/
	/*  enter:	addr		first level indirect address	*/
	/*				(user program address)		*/
	/*								*/
	/*  return:	char		final address resolved		*/
	/*								*/
	/*  exception:	MapException for user program memory reference	*/
	/*		MapException for infinite defer			*/
	/*								*/
	/*  Notes:							*/
	/*								*/
	/*  Initial test for defer reference could be:			*/
	/*								*/
	/*	if ( (char) address > (char) addrMask_EA16 )		*/
	/*		{						*/
	/*		address = indirect( address ) ;			*/
	/*		}						*/
	/*								*/
	/*  WARNINGS:	same as 'indirect' except that no autoindex	*/
	/*		checking is done;				*/
	/*								*/
	/*		No MAP_CHECK_CHANGE done to enable any pending	*/
	/*		map changes.					*/
	/*								*/
	/*  If mapped systems, 'defer_max' should be set to map value,	*/
	/*  else unmapped systems could be reeeaaal large number.	*/
	/*								*/
	/*  Some DG diagnostics test thousands of defers per reference	*/
	/*  since the unmapped systems allow infinite.			*/
	/*								*/
	/*  Assumes 'pmem_read' handles memory address wrapping, so	*/
	/*  masking down to 15-bits if standard Nova not required.	*/
	/*								*/
	/*  NOTE: This assumption is NOT valid for the MV target.	*/
	/*--------------------------------------------------------------*/


	next_addr = (unsigned)(S_word) GETMEM( addr ) ;
	if ( (S_word) next_addr /* original value */ <= (S_word) mem_mask /* for 32/64KW testing */ )
		{ return ( next_addr ) ; }

	deferMax = (CPU_IS_ANY_MV || (MMPU_PMAP_ENABLED && MMPU_DEFER_PROTECTED))
			? indirect_max
			: 65535 ;

	for ( i = 0 ; i < deferMax ; i++ )
		{
		next_addr = (unsigned)(S_word) GETMEM( next_addr ) ;
		if ( (S_word) next_addr /* original value */ <= (S_word) mem_mask /* for 32/64KW testing */ )
			{ return ( next_addr ) ; }
		}
	/*  This should call the VC to tell of error condition  */

#if defined(TARGET_MV)
	if (CPU_IS_ANY_MV) PROTECTION_FAULT (5, MVEA16(next_addr))
#endif

	if (MMPU_PMAP_ENABLED)
		{ mmpu_violation( MMPU_V_INDIRECT, (PC - 1) ) ; }
	/*  force return with RET_INDIRECT to VC  */

	longjmp( cpu_jmp_fault, RET_INFINITE ) ;
	return ( 0 ) ;			/*  (keep compiler happy)  */
	}	/*  end of 'ext_indirect'  */


	/*==============================================================*/
	/*			     ext_mem_ref			*/
	/*==============================================================*/

PUBLIC int ext_mem_ref( int index )
	{
	int		srcAC ;		/*  original value	*/
	int		dstAC ;		/*  displacement value	*/

	/*--------------------------------------------------------------*/
	/*  Handle extended addressing references (currently used by	*/
	/*  Eclipse FPU data movement)					*/
	/*--------------------------------------------------------------*/

	switch ( (index & 3) )
		{
	case 0:	/*  page 0        */	FETCH(srcAC); dstAC = srcAC;	break ;
	case 1:	/*  PC relative   */	EXTENDED_ADDRESS( PC-1  )	break ;
	case 2:	/*  AC2 relative  */	EXTENDED_ADDRESS( AC2 )		break ;
	case 3:	/*  AC3 relative  */	EXTENDED_ADDRESS( AC3 )		break ;
		}
	if ( INDIRECT_BIT(srcAC) )
		{
		/*  follow indirect chain - maybe auto inc/dec also  */

		MAP_CHECK_CHANGE
		dstAC = ext_indirect( dstAC ) ;
		}
	return ( dstAC & 0x7FFF ) ;
	}	/*  end of 'ext_mem_ref'  */


	/*==============================================================*/
	/*			      short_EA				*/
	/*==============================================================*/

PUBLIC int short_EA( int inst )
	{
	register int		ea ;
	register int		orig ;
	register int		inter ;

	/*--------------------------------------------------------------*/
	/*  Calculate Nova "short Effective Address" based on specified	*/
	/*  instruction.  This routine is for reference only at this	*/
	/*  time and not used by the CPU emulation software.  It may	*/
	/*  be used for debugging or regressions purposes.		*/
	/*								*/
	/*  Warnings:	Don't use macros in here since they may recurse	*/
	/*		infinitely.					*/
	/*								*/
	/*  Notes:	uses macros AC2 and AC3, therefore current	*/
	/*		values of 'accs[2]' and 'accs[3]'.		*/
	/*								*/
	/*		result is masked down to 'mem_mask' bits so 	*/
	/*		both 32KW and 64KW address supported.		*/
	/*								*/
	/*		Autoindex controlled by 'autoIndexTop' value;	*/
	/*		should be 040 for autoindex support, else 0.	*/
	/*								*/
	/*		'indirect()'called for indirect addresses.	*/
	/*--------------------------------------------------------------*/

	switch ( (inst >> 8) & 0x003 )
		{
	case 0:	/*  page zero  */
		ea = inst & 0377 ;
		break ;

	case 1:	/*  PC relative  */
		ea = (((signed short)(signed char)inst) - 1 + PC) & mem_mask ;
		break ;

	case 2:	/*  index AC2  */
		ea = (((signed short)(signed char)inst) + AC2) & mem_mask ;
		break ;

	case 3:	/*  index AC3  */
		ea = (((signed short)(signed char)inst) + AC3) & mem_mask  ;
		/*  <no 'break' needed>  */
		}

	if ( ! (inst & 02000) )
		{
		return ( ea ) ;
		}

	/*  unroll one level of indirect for better speed,	*/
	/*  if > 1 indirect level then use 'indirect' routine	*/
	/*  as called below					*/

	orig = inter = (unsigned)(S_word) GETMEM( ea ) ;
	MAP_CHECK_CHANGE		/*  release any pending map change  */
	if (ea < autoIndexTop)
	    if (ea > 017)
		{
		if (MMPU_PMAP_ENABLED && MMPU_AUTOINDEX_PROTECTED)
			{ mmpu_violation(MMPU_V_AUTOINDEX,ea) ; }
		if (ea < 030)
			{ SETMEM( ea, (S_word) ++inter ) ; }  /* auto-increment: 020-027 */
		else
			{ SETMEM( ea, (S_word) --inter ) ; }  /* auto-decrement: 030-037 */
		}
	ea = inter & mem_mask ;
	if ( (S_word) orig /* original value */ > (S_word) mem_mask /* for 32/64KW testing */ )
		{ ea = indirect( ea ) ; }
	return ( ea ) ;
	}	/*  end of 'short_EA'  */



	/*==============================================================*/
	/*			    short_EA_lef			*/
	/*==============================================================*/

PUBLIC int short_EA_lef( int inst )
	{
	register int	ea ;
	unsigned	inter ;
	unsigned	orig ;
	int		deferMax ;
	int		i ;

	/*--------------------------------------------------------------*/
	/*  Calculate Nova "short Effective Address" based on specified	*/
	/*  instruction.  This routine is for reference only at this	*/
	/*  time and not used by the CPU emulation software.		*/
	/*								*/
	/*  Used -only- by Eclipse LEF code since this returns full 16	*/
	/*  bits rather than 15 bits of 'short_EA' routine.  This is	*/
	/*  needed by Eclipse code.					*/
	/*--------------------------------------------------------------*/

	switch ( (inst >> 8) & 0x003 )
		{
	case 0:	/*  page zero  */
		ea = inst & 0377 ;
		break ;

	case 1:	/*  PC relative  */
		ea = (((signed short)(signed char)inst) - 1 + PC) ;
		break ;

	case 2:	/*  index AC2  */
		ea = (((signed short)(signed char)inst) + AC2) ;
		break ;

	case 3:	/*  index AC3  */
		ea = (((signed short)(signed char)inst) + AC3)  ;
		/*  <no 'break' needed>  */
		}

	if ( ! (inst & 02000) )
		{
		return ( (ea & 0xFFFF) ) ;  /* $$$ full 16-bits for LEF! */
		}

	orig = inter = (unsigned)(S_word) GETMEM( ea /* already masked with 'mem_mask' above */ ) ;
	MAP_CHECK_CHANGE		/*  release any pending map change  */
	if (ea < autoIndexTop)
	    if (ea > 017)
		{
		if (MMPU_PMAP_ENABLED && MMPU_AUTOINDEX_PROTECTED)
			{ mmpu_violation(MMPU_V_AUTOINDEX,ea) ; }
		if (ea < 030)
			{ SETMEM( ea, (S_word) ++inter ) ; }  /* auto-increment: 020-027 */
		else
			{ SETMEM( ea, (S_word) --inter ) ; }  /* auto-decrement: 030-037 */
		}
	ea = inter ;	/*  may be 16-bit if autoindex operation occurred  */
	if ( (S_word) orig /* original value */ <= (S_word) 0x7FFF /* only Eclipse 32KW addressing */ )
		{ return ( ea /* 16-bits, not masked to 15 bits */ ) ; }

	deferMax = (CPU_IS_ANY_MV || (MMPU_PMAP_ENABLED && MMPU_DEFER_PROTECTED))
			? indirect_max
			: 65535 ;
	for ( i = 0 ; i < deferMax ; i++ )
		{
		ea = ea & 0x7FFF ;		/*  mask for autoindex testing  */
		orig = inter = (unsigned)(S_word) GETMEM( ea ) ;
		if (ea < autoIndexTop)
		    if (ea > 017)
			{
			if (MMPU_PMAP_ENABLED && MMPU_AUTOINDEX_PROTECTED)
				{ mmpu_violation(MMPU_V_AUTOINDEX,ea) ; }
			if (ea < 030)
				{ SETMEM( ea, (S_word) ++inter ) ; }  /* auto-increment: 020-027 */
			else
				{ SETMEM( ea, (S_word) --inter ) ; }  /* auto-decrement: 030-037 */
			}
		ea = inter ;
		if ( (S_word) orig /* original value */ <= (S_word) 0x7FFF /* only Eclipse 32KW addressing */ )
			{ return ( (ea & 0xFFFF) ) ; }   /* $$$ 16-bits, not masked to 15 bits */
		}
	/*  This should call the VC to tell of error condition  */

#if defined(TARGET_MV)
	if (CPU_IS_ANY_MV) PROTECTION_FAULT (5, MVEA16(ea))
#endif

	if ( MMPU_PMAP_ENABLED )
		{ mmpu_violation( MMPU_V_INDIRECT, (PC - 1) ) ; }

	/*  force return with RET_INDIRECT to VC  */

	longjmp( cpu_jmp_fault, RET_INFINITE ) ;
	return ( 0 ) ;			/*  (keep compiler happy)  */
	}	/*  end of 'short_EA_lef'  */


	/*--------------------------------------------------------------*/
	/*			       vct				*/
	/*--------------------------------------------------------------*/

static void vct( void )
	{
	unsigned		device ;
	unsigned		base ;
	unsigned		table ;
	unsigned		dct ;

	/*--------------------------------------------------------------*/
	/*  Eclipse VCT instruction handler				*/
	/*								*/
	/*  enter:	S_word		current program counter (points	*/
	/*				to displacement part of op)	*/
	/*								*/
	/*  return:	S_word		new program counter value	*/
	/*								*/
	/*	Note:	Different Eclipses may return different device	*/
	/*		code values if no device is interrupting...	*/
	/*		some may read 0s from the data bus, some may	*/
	/*		read all 1s.  CPU variable controls this in	*/
	/*		INTA-handling code.				*/
	/*--------------------------------------------------------------*/

	FETCH(base);
//%%%
	device = inta() & 0077 ;	/* in case no device outstanding */
	dct    = (base + device) & 0x7FFF ;
	table  = GETMEM( dct ) ;
	dct    = table & 0x7FFF ;

	if (! (table & 0x8000))
		{
		/*  mode A - just return our new interrupt address  */

		if ((dev_intr & INT_ION) != 0) 
			{	/*  sanity check - ints still on?  Hmmmm.  */
			printf( "\r\n *** INTERNAL ERROR: VCT instruction mode A with ION set! *** \r\n" ) ;
			}
		SET_PC(dct & 0x7FFF) ;
		return ;
		}

	if (base & 0x8000)
		{
		S_word		o_sp ;
		S_word		o_fp ;
		S_word		o_sl ;
		S_word		o_sf ;

		/*  stack change bit set - modes D & E,	*/
		/*  save old stack state on new stack	*/

		o_sp = GETMEM( 040 ) ;	/* 040 */
		o_fp = GETMEM( 041 ) ;	/* 041 */
		o_sl = GETMEM( 042 ) ;	/* 042 */
		o_sf = GETMEM( 043 ) ;	/* 043 */

		SET_SP(GETMEM( 004 ) );
		SET_SL(GETMEM( 006 ) );
		SETMEM(PZ_StackFault, GETMEM( 007 ));

		E_PUSH( o_sp ) ;
		E_PUSH( o_fp ) ;
		E_PUSH( o_sl ) ;
		E_PUSH( o_sf ) ;
		/*  when are MAP and stack violations checked?  */
		}

	if (GETMEM(dct) & 0x8000)
		{
		/*  mode B and D - push return block on stack  */

		E_PUSH( AC0 ) ;
		E_PUSH( AC1 ) ;
		E_PUSH( AC2 ) ;
		E_PUSH( AC3 ) ;
		E_PUSH( (S_word) ((GETMEM(0) & 0x7FFF) | CARRY_VALUE(0x8000, 0x0000) ) ) ;
		/*  AC3 does -NOT- get set to SP in this case  */
		/*  when does MAP violation get tested for?  */
		}

	/*  modes B - E common handling  */

	SET_PC(GETMEM(dct) & 0x7FFF) ;
	pmask	= (S_word) GETMEM( ((dct+1) & 0x7FFF) ) ;
	pmask  |= (S_word) (device=(S_word)GETMEM( 005 )) ;
	mask_out( pmask ) ;
	E_PUSH( (S_word) device ) ;
	SETMEM(5, pmask);
	SET_AC(0, pmask) ;
	SET_AC(2, dct & 0x7FFF) ;

	/*  turn interrupts on - but delay at least one instruction(!)	*/
	/*  (delay is undocumented DG "feature")			*/

	DEV_SET_INTR( INT_ION ) ;
	DEV_CLEAR_INTR( INT_NO_ION_PENDING ) ;
	DEV_UPDATE_INTR ;			/*  update interrupt system	*/
	ion_defer = INT_NO_ION_PENDING ;
	DIO_ION		/*  notify DIO subsystem if appropriate  */
		
	/*  stack fault?  */

	if (SP > SL)
		{
		/*  yes - do we need to turn off or defer 
		 *  interrupts and handle the stack fault?
		 */

		SET_SP (SP & 0x7FFF) ;
		SET_SL (SL | 0x8000) ;

		E_PUSH( AC0 ) ;
		E_PUSH( AC1 ) ;
		E_PUSH( AC2 ) ;
		E_PUSH( AC3 ) ;
		E_PUSH( (S_word) ((PC & 0x7FFF) | CARRY_VALUE(0x8000, 0x0000) ) ) ;

		/*  AC3 does -NOT- get set to SP in this case  */

		base = GETMEM( 043 );
		FOLLOW_INDIRECT_BIT(base);
		SET_PC(base);
		}
	/*  return - 'pc' already updated  */
	SET_PC (PC & 0x7FFF) ;
	}	/*  end of 'vct'  */


#define	CPU_TRACE_CHAR	'^'

#if 0
#define	CPU_TRACE_INT_ENTRY( n, f, d )		{  n,  f,  -1,   & d, NULL  },
#define	CPU_TRACE_SWORD_ENTRY( n, f, d )	{  n,  f,  -1,  NULL,  & d  },

struct	{
	char *		name ;
	char *		dformat ;
	int		memloc ;
	int *		iptr ;
	S_word *	wptr ;
	}    cpu_trace_info[] =
		{
		CPU_TRACE_INT_ENTRY( "AC0",	"%06o",		AC0	)
		CPU_TRACE_INT_ENTRY( "AC1",	"%06o",		AC1	)
		CPU_TRACE_INT_ENTRY( "AC2",	"%06o",		AC2	)
		CPU_TRACE_INT_ENTRY( "AC3",	"%06o",		AC3	)
		CPU_TRACE_INT_ENTRY( "CARRY",	"%06o",		carry	)
		CPU_TRACE_INT_ENTRY( "PC",	"%06o",		PC	)

		{  NULL,  NULL,  -1,  NULL,  NULL  }
		} ;

#endif

PUBLIC char * cpu_format( FILE * fp, char * fmt )
	{
	char		buff[ 1024 ] ;
	char *		dp ;
	char *		sp ;

	buff[0] = '\0' ;
	for ( dp = &buff[0], sp = fmt ; *sp != '\0' ; )
		{
		if ( (*sp != '%') && (*sp != CPU_TRACE_CHAR) )
			{
			*(dp++) = *(sp++) ;
			}
		else
			{
			/*  get next item
			for ( s1 = (++sp) ; (*s1 != CPU_TRACE_CHAR) && (*s1 != '\0') && (*s1 != ',') && (! isspace(*s1)) ; )
					{}
			a = sp - d1 - 1 ;
			if ( (*s1 == ',') || (*s == '%') )
				{
				format specified
				}
			else if ( *s1 == '!' )
				{
				++s1 ;
				}
			else
				{
				}
			lookup name
			if mem loc
				{
				}
			else if ( S_word * )
				{
				}
			else if ( )
				{
				}
			else
				{
				???
				}
			sprintf( &buff[ strlen(fmt) ], xxx, p ) ;
			 *  convert
			 *  printf
			 */
			*(dp++) = *(sp++) ;
			}
		}
	if ( fp == NULL )
		{
		fp = stdout ;
		}
	fprintf( fp, &buff[0] ) ;
	fflush( fp ) ;
	return ( NULL ) ;
	}	/*  end of 'cpu_format'  */


		/*----------------------------------------------*/
		/*		   emulate_trace		*/
		/*----------------------------------------------*/

	PRIVATE void emulate_trace( S_word inst )
		{
		/*------------------------------------------------------*/
		/*  'Display" CPU state					*/
		/*							*/
		/*  Clean this up for read/validity checking... maybe	*/
		/*  'dissemble' will need to do the PMAP_READ_VALID	*/
		/*  checking for a second word, else have warning that	*/
		/*  instruction next to read/validity protected page	*/
		/*  will not display properly.				*/
		/*							*/
		/*  Display '-' before instruction in single cycle mode	*/
		/*------------------------------------------------------*/

		/*  WARNING:  This does not work for XCT instructions, eh?
		 */

		EMULATE_TRACE_FILE
		if (       ((cpu_trace_map   == -1) || (cpu_trace_map   == mmpu_pnum))
			&& ((cpu_trace_loc1  == -1) || (cpu_trace_loc1  == GETMEM(1)))
			&& ((cpu_trace_pmask == -1) || (cpu_trace_pmask == pmask))
		   )
			{
			S_word opcodes[4] ;
			int count ;

			opcodes[0] = inst;
//%%%
//%%%			count	   = dism_load_opcodes (&opcodes[1], PC, 3) + 1 ;

			/*  (check for in single cycle, plus changed registers)  */

			if (CPU_IS_ANY_ECLIPSE)
				{
				sp = MASK_AC( (PMEM_READ_VALID(040)? SP : 0) ) ;
				fp = MASK_AC( (PMEM_READ_VALID(041)? FP : 0) ) ;
				}
		//%%%
		//%%%	fprintf( EMULATE_FP,
		//%%%		/* "%08x  %04x  %04x %04x  %06o / %06o   %06o  %06o  %06o  %06o  %d  %s \n",
		//%%%		 */
		//%%%		"%08x  %08x %04x %d  %06o %06o %c%06o / %06o   %06o  %06o  %06o  %06o  %d  %c%s \n",
		//%%%		(unsigned) dev_intr,
		//%%%		/* (unsigned) FPSR.status, (unsigned) fpu_tmp_pc, (unsigned) FPSR.pc,
		//%%%		 */
		//%%%		(unsigned) mmpu_status, (unsigned) map_status, (unsigned) mmpu_dnum,
		//%%%		(unsigned) /* sp */ FPSR.status, (unsigned) /* map_new_status /* fp */ FPSR.fppc,
		//%%%		(char)((mmpu_pnum == 0)? ' ' : ('@' + mmpu_pnum) ),
		//%%%		(unsigned) (lastPC & mem_mask), (unsigned) inst,
		//%%%		(unsigned) AC0, (unsigned) AC1, (unsigned) AC2, (unsigned) AC3, (unsigned) CARRY_VALUE(1,0),
		//%%%		(char) ((dev_intr & INT_SINGLE_CYCLE)? '-' : ' '),
		//%%%		dissemble( opcodes, count, lastPC, AC2, AC3 )
		//%%%		) ;
			fflush( EMULATE_FP ) ;
			}
		}	/*  end of 'emulate_trace'  */



	/*  next rev:	32-bit word defining: oscall, file * 1, file * 2, chan #  */


	static int	file_nums[] =
			{
			 0,	 1,	 2,	 4,	 5,	 6,	 7,	 8,	14,
			19,	20,	21,	24,	32,	35,	41,	42,	45,
			52,
			-1
			} ;


		/*----------------------------------------------*/
		/*		 emulate_os_trace		*/
		/*----------------------------------------------*/

	PRIVATE void emulate_os_trace( void )
		{
#ifdef	_NO_MORE_	//%%%
		int		code ;
		char *		p ;
		int		ctcb ;
		int		chan ;
		extern char *	svc_call_names[] ;
		extern char *	scl_call_names[] ;
		extern char *	io_call_names[] ;
		extern char *	str_from_user( char * dst, S_word src ) ;
		char		name[ STRING_SIZE ] ;
		int		a ;
		int		tac0 ;
		int		tac1 ;
		int		tac2 ;
		int		tac3 ;
		int		tpc ;

		/*------------------------------------------------------*/
		/*------------------------------------------------------*/

		EMULATE_TRACE_FILE
		code = AC0 & 0xFFFF ;
		ctcb = -1 ;
		chan = -1 ;
		name[0] = '\0' ;
		p = "???" ;
		if ( code < 16 )
			{
			p = svc_call_names[ code ] ;
			if ( ! (cpu_trace_trap & (1 << code)) )
				{
				p = NULL ;	/*  don't trace him  */
				}
			if ( code == 9 )
				{
				/*
				if ( TRACE_RDOS )
					{
					fflush( stdout ) ;
					fprintf( EMULATE_FP, ".REMAP,  PC: %06o   AC0: %06o   AC1: %06o   AC2: %06o   TCB: %06o\r\n",
						(unsigned) orig_pc, (unsigned) AC0, (unsigned) AC1, (unsigned) AC2, (unsigned) mem[USTCT] ) ;
					fprintf( EMULATE_FP, "         [map block: %d   window page: %d   count: %d%s] \r\n",
						(unsigned) (start >> 8), (unsigned)(start & 0x00FF), (unsigned) (AC2 & 0x7FFF), ((AC2 & 0x8000) != 0)? " (shared)" : "" ) ;
					}
				 */
				}
			}
		else if ( cpu_trace_trap < 0xFFFF )
			{
			p = NULL ;	/*  don't trace RDOS calls  */
			}
		else if ( code >= 02000 )
			{
			p = "illegal TCB address" ;
			}
		else
			{
			int	subcall ;

			/*  if < 02000 then probably TCB with OS call  */

#define	SCL_CALL_MAX	 61	/*  (should be common with RDOS.C)  */
#define	IO_CALL_MAX	 53

			ctcb = code ;		
			code  = (unsigned)(S_word) GETMEM( (ctcb + TSYS) ) ;
			tac0  = (unsigned)(S_word) GETMEM( (ctcb + TAC0) ) ;
			tac1  = (unsigned)(S_word) GETMEM( (ctcb + TAC1) ) ;
			tac2  = (unsigned)(S_word) GETMEM( (ctcb + TAC2) ) ;
			tac3  = (unsigned)(S_word) GETMEM( (ctcb + TAC3) ) ;
			tpc   = (unsigned)(S_word) GETMEM( (ctcb + TPC ) ) ;

			subcall = (code >> 8) & 0x00FF ;
			if ( subcall == 34 )
				{
				p = (subcall < IO_CALL_MAX)?
					  p = scl_call_names[ code & 0x00FF ]
					: "illegal RDOS SCL call" ;
				}
			else
				{
				p = (subcall < IO_CALL_MAX)?
					  p = io_call_names[ subcall ]
					: "illegal RDOS I/O call" ;
				chan = ((code & 077) == 077)?
					  tac2  & 0x00FF
					: (code & 077) ;
				for ( a = 0 ; file_nums[a] != -1 ; a++ )
				    if ( subcall == file_nums[a] )
					{
					str_from_user( &name[0], (S_word) tac0 ) ;
					break ;
					}
				}
			}
		if ( p != NULL )
			{
			fprintf( EMULATE_FP, "<" ) ;
			if ( ctcb != -1 )
				{
				fprintf( EMULATE_FP, " %05o:", ctcb ) ;
				fprintf( EMULATE_FP, "  %06o   %06o  %06o  %06o  %06o",
					(tpc >> 1), tac0, tac1, tac2, tac3
				       ) ;
				}

			fprintf( EMULATE_FP, "  %s", p ) ;
			if ( name[0] != '\0' )
				{
				fprintf( EMULATE_FP, " [%s]", &name[0] ) ;
				}
			if ( chan != -1 )
				{
				fprintf( EMULATE_FP, " <%03o>", chan) ;
				}
			fprintf( EMULATE_FP, " > \n" ) ;
			fflush( EMULATE_FP ) ;
			}
#endif	//%%%
		}	/*  end of 'emulate_os_trace'  */


	/*  defined macro to clear active flag and exit 'emulate'  */

	/*  (maybe make this a routine call so EVENT_UPDATE_TIME can be called? 
	 *   Or use the longjmp + status code for the return in a common place?)
	 */

#ifdef	_SimH_Info_

	*** these are the emulator items SimH SCP expects: ***

extern char	sim_name[64] ;
extern DEVICE *	sim_devices[] ;
extern REG *	sim_PC ;		set by the RUN <address> command (usually set to &dev_reg[0] which is PC)
extern const char * sim_stop_messages[SCPE_BASE] ;
extern t_stat	sim_instr	(void);
extern t_stat	sim_load	(FILE *ptr, CONST char *cptr, CONST char *fnam, int flag);
extern int32	sim_emax;
extern t_stat	fprint_sym	(FILE *ofile, t_addr addr, t_value *val, UNIT *uptr, int32 sw);
extern t_stat	parse_sym	(CONST char *cptr, t_addr addr, UNIT *uptr, t_value *val, int32 sw);

#endif	// _SimH_Info_



const	char *	cpu_name	= NULL ;
static	int32	cpu_model	= -1 ;
static	int32	firmware	= 0xFFFF ;
static	int32	cpu_options	= 0 ;
static	int32	cpu_optmask	= 0 ;


UNIT cpu_unit =
	{
	UDATA (NULL, (UNIT_FIX | UNIT_BINK),  0 )
	} ;

REG cpu_reg[] =	//@@@@@@@@@@@@@
	{
	{ ORDATA( PC      , saved_PC      , 32 ) },
	{ ORDATA( AC0     , CPUstate.ac0  , 32 ) },
	{ ORDATA( AC1     , CPUstate.ac1  , 32 ) },
	{ ORDATA( AC2     , CPUstate.ac2  , 32 ) },
	{ ORDATA( AC3     , CPUstate.ac3  , 32 ) },
//###	{ FLDATA( CARRY   , CPUstate.carry, 32 ) },
	{ ORDATA( CARRY   , CPUstate.carry, 32 ) },
	{ ORDATA( WSP     , CPUstate.wsp  , 32 ) },
	{ ORDATA( WFP     , CPUstate.wfp  , 32 ) },
	{ ORDATA( WSB     , CPUstate.wsb  , 32 ) },
	{ ORDATA( WSL     , CPUstate.wsl  , 32 ) },
	{ ORDATA( PSR     , CPUstate.psr  , 32 ) },

	{ ORDATA( NAC0    , CPUstate.ac0  , 16 ) },
	{ ORDATA( NAC1    , CPUstate.ac1  , 16 ) },
	{ ORDATA( NAC2    , CPUstate.ac2  , 16 ) },
	{ ORDATA( NAC3    , CPUstate.ac3  , 16 ) },
	{ ORDATA( NWSP    , CPUstate.wsp  , 16 ) },
	{ ORDATA( NWFP    , CPUstate.wfp  , 16 ) },
	{ ORDATA( NWSL    , CPUstate.wsl  , 16 ) },

	{ ORDATA( SR      ,  sr           , 16 ) },	// switch register
	{ ORDATA( PI      ,  pimask       , 16 ) },	// current device interrupt mask
	{ FLDATA( ION      , dev_intr,  INT_V_ION           ) },
	{ FLDATA( ION.DELAY, dev_intr,  INT_V_NO_ION_PENDING) },
	{ FLDATA( ION.MAP  , dev_intr,  INT_V_ION_MAP       ) },

	{ FLDATA( STKOVF   , dev_intr,  INT_V_STK ) },
	{ FLDATA( TRAP     , dev_intr,  INT_V_TRAP) },
	{ FLDATA( MAP      , dev_intr,  INT_V_MAP ) },

	{ FLDATA( PWR	   , pwr_low, 0) },

	{ HRDATA( DEV.BUSY    , dev_busy   , 32 ), REG_RO },
	{ HRDATA( DEV.DONE    , dev_done   , 32 ), REG_RO },
	{ HRDATA( DEV.NOINT   , dev_noint  , 32 ), REG_RO },
	{ HRDATA( DEV.MASKED  , dev_masked , 32 ), REG_RO },
	{ HRDATA( DEV.INTRQ   , dev_intr   , 32 ), REG_RO },

	{ ORDATA( LAST.INTA,  lastINTA  , 16 ) },
	{ ORDATA( LAST.MSKO,  lastMSKO  , 16 ) },

	{ ORDATA( SBR0    , SBR[0]        , 32 ) },
	{ ORDATA( SBR1    , SBR[1]        , 32 ) },
	{ ORDATA( SBR2    , SBR[2]        , 32 ) },
	{ ORDATA( SBR3    , SBR[3]        , 32 ) },
	{ ORDATA( SBR4    , SBR[4]        , 32 ) },
	{ ORDATA( SBR5    , SBR[5]        , 32 ) },
	{ ORDATA( SBR6    , SBR[6]        , 32 ) },
	{ ORDATA( SBR7    , SBR[7]        , 32 ) },

	{ DRDATA( ATU        , CPUstate.ATUenabled,  1 ) },
	{ DRDATA( ATU.TLBSIZE, CPUstate.TLBsize   , 31 ) },
	{ DRDATA( IOC.COUNT  , IOC_count          , 31 ) },
	{ DRDATA( IOC.EXTDCH , IOC_extDCH         ,  1 ) },

	{ ORDATA( AMASK   , AMASK         , 32 ) },
	{ ORDATA( PCMASK  , addrMask_PC   , 32 ) },
	
	{ DRDATA( MEMSIZE , cpu_unit.capac, 32 ), REG_NZ + PV_LEFT },
//%%%	{ DRDATA( INDMAX  , ind_max       , 32 ), REG_NZ + PV_LEFT },
	{ ORDATA( NONEXIST, mem_none      , 16 ) },
	{ ORDATA( IOBUS	  , IObus         , 16 ) },

	{ ORDATA( INDEXTOP, autoIndexTop  , 16 ) },

	{ BRDATA( PCQ     , pcq           ,  8 , 16, PCQ_SIZE), REG_RO+REG_CIRC },
	{ ORDATA( PCQP    , pcq_p         ,  6 ), REG_HRO },

	{ ORDATA( WRU     , sim_int_char  ,  8 ) },

	{ ORDATA( CIS.ENABLED, CISenabled  ,  1 ) },	// silly SimH SCP needs uppercase to match user input... <sigh>
	{ ORDATA( CIS.MASK   , CISmask     ,  8 ) },
	{ ORDATA( DIS.ENABLED, DISenabled  ,  1 ) },
	{ ORDATA( EIS.ENABLED, EISenabled  ,  1 ) },
	{ ORDATA( IIS.ENABLED, IISenabled  ,  1 ) },
	{ ORDATA( GIS.ENABLED, GISenabled  ,  1 ) },
	{ ORDATA( SYC.ENABLED, SYCenabled  ,  1 ) },
	{ ORDATA( JP.ENABLED , JPenabled   ,  1 ) },
	{ DRDATA( FIX.CONTEST, CPU_secretCONTESTfix,  1 ) },
	{ DRDATA( FIX.DUART  , CPU_secretDUARTfix  ,  1 ) },

	{ DRDATA( CTX        , CTXcontrol       ,  1 ) },
	{ DRDATA( SSPT       , SSPT_pages       , 32 ) },

	{ ORDATA( TRACE.IOC   , cpu_traceIOC       ,  1 ) },
	{ ORDATA( TRACE.FAULTS, cpu_traceFaults    ,  1 ) },
	{ ORDATA( TRACE.PAGES , cpu_tracePageFaults,  1 ) },
	{ ORDATA( TRACE.SYS   , cpu_traceSysCalls  ,  1 ) },

	{ DRDATA( CPU.MODEL   , cpu_model   , 16) },
	{ DRDATA( CPU.FIRMWARE, firmware    , 16) },
	{ HRDATA( CPU.OPTIONS , cpu_options , 32) },
	{ HRDATA( CPU.OPTMASK , cpu_optmask , 32) },

	{ DRDATA ( FPU.MODEL  , fpu_model     , 32 ) },
	{ ORDATA ( FPU.STATUS , FPSR.fppc     , 32 ) },
	{ HRDATA ( FPU.PC     , FPSR.fppc     , 32 ) },
	{ HRDATAD( FPU.FPAC0.H, FPAC0.dg_hi   , 32, "FPAC0, high-order" ) },
	{ HRDATAD( FPU.FPAC0.L, FPAC0.dg_lo   , 32, "       low -order" ) },
	{ HRDATAD( FPU.FPAC1.H, FPAC1.dg_hi   , 32, "FPAC1, high-order" ) },
	{ HRDATAD( FPU.FPAC1.L, FPAC1.dg_lo   , 32, "       low -order" ) },
	{ HRDATAD( FPU.FPAC2.H, FPAC2.dg_hi   , 32, "FPAC2, high-order" ) },
	{ HRDATAD( FPU.FPAC2.L, FPAC2.dg_lo   , 32, "       low -order" ) },
	{ HRDATAD( FPU.FPAC3.H, FPAC3.dg_hi   , 32, "FPAC3, high-order" ) },
	{ HRDATAD( FPU.FPAC3.L, FPAC3.dg_lo   , 32, "       low -order" ) },
	{ ORDATA ( FPU.RESULT , fpu_return    , 32 ) },

	{ DRDATA( MMPU.pnum   ,	mmpu_pnum     , 32 ) },
	{ DRDATA( MMPU.dnum   ,	mmpu_dnum     , 32 ) },
	{ DRDATA( MMPU.pmax   ,	mmpu_pnum_max , 32 ) },
	{ DRDATA( MMPU.dmax   ,	mmpu_dnum_max , 32 ) },
	{ HRDATA( MMPU.status ,	mmpu_status   , 32 ) },
	{ DRDATA( MMPU.memsize,	mmpu_mem_size , 32 ) },
	{ ORDATA( MMPU.address,	mmpu_v_addr   , 32 ) },
	{ HRDATA( MMPU.code   ,	mmpu_v_code   , 32 ) },
	{ ORDATA( MMPU.pc     ,	mmpu_v_pc     , 32 ) },

#define	REG_D_UINT64( name, var )	{ DRDATAD( name, var, 64, NULL ) },

	REG_D_UINT64( TLB.count     , ATUcount			)
	REG_D_UINT64( TLB.unmapped  , TLBunmapped		)
	REG_D_UINT64( TLB.hit       , TLBhit			)
	REG_D_UINT64( TLB.miss      , TLBmiss			)

	{ ORDATA( FIP.trace  , FIP.trace	,  1 ) },
	{ DRDATA( FIP.fixed  , FIP.fixed	, 32 ) },
	{ DRDATA( FIP.stack  , FIP.stack	, 32 ) },
	{ DRDATA( FIP.float  , FIP.fp		, 32 ) },
	{ DRDATA( FIP.decimal, FIP.decimal	, 32 ) },
	{ DRDATA( FIP.mask   , FIP.mask 	, 32 ) },
	{ DRDATA( FIP.offset , FIP.offset	, 32 ) },

	REG_D_UINT64( instFaultsHits, MVfaultContext.hits	)
	REG_D_UINT64( RESTARTS      , instRestarts		)


#ifdef	_NOT_YET_

/***
	{ FLDATA( STKOVF   , dev_intr,  INT_V_STK ) },
	{ FLDATA( TRAP     , dev_intr,  INT_V_TRAP) },
	{ FLDATA( MAP      , dev_intr,  INT_V_MAP ) },

	{ FLDATA( PWR	   , pwr_low, 0) },

	{ FLDATA( STOP_DEV	, stop_dev	,  0) },
	{ ORDATA( INDXTOP	, indx_top	, 32) },

	{ ORDATA( FPU_CPU   ,   fpu_cpu   ,  32) },
	{ ORDATA( FPU_MODEL ,   fpu_model ,  32) },
	{ ORDATA( FPU_STATUS,   fpu_status,  32) },
	{ ORDATA( FPU_FPU_PC,   fpu_pc    ,  32) },
	{ ORDATA( FPU_RESULT,   fpu_return,  32) },

  ***/

#endif	// _NOT_YET_

	{ DRDATAD( REV.major   , rev_major     , 32       , "major revision" ), PV_LEFT },
	{ DRDATAD( REV.minor   , rev_minor     , 32       , "minor revision" ), PV_LEFT },
	{ DRDATAD( REV.step    , rev_step      , 32       , "revision step"  ), PV_LEFT },

	{ NULL }
	} ;

/* ?add _UNMAPPED_ONLY_ (_NO_MAP_?) conditional compilation?
*/

MTAB cpu_mod[] = 
	{
	// Mask Value     Match Value   Print String  Match String  Validation      Display         Descriptor  Help String
	// -------------  -----------   ------------  ------------  --------------  --------------  ----------  -----------
	{ UNIT_CPU_MASK, UNIT_MV_8000 , "MV/8000"   , "MV/8000"   , &cpu_set_model, &cpu_dsp_model, "MV/8000" , "MV/8000, 16 MB (with CIS, DIS, EIS, SYC) " },
//%%%	{ UNIT_CPU_MASK, UNIT_MV_7800 , "MV/7800"   , "MV/7800"   , &cpu_set_model, &cpu_dsp_model, "MV/7800" , "MV/7800   16 KW" },
//%%%	{ UNIT_CPU_MASK, UNIT_MV_10000, "MV/10000"  , "MV/10000"  , &cpu_set_model, &cpu_dsp_model, "MV/10000", "MV/10000 128 KW" },

	{ (MTAB_XTD | MTAB_VDV), (  1 *  1024 * 1024), NULL,    "1M", &cpu_set_size, NULL, NULL, "  1 MW memory"  },
	{ (MTAB_XTD | MTAB_VDV), (  2 *  1024 * 1024), NULL,    "2M", &cpu_set_size, NULL, NULL, "  2 MW memory"  },
	{ (MTAB_XTD | MTAB_VDV), (  4 *  1024 * 1024), NULL,    "4M", &cpu_set_size, NULL, NULL, "  4 MW memory"  },
	{ (MTAB_XTD | MTAB_VDV), (  8 *  1024 * 1024), NULL,    "8M", &cpu_set_size, NULL, NULL, "  8 MW memory"  },
	{ (MTAB_XTD | MTAB_VDV), ( 16 *  1024 * 1024), NULL,   "16M", &cpu_set_size, NULL, NULL, " 16 MW memory"  },
	{ (MTAB_XTD | MTAB_VDV), ( 32 *  1024 * 1024), NULL,   "32M", &cpu_set_size, NULL, NULL, " 32 MW memory"  },
	{ (MTAB_XTD | MTAB_VDV), ( 64 *  1024 * 1024), NULL,   "64M", &cpu_set_size, NULL, NULL, " 64 MW memory"  },
	{ (MTAB_XTD | MTAB_VDV), (128 *  1024 * 1024), NULL,  "128M", &cpu_set_size, NULL, NULL, "128 MW memory"  },
	{ (MTAB_XTD | MTAB_VDV), (256 *  1024 * 1024), NULL,  "256M", &cpu_set_size, NULL, NULL, "256 MW memory"  },
	{ (MTAB_XTD | MTAB_VDV), (512 *  1024 * 1024), NULL,  "512M", &cpu_set_size, NULL, NULL, "512 MW memory"  },

	{ (MTAB_XTD | MTAB_VDV | MTAB_VALR | UNIT_MEMORY)         , UNIT_MEMORY, "display MEMSIZE", "MEMORY" , &cpu_set_size, &cpu_dsp_size, NULL, "set memory size (K[W|B], M[W|B] suffix recognized)"  },
	{ (MTAB_XTD | MTAB_VDV | MTAB_VALR | MTAB_NMO  | MTAB_SHP), 0          , "HISTORY"        , "HISTORY", &hist_set    , &hist_show   , NULL, "set execution history buffer size" },

	{ 0 , 0, NULL, NULL }
	} ;


DEVICE cpu_dev =
	{
	  "CPU"			// name
	, &cpu_unit		// units pointer
	, cpu_reg		// registers
	, cpu_mod		// modifiers
	,  1			// # units
	,  8			// address radix
	, 32			// address width  (32 = 4 GW, 16 = 64 KW, 15 = 32 KW)
	,  1			// address increment
	,  8			// data radix
	, 16			// data width
	, &cpu_ex		// examine routine
	, &cpu_dep		// deposit routine
	, &cpu_reset		// reset   routine
	, NULL			// boot    routine
	, NULL			// attach  routine
	, NULL			// detach  routine
	, NULL			// 'context' pointer
	,    0			// flags 
	,    0			// debug control flags
	, NULL			// debug flag name array
	, NULL			// memory size change routine
	, NULL			// logical device name
	};


static	int32		status ;			// 'sim_instr' exit status
							// (0 == no exit, <> 0 = return status code



#define	EMULATE_EXIT( x )	{				\
				++emulateMagic ;		\
				saved_PC    = PC ;		\
				pcq_r->qptr = pcq_p ;		\
				return ( (x) > 25 ? 25 : x ) ;	\
				}


#define	SIMH_INSTR_EXIT( x )	{				\
				++emulateMagic ;		\
				saved_PC    = PC ;		\
				pcq_r->qptr = pcq_p ;		\
				return ( x ) ;			\
				}

	
	/****************************************************************/
	/*			     sim_instr				*/
	/****************************************************************/

t_stat sim_instr ( void )
	{
	/*--------------------------------------------------------------*/
	/*								*/
	/*--------------------------------------------------------------*/

	unsigned	XVCT_PC ;

	if (NULL == mem)				/* set up default if not already set up */
		{
		if (NULL == cpu_name)
			{
			status = cpu_set_model (&cpu_unit, DEFAULT_CPU, NULL, NULL) ;
			if (status != SCPE_OK)
				{ return ( status ) ; }
			}
		cpu_iorst() ;
		}

	if (build_devtab() != SCPE_OK)			/* build (I/O) device dispatch table */
		{ return ( SCPE_IERR ) ; }

	stop_cpu	= 0 ;
	status		= 0 ;
	PC		= saved_PC & addrMask_PC ;	/* load local PC */
	SET_CARRY( (carry)? 1 : 0 ) ;
	mask_out (pimask) ;				/* reset int system */

	CPU.ATU.faultInProgress = FALSE;
	NEXTonFault	= FALSE;
	PURGE_IP ;		    /*  reset the instruction pipeline  */
	physicalMemorySize = mmpu_mem_size << 10;	/* corrective */

	++emulateMagic ;

	/*  MMPU_SET_EXCEPTION_HANDLER  */

	cpu_jmp_fault_code=setjmp(cpu_jmp_fault);

	/*  return here from some type of map violation...	*/
	/*  'setjmp' setup returns 0, so ignore that;		*/
	/*  'longjmp' returns 1 by default, else user code > 1	*/
	/*  returned to us means exit emulation with special	*/
	/*  return code.					*/

	switch (cpu_jmp_fault_code)
		{
	case -1:
	case -2:
		if ((cpu_jmp_fault_code == -2) && (MVfaultContext.reason != 0))
			printf("\nABORT(-2): %d/%d\n", MVfaultContext.type, MVfaultContext.reason);
		END_FIP

#define FAULT(type) case type##_fault: goto type##_faultHandler ;

		if (MVfaultContext.type != noFaultType)
			switch (MVfaultContext.reason)
			{
		FAULT(WBLM)
		FAULT(WCMP)
		FAULT(WCMT)
		FAULT(WCMV)
		FAULT(WCST)
		FAULT(WCTR)
		default: MVfaultContext.type = noFaultType;
			}
#undef FAULT
		switch (cpu_jmp_fault_code)
			{
		case -1: NEXT
		case -2: NEXT_NO_INTERRUPT
			}

	case 0:	    /*  initial setup  */
		break;

	default:
		EMULATE_EXIT( cpu_jmp_fault_code )
		}

//%%%@@@       INSTRUCTION_SETUP

//%%%	RECORD_HISTORY

/*
**  If interrupts are currently enabled, suppress them for one instruction.
**
**  This allows the VC "STEP" function to proceed without running off into
**  interrupt handlers.
**
** (...but does this break tracing diagnostics?)
*/

	if (dev_intr & INT_ION)
		{
		ion_defer = INT_NO_ION_PENDING ;
		DEV_CLEAR_INTR( INT_NO_ION_PENDING ) ;
		}


/*
**  This entry point is past all the various instruction initialization
**  and will ensure that the environment we have set up here will be
**  preserved through one instruction.
**
**  Subsequent instructions will use the normal instruction setup.
*/
//%%%	goto execute_instruction;


/*
  next_instruction:

	check async event
	check sync event
	check interrupt/fault/special case

 */
    next_instruction:	/*----------------------------------------------*/
			/*	     <----- next_instruction		*/
			/*----------------------------------------------*/

//%%%	DIO_INTR_DCHR		//  check on hardware interrupts and data channel 
				//  (if supported and it is time to do so)

	/*  process any asynchronous events...  */

	/*  (do not use a 'while ( async_event ) ...' construct since a	*/
	/*   problem could cause an infinite loop and the system would	*/
	/*   appear to hang!)						*/
	/*								*/
	/*  Note that whenever 'stop_cpu' is updated that 'async_event'	*/
	/*  should be set to a non-zero value (Q & D to minimize over-	*/
	/*   head)							*/
	/*  Change async handling to generic async subsystem similar	*/
	/*  to event module in some future release?			*/

	if (async_event)
		{
		Dev_def *	devp ;
		int		b ;

		if ( (b=async_dispatch(&devp)) != RET_OK )
			{
			/*  error in async event handler!  */

			printf( "\r\n <fatal error status %d from %s async_dispatch> \r\n", b, devp->name ) ;
			fflush( stdout ) ;
			EMULATE_EXIT( b )	
			}
		if (stop_cpu)
			{ EMULATE_EXIT( stop_cpu ) }
		}

 	if (sim_interval <= 0)
	    if ((status = sim_process_event()) != 0)
		{ SIMH_INSTR_EXIT( status ) }		// SimH exit instruction execution

	if (dev_intr > INT_PENDING)
		{
		unsigned newPC = PC;

		/*
		**  There is a weird case which can arise with hardware and interrupts.
		**
		**  If hardware interrupts are not being checked  every instruction, it is
		**  possible for a hardware interrupt to be posted while interrupts are
		**  disabled and then for some subsequent action to clear the interrupt
		**  request status.
		**
		**  For example, a subsequent MSKO can hide the interrupt or an I/O instruction
		**  like NIOC may clear the interrupt.
		**
		**  If this happened, we may still have a status indicating a hardware interrupt
		**  even though no actual interrupt request is pending.  To handle this, we will
		**  make a final check of the hardware interrupt system before actually dispatching
		**  the interrupt.
		*/

		if (DIO_ACTIVE)
			{
			DIO_INTR_CHECK
			if (dev_intr <= INT_PENDING)
			    { goto no_interrupt ; }
			}
 
		/*------------------------------------------------------*/
		/*  Some type of internal exception condition exists	*/
		/*  (currently INT_TRAP, INT_SINGLE_CYCLE, INT_MAP	*/
		/*   and INT_PAR are non-maskable)			*/
		/*------------------------------------------------------*/

		 if (dev_intr & INT_TRAP)
			{
			/*----------------------------------------------*/
			/*		      SVC trap			*/
			/*----------------------------------------------*/

			MAP_CHECK_CHANGE	/*  perform any pending map change  */
						/*  (assumes indirect address is    */
						/*   calculated before other ops)   */
			EMULATE_TRACE_MSG( "\n<TRAP>\n" )
			EMULATE_OS_TRACE
			DEV_CLEAR_INTR( INT_TRAP ) ;		/*  clear trap flag	*/
			MAP_CHECK_CHANGE	/*  */
			if (CPU_IS_OS_MODE)			/*  in special OS mode?	*/
				{
				/*  interrupts untouched, map untouched  */

				EMULATE_EXIT( RET_TRAP )
				}
			if (CPU_IS_ANY_ECLIPSE)
				{
//%%%
				MAP_DISABLE				/*  turn off map if supported  */
				DEV_CLEAR_INTR( INT_NO_ION_PENDING ) ;	/*  clear delay ION handling flag  */
				if ( inst != SCL )
					{
					E_PUSH( AC0 )
					E_PUSH( AC1 )
					E_PUSH( AC2 )
					E_PUSH( AC3 )
					E_PUSH( (PC & 0x7FFF) | CARRY_VALUE(0x8000, 0x0000) )
					}
				newPC = ext_indirect( 002 ) ;
				SET_PC (newPC);		/*  we have to set this so an overflow fault is correct  */
				E_OVERFLOW_CHECK
				goto no_interrupt ;	//%%% no 64KW mode test below, so don't do another indirect() call
				}
			else if (CPU_IS_ANY_NOVA)
				{
				/*  Nova 840 - assume SVC in map mode!  */

				mmpu_v_pc = (PC - 1) & mem_mask ;
				DEV_CLEAR_INTR( INT_NO_ION_PENDING ) ;
//%%%
				MAP_DISABLE ;			/*  then disable MAP	*/
				newPC = 042 ;
				}
			else
				{
				/*  WTF... should we do global error?  */
				}
			/*  fall through to common 'interrupt-handling' address...  */
			}
		else if (dev_intr & INT_MAP)
			{
			/*----------------------------------------------*/
			/*		      MAP trap			*/
			/*----------------------------------------------*/

			MAP_CHECK_CHANGE	/*  perform any pending map change  */
						/*  (assumes indirect address is    */
						/*   calculated before other ops)   */
						/*  (what about Nova 840 - does it  */
						/*   do this since it already was   */
						/*   forced to loc 40, or is this   */
						/*   just a no-op for it?)	    */
			EMULATE_TRACE_MSG( "\n<map interrupt>\n" )
			if ( CPU_IS_OS_MODE )			/*  in special OS mode?	*/
				{
				}
			DEV_CLEAR_INTR( (INT_ION | INT_MAP) ) ;	/*  turn off interrupts	and	*/
								/*  clear violation bit		*/
								/*  (-MUST- be done before next	*/
								/*   emulated instruction)	*/
			if (CPU_IS_ANY_ECLIPSE)
				{
//%%%
				MAP_DISABLE			/*  turn off map		*/
				DEV_CLEAR_INTR( INT_MAP ) ;	/*  clear violation bit		*/
								/*  (-MUST- be done before next	*/
								/*   Eclipse instruction)	*/
				DEV_CLEAR_INTR( INT_NO_ION_MAP_DEFER ) ;	/*  inhibit interrupts via map	*/

				E_PUSH( AC0 )				/*  push return block on stack	*/
				E_PUSH( AC1 )
				E_PUSH( AC2 )
				E_PUSH( AC3 )
				E_PUSH( (PC & 0x7FFF) | CARRY_VALUE(0x8000, 0x0000) )

				/*  Note:  INT_MAP must be cleared at this point (done above)  */

				dev_intr |= ion_defer ;		/*  update any ION defer just	*/
								/*  like regular instruction	*/
				newPC = mem[ 3 ] ;
				}
			else if (CPU_IS_ANY_NOVA)
				{
				/*  'pc' should already have been set	*/
				/*  and original pc already saved.	*/
//%%%
				MAP_DISABLE			/*  turn off map if supported  */
				}
			else
				{
				/*  huh?  WTF, over?  */
				}
			}
		else if (dev_intr & INT_STACK_FAULT)
			{
			/*----------------------------------------------*/
			/*		     stack fault		*/
			/*----------------------------------------------*/

			MAP_CHECK_CHANGE	/*  perform any pending map change  */
						/*  (assumes indirect address is    */
						/*   calculated before other ops)   */
			EMULATE_TRACE_MSG( "\n<stack fault>\n" )
		//%%%	if (CPU_IS_OS_MODE)			/*  in special OS mode?	*/
		//%%%		{
		//%%%		}
//%%%
			MAP_DISABLE ;				/*  turn off map if supported  */
			DEV_CLEAR_INTR( (INT_ION |  INT_STACK_FAULT) ) ;  /*  clear ION + stack fault  */
				/* $$$  if Nova 3/4, N4MAP_S_PINHIB should be set  */
			mem[0] = PC ;				/*  pc -> loc 0		*/
			newPC = mem[3] ;			/*  use stack fault address	*/

			/*  fall through to common 'interrupt-handling' address decoder...  */
			}
		else if (dev_intr & INT_SINGLE_CYCLE)
			{
			/*----------------------------------------------*/
			/*		     single cycle		*/
			/*----------------------------------------------*/

		//%%%	if (CPU_IS_ANY_NOVA)
		//%%%	    if ((map_status & NMAP_I_SC) && (map_new_status <= 0))
		//%%%		{ MMPU_SET_PMAP( 0 ) ; }
			FETCH (inst);
//%%%
//%%%			EMULATE_TRACE
			if (CPU_IS_ANY_ECLIPSE)
			    if ( (inst & 0163777) == XCT )
				{
				inst = AC(((inst >> 11) & 0x03)) ;
				EMULATE_TRACE
				}
//%%%			if (MAP_SINGLE_CYCLE(inst))
if ( 0 )
				{
				/*  maybe should see if single cycle removed?		*/
				/*  Eclipse might not see a [E]LDA or [E]STA for a while, */
				/*  could let non-LDA/STA instructions execute normally	*/
				/*  until next LDA/STA seen.				*/

				DEV_CLEAR_INTR( INT_SINGLE_CYCLE ) ;
				ion_defer = INT_NO_ION_PENDING ;
				DEV_SET_INTR( INT_NO_ION_PENDING ) ;	/*  update ION defer	*/
				DEV_UPDATE_INTR;			/*  update interrupt system	*/

				/*  $$$ S/120 stuff  */

				DEV_CLEAR_INTR( INT_NO_ION_PENDING ) ;	/*  clear delay ION handling flag  */

				/*  $$$ end of S/120 stuff */

				/*  Critical that the following 'goto' be here - DG diags want	*/
				/*  any outstanding device interrupt to be handled immediately	*/
				/*  after single cycle which causes violation fault;		*/
				/*  if this code fell through to common next instr. handler one	*/
				/*  instruction would be executed rather than none. This is a	*/
				/*  subtle timing issue that no known "real" DG OS cares about	*/
				/*  but we want to be authentic and emulate any quirks... ;-)	*/

				goto next_instruction ;
				}
			EMULATE_TRACE_MSG( "<<< single cycle didn't execute instruction! >>> \r\n" ) ;
			goto XCT_entry ;		/*  execute this instruction	*/
			}
		else if (dev_intr & INT_DEV)
			{
			/*----------------------------------------------*/
			/*		   device interrupt		*/
			/*----------------------------------------------*/

			MAP_CHECK_CHANGE	/*  perform any pending map change  */
						/*  (assumes indirect address is    */
						/*   calculated before other ops)   */
			EMULATE_TRACE_MSG( "\n<device interrupt>\n" )

			if (CPU_IS_OS_MODE)			/*  in special OS mode?	*/
				{
				}
			mmpu_status = (mmpu_status & ~MMPU_S_INT_IN_USER) | ((MMPU_PMAP_ENABLED)? MMPU_S_INT_IN_USER : 0) ;
#if defined(TARGET_MV)
			if (CPU_IS_ANY_MV)
				{
				S_word instval ;
/*
**  If the ATU is enabled, save the current state and transition
**  to segment 0 (if necessary).
*/
				if (CPU.ATU.enabled)
					{ changeRing(0, TRUE); }
/*
**  Get the interrupt handler, resolve any indirections, and peek at the
**  first instruction.
*/
				newPC = GETMEM16(PZ_IOhandler);
				FOLLOW_INDIRECT_BIT(newPC);
				instval = GETMEM16(newPC);
//%%%
//%%%				vc_hist_interrupt (-1) ;

				if (instval == /* XVCT */ 0143411)	/*  type = 3  */
					{
					XVCT_PC = PC;
					DEV_CLEAR_INTR( INT_ION ) ;
					DEV_CLEAR_INTR( INT_DIO ) ;
					lastPC = newPC;
					SET_WPC(newPC+1);
					goto XVCT;
					}
				else if IS_MV_INSTRUCTION(instval)
					{ SETMEM32(PZ_IOreturn, PC); }	/*  type = 1  */
				else
					{ SETMEM16(PZ_IntLevel, PC); }	/*  type = 2  */
				SET_PC(newPC);
				DEV_CLEAR_INTR(INT_ION);		/*  turn off interrupts	*/
				DEV_CLEAR_INTR(INT_DIO);		/* $$$ could be conditional  */
				goto no_interrupt ;	//%%% interrupt processing now done
				}
			else
#endif  /*  TARGET_MV  */
			if (CPU_IS_ANY_NOVA)
				{
				SETMEM( 0, PC) ;		/*  save pc in logical loc 0 */
//%%%
				MAP_DISABLE ;			/*  then disable MAP	*/
				newPC = mem[1] ;		/*  loc 1 -> pc		*/
				}
			else
				{
//%%%
				MAP_DISABLE			/*  turn off map if supported  */
				mem[0] = PC ;
				newPC = mem[1] ;		/*  loc 1 -> pc		*/
				}
			DEV_CLEAR_INTR( INT_ION ) ;		/*  turn off interrupts	*/
			DEV_CLEAR_INTR( INT_DIO ) ;		/* $$$ could be conditional  */

			/*  fall through to common 'interrupt-handling' address decoder...  */
			DIO_IOF			/*  notify DIO subsystem if appropriate  */
			}
		else
			{
			/*  unknown situation  */

			printf( "\r\nunknown 'dev_intr' value: 0x%08x \r\n", dev_intr ) ;
			EMULATE_EXIT( ERR_FATAL )
			}

//%%% original code: assumed 'newPC' contains address of exception handler,
//%%%			but Eclipse and MV SVC (and maybe other traps) need to do stack
//%%%			fault checking, so 'indirect()' needs to be called already.
//%%%			The "IF_NOT_64KW_MODE()' check is a bit wonky for non-Novas,
//%%%			so exception handlers that already do the 'indirect()' need
//%%%			to just jumps to 'no_interrupt'.  <sigh>
//%%%			INT_TRAP event handler is the only one affected in this release.
//%%%			(And yeah, no 64KW support is assumed here.)
//%%%
//%%%		/*  at this point 'pc' contains the location from which to	*/
//%%%		/*  fetch our next instruction after some internal condition	*/
//%%%		/*  was encountered, so see if the mem ref requires indirect	*/
//%%%		/*  address handling first...					*/
//%%%		/*  (Note that 64KW capable systems don't have indirect		*/
//%%%		/*   addressing.)						*/
//%%%		/*  (Note that micro-coded processors may calculate the in-	*/
//%%%		/*   direct address before handling rest of special condition	*/
//%%%		/*   so MAP_CHECK_CHANGE may need to be done in individual	*/
//%%%		/*   code before we get to this point!)				*/
//%%%
//%%%		IF_NOT_64KW_MODE( newPC )		/* if not in 64KW mode	*/
//%%%			{
//%%%			newPC = indirect( newPC ) ;	/* handle defer */
//%%%			/*  (what about infinite defer error?)  */
//%%%			}

		/*  at this point 'pc' contains the location from which to	*/
		/*  fetch our next instruction after some internal condition	*/
		/*  was encountered, so see if the mem ref requires indirect	*/
		/*  address handling first...					*/
		/*  (Note that micro-coded processors may calculate the in-	*/
		/*   direct address before handling rest of special condition	*/
		/*   so MAP_CHECK_CHANGE may need to be done in individual	*/
		/*   code before we get to this point!)				*/

		newPC = indirect( newPC ) ;	/* handle defer */
		/*  (what about infinite defer error?)  */
		SET_PC (newPC) ;

		/*------------------------------------------------------*/
		/*  end of some type of internal exception condition	*/
		/*------------------------------------------------------*/
		}

no_interrupt:	//-------------------------

	if (sim_brk_summ && sim_brk_test(PC, SWMASK ('E')))	/* instruction [logical] address breakpoint? */
		{ SIMH_INSTR_EXIT( STOP_EBKPT ) }		// SimH exit instruction execution

        INSTRUCTION_SETUP

//%%%	EMULATE_TRACE	/*  $$$ <remove/optimize this (into events handling)?>  */
	dev_intr |= ion_defer ;			/*  clear ION defer	*/
						/*  (problem if async!)	*/
						/*  (This could be opt-	*/
						/*   timized out into a	*/
						/*   INT_XXX flag to	*/
						/*   handle the case)	*/
	/*
	** Note: breakpoint on Eclipse XCT instruction looks only at the
	**       initial address, not any addresses of the ensuing instructions
	*/
	if (sim_brk_summ && sim_brk_test(inst, SWMASK('I')))	/* instruction value breakpoint? */
		{ SIMH_INSTR_EXIT( STOP_IBKPT ) }		// SimH exit instruction execution


execute_instruction:

XCT_entry:		/*  enter here for Eclipse XCT instruction	*/
PBX_entry:		/*  enter here for MV PBX instruction		*/
PIO_entry:		/*  enter here for MV PIO instruction		*/

	if (0 != hist_cnt)
		{
		hist_save( PC, inst ) ;				/*  PC, dev_intr unchanged */
		if (hist_cnt == 1)
			{ hist_show( stderr, NULL, 0, NULL ) ; } /* trace instead! */
		}

	/*  Note:  'pc' now points to next location, and is masked	  */

//%%% (semi-common code with 'nova_cpu.c')

	if (status != 0)
		{ EMULATE_EXIT( status ) }
 
//###	DIO_INTR_DCHR( 0 ) ;	/*  check on hardware interrupts and data channel 
//###				**  (if supported and it is time to do so)
//###				*/
	if (sim_interval <= 0)
	    if ((status = sim_process_event()) != 0)
		{ EMULATE_EXIT( status ) }			// something happened - exit with status

	DEV_SET_INTR( INT_NO_ION_PENDING ) ;			/* clear ION delay */
	DEV_UPDATE_INTR;					/*  update interrupt system	*/

	--sim_interval ;
	++totalInsts ;						/* count another instruction executed */

//%%%
//%%%	STATS_UPDATE_INSTR( PC, inst, 0 /* mapNum */ )//%%%ZZ

	/*  optional instruction execution time throttling  */
	/*	Intel high-precision timer feature is used to allow
	**	delay for some specified number of 'ticks', or to
	**	delay until some specified number of 'ticks' pass
	**	from previous instruction's execution.
	**	The MIPS display can be used for crude calibration
	**	of the 'instAvgTime' value to MIPS factor.
	**	Multi-processor and multi-core machines may use different
	**	high-precision counters, so code below is protected from
	**	backward slippage, but multi-core (non-affinity'ed) situations
	**	may jitter more than single-core (or affinity'ed) systems.
	**	High-precision counter may have 1 nanosecond precision/value.
	*/

#ifdef	_NO_MORE_	//%%%

	if (instAvgTime)
		{
		static	TimeStampType	lastStamp = 0 ;		/*  used by target time	*/
		static	TimeStampType	nextStamp = 0 ;		/*  subsystem.		*/
			TimeStampType	tmpTime ;

		nextStamp = (instAvgTime > 0) ?
				  lastStamp   +   instAvgTime
				: timeStamp() + (-instAvgTime) ;
		do	{
			tmpTime = timeStamp() ;
			}
		    while ((tmpTime < nextStamp) && (tmpTime > lastStamp)) ;
		lastStamp = timeStamp() ;	/* grab latest time	*/
		}
#endif	//%%%

#ifdef	_NO_MORE_	//%%%
	{
	static	S_word	inst_match	= 0xFFFF ;
	static	L_word	addr_match	= 0xFFFF ;
	static	L_word	chng_addr	= 0 ;		// (assume at least 1 word of physical memory exists)
	static	S_word	chng_value	= 0 ;
	// status

	if (inst == inst_match)
		{ inst = inst ; }
	if ((PC-1) == addr_match)
		{ addr_match = addr_match ; }
	if (mem[chng_addr] != chng_value)
		{
		if (mem[chng_addr] == 0x126)
			{
			status = status;
			}
		if (chng_value == 0x126)
			{
			status = status;
			}
		chng_value = mem[chng_addr] ;
		status     = status ;
		}
	}
#endif	//%%%

	switch ( inst >> 8 )
		{
			/*  JMP  */
	case   0 :	JMP_CODE( SHORT_EA_PZ )
	case   1 :	JMP_CODE( SHORT_EA_PC )
	case   2 :	JMP_CODE( SHORT_EA_AC2 )
	case   3 :	JMP_CODE( SHORT_EA_AC3 )
	case   4 :	JMP_CODE( SHORT_EA_PZ_INDIRECT )
	case   5 :	JMP_CODE( SHORT_EA_PC_INDIRECT )
	case   6 :	JMP_CODE( SHORT_EA_AC2_INDIRECT )
	case   7 :	JMP_CODE( SHORT_EA_AC3_INDIRECT )

			/*  JSR  */
	case   8 :	JSR_CODE( SHORT_EA_PZ )
	case   9 :	JSR_CODE( SHORT_EA_PC )
	case  10 :	JSR_CODE( SHORT_EA_AC2 )
	case  11 :	JSR_CODE( SHORT_EA_AC3 )
	case  12 :	JSR_CODE( SHORT_EA_PZ_INDIRECT )
	case  13 :	JSR_CODE( SHORT_EA_PC_INDIRECT )
	case  14 :	JSR_CODE( SHORT_EA_AC2_INDIRECT )
	case  15 :	JSR_CODE( SHORT_EA_AC3_INDIRECT )

			/*  ISZ  */
	case  16 :	XSZ_SHORT_EA_PZ( + )
	case  17 :	XSZ_SHORT_EA_PC( + )
	case  18 :	XSZ_SHORT_EA_AC2( + )
	case  19 :	XSZ_SHORT_EA_AC3( + )
	case  20 :	XSZ_SHORT_EA_PZ_INDIRECT( + )
	case  21 :	XSZ_SHORT_EA_PC_INDIRECT( + )
	case  22 :	XSZ_SHORT_EA_AC2_INDIRECT( + )
	case  23 :	XSZ_SHORT_EA_AC3_INDIRECT( + )

			/*  DSZ  */
	case  24 :	XSZ_SHORT_EA_PZ( - )
	case  25 :	XSZ_SHORT_EA_PC( - )
	case  26 :	XSZ_SHORT_EA_AC2( - )
	case  27 :	XSZ_SHORT_EA_AC3( - )
	case  28 :	XSZ_SHORT_EA_PZ_INDIRECT( - )
	case  29 :	XSZ_SHORT_EA_PC_INDIRECT( - )
	case  30 :	XSZ_SHORT_EA_AC2_INDIRECT( - )
	case  31 :	XSZ_SHORT_EA_AC3_INDIRECT( - )

			/*  LDA 0  */
	case  32 :	LDA_SHORT_EA_PZ( 0 )
	case  33 :	LDA_SHORT_EA_PC( 0 )
	case  34 :	LDA_SHORT_EA_AC2( 0 )
	case  35 :	LDA_SHORT_EA_AC3( 0 )
	case  36 :	LDA_SHORT_EA_PZ_INDIRECT( 0 )
	case  37 :	LDA_SHORT_EA_PC_INDIRECT( 0 )
	case  38 :	LDA_SHORT_EA_AC2_INDIRECT( 0 )
	case  39 :	LDA_SHORT_EA_AC3_INDIRECT( 0 )

			/*  LDA 1  */
	case  40 :	LDA_SHORT_EA_PZ( 1 )
	case  41 :	LDA_SHORT_EA_PC( 1 )
	case  42 :	LDA_SHORT_EA_AC2( 1 )
	case  43 :	LDA_SHORT_EA_AC3( 1 )
	case  44 :	LDA_SHORT_EA_PZ_INDIRECT( 1 )
	case  45 :	LDA_SHORT_EA_PC_INDIRECT( 1 )
	case  46 :	LDA_SHORT_EA_AC2_INDIRECT( 1 )
	case  47 :	LDA_SHORT_EA_AC3_INDIRECT( 1 )

			/*  LDA 2  */
	case  48 :	LDA_SHORT_EA_PZ( 2 )
	case  49 :	LDA_SHORT_EA_PC( 2 )
	case  50 :	LDA_SHORT_EA_AC2( 2 )
	case  51 :	LDA_SHORT_EA_AC3( 2 )
	case  52 :	LDA_SHORT_EA_PZ_INDIRECT( 2 )
	case  53 :	LDA_SHORT_EA_PC_INDIRECT( 2 )
	case  54 :	LDA_SHORT_EA_AC2_INDIRECT( 2 )
	case  55 :	LDA_SHORT_EA_AC3_INDIRECT( 2 )

			/*  LDA 3  */
	case  56 :	LDA_SHORT_EA_PZ( 3 )
	case  57 :	LDA_SHORT_EA_PC( 3 )
	case  58 :	LDA_SHORT_EA_AC2( 3 )
	case  59 :	LDA_SHORT_EA_AC3( 3 )
	case  60 :	LDA_SHORT_EA_PZ_INDIRECT( 3 )
	case  61 :	LDA_SHORT_EA_PC_INDIRECT( 3 )
	case  62 :	LDA_SHORT_EA_AC2_INDIRECT( 3 )
	case  63 :	LDA_SHORT_EA_AC3_INDIRECT( 3 )

 			/*  STA 0  */
	case  64 :	STA_SHORT_EA_PZ( 0 )
	case  65 :	STA_SHORT_EA_PC( 0 )
	case  66 :	STA_SHORT_EA_AC2( 0 )
	case  67 :	STA_SHORT_EA_AC3( 0 )

	case  68 :	STA_SHORT_EA_PZ_INDIRECT( 0 )
	case  69 :	STA_SHORT_EA_PC_INDIRECT( 0 )
	case  70 :	STA_SHORT_EA_AC2_INDIRECT( 0 )
	case  71 :	STA_SHORT_EA_AC3_INDIRECT( 0 )

			/*  STA 1  */
	case  72 :	STA_SHORT_EA_PZ( 1 )
	case  73 :	STA_SHORT_EA_PC( 1 )
	case  74 :	STA_SHORT_EA_AC2( 1 )
	case  75 :	STA_SHORT_EA_AC3( 1 )
	case  76 :	STA_SHORT_EA_PZ_INDIRECT( 1 )
	case  77 :	STA_SHORT_EA_PC_INDIRECT( 1 )
	case  78 :	STA_SHORT_EA_AC2_INDIRECT( 1 )
	case  79 :	STA_SHORT_EA_AC3_INDIRECT( 1 )

			/*  STA 2  */
	case  80 :	STA_SHORT_EA_PZ( 2 )
	case  81 :	STA_SHORT_EA_PC( 2 )
	case  82 :	STA_SHORT_EA_AC2( 2 )
	case  83 :	STA_SHORT_EA_AC3( 2 )
	case  84 :	STA_SHORT_EA_PZ_INDIRECT( 2 )
	case  85 :	STA_SHORT_EA_PC_INDIRECT( 2 )
	case  86 :	STA_SHORT_EA_AC2_INDIRECT( 2 )
	case  87 :	STA_SHORT_EA_AC3_INDIRECT( 2 )

			/*  STA 3  */
	case  88 :	STA_SHORT_EA_PZ( 3 )
	case  89 :	STA_SHORT_EA_PC( 3 )
	case  90 :	STA_SHORT_EA_AC2( 3 )
	case  91 :	STA_SHORT_EA_AC3( 3 )
	case  92 :	STA_SHORT_EA_PZ_INDIRECT( 3 )
	case  93 :	STA_SHORT_EA_PC_INDIRECT( 3 )
	case  94 :	STA_SHORT_EA_AC2_INDIRECT( 3 )
	case  95 :	STA_SHORT_EA_AC3_INDIRECT( 3 )

			/*  I/O  */
	case  96 : case  97 : case  98 : case  99 : case 100 : case 101 : case 102 : case 103 :
	case 104 : case 105 : case 106 : case 107 : case 108 : case 109 : case 110 : case 111 :
	case 112 : case 113 : case 114 : case 115 : case 116 : case 117 : case 118 : case 119 :
	case 120 : case 121 : case 122 : case 123 : case 124 : case 125 : case 126 : case 127 :
			{
			/*@@@@@@@@@@@@@@  start of commmon I/O instruction handling	*/

			register int	code ;		/*  device code	*/
			register int	func ;		/*  function	*/
			register int	pulse ;		/*  I/O pulse	*/


			/*  honor any Eclipse LEF-mode instruction  */

#if defined(TARGET_MV)
			if (CPU_IS_ANY_MV)
				{
				if (CPU.ATU.enabled)
					{
					if (CPU.currentSBR == NULL)
						{
						status = status ; //%%% debug - WTF, over?
						}
					else
						{ //### problem child
						if (CPU.currentSBR->LEF && (CPU.flags & CPU_FLAG_PIO) == 0)
							{
							SET_WAC( (inst >> 11) & 0x003, MVEA16(short_EA_lef( inst ))) ;
							NEXT
							}
						if (! CPU.currentSBR->IO)
							{ PROTECTION_FAULT (012, 0); }
						}
					}
				}
			else //...
#endif  /*  TARGET_MV  */
			if (CPU_IS_ANY_ECLIPSE && MMPU_PMAP_ENABLED)
				{
				if (MMPU_LEF_ENABLED)
					{
					SET_AC( (inst >> 11) & 0x0003, (S_word) short_EA_lef( inst ) ) ;
					NEXT
					}
				if (MMPU_IO_PROTECTED)
					{
					mmpu_violation( MMPU_V_IO, (PC - 1) ) ;
					NEXT
					}
				}

			code	= (inst & 0077) ;
			pulse	= (inst >> 6) & 003 ;
			func	= (inst >> 8) & 007 ;

			/*----------------------------------------------*/
			/*		       CPU			*/
			/*----------------------------------------------*/

			if (code == 077)
				{
				Boolean handled = TRUE;		/* $$$ */

				/*--------------------------------------*/
				/*		     CPU		*/
				/*--------------------------------------*/

				handled = FALSE ;		/* $$$ */
				switch (inst)
					{
					case 064077: /* NCLID */
						{
						register int memory;

						memory = (mmpu_mem_size >> 4) - 1;
						if (memory > 0177777) memory = 0177777;
						SET_AC(0, cpu_model);
						SET_AC(1, MSB16 | firmware);
						SET_AC(2, memory);
						NEXT
						}

					case 070077: /* LCS */
						{
						int ptr;
						int count;
						int type;
						Boolean titleSeen = FALSE;

						static const int reqCount[] = { 7, 5, 0, 0, 0, 6 };

/*						printf ("LCS: %08X %08X %08X %08X\n",
							WAC(0), WAC(1), WAC(2), WAC(3));
*/
/*
**  Error checking should be included here.
*/
						for (ptr = AC2; ; ptr += count)
							{
							count = GETMEM16(ptr+0);
							type  = GETMEM16(ptr+1);
/*
**  Check to see if the block size is valid.
*/
							if ( type < (sizeof(reqCount) / sizeof(reqCount[0])) &&
								reqCount[type] &&
								reqCount[type] != count)
									{
									SET_AC(0,4);
									NEXT
									}

							switch (type)
								{

								case 0: /* Title Block */
									if (titleSeen) {
										SET_AC(0,3);
										NEXT
									}
									titleSeen = TRUE;
									if (AC1 != GETMEM16(ptr+2)) {
										SET_AC(0,2);
										NEXT
									}
									break;

								case 1:	/* End Block */
									{ 
									const S_word word1 = GETMEM16(ptr+3);
									const S_word word2 = GETMEM16(ptr+4);

									titleSeen = FALSE;

									if (word1 != 0 || word2 != 0xFFFF) {
									//	printf("LCS: End [%04X.%04X]\n", word1, word2);
										}
									SKIP;
									NEXT
									}

								case 2: /* Code Block */
								case 3: /* Fill Block */
								case 5: /* Revision Block */
									break;

								case 4:	/* Comment Block */
									{
									int len = (GETMEM16(ptr+3) + 1) / 2;
									char buffer[80];
									int i;

									if (len >= sizeof(buffer) / 2) len = sizeof(buffer)/2 - 1;
									for (i = 0; i < len; i++) {
										register S_word datum = GETMEM16(ptr+i+4);
										buffer[i*2+0] = datum & 0xFF;
										buffer[i*2+1] = datum >> 8;
										}
									buffer[len*2] = 0;
//%%%									vc_error (buffer);
									}
									break;

								default: /* unexpected block type error */
									printf ("Block Type %d, %d words\n", type, count);
									SET_AC(0,3);
									NEXT
								}
							}
						NEXT
						}

					case 074077: /* PRTSEL */
						{
						/*
						** Since we are emulating a single I/O channel, 
						** and if this CPU model can support only 1 channel,
						** then this instruction is a NO-OP.
						** if this model series can support multiple channels but
						** only has one channel implemented, then do the I/O operation(!)
						*/
#if 0
						if (cpu_traceIOC)
							{ printf ("  PRTSEL 0%O\n", AC0) ; }
#endif
					//%%%	if (ioc_count > 1)
					//%%%	test for model number (MV/8 supports only 1 IOC?)
					//%%%		{
					//%%%		if (MASK_AC16(AC0) == 0xFFFF)
					//%%%			{ AC0 = 0 ; }
					//%%%		}
						NEXT
						}
					}  // end of special CPU device instructions

				//  not special CPU instruction - still part of CPU device <077> code...

				switch ( func )  /* still device code <077> [CPU] */
					{
				case 0:	/*  NIO  */
					/*  possible S/280 or C/380 CPU id instruction  */
					if (cpu_model != -1)
						{
						if (cpu_model == 280)	//%%% WRONG: should be DG "Model" #
							{
							SET_AC(0, 021202) ;	/* S/280 - Model # 8770 */
							SET_AC(1, 000000) ;	/* fake microcode rev #  */
							SET_AC(2, MASK_AC( (mmpu_mem_size / 16)) ) ;  /*  # 16KW blocks  */
							handled = TRUE;
							}
						else if (cpu_model == 380)	//%%% WRONG: should be DG "Model" #
							{
							SET_AC(0, 013212) ;	/* C/380 - Model # 57700 */
							SET_AC(1, 000000) ;	/* fake microcode rev #  */
							SET_AC(2, MASK_AC( (mmpu_mem_size / 16) )) ;  /*  # 16KW blocks  */
							handled = TRUE;
							}
						}
					if (((inst >> 11) & 3) == 0) handled = TRUE;
					break ;

				case 1:	/*  DIA - READS  */
					/*  (S/120 might have special bit settings/assignment)  */
					SET_AC( (inst >> 11) & 0x03, swr );
					handled = TRUE;
					break ;

				case 2:	/*  DOA  */
					if (CPU_IS_ECLIPSE_S120)
						{
						/*  if DOAP, then "CPU Acknowledge" to clear
						 *  virtual console interrupts from CPU status
						 *  register, but we just ignore it;
						 *  assume 'P' is ignored on microEclipse code below!
						 */
						}
					break ;

				case 3:	/*  DIB - INTA  */
					/*  (inline the vct code later on?)  */

					if (CPU_IS_ANY_ECLIPSE && (inst == VCT))
						{
						vct() ;
						NEXT
						}
#if defined(TARGET_MV)
					if (CPU_IS_ANY_MV)
						{ SET_WAC( (inst >> 11) & 0x03, inta() /* io_inta() */ ); }
					else
#endif
					SET_AC( (inst >> 11) & 0x03, inta() );
					handled = TRUE;
					break ;

				case 4:	/*  DOB - MSKO  */
					/*  (inline this code later on?)  */

					mask_out( (pmask=AC((inst >> 11) & 0x03)) ) ;
					handled = TRUE;
					break ;

				case 5:	/*  DIC - IORST  */
					reset_all (0) ;	//%%% io_reset( FALSE /* don't touch ION flag */) ;
					cpu_iorst() ;
					//%%% should we do the DEV_SET_INTR( INT_ION_MAP ) ???
					DEV_UPDATE_INTR ;			/*  update interrupt system	*/
					handled = TRUE;
					break ;

				//%%%
					DEV_SET_INTR( INT_ION_MAP ) ;
					DEV_UPDATE_INTR ;			/*  update interrupt system	*/
					//%%%	DIO_IORST ;
					reset_all (0);                          /* reset devices */
				//%%%	AMASK = 077777 ;                        /* reset memory mode */
				//%%%	io_reset( FALSE /* don't touch ION flag */) ;
					handled = TRUE;
					DEV_UPDATE_INTR;			/*  update interrupt system	*/
					break ;

				case 6:	/*  DOC - HALT  */
					stop_cpu = STOP_HALT ;
					/*  what about <pulse> effect: ION on/off?  */
					/*  do post-processing  */
					if (pulse == 2 /* CLR */)
						{
						DEV_CLEAR_INTR( INT_ION ) ;
						DIO_INTDS	/*  notify DIO subsystem if appropriate  */
						}
					EMULATE_EXIT( STOP_HALT )

				case 7:	/*  SKPxx <CPU>  */
					switch ( pulse )
						{
					case 0:	if (   dev_intr & INT_ION)   { INCREMENT_PC }	NEXT	// SKPBN [ION]
					case 1:	if (! (dev_intr & INT_ION))  { INCREMENT_PC }	NEXT	// SKPBZ [ION]
					case 2:	if (pwr_low != 0)            { INCREMENT_PC }	NEXT	// SKPDN [power-fail]
					case 3:	if (pwr_low == 0)            { INCREMENT_PC }	NEXT	// SKPDN [power-fail]
						}
					NEXT ;	/*  <should never come here>  */
					}

//%%%					if ((! handled) && dev_io_trace) {
//%%%						printf ("Unhandled CPU I/O instruction at %05o: %07o\n", PC, inst);
//%%%					}

				switch ( pulse )
					{
				case 0:	/*  no pulse  */
					NEXT

				case 1:	/*  S - turn ION on (INTEN)  */
					/*  NOVAs delay 1 instruction iff ION state changes,
					 *  else allows interrupt next instruction;
					 *  Nova 4, Eclipse S/140 defers 1 instruction for both INTEN and INTDS(!)
					 */
					ion_defer = INT_NO_ION_PENDING ;
					DEV_CLEAR_INTR( INT_NO_ION_PENDING ) ;	/*  clear delay ION handling flag  */
					if (dev_intr & INT_ION)
						{
						/*  ION already set - no delay in handling interrupts	*/
						/*  WARNING: this may change between Novas and Eclipses	*/
						DEV_SET_INTR( INT_NO_ION_PENDING ) ;
						}
					DEV_SET_INTR( INT_ION )	 ;		/*  set ION in all cases  */
					if (CPU_IS_ANY_NOVA)
						{
						/*  Nova 840's clear MAP "device interrupt defer" flag  */
						/*  (note is negative logic in ReNOVAte)		*/
						/*  ($$$ is this really needed?)			*/
						DEV_SET_INTR( INT_NO_ION_MAP_DEFER ) ;
						}
					/* $$$ */
					DEV_UPDATE_INTR ;
					DIO_INTEN	/*  notify DIO subsystem if appropriate  */
					NEXT

				case 2:	/*  C - turn ION off (INTDS)  */
					/*  Nova 4, Eclipse S/140 defers 1 instruction for both INTEN and INTDS(!),
					 *  but what about standard Nova, microNova, Nova 3?
					 */
					DEV_CLEAR_INTR( INT_ION ) ;
					DIO_INTDS	/*  notify DIO subsystem if appropriate  */
					NEXT

				case 3:	/*  P -  */
					NEXT
					}
				}	/*  end of device code <077>  */

			if (func == 7 /* SKPXX [skip] */)
				{
			        /*----------------------------------------------*/
				/*		I/O skip instructions		*/
			        /*----------------------------------------------*/

				/*  Note:  power fail is never considered set	*/
				/*	   in this rev, maybe some test code	*/
				/*	   facility in future rev, eh?		*/

				/*  check for real hardware device that needs	*/
				/*  to access the physical electrons...		*/

//%%%				{
//%%%				register Dev_def *	dptr ;	/*  <help the compiler optimize this code>  */
//%%%
//%%%				if (DIO_ACTIVE)
//%%%				   if ((dptr=dev_table[code]) != NULL)
//%%%				     if (dptr->intbit & INT_DIO)
//%%%					{
//%%%					if (( (*dptr->io_routine)(dptr,inst,0) & 0xFFFF) == 1)
//%%%						{
//%%%						INCREMENT_PC
//%%%						}
//%%%					NEXT
//%%%					}
//%%%				}

				/* non-CPU and I/O device SKPXX instruction handling */

#define IO_SKIP( bzdn, tst )	if ((bzdn & dev_table[code].mask) tst 0) \
					{ INCREMENT_PC ; }		 \
				NEXT	

				switch (pulse)
					{
				case 0:	IO_SKIP( dev_busy, != )	 /* skip if     busy */
				case 1:	IO_SKIP( dev_busy, == )	 /* skip if not busy */
				case 2:	IO_SKIP( dev_done, != )	 /* skip if     done */
				case 3:	IO_SKIP( dev_done, == )	 /* skip if not done */
					}
				NEXT	// (just in case)
				}

                        /*----------------------------------------------*/
			/*	standard I/O instruction handling	*/
                        /*----------------------------------------------*/

			status = (IObus & 0x0FFFF) ;	// (in case DIA/DIB/DIC to non-existant device) 
			if (dev_table[code].routine)	// (0 in left word, I/O bus noise in right word)
				{
				/* device driver defined - perform I/O request */
				status = dev_table[code].routine (dev_table[code].devptr, pulse, func, AC( (inst >> 11) & 0x03 ) ) ;
				}
			/*  return with status in left word, I/O bus value in right word  */

			if ((func & 1) != 0)
				{
				/*  DIA/DIB/DIC instruction modifies target ac  */
				SET_AC( (inst >> 11) & 0x03, (status & 0x0FFFF) );
				}
			status = status >> IOT_V_REASON;
			if (status != SCPE_OK)
				{
				/*  error in I/O instruction status  */
				EMULATE_EXIT( status )
				}
			NEXT 	/* end of device handler */
			}	/*  end of I/O instruction handling	*/


		/*------------------------------------------------------*/
		/*			    ALU				*/
		/*------------------------------------------------------*/


	/* This following code is about 1%-2% faster under Win/32 MSC C/C++ 6.x 
	 * than the expanded 'case' code from the original 'switch' statement.
	 * Possibly instruction pipelining or instruction cache size exceeded
	 * does us in.
	 */

			/*  These may be broken out for better optimizations in
			 *  in some later rev, but for now do explicit testing
			 *  for type of processor...
			 */

#if	defined(_OLD_CODE_)

#define	CHECK_NOVA_TRAP		if ( cpu_trap_eclipse )	  { EMULATE_EXIT ( RET_UNSUPPORTED_INST ) ; }	/* move to Eclipse code? */ \
				if ( CPU_IS_ANY_ECLIPSE ) { goto eclipse_instruction ;        }	

#if	defined(TARGET_MV)	/*  Nova + Eclipse + MV support  */

#define	CHECK_MV_TRAP		if ( cpu_trap_mv )         { EMULATE_EXIT ( RET_UNSUPPORTED_INST ) ; } \
				if ( CPU_IS_ANY_MV )       { goto mv_instruction ;             } \
				if ( CPU_IS_ECLIPSE_S120 ) { UNIMPLEMENTED		       } \

#else				/*  Nova + Eclipse  */

#define	CHECK_MV_TRAP		if ( cpu_trap_mv )         { EMULATE_EXIT ( RET_UNSUPPORTED_INST ) ; }  \
				if ( CPU_IS_ECLIPSE_S120 ) { UNIMPLEMENTED		       }

#endif	/*  TARGET_MV  */

#endif	/*  _OLD_CODE_  */


	/*  simplified, streamlined MV code...  */

#define	CHECK_NOVA_TRAP		goto eclipse_instruction ;
#define	CHECK_MV_TRAP		goto mv_instruction ;


	/*  new, more-informative replacement macros...  */

#define	GOTO_MV_INSTRUCTION		goto mv_instruction ;
#define	GOTO_ECLIPSE_INSTRUCTION	goto eclipse_instruction ;


#if	defined(TARGET_MV)

/*
**	The MV handling of Nova ALU instructions is rather interesting.  In particular, the
**	MV handles the Nova ALU instructions (which are 16 bit on the Nova/Eclipse) as 32 bit
**	ALU instructions.  On the MV, these instructions use 32 bit inputs and generate 32 bit
**	results.
**
**	To ensure that the Nova semantics are preserved, these instructions only test the lower
**	16 bits of the result.
**
**	Also, the generated carry is a 16 bit carry.  This is a carry out to the 17th bit of the
**	result, but it is a hidden bit.  That is, there is no way to calculate this bit from the
**	32 bit result for all operations.
**
**	The left shift is a 32 bit shift, shifting the carry into the low order bit.
**
**	The right shift is a 32 bit shift, but the carry replaces both the 32 bit MSB and the
**	16 bit MSB.
**
**	The swap is very strange. For the 32 bit result [A:B:C:D] (where each letter is a byte)
**	the swapped result is [B:A|C:D:C].  (The code does not currently implement this.)
*/

#define ALU_FLIP_C		c ^= 1

#define	ALU_COM			src = ~src ;
#define	ALU_NEG			src = -src ;		if ((src & 0xFFFF) == 0) ALU_FLIP_C;
#define	ALU_MOV			/* <nothing> */ ;
#define	ALU_INC			src = src+1;		if ((src & 0xFFFF) == 0) ALU_FLIP_C;
#define	ALU_ADC			if (((~src & LW_MASK) + (dst & LW_MASK)    ) & ALU_C16) ALU_FLIP_C; src = ~src + dst;
#define	ALU_SUB			if (((~src & LW_MASK) + (dst & LW_MASK) + 1) & ALU_C16) ALU_FLIP_C; src =  dst - src;
#define	ALU_ADD			if ((( src & LW_MASK) + (dst & LW_MASK)    ) & ALU_C16) ALU_FLIP_C; src =  src + dst;
#define	ALU_AND			src = src & dst ;

#define	ALU_L			src = (src << 1) | c ; c = (src & ALU_C16) ? 1 : 0;
#define	ALU_R			dst = src & 1; src = ((src >> 1) & 0x7FFF7FFF) | (c ? (MSB32|MSB16) : 0) ; c = dst;
#define	ALU_S			src = ((src & 0377) << 8) | ((src >> 8) & 0377) ;

#define CARRY_U			c = CARRY_VALUE(1,0)
#define CARRY_Z			c = 0
#define CARRY_O			c = 1
#define CARRY_C			c = CARRY_VALUE(0,1)
#define CARRY_FIXUP

#define	ALU_SKIP( x )		x	SET_WAC(dstAC, src) ; SET_CARRY(c);  NEXT

#else

#define	ALU_COM			src = ((src ^ 0177777)          )           ;
#define	ALU_NEG			src = ((src ^ 0177777)       + 1) & 0377777 ;
#define	ALU_MOV			/* <nothing> */ ;
#define	ALU_INC			src = ((src          )       + 1) & 0377777 ;
#define	ALU_ADC			src = ((src ^ 0177777) + dst    ) & 0377777 ;
#define	ALU_SUB			src = ((src ^ 0177777) + dst + 1) & 0377777 ;
#define	ALU_ADD			src = ((src          ) + dst    ) & 0377777 ;
#define	ALU_AND			src = src & (dst | 0200000) ;

#define	ALU_L			src = ((src << 1) | (src >> 16)) & 0377777 ;
#define	ALU_R			src = ((src >> 1) | (src << 16)) & 0377777 ;
#define	ALU_S			src = ((src & 0377) << 8) | ((src >> 8) & 0377) | (src & 0200000) ;

#define CARRY_U			IF_CARRY (src |= ALU_C16)
#define CARRY_Z
#define CARRY_O			src |= ALU_C16
#define CARRY_C			IF_NCARRY (src |= ALU_C16)
#define CARRY_FIXUP		c = src & ALU_C16

#define	ALU_SKIP( x )		x	SET_AC(dstAC, src & 0177777) ;  SET_CARRY(c) ;  NEXT

#endif	/*  ! TARGET_MV  */

#define	ALU_FUNC( x )		x		goto alu_2 ;
#define	ALU_FUNC_L( x )		x	ALU_L	goto alu_2 ;
#define	ALU_FUNC_R( x )		x	ALU_R	goto alu_2 ;
#define	ALU_FUNC_S( x )		x	ALU_S	goto alu_2 ;


#define	ALU_FUNC_ACT( c, x )	case c+0 :	ALU_FUNC(   x )	\
				case c+1 :	ALU_FUNC_L( x )	\
				case c+2 :	ALU_FUNC_R( x )	\
				case c+3 :	ALU_FUNC_S( x )

#define	ALU_NOLOAD_SKIP( x )	x	NEXT
#define ALU_C16			0x10000


	default :	/*  [using 'default' is faster than case 0x80 - 0xFF: (!)]  */
			{
			register int	src ;
			register int	dst ;
			register int	dstAC ;
			register int	srcAC ;
			register int	c;

			/*  get source and destination accumulators  */

//			src = accs[ (srcAC=(inst >> 13) & 0x0003) ] ;
//			dst = accs[ (dstAC=(inst >> 11) & 0x0003) ] ;
			src = AC(srcAC=(inst >> 13) & 0x0003);
			dst = AC(dstAC=(inst >> 11) & 0x0003);

			/*  now get initial carry value  */

			/*   (do switch (inst & 0x3F) to also test for Eclipse, MV, Nova Trap code here)  */

			switch (inst & 0x3F)

				{
				/*  <current value>  */

			case  9:	GOTO_MV_INSTRUCTION
				//$$$	CHECK_MV_TRAP
				//$$$	CARRY_U;
				//$$$	break ;

			case  8:	GOTO_ECLIPSE_INSTRUCTION
				//$$$	CHECK_NOVA_TRAP		/*  noload  */
			case  0:	case  1:	case  2:	case  3:	case  4:
			case  5:	case  6:	case  7:	case 10:	case 11:
			case 12:	case 13:	case 14:	case 15:
					CARRY_U;
					break ;

					/*  clear  */

			case 25:	GOTO_MV_INSTRUCTION
				//$$$	CHECK_MV_TRAP
				//$$$	CARRY_Z;
				//$$$	break ;

			case 24:	GOTO_ECLIPSE_INSTRUCTION
				//$$$	CHECK_NOVA_TRAP		/*  noload  */
			case 16:	case 17:	case 18:	case 19:	case 20:
			case 21 :	case 22:	case 23:	case 26:	case 27:
			case 28:	case 29:	case 30:	case 31:
					CARRY_Z; /*  clear carry  */
					break ;

					/*  set  */

			case 41:	GOTO_MV_INSTRUCTION
				//$$$	CHECK_MV_TRAP
				//$$$	CARRY_O;
				//$$$	break ;

			case 40:	GOTO_ECLIPSE_INSTRUCTION
				//$$$	CHECK_NOVA_TRAP		/*  noload  */
			case 32:	case 33:	case 34:	case 35:	case 36:
			case 37:	case 38:	case 39:	case 42:	case 43:
			case 44:	case 45 :	case 46:	case 47:
					CARRY_O;
					break ;

					/*  complement  */

			case 57:	GOTO_MV_INSTRUCTION
				//$$$	CHECK_MV_TRAP
				//$$$	CARRY_C;
				//$$$	break ;

			case 56:	GOTO_ECLIPSE_INSTRUCTION
				//$$$	CHECK_NOVA_TRAP		/*  noload  */
			case 48:	case 49:	case 50:	case 51:	case 52:
			case 53:	case 54:	case 55:	case 58:	case 59:
			case 60:	case 61:	case 62:	case 63:
					CARRY_C;
					break ;
				}

			/*  standard Nova ALU instruction - perform function  */
#if defined(TARGET_MV)
			src = WAC(srcAC);
			dst = WAC(dstAC);
#endif  /*  TARGET_MV  */
			switch ((inst >> 6) & 037)
				{
			ALU_FUNC_ACT(  0, ALU_COM )
			ALU_FUNC_ACT(  4, ALU_NEG )
			ALU_FUNC_ACT(  8, ALU_MOV )
			ALU_FUNC_ACT( 12, ALU_INC )
			ALU_FUNC_ACT( 16, ALU_ADC )
			ALU_FUNC_ACT( 20, ALU_SUB )
			ALU_FUNC_ACT( 24, ALU_ADD )
			ALU_FUNC_ACT( 28, ALU_AND )
				}

		alu_2 :

			/*  finally, handle the result testing and optional register update function  */

			CARRY_FIXUP ;
			switch (inst & 0x000F)
				{
			case  0:  ALU_SKIP       (                                         ; )	/* nop */
			case  1:  ALU_SKIP       (                                     SKIP; )	/* SKP */
			case  2:  ALU_SKIP       ( if (                        c == 0) SKIP; )	/* SZC */
			case  3:  ALU_SKIP       ( if (                        c != 0) SKIP; )	/* SNC */
			case  4:  ALU_SKIP       ( if ((src & LW_MASK) == 0          ) SKIP; )	/* SZR */
			case  5:  ALU_SKIP       ( if ((src & LW_MASK) != 0          ) SKIP; )	/* SNR */
			case  6:  ALU_SKIP       ( if ((src & LW_MASK) == 0 || c == 0) SKIP; )	/* SEZ */
			case  7:  ALU_SKIP       ( if ((src & LW_MASK) != 0 && c != 0) SKIP; )	/* SBN */
			case  8:  ALU_NOLOAD_SKIP(                                         ; )	/* nop */
			case  9:  ALU_NOLOAD_SKIP(                                     SKIP; )	/* SKP */ /* check for MV instruction? */ 
			case 10:  ALU_NOLOAD_SKIP( if (                        c == 0) SKIP; )	/* SZC */
			case 11:  ALU_NOLOAD_SKIP( if (                        c != 0) SKIP; )	/* SNC */
			case 12:  ALU_NOLOAD_SKIP( if ((src & LW_MASK) == 0          ) SKIP; )	/* SZR */
			case 13:  ALU_NOLOAD_SKIP( if ((src & LW_MASK) != 0          ) SKIP; )	/* SNR */
			case 14:  ALU_NOLOAD_SKIP( if ((src & LW_MASK) == 0 || c == 0) SKIP; )	/* SEZ */
			case 15:  ALU_NOLOAD_SKIP( if ((src & LW_MASK) != 0 && c != 0) SKIP; )	/* SBN */
				}
			NEXT	/*  (should never come here - switch stuff should do 'goto')  */


		/*------------------------------------------------------*/
		/*		     Eclipse instruction		*/
		/*------------------------------------------------------*/

	eclipse_instruction:

			/* at this point we assume:
			 *
			 * 'src'	= source acc value
			 * 'srcAC'	= source acc # [(inst >> 13) & 3]
			 * 'dst'	= dest acc value
			 * 'dstAC'	= dest acc # [(inst >> 11) & 3]
			 */

			/*  Note:  S/140 has following "secret" undoc-	*/
			/*	   umented instructions in MAP A:	*/
			/*						*/
			/*		PSMAR	103410			*/
			/*		MSZ	117410			*/
			/*		GALOP	123410			*/
			/*		CONTST	137410			*/
			/*		BLINK	137410			*/

			switch ((inst >> 4) & 0x7F)
				{
			case 0x00:	/*  ADI  */
				SET_AC(dstAC, MASK_AC( dst + srcAC + 1 ) );
				NEXT

			case 0x02:	/*  FAS  */
				EFPU_PRE_CHECK
				EFPU_ADD_SP( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x04:	/*  SBI  */
				SET_AC(dstAC, MASK_AC( dst - srcAC - 1 ) );
				NEXT

			case 0x06:	/*  FAD  */
				EFPU_PRE_CHECK
				EFPU_ADD_DP( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x08:	/*  DAD */
				src = (src & 0x000F) + (dst & 0x000F) + CARRY_VALUE(1,0);
				SET_CARRY(0);
				if (src > 9)
					{
					src -= 10 ;
					SET_CARRY(1);
					}
				SET_AC(dstAC, (dst & 0xFFF0) | src );
				NEXT

			case 0x0C:	/*  DSB  */
				src = (dst & 0x000F) - (src & 0x000F) - CARRY_VALUE(0,1);
				SET_CARRY(1);
				if (src < 0)
					{
					SET_CARRY(0);
					src += 10 ;
					}
				SET_AC(dstAC, (dst & 0xFFF0) | src );
				NEXT

			case 0x0A:	/*  FSS  */
				EFPU_PRE_CHECK
				EFPU_SUB_SP( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT
	
			case 0x0E :	/*  FSD  */
				EFPU_PRE_CHECK
				EFPU_SUB_DP( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x10:	/*  IOR  */
				SET_AC(dstAC, (src | dst) );
				NEXT

			case 0x14:	/*  XOR  */
				SET_AC(dstAC, MASK_AC( dst ^ src ) );
				NEXT

			case 0x16:	/*  FMD  */
				EFPU_PRE_CHECK
				EFPU_MUL_DP( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x18:	/*  ANC  */
				SET_AC(dstAC, MASK_AC( dst & ~src ) );
				NEXT

			case 0x12:	/*  FMS  */
				EFPU_PRE_CHECK
				EFPU_MUL_SP( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x1A:	/*  FDS	 */
				EFPU_PRE_CHECK
//				EFPU_DIV_SP(  EFPACS(dstAC), EFPACS(srcAC) )
//				FPU_REG_STATUS( EFPACS(dstAC) )
				if (fpu_div_sp( &EFPACS(dstAC), &EFPACS(srcAC) ) != 2 || !CPU_IS_ANY_MV)
					{
					FPU_REG_STATUS( EFPACS(dstAC) )
					}
				EFPU_POST_CHECK
				NEXT

			case 0x1C:	/*  XCH  */
				SET_AC(dstAC, src );
				SET_AC(srcAC, dst );
				NEXT

			case 0x1E:	/*  FDD */
				EFPU_PRE_CHECK
//				EFPU_DIV_DP(  EFPACS(dstAC), EFPACS(srcAC) )
//				FPU_REG_STATUS( EFPACS(dstAC) )
				if (fpu_div_dp( &EFPACS(dstAC), &EFPACS(srcAC) ) != 2 || !CPU_IS_ANY_MV)
					{
					FPU_REG_STATUS( EFPACS(dstAC) )
					}
				EFPU_POST_CHECK
				NEXT

			case 0x20:	/*  SGT  */
				if ( (S_int) src > (S_int) dst ) { INCREMENT_PC } NEXT

			case 0x22:	/*  FAMS  */
				EFPU_PRE_CHECK
				EFPU_EXT_LOAD_SP( fpu_tmp )
				EFPU_ADD_SP( fpu_tmp, EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT


			case 0x24:	/*  SGE  */
				if ( (S_int) src >= (S_int) dst ) { INCREMENT_PC } NEXT

			case 0x26:	/*  FAMD  */
				EFPU_PRE_CHECK
				EFPU_EXT_LOAD_DP( fpu_tmp )
				EFPU_ADD_DP( fpu_tmp, EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x28:	/*  LSH  */
				if ((src = (int)(signed char) src) > 0)
					{
					SET_AC(dstAC, (src > 15)? 0 : MASK_AC( dst << src ) );
					NEXT
					}
				if (src < 0)
					{
					SET_AC(dstAC, (src < -15)? 0 : dst >> (-src) );
					NEXT
					}
				NEXT

			case 0x2A:	/*  FSMS  */
				EFPU_PRE_CHECK
				EFPU_EXT_LOAD_SP( fpu_tmp )
				EFPU_SUB_SP( fpu_tmp, EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x2C:	/*  DLSH  */
				dst = (dst << 16) + AC((dstAC+1) & 3 );
				if ((src = (int)(signed char) src) > 0)
					{
					dst = (src > 31)? 0 : (dst << src) ;
					}
				if (src < 0)
					{
					dst = (src < -31)? 0 : (unsigned int) dst >> (unsigned)(-src) ;
					}
				SET_AC(  dstAC       , MASK_AC( dst >> 16 ) );
				SET_AC( (dstAC+1) & 3, MASK_AC( dst       ) );
				NEXT

			case 0x2E:	/*  FSMD  */
				EFPU_PRE_CHECK
				EFPU_EXT_LOAD_DP( fpu_tmp )
				EFPU_SUB_DP( fpu_tmp, EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x30:	/*  HXL  */
				SET_AC(dstAC, MASK_AC( dst << (( srcAC + 1 ) << 2) ) );
				NEXT;

			case 0x32:	/*  FMMS  */
				EFPU_PRE_CHECK
				EFPU_EXT_LOAD_SP( fpu_tmp )
				EFPU_MUL_SP( fpu_tmp, EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x34:	/*  HXR  */
				SET_AC(dstAC, (unsigned) dst >> (unsigned)((srcAC + 1) << 2) );
				NEXT

			case 0x36:	/*  FMMD  */
				EFPU_PRE_CHECK
				EFPU_EXT_LOAD_DP( fpu_tmp )
				EFPU_MUL_DP( fpu_tmp, EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x38:	/*  DHXL  */
				dst = ((dst << 16) + AC((dstAC+1) & 3)) << ((srcAC + 1 ) << 2) ;
				SET_AC(  dstAC       , MASK_AC( dst >> 16 ) ) ;
				SET_AC( (dstAC+1) & 3, MASK_AC( dst       ) ) ;
				NEXT

			case 0x3A:	/*  FDMS  */
				EFPU_PRE_CHECK
				EFPU_EXT_LOAD_SP( fpu_tmp )
//				EFPU_DIV_SP( EFPACS(dstAC), fpu_tmp )
//				FPU_REG_STATUS( EFPACS(dstAC) )
				if (fpu_div_sp( &EFPACS(dstAC), &fpu_tmp ) != 2 || !CPU_IS_ANY_MV)
					{ FPU_REG_STATUS( EFPACS(dstAC) ) }
				EFPU_POST_CHECK
				NEXT

			case 0x3C:	/*  DHXR  */
				dst = (unsigned) ((dst << 16) + AC((dstAC+1) & 3)) >> (unsigned) ((srcAC + 1 ) << 2) ;
				SET_AC(  dstAC       , MASK_AC( dst >> 16 ) ) ;
				SET_AC( (dstAC+1) & 3, MASK_AC( dst       ) ) ;
				NEXT

			case 0x3E:	/*  FDMD  */
				EFPU_PRE_CHECK
				EFPU_EXT_LOAD_DP( fpu_tmp )
//				EFPU_DIV_DP( EFPACS(dstAC), fpu_tmp  )
//				FPU_REG_STATUS( EFPACS(dstAC) )
				if (fpu_div_dp( &EFPACS(dstAC), &fpu_tmp ) != 2 || !CPU_IS_ANY_MV)
					{ FPU_REG_STATUS( EFPACS(dstAC) ) }
				EFPU_POST_CHECK
				NEXT

			case 0x40:	/*  BTO  */
				if ( srcAC == dstAC )
					{ src = 0 ; }
				FOLLOW_INDIRECT_BIT( src )
				src = MASK_AC( src + (dst >> 4) ) ;
				SETMEM( src, GETMEM( src ) | (S_word) ebits[ dst & 0x0F ] );
				NEXT

			case 0x42:	/*  FLDS  */
				EFPU_PRE_CHECK
				EFPU_EXT_LOAD_SP( EFPACS(dstAC) )
				/*  (DG manuals do say this but FPU does this...)  */
				if ( ! (CPU_IS_ECLIPSE_S120 || CPU_IS_ANY_MV) )
					{ FPU_TRUE_ZERO( EFPACS(dstAC) ) }
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT


			case 0x43:	/*  ELEF/EDSZ/EISZ/ELDA/ESTA  x, <page zero>  */

				FETCH (srcAC); dstAC = srcAC;
				goto extended_common ;

			case 0x44:	/*  BTZ  */
				if ( srcAC == dstAC )
					{ src = 0 ; }
				FOLLOW_INDIRECT_BIT( src )
				src = MASK_AC( src + (dst >> 4) ) ;
				SETMEM( src, GETMEM( src ) & (S_word) ~ebits[ dst & 0x0F ] );
				NEXT

			case 0x46:	/*  FLDD  */
				EFPU_PRE_CHECK
				EFPU_EXT_LOAD_DP( EFPACS(dstAC) )
				/*  (DG manuals do say this but FPU does this...)  */
				if ( ! (CPU_IS_ECLIPSE_S120 || CPU_IS_ANY_MV) )
					{ FPU_TRUE_ZERO( EFPACS(dstAC) ) }
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT


			case 0x47:	/*  DSPA, ELDB, ESTB or ?  */
				switch ( srcAC )
					{
				case 0:	/*  ELDB  */
					//CIS_INSTRUCTION
					FETCH (srcAC);
					SET_AC(dstAC, GETBYTE( srcAC ) );
					NEXT

				case 1:	/*  ESTB  */
					//CIS_INSTRUCTION
					FETCH (srcAC);
					SETBYTE( srcAC, AC(dstAC) ) ;
					NEXT

				case 2:	/*  DSPA <page 0> */
					FETCH (srcAC);
					dstAC = srcAC;
					goto dspa_common ;
					}
				UNIMPLEMENTED


			case 0x48:	/*  SZB  */
				if ( srcAC == dstAC )
					{ src = 0 ; }
				FOLLOW_INDIRECT_BIT( src )
				src = MASK_AC( src + (dst >> 4) ) ;
				if ( (GETMEM(src) & ebits[ dst & 0x0F ]) == 0 )
					{ INCREMENT_PC }
				NEXT

			case 0x4A:	/*  FSTS  */
				EFPU_PRE_CHECK
				EFPU_EXT_STORE_SP( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x4B:	/*  PSHJ  -  <page zero>  */
				if (inst & 0x7800) UNIMPLEMENTED

				/*  (could use 'EXTENDED_ADDRESS( 0 )' but slower)  */
				FETCH(srcAC); dstAC = srcAC;
				goto pshj_common ;

			case 0x4C:	/*  SZBO  */
				if (srcAC == dstAC)
					{ src = 0 ; }
				FOLLOW_INDIRECT_BIT( src )
				src = MASK_AC( src + (dst >> 4) ) ;
				dst = ebits[ dst & 0x0F ] ;
				if ( (GETMEM(src) & dst) == 0 )
					{
					SETMEM( src, GETMEM(src) | (S_word) dst );
					INCREMENT_PC	
					}
				NEXT

#if defined TARGET_MV
			case 0x4D:	/*  FRDS  */
				EFPU_PRE_CHECK
				FPU_ROUND_DP_SP( EFPACS(srcAC), EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT
#endif  /*  TARGET_MV  */

			case 0x4E:	/*  FSTD  */
				EFPU_PRE_CHECK
				EFPU_EXT_STORE_DP( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x4F:/*  CLM  */
				/*  src   = number to compare
				 *  srcAC = low number
				 *  dstAC = high number
				 */
				if (srcAC == dstAC)
					{
					/*  L and H are in memory  */
					FETCH (srcAC);
					FETCH (dstAC);
					}
				else
					{
					srcAC = GETMEM( ( dst      & 0x7FFF) ) ;
					dstAC = GETMEM( ((dst + 1) & 0x7FFF) ) ;
					}
				if (((S_int) src >= (S_int) srcAC) && ((S_int) src <= (S_int) dstAC))
					{
					INCREMENT_PC
					}
				NEXT

			case 0x50:	/*  LOB  */
				for ( srcAC = 0x8000 ; srcAC != 0 ; srcAC >>= 1, dst++ )
				    if (srcAC & src)
					{ break ; }
				SET_AC(dstAC, MASK_AC( dst ) );
				NEXT

			case 0x52:	/*  FLAS  */
				EFPU_PRE_CHECK
				EFPACS(dstAC).dg_hi = (L_word) src ;
				if ((EFPACS(dstAC).dg_hi & 0x00008000) != 0)
					{ EFPACS(dstAC).dg_hi |= 0xFFFF0000 ; }
				EFPU_FLOAT( EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x53:	/*  ELEF/EDSZ/EISZ/ELDA/ESTA  x, <pc relative>  */
				EXTENDED_ADDRESS( PC-1 )
				goto extended_common ;

			case 0x54:	/*  LRB  */
				for ( srcAC = 0x8000 ; srcAC != 0 ; srcAC >>= 1, dst++ )
				    if (srcAC & src)
					{
					SET_AC( ((inst >> 13) & 3), MASK_AC( src & (~srcAC) ) );
					break ;
					}
				if (dstAC != ((inst >> 13) & 3) /* srcAC */)
					{ SET_AC(dstAC, MASK_AC( dst ) ); }
				NEXT

			case 0x56:	/*  FLMD  */
				EFPU_PRE_CHECK
				EFPU_EXT_LOAD_SP( EFPACS(dstAC) )
				EFPU_FLOAT( EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x57:	/*  DSPA, ELDB, ESTB or ?  */
				switch ( srcAC )
					{
				case 0:	/*  ELDB  */
					//CIS_INSTRUCTION
					FETCH (srcAC);
					SET_AC( dstAC, GETBYTE( PC + PC + srcAC - 2 ) );
					NEXT

				case 1:	/*  ESTB  */
					//CIS_INSTRUCTION
					FETCH (srcAC);
					SETBYTE( PC + PC + srcAC - 2, AC(dstAC) ) ;
					NEXT

				case 2:	/*  DSPA  <pc relative> */
					EXTENDED_ADDRESS( PC-1 )
					goto dspa_common ;
					}
				UNIMPLEMENTED


			case 0x58:	/*  COB  */
				for ( srcAC = 0x8000 ; srcAC != 0 ; srcAC >>= 1 )
				    if ( srcAC & src )
					{
					dst++ ;
					}
				SET_AC(dstAC, MASK_AC( dst ) );
				NEXT

			case 0x5A:	/*  FFAS  */
				{
				S_word		tmp ;

				EFPU_PRE_CHECK	/*  (needed?)  */
				EFPU_FIX( &EFPACS( dstAC ), &tmp )
				SET_AC(srcAC, (tmp & 0x00FFFF) );
				if (CPU_IS_ECLIPSE_S140)  /*  ($$$ is this true for S/120 also?)  */
					{ FPU_CLEAR_BITS( (FPU_EQZ | FPU_LTZ) ) }
				EFPU_POST_CHECK
				NEXT
				}

			case 0x5B:	/*  PSHJ  -  <pc relative>  */
				if (inst & 0x7800) UNIMPLEMENTED

				EXTENDED_ADDRESS( PC-1 )
				goto pshj_common ;

			case 0x5C:	/*  LDB  */
				SET_AC(dstAC, get_byte( src ) );
				NEXT

			case 0x5E:	/*  FFMD   */
				EFPU_PRE_CHECK
				{
				L_word		t ;

				EFPU_LFIX( &EFPACS(dstAC), &t )
				EFPU_EXT_ADDRESS( srcAC, src )
				SETMEM(  src   , (S_word) (t >> 16) );
				SETMEM( (src+1), (S_word)  t );
				}
				if (CPU_IS_ECLIPSE_S140)  /*  ($$$ is this true for S/120 also?)  */
					{ FPU_CLEAR_BITS( (FPU_EQZ | FPU_LTZ) ) }
				EFPU_POST_CHECK
				NEXT

			case 0x5F:	/*  SNB  */
				if (srcAC == dstAC)
					{ src = 0 ; }
				FOLLOW_INDIRECT_BIT( src )
				src = MASK_AC( src + (dst >> 4) ) ;
				if (GETMEM(src) & ebits[ dst & 0x0F ])
					{ INCREMENT_PC }
				NEXT

			case 0x60:	/*  STB  */
				put_byte( src, (unsigned char) dst ) ;
				NEXT

			case 0x62:	/*  FPU stuff  */
				switch ( srcAC )
					{
				case 0:  /*  FNOM  */
					EFPU_PRE_CHECK
					EFPU_NORMALIZE( EFPACS(dstAC) )
					FPU_TRUE_ZERO( EFPACS(dstAC) )
					FPU_REG_STATUS( EFPACS(dstAC) )
					EFPU_POST_CHECK
					NEXT

				case 1:  /*  FRH  */
					EFPU_PRE_CHECK
#if defined(TARGET_MV)
					if (CPU_IS_ANY_MV)
						SET_WAC(0, MASK_AC( ( EFPACS(dstAC).dg_hi >> 16 ) )) ;
					else
#endif  /*  TARGET_MV  */
					SET_AC(0, MASK_AC( ( EFPACS(dstAC).dg_hi >> 16 ) )) ;
					EFPU_POST_CHECK
					NEXT

				case 2:  /*  FAB  */
					EFPU_PRE_CHECK
					EFPACS(dstAC).dg_hi &= (L_word) ~SIGN_BIT ;
					FPU_TRUE_ZERO( EFPACS(dstAC) )
					FPU_REG_STATUS( EFPACS(dstAC) )
					EFPU_POST_CHECK
					NEXT

				case 3:  /*  FNEG  */
					EFPU_PRE_CHECK
					if ( EFPACS(dstAC).dg_hi & SIGN_BIT )
						{ EFPACS(dstAC).dg_hi &= (L_word) ~SIGN_BIT ; }
					else
						{ EFPACS(dstAC).dg_hi |= (L_word)  SIGN_BIT ; }
					FPU_TRUE_ZERO( EFPACS(dstAC) )
					FPU_REG_STATUS( EFPACS(dstAC) )
					EFPU_POST_CHECK
					NEXT
					}
				UNIMPLEMENTED

			case 0x63:	/*  ELEF/EDSZ/EISZ/ELDA/ESTA  x, <AC2 relative>  */
				EXTENDED_ADDRESS( AC2 )
				goto extended_common ;

			case 0x64:	/*  PSH  */
				dst = SP + 1;
//				E_PUSH( src )
				SETMEM (dst, src);
				for ( ; srcAC != dstAC ; )
					{
					srcAC = (srcAC + 1) & 0x03 ;
//					E_PUSH( AC(srcAC) )
					dst++;
					SETMEM(dst, AC(srcAC));
					}
				SET_SP(dst);
				E_OVERFLOW_CHECK
				NEXT

			case 0x66:	/*  FPU stuff  */
				switch ( srcAC )
					{
				case 0 :  /*  FSCAL  */
					EFPU_PRE_CHECK
					EFPU_SCALE( &EFPACS(dstAC), AC0 ) ;
					/*  (DG manuals do say this but FPU does this...)  */
					FPU_TRUE_ZERO( EFPACS(dstAC) )
					FPU_REG_STATUS( EFPACS(dstAC) ) ;
					EFPU_POST_CHECK
					NEXT 

				case 1 :  /*  FEXP  */
					EFPU_PRE_CHECK
					{
					FPU_reg *	fp ;

					fp = &EFPACS( dstAC ) ;
					if (((fp->dg_hi & 0x00FFFFFF) | fp->dg_lo) == 0)
						{
						}
					else
						{
						fp->dg_hi = (L_word)(fp->dg_hi & (MANTISSA_BITS + SIGN_BIT)) +
						             (L_word)((L_word)((L_word)AC0 << 16) & (L_word) ~(MANTISSA_BITS + SIGN_BIT)) ;
						}
					FPU_TRUE_ZERO( EFPACS(dstAC) )	/*  really?  */
					FPU_REG_STATUS( EFPACS(dstAC) )
					}
					EFPU_POST_CHECK
					NEXT

				case 2 :  /*  FINT  */
					EFPU_PRE_CHECK
					EFPU_INTEGERIZE( EFPACS(dstAC) )
					FPU_TRUE_ZERO( EFPACS(dstAC) )	/*  really?  */
					FPU_REG_STATUS( EFPACS(dstAC) )
					EFPU_POST_CHECK
					NEXT

				case 3 :  /*  FHLV  */
					EFPU_PRE_CHECK
					EFPU_HALVE( EFPACS(dstAC) )
					FPU_TRUE_ZERO( EFPACS(dstAC) )	/*  really?  */
					FPU_REG_STATUS( EFPACS(dstAC) )
					EFPU_POST_CHECK
					NEXT
					}
				UNIMPLEMENTED

			case 0x67:	/*  DSPA, ELDB,  or ?  */
				switch ( srcAC )
					{
				case 0:	/*  ELDB  */
					//CIS_INSTRUCTION
					FETCH(srcAC);
					SET_AC( dstAC, GETBYTE( AC2 + AC2 + srcAC ) );
					NEXT

				case 1:	/*  ESTB  */
					//CIS_INSTRUCTION
					FETCH(srcAC);
					SETBYTE( AC2 + AC2 + srcAC, AC(dstAC) ) ;
					NEXT

				case 2:	/*  DSPA <AC2 relative>  */
					EXTENDED_ADDRESS( AC2 )
					goto dspa_common ;
					}
				UNIMPLEMENTED	/*  (should never come here)  */

			case 0x68:	/*  POP  */
				E_POP_AC( srcAC )
				for ( ; srcAC != dstAC ; )
					{
					srcAC = (srcAC - 1) & 0x03 ;
					E_POP_AC( srcAC )
					}
				E_UNDERFLOW_CHECK ;
				NEXT

			case 0x6A:	/*  FPU - plenty of skip stuff FPSR.status  */
				EFPU_PRE_CHECK
				switch ( (inst >> 11) & 0x0F )
					{
			case  0 :	/*  FNS   */	EFPU_POST_CHECK	NEXT
        		case  1 :	/*  FSA   */	INCREMENT_PC					EFPU_POST_CHECK	NEXT
			case  2 :	/*  FSEQ  */	FPU_SKIP_ANY_SET ( PC, EFPU_Z )			EFPU_POST_CHECK	NEXT
			case  3 :	/*  FSNE  */	FPU_SKIP_ANY_ZERO( PC, EFPU_Z )			EFPU_POST_CHECK	NEXT
			case  4 :	/*  FSLT  */	FPU_SKIP_ANY_SET ( PC, EFPU_N )			EFPU_POST_CHECK	NEXT
			case  5 :	/*  FSGE  */	FPU_SKIP_ANY_ZERO( PC, EFPU_N )			EFPU_POST_CHECK	NEXT
			case  6 :	/*  FSLE  */	FPU_SKIP_ANY_SET ( PC, (EFPU_Z | EFPU_N) )	EFPU_POST_CHECK	NEXT
			case  7 :	/*  FSGT  */	FPU_SKIP_ALL_ZERO( PC, (EFPU_Z | EFPU_N) )	EFPU_POST_CHECK	NEXT
			case  8 :	/*  FSNM  */	FPU_SKIP_ANY_ZERO( PC, EFPU_MOF )		EFPU_POST_CHECK	NEXT
			case  9 :	/*  FSND  */	FPU_SKIP_ANY_ZERO( PC, EFPU_DVZ )		EFPU_POST_CHECK	NEXT
			case 10 :	/*  FSNU  */	FPU_SKIP_ANY_ZERO( PC, EFPU_UNF)		EFPU_POST_CHECK	NEXT
			case 11 :	/*  FSNUD */	FPU_SKIP_ALL_ZERO( PC, (EFPU_UNF | EFPU_DVZ) )	EFPU_POST_CHECK	NEXT
			case 12 :	/*  FSNO  */	FPU_SKIP_ANY_ZERO( PC, EFPU_OVF )		EFPU_POST_CHECK	NEXT
			case 13 :	/*  FSNOD */	FPU_SKIP_ALL_ZERO( PC, (EFPU_OVF | EFPU_DVZ) )	EFPU_POST_CHECK	NEXT
			case 14 :	/*  FSNUO */	FPU_SKIP_ALL_ZERO( PC, (EFPU_UNF | EFPU_OVF) )	EFPU_POST_CHECK	NEXT
			case 15 :	/*  FSNER */	FPU_SKIP_ALL_ZERO( PC, (EFPU_OVF | EFPU_UNF | EFPU_DVZ | EFPU_MOF) )  EFPU_POST_CHECK	NEXT
					}
				UNIMPLEMENTED	/*  (should never come here)  */

			case 0x6B:	/*  PSHJ  -  <AC2 relative)  */
				if (inst & 0x7800)
					{
					UNIMPLEMENTED
					}

				EXTENDED_ADDRESS( AC2 )
				goto pshj_common ;

			case 0x6E:	/*  FTD stuff	*/
				switch ( (inst >> 11) & 0x0F )
					{
				case  0:/*  FSST 0  */
				case  1:/*  FSST 1  */
				case  2:/*  FSST 2  */
				case  3:/*  FSST 3  */
					if ((FPSR.status & EFPU_TE) && (FPSR.status & EFPU_ERROR_BITS))
						{ NEXT }	// nothing done if TE and any error bit set(?)
					if ( FPSR.status & EFPU_ERROR_BITS )
						{ FPSR.status |= EFPU_ANY ; }
					EFPU_PRE_CHECK
					EFPU_EXT_STORE_LW( FPU_GET_STATUS, FPSR.fppc )
					if (! CPU_IS_ECLIPSE_S120)
						{ EFPU_POST_CHECK }
					NEXT

				case  4:/*  FLST 0  */
				case  5:/*  FLST 1  */
				case  6:/*  FLST 2  */
				case  7:/*  FLST 3  */
					EFPU_PRE_CHECK

					EFPU_EXT_LOAD_LW(dst, FPSR.fppc)
					FPU_SET_STATUS(dst)
					FPSR.status  = (FPSR.status & (EFPU_ERROR_BITS | EFPU_TE | EFPU_Z | EFPU_N | EFPU_RND | EFPU_RES)) | fpu_model ;
					FPSR.status2 = 0 ;
					if (FPSR.status & EFPU_ERROR_BITS)
						{
						FPSR.status |= EFPU_ANY ;
						FPSR.fppc    = (L_word)(FPSR.fppc & 0x07FFF) | (L_word)EA_CURRENT_RING ;
						}
					else
						{ FPSR.fppc = 0 ; }
					EFPU_TRAP_CHECK
					EFPU_POST_CHECK
					NEXT

				case  8:/*  FTE  */
					EFPU_TRAP_CHECK		/*  $$$ per DG doc  */

					EFPU_PRE_CHECK
					FPU_SET_BITS( EFPU_TE )
					if (CPU_IS_ANY_MV && ((FPSR.status & EFPU_ERROR_BITS) != 0))
						{ FPU_FaultPending = TRUE ; }
					EFPU_POST_CHECK
					NEXT

				case  9:/*  FTD  */
					EFPU_PRE_CHECK
					FPU_CLEAR_BITS( EFPU_TE  )
					EFPU_POST_CHECK
					NEXT

				case 10:/*  FCLE  */
					/*  (is this same as 'fpu_clear' for Eclipse?)  */
//					EFPU_PRE_CHECK
					FPU_CLEAR_BITS( (FPU_ANY | EFPU_ERROR_BITS) )
					FPSR.status2 = 0;
					FPSR.fppc = 0;
//					EFPU_POST_CHECK
					NEXT

				case 11: UNIMPLEMENTED

				case 12:/*  FPSH  */
					/* debug: pc wsp sp fpu_accs WSP SP PC
					no pre-trap check
					 */
					HONOR_PENDING_INTERRUPT

					if ((FPSR.status & EFPU_TE) && (FPSR.status & EFPU_ERROR_BITS))
						{
						E_PUSH( 0 ) ;	/* exception: nothing stored" */
						E_PUSH( 0 ) ;
						}
					else
						{
						E_PUSH( FPSR.status )
					 	if (FPSR.status & FPU_ANY)
					 		{ E_PUSH( (S_word)(FPSR.fppc & 0x7FFF) ) ; }	// 
					 	else
					 		{ E_PUSH( 0 ) ;	}	// "undefined"
						}
					E_PUSH( (FPAC0.dg_hi >> 16) )
					E_PUSH( (FPAC0.dg_hi      ) )
					E_PUSH( (FPAC0.dg_lo >> 16) )
					E_PUSH( (FPAC0.dg_lo      ) )

					E_PUSH( (FPAC1.dg_hi >> 16) )
					E_PUSH( (FPAC1.dg_hi      ) )
					E_PUSH( (FPAC1.dg_lo >> 16) )
					E_PUSH( (FPAC1.dg_lo      ) )

					E_PUSH( (FPAC2.dg_hi >> 16) )
					E_PUSH( (FPAC2.dg_hi      ) )
					E_PUSH( (FPAC2.dg_lo >> 16) )
					E_PUSH( (FPAC2.dg_lo      ) )

					E_PUSH( (FPAC3.dg_hi >> 16) )
					E_PUSH( (FPAC3.dg_hi      ) )
					E_PUSH( (FPAC3.dg_lo >> 16) )
					E_PUSH( (FPAC3.dg_lo      ) )

					E_OVERFLOW_CHECK

					NEXT

				case 13:/*  FPOP  */
					/*
					no pre-trap check
					 */
					HONOR_PENDING_INTERRUPT

					E_POP( src )		/*  FPAC3  */
					FPAC3.dg_lo  = (L_word)  src ;
					E_POP( src )
					FPAC3.dg_lo |= (L_word) (src << 16) ;
					E_POP( src )
					FPAC3.dg_hi  = (L_word)  src ;
					E_POP( src )
					FPAC3.dg_hi |= (L_word) (src << 16) ;

					E_POP( src )		/*  FPAC2  */
					FPAC2.dg_lo  = (L_word)  src ;
					E_POP( src )
					FPAC2.dg_lo |= (L_word) (src << 16) ;
					E_POP( src )
					FPAC2.dg_hi  = (L_word)  src ;
					E_POP( src )
					FPAC2.dg_hi |= (L_word) (src << 16) ;

					E_POP( src )		/*  FPAC1  */
					FPAC1.dg_lo  = (L_word)  src ;
					E_POP( src )
					FPAC1.dg_lo |= (L_word) (src << 16) ;
					E_POP( src )
					FPAC1.dg_hi  = (L_word)  src ;
					E_POP( src )
					FPAC1.dg_hi |= (L_word) (src << 16) ;

					E_POP( src )		/*  FPAC0  */
					FPAC0.dg_lo  = (L_word)  src ;
					E_POP( src )
					FPAC0.dg_lo |= (L_word) (src << 16) ;
					E_POP( src )
					FPAC0.dg_hi  = (L_word)  src ;
					E_POP( src )
					FPAC0.dg_hi |= (L_word) (src << 16) ;

					E_POP( dst )		/* mystery word [16-bits] */
					E_POP( FPSR.status )	/* FPU status   [16-bits] */

					FPSR.status  = (FPSR.status & (EFPU_ERROR_BITS | EFPU_TE | EFPU_Z | EFPU_N | EFPU_RND | EFPU_RES)) | fpu_model ;
					FPSR.status2 = 0 ;
					if (FPSR.status & EFPU_ERROR_BITS)
						{
						FPSR.status |= FPU_ANY ;
					//%%%	FPSR.fppc    = (L_word)(dst & 0x7FFF) | (L_word)((L_word)EA_CURRENT_RING << 28) ;
						FPSR.fppc    = (L_word)(dst & 0x7FFF) | (L_word)         EA_CURRENT_RING ;
						}
					else
						{ FPSR.fppc = 0 ; }	//%%% assume "undefined"  per MV InstDict
					EFPU_TRAP_CHECK			//%%% if TE and ANY set, initiate FPU trap
					E_UNDERFLOW_CHECK;
					NEXT


				case 14:
				case 15:
					UNIMPLEMENTED
					}
				UNIMPLEMENTED	/*  (should never come here)  */

			case 0x6F:	/*  stack manipulation of some kind	*/
				switch ( (inst >> 11) & 0x0F )
					{
					/*	MSP	(modify stack pointer)	*/
				case  0:
				case  1:
				case  2:
				case  3:
					dst = SP + dst ;
					if ((S_word) dst > SL)
						{
						RESTORE_PC;
						e_stack_over() ;
						}
					SET_SP( (S_word) dst );
					NEXT
				case  4 :	/*  XCT 0  */
				case  5 :	/*  XCT 1  */
				case  6 :	/*  XCT 2  */
				case  7 :	/*  XCT 3  */
					/*
					 *  ------- WARNING -------
					 *
					 *  this code should match 'next_instruction:' handling
					 *  and should be changed if main loop changed!
					 */
					DIO_INTR_DCHR	/*  check on hardware interrupts and data channel 
							 *  (if supported and it is time to do so)
							 */
					dev_intr |= ion_defer ;	/*  be consistent - part of HONOR_PENDING_INTERRUPT  */

//%%%					if PENDING_EVENT {
//%%%						RESTORE_PC;
//%%%						NEXT
//%%%					}

//%%%					if ( (--event_countdown) < 0 )
//%%%						{
//%%%						++event_countdown ;
//%%%				//bkr		printf( "\r\n XCT event_countdown = %d \r\n", (int) event_countdown ) ;
//%%%						RESTORE_PC ;
//%%%						NEXT
//%%%						}
					HONOR_PENDING_INTERRUPT	/*  DG says this is	*/

					MVdefer		= MVdeferCount ; /*  <from next instruction handler code>  */
					EA_EFFECTIVE_RING = EA_CURRENT_RING ;
					CPU.flags	= 0;

					inst = (S_word) dst ;	/*  interruptable	*/
					goto XCT_entry ;	/*  -before- execution	*/

				case  8 :	/*  HLV 0  */	SET_AC(0, MASK_AC( (S_int) AC0 / (S_int) 2 )) ;  NEXT
				case  9 :	/*  HLV 1  */	SET_AC(1, MASK_AC( (S_int) AC1 / (S_int) 2 )) ;  NEXT
				case 10 :	/*  HLV 2  */	SET_AC(2, MASK_AC( (S_int) AC2 / (S_int) 2 )) ;  NEXT
				case 11 :	/*  HLV 3  */	SET_AC(3, MASK_AC( (S_int) AC3 / (S_int) 2 )) ;  NEXT
				case 12 :	UNIMPLEMENTED
				case 13 :	UNIMPLEMENTED
				case 14 :	UNIMPLEMENTED
				case 15 :	UNIMPLEMENTED
					}
				UNIMPLEMENTED	/*  (should never come here)  */

			case 0x70:	/*  load internal register(s) of some type...  */
				switch ( (inst >> 11) & 0x0F )
					{
				case 0:	/*  secret S/140 PSMAR [power supply margin] instruction: 103410  */
					if ( CPU_IS_ECLIPSE_S140 /* S280 | C380? */ && !CPU_IS_ANY_MV )
						{
						cpu_psmar() ;
						NEXT
						}
					UNIMPLEMENTED

				case 2:	/*	LMP  -  load memory map
					 *
					 *	AC0 = <unused>
					 *	AC1 = # words
					 *	AC2 = source word pointer (indirectible)
					 *	AC3 = <unused>
					 *
					 *  if AC1 == 0 or is > 32768, don't move anything(?).
					 *  DG does address calc's first, then I/O access checking(!);
					 *  DG LMP is interruptable, we are not so DG diagnostics will
					 *  indicate an error.
					 *
					 *  Note that the microEclipse [S/20, S/120, Desktop Generations
					 *   and DG/500] test for I/O protection violation before calculating
					 *   AC2 effective address, S/140-style tests after calculating EFA.
					 *  Also, S/140 microcode says AC0 -must- be zero(!), but I do not
					 *  see where that is used.
					 *
					 *  How is map overflow handled?
					 */

					if (AC1 == 0)
						{
						/*  S/140-style checks AC0 before other tests  */
						/*  (microEclipse seems to also)  */
						NEXT
						}

					HONOR_PENDING_INTERRUPT

					if (mmpu_pnum_max > 0)		/*  if map supported  */
						{
						/*  micrEclipse checks I/O violations before AC2 gets clobbered  */

						if (CPU_IS_ECLIPSE_S120 && MMPU_PMAP_ENABLED && MMPU_IO_PROTECTED)
							{
							mmpu_violation( MMPU_V_IO, (PC - 1) ) ;
							NEXT
							}

						FOLLOW_INDIRECT_BIT_AC(2)

						/*  S/140-types check I/O violations after AC2 gets updated(!)  */

						if ( (! CPU_IS_ECLIPSE_S120) && MMPU_PMAP_ENABLED && MMPU_IO_PROTECTED )
							{
							mmpu_violation( MMPU_V_IO, (PC - 1) ) ;
							NEXT
							}

						do	{
							DIO_INTR_DCHR
							src = MASK_AC( GETMEM( AC2 ) ) ;
					//%%%		dst = (((map_status >> 8) & 0x0001) | ((map_status >> 6) & 0x0002)) + 1 ;
					//%%%		if ( map_status & 0x0200 /* DCH bit */ )
					//%%%			{
					//%%%			dst += MMPU_DCH_OFFSET ;
					//%%%			}
					//%%%		/* (should test for error?  What about > 32 entries?)  */
							mmpu_load_map( dst,		/*  which map  */
								 ((src >> 10) & 037),	/*  logical page  */
								 ((src & 01777)		/*  physical page  */
								  | ((src & 0x8000)? MMPU_A_WP : 0)	            /*  WP  */
								  | (((src & 0101777) == 0101777)? MMPU_A_VP : 0))  /*  VP  */
								 ) ;
							SET_AC(2, MASK_AC( AC2 + 1 )) ;
							}
						  while ( (--AC1) != 0 ) ;
						}
					NEXT

				case 3:	/*  secret S/140 MSZ [memory size] instruction: 0117410  */
					if (CPU_IS_ECLIPSE_S140 /* S280 | C380? */)
						{
						cpu_memory_size() ;
						NEXT
						}
					UNIMPLEMENTED

				case 4:	/*  secret S/140 GALOP [galloping mem test] instruction:  012310  */
					if (CPU_IS_ECLIPSE_S140 /* S280 | C380? */)
						{
						cpu_gallop() ;
						NEXT
						}
					UNIMPLEMENTED

				case 5:	/*  S/130 WCS LCSF instruction  */

#if	defined(_NOT_FOR_MV_)
					if (wcs_lcsf())
						{
						break ;	/*  was supported(!)  */
						}
#endif	/*  _NOT_FOR_MV_  */
					UNIMPLEMENTED

				case 6:	/*  secret S/140 BLINK instruction:  133410  */
					if (CPU_IS_ECLIPSE_S140 /* S280 | C380? */)
						{
						cpu_blink() ;
						NEXT
						}
					UNIMPLEMENTED

				case 7:	/*  secret S/140 PFPTST instruction:  0137410  */
					if (CPU_IS_ECLIPSE_S140 /* S280 | C380? */)
						{
						cpu_cntst() ;
						NEXT
						}
					UNIMPLEMENTED
					}
				UNIMPLEMENTED

			case 0x72:	/*  FCMP  */
				EFPU_PRE_CHECK
				src = (S_word) EFPU_COMPARE( (EFPACS( srcAC ) ), (EFPACS( dstAC ) ) )
				dst = 0 ;		/*  assume FACS == FACD  */
				if (src == 0)
					{
					dst = FPU_EQZ ;
					}
				else if (src == 1)
					{
					dst = FPU_LTZ ;
					}
				FPU_CLEAR_BITS( (FPU_EQZ | FPU_LTZ) )
				FPU_SET_BITS( dst )
				EFPU_POST_CHECK
				NEXT

			case 0x73:	/*  ELEF/EDSZ/EISZ/ELDA/ESTA  x, <AC3 relative>  */
				EXTENDED_ADDRESS( AC3 )

			extended_common:
				/*  -  ELEF/EDSZ/EISZ/ELDA/ESTA -	*/
				/*  'srcAC' has mem[ pc ]		*/
				/*  'dstAC' has initial target		*/
	
				if (INDIRECT_BIT(srcAC))
					{
					/*  follow indirect chain - maybe auto inc/dec also  */
					/*  Only ELDA/ESTA should enable map, though!	*/

					if ( ((inst >> 11) & 0x0F) < 12 /* ELEF */ )
						{
						MAP_CHECK_CHANGE	/*  $$$  */
						}
					dstAC = ext_indirect( dstAC ) ;
					}
				dstAC = dstAC & 0x7FFF ;
//				INCREMENT_PC	/*  move pc past 2nd word   */
						/*  (okay since all opcodes */
						/*   are used below)	    */

				switch ((inst >> 11) & 0x0F)
					{
				case  0:	/*  EJMP	*/
					JMP_CODE( dstAC )

				case  1:	/*  EJSR	*/
					JSR_CODE( dstAC )

				case  2:	/*  EISZ	*/
					if (PMEM_XCREMENT( dstAC, + ) == 0) { INCREMENT_PC }
					NEXT

				case  3:	/*  EDSZ	*/
					if (PMEM_XCREMENT( dstAC, - ) == 0) { INCREMENT_PC }
					NEXT

				case  4:  /*  ELDA 0	*/	SET_AC(0, MASK_AC( GETMEM( dstAC ) )) ;	NEXT
				case  5:  /*  ELDA 1	*/	SET_AC(1, MASK_AC( GETMEM( dstAC ) )) ;	NEXT
				case  6:  /*  ELDA 2	*/	SET_AC(2, MASK_AC( GETMEM( dstAC ) )) ;	NEXT
				case  7:  /*  ELDA 3	*/	SET_AC(3, MASK_AC( GETMEM( dstAC ) )) ;	NEXT
				case  8:  /*  ESTA 0	*/	SETMEM( dstAC, (S_word) dst) ;	NEXT
				case  9:  /*  ESTA 1	*/	SETMEM( dstAC, (S_word) dst) ;	NEXT
				case 10:  /*  ESTA 2	*/	SETMEM( dstAC, (S_word) dst) ;	NEXT
				case 11:  /*  ESTA 3	*/	SETMEM( dstAC, (S_word) dst) ;	NEXT
#if defined(TARGET_MV)
/*
**  For an MV, the ELEF instruction really returns a 32 bit result, since it
**  must set the segment number correctly.  The address part of the result is
**  still restricted to the first 32KW of the segment, though.
*/
#define ELEF(ac,addr) if (CPU_IS_ANY_MV) addr = MVEA16(addr);	\
	SET_WAC(ac, addr);
#else
#define ELEF(ac,addr) SET_AC(ac, MASK_AC(addr));
#endif  /*  TARGET_MV  */
				case 12:  /*  ELEF 0	*/	ELEF(0, dstAC);	NEXT
				case 13:  /*  ELEF 1	*/	ELEF(1, dstAC); NEXT
				case 14:  /*  ELEF 2	*/	ELEF(2, dstAC); NEXT
				case 15:  /*  ELEF 3	*/	ELEF(3, dstAC);	NEXT
					}
				UNIMPLEMENTED	/*  (should never come here)  */

			case 0x74:	/*  SVC/SYC call of some type	*/
				EMULATE_OS_TRACE
#if defined(TARGET_MV)
/*
**  If we are emulating an MV, SYC is a bit problematic.  Not all MVs implement it.
**  So, we must first check to see if it is implemented.
**  Then, if it is implemented, it is not valid if the MV memory map is enabled.
**  If the MV map is enabled, this is a privileged instruction, even if we are
**  currently executing in ring 0.
*/
				if (CPU_IS_ANY_MV) {
					if (!SYCenabled) UNIMPLEMENTED
					if (CPU.ATU.enabled) PROTECTION_FAULT(011,0)
				}
#endif  /*  TARGET_MV  */
				DEV_SET_INTR( INT_TRAP ) ;
				DEV_UPDATE_INTR;			/*  update interrupt system	*/
				NEXT

			case 0x76:	/*  FMOV  */
				EFPU_PRE_CHECK
				EFPU_MOVE( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x77:	/*  DSPA, ELDB, ESTB or ?  */
				switch ( srcAC )
					{
				case 0:	/*  ELDB  */
					//CIS_INSTRUCTION
					FETCH(srcAC);
					SET_AC(dstAC, GETBYTE( AC3 + AC3 + srcAC ) );
					NEXT

				case 1:	/*  ESTB  */
					//CIS_INSTRUCTION
					FETCH(srcAC);
					SETBYTE( AC3 + AC3 + srcAC, AC(dstAC) ) ;
					NEXT

				case 2:	/*  DSPA  <AC3 relative>  */
					EXTENDED_ADDRESS( AC3 /* dst */ )
					/*  (fall through to common PSHJ code below)  */

				dspa_common:
					/*  -  DSPA -			*/
					/*  'srcAC' has mem[ pc ]	*/
					/*  'dstAC' has initial target	*/

					if ( INDIRECT_BIT(srcAC) )
						{
						dstAC = ext_indirect( dstAC ) ;
						}
//					INCREMENT_PC
					if (((S_int) dst >= (S_int) GETMEM( (dstAC-2) ))  &&  ((S_int) dst <= (S_int) GETMEM( (dstAC-1) )))
						{
						dstAC = (dstAC - GETMEM( (dstAC-2) ) + dst) & 0x7FFF ;
						if ((S_word) GETMEM(dstAC) != (S_word) 0xFFFF)
							{
							dst = GETMEM (dstAC);
							FOLLOW_INDIRECT_BIT(dst);
							SET_PC (dst);
							}
						}
					NEXT
					}
				UNIMPLEMENTED

			case 0x7A:	/*	character & commercial instruction set	*/
				switch ( (inst >> 11) & 0x0F )
					{
				case  0:  /*  LDI   */
				case  1:
				case  2:
				case  3:
					EIS_INSTRUCTION
					cis_ldi (dstAC);
					NEXT

				case  4:  /*  STI   */
				case  5:
				case  6:
				case  7:
					EIS_INSTRUCTION
					cis_sti (dstAC);
					NEXT

				case  8:  /*  LDIX  */
					EIS_INSTRUCTION
					cis_ldix ();
					NEXT

				case  9:  /*  STIX  */
					EIS_INSTRUCTION
					cis_stix ();
					NEXT

/*
	MV CMV / CMP / CTR / CMT  notes:

	Instruction is interruptible.
	Page faults may occur during instruction execution.
	Addresses and byte counts are updated after each move.

	Because of the above, registers should only be updated after all memory
	accesses have been completed.  Otherwise, it is possible for a fault to
	occur when some registers have been updated and some have not, making
	restart of the instruction problematic.

	if both strings have zero length (AC0 == AC1 == 0)
		no moves are made
		carry is set to 0.
	if destination string is > than source string
		upon completion of source string destination chars are set to space.
	if initial AC0 == 0
		no bytes are fetched and none are stored.
	if initial AC1 == 0
		no bytes are fetched and destination is space-filled.
	if AC2 and AC3 are not valid user address space pointers - even if no bytes are moved -
		a fault code 2 gets stored in AC1.

	Addresses are implicity 16-bits so we do the less optimized 16-bit masking
	and compensation in the following code.

	MVSYSTEMX tests AC2 / AC3 for retaining high-order word value so the
	internal standard seems to be addresses are inc'ed/dec'ed mod 65K.

	When AC1 or AC0 gets explicity set to some value to indicate a return
	condition or such, internal standard seems to be sign-extend to 
	high-order word.

	Yup, this could be optimized quite a bit should we want to, but
	be careful for address fault effects on any AC values if you do
	muck around in here...
 */
/*
	MV doc's imply that address calcs get done first,
	so high-level logic flow could be...:

	if AC2 == invalid address
		fault code in AC1 to 2
	else if AC3 == invalid address
		fault code in AC1 to 2
	else if NAC0 == 0
		set CARRY to (NAC1 != 0)
		<nothing else to do>
	else if AC1 == 0
		fill dest with spaces
	else
		set up move
		do
			set src byte to ' '
			(assume no more src bytes)
			if more source bytes
				get src byte
				update source count
				update source address
			write dst byte
			update dst count
			update dst address
		    while ( more bytes to move )
		set AC0 = 0 ;
		carry = size indicator (boolean value of (AC1 != 0) )
 */

#define	_NEW_CIS_
		/*  $$$$$$$$$$$$$$$  */

				case 10:/*  CMV  -  character move
					 *
					 *	AC0 = dst count (- == descending)
					 *	AC1 = src count (- == descending)
					 *	AC2 = dst bptr
					 *	AC3 = src bptr
					 *
					 *  Assume if dest count == 0, no carry, no xfer (not MV)
					 *
					 *  if src count == 0, space fill dest
					 *  Uses 16-bit S_word math to speed things up and be clever
					 */

					CIS_INSTRUCTION		/*  are we enabled?  */

		if (CISmask & 1)
				/*---------------------------------------------------------------------------*/

					{
					unsigned    sPtr;	/*  source pointer		*/
					int	    sLen;	/*  source length		*/

					unsigned    dPtr;	/*  destination pointer	*/
					int	    dLen;	/*  destination length	*/

					sLen = SEXT(AC1); sPtr = AC3;
					dLen = SEXT(AC0); dPtr = AC2;

					while (dLen) {

					    put_byte (dPtr, sLen ? get_byte (sPtr) : ' ');

					    if (sLen) {
						if (sLen > 0) {
						    sPtr++; sLen--;
						} else {
						    sPtr--; sLen++;
						}
						SET_AC (1, sLen);
						SET_WAC(3, sPtr);
					    }

					    if (dLen) {
						if (dLen > 0) {
						    dPtr++; dLen--;
						} else {
						    dPtr--; dLen++;
						}
						SET_AC (0, dLen);
						SET_WAC(2, dPtr);
					    }

					    DIO_INTR_DCHR

//%%%					    if (PENDING_EVENT && (CISmask & 0x10)) {
//%%%						if (dLen)
//%%%						    RESTART_INSTRUCTION
//%%%							
//%%%						break;
//%%%					    }

					}
/*
**  At this point, the destination string is full.  If there are any
**  bytes left in the source string, the source string was longer than
**  the destination string.  Fortunately, this is exactly what we need
**  for setting the carry status.
*/
					SET_CARRY (sLen);
					NEXT
		} else {

#if !defined(_OBSOLETE_)
#if	defined(_NEW_CIS_)
				/*---------------------------------------------------------------------------*/

					if ( AC0 != 0 )
						{
						int		src_d ;
						int		src_c ;
						int		dst_d ;
						int		dst_c ;

						SET_CARRY( 0 ) ;	/*  assume src size <= to dest  */
						dst_d = src_d = 1 ;	/*  assume ascending addresses  */
						if ((dst_c=(S_word)AC0) & 0x8000)
							{
							dst_c = - (S_int) dst_c ;
							dst_d = -1 ;
							}
						if ((src_c=AC1) & 0x8000)
							{
							src_c = - (S_int) src_c ;
							src_d = -1 ;
							}

						HONOR_PENDING_INTERRUPT

						if (src_c == 0)
							{
							/*  destination is != 0, source	== 0,
							/*  so fill dest with ' '
							 */

							while ( dst_c )
								{
								DIO_INTR_DCHR
								put_byte( AC2, ' ' ) ;
								// SET_AC(2, MASK_AC( AC2 + dst_d )) ;
								SET_WAC( 2, (WAC2 & HW_MASK) | ((AC2 + dst_d) & LW_MASK) ) ;
								dst_c-- ;
								}
							SET_AC(0, 0) ;
							NEXT
							}

						/*  not optimized space fill,	*/
						/*  so do full transfer...	*/

						while ( dst_c != 0 )
							{
							register Byte	t ;

							DIO_INTR_DCHR
							t = ' ' ;
							if ( src_c != 0 )
								{
								t = get_byte( AC3 ) ;
								// SET_AC(3, MASK_AC( AC3 + src_d )) ;
								SET_WAC( 3, (WAC3 & HW_MASK) | ((AC3 + src_d) & LW_MASK) ) ;
								src_c-- ;
								}
							put_byte( AC2, t ) ;
							// SET_AC(2, MASK_AC( AC2 + dst_d )) ;
							SET_WAC( 2, (WAC2 & HW_MASK) | ((AC2 + dst_d) & LW_MASK) ) ;
							dst_c-- ;
							}
						SET_AC(0, 0) ;
						if ( SET_AC(1, src_c) != 0 )
							{
							SET_CARRY( 1 ) ;
							if ( src_d == -1 )
								{
								SET_AC(1, -src_c) ;
								}
							}
						}
					else
						{
						/* AC0 is 0, so do nothing but
						 * set CARRY according to AC1
						 */
						SET_CARRY( AC1 ) ;
						}
					NEXT
}

#if	defined(_NEW_NEW_SOME_DAY_)
					/* character move with some source and destination
					 * bytes to transfer...
					 */
					{
					S_word			srcAddr ;
					S_word			srcCnt ;
					S_word			dstAddr ;
					S_word			dstCnt ;
					char			t ;

					SET_CARRY( 0 ) ;	/*  assume src cnt <= dst ccnt	*/
								
					srcAddr = dstAddr = 0x0001 ; /*  word address 'increment'	*/
					srcCnt  = dstCnt  = 0xFFFF ; /*  word count   'increment'	*/
					if ( AC1 & MSB16 )	/*  assume ascending move	*/
						{
						srcAddr = 0xFFFF ;  /*  nope - descending	*/
						srcCnt  = 0x0001 ;
						}
					if ( AC0 & MSB16 )	/*  assume ascending move	*/
						{
						dstAddr = 0xFFFF ;  /*  nope - descending	*/
						dstCnt  = 0x0001 ;
						}

					do	{
						t = ' ' ;
						if ( AC1 )
							{
							t = get_byte( AC3 ) ;
							/*  should be 16-bit masks!!!  */
							SET_WAC( 1, (WAC1 & HW_MASK) | ((AC1 + srcCnt ) & LW_MASK) ) ;
							SET_WAC( 3, (WAC3 & HW_MASK) | ((AC3 + srcAddr) & LW_MASK) ) ;
							}
						put_byte( AC2, t ) ;
						SET_WAC( 0, (WAC0 & HW_MASK) | ((AC0 + dstCnt ) & LW_MASK) ) ;
						SET_WAC( 2, (WAC2 & HW_MASK) | ((AC2 + dstAddr) & LW_MASK) ) ;
						}
					    while ( AC0 ) ;
					WAC0 = 0 ;
					/*
					 * Q:	Should AC1 be sign-extended into WAC1 also?
					 */
					SET_CARRY( AC1 ) ;	/*  carry = (src cnt > dst cnt)	*/
					}
					NEXT
#endif	/*  _NEW_NEW_SOME_DAY_  */

#else
				/*---------------------------------------------------------------------------*/
				/*  original code
				 */

					if ( AC0 != 0 )
						{
						int		src_d ;
						int		src_c ;
						int		dst_d ;
						int		dst_c ;

						SET_CARRY(0);	/*  assume source field shorter or equal size to dest  */
						dst_d = src_d = 1 ;	/*  assume ascending addresses  */
						if ( (dst_c=(S_word)AC0) & 0x8000 )
							{
							dst_c = - (S_int) dst_c ;
							dst_d = -1 ;
							}
						if ( (src_c=AC1) & 0x8000 )
							{
							src_c = - (S_int) src_c ;
							src_d = -1 ;
							}

						HONOR_PENDING_INTERRUPT

						if ( src_c == 0 )
							{
							/*  destination is != 0, source	*/
							/*  == 0, so fill dest with ' '	*/

							while ( dst_c )
								{
								put_byte( AC2, ' ' ) ;
								SET_AC(2, MASK_AC( AC2 + dst_d )) ;
								dst_c-- ;
								}
							SET_AC(0, 0) ;
							NEXT
							}

						/*  not optimized space fill,	*/
						/*  so do full transfer...	*/

						while ( dst_c != 0 )
							{
							register Byte	t ;

							t = ' ' ;
							if ( src_c != 0 )
								{
								t = get_byte( AC3 ) ;
								SET_AC(3, MASK_AC( AC3 + src_d )) ;
								src_c-- ;
								}
							put_byte( AC2, t ) ;
							SET_AC(2, MASK_AC( AC2 + dst_d )) ;
							dst_c-- ;
							}
						SET_AC(0, 0) ;
						if ( SET_AC(1, src_c) != 0 )
							{
							SET_CARRY(1);
							if ( src_d == -1 )
								{
								SET_AC(1, -src_c) ;
								}
							}
						}
#if defined(TARGET_MV)
					else
						{
						if (CPU_IS_ANY_MV)
							SET_CARRY(AC1);
						}
					NEXT
#endif  /*  TARGET_MV  */
#endif	/*  _NEW_CIS_  */
#endif  /*  _OBSOLETE_  */
				/*---------------------------------------------------------------------------*/


				case 11:/*  CMP  -  character compare
					 *
					 *	AC0	length and direction for string 2
					 *	AC1	length and direction for string 1
					 *	AC2	byte ptr to string 2
					 *	AC3	byte ptr to string 1
					 *
					 *	Note that the AC1 result is sign-extended into
					 *	WAC1 which is undocumented by DG.  <sigh>
					 */
				/*---------------------------------------------------------------------------*/
if (CISmask & 2)

					{
					unsigned    ptr1;	/*  string1 pointer	*/
					int	    len1;	/*  string1 length	*/

					unsigned    ptr2;	/*  string2 pointer	*/
					int	    len2;	/*  string2 length	*/

					Byte	    t1;
					Byte	    t2;

					CIS_INSTRUCTION

					len1 = SEXT(AC1); ptr1 = AC3;
					len2 = SEXT(AC0); ptr2 = AC2;
#if 0
					mode = 0;
					if (len1) mode |= (len1 > 0) ? POS1 : NEG1;
					if (len2) mode |= (len2 > 0) ? POS2 : NEG2;

					while (mode) switch (mode) {

					case POS1 | POS2;
					    t1 = get_byte(ptr1);
					    t2 = get_byte(ptr2);
					    if (t1 == t2) {
						ptr1++; len1--;
						ptr2++; len2--;
						if (!len1) mode -= POS1;
						if (!len2) mode -= POS2;
						SET_AC (0, len2);
						SET_AC (1, len1);
						SET_WAC(2, ptr2);
						SET_WAC(3, ptr1);
					    } else {
						len1 = (t1 > t2) ? +1 : -1;
						mode = 0;
					    }
					    break;
					}
#endif
					while (len1 != 0 || len2 != 0) {

					    t1 = len1 ? get_byte (ptr1) : ' ';
					    t2 = len2 ? get_byte (ptr2) : ' ';

					    if (t1 == t2) {

						if (len1) {
						    if (len1 > 0) {
							ptr1++; len1--;
						    } else {
							ptr1--; len1++;
						    }
						    SET_AC (1, len1);
						    SET_WAC(3, ptr1);
						}

						if (len2) {
						    if (len2 > 0) {
							ptr2++; len2--;
						    } else {
							ptr2--; len2++;
						    }
						    SET_AC (0, len2);
						    SET_WAC(2, ptr2);
						}

						DIO_INTR_DCHR

						if (PENDING_EVENT && (CISmask & 0x20)) {
						    if ((len1 != 0) || (len2 != 0))
							RESTART_INSTRUCTION
//%%%
//%%%							{ RESTORE_PC ; }
						    break;
						}
					    } else {
						len1 = (t1 > t2) ? +1 : -1;
						break;
					    }
					}
/*
**  Note that at this point, for a termination with the two strings equal,
**  both "len1" and "len2" will be zero.  This will set AC1 to zero, which
**  is the desired result.
*/
					SET_WAC(1, len1);
					NEXT
				}
else
#if !defined(_OBSOLETE_)
#if	defined(_NEW_CIS_)
				/*---------------------------------------------------------------------------*/

					{
					S_word		direc1 ;
					S_word		direc2 ;
					Byte		t1 ;
					Byte		t2 ;

					CIS_INSTRUCTION

					if ( (AC0 == 0) && (AC1 == 0) )
						{
						NEXT
						}

					HONOR_PENDING_INTERRUPT

					direc1 = direc2 = 1 ;
					if ( AC0 & 0x8000 )
						{
						direc2 = 0xFFFF ;
						SET_AC( 0, MASK_AC( -(S_int)AC0 ) ) ;
						}
					if ( AC1 & 0x8000 )
						{
						direc1 = 0xFFFF ;
						SET_AC( 1, MASK_AC( -(S_int)AC1 ) ) ;
						}

					while ( (AC0 != 0) || ( AC1 != 0 ) )
						{
						DIO_INTR_DCHR
						t1 = (Byte) ((AC1) ? get_byte(AC3)  : ' ') ;
						t2 = (Byte) ((AC0) ? get_byte(AC2)  : ' ') ;
						if ( (Byte) t1 < (Byte) t2 )
							{
							SET_AC( 1, 0xFFFF ) ;	/*  <set AC sign-extended>  */
							if ( direc2 == 0xFFFF )
								{
								SET_AC( 0, MASK_AC( -(S_int)AC0 ) ) ;
								}
							NEXT							
							}
						if ( (Byte) t1 > (Byte) t2 )
							{
							SET_AC( 1, 0x0001 ) ;	/*  <set AC sign-extended>  */
							if ( direc2 == 0xFFFF )
								{
								SET_AC( 0, MASK_AC( -(S_int)AC0 ) ) ;
								}
							NEXT
							}

						if ( AC0 != 0 )
							{
							SET_AC( 0, AC0 - 1 ) ;
							// SET_AC( 2, MASK_AC( AC2 + direc2 ) ) ;
							SET_WAC( 2, (WAC2 & HW_MASK) | ((AC2 + direc2) & LW_MASK) ) ;
							}
						if ( AC1 != 0 )
							{
							SET_AC( 1, AC1 - 1 ) ;
							// SET_AC( 3, MASK_AC( AC3 + direc1 ) ) ;
							SET_WAC( 3, (WAC3 & HW_MASK) | ((AC3 + direc1) & LW_MASK) ) ;
							}

						}				
					}
					NEXT

#if	defined(_NEW_NEW_SOME_DAY_)
					{
					S_word			str1Addr ;
					S_word			str1Cnt ;
					S_word			str2Addr ;
					S_word			str2Cnt ;
					Byte			t1, t2 ;  /*  must be unsigned  */

					CIS_INSTRUCTION		/*  are we enabled?  */

					if ( (AC0 == 0) && (AC1 == 0) )
						{
						NEXT
						}

					HONOR_PENDING_INTERRUPT	  /*  <Note: PC updated properly in the macro> */


					str1Addr = 0x0001 ;	/*  word address 'increment'	*/
					str1Cnt  = 0xFFFF ;	/*  word count   'increment'	*/
					if ( AC1 & MSB16 )	/*  assume ascending move	*/
						{
						str1Addr = 0xFFFF ;  /*  nope - descending	*/
						str1Cnt  = 0x0001 ;
						}
					str2Addr = 0x0001 ;	/*  word address 'increment'	*/
					str2Cnt  = 0xFFFF ;	/*  word count   'increment'	*/
					if ( AC0 & MSB16 )	/*  assume ascending move	*/
						{
						str2Addr = 0xFFFF ;  /*  nope - descending	*/
						str2Cnt  = 0x0001 ;
						}

					/*  (at least 1 byte needs to be compared at this point...
					 *   AC0 or AC1 is non-zero)
					 */

					do	{
						t1 = (Byte) ((AC1) ? get_byte(AC3)  : ' ') ;
						t2 = (Byte) ((AC0) ? get_byte(AC2)  : ' ') ;
						if ( (Byte) t1 < (Byte) t2 )
							{
							SET_AC( 1, 0xFFFF ) ;	/*  <set AC sign-extended>  */
							NEXT							
							}
						if ( (Byte) t1 > (Byte) t2 )
							{
							SET_AC( 1, 0x0001 ) ;	/*  <set AC sign-extended>  */
							NEXT
							}
						if ( AC1 )
							{
							SET_WAC( 1, (WAC1 & HW_MASK) | ((AC1 + str1Cnt ) & LW_MASK) ) ;
							SET_WAC( 3, (WAC3 & HW_MASK) | ((AC3 + str1Addr) & LW_MASK) ) ;
							}
						if ( AC0 )
							{
							SET_WAC( 0, (WAC0 & HW_MASK) | ((AC0 + str2Cnt ) & LW_MASK) ) ;
							SET_WAC( 2, (WAC2 & HW_MASK) | ((AC2 + str2Addr) & LW_MASK) ) ;
							}
						}
					    while ( AC0 || AC1 ) ;
					SET_AC( 1, 0x0000 ) ;	/*  <set AC sign-extended>  */
					}
					NEXT
#endif	/*  _NEW_NEW_SOME_DAY_  */


#else
				/*---------------------------------------------------------------------------*/
				/*  original code
				 */
					{
					S_word		direc1 ;
					S_word		direc2 ;
					Byte		t1 ;
					Byte		t2 ;

					CIS_INSTRUCTION

					/*  check for MAP error  */
					if (!CPU_IS_ANY_MV)
						SET_CARRY(0);

					if ( (AC0 == 0) && (AC1 == 0) )
						{
						NEXT
						}

					HONOR_PENDING_INTERRUPT

					direc1 = direc2 = 1 ;
					if ( AC0 & 0x8000 )
						{
						direc2 = 0xFFFF ;
						SET_AC(0, MASK_AC( -(S_int)AC0 )) ;
						}
					if ( AC1 & 0x8000 )
						{
						direc1 = 0xFFFF ;
						SET_AC(1, MASK_AC( -(S_int)AC1 )) ;
						}

					while ( (AC0 != 0) || ( AC1 != 0 ) )
						{
						t1 = t2 = (Byte) ' ' ;
						if ( AC0 != 0 )
							{
							t2 = get_byte( AC2 ) ;
							}
						if ( AC1 != 0 )
							{
							t1 = get_byte( AC3 ) ;
							}
						if ( (Byte) t1 < (Byte) t2 )
							{
							if ( AC1 != 0 && !CPU_IS_ANY_MV )
								{
								SET_CARRY(1);
								}
							SET_AC(1, 0xFFFF) ;
							if ( direc2 == 0xFFFF )
								{
								SET_AC(0, MASK_AC( -(S_int)AC0 )) ;
								}
							break ;
							}
						if ( (Byte) t1 > (Byte) t2 )
							{
							if ( AC1 != 0 && !CPU_IS_ANY_MV )
								{
								SET_CARRY(1);
								}
							SET_AC(1, 1) ;
							if ( direc2 == 0xFFFF )
								{
								SET_AC(0, MASK_AC( -(S_int)AC0 )) ;
								}
							break ;
							}
						if ( AC0 != 0 )
							{
							SET_AC(0, AC0 - 1);
							SET_AC(2, MASK_AC( AC2 + direc2 )) ;
							}
						if ( AC1 != 0 )
							{
							SET_AC(1, AC1 - 1);
							SET_AC(3, MASK_AC( AC3 + direc1 )) ;
							}
						}				
					}
					NEXT
#endif	/*  _NEW_CIS_  */
#endif  /*  _OBSOLETE_  */

				/*---------------------------------------------------------------------------*/

				case 12:/*  CTR  -  character translate
					 *
					 *  Translate and move:
					 *
					 *	AC0	xlation table byte pointer's word ptr
					 *	AC1	1B0 + strings' 2s complement byte count (+-32K)
					 *	AC2	byte ptr to 2nd string
					 *	AC3	byte ptr to 1st string
					 *
					 *  Translate and compare:
					 *
					 *	AC0	xlation table byte pointer's word ptr
					 *	AC1	0B0 + strings' 2s complement byte count (+-32K)
					 *	AC2	byte ptr to 1st destination byte
					 *	AC3	byte ptr to 2st source byte
					 */


				/*---------------------------------------------------------------------------*/
if (CISmask & 4)
					{
					unsigned    sPtr;	/*  source pointer		*/
					unsigned    dPtr;	/*  destination pointer	*/

					int	    len;	/*  length / mode		*/
					unsigned    xlt;	/*  translation pointer	*/

					CIS_INSTRUCTION

					FOLLOW_INDIRECT_BIT_AC(0)

					xlt = GETMEM(AC0);
					len = SEXT(AC1);
					dPtr = AC2;
					sPtr = AC3;

					while (len) {
					    Byte t1 = get_byte (xlt + get_byte (sPtr));

					    if (len >= 0) {
						    
						/*  translate and compare  */

						Byte t2 = get_byte (xlt + get_byte (dPtr));

						if (t1 != t2) {
						    SET_AC (1, (t1 > t2) ? +1 : -1);
						    NEXT
						}

						len--;
					    } else {
						    
						/*  translate and move  */
						
						put_byte (dPtr, t1);
						len++;
					    }

					    sPtr++;
					    dPtr++;
					    SET_AC (1, len);
					    SET_WAC(2, dPtr);
					    SET_WAC(3, sPtr);

					    DIO_INTR_DCHR

					    if (PENDING_EVENT && (CISmask & 0x40)) {
						if (len)
						    RESTART_INSTRUCTION
						break;
					    }
					}
					NEXT
					}
else {
#if !defined(_OBSOLETE_)
#if	defined(_NEW_CIS_)

				/*---------------------------------------------------------------------------*/


					/*  should really use indirect handler and 
					 *  memory map code, eh?
					 */

					HONOR_PENDING_INTERRUPT

					{
					S_word			xlation ;

					FOLLOW_INDIRECT_BIT_AC(0)

					xlation = GETMEM( AC0 ) ;

					if ( AC1 & 0x8000 )
						{
						/*------------------------------*/
						/*	translate and move	*/
						/*------------------------------*/

						register Byte	b ;

						for ( SET_AC(1, (S_word) (- (S_int) AC1)) ; AC1 != 0 ; SET_AC(1, AC1 - 1 ) ) 
							{
							DIO_INTR_DCHR
							b = get_byte( AC3 ) ;
							b = get_byte( (S_word) (xlation + (S_word) b) ) ;
							put_byte( AC2, (char) b ) ;
							/* SET_AC(3, MASK_AC( AC3 + 1 )) ;
							 * SET_AC(2, MASK_AC( AC2 + 1 )) ;
							 */
							SET_WAC( 2, (WAC2 & HW_MASK) | ((AC2 + 1) & LW_MASK) ) ;
							SET_WAC( 3, (WAC3 & HW_MASK) | ((AC3 + 1) & LW_MASK) ) ;
							}
						NEXT
						}
					/*  else  */
						{
						/*------------------------------*/
						/*     translate and compare	*/
						/*------------------------------*/

						register Byte	b1 ;
						register Byte	b2 ;

						/*  SET_AC() AC1/WAC1 set in inital clause to sign-extend any possible 0 value,
						 *  final SET_AC() to sign-extend AC1 is not needed since the SET_AC()
						 *  is used in the for loop update clause
						 */

						for ( SET_AC(1, AC1 ) ; AC1 != 0 ; SET_AC(1, AC1 - 1 )) 
							{
							DIO_INTR_DCHR
							b1 = get_byte( AC3 ) ;
							b1 = get_byte( (S_word) (xlation + (S_word) b1) ) ;
							b2 = get_byte( AC2 ) ;
							b2 = get_byte( (S_word) (xlation + (S_word) b2) ) ;
							if ( (Byte) b1 != (Byte) b2 )
								{
								if ( (Byte) b1 < (Byte) b2 )
									{
									SET_AC(1, 0xFFFF) ;
									NEXT
									}
								SET_AC(1, 0x0001) ;
								NEXT
								}
							/* SET_AC(3, MASK_AC( AC3 + 1 )) ;
							 * SET_AC(2, MASK_AC( AC2 + 1 )) ;
							 */
							SET_WAC( 2, (WAC2 & HW_MASK) | ((AC2 + 1) & LW_MASK) ) ;
							SET_WAC( 3, (WAC3 & HW_MASK) | ((AC3 + 1) & LW_MASK) ) ;
							}
						}
					}
					NEXT
}

#if	defined(_NEW_NEW_SOME_DAY_)
					if ( AC1 )  /*  <should AC1 get sign-extended into WAC1 if 0?>  */
						{
						if ( AC1 & 0x8000 )
							{
							/*------------------------------*/
							/*	translate and move	*/
							/*------------------------------*/

							for ( AC1 = - AC1 ; AC1 ; )
								{
								register Byte	t ;

								t = get_byte( AC3 ) ;
								t = get_byte( (S_word) (xlation + (S_word) t) ) ;
								put_byte( AC2, (char) t ) ;
								SET_WAC( 1, (WAC1 & HW_MASK) | ((AC1 + 0xFFFF) & LW_MASK) ) ;
								SET_WAC( 2, (WAC2 & HW_MASK) | ((AC2 + 0x0001) & LW_MASK) ) ;
								SET_WAC( 3, (WAC3 & HW_MASK) | ((AC3 + 0x0001) & LW_MASK) ) ;
								}
							/*  (sign-extend our result below)  */
							}
						else
							{
							/*------------------------------*/
							/*     translate and compare	*/
							/*------------------------------*/

							register Byte	t1 ;
							register Byte	t2 ;

							do	{
								t1 = get_byte( AC3 ) ;
								t1 = get_byte( (S_word) (xlation + (S_word) t1) ) ;
								t2 = get_byte( AC2 ) ;
								t2 = get_byte( (S_word) (xlation + (S_word) t2) ) ;
								if ( (Byte) t1 != (Byte) t2 )
									{
									if ( (Byte) t1 < (Byte) t2 )
										{
										SET_AC( 1, 0xFFFF ) ;
										break ;
										}
									/*  t1 > t2  */
									SET_AC( 1, 0x0001 ) ;
									break ;
									}
								SET_WAC( 1, (WAC1 & HW_MASK) | ((AC1 + 0xFFFF) & LW_MASK) ) ;
								SET_WAC( 2, (WAC2 & HW_MASK) | ((AC2 + 0x0001) & LW_MASK) ) ;
								SET_WAC( 3, (WAC3 & HW_MASK) | ((AC3 + 0x0001) & LW_MASK) ) ;
								}
							    while ( AC1 ) ;
							/*  (sign-extend our result below)  */
							}
						SET_AC( 1, AC1 ) ;	/*  force sign-extension of our result  */
						}
					}
					NEXT
#endif	/*  _NEW_NEW_SOME_DAY_  */

#else
				/*---------------------------------------------------------------------------*/
				/*  original code
				 */

					{
					S_word			xlation ;
					xlation = GETMEM( AC0 ) ;

					if ( AC1 & 0x8000 )
						{
						/*------------------------------*/
						/*	translate and move	*/
						/*------------------------------*/

						register Byte	b ;

						for ( SET_AC(1, (S_word) (- (S_int) AC1)) ; AC1 != 0 ; SET_AC(1, AC1 - 1 )) 
							{
							b = get_byte( AC3 ) ;
							b = get_byte( (S_word) (xlation + (S_word) b) ) ;
							put_byte( AC2, (char) b ) ;
							SET_AC(3, MASK_AC( AC3 + 1 )) ;
							SET_AC(2, MASK_AC( AC2 + 1 )) ;
							}
						}
					else
						{
						/*------------------------------*/
						/*     translate and compare	*/
						/*------------------------------*/

						register Byte	b1 ;
						register Byte	b2 ;

						for ( ; AC1 != 0 ; SET_AC(1, AC1 - 1 )) 
							{
							b1 = get_byte( AC3 ) ;
							b1 = get_byte( (S_word) (xlation + (S_word) b1) ) ;
							b2 = get_byte( AC2 ) ;
							b2 = get_byte( (S_word) (xlation + (S_word) b2) ) ;
							if ( (Byte) b1 != (Byte) b2 )
								{
								if ( (Byte) b1 < (Byte) b2 )
									{
									SET_AC(1, 0xFFFF) ;
									}
								else
									{
									SET_AC(1, 0x0001) ;
									}
								break ;
								}
							SET_AC(3, MASK_AC( AC3 + 1 )) ;
							SET_AC(2, MASK_AC( AC2 + 1 )) ;
							}
						}
					}
					NEXT
#endif	/*  _NEW_CIS_  */
#endif  /*  _OBSOLETE_  */


				case 13:/*  CMT  -  character move until true
					 *
					 *	AC0	word address of 16-word delimiter table (possibly indirect address)
					 *	AC1	max length/direction of transfer
					 *	AC2	byte ptr to 1st string (destination)
					 *	AC3	byte ptr to 2st string (source)
					 *
					 *  If AC2 == AC3, don't transfer bytes, just test 'em
					 *  If AC1 == 0, don't do anything
					 *
					 *	Note that the AC1 result is sign-extended into
					 *	WAC1 which is undocumented by DG.  <sigh>
					 */

				/*---------------------------------------------------------------------------*/
if (CISmask & 8)
					{
					unsigned    sPtr;	/*  source pointer		*/
					unsigned    dPtr;	/*  destination pointer	*/

					int	    len;	/*  length / mode		*/
					unsigned    delim;	/*  delimiter table		*/
					Boolean	    doMove;	/*  do we move or not?	*/

					CIS_INSTRUCTION

					FOLLOW_INDIRECT_BIT_AC(0)

					delim = AC0;
					len = SEXT(AC1);
					dPtr = AC2;
					sPtr = AC3;
					doMove = dPtr != sPtr;

					while (len) {
					    Byte t1 = get_byte (sPtr);

					    if (GETMEM(delim + (t1 >> 4)) & (1 << (15 - (t1 & 0xF)))) {
						NEXT
					    }

					    if (doMove) {
						put_byte (dPtr, t1);
					    }

					    if (len > 0) {
						len--; sPtr++; dPtr++;
					    } else {
						len++; sPtr--; dPtr--;
					    }

					    SET_AC (1, len);
					    SET_WAC(2, dPtr);
					    SET_WAC(3, sPtr);

					    DIO_INTR_DCHR

					    if (PENDING_EVENT && (CISmask & 0x80)) {
						if (len)
						    RESTART_INSTRUCTION
						break;
					    }
					}
					NEXT
					}
else {
#if !defined(_OBSOLETE_)
					CIS_INSTRUCTION		/*  are we enabled?  */

					FOLLOW_INDIRECT_BIT_AC(0)

					/*  should really use indirect handler and 
					 *  memory map code, eh?
					 */

					HONOR_PENDING_INTERRUPT

#if	defined(_NEW_CIS_)
				/*---------------------------------------------------------------------------*/


					if ( AC1 != 0 )
						{
						register S_word		direc ;
						register Byte		b ;
						register int		a ;

						direc = 1 ;
						if ( AC1 & 0x8000 )
							{
							direc = 0xFFFF ;
						/*
						 *	AC1 = (S_word)(S_int) -(S_int)AC1 ;
						 */
							}
						for ( a = (AC2 - AC3) ; AC1 != 0 ; SET_AC(1, MASK_AC( AC1 - direc )) )
							{
							DIO_INTR_DCHR
							b = get_byte( AC3 ) ;
							if ( (GETMEM( MASK_AC( (AC0+( (b >> 4) & 0x0F)) )) & ebits[ b & 0x0F ]) != 0 )
								{
								/*  delimiter!  */
								break ;
								}
							if ( a )
								{
								put_byte( AC2, (char) b ) ;
								}
							/* SET_AC(2, MASK_AC( AC2 + direc )) ;
							 * SET_AC(3, MASK_AC( AC3 + direc )) ;
							 */
							SET_WAC( 2, (WAC2 & HW_MASK) | ((AC2 + direc) & LW_MASK) ) ;
							SET_WAC( 3, (WAC3 & HW_MASK) | ((AC3 + direc) & LW_MASK) ) ;
							}
						}
					NEXT
}

#if	defined(_NEW_NEW_SOME_DAY_)
					if ( AC1 )  /*  <should AC1 get sign-extended into WAC1 if 0?>  */
						{
						S_word		srcAddr ;
						S_word		srcCnt ;
						Byte		t ;	/*  (must be unsigned)		*/

						srcAddr = 0x0001 ;	/*  word address 'increment'	*/
						srcCnt  = 0xFFFF ;	/*  word count   'increment'	*/
						if ( AC1 & MSB16 )	/*  assume ascending move	*/
							{
							srcAddr = 0xFFFF ;  /*  nope - descending	*/
							srcCnt  = 0x0001 ;
							}

						do	{
							t = get_byte( AC3 ) ;
							if ( (GETMEM( MASK_AC( (AC0+( (t >> 4) & 0x0F)) )) & ebits[ (t & 0x0F) ]) )
								{
								/*  delimiter found - we are done */
								break ;
								}
							if ( AC2 != AC3 )
								{
								put_byte( AC2, t ) ;
								}
							SET_WAC( 1, (WAC1 & HW_MASK) | ((AC1 + srcCnt ) & LW_MASK) ) ;
							SET_WAC( 2, (WAC2 & HW_MASK) | ((AC2 + srcAddr) & LW_MASK) ) ;
							SET_WAC( 3, (WAC3 & HW_MASK) | ((AC3 + srcAddr) & LW_MASK) ) ;
							}
						    while ( AC1 ) ;
						SET_AC( 1, AC1 ) ;	/*  force sign-extension of our result  */
						}
					NEXT
#endif	/*  _NEW_NEW_SOME_DAY_  */

#else
				/*---------------------------------------------------------------------------*/
				/*  original code
				 */

					if ( AC1 != 0 )
						{
						register S_word		direc ;
						register Byte		b ;
						register S_word		a ;

						if ( MASK_AC( (AC0 + 256) ) > 0x800F /* 0x7FFF + 16 */ )
							{
//%%%							vc_error( "CMT table pointer wrap" ) ;
							}
						direc = 1 ;
						if ( AC1 & 0x8000 )
							{
							direc = 0xFFFF ;
						/*
						 *	AC1 = (S_word)(S_int) -(S_int)AC1 ;
						 */
							}
						for ( a = MASK_AC( AC2 - AC3 ) ; AC1 != 0 ; SET_AC(1, MASK_AC( AC1 - direc )) )
							{
							b = get_byte( AC3 ) ;
							if ( (GETMEM( MASK_AC( (AC0+( (b >> 4) & 0x0F)) )) & ebits[ b & 0x0F ]) != 0 )
								{
								/*  delimiter!  */
								break ;
								}
							if ( a != 0 )
								{
								put_byte( AC2, (char) b ) ;
								}
							SET_AC(2, MASK_AC( AC2 + direc )) ;
							SET_AC(3, MASK_AC( AC3 + direc )) ;
							}
						}
					NEXT
				/*---------------------------------------------------------------------------*/
#endif	/*  _NEW_CIS_  */
#endif  /*  _OBSOLETE_  */

				case 14:  /*  EDIT  */
					EIS_INSTRUCTION
					cis_edit(FALSE);
					NEXT

				case 15:  /*  LSN   */
					EIS_INSTRUCTION
					cis_lsn();
					NEXT
				}
				UNIMPLEMENTED

			case 0x7B :	/*  PSHJ  -  <AC3 relative>  */
				if (inst & 0x7800)
					{ UNIMPLEMENTED }

				EXTENDED_ADDRESS( AC3 )
				/*  (fall through to common PSHJ code below)  */

			pshj_common:
				/*  - PSHJ common code -	*/
				/*  'src' has mem[ pc ]		*/
				/*  'dst' has initial target	*/

 				E_PUSH( (PC /* +1 */) & 0x7FFF )

				if (INDIRECT_BIT(srcAC))
					{ dstAC = ext_indirect (dstAC) ; }
				SET_PC(dstAC & 0x7FFF) ;
				if ( SP > SL )
					{
					/*  note - current pc for overflow  */
					e_stack_over() ;
					}
				NEXT

			case 0x7C :
				switch ( (inst >> 11) & 0x0F )
					{
				case  0 :	/*	PSHR	*/
					E_PUSH( ((PC+1) & 0x7FFF) )
					E_OVERFLOW_CHECK
					NEXT

				case  1 :	/*	POPB	*/
					E_POP( src )
					SET_CARRY (src & 0x8000);
					SET_PC  (src & 0x7FFF);
						
					E_POP_AC( 3 )
					E_POP_AC( 2 )
					E_POP_AC( 1 )
					E_POP_AC( 0 )
					E_UNDERFLOW_CHECK ;
					MAP_CHECK_CHANGE
					NEXT

				case  2:/*	BAM
					 *
					 *	AC0 = <not used>
					 *	AC1 = # words
					 *	AC2 = source word pointer (indirectable)
					 *	AC3 = dest word pointer   (indirectable)
					 *
					 *  if AC1 == 0 or is > 32768, don't move anything.
					 */

					if ( ((S_word) AC1 <= (S_word) 0x8000) && ((S_word) AC1 > (S_word) 0) )
						{
						FOLLOW_INDIRECT_BIT_AC(2)
						FOLLOW_INDIRECT_BIT_AC(3)

						/*
						**  The diagnostics want interrupts to be honored,
						**  but at the same time they want some data to be
						**  moved before the interrupts are honored.
						*/

						while (AC1)
							{
							src = MASK_AC( (GETMEM( AC2 ) + AC0) ) ;
							SETMEM( AC3, (S_word) src );
							SET_AC(1, AC1 - 1);
							SET_AC(2, MASK_AC( (AC2 + 1) )) ;
							SET_AC(3, MASK_AC( (AC3 + 1) )) ;
							HONOR_PENDING_INTERRUPT
							DIO_INTR_DCHR
							}
						}
					NEXT


				case  3:	/*	POPJ	*/
					E_POP( src )
					SET_PC(src & 0x7FFF) ;
					E_UNDERFLOW_CHECK ;
					MAP_CHECK_CHANGE
					NEXT

				case  4:	/*	SAVZ   [undocumented]	*/
						/*  implement this some day?	*/
						/*  (should be MV instruction)	*/
#if defined(TARGET_MV)
					MV_ONLY
					src = SP ;
					dst = src + 5 ;

					if ( (S_word) dst > SL )
						{
						RESTORE_PC;
						e_stack_over() ;
						}
					++src ;
					SETMEM( src, (S_word) AC0 );
					++src ;
					SETMEM( src, (S_word) AC1 );
					++src ;
					SETMEM( src, (S_word) AC2 );
					++src ;
					SETMEM( src, FP );
					++src ;
					SETMEM( src, (S_word) ((AC3 & 0x7FFF) | CARRY_VALUE(0x8000, 0x0000) ) );
					SET_FP( (S_word) (AC3 = src & 0x7FFF) ) ;
					SET_SP( (S_word) (src & 0x7FFF) );
					NEXT
#else
					UNIMPLEMENTED	/*  $$$ for debugging now  */
#endif  /*  TARGET_MV  */
				case  5:	/*	RTN	*/
					SET_SP (FP);
					E_POP( src )
					SET_CARRY (src & 0x8000);
					SET_PC  (src & 0x7FFF);
					E_POP_AC( 3 )
					E_POP_AC( 2 )
					E_POP_AC( 1 )
					E_POP_AC( 0 )
					SET_FP((S_word) AC3 );
					E_UNDERFLOW_CHECK ;
					MAP_CHECK_CHANGE
					NEXT

				case  6:/*	BLM
					 *
					 *	AC0 = <not used>
					 *	AC1 = # words
					 *	AC2 = source word pointer (indirectable)
					 *	AC3 = dest word pointer   (indirectable)
					 *
					 *  if AC1 == 0 or is > 32768, don't move anything.
					 */

					if ( ((S_word) AC1 <= (S_word) 0x8000) && ((S_word) AC1 > (S_word) 0) )
						{
						FOLLOW_INDIRECT_BIT_AC(2)
						FOLLOW_INDIRECT_BIT_AC(3)

						/*
						**  The diagnostics want interrupts to be honored,
						**  but at the same time they want some data to be
						**  moved before the interrupts are honored.
						*/

						while (AC1)
							{
							src = (S_word) GETMEM( AC2 ) ;
							SETMEM( AC3, (S_word) src );
							SET_AC(1, AC1 - 1);
							SET_AC(2, MASK_AC( (AC2 + 1) )) ;
							SET_AC(3, MASK_AC( (AC3 + 1) )) ;
					//%%%		if ((AC1 & 7) == 0) HONOR_PENDING_INTERRUPT
							if (1) HONOR_PENDING_INTERRUPT	//%%%
							DIO_INTR_DCHR
							}
						}
					NEXT

				case  8:	/*	MUL	*/
					{
					// inst accs status for debug
					register L_word		t ;

			//%%%		t   = (L_word) ( (L_word)((L_word)AC1 * (L_word)AC2) + (L_word)AC0 ) ;
					t = (L_word)( ((L_word)(S_word)(AC1) * (L_word)(S_word)(AC2) ) + (L_word)(S_word)(AC0) ) ;
					SET_AC(0, (L_word)(S_word)(t >> 16L) ) ;
					SET_AC(1, (L_word)(S_word)(t       ) ) ;
					}
					NEXT

				case  9:	/*	MULS	*/
					{
					register L_int		t ;

					t = (L_int)((L_int)((L_int)(S_int)(AC1) * (L_int)(S_int)(AC2)) + (L_int)(S_int)(AC0));
					SET_AC(0, (L_int)(L_word)(S_word)( (L_word) t >> 16L) ) ;
					SET_AC(1, (L_int)(L_word)(S_word)( (L_word) t       ) ) ;
					}
					NEXT

				case 10:	/*	DIV	*/
					// inst accs status for debug
					SET_CARRY(1);
					if (MASK_AC16(AC2) != 0)
					    if (MASK_AC16(AC0) < MASK_AC16(AC2))
						{
						register L_word		t ;

 						SET_CARRY(0);
						t = (L_word)(((L_word)MASK_AC16(AC0) << (L_word)16) | (L_word)MASK_AC16(AC1)) ;
						SET_AC(1, (L_word)MASK_AC16( ((L_word) t / (L_word)MASK_AC16(AC2)) ) ) ;
						SET_AC(0, (L_word)MASK_AC16( ((L_word) t % (L_word)MASK_AC16(AC2)) ) );
						NEXT
						}
					NEXT

				case  7:	/*	DIVX	*/
					SET_AC(0, 0) ;
					if (AC1 & 0x8000) //%%% (S_int) AC1 < 0 )
						{ SET_AC(0, 0xFFFF) ; }

					/*  drop through to DIVS code...  */

				case 11:	/*	DIVS	*/
					SET_CARRY(1);
					if ((S_word)(AC2) != 0) /*  catch divide by zero errors  */
					    /*  (catch hardware and divide (32768 << 16) by -1  divide overflow traps on
					     *   T'bird Athlon machines with this test - does not happen with Pentium III)
					     */
					    if ( ! ( ((S_word)(AC0) == (S_word) 0x8000) &&
						     ((S_word)(AC1) == (S_word) 0x0000) &&
						     ((S_word)(AC2) == (S_word) 0xFFFF) )
					       )
						{
						register L_int		t ;
						register L_int		t1 ;

						t   = (L_int)(L_word) (((L_word)MASK_AC16(AC0) << (L_word)16) | (L_word)MASK_AC16(AC1)) ;
						t1  = (L_int)(t / (L_int)(S_int)MASK_AC16(AC2) ) ;
						SET_AC(1, t1 & 0xFFFF) ;
						SET_AC(0, MASK_AC16( (t % (L_int)(S_int)MASK_AC16(AC2) ))) ;
						SET_CARRY(0);
						if ( ((L_int) t1 > (L_int) 077777) || ((L_int) t1 < (L_int) -0100000) )
							{ SET_CARRY(1) ; }
						}
					NEXT

				case 12:	/*	SAVE <i>	*/
					/*  this could be optimized a bit for Mapped systems  */

					FETCH(dstAC);
					src = SP ;
					dst = src + 5 + dstAC ;

					if ( (S_word) dst > SL )
						{
						RESTORE_PC;
						e_stack_over() ;
						}
					++src ;
					SETMEM( src, (S_word) AC0 );
					++src ;
					SETMEM( src, (S_word) AC1 );
					++src ;
					SETMEM( src, (S_word) AC2 );
					++src ;
					SETMEM( src, FP );
					++src ;
					SETMEM( src, (S_word) ((AC3 & 0x7FFF) | CARRY_VALUE(0x8000, 0x0000) ) );
					SET_FP( (S_word) (AC3 = src & 0x7FFF) );
					SET_SP( (S_word) ((src + dstAC) & 0x7FFF) );
					NEXT
	
				case 13:	/*	RSTR	*/
					E_POP( src )
					SET_CARRY (src & 0x8000);
					SET_PC	  (src & 0x7FFF);
					E_POP_AC( 3 )
					E_POP_AC( 2 )
					E_POP_AC( 1 )
					E_POP_AC( 0 )
					E_POP( src )
					SETMEM( PZ_StackFault, (S_word) src );
					E_POP( src )
					SET_SL( (S_word) src );
					E_POP( src )
					SET_FP( (S_word) src );
					E_POP( src )
										/*  optimizer does post-increment, clobbering	*/
					SET_SP( (S_word) src );	/*  our updated memory array value !!!		*/
					/*
					 * E_UNDERFLOW_CHECK ; --- NO underflow checking according to S/140 manual!
					 */
									/*  so use temporary location			*/
					MAP_CHECK_CHANGE
					NEXT
	
				case 14:	UNIMPLEMENTED
				case 15:
#if defined(TARGET_MV)
						/* ECLID */
					src = (mmpu_mem_size >> 7) - 1;
					if (src > 0377) src = 0377;
					SET_WAC(0, (cpu_model << 16) | ((firmware & 0xFF) << 8) | src);
					NEXT
#endif /*  TARGET_MV  */
						UNIMPLEMENTED
					}
				UNIMPLEMENTED		/*  (should never come here)  */

			case 0x7F:
	/*  $$$ sample  */

#define	OP_16_BITS( ac, op, loc )	SET_AC(ac, ((AC(ac) op loc) & 0xFFFF)) ;

				switch ( (inst >> 11) & 0x0F )
					{
#if	defined(_ORIGINAL_STUFF_)
					/*  IORI  */
				case  0: SET_AC(0, MASK_AC( AC0 | GETMEM( PC ) )) ;  INCREMENT_PC  NEXT
				case  1: SET_AC(1, MASK_AC( AC1 | GETMEM( PC ) )) ;  INCREMENT_PC  NEXT
				case  2: SET_AC(2, MASK_AC( AC2 | GETMEM( PC ) )) ;  INCREMENT_PC  NEXT
				case  3: SET_AC(3, MASK_AC( AC3 | GETMEM( PC ) )) ;  INCREMENT_PC  NEXT

					/*  XORI  */
				case  4: SET_AC(0, MASK_AC( AC0 ^ GETMEM( PC ) )) ;  INCREMENT_PC  NEXT
				case  5: SET_AC(1, MASK_AC( AC1 ^ GETMEM( PC ) )) ;  INCREMENT_PC  NEXT
				case  6: SET_AC(2, MASK_AC( AC2 ^ GETMEM( PC ) )) ;  INCREMENT_PC  NEXT
				case  7: SET_AC(3, MASK_AC( AC3 ^ GETMEM( PC ) )) ;  INCREMENT_PC  NEXT

					/*  ANDI  */
				case  8: SET_AC(0, MASK_AC( AC0 & GETMEM( PC ) )) ;  INCREMENT_PC  NEXT
				case  9: SET_AC(1, MASK_AC( AC1 & GETMEM( PC ) )) ;  INCREMENT_PC  NEXT
				case 10: SET_AC(2, MASK_AC( AC2 & GETMEM( PC ) )) ;  INCREMENT_PC  NEXT
				case 11: SET_AC(3, MASK_AC( AC3 & GETMEM( PC ) )) ;  INCREMENT_PC  NEXT

					/*  ADDI  */
				case 12: SET_AC(0, MASK_AC( AC0 + GETMEM( PC ) )) ;  INCREMENT_PC  NEXT
				case 13: SET_AC(1, MASK_AC( AC1 + GETMEM( PC ) )) ;  INCREMENT_PC  NEXT
				case 14: SET_AC(2, MASK_AC( AC2 + GETMEM( PC ) )) ;  INCREMENT_PC  NEXT
				case 15: SET_AC(3, MASK_AC( AC3 + GETMEM( PC ) )) ;  INCREMENT_PC  NEXT
#else
#if 0
					/*  IORI  */
				case  0: OP_16_BITS( 0, |, GETMEM(PC) )	INCREMENT_PC  NEXT
				case  1: OP_16_BITS( 1, |, GETMEM(PC) )	INCREMENT_PC  NEXT
				case  2: OP_16_BITS( 2, |, GETMEM(PC) )	INCREMENT_PC  NEXT
				case  3: OP_16_BITS( 3, |, GETMEM(PC) )	INCREMENT_PC  NEXT

					/*  XORI  */
				case  4: OP_16_BITS( 0, ^, GETMEM(PC) )	INCREMENT_PC  NEXT
				case  5: OP_16_BITS( 1, ^, GETMEM(PC) )	INCREMENT_PC  NEXT
				case  6: OP_16_BITS( 2, ^, GETMEM(PC) )	INCREMENT_PC  NEXT
				case  7: OP_16_BITS( 3, ^, GETMEM(PC) )	INCREMENT_PC  NEXT

					/*  ANDI  */
				case  8: OP_16_BITS( 0, &, GETMEM(PC) )	INCREMENT_PC  NEXT
				case  9: OP_16_BITS( 1, &, GETMEM(PC) )	INCREMENT_PC  NEXT
				case 10: OP_16_BITS( 2, &, GETMEM(PC) )	INCREMENT_PC  NEXT
				case 11: OP_16_BITS( 3, &, GETMEM(PC) )	INCREMENT_PC  NEXT

					/*  ADDI  */
				case 12: OP_16_BITS( 0, +, GETMEM(PC) )	INCREMENT_PC  NEXT
				case 13: OP_16_BITS( 1, +, GETMEM(PC) )	INCREMENT_PC  NEXT
				case 14: OP_16_BITS( 2, +, GETMEM(PC) )	INCREMENT_PC  NEXT
				case 15: OP_16_BITS( 3, +, GETMEM(PC) )	INCREMENT_PC  NEXT
#else
#define	OP_16I( ac, op)	{ FETCH(srcAC); SET_AC(ac, ((AC(ac) op srcAC) & 0xFFFF)) ; }

					 /*  IORI  */
				case  0: OP_16I( 0, | )  NEXT
				case  1: OP_16I( 1, | )  NEXT
				case  2: OP_16I( 2, | )  NEXT
				case  3: OP_16I( 3, | )  NEXT

					/*  XORI  */
				case  4: OP_16I( 0, ^ )  NEXT
				case  5: OP_16I( 1, ^ )  NEXT
				case  6: OP_16I( 2, ^ )  NEXT
				case  7: OP_16I( 3, ^ )  NEXT

					/*  ANDI  */
				case  8: OP_16I( 0, & )  NEXT
				case  9: OP_16I( 1, & )  NEXT
				case 10: OP_16I( 2, & )  NEXT
				case 11: OP_16I( 3, & )  NEXT

					/*  ADDI  */
				case 12: OP_16I( 0, + )  NEXT
				case 13: OP_16I( 1, + )  NEXT
				case 14: OP_16I( 2, + )  NEXT
				case 15: OP_16I( 3, + )  NEXT
#endif
#endif	/*  _ORIGINAL_STUFF_  */
					}
				UNIMPLEMENTED	/*  (should never come here)  */


#if	defined(TARGET_MV)

/*
**  Decode the MV/Eclipse instructions that map into the Eclipse instruction space.
*/
#define	acs	srcAC
#define	acd	dstAC

		case 0x01: /* XNADD */ MV_ONLY
			acs = GETMEM16(EA_DISP15(acs));
			src = AC(acd);
			dst = src + acs;
			SET_WAC(acd, SEXT(dst));
			SET_CARRY16(dst);
			SET_OVERF_ADD (MSB16, src, acs, dst);
			NEXT

		case 0x03:
		case 0x07:
		case 0x0B:
		case 0x0F:
		case 0x13:
		case 0x17:
		case 0x1B:
		case 0x1F:
		case 0x23:
		case 0x27:
		case 0x2B:
		case 0x2F:
		case 0x33:
		case 0x37:
		case 0x3B:
		case 0x3F: /* WBR   */ MV_ONLY
			acs = ((inst >> 7) & 0x00F0) + ((inst >> 6) & 0x000F);
			if (acs & 0x80) acs |= -0x80;

			SET_WPC (PC - 1 + acs);
			NEXT

		case 0x05: /* XNSUB */ MV_ONLY
			acs = GETMEM16(EA_DISP15(acs));
			src = AC(acd);
			dst = src - acs;
			SET_WAC(acd, SEXT(dst));
			SET_NCARRY16(dst);
			SET_OVERF_SUB (MSB16, src, acs, dst);
			NEXT

		case 0x09: /* XNMUL */ MV_ONLY
			acs = GETMEM16(EA_DISP15(acs));
			acs = SEXT(acs) * SEXT(AC(acd));
			SET_WAC(acd, SEXT(acs));
			if (acs < -32768 || acs > 32767) SET_OVERFLOW;
			NEXT

		case 0x0D: /* XNDIV */ MV_ONLY
			acs = GETMEM16(EA_DISP15(acs));
			if (acs == 0) { SET_OVERFLOW; NEXT }
			acs = SEXT(AC(acd)) / SEXT(acs);
			if (acs < -32768 || acs > 32767) { SET_OVERFLOW; NEXT }
			SET_WAC(acd, acs);
			NEXT

		case 0x11: /* XWADD */ MV_ONLY {
			register int result;
			acs = GETMEM32(EA_DISP15(acs));
			src = WAC(acd);
			result = src + acs;
			SET_WAC(acd, result);
			SET_FLAGS_ADD (MSB32, src, acs, result);
			} NEXT

		case 0x15: /* XWSUB */ MV_ONLY {
			register int result;
			acs = GETMEM32(EA_DISP15(acs));
			src = WAC(acd);
			result = src - acs;
			SET_WAC(acd, result);
			SET_FLAGS_SUB (MSB32, src, acs, result);
			} NEXT

		case 0x19: /* XWMUL */ MV_ONLY {
			int64 temp = SEXT64(GETMEM32(EA_DISP15(acs))) * (signed) WAC(acd);
			SET_WAC(acd, (int) temp);
			SET_OVERFLOW64(temp)
			} NEXT

		case 0x1D: /* XWDIV */  MV_ONLY {
			int64 temp = SEXT64(WAC(acd));
			acs = GETMEM32(EA_DISP15(acs));
			if (!acs) { SET_OVERFLOW; NEXT }
			temp /= acs;
			if OVERFLOW64(temp) { SET_OVERFLOW; NEXT }
			SET_WAC(acd, (int) temp);
			} NEXT

		case 0x21: /* LNADD */ MV_ONLY
			acs = GETMEM16(EA_DISP31(acs));
			src = AC(acd);
			dst = src + acs;
			SET_WAC(acd, SEXT(dst));
			SET_CARRY16(dst);
			SET_OVERF_ADD (MSB16, src, acs, dst);
			NEXT

		case 0x25: /* LNSUB */ MV_ONLY
			acs = GETMEM16(EA_DISP31(acs));
			src = AC(acd);
			dst = src - acs;
			SET_WAC(acd, SEXT(dst));
			SET_NCARRY16(dst);
			SET_OVERF_SUB (MSB16, src, acs, dst);
			NEXT

		case 0x29: /* LNMUL */ MV_ONLY
			acs = GETMEM16(EA_DISP31(acs));
			acs = SEXT(acs) * SEXT(AC(acd));
			SET_WAC(acd, SEXT(acs));
			if (acs < -32768 || acs > 32767) SET_OVERFLOW;
			NEXT

		case 0x2D: /* LNDIV */ MV_ONLY
			acs = GETMEM16(EA_DISP31(acs));
			if (acs == 0) { SET_OVERFLOW; NEXT }
			acs = SEXT(AC(acd)) / SEXT(acs);
			if (acs < -32768 || acs > 32767) { SET_OVERFLOW; NEXT }
			SET_WAC(acd, acs);
			NEXT

		case 0x31: /* LWADD */ MV_ONLY {
			register int result;
			acs = GETMEM32(EA_DISP31(acs));
			src = WAC(acd);
			result = acs + src;
			SET_WAC(acd, result);
			SET_FLAGS_ADD (MSB32, acs, src, result);
			} NEXT

		case 0x35: /* LWSUB */ MV_ONLY {
			register int result;
			acs = GETMEM32(EA_DISP31(acs));
			src = WAC(acd);
			result = src - acs;
			SET_WAC(acd, result);
			SET_FLAGS_SUB (MSB32, src, acs, result);
			} NEXT

		case 0x39: /* LWMUL */ MV_ONLY {
			int64 temp = SEXT64(GETMEM32(EA_DISP31(acs))) * (signed) WAC(acd);
			SET_WAC(acd, (int) temp);
			SET_OVERFLOW64(temp);
			} NEXT

		case 0x3D: /* LWDIV */ MV_ONLY {
			int64 temp = SEXT64(WAC(acd));
			acs = GETMEM32(EA_DISP31(acs));
			if (!acs) { SET_OVERFLOW; NEXT }
			temp /= acs;
			if OVERFLOW64(temp) { SET_OVERFLOW; NEXT }
			SET_WAC(acd, (int) temp);
			} NEXT

		case 0x41: /* XNADI */ MV_ONLY
			acd = EA_DISP15(acd);
			src = GETMEM16(acd);
			acs += 1 + src;
			SETMEM16(acd, acs);
			SET_CARRY16(acs);
			SET_OVERF_ADD_BPOS (MSB16, S_int, src, acs);
			NEXT

		case 0x45: /* XNSBI */ MV_ONLY
			acd = EA_DISP15(acd);
			src = GETMEM16(acd);
			acs = src - (acs + 1);
			SETMEM16(acd, acs);
			SET_NCARRY16(acs);
			SET_OVERF_SUB_BPOS (MSB16, S_int, src, acs);
			NEXT
			
		case 0x49: /* XNDO  */ MV_ONLY
			acd = EA_DISP15(acd);
			src = GETMEM16(acd) + 1;
			SETMEM16(acd, src);
			SET_CARRY16(src);
			src = SEXT(src);
			if (src > (signed) WAC(acs)) {
				FETCH(acd);
				acd = SEXT(acd);
				SET_WPC(lastPC + acd + 1);
			} else {
				SKIP;
			}
			SET_WAC(acs, src);
			if (src == -MSB16) SET_OVERFLOW;
			NEXT

		case 0x51: /* XWADI */ MV_ONLY
			src = GETMEM32(acd = EA_DISP15(acd));
			acs += 1 + src;
			SETMEM32(acd, acs);
			SET_FLAGS_ADD_BPOS (MSB32, L_int, src, acs);
 			NEXT

		case 0x55: /* XWSBI */ MV_ONLY {
			register int result;
			src = GETMEM32(acd = EA_DISP15(acd));
			result = src - (++acs);
			SETMEM32(acd, result);
			SET_FLAGS_SUB_BPOS (MSB32, L_int, src, result);
			} NEXT

		case 0x59: /* XWDO  */ MV_ONLY
			acd = EA_DISP15(acd);
			src = GETMEM32(acd) + 1;
			SETMEM32(acd, src);
			if (src > (signed) WAC(acs)) {
				FETCH(acd);
				acd = SEXT(acd);
				SET_WPC(lastPC + acd + 1);
			} else {
				SKIP;
			}
			SET_WAC(acs, src);
			SET_CARRY(src == 0);
			if (src == MSB32) SET_OVERFLOW;
			NEXT

		case 0x61: /* LNADI */ MV_ONLY
			acd = EA_DISP31(acd);
			src = GETMEM16(acd);
			acs += 1 + src;
			SETMEM16(acd, acs);
			SET_CARRY16(acs);
			SET_OVERF_ADD_BPOS (MSB16, S_int, src, acs);
			NEXT

		case 0x65: /* LNSBI */ MV_ONLY
			acd = EA_DISP31(acd);
			src = GETMEM16(acd);
			acs = src - (acs + 1);
			SETMEM16(acd, acs);
			SET_NCARRY16(acs);
			SET_OVERF_SUB_BPOS (MSB16, S_int, src, acs);
			NEXT

		case 0x69: /* LNDO  */ MV_ONLY
			acd = EA_DISP31(acd);
			src = GETMEM16(acd) + 1;
			SETMEM16(acd, src);
			SET_CARRY16(src);
			src = SEXT(src);
			if (src > (signed) WAC(acs)) {
				FETCH(acd);
				acd = SEXT(acd);
				SET_WPC(lastPC + acd + 1);
			} else {
				SKIP;
			}
			SET_WAC(acs, src);
			if (src == -MSB16) SET_OVERFLOW;
			NEXT

		case 0x6C: /* XOP0  */	 MV_ONLY
			FETCH(dst);
			E_PUSH( AC0 )
			src = PMEM_READ_Z( 040 ) ;
			srcAC = src + srcAC ;
			dstAC = src + dstAC ;
			E_PUSH( AC1 )
			E_PUSH( AC2 )
			E_PUSH( AC3 )
			E_PUSH( (PC & 0x7FFF) | CARRY_VALUE(0x8000, 0x0000) )
			SET_AC(2, srcAC & 0x7FFF) ;
			SET_AC(3, dstAC & 0x7FFF) ;

			src = PMEM_READ_Z( 044 ) ;
			src = MASK_AC( src + (dst & 037) ) ;
			src = GETMEM( src /* masking not needed due to mapper design */ ) ;
			FOLLOW_INDIRECT_BIT( src )

			/*  what about TRAP or or other problem?  */

			SET_PC(src & mem_mask) ;
			E_OVERFLOW_CHECK
			NEXT

		case 0x71: /* LWADI */ MV_ONLY
			acd = EA_DISP31(acd);
			src = GETMEM32(acd);
			acs += 1 + src;
			SETMEM32(acd, acs);
			SET_FLAGS_ADD_BPOS (MSB32, L_int, src, acs);
			NEXT

		case 0x75: /* LWSBI */ MV_ONLY {
			register int result;
			src = GETMEM32(acd = EA_DISP31(acd));
			result = src - (++acs);
			SETMEM32(acd, result);
			SET_FLAGS_SUB_BPOS (MSB32, L_int, src, result);
			} NEXT

		case 0x79: /* LWDO  */ MV_ONLY
			acd = EA_DISP31(acd);
			src = GETMEM32(acd) + 1;
			SETMEM32(acd, src);
			if (src > (signed) WAC(acs)) {
				FETCH(acd);
				acd = SEXT(acd);
				SET_WPC(lastPC + acd + 1);
			} else {
				SKIP;
			}
			SET_WAC(acs, src);
			SET_CARRY(src == 0);
			if (src == MSB32) SET_OVERFLOW;
			NEXT

#endif	/*  TARGET_MV  */
				/*--------------------------------------*/
				/*  possibly XOP or XOP1 instruction	*/
				/*--------------------------------------*/

			unimplemented_instruction:
			default:	// inst pc
#if defined(TARGET_MV)
				if (CPU_IS_ANY_MV) {
					unsigned handler;
					if (cpu_traceUnimp) {
//%%%						S_word opcodes[4];
//%%%						int count = dism_load_opcodes (opcodes, lastPC, 4);
//%%%						printf ("\nUnimplemented instruction [%6o:%s] @ %0o", opcodes[0],
//%%%							dissemble( opcodes, count, lastPC, WAC(2), WAC(3) ),
//%%%							lastPC);
					}
/*
**  The MV has an undocumented unimplemented instruction trap (UIT) facility.
**
**  Since no documentation for this facility could be found, what follows is
**  supposition based on the behavior of diagnostic programs.
**
**  If the UIT facility is not enabled, an unimplemented instruction generates a protection fault 15.
**  This is serviced in ring 0.
**
**  The UIT facility is enabled by setting location 15(8) (PZ_UIT) to a non-zero value.  This is
**  the address of the UIT dispatch table.  It appears that the MSB of the location must be set
**  to indicate that the location contains a valid value.  This is not part of the address.
**
**  Note that the UIT handler is ring specific and is handled in the current ring.
**
**  PZ_UIT points to a five double word table.  Each entry in this table contains the 32 bit
**  address of the handler for a class of UITs (UIT0, UIT1, UIT2, UIT3, UIT4).  Again, it
**  appears that the MSB of the address must be set to indicate that the entry is valid.
**  This is not an indirection bit and is not part of the address.
**
**  Unimplemented opcodes are classified as UIT0, UIT1, UIT2, UIT3, or UIT4 by these rules:
**
**	8719(16) is UIT2. These are the Wide Decimal instructions.
**
**	8709(16) is UIT3. This is the Wide AP (Array Processor?)
**
**	A719(16) is UIT4. These are the WCS/WXOP1 instructions. (???)
**
**	The Eclipse XOP and XOP1 instructions are UIT0.
**
**	All other Eclipse instructions xxx8(16) are UIT1.
**
**	All other MV instructions xxx9(16) are UIT0.
**
**	NOTE that UIT2, UIT3, and UIT4 are double word instructions and that instruction
**	fetch will have incremented the PC before we get here.
**
**	UIT0 - MV
**	UIT1 - Eclipse
**	UIT2 - Wide Decimal
**	UIT3 - CIS/WAP
**	UIT4 - SIS/WCS/WXOP1
*/
					handler = GETMEM16(PZ_REF(PZ_UIT));
					if (handler & MSB16) {
						unsigned UIT;
						     if (inst == 0x8709)	    UIT = 3;
						else if (inst == 0x8719)	    UIT = 2;
						else if (inst == 0xA719)	    UIT = 4;
						else if ((inst & 0x803F) == 0x8018) UIT = 0;
						else if ((inst & 0x843F) == 0x8038) UIT = 0;
						else if ((inst & 0x000F) == 0x0008) UIT = 1;
						else				    UIT = 0;

						handler &= ~MSB16;
						handler += UIT*2;
						handler = GETMEM32 (EA_CURRENT_RING | handler);
						if (handler & MSB32) {
							MVREG32 newSP;
							if (cpu_traceUnimp)
								printf (" - UIT%d handler\n", UIT);
							newSP = PUSH_BLOCK (WSP, PC, 0);
							switch (UIT) {
							case 0:
							case 1:
								SET_AC (0, inst); break;
							case 2:
							case 3:
							case 4:
								SET_AC (0, src); break;
							}
							SET_WPC (handler);
							SET_WSP(newSP);
							CHECK_WIDE_STACK_OVERFLOW_FAULT;
							NEXT
						}
					}
					if (cpu_traceUnimp) printf ("\n");
					PROTECTION_FAULT (015, 0);
				}
#endif  /* TARGET_MV */

				if ( (inst & 0x803F) == 0x8018 )
					{
					/*  XOP instruction!  */

					E_PUSH( AC0 )
					src = PMEM_READ_Z( 040 ) ;
					srcAC = src + srcAC ;
					dstAC = src + dstAC ;
					E_PUSH( AC1 )
					E_PUSH( AC2 )
					E_PUSH( AC3 )
					E_PUSH( (PC & 0x7FFF) | CARRY_VALUE(0x8000, 0x0000) )
					SET_AC(2, srcAC & 0x7FFF) ;
					SET_AC(3, dstAC & 0x7FFF) ;

					src = PMEM_READ_Z( 044 ) ;
					src = MASK_AC( src + ((inst >> 6) & 0x001F) ) ;
					src = GETMEM( src /* masking not needed due to mapper design */ ) ;
					FOLLOW_INDIRECT_BIT( src )

					/*  what about TRAP or or other problem?  */

					SET_PC(src & mem_mask) ;
					E_OVERFLOW_CHECK
					NEXT
					}

				if ( (inst & 0x843F) == 0x8038 )
					{
#if	defined(_NOT_FOR_MV_)
					if ( wcs_xop1() )
						{
						NEXT	/*  WCS instruction was handled(!)  */
						}
#endif	/*  _NOT_FOR_MV_  */
					/*  Nasty XOP1 instruction (!)  */

					E_PUSH( AC0 )
					src = PMEM_READ_Z( 040 ) ;
					srcAC = src + srcAC ;
					dstAC = src + dstAC ;
					E_PUSH( AC1 )
					E_PUSH( AC2 )
					E_PUSH( AC3 )
					E_PUSH( (PC & 0x7FFF) | CARRY_VALUE(0x8000, 0x0000) )
					SET_AC(2, srcAC & 0x7FFF) ;
					SET_AC(3, dstAC & 0x7FFF) ;

					src = PMEM_READ_Z( 044 ) + 32 ;
					src = MASK_AC( src + ((inst >> 6) & 0x001F) ) ;
					src = GETMEM( src /* masking not needed due to mapper design */ ) ;
					FOLLOW_INDIRECT_BIT( src )

					/*  what about TRAP or or other problem?  */

					SET_PC(src & mem_mask) ;
					E_OVERFLOW_CHECK
					NEXT
					}


				/*--------------------------------------*/
				/*  unimplemented instruction...	*/

			/* $$$
			 * eclipse_unimplemented:
			 */
				if (cpu_traceUnimp && !CPU_IS_ANY_MV)
					{
					fprintf( EMULATE_FP, "\n < unimplemented Eclipse instruction at %05o: %06o [0x%02x]> \n",
							(unsigned) ((PC - 1) & mem_mask), (unsigned) inst, (unsigned) ((inst >> 4) & 0x7F) ) ;
					fflush( EMULATE_FP ) ;
					}

				if ( CPU_IS_ECLIPSE_S120 )
					{
					/*  either NO-OP or mapped trap emulation  */

					if (MMPU_PMAP_ENABLED)
					    if (PMEM_READ_Z(011) != 0)
						{
						E_PUSH( AC0 )
						E_PUSH( AC1 )
						E_PUSH( AC2 )
						E_PUSH( AC3 )
						E_PUSH( (lastPC & 0x7FFF) | CARRY_VALUE(0x8000, 0x0000) )
						SET_PC(/* INT_INDIRECT */ indirect( 011 )) ;
						/*  check for map error also?  */
						E_OVERFLOW_CHECK ;
						if (cpu_trace)
							{
							printf( "\r\n<<< emulator trap handler:  pc = %06o,  inst = %06o >>> \r\n", (unsigned) PC, (unsigned) inst ) ;
							}
						}
					}
				NEXT
				}
			NEXT	/*  (should never come here)  */

				/*--------------------------------------*/
				/*  stack underflow handling...		*/
		e_stack_under :
				SET_SP( SL );
				e_stack_over();


				/*--------------------------------------*/
		fpu_fault :	/*  FPU fault handling...		*/
				/*  push return block onto stack	*/

				FPU_FaultPending = FALSE;

				SETUP_FIP(FLOAT);
#if defined(TARGET_MV)
				src = PZ16Vector(PZ_FPfault);
				if (CPU_IS_ANY_MV && IS_MV_INSTRUCTION(GETMEM(src))) {
					MVREG32 newSP;

					EMULATE_TRACE_FAULT("FP32",FPSR.status)
					newSP = PUSH_BLOCK(WSP, PC,0);
					FPU_CLEAR_BITS( EFPU_TE )	/*  clear FPU's TE flag  */
					SET_PSR(0);
					uSET_WPC(src);
					fpu_tmp_pc = lastPC;
					SET_WSP(newSP);
					CHECK_WIDE_STACK_OVERFLOW_FAULT;
				} else
#endif  /*  TARGET_MV  */
				{
					EMULATE_TRACE_FAULT("FP16",FPSR.status)

					if ( CPU_IS_ECLIPSE_S120 || CPU_IS_ANY_MV )
						{
						fpu_tmp_pc = PC ;
						}
					FPU_CLEAR_BITS( EFPU_TE )	/*  clear FPU's TE flag  */
					E_PUSH( AC0 )
					E_PUSH( AC1 )
					E_PUSH( AC2 )
					E_PUSH( AC3 )
					/* ('fpu_tmp_pc' = last FPU instruction encountered) */  
#if 0
if ( fpu_tmp_pc & 0x0FFF0000 )
	{
	printf( "\n CPU.C warning: fpu_fault pushing narrow PC with high bits set [0x%08x] \n", fpu_tmp_pc ) ;
	}
#endif
					E_PUSH( fpu_tmp_pc | CARRY_VALUE(0x8000, 0x0000) )
					SET_PC(ext_indirect( 045 )) ;
					E_OVERFLOW_CHECK
				}
				END_FIP
				NEXT


/*  $$$  */

#ifdef TARGET_MV

		/*------------------------------------------------------*/
		/*			 MV instruction			*/
		/*------------------------------------------------------*/

	mv_instruction:

			/* at this point we assume:
			 *
			 * 'src'	= source acc value
			 * 'srcAC'	= source acc # [(inst >> 13) & 3]
			 * 'dst'	= dest acc value
			 * 'dstAC'	= dest acc # [(inst >> 11) & 3]
			 */

			/*  $$$ decoded from ALU lower 6 bits...
				case 9:
				case 25:
				case 41:
				case 57:
			 */
/*
**  Decode the MV/Eclipse instructions.
**
**  NOTE: The following logic is designed so that any undecoded
**        codes fall through to an UNIMPLEMENTED handler.  They do
**        not need to be explicitly handled.
*/

#define	X_LOAD_FPAC_SP( x )	{ \
				src = EA_DISP15( srcAC ) ; \
				fpu_load_sp( & x, src ) ; \
				}

#define	X_LOAD_FPAC_DP( x )	{ \
				src = EA_DISP15( srcAC ) ; \
				fpu_load_dp( & x, src ) ; \
				}

#define	L_LOAD_FPAC_SP( x )	{ \
				src = EA_DISP31( srcAC ) ; \
				fpu_load_sp( & x, src ) ; \
				}

#define	L_LOAD_FPAC_DP( x )	{ \
				src = EA_DISP31( srcAC ) ; \
				fpu_load_dp( & x, src ) ; \
				}

	switch ((inst >> 4) & 0x7F) {

		case 0x00: /* XFAMS */
			EFPU_PRE_CHECK
			X_LOAD_FPAC_SP( fpu_tmp )
			EFPU_ADD_SP( fpu_tmp, EFPACS(dstAC) )
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			NEXT

		case 0x01: /* XFAMD */
			EFPU_PRE_CHECK
			X_LOAD_FPAC_DP( fpu_tmp )
			EFPU_ADD_DP( fpu_tmp, EFPACS(dstAC) )
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			NEXT

		case 0x02: /* XFMMS */
			EFPU_PRE_CHECK
			X_LOAD_FPAC_SP( fpu_tmp )
			EFPU_MUL_SP( fpu_tmp, EFPACS(dstAC) )
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			NEXT

		case 0x03: /* XFMMD */
			EFPU_PRE_CHECK
			X_LOAD_FPAC_DP( fpu_tmp )
			EFPU_MUL_DP( fpu_tmp, EFPACS(dstAC) )
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			NEXT

		case 0x04: /* NADD  */
			acs = AC(acs);
			src = AC(acd);
			dst = acs + src;
			SET_WAC(acd, SEXT(dst));
			SET_CARRY16(dst);
			SET_OVERF_ADD (MSB16, acs, src, dst);
			NEXT

		case 0x05: /* NSUB  */
			acs = AC(acs);
			src = AC(acd);
			dst = src - acs;
			SET_WAC(acd, SEXT(dst));
			SET_NCARRY16(dst);
			SET_OVERF_SUB (MSB16, src, acs, dst);
			NEXT

		case 0x06: /* NMUL  */
			acs = AC(acs);
			acs = SEXT(acs) * SEXT(AC(acd));
			SET_WAC(acd, SEXT(acs));
			if (acs < -32768 || acs > 32767) SET_OVERFLOW;
			NEXT

		case 0x07: /* NDIV  */
			acs = AC(acs);
			if (acs == 0) { SET_OVERFLOW; NEXT }
			acs = SEXT(AC(acd)) / SEXT(acs);
			if (acs < -32768 || acs > 32767) { SET_OVERFLOW; NEXT }
			SET_WAC(acd, acs);
			NEXT

		case 0x08: /* WPOP  */ {
			register MVREG32 sp = WSP;
/*
**  This hack ensures that we pop at least one register.
*/
			acs += (1+4);

			while (acs != acd) {
				acs = (acs-1) & 3;
				SET_WAC(acs, GETMEM32(sp));
				sp -= 2;
			}

			SET_WSP(sp);

			CHECK_WIDE_STACK_UNDERFLOW;
			} NEXT;

		case 0x09: /* WUSGE */
			WIDE_USKIP(>=)
			NEXT

		case 0x0A: /* WUSGT */
			WIDE_USKIP(>)
			NEXT

		case 0x0B: /* WSEQ  */
			WIDE_SKIP(==)
			NEXT

		case 0x0C: /* LFAMS */
			EFPU_PRE_CHECK
			L_LOAD_FPAC_SP( fpu_tmp )
			EFPU_ADD_SP( fpu_tmp, EFPACS(dstAC) )
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			NEXT

		case 0x0D: /* LFAMD */
			EFPU_PRE_CHECK
			L_LOAD_FPAC_DP( fpu_tmp )
			EFPU_ADD_DP( fpu_tmp, EFPACS(dstAC) )
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			NEXT

		case 0x0E: /* LFSMS */
			EFPU_PRE_CHECK
			L_LOAD_FPAC_SP( fpu_tmp )
			EFPU_SUB_SP( fpu_tmp, EFPACS(dstAC) )
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			NEXT

		case 0x0F: /* LFSMD */
			EFPU_PRE_CHECK
			L_LOAD_FPAC_DP( fpu_tmp )
			EFPU_SUB_DP( fpu_tmp, EFPACS(dstAC) )
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			NEXT

		case 0x10: /* XFSMS */
			EFPU_PRE_CHECK
			X_LOAD_FPAC_SP(fpu_tmp);
			EFPU_SUB_SP( fpu_tmp, EFPACS(dstAC) )
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			NEXT

		case 0x11: /* XFSMD */
			EFPU_PRE_CHECK
			X_LOAD_FPAC_DP( fpu_tmp )
			EFPU_SUB_DP( fpu_tmp, EFPACS(dstAC) )
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			NEXT

		case 0x12: /* XFDMS */
			EFPU_PRE_CHECK
			X_LOAD_FPAC_SP( fpu_tmp )
//			EFPU_DIV_SP( EFPACS(dstAC), fpu_tmp )
//			FPU_REG_STATUS( EFPACS(dstAC) )
			if (fpu_div_sp( &EFPACS(dstAC), &fpu_tmp ) != 2)
				{
				FPU_REG_STATUS( EFPACS(dstAC) )
				}
			EFPU_POST_CHECK
			NEXT

		case 0x13: /* XFDMD */
			EFPU_PRE_CHECK
			X_LOAD_FPAC_DP( fpu_tmp )
//			EFPU_DIV_DP( EFPACS(dstAC), fpu_tmp  )
//			FPU_REG_STATUS( EFPACS(dstAC) )
			if (fpu_div_dp( &EFPACS(dstAC), &fpu_tmp ) != 2)
				{
				FPU_REG_STATUS( EFPACS(dstAC) )
				}
			EFPU_POST_CHECK
			NEXT

		case 0x14: /* WADD  */ {
			register int result;
			result = src = WAC(acd);
			result += (acs = WAC(acs));
			SET_WAC(acd, result);
			SET_FLAGS_ADD (MSB32, src, acs, result);
			} NEXT

		case 0x15: /* WSUB  */ {
			register int result;
			acs = WAC(acs);
			src = WAC(acd);
			result = src - acs;
			SET_WAC(acd, result);
			SET_FLAGS_SUB (MSB32, src, acs, result);
			} NEXT

		case 0x16: /* WMUL  */ {
			int64 temp = SEXT64(WAC(acs)) * (signed) WAC(acd);
			SET_WAC(acd, (int) temp);
			SET_OVERFLOW64(temp)
			} NEXT

		case 0x17: /* WDIV  */ {
			int64 temp = SEXT64(WAC(acd));
			acs = WAC(acs);
			if (!acs) { SET_OVERFLOW; NEXT }
			temp /= acs;
			if OVERFLOW64(temp) { SET_OVERFLOW; NEXT }
			SET_WAC(acd, (int) temp);
			} NEXT

		case 0x18: /* WSNE  */
			WIDE_SKIP(!=)
			NEXT

		case 0x19: /* WSGE  */
			WIDE_SKIP(>=)
			NEXT

		case 0x1A: /* WSLE  */
			WIDE_SKIP(<=)
			NEXT

		case 0x1B: /* WSGT  */
			WIDE_SKIP(>)
			NEXT

		case 0x1C: /* LFMMS */
			EFPU_PRE_CHECK
			L_LOAD_FPAC_SP( fpu_tmp )
			EFPU_MUL_SP( fpu_tmp, EFPACS(dstAC) )
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			NEXT

		case 0x1D: /* LFMMD */
			EFPU_PRE_CHECK
			L_LOAD_FPAC_DP( fpu_tmp )
			EFPU_MUL_DP( fpu_tmp, EFPACS(dstAC) )
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			NEXT

		case 0x1E: /* LFDMS */
			EFPU_PRE_CHECK
			L_LOAD_FPAC_SP( fpu_tmp )
//			EFPU_DIV_SP( EFPACS(dstAC), fpu_tmp )
//			FPU_REG_STATUS( EFPACS(dstAC) )
			if (fpu_div_sp( &EFPACS(dstAC), &fpu_tmp ) != 2)
				{
				FPU_REG_STATUS( EFPACS(dstAC) )
				}
			EFPU_POST_CHECK
			NEXT

		case 0x1F: /* LFDMD */
			EFPU_PRE_CHECK
			L_LOAD_FPAC_DP( fpu_tmp )
//			EFPU_DIV_DP( EFPACS(dstAC), fpu_tmp  )
//			FPU_REG_STATUS( EFPACS(dstAC) )
			if (fpu_div_dp( &EFPACS(dstAC), &fpu_tmp ) != 2)
				{
				FPU_REG_STATUS( EFPACS(dstAC) )
				}
			EFPU_POST_CHECK
			NEXT

		case 0x20: /* XFLDS */
			EFPU_PRE_CHECK
			X_LOAD_FPAC_SP(EFPACS(acd));
			FPU_REG_STATUS( EFPACS(acd) )
			EFPU_POST_CHECK
			NEXT

		case 0x21: /* XFLDD */
			EFPU_PRE_CHECK
			X_LOAD_FPAC_DP(EFPACS(acd));
			FPU_REG_STATUS( EFPACS(acd) )
			EFPU_POST_CHECK
			NEXT

		case 0x22: /* XFSTS */
			EFPU_PRE_CHECK
			SETMEM32(EA_DISP15(acs),EFPACS(acd).dg_hi);
			EFPU_POST_CHECK
			NEXT

		case 0x23: /* XFSTD */
			EFPU_PRE_CHECK
			src = EA_DISP15(acs);
			SETMEM32(src+0, EFPACS(acd).dg_hi);
			SETMEM32(src+2, EFPACS(acd).dg_lo);
			EFPU_POST_CHECK
			NEXT

		case 0x24: /* WADC  */ {
			register int result;
			src = WAC(acd);
			acs = ~WAC(acs);
			result = acs + src;
			SET_WAC(acd, result);
			SET_FLAGS_ADD (MSB32, acs, src, result);
			} NEXT

		case 0x25: /* WINC  */
			src = WAC(acs) + 1;
			SET_CARRY(src == 0);
			SET_WAC(acd, src);
			if (src == MSB32) SET_OVERFLOW;
			NEXT

		case 0x26: /* WNEG  */
			SET_WAC(acd, src = -(signed) WAC(acs));
			SET_CARRY(src == 0);
			if (src == MSB32) SET_OVERFLOW;
			NEXT


		case 0x27: /* WASH  */
			acs = (int) (signed char) WAC(acs);
			src = WAC(acd);
			dst = 0;
			if (acs == 0) NEXT;
			if (acs > 0)
				{	/* left shift */
				if (acs < 32)
					{
					const register int mask = -1 << (31-acs);
					if ((src & mask) != 0 && (src & mask) != mask)
						{   /*  OVERFLOW  */
						src = ((src << acs) & ~MSB32) | (src & MSB32);
						dst = 1;
						}
					else
						{
						src <<= acs ;
						}
					}
				else
					{
					if (src)
						dst = 1;
					src = (src < 0) ? MSB32 : 0;
					}
				}
			else
				{	/* right shift */
				if (acs > -32)
					{
					const register int round = (src >> -(acs+1)) & 1 ;
//%%%					(signed) src >>= -acs ;
					src = src >> (-acs) ;
					if (src < 0)
						src += round;
					}
				else
					{
					src = 0;
					}
				}
			SET_WAC(acd, src);
			if (dst)
				SET_OVERFLOW;
			NEXT

		case 0x28: /* WSLT  */
			WIDE_SKIP(<)
			NEXT

#define WBIT_ADDRESS {							\
	acs = (acs == acd) ? EA_CURRENT_RING : EA_INDIRECT(WAC(acs));	\
	acd = WAC(acd); 						\
	acs += ((unsigned)acd) >> 4;					\
	acd = (1 << (15-(acd & 0x0F))); }

		case 0x29: /* WBTO  */
			WBIT_ADDRESS
			SETMEM16(acs, GETMEM16(acs) | acd);
			NEXT

		case 0x2A: /* WBTZ  */
			WBIT_ADDRESS
			SETMEM16(acs, GETMEM16(acs) & ~acd);
			NEXT

		case 0x2B: /* WSZB  */
			WBIT_ADDRESS
			if (!(GETMEM16(acs) & acd)) SKIP;
			NEXT

		case 0x2C: /* LFLDS */
			EFPU_PRE_CHECK
			src = GETMEM32(EA_DISP31(acs));
			EFPACS(acd).dg_hi = src;
			EFPACS(acd).dg_lo = 0;
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			NEXT

		case 0x2D: /* LFLDD */ {
			FPU_reg temp;	/* use a temporary to resolve any protection violations */

			EFPU_PRE_CHECK
			src = EA_DISP31(acs);
			temp.dg_hi = GETMEM32(src+0);
			temp.dg_lo = GETMEM32(src+2);
			EFPACS(acd) = temp;
			FPU_REG_STATUS( EFPACS(dstAC) )
			EFPU_POST_CHECK
			} NEXT

		case 0x2E: /* LFSTS */
			EFPU_PRE_CHECK
			SETMEM32(EA_DISP31(acs),EFPACS(acd).dg_hi);
			EFPU_POST_CHECK
			NEXT

		case 0x2F: /* LFSTD */
			EFPU_PRE_CHECK
			src = EA_DISP31(acs);
			SETMEM32(src+0, EFPACS(acd).dg_hi);
			SETMEM32(src+2, EFPACS(acd).dg_lo);
			EFPU_POST_CHECK
			NEXT

		case 0x30: /* XWLDA */
			SET_WAC(acd, GETMEM32(EA_DISP15(acs)));
			NEXT

		case 0x31: /* XWSTA */
			SETMEM32(EA_DISP15(acs), WAC(acd));
			NEXT

		case 0x32: /* XNLDA */
			SET_WAC(acd, SEXT(GETMEM16(EA_DISP15(acs))));
			NEXT;

		case 0x33: /* XNSTA */
			SETMEM16(EA_DISP15(acs), AC(acd));
			NEXT

		case 0x34: /* SEX   */
			SET_WAC (acd, SEXT(AC(acs)));
			NEXT

		case 0x35: /* ZEX   */
			SET_WAC(acd, AC(acs) & LW_MASK);
			NEXT

		case 0x36: /* WXCH  */
			src = WAC(acs);
			SET_WAC(acs, WAC(acd));
			SET_WAC(acd, src);
			NEXT

		case 0x37: /* WMOV  */
			SET_WAC(acd, WAC(acs));
			NEXT

		case 0x38: /* WSNB  */
			WBIT_ADDRESS
			if (GETMEM16(acs) & acd) SKIP;
			NEXT

		case 0x39: /* WSZBO */
			WBIT_ADDRESS
			PROBE_MODIFY(acs, 1);
			src = GETMEM16(acs);
			if (!(src & acd)) {
				SETMEM16(acs, src | acd);
				SKIP;
			}
			NEXT

		case 0x3A: /* WLOB  */ {
			register unsigned int mask;
			acs = WAC(acs);
			src = 0;
			for (mask = MSB32; mask; mask >>= 1, src++)
				if (acs & mask) break;
			SET_WAC(acd, WAC(acd) + src);
			} NEXT

		case 0x3B: /* WLRB  */ {
			register unsigned int mask;
			for (mask = MSB32, src = WAC(acs), dst = 0; mask; mask >>= 1, dst++)
				if (src & mask) {
					SET_WAC(acs, src^mask);
					break;
				}
			if (acs != acd) SET_WAC(acd, WAC(acd) + dst);
			} NEXT

		case 0x3C: /* LNLDA */
			SET_WAC(acd, SEXT(GETMEM16(EA_DISP31(acs))));
			NEXT;

		case 0x3D: /* LNSTA */
			SETMEM16(EA_DISP31(acs), AC(acd));
			NEXT

		case 0x3E: /* LLEF  */
			EA_NON_MEMORY
			SET_WAC(acd, EA_DISP31(acs));
			NEXT

		case 0x3F: /* LWLDA */
			SET_WAC(acd, GETMEM32(EA_DISP31(acs)));
			NEXT

		case 0x40: /* XLEF  */
			EA_NON_MEMORY
			SET_WAC(acd, EA_DISP15(acs));
			NEXT

		case 0x41: /* XLDB  */
			src = GETBYTE32(EA_DISP16(acs));
			SET_WAC(acd, src);
			NEXT

		case 0x42: /* XSTB  */
			acs = EA_DISP16(acs);
			SETBYTE32(acs, AC(acd) & 0xFF);
			NEXT

		case 0x43: /* XLEFB */
			SET_WAC(acd, EA_DISP16(acs));
			NEXT

		case 0x44: /* WAND  */
			SET_WAC(acd, WAC(acd) & WAC(acs));
			NEXT

		case 0x45: /* WCOM  */
			SET_WAC(acd, ~WAC(acs));
			NEXT

		case 0x46: /* WIOR  */
			SET_WAC(acd, WAC(acs) | WAC(acd));
			NEXT

		case 0x47: /* WXOR  */
			SET_WAC(acd, WAC(acs) ^ WAC(acd));
			NEXT

		case 0x48: /* WCOB  */ {
			register unsigned int mask;
			acs = WAC(acs);
			src = 0;
			for (mask = MSB32; mask; mask >>= 1)
				if (acs & mask) src++;
			SET_WAC(acd, WAC(acd) + src);
			} NEXT

		case 0x49: /* WFFAD */
			{
			L_word	tmp ;

			EFPU_PRE_CHECK	/*  (needed?)  */
			EFPU_LFIX( &EFPACS( acd ), &tmp )
			SET_WAC(acs, tmp);
			EFPU_POST_CHECK
			NEXT
			}


		case 0x4A: /* WFLAD */
			EFPU_PRE_CHECK
			EFPACS(acd).dg_hi = (L_word) WAC(acs) ;
			EFPU_FLOAT( EFPACS(acd) )
			FPU_REG_STATUS( EFPACS(acd) )
			EFPU_POST_CHECK
			NEXT

		case 0x4B: /* WADI  */
			src = WAC(acd);
			acs += 1 + src;
			SET_WAC(acd, acs);
			SET_FLAGS_ADD_BPOS (MSB32, L_int, src, acs);
			NEXT

		case 0x4C: /* LLDB  */
			acs = EA_DISP32(acs);
			src = GETBYTE32(acs);
			SET_WAC(acd, src);
			NEXT

		case 0x4D: /* LSTB  */
			acs = EA_DISP32(acs);
			SETBYTE32(acs, AC(acd) & 0xFF);
			NEXT

		case 0x4E: /* LLEFB */
			SET_WAC(acd, EA_DISP32(acs));
			NEXT

		case 0x4F: /* LWSTA */
			SETMEM32(EA_DISP31(acs), WAC(acd));
			NEXT

		case 0x50: /* NNEG  */ {
			register S_int value;
			value = -(S_int) AC(acs);
			SET_WAC(acd, SEXT(value));
			SET_CARRY(value == 0);
			if (value == -MSB16) SET_OVERFLOW;
			} NEXT

		case 0x51: /* LDSP  */ {
			int L,H;
			unsigned vec;
			src = WAC(acd);
			dst = EA_DISP31(acs);
			L = GETMEM32(dst-4);
			H = GETMEM32(dst-2);

			if (L <= src && src <= H) {
				vec = dst+(src*2)-(L*2);
				dst = GETMEM32(vec);
				if (dst != -1) {
					SET_WPC(vec+dst);
				}
			}
			} NEXT

		case 0x52: /* WLDB  */
			src = GETBYTE32(WAC(acs));
			SET_WAC(acd, src);
			NEXT

		case 0x53: /* WSTB  */
			SETBYTE32(WAC(acs), WAC(acd) & 0xFF);
			NEXT

		case 0x54: /* WANC  */
			SET_WAC(acd, WAC(acd) & ~WAC(acs));
			NEXT

		case 0x55: /* WLSH  */
			acs = (signed char) WAC(acs);
			SET_WAC(acd, (acs > 0) ?
				(acs >  31) ? 0 : ((unsigned int)(WAC(acd)) <<  acs) :
				(acs < -31) ? 0 : ((unsigned int)(WAC(acd)) >> -acs));
			NEXT

		case 0x56: /* WCLM  */ {
			register int L,H;

			if (acs == acd) {
				FETCH32(L);
				FETCH32(H);
			} else {
				acd = WAC(acd);
				L = GETMEM32(acd);
				H = GETMEM32(acd+2);
			}
			acs = (signed) WAC(acs);
			if (L <= acs && acs <= H) SKIP;
			} NEXT

		case 0x57: /* WPSH  */
		    WPUSH_BEGIN(WAC(acs))

		    while (acs != acd) {
			acs = (acs+1) & 3;
			newSP += 2;
			SETMEM32(newSP, WAC(acs));
		    }

		    WPUSH_END
		    NEXT

		case 0x58: /* WSBI  */
			src = WAC(acd);
			acs = src - (acs + 1);
			SET_WAC(acd, acs);
			SET_FLAGS_SUB_BPOS (MSB32, L_int, src, acs);
			NEXT

		case 0x59: /* NADI  */
			src = AC(acd);
			acs += 1 + src;
			SET_WAC(acd, SEXT(acs));
			SET_CARRY16(acs);
			SET_OVERF_ADD_BPOS (MSB16, S_int, src, acs);
			NEXT

		case 0x5A: /* NSBI  */
			src = AC(acd);
			acs = src - (acs + 1);
			SET_WAC(acd, SEXT(acs));
			SET_NCARRY16(acs);
			SET_OVERF_SUB_BPOS (MSB16, S_int, src, acs);
			NEXT

		case 0x5B: /* WLSI  */
			SET_WAC(acd, WAC(acd) << (acs+1));
			NEXT

		case 0x5D: /* PIO   */
			/*
			**  PRTRST  (PIO 0,0)
			**
			**  First, get the basic opcode.
			**  Then merge the device code and flags.
			**  Then merge the affected register.
			*/
			{
			int32		ioc_num;

			inst = 060000 | (AC(acs) & 03777) | (inst & 0014000) ;
			CPU.flags |= CPU_FLAG_PIO;

#if 1 //%%%
			if (cpu_traceIOC)
				{ printf ("  PIO %d, %06o \n", ioc_num, inst ) ; }
#endif
			if ((AC(acs) & 03777) == 0)
				{
				//%%% PRTRST
				//%%%
				//%%% ignored on single-I/O channel system

				NEXT
				}

			//%%% check for multiple-IOC supported systems
			//%%% to see if more sophisticated handling required
			//%%% (we only support one (1) IOC in this version)
			//%%%
			//%%%
			//%%% if (IOC_count != 1)		/* multiple IOCs supported? */
			//%%%  if (ioc_num != 0)		/* IOC # != 0 */
			//%%%    if (inst & 0x0400)		/* instruction B20 == 0? */
			//%%%	{
			//%%%	ioc_num = ioc_num ;	/* handle IOC instruction */
			//%%%	}			/* (debug/test here) */

			if (CPU_secretDUARTfix)
				{
				// compensate for AOS/VS [7.73] DUART problem...
				// (device code 001 used instead of 034 when
				//  sending output to DUART port B THRB register)
				if ((inst & 077) == 001)
					{ inst = (inst & 0177700) | (034) ; }
				}

			/*
			**  Now dispatch the I/O instructions.
			**
			**  NOTE: For now, we ignore the IOC number.
			*/
//%%%			EMULATE_TRACE_CPU
//%%% 
//%%%			RECORD_HISTORY
			}
			goto PIO_entry;

		case 0x5E: /* CIO   */
			if (CPU.ATU.enabled && (! CPU.currentSBR->IO))
				{ PROTECTION_FAULT (012, 0) ; }
			src = AC(acs);
			if (src & 0x8000) {
				IOC_Write (src, AC(acd));
			} else {
				SET_AC(acd, IOC_Read(src));
			}
			NEXT

		case 0x5F: /* CIOI  */
			if (CPU.ATU.enabled && (! CPU.currentSBR->IO))
				{ PROTECTION_FAULT (012, 0) ; }
			FETCH(src);
			if (acs != acd)
				{ src |= AC(acs); }
			if (src & 0x8000) {
				IOC_Write (src, AC(acd));
			} else {
				SET_AC(acd, IOC_Read(src));
			}
			NEXT

		case 0x60:
			switch (acs) {
				case 0: /* XCALL */
					EA_NON_MEMORY
					EA = EA_DISP15(acd);
					goto xCALL;

				case 1: /* XNDSZ */
					src = GETMEM16(acd = EA_DISP15(acd)) - 1;
					SETMEM16(acd, src);
					if (!src) SKIP;
					NEXT

				case 2: /* XJMP  */
					SET_WPC(EA_DISP15(acd));
					NEXT;

				case 3: /* NSALA */
					FETCH (src);
					if (!(src & ~AC(acd))) SKIP;
					NEXT
			}
			UNIMPLEMENTED

		case 0x61:
			switch (acs) {
				case 0: /* XPSHJ */
					acd = EA_DISP15(acd);
                                        WPUSH_BEGIN (PC);
					SET_WPC(acd);
                                        WPUSH_END;
					NEXT;

				case 1: /* XWISZ */
					src = GETMEM32(acd = EA_DISP15(acd)) + 1;
					SETMEM32(acd, src);
					if (!src) SKIP;
					NEXT

				case 2: /* XJSR  */
					if (cpu_traceSysCalls && GETMEM16(PC) == 0100006) {	/*  XJSR @6  */
					    printf ("%o ?SYST %o\n",PC-1, GETMEM16(PC+1));
					}
                                        dst = EA_DISP15(acd);
                                        src = PC;
					SET_WPC(dst);       /*  faults may occur here  */
					SET_WAC(3, src);
					NEXT;

				case 3: /* NSALM */
					FETCH (src);
					if (!(src & ~GETMEM16(WAC(acd)))) SKIP;
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x62:
			switch (acs) {
				case 0: /* XPEF  */
					acd = EA_DISP15(acd);
					WPUSH(acd);
					NEXT

				case 1: /* XPEFB */
					acd = EA_DISP16(acd);
					WPUSH(acd);
					NEXT

				case 2: /* NLDAI */
					FETCH (src);
					src = SEXT(src);
					SET_WAC(acd, src);
					NEXT

				case 3: /* NSANA */
					FETCH (src);
					if (src & AC(acd)) SKIP;
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x63:
			switch (acs) {
				case 0: /* XNISZ */
					src = GETMEM16(acd = EA_DISP15(acd)) + 1;
					SETMEM16(acd, src);
					if (!(src & LW_MASK)) SKIP;
					NEXT

				case 1: /* XWDSZ */
					src = GETMEM32(acd = EA_DISP15(acd)) - 1;
					SETMEM32(acd, src);
					if (!src) SKIP;
					NEXT

				case 2: /* NADDI */
					FETCH(acs);
					src = AC(acd);
					dst = acs + src;
					SET_WAC(acd, SEXT(dst));
					SET_CARRY16(dst);
					SET_OVERF_ADD (MSB16, src, acs, dst);
					NEXT

				case 3: /* NSANM */
					FETCH (src);
					if (src & GETMEM16(WAC(acd))) SKIP;
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x64:
			switch (acs) {
				case 0: /* LDATS */
					SET_WAC(acd, GETMEM32(WSP));
					NEXT

				case 1: /* LDASP */
					SET_WAC(acd, WSP);
					NEXT

				case 2: /* LDASB */
					SET_WAC(acd, WSB);
					NEXT

				case 3: /* WMSP  */
					acd = WAC(acd);
/*
**  The following bizare line of code checks to see if the shift will produce an
**  overflow.  Basically, it checks to see if the sign bit will change.
*/
					if (((acd >> 1) ^ acd) & 0x40000000) wideStackFault(1);
					src = WSP + (signed) acd * 2;
					if ((unsigned) src > WSL) wideStackFault(1);
					if ((unsigned) src < WSB) wideStackFault(1);

					SET_WSP(src);
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x65:
			switch (acs) {
				case 0: /* STATS */
					SETMEM32(WSP,WAC(acd));
					NEXT

				case 1: /* STASP */
					SET_WSP(WAC(acd));
					NEXT

				case 2: /* STASB */
					SET_WSB(WAC(acd));
					SETMEM32(PZ_REF(PZ_WSB),WSB);
					NEXT

				case 3: /* WHLV  */
					SET_WAC(acd, (signed) WAC(acd) / 2);
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x66:
			switch (acs) {
				case 0: /* GIS   */
					switch (acd) {
					case 1:
/*
**  This code handles the GIS (Graphics Instruction Set)  instructions.
**  These instructions are optional and, if there is no hardware support for them, are
**  essentially handled as LPSHJ instructions.
*/
						GIS_INSTRUCTION
						UNIMPLEMENTED
					}
					UNIMPLEMENTED

				case 1: /* LDASL */
					SET_WAC(acd, WSL);
					NEXT

				case 2: /* LDAFP */
					SET_WAC(acd, WFP);
					NEXT

				case 3: /* CVWN  */
					src = WAC(acd);
					if (src & MSB16) {
						if ((src & HW_MASK) != HW_MASK) {
							SET_WAC(acd, src | HW_MASK);
							SET_OVERFLOW;
						}
					} else {
						if (src & HW_MASK) {
							SET_WAC(acd, src & LW_MASK);
							SET_OVERFLOW;
						}
					}
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x67:
			switch (acs) {
				case 0: /* IIS */
					switch (acd) {
					case 1:
/*
**  This code handles the IIS (Intrinsic Instruction Set) transcendental instructions.
**  These instructions are optional and, if there is no hardware support for them, are
**  essentially handled as LPSHJ instructions.
*/
						IIS_INSTRUCTION
						UNIMPLEMENTED
					}
					UNIMPLEMENTED

				case 1: /* STASL */
					SET_WSL(WAC(acd));
					SETMEM32(PZ_REF(PZ_WSL),WSL);
					NEXT

				case 2: /* STAFP */
					SET_WFP(WAC(acd));
					NEXT

				case 3: /* WLDI  */
					EIS_INSTRUCTION
					cis_ldi (acd);
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x68:
			switch (acs) {
				case 0: /* WADDI */ {
					register int result;
					result = src = WAC(acd);
					FETCH32(acs);
					result += acs;
					SET_WAC(acd, result);
					SET_FLAGS_ADD (MSB32, src, acs, result);
					} NEXT

				case 1: /* WSANA */
					FETCH32(src);
					if (src & WAC(acd)) SKIP;
					NEXT

				case 2: /* WLDAI */
					FETCH32(src);
					SET_WAC(acd, src);
					NEXT

				case 3: /* WSGTI */
					FETCH(src);
					if ((signed)WAC(acd) > SEXT(src)) SKIP;
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x69:
			switch (acs) {
				case 0: /* WANDI */
					FETCH32(src);
					SET_WAC(acd, WAC(acd) & src);
					NEXT

				case 1: /* WSALA */
					FETCH32(src);
					if ((src & ~WAC(acd)) == 0) SKIP;
					NEXT

				case 2: /* WUGTI */ {
					unsigned int value;
					FETCH32(value);
					if ((unsigned) WAC(acd) > value) SKIP;
					} NEXT

				case 3: /* WMOVR */
					SET_WAC(acd, WAC(acd) >> 1);
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x6A:
			switch (acs) {
				case 0: /* WIORI */
					FETCH32(src);
					SET_WAC(acd, WAC(acd) | src);
					NEXT

				case 1: /* WSANM */
					FETCH32(src);
					if (src & GETMEM32(WAC(acd))) SKIP;
					NEXT

				case 2: /* WASHI */
					FETCH(acs);
					acs = SEXT(acs);
					src = WAC(acd);
					dst = 0;
					if (acs == 0) NEXT;
					if (acs > 0) {	/* left shift */
						if (acs < 32) {
							const register int mask = -1 << (31-acs);
							if ((src & mask) != 0 && (src & mask) != mask) {   /*  OVERFLOW  */
								src = ((src << acs) & ~MSB32) | (src & MSB32);
								dst = 1;;
							} else {
//%%%								src <<= acs;
								src = src << acs ;
							}
						} else {
							if (src) dst = 1;
							src = (src < 0) ? MSB32 : 0;
						}
					} else {	/* right shift */
						if (acs > -32) {
							const register int round = (src >> -(acs+1)) & 1;
//%%%							(signed) src >>= (-acs;
							src = src >> (-acs) ;
							if (src < 0) src += round;
						} else {
							src = 0;
						}
					}
					SET_WAC(acd, src);
					if (dst) SET_OVERFLOW;
					NEXT

				case 3: /* WSLEI */
					FETCH(src);
					if ((signed) WAC(acd) <= SEXT(src)) SKIP;
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x6B:
			switch (acs) {
				case 0: /* WXORI */
					FETCH32(src);
					SET_WAC(acd, WAC(acd) ^ src);
					NEXT

				case 1: /* WSALM */
					FETCH32(src);
					if ((src & ~GETMEM32(WAC(acd))) == 0) SKIP;
					NEXT

				case 2: /* WULEI */ {
					unsigned int value;
					FETCH32(value);
					if ((unsigned) WAC(acd) <= value) SKIP;
					} NEXT

				case 3: /* WSTI  */
					EIS_INSTRUCTION
					cis_sti (acd);
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x6C:
			switch (acs) {
				case 0: /* LNISZ */
					src = GETMEM16(acd = EA_DISP31(acd)) + 1;
					SETMEM16(acd, src);
					if (!(src & LW_MASK)) SKIP;
					NEXT

				case 1: /* LCALL */
					EA_NON_MEMORY
					EA = EA_DISP31(acd);
					goto xCALL;

				case 2: /* LPSHJ */
					acd = EA_DISP31(acd);
					WPUSH_BEGIN(PC);
					SET_WPC(acd);
					WPUSH_END;
					NEXT;

				case 3: /* WSEQI */
					FETCH(src);
					if ((signed) WAC(acd) == SEXT(src)) SKIP;
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x6D:
			switch (acs) {
				case 0: /* LNDSZ */
					src = GETMEM16(acd = EA_DISP31(acd)) - 1;
					SETMEM16(acd, src);
					if (!(src & LW_MASK)) SKIP;
					NEXT

				case 1: /* LJMP  */
					SET_WPC(EA_DISP31(acd));
					NEXT;

				case 2: /* LFLST */
					MVFPU_LOAD_STATUS(EA_DISP31(acd)) ;
					FPSR.status = (FPSR.status & (EFPU_ERROR_BITS | EFPU_TE | EFPU_Z | EFPU_N | EFPU_RND | EFPU_RES)) | fpu_model ;
					if (FPSR.status & EFPU_ERROR_BITS)
						{ FPSR.status |= EFPU_ANY ; }
					else
						{ FPSR.fppc    = 0 ; }
					if (! (FPSR.status & EFPU_INV))
						{ FPSR.status2 = 0 ; }
					EFPU_TRAP_CHECK
					EFPU_POST_CHECK
					NEXT

				case 3: /* WLSHI */
					FETCH(acs);
					acs = SEXT(acs);
					SET_WAC(acd, (acs > 0) ?
						(acs >  31) ? 0 : ((unsigned int)(WAC(acd)) <<  acs) :
						(acs < -31) ? 0 : ((unsigned int)(WAC(acd)) >> -acs));
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x6E:
			switch (acs) {
				case 0: /* LWISZ */
					src = GETMEM32(acd = EA_DISP31(acd)) + 1;
					SETMEM32(acd, src);
					if (!src) SKIP;
					NEXT

				case 1: /* LJSR  */
                                        dst = EA_DISP31(acd);
                                        src = PC;
					SET_WPC(dst);       /*  faults may occur here  */
					SET_WAC(3, src);
					NEXT;

				case 2: /* LFSST */
					if ((FPSR.status & EFPU_TE) && (FPSR.status & EFPU_ERROR_BITS))
						{ NEXT }	// nothing done if TE and any error bit set(?)
					MVFPU_STORE_STATUS(EA_DISP31(acd));
					NEXT

				case 3: /* WSNEI */
					FETCH(src);
					if ((signed) WAC(acd) != SEXT(src)) SKIP;
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x6F:
			switch (acs) {
				case 0: /* LWDSZ */
					src = GETMEM32(acd = EA_DISP31(acd)) - 1;
					SETMEM32(acd, src);
					if (!src) SKIP;
					NEXT

				case 1: /* LPEF  */
					acd = EA_DISP31(acd);
					WPUSH(acd);
					NEXT

				case 2: /* LPEFB */
					acd = EA_DISP32(acd);
					WPUSH(acd);
					NEXT

				case 3: /* WNADI */ {
					register int result;
					src = WAC(acd);
					FETCH(acs);
					acs = SEXT(acs);
					result = acs + src;
					SET_WAC(acd, result);
					SET_FLAGS_ADD (MSB32, src, acs, result);
					} NEXT
			}
			UNIMPLEMENTED
		
		case 0x70:
			switch (acd) {
				case 0: break;
				case 1:
				case 3: /* DERR  */ goto DERR;
				default: UNIMPLEMENTED
				}
			switch (acs) {
				case 0: /* WAP   */
					FETCH(src);
					UNIMPLEMENTED

				case 1: /* WXOP  */ {
				    register MVREG32 newPC;
				    register MVREG32 newSP;
				    register unsigned op;

				    FETCH(op);
				    newSP = PUSH_BLOCK(WSP, PC, 0);
				    SET_WAC(2, newSP - 8 + ((op >> 13) & 6));
				    SET_WAC(3, newSP - 8 + ((op >> 11) & 6));
				    newPC = GETMEM32(PZ_REF(PZ_WXOP));
				    newPC = GETMEM32(newPC + (op & 0xFE));
				    newPC = EA_INDIRECT(newPC);
				    SET_WPC(newPC);
//				    SET_WSP(newSP);
/*
**  If a stack overflow occurs, the new PC should be pushed in the fault block.
*/
//				    lastPC = newPC;
				    SET_WSP(newSP);
				    CHECK_WIDE_STACK_OVERFLOW;
				    NEXT
				    }

				case 2: /* XVCT  */
/*
**  For some reason, an XVCT instruction has been directly executed.
**  Normally, the XVCT logic is invoked as part of interrupt handling.
*/
					PRIVILEGED
					XVCT_PC = GETMEM32(PZ_IOreturn);
					goto XVCT;


				case 3: /* WCST  */ {
					int delim = EA_INDIRECT(WAC(0));
					int count = WAC(1);
					acs = WAC(3);

					BEGIN_FAULT_CONTEXT(WCST)

					while (count) {
					    src = GETBYTE32(acs);

					    if (GETMEM16(delim + (src >> 4)) & (1 << (15-(src & 0xF))))
						break;

					    if (count > 0) {
						count--;
						acs++;
					    } else {
						count++;
						acs--;
					    }

					    if PENDING_EVENT {
						if (count)
						    RESTART_INSTRUCTION
						break;
					    }
					}

					BEGIN_FAULT_HANDLER(WCST)
					SET_WAC(0, delim);
					SET_WAC(1, count);
					SET_WAC(3, acs);
					END_FAULT_HANDLER
					}

			}
			UNIMPLEMENTED
		
		case 0x71:
			switch (acd) {
				case 0: break;
				case 1:
				case 3: /* DERR  */ goto DERR;
				default: UNIMPLEMENTED
			}
			switch (acs) {
				case 0: /* WDxxx */
					FETCH(src);
					DIS_INSTRUCTION
					switch (src) {
						case 0: /* WDMOV */
							cis_wdmov();
							NEXT

						case 1: /* WDCMP */
							cis_wdcmp();
							NEXT

						case 2: /* WDINC */
							cis_wdinc();
							NEXT

						case 3: /* WDDEC */
							cis_wddec();
							NEXT
					}
					UNIMPLEMENTED

				case 1:	/* WWCS/WXOP1  */ {
					/* <no-op> */
					FETCH(src);
					NEXT
					}
				//%%%	FETCH(src);
				//%%%	UNIMPLEMENTED

				case 2: /* [N/W]xStc */ {
					register int tc;
					int condition;
					int unsigned mask;
					int unsigned value;
					int offset;
					int wide;
					int backward;
					unsigned element;

					FETCH(condition);
					tc = (condition >> 1) & 7;
					wide = (condition >> 4) & 1;
					backward = condition & 1;

					mask = GETMEM32(WSP);
					if (!wide) mask &= 0xFFFF;

					element = WAC(1);
					offset = SEXT(AC3);
					
					for (;;) {
						SET_WAC(1, element);
						value = wide ? GETMEM32(element+offset) : (GETMEM16(element+offset) & LW_MASK);
						switch (tc) {
							case 0: if (value & mask)		goto Stc_Done; break;
							case 1: if ((value & mask) != mask)	goto Stc_Done; break;
							case 2: if ((value & mask) == mask)	goto Stc_Done; break;
							case 3: if ((value & mask) == 0)	goto Stc_Done; break;
							case 4: if (mask == value)		goto Stc_Done; break;
							case 5: if (mask >= value)		goto Stc_Done; break;
							case 6: if (mask <= value)		goto Stc_Done; break;
							case 7: if (mask != value)		goto Stc_Done; break;
						}
						element = GETMEM32(element + (backward ? 2 : 0));
						if (element == QUEUE_HEAD) NEXT
					}


Stc_Done:				SKIP;

/* Stc_Interrupted: */			SKIP;
					NEXT_NO_INTERRUPT
					}


				case 3: /* WMESS */
					src = GETMEM32(WAC(2));

					if (((src ^ WAC(0)) & WAC(3)) == 0) {
						SETMEM32(WAC(2), WAC(1));
						SKIP;
					}
					SET_WAC(1, src);
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x72:
			switch (acd) {
				case 0: break;
				case 1:
				case 3: /* DERR */ goto DERR;
				default: UNIMPLEMENTED
			}
			switch (acs) {
				case 0: /* WSSVR */ {
					MVREG32 newFP;
					MVREG32 newSP;
					unsigned frameSize;

					FETCH(frameSize);
					newFP = WSP + (6*2);
					newSP = newFP + (frameSize * 2);
					CHECK_WIDE_STACK_OVERFLOW_SAVE (newSP);
					SETMEM32(WSP+2, PSR_MEM << 16);
					PUSH_SHORT_BLOCK(2);
					SET_WSP(newSP);
					SET_WFP(newFP);
					SET_WAC(3,newFP);
					CLEAR_OVK;
					CLEAR_OVR;
					} NEXT

				case 1: /* WSAVR */ {
					MVREG32 newFP;
					MVREG32 newSP;
					unsigned frameSize;

					FETCH(frameSize);
					newFP = WSP + (5*2);
					newSP = newFP + (frameSize * 2);
					CHECK_WIDE_STACK_OVERFLOW_SAVE (newSP);
					PUSH_SHORT_BLOCK(0);
					SET_WSP(newSP);
					SET_WFP(newFP);
					SET_WAC(3,newFP);
					CLEAR_OVK;
					} NEXT

				case 2: /* Multi-processor and architectural clock */
					JP_INSTRUCTION   /* only support JP #0 for now */
					PRIVILEGED

					FETCH (acs);
					switch (acs) {

					case 0:	/* JPSTOP */
					    SET_WAC(1,2);	/*  nonexistent processor  */
					    break;

					case 1:	/* JPSTART */
					    SET_WAC(1,2);	/*  nonexistent processor  */
					    break;

					case 2:	/* JPSTATUS */
					    if (WAC(0) == 0) {
						SET_WAC(0,2);	/*  running  */
						acs = 0x000E0006;		/*  ICP, CSL, CPR, ICO, DCO  */
						if (CPU.ATU.enabled)		/*  ATO  */
						    acs++;
						SET_WAC(1, acs);
						SET_WAC(2, (cpu_model << 16) | MSB16 | (firmware & 0xFF));

						SET_WAC(3,-1);
						SKIP;
					    } else {
						SET_WAC(1,2);	/*  nonexistent processor  */
					    }
					    break;

					case 3:	/* JPID */
					    SET_WAC(0,0);	/*  processor #0  */
					    break;

					case 4:	/* JPLCS */
					    SET_WAC(1,2);	/*  nonexistent processor  */
					    break;

					default:
					    UNIMPLEMENTED
					}
					NEXT

				case 3: /* SPTE  */
					PRIVILEGED
					if (CPU.ATU.enabled) {
						mem[WAC(2)+0] = WAC(0) >> 16;
						mem[WAC(2)+1] = WAC(0) & LW_MASK;
						ATUpurge(TRUE);
					}
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x73:
			switch (acd) {
				case 0: break;
				case 1:
				case 3: /* DERR */ goto DERR;
				default: UNIMPLEMENTED
			}
			switch (acs) {
				case 0: /* WSSVS */ {
					MVREG32 newFP;
					MVREG32 newSP;
					unsigned frameSize;

					FETCH(frameSize);
					newFP = WSP + (6*2);
					newSP = newFP + (frameSize * 2);
					CHECK_WIDE_STACK_OVERFLOW_SAVE (newSP);
					SETMEM32(WSP+2, PSR_MEM << 16);
					PUSH_SHORT_BLOCK(2);
					SET_WSP(newSP);
					SET_WFP(newFP);
					SET_WAC(3,newFP);
					SET_OVK;
					CLEAR_OVR;
					} NEXT

				case 1: /* WSAVS */ {
					MVREG32 newFP;
					MVREG32 newSP;
					unsigned frameSize;

					FETCH(frameSize);
					newFP = WSP + (5*2);
					newSP = newFP + (frameSize * 2);
					CHECK_WIDE_STACK_OVERFLOW_SAVE (newSP);
					PUSH_SHORT_BLOCK(0);
					SET_WSP(newSP);
					SET_WFP(newFP);
					SET_WAC(3,newFP);
					SET_OVK;
					} NEXT

				case 3: /* LPTE  */ {

					/*
					**  N O T E
					**
					**  This instruction is incredibly ugly. It does not
					**  result in normal faults.  It also specifies its
					**  own set of SBR registers.  This can make usage of
					**  the normal support routines somewhat complex.
					**
					**  Where a trade off is necessary, put the overhead
					**  in this instruction and not in the more active
					**  support routines.
					*/

					SBRtype sbr;
					unsigned sbrValue;

					src = WAC(1);
					dst = WAC(3);

					if ((! CPU.ATU.enabled)	||
					    EA_CURRENT_RING	||
					    (src & MSB32)	||
					    (dst & MSB32)
						) NEXT

					/*
					** Protect against faults.
					*/
					NEXTonFault = TRUE;
					sbrValue = GETMEM32(dst + (MV_VA_RING(src) << 1));
					LOAD_SBR(sbr, sbrValue);
					src = ATUlocatePTE (src, &sbr);
					NEXTonFault = FALSE;

					SET_WAC(0, src);
					SET_WAC(2, CPU.ATU.lastPTE);
					SKIP;
					} NEXT
			}
			UNIMPLEMENTED
		
		case 0x74:
			if ((inst & 0x8FCF) == 0x8F49) /* WSKBO */ {
				src = ((inst & 0x7000) >> 10) | ((inst & 0x0030) >> 4);
				if (WAC(0) & (1<<(31-src))) SKIP;
				NEXT
			}

			if (acd) UNIMPLEMENTED
			switch (acs) {
				case 0: /* PBX   */
					inst = AC0;
					POP_BLOCK;
					lastPC = PC;
					SKIP;
//%%%					EMULATE_TRACE_CPU
//%%%					RECORD_HISTORY
					goto PBX_entry;


				case 1: /* WCMT  */
					{
					unsigned	delim = EA_INDIRECT( WAC(0) ) ;
					int		count = WAC(1) ;
					int		a ;	/*  should we store bytes? (AC2 == AC3)  */

					acd = WAC( 2 ) ;
					acs = WAC( 3 ) ;

					BEGIN_FAULT_CONTEXT(WCMT)

					//bkr  while ( count )
					for ( a = acs - acd /* a = (store byte or ignore)? */ ; count ; )
					    {
					    src = GETBYTE32( acs ) ;
					    if ( GETMEM16(delim + (src >> 4)) & (1 << (15-(src & 0xF))) )
						{
						break ;
						}
					    if ( a /* store byte (AC2 != AC3) */ )
						{
						SETBYTE32( acd, src ) ;
						}
					    if ( count > 0 )
						{
						count-- ;
						acs++ ;
						acd++ ;
						}
					    else
						{
						count++ ;
						acs-- ;
						acd-- ;
						}
					    if PENDING_EVENT {
						if (count)
							RESTART_INSTRUCTION
						break;
					    }
					}

					BEGIN_FAULT_HANDLER( WCMT )
					SET_WAC( 0, delim ) ;
					SET_WAC( 1, count ) ;
					SET_WAC( 2, acd   ) ;
					SET_WAC( 3, acs   ) ;
					END_FAULT_HANDLER
					}

				case 2: /* FXTE  */
					SET_OVK;
					CLEAR_OVR;
					NEXT

				case 3: /* WBLM  */ {
					int count = WAC(1);
					acs = EA_INDIRECT(WAC(2));
					EA_EFFECTIVE_RING = EA_CURRENT_RING; /*  reset inward fault context  */
					acd = EA_INDIRECT(WAC(3));

					BEGIN_FAULT_CONTEXT(WBLM)

					while (count) {
					    SETMEM16(acd, GETMEM16(acs));
					    if (count > 0) {
						count--;
						acs++;
						acd++;
					    } else {
						count++;
						acs--;
						acd--;
					    }
					    acs &= ~MSB32;
					    acd &= ~MSB32;

					    if PENDING_EVENT {
						if (count)
						    RESTART_INSTRUCTION
						break;
					    }
					}

					BEGIN_FAULT_HANDLER(WBLM)
					SET_WAC(1, count);
					SET_WAC(2, acs);
					SET_WAC(3, acd);
					END_FAULT_HANDLER
					}
			}
			UNIMPLEMENTED
		
		case 0x75:
			if ((inst & 0x8FCF) == 0x8F49) /* WSKBO */ {
				src = ((inst & 0x7000) >> 10) | ((inst & 0x0030) >> 4);
				if (WAC(0) & (1<<(31-src))) SKIP;
				NEXT
			}

			if (acd) UNIMPLEMENTED
			switch (acs) {
				case 0: /* LCPID */
					src = (mmpu_mem_size >> 7) - 1;
					if (src > 0377) src = 0377;
					SET_WAC(0, (cpu_model << 16) | ((firmware & 0xFF) << 8) | src);
					NEXT

				case 1: /* WCMP  */ {
					register int len2  = WAC(0);
					register int len1  = WAC(1);
					register int addr2 = WAC(2);
					register int addr1 = WAC(3);

					BEGIN_FAULT_CONTEXT(WCMP)

					while (len1 | len2) {
					    register int char1;
					    register int char2;

					    char1 = len1 ? GETBYTE32(addr1) : 040;
					    char2 = len2 ? GETBYTE32(addr2) : 040;

					    if (char1 == char2) {
						if (len1) {
						    if (len1 > 0) {
							len1--;
							addr1++;
						    } else {
							len1++;
							addr1--;
						    }
						}
						if (len2) {
						    if (len2 > 0) {
							len2--;
							addr2++;
						    } else {
							len2++;
							addr2--;
						    }
						}
					    } else {
						len1 = (char1 > char2) ? 1 : -1;
						break;
					    }

					    if PENDING_EVENT {
						if (len1 | len2)
						    RESTART_INSTRUCTION
						break;
					    }
					}

/*
**  Note that at this point, for a termination with the two strings equal,
**  both "len1" and "len2" will be zero.  This will set AC1 to zero, which
**  is the desired result.
*/
					BEGIN_FAULT_HANDLER(WCMP)
					SET_WAC(0, len2);
					SET_WAC(1, len1);
					SET_WAC(2, addr2);
					SET_WAC(3, addr1);
					END_FAULT_HANDLER
					}


				case 2: /* WLDIX */
					EIS_INSTRUCTION
					cis_ldix();
					NEXT

				case 3: /* WMULS */ {
					const register int64 temp = (SEXT64(WAC(1)) * (signed) WAC(2)) + (signed) WAC(0);
					SET_WAC(0, (int) (temp >> 32));
					SET_WAC(1, (int) temp);
					} NEXT

			}
			UNIMPLEMENTED
		
		case 0x76:
			if ((inst & 0x8FCF) == 0x8F49) /* WSKBO */ {
				src = ((inst & 0x7000) >> 10) | ((inst & 0x0030) >> 4);
				if (WAC(0) & (1<<(31-src))) SKIP;
				NEXT
			}

			if (acd) UNIMPLEMENTED
			switch (acs) {
				case 0: /* WCTR  */ {
					unsigned tran = EA_INDIRECT(WAC(0));
					int count = WAC(1);
					acd = WAC(2);
					acs = WAC(3);

					SET_WAC(0, tran);
					tran = GETMEM32(tran);

					BEGIN_FAULT_CONTEXT(WCTR)

					while (count) {
					    src = GETBYTE32(acs);
					    src = GETBYTE32(tran+src);

					    if (count > 0) {
						dst = GETBYTE32(acd);
						dst = GETBYTE32(tran+dst);
						if (src != dst) {
						    count = (src > dst) ? +1 : -1;
						    break;
						}
						count--;
					    } else {
						SETBYTE32(acd, src);
						count++;
					    }
					    acs++;
					    acd++;

					    if PENDING_EVENT {
						if (count)
						    RESTART_INSTRUCTION
						break;
					    }
					}

					BEGIN_FAULT_HANDLER(WCTR)

					SET_WAC(1, count);
					SET_WAC(2, acd);
					SET_WAC(3, acs);
					END_FAULT_HANDLER
					}

				case 1: /* WEDIT */
					EIS_INSTRUCTION

					/*
					**  For WEDIT, P must be in the current ring.
					**  Fix up AC0 to make this true.
					*/
//	CPU.CTX.fip = CTX_FIP_WEDIT;

					src = WAC(0) & ((2 << MV_VA_S_RING) - 1);
					SET_WAC(0, src | (EA_CURRENT_RING << 1));
					cis_edit(TRUE);
					NEXT

				case 2: /* WSTIX */
					EIS_INSTRUCTION
					cis_stix();
					NEXT

				case 3: /* WDIVS */ {
					int64 temp = (SEXT64(WAC(0)) << 32) | WAC(1);
					int64 quot;
					acs = WAC(2);
					if (!acs) { SET_OVERFLOW; NEXT }
					quot = temp / acs;
					if OVERFLOW64(quot) { SET_OVERFLOW; NEXT }
					SET_WAC(1, (int) quot);
					SET_WAC(0, (int) (temp % acs));
					} NEXT
			}
			UNIMPLEMENTED
		
		case 0x77:
			if ((inst & 0x8FCF) == 0x8F49) /* WSKBO */ {
				src = ((inst & 0x7000) >> 10) | ((inst & 0x0030) >> 4);
				if (WAC(0) & (1<<(31-src))) SKIP;
				NEXT
			}

			if (acd) UNIMPLEMENTED
			switch (acs) {
				case 0: /* WCMV	 */ {
				    register int dlen = WAC(0);
				    register int slen = WAC(1);
				    acd = WAC(2);
				    acs = WAC(3);
/*
**  Check for a backward move that causes an inward ring crossing.
**  If this occurs, raise a protection fault.
*/
				    BEGIN_FAULT_CONTEXT(WCMV)

				    while (dlen) {
					src = slen ? GETBYTE32(acs) : 040;

					SETBYTE32(acd, src);

					if (slen > 0) {
					    slen--;
					    acs++;
					} else if (slen < 0) {
					    slen++;
					    acs--;
					}

					if (dlen > 0) {
					    dlen--;
					    acd++;
					} else {
					    dlen++;
					    acd--;
					}

					if PENDING_EVENT {
					    if (dlen)
						RESTART_INSTRUCTION
					    break;
					}
				    }

				    BEGIN_FAULT_HANDLER(WCMV)
				    SET_CARRY(slen);
				    SET_WAC(0, dlen);
				    SET_WAC(1, slen);
				    SET_WAC(2, acd);
				    SET_WAC(3, acs);
				    END_FAULT_HANDLER
				    }

				case 1:	/* FXTD  */
					CLEAR_OVK;
					NEXT

				case 2: /* WLSN  */
					EIS_INSTRUCTION
					cis_lsn();
					NEXT

				case 3: /* WPOPB */
				    POP_BLOCK;
				    NEXT
			}
			UNIMPLEMENTED
		
		case 0x78:
			if ((inst & 0x8FCF) == 0x8F89) /* WSKBZ */ {
				src = ((inst & 0x7000) >> 10) | ((inst & 0x0030) >> 4);
				if (!(WAC(0) & (1<<(31-src)))) SKIP;
				NEXT
			}

			if (acd) UNIMPLEMENTED
			switch (acs) {
				case 0: /* WPOPJ */
					SET_WPC(GETMEM32(WSP));
					SET_WSP(WSP-2);

					CHECK_WIDE_STACK_UNDERFLOW;
					NEXT

				case 1: /* WFPOP */ {
					register int sp = WSP;
					L_word		fps_l ;
					L_word		fps_h ;

					FPAC3.dg_lo = GETMEM32(sp -  0);
					FPAC3.dg_hi = GETMEM32(sp -  2);
					FPAC2.dg_lo = GETMEM32(sp -  4);
					FPAC2.dg_hi = GETMEM32(sp -  6);
					FPAC1.dg_lo = GETMEM32(sp -  8);
					FPAC1.dg_hi = GETMEM32(sp - 10);
					FPAC0.dg_lo = GETMEM32(sp - 12);
					FPAC0.dg_hi = GETMEM32(sp - 14);
					fps_l	    = GETMEM32(sp - 16) ;
					fps_h	    = GETMEM32(sp - 18) ;

					MVFPU_LOAD_STATUS(sp - 18);
					SET_WSP(sp - 20);
//					EFPU_TRAP_CHECK
					CHECK_WIDE_STACK_UNDERFLOW;
					} NEXT 

				case 2: /* BKPT  */ {
					MVREG32 newSP = PUSH_BLOCK(WSP, lastPC, 0);
					SET_WPC(PZ32Vector(PZ_Breakpoint));
					SET_PSR(0);
					SET_WSP(newSP);
					CHECK_WIDE_STACK_OVERFLOW;
					} NEXT

				case 3: /* LSBRS */ {
					unsigned newSBRs[8];
					int i;

					PRIVILEGED
/*
**  Preload the SBR values, allowing any possible page faults to occur.
*/
					for (i = 1, src = WAC(0); i < 8; i++, src += 2)
						newSBRs[i] = GETMEM32(src);

					for (i = 1; i < 8; i++) {
						LOAD_SBR(CPU.SBR[i], newSBRs[i]);
						SBR[i] = newSBRs[i];
					}

					ATUpurge(TRUE);
					ATUenable(TRUE);
//					ATUenable (CPU.SBR[0].V);
//					setupAddrMasks();
//					if (!CPU.ATU.enabled) PROTECTION_FAULT(3, PC);
					} NEXT
			}
			UNIMPLEMENTED
		
		case 0x79:
			if ((inst & 0x8FCF) == 0x8F89) /* WSKBZ */ {
				src = ((inst & 0x7000) >> 10) | ((inst & 0x0030) >> 4);
				if (!(WAC(0) & (1<<(31-src)))) SKIP;
				NEXT
			}

			if (acd) UNIMPLEMENTED
			switch (acs) {
				case 0: { /* WRSTR */
					register const MVREG32 sp = WSP;
					MVREG32 newPC;
					MVREG32 newWSB;
					MVREG32 newWSL;
					MVREG32 newWSP;
					MVREG32 newWFP;
					MVREG32 SFA;

					/*
					**  Touch both ends of the stack block
					**  to force any page faults that may
					**  occur.
					*/
					newPC = GETMEM32 (sp-0);
					newWFP = GETMEM32(sp-20);

					/*
					**  Now that we know that page faults will not occur,
					**  we can get on with business.
					*/

					/*
					**  An inward ring crossing is illegal.
					*/
					if ((MV_VA_M_RING & newPC) < EA_CURRENT_RING)
					    PROTECTION_FAULT (8, newPC & ~MSB32)

					SET_CARRY(newPC & MSB32);
					SET_WAC(3, GETMEM32(sp-2));
					SET_WAC(2, GETMEM32(sp-4));
					SET_WAC(1, GETMEM32(sp-6));
					SET_WAC(0, GETMEM32(sp-8));
					SET_PSR(GETMEM32(sp-10) >> 16);
					SFA = GETMEM32(sp-12);
					newWSB = GETMEM32(sp-14);
					newWSL = GETMEM32(sp-16);
					newWSP = GETMEM32(sp-18);

					newPC &= ~MSB32;

					SET_WSP(sp-22);

/*
**  The following uSET_WPC is somewhat controversial.
**
**  ADEX 11 MVSYSTEMX test 21 (Stack Fault) seems to require it.  However, it seems to
**  cause problems in other places.  Among them, AOS/VS II fails with it.
**
**  This may be fixed by getting the other issues in the Stack Fault test resolved.
**
**  It is possible that this particular behavior is model specific. However, this is
**  doubtful as the MV/10000 firmware seems to indicate that something analogous to
**  popBlock() should be used for the operations above.
*/
					uSET_WPC (newPC);
					CHECK_WIDE_STACK_UNDERFLOW;
/*
**  The following code has some subtleties.
**
**  First, the stack info is loaded.  And the WSL and WSB are written to the
**  appropriate page zero locations in the current ring.
**
**  Then, an attempt is made to change rings.  If the ring does not actually
**  change, nothing happens.
**
**  However, if a ring crossing does occur, the WSP and WFP are written to their
**  page zero locations in the current ring.  Then the stack info from the new ring
**  is loaded.
**
**  Finally, the PC is set in the new ring.
*/
					SET_WFP (newWFP);
					SET_WSP (newWSP);
					SET_WSL (newWSL);
					SET_WSB (newWSB);
					SETMEM32(PZ_REF(PZ_WSL), WSL);
					SETMEM32(PZ_REF(PZ_WSB), WSB);
					SETMEM16(PZ_REF(PZ_WStackFault), SFA);
//					if (changeRing (newPC, TRUE))
//					    uSET_WPC (newPC);
					changeRing (newPC, TRUE);

					SET_WPC (newPC);
//					CHECK_WIDE_STACK_UNDERFLOW;
				} NEXT

				case 1: /* LPSR  */
					SET_WAC(0, PSR_MEM << 16);
					NEXT

				case 2: /* VBP   */ {
					register unsigned address;
					register unsigned ring;

					address = WAC(0) >> 1;	/*  test address	*/
					ring	= WAC(1);	/*  reference ring	*/

					if (ring < EA_CURRENT_RING) ring = EA_CURRENT_RING;
					if (address >= ring) SKIP;
					} NEXT

				case 3: /* PATU  */
					PRIVILEGED
					ATUpurge(TRUE);
					NEXT
			}
			UNIMPLEMENTED
		
		case 0x7A:
			if ((inst & 0x8FCF) == 0x8F89) /* WSKBZ */ {
				src = ((inst & 0x7000) >> 10) | ((inst & 0x0030) >> 4);
				if (!(WAC(0) & (1<<(31-src)))) SKIP;
				NEXT
			}

			if (acd) UNIMPLEMENTED
			switch (acs) {
				case 0: /* WRTN  */ {
				    register const MVREG32 sp = WFP;
				    register MVREG32 newPC;
				    register int temp;
				    register unsigned args;

				    /*
				    **  The following logic is mostly the same as
				    **	POP_BLOCK.  This should be better integrated
				    **	in the future.
				    */

				    /*
				    **  Get the first and last words of the block to resolve
				    **	any potential memory faults.
				    */
				    newPC = GETMEM32 (sp- 0);
				    temp  = GETMEM32 (sp-10);

				    /*
				    **	An inward return is illegal.
				    */
				    if ((newPC & MV_VA_M_RING) < EA_CURRENT_RING)
					PROTECTION_FAULT(8, newPC);

				    SET_CARRY(newPC & MSB32);
				    SET_WAC(3, GETMEM32(sp-2));
				    SET_WAC(2, GETMEM32(sp-4));
				    SET_WAC(1, GETMEM32(sp-6));
				    SET_WAC(0, GETMEM32(sp-8));
				    SET_PSR(temp >> 16);
				    args = (temp & 0x7FFF) * 2;

				    FAULT_SANITY_SAVE
				    SET_WFP (WAC(3));
				    SET_WSP(sp - (args + 12));
				    FAULT_SANITY_RESTORE

				    uSET_WPC(newPC);
				    CHECK_WIDE_STACK_UNDERFLOW;

				    /*
				    **  Change to the destination ring.
				    */
				    if (changeRing (newPC, FALSE)) {
					/*
					**  Although we set the PC above, it reflects the ring
					**  at that time.  Since we changed ring, update the PC
					**  again.
					*/
					uSET_WPC(newPC);
					/*
					**  Since we changed rings, also pop the arguments
					**  from the destination ring's stack.
					*/
					if (args) {
					    SET_WSP (WSP - args);
					    CHECK_WIDE_STACK_UNDERFLOW;
					}
				    }
				    NEXT
				    }

				case 1: /* SPSR  */
					SET_PSR(WAC(0) >> 16);
					NEXT

				case 2: /* VWP   */ {
					register unsigned addr;
					register unsigned ring;

					addr = WAC(0);	/*  test address	*/
					ring = WAC(1);	/*  reference ring	*/

					if (ring < EA_CURRENT_RING) ring = EA_CURRENT_RING;

					while (addr & MSB32) {
						DEFER_FAULT_CHECK
						addr &= ~MSB32;
						if (addr < ring) NEXT
						ring = addr & MV_VA_M_RING;
						addr = GETMEM32(addr);
					}

					SET_WAC(0,addr);
					if (addr >= ring) SKIP;
					} NEXT

				case 3: /* RRFB  (RESET REFERENCE BITS) */
/*
**  This instruction is undocumented.
**
**  The code here is derived from guesses generated from examining the behavior of the diagnostics.
**
**  This instruction clears the reference bits for a set of pages.
**
**  The reference bits are cleared in pageframes of 16 bits. (16 pages)
**
**  BEFORE:
**
**	AC0 => One less than the number of pageframes to clear.
**	AC1 => Starting pageframe number.  (Page number with the low order 4 bits ignored.)
**
**  AFTER:
**
**	AC0 => -1
**	AC1 => Updated pageframe number (AC1 + AC0 + 1)
*/
					PRIVILEGED
					{
					int count	= WAC(0) + 1;
					unsigned frame	= (WAC(1) & EA_M_PFN) >> 4;
					S_word *refBits	= (S_word *)memRef + frame;

					while (--count >= 0) {
						*refBits++ = 0;
						frame++;
					}

					SET_WAC(0,-1);
					SET_WAC(1, frame << 4);
					}
					NEXT
			}
			UNIMPLEMENTED

		case 0x7B:
			if ((inst & 0x8FCF) == 0x8F89) /* WSKBZ */ {
				src = ((inst & 0x7000) >> 10) | ((inst & 0x0030) >> 4);
				if (!(WAC(0) & (1<<(31-src)))) SKIP;
				NEXT
			}

			if (acd) UNIMPLEMENTED
			switch (acs) {
				case 0: /* WFPSH */ {
					register MVREG32 sp = WSP;

					if ((FPSR.status & EFPU_TE) && (FPSR.status & EFPU_ERROR_BITS))
						{ /* exception: nothing stored" */ }
					else
						{ MVFPU_STORE_STATUS( sp + 2 ) ; }
					SETMEM32( sp +  6, FPAC0.dg_hi ) ;
					SETMEM32( sp +  8, FPAC0.dg_lo ) ;
					SETMEM32( sp + 10, FPAC1.dg_hi ) ;
					SETMEM32( sp + 12, FPAC1.dg_lo ) ;
					SETMEM32( sp + 14, FPAC2.dg_hi ) ;
					SETMEM32( sp + 16, FPAC2.dg_lo ) ;
					SETMEM32( sp + 18, FPAC3.dg_hi ) ;
					SETMEM32( sp + 20, FPAC3.dg_lo ) ;
					SET_WSP( sp+20 ) ;
					CHECK_WIDE_STACK_OVERFLOW ;
					}
					NEXT

				case 1: /* SNOVR */
					if (!(PSR & PSR_OVR)) SKIP;
					NEXT

				case 2: /* LSBRA */ {
					unsigned newSBRs[8];
					int i;

					PRIVILEGED
/*
**  Preload the SBR values, allowing any possible page faults to occur.
*/
					for (i = 0, src = WAC(0); i < 8; i++, src += 2)
						newSBRs[i] = GETMEM32(src);

					for (i = 0; i < 8; i++) {
						LOAD_SBR(CPU.SBR[i], newSBRs[i]);
						SBR[i] = newSBRs[i];
					}

					ATUpurge(TRUE);
/*
**  The documentation says:
**
**  If a fault occurs, SBRs 1-7 are not loaded from the block of double words.  If an invalid
**  address is loaded into SBR0, the processor disables the address translator and a
**  protection fault occurs (code 3 is returned in AC1).
**
**  Unfortunately, the exact meaning of "invalid address" in this context is not completely
**  clear.  To pass the ADEX diagnostics, it is sufficient to ensure that SBR0 has its "V" bit
**  set.  At the other extreme, it may be necessary to enable the ATU and then try to fetch
**  the next instruction to see whether or not the address is "valid".
**
**  Likewise, if a fault occurs, is SBR0 loaded?
*/
					ATUenable (CPU.SBR[0].V);
					setupAddrMasks();
					if (!CPU.ATU.enabled) PROTECTION_FAULT(3, PC);
					} NEXT

				case 3: /* ORFB  (OR REFERENCE BITS) */
/*
**  This instruction is undocumented.
**
**  The code here is derived from guesses generated from examining the behavior of the diagnostics.
**
**  This instruction retrieves the reference bits for a set of pages, ORs the bits into
**  memory, and clears the reference bits.
**
**  The reference bits are retrieved in pageframes of 16 bits. (16 pages)
**
**  BEFORE:
**
**	AC0 => One less than the number of pageframes to clear.
**	AC1 => Starting pageframe number.  (Page number with the low order 4 bits ignored.)
**	AC2 => Pointer to the memory array to receive the result.
**
**  AFTER:
**
**	AC0 => -1
**	AC1 => Updated pageframe number (AC1 + AC0 + 1)
**	AC2 => updated pointer (AC2 + AC0 + 1)
*/
					PRIVILEGED
					{
					int	 count	= WAC(0) + 1;
					unsigned frame	= (WAC(1) & EA_M_PFN) >> 4;
					unsigned bit	= frame << 4;
					unsigned ptr	= WAC(2);
					
					for (; count; count--, ptr++, frame++) {
						S_word bits = 0;
						unsigned mask = MSB16;
						for (; mask; mask >>= 1, bit++)
							if TEST_BIT(memRef, bit) {
								bits |= mask;
								CLEAR_BIT(memRef, bit);
							}
						SETMEM16(ptr, bits | GETMEM16(ptr));
					}
					SET_WAC(0,-1);
					SET_WAC(1, frame << 4);
					SET_WAC(2, ptr);
					}
					NEXT
			}
			UNIMPLEMENTED

		case 0x7C:
			if (acd) UNIMPLEMENTED
			switch (acs) {
				case 0: /* LMRF  */
					PRIVILEGED
					src = WAC(1) & EA_M_PFN;
					if (src < mmpu_mem_size) {
						dst = 0;
						if TEST_BIT(memRef, src) dst |= 1;
						if TEST_BIT(memMod, src) dst |= 2;
						CLEAR_BIT(memRef, src);
						SET_WAC(0, dst);
					}
					NEXT

				case 1: /* CRYTO */
					SET_CARRY(1);
					NEXT

				case 2: /* ISZTS */
					src = GETMEM32(WSP) + 1;
					SETMEM32 (WSP, src);
					if (!src) SKIP;
					NEXT

				case 3: /* DEQUE */ {
					register const unsigned head    = WAC(0);
					register       unsigned element = WAC(1);
					unsigned flink, xflink;
					unsigned blink, xblink;

					if (element == QUEUE_HEAD) element = GETMEM32(head+0);
					if (element != QUEUE_HEAD) {
						flink = GETMEM32(element+0);
						blink = GETMEM32(element+2);
						xflink = flink;
						xblink = blink;
						if (flink == QUEUE_HEAD) flink = head;
						if (blink == QUEUE_HEAD) blink = head;

						PROBE_MODIFY(element, 4);

						if (flink == blink) {
							PROBE_MODIFY(head, 4);
							SETMEM32(head+0, QUEUE_HEAD);
							SETMEM32(head+2, QUEUE_HEAD);
							SET_WAC(1, element);
						} else {
							PROBE_MODIFY(blink+0, 2);
							PROBE_MODIFY(flink+2, 2);
							SETMEM32(blink+0, xflink);
							SETMEM32(flink+2, xblink);
							SET_WAC(1, element);
							SKIP;
						}
						SETMEM32(element+0, QUEUE_HEAD);
						SETMEM32(element+2, QUEUE_HEAD);
					}
					} NEXT
			}
			UNIMPLEMENTED

		case 0x7D:
			if (acd) UNIMPLEMENTED
			switch (acs) {
				case 0: /* SMRF  */
					if (! CPU.ATU.enabled) NEXT
					PRIVILEGED
					src = WAC(0);			/*  bits	*/
					dst = WAC(1) & EA_M_PFN;	/*  PFN		*/
					if (dst < mmpu_mem_size) {
						(src & 1) ? SET_BIT (memRef, dst) : CLEAR_BIT (memRef, dst);
						(src & 2) ? SET_BIT (memMod, dst) : CLEAR_BIT (memMod, dst);
					}
					NEXT

				case 1: /* CRYTZ */
					SET_CARRY(0);
					NEXT

				case 2: /* DSZTS */
					src = GETMEM32(WSP) - 1;
					SETMEM32 (WSP, src);
					if (!src) SKIP;
					NEXT

/*
**  We don't implement a system state area.
**
**  For a system without a state area (SSPT_pages = -1), this instruction is a NOP.
**
**  If a system has a state area (SSPT_pages >= 0) return the value in AC1.
*/
				case 3: /* SSPT  */
					PRIVILEGED
					if (SSPT_pages >= 0) {
					    SET_WAC(1, SSPT_pages);
					}
					NEXT
			}
			UNIMPLEMENTED

		case 0x7E:
			if (acd) UNIMPLEMENTED
			switch (acs) {
				case 0: /* LPHY  */ {
					unsigned PTE;	/*  PTE value (AC0) */
					unsigned PTEa;	/*  PTE address	    */
					SBRtype *sbr;

					src = WAC(1);
					if (!CPU.ATU.enabled) NEXT
					INWARD_FAULT_CHECK ((unsigned) src & (MV_VA_M_RING | EA_M_ADDRESS))

					/*
					**  The following code implements most of the logic of ATUlocatePTE,
					**  but without any faulting.  Conditions that would cause a fault
					**  result in NEXT.
					**
					**  NOTE: When doing a two level lookup, it is very important that
					**  the first PTE be stored in AC0.  If the lookup of the second PTE
					**  fails (perhaps because it is not in memory), there is code in AOS/VS
					**  that depends on finding the first PTE.
					*/
#define NEXTx goto LPHY_Failure;
					sbr = CPU.SBR + MV_VA_RING(src);

					if (!sbr->V) NEXT

					if (sbr->L) {
					    PTEa = sbr->PTF | ((src & MV_VA_M_PL2) >> (MV_VA_S_PL2 - 1));
					    if (PTEa >= physicalMemorySize) NEXTx
					    PTE = mem32(PTEa);
					    SET_WAC(0, PTE);
					    if (!(PTE & MV_PTE_M_V)) NEXT
					    if (!(PTE & MV_PTE_M_M)) NEXT
					    if ((PTE & MV_PTE_M_PPA) >= (unsigned)mmpu_mem_size) { PTEa = PTE; NEXTx }
					    PTEa = ((PTE & MV_PTE_M_PPA) << 10) | ((src & MV_VA_M_PL1) >> (MV_VA_S_PL1 - 1));

					} else {
					    if (src & MV_VA_M_PL2) NEXT
					    PTEa = sbr->PTF + ((src & MV_VA_M_PL1) >> (MV_VA_S_PL1 - 1));
					}
					if (PTEa >= physicalMemorySize) NEXTx
					dst = mem32(PTEa);
	
					SET_WAC(0, dst);
					if (!(dst & MV_PTE_M_V)) NEXT
    					if (!(dst & MV_PTE_M_M)) NEXT
					SET_WAC(2, ((dst & MV_PTE_M_PPA) << 10) | (src & MV_VA_M_OFFSET));

					SKIP;
					NEXT

LPHY_Failure:
printf ("\nLPHY failure: PTEa = %08.8X\n", PTEa);
NEXT
					}

				case 1:	/* CRYTC */
					SET_CARRY(CARRY_VALUE(0,1));
					NEXT

				case 2: /* ENQH  */ {
					register const unsigned head    = WAC(0);
					register const unsigned element = WAC(2);

					PROBE_MODIFY(element,4);

					/*
					**  Handle an empty queue specially.
					*/

					if (GETMEM32(head+0) == QUEUE_HEAD) {
						PROBE_MODIFY(head, 4);
						SETMEM32(head+0, element);
						SETMEM32(head+2, element);
						SETMEM32(element+0, QUEUE_HEAD);
						SETMEM32(element+2, QUEUE_HEAD);
					} else {
						unsigned flink, xflink;
						unsigned blink, xblink;

						if (WAC(1) == QUEUE_HEAD) {
							flink = GETMEM32(head+0);
							blink = QUEUE_HEAD;
						} else {
							flink = WAC(1);
							blink = GETMEM32(flink+2);
						}

						xflink = flink;
						xblink = blink;

						if (flink == QUEUE_HEAD) flink = head;
						if (blink == QUEUE_HEAD) blink = head;

						PROBE_MODIFY(flink+2, 2);
						PROBE_MODIFY(blink+0, 2);

						SETMEM32(element+0, xflink);
						SETMEM32(element+2, xblink);

						SETMEM32(blink+0, element);
						SETMEM32(flink+2, element);

						SKIP;
					}
					} NEXT
			}
			UNIMPLEMENTED

		case 0x7F:
			if (acd) UNIMPLEMENTED
			switch (acs) {

			case 0: /* WDPOP */ {

/*
**  A page fault may occur on any memory access.  When this occurs, the instruction is
**  immediately interrupted.
** 
**  The current machine state is then saved in the context block and execution dispatches
**  to the page fault handler.
** 
**  At some time in the future, hopefully once the cause of the page fault has been resolved,
**  an attempt to resume/restart the interrupted instruction may be done with the WDPOP
**  instruction.
** 
**  The information passed between a page fault and the WDPOP instruction is stored in a
**  context block.  The format of this data is only loosely defined, is machine model and
**  firmware rev specific, and should only be read at documented locations.  Furthermore,
**  the context block should not normally be modified.
** 
**  Note that the WDPOP instruction should ONLY be executed with a context block generated
**  from a page fault.  As the context block is very machine model/firmware rev specific,
**  no attempt should be made to create a context block and then execute WDPOP.  Any such
**  execution would be undefined.
** 
**  The exact execution of WDPOP is unspecified.  As long as WDPOP correctly restores the
**  machine state to allow the previously failed memory access to be reattempted, and allows
**  the execution of the instruction to complete as if it had never faulted, everything should
**  be good.
** 
**  Note that we just mention instruction completion.  We do not specify exactly how the
**  instruction is reattempted.
** 
**  In fact, MV processors and eMV handle this differently.
** 
**  MV processors are microcoded. When a page fault occurs, the MV saves the internal micro
**  state and current step in the microcode.  When WDPOP executes, processing RESUMEs at the
**  interrupted step in the microcode, which may be mid-instruction.
** 
**  eMV does not have the same fine level of granularity provided by microcode.  For the most
**  part, eMV instruction emulation is designed so that no "problematic" results are saved
**  until after all memory accesses are resolved.  This assures that if a page fault occurs,
**  there is no processor state that prevents WDPOP from RESTARTing the instruction that
**  faulted.
**
**  Note the phrase "For the most part" above.  For the instructions where it is not possible
**  (or practical) to save all results until after all memory accesses are resolved, the
**  FAULT_CONTEXT facility is used for special handling when a page fault occurs.
**
**  There is another problem that may occur with eMV instruction emulation.  After an instruc-
**  tion's execution has completed, there may be fault checks.  For example, stack underflow,
**  fixed point overflow, etc.  At this point, the results from the instruction have been
**  stored.  If a page fault occurs in the fault handler, we do not want to restart the
**  execution of the instruction as that could generate incorrect results.
**
**  For example, consider the case where a page fault occurs when pushing a fixed point overflow
**  fault after a WADD.  At this point, the result of the addition has been saved.  If WDPOP
**  were to restart the instruction, the addition would be done a second time, generating
**  incorrect results.
**
**  For this case, eMV stores FIP (Fault In Progress) information in the page fault context
**  block.  When WDPOP processes a context block with FIP information, instead of restarting
**  the instruction, WDPOP just executes the fault handler.  This generates the correct results.
**
**  One consequence of the eMV implementation as opposed to the MV implementation of page faults
**  has to do with the working set size.  Since the MV resumes instruction execution, the MV may
**  be able to execute with a working set as small as one page.  In this case, each memory
**  access may generate a page fault, but as each fault is resolved, the instruction execution
**  should continue to progress.
**
**  Since eMV restarts instruction execution, eMV requires that all pages touched by the
**  instruction be in the working set before the instruction can complete.
**
**  For most normal processing, this distinction is not a problem as a well designed OS tries
**  to keep needed pages in the working set.
**
**  When running MVSYSTEMX however, this can be a problem.  MVSYSTEMX has various paging
**  parameters controlled by the WEIGHT command.  Paging is enabled with LIGHT, MODERATE, or
**  HEAVY.
**
**  The LIGHT setting is similar to the behavior of a reasonable OS.  This is the best setting
**  to use with eMV.
**
**  The MODERATE setting mostly works with eMV.  However, this setting tends to generate
**  "TASK HUNG" messages.  The assumption is that with this setting the working set is small
**  enough that when a page is brought into the working set because of a page fault, some other
**  page required by the instruction (or perhaps the same page) may be faulted back out of the
**  working set before execution resumes.  This is probably also affected by tasking activity.
**  If this happens too much, the task does not progress, generating the "TASK HUNG" message.
**
**  The HEAVY setting does not seem to work with eMV at all.  This setting seems to use working
**  sets too small for eMV.
*/			
			    MVREG32 newPC;
			    MVREG32 oldPC;
			    unsigned eMVctx = 0;

			    PRIVILEGED

			    /*
			    **  Touch all required memory to force any faults.
			    **
			    **  NOTE:   Things should be set up so that WDPOP
			    **	    can NEVER page fault as that would result
			    **	    in the context block being overwritten and
			    **	    the previous context being lost.
			    */

			    src   = GETMEM32(PZ_ContextBlock);
			    dst   = GETMEM32 (src+ 0);
			    newPC = GETMEM32 (src+10 + context.regOffset);
			    oldPC = GETMEM32 (src    + context.PCoffset);

			    eMVctx = GETMEM16(src + context.eMV + 0);

			    if (eMVctx & CTX_M_BUMPPC)
				newPC++;

			    SET_PSR (dst >> 16);

			    SET_WAC(0, GETMEM32(src+ 2 + context.regOffset));
			    SET_WAC(1, GETMEM32(src+ 4 + context.regOffset));
			    SET_WAC(2, GETMEM32(src+ 6 + context.regOffset));
			    SET_WAC(3, GETMEM32(src+ 8 + context.regOffset));

			    SET_CARRY(newPC & MSB32);

			    changeRing (newPC, TRUE);
			    SET_WPC (newPC);
//%%%			    vc_hist_WDPOP (newPC);

/*
**  If we have FIP (Fault In Progress) information, reprocess the fault instead of
**  restarting the instruction.
*/
			    if GETFLD(CTX,FIP,eMVctx) {
				S_word FIParg = GETFLD(CTX,FIP_ARG,eMVctx);
/*
**  Restore the end of instruction context for the faulted instruction.
*/
				lastPC = newPC & ~MSB32;
				changeRing (oldPC, TRUE);
				uSET_WPC (oldPC);

				FAULT_SANITY_SETUP  // Pretty much everything has changed.

				switch GETFLD(CTX,FIP,eMVctx) {

				case CTX_FIP_FIXED: 
				    if (FIP.trace) {
					fprintf (EMULATE_FP, "\n<WDPOP: FIP: FIXED>\n"); 
				    }
				    FIP.fixed++;
				    fixedPointOverflowFault();
				    break;

				case CTX_FIP_STACK:
				    if (FIP.trace) {
					fprintf (EMULATE_FP, "\n<WDPOP: FIP: STACK(%d)>\n", FIParg); 
				    }
				    FIP.stack++;
				    wideStackFault(FIParg);
				    break;

				case CTX_FIP_FLOAT:
				    if (FIP.trace) {
					fprintf (EMULATE_FP, "\n<WDPOP: FIP: FLOAT>\n"); 
				    }
				    FIP.fp++;
				    goto fpu_fault;

				default:
				    printf("WDPOP: FIP = %04X\n", eMVctx);
				    break;
				}
			    }
			    } NEXT

			case 1: /* WLMP  */ {
			    const int channel = (WAC(0) >> 11) & 7;
			    PRIVILEGED
			    HONOR_PENDING_INTERRUPT
//			    printf ("WLMP: slot=%04o, count=%d\n", WAC(0), AC1);
			    for (acs = WAC(0) & 03777, acd = AC1 & LW_MASK, src = WAC(2);
					acd; acs++, acd--, src+=2) {
				IOC_LMP (acs, channel, GETMEM32(src));
				DIO_INTR_DCHR
			    }
			    SET_WAC(0, acs | (channel << 11));
			    SET_WAC(1, acd);
			    SET_WAC(2, src);
			    } NEXT

			case 2: /* ENQT  */ {
			    register const unsigned head    = WAC(0);
			    register const unsigned element = WAC(2);

			    PROBE_MODIFY(element,4);

			    /*
			    **  Handle an empty queue specially.
			    */

			    if (GETMEM32(head+0) == QUEUE_HEAD) {
				PROBE_MODIFY(head, 4);
				SETMEM32(head+0, element);
				SETMEM32(head+2, element);
				SETMEM32(element+0, QUEUE_HEAD);
				SETMEM32(element+2, QUEUE_HEAD);
			    } else {
				unsigned flink, xflink;
				unsigned blink, xblink;

				if (WAC(1) == QUEUE_HEAD) {
				    blink = GETMEM32(head+2);
				    flink = QUEUE_HEAD;
				} else {
				    blink = WAC(1);
				    flink = GETMEM32(blink+0);
				}

				xflink = flink;
				xblink = blink;

				if (flink == QUEUE_HEAD) flink = head;
				if (blink == QUEUE_HEAD) blink = head;

				PROBE_MODIFY(flink+2, 2);
				PROBE_MODIFY(blink+0, 2);

				SETMEM32(element+0, xflink);
				SETMEM32(element+2, xblink);

				SETMEM32(blink+0, element);
				SETMEM32(flink+2, element);

				SKIP;
			    }
			    } NEXT
			}
	}
	/*  make this unimplemented MV instruction?  */

	UNIMPLEMENTED

/*
**  Handle a DERR instruction.
*/

DERR: {
	const MVREG32 sp = WSP;
	const int handler = GETMEM16(PZ_REF(PZ_DERRhandler));
	const int code = ((inst >> 10) & 0x1C) | ((inst >> 4) & 0x03);

	EMULATE_TRACE_FAULT ("DERR", code);
	SETMEM32 (sp+2, PC-1);
	SETMEM32 (sp+4, code);
	FAULT_SANITY_SAVE
	SET_PC(handler & ~MSB16);
	SET_WSP(sp+4);
	FAULT_SANITY_RESTORE
	if (handler & MSB16) CHECK_WIDE_STACK_OVERFLOW;
} NEXT


/*
**  Handle an xCALL instruction.
*/

xCALL: {
	MVREG32 newPC = EA;
	const MVREG32 newRing = newPC & MV_VA_M_RING;
	MVREG32 oldPC;

	FETCH(src);
/*
**  An outward ring crossing is illegal.
*/
	if (newRing > EA_CURRENT_RING) PROTECTION_FAULT (7, newPC)

	SET_WAC(3, PC);
	oldPC = PC;
/*
**  For an inward ring crossing, the newPC is a gate reference.
**
**  Note that we compare against the effective ring.  If the call was indirect through
**  a pointer in an outer ring, it is possible for this to be a gate call to the
**  current ring, i.e., an intra-ring call.
*/
	if (newRing < EA_EFFECTIVE_RING) {
		unsigned gate;
		unsigned srcSP;
		unsigned PSRargs;
		const unsigned refRing = EA_EFFECTIVE_RING;
/*
**  Get the gate pointer from the destination segment.  Note that if the segment
**  is not valid, this will trigger a validity fault.
**
**  However, we must suppress inward access faults to do the validity check.
*/
		SUPPRESS_INWARD_FAULT

		dst = GETMEM32 (newRing | PZ_WGP);
		gate = GETMEM16 (dst+1);
/*
**  Now check the gate for validity.
**
**  First, the gate number must be valid.
*/
		if (gate <= (newPC & LW_MASK)) PROTECTION_FAULT (6, newPC)
		gate = GETMEM32 (dst + ((newPC+1) & LW_MASK) * 2);
/*
**  Second, the gate bracket must be valid.
*/
		if ((gate & MV_VA_M_RING) < refRing) PROTECTION_FAULT (6, newPC)
/*
**  If everything looks good, generate the new effective address.
*/
		newPC = newRing | (gate & EA_M_ADDRESS);
/*
**  Get the argument count.
*/
		if (src & MSB16) {
			src = GETMEM32(WSP) & 0x7FFF;
			SET_WSP(WSP-2);
			CHECK_WIDE_STACK_UNDERFLOW
		}
		srcSP = WSP - (src-1)*2;
/*
**  Transition to the new ring/address.
*/
		changeRing (newRing, FALSE);
		uSET_WPC(newPC);
/*
**  Verify that we will not have a stack overflow when copying argument to the
**  new ring.
**
**  If no problems occur, we will be executing in the new ring with our
**  frame pointer pointing to the old ring.  However, if we need to process
**  a type 2 stack fault in the new ring, the frame pointer needs to be
**  loaded from the new ring.  This isn't documented anywhere, but is required
**  by the E80ATUV7 test in ADEX 15.0.
*/
		if (WSP + src*2 + 2 > WSL) {
			SET_WFP (GETMEM32(PZ_REF(PZ_WFP)));
			FAULT_SANITY_SETUP  /*  too much changed  */
			wideStackFault(2);
		}
/*
**  Copy the arguments from the outer stack to the inner.
**
**  NOTE: All stack limit validation has already been done.
*/
		PSRargs = (PSR_MEM << 16) | src;
		for (dst = WSP+2; src; src--, dst += 2, srcSP += 2) {
			unsigned datum;
			datum = GETMEM32(srcSP);
			SETMEM32 (dst, datum);
		}
		SETMEM32 (dst, PSRargs);
		SET_WSP(dst);
	} else {
/*
**  If the argument count MSB=0, push a PSR/count word.
**  Otherwise, the count is already on the stack.  Store the PSR.
*/
	    if (src & MSB16) {
		SETMEM16(WSP, PSR_MEM);
        	SET_WPC(newPC);
	    } else {
		register int sp = WSP+2;
		SETMEM32(sp, (PSR_MEM << 16) | src);
	        SET_WPC(newPC);
		SET_WSP(sp);
	    }
	}
	SET_WAC(3, oldPC);
	CLEAR_OVR;
	FAULT_SANITY_UNMODIFIED(WSP);
	CHECK_WIDE_STACK_OVERFLOW
} NEXT


/*
**  Handle XVCT, either as an instruction or from an interrupt.
*/

XVCT: {

/*
** First, check whether this is a base-level or intermediate-level interrupt.
*/
	src = GETMEM16(PZ_IntLevel);
	SETMEM16(PZ_IntLevel, src+1);

	if (!src) {	/*  base-level  */
		const unsigned VecSP = GETMEM16(PZ_VecSP);

		SETMEM32(VecSP + 2, WFP);
		SETMEM32(VecSP + 4, WSP);
		SETMEM32(VecSP + 6, WSL);
		SETMEM32(VecSP + 8, WSB);
		src = GETMEM16(PZ_WStackFault);
		SETMEM32(VecSP +10, src);

		SET_WSB(VecSP);
		SET_WSP(VecSP+10);
		SET_WFP(VecSP);
		SET_WSL(GETMEM16(PZ_VecSLimit));
		SETMEM32(PZ_WSB, WSB);
		SETMEM32(PZ_WSL, WSL);

		src = GETMEM16(PZ_VecFault);
		SETMEM16(PZ_WStackFault, src);

	}
	PUSH_BLOCK_SAVE (WSP, XVCT_PC, 0);

	/*  now do final interrupt processing  */

	FETCH(src);
	if (src & MSB16) src = PZ16Vector(src);
		{
		unsigned device = inta() & 0077; /* in case no device outstanding */
		unsigned DCT = GETMEM32(src + (device * 2)) & ~MSB32;
		unsigned oldMask = GETMEM16(src-2);
		unsigned newMask = GETMEM16(DCT+3);
		unsigned mask;
#if 0
//		if (cpu_trace)
			{
			switch (device) {
			case 014:
			case 043:
			case 011:
			case 027:
				break;
			default:
				printf ("\nXVCT(%o)\n", device);
			}
		}
#endif
//%%%		vc_hist_interrupt (device);

		mask = oldMask | newMask;

		SETMEM32(WSP+2, oldMask);
		SET_WSP(WSP+2);
		SETMEM16(src-2, mask);
		mask_out (mask ) ;

		SET_WAC(0, mask);
		SET_WAC(1, device);
		SET_WAC(2, DCT);

		SET_WPC(GETMEM32(DCT));
		SET_PSR(GETMEM16(DCT+4));
	}

	FAULT_SANITY_SETUP  /*  too much changed - don't do a sanity check  */
	CHECK_WIDE_STACK_OVERFLOW;
} NEXT_NO_INTERRUPT

#endif /*  TARGET_MV  */

		}	/*  end of ALU and Eclipse instruction code  */

		NEXT		/*  (this should -never- be executed!)  */
		}	/*  end of 256-case switch statement  */

	// keep compiler happy + we should never come here in this rev...

	EMULATE_EXIT ( SCPE_NOFNC )
	}	/*  end of 'execute'  */


	/*--------------------------------------------------------------*/
	/*			     cpu_iorst				*/
	/*--------------------------------------------------------------*/

static int cpu_iorst( void )
	{
	/*--------------------------------------------------------------*/
	/*  reset the cpu(!)						*/
	/*								*/
	/*	1)  clear busy flags					*/
	/*	2)  clear done flags					*/
	/*	3)  clear interrupt mask				*/
	/*	4)  clear interrupt flags				*/
	/*	5)  set memory size to 32 KW				*/
	/*								*/
	/*	Do NOT touch memory MAP (MMU or MMPU) if it exists!	*/
	/*	Do NOT touch ION flag (the S and C pulse do this)	*/
	/*--------------------------------------------------------------*/

	_WH_UNUSED_( devp )

	dev_busy  &= ~(INT_DEV) ;	/*  clear all busy flags	*/
	dev_done  &= ~(INT_DEV) ;	/*  clear all done flags	*/
	dev_masked = 0 ;		/*  clear internal mask flags	*/
	DEV_CLEAR_INTR( INT_DEV ) ;	/*  clear all interrupt flags	*/
	/*
	 * DEV_CLEAR_INTR( INT_ION )
	 * DEV_SET_INTR( INT_NO_ION_PENDING )
	 */

	mask_out( 0 ) ;			/*  clear interrupt mask bits	*/
        				/*  (DG version)		*/
	mem_mask = 0x7FFF ;		/*  reset to 32KW support	*/

	/*  not sure if completely DG compatible - clear all other non-	*/
	/*  map exception conditions (INT_MAP, INT_SINGLE_CYCLE and	*/
	/*   INT_NO_ION_MMPU_DEFER should be handled by any possible	*/
	/*   MAP code if we are a mapped machine, otherwise they should	*/
	/*   even be set).						*/

	DEV_CLEAR_INTR( (INT_TRAP | INT_ECC | INT_mNOVA_RTC | INT_STACK_FAULT) ) ;

//%%%  #if defined(TARGET_MV)

	/*  For the MV, the IOC must also be reset.			*/

	if (CPU_IS_ANY_MV)
		{
//%%%		setCPUstate();
		IOC_Reset() ;
		SET_PSR(0) ;
		}

//%%%  #endif  /*  TARGET_MV  */

	/*  What about FPU support - reset anything on certain CPUs?	*/
	/*  Leave that to the FPU reset code if defined.		*/

	if (CPU_IS_ANY_ECLIPSE)
		{ fpu_reset() ; }	/*  Eclipse - reset FPU		*/
	mmpu_reset() ;
	DEV_UPDATE_INTR	;		/*  make sure ints are updated	*/
	return ( SCPE_OK ) ;
	}


	/*------------------------------------------------------*/
	/*			cpu_reset			*/
	/*------------------------------------------------------*/

static t_stat cpu_reset (DEVICE * devp)
	{
	return ( SCPE_OK ) ;			//%%% %%% %%% %%% %%%
	}


	/*------------------------------------------------------*/
	/*			cpu_init			*/
	/*------------------------------------------------------*/

static int cpu_init( void )
	{
	int32		i ;

	//%%% difference between eMV io_reset() and SimH reset
	//%%% <gak!>
	//%%%
	//%%% assume special PIO DIC <ac>,CPU instruction that
	//%%% should only affect devices, not our CPU state...
	//%%% (clean this crap up, ok?)

	/*
	** if model changed
	** if MAP changed
	** if FPU changed
	** if <anything else> changed
	*/
	if (cpu_name == NULL)
		{ cpu_set_model (NULL, DEFAULT_CPU, NULL, NULL) ; }

//%%%	if (DIO_INIT(NULL) < 0)				/*$$$ special DIO code  */
//%%%		{ return ( SCPE_IERR ) ; }
//%%%	DIO_IORST ;

	/*### map_reset() ; in here or let map code handle it? */
	if (CPU_IS_ANY_ECLIPSE)
		{
		/* Eclipse does not use separate device as FPU,	*/
		/* so must reset him as a part of the CPU	*/
//%%%		fpu3_reset() ;		/* (use Nova routine for consistency) */
		}
	dev_done	= 0 ;				/* device done flags */
	dev_busy	= 0 ;				/* device busy flags */
	dev_noint	= 0 ;				/* device does not cause interrupts */
	dev_masked	= 0 ;				/* int disable flags */
	dev_intr	= 0 ;				/* interrupt requests */
	pimask		= 0 ;				/* no interrupts are masked */
	pwr_low		= 0 ;				/* no power fail */
	AMASK		= 077777 ; 			/* 32KW mode */
	pcq_r		= find_reg ("PCQ", NULL, &cpu_dev);
	if (! pcq_r)
		{ return ( SCPE_IERR ) ; }
	pcq_r->qptr	= 0;
	sim_brk_types	= SWMASK ('E') | SWMASK('I') ;	/* all breakpoint types supported */
	sim_brk_dflt	= SWMASK ('E') ;		/* set default breakpoint type */

	i = (MEMSIZE > 0)
		? MEMSIZE
		: (4 * 1024 * 1024) ;			/* <crock!> */
	mmpu_init( i, mem_none ) ;
	fpu_reset() ;
		//%%%
		IOC_Reset ();
		SET_PSR(0);
		//%%%
		if (IOC_count < 1) IOC_count = 1;
		if (IOC_count > IOC_COUNT) IOC_count = IOC_COUNT;
		for (i = 0        ; i < IOC_count; i++) IOC[i].enabled = TRUE ;
		for (i = IOC_count; i < IOC_COUNT; i++) IOC[i].enabled = FALSE ;

	return ( SCPE_OK ) ;
	}





	/*------------------------------------------------------*/
	/*			  cpu_ex			*/
	/*------------------------------------------------------*/

static t_stat cpu_ex (t_value * vptr, t_addr addr, UNIT * uptr, int32 sw)
	{
	// for debug: pc
	if (addr < MEMSIZE)
	    if (NULL != vptr)
		{
//%%%		*vptr = (S_word) PHYS_READ( addr ) ;
		*vptr = GETMEM( addr ) ;
		return ( SCPE_OK ) ;
		}
	return ( SCPE_NXM ) ;
	}


	/*------------------------------------------------------*/
	/*			  cpu_dep			*/
	/*------------------------------------------------------*/

static t_stat cpu_dep (t_value val, t_addr addr, UNIT * uptr, int32 sw)
	{
	// for debug: pc
	if (addr >= MEMSIZE)
		{ return ( SCPE_NXM ) ; }
//%%%	PHYS_WRITE( addr, val ) ;
	SETMEM( addr, val ) ;
	return ( SCPE_OK ) ;
	}



		/*--------------------------------------*/
		/*	       get_model_entry		*/
		/*--------------------------------------*/

	static CPU_TAB_ENTRY * get_model_entry (int32 model)
		{
		CPU_TAB_ENTRY *	tp ;

		/* find CPU table entry for specified CPU model */

		for ( tp = cpu_table ; tp->o_model != 0 ; ++tp )
		    if (tp->o_model == model)
			{ return ( tp ) ; }
		return ( NULL ) ;
		}


		/*--------------------------------------*/
		/*	       get_mtab_entry		*/
		/*--------------------------------------*/

	static MTAB * get_mtab_entry (int32 model)
		{
		MTAB *	tp ;

		/* find CPU MOD table entry for specified CPU model */

		for ( tp = cpu_mod ; tp->mstring != NULL; ++tp )
		    if (tp->match == model)
			{ return ( tp ) ; }
		return ( NULL ) ;
		}



		/*--------------------------------------*/
		/*		 sizeit			*/
		/*--------------------------------------*/

	static int32 sizeit( char * cptr )
		{
		int32	d ;
		char *	p ;

		/* convert ASCII numeric string to unsigned integer
		** (assumed to specify the number of 1K words of main memory)
		**
		**  {0..9}... [ ['K'|'k' ['W'|'w'|'B'|'b] ] ]
		**            [ ['M'|'m' ['W'|'w'|'B'|'b] ] ]
		**
		** return:	 0 ... MAXMEMSIZE
		**		-1 = conversion, out-of-range, or format error
		**		K, KW, KB, M, MW, and MB suffix recognized
		*/
		if (! cptr )
			{ return ( -1 ) ; }
		d = 0 ;
		for (p = cptr; (*p); ++p)
			{
			if (isdigit(*p))
				{
				//### check for sign change too in case of int overflow
				d = (d * 10) + (unsigned)((unsigned char) *p - (unsigned char) '0') ;
				}
			else if ((*p == 'K') || (*p == 'k'))
				{
				d = d * 1024 ;
				++p ;
				if ((*p == 'W') || (*p == 'w'))
					{
					if (*(++p) != '\0')
						{ return ( -1 ) ; }
					break ;
					}
				else if ((*p == 'B') || (*p == 'b'))
					{
					if (*(++p) != '\0')
						{ return ( -1 ) ; }
					d = d >> 1 ;
					break ;
					}
				else if (*p !=  '\0')
					{ return ( -1 ) ; }	/* bad character */
				else
					{ break; }
				}
			else if ((*p == 'M') || (*p == 'm'))
				{
				d = d * (1024 * 1024) ;
				++p ;
				if ((*p == 'W') || (*p == 'w'))
					{
					if (*(++p) != '\0')
						{ return ( -1 ) ; }
					break ;
					}
				else if ((*p == 'B') || (*p == 'b'))
					{
					if (*(++p) != '\0')
						{ return ( -1 ) ; }
					d = d >> 1;
					break;
					}
				else if (*p != '\0')
					{ return ( -1 ) ; }
				else
					{ break ; }
				}
			else
				{
				return ( -1 )  ;  /* unknown character */
				}
			}
		/* (use "reasonableness" test here based on max CPU memory size) */
		return ( (d > MAXMEMSIZE) ? -1 : d ) ;
		}


	/*------------------------------------------------------*/
	/*			cpu_set_size			*/
	/*------------------------------------------------------*/

static t_stat cpu_set_size (UNIT * uptr, int32 val, CONST char * cptr, void * desc)
	{
	/* 'val' is total words of main memory */

	if (cptr != NULL)
		{ val = sizeit( (char *) cptr ) ; }
	if ((val < 0) || (val > MAXMEMSIZE))
		{ return ( SCPE_ARG ) ; }
	if (mmpu_init(val,mem_none) < 0)
		{ return ( SCPE_MEM ) ; }
	// (What about [re-]setting up map in this code?)
	return ( SCPE_OK ) ;
	}


	/*------------------------------------------------------*/
	/*			cpu_dsp_size			*/
	/*------------------------------------------------------*/

static t_stat cpu_dsp_size( FILE * fp, UNIT *uptr, int32 val, CONST void * desc)
	{
	char *	cp ;

	cp = (char *) desc ;
	if (fp)
	  if (val & cpu_options)
	    if (cp)
		{
		/* quirky SimH SCP interface - print our option plus space,
		** return SCPE_ARG rather than SCPE_OK so SCP does not do 
		** wonky spacing for us
		*/
		fprintf( fp, "%s ", cp ) ;
		return ( SCPE_ARG ) ; //### SCPE_OK ) ;
		}
	return ( SCPE_ARG ) ;
	}


	/*------------------------------------------------------*/
	/*			cpu_set_model			*/
	/*------------------------------------------------------*/

static t_stat cpu_set_model (UNIT * uptr, int32 val, CONST char * cptr, void * desc)
	{
	CPU_TAB_ENTRY *	ctp ;
	MTAB *		mtp ;
	t_stat		t ;
	char		v[40] ;

	/* WARNING: only change environment if CPU type changes -
	**		any other subsequent changes are retained
	**		and do not get returned to default value(s)!
	*/

	t   = SCPE_IERR ;
	ctp = get_model_entry( val ) ;
	mtp = get_mtab_entry ( val ) ;
	if ((ctp != NULL) && (mtp != NULL))
		{
		/* found our guy! */
/*
**		if (val == cpu_model)
**			{ return ( SCPE_OK ) ; }
*/
		cpu_name	= mtp->mstring ;
		cpu_model	= val ;
		cpu_model	= ctp->o_cpu_model ;
		firmware	= ctp->o_firmware ;
		fpu_model	= ctp->o_fpu_model ;
		cpu_optmask	= ctp->o_optmask ;
		cpu_options 	= ctp->o_optdflt ;
		cpu_unit.flags	= (cpu_unit.flags & ~(UNIT_OPTS_MASK)) | val | cpu_options ;
		cpu_unit.flags	= (cpu_unit.flags & ~(UNIT_OPTS_MASK)) | val | cpu_options ;
		sprintf( &v[0], "%d", ctp->o_memsize ) ;
		t		= cpu_set_size (&cpu_unit, 0, &v[0], NULL ) ;
		autoIndexTop	= ctp->o_autotop ;
		fpu_model	= ctp->o_fpu_model ;	/* $$$ FPU model # - cheat for now */
		CTXcontrol	= ctp->o_ctx ;		/* fault handling context block type */

		/*
		** new high-level config options are now in global variables
		** so set up the low-level details...
		*/
		AMASK 		= 077777 ;			/* default to initial 32KW mode */

		/* set up all default options */

	//%%%	cpu_update_fpu (cpu_model, cpu_options) ;	/* set up FPU */
	//%%%	cpu_update_map (cpu_model) ;			/* set up MAP */
	//%%%	cpu_set_opt_devs ( cpu_model, cpu_options ) ;	/* set up default CPU devices */

		if (cpu_init() != SCPE_OK) 	//%%% (mmpu_init() called by cpu_init()) */
			return ( SCPE_ARG ) ;
 		cpu_iorst() ;
		setCPUstate() ;

		return ( (t) ? SCPE_ARG : SCPE_OK ) ;
		}
	return ( SCPE_ARG ) ;
	}


	/*------------------------------------------------------*/
	/*			cpu_dsp_model			*/
	/*------------------------------------------------------*/

static t_stat cpu_dsp_model( FILE * fp, UNIT *uptr, int32 val, CONST void * desc)
	{
	char *	cp ;
	int32	r ;

	r  = SCPE_IERR ;
	cp = (char *) desc ;
	if ((fp != NULL) && (cp != NULL))
		{
		/* quirky SimH SCP interface - print our option plus space,
		** return SCPE_ARG rather than SCPE_OK so SCP does not do 
		** wonky spacing for us
		*/
		fprintf( fp, "%s", cp ) ;
		r = SCPE_ARG ;	/* (secret SCP quirk: don't send trailing '\n' character) */
		}
	return ( r ) ;
	}




#ifdef	_NO_MORE_	//%%%


	/*==============================================================*/
	/*			      cpu_setup				*/
	/*==============================================================*/

PUBLIC cpu_setup( char * cname )
	{
	int	a, b ;
	String	tmp ;

	/*--------------------------------------------------------------*/
	/*  Set global 'cpu_cpu' value to the CPU  specified.		*/
	/*								*/
	/*  enter:	cname	CPU specification string [ptr]		*/
	/*								*/
	/*  return:	   -1	invalid or no cpu specification		*/
	/*		<> -1	updated 'cpu_cpu' value			*/
	/*								*/
	/*  Notes:	Global 'cpu_cpu' value is set;			*/
	/*		global 'mmpu_nonExistant' value set;		*/
	/*		global 'nullINTA' value set.			*/
	/*								*/
	/*		microNova and microEclipse [serial] I/O bus	*/
	/*		return all 1's when non-existent memory and	*/
	/*		INTA performed, 16-bit parallel bus returns	*/
	/*		all 0's for same requests.			*/
	/*--------------------------------------------------------------*/

	if (cname != NULL)
	    if (strlen(cname) < (STRING_SIZE-1))
		{
		strcpy( tmp, cname ) ;		/*  work on copy	*/
		strquote( tmp ) ;		/*  remove enclosing '"', '\'', '`'  */
		strrmv( tmp, ' ' ) ;		/*  remove all ' ' chars  */
		strrmv( tmp, '_' ) ;		/*  remove all '_' chars  */
		strrmv( tmp, '/' ) ;		/*  remove all '/' chars  */

		for ( a = 0 ; cpu_names[a].name != NULL ; a++ )
		    if (stricmp(tmp,cpu_names[a].name) == 0)
			{
			b = cpu_names[a].attribs ;
			CPU_CLEAR_BITS( ((cpu_cpu & _CPU_MODEL_MASK_) | b) )
			CPU_SET_BITS( (b=cpu_names[a].attribs) )
			autoIndexTop	= (b & _CPU_AUTOINDEX_)? 040 : 0 ;
			mem_none	= (b & _CPU_MICROBUS_ )?  -1 : 0 ;
			nullINTA	= (b & _CPU_MICROBUS_ )?  -1 : 0 ;
			CISenabled	= (b & _CPU_CIS_) != 0 ;
			EISenabled	= (b & _CPU_EIS_) != 0 ;
			IISenabled	= (b & _CPU_IIS_) != 0 ;
			/*
			mem_mask	= (b & _CPU_64KWFIXED_)? 0xFFFF : 0x7FFF ;
			 */
			return ( cpu_cpu ) ;
			}
		}
	return ( -1 ) ;
	}	/*  end of 'cpu_setup'  */

#endif	//%%%




/* Bootstrap routine for all DG Nova, Eclipse and MV CPUs (later than SuperNova).
** Standard Data General 32.-word bootstrap PROM contents starting at location 0
** (DG calls this "APL" - "Automatic Program Load")
*/

#define BOOT_START_DG	00000
#define BOOT_LEN_DG	(sizeof (boot_rom_dg) / sizeof (int))


static const int boot_rom_dg[] =
/*loc*/	{		/*   --- clever code from DG boot ROM ---	*/
/* 0*/	0062677,	/* 	IORST		;reset all I/O		*/
	0060477,	/* 	READS 0		;read SR into AC0	*/
	0024026,	/*	LDA 1,C77	;get dev mask		*/
	0107400,	/*	AND 0,1		;isolate dev code	*/
	0124000,	/*	COM 1,1		;- device code - 1	*/
	0010014,	/* LOOP:ISZ OP1		;device code to all	*/
	0010030,	/*	ISZ OP2		;I/O instructions	*/
	0010032,	/*	ISZ OP3					*/
/*10*/	0125404,	/*	INC 1,1,SZR	;done?			*/
	0000005,	/*	  JMP LOOP	;no, increment again	*/
	0030016,	/*	LDA 2,C377	;place JMP 377 into	*/
	0050377,	/*	STA 2,377	;location 377		*/
	0060077,	/* OP1: NIOS 77		;start device (NIOS 0)	*/
	0101102,	/*	MOVL 0,0,SZC	;test switch 0, 'low speed'? */
	0000377,	/* C377:  JMP 377	;no - jmp 377 & wait	*/
	0004030,	/* LOOP2: JSR GET+1	;get a frame		*/
/*20*/	0101065,	/*	MOVC 0,0,SNR	;is it non-zero?	*/
	0000017,	/*	  JMP LOOP2	;no, ignore		*/
	0004027,	/* LOOP4: JSR GET	;yes, get full word	*/
	0046026,	/*	STA 1,@C77	;store starting at 100	*/
			/*			;2's complement of word ct */
	0010100,	/* 	ISZ 100		;done?			*/
	0000022,	/*	  JMP LOOP4	;no, get another	*/
	0000077,	/* C77: JMP 77		;yes location ctr and	*/
			/*			;jmp to last word	*/
	0126420,	/* GET: SUBZ 1,1	; clr AC1, set carry	*/
			/* OP2:						*/
/*30*/	0063577,	/* LOOP3:SKPDN 77	;done?			*/
	0000030,	/*	  JMP LOOP3	;no  - wait		*/
	0060477,	/* OP3: DIAS 0,77	;yup - read in ac0	*/
	0107363,	/*	ADDCS 0,1,SNC	;add 2 frames swapped - got 2nd? */
	0000030,	/*	  JMP LOOP3	;no go back after it	*/
	0125300,	/*	MOVS 1,1	;yes swap them		*/
	0001400,	/*	  JMP 0,3	;return with full word	*/
/*37*/	0000000		/*	0		;<unused>		*/
	} ;


#define BOOT_START_DCC	00400
#define BOOT_LEN_DCC	(sizeof (boot_rom_dcc) / sizeof (int))

static const S_word boot_rom_dcc[] =
	{
	// Digital Computer Controls (DCC) "boot" code for PTR
	/* start at location 400 */
	/* (WARNING: assumes AC3 and carry are cleared on RESET) */

/* 400*/0063612,	// SKPDN PTR
	0000777,	//   JMP .-1
	0064512,	// DIAS 1,PTR
	0123067,	// ADDC 1,0,SBN
	0000773,	//   JMP .-5
	0041477,	// STA 0,NUM,3
	0175400,	// INC 3,3
	0014077,	// DSZ NUM
	0000766,	//   JMP .-12
/* 412*/0000102		// JMP 0102
	} ;


			/*--------------------------------------*/
			/*		boot_device		*/
			/*--------------------------------------*/

		static t_stat boot_device (DEVICE * dptr, int32 switches)
			{
			size_t	i ;

			/* Consolidated Device Boot Code
			**
			** SimH BOOT Command Line Switches:
			**
			**	<default>	load standard DG bootstrap code
			**	-D		add special DCC paper tape reader code
			**
			**	-N		No autostart (stop SimH after loading boot code into memory)
			**
			**  Warning:	DCC special boot code assumes CARRY and AC3 is cleared!!!
			**
			**  Note:	modifies global CPU Switch Register [SR]
			**
			*/
			// load standard Data General bootstrap

			for (i = 0 ; i < BOOT_LEN_DG ; i++)
				{ PHYS_WRITE( (BOOT_START_DG + i), boot_rom_dg[i] ) ; }
			saved_PC = BOOT_START_DG ;

			if (sim_switches & SWMASK('D'))
				{
				// DCC Bootstrap (PTR)

				for (i = 0 ; i < BOOT_LEN_DCC ; i++)
					{ PHYS_WRITE( (BOOT_START_DCC + i), boot_rom_dcc[i] ) ; }
				saved_PC = BOOT_START_DCC ;
				AC3   = 0 ;
				carry = 0 ;
				}
			swr = switches ;
			if (sim_switches & SWMASK('N'))
				{ return ( SCPE_STOP ) ; }

			mmpu_reset() ;
			setCPUstate() ;


			return ( SCPE_OK ) ;
			}


		/*----------------------------------------------*/
		/*		  cpu_boot_common		*/
		/*----------------------------------------------*/

	static t_stat cpu_boot_common (int32 unitno, DEVICE * devp, int32 pio_dch)
		{
		DIB *	dibp ;
		t_stat	r ;

		/* common DG APL (Automatic Program Load) bootstrap - PIO or DCH device  */

		dibp = devp->ctxt ;
		if (dibp == NULL)
			{ return ( SCPE_ARG ) ; }	/* what?  no context pointer? */
		r = devp->reset(devp) ;
		if (r != SCPE_OK)
			{ return ( r ) ; }
		/* (use dibp->dnum in case user has changed our original device code) */
		r = boot_device( devp, (((dibp->dnum) & 077) /* device code */ | pio_dch /* PIO or DCH device */) ) ;
		return ( r ) ;
		}


	/*==============================================================*/
	/*			    cpu_boot_pio			*/
	/*==============================================================*/

t_stat cpu_boot_pio (int32 unitno, DEVICE * devp)
	{
	/* DG APL (Automatic Program Load) bootstrap - PIO [programmed I/O] character device  */
	return ( cpu_boot_common(unitno, devp, 0 /* PIO character device */) ) ;
	}


	/*==============================================================*/
	/*			   cpu_boot_dch				*/
	/*==============================================================*/

t_stat cpu_boot_dch (int32 unitno, DEVICE * devp)
	{
	/* DG APL (Automatic Program Load) bootstrap - DCH [data channel] device  */
	return ( cpu_boot_common(unitno, devp, 0100000 /* DCH device */) ) ;
	}



	/*==============================================================*/
	/*			     trc_io_pre				*/
	/*==============================================================*/

void trc_io_pre( FILE * fp, L_word pulse, L_word code, L_word AC )
	{
	static char *	inst[8] = { "NIO", "DIA", "DOA", "DIB", "DOB", "DIC", "DOC", "SKP" } ;
	static char *	iop [4] = { " " , "S" , "C" , "P"  } ;
	static char *	skp [4] = { "BN", "BZ", "DN", "DZ" } ;
	char ** 	sp ;
	int32		datum ;

	code  = code  & 0x07 ;
	pulse = pulse & 0x03 ;
	sp    = iop ;
	if (code == 7)
		{ sp = skp ; }
	datum = /* PMEM_READ */ GETMEM( ((PC - 1) & addrMask_PC) ) ;
	fprintf( fp
		, (addrMask_PC >= 0xFFFF)
			? "\r\n     %011o / %06o  %s%s  = %06o, <%03o>  "
			: "\r\n     %06o / %06o  %s%s  = %06o, <%03o>  "
		, ((PC - 1) & addrMask_PC)
		, datum
		, inst[code]
		, sp[pulse]
		, AC
		, (datum & 077)
		) ;
	fflush(fp) ;
	}


	/*==============================================================*/
	/*			    trc_io_post				*/
	/*==============================================================*/

void trc_io_post( FILE * fp, L_word result )
	{
	fprintf( fp
		, "  [%5d | %06o]  "
		, ((result >> IOT_V_REASON) & 0x0FFFF)
		, (result & 0xFFFF)
		) ;
	fflush( fp ) ;
	}



//%%% mask_out and inta go to separate I/O module "someday"...

	/* New priority mask out */

	/* (optimize this MSKO / INTA code in "next rev") */

static void mask_out (int32 newmask)
	{
	int32 i;

	dev_masked = 0;
	for (i = DEV_LOW; i <= DEV_HIGH; i++)
	    if (newmask & dev_table[i].pi)
		{ dev_masked |= dev_table[i].mask ; }
//%%%	DIO_MSKO( newmask ) ;	/*  do it in hardware if supported	*/
	lastMSKO = newmask ;
	DEV_UPDATE_INTR ;
	}


	/* interrupt acknowledge */

	/* (optimize this MSKO / INTA code in "next rev") */


static int32 inta( void )
	{
	int32	iodata ;
	int32	i ;

        DEV_UPDATE_INTR ;
	iodata = (dev_intr & INT_DEV) & (-(dev_intr & INT_DEV)) ;
	//### (need to check for device can't interrupt us flag!!!) - optimize this "search" later, eh?
        for (i = DEV_LOW; i <= DEV_HIGH; i++)
	    if (iodata & dev_table[i].mask)
		{
		if ((i < 001) || (i > 076))
			{ i = i ; }
		return ( lastINTA = i ) ;
		}
//%%%	if ( (i=DIO_INTA) == -1 )
//%%%		{ i = 0 ; }
	i = i ;
	return ( lastINTA = dev_null_inta ) ;
	}


static int io_reset( Boolean clear_ion )
	{
	}


#ifdef _NOT_NOW_

	/*==============================================================*/
	/*			       io_reset				*/
	/*==============================================================*/

PUBLIC int emv_io_reset( Boolean clear_ion )
	{
	register Dev_def *	p ;
        register int		a ;

	/*--------------------------------------------------------------*/
	/*  Reset I/O device(s) defined and active in the system.	*/
	/*--------------------------------------------------------------*/

	dev_mask = 0 ;	/*  start with no masked out devices	*/
	for ( a = 0 ; (p=dev_active[a]) != NULL ; a++ )
	    if ( p->reset_routine != NULL )
		{
		/*------------------------------------------------------*/
		/*  do any cleanup action needed for active devices,	*/
		/*  (not those defined in the 'dev_init_table')		*/
		/*------------------------------------------------------*/

		(*p->reset_routine)( p ) ;
		}

	if ( IS_NULL_DEV(dev_table[63]) )
		{
		/*  CPU was not in table, so force I/O reset to CPU	*/
		/*  (i.e. CPU "device" was not enabled by user)		*/

		(*cpu_dev.reset_routine)( &cpu_dev) ;
		}

	if ( clear_ion )
		{
		DEV_CLEAR_INTR( INT_ION )
		DEV_SET_INTR( INT_NO_ION_PENDING )
		}

	/*  CPU reset_routine should clear busy, done, mask, intr and	*/
	/*  'io_mask_out()'.						*/

	user_reset() ;

	/* no more RDOS, eh?
	 *
	 * rdos_mode = FALSE ;
	 */

	DIO_IORST		/*  do it in hardware if supported	*/

	return ( 0 ) ;
	}	/*  end of 'io_reset'  */

#endif	// _NOT_NOW_



/* History subsystem

global routines

t_stat hist_set( UNIT * uptr, int32 val, char * cptr, void * desc, void ** HistCookie, sizeof(usrHistInfo) ) ;
t_stat hist_show( FILE * st, UNIT * uptr, int32 val, void * desc, void * HistCookie ) ;

local user struct:

usrHistInfo

local user routines:

int uHist_save( int32 next_pc, int32 our_ir, void * usrHistInfo ) ;
int uHist_fprintf( FILE * fp, int itemNum, void * usrHistInfo ) ;

typedef struct
    {
    int    hMax ;        // total # entries in queue (0 = inactive)
    int    hCount ;      // current entry
    void * hPtr ;        // pointer to save area
    int    hSize ;       // size of each user save area (not used by global routines?)
    }  Hist_info ;
 */

/*  generalized CPU execution trace  */

#define HIST_IR_INVALID      -1
#define HIST_MIN              0     /*  0 == deactivate history feature, else size of queue  */
#define HIST_MAX        2000000     /*  completely arbitrary max size value  */


/*  save history entry  (proposed local routine) */


#define	HIST_REG		uint32

#ifdef	TARGET_MV
#define	HIST_MASK_PC( reg )	/* <no 16-bit masking> */
#else
#define	HIST_MASK_PC( reg )	reg &= mem_mask ;
// define WAC(x)?
// define CARRY_VALUE?
#endif


 	/*----------------------------------------------*/
	/*		 struct Hist_entry		*/
	/*----------------------------------------------*/

typedef struct
	{
#ifdef	TARGET_MV
					/*----------------------*/
					/*          MV		*/
					/*----------------------*/
	enum	{
		HIST_NORMAL,
		HIST_FAULT,
		HIST_INTERRUPT,
		HIST_WDPOP
		}	h_type;
	HIST_REG	h_pc ;
	HIST_REG	h_ir ;
	HIST_REG	h_ac0 ;
	HIST_REG	h_ac1 ;
	HIST_REG	h_ac2 ;
	HIST_REG	h_ac3 ;
	S_word		h_carry ;
	S_word		h_sp ;
	S_word		h_fp ;
	// add SL for Eclipse?
	S_word		h_ion ;
	S_word		h_map_pnum ;
	S_word		h_map_dnum ;
	S_word		h_map_status ;
	S_word		h_inst1 ;
	S_word		h_inst2 ;
	S_word		h_inst3 ;
	S_word		h_inst4 ;
	int		h_instcnt ;
	int		h_map_new_status ;
	uint32		h_devBusy ;
	uint32		h_devDone ;
	uint32		h_devNoint ;
	uint32		h_devDisable ;
	uint32		h_devIntr ;
#endif	// TARGET_MV
	}    Hist_entry ;


	/*------------------------------------------------------*/
	/*			  hist_save			*/
	/*------------------------------------------------------*/

static int hist_save( int32 pc, int32 our_ir )
	{
	Hist_entry *    hist_ptr ;
	Hist_entry *	hist_base ;
	uint32		opc ;

	if ((NULL != hist) && (0 != hist_cnt))
		{
		hist_p = (hist_p + 1) ;        /* next entry  */
		if (hist_p >= hist_cnt)
			{ hist_p = 0 ; 	}
		hist_base = (Hist_entry *) hist ;
		hist_ptr  = & hist_base[ hist_p ] ;
		opc	  = PC - 1 ;

#ifdef	TARGET_MV
		hist_ptr->h_type	= HIST_NORMAL;
		hist_ptr->h_pc		= opc ;
		HIST_MASK_PC( opc )	/* adjust for 16- or 32- bit machine */
		hist_ptr->h_ir		= our_ir;
		hist_ptr->h_ac0		= WAC(0) ;	
		hist_ptr->h_ac1		= WAC(1) ;
		hist_ptr->h_ac2		= WAC(2) ;
		hist_ptr->h_ac3		= WAC(3) ;
		hist_ptr->h_carry	= CARRY_VALUE(1,0) ;
		// if 16-bit Eclipse (or in Eclipse mode?)
//%%%		if (CPU_IS_ANY_ECLIPSE /* should this also be any MV? */)
//%%%			{
//%%%			sp = (PMEM_READ_VALID(040)? PMEM_READ_Z(040) : 0) ;
//%%%			fp = (PMEM_READ_VALID(041)? PMEM_READ_Z(041) : 0) ;
//%%%			}
		hist_ptr->h_sp		= sp ;
		hist_ptr->h_fp		= fp ;
		hist_ptr->h_ion		= (dev_intr & INT_ION)? 1 : 0 ;
//###		hist_ptr->h_ion		= 0 ;	/*  needs to be fixed  */	

		MMPU_GET_PMAP( hist_ptr->h_map_pnum ) ;
		MMPU_GET_DMAP( hist_ptr->h_map_dnum ) ;
		hist_ptr->h_map_status= mmpu_status ;	/*  save map status	*/

		hist_ptr->h_inst1	= our_ir ;
		hist_ptr->h_inst2	= 0 ;
		hist_ptr->h_inst3	= 0 ;
		hist_ptr->h_inst4	= 0 ;

#ifdef	TARGET_MV
//%%%
//%%%  GETMEMxx() may create protection fault in diagnostics!
//%%%
//%%%		switch (opc & 0x3FF)
//%%%			{
//%%%			case 0x3FD:
//%%%				hist_ptr->h_inst2 = GETMEM16( (opc+1) ) ;
//%%%				hist_ptr->h_inst3 = GETMEM16( (opc+2) ) ;
//%%%				hist_ptr->h_instcnt = 3 ;
//%%%				break;
//%%%
//%%%			case 0x3FE:
//%%%				hist_ptr->h_inst2 = GETMEM16( (opc+1) ) ;
//%%%				hist_ptr->h_instcnt = 2 ;
//%%%				break;
//%%%
//%%%			case 0x3FF:
//%%%				hist_ptr->h_instcnt = 1;
//%%%				break;
//%%%
//%%%			default:
//%%%				hist_ptr->h_inst2 = GETMEM16( (opc+1) ) ;
//%%%				hist_ptr->h_inst3 = GETMEM16( (opc+2) ) ;
//%%%				hist_ptr->h_inst4 = GETMEM16( (opc+3) ) ;
//%%%				hist_ptr->h_instcnt = 4 ;
//%%%			}
#else
		hist_ptr->h_instcnt	= 0 ;

#endif	// TARGET_MV

//###		// ?SL: stack limit for Eclipse machines?

		hist_ptr->h_devBusy	= dev_busy ;
		hist_ptr->h_devDone	= dev_done ;
		hist_ptr->h_devNoint	= dev_noint ;
		hist_ptr->h_devDisable	= dev_masked ;
		hist_ptr->h_devIntr	= dev_intr ;

//%%%		hist_ptr->mstatus	= map_status ;
//%%%		hist_ptr->mpnum		= map_pnum ;
//%%%		hist_ptr->mdnum		= map_dnum ;
//%%%		hist_ptr->mpending	= map_pending ;
//%%%		hist_ptr->mnewstat	= map_new_status ;
		/*  how 'bout state and AMASK?  */
#else
	// Nova or Eclipse

#endif	// TARGET_MV
		return ( hist_p ) ;
		}
	return ( -1 ) ;
	}    /*  end of 'hist_save'  */


/*  setup history save area (proposed global routine)  */


	/*------------------------------------------------------*/
	/*			hist_set			*/
	/*------------------------------------------------------*/

t_stat hist_set( UNIT * uptr, int32 val, CONST char * cptr, void * desc )
	{
	int32		i, lnt ;
	t_stat 		r ;
	Hist_entry *	hist_base ;

	hist_base = (Hist_entry *) hist ;
	if (cptr == NULL)
		{
		for (i = 0 ; i < hist_cnt ; ++i)
			{
			hist_base[i].h_pc = 0 ;
			hist_base[i].h_ir = HIST_IR_INVALID ;
			}
		hist_p = 0 ;
		return ( SCPE_OK ) ;
		}
	lnt = (int32) get_uint(cptr, 10, HIST_MAX, &r) ;
	if ((r != SCPE_OK) || (lnt && (lnt < HIST_MIN)))
		{ return ( SCPE_ARG ) ; }
	hist_p = 0;
	if (0 != hist_cnt)
		{
		free( hist ) ;
		hist_cnt = 0 ;
		hist	 = NULL ;
		}
	if (lnt != 0)
		{
		hist = (Hist_entry *) calloc( lnt, sizeof(Hist_entry) ) ;
		if (hist == NULL)
			{ return ( SCPE_MEM ) ; }
		hist_cnt = lnt ;
		// ?set everything to invalid?
		}
	return ( SCPE_OK ) ;
	}


	/*------------------------------------------------------*/
	/*			hist_fprintf			*/
	/*------------------------------------------------------*/

int hist_fprintf( FILE * fp, int itemNum, void * vptr )
	{
	static char mapletter[ 8 ] = { ' ', 'A', 'B', 'C', 'D', '?', '?', '?' } ;
	Hist_entry *	hist_ptr ;

	hist_ptr = (Hist_entry *) vptr ;
	if (NULL != hist_ptr)
		{
		if ((itemNum == 0) && (hist_cnt != 1))
			{ fprintf( fp, "\n\n" ) ; }
#ifdef	TARGET_MV
		fprintf( fp, " x%08x  x%08x  x%08x %3d  %2d %2d   %c %011o / %06o    %011o  %011o  %011o  %011o  %o    ",
			(hist_ptr->h_devIntr),
	//%%%		(hist_ptr->h_map_status),
			(hist_ptr->h_devBusy),
			//### ((hist_ptr->mnewstat) == -1) ? 0 : (hist_ptr->mnewstat),
	//%%%		(hist_ptr->h_map_new_status),
			(hist_ptr->h_devDone),

			0,    //%%% (hist_ptr->mpending),
			(hist_ptr->h_map_pnum), (hist_ptr->h_map_dnum),
			mapletter[ (hist_ptr->h_map_pnum & 07) ],

			(hist_ptr->h_pc		),	//*** may be 64KW
			(hist_ptr->h_ir 	),
			(hist_ptr->h_ac0	),
			(hist_ptr->h_ac1	),
			(hist_ptr->h_ac2	),
			(hist_ptr->h_ac3	),
			(hist_ptr->h_carry	)
			) ;
//%%%		if (HAS_STK) 
//%%%			{ fprintf( fp, "%06o  %06o    ", SP, FP ) ; }


#else
							/*  save prog map # if enabled  */
			MMPU_GET_PMAP( hist_ptr->h_map_pnum ) ;
			hist_ptr->h_map_status= map_status ;	/*  save map status	*/
			hist_ptr->h_instcnt = 4 ;
			/*
			hist_ptr->h_inst1 = (MMPU_NOT_VALID(opc  ))? 0xFFFF, hist_ptr->h_instcnt = 3 : RD_PMEM(  opc,    opc ) ;
			 */
#endif	// TARGET_MV

		sim_eval[0] = (hist_ptr->h_ir & 0xFFFF) ;
		if ( (fprint_sym(fp, (hist_ptr->h_pc), sim_eval, &cpu_unit, SWMASK ('M'))) > 0 )
			{ fprintf( fp, "(undefined) %04o", (hist_ptr->h_ir & 0xFFFF) ) ; }
		/*
		display ION flag value, pend value?
		display devBusy, devDone, devIntr info?
		*/
		fprintf( fp, "\r\n" ) ;  /* use \r\n in case we are in raw output trace mode */
		}
	fflush( fp ) ;
	return ( 0 ) ;
	}


	/*------------------------------------------------------*/
	/*			hist_show			*/
	/*------------------------------------------------------*/

static t_stat hist_show( FILE * st, UNIT * uptr, int32 val, CONST void * desc )
	{
	int32           k, di, lnt ;
	CONST char *    cptr = (CONST char *) desc ;
	t_stat          r ;
	Hist_entry *    hptr ;
	Hist_entry *	hist_base ;

	hist_base = (Hist_entry *) hist ;
	if (hist_cnt == 0)
		{ return ( SCPE_NOFNC ) ; }			/* not active */
	if (hist == NULL)
		{ return ( SCPE_NOFNC ) ; }			/* history not inited */
	if (cptr)
		{						/*  number of entries specified  */
		lnt = (int32) get_uint( cptr, 10, hist_cnt, &r ) ;
		if ((r != SCPE_OK) || (lnt == 0))
			{ return ( SCPE_ARG ) ; }
		}
	else
		{
		lnt = hist_cnt ;				/*  display all entries  */
		}
	di = hist_p - lnt; 					/* work forward */
	if (di < 0)
		{ di = di + hist_cnt ; }
		
	for ( k = 0 ; k < lnt ; ++k )
		{						/* print specified */
		hptr = &hist_base[ (++di) % hist_cnt] ;		/* entry pointer   */
		if (hptr->h_ir != HIST_IR_INVALID)		/* valid entry?    */
			{ hist_fprintf( st, k, hptr ) ; }	/* end else instruction */
		}						/* end for */
	return ( SCPE_OK ) ;
	}



	/* Q & D DCH map transfer surrogate handler for common Nova/Eclipse and MV devices */

static	int32	io_orig_dmap	= 0 ;

	/*==============================================================*/
	/*			  io_set_user_dmap			*/
	/*==============================================================*/

void io_set_user_dmap( int32 new_map )
	{
	MMPU_GET_DMAP( io_orig_dmap ) ;		/*  save current DCH map  */
	MMPU_SET_DMAP( (MMPU_DMAP_ENABLED? ((new_map & 0x8000)? 2 : 1) : 0) ) ;	/*  0 = unmapped, 1 = A, 2 = B	*/
	}


	/*==============================================================*/
	/*			 io_reset_user_dmap			*/
	/*==============================================================*/

void io_reset_user_dmap( void )
	{
	MMPU_SET_DMAP( io_orig_dmap ) ;
	}


/************************************************************************/
/*				end of MV_CPU.C				*/
/************************************************************************/
