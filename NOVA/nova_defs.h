/************************************************************************/
/*                                                                      */
/*                          N O V A _ D E F S . H                       */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2026, Wild Hare Computer Systems, Inc.,           */
/*                          Bruce K. Ray                                */
/*                                                                      */
/* Copyright (c) 1993-2008, Robert M. Supnik                            */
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

/* nova_defs.h: Nova/Eclipse/MV simulator definitions 


   06-Feb-2023	BKR	new Nova/Eclipse code and standards from Wild Hare Computer Systems
   25-Mar-12    BKR     added memory reference macros for new memory subsystem
			added Simh/WildHare glue logic for donated code
			added convenience macros (i.e. bit manipulation, C++ construct)
			added new device support (i.e. FPU, DEP, DZP)
   25-Mar-12    RMS     Added missing parameters to prototypes (Mark Pizzolato)
   22-May-10    RMS     Added check for 64b definitions
   04-Jul-07    BKR     BUSY/DONE/INTR "convenience" macros added,
                        INT_TRAP added for Nova 3, 4 trap instruction handling,
                        support for 3rd-party 64KW Nova extensions added,
                        removed STOP_IND_TRP definition due to common INT/TRP handling
   14-Jan-04    BKR     Added support for QTY and ALM
   22-Nov-03    CEO     Added support for PIT device
   19-Jan-03    RMS     Changed CMASK to CDMASK for Apple Dev kit conflict
   03-Oct-02    RMS     Added device information structure
   22-Dec-00    RMS     Added Bruce Ray's second terminal support
   10-Dec-00    RMS     Added Charles Owen's Eclipse support
   08-Dec-00    RMS     Added Bruce Ray's plotter support
   15-Oct-00    RMS     Added stack, byte, trap instructions
   14-Apr-99    RMS     Changed t_addr to unsigned
   16-Mar-95    RMS     Added dynamic memory size
   06-Dec-95    RMS     Added magnetic tape

   Robert Supknik gratefully acknowledges the help of Tom West, Diana Englebart,
   Carl Friend, Bruce Ray, and Charles Owen in resolving questions about the NOVA.


Release:

int	added TARGET_RDOS [" R"] to banner message
int	added UNIT_V_CPU macro (defined in 'nova_cpu.c')
int	#error now used for error messages

chg	new spcific banner definitions for the three new program files (nova, eclipse, mv)
int	substantial refactoring for common Nova/Eclipse/MV integration

	- BANNER update to full company name

2024-May-21	007

fix	- DCH MAP B status got lost in multi-sector transfers (dzp_ma B0 was cleared) 
int	- dev_dib changed to dzp_ctx


Macros:
	Defined in the compilation environment:

		TARGET_NOVA		define the target CPU
		TARGET_ECLIPSE		(select one of these)
		TARGET_MV

		DEBUG			defined if debug version

		USE_INT64		(must be defined externally or conflicts occur!)
		USE_ADDR64		(not required to be used in current version)


	Defined by this module:

		NOVA_BANNER		heading banner for SimH [< 64 characters]

		NOVA_REV_MAJOR		major rev number
		NOVA_REV_MINOR		minor rev number
		NOVA_REV_STEP		step  rev number


	__SIMH_3__			defined for Bob Supnik's SimH rev 3 systems

  Possible future macro option(s)?

	_ONLY_UNMAPPED_			[for unmapped Nova performance improvement)
	MV-specific options		possible options for new MV support		
		fault debug
		TLB support
		<others?>


  Assumed SimH macros (used to determine Bob Supnik's SimH rev 3 or Open SimH rev 4)

	SIM_MAJOR       4		3 = Bob Supnik's rev 3 environment, or 4 for OpenSimH environment
	SIM_MINOR
	SIM_PATCH
	SIM_DELTA
*/

	/*--------------------------------------------------------------*/
	/*		system-wide common setup definitions		*/
	/*--------------------------------------------------------------*/

#ifndef _NOVA_DEFS_H_

#define _NOVA_DEFS_H_

#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>


#include "sim_defs.h"                                   /* simulator defs */

#include "whdefs.h"
#include "whtypes.h"
//%%% eventually:  #include "whthread.h"

#include "nova_io.h"



	/*  at least one major environment must be defined at this point...  */

#if	!defined(TARGET_NOVA) && !defined(TARGET_ECLIPSE) && !defined(TARGET_MV)
#  error  [ERROR:  TARGET_NOVA, TARGET_ECLIPSE, or TARGET_MV not defined! ]
#endif

	/*  test for conflicting definitions... */

#ifdef	TARGET_NOVA

#ifdef	TARGET_ECLIPSE
#  error  [ERROR: TARGET_NOVA defined with TARGET_ECLIPSE ]
#endif
#ifdef	TARGET_MV
#  error  [ERROR: TARGET_NOVA defined with TARGET_MV]
#endif

#else	// TARGET_NOVA not defined, check for TARGET_ECLIPSE and TARGET_MV

#ifdef	TARGET_ECLIPSE
// no TARGET_NOVA, TARGET_ECLIPSE defined - test for TARGET_MV
#ifdef	TARGET_MV
#  error  [ERROR: TARGET_ECLIPSE defined with TARGET_MV]
#endif

#else
// no TARGET_NOVA, no TARGET_ECLIPSE, better be TARGET_MV
#ifndef	TARGET_MV
#  error  [ERROR: TARGET_MV defined but not defined - WTF, over? ]
#endif

#endif	// end of TARGET_ECLIPSE test

#endif	// initial TARGET_NOVA test



#define	NOVA_REV_MAJOR		0x00			/* major rev number */
#define	NOVA_REV_MINOR		0x02			/* minor rev number */
#define	NOVA_REV_STEP		0x01			/* step  rev number */

							/* version for banner message */
							/* WARNING: SimH assumes < 64 characters */
#define	_OUR_VERSION_		"00.02.03"		/* (now harmonized with Nova and Eclipse rev number) */

#undef	_OUR_TARGET_

#ifdef	TARGET_NOVA
#define	_OUR_TARGET_		"NOVA"
#endif

#ifdef	TARGET_ECLIPSE
#define	_OUR_TARGET_		"ECLIPSE"
#endif

#ifdef	TARGET_MV
#define	_OUR_TARGET_		"MV"
//### #undef	_OUR_VERSION_
//### #define	_OUR_VERSION_		"00.02.03"	/* (now harmonized with Nova and Eclipse rev number) */

#endif

#ifdef	DEBUG
#define	_OUR_TYPE_		"D"
#else
#define	_OUR_TYPE_		/* production version */
#endif

#ifdef	_WH_DIO_
#define	_OUR_DIO_		"H"
#else
#define	_OUR_DIO_		/* no DIO support */
#endif

#ifdef	TARGET_RDOS
#define	_OUR_RDOS_		"R"
#else
#define	_OUR_RDOS_		/* no RDOS support */
#endif


#define	NOVA_BANNER		"Wild Hare " _OUR_TARGET_ " Emulator [" _OUR_VERSION_ _OUR_DIO_ _OUR_RDOS_ _OUR_TYPE_ "]" 

#ifndef	_OUR_TARGET_
#  error  [ERROR: no target system defined]
#  error  "         (TARGET_NOVA, TARGET_ECLIPSE or TARGET_MV not defined)"
#endif

		/*----------------------------------------------*/
		/*		Simulator stop codes		*/
		/*						*/
		/*  (coordinate with text table in nova_xxx.y)	*/
		/*----------------------------------------------*/

#define STOP_RSRV			1		/* must be 1 */
#define STOP_HALT			2		/* HALT */
#define STOP_IND			3		/* indirect loop */
#define STOP_IND_INT			4		/* ind loop during interrupt or trap */
#define STOP_EBKPT			5		/* execution (logical address) breakpoint */
#define STOP_IBKPT			6		/* instruction (value) breakpoint */

//%%% from MV side (might not be needed here)
//%%%
#define	RET_OK			SCPE_OK
#define	RET_MAP_VIOLATION	SCPE_NOFNC	/* fix me */
#define	RET_INFINITE		SCPE_NOFNC	/* fix me */
#define	RET_DOUBLE_FAULT	SCPE_NOFNC	/* fix me */
#define	RET_TRAP		SCPE_NOFNC	/* fix me */
#define	RET_HALT		SCPE_NOFNC	/* fix me */


//%%%
	/*------------------------------------------------------*/
	/*    reNOVAte/eMV/IAC program return status codes...	*/
	/*------------------------------------------------------*/

#define	ERR_OK		 1	/*  OK return [all systems]		*/
#define	ERR_NO_JOY	 2	/*  program not properly installed or	*/
				/*  no hardware device present		*/
#define	ERR_CONFIG	 3	/*  illegal CPU or compiler config	*/
#define	ERR_OPEN	 4	/*  can't open required file		*/
#define	ERR_ACCESS	 5	/*  required file already in use	*/
#define	ERR_READ	 6	/*  error reading required file		*/
#define	ERR_UNKNOWN	 7	/*  unknown command line option		*/
#define	ERR_DUP		 8	/*  duplicate command line option	*/
#define	ERR_OPT		 9	/*  unknown or illegal option		*/
#define	ERR_CONFLICT	10	/*  conflicting command line option	*/
#define	ERR_NUMBER	11	/*  illegal option number		*/
#define	ERR_MEMORY	12	/*  not enough memory for item		*/
#define	ERR_CRT		13	/*  unknown CRT type			*/
#define	ERR_PROG	14	/*  too many initial programs		*/
#define	ERR_LOAD	15	/*  unknown error			*/
#define	ERR_LINE	16	/*  bad entry in file			*/
#define	ERR_WHAT	17	/*  unknown startup error		*/
				/*  -----   runtime errors below   -----*/

#define	ERR_TIMEOUT	18	/*  timeout abort			*/
#define	ERR_FATAL	19	/*  fatal runtime error encountered	*/
#define	ERR_PANIC	20	/*  internal system "panic"		*/
#define	ERR_SIGNAL	21	/*  some signal interrupted process	*/
#define	ERR_RDOS	22	/*  internal RDOS inconsistency/error	*/

#define	ERR_LAST	22	/*  last pre-assigned return status	*/


/*
** Hmmmm...
**
** . consolidate CPU type into device structure rather than unit structure?
** . common device type field for Nova/Eclipse/MV?
** . expand memory size options for all CPU types?
*/

#ifndef	UNIT_V_CPU
#define	UNIT_V_CPU		(UNIT_V_UF +  0)	/* (use 4-bits for CPU model) */
#endif							/* (models defined below, see UNIT_CPU_MASK)  */

	/*--------------------------------------------------------------*/
	/*			   CPU definitions			*/
	/*--------------------------------------------------------------*/

#ifdef	TARGET_NOVA				/*------------------------------*/
						/*		Nova		*/
						/*------------------------------*/
  #define CPU_IS_ANY_NOVA		1
  #define CPU_IS_ANY_ECLIPSE		0
  #define CPU_IS_ANY_MV			0

  #define UNIT_NOVA			(1 << UNIT_V_CPU)	/* (values should start with '1' for valid table lookup) */
  #define UNIT_NOVA64K 			(2 << UNIT_V_CPU)
  #define UNIT_NOVA840 			(3 << UNIT_V_CPU)
  #define UNIT_NOVA_3  			(4 << UNIT_V_CPU)
  #define UNIT_NOVA_3D 			(5 << UNIT_V_CPU)
  #define UNIT_NOVA_4  			(6 << UNIT_V_CPU)
  #define UNIT_NOVA_4X 			(7 << UNIT_V_CPU)

//#define UNIT_mN601			(8 << UNIT_V_CPU)	// microNova [mN601]
//#define UNIT_MP100			(9 << UNIT_V_CPU)	// MP/100    [mN602]
//#define UNIT_MP200			(10<< UNIT_V_CPU)	// MP/200    [AMD 2901]
// MPT series							// MPT/85/87/100

  #define CPU_IS_NOVA64K		((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_NOVA64K)
  #define CPU_IS_NOVA_840		((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_NOVA840)
  #define CPU_IS_NOVA_3			(((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_NOVA_3) || ((cpu_unit.flags & UNIT_CPU_MASK) ==  UNIT_NOVA_3D))
  #define CPU_IS_NOVA_4			(((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_NOVA_4) || ((cpu_unit.flags & UNIT_CPU_MASK) ==  UNIT_NOVA_4X))
  #define CPU_IS_NOVA_3_OR_4		(CPU_IS_NOVA_3 || CPU_IS_NOVA_4)

  #define CPU_IS_ECLIPSE_S100		0
  #define CPU_IS_ECLIPSE_S120		0
  #define CPU_IS_ECLIPSE_S130		0
  #define CPU_IS_ECLIPSE_C150		0
  #define CPU_IS_ECLIPSE_S140		0
  #define CPU_IS_ECLIPSE_S280		0
  #define CPU_IS_ECLIPSE_C380		0
  #define CPU_IS_ECLIPSE_S130_C150	0
  #define CPU_IS_ECLIPSE_S280_C380	0
  #define CPU_IS_ECLIPSE_S140_S280_C380	0

  #define CPU_IS_MV_8000		0
  #define CPU_IS_MV_7800		0
  #define CPU_IS_MV_10000		0

  #define DEFAULT_CPU			UNIT_NOVA	/* default systems */

  #define MAXMEMSIZE     		(256 * 1024)	/* maximum Nova memory size in 16-bit words */
							/*   32 KW = DG unmapped max, */
                                                        /*   64 KW = 3rd-party unmapped extended memory feature  */
							/*  128 KW = Nova 840 */
							/*  128 KW = Nova 3 (official, unofficially 256 KW) */
							/*  256 KW = Nova 4, Eclipse S/130, Eclipse C/150 */

#endif

#ifdef	TARGET_ECLIPSE				/*------------------------------*/
						/*	      Eclipse		*/
						/*------------------------------*/
  #define CPU_IS_ANY_NOVA		0
  #define CPU_IS_ANY_ECLIPSE		1
  #define CPU_IS_ANY_MV			0

  #define UNIT_ECL_S100			(1 << UNIT_V_CPU)
  #define UNIT_ECL_S130			(2 << UNIT_V_CPU)
  #define UNIT_ECL_C150			(3 << UNIT_V_CPU)
  #define UNIT_ECL_S140			(4 << UNIT_V_CPU)
  #define UNIT_ECL_S120			(5 << UNIT_V_CPU)
  #define UNIT_ECL_S280			(6 << UNIT_V_CPU)
  #define UNIT_ECL_C380			(7 << UNIT_V_CPU)
					/* (Desktop Generation with Hyperspace support in future rev?) */

  #define CPU_IS_NOVA64K		0
  #define CPU_IS_NOVA_840		0
  #define CPU_IS_NOVA_3			0
  #define CPU_IS_NOVA_4			0
  #define CPU_IS_NOVA_3_OR_4		0

  #define CPU_IS_ECLIPSE_S100		((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_ECL_S100)
  #define CPU_IS_ECLIPSE_S120		((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_ECL_S120)
  #define CPU_IS_ECLIPSE_S130		((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_ECL_S130)
  #define CPU_IS_ECLIPSE_C150		((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_ECL_C150)
  #define CPU_IS_ECLIPSE_S140		((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_ECL_S140)
  #define CPU_IS_ECLIPSE_S280		((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_ECL_S280)
  #define CPU_IS_ECLIPSE_C380		((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_ECL_C380)
  #define CPU_IS_ECLIPSE_S130_C150	(CPU_IS_ECLIPSE_S130 || CPU_IS_ECLIPSE_C150)
  #define CPU_IS_ECLIPSE_S280_C380	(CPU_IS_ECLIPSE_S280 || CPU_IS_ECLIPSE_C380)
  #define CPU_IS_ECLIPSE_S140_S280_C380	(CPU_IS_ECLIPSE_S140 || CPU_IS_ECLIPSE_S280 || CPU_IS_ECLIPSE_C380)

  #define CPU_IS_MV_8000		0
  #define CPU_IS_MV_7800		0
  #define CPU_IS_MV_10000		0

  #define DEFAULT_CPU			UNIT_ECL_S130	/* default systems */

  #define MAXMEMSIZE			(1024 * 1024)	/* maximum Eclipse memory size in 16-bit words */
							/* 1024 KW = Eclipse (largest) */

#endif

#ifdef	TARGET_MV					/*------------------------------*/
							/*		MV		*/
							/*------------------------------*/
  #define CPU_IS_ANY_NOVA		0
  #define CPU_IS_ANY_ECLIPSE		1
  #define CPU_IS_ANY_MV			1

  #define UNIT_V_CPU			(UNIT_V_UF +  0)	/* (use 4-bits for CPU model) */

  #define UNIT_MV_8000			(1 << UNIT_V_CPU)
  #define UNIT_MV_7800			(2 << UNIT_V_CPU)
  #define UNIT_MV_10000			(3 << UNIT_V_CPU)

  #define CPU_IS_NOVA64K		0
  #define CPU_IS_NOVA_840		0
  #define CPU_IS_NOVA_3			0
  #define CPU_IS_NOVA_4			0
  #define CPU_IS_NOVA_3_OR_4		0

  #define CPU_IS_ECLIPSE_S100		0
  #define CPU_IS_ECLIPSE_S120		0
  #define CPU_IS_ECLIPSE_S130		0
  #define CPU_IS_ECLIPSE_C150		0
  #define CPU_IS_ECLIPSE_S140		0
  #define CPU_IS_ECLIPSE_S280		0
  #define CPU_IS_ECLIPSE_C380		0
  #define CPU_IS_ECLIPSE_S130_C150	0
  #define CPU_IS_ECLIPSE_S280_C380	0
  #define CPU_IS_ECLIPSE_S140_S280_C380	0

  #define CPU_IS_MV_8000		((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_MV_8000)
  #define CPU_IS_MV_7800		((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_MV_7800)
  #define CPU_IS_MV_10000		((cpu_unit.flags & UNIT_CPU_MASK) == UNIT_MV_10000)

  #define DEFAULT_CPU			UNIT_MV_8000	/* default systems */

  #define MAXMEMSIZE			(512 * 1024 * 1024)	/* maximum MV memory size in 16-bit words */
								/* 512 KW = for our MVs, DG says "only" 512 MB */
// S/200,C/300 MMPU [original map] support in some future rev?

#endif

#define UNIT_CPU_MASK			(017 << UNIT_V_CPU)	/* 4 bits for CPU type */

	/*--------------------------------------------------------------*/
	/*		  memory subsystem generic access		*/
	/*--------------------------------------------------------------*/

#ifndef	TARGET_MV					/*------------------------------*/
							/*	  Nova and Eclipse	*/
							/*------------------------------*/

		/* read/write access to "raw" [unmapped] memory */

#define	PHYS_VALID( a )		(((L_word)(a) < (L_word)MEMSIZE) ? 1 : 0)
#define	PHYS_READ( a )		(S_word) (PHYS_VALID( (a) ) ?  mem[ (L_word)(a) ] : (S_word)       mem_none)
#define	PHYS_WRITE( a, d )	(S_word) (PHYS_VALID( (a) ) ? (mem[ (L_word)(a) ] = (S_word)(d)) : mem_none)

		/* read/write access to [possibly-]mapped memory */

#define	PMEM_READ_VALID( a )	(pmem_rd_valid( (a) ))
#define	PMEM_WRITE_VALID( a )	(pmem_wr_valid( (a) ))
#define	PMEM_READ( a )		(S_word) (pmem_rd( (a) ))
#define	PMEM_WRITE( a, d )	(S_word) (pmem_wr( (a), (d) ))

#define	DMEM_READ_VALID( a )	(dmem_rd_valid( (a) ))
#define	DMEM_WRITE_VALID( a )	(dmem_wr_valid( (a) )) )
#define	DMEM_READ( m, a )	(S_word) (dmem_rd( (m), (a) ))
#define	DMEM_WRITE( m, a, d )	(S_word) (dmem_wr( (m), (a), (d) ))

//%%% wart to help isolate I/O modules from CPU dependencies;
//%%% used by some I/O modules to display if A, B, [C, D] or no DCH map is active;
//%%% valid for Nova/Eclipse systems, MVs use different map scheme;
//%%% (dch_map_active() exists only for Novas/Eclipses at this time)
//%%%
#define	DMAP_CHAR		dmap_char()	//%%% for I/O trace routines
#define	PMAP_CHAR		pmap_char()	//%%% for I/O trace routines

// ((char)((map_dnum == 0) ? ' ' : (map_dnum + 'A')))

#endif	// TARGET_MV

#ifdef	TARGET_MV					/*------------------------------*/
							/*		MV		*/
							/*------------------------------*/

		/* read/write access to "raw" [unmapped] memory */

#define	PHYS_VALID( a )		(((L_word)(a) < (L_word)MEMSIZE /* current memory size */) ? 1 : 0)
#define	PHYS_READ( a )		(S_word) (PHYS_VALID( (a) ) ?  mem[ (L_word)(a) ] : (S_word)       mem_none)
#define	PHYS_WRITE( a, d )	(S_word) (PHYS_VALID( (a) ) ? (mem[ (L_word)(a) ] = (S_word)(d)) : mem_none)

		/* read/write access to [possibly-]mapped memory */

#define	PMEM_READ_VALID( a )	(1)
#define	PMEM_WRITE_VALID( a )	(1)
#define	PMEM_READ( a )		(S_word) (pmem_rd( (a) ))
#define	PMEM_WRITE( a, d )	(S_word) (pmem_wr( (a), (d) ))

#define	DMEM_READ_VALID( a )	(1)
#define	DMEM_WRITE_VALID( a )	(1)
#define	DMEM_READ( m, a )	(S_word) (dmem_rd( (a) ))
#define	DMEM_WRITE( m, a, d )	(S_word) (dmem_wr( (a), (d) ))

//%%% wart to help isolate I/O modules from CPU dependencies;
//%%% used by some I/O modules to display if A, B, [C, D] or no DCH map is active;
//%%% valid for Nova/Eclipse systems, MVs use different map scheme;
//%%% (dch_map_active() exists only for Novas/Eclipses at this time)
//%%%
#define	DMAP_CHAR		(' ')			//%%% for I/O trace routines

#endif	// TARGET_MV

// (also used by nova_sys.c)

#define MEMSIZE 		(cpu_unit.capac)	/* current memory size */
							/* (WARNING: must be at least 32-bit value) */
							/*$$$ optimize to separate scalar variable $$$*/


	/*--------------------------------------------------------------*/
	/*   convenience macros for working in Data General's world	*/
	/*--------------------------------------------------------------*/

#define	DG_BIT( x )		(0100000u >> (x))	/* DG names MSB 'bit 0', LSB 'bit 15' */

#define	DG_BIT0			DG_BIT( 0)
#define	DG_BIT1			DG_BIT( 1)
#define	DG_BIT2			DG_BIT( 2)
#define	DG_BIT3			DG_BIT( 3)
#define	DG_BIT4			DG_BIT( 4)
#define	DG_BIT5			DG_BIT( 5)
#define	DG_BIT6			DG_BIT( 6)
#define	DG_BIT7			DG_BIT( 7)
#define	DG_BIT8			DG_BIT( 8)
#define	DG_BIT9			DG_BIT( 9)
#define	DG_BIT10		DG_BIT(10)
#define	DG_BIT11		DG_BIT(11)
#define	DG_BIT12		DG_BIT(12)
#define	DG_BIT13		DG_BIT(13)
#define	DG_BIT14		DG_BIT(14)
#define	DG_BIT15		DG_BIT(15)



		/*----------------------------------------------*/
		/*	Wild Hare code transition defines	*/
		/*----------------------------------------------*/


//%%% used by nova_sys.c

/* ALU Instruction macros */

#define I_OPR           0100000                         /* operate */
#define I_M_SRC         03                              /* OPR: src AC */
#define I_V_SRC         13
#define I_GETSRC(x)     (((x) >> I_V_SRC) & I_M_SRC)

#define I_M_DST         03                              /* dst AC */
#define I_V_DST         11
#define I_GETDST(x)     (((x) >> I_V_DST) & I_M_DST)

#define I_M_ALU         07                              /* OPR: ALU op */
#define I_V_ALU         8
#define I_GETALU(x)     (((x) >> I_V_ALU) & I_M_ALU)

#define I_M_SHF         03                              /* OPR: shift */
#define I_V_SHF         6
#define I_GETSHF(x)     (((x) >> I_V_SHF) & I_M_SHF)

#define I_M_CRY         03                              /* OPR: carry */
#define I_V_CRY         4
#define I_GETCRY(x)     (((x) >> I_V_CRY) & I_M_CRY)

#define I_V_NLD         3                               /* OPR: no load */
#define I_NLD           (1 << I_V_NLD)

#define I_M_SKP         07                              /* OPR: skip */
#define I_V_SKP         0
#define I_GETSKP(x)     (((x) >> I_V_SKP) & I_M_SKP)

#define I_M_OPAC        017                             /* MRF: opcode + AC */
#define I_V_OPAC        11
#define I_GETOPAC(x)    (((x) >> I_V_OPAC) & I_M_OPAC)

#define I_V_IND         10                              /* MRF: indirect */
#define I_IND           (1 << I_V_IND)
#define I_M_MODE        03                              /* MRF: mode */
#define I_V_MODE        8
#define I_GETMODE(x)    (((x) >> I_V_MODE) & I_M_MODE)

#define I_M_DISP        0377                            /* MRF: page zeor */
#define I_V_DISP        0
#define I_GETDISP(x)    (((x) >> I_V_DISP) & I_M_DISP)

#define DISPSIZE        (I_M_DISP + 1)                  /* page size */
#define DISPSIGN        (DISPSIZE >> 1)                 /* page sign */



#define I_M_IOT         07                              /* IOT: code */
#define I_V_IOT         8
#define I_GETIOT(x)     (((x) >> I_V_IOT) & I_M_IOT)

#define I_M_PULSE       03                              /* IOT pulse */
#define I_V_PULSE       6
#define I_GETPULSE(x)   (((x) >> I_V_PULSE) & I_M_PULSE)

#define I_M_DEV         077                             /* IOT: device */
#define I_V_DEV         0
#define I_GETDEV(x)     (((x) >> I_V_DEV) & I_M_DEV)

#define I_M_XOP         037                             /* XOP: code */
#define I_V_XOP         6
#define I_GETXOP(x)     (((x) >> I_V_XOP) & I_M_XOP)

/* IOT fields */

#define ioNIO           0                               /* opcode field */
#define ioDIA           1
#define ioDOA           2
#define ioDIB           3
#define ioDOB           4
#define ioDIC           5
#define ioDOC           6
#define ioSKP           7

#define iopN            0                               /* pulse field */
#define iopS            1
#define iopC            2
#define iopP            3

#define A_V_IND         15                              /* ind: indirect */
#define A_IND           (1 << A_V_IND)			//%%% only used by nova_sys.c

#define DMASK           0177777                         /* global 16-bit data mask (Nova/Eclipse) */
							/* (used by cpu and I/O modules           */


	/*--------------------------------------------------------------*/
	/*	Bob Supnik's SimH 3.x system needs these defined...	*/
	/*--------------------------------------------------------------*/

#if	(SIM_MAJOR == 3)

#define	MTAB_VALR		0
#define	PV_RCOMMA		0
#define	UNIT_WPRT		UNIT_RO

#endif	// (SIM_MAJOR == 3)


/************************************************************************/
/*		    prototypes and variable argument lists		*/
/************************************************************************/

#ifndef	_FL

#define	_WH_PROTOTYPES_

#ifdef	_WH_NO_PROTOTYPES_
			/*------------------------------*/
			/*      non-ANSI handling       */
			/*------------------------------*/

#define	_DEF_ARGS_( list )	()		/*  no argument lists	*/

#define _PROTO_( list )		()

#define _FL( args )		args
#define _DL			;
#define _EL			;

#ifndef	VOID
#define	VOID			void
#endif
#ifndef	VOID_PROTO
#define	VOID_PROTO
#endif
#ifndef	CONST
#define	CONST			const
#endif

#ifndef va_start
# include <varargs.h>
#endif

#ifndef VA_PROTO
# define VA_PROTO       va_list
# define VA_DECL        va_alist
# define VA_DCL         va_dcl
# define VA_START(var)  va_start( VA_ARGS ) ;
#endif

#else
			/*------------------------------*/
			/*     ANSI standard handling	*/
			/*------------------------------*/

#define	_DEF_ARGS_( list )	list		/*  argument lists	*/

#define	_PROTO_( list )		list

#ifndef	_FL
#define	_FL( args )		(
#define	_DL			,
#define	_EL			)
#endif

#ifndef	VOID
#define	VOID			void
#endif
#ifndef	VOID_PROTO
#define	VOID_PROTO		void
#endif

#ifndef	CONST
#define	CONST			const
#endif

#ifndef va_start
# include <stdarg.h>
#endif

#ifndef VA_PROTO
# define VA_PROTO       ...
# define VA_DECL        ...
# define VA_DCL         ... _EL
# define VA_START(var)  va_start( VA_ARGS, var ) ;
#endif


#endif	/*  _WH_NO_PROTOTYPES_  */

#endif	/*  _FL  */


#if	! defined(STRING_SIZE)
#define	STRING_SIZE	1024
typedef	char		String[ STRING_SIZE+1 ] ;
#endif

#if	! defined(EOS)
#define	EOS		'\0'
#endif


/*

main assumed externally-defined environment variables

	_WIN32
	_linux_

*/


#endif	//  _NOVA_DEFS_H_


/************************************************************************/
/*                           end of NOVA_DEFS.H                         */
/************************************************************************/
