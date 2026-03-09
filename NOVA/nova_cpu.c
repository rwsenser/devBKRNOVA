/************************************************************************/
/*                                                                      */
/*                           N O V A _ C P U . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2025, Wild Hare Computer Systems, Inc.,           */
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
/*
   cpu          Nova central processor


enh	added 'BOOT [-N] CPU' feature [boot cpu] to load boot code.
fix	BOOT code for DCH devices now properly puts (DC * 2) in AC0
	to emulate standard DG boot code.
fix     added logical address space entry into CPU table, 'cpu_update_map()'
        now uses it to init the map on CPU change.
chg	SET CPU [no]SMDV changed to [no]MDVS for consistency with DG naming.
fix	Nova MUL/DIV support restored (huh?!).
fix	Nova 3, Nova 4 instructions restored and streamlined (huh?!);
	secret Nova 4 diag instruction support added.
chg	removed HAS_BYT, use CPU_IS_NOVA_4 instead for clarity.
chg	removed HAS_STK, use CPU_IS_NOVA_3_OR_4 instead for clarity.

enh	IObus added
enh	Explicit memory sizes returned to SET CPU <size> options. (internal size routines fixed)
chg	Nova may now set EXT64K option [modifier] if not initially set as NOVA_64K.
int	TARGET_ECLIPSE/TARGET_NOVA used to create conditional code;
enh	Significant performance increase seen [CPU L2/L3 caching?] for NOVA
	system versus ECLIPSE system;
chg	cosmetic/spelling/help text enhancements to CPU mod items;
enh	- New "-N" [no-autostart] switch added to the boot command
	'cpu_boot_common()'


2024-Mar-18

chg	- device bootstrap (APL) routines consolidated; 'cpu_boot_pio()' nad
	  'cpu_boot_dch()' added to streamline code.
enh	- debug trace feature added (!); set HIST=1, dep TTI wait 20
fix	- 'sizeit()' now properly recognizes <int>K/<int>M rather than
	  requiring KW/MM;
enh	- ...and 'sizeit()' now also accepts KB and MB
enh	- load mem/save mem option added (with -M, -S byte swap option)


	trying to debug IRIS system

-------


   06-Feb-2023	BKR	new Nova/Eclipse code and standards from Wild Hare Computer Systems

   03-Oct-20    RMS     Fixed bug in history handling of C bit (Samuel Deutsch)
   07-Sep-17    RMS     Fixed sim_eval declaration in history routine (COVERITY)
   17-Mar-13    RMS     Added clarifying brances to IND_STEP macro (Dave Bryan)
   04-Jul-07    BKR     DEV_SET/CLR macros now used,
                        support for non-existant devices added
                        CPU bootstrap code warning: high-speed devices may not boot properly,
                        execution history facility added,
                        documented Nova 3 secret LDB/STB/SAVN behavior,
                        added support for secret Nova 3 LDB/STB/SAVN substitute actions,
                        'ind_max' changed from 16 to 65536 for better unmapped system compatibility,
                        INT_TRAP added for Nova 3, 4 trap instruction handling,
   28-Apr-07    RMS     Removed clock initialization
   06-Feb-06    RMS     Fixed bug in DIVS (Mark Hittinger)
   22-Sep-05    RMS     Fixed declarations (Sterling Garwood)
   25-Aug-05    RMS     Fixed DIVS case 2^31 / - 1
   14-Jan-04    RMS     Fixed device enable/disable support (Bruce Ray)
   19-Jan-03    RMS     Changed CMASK to CDMASK for Apple Dev Kit conflict
   03-Oct-02    RMS     Added DIB infrastructure
   30-Dec-01    RMS     Added old PC queue
   07-Dec-01    RMS     Revised to use breakpoint package
   30-Nov-01    RMS     Added extended SET/SHOW support
   10-Aug-01    RMS     Removed register in declarations
   17-Jul-01    RMS     Moved function prototype
   26-Apr-01    RMS     Added device enable/disable support
   05-Mar-01    RMS     Added clock calibration
   22-Dec-00    RMS     Added Bruce Ray's second terminal
   15-Dec-00    RMS     Added Charles Owen's CPU bootstrap
   08-Dec-00    RMS     Changes from Bruce Ray
                        -- fixed trap test to include Nova 3
                        -- fixed DIV and DIVS divide by 0
                        -- fixed RETN to set SP from FP
                        -- fixed IORST to preserve carry
                        -- added "secret" Nova 4 PSHN/SAVEN instructions
                        -- added plotter support
   15-Oct-00    RMS     Fixed bug in MDV test, added stack, byte, trap instructions
   14-Apr-98    RMS     Changed t_addr to unsigned
   15-Sep-97    RMS     Added read and write breakpoints

   The register state for the NOVA CPU is:

   AC[0:3]<0:15>        general registers
   C                    carry flag
   PC<0:14>             program counter
  

   Some notes from Bruce Ray:

   1.   DG uses the value of the autoindex location -before- the
        modification to determine if additional indirect address
        levels are to be performed.  Most DG emulators conform to
        this standard, but some vendor machines (i.e. Point 4 Mark 8)
        do not.

   2.   Infinite indirect references may occur on unmapped systems
        and can "hang" the hardware.  Some DG diagnostics perform
        10,000s of references during a single instruction.

   3.   Nova 3 adds the following instructions to the standard Nova
        instruction set:

        trap instructions
        stack push/pop instructions
        save/return instructions
        stack register manipulation instructions
        unsigned MUL/DIV

    4.  Nova 4 adds the following instructions to the Nova 3 instruction
        set:

        signed MUL/DIV
        load/store byte
        secret (undocumented) stack instructions [PSHN, SAVN]

    5.  Nova, Nova 3 and Nova 4 unsigned mul/div instructions are the
        same instruction code values on all machines.

    6.  Undocumented Nova 3 behaviour for LDB, STB and SAVN has been
        added to appropriate code.

    7.  Most 3rd party vendors had a user-controlled method to increase the
        logical address space from 32 KW to 64 KW.  This capability came at
        the expense of disabling multi-level indirect addressing when the 64KW
        mode is in effect, and keeping DG multi-level indirect compatibility
        when 64KW mode is inactive.  The most common implementation was to use
        an "NIOP <ac>,CPU" instruction to control whether 32 KW or 64 KW
        addressing mode was wanted, and <ac> bit 15 (the least-significant bit
        of an accumulator) determined which mode was set:
        0 = 32 KW (DG compatible), 1 = 64 KW.

        This feature has been implemented in our Nova emulation for all to enjoy.


   This routine is the instruction decode routine for the NOVA.
   It is called from the simulator control program to execute
   instructions in simulated memory, starting at the simulated PC.
   It runs until 'reason' is set non-zero.

   General notes:

   1. Reasons to stop.  The simulator can be stopped by:

        HALT instruction
        breakpoint encountered
        infinite indirection loop
        unknown I/O device and STOP_DEV flag set
        I/O error in I/O simulator

   2. Interrupts.  Interrupts are maintained by five parallel variables:

        dev_busy        device busy flags
        dev_done        device done flags
        dev_noint       device done flag does not cause interrupt
        dev_masked      device interrupt disable flags
        dev_intr         interrupt requests

      In addition, dev_intr contains the interrupt enable and ION pending
      flags.  If ION and ION pending are set, and at least one interrupt
      request is pending, then an interrupt occurs.  Note that the 16b PIO
      mask must be mapped to the simulator's device bit mapping.
 
   3. Non-existent memory.  On the NOVA, reads to non-existent memory
      return zero, and writes are ignored.  In the simulator, the
      largest possible memory is instantiated and initialized to zero.
      Thus, only writes need be checked against actual memory size.

   4. Adding I/O devices.  These modules must be modified:

        nova_defs.h     add interrupt request definition
        nova_sys.c      add sim_devices entry



	- commented out MAP display on DCH map read violation ('dmem_rd()') since
	  DG/RDOS reads extra 16(8) words of save file past DCH map. (! <sigh>)
	  (too many error messages displayed when using DG/RDOS programs)

----------


to do:
	- Power fail CPU device skip test bad due to not using PWR FAIL
	  bit in interrupt word (dev_intr).

*/

#define	_NOVA_CPU_C_


#include <setjmp.h>
#include <ctype.h>

#include "nova_defs.h"

#include "nova_cpu.h"
#include "nova_cis.h"
#include "nova_fpu.h"
#include "nova_map.h"
#include "nova_rdos.h"

#include "dio.simh.h"


#define PCQ_SIZE        	64                              /* must be 2**n */
#define PCQ_MASK        	(PCQ_SIZE - 1)
#define PCQ_ENTRY		pcq[pcq_p = (pcq_p - 1) & PCQ_MASK] = (uint16) PC

#define INCA(x)			(((x) + 1) & AMASK)
#define DECA(x)			(((x) - 1) & AMASK)
#define SEXT(x)			(((x) & SIGN) ? ((x) | ~DMASK) : (x))
#define STK_CHECK(x,y)		if (((x) & 0377) < (y))  DEV_SET_INTR( INT_STK ) 


	/*--------------------------------------------------------------*/
	/*			common CPU flag values			*/
	/*--------------------------------------------------------------*/

#define	UNIT_V_CPU		(UNIT_V_UF +  0)	/* (use 4-bits for CPU model) */
							/* (models defined below, see UNIT_CPU_MASK)  */
#define	UNIT_V_MEMORY		(UNIT_V_UF +  4)
#define	OPT_V_64K		(UNIT_V_UF +  5)	/* Nova only: 64KW support	*/
#define	OPT_V_MDV		(UNIT_V_UF +  6)	/* Nova only: unsigned MUL/DIV	*/
#define	OPT_V_MDVS		(UNIT_V_UF +  7)	/* Nova only:   signed MUL/DIV	*/
#define	OPT_V_MAP		(UNIT_V_UF +  8)	/* Nova and Eclipse: memory map	*/
#define	OPT_V_FPU		(UNIT_V_UF +  9)	/* Nova and Eclipse: floating point */
#define	OPT_V_CHR		(UNIT_V_UF + 10)	/* Eclipse: character instructions  */
#define	OPT_V_CIS		(UNIT_V_UF + 11)	/* Eclipse: commercial instructions */
#define	OPT_V_OS		(UNIT_V_UF + 12)	/* (if other Wild Hare features injected here) */


		/*	CPU options	*/

#define	UNIT_MEMORY		(1 << UNIT_V_MEMORY)
#define	OPT_64K			(1 << OPT_V_64K)
#define	OPT_MDV			(1 << OPT_V_MDV)
#define	OPT_MDVS		(1 << OPT_V_MDVS)
#define	OPT_MAP			(1 << OPT_V_MAP)
#define	OPT_FPU			(1 << OPT_V_FPU)
#define	OPT_CHR			(1 << OPT_V_CHR)
#define	OPT_CIS			(1 << OPT_V_CIS)	
#define	OPT_OS			(1 << OPT_V_OS)


/*
** Add Eclipse options:
**	HAS_UNIMP	unimplemented instruction trap?
**	POSTFPU		test FPU results next FPU instruction?
**	WCS		Writable Control Store support?
**	OLDMAP		"Old" [original] Eclipse MAP?
**	INSTINT		Eclipse interruptable instruction support?
**
*/

#define	HAS_64K			(cpu_options & OPT_64K)
#define	HAS_MDV			(cpu_options & OPT_MDV)
#define	HAS_MDVS		(cpu_options & OPT_MDVS)
#define	HAS_MAP			(cpu_options & OPT_MAP)
#define	HAS_FPU			(cpu_options & OPT_FPU)
#define	HAS_CHR			(cpu_options & OPT_CHR)
#define	HAS_CIS			(cpu_options & OPT_CIS)
#define	HAS_UNIMP		(cpu_options & OPT_UNIMP)


/*
		Possible options by CPU

Nova		HAS_64K	 HAS_MDV  HAS_MDVS  HAS_MAP  HAS_FPU

Eclipse		                            HAS_MAP  HAS_FPU  HAS_CHR  HAS_CIS  HAS_UNIMP  HAS_OS

MV		?

*/

		/* Nova CPU default options */

#define	OPTS_DEF_NOVA		( 0                                              )
#define	OPTS_DEF_NOVA64K 	(OPT_64K                                         )
#define	OPTS_DEF_NOVA840	(          OPT_MDV |            OPT_FPU | OPT_MAP)
#define	OPTS_DEF_NOVA_3		( 0                                              )
#define	OPTS_DEF_NOVA_3D	(          OPT_MDV |            OPT_FPU | OPT_MAP)
#define	OPTS_DEF_NOVA_4		(          OPT_MDV | OPT_MDVS                    )
#define	OPTS_DEF_NOVA_4X	(          OPT_MDV | OPT_MDVS | OPT_FPU | OPT_MAP)

		/* Nova CPU possible options */

#define	OPTS_MASK_NOVA		(OPT_64K | OPT_MDV |            OPT_FPU | OPT_MAP)
#define	OPTS_MASK_NOVA64K 	(OPT_64K | OPT_MDV |            OPT_FPU          )
#define	OPTS_MASK_NOVA840	(          OPT_MDV |            OPT_FPU | OPT_MAP)
#define	OPTS_MASK_NOVA_3	(          OPT_MDV |            OPT_FPU | OPT_MAP)
#define	OPTS_MASK_NOVA_3D	(          OPT_MDV |            OPT_FPU | OPT_MAP)
#define	OPTS_MASK_NOVA_4	(          OPT_MDV | OPT_MDVS | OPT_FPU | OPT_MAP)
#define	OPTS_MASK_NOVA_4X	(          OPT_MDV | OPT_MDVS | OPT_FPU | OPT_MAP)


		/* Eclipse CPU options */

#define	OPTS_DEF_ECLIPSE_S100	(                     OPT_CHR          )
#define	OPTS_DEF_ECLIPSE_S130	(OPT_FPU | OPT_MAP  | OPT_CHR          )
#define	OPTS_DEF_ECLIPSE_C150	(OPT_FPU | OPT_MAP  | OPT_CHR | OPT_CIS)
#define	OPTS_DEF_ECLIPSE_S140	(OPT_FPU | OPT_MAP  | OPT_CHR          )
#define	OPTS_DEF_ECLIPSE_S120	(OPT_FPU | OPT_MAP  | OPT_CHR          )
#define	OPTS_DEF_ECLIPSE_S280	(OPT_FPU | OPT_MAP  | OPT_CHR          )
#define	OPTS_DEF_ECLIPSE_C380	(OPT_FPU | OPT_MAP  | OPT_CHR | OPT_CIS)

		/* Eclipse CPU possible options */

#define	OPTS_MASK_ECLIPSE_S100	(OPT_FPU |            OPT_CHR          )
#define	OPTS_MASK_ECLIPSE_S130	(OPT_FPU | OPT_MAP  | OPT_CHR          )
#define	OPTS_MASK_ECLIPSE_C150	(OPT_FPU | OPT_MAP  | OPT_CHR | OPT_CIS)
#define	OPTS_MASK_ECLIPSE_S140	(OPT_FPU | OPT_MAP  | OPT_CHR          )
#define	OPTS_MASK_ECLIPSE_S120	(OPT_FPU | OPT_MAP  | OPT_CHR          )
#define	OPTS_MASK_ECLIPSE_S280	(OPT_FPU | OPT_MAP  | OPT_CHR          )
#define	OPTS_MASK_ECLIPSE_C380	(OPT_FPU | OPT_MAP  | OPT_CHR | OPT_CIS)


		/* MV CPU options */

		/* MV CPU possible options */


#define UNIT_OPTS_MASK		(OPT_64K | OPT_MDV | OPT_MDVS | OPT_FPU | OPT_MAP | OPT_CHR | OPT_CIS)

//###%%%

	/* WARNING: macros use 'cpu_unit.flags' to determine CPU category - may change this to using 'cpu_options' */


//### #define MEMSIZE 		(cpu_unit.capac)	/* current memory size */
//### 							/* (WARNING: must be at least 32-bit value) */
//### 							/*$$$ optimize to separate scalar variable $$$*/

// Nova option variants:
//
//	64KW address support: 3rd-party Point 4, Keronix NIOP CPU instruction, unmapped
//	Nova FPU:  original Nova, Nova 3 FPU, Nova 4 FPU
//	Nova MAP:  Nova 840/830, Nova 3 MMU, Nova 3 MMPU, Nova 4/X
//	unsigned MUL/DIV:  original Nova, Nova 12xx/8xx Nova 3, Nova 4
//	signed MLS/DVS: Nova 4/X
//
// default Nova 'external' devices:
//
//	MAP, MAP1:	  Nova 840/830 Nova 3/D Nova 4/X
//	FPU, FPU1, FPU2:  840/830 Nova 3/D Nova 4/X


typedef struct
	{
	int32		o_model ;		/* CPU model (UNIT_NOVA_xxxx/UNIT_ECLIPSE_xxx values) */
	int32		o_optmask ;		/* mask of possible options */
	int32		o_optdflt ;		/* CPU model's default options */
	int32		o_logsize ;		/* logical address size (32K or 64K) */
	int32		o_maxsize ;		/* max memory size */
	int32		o_dfltsize ;		/* default memory size */
	int32		o_autotop ;		/* autoindex value (0 = not supported, 037 = yes) */
	int32		o_pmax ;		/* number of program memory maps */
	int32		o_dmax ;		/* number of DCH (Data Channel) memory maps */
	int32		o_unimp ;		/* support unimplemented instruction trap */
	int32		o_cpu_id ;		/* (only last Eclipse models had these) */
	int32		o_fpu_model ;		/* (Different models for SFP and HFP) */
	int32		o_fpu_cpu ;		/* remove me when sanity prevails! */
	int32		o_no_mem ;		/* non-existent memory value */
	}  CPU_TAB_ENTRY ;


CPU_TAB_ENTRY cpu_table[] = 
	{
#ifdef	TARGET_NOVA
	/*              Possible           Default           Log   Max  Dflt  Auto USR DCH  Un-  CPU  FPU  FPU Module    non-exist */
	/*   Model      CPU Options        CPU Options      Addr  size  Size  Indx Map Map  Imp   ID   ID  Emulation #   mem value */
	/* -----------  -----------------  ---------------- ----  ----  ----  ---- --- ---  ---  --- ----  -----------     ------  */
	{ UNIT_NOVA   , OPTS_MASK_NOVA	 , OPTS_DEF_NOVA   ,  32,   32,   32,  037,  0,  0,   0,   0,   0, FPU_CPU_NOVA  , 0x0000 },
	{ UNIT_NOVA64K, OPTS_MASK_NOVA64K, OPTS_DEF_NOVA64K,  64,   64,   64,  037,  0,  0,   0,   0,   0, FPU_CPU_NOVA  , 0x0000 },
	{ UNIT_NOVA840, OPTS_MASK_NOVA840, OPTS_DEF_NOVA840,  32,  128,  128,  037,  1,  1,   0,   0,   0, FPU_CPU_NOVA  , 0x0000 },
	{ UNIT_NOVA_3 , OPTS_MASK_NOVA_3 , OPTS_DEF_NOVA_3 ,  32,   32,   32,  037,  0,  0,   0,   0,   0, FPU_CPU_NOVA  , 0x0000 },
	{ UNIT_NOVA_3D, OPTS_MASK_NOVA_3D, OPTS_DEF_NOVA_3D,  32,  128,  256,  037,  2,  2,   0,   0,   0, FPU_CPU_NOVA  , 0x0000 },
	{ UNIT_NOVA_4 , OPTS_MASK_NOVA_4 , OPTS_DEF_NOVA_4 ,  32,   32,   32,  037,  0,  0,   0,   0,   0, FPU_CPU_NOVA_4, 0x0000 },
	{ UNIT_NOVA_4X, OPTS_MASK_NOVA_4X, OPTS_DEF_NOVA_4X,  32,  256,  256,  037,  2,  2,   0,   0,   0, FPU_CPU_NOVA_4, 0x0000 },
#endif

#ifdef	TARGET_ECLIPSE
	/*		 Possible	         Default	        Log   Max  Dflt  Auto USR DCH Un-  CPU  FPU  FPU Module         non-exist */
	/*   Model	 CPU Options	         CPU Options           Addr  Size  Size  Indx Map Map Imp   ID   ID  Emulation #        mem value */
	/* ----------	 --------------          ------------          ----  ----  ----  ---- --- --- ---  ---  ---  ------------------    ------  */
	{ UNIT_ECL_S100, OPTS_MASK_ECLIPSE_S100, OPTS_DEF_ECLIPSE_S100,  32,   32,   32,  037,  0,  0,  0,   0,   1, FPU_CPU_ECLIPSE_S130, 0x0000 },
	{ UNIT_ECL_S130, OPTS_MASK_ECLIPSE_S130, OPTS_DEF_ECLIPSE_S130,  64, 1024,  128,  037,  2,  4,  0,   0,   1, FPU_CPU_ECLIPSE_S130, 0x0000 },
	{ UNIT_ECL_C150, OPTS_MASK_ECLIPSE_C150, OPTS_DEF_ECLIPSE_C150,  32, 1024,  128,  037,  2,  4,  0,   0,   6, FPU_CPU_ECLIPSE_C150, 0x0000 },
	{ UNIT_ECL_S140, OPTS_MASK_ECLIPSE_S140, OPTS_DEF_ECLIPSE_S140,  32, 1024, 1024,  037,  2,  4,  0,   0,   3, FPU_CPU_ECLIPSE_S140, 0x0000 },
	{ UNIT_ECL_S120, OPTS_MASK_ECLIPSE_S120, OPTS_DEF_ECLIPSE_S120,  32, 1024,  256,    0,  4,  4,  1,   0,   8, FPU_CPU_ECLIPSE_S120, 0x0000 },
	{ UNIT_ECL_S280, OPTS_MASK_ECLIPSE_S280, OPTS_DEF_ECLIPSE_S280,  32, 1024, 1024,    0,  4,  4,  0,   5,   8, FPU_CPU_ECLIPSE_S280, 0x0000 },
	{ UNIT_ECL_C380, OPTS_MASK_ECLIPSE_C380, OPTS_DEF_ECLIPSE_C380,  32, 1024, 1024,    0,  4,  4,  0,   0,   8, FPU_CPU_ECLIPSE_C380, 0x0000 },
#endif	// TARGET_ECLIPSE

	{ 0, 0, 0, 0 }			/* Warning: model numbers should NOT be '0' ['get_model_entry()'] */
	} ;

/*
Note: Eclipse S/100 does not have FPU by default, but if FPU is subsequently enabled
	it will be set to an S/130 FPU ID.

 use PMAP = 0 to indicate mapped system?
 Hyperspace (microEclipse, DG/500, Desktop Generation) ID and location
 microNOVA
 S/280 CPU ID
 C/380 CPU ID
 Desktop Generation
 DG/500
 <correct S/120 map info>
//	non-existant memory read value
//	non-existant device input value
 S/140 assumes ERCC device (<002>)
 Note: Models S/100, S/200, S/220, S/230, C/300, C/330, S/250, C/350, M/600, S/20, DG/500, Desktop Generation 10[-SP]/20/30 not shown
 ELDA/ESTA single cycle ref support
 define S/280 or C/380
 Eclipse S/120 (microECLIPSE: S/20, DG/500, Desktop Generation 10, 20, 30)
 add:	max 1K memory size
	map wrap around quirk
	non-existent memory value, PRG
	non-existant memory value, DCH
 DCH map address violation handling options (Nova 3/D, Nova 4/X)

//		possible future CPU definitions
//
//### add Desktop Generations (microECLIPSE-based): DG/10, DG/20, DG/30 (no DG/10SP though)
//### add S/200, C/300 [old MAP] support?
//### add microNOVA(?)
//### add microEclipse(?)
//### Add CPU_ID to table
//### add ELDA/ESTA (and other) Eclipse MAP config info
//### MAP items
//	autoindex trap
//	in SC vs. SC error bit
//	ELDA/ESTA single cycle support
//### FPU items
//	pre- / post- error check
//### MISC
//	unimplemented instruction trap (microECLIPSE only?)
//	(maybe tie to no autoindex support?)
//	secret CPU diagnostic instructions (N4, S/140, etc.)
//### Devices
//	ERCC
//	PIT
//	WCS
//### address mask: 32 KW or 64 KW (only Nova 64KW currently uses 64KW)

*/
	/* Notes:
	**
	**	Eclipse FPU ID numbers are for hardware FPU (rather than firmware) implementation.
	**
	**	Eclipse S/280 and C/380 systems do not add user functionality and therefore do not
	**	have to be  included as separate systems - they were technology 'refresh' of S/140 and C/150
	**	(S/280 and C/380 do support memory size of 1024KW though).
	**
	**	All Eclipses except S/100 default to FPU support.
	**	Nova 840, Nova 3/D and Nova 4/X default to FPU support.
	**
	** CROCK: remove 'FPU Module Emulation #' when better interface between our routines and
	**	universal DG FPU subsystem is moved over.
	*/

#define	N_PUSHA( x )      SP = INCA (SP) ;       PMEM_WRITE( SP, (x) )
#define	N_POPA( x )       x  = PMEM_READ( SP ) ;  SP = DECA( SP )




#define	VCT		0061777			/*  Eclipse VCT		*/
#define	XCT		0123370			/*  Eclipse XCT 0	*/
#define	SCL		0127510			/*  Eclipse, Nova 3, Nova 4 */
#define	SVC		0103510			/*  Eclipse, Nova 3, Nova 4 */


		/*----------------------*/
		/*	 Hist_entry	*/
		/*----------------------*/

typedef struct
	{
	int32		pc;
	int32		ir;
	int32		ac0 ;
	int32		ac1 ;
	int32		ac2 ;
	int32		ac3 ;
	int32		carry ;
	int32		sp ;
	int32		fp ;
	int32		devDone ;
	int32		devBusy ;
	int32		devNoint ;
	int32		devDisable ;
	int32		devIntr ;
	int32		mstatus ;
	int32		mnewstat ;
	int32		mpnum ;
	int32		mdnum ;
	int32		mpending ;
	}  Hist_entry ;


t_stat	reason		= 0 ;				/* make this a global (gak!) */
							/* (for hybrid map violation handling) */
int32	stop_dev	= 0 ;				/* stop on ill dev */
int32	pcq[PCQ_SIZE]	= { 0 } ;			/* PC queue */
int32	pcq_p		= 0 ;				/* PC queue ptr */
REG *	pcq_r		= NULL ;			/* PC queue reg ptr */

static  int32	hist_p	= 0 ;				/* history pointer */
//###
int32	hist_cnt	= 0 ;				/* history count   */
static  Hist_entry * hist = NULL ;			/* instruction history */

static	jmp_buf	cpu_jmp_fault ;
static	int	cpu_jmp_fault_code ;

static	int32	rev_major	= NOVA_REV_MAJOR ;
static	int32	rev_minor	= NOVA_REV_MINOR ;
static	int32	rev_step	= NOVA_REV_STEP ;


extern	t_stat	set_dev_enbdis	(DEVICE *dptr, UNIT *uptr, int32 flag, CONST char *cptr) ;

static	t_stat	cpu_reset	(DEVICE *dptr) ;
static	t_stat	cpu_ex		(t_value *vptr, t_addr addr, UNIT *uptr, int32 sw) ;
static	t_stat	cpu_dep		(t_value   val, t_addr addr, UNIT *uptr, int32 sw) ;
static	t_stat	cpu_boot	(int32 unitno, DEVICE * dptr) ;
static	t_stat	boot_device	(DEVICE * dptr, int32 switches) ;

static	t_stat	cpu_set_size	(UNIT *uptr, int32 val, CONST char *cptr, void *desc) ;
static	t_stat	cpu_set_model	(UNIT *uptr, int32 val, CONST char *cptr, void *desc) ;
static	t_stat	cpu_set_opt	(UNIT *uptr, int32 val, CONST char *cptr, void *desc) ;
static	t_stat	cpu_clr_opt	(UNIT *uptr, int32 val, CONST char *cptr, void *desc) ;
static	t_stat	cpu_dsp_opt	(FILE * fp, UNIT *uptr, int32 value, CONST void * desc) ;
static	t_stat	cpu_dsp_size	(FILE * fp, UNIT *uptr, int32 value, CONST void * desc) ;
static	t_stat	cpu_dsp_model	(FILE * fp, UNIT *uptr, int32 value, CONST void * desc) ;

	t_stat	build_devtab 	(void);

static	t_stat	hist_set	(UNIT * uptr, int32 val, CONST char * cptr, void * desc) ;
static	t_stat	hist_show	(FILE * st, UNIT * uptr, int32 val, CONST void * desc) ;
static	int	hist_save	(int32 pc, int32 our_ir) ;

static	void	mask_out	(int32 mask) ;
static	int32	inta		(void) ;

static	t_stat	maps_show	(FILE * fp, UNIT * uptr, int32 val, CONST void * desc) ;


//###%%%  Eclipse feature control


//	ecl_idx		= top of autoindex: 0 = no support, 037 = support
//	ecl_cpuid	= 0 = none, else S/280, C/380 ID


/* CPU data structures
**	
**  cpu_dev	CPU device descriptor
**  cpu_unit	CPU unit descriptor
**  cpu_reg	CPU register list
**  cpu_mod	CPU modifiers list
*/

/*
device model

	dev_busy
	dev_done
	dev_noint
	dev_masked
	dev_intr

		. 32 devices are supported if uint32 (L_WORD) data type used for status words,
		  64 devices could be supported if uint64 (Q_WORD) data type used.  (just sayin')

 */

	/* globals used by various CPU and option setting routines */

const	char *	cpu_name	= NULL ;
	int32	cpu_model	= 0 ;
	int32	cpu_options	= 0 ;
	int32	cpu_optmask	= 0 ;


UNIT cpu_unit =
	{
	UDATA (NULL, (UNIT_FIX | UNIT_BINK),  0 )
	} ;

REG cpu_reg[] =
	{
	{ ORDATA( PC   ,  saved_PC, 16 ) },
	{ ORDATA( AC0  ,  AC[0]   , 16 ) },
	{ ORDATA( AC1  ,  AC[1]   , 16 ) },
	{ ORDATA( AC2  ,  AC[2]   , 16 ) },
	{ ORDATA( AC3  ,  AC[3]   , 16 ) },
	{ FLDATA( CARRY,  CARRY   , 16 ) },
	{ ORDATA( SP   ,  SP      , 16 ) },
	{ ORDATA( FP   ,  FP      , 16 ) },
	{ ORDATA( SR   ,  SR      , 16 ) },

	{ FLDATA( ION      ,  dev_intr, INT_V_ION           ) },
	{ FLDATA( ION.DELAY,  dev_intr, INT_V_NO_ION_PENDING) },
	{ FLDATA( ION.MAP  ,  dev_intr, INT_V_ION_MAP       ) },

	{ DRDATA( INDMAX	, ind_max	, 32 ), REG_NZ + PV_LEFT },
	{ ORDATA( AMASK		, AMASK		, 16 ) },
	{ ORDATA( IOBUS		, IObus 	, 16 ) },

	{ DRDATA( MEM.SIZE	, mem_size /* cpu_unit.capac */, 32), REG_NZ + PV_LEFT },
	{ DRDATA( MEM.MAX	, mem_max       , 32), REG_NZ + PV_LEFT },
	{ ORDATA( MEM.NONE	, mem_none	, 16 ) },

	{ FLDATA( STKOVF   , dev_intr,  INT_V_STK ) },
	{ FLDATA( TRAP     , dev_intr,  INT_V_TRAP) },
	{ FLDATA( MAP      , dev_intr,  INT_V_MAP ) },

	{ FLDATA( PWR	   , pwr_low, 0) },

	{ HRDATA( DEV.BUSY    , dev_busy   , 32), REG_RO },
	{ HRDATA( DEV.DONE    , dev_done   , 32), REG_RO },
	{ HRDATA( DEV.NOINT   , dev_noint  , 32), REG_RO },
	{ HRDATA( DEV.MASKED  , dev_masked , 32), REG_RO },
	{ HRDATA( DEV.INTRQ   , dev_intr   , 32), REG_RO },

	{ ORDATA( LAST.INTA,  lastINTA  , 16 ) },
	{ ORDATA( LAST.MSKO,  lastMSKO  , 16 ) },

	{ ORDATA( INDXTOP	, indx_top	, 32) },

	{ BRDATA( PCQ, pcq, 8, 16, PCQ_SIZE), REG_RO+REG_CIRC },
	{ ORDATA( PCQP, pcq_p, 6), REG_HRO },

	{ ORDATA( WRU, sim_int_char, 8) },

	{ ORDATA( CPU_MODEL   , cpu_model	, 32) },
	{ ORDATA( CPU_OPTIONS , cpu_options	, 32) },
	{ ORDATA( CPU_OPTMASK , cpu_optmask	, 32) },

#ifdef	TARGET_ECLIPSE
	{ ORDATA ( FPU.TYPE   , fpu_cpu          , 32 ) },
	{ ORDATA ( FPU.MODEL  , fpu_model        , 32 ) },
	{ ORDATA ( FPU.STATUS , fpu_status       , 32 ) },
	{ ORDATA ( FPU.PC     , fpu_pc           , 32 ) },
	{ HRDATAD( FPU.FPAC0.H, fpu_accs[0].dg_hi, 32, "FPAC0, high-order" ) },
	{ HRDATAD( FPU.FPAC0.L, fpu_accs[0].dg_lo, 32, "       low -order" ) },
	{ HRDATAD( FPU.FPAC1.H, fpu_accs[1].dg_hi, 32, "FPAC1, high-order" ) },
	{ HRDATAD( FPU.FPAC1.L, fpu_accs[1].dg_lo, 32, "       low -order" ) },
	{ HRDATAD( FPU.FPAC2.H, fpu_accs[2].dg_hi, 32, "FPAC2, high-order" ) },
	{ HRDATAD( FPU.FPAC2.L, fpu_accs[2].dg_lo, 32, "       low -order" ) },
	{ HRDATAD( FPU.FPAC3.H, fpu_accs[3].dg_hi, 32, "FPAC3, high-order" ) },
	{ HRDATAD( FPU.FPAC3.L, fpu_accs[3].dg_lo, 32, "       low -order" ) },
	{ ORDATA ( FPU.RESULT , fpu_return       , 32 ) },
#endif
        { DRDATA( STOP_DEV    , stop_dev   ,  32 )         },


	{ DRDATAD( REV.MAJOR  , rev_major     , 32       , "major revision" ), PV_LEFT },
	{ DRDATAD( REV.MINOR  , rev_minor     , 32       , "minor revision" ), PV_LEFT },
	{ DRDATAD( REV.STEP   , rev_step      , 32       , "revision step"  ), PV_LEFT },

	{ DRDATAD( TOTAL.INSTS, totalInsts    , 32       , "total instructions executed" ), PV_RCOMMA },

	{ NULL }
	} ;

/* ?add _UNMAPPED_ONLY_ (_NO_MAP_?) conditional compilation?
*/

MTAB cpu_mod[] = 
	{
#ifdef	TARGET_NOVA

// Mask Value     Match Value   Print String     Match String     Validation      Display         Descriptor       Help String
// -------------  -----------   ------------     ------------     --------------  --------------  ----------       ------
{ UNIT_CPU_MASK, UNIT_NOVA    , "Nova"         , "NOVA"         , &cpu_set_model, &cpu_dsp_model, "Nova"         , "Nova      32 KW"  },
{ UNIT_CPU_MASK, UNIT_NOVA64K , "Nova 64K"     , "NOVA_64K"     , &cpu_set_model, &cpu_dsp_model, "Nova 64K"     , "Nova      64 KW (special 3rd-party memory feature)" },
{ UNIT_CPU_MASK, UNIT_NOVA840 , "Nova 840"     , "NOVA_840"     , &cpu_set_model, &cpu_dsp_model, "Nova 840"     , "Nova 840 128 KW  MAP FPU MDV" },
{ UNIT_CPU_MASK, UNIT_NOVA_3  , "Nova 3"       , "NOVA_3"       , &cpu_set_model, &cpu_dsp_model, "Nova 3"       , "Nova 3    32 KW" },
{ UNIT_CPU_MASK, UNIT_NOVA_3D , "Nova 3/D"     , "NOVA_3/D"     , &cpu_set_model, &cpu_dsp_model, "Nova 3/D"     , "Nova 3   256 KW  MAP FPU MDV" },
{ UNIT_CPU_MASK, UNIT_NOVA_4  , "Nova 4"       , "NOVA_4"       , &cpu_set_model, &cpu_dsp_model, "Nova 4"       , "Nova 4    32 KW          MDV MDVS" },
{ UNIT_CPU_MASK, UNIT_NOVA_4X , "Nova 4/X"     , "NOVA_4/X"     , &cpu_set_model, &cpu_dsp_model, "Nova 4/X"     , "Nova 4   256 KW  MAP FPU MDV MDVS" },

{ OPT_64K      , OPT_64K      , "EXT64K"       ,   "EXT64K"	, &cpu_set_opt  , &cpu_dsp_opt  , "EXT64K"       , "enable  64K logical address space" },
{ OPT_64K      , OPT_64K      ,  NULL          , "NoEXT64K"	, &cpu_clr_opt  , &cpu_dsp_opt  ,  NULL          , "disable 64K logical address space" },
{ OPT_MDV      , OPT_MDV      , "MDV"          ,      "MDV"	, &cpu_set_opt  , &cpu_dsp_opt  , "MDV"          , "enable  Nova unsigned Multiply/Divide" },
{ OPT_MDV      , OPT_MDV      ,  NULL          ,    "NoMDV"	, &cpu_clr_opt  , &cpu_dsp_opt  ,  NULL          , "disable Nova unsigned Multiply/Divide" },
{ OPT_MDVS     , OPT_MDVS     , "MDVS"         ,     "MDVS"	, &cpu_set_opt  , &cpu_dsp_opt  , "MDVS"         , "enable  Nova   signed Multiply/Divide" },
{ OPT_MDVS     , OPT_MDVS     ,  NULL          ,   "NoMDVS"	, &cpu_clr_opt  , &cpu_dsp_opt  ,  NULL          , "disable Nova   signed Multiply/Divide" },
{ OPT_MAP      , OPT_MAP      , "MAP"          ,      "MAP"	, &cpu_set_opt  , &cpu_dsp_opt  , "MAP"          , "enable  Memory MAP"          },
{ OPT_MAP      , OPT_MAP      ,  NULL          ,    "NoMAP"	, &cpu_clr_opt  , &cpu_dsp_opt  ,  NULL          , "disable Memory MAP"          },
{ OPT_FPU      , OPT_FPU      , "FPU"          ,      "FPU"	, &cpu_set_opt  , &cpu_dsp_opt  , "FPU"          , "enable  Floating Point Unit" },
{ OPT_FPU      , OPT_FPU      ,  NULL          ,    "NoFPU"	, &cpu_clr_opt  , &cpu_dsp_opt  ,  NULL          , "disable Floating Point Unit" },

{ (MTAB_XTD | MTAB_VDV), (  4), NULL,   "4K", &cpu_set_size, NULL, NULL, "  4 KW memory" },
{ (MTAB_XTD | MTAB_VDV), (  8), NULL,   "8K", &cpu_set_size, NULL, NULL, "  8 KW memory" },
{ (MTAB_XTD | MTAB_VDV), ( 12), NULL,  "12K", &cpu_set_size, NULL, NULL, " 12 KW memory" },
{ (MTAB_XTD | MTAB_VDV), ( 16), NULL,  "16K", &cpu_set_size, NULL, NULL, " 16 KW memory" },
{ (MTAB_XTD | MTAB_VDV), ( 24), NULL,  "24K", &cpu_set_size, NULL, NULL, " 24 KW memory" },
{ (MTAB_XTD | MTAB_VDV), ( 32), NULL,  "32K", &cpu_set_size, NULL, NULL, " 32 KW memory" },
{ (MTAB_XTD | MTAB_VDV), ( 48), NULL,  "48K", &cpu_set_size, NULL, NULL, " 48 KW memory" },
{ (MTAB_XTD | MTAB_VDV), ( 64), NULL,  "64K", &cpu_set_size, NULL, NULL, " 64 KW memory" },
{ (MTAB_XTD | MTAB_VDV), ( 96), NULL,  "96K", &cpu_set_size, NULL, NULL, " 96 KW memory" },
{ (MTAB_XTD | MTAB_VDV), (128), NULL, "128K", &cpu_set_size, NULL, NULL, "128 KW memory" },
{ (MTAB_XTD | MTAB_VDV), (256), NULL, "256K", &cpu_set_size, NULL, NULL, "256 KW memory" },

#endif	// TARGET_NOVA

#ifdef	TARGET_ECLIPSE

// Mask Value     Match Value   Print String     Match String     Validation      Display         Descriptor       Help String
// -------------  -----------   ------------     ------------     --------------  --------------  ----------       ------
{ UNIT_CPU_MASK, UNIT_ECL_S100, "Eclipse S/100", "ECLIPSE_S/100", &cpu_set_model, &cpu_dsp_model, "Eclipse S/100", "Eclipse   32 KW          CHR    " },
{ UNIT_CPU_MASK, UNIT_ECL_S130, "Eclipse S/130", "ECLIPSE_S/130", &cpu_set_model, &cpu_dsp_model, "Eclipse S/130", "Eclipse  256 KW  MAP FPU CHR    " },
{ UNIT_CPU_MASK, UNIT_ECL_C150, "Eclipse C/150", "ECLIPSE_C/150", &cpu_set_model, &cpu_dsp_model, "Eclipse C/150", "Eclipse  256 KW  MAP FPU CHR CIS" },
{ UNIT_CPU_MASK, UNIT_ECL_S140, "Eclipse S/140", "ECLIPSE_S/140", &cpu_set_model, &cpu_dsp_model, "Eclipse S/140", "Eclipse 1024 KW  MAP FPU CHR    " },
{ UNIT_CPU_MASK, UNIT_ECL_S120, "Eclipse S/120", "ECLIPSE_S/120", &cpu_set_model, &cpu_dsp_model, "Eclipse S/120", "Eclipse  256 KW  MAP FPU CHR    " },
{ UNIT_CPU_MASK, UNIT_ECL_S280, "Eclipse S/280", "ECLIPSE_S/280", &cpu_set_model, &cpu_dsp_model, "Eclipse S/280", "Eclipse 1024 KW  MAP FPU CHR    " },
{ UNIT_CPU_MASK, UNIT_ECL_C380, "Eclipse C/380", "ECLIPSE_C/380", &cpu_set_model, &cpu_dsp_model, "Eclipse C/380", "Eclipse 1024 KW  MAP FPU CHR CIS" },

{ OPT_MAP      , OPT_MAP      ,    "MAP"       ,    "MAP"	, &cpu_set_opt  , &cpu_dsp_opt  , "MAP"          , "enable  Memory MAP feature"  },
{ OPT_MAP      , OPT_MAP      ,     NULL       ,  "NoMAP"	, &cpu_clr_opt  , &cpu_dsp_opt  ,  NULL          , "disable Memory MAP feature"  },
{ OPT_FPU      , OPT_FPU      ,    "FPU"       ,    "FPU"	, &cpu_set_opt  , &cpu_dsp_opt  , "FPU"          , "enable  Floating Point Unit" },
{ OPT_FPU      , OPT_FPU      ,     NULL       ,  "NoFPU"	, &cpu_clr_opt  , &cpu_dsp_opt  ,  NULL          , "enable  Floating Point Unit" },
{ OPT_CHR      , OPT_CHR      ,    "CHR"       ,    "CHR"	, &cpu_set_opt  , &cpu_dsp_opt  , "CHR"          , "enable  Eclipse Character Instruction Set" },
{ OPT_CHR      , OPT_CHR      ,     NULL       ,  "NoCHR"	, &cpu_clr_opt  , &cpu_dsp_opt  ,  NULL          , "disable Eclipse Character Instruction Set" },
{ OPT_CIS      , OPT_CIS      ,    "CIS"       ,    "CIS"	, &cpu_set_opt  , &cpu_dsp_opt  , "CIS"          , "enable  Eclipse Commercial Character Instruction Set" },
{ OPT_CIS      , OPT_CIS      ,     NULL       ,  "NoCIS"	, &cpu_clr_opt  , &cpu_dsp_opt  ,  NULL          , "disable Eclipse Commercial Character Instruction Set" },

{ (MTAB_XTD | MTAB_VDV), (   8), NULL,    "8K", &cpu_set_size, NULL, NULL, "   8 KW memory" },
{ (MTAB_XTD | MTAB_VDV), (  16), NULL,   "16K", &cpu_set_size, NULL, NULL, "  16 KW memory" },
{ (MTAB_XTD | MTAB_VDV), (  24), NULL,   "24K", &cpu_set_size, NULL, NULL, "  24 KW memory" },
{ (MTAB_XTD | MTAB_VDV), (  32), NULL,   "32K", &cpu_set_size, NULL, NULL, "  32 KW memory" },
{ (MTAB_XTD | MTAB_VDV), (  64), NULL,   "64K", &cpu_set_size, NULL, NULL, "  64 KW memory" },
{ (MTAB_XTD | MTAB_VDV), (  96), NULL,   "96K", &cpu_set_size, NULL, NULL, "  96 KW memory" },
{ (MTAB_XTD | MTAB_VDV), ( 128), NULL,  "128K", &cpu_set_size, NULL, NULL, " 128 KW memory" },
{ (MTAB_XTD | MTAB_VDV), ( 256), NULL,  "256K", &cpu_set_size, NULL, NULL, " 256 KW memory" },
{ (MTAB_XTD | MTAB_VDV), ( 512), NULL,  "512K", &cpu_set_size, NULL, NULL, " 512 KW memory" },
{ (MTAB_XTD | MTAB_VDV), ( 768), NULL,  "768K", &cpu_set_size, NULL, NULL, " 768 KW memory" },
{ (MTAB_XTD | MTAB_VDV), (1024), NULL, "1024K", &cpu_set_size, NULL, NULL, "1024 KW memory" },

#endif	// TARGET_ECLIPSE

{ (MTAB_XTD | MTAB_VDV | MTAB_VALR | UNIT_MEMORY)               , UNIT_MEMORY   , "display MEMSIZE", "MEMORY" , &cpu_set_size, &cpu_dsp_size, NULL, "set memory size (K[W|B], M[W|B] suffix recognized)"  },
{ (MTAB_XTD | MTAB_VDV | MTAB_VALR | MTAB_NMO  | MTAB_SHP)      , 0             , "HISTORY"        , "HISTORY", &hist_set    , &hist_show   , NULL, "set execution history buffer size" },

{ 0 , 0, NULL, NULL }
	} ;


DEVICE cpu_dev =
	{
	"CPU"			/* device name */
	, &cpu_unit		/* device unit table pointer */
	, cpu_reg		/* device registers */
	, cpu_mod		/* device modifiers */
	,  1			/* number of units */
	,  8			/* address radix */
	, 16			/* address width */
	,  1			/* address increment */
	,  8			/* data radix */
	, 16			/* data width */
	, &cpu_ex		/* exam    routine */
	, &cpu_dep		/* deposit routine */
	, &cpu_reset		/* reset   routine */
	, &cpu_boot		/* boot    routine */
	, NULL			/* attach  routine */
	, NULL			/* detach  routine */
	, NULL			/* 'context' pointer */
	, 0			/* flags */
	, 0			/* debug control */
	, NULL			/* debug flags */
	, NULL			/* memory size change routine */
	, NULL			/* logical device name */
	} ;


		/*--------------------------------------*/
		/*	       get_model_entry		*/
		/*--------------------------------------*/

	static CPU_TAB_ENTRY * get_model_entry (int32 model)
		{
		CPU_TAB_ENTRY *	tp ;

		/* find CPU table entry for specified CPU model */

		for ( tp = cpu_table ; tp->o_model != 0 ; ++tp )
		    if ( tp->o_model == model )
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
		    if ( tp->match == model )
			{ return ( tp ) ; }
		return ( NULL ) ;
		}


#define CDMASK          (CBIT | DMASK)                  /* carry + data (for 16-bit ACCs) */
#define CBIT            (DMASK + 1)                     /* carry bit */


//### #define	FOLLOW_INDIRECT_BIT( x )	if ( INDIRECT_BIT(x) ) { x = ext_indirect( x ) ; }

		/*  Temporary Eclipse cruft until sorted out...  */

//### #define	PMEM_READ_Z( x )	PMEM_READ( (x) )		/* (for future optimizations) */
//### #define	PMEM_WRITE_Z( x, d )	PMEM_WRITE( (x), (d) )


#define	E_OVERFLOW_CHECK	if ((S_word) E_GET_SP > (S_word) E_GET_SL) \
					goto e_stack_over ;

#define	E_UNDERFLOW_CHECK	if (! CPU_IS_ECLIPSE_S120 )			\
				    if ((S_word) E_GET_SP < (S_word) 0400)	\
					if ((E_GET_SL & 0x8000) == 0)		\
					    goto e_stack_under ;


	/* Eclipse support options */

#define	ECL_MAP_SUPPORT		(HAS_MAP)
#define	ECL_FPU_SUPPORT		(HAS_FPU)
#define	ECL_CHR_SUPPORT		(HAS_CHR)
#define	ECL_CIS_SUPPORT		(HAS_CIS)
#define	ECL_WCS_SUPPORT		(0)


#ifdef _NOT_YET_

		/*----------------------------------------------*/
		/*	   	   cpu_violation		*/
		/*----------------------------------------------*/

	static int cpu_violation( int code, int addr )
		{
		uint16		next_pc;
		int		map_bit;

		/* simplified MAP violation handler			*/
		/* determine generic violation type, set appropriate	*/
		/* generic MAP and specific MAP status			*/
		/* ...then force JMP to execute next Nova/Eclipse 	*/
		/* instruction						*/
		/*							*/
		/* possible 'code' values include:			*/
		/*							*/
		/*	MAP_S_WRITE	write protect			*/
		/*	MAP_S_VALIDITY	validity protect		*/
		/*	MAP_S_INDIRECT	indirect protect		*/
		/*	MAP_S_AUTOINDEX	autoindex protect		*/
		/*	MAP_S_IO	I/O access protect		*/
		/*	MAP_V_SVC	SVC (Nova 840 NIOC <MAP>)	*/
		/*							*/
		/*	reason						*/
		/*	PC						*/
		/*							*/
		/* what about...					*/
		/*	MAP_V_DREAD	handled in local code		*/
		/*	MAP_V_DWRITE	handled in local code		*/

		next_pc	= PC ;
		map_bit	= code ;
		switch ( code )
			{
		case MAP_V_WRITE:			/*  write      violation	*/
			if (CPU_IS_ANY_ECLIPSE)
				{
				emap_status &= ~(EMAP_S_SC | EMAP_S_LEF);
				}
			else if (CPU_IS_NOVA_840)
				{
				map_v_pc = (map_v_pc - 1) & AMASK ;
				next_pc = 041 ;
				}
			else
				{
				/* Nova 3 or Nova 4 */
				}
			break ;

		case MAP_V_DCH:				break ;		/*  DCH read/write violation	*/
			/* only Nova 3/D and Nova 4/X */
			break ;

		case MAP_V_VALIDITY:					/*  validity   violation	*/
			if (CPU_IS_ANY_ECLIPSE)
				{
				if (CPU_IS_ECLIPSE_S280_C380)
					{
					map_bit = EMAP_V_WP ;
					emap_status &= ~(EMAP_S_LEF | EMAP_S_IO | EMAP_S_WP | EMAP_S_INDIRECT) ;
					MAP_CLR_BITS( MAP_S_LEF | MAP_S_IO | MAP_S_WRITE | MAP_S_VALIDITY | MAP_S_INDIRECT ) ;
					emap_status &= ~(EMAP_V_IO | EMAP_V_WP | EMAP_V_INDIRECT | EMAP_S_LEF) ;
					MAP_SET_BITS( MAP_V_WRITE ) ;
					return ( 1 ) ;
					}
				emap_status &= ~(EMAP_S_LEF | EMAP_S_IO | EMAP_S_WP | EMAP_S_INDIRECT) ;
				MAP_CLR_BITS( MAP_S_LEF | MAP_S_IO | MAP_S_WRITE | MAP_S_VALIDITY | MAP_S_INDIRECT ) ;
				MAP_SET_BITS(MAP_V_VALIDITY);
				map_bit = EMAP_V_WP ;
				}
			else if (CPU_IS_NOVA_840)
				{
				map_bit  = MAP_V_VALIDITY ;
				next_pc = 040 ;
				}
			/* Nova 3 or Nova 4 */
			break ;

		case MAP_V_INDIRECT:			break ;		/*  indirect   violation	*/
			if (CPU_IS_ANY_ECLIPSE)
				{
				}
			if (CPU_IS_NOVA_840)
				{
				map_bit  = MAP_V_INDIRECT ;
				next_pc = 041 ;
				}
			/* Nova 3 or Nova 4 */
			break ;

		case MAP_V_AUTOINDEX:			break ;		/*  autoindex  violation	*/
			if (CPU_IS_ANY_ECLIPSE)
				{
				}
			else if (CPU_IS_NOVA_840)
				{
				/* not possible */
				}
			/* Nova 3 or Nova 4 */
			break ;

		case MAP_V_IO:				break ;		/*  I/O access violation	*/
			if (CPU_IS_ANY_ECLIPSE)
				{
				}
			else if (CPU_IS_NOVA_840)
				{
				map_bit  = MAP_V_IO ;
				next_pc = 040 ;
				}
			/* Nova 3 or Nova 4 */
			break ;

		case MAP_V_FPU:				break ;		/*  FPU access violation	*/
			if (CPU_IS_ANY_ECLIPSE)
				{
				}
			else if (CPU_IS_NOVA_840)
				{
				/* <do not know yet> */
				}
			/* Nova 3 or Nova 4 */
			break ;
			}
		MAP_SET_BITS( map_bit ) ;
		DEV_SET_INTR( INT_MAP ) ;
		DEV_CLR_INTR( INT_ION_MAP ) ;
		DEV_UPDATE_INTR ;
		PC = next_pc ;
		map_v_code = map_bit ; // just use map_v_code directly?
		longjmp( cpu_jmp_fault, 0 ) ; 
		return( 1 ) ;  /*  abort current instruction, set MMPU violation flag, resume execution  */
		}

#endif // _NOT_YET_

		/*----------------------------------------------*/
		/*	   	    cpu_violation		*/
		/*----------------------------------------------*/

	static int cpu_violation( int code, int addr )
		{
		uint16		next_pc;
		int		map_bit;
	//###	int		map_pbit;

		next_pc = PC ;
		map_bit	= 0 ;				/* protect ourselves from unexpected problems */
#ifdef	TARGET_ECLIPSE
		if (CPU_IS_ANY_ECLIPSE)
			{
			/*------------------------------------------------------*/
			/*			E c l i p s e			*/
			/*------------------------------------------------------*/

			next_pc = PC ;		/*$$$ this may be Eclipse type-dependent */
			emap_status  &= ~(EMAP_S_SC | EMAP_S_LEF);
			map_bit = 0 ;		//### "just in case..."
			if (map_ecl_sc)
				{
				MAP_SET_BITS( MAP_S_LAST_SC ) ;
				emap_status |= EMAP_S_SC ;
				map_ecl_sc = 0 ;
				}
			switch ( code )
				{
			case MAP_V_IO :
				map_bit = EMAP_V_IO ;
				MAP_SET_BITS( MAP_V_IO ) ;
				break ;

			case MAP_V_WRITE:
				MAP_SET_BITS( MAP_V_WRITE ) ;
				break ;

			case (MAP_V_VALIDITY | MAP_V_WRITE) :
				if ( CPU_IS_ECLIPSE_S280_C380 )
					{
					map_bit = EMAP_V_WP ;
					map_v_code = map_bit ; // just use map_v_code directly?

				//	MAP_CLEAR_BITS( (EMAP_S_LEF | EMAP_S_IO | EMAP_S_WP | EMAP_S_INDIRECT) )
				//	MMPU_CLEAR_BITS( (MMPU_S_LEF | MMPU_S_IO | MMPU_S_WRITE | MMPU_S_VALIDITY | MMPU_S_INDIRECT) )
					emap_status &= ~(EMAP_S_LEF | EMAP_S_IO | EMAP_S_WP | EMAP_S_INDIRECT) ;
					MAP_CLR_BITS( MAP_S_LEF | MAP_S_IO | MAP_S_WRITE | MAP_S_VALIDITY | MAP_S_INDIRECT ) ;

				//	MAP_CLEAR_BITS( (EMAP_V_IO | EMAP_V_WP | EMAP_V_INDIRECT | EMAP_S_LEF) )
				//	MAP_SET_BITS( map_bit )
					emap_status &= ~(EMAP_V_IO | EMAP_V_WP | EMAP_V_INDIRECT | EMAP_S_LEF) ;
					MAP_SET_BITS( MAP_V_WRITE ) ;
					return ( 1 ) ;
					}
				/* else fall into the following code.. */

			case MAP_V_VALIDITY :
				emap_status &= ~(EMAP_S_LEF | EMAP_S_IO | EMAP_S_WP | EMAP_S_INDIRECT) ;
				MAP_CLR_BITS( MAP_S_LEF | MAP_S_IO | MAP_S_WRITE | MAP_S_VALIDITY | MAP_S_INDIRECT ) ;
				MAP_SET_BITS(MAP_V_VALIDITY);
				break ;

			case MAP_V_INDIRECT :
				map_bit  = EMAP_V_INDIRECT ;
				if (map_status & MAP_S_INDIRECT)
					{
					MAP_SET_BITS( MAP_V_INDIRECT ) ;
					}
				break ;

			default :
				/*  display error message!  */
				printf( "\r\n<<< invalid 'map_violation' code: 0x%08x >>> \r\n", code ) ;
				fflush( stdout ) ;
				return ( -1 ) ;		/*  Tell the operator!  */
				}
			if (! MAP_PMAP_ENABLED)
				{
				/*  how can this be - is this a valid condition?  */
				printf( "\r\n<<< map not enabled - violation code: 0x%08x >>> \r\n", code ) ;
				fflush( stdout ) ;
				return ( 0 ) ;
				}

			/*  clear other status bits
			 *  add in ours
			 *  violation clears LEF mode according to diagnostics
			 */

		//	MAP_CLEAR_BITS( (EMAP_V_IO | EMAP_V_WP | EMAP_V_INDIRECT | EMAP_S_LEF) )
		//	MAP_SET_BITS( map_bit )

			emap_status &= ~(EMAP_V_IO | EMAP_V_WP | EMAP_V_INDIRECT | EMAP_S_LEF) ;
			emap_status |= map_bit ;
			DEV_SET_INTR(INT_MAP);
			DEV_UPDATE_INTR ;

		//###	return( 1 ) ;  /*  abort current instruction, set MMPU violation flag, resume execution  */
			}
#endif	// TARGET_ECLIPSE

#ifdef	TARGET_NOVA
		if (CPU_IS_NOVA_840)
			{
			/*------------------------------------------------------*/
			/*			  Nova 840			*/
			/*------------------------------------------------------*/

			//### also set violation in SC if/as appropriate

			next_pc  = PC ;		/*  (just in case not our trap)  */
			map_bit	 = 0 ;
		//###	map_pbit = 0 ;
			switch ( code )
				{
			case MAP_V_IO :
				map_bit  = MAP_V_IO ;
				next_pc = 040 ;
				break ;

			case MAP_V_WRITE:
				map_bit  = MAP_V_WRITE ;
				map_v_pc = (map_v_pc - 1) & AMASK ;
				next_pc = 041 ;
				break ;

			case (MAP_V_VALIDITY | MAP_V_WRITE) :
			case MAP_V_VALIDITY :
				map_bit  = MAP_V_VALIDITY ;
				next_pc = 040 ;
				break ;

			case MAP_V_INDIRECT :
				map_bit  = MAP_V_INDIRECT ;
				next_pc = 041 ;
				break ;

			default :
				/*  display error message!  */
				printf( "\r\n<<< invalid 'map_violation' code: 0x%08x >>> \r\n", code ) ;
		//###		if ( dev_intr & INT_SINGLE_CYCLE )
					{ return ( 0 ) ; }
				return ( -1 ) ;		/*  Tell the operator!  */
				}

			/*  "regular" mapped mode - set MAP trap flag  */

			DEV_SET_INTR( INT_MAP ) ;
			DEV_CLR_INTR( INT_ION_MAP ) ;
			PC = next_pc ;

			/*  if in single cycle, don't abort, else abort current instruction,
			 *  set MMPU violation flag, resume execution
			 */

			//###	return( (dev_intr & INT_SINGLE_CYCLE)? 0 : 1 ) ;
			map_v_code = map_bit ; // just use map_v_code directly?
			}
#endif	// TARGET_NOVA

		MAP_SET_BITS( map_bit ) ;
		DEV_SET_INTR( INT_MAP ) ;
		DEV_CLR_INTR( INT_ION_MAP ) ;
		DEV_UPDATE_INTR ;
		PC         = next_pc ;
		map_v_code = map_bit ; // just use map_v_code directly?
		longjmp( cpu_jmp_fault, 0 ) ;		// Wheeeee!!!!
		return( -1 ) ;  /*  abort current instruction, set MMPU violation flag, resume execution  */
		}

		/*  mapped memory access routines  */

#define	MAP_V_BITS	(MAP_V_IO | MAP_S_LEF | MAP_V_WRITE | MAP_V_VALIDITY | MAP_V_INDIRECT)


	/********************************************************/
	/*			pmem_rd				*/
	/********************************************************/

S_word pmem_rd( S_word addr )
	{
	int32	t ;
	int32	changed ;
	uint32	map_svstatus ;
	uint32	map_svpnum ;

	/*
	** return -1 if map VP violation
	** else memory contents
	*/
/*
        addr &= AMASK ;
	if (! MAP_EXISTS)
		{ return ( (addr < mem_size) ?  mem[addr] : mem_none ) ; }
*/
	changed = 0 ;
	if (map_pending != 0)
	    if ((--map_pending) == 0)
		{
		/* execute Single Cycle (SC) function */
		//$$$ add SC violation checking flags
		//$$$ add map_new_status != -1 check
		//$$$ add MAP_S_SC sanity check?
		if ( map_new_status != -1 )
			{ map_status = map_status ; }	//$$$ map change should not be pending!
		changed		= 1 ;
		map_svstatus	= map_status ;
		map_svpnum	= map_pnum ;
//### better ECLIPSE/NOVA test
		map_pnum	= (CPU_IS_ANY_ECLIPSE)
					? (
					    (
					      ((emap_status >>  2) & 0001)
					    | ((emap_status >> 14) & 0002)
					    ) + 1
					  )
				//%%%	    ((emap_status & EMAP_S_MAP_B) ? 2 : 1)	/* Eclipse with 2 maps */
				//%%%	  | ((emap_status & EMAP_S_NME  ) ? 4 : 3)	/* Eclipse with 4 maps */
				//%%%	  )
					: ((map_status  & MAP_S_SMAP_B) ? 2 : 1) ;	/* Novas: SC MAP A or B */
		if (CPU_IS_ANY_ECLIPSE)
			{
		//###	emap_status = (emap_status  &  (EMAP_S_NME | EMAP_S_MAP_NUM | EMAP_S_LEF | EMAP_S_IO | EMAP_S_WP | EMAP_S_INDIRECT | EMAP_S_MAP_B | EMAP_S_DCH | EMAP_S_UM)) ;
			emap_to_map( emap_status ) ;
		//###	map_svstatus &=  ~(MAP_V_WRITE | MAP_V_VALIDITY | MAP_V_INDIRECT | MAP_V_IO) ;  //### (and the others)
			}
		}
        addr &= 0xFFFF ; //%%% AMASK ;
	t = map_get_page( map_pnum, (addr >> 10) ) ;
	if ((t & MAP_A_VP) && MAP_PMAP_ENABLED /* validity protect always enabled */)
		{
		/* Eclipse: no violation trap if in SC mode */
		if (! map_ecl_sc)
			{
			//### signal error if not in SC mode, else ignore it
			cpu_violation( ((t & MAP_S_VALIDITY) ? MAP_V_VALIDITY : MAP_V_WRITE), addr ) ;
			}
		t = -1 ;
		}
	else
		{

		t = ((t & MAP_PHYS_MASK) << 10) + (addr & 01777) ;
//###		t = PHY_PMEM_READ( t ) ;
		t = PHYS_READ( t ) ;
		}

	if (changed)
		{
		/* exit Single Cycle (SC) function */
		//### restore map here
		// clear single cycle
		// restore map status
		if (CPU_IS_ANY_ECLIPSE)
			{
			// retain SC possible violation bits
			map_svstatus &= ~(MAP_V_BITS) ;
			map_svstatus |= (map_status & MAP_V_BITS) ;
			}
		map_status = map_svstatus ;
		map_pnum   = map_svpnum ;
		MAP_CLR_BITS( MAP_S_SC ) ;
//### better ECLIPSE/NOVA test
		if (CPU_IS_NOVA_840)
			{
			map_pnum = 0 ;			/* Nova 840 reverts to "supervisor" mode */
			MAP_CLR_BITS( MAP_S_PME | MAP_S_PMI ) ;
			}
		if (map_ecl_sc && (t == -1))
			{
			MAP_SET_BITS( MAP_S_LAST_SC ) ;
			}
		//### clear Eclipse SC flag
		map_ecl_sc = 0 ;			/* clear Eclipse single cycle flag */
		DEV_SET_INTR( INT_ION_MAP ) ;		/* allow device interrupts back in */
//###
		DEV_CLR_INTR( INT_NO_ION_PENDING ) ;
		DEV_UPDATE_INTR ;
		}
	return( t ) ;
	}


	/********************************************************/
	/*			pmem_wr				*/
	/********************************************************/

S_word pmem_wr( S_word addr, S_word datum )
	{
	int32	t ;
	int32	changed ;
	uint32	map_svstatus ;
	uint32	map_svpnum ;

	changed = 0 ;
	if (map_pending != 0)
	    if ((--map_pending) == 0)
		{
		/* execute Single Cycle (SC) function */
		//$$$ add SC violation checking flags
		//$$$ add map_new_status != -1 check
		//$$$ add MAP_S_SC sanity check?
		if (map_new_status != -1)
			{
			map_status = map_status ;  //$$$ map change should not be pending!
			}
		changed		= 1 ;
		map_svstatus	= map_status ;
		map_svpnum	= map_pnum ;
//### better ECLIPSE/NOVA test
		map_pnum	= (CPU_IS_ANY_ECLIPSE)
					? (
					    (
					      ((emap_status >>  2) & 0001)
					    | ((emap_status >> 14) & 0002)
					    ) + 1
					  )
				//%%%	    ((emap_status & EMAP_S_MAP_B) ? 2 : 1)	/* Eclipse with 2 maps */
				//%%%	  | ((emap_status & EMAP_S_NME  ) ? 4 : 3)	/* Eclipse with 4 maps */
				//%%%	  )
					: ((map_status  & MAP_S_SMAP_B) ? 2 : 1) ;	/* Novas: SC MAP A or B */
		map_pnum	= (CPU_IS_ANY_ECLIPSE)
					? ((emap_status & EMAP_S_MAP_B) ? 2 : 1)    /* Eclipse with 2 maps */
					: (( map_status & MAP_S_SMAP_B) ? 2 : 1) ;  /* Novas: SC MAP A or B */
		if (CPU_IS_NOVA_840 && (map_pnum > 1))
			{
			reason = reason ;
			}

		if (CPU_IS_ANY_ECLIPSE)
			{
		//###	emap_status = (emap_status  &  (EMAP_S_NME | EMAP_S_MAP_NUM | EMAP_S_LEF | EMAP_S_IO | EMAP_S_WP | EMAP_S_INDIRECT | EMAP_S_MAP_B | EMAP_S_DCH | EMAP_S_UM)) ;
			emap_to_map( emap_status ) ;
		//###	map_svstatus &=  ~(MAP_V_WRITE | MAP_V_VALIDITY | MAP_V_INDIRECT | MAP_V_IO) ;  //### (and the others)
			}
		}

        addr &= 0xFFFF ; //%%% AMASK ;
	t = map_get_page( map_pnum, (addr >> 10) ) ;

	if ((t & MAP_A_VP) && MAP_PMAP_ENABLED /* validity protect always enabled */)
		{
		/* Eclipse: no violation trap if in SC mode */
		if (! map_ecl_sc)
			{
			//### signal error if not in SC mode, else ignore it
			cpu_violation( ((t & MAP_S_VALIDITY) ? MAP_V_VALIDITY : MAP_V_WRITE), addr ) ;
			}
		datum = (S_word) -1 ;
		}
	else if ((t & MAP_A_WP) && MAP_PMAP_ENABLED && (MAP_WP_ENABLED))
		{
		/* Eclipse: no violation trap if in SC mode */
	//### always trap	if ( ! map_ecl_sc )
			{
			//### signal error if not in SC mode, else ignore it
			cpu_violation( ((t & MAP_S_VALIDITY) ? MAP_V_VALIDITY : MAP_V_WRITE), addr ) ;
			}
		datum = (S_word) -1 ;	/* indicate WP or VP violation */
		}
	else
		{
		t = ((t & MAP_PHYS_MASK) << 10) + (addr & 01777) ;
//###		PHY_PMEM_WRITE( t, datum ) ;
		PHYS_WRITE( t, datum ) ;
		}

	if (changed)
		{
		/* exit Single Cycle (SC) function */
		//### restore map here
		// clear single cycle
		// restore map status
		if (CPU_IS_ANY_ECLIPSE)
			{
			// retain SC possible violation bits
			map_svstatus &= ~(MAP_V_BITS) ;
			map_svstatus |= (map_status & MAP_V_BITS) ;
			}
		map_status = map_svstatus ;
		map_pnum   = map_svpnum ;
		MAP_CLR_BITS( MAP_S_SC ) ;
		if (map_ecl_sc && (datum == (S_word) -1))
			{
			MAP_SET_BITS( MAP_S_LAST_SC ) ;
			}
//### better ECLIPSE/NOVA test
		if (CPU_IS_NOVA_840)
			{
			map_pnum = 0 ;			/* Nova 840 reverts to "supervisor" mode */
			MAP_CLR_BITS( MAP_S_PME | MAP_S_PMI ) ;
			}
		map_ecl_sc = 0 ;			/* clear Eclipse pending flag */
		DEV_SET_INTR( INT_ION_MAP ) ;		/* allow device interrupts back in */
//###
		DEV_CLR_INTR( INT_NO_ION_PENDING ) ;
		DEV_UPDATE_INTR ;
		}
        return ( datum ) ;
	}


//### DCH map number should be added (0 = none, 1..4 for A..D)

	/********************************************************/
	/*			dmem_rd				*/
	/********************************************************/

S_word dmem_rd( int map_num, S_word addr )
	{
	int32	t ;
	static	char	mn[5]	= { '-', 'A', 'B', 'C', 'D' } ;

/*
	if (! MAP_EXISTS)
		{ return ( (addr < mem_size) ?  mem[addr] : mem_none ) ; }
*/
        addr &= 0xFFFF ; //%%% AMASK ;
	if (MAP_DMAP_ENABLED)
		{
		/* mapped DCH access */
		t = map_get_page( (MAP_DCH_OFFSET + 1 + map_num), (addr >> 10) ) ;
		if (t & MAP_A_VP)
			{
			/*  Nova 3, Nova 4 DCH errors set MAP BUSY flag  */
//###			printf( "\r\n    <<< DCH dmem_rd( %d, %06o ) violation, t = %d [0%o] [%c]   %d >>> \r\n", map_num, addr, t, t, mn[map_num], (t & 01777) ) ; fflush(stdout) ;

//###			cpu_violation( MAP_V_VALIDITY, addr ) ;
//###
//### Note: DG ZRDOS has map page violations, seems to be when loading program files into user
//###       logical address space (0 - 16 offsets, page 0 offset?)

//###			fprintf( stderr, "      DMAP Violation: map %d,  page %3d,  logical address %06o,   logical page: %03o \r\n",
//###					  map_num, (t & MAP_PHYS_MASK), addr, ((addr >> 10) & 037) ) ;

//###
	t = 0 ;		//### FIX ME!
/*
###			maps_show( stderr, (UNIT *) NULL, (int32) 0, (CONST void *) NULL ) ;
*/
			}
		else
			{
			t = ((t & MAP_PHYS_MASK) << 10) + (addr & 01777) ;
//###			t = PHY_DMEM_READ( t ) ;
			t = PHYS_READ( t ) ;
			}
		}
	else
		{
		/* unmapped DCH access */
		t = map_get_page( MAP_DCH_OFFSET, (addr >> 10) ) ;
		t = ((t & MAP_PHYS_MASK) << 10) + (addr & 01777) ;
//###		t = PHY_DMEM_READ( t ) ;
		t = PHYS_READ( t ) ;
		}
	return ( t ) ;
	}


	/********************************************************/
	/*			dmem_wr				*/
	/********************************************************/

S_word dmem_wr( int map_num, S_word addr, S_word datum )
	{
	int32	t ;

        addr &= 0xFFFF ; //%%% AMASK ;	//### no - may have 64KW addressing?
	if (MAP_DMAP_ENABLED)
		{
		/* mapped DCH access */
		t = map_get_page( (MAP_DCH_OFFSET + 1 + map_num), (addr >> 10) ) ;
		if (t & (MAP_A_WP | MAP_A_VP))
			{
			/*  Nova 3, Nova 4 DCH errors set MAP BUSY flag  */
printf( "\r\n    <<< DCH dmem_rd( %d, %06o ) violation, t = %d   %d >>> \r\n", map_num, addr, t, t & 01777 ) ; fflush(stdout) ;
			cpu_violation( MAP_V_VALIDITY, addr ) ;
//###
//### Note: DG ZRDOS has map page violations, seems to be when loading program files into user
//###       logical address space (0 - 16 offsets, page 0 offset?)
			fprintf( stderr, "      DMAP Violation: map %d,  page %3d,  logical address %6o \r\n",
					  map_num, (t & MAP_PHYS_MASK), addr ) ;
			maps_show( stderr, (UNIT *) NULL, (int32) 0, (CONST void *) NULL ) ;
			}
		else
			{
			t = ((t & MAP_PHYS_MASK) << 10) + (addr & 01777) ;
//###			PHY_DMEM_WRITE( t, datum ) ;
			PHYS_WRITE( t, datum ) ;
			}
		}
	else
		{
		/* unmapped DCH access */
		t = map_get_page( MAP_DCH_OFFSET, (addr >> 10) ) ;
		t = ((t & MAP_PHYS_MASK) << 10) + (addr & 01777) ;
//###		PHY_DMEM_WRITE( t, datum ) ;
		PHYS_WRITE( t, datum ) ;
		}
	return ( datum ) ;
	}


	/********************************************************/
	/*			pmem_rd_valid			*/
	/********************************************************/

int pmem_rd_valid( S_word addr )
	{
	int32	t ;

	if (! MAP_PMAP_ENABLED)
		{ return ( 1 ) ; }	/* all unmapped addresses are considered valid */
	t = map_get_page( map_pnum, (addr >> 10) ) ;
	if (t & MAP_A_VP)		/* validity protect always enabled */
		{ return ( 0 ) ; }	/* validity protected */
	return ( 1 ) ;			/* valid mapped address */
	}


	/********************************************************/
	/*			pmem_wr_valid			*/
	/********************************************************/

int pmem_wr_valid( S_word addr )
	{
	int32	t ;

	if (! MAP_PMAP_ENABLED)
		{ return ( 1 ) ; }	/* all unmapped addresses are considered valid */
	t = map_get_page( map_pnum, (addr >> 10) ) ;
	if (t & MAP_A_VP)		/* validity protect always enabled */
		{ return ( 0 ) ; }	/* validity protected */
	if ((t & MAP_A_WP) && (MAP_WP_ENABLED))
		{ return ( 0 ) ; }	/* write protected address */
	return ( 1 ) ;			/* valid mapped address */
	}


	/********************************************************/
	/*			dmem_rd_valid			*/
	/********************************************************/

int dmem_rd_valid( int map_num, S_word addr )
	{
	int32	t ;

	if (! MAP_DMAP_ENABLED)
		{ return ( 1 ) ; }	/* all unmapped addresses are considered valid */
	t = map_get_page( (MAP_DCH_OFFSET + 1 + map_num), (addr >> 10) ) ;
	if (t & MAP_A_VP)		/* validity protect always enabled */
		{ return ( 0 ) ; }	/* validity protected */
	return ( 1 ) ;			/* valid mapped address */
	}


	/********************************************************/
	/*			dmem_wr_valid			*/
	/********************************************************/

int dmem_wr_valid( int map_num, S_word addr )
	{
	int32	t ;

	if (! MAP_DMAP_ENABLED)
		{ return ( 1 ) ; }	/* all unmapped addresses are considered valid */
	t = map_get_page( (MAP_DCH_OFFSET + 1 + map_num), (addr >> 10) ) ;
	if (t & MAP_A_VP)		/* validity protect always enabled */ 
		{ return ( 0 ) ; }	/* validity protected */
	return ( 1 ) ;			/* valid mapped address */
	}


	static char	map_chars[8] = " ABCD???" ;


	/********************************************************/
	/*			   pmap_char			*/
	/********************************************************/

char pmap_char( void )
	{
	//%%% wart to help isolate I/O or trace modules from CPU dependencies;
	//%%% used by some I/O modules to display if A, B, [C, D] or no PGM map is active;
	//%%% valid for Nova/Eclipse systems, MVs use different map scheme;
	//
	// return ' ' if DCH not active, else 'A', 'B', 'C', 'D' if DCH active [or ' ' if error]
	//

	return ( map_chars[ (map_pnum & 07) ] ) ;
	}


	/********************************************************/
	/*			   dmap_char			*/
	/********************************************************/

char dmap_char( void )
	{
	//%%% wart to help isolate I/O modules from CPU dependencies;
	//%%% used by some I/O modules to display if A, B, [C, D] or no DCH map is active;
	//%%% valid for Nova/Eclipse systems, MVs use different map scheme;
	//%%% (dch_map_active() exists only for Novas/Eclipses at this time)
	//
	// return ' ' if DCH not active, else 'A', 'B', 'C', 'D' if DCH active [or ' ' if error]
	//

	return ( map_chars[ (map_dnum & 07) ] ) ;
	}

		/*----------------------------------------------*/
		/*	   	     map_reset			*/
		/*----------------------------------------------*/

	static t_stat map_reset( DEVICE * dptr )
		{
		if (CPU_IS_ANY_ECLIPSE)
			{
			emap_reset() ; //### emap_init() ;			/* Eclipse map */
			if (CPU_IS_ECLIPSE_S120)
				{ map_pmax = 4 ; }
			}
		else
			{
			if (CPU_IS_NOVA_3_OR_4)
				{ nmap_map_init() ; }	/* Nova 3 or Nova 4 map */
			else
				{ n840_map_init() ; }	/* wow - Nova 840! (great memories) */
			if (! HAS_MAP)
				{
				map_pmax = 0 ;		/* (Band-Aid(tm) until MAP interface fixed) */
				map_dmax = 0 ;
				}
			}
		/* use computer OPTION flags to determine if OPT_MAP,
		** and then use table values for map_pmax and map_dmax
		*/
		DEV_CLR_BUSY( INT_MAP ) ;		/* in case Nova 3/D, 4/X, clear MAP	*/
		DEV_CLR_DONE( INT_MAP ) ;		/* items and enable interrupts		*/
		DEV_CLR_INTR( INT_MAP ) ;
		DEV_SET_INTR( INT_ION_MAP ) ;
		DEV_UPDATE_INTR ;
		return ( SCPE_OK ) ;
		}


	/* MAP deposit */

static t_stat map_dep (t_value val, t_addr addr, UNIT *uptr, int32 sw)
	{
	return ( SCPE_NOFNC ) ;		/*### with support from MAP module */
	}


	/* map examine */

static t_stat map_ex (t_value * val, t_addr addr, UNIT * uptr, int32 sw)
	{
	return ( SCPE_NOFNC ) ;		/*### with support from MAP module */
	}


		/*--------------------------------------*/
		/*		 devs_show		*/
		/*--------------------------------------*/

	static t_stat devs_show( FILE * fp, UNIT * uptr, int32 val, CONST void * desc )
		{
		int	i ;

		fprintf( fp, "\n" ) ;
		for ( i = 0 ; i < 63 ; ++i )
			{
			if (((i % 8) == 0))
				{
				fprintf( fp, " %d", (i / 8) ) ;
				}
			else 
				{
				fprintf( fp, " " ) ;
				}
			}
		fprintf( fp, "\n" ) ;
		for ( i = 0 ; i < 63 ; ++i )
			{
			if ( ((i % 8) == 0) ) fprintf( fp, " " ) ;
			fprintf( fp, "%d", map_get_protect(i) ) ;
			}
		fprintf( fp, "\n\n" ) ;
		return ( SCPE_OK ) ;
		}


		/*--------------------------------------*/
		/*		 maps_show		*/
		/*--------------------------------------*/
		
	static t_stat maps_show( FILE * fp, UNIT * uptr, int32 val, CONST void * desc )
		{
		unsigned int	i, p ;
		static	char	mn[5]	= { '-', 'A', 'B', 'C', 'D' } ;

		/* (make this table-driven next rev) */

		fprintf( fp, "\r\n  log          USER" ) ;
		for ( p = 0 ; p <= map_pmax ; ++p )	fprintf( fp, "          " ) ;
		fprintf( fp, "DCH  ") ;
		fprintf( fp, "\r\n page    " ) ;

		for ( p = 0 ; p <= map_pmax ; ++p )	fprintf( fp, "        %c ", mn[p] ) ;
		fprintf( fp, "   " ) ;
		for ( p = 0 ; p <= map_dmax ; ++p )	fprintf( fp, "        %c ", mn[p] ) ;
		fprintf( fp, "\r\n ----    " ) ;
		for ( p = 0 ; p <= map_pmax ; ++p )	fprintf( fp, "       ---" ) ;
		fprintf( fp, "   " ) ;
		for ( p = 0 ; p <= map_dmax ; ++p )	fprintf( fp, "       ---" ) ;

		for ( i = 0 ; i < 32 /*### 64 */; ++i )
			{
			fprintf( fp, "\r\n   %2d    ", i ) ;
			for ( p = 0 ; p <= map_pmax ; ++p )
				{
				fprintf( fp, "    %c%c%4d", (MAP_GET_PAGE(p,i) & MAP_A_VP) ? 'V' : ' ', (MAP_GET_PAGE(p,i) & MAP_A_WP) ? 'W' : ' ', MAP_GET_PAGE(p,i) & (~(MAP_A_WP | MAP_A_VP)) ) ;
				}
			fprintf( fp, "   " ) ;
			for ( p = 0 ; p <= map_dmax ; ++p )
				{
				fprintf( fp, "    %c%c%4d", (MAP_GET_PAGE(p+MAP_DCH_OFFSET,i) & MAP_A_VP) ? 'V' : ' ', (MAP_GET_PAGE(p+MAP_DCH_OFFSET,i) & MAP_A_WP) ? 'W' : ' ', MAP_GET_PAGE(p+MAP_DCH_OFFSET,i) & (~(MAP_A_WP | MAP_A_VP)) ) ;
				}
			}
		fprintf( fp, "\r\n" ) ;
		fflush( fp ) ;
		return ( SCPE_OK ) ;
		}


	/*------------------------------------------------------*/
	/*			map02_instr			*/
	/*------------------------------------------------------*/

static int32 map02_instr( DEVICE * devp, int32 pulse, int32 code, int32 AC )
	{
	int32   iodata;

	iodata = 0 ;
	if (HAS_MAP)
		{
		if (CPU_IS_NOVA_3_OR_4)
			{ iodata = nmap_instruction( pulse, code, AC ) ; }
		else if (CPU_IS_NOVA_840)
			{ iodata = n840_instruction( pulse, code, AC ) ; }
		else if (CPU_IS_ANY_ECLIPSE)
			{ /* might be Eclipse ERCC or power supply or other special device */ }
		/* else WTF? */
		}
	return ( iodata ) ;
	}


	/*------------------------------------------------------*/
	/*			map03_instr			*/
	/*------------------------------------------------------*/

static int32 map03_instr( DEVICE * devp, int32 pulse, int32 code, int32 AC )
	{
	int32   iodata;

	iodata = 0 ;
	if (HAS_MAP)
		{
		if (CPU_IS_ANY_ECLIPSE) //###  /*### controlled with ECL_MAP_SUPPORT macro*/) )
			{ iodata = emap_instruction( pulse, code, AC ) ; }
		else if (CPU_IS_NOVA_3_OR_4)
			{ iodata = nmap1_instruction( pulse, code, AC ) ; }
		/* else WTF? */
		}
	return ( iodata ) ;
	}


static DIB map02_dib = { DEV_MAP, 0, 0, &map02_instr } ;

static UNIT map02_unit = { UDATA (NULL, UNIT_DISABLE, 0) };

static REG map_reg[] =
	{
	DEV_DG_REG_DEF( map02_dib, INT_V_MAP )

	{ DRDATA( PMAX     ,  map_pmax,       32 ) },
	{ DRDATA( PNUM     ,  map_pnum,       32 ) },
	{ DRDATA( DMAX     ,  map_dmax,       32 ) },
	{ DRDATA( DNUM     ,  map_dnum,       32 ) },

	{ ORDATA( STATUS   ,  map_status,     32 ) },
	{ ORDATA( VPC      ,  map_v_pc  ,     32 ) },
	{ ORDATA( VADDR    ,  map_v_addr,     32 ) },
	{ ORDATA( VCODE    ,  map_v_code,     32 ) },
	{ ORDATA( VDATA    ,  map_v_data,     32 ) },
	{ ORDATA( PCHECK   ,  map_check,      32 ) },
	{ DRDATA( PENDING  ,  map_pending,    32 ) },
	{ ORDATA( NEWSTATUS,  map_new_status, 32 ) },
	{ ORDATA( DEBUG    ,  map_debug,      32 ) },
	{ ORDATA( ECLSC    ,  map_ecl_sc,     32 ) },

	{ NULL }
	};


static MTAB map_mod[] = 
	{
	{ MTAB_XTD|MTAB_VDV|MTAB_NMO|MTAB_SHP, 0, "MAPS", "MAPS", NULL, &maps_show },
	{ MTAB_XTD|MTAB_VDV|MTAB_NMO|MTAB_SHP, 0, "DEVS", "DEVS", NULL, &devs_show },
	{ 0 }
	};


DEVICE map02_dev =
	{
	"MAP", &map02_unit, map_reg, map_mod,
	1, 8, 18, 1, 8, 16,
	&map_ex, &map_dep, &map_reset,
	NULL, NULL, NULL,
	&map02_dib, DEV_DISABLE
	};


static DIB map03_dib = { DEV_MAP1, 0, 0, &map03_instr } ;

static UNIT map03_unit = { UDATA (NULL, UNIT_DISABLE, 0) };


DEVICE map03_dev =
	{
	"MAP1", &map03_unit, map_reg, map_mod,
	1, 8, 18, 1, 8, 16,
	&map_ex, &map_dep, &map_reset,
	NULL, NULL, NULL,
	&map03_dib, DEV_DISABLE
	};



/*	FPU subsystem interface to Wild Hare Computer System's code

    Procedures

	L_word	fpu1_instruction( S_word instr, S_word ac	) ;
	L_word	fpu2_instruction( S_word instr, S_word ac	) ;
	L_word	fpu3_instruction( S_word instr, S_word ac	) ;
	int	fpu3_reset	( void				) ;
	int	fpu3_term	( void				) ;
	int	fpu3_init	( void				) ;

    Data
	fpu_cpu
	fpu_model
	fpu_status

 */

/* local FPU glue routine data
 */

	static t_stat fpu_rst(DEVICE * dptr )
		{
		if (CPU_IS_ANY_NOVA)
			{
			/* Novas use separate devices as FPU,	*/
			/* so must reset FPU if any NOVA	*/

			fpu3_reset() ;
			}
		return ( SCPE_OK ) ;
		}

	static t_stat fpu_dep (t_value val, t_addr addr, UNIT * uptr, int32 sw)
		{
		return ( SCPE_NOFNC ) ;		//### not yet supported
		}

	static t_stat fpu_ex (t_value * val, t_addr addr, UNIT * uptr, int32 sw)
		{
		return ( SCPE_NOFNC ) ;		//### not yet supported
		}


	static int32 fpu_instr( DEVICE * devp, int32 pulse, int32 code, int32 AC )
		{
		int32   iodata;
		DIB *	dibp ;
		S_word	iocode ;
		int	devcode ;

		iodata	= 0 ;
		iocode	= (S_word) (((code & 07) << 8) + ((pulse & 03) << 6)) ;
		dibp	= devp->ctxt ;
		devcode	= dibp->dnum ;
		if (HAS_FPU)
			{
			if      (devcode == 074) iodata = (int32) fpu1_instruction( (S_word) iocode, (S_word) AC ) ;
			else if (devcode == 075) iodata = (int32) fpu2_instruction( (S_word) iocode, (S_word) AC ) ;
			else if (devcode == 076) iodata = (int32) fpu3_instruction( (S_word) iocode, (S_word) AC ) ;
			}
		return ( iodata ) ;
		}


static DIB fpu74_dib = { DEV_FPU1,       0,              0, &fpu_instr } ;
static DIB fpu75_dib = { DEV_FPU2,       0,              0, &fpu_instr } ;
static DIB fpu76_dib = { DEV_FPU3, INT_FPU, DG_MSK_BIT_FPU, &fpu_instr } ;	/* FPU's "master" device code */

static UNIT fpu_unit = { UDATA (NULL, UNIT_DISABLE, 0) }; /* common unit for all 3 device codes */


static REG fpu_reg[] =
	{
	/* (use DEV. prefix as test case for future device common definitions) */
	{ FLDATAD( DEV.BUSY   , dev_busy  , INT_V_FPU, "device BUSY flag") },
	{ FLDATAD( DEV.DONE   , dev_done  , INT_V_FPU, "device DONE flag") },
	{ FLDATAD( DEV.NOINT  , dev_noint , INT_V_FPU, "device DONE does not cause interrupt flag") },
	{ FLDATAD( DEV.MASKED , dev_masked, INT_V_FPU, "device interrupts are masked out flag") },
	{ FLDATAD( DEV.INTRQ  , dev_intr  , INT_V_FPU, "device is requesting interrupt") },

	{ ORDATA ( FPU.CPU    , fpu_cpu   ,  32) },
	{ ORDATA ( FPU.MODEL  , fpu_model ,  32) },
	{ ORDATA ( FPU.STATUS , fpu_status,  32) },
	{ ORDATA ( FPU.PC     , fpu_pc    ,  32) },
#ifdef	TARGET_NOVA	/* Note: Eclipse and MV FPU registers are defined in CPU device */
	{ HRDATAD( FPU.FPAC.H , fpu_accs[0].dg_hi, 32, "Nova FPAC, high-order" ) },
	{ HRDATAD( FPU.FPAC.L , fpu_accs[0].dg_lo, 32, "           low -order" ) },
	{ HRDATAD( FPU.FTEMP.H, fpu_accs[1].dg_hi, 32, "Nova TEMP, high-order" ) },
	{ HRDATAD( FPU.FTEMP.L, fpu_accs[1].dg_lo, 32, "           low -order" ) },
	{ ORDATA ( FPU.RETURN , fpu_return,  32) },
#endif
	{ NULL }
	};


static MTAB fpu_mod[] = 
	{
//###	{ OPT_FPU_NOVA4,              0, "NOVA" , "NOVA" , &fpu_setcpu },
//###	{ OPT_FPU_NOVA4, OPT_FPU_NOVA4, "NOVA4", "NOVA4", &fpu_setcpu },
	{ 0 }
	};


DEVICE fpu74_dev =
	{
	"FPU1", &fpu_unit, fpu_reg, fpu_mod,
	1, 8, 18, 1, 8, 16,
	&fpu_ex, &fpu_dep, NULL /* let FPU3 reset the FPU */,
	NULL, NULL, NULL,
	&fpu74_dib, DEV_DISABLE
	};


DEVICE fpu75_dev =
	{
	"FPU2", &fpu_unit, fpu_reg, fpu_mod,
	1, 8, 18, 1, 8, 16,
	&fpu_ex, &fpu_dep, NULL /* let FPU3 reset the FPU */,
	NULL, NULL, NULL,
	&fpu75_dib, DEV_DISABLE
	};


DEVICE fpu76_dev =
	{
	"FPU", &fpu_unit, fpu_reg, fpu_mod,
	1, 8, 18, 1, 8, 16,
	&fpu_ex, &fpu_dep, &fpu_rst,
	NULL, NULL, NULL,
	&fpu76_dib, DEV_DISABLE
	};



		/*------------------------------------------------------*/

	int32 indirect( uint32 addr, uint32 chkmap, uint32 chkindx, uint32 addrmsk )
		{
		int32 orig, inter, i ;
	
		/* return:	>= 0	no error
		**		  -1	autoindex or indirect error
		*/
		addr &= addrmsk ;	/*  mask for autoindex testing  */
		orig = inter = PMEM_READ( addr ) ;
		if ( chkindx && ((S_word) (addr) <= (S_word) indx_top) && ((S_word) (addr) >= (S_word) AUTO_INC) )
			{
			if ( MAP_PMAP_ENABLED && (map_status & MAP_S_AUTOINDEX) )
				{ cpu_violation( MAP_V_AUTOINDEX, addr ) ; }
			if ( addr < AUTO_DEC )
				{ PMEM_WRITE( addr, ++inter ) ; }  /* auto-increment: 020-027 */
			else
				{ PMEM_WRITE( addr, --inter ) ; }  /* auto-decrement: 030-037 */
			}
		
		addr = inter & addrmsk ;
		if ( chkmap )
			{ map_change( CPU_IS_ANY_ECLIPSE ) ; }
		
		/*  WARNING: DG performs test on original location contents, some
		*		other vendors use possibly-modified-by-auto-indexing
		*		contents to determine whether to indirect again...
		*/
		
		if ((uint16) orig /* original value */ <= (uint16) AMASK /* for 32/64KW testing */)
			{ return ( addr ) ; }

//### have this pre-calculated based on model (setup)
		ind_max = (MAP_PMAP_ENABLED && (map_status & MAP_S_INDIRECT))? ((CPU_IS_ANY_ECLIPSE)? 13 : 14)  /* 13 for Eclipse */ : 65535 ; /* (set as indirect_max or defer_max) */

		for ( i = 0 ; i < ind_max ; i++ )
			{
			addr &= AMASK ;	/*  mask for autoindex testing  */
			orig = inter = PMEM_READ( addr ) ;
			if ( chkindx && ((S_word) (addr) <= (S_word) indx_top) && ((S_word) (addr) >= (S_word) AUTO_INC) )
				{
				if ( MAP_PMAP_ENABLED && (map_status & MAP_S_AUTOINDEX) )
					{ cpu_violation( MAP_V_AUTOINDEX, addr ) ; }
				if ( addr < AUTO_DEC )
					{ PMEM_WRITE( addr, ++inter ) ; }  /* auto-increment: 020-027 */
				else
					{ PMEM_WRITE( addr, --inter ) ; }  /* auto-decrement: 030-037 */
				}
			addr = inter & addrmsk ;
			
			if ( (uint16) orig /* original value */ <= (uint16) AMASK /* for 32/64KW testing */ )
				{ return ( addr ) ; }
			}

		// more indirect references than allowed
		if (MAP_PMAP_ENABLED && (map_status & MAP_S_INDIRECT))
			{ cpu_violation( MAP_V_INDIRECT, (PC - 1) ) ; }

		/* return error indication (32-bit value < 0)! */
		return ( 0 ) ;
		}

#ifdef	TARGET_ECLIPSE

//###%%%

//### #ifdef	ECLIPSE
//### #include "eclipse1.c"
//### #endif

	/*$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$*/
	/*			start of ECLIPSE1.C code		*/
	/*$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$*/



	/* Eclipse support options */

#define	ECL_MAP_SUPPORT		(HAS_MAP)
#define	ECL_FPU_SUPPORT		(HAS_FPU)
#define	ECL_CHR_SUPPORT		(HAS_CHR)
#define	ECL_CIS_SUPPORT		(HAS_CIS)
#define	ECL_WCS_SUPPORT		(0)

#define	INDIRECT_BIT( x )	(x) & 0x8000


#define	EXTENDED_ADDRESS( x )	dstAC = srcAC = PMEM_READ( PC ) & 0xFFFF ;	\
				if ( dstAC & 0x4000 ) {  dstAC |= 0x8000 ; }	\
				dstAC = ( dstAC + x ) & 0xFFFF ;


static	S_word	ebits [ 16 ] =
	{
	0x8000,	0x4000,	0x2000,	0x1000,	0x0800,	0x0400,	0x0200,	0x0100,
	0x0080,	0x0040,	0x0020,	0x0010,	0x0008,	0x0004,	0x0002,	0x0001
	} ;



		/*------------------------------------------------------*/
		/*		Eclipse-only support routines		*/
		/*------------------------------------------------------*/

	static S_word lef_ea( int inst )
		{
		int32		ea ;

		/*--------------------------------------------------------------*/
		/*  Calculate Eclipse LEF "Effective Address" based on		*/
		/*  specified instruction.					*/
		/*								*/
		/*  Used -only- by Eclipse LEF code since this returns full 16	*/
		/*  bits rather than 15 bits of 'regular' instructions.		*/
		/*								*/
		/*  Whoa!  S/140, S/120 spec is for a 15-bit result...!		*/
		/*--------------------------------------------------------------*/

		ea = (int32)(int16)(int8) inst ;	/* (sign-extend low-order IR byte) */
		switch ( (inst >> 8) & 0x003 )
			{
		case 0: ea =  ea & 0377 ;	break ; /* page zero */
		case 1: ea = (ea + PC - 1) ;	break ; /* PC relative */
		case 2: ea = (ea + AC[2]) ;	break ; /* AC2 relative */
		case 3: ea = (ea + AC[3]) ;	break ; /* AC3 relative */
			}
		/* if indirect, do not check autoindex (?) */
		if ( inst & I_IND )                               /* indirect? */
		    if ( (ea=indirect(ea,1,1,0xFFFF)) < 0 )
			{
		//###	reason = STOP_IND;
		//###	continue ;
			ea = ea ;		/* (for debugging) */
			}
		/* NO! return 15-bit value + 1B0 */
		return ( ea & 0x7FFF ) ;	/* return 15-bit value */
//###		return ( ea & 0xFFFF ) ;	/* return 16-bit value(!) */
		}


	/*==============================================================*/
	/*			     ext_mem_ref			*/
	/*==============================================================*/

PUBLIC int ext_mem_ref( int index )
	{
	int		srcAC ;		/*  original value	*/
	int		dstAC ;		/*  displacement value	*/

	/*--------------------------------------------------------------*/
	/*  Handle extended addressing references			*/
	/*  PC has word address of source or target			*/
	/*  (of 2-word FPU instruction)					*/
	/* (currently used by Eclipse FPU data movement)		*/
	/* (clean this up/refactor)					*/
	/*--------------------------------------------------------------*/

	switch ( (index & 3) )
		{
	case 0:	/*  page 0        */	dstAC = srcAC = PMEM_READ( PC ) ;	break ;
	case 1:	/*  PC relative   */	EXTENDED_ADDRESS( PC    )		break ;
	case 2:	/*  AC2 relative  */	EXTENDED_ADDRESS( AC[2] )		break ;
	case 3:	/*  AC3 relative  */	EXTENDED_ADDRESS( AC[3] )		break ;
		}

	if (INDIRECT_BIT(srcAC))
		{
		/*  follow indirect chain - maybe auto inc/dec also  */

		map_change(CPU_IS_ANY_ECLIPSE) ; /* (of course we are an Eclipse!) */
		dstAC = indirect( dstAC, 0, 0, AMASK ) ; //###  ext_indirect( dstAC )? ;
		}
	return ( dstAC & 0x7FFF ) ;
	}

#endif	// TARGET_ECLIPSE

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
	t = PMEM_READ( (bp >> 1) ) ;
	t = (bp & 0x0001)
		? (S_word) ((datum & 0x00FF) | (t & 0xFF00))
		: (S_word) ((datum <<     8) | (t & 0x00FF)) ;
	PMEM_WRITE( (bp >> 1), (S_word) t ) ;
	return ( datum & 0377 ) ;
	}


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

	t = PMEM_READ( ((bp & 0xFFFF) >> 1) ) ;
	if ( ! (bp & 0x0001) )
		{ t >>= 8 ; }
	return ( t & 0377) ;
	}



	/*--------------------------------------------------------------*/
	/* S/140 and later secret maintenance instructions		*/
	/*--------------------------------------------------------------*/


void cpu_memory_size( void )
	{
	S_word		tmp ;

	/*
	** Eclipse S/140, S/280, C/380 secret "memory size" microcode
	** 
	** 	enter:					exit:
	** 
	** AC0	first  logical address			<unchanged>
	** AC1	second logical address			<unchanged>
	** AC2	repeat count				0
	** 
	** Repeat count counts down to zero.
	*/

	for ( ; AC[2] != 0 ; AC[2] = (AC[2] - 1) & 0xFFFF )
		{
		tmp = PMEM_READ( AC[0] ) ;
		tmp = PMEM_READ( AC[1] ) ;
		}
	}


void cpu_gallop( void )
	{
	/*
	** Eclipse S/140, S/280, C/380 secret "galloping bits" memory diagnostic
	**
	**	enter:					good exit:
	**
	** AC0	<unused>				AC0	<unchanged>
	** AC1	<unused>				AC1	<unchanged>
	** AC2	number of elements upon entry		AC2	complement of background data
	** AC3	complement of background data		AC3	complement of background data
	**
	** SP	used by microcode but is preserved
	**						Error Exit:
	**
	**						AC0	<unchanged>
	**						AC1	<unchanged>
	**						AC2	bad data
	**						AC3	expected data value
	**	called from MAP A, uses MAP B
	*/

	AC[2] = AC[3] ;
	}


int cpu_cntst( void )
	{
	S_word		tmp ;

	/*
	** Eclipse S/140, S/280, C/380 secret "contest" memory diagnostic
	** 
	** 	AC2	000040
	** 	AC3	assembly language return address(?)
	**
	*/

	tmp = AC[3] ;
	return ( tmp ) ;
	}


void cpu_blink( void )
	{
	/*
	** Blink the CPU or console LED
	*/
	}


void cpu_psmar( void )
	{
	/*
	** Power supply margin - control power voltage(s)
	**
	**	enter:   accumulator value:
	**
	**	0	must be one
	**	1:7	must be zeros
	**	8	margin +5 volts -10 %
	**	9	margin +5 volts + 5 %
	**	10	margin +12 volds -1 volt
	**	11	margin +12 volts +1 volt
	**	12	margin -5 volts -10 %
	**	13	margin -5 volts + 5 %
	**	14	disable the power ok detector
	**	15	shut down power supply for 2 seconds
	**
	**	accumulators unchanged
	*/
	}

/*
** int wcs_lcsf( S_word w0, S_word w1, S_word w2, S_word w3, S_word ac )
**	{
**	return ( 0 ) ;
**	}
*/


	/*$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$*/
	/*			end of ECLIPSE1.C code			*/
	/*$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$*/




	/****************************************************************/
	/*			     sim_instr				*/
	/****************************************************************/

t_stat sim_instr (void)
	{
	int32	IR ;

	/* Restore register state */

	if (build_devtab() != SCPE_OK)			/* build (I/O) device dispatch table */
		{ return ( SCPE_IERR ) ; }
	RDOS_MODE_INIT
	PC	= saved_PC & AMASK ;			/* load local PC */
	CARRY	= CARRY & CBIT ;
	reason	= 0;
	mask_out (pimask) ;				/* reset int system */

	if ((cpu_jmp_fault_code=setjmp(cpu_jmp_fault)) > 1)
		{
		/*  return here from some type of map violation...	*/
		/*  'setjmp' setup returns 0, so ignore that;		*/
		/*  'longjmp' returns 1 by default, else user code > 1	*/
		/*  returned to us means exit emulation with special	*/
		/*  return code.					*/

		return( cpu_jmp_fault_code /* SCPE_IERR */ ) ;	/*  indicate error  */
		}

	/* Main instruction fetch/decode loop */

    next_instruction:	/*----------------------------------------------*/
			/*	     <----- next_instruction		*/
			/*----------------------------------------------*/

	while (reason == 0)
		{ 					/* loop until halted */
		int32 src, srcAC, dst, dstAC;		//###

		DIO_INTR_DCHR( 0 ) ;	/*  check on hardware interrupts and data channel 
//###					**  (if supported and it is time to do so)
//###					*/
		if (sim_interval <= 0)
		    if ((reason = sim_process_event()) != 0)
			{ break ; }		// exit instruction execution

		if (dev_intr > INT_PENDING)	/* interrupt or exception? */
			{
			if (dev_intr & INT_TRAP)
				{
				/*----------------------------------------------*/
				/*		        TRAP			*/
				/*----------------------------------------------*/

				DEV_CLR_INTR( INT_TRAP ) ; 	/* clear trap flag */
			//###	if (os_trap)
			//###		{
			//###		reason = os_svc() ;
			//###		continue ;
			//###		}
				DEV_CLR_INTR( INT_ION_MAP ) ;	/* inhibit hardware interrupts */
				MAP_SET_PNUM( 0 ) ;		/* disable MAP */
			//###	PCQ_ENTRY ;              	/* save old PC */
				if (CPU_IS_ANY_ECLIPSE)
					{
#ifdef	TARGET_ECLIPSE
				//### if mapped system:
				//###		DEV_CLR_INTR( INT_ION_MAP ) ;	/* inhibit hardware interrupts */
					MAP_CLR_BITS( MAP_S_PME ) ;
					//### MAP_DISABLE				/*  turn off map if supported  */
					//### DEV_CLEAR_INTR( INT_NO_ION_PENDING )	/*  clear delay ION handling flag  */
					DEV_CLR_INTR( INT_NO_ION_PENDING ) ;
					if (IR != SVC)
						{
						E_PUSH( AC[0] )
						E_PUSH( AC[1] )
						E_PUSH( AC[2] )
						E_PUSH( AC[3] )
						E_PUSH( ((PC & 0x7FFF) | ((CARRY) ? 0x8000 : 0x0000)) )
						}
					PC = indirect( 002, 0, 0, AMASK ) ; //### ext_indirect( 002 ) ;
					E_OVERFLOW_CHECK
#endif	// TARGET_ECLIPSE
					}
				else if (CPU_IS_NOVA_3_OR_4)
					{
					MAP_CLR_BITS( MAP_S_SC | MAP_S_PMI ) ;	/* clear SC flag */
					if ( map_status & MAP_S_PME )
						{ MAP_SET_BITS( MAP_S_PMI ) ; }	/* inhibit mapping */
					// ### (what about map_pending and map_new_status???)
					PMEM_WRITE( 046, ((PC - 1) & AMASK) ) ;	/* save PC in 046 */
					PC = indirect( 047, 1, 1, AMASK ) ;	/* jmp @ 47 */
					}
				else /* Nova 840 NIOC MAP (we hope 'cause unmapped Novas can't trap!) */
					{
					/* (check SVC flag in here?) */
					// what about map_pending and map_new_status???
					map_v_pc = (PC - 1) & AMASK ;
					MAP_CLR_BITS( MAP_S_PME | MAP_S_PMI | MAP_S_SC ) ;
					DEV_CLR_INTR( INT_NO_ION_PENDING ) ;
					DEV_CLR_INTR( INT_ION ) ;		/* intr off */
					PC = 042 ;				/* JMP -to- 042 */
					}
				}
			else if ( dev_intr & INT_MAP )
				{
				/*----------------------------------------------*/
				/*		         MAP			*/
				/*----------------------------------------------*/

				DEV_CLR_INTR( (INT_ION | INT_MAP) ) ;	/* turn off interrupts	and	*/
									/* clear violation bit		*/
									/* (-MUST- be done before next	*/
									/*  emulated instruction)	*/
			//###	PCQ_ENTRY ;  				/* save old PC			*/
				MAP_SET_PNUM( 0 ) ;			/* turn off map if supported 	*/
			//###	MAP_SET_BITS( MAP_S_PMI ) ;
			//	MAP_SET_BITS( MAP_S_PME ) ;
				if (CPU_IS_ANY_ECLIPSE)
					{
#ifdef	TARGET_ECLIPSE
				//###	MAP_DISABLE			/*  turn off map		*/
					DEV_CLR_INTR( INT_MAP ) ;	/*  clear violation bit		*/
									/*  (-MUST- be done before next	*/
									/*   Eclipse instruction)	*/
					DEV_CLR_INTR( INT_ION_MAP ) ;	/*  inhibit interrupts via map	*/

					E_PUSH(AC[0])
					E_PUSH(AC[1])
					E_PUSH(AC[2])
					E_PUSH(AC[3])
					E_PUSH(((PC & 0x7FFF) | ((CARRY) ? 0x8000 : 0x0000)))

					/*  Note:  INT_MAP must be cleared at this point (done above)  */
				//###	dev_intr |= ion_defer;		/*  update any ION defer just	*/
									/*  like regular instruction	*/
					PC = indirect(003, 0, 0, AMASK);	//### ext_indirect( 003 ) ;
#endif	// TARGET_ECLIPSE
					}
				else if (CPU_IS_NOVA_3_OR_4)
					{
					MAP_CLR_BITS( MAP_S_SC ) ;	/* clear SC flag */
					MAP_SET_BITS( MAP_S_PMI ) ;	/* inhibit mapping */
					DEV_CLR_DONE( INT_MAP ) ;	/* clear map and */
					DEV_CLR_INTR( INT_STK ) ;	/* stack fault flags */
					PMEM_WRITE( 046, PC ) ;		/* (value should be ignored) */
					PC = indirect( 047, 1, 1, AMASK ) ;  /* jmp @ 047 */
					}
				else /* Nova 840 */
					{
					/* Nova 840 (we hope) */
					/* PC location should alread be properly set */
					DEV_CLR_INTR( INT_ION_MAP ) ;
					PC = 041 ;			/* jmp to 041 */
					}
				}
			else if (dev_intr & (INT_DEV | INT_STK))
				{
				/*----------------------------------------------*/
				/*   Nova stack fault or any device interrupt	*/
				/*----------------------------------------------*/

				MAP_CLR_BITS( MAP_S_INT_IN_USER ) ;
				if ( map_pnum != 0 )
					{ MAP_SET_BITS( MAP_S_INT_IN_USER ) ; }
				DEV_CLR_INTR( INT_ION ) ;		/* disable interrupts */
			//###	PCQ_ENTRY ;  				/* save old PC */

				if (CPU_IS_ANY_ECLIPSE)
					{
					DEV_CLR_INTR( INT_NO_ION_PENDING ) ;	/* clear ION delay */
					MAP_SET_PNUM( 0 ) ;		/* enter supervisor mode */
					}
				else if (CPU_IS_NOVA_3_OR_4)
					{
					if ( map_status & (MAP_S_PME | MAP_S_PMI) ) 
						{ MAP_SET_BITS( MAP_S_PMI ) ; }
					else
						{ MAP_CLR_BITS( MAP_S_PMI ) ; }
					MAP_SET_PNUM( 0 ) ;		/* enter supervisor mode */
					MAP_CLR_BITS( MAP_S_SC ) ;	/* clear SC flag */
					MAP_SET_BITS( MAP_S_PMI ) ;	/* inhibit mapping */
					}
				PMEM_WRITE( 0, PC );
				MAP_SET_PNUM( 0 ) ;			/* all systems should be unmapped at this point */
				MAP_CLR_BITS( MAP_S_SC ) ;
			//###	MAP_SET_BITS( MAP_S_PMI ) ;		/* inhibit mapping */
				PC = 001 ;				/* assume device interrupt: jmp @ 1 */
				if (dev_intr & INT_STK)       		/* stack overflow? (must be Nova 3 or Nova 4 */
					{
					DEV_CLR_INTR( INT_STK ) ;      	/* clear stack fault */
					PC = 003 ;			/* jmp @ 3 */
					}
				PC = indirect( PC, 1, 1, AMASK ) ;
				}
			else
				{
				/* unknown condition - tell somebody something! */
				reason = SCPE_INVSW ;
				continue ;
				}
			/* PC should have address of trap/interrupt/<whatever exception> handler at this point */
			}  /* --- end interrupt handling --- */

		if (sim_brk_summ && sim_brk_test(PC, SWMASK ('E')))	/* instruction [logical] address breakpoint? */
			{
			/* Note: breakpoint on Eclipse XCT instruction looks only at the
			**       initial address, not any addresses of the ensuing instructions
			*/
			reason = STOP_EBKPT ;				/* stop simulation */
			break;
			}
		RDOS_MODE_CHECK						/* handle native RDOS functions */
		IR = PMEM_READ( PC ) ;					/* fetch instr */

		if (sim_brk_summ && sim_brk_test(IR, SWMASK('I')))	/* instruction value breakpoint? */
			{   //$$$ EMULATION_EXIT( STOP_IBKPT )
			reason = STOP_IBKPT ;				/* stop simulation */
			break;
			}

	    xct_resume:	/* (Eclipse XCT instruction resume point) */

		if (hist_cnt)
			{
			hist_save( PC, IR ) ;				/*  PC, dev_intr unchanged */
			if (hist_cnt == 1)
				{ hist_show( stderr, NULL, 0, NULL ) ; } /* trace instead! */
			}
		INCREMENT_PC ;
		DEV_SET_INTR( INT_NO_ION_PENDING ) ;			/* clear any ION delay */
		DEV_UPDATE_INTR ;
		--sim_interval ;
		++totalInsts ;						/* count another instruction executed */

		/* (code not performance-optimized in this rev) */
		/* test for reNOVAte/SimH */

#ifndef	NEXT
  #define  NEXT				goto next_instruction ; //%%% continue ;
#endif


#define	NEXT_INSTRUCTION	continue ;	/* reNOVAte: NEXT
						** SimH:     continue
						*/

/*
**  Note: some [mapped (Eclipse?)] machines test resolution address validity before updating the PC)
**
** (JMP/JSR assumes mapped system so PMEM_READ will cause fault if appropriate;
**  PMEM_READ_VALID() call could be eliminated if map not active;
**  should we test for mapped?  Better performance but is it worth it?).
**
** PCQ_ENTRY could be updated with our JMP/JSR information in future release.
*/
				/* Nova, Eclipse and MV macros */

#define	JMP( addr )		{					\
				if (PMEM_READ_VALID(addr))		\
					{ /*### PCQ_ENTRY ; ###*/	\
					PC = addr ;			\
					NEXT_INSTRUCTION		\
					}				\
				PC = ((PC - 1) & AMASK) ;		\
				PMEM_READ(addr) ;			\
				NEXT_INSTRUCTION			\
				}

#define	JSR( addr )		{					\
				if (PMEM_READ_VALID(addr))		\
					{ /*### PCQ_ENTRY ; ###*/	\
					AC[3] = PC ;			\
					PC    = addr ;			\
					NEXT_INSTRUCTION		\
					}				\
				PC = ((PC - 1) & AMASK) ;		\
				PMEM_READ(addr) ;			\
				NEXT_INSTRUCTION			\
				}


#define	XSZ( addr, op )		{ register int32 t ;			\
									\
				t = (PMEM_READ(addr) op 1) & DMASK ;	\
				PMEM_WRITE(addr,t) ;			\
				if (t == 0)				\
					 { INCREMENT_PC ; }		\
				NEXT_INSTRUCTION			\
				}

#define	LDA_AC( addr, ac )	{					\
				if (map_ecl_sc)				\
					 { map_pending = 1 ; }		\
				ac = PMEM_READ(addr) ;			\
				NEXT_INSTRUCTION			\
				}

#define	STA_AC( addr, ac )	{					\
				if (map_ecl_sc)				\
					 { map_pending = 1 ; }		\
				PMEM_WRITE( addr, ac ) ;		\
				NEXT_INSTRUCTION			\
				}


				/* Only Eclipse and MV macros */

#define	ELDA_AC( addr, ac )	{					\
				if (map_ecl_sc)				\
				    if (CPU_IS_ECLIPSE_S120)		\
					 { map_pending = 1 ; }		\
				ac = PMEM_READ(addr) ;			\
				NEXT_INSTRUCTION			\
				}

#define	ESTA_AC( addr, ac )	{					\
				if (map_ecl_sc)				\
				    if (CPU_IS_ECLIPSE_S120)		\
					 { map_pending = 1 ; }		\
				PMEM_WRITE( addr, ac ) ;		\
				NEXT_INSTRUCTION			\
				}


		if (IR & 0x8000)
			{							/* ALU instruction */
			srcAC = (IR >> 13) & 3 ;				/* get src AC # */
			dstAC = (IR >> 11) & 3 ;				/* get dst AC # */

			/* (could optimize for Eclipse instruction test at this point) */

			switch ((IR >>  4) & 3)					/* decode carry */
				{
			case 0:	src = AC[srcAC] | CARRY ;			break ;	/* load */
			case 1:	src = AC[srcAC] ;				break ;	/* clear */
			case 2:	src = AC[srcAC] | CBIT ;			break ;	/* set */
			case 3:	src = AC[srcAC] | (CARRY ^ CBIT) ;		break ;	/* complement */
				}

			switch ((IR >> 8) & 7)					/* decode ALU function */
				{
			case 0:	src =   src ^ DMASK ;				break ; /* COM */
			case 1:	src = ((src ^ DMASK) + 1) & CDMASK;		break ; /* NEG */
			case 2:	/* move src to dst */				break ;	/* MOV */
			case 3:	src = ( src + 1) & CDMASK;			break ;	/* INC */
			case 4:	src = ((src ^ DMASK) + AC[dstAC]) & CDMASK;	break ; /* ADC */
			case 5:	src = ((src ^ DMASK) + AC[dstAC] + 1) & CDMASK;	break ; /* SUB */
			case 6:	src = ( src + AC[dstAC]) & CDMASK;		break ;	/* ADD */
			case 7: src =   src & (AC[dstAC] | CBIT);		break ;	/* AND */
				}

			switch ((IR >> 6) & 3)					/* decode shift */
				{
			case 0:							break ;	/* none */
			case 1:	src = ((src << 1) | (src >> 16)) & CDMASK;	break ; /* left */
			case 2:	src = ((src >> 1) | (src << 16)) & CDMASK;	break ;	/* right */
			case 3:	src = ((src & 0377) << 8)
				    | ((src >> 8) & 0377)
				    | (src & CBIT);				break ; /* swap */
				}

			switch (IR & 017)					/* decode skip and load/no-load functions */
				{
			case  0:						break ;  /* no skip test */
			case  1:	                  INCREMENT_PC ;	break ;	/* SKP */
			case  2: if ( src <  CBIT)        INCREMENT_PC ;	break ; /* SZC */
			case  3: if ( src >= CBIT)        INCREMENT_PC ;	break ; /* SNC */
			case  4: if ((src & DMASK) == 0)  INCREMENT_PC ;	break ; /* SZR */
			case  5: if ((src & DMASK) != 0)  INCREMENT_PC ;	break ; /* SNR */
			case  6: if ( src <= CBIT)        INCREMENT_PC ;	break ; /* SEZ */
			case  7: if ( src >  CBIT)        INCREMENT_PC ;	break ; /* SBN */
			    /* 8-15 do NOT update the destination AC and carry flag */
			case  8:
				/* ALU no-load function does not update AC[dst] or carry,
				** so use 'continue' rather than 'break'.
				** also, no-load + no skip = TRAP on Nova 3, Nova 4,
				** and = Eclipse instructions on Eclipse.
				*/
#ifdef	TARGET_ECLIPSE
				goto eclipse_instruction ;			/* no load, no skip */
#endif	// TARGET_ECLIPSE
#ifdef	TARGET_NOVA
				 if (CPU_IS_NOVA_3_OR_4) { DEV_SET_INTR( INT_TRAP ) ; DEV_UPDATE_INTR ; }
#endif	// TARGET_NOVA
										continue ; /* no load */
			case  9:	                  INCREMENT_PC ;	continue ; /* SKP */
			case 10: if ( src <  CBIT)        INCREMENT_PC ;	continue ; /* SZC */
			case 11: if ( src >= CBIT)        INCREMENT_PC ;	continue ; /* SNC */
			case 12: if ((src &  DMASK) == 0) INCREMENT_PC ;	continue ; /* SZR */
			case 13: if ((src &  DMASK) != 0) INCREMENT_PC ;	continue ; /* SNR */
			case 14: if ( src <= CBIT)        INCREMENT_PC ;	continue ; /* SEZ */
			case 15: if ( src >  CBIT)        INCREMENT_PC ;	continue ; /* SBN */
				}
			/* (come here to update AC[dst] and CARRY only if no-load bit is absent) */
			AC[dstAC] = src & DMASK ;
			CARRY	  = src & CBIT ;
			}
	
		/* Memory reference instructions */
	
		else if (IR < 060000)
			{		/* memory reference */
			int32	MA ;

			MA = (IR & 0xFF) | ((IR & 0200) ? 0xFF00 : 0x0000) ;
			switch ((IR >> 8) & 3)
				{
			case 0: MA =  MA           & 0377 ;	break ; /* page zero    */
			case 1: MA = (MA + PC - 1) & AMASK;	break ; /* PC relative  */
			case 2: MA = (MA + AC[2])  & AMASK;	break ; /* AC2 relative */
			case 3: MA = (MA + AC[3])  & AMASK;	break ; /* AC3 relative */
				}
			if (MA & 0x8000)
				{
				MA = MA ; // debug 64K
				}
			if (IR & 02000)				/* indirect? */
			  if ( (MA=indirect
					(
					  MA	// memory address
					, 1	// check for MAP change?
					, 1	// check autoindex location?
					, AMASK	// memory mask (may be 64K Nova)
					)
				) < 0
			     )
				{
				reason = STOP_IND ;
				NEXT_INSTRUCTION
				}

			switch ((IR >> 11) & 0x000F)
				{
			case 000: /* JMP   */  JMP( MA )
 			case 001: /* JSR   */  JSR( MA )
			case 002: /* ISZ   */  XSZ( MA, + )
			case 003: /* DSZ   */  XSZ( MA, - )
			case 004: /* LDA 0 */  LDA_AC( MA, AC[0] )
			case 005: /* LDA 1 */  LDA_AC( MA, AC[1] )
			case 006: /* LDA 2 */  LDA_AC( MA, AC[2] )
			case 007: /* LDA 3 */  LDA_AC( MA, AC[3] )
			case 010: /* STA 0 */  STA_AC( MA, AC[0] )
			case 011: /* STA 1 */  STA_AC( MA, AC[1] )
			case 012: /* STA 2 */  STA_AC( MA, AC[2] )
			case 013: /* STA 3 */  STA_AC( MA, AC[3] )
				}
			}    /* end mem ref */
		else
			{ /* IOT instruction */		/* IOT */
			int32 dstAC, pulse, code, device, iodata;
	
			dstAC  = ((IR) >> 11) &   3 ;
			code   = ((IR) >>  8) &   7 ;
			pulse  = ((IR) >> 6)  &   3 ;
			device =   IR         & 077 ;

			/*
			**	if Nova 3 && (<001> || <074> || <075> | <076> )
			**		execute		// allowed if mapped or unmapped
			**	if Nova 840 && NIOC MAP (enabled or not)
			**		set TRAP
			**	if MAPPED && I/O Protected
			**	    if device protected
			**		violation
			**	execute I/O instruction	
			**
			**  but... S/20, S/120, DG/10/20/30 have secret hyperspace instructions
			**	to access hyperspace memory
			*/

#ifdef	TARGET_ECLIPSE
			if (CPU_IS_ANY_ECLIPSE && MAP_PMAP_ENABLED)
				{
				/*  mapped Eclipse I/O instruction seen... */

				if (MAP_LEF_ENABLED)
					{
					AC[ (IR >> 11) & 0x0003 ] = (S_word) lef_ea( IR ) ;  /* LEF */
					continue ;
					}
				if (MAP_IO_PROTECTED)
					{
					cpu_violation( MAP_V_IO, (PC - 1) ) ;
					continue ;
					}
				/* ...at this point execute I/O instruction */
				}
#endif	// TARGET_ECLIPSE

			/* (so we are not mapped Eclipse with map enabled...) */

			/* test for secret S/20, DG/10, DG/20, DG/30, DG/45(!) and S/120 hyperspace */
			/* (move this code to separate ERCC device in next rev) */

			if (device == 002)
			    if ((CPU_IS_ECLIPSE_S120) || (CPU_IS_ECLIPSE_S140) /* or S/280, C/380 */)
				{
#ifdef _NO_MORE_
				/* ERCC device code */
				/* test for secret S/140 Read Hyperspace instruction */
				if ((IR == 064002) && (CPU_IS_ECLIPSE_S120))
					/* if secret RDHYP instruction (NIO 1, ERCC) (hidden in ERCC device) */
					{
					/* PC for debugging purposes? */
					if (AC[0] == 077776 /* CPU ID location */)
						{
						/* known CPU IDs (in right byte):
						**
						**	CPU	  ID
						**	----	  --
						**	S/20	   0
						**	DG/20	   0 (no   CIS)
						**	DG/30	   0 (with CIS)
						**	DG/10	   1
						**	DG/45(!)   2  (Model 8902? [Attached Processor])
						**	S/120	0200
						*/
						AC[1] = 0200 ;	/* ..make our selection */
						continue ;	/* we're done here */
						}
					}
				/* S/120 or S/140 ERCC instruction... */
				/* DOA, DIA, DIB */
				/* IORST sets state to 010, Done to 0 */
#endif // _NO_MORE_
				switch ( code )
					{
				case ioNIO:
					/* test for secret S/120 Read Hyperspace instruction */
					if ((IR == 064002) && (CPU_IS_ECLIPSE_S120))
						/* if secret RDHYP instruction (NIO 1, ERCC) (hidden in ERCC device) */
						{
						/* PC for debugging purposes? */
						if (AC[0] == 077776 /* CPU ID location */)
							{
							/* known CPU IDs (in right byte):
							**
							**	CPU	  ID
							**	----	  --
							**	S/20	   0
							**	DG/20	   0 (no   CIS)
							**	DG/30	   0 (with CIS)
							**	DG/10	   1
							**	DG/45(!)   2  (Model 8902? [Attached Processor])
							**	S/120	0200
							*/
							AC[1] = 0200 ;	/* ...make our selection */
							continue ;	/* we're done here */
							}
						}
					break ;

				case ioDIA:
					AC[dstAC] = 0 ;	/* read memory fault address */
					break ;

				case ioDOA:
					/* enable ERCC, set function */
					break ;

				case ioDIB:
					AC[dstAC] = 0 ;	/* read memory fault code (no error here) */
					break ;

				case ioDOB:
					break ;

				case ioDIC:
					break ;

				case ioDOC:
					break ;

				case ioSKP:
					if (pulse == 03 /* SKPDZ */)
						{ INCREMENT_PC ; } /* our Done is always 0 */
					}

#ifdef _NO_MORE_

				if (code == ioDOA)
					{
					/* enable ERCC, set function */
					}
				else if (code == ioDIA)
					{
					AC[dstAC] = 0 ;	/* read memory fault address */
					}
				else if (code == ioDIB)
					{
					AC[dstAC] = 0 ;	/* read memory fault code (no error here) */
					}
				else if (code == ioSKP)
					{
					if (pulse == 03 /* SKPDZ */)
						{
						INCREMENT_PC ; /* our Done is always 0 */
						}
					}
#endif // _NO_MORE_
				/* STRT pulse is ignored, Done is always 0 in here */
				/* CLR or STRT clears/sets DONE */
				if (pulse == 01)
					{
					// set DONE
					}
				else if (pulse == 02)
					{
					// clear DONE
					}
				continue ;	/* yup - we're done here */
				}

			/* $$$ This ioSKP test is wonky - makes too many assumptions about
			** what is and is not allowed; fix me, eh?
			*/
			//### else

			if ((device == 001) && CPU_IS_NOVA_3_OR_4)
				{
				/*----------------------------------------------*/
				/*	  Nova 3 and Nova 4 instructions	*/
				/*----------------------------------------------*/
				/*  Note:  Nova 4 has the following "secret"	*/
				/*	   undocumented instructions:		*/
				/*						*/
				/*	PSHN	push ac with stack limit	*/
				/*	SAVN	save block with	stack		*/
				/*		limit				*/
				/*						*/
				/*	Plus these diagnostic instructions...	*/
				/*						*/
				/*	PSMAR	SKPBN 01  [power supply margin]	*/
				/*	CONTST	SKPBZ 01  [memory diag's]	*/
				/*	MSZ	SKPDN 01  [memory size]		*/
				/*	GALOP	SKPDZ 01  [memory diag's]	*/
				/*----------------------------------------------*/

				// 'pulse' should have STRT/CLR/IOPLS value (for LDB/STB)
				// 'dstAC' should have which I/O AC # value (0..3)

				switch ( (IR >> 6) & 0x01F )
			                {
				case  0: /* MTFP  */
                                        FP = AC[dstAC] & AMASK ;
					continue ;

				case  2: /* MFFP  */
                                        AC[dstAC] = FP & AMASK ;
					continue ;

				case  4: /* LDB 0 */
				case  5: /* LDB 1 */
				case  6: /* LDB 2 */
				case  7: /* LDB 3 */
                                        if (CPU_IS_NOVA_4)
						{ AC[dstAC] = (PMEM_READ( AC[pulse] >> 1) >> ((AC[pulse] & 1)? 0: 8)) & 0377 ; }
					    else
						{ /*  on Nova 3 this is really a SAV (!) */
						N_PUSHA( AC[0] ) ;
						N_PUSHA( AC[1] ) ;
						N_PUSHA( AC[2] ) ;
						N_PUSHA( FP    ) ;
						N_PUSHA( ((CARRY >> 1) | (AC[3] & AMASK)) ) ;
						AC[3] = FP = SP & AMASK ;  
						STK_CHECK (SP, 5) ;
						}
					continue ;

				case  8: /* MTSP  */
                                        SP = AC[dstAC] & AMASK ;
					continue ;

				case 10: /* MFSP  */
                                        AC[dstAC] = SP & AMASK ;
					continue ;

				case 24: /* DIVS  */
					if (HAS_MDVS)	// Nova 4 option
						{
						if ( (AC[2] == 0)	/* division-by-zero or overflow? */
							||
						    ((AC[0] == 0100000) && (AC[1] == 0) && (AC[2] == 0177777))
						   )
							{ CARRY = CBIT ; }
						    else
							{
							register L_int	t ;
							register L_int	t1 ;

							t     = (L_int)(L_word)((L_word)((L_word) AC[0] << 16L) + (L_word) AC[1]) ;
							t1    = (L_int)(t / (L_int)(S_int) AC[2]) ;
							AC[1] = t1                         & 0xFFFF ;
							AC[0] = (t % (L_int)(S_int) AC[2]) & 0xFFFF ;
							CARRY = 0 ;
							if ( ((L_int) t1 > (L_int) 077777) || ((L_int) t1 < (L_int) -0100000) )
								       { CARRY = CBIT ; }
							}
						continue ;
						}
					/*>>> on Nova 3 this is really a PSHA (!) - drop into 'case 12:' code below... */

				case 12: /* PSHA  */
                                        N_PUSHA( AC[dstAC] ) ;
					STK_CHECK (SP, 1);
					continue ;

				case 13: /* PSHN - secret (undocumented) push ACx instruction;	*/
					 /*	like Eclipse, use location 042 as stack limit	*/
					if (CPU_IS_NOVA_4)
						{ 
						N_PUSHA( AC[dstAC] ) ;
						if ((SP & 0xFFFF) > (PMEM_READ( 042 ) & 0xFFFF))
							{ DEV_SET_INTR( INT_STK ) ; }
						}
					continue ;

				case 14: /* POPA  */
                                       	N_POPA( AC[dstAC] ) ;
					continue ;

					/*  (undocumented Nova 3 feature: treat following Nova 4 STB as SAV instruction!!!)  */
				case 16: /* STB 0 */
				case 17: /* STB 1 */
				case 18: /* STB 2 */
				case 19: /* STB 3 */
					if (CPU_IS_NOVA_4)
						{
						int32 MA, val ;

						MA  = AC[pulse] ;
						val = AC[dstAC] & 0377;
						val = (MA & 1)
							? ((PMEM_READ(MA >> 1) & ~0377) |  val)
							: ((PMEM_READ(MA >> 1) &  0377) | (val << 8)) ;
						PMEM_WRITE( MA >> 1, val ) ;
						continue ;
						}
					/*>>> on Nova 3 this is really a SAV (!) - drop into 'case 20:' code below... */

				case 20: /* SAV   */
                                       	N_PUSHA( AC[0] ) ;
					N_PUSHA( AC[1] ) ;
					N_PUSHA( AC[2] ) ;
					N_PUSHA( FP    ) ;
					N_PUSHA( ((CARRY >> 1) | (AC[3] & AMASK)) ) ;
					AC[3] = FP = SP & AMASK;  
					STK_CHECK (SP, 5);
					continue ;

				case 21: /* SAVN - secret push save block		*/
					 /*  Note:  2-word instruction(!) like Eclipse,	*/
					 /*	   use location 042 as stack limit	*/
					if (CPU_IS_NOVA_4)
						{
						int32 frameSz = PMEM_READ( PC ) ;
						PC = INCA (PC) ;
						N_PUSHA( AC[0] ) ;
						N_PUSHA( AC[1] ) ;
						N_PUSHA( AC[2] ) ;
						N_PUSHA( FP    ) ;
						N_PUSHA( ((CARRY >> 1) | (AC[3] & AMASK)) ) ;
						AC[3] = FP = SP & AMASK;  
						SP = (SP + frameSz) & AMASK ;
						if (SP > PMEM_READ(042))
							{ DEV_SET_INTR( INT_STK ) ; }
						}
					continue ;

				case 22: /* RET   */	//####	PCQ_ENTRY;
					SP = FP & AMASK;
					N_POPA( PC ) ;
					CARRY = (PC << 1) & CBIT;
					PC    = PC & AMASK;
					N_POPA( AC[3] )  ;
					N_POPA( AC[2] )  ;
					N_POPA( AC[1] )  ;
					N_POPA( AC[0] )  ;
					FP = AC[3] & AMASK ;
					continue ;

				case 25: /* DIV   */
					if (HAS_MDV)
						{
						if ((AC[0] >= AC[2]) || (AC[2] == 0))
							{ CARRY = CBIT ; }
						else
							{
							uint32	mddata ;

							CARRY  = 0;
							mddata = (AC[0] << 16) | AC[1] ;
							AC[1]  = mddata / AC[2] ;
							AC[0]  = mddata % AC[2] ;
							}
						}
					continue ;

				case 26: /* MULS  */
					if (HAS_MDVS)	// Nova 4 option
						{
						uint32	mddata ;

						mddata = (SEXT (AC[1]) * SEXT (AC[2])) + SEXT (AC[0]) ;
						AC[0]  = (mddata >> 16) & DMASK ;
						AC[1]  = mddata & DMASK ;
						}
					continue ;

				case 27: /*  MUL  */
					if (HAS_MDV)
						{
						uint32	mddata ;

						mddata = (AC[1] * AC[2]) + AC[0] ;
						AC[0]  = (mddata >> 16) & DMASK ;
						AC[1]  =  mddata        & DMASK ;
						}
					continue ;

				case 28: /* SKPBN  - secret Nova 4 self-test */
					if (MAP_PMAP_ENABLED && MAP_IO_PROTECTED)
						{ cpu_violation( MAP_V_IO, PC ) ; }
					else if (CPU_IS_NOVA_4)
						{ cpu_psmar() ; }
					continue ;

				case 29: /* SKPBZ  - another secret Nova 4 self-test */
					if (MAP_PMAP_ENABLED && MAP_IO_PROTECTED)
						{ cpu_violation( MAP_V_IO, PC ) ; }
					else if (CPU_IS_NOVA_4)
 						{ cpu_cntst() ; }
					else
						{ INCREMENT_PC ; }
					continue ;

				case 30: /* SKPDN  - secret Nova 4 memory size instruction */
					if (MAP_PMAP_ENABLED && MAP_IO_PROTECTED)
						{ cpu_violation( MAP_V_IO, PC ) ; }
					else if (CPU_IS_NOVA_4)
						{ cpu_memory_size() ; }
					continue ;

				case 31: /*  SKPDZ - yet another secret Nova 4 self-test */
					if (MAP_PMAP_ENABLED && MAP_IO_PROTECTED)
						{ cpu_violation( MAP_V_IO, PC ) ; }
					else if (CPU_IS_NOVA_4)
						{ cpu_gallop() ; }
					else
						{ INCREMENT_PC ; }
					continue ;
					}

				continue ;	/* ignore any other Nova 3 & 4 device <001> references */
				} 	/* end of special Nova 3 and Nova 4 <001> instruction code */

			if ((device == 001) && CPU_IS_ANY_NOVA && (HAS_MDV))
				{
				/*--------------------------------------*/
				/*    test for standard Nova MUL/DIV	*/
				/*--------------------------------------*/

				if (IR == 073301 /* MUL */)
					{
					uint32 mddata ;

					mddata = (AC[1] * AC[2]) + AC[0] ;
					AC[0]  = (mddata >> 16) & DMASK ;
					AC[1]  =  mddata        & DMASK ;
					continue ;
					}
				if (IR == 073101 /* DIV */)
					{
					uint32 mddata ;

					if ((AC[0] >= AC[2]) || (AC[2] == 0))
						{ CARRY = CBIT ; }
					else
						{
						CARRY  = 0 ;
						mddata = (AC[0] << 16) | AC[1] ;
						AC[1]  = mddata / AC[2] ;
						AC[0]  = mddata % AC[2] ;
						}
					continue ;
					}
				/*  unrecognized NOVA device <001> access - handle like unknown device access  */
				continue ;
				}
	/*
	**	if Nova 3 && (<001> || <074> || <075> | <076> )
	**		execute		// allow if mapped or unmapped
	**	if Nova 840 && NIOC MAP (enabled or not)
	**		set TRAP
	**	if MAPPED && I/O Protected
	**	    if device protected
	**		violation
	**	execute I/O instruction	
	*/

			/* "regular" device reference */

			if (CPU_IS_NOVA_3_OR_4 && ((device == 074) || (device == 075) || (device == 076)))
				{
				/* Nova 3 and Nova 4 FPU instructions execute in mapped or unmapped mode */
				}
			else if (MAP_PMAP_ENABLED && MAP_IO_PROTECTED)
				{
				if (CPU_IS_NOVA_840 && ((IR & 060377) == 060202 /* XIOC MAP */) )
					{
					/* one of Nova 840's tricks: NIOC MAP is allowed even if I/O protected(!)
					** (maybe move this to above where no MAP check is done)
					*/
					DEV_SET_INTR( INT_TRAP ) ;
					DEV_UPDATE_INTR ;
					continue ;
					}
				if (map_get_protect(device) /* map_io_protect[device] */)
					{
					/* assume a Nova 840 */ 
					cpu_violation( MAP_V_IO, PC ) ;
					continue ;
					/*  Nova 3 & 4 FPU (and stack) access is allowed if IO protection enabled  */
					}
				}

			/* "regular" device reference */
			if (MAP_PMAP_ENABLED && MAP_IO_PROTECTED)
				{
				if (CPU_IS_NOVA_3_OR_4 && ((device == 074) || (device == 075) || (device == 076)))
					{
					/*  Nova 3 & 4 FPU (and stack) access is allowed if IO protection enabled  */
					}
				else if (CPU_IS_NOVA_840 && ( IR == 060202 /* NIOC MAP (should mask to Clr pulse) */ ) )
					{
					/* one of Nova 840's tricks: NIOC MAP is allowed even if I/O protected(!) */
					DEV_SET_INTR( INT_TRAP ) ;	/* undocumented Nova 840 feature */
					DEV_UPDATE_INTR ;
					}
				else if (map_get_protect(device))
					{
					cpu_violation( MAP_V_IO, PC ) ;
					}
				}

			if (code == ioSKP)
				{
				if (027 == device)
					{
					device = device ;
					}
			//###	if ( DIO_ACTIVE ) // is this really needed?
				    if (dev_table[device].mask & INT_DIO)
					{
					iodata = dev_table[device].routine (dev_table[device].devptr, pulse, code, AC[dstAC]) ;
					if ( iodata & 0x0001 )
						{ INCREMENT_PC ; }
					continue ;
					}
				if (CPU_IS_ECLIPSE_S120)
					{
					if (code == 077)
						{
						/*  DIS x, CPU [SKP 0,CPU] */
						AC[dstAC] =	( ((dev_intr & INT_ION)       ? 040000 : 0)
								| 020000
								| ((dev_intr > INT_PENDING)   ? 000400 : 0)
								| ((1 /* memory size: 512 */) ? 000014 : 0)
								) ;

				//$$$ currect [better?] S/120 handling
				//$$$
				//$$$	    if ( inst & 0x1800 /* AC bits != 0 */)
				//$$$			{
				//$$$			/*  microEclipse DIS - return CPU status  */
				//$$$			accs[ (inst >> 11) & 0x03 ] =				/*  1B0 = power fail	*/
				//$$$				    ((dev_intr & INT_ION)? 040000 : 0)		/*  1B1 = ION status	*/
				//$$$				      |	020000					/*  1B2 - always set	*/
				//$$$										/*  B3:5- VC use only	*/
				//$$$				      | 001000					/*  1B6 - HALT will cause VC entry  */
				//$$$				      | ((dev_intr > INT_PENDING)? 0400 : 0	/*  1B7 - IRQ set	*/
				//$$$										/*  1B8 - program load	*/
				//$$$										/*  1B9 - undefined	*/
				//$$$										/*  1B10- VC SC mode	*/
				//$$$										/*  1B11- mem OK	*/
				//$$$				      | (  (mmpu_mem_size ==  64)? 000010
				//$$$					 : (mmpu_mem_size == 128)? 000004
				//$$$					 : (mmpu_mem_size == 256)? 000014 : 0)
				//$$$						/*  B12-B13 = memory size (00 = ? KB, 01 = 256 KB, 02 = 128 KB, 03 = 512 KB)  */
				//$$$										/*  1B15- diags test	*/
				//$$$					) ;
				//$$$			NEXT
				//$$$			}

						continue ;
						}
					if ((pulse == 0) && (dstAC != 0))
						{
						int32	t ;

						/*  DIS x, <device> [SKP 1/2/3,<device>] */

						t = 037777 ;
						if (dev_table[device].routine)
							{
							// if device does not exist, AC[dstAC] = 037777
							// else 1B2 | xB0 (DONE) | xB1 (BUSY)
							//
							// AC must be 1, 2, or 3
							if (dev_done & dev_table[device].mask)
								{ t |= 0x8000 ; }
							if (dev_busy & dev_table[device].mask)
								{ t |= 0x4000 ; }
							AC[dstAC] = t ;
							}
						continue ;
						}
					}

#define	IO_SKIP( flag, bzdn, tst )	if ((device == DEV_CPU)					\
						? ((dev_intr & flag) tst 0)			\
						: (bzdn & dev_table[device].mask) tst 0)	\
							{ INCREMENT_PC ; }			

				/* CPU device "IO skip": ION and Power Fail tests; else regular device BUSY/DONE tests  */
				switch (pulse)
					{
				case 0:	IO_SKIP( INT_ION, dev_busy, != ) ;	break ;	 /* skip if ION     ON, or dev BN */
				case 1:	IO_SKIP( INT_ION, dev_busy, == ) ;	break ;	 /* skip if ION not ON, or dev BZ */
				case 2:	IO_SKIP( pwr_low, dev_done, != ) ;	break ;	 /* skip if PFL     ON, or dev DN */
				case 3:	IO_SKIP( pwr_low, dev_done, == ) ;	break ;	 /* skip if PFL not ON, or dev DZ */
					}
				continue ;
				}						/* end IO skip */

			if (device == DEV_CPU)
				{			/* CPU control */
				switch (code)
				    {			/* decode IR<5:7> */
				case ioNIO:					/* NIOP <x> CPU ? */
					if (pulse == iopP && HAS_64K)
						{
						/*  Keronix/Point4/SCI/INI/IDP (and others)    */
						/*  64 KW memory extension:                    */
						/*  NIOP - set memory mode (32/64 KW) per AC:  */
						/*  B15: 0 = 32 KW, 1 = 64 KW mode             */
						AMASK = (AC[dstAC] & 0x0001) ? 0177777 : 077777 ;
						}
					break ;
	
				case ioDOA:
					// DOA   CPU
					if ( 0 ) // microNova mN601?
					    if ((dstAC == 0) && (pulse == iopC))
						{
						// DOAC 0,CPU = IORST for microNova mN601
						// (need to reset/restart RTC also)
						DEV_SET_INTR( INT_ION_MAP ) ;
						DEV_UPDATE_INTR ;
						DIO_IORST ;
						reset_all (0);                          /* reset devices */
						AMASK = 077777 ;                        /* reset memory mode */
						}
					break ;

				case ioDIA:					 /* read switches */
					AC[dstAC] = SR;
					break;
	
				case ioDIB:					/* int ack */
#ifdef	TARGET_ECLIPSE
					if ((IR == VCT) && CPU_IS_ANY_ECLIPSE)
						{ goto vct_instruction ; }
#endif	// TARGET_ECLIPSE
					AC[dstAC] = inta() ;			/* INTA */
					break;
	
				case ioDOB:					/* MSKO mask out */
					mask_out(pimask = AC[dstAC]);
					break;
	
				case ioDIC:					/* IORST io reset */
					DEV_SET_INTR( INT_ION_MAP ) ;
					DEV_UPDATE_INTR ;
					DIO_IORST ;
					reset_all (0);                          /* reset devices */
					AMASK = 077777 ;                        /* reset memory mode */
					break;
	
				case ioDOC:					/* halt */
					reason = STOP_HALT;
					break;

				case ioSKP:
					break ;
				    }					/* end switch code */

//### #ifndef	TARGET_RDOS
				switch (pulse)
					{
				case iopS:					/* INTEN */
					/* NOVAs delay 1 instruction iff ION state changes,
					** else allows interrupt next instruction;
					** Nova 4, Eclipse S/140 defers 1 instruction for both INTEN and INTDS(!)
					** (a compromise with original "classic Nova" implementation)
					*/
					DEV_CLR_INTR( INT_NO_ION_PENDING ) ;
					if ( dev_intr & INT_ION )
						{ DEV_SET_INTR( INT_NO_ION_PENDING ) ; }
			//###		DEV_SET_INTR( INT_ION /*###| INT_ION_MAP */ ) ;
					DEV_SET_INTR( INT_ION | INT_ION_MAP ) ;
					DEV_UPDATE_INTR ;
					break;
		
				case iopC:                                  /* INTDS */
					DEV_SET_INTR( INT_ION_MAP ) ;
					DEV_CLR_INTR( INT_ION     ) ;
					DEV_UPDATE_INTR ;
					break;
					}
//### #endif	// TARGET_RDOS
				continue ;
				}                                           /* end CPU control */
			else if (dev_table[device].routine)
				{
				/* normal device */
				iodata = dev_table[device].routine (dev_table[device].devptr, pulse, code, AC[dstAC]);
				reason = iodata >> IOT_V_REASON;
				if (code & 1)
					{ AC
[dstAC] = iodata & 0177777 ; }
				continue ;
				}
			/* bkr, 2007-May-30
			**   if device does not exist certain I/O instructions will still
			**   return data: DIA/B/C will return idle data bus value and
			**   SKPBZ/SKPDZ will sense zero value (and will therefore skip).
			**
			**   Perform these non-supported device functions only if 'stop_dev'
			**   is zero (i.e. I/O access trap is not in effect).
			*/
			else if (stop_dev == 0)
				{
				switch (code)				/* decode IR<5:7> */
				    {
				case ioDIA:
				case ioDIB:
				case ioDIC:
					AC[dstAC] = IObus ;			/*  idle I/O bus data  */
					break;

				case ioSKP:
					/*  (This should have been caught in previous CPU skip code)  */
					if ((pulse == 1 /* SKPBZ */) || (pulse == 3 /* SKPDZ */))
						{ INCREMENT_PC ; }
				    }
				continue ;
				}    /*  end of handling non-existant device  */
			else
				{
				reason = stop_dev;
				}
			}                                                 /* end if IOT */
		/* end of common Nova-ish code */
		continue ;

/* future optimization:
**
** #ifdef	TARGET_ECLIPSE
**
*/

#ifdef	TARGET_ECLIPSE

		/*  (Eclipse items go here) */

//###%%%
//### #ifdef	ECLIPSE
//### #include "eclipse2.c"
//### #endif

	/*$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$*/
	/*			start of ECLIPSE1.C code		*/
	/*$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$*/


		/*------------------------------------------------------*/
		/*		main Eclipse instruction handler	*/
		/*------------------------------------------------------*/


#define	MASK_AC( x )	((x) & 0xFFFF)
#define	accs		AC

#define	ion_defer	0		// CIS instructions 

//### CIS instructions re-define the ion_defer value to handle DG diagnostic tests
//### on interrupting CIS instructions.
//### first definition below - (INT_NO_ION_PENDING | INT_ION_MAP) - is used for
//### DG tests but second - 0 - would be okay for simulation if non-interruptable
//### instructions would not affect applicatoin.
//### 
//### #define	ion_defer	(INT_NO_ION_PENDING | INT_ION_MAP)	/*     interruptable in this rev */
//### //###  #define	ion_defer	0						/* non-interruptable in this rev */

 
/*
** ### #define	CPU_CHECK_INTR	if ( (dev_intr | ion_defer) > INT_PENDING ) \
** ###				{		\
** ###				DECREMENT_PC	\
** ###				NEXT		\
** ###				}
*/

#define	CPU_CHECK_INTR		if ((--sim_interval) <= 0) { if ((reason = sim_process_event())) { continue ; } } if ((dev_intr | ion_defer) > INT_PENDING)  { DECREMENT_PC continue ; }  /* for use in main 'case' */
#define	CPU_CHECK_INTR_BREAK	if ((--sim_interval) <= 0) { if ((reason = sim_process_event())) { break ;    } } if ((dev_intr | ion_defer) > INT_PENDING)  { DECREMENT_PC break ;    }  /* for use in 'while's */
#define	CPU_CHECK_INTR_XCT	if ((--sim_interval) <= 0) { if ((reason = sim_process_event())) { continue ; } } if ((dev_intr | ion_defer) > INT_PENDING)  {              continue ; }  /* for use by XCT */
//### #define	CPU_CHECK_CINTR		if ((--sim_interval) <= 0) { if ((reason = sim_process_event())) { return(-1);} } if ((dev_intr | ion_defer) > INT_PENDING)  { AC[0] = 0xFFFF ; DECREMENT_PC return ( -1 ) ; }  /* for use in  CIS EDIT code */

#define	CPU_CHECK_CINTR		/* <instruction is not interruptable in this rev> */


//### #undef	CPU_CHECK_CINTR
//### #define	CPU_CHECK_CINTR		/* nothing */

//%%% #define	FOLLOW_INDIRECT_BIT( x )	if ( INDIRECT_BIT(x) ) { x = ext_indirect( x ) ; }

#define	FOLLOW_INDIRECT_BIT( x )	if ( INDIRECT_BIT(x) ) { int32 t ; t = ext_indirect( x ) ; if (t < 0) {	NEXT } x = t ; }

#define	CARRY_ZERO	0
#define	CARRY_ONE	0x10000

#define	MAP_CHECK_CHANGE	map_change(CPU_IS_ANY_ECLIPSE) ;		/* could be: '{ if ( map_change_pending != -1 )  map_change() ; }' ??? */

#define	GET_BYTE( x )		get_byte( x )
#define	PUT_BYTE( x, d )	put_byte( x, d )


#define	cpu_traceUnimp			0
#define	cpu_trace			0
#define	cpu_map				1


#define	EMULATE_FP			stdout


#define	OP_16_BITS( ac, op, loc )	ac = ( (ac op loc) & 0xFFFF ) ;

#ifndef	NEXT
  #define  NEXT				goto next_instruction ; //%%% continue ;
#endif

#define	UNIMPLEMENTED			goto eclipse_unimplemented ;

#define	inst				IR



#define	ext_indirect( x )	indirect( x, 0, 0, AMASK )

#define	wcs_xop1()		0

#define	CIS_INSTRUCTION( x )	if ( ECL_CIS_SUPPORT )			\
					{				\
					if ( (cis_fault_code=x) < 0 )	\
						{			\
						/* continue ; */ NEXT 	\
						}			\
					goto cis_fault ;		\
					}				\
				UNIMPLEMENTED


#define	MASK_MEM( x )		((x) & 0x7FFF)		/* DG 15-bit logical address */

#define	vc_error		sim_printf

#define	mmpu_violation		cpu_violation
#define	mmpu_load_map		map_set_page


	eclipse_instruction:

			/* at this point we assume:
			**
			** 'srcAC'	= source acc # [i.e. (IR >> 13) & 3]
			** 'dstAC'	= dest   acc # [i.e. (IR >> 11) & 3]
			**
			** and calculate
			**
			** 'src'	= source acc value
			** 'dst'	= dest   acc value
			*/
			src = AC[ srcAC ] ;
			dst = AC[ dstAC ] ;

			switch ( (inst >> 4) & 0x7F )
				{
			case 0x00:	/*  ADI  */
				AC[ dstAC ] = MASK_AC( dst + srcAC + 1 ) ;
				NEXT

			case 0x02:	/*  FAS  */
				EFPU_PRE_CHECK_1
				EFPU_ADD_SP( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x04:	/*  SBI  */
				AC[ dstAC ] = MASK_AC( dst - srcAC - 1 ) ;
				NEXT

			case 0x06:	/*  FAD  */
				EFPU_PRE_CHECK_1
				EFPU_ADD_DP( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x08:	/*  DAD */
				src = (src & 0x000F) + (dst & 0x000F) + ((CARRY)? 1 : 0) ;
				CARRY = CARRY_ZERO ;
				if (src > 9)
					{
					src -= 10 ;
					CARRY = CARRY_ONE ;
					}
				AC[ dstAC ] = (dst & 0xFFF0) | src ;
				NEXT

			case 0x0C:	/*  DSB  */
				src = (dst & 0x000F) - (src & 0x000F) - ((CARRY)? 0 : 1) ;
				CARRY = CARRY_ONE ;
				if (src < 0)
					{
					CARRY = CARRY_ZERO ;
					src += 10 ;
					}
				AC[ dstAC ] = (dst & 0xFFF0) | src ;
				NEXT

			case 0x0A:	/*  FSS  */
				EFPU_PRE_CHECK_1
				EFPU_SUB_SP( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT
	
			case 0x0E :	/*  FSD  */
				EFPU_PRE_CHECK_1
				EFPU_SUB_DP( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x10:	/*  IOR  */
				AC[ dstAC ] = (src | dst) ;
				NEXT

			case 0x14:	/*  XOR  */
				AC[ dstAC ] = MASK_AC( dst ^ src ) ;
				NEXT

			case 0x16:	/*  FMD  */
				EFPU_PRE_CHECK_1
				EFPU_MUL_DP( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x18:	/*  ANC  */
				AC[ dstAC ] = MASK_AC( dst & ~src ) ;
				NEXT

			case 0x12:	/*  FMS  */
				EFPU_PRE_CHECK_1
				EFPU_MUL_SP( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x1A:	/*  FDS	 */
				EFPU_PRE_CHECK_1
				EFPU_DIV_SP( EFPACS(dstAC), EFPACS(srcAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x1C:	/*  XCH  */
				AC[ dstAC ] = src ;
				AC[ srcAC ] = dst ;
				NEXT

			case 0x1E:	/*  FDD */
				EFPU_PRE_CHECK_1
				EFPU_DIV_DP(  EFPACS(dstAC), EFPACS(srcAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x20:	/*  SGT  */
				if ( (S_int) src > (S_int) dst ) { INCREMENT_PC } NEXT

			case 0x22:	/*  FAMS  */
				EFPU_PRE_CHECK_2
				EFPU_EXT_LOAD_SP( fpu_tmp )
				EFPU_ADD_SP( fpu_tmp, EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT


			case 0x24:	/*  SGE  */
				if ( (S_int) src >= (S_int) dst ) { INCREMENT_PC } NEXT

			case 0x26:	/*  FAMD  */
				EFPU_PRE_CHECK_2
				EFPU_EXT_LOAD_DP( fpu_tmp )
				EFPU_ADD_DP( fpu_tmp, EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x28:	/*  LSH  */
				if ((src = (int)(signed char) src) > 0)
					{
					AC[ dstAC ] = (src > 15)? 0 : MASK_AC( dst << src ) ;
					NEXT
					}
				if (src < 0)
					{
					AC[ dstAC ] = (src < -15)? 0 : dst >> (-src) ;
					NEXT
					}
				NEXT

			case 0x2A:	/*  FSMS  */
				EFPU_PRE_CHECK_2
				EFPU_EXT_LOAD_SP( fpu_tmp )
				EFPU_SUB_SP( fpu_tmp, EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x2C:	/*  DLSH  */
				dst = (dst << 16) + AC[ (dstAC+1) & 3 ] ;
				if ((src = (int)(signed char) src) > 0)
					{
					dst = (src > 31)? 0 : (dst << src) ;
					}
				if (src < 0)
					{
					dst = (src < -31)? 0 : (unsigned int) dst >> (unsigned)(-src) ;
					}
				AC[  dstAC        ] = MASK_AC( dst >> 16 ) ;
				AC[ (dstAC+1) & 3 ] = MASK_AC( dst       ) ;
				NEXT

			case 0x2E:	/*  FSMD  */
				EFPU_PRE_CHECK_2
				EFPU_EXT_LOAD_DP( fpu_tmp )
				EFPU_SUB_DP( fpu_tmp, EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x30:	/*  HXL  */
				AC[ dstAC ] = MASK_AC( dst << (( srcAC + 1 ) << 2) ) ;
				NEXT;

			case 0x32:	/*  FMMS  */
				EFPU_PRE_CHECK_2
				EFPU_EXT_LOAD_SP( fpu_tmp )
				EFPU_MUL_SP( fpu_tmp, EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x34:	/*  HXR  */
				AC[ dstAC ] = (unsigned) dst >> (unsigned)((srcAC + 1) << 2) ;
				NEXT

			case 0x36:	/*  FMMD  */
				EFPU_PRE_CHECK_2
				EFPU_EXT_LOAD_DP( fpu_tmp )
				EFPU_MUL_DP( fpu_tmp, EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x38:	/*  DHXL  */
				dst = ((dst << 16) + AC[ (dstAC+1) & 3 ]) << ((srcAC + 1 ) << 2) ;
				AC[  dstAC        ] = MASK_AC( dst >> 16 ) ;
				AC[ (dstAC+1) & 3 ] = MASK_AC( dst       ) ;
				NEXT

			case 0x3A:	/*  FDMS  */
				EFPU_PRE_CHECK_2
				EFPU_EXT_LOAD_SP( fpu_tmp )
				EFPU_DIV_SP( EFPACS(dstAC), fpu_tmp )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x3C:	/*  DHXR  */
				dst = (unsigned) ((dst << 16) + AC[ (dstAC+1) & 3 ]) >> (unsigned) ((srcAC + 1 ) << 2) ;
				AC[  dstAC        ] = MASK_AC( dst >> 16 ) ;
				AC[ (dstAC+1) & 3 ] = MASK_AC( dst       ) ;
				NEXT

			case 0x3E:	/*  FDMD  */
				EFPU_PRE_CHECK_2
				EFPU_EXT_LOAD_DP( fpu_tmp )
				EFPU_DIV_DP( EFPACS(dstAC), fpu_tmp  )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x40:	/*  BTO  */
				if (srcAC == dstAC)
					{ src = 0 ; }
				FOLLOW_INDIRECT_BIT( src )
				src = MASK_AC( src + (dst >> 4) ) ;
				//### PMEM_WRITE( src ) |= (S_word) ebits[ dst & 0x0F ] ;
				PMEM_WRITE( src, (PMEM_READ(src) | (S_word) ebits[ dst & 0x0F ]) ) ;
				NEXT

			case 0x42:	/*  FLDS  */
				EFPU_PRE_CHECK_2
				EFPU_EXT_LOAD_SP( EFPACS(dstAC) )
				/*  (DG manuals do say this but FPU does this...)  */
				if (! CPU_IS_ECLIPSE_S120)
					{ FPU_TRUE_ZERO( EFPACS(dstAC) ) }
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT


			case 0x43:	/*  ELEF/EDSZ/EISZ/ELDA/ESTA  x, <page zero>  */
				dstAC = srcAC = PMEM_READ( PC ) ;
				goto extended_common ;

			case 0x44:	/*  BTZ  */
				if (srcAC == dstAC)
					{ src = 0 ; }
				FOLLOW_INDIRECT_BIT( src )
				src = MASK_AC( src + (dst >> 4) ) ;
				//### PMEM_WRITE( src ) &= (S_word) ~ebits[ dst & 0x0F ] ;
				PMEM_WRITE( src, PMEM_READ(src) & (S_word) ~ebits[ dst & 0x0F ] ) ;
				NEXT

			case 0x46:	/*  FLDD  */
				EFPU_PRE_CHECK_2
				EFPU_EXT_LOAD_DP( EFPACS(dstAC) )
				/*  (DG manuals do say this but FPU does this...)  */
				if (! CPU_IS_ECLIPSE_S120)
					{ FPU_TRUE_ZERO( EFPACS(dstAC) ) }
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT


			case 0x47:	/*  DSPA, ELDB, ESTB or ?  */
				switch ( srcAC )
					{
				case 0:	/*  ELDB  */
					AC[ dstAC ] = GET_BYTE( PMEM_READ(PC) ) ;
					INCREMENT_PC
					NEXT

				case 1:	/*  ESTB  */
					PUT_BYTE( PMEM_READ(PC), AC[dstAC] ) ;
					INCREMENT_PC
					NEXT

				case 2:	/*  DSPA <page 0> */
					dstAC = srcAC = PMEM_READ( PC ) ;
					goto dspa_common ;
					}
				UNIMPLEMENTED


			case 0x48:	/*  SZB  */
				if (srcAC == dstAC)
					{ src = 0 ; }
				FOLLOW_INDIRECT_BIT( src )
				src = MASK_AC( src + (dst >> 4) ) ;
				if ((PMEM_READ(src) & ebits[ dst & 0x0F ]) == 0)
					{ INCREMENT_PC }
				NEXT

			case 0x4A:	/*  FSTS  */
				EFPU_PRE_CHECK_2
				EFPU_EXT_STORE_SP( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x4B:	/*  PSH  -  <page zero>  */
				/*  (could use 'EXTENDED_ADDRESS( 0 )' but slower)  */
				dstAC = srcAC = PMEM_READ( PC ) ;
				goto pshj_common ;

			case 0x4C:	/*  SZBO  */
				if (srcAC == dstAC)
					{ src = 0 ; }
				FOLLOW_INDIRECT_BIT( src )
				src = MASK_AC( src + (dst >> 4) ) ;
				dst = ebits[ dst & 0x0F ] ;
				if ((PMEM_READ(src) & dst) == 0)
					{
					//### PMEM_WRITE( src ) |= (S_word) dst ;
					PMEM_WRITE( src, ((PMEM_READ(src) | (S_word) dst)) ) ;
					INCREMENT_PC	
					}
				NEXT

			case 0x4E:	/*  FSTD  */
				EFPU_PRE_CHECK_2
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
					srcAC = PMEM_READ( PC ) ;
					INCREMENT_PC
					dstAC = PMEM_READ( PC ) ;
					INCREMENT_PC
					}
				else
					{
					srcAC = PMEM_READ( ( dst      & 0x7FFF) ) ;
					dstAC = PMEM_READ( ((dst + 1) & 0x7FFF) ) ;
					}
				if (((S_int) src >= (S_int) srcAC) && ((S_int) src <= (S_int) dstAC))
					{ INCREMENT_PC 	}
				NEXT

			case 0x50:	/*  LOB  */
				for ( srcAC = 0x8000 ; srcAC != 0 ; srcAC >>= 1, dst++ )
				    if (srcAC & src)
					{ break ; }
				AC[ dstAC ] = MASK_AC( dst ) ;
				NEXT

			case 0x52:	/*  FLAS  */
				EFPU_PRE_CHECK_1
				EFPACS(dstAC).dg_hi = (L_word) src ;
				if ((EFPACS(dstAC).dg_hi & 0x00008000) != 0)
					{ EFPACS(dstAC).dg_hi |= 0xFFFF0000 ; }
				EFPU_FLOAT( EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x53:	/*  ELEF/EDSZ/EISZ/ELDA/ESTA  x, <pc relative>  */
				EXTENDED_ADDRESS( PC )
				goto extended_common ;

			case 0x54:	/*  LRB  */
				for ( srcAC = 0x8000 ; srcAC != 0 ; srcAC >>= 1, dst++ )
				    if (srcAC & src)
					{
					AC[ ((inst >> 13) & 3) ] = MASK_AC( src & (~srcAC) ) ;
					break ;
					}
				if (dstAC != ((inst >> 13) & 3) /* srcAC */)
					{ AC[ dstAC ] = MASK_AC( dst ) ; }
				NEXT

			case 0x56:	/*  FLMD  */
				EFPU_PRE_CHECK_2
				EFPU_EXT_LOAD_SP( EFPACS(dstAC) )
				EFPU_FLOAT( EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x57:	/*  DSPA, ELDB, ESTB or ?  */
				switch ( srcAC )
					{
				case 0:	/*  ELDB  */
					AC[ dstAC ] = GET_BYTE( PC + PC + PMEM_READ(PC) ) ;
					INCREMENT_PC
					NEXT

				case 1:	/*  ESTB  */
					PUT_BYTE( PC + PC + PMEM_READ( PC ), AC[dstAC] ) ;
					INCREMENT_PC
					NEXT

				case 2:	/*  DSPA  <pc relative> */
					EXTENDED_ADDRESS( PC )
					goto dspa_common ;
					}
				UNIMPLEMENTED


			case 0x58:	/*  COB  */
				for ( srcAC = 0x8000 ; srcAC != 0 ; srcAC >>= 1 )
				    if (srcAC & src)
					{ dst++ ; }
				AC[ dstAC ] = MASK_AC( dst ) ;
				NEXT

			case 0x5A:	/*  FFAS  */
				{
				S_word		tmp ;

				EFPU_PRE_CHECK_1	/*  (needed?)  */
				EFPU_FIX( &EFPACS( dstAC ), &tmp )
				if ( tmp == 0x8000 )
				    if (CPU_IS_ECLIPSE_S130_C150)
					{
					/*  Warning:  S/130 and C/150 (and maybe others) use -32767 rathers than -32768 as limit!  */
					fpu_status |= (S_word) (FPU_ANY | FPU_MOF) ;
					tmp = 0 ;
					}
				AC[srcAC] = (tmp & 0x00FFFF) ;
				if (CPU_IS_ECLIPSE_S140_S280_C380)  /*  ($$$ is this true for S/120 also?)  */
					{ FPU_CLEAR_BITS( (FPU_EQZ | FPU_LTZ) ) }
				EFPU_POST_CHECK
				NEXT
				}

			case 0x5B:	/*  PSHJ  -  <pc relative>  */
				EXTENDED_ADDRESS( PC )
				goto pshj_common ;

			case 0x5C:	/*  LDB  */
				AC[ dstAC ] = get_byte( src ) ;
				NEXT

			case 0x5E:	/*  FFMD   */
				EFPU_PRE_CHECK_2
				{
				L_word		t ;

				EFPU_LFIX( &EFPACS(dstAC), &t )
				EFPU_EXT_ADDRESS( srcAC, src )
				if ( t == 0x80000000 )
				    if (CPU_IS_ECLIPSE_S130_C150)
					{
					/*  Warning:  S/130 and C/150 (and maybe others) use -2147483647 rather than -2147483648 as limit!  */
					fpu_status |= (S_word) (FPU_ANY | FPU_MOF) ;
					t = 0 ;
					}

				PMEM_WRITE( (src  ), (t >> 16) ) ;
				PMEM_WRITE( (src+1),  t ) ;
				}
				if (CPU_IS_ECLIPSE_S140_S280_C380)  /*  ($$$ is this true for S/120 also?)  */
					{ FPU_CLEAR_BITS( (FPU_EQZ | FPU_LTZ) ) }
				EFPU_POST_CHECK
				NEXT

			case 0x5F:	/*  SNB  */
				if (srcAC == dstAC)
					{ src = 0 ; }
				FOLLOW_INDIRECT_BIT( src )
				src = MASK_AC( src + (dst >> 4) ) ;
				if (PMEM_READ(src) & ebits[ dst & 0x0F ])
					{ INCREMENT_PC }
				NEXT

			case 0x60:	/*  STB  */
				put_byte( src, (unsigned char) dst ) ;
				NEXT

			case 0x62:	/*  FPU stuff  */
				switch ( srcAC )
					{
				case 0:  /*  FNOM  */
					EFPU_PRE_CHECK_1
					EFPU_NORMALIZE( EFPACS(dstAC) )
					FPU_TRUE_ZERO( EFPACS(dstAC) )
					FPU_REG_STATUS( EFPACS(dstAC) )
					EFPU_POST_CHECK
					NEXT

				case 1:  /*  FRH  */
					EFPU_PRE_CHECK_1
					AC0 = MASK_AC( ( EFPACS(dstAC).dg_hi >> 16 ) ) ;
					EFPU_POST_CHECK
					NEXT

				case 2:  /*  FAB  */
					EFPU_PRE_CHECK_1
					EFPACS(dstAC).dg_hi &= (L_word) ~SIGN_BIT ;
					FPU_TRUE_ZERO( EFPACS(dstAC) )
					FPU_REG_STATUS( EFPACS(dstAC) )
					EFPU_POST_CHECK
					NEXT

				case 3:  /*  FNEG  */
					EFPU_PRE_CHECK_1
					if (EFPACS(dstAC).dg_hi & SIGN_BIT)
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
				E_PUSH( src )
				for ( ; srcAC != dstAC ; )
					{
					srcAC = (srcAC + 1) & 0x03 ;
					E_PUSH( AC[srcAC] )
					}
				E_OVERFLOW_CHECK
				NEXT

			case 0x66:	/*  FPU stuff  */
				switch ( srcAC )
					{
				case 0 :  /*  FSCAL  */
					EFPU_PRE_CHECK_1
					EFPU_SCALE( &EFPACS(dstAC), AC0 ) ;
					/*  (DG manuals do say this but FPU does this...)  */
					FPU_TRUE_ZERO( EFPACS(dstAC) )
					FPU_REG_STATUS( EFPACS(dstAC) ) ;
					EFPU_POST_CHECK
					NEXT 

				case 1 :  /*  FEXP  */
					EFPU_PRE_CHECK_1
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
					EFPU_PRE_CHECK_1
					EFPU_INTEGERIZE( EFPACS(dstAC) )
					FPU_TRUE_ZERO( EFPACS(dstAC) )	/*  really?  */
					FPU_REG_STATUS( EFPACS(dstAC) )
					EFPU_POST_CHECK
					NEXT

				case 3 :  /*  FHLV  */
					EFPU_PRE_CHECK_1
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
					AC[ dstAC ] = GET_BYTE( AC2 + AC2 + PMEM_READ(PC)  ) ;
					INCREMENT_PC
					NEXT

				case 1:	/*  ESTB  */
					PUT_BYTE( AC2 + AC2 + PMEM_READ(PC), AC[dstAC] ) ;
					INCREMENT_PC
					NEXT

				case 2:	/*  DSPA <AC2 relative>  */
					EXTENDED_ADDRESS( AC2 )
					goto dspa_common ;
					}
				UNIMPLEMENTED	/*  (should never come here)  */

			case 0x68:	/*  POP  */
				E_POP( AC[srcAC] )
				for ( ; srcAC != dstAC ; )
					{
					srcAC = (srcAC - 1) & 0x03 ;
					E_POP( AC[srcAC] )
					}
				E_UNDERFLOW_CHECK ;
				NEXT

			case 0x6A:	/*  FPU - plenty of skip stuff fpu_status  */
				EFPU_PRE_CHECK_1
				switch ( (inst >> 11) & 0x0F )
					{
			case  0 :	/*  FNS   */	/* no skip */					EFPU_POST_CHECK   NEXT
        		case  1 :	/*  FSA   */	INCREMENT_PC					EFPU_POST_CHECK   NEXT
			case  2 :	/*  FSEQ  */	FPU_SKIP_ANY_SET( PC, EFPU_Z )			EFPU_POST_CHECK   NEXT
			case  3 :	/*  FSNE  */	FPU_SKIP_ANY_ZERO( PC, EFPU_Z )			EFPU_POST_CHECK   NEXT
			case  4 :	/*  FSLT  */	FPU_SKIP_ANY_SET( PC, EFPU_N )			EFPU_POST_CHECK   NEXT
			case  5 :	/*  FSGE  */	FPU_SKIP_ANY_ZERO( PC, EFPU_N )			EFPU_POST_CHECK   NEXT
			case  6 :	/*  FSLE  */	FPU_SKIP_ANY_SET( PC, (EFPU_Z | EFPU_N) )	EFPU_POST_CHECK   NEXT
			case  7 :	/*  FSGT  */	FPU_SKIP_ALL_ZERO( PC, (EFPU_Z | EFPU_N) )	EFPU_POST_CHECK   NEXT
			case  8 :	/*  FSNM  */	FPU_SKIP_ANY_ZERO( PC, EFPU_MOF )		EFPU_POST_CHECK   NEXT
			case  9 :	/*  FSND  */	FPU_SKIP_ANY_ZERO( PC, EFPU_DVZ )		EFPU_POST_CHECK   NEXT
			case 10 :	/*  FSNU  */	FPU_SKIP_ANY_ZERO( PC, EFPU_UNF)		EFPU_POST_CHECK   NEXT
			case 11 :	/*  FSNUD */	FPU_SKIP_ALL_ZERO( PC, (EFPU_UNF | EFPU_DVZ) )	EFPU_POST_CHECK   NEXT
			case 12 :	/*  FSNO  */	FPU_SKIP_ANY_ZERO( PC, EFPU_OVF )		EFPU_POST_CHECK   NEXT
			case 13 :	/*  FSNOD */	FPU_SKIP_ALL_ZERO( PC, (EFPU_OVF | EFPU_DVZ) )	EFPU_POST_CHECK   NEXT
			case 14 :	/*  FSNUO */	FPU_SKIP_ALL_ZERO( PC, (EFPU_UNF | EFPU_OVF) )	EFPU_POST_CHECK   NEXT
			case 15 :	/*  FSNER */	FPU_SKIP_ALL_ZERO( PC, (EFPU_OVF | EFPU_UNF | EFPU_DVZ | EFPU_MOF) )
													EFPU_POST_CHECK	  NEXT
					}
				UNIMPLEMENTED	/*  (should never come here)  */

			case 0x6B:	/*  PSHJ  -  <AC2 relative)  */
				EXTENDED_ADDRESS( AC2 )
				goto pshj_common ;

			case 0x6E:	/*  FTD stuff	*/
				switch ( (inst >> 11) & 0x0F )
					{
				case  0:/*  FSST 0  */
				case  1:/*  FSST 1  */
				case  2:/*  FSST 2  */
				case  3:/*  FSST 3  */
					EFPU_PRE_CHECK_2
					EFPU_EXT_STORE_LW( EFPU_GET_ESTATUS, ( fpu_pc /* fpu_pc & 0x7FFF */ ))	//###bkr for S/100/200/300 EAUFPUV1: mask PC to 15 bits
					if (! CPU_IS_ECLIPSE_S120)
						{
						EFPU_POST_CHECK	
						}
					NEXT

				case  4:/*  FLST 0  */
				case  5:/*  FLST 1  */
				case  6:/*  FLST 2  */
				case  7:/*  FLST 3  */
					EFPU_PRE_CHECK_2
					EFPU_EXT_LOAD_LW( dst, /* fpu_tmp_pc */ fpu_pc )
					FPU_SET_STATUS( EFPU_SET_ESTATUS(dst) )
					if (CPU_IS_ECLIPSE_S120)
						{
						/* S/120 has 16-bit FPU PC  $$$ change to macros  */
						/* S/120 FPU PC track PC unless there is a fault */
						if (fpu_status & (FPU_ANY | FPU_OVF | FPU_UNF | FPU_DVZ | FPU_MOF))
							{
							/*
							** fpu_status |= FPU_ANY ;
							**
							**  consolidate this in a bit...
							**
							** (DG manual says PC updated but diagnostics
							**  make sure it isn't!  ... but pc is masked
							**  down to 15 bits on error!)
							*/
							/*  should this masking be done unconditionally?  */
							fpu_pc &= 0x7FFF ;
							EFPU_TRAP_CHECK
							}
						fpu_pc &= 0x7FFF ;	/* */
						NEXT
						}
					EFPU_POST_CHECK
					NEXT

				case  8:/*  FTE  */
					EFPU_PRE_CHECK_1
					FPU_SET_BITS( EFPU_TE )
					EFPU_POST_CHECK
					NEXT

				case  9:/*  FTD  */
					EFPU_PRE_CHECK_1
					FPU_CLEAR_BITS( EFPU_TE  )
					EFPU_POST_CHECK
					NEXT

				case 10:/*  FCLE  */
					/*  (is this same as 'fpu_clear' for Eclipse?)  */
					EFPU_PRE_CHECK_1
					FPU_CLEAR_BITS( (FPU_ANY | FPU_OVF | FPU_UNF | FPU_DVZ | FPU_MOF) )
					EFPU_POST_CHECK
					NEXT

				case 11: UNIMPLEMENTED

				case 12:/*  FPSH  */
					/*
					no pre-trap check
					 */
					CPU_CHECK_INTR

					if (CPU_IS_ECLIPSE_S130_C150)
						{
						/* if S/130, C/150, S/250 (maybe others), update FPPC if no error  */
						fpu_pc = (fpu_status & FPU_ANY) ?
								  fpu_pc
								: (PC - 1) & 0x7FFF ;
						}
					E_PUSH( EFPU_GET_ESTATUS )
					E_PUSH( fpu_pc )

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
					CPU_CHECK_INTR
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

					E_POP( fpu_pc )		/*  FPC  */
					E_POP( src )		/*  FSTATUS  */

					FPU_SET_STATUS( src ) ;

					E_UNDERFLOW_CHECK ;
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
					dst = PMEM_READ_Z( 040 ) + dst ;
					if ((S_word) dst > (S_word) PMEM_READ_Z(042) )
						{
						DECREMENT_PC
						goto e_stack_over ;
						}
					PMEM_WRITE_Z( 040, (S_word) dst ) ;
					NEXT
				case  4 :	/*  XCT 0  */
				case  5 :	/*  XCT 1  */
				case  6 :	/*  XCT 2  */
				case  7 :	/*  XCT 3  */
					/*
					** XCT instruction has already incremented the PC, so
					** execute the instruction as if it were in the memory
					** location occupied by the XCT - but XCT is also interruptable(!)
					 */
					DECREMENT_PC
					CPU_CHECK_INTR_XCT	/*  check for interrupts  */
					IR = (S_word) dst ;	/*  grab instruction      */
					goto xct_resume ;	/*  and execution it...   */


				case  8 :	/*  HLV 0  */	AC0 = MASK_AC( (S_int) AC0 / (S_int) 2 ) ;  NEXT
				case  9 :	/*  HLV 1  */	AC1 = MASK_AC( (S_int) AC1 / (S_int) 2 ) ;  NEXT
				case 10 :	/*  HLV 2  */	AC2 = MASK_AC( (S_int) AC2 / (S_int) 2 ) ;  NEXT
				case 11 :	/*  HLV 3  */	AC3 = MASK_AC( (S_int) AC3 / (S_int) 2 ) ;  NEXT
				case 12 :	UNIMPLEMENTED
				case 13 :	UNIMPLEMENTED
				case 14 :	UNIMPLEMENTED
				case 15 :	UNIMPLEMENTED
					}
				UNIMPLEMENTED	/*  (should never come here)  */

			case 0x70:	/*  load internal register(s) of some type...  */

				/*  Secret S/140 instructions:
				**
				**	117410	MSZ	Memory size
				**	103410	PSMAR	margin the power supply
				**	123410	GALOP	galloping memory test
				**	133410	BLINK	blink LED
				**	137410	PFPTST	pre-fetch processor test		
				*/

				/*  Secret S/280 instructions:
				**
				**	117410	MSZ	Memory size
				**	103410	RDCHK	read doubleword and check
				**	123410	SASZ	<something> and skip
				**	(other S/280-C/380 secret instructions in ERCC code)
				*/

				switch ( (inst >> 11) & 0x0F )
					{
				case 0:
					if (CPU_IS_ECLIPSE_S140)
						{
						/*  PSMAR  */
						/*  secret S/140 PSMAR [power supply margin] instruction: 103410  */
						cpu_psmar() ;
						NEXT
						}
					if (CPU_IS_ECLIPSE_S280_C380)
						{
						/*  RDCHK  */

						src   	= PMEM_READ( (AC3  ) ) & 0xFFFF ;
						dst	= PMEM_READ( (AC3+1) ) & 0xFFFF ;
						srcAC	= (CARRY) ? 0xFFFF : 0 ;
						if ( (src == srcAC) && (dst == srcAC) )
							{
							INCREMENT_PC
							NEXT
							}
						AC0	= (S_word) src ;
						AC1	= (S_word) dst ;
						AC2	= (S_word) (AC2 & 000777) ;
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
					 *  DG LMP is interruptable, we support that.
					 *
					 *  microEclipse [S/20, S/120, Desktop Generations
					 *   and DG/500] test for I/O protection violation before calculating
					 *   AC2 effective address;
					 *  S/140-style tests after calculating EFA.
					 *  Also, S/140 microcode says AC0 -must- be zero(!), but I do not
					 *  see where that is used.
					 *
					 *  How is map overflow handled?
					**  S/280 - AC0 does not need to be 0 (unlike some previous Eclipses)
					**  S/130 - 128 KW
					 */

					/* Note: some old model Eclipses require AC0 to be = 0 */

#define	LMP_DEBUG	0
					if (LMP_DEBUG)
						{
						static char mapc[8] = { 'A', 'C', 'B', 'D', 'A', 'C', 'B', 'D' } ;
						printf( "\n           LMP:  %06o  %06o  %06o  %06o    %1d  %C %C   %06o \n",
							 AC0, AC1, AC2, AC3, ((emap_status >> 7) & 07), ((emap_status & 01000) ? 'D' : 'P'), mapc[((emap_status >> 7) & 07)], (MASK_AC(PC-1)) ) ;
						}
					if (AC1 == 0)
						{
						/*  S/140-style checks AC1 before other tests  */
						/*  (microEclipse seems to also)  */
						NEXT
						}

					if ((map_pmax > 0) && (ECL_MAP_SUPPORT /*### just in case */))
						{
						/*  map supported  */
						/* (should we check if MAP1 device enabled also???)  */

						/*  microEclipse checks I/O violations before AC2 gets clobbered  */

						if (CPU_IS_ECLIPSE_S120 && MAP_PMAP_ENABLED && MAP_IO_PROTECTED)
							{
							cpu_violation( MAP_V_IO, (PC - 1) ) ;
							NEXT
							}
						FOLLOW_INDIRECT_BIT( AC2 )

						/*  S/140/280,C/380-types check I/O violations after AC2 gets updated(!)  */

						if ((! CPU_IS_ECLIPSE_S120) && MAP_PMAP_ENABLED && MAP_IO_PROTECTED)
							{
							cpu_violation( MAP_V_IO, (PC - 1) ) ;
							NEXT
							}

						CPU_CHECK_INTR	/*  (check INTR before or after map check?)  */

						/*
						PC
						map_pnum
						map_dnum
						map_status
						emap_status
						 */
						do	{
							src = PMEM_READ( AC2 ) ;
							if ( LMP_DEBUG )
								{ printf( "            :      %06o : %06o     ", AC2, src ) ; }
							if  ( src < 0 )
								{ NEXT /* memory read error - exit */ }
							src = MASK_AC( src ) ;
					//%%%		src = MASK_AC( PMEM_READ( AC2 ) ) ;
							if ( LMP_DEBUG )
								{ printf( "   %2d  %c %4d \n", ((src >> 10) & 037), ((src & 0x8000) ? 'W' : ' '), (src & 01777) ) ; }
							emap_lmp( src ) ;
							AC2 = MASK_MEM( (AC2 + 1) ) ;
							}
						    while ( (--AC1) != 0 ) ;
						}
					NEXT

				case 3:	
					if (CPU_IS_ECLIPSE_S140)
						{
						/*  secret S/140 MSZ [memory size] instruction: 0117410  */
						cpu_memory_size() ;

						/*$$$$  DG E14MMD test
						**
						** N4MMD uses RTC to time the secret MSZ (0117410)
						** instruction to determine when address accesses
						** cross memory board boundaries. <sigh>
						**
						** we compensate by saying this instruction never
						** finishes - totally wrong (!) but lets E14MMD
						** properly complete its testing.
						** Other diagnostics using secret MSZ may fail.
						**
						** Damn, this is such a crock...
						**
						**$$$$*/
						DECREMENT_PC ;
						NEXT
						}
					if (CPU_IS_ECLIPSE_S280_C380)
						{
						/*  MSZ  */
						cpu_memory_size() ;
						NEXT
						}
					UNIMPLEMENTED

				case 4:	
					if (CPU_IS_ECLIPSE_S140)
						{
						/*  secret S/140 GALOP [galloping mem test] instruction:  0123410  */
						cpu_gallop() ;
						NEXT
						}
					if (CPU_IS_ECLIPSE_S280_C380)
						{
						/*  SASZ  */

						src	= PMEM_READ( (AC3  ) ) & 0xFFFF ;
						dst	= PMEM_READ( (AC3+1) ) & 0xFFFF ;
						srcAC = (CARRY) ? 0xFFFF : 1 ;
						src = (src + srcAC) & 0xFFFF ;
						dst = (dst + srcAC) & 0xFFFF ;
						if ( ! (src | dst) )
							{
							INCREMENT_PC
							NEXT
							}
						/*  <we are guessing at this error handling>  */
						AC0	= (S_word) src ;
						AC1	= (S_word) dst ;
						AC2	= (S_word) (AC2 & 000777) ;
						NEXT
						}
					UNIMPLEMENTED

				case 5:	/*  S/130 WCS LCSF instruction  */

					if (ECL_WCS_SUPPORT)
						{
						//   AC0 = <unused>
						//   AC1	= count of microinstructions to be loaded
						//   AC2 = source memory address
						//   AC3 = destination WCS address [04000 - 05777 (8)]
						// 
						// if ( ((S_word) AC1 <= (S_word) 0x8000) && ((S_word) AC1 > (S_word) 0) )
						// 	{
						// 	FOLLOW_INDIRECT_BIT( AC2 )
						// 	FOLLOW_INDIRECT_BIT( AC3 )
						// 	//$$$	CPU_CHECK_INTR
						// 	while ( AC1 && ((AC3 >= 0400) && (AC3 <= 05777)) )
						// 		{
						// 		S_word	w0, w1, w2, w3 ;
						// 
						// 		w0  = MASK_AC( PMEM_READ_Z( AC2 ) ) ;
						// 		AC2 = MASK_MEM( (AC2 + 1) ) ;
						// 		w1  = MASK_AC( PMEM_READ_Z( AC2 ) ) ;
						// 		AC2 = MASK_MEM( (AC2 + 1) ) ;
						// 		w2  = MASK_AC( PMEM_READ_Z( AC2 ) ) ;
						// 		AC2 = MASK_MEM( (AC2 + 1) ) ;
						// 		w3  = MASK_AC( PMEM_READ_Z( AC2 ) ) ;
						// 		AC2 = MASK_MEM( (AC2 + 1) ) ;
						// 		AC3 = MASK_MEM( (AC3 + 1) ) ;
						// 		--AC1 ;
						// 		CPU_CHECK_INTR_BREAK	/* for DG diagnostic compatibility!  */
						// 		/*
						// 		**  not supported in this version
						// 		**
						// 		**	if ( wcs_lcsf(w0,w1,w2,w3,AC3) )
						// 		**		{
						// 		**		}
						// 		*/
						// 		}
						// 	/*  (masking AC2 and AC3 can occur after end of loop)  */
						// 	}
						// NEXT
						}
					UNIMPLEMENTED

				case 6:	/*  secret S/140 BLINK instruction:  133410  */
					if (CPU_IS_ECLIPSE_S140)
						{
						cpu_blink() ;
						NEXT
						}
					UNIMPLEMENTED

				case 7:	/*  secret S/140 PFPTST instruction:  0137410  */
					if (CPU_IS_ECLIPSE_S140)
						{
						cpu_cntst() ;
						NEXT
						}
					UNIMPLEMENTED
					}
				UNIMPLEMENTED

			case 0x72:	/*  FCMP  */
				EFPU_PRE_CHECK_1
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
				/*  'srcAC' has mem[ PC ]		*/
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
				INCREMENT_PC	/*  move PC past 2nd word   */
						/*  (okay since all opcodes */
						/*   are used below)	    */

				switch ( (inst >> 11) & 0x0F )
					{
				case  0: /* EJMR   */	JMP( dstAC )
				case  1: /* EJSR   */	JSR( dstAC )
				case  2: /* EISZ   */	XSZ( dstAC, + )
				case  3: /* EDSZ   */	XSZ( dstAC, - )
				case  4: /* ELDA 0 */	ELDA_AC( dstAC, AC[0] )
				case  5: /* ELDA 1 */	ELDA_AC( dstAC, AC[1] )
				case  6: /* ELDA 2 */	ELDA_AC( dstAC, AC[2] )
				case  7: /* ELDA 3 */	ELDA_AC( dstAC, AC[3] )
				case  8: /* ESTA 0 */	ESTA_AC( dstAC, AC[0] )
				case  9: /* ESTA 1 */	ESTA_AC( dstAC, AC[1] )
				case 10: /* ESTA 2 */	ESTA_AC( dstAC, AC[2] )
				case 11: /* ESTA 3 */	ESTA_AC( dstAC, AC[3] )
				case 12: /* ELEF 0 */	AC0 = MASK_AC( dstAC ) ; NEXT_INSTRUCTION
				case 13: /* ELEF 1 */	AC1 = MASK_AC( dstAC ) ; NEXT_INSTRUCTION
				case 14: /* ELEF 2 */	AC2 = MASK_AC( dstAC ) ; NEXT_INSTRUCTION
				case 15: /* ELEF 3 */	AC3 = MASK_AC( dstAC ) ; NEXT_INSTRUCTION
					}
				NEXT_INSTRUCTION	// (never should come here)

			case 0x74:	/*  SVC/SYC call of some type	*/
				DEV_SET_INTR( INT_TRAP ) ;
				DEV_UPDATE_INTR ;
				NEXT

			case 0x76:	/*  FMOV  */
				EFPU_PRE_CHECK_1
				EFPU_MOVE( EFPACS( srcAC ), EFPACS(dstAC) )
				FPU_REG_STATUS( EFPACS(dstAC) )
				EFPU_POST_CHECK
				NEXT

			case 0x77:	/*  DSPA, ELDB, ESTB or ?  */
				switch ( srcAC )
					{
				case 0:	/*  ELDB  */
					AC[ dstAC ] = GET_BYTE( AC3 + AC3 + PMEM_READ(PC) ) ;
					INCREMENT_PC
					NEXT

				case 1:	/*  ESTB  */
					PUT_BYTE( AC3 + AC3 + PMEM_READ(PC), AC[dstAC] ) ;
					INCREMENT_PC
					NEXT

				case 2:	/*  DSPA  <AC3 relative>  */
					EXTENDED_ADDRESS( AC3 /* dst */ )
					/*  (fall through to common PSHJ code below)  */

				dspa_common:
					/*  -  DSPA -			*/
					/*  'srcAC' has mem[ PC ]	*/
					/*  'dstAC' has initial target	*/

					if ( INDIRECT_BIT(srcAC) )
						{
						dstAC = ext_indirect( dstAC ) ;
						}
					INCREMENT_PC
					if ( ((S_int) dst >= (S_int) PMEM_READ( (dstAC-2) ))  &&  ((S_int) dst <= (S_int) PMEM_READ( (dstAC-1) )) )
						{
						dstAC = (dstAC - PMEM_READ( (dstAC-2) ) + dst) & 0x7FFF ;
						if ( (S_word) PMEM_READ(dstAC) != (S_word) 0xFFFF )
							{
							PC = PMEM_READ( dstAC ) ;
							FOLLOW_INDIRECT_BIT( PC )
							}
						}
					NEXT
					}
				UNIMPLEMENTED

			case 0x7A:	/*	character & commercial instruction set	*/
				switch ( (inst >> 11) & 0x0F )
					{
				case  0:
				case  1:
				case  2:
				case  3:  /*  LDI   */

					CIS_INSTRUCTION( ( cis_ldi(((inst >> 11) & 0x03) ) ) )

				case  4:
				case  5:
				case  6:
				case  7:  /*  STI   */
					CIS_INSTRUCTION( ( cis_sti(((inst >> 11) & 0x03)) ) )

				case  8:  /*  LDIX  */
					CIS_INSTRUCTION( cis_ldix() )

				case  9:  /*  STIX  */
					CIS_INSTRUCTION( cis_stix() )

				case 10:/*  CMV  -  character move
					 *
					 *	AC0 = dst count (- == descending)
					 *	AC1 = src count (- == descending)
					 *	AC2 = dst bptr
					 *	AC3 = src bptr
					 *
					 *  Assume if dest count == 0, no carry, no xfer
					 *
					 *  if src count == 0, space(' ')-fill dest
					 *  Uses 16-bit S_word math to speed things up and be clever
					 */

					if (! ECL_CHR_SUPPORT)
						{ UNIMPLEMENTED }

					if ( AC0 != 0 )
						{
						int		src_d ;
						int		src_c ;
						int		dst_d ;
						int		dst_c ;

						CARRY = CARRY_ZERO ;	/*  assume source field shorter or equal size to dest  */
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

						CPU_CHECK_INTR

						if ( src_c == 0 )
							{
							/*  destination is != 0, source	*/
							/*  == 0, so fill dest with ' '	*/

							while ( dst_c )
								{
								put_byte( AC2, ' ' ) ;
								AC2 = MASK_AC( AC2 + dst_d ) ;
								dst_c-- ;
								}
							AC0 = 0 ;
							NEXT ;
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
								AC3 = MASK_AC( AC3 + src_d ) ;
								src_c-- ;
								}
							put_byte( AC2, t ) ;
							AC2 = MASK_AC( AC2 + dst_d ) ;
							dst_c-- ;
							}
						AC0 = 0 ;
						if ( (AC1=src_c) != 0 )
							{
							CARRY = CARRY_ONE ;
							if ( src_d == -1 )
								{
								AC1 = -src_c ;
								}
							}
						}
					NEXT

				case 11:/*  CMP  -  character compare
					 *
					 *	AC0	length and direction for string 2
					 *	AC1	length and direction for string 1
					 *	AC2	byte ptr to string 2
					 *	AC3	byte ptr to string 1
					 */
					{
					S_word		direc1 ;
					S_word		direc2 ;
					Byte		t1 ;
					Byte		t2 ;

					if (! ECL_CHR_SUPPORT)
						{ UNIMPLEMENTED }

					/*  check for MAP error  */
					CARRY = CARRY_ZERO ;
					if ( (AC0 == 0) && (AC1 == 0) )
						{
						NEXT
						}

					CPU_CHECK_INTR

					direc1 = direc2 = 1 ;
					if ( AC0 & 0x8000 )
						{
						direc2 = 0xFFFF ;
						AC0 = MASK_AC( -(S_int)AC0 ) ;
						}
					if ( AC1 & 0x8000 )
						{
						direc1 = 0xFFFF ;
						AC1 = MASK_AC( -(S_int)AC1 ) ;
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
							if ( AC1 != 0 )
								{
								CARRY = CARRY_ONE ;
								}
							AC1 = 0xFFFF ;
							if ( direc2 == 0xFFFF )
								{
								AC0 = MASK_AC( -(S_int)AC0 ) ;
								}
							break ;
							}
						if ( (Byte) t1 > (Byte) t2 )
							{
							if ( AC1 != 0 )
								{
								CARRY = CARRY_ONE ;
								}
							AC1 = 1 ;
							if ( direc2 == 0xFFFF )
								{
								AC0 = MASK_AC( -(S_int)AC0 ) ;
								}
							break ;
							}
						if ( AC0 != 0 )
							{
							AC0-- ;
							AC2 = MASK_AC( AC2 + direc2 ) ;
							}
						if ( AC1 != 0 )
							{
							AC1-- ;
							AC3 = MASK_AC( AC3 + direc1 ) ;
							}
						}				
					}
					NEXT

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

					{
					S_word		xlation ;

					if (! ECL_CHR_SUPPORT)
						{ UNIMPLEMENTED }

					FOLLOW_INDIRECT_BIT( AC0 )

					/*  should really use indirect handler and 
					 *  memory map code, eh?
					 */

					CPU_CHECK_INTR

					xlation = PMEM_READ( AC0 ) ;
					if ( AC1 & 0x8000 )
						{
						/*------------------------------*/
						/*	translate and move	*/
						/*------------------------------*/

						register Byte	b ;

						for ( AC1 = (S_word) (- (S_int) AC1) ; AC1 != 0 ; AC1-- ) 
							{
							b = get_byte( AC3 ) ;
							b = get_byte( (S_word) (xlation + (S_word) b) ) ;
							put_byte( AC2, (char) b ) ;
							AC3 = MASK_AC( AC3 + 1 ) ;
							AC2 = MASK_AC( AC2 + 1 ) ;
							}
						}
					else
						{
						/*------------------------------*/
						/*     translate and compare	*/
						/*------------------------------*/

						register Byte	b1 ;
						register Byte	b2 ;

						for ( ; AC1 != 0 ; AC1-- ) 
							{
							b1 = get_byte( AC3 ) ;
							b1 = get_byte( (S_word) (xlation + (S_word) b1) ) ;
							b2 = get_byte( AC2 ) ;
							b2 = get_byte( (S_word) (xlation + (S_word) b2) ) ;
							if ( (Byte) b1 != (Byte) b2 )
								{
								if ( (Byte) b1 < (Byte) b2 )
									{
									AC1 = 0xFFFF ;
									}
								else
									{
									AC1 = 0x0001 ;
									}
								break ;
								}
							AC3 = MASK_AC( AC3 + 1 ) ;
							AC2 = MASK_AC( AC2 + 1 ) ;
							}
						}
					}
					NEXT

				case 13:/*  CMT  -  character move until true
					 *
					 *	AC0	word address of 16-word delimiter table (possibly indirect address)
					 *	AC1	max length/direction of transfer
					 *	AC2	byte ptr to 1st string (destination)
					 *	AC3	byte ptr to 2st string (source)
					 *
					 *  If AC2 == AC3, don't transfer bytes, just test
					 *  If AC1 == 0, don't do anything
					 */

					if ( ! ECL_CHR_SUPPORT )
						{ UNIMPLEMENTED }

					FOLLOW_INDIRECT_BIT( AC0 )

					/*  should really use indirect handler and 
					 *  memory map code, eh?
					 */

					CPU_CHECK_INTR

					if ( AC1 != 0 )
						{
						register S_word		direc ;
						register Byte		b ;
						register S_word		a ;

						if ( MASK_AC( (AC0 + 256) ) > 0x800F /* 0x7FFF + 16 */ )
							{ vc_error( "CMT table pointer wrap" ) ; }
						direc = 1 ;
						if ( AC1 & 0x8000 )
							{
							direc = 0xFFFF ;
						/*
						 *	AC1 = (S_word)(S_int) -(S_int)AC1 ;
						 */
							}
						for ( a = MASK_AC( AC2 - AC3 ) ; AC1 != 0 ; AC1 = MASK_AC( AC1 - direc ) )
							{
							b = get_byte( AC3 ) ;
							if ( (PMEM_READ( MASK_AC( (AC0+( (b >> 4) & 0x0F)) )) & ebits[ b & 0x0F ]) != 0 )
								{
								/*  delimiter!  */
								break ;
								}
							if ( a != 0 )
								{ 
								put_byte( AC2, (char) b ) ;
								}
							AC2 = MASK_AC( AC2 + direc ) ;
							AC3 = MASK_AC( AC3 + direc ) ;
							}
						}
					NEXT

				case 14:  /*  EDIT  */
					CIS_INSTRUCTION( cis_edit() )

				case 15:  /*  LSN   */
					CIS_INSTRUCTION( cis_lsn() )
					}
				UNIMPLEMENTED

			case 0x7B :	/*  PSHJ  -  <AC3 relative>  */
				EXTENDED_ADDRESS( AC3 )
				/*  (fall through to common PSHJ code below)  */

			pshj_common:
				/*  - PSHJ common code -	*/
				/*  'src' has mem[ PC ]		*/
				/*  'dst' has initial target	*/

				E_PUSH( (PC+1) & 0x7FFF )
				if ( INDIRECT_BIT(srcAC) )
					{ dstAC = ext_indirect( dstAC ) ; }
				PC = dstAC & 0x7FFF ;
				if ( (S_word) PMEM_READ_Z(040) > (S_word) PMEM_READ_Z(042) )
					{ goto e_stack_over ; }	/*  note - current PC for overflow  */
				NEXT

			case 0x7C :
				switch ( (inst >> 11) & 0x0F )
					{
				case  0 :	/*	PSHR	*/
					E_PUSH( ((PC+1) & 0x7FFF) )
					E_OVERFLOW_CHECK
					NEXT

				case  1 :	/*	POPB	*/
					CARRY = CARRY_ZERO ;
					E_POP( PC )
					if ( PC & 0x8000 )
						{
						CARRY = CARRY_ONE ;
						PC &= 0x7FFF ;
						}
					E_POP( AC3 )
					E_POP( AC2 )
					E_POP( AC1 )
					E_POP( AC0 )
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
						FOLLOW_INDIRECT_BIT( AC2 )
						FOLLOW_INDIRECT_BIT( AC3 )

					//### if ( ! CPU_IS_ECLIPSE_S140 )	// not for S/130s or S/140s or ...
					//###	CPU_CHECK_INTR

						while ( AC1 )
							{
							src = MASK_AC( (PMEM_READ( AC2 ) + AC0) ) ;
							AC2 = MASK_MEM( (AC2 + 1) ) ;
							PMEM_WRITE_Z( AC3, (S_word) src ) ;
							AC3 = MASK_MEM( (AC3 + 1) ) ;
							--AC1 ;
							CPU_CHECK_INTR_BREAK	/* for DG diagnostic compatibility!  */
							}
						}
					NEXT

				case  3:	/*	POPJ	*/
					E_POP( PC )
					PC &= 0x7FFF ;
					E_UNDERFLOW_CHECK ;
					MAP_CHECK_CHANGE
					NEXT

				case  4:	/*	SAVZ   [undocumented]	*/
						/*  implement this some day?	*/
						/*  (should be MV instruction)	*/

				UNIMPLEMENTED	/*  $$$ for debugging now  */

					src = PMEM_READ( 040 ) ;
					dst = src + 5 ;

					if ( (S_word) dst > (S_word) PMEM_READ_Z(042) )
						{
						DECREMENT_PC
						goto e_stack_over ;
						}
					++src ;
					PMEM_WRITE( src, (S_word) AC0 ) ;
					++src ;
					PMEM_WRITE( src, (S_word) AC1 ) ;
					++src ;
					PMEM_WRITE( src, (S_word) AC2 ) ;
					++src ;
					PMEM_WRITE( src, (S_word) PMEM_READ_Z( 041 ) ) ;
					++src ;
					PMEM_WRITE( src ,(S_word) ((AC3 & 0x7FFF) | ((CARRY)? 0x8000 : 0x0000)) ) ;
					PMEM_WRITE( 041 ,(S_word) (AC3 = src & 0x7FFF) ) ;
					PMEM_WRITE( 040 ,(S_word) (src & 0x7FFF) ) ;
					NEXT

				case  5:	/*	RTN	*/
					PMEM_WRITE_Z( 040, PMEM_READ_Z( 041 ) ) ;
					CARRY = CARRY_ZERO ;
					E_POP( PC )
					if ( PC & 0x8000 )
						{
						CARRY = CARRY_ONE ;
						PC &= 0x7FFF ;
						}
					E_POP( AC3 )
					E_POP( AC2 )
					E_POP( AC1 )
					E_POP( AC0 )
					PMEM_WRITE_Z( 041, (S_word) AC3 ) ;
					E_UNDERFLOW_CHECK ;
					MAP_CHECK_CHANGE
					NEXT



				case  6:/*	BLM
					 *
					 *	AC0 = <not used>
					 *	AC1 = # words
					 *	AC2 = source word pointer (indirectable)
					 *	AC3 = dest   word pointer (indirectable)
					 *
					 *  if AC1 == 0 or is > 32768, don't move anything.
					 */

					if ( ((S_word) AC1 <= (S_word) 0x8000) && ((S_word) AC1 > (S_word) 0) )
						{
						FOLLOW_INDIRECT_BIT( AC2 )
						FOLLOW_INDIRECT_BIT( AC3 )

					//### if ( ! CPU_IS_ECLIPSE_S140 )	// not for S/130s or S/140s or ...
					//###	CPU_CHECK_INTR

						while ( AC1 )
							{
							src = MASK_AC( PMEM_READ_Z( AC2 ) ) ;
							AC2 = MASK_MEM( (AC2 + 1) ) ;
							PMEM_WRITE( AC3 , (S_word) src ) ;
							AC3 = MASK_MEM( (AC3 + 1) ) ;
							--AC1 ;
							CPU_CHECK_INTR_BREAK	/* for DG diagnostic compatibility!  */
							}
						/*  (masking AC2 and AC3 can occur after end of loop)  */
						}
					NEXT


				case  8:	/*	MUL	*/
					{
					register L_word		t ;

					t   = (L_word) ( (L_word)((L_word)AC1 * (L_word)AC2) + (L_word)AC0 ) ;
					AC0 = MASK_AC( ( t >> 16L) ) ;
					AC1 = MASK_AC( ( t ) ) ;
					}
					NEXT

				case  9:	/*	MULS	*/
					{
					register L_int		t ;

					t   = (L_int) ( (L_int) ((L_int)(S_int) AC1 * (L_int)(S_int) AC2) + (L_int)(S_int) AC0 ) ;
					AC0 = MASK_AC( ( (L_word) t >> 16L) ) ;
					AC1 = MASK_AC( ( (L_word) t )       ) ;
					}
					NEXT

				case 10:	/*	DIV	*/
					CARRY = CARRY_ONE ;
					if ( AC2 != 0 )
					    if ( AC0 < AC2 )
						{
						register L_word		t ;

						CARRY = CARRY_ZERO ;
						t   = (L_word) ( (L_word) ((L_word)AC0 << 16L) + (L_word) AC1 ) ;
						AC1 = MASK_AC( ( t / (L_word) AC2 ) ) ;
						AC0 = MASK_AC( ( t % (L_word) AC2 ) ) ;
						}
					NEXT

				case  7:	/*	DIVX	*/
					AC0 = 0 ;
					if ( (S_int) AC1 < 0 ) /* (test bit 0x8000 instead?) */
						{
						AC0 = 0xFFFF ;
						}

					/*  drop through to DIVS code...  */

				case 11:	/*	DIVS	*/
					CARRY = CARRY_ONE ;
					if ( AC2 != 0 )  /*  catch divide by zero errors  */
					    /*  (catch hardware and divide (32768 << 16) by -1  divide overflow traps on
					     *   T'bird Athlon machines with this test - does not happen with Pentium III)
					     */

					    if ( ! ( ((S_word) AC0 == (S_word) 0x8000) &&
						     ((S_word) AC1 == (S_word) 0x0000) &&
						     ((S_word) AC2 == (S_word) 0xFFFF) )
					       )	
						{
						register L_int		t ;
						register L_int		t1 ;

						t   = (L_int)(L_word) ( (L_word) ((L_word) AC0 << 16L) + (L_word) AC1 ) ;
						t1  = (L_int) ( t / (L_int)(S_int) AC2 ) ;
						AC1 = t1 & 0xFFFF ;
						AC0 = MASK_AC( (t % (L_int)(S_int) AC2) ) ;
						CARRY = CARRY_ZERO ;
						if ( ((L_int) t1 > (L_int) 077777) || ((L_int) t1 < (L_int) -0100000) )
							{ CARRY = CARRY_ONE ; }
						}
					NEXT

				case 12:	/*	SAVE <i>	*/
					/*  this could be optimized a bit for Mapped systems  */

					dstAC = PMEM_READ( PC ) ;
					src = PMEM_READ( 040 ) ;
					dst = src + 5 + dstAC ;

					if ( (S_word) dst > (S_word) PMEM_READ_Z(042) )
						{
						DECREMENT_PC
						goto e_stack_over ;
						}
					++src ;
					PMEM_WRITE( src, (S_word) AC0 ) ;
					++src ;
					PMEM_WRITE( src, (S_word) AC1 ) ;
					++src ;
					PMEM_WRITE( src, (S_word) AC2 ) ;
					++src ;
					PMEM_WRITE( src, (S_word) PMEM_READ_Z( 041 ) ) ;
					++src ;
					PMEM_WRITE( src, (S_word) ((AC3 & 0x7FFF) | ((CARRY)? 0x8000 : 0x0000)) ) ;
					PMEM_WRITE( 041, (S_word) (AC3 = src & 0x7FFF) ) ;
					PMEM_WRITE( 040, (S_word) ((src + dstAC) & 0x7FFF) ) ;
					INCREMENT_PC
					NEXT
	
				case 13:	/*	RSTR	*/
					CARRY = CARRY_ZERO ;
					E_POP( PC )
					if ( PC & 0x8000 )
						{
						CARRY = CARRY_ONE ;
						PC &= 0x7FFF ;
						}
					E_POP( AC3 )
					E_POP( AC2 )
					E_POP( AC1 )
					E_POP( AC0 )
					E_POP( src )
					PMEM_WRITE_Z( 043, (S_word) src ) ;
					E_POP( src )
					PMEM_WRITE_Z( 042, (S_word) src ) ;
					E_POP( src )
					PMEM_WRITE_Z( 041, (S_word) src ) ;
					E_POP( src )
										/*  optimizer does post-increment, clobbering	*/
					PMEM_WRITE_Z( 040, (S_word) src ) ;	/*  our updated memory array value !!!		*/
					/*
					 * E_UNDERFLOW_CHECK ; --- NO underflow checking according to S/140 manual!
					 *			(What about S/120, S/130, etc.?)
					 */
									/*  so use temporary location			*/
					MAP_CHECK_CHANGE
					NEXT
					}
				/*
				** case 4 (SAVZ), 7, 14, 15 are unimplemented
				** (may be secret DG instructions though)
				*/
				UNIMPLEMENTED		/*  (should never come here)  */

			case 0x7F:
	/*  $$$ sample  */

#define	OP_16_BITS( ac, op, loc )	ac = ( (ac op loc) &                     0xFFFF ) ;


				switch ( (inst >> 11) & 0x0F )
					{
					/*  IORI  */
				case  0: OP_16_BITS( AC0, |, PMEM_READ(PC) )	INCREMENT_PC  NEXT
				case  1: OP_16_BITS( AC1, |, PMEM_READ(PC) )	INCREMENT_PC  NEXT
				case  2: OP_16_BITS( AC2, |, PMEM_READ(PC) )	INCREMENT_PC  NEXT
				case  3: OP_16_BITS( AC3, |, PMEM_READ(PC) )	INCREMENT_PC  NEXT

					/*  XORI  */
				case  4: OP_16_BITS( AC0, ^, PMEM_READ(PC) )	INCREMENT_PC  NEXT
				case  5: OP_16_BITS( AC1, ^, PMEM_READ(PC) )	INCREMENT_PC  NEXT
				case  6: OP_16_BITS( AC2, ^, PMEM_READ(PC) )	INCREMENT_PC  NEXT
				case  7: OP_16_BITS( AC3, ^, PMEM_READ(PC) )	INCREMENT_PC  NEXT

					/*  ANDI  */
				case  8: OP_16_BITS( AC0, &, PMEM_READ(PC) )	INCREMENT_PC  NEXT
				case  9: OP_16_BITS( AC1, &, PMEM_READ(PC) )	INCREMENT_PC  NEXT
				case 10: OP_16_BITS( AC2, &, PMEM_READ(PC) )	INCREMENT_PC  NEXT
				case 11: OP_16_BITS( AC3, &, PMEM_READ(PC) )	INCREMENT_PC  NEXT

					/*  ADDI  */
				case 12: OP_16_BITS( AC0, +, PMEM_READ(PC) )	INCREMENT_PC  NEXT
				case 13: OP_16_BITS( AC1, +, PMEM_READ(PC) )	INCREMENT_PC  NEXT
				case 14: OP_16_BITS( AC2, +, PMEM_READ(PC) )	INCREMENT_PC  NEXT
				case 15: OP_16_BITS( AC3, +, PMEM_READ(PC) )	INCREMENT_PC  NEXT
					}

				NEXT	//%%%%

				UNIMPLEMENTED	/*  (should never come here)  */


				/*--------------------------------------*/
				/*  possibly XOP or XOP1 instruction	*/

			eclipse_unimplemented:
			default:
				if ( ((IR & 0100077) == 0100030 /* XOP */) || ((IR & 0102077) == 0100070 /* XOP1 */) )
					{
					/*  XOP or XOP1 instruction  */

					E_PUSH( AC0 )
					src = E_GET_SP ;
					E_PUSH( AC1 )
					E_PUSH( AC2 )
					E_PUSH( AC3 )
					E_PUSH( ((PC & 0x7FFF) | ((CARRY) ? 0x8000 : 0x0000)) )
					AC2 = (src + srcAC) & 077777 ;	/* Note 15-bit addressing */
					AC3 = (src + dstAC) & 077777 ;

					src = PMEM_READ_Z( 044 ) ;		/* get XOP base address */
					// if XOP1, add 32 to address
					if (inst & 0040)
						{
						src += 32 ;		/* XOP1 - use 2nd region, with only 16 routine addresses */
						}
					src = MASK_AC( src + ((inst >> 6) & 0x001F) ) ;
					src = PMEM_READ( src /* masking not needed due to mapper design */ ) ;
					FOLLOW_INDIRECT_BIT( src )	/* (...but wait:  DG says "not indirectable) */
					PC = src & AMASK ;
					E_OVERFLOW_CHECK
					NEXT
					}

#ifdef	_NO_MORE_S130_
				if ( (inst & 0x843F) == 0x8038 )
					{
					if ( CPU_WCS_SUPPORT )
					    if ( wcs_xop1() )
						{
						NEXT	/*  WCS instruction was handled(!)  */
						}

					/*  WCS not supported or XOP1 execution error  */

					E_PUSH( AC0 )
					src = E_GET_SP ;
					srcAC = src + srcAC ;
					dstAC = src + dstAC ;
					E_PUSH( AC1 )
					E_PUSH( AC2 )
					E_PUSH( AC3 )
					E_PUSH( ((PC & 0x7FFF) | ((CARRY)? 0x8000 : 0x0000)) )
					AC2 = srcAC & 0x7FFF ;
					AC3 = dstAC & 0x7FFF ;

					src = PMEM_READ_Z( 044 ) + 32 ;	/* get XOP address + offset */
					src = MASK_AC( src + ((inst >> 6) & 0x001F) ) ;
					src = PMEM_READ( src /* masking not needed due to mapper design */ ) ;
					FOLLOW_INDIRECT_BIT( src )

					/*  what about TRAP or or other problem?  */

					PC = src & AMASK ;
					E_OVERFLOW_CHECK
					NEXT
					}
#endif	//$$$

				/*--------------------------------------*/
				/*  unimplemented instruction...	*/

			/* $$$
			 * eclipse_unimplemented:
			 */
				if (cpu_traceUnimp)
					{
					fprintf( EMULATE_FP, "\n < unimplemented Eclipse instruction at %05o: %06o [ %d %d  0x%02x ]> \n",
							(unsigned) ((PC - 1) & AMASK), (unsigned) inst, (int) ((inst >> 13) & 3), (int) ((inst >> 11) & 3), (unsigned) ((inst >> 4) & 0x7F) ) ;
					fflush( EMULATE_FP ) ;
					}

				if (CPU_IS_ECLIPSE_S120)
					{
					/*  either NO-OP or mapped trap emulation  */

					if (MAP_PMAP_ENABLED)
					    if (PMEM_READ_Z(011) != 0)
						{
						E_PUSH( AC0 )
						E_PUSH( AC1 )
						E_PUSH( AC2 )
						E_PUSH( AC3 )
						E_PUSH( (((PC-1) & 0x7FFF) | ((CARRY)? 0x8000 : 0x0000)) )
						PC = indirect( 011, 1, 1, AMASK ) ; //$$$  /* INT_INDIRECT */ indirect( 011 ) ;
						/*  check for map error also?  */
						E_OVERFLOW_CHECK ;
						if (cpu_trace)
							{
							printf( "\r\n<<< emulator trap handler:  PC = %06o,  inst = %06o >>> \r\n", (unsigned) PC, (unsigned) inst ) ;
							}
						}
					}
				NEXT
				}	/*  end of 128-case switch statement  */


				/*--------------------------------------*/
				/*  stack underflow handling...		*/
		e_stack_under :
				E_SET_SP( E_GET_SL ) ;

				/*  drop into the following code...  */


				/*--------------------------------------*/
				/*      stack overflow handling...	*/
				/*  common stack under/over-flow error	*/
				/*  handler, push return block onto	*/
				/*  current stack			*/

		e_stack_over :	E_SET_SP( (E_GET_SP & 0x7FFF) ) ;
				E_SET_SL( (E_GET_SL | 0x8000) ) ;
				E_PUSH( AC0 )
				E_PUSH( AC1 )
				E_PUSH( AC2 )
				E_PUSH( AC3 )
				E_PUSH( ((PC & 0x7FFF) | ((CARRY)? 0x8000 : 0x0000)) )
				PC = ext_indirect( 043 ) ;
				/* (indirectable?) */
				NEXT


				/*--------------------------------------*/
				/*  FPU fault handling...		*/
				/*  push return block onto stack	*/
				/*  'fpu_tmp_pc' contains PC of [last]	*/
				/*  FPU instruction			*/
		fpu_fault :
				if (CPU_IS_ECLIPSE_S120)
					{
					fpu_tmp_pc = PC ;	/*  microBird uses FPU PC  */
					}
				FPU_CLEAR_BITS( EFPU_TE )	/*  clear FPU's TE flag  */
				E_PUSH( AC0 )
				E_PUSH( AC1 )
				E_PUSH( AC2 )
				E_PUSH( AC3 )
				/* ('fpu_tmp_pc' = last FPU instruction encountered) */  
				E_PUSH( (fpu_tmp_pc | ((CARRY)? 0x8000 : 0x0000)) )
				PC = ext_indirect( 045 ) ;
				E_OVERFLOW_CHECK
				NEXT

				/*--------------------------------------*/
				/*  commercial instruction fault...	*/

		cis_fault :	E_PUSH( AC0 )
				E_PUSH( AC1 )
				E_PUSH( AC2 )
				E_PUSH( AC3 )
				E_PUSH( (((PC - 1) & 0x7FFF) | ((CARRY)? 0x8000 : 0x0000)) )
				AC1 = cis_fault_code ;
				PC = ext_indirect( 046 ) ;
				E_OVERFLOW_CHECK
				NEXT



			/*--------------------------------------------------------------*/
			/*			       vct				*/
			/*--------------------------------------------------------------*/

		vct_instruction:
			{
			unsigned		device ;
			unsigned		base ;
			unsigned		table ;
			unsigned		dct ;
			unsigned		pmask ;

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

			base   = PMEM_READ( PC ) ;
		//$$$	device = inta() ;		//$$$ debug EIOV
			device = inta() & 0077 ;	/* in case no device outstanding and illegal value is returned to us */
			dct    = (base + device) & 0x7FFF ;
			table  = PMEM_READ( dct ) ;
			dct    = table & 0x7FFF ;

			if ( ! (table & 0x8000) )
				{
				/*  mode A - just return our new interrupt address  */

				if ( (dev_intr & INT_ION) != 0 )
					{	/*  sanity check - ints still on?  Hmmmm.  */

					vc_error( "VCT instruction mode A with ION set!" ) ;
					}
				PC = dct & 0x7FFF ;
				NEXT
				}
	
			if ( base & 0x8000 )
				{
				S_word		o_sp ;
				S_word		o_fp ;
				S_word		o_sl ;
				S_word		o_sf ;

				/*  stack change bit set - modes D & E,	*/
				/*  save old stack state on new stack	*/

				o_sp = PMEM_READ_Z( 040 ) ;	/* 040 */
				o_fp = PMEM_READ_Z( 041 ) ;	/* 041 */
				o_sl = PMEM_READ_Z( 042 ) ;	/* 042 */
				o_sf = PMEM_READ_Z( 043 ) ;	/* 043 */

				PMEM_WRITE_Z( 040, PMEM_READ_Z( 004 ) ) ;
				PMEM_WRITE_Z( 042, PMEM_READ_Z( 006 ) ) ;
				PMEM_WRITE_Z( 043, PMEM_READ_Z( 007 ) ) ;

				E_PUSH( o_sp ) ;
				E_PUSH( o_fp ) ;
				E_PUSH( o_sl ) ;
				E_PUSH( o_sf ) ;
				/*  when are MAP and stack violations checked?  */
				}

			if ( PMEM_READ(dct) & 0x8000 )
				{
				/*  mode B and D - push return block on stack  */

				E_PUSH( AC0 ) ;
				E_PUSH( AC1 ) ;
				E_PUSH( AC2 ) ;
				E_PUSH( AC3 ) ;
				E_PUSH( (S_word) ((PMEM_READ_Z(0) & 0x7FFF) | ((CARRY)? 0x8000 : 0x0000)) ) ;
				/*  AC3 does -NOT- get set to SP in this case  */
				/*  when does MAP violation get tested for?  */
				}

			/*  modes B - E common handling  */

			PC	= PMEM_READ(dct) & 0x7FFF ;
			pmask	= (S_word) PMEM_READ( ((dct+1) & 0x7FFF) ) ;
			pmask  |= (S_word) (device=(S_word)PMEM_READ_Z( 005 )) ;
			mask_out( pmask /* , TRUE */ ) ;
			E_PUSH( (S_word) device ) ;
			AC0 = PMEM_WRITE_Z( 5, (S_word) pmask ) ;
			AC2 = dct & 0x7FFF ;

			/*  turn interrupts on - but delay at least one instruction(!)	*/
			/*  (delay is undocumented DG "feature")			*/

			DEV_SET_INTR( INT_ION ) ;
			//### DEV_CLEAR_INTR( INT_NO_ION_PENDING )
			DEV_CLR_INTR( INT_NO_ION_PENDING ) ;
			//### ion_defer = INT_NO_ION_PENDING ;
			DEV_UPDATE_INTR ;
				
			/*  stack fault?  */

			if ( (S_word) PMEM_READ_Z(040) > (S_word) PMEM_READ_Z(042) )
				{
				/*  yes - do we need to turn off or defer 
				 *  interrupts and handle the stack fault?
				 */

				PMEM_WRITE_Z( 040, ((S_word) (PMEM_READ_Z( 040 ) & 0x7FFF)) ) ;
				PMEM_WRITE_Z( 042, ((S_word) (PMEM_READ_Z( 042 ) | 0x8000)) ) ;

				E_PUSH( AC0 ) ;
				E_PUSH( AC1 ) ;
				E_PUSH( AC2 ) ;
				E_PUSH( AC3 ) ;
				E_PUSH( (S_word) ((PC & 0x7FFF) | ((CARRY)? 0x8000 : 0x0000)) ) ;

				/*  AC3 does -NOT- get set to SP in this case  */

				PC = PMEM_READ_Z( 043 ) ;
				if ( INDIRECT_BIT(PC) )
					{ PC = indirect( PC, 1, 1, AMASK ) ; }
				}
			/*  return - 'PC' already updated  */
			PC &= 0x7FFF ;
			}	/*  end of 'vct'  */

		NEXT
		/*  end of Eclipse code */

		continue ;

		/*------------------------------------------------------*/

		/*$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$*/
		/*		end of ECLIPSE1.C code			*/
		/*$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$*/

#endif	// TARGET_ECLIPSE

		}	/* end of instruction execution loop */

	/* simulation halted */

	saved_PC    = PC ;
	pcq_r->qptr = pcq_p ;              		/* update pc q ptr */

	/*
	** if ((reason == OS_SVC) && (CPU in OS [RDOS] mode))
	**	{
	**	reason = nova_os() or rdos_svc() ;
	**	if (reason == SCPE_OK)
	**		{ goto next_instruction ; }
	**	}
	*/
	return ( reason ) ;
	}


//%%% mask_out and inta go to separate I/O module "someday"...

	/* New priority mask out */

	/* (optimize this MSKO / INTA code in "next rev") */

void mask_out (int32 newmask)
	{
	int32 i;

	dev_masked = 0;
	for (i = DEV_LOW; i <= DEV_HIGH; i++)
	    if (newmask & dev_table[i].pi)
		{ dev_masked = dev_masked | dev_table[i].mask ; }
	DIO_MSKO( newmask ) ;	/*  do it in hardware if supported	*/
	lastMSKO = newmask ;
	DEV_UPDATE_INTR ;
	}


	/* interrupt acknowledge */

	/* (optimize this MSKO / INTA code in "next rev") */

int32 inta( void )
	{
	int32	iodata ;
	int32	i ;

        DEV_UPDATE_INTR ;
	iodata = (dev_intr & INT_DEV) & (-(dev_intr & INT_DEV)) ;
	//### (need to check for device can't interrupt us flag!!!) - optimize this "search" later, eh?
        for (i = DEV_LOW; i <= DEV_HIGH; i++)
	    if (iodata & dev_table[i].mask)
		{ return ( lastINTA = i ) ; }
	if ((i=DIO_INTA) == -1)
		{ i = IObus ; }
	return ( lastINTA = i ) ;
	}


	/*------------------------------------------------------*/
	/*			cpu_reset			*/
	/*------------------------------------------------------*/

static t_stat cpu_reset (DEVICE * devp)
	{
	if (cpu_name == NULL)
		{
		nova_init() ;		// one-time init of system
		cpu_set_model (NULL, DEFAULT_CPU, NULL, NULL) ;
		}
	/*
	** if model changed
	** if MAP changed
	** if FPU changed
	** if <anything else> changed
	*/
	if (4 > sizeof(MEMSIZE))
		{ return ( SCPE_IERR ) ; }		/* pmem_size size error */

	if (DIO_INIT(NULL) < 0)				/*$$$ special DIO code  */
		{ return ( SCPE_IERR ) ; }
	DIO_IORST ;

	/*### map_reset() ; in here or let map code handle it? */
	if (CPU_IS_ANY_ECLIPSE)
		{
		/* Eclipse does not use separate device as FPU,	*/
		/* so must reset him as a part of the CPU	*/
		fpu3_reset() ;		/* (use Nova routine for consistency) */
		}
	dev_done	= 0 ;				/* device done flags */
	dev_busy	= 0 ;				/* device busy flags */
	dev_noint	= 0 ;				/* device does not cause interrupts */
	dev_masked	= 0 ;				/* int disable flags */
	dev_intr	= 0 ;				/* interrupt requests */
	pimask		= 0 ;				/* no interrupts are masked */
	pwr_low		= 0 ;				/* no power fail */
//%%% !!! do not change AMASK here due to SimH quirks !!!
//%%%	AMASK		= 077777 ; 			/* 32KW mode */
	pcq_r		= find_reg ("PCQ", NULL, devp);
	if (! pcq_r)
		{ return ( SCPE_IERR ) ; }
	pcq_r->qptr	= 0;
	sim_brk_types	= SWMASK ('E') | SWMASK('I') ;	/* all breakpoint types supported */
	sim_brk_dflt	= SWMASK ('E') ;		/* default breakpoint type */

	return ( SCPE_OK ) ;
	}


	/*------------------------------------------------------*/
	/*			  cpu_ex			*/
	/*------------------------------------------------------*/

static t_stat cpu_ex (t_value * vptr, t_addr addr, UNIT * uptr, int32 sw)
	{
	if (addr >= MEMSIZE)
		{ return ( SCPE_NXM ) ; }
	if (vptr != NULL)
//###		{ *vptr = PHY_PMEM_READ( addr ) & DMASK ; }
		{ *vptr = PHYS_READ( addr ) & DMASK ; }
	return ( SCPE_OK ) ;
	}


	/*------------------------------------------------------*/
	/*			  cpu_dep			*/
	/*------------------------------------------------------*/

static t_stat cpu_dep (t_value val, t_addr addr, UNIT * uptr, int32 sw)
	{
	if (addr >= MEMSIZE)
		{ return ( SCPE_NXM ) ; }
//###	PHY_PMEM_WRITE( addr, val & DMASK ) ;
	PHYS_WRITE( addr, val & DMASK ) ;
	return ( SCPE_OK ) ;
	}


	/*------------------------------------------------------*/
	/*			 cpu_boot			*/
	/*------------------------------------------------------*/

static	t_stat	cpu_boot (int32 unitno, DEVICE * devp)
	{
	return ( boot_device( devp, ((SR & 0100077) /* device code */) /* SR should be properly set! */) ) ;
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
		**  {0..9}+ [ ['K'|'k' ['W'|'w'|'B'|'b] ] ]
		**          [ ['M'|'m' ['W'|'w'|'B'|'b] ] ]
		**
		** return:	 0 ... 512 MW
		**		-1 = conversion, out-of-range, or format error
		**		K, KW, KB or M, MW or MB suffix recognized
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
		//%%%		d = d * 1024 ;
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
		//###		d = d * (1024 * 1024) ;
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
	int	i ;

	/* Assume 'val' is total words of main memory (in 1 KW) */

	if (cptr != NULL)
		{ val = sizeit( (char *) cptr ) ; }

	if ((val < 0) || (val > mem_max /* MAXMEMSIZE */))
		{ return ( SCPE_ARG ) ; }

	if (NULL != mem)
		{ free( mem ) ; }

	MEMSIZE = val * 1024 ;		/* Note: size is in 1 KWs */

	// MEMSIZE is # words

//### for next optimized release from Wild Hare
//###	mem = (S_word *) malloc( (size_t) ((size + 2) * 2048 /* dummy read & write 1KW page */ ) ) ;
//###	(^^^ assume 1KW memory increments specified?)

	mem = (S_word *) malloc( (size_t) (MEMSIZE * 2) ) ;
	if (NULL == mem)
		{	/* Oops - no memory */
		MEMSIZE  = 0 ; 
		mem_size = 0 ;
		return ( SCPE_MEM ) ;
		}

	mem_size = MEMSIZE ;
	for (i = 0 ; i < mem_size ; i++)
		{  mem[ i ] = (S_word) (mem_none) ; }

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
	if ( fp )
	  if (val & cpu_options)
	    if ( cp )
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



		/*--------------------------------------*/
		/*	       cpu_update_fpu		*/
		/*--------------------------------------*/

	static t_stat cpu_update_fpu (int32 model, int32 options)
		{
		t_stat		r ;
		CPU_TAB_ENTRY *	tp ;

		/* translate from our CPU type to FPU subsystem CPU type
		** (to verify: coordinate 'o_fpu_cpu' with 'nova_fpu' module for firmware/hardware #s)
		*/
		
		r  = SCPE_ARG ;
		tp = get_model_entry (model) ;
		if (tp != NULL )
			{
#ifdef	TARGET_NOVA
			/* Nova FPUs are considered devices... */

			r  = set_dev_enbdis (&fpu74_dev, &fpu_unit, (options & OPT_FPU), NULL ) ;
			r |= set_dev_enbdis (&fpu75_dev, &fpu_unit, (options & OPT_FPU), NULL ) ;
			r |= set_dev_enbdis (&fpu76_dev, &fpu_unit, (options & OPT_FPU), NULL ) ;
#endif	// TARGET_NOVA

#ifdef	TARGET_ECLIPSE
			/* Eclipses and MVs do not have 'separate' FPU devices (FPU is in microcode) */

			r = SCPE_OK ;
#endif	// TARGET_ECLIPSE

			fpu_model = tp->o_fpu_model ;
			fpu_cpu	  = tp->o_fpu_cpu ;
			if (options & OPT_FPU)
				{ fpu_init() ; }	/* (if FPU is set or cleared) */
			}
		return ( r ) ;
		}


		/*--------------------------------------*/
		/*	       cpu_update_map		*/
		/*--------------------------------------*/

	static t_stat cpu_update_map (int32 model)
		{
		t_stat		r ;
		CPU_TAB_ENTRY *	tp ;

		r  = SCPE_ARG ;
		tp = get_model_entry (model) ;
		if (tp != NULL )
			{
			MAP_SET_PMAX( tp->o_pmax ) ;
			MAP_SET_DMAX( tp->o_dmax ) ;
			MAP_SET_PNUM( 0 ) ;
			MAP_SET_DNUM( 0 ) ;
#ifdef	TARGET_NOVA
			{
			uint32		m, p ;

			r  = set_dev_enbdis (&map02_dev, &map02_unit, (HAS_MAP), NULL ) ;
			for (m = 0 ; m < 10 ; ++m)
			    for (p = 0 ; p < 64 ; ++p)
				{ MAP_SET_PAGE( m, p, (p % tp->o_logsize) ) ; }
			}
#endif	// TARGET_NOVA

#ifdef	TARGET_ECLIPSE
			/* Eclipses have only single MAP device code */

			r = SCPE_OK;
#endif	// TARGET_ECLIPSE
			r |= set_dev_enbdis (&map03_dev, &map03_unit, (HAS_MAP && (CPU_IS_NOVA_3_OR_4 | CPU_IS_ANY_ECLIPSE)), NULL ) ;
			}
		return ( r ) ;
		}



typedef struct
	{
	int32		od_model ;
	int32		od_opt ;
	DEVICE *	od_dev ;
	}  CPU_OPT_DEV_ENTRY ;


	CPU_OPT_DEV_ENTRY cpu_opt_dev_tab[] =
		{

		// Nova PARITY
		// Eclipse ECC
		// Eclipse PARITY
		// Eclipse PWR SUPPLY
		// integral PIT in some Eclipse systems
		// (PIT is internal to S/20, S/120, Desktop Generation (microBird chip), (DG/500?), and S/250)

		{ 0, 0, NULL }

		} ;


		/*--------------------------------------*/
		/*	      cpu_set_opt_devs		*/
		/*--------------------------------------*/

	static int32 cpu_set_opt_devs( int32 our_model, int32 our_opts )
		{
		CPU_OPT_DEV_ENTRY *	codep ;
		int32			t ;

		/*
		** enable devices associated with our default supported CPU option devices,
		** (disable devices that are not associated with this default CPU model)
		** User may override this with commands after initial default setup.
		**
		** disable all CPU-specific features that use device codes
		** then enable the one(s) for this specific machine
		**
		*/
		t = SCPE_OK ;
		for ( codep = cpu_opt_dev_tab ; (t == SCPE_OK) && (codep->od_model != 0) ; ++codep )
			{
			if (codep->od_model == 0)
				{ t = set_dev_enbdis (codep->od_dev, NULL, 0 /* disable */, NULL ) ; }
			else if ( (our_model & codep->od_model) && (our_opts & codep->od_opt)  )
				{ t = set_dev_enbdis (codep->od_dev, NULL, 1 /* enable */, NULL ) ; }
			}
		return ( t ) ;
		}


typedef struct 
	{
	int32	opt_us ;
	int32	opt_not ;
	} Opt_item ;


static Opt_item opt_set_chk[] =
	{
	{ OPT_64K,	OPT_MAP },
	{ OPT_MAP,	OPT_64K },
	{ 0, 0, }
	} ;


		/*--------------------------------------*/
		/*	    cpu_option_set_check	*/
		/*--------------------------------------*/

	static t_stat cpu_option_set_check( int32 val )
		{
		Opt_item *	op ;

		for ( op = opt_set_chk ; op->opt_us != 0 ; ++op )
		   if (val & op->opt_us)
		      if (cpu_options & op->opt_not)
			{ return ( SCPE_ARG ) ;	}	/* conflict! */
		return ( SCPE_OK ) ;
		}


	/*------------------------------------------------------*/
	/*			cpu_set_opt			*/
	/*------------------------------------------------------*/

static t_stat cpu_set_opt (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
	{
	if (cptr)
		{ return ( SCPE_ARG ) ; }		/* huh - internal error? */
	if ((val & cpu_optmask) == 0)
		{ return ( SCPE_ARG ) ; }		/* illegal option for this CPU */
	if (cpu_options & val)
		{ return ( SCPE_OK ) ; }		/* retain current value */
	if (cpu_option_set_check(val))
		{ return ( SCPE_ARG ) ; }		/* conflicting options! */
	/* (do not change 'cpu_model' or 'cpu_optmask') */
	cpu_options	= cpu_options    | val ;
	cpu_unit.flags	= cpu_unit.flags | val ;
	cpu_update_fpu (cpu_model, val) ;		/* set up FPU */
	cpu_update_map (cpu_model) ;			/* set up MAP */
	cpu_set_opt_devs ( cpu_model, cpu_options ) ;	/* set up default CPU devices */
	return ( SCPE_OK ) ;
	}


	/*------------------------------------------------------*/
	/*			cpu_clr_opt			*/
	/*------------------------------------------------------*/

static t_stat cpu_clr_opt (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
	{
	if (cptr)
		{ return ( SCPE_ARG ) ; }		/* huh - internal error? */
	if (! (val & cpu_optmask))
		{ return ( SCPE_ARG ) ; }		/* illegal option for this CPU */
	if (! (cpu_options & val) )
		{ return ( SCPE_OK ) ; }		/* retain current value */
	/* (do not change 'cpu_model' or 'cpu_optmask') */
	cpu_options    = cpu_options    & (~val) ;
	cpu_unit.flags = cpu_unit.flags & (~val) ;
	cpu_update_fpu (cpu_model, val) ;		/* set up FPU */
	cpu_update_map (cpu_model) ;			/* set up MAP */
	cpu_set_opt_devs ( cpu_model, cpu_options ) ;	/* set up default CPU devices */
	return ( SCPE_OK ) ;
	}


	/*------------------------------------------------------*/
	/*			cpu_dsp_opt			*/
	/*------------------------------------------------------*/

static t_stat cpu_dsp_opt( FILE * fp, UNIT *uptr, int32 val, CONST void * desc)
	{
	char *	cp ;

	cp = (char *) desc ;
	if ( fp )
	  if (val & cpu_options)
	    if ( cp )
		{
		/* quirky SimH SCP interface - print our option plus space,
		** return SCPE_ARG rather than SCPE_OK so SCP does not do 
		** wonky spacing for us
		*/
		fprintf( fp, ", %s", cp ) ;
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
**		if ( val == cpu_model )
**			{ return ( SCPE_OK ) ; }
*/
		cpu_name	= mtp->mstring ;
		cpu_model	= val ;
		cpu_optmask	= ctp->o_optmask ;
		cpu_options 	= ctp->o_optdflt ;
		cpu_unit.flags	= (cpu_unit.flags & ~(UNIT_OPTS_MASK)) | val | cpu_options ;
		sprintf( &v[0], "%d", ctp->o_dfltsize ) ;
		mem_max		= ctp->o_maxsize ;
		t		= cpu_set_size (&cpu_unit, 0, &v[0], NULL ) ;
		/*
		** new high-level config options are now in global variables
		** so set up the low-level details...
		*/
		AMASK 		= 077777 ;			/* even 64KW support defaults to initial 32KW mode */
		indx_top	= ctp->o_autotop ;
		fpu_model	= ctp->o_fpu_model ;		/* $$$ FPU model # - cheat for now */
		fpu_cpu		= ctp->o_fpu_cpu ;		/* (coordinate with FPU modules for firmware/hardware #s) */

		/* set up all default options */

		cpu_update_fpu (cpu_model, cpu_options) ;	/* set up FPU */
		cpu_update_map (cpu_model) ;			/* set up MAP */
		cpu_set_opt_devs ( cpu_model, cpu_options ) ;	/* set up default CPU devices */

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



/*
Need to add:
	set UNIMP
	set CPUID
	set FPUID
	set INDMAX
*/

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


	/*------------------------------------------------------*/
	/*			  hist_save			*/
	/*------------------------------------------------------*/

static int hist_save( int32 pc, int32 our_ir )
	{
	Hist_entry *    hist_ptr ;

	if ((hist) && (hist_cnt))
		{
		hist_p = (hist_p + 1) ;        /* next entry  */
		if (hist_p >= hist_cnt)
			{ hist_p = 0 ; 	}
		hist_ptr = &hist[ hist_p ] ;
	
		/*  (machine-specific stuff)  */
	
		hist_ptr->pc		= pc ;
		hist_ptr->ir		= (uint16) our_ir ;
		hist_ptr->ac0		= (uint16) AC[ 0 ] ;
		hist_ptr->ac1		= (uint16) AC[ 1 ] ;
		hist_ptr->ac2		= (uint16) AC[ 2 ] ;
		hist_ptr->ac3		= (uint16) AC[ 3 ] ;
		hist_ptr->carry		= (uint16) (CARRY >> 16) ;
		hist_ptr->fp		= (uint16) FP ;
		hist_ptr->sp		= (uint16) SP ;
		// SL: stack limit
		hist_ptr->devBusy	= dev_busy ;
		hist_ptr->devDone	= dev_done ;
		hist_ptr->devNoint	= dev_noint ;
		hist_ptr->devDisable	= dev_masked ;
		hist_ptr->devIntr	= dev_intr ;
		hist_ptr->mstatus	= map_status ;
		hist_ptr->mpnum		= map_pnum ;
		hist_ptr->mdnum		= map_dnum ;
		hist_ptr->mpending	= map_pending ;
		hist_ptr->mnewstat	= map_new_status ;
		/*  how 'bout state and AMASK?  */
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
	int32   i, lnt ;
	t_stat  r ;
	
	if (cptr == NULL)
		{
		for (i = 0 ; i < hist_cnt ; ++i )
			{
			hist[i].pc = 0 ;
			hist[i].ir = HIST_IR_INVALID ;
			}
		hist_p = 0 ;
		return ( SCPE_OK ) ;
		}
	lnt = (int32) get_uint(cptr, 10, HIST_MAX, &r) ;
	if ((r != SCPE_OK) || (lnt && (lnt < HIST_MIN)))
		{ return ( SCPE_ARG ) ; }
	hist_p = 0;
	if (hist_cnt)
		{
		free( hist ) ;
		hist_cnt = 0 ;
		hist = NULL ;
		}
	if (lnt)
		{
		hist = (Hist_entry *) calloc( lnt, sizeof(Hist_entry) ) ;
		if (hist == NULL)
			{ return ( SCPE_MEM ) ; }
		hist_cnt = lnt ;
		}
	return ( SCPE_OK ) ;
	}


	/*------------------------------------------------------*/
	/*			hist_fprintf			*/
	/*------------------------------------------------------*/

int hist_fprintf( FILE * fp, int itemNum, Hist_entry * hptr )
	{
	static char mapletter[ 8 ] = { ' ', 'A', 'B', 'C', 'D', '?', '?', '?' } ;
	
	if (hptr)
		{
		if ((itemNum == 0) && (hist_cnt != 1))
			{ fprintf( fp, "\n\n" ) ; }
		fprintf( fp, " %08x  %08x  %08x %3d  %2d %2d   %c %06o / %06o    %06o  %06o  %06o  %06o  %o    ",
			(hptr->devIntr),
			(hptr->mstatus),
			//### ((hptr->mnewstat) == -1) ? 0 : (hptr->mnewstat),
			(hptr->mnewstat),
			(hptr->mpending),
			(hptr->mpnum), (hptr->mdnum),
			mapletter[ (hptr->mpnum & 07) ],
			(hptr->pc          ),	//*** may be 64KW
			(hptr->ir  & 0xFFFF),
			(hptr->ac0 & 0xFFFF),
			(hptr->ac1 & 0xFFFF),
			(hptr->ac2 & 0xFFFF),
			(hptr->ac3 & 0xFFFF),
			((hptr->carry) ? 1 : 0)
			) ;
		if (CPU_IS_NOVA_3_OR_4) // or Eclipse or MV
			{ fprintf( fp, "%06o  %06o    ", SP, FP ) ; }
		
		sim_eval[0] = (hptr->ir & 0xFFFF) ;
		if ( (fprint_sym(fp, (hptr->pc & AMASK), sim_eval, &cpu_unit, SWMASK ('M'))) > 0 )
			{ fprintf( fp, "(undefined) %04o", (hptr->ir & 0xFFFF) ) ; }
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
		hptr = &hist[ (++di) % hist_cnt] ;		/* entry pointer   */
		if (hptr->ir != HIST_IR_INVALID)		/* valid entry?    */
			{ hist_fprintf( st, k, hptr ) ; }	/* end else instruction */
		}						/* end for */
	return ( SCPE_OK ) ;
	}
	


/* Bootstrap routine for all DG Nova and Eclipse CPU (later than SuperNova)
** standard Data General 32.-word bootstrap PROM contents starting at location 0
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
			**	<default>	load standard DG hardware bootstrap code
			**	-D		add special DCC paper tape reader code
			**	-N		No autostart (stop SimH after loading boot code into memory)
			**	-C		if not -D [DCC], then if not -C [DG Compatibility mode],
			**			then use NIOS <dev> and JMP <.> instruction for DCH device
			**			to eliminate problem with DG APL code timing crock
			**			(DG APL code assumes at least 2 instructions executed before
			**			 any data is loaded from the device)
			**
			**  Warning:	DCC special boot code assumes CARRY and AC3 is cleared!!!
			**
			**  Note:	modifies global CPU Switch Register [SR]
                        **              PC
                        **              memory locations 000 - 037
                        **              AC3 if DCC bootstrap specified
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
				CARRY = 0 ;
				}
			else if ((! (sim_switches & SWMASK('C'))) && (switches & 0x8000 /* DCH device */))
				{
				// DG APL and DCH device and not compatibility mode
				PHYS_WRITE( 000376, 060100 | (switches & 077) ) ;
				PHYS_WRITE( 000377, 000377 ) ;
				saved_PC = 000376 ;
				AC0	 = (SR & 077) << 1 ;
				}
			SR = switches ;
			if (sim_switches & SWMASK('N'))
				{ return ( SCPE_STOP ) ; }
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
		/* (assume 'pio_dch' is either 0 or 0100000) */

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



	/* Q & D DCH map transfer surrogate handler for common Nova/Eclipse and MV devices */

static	int32	io_orig_dmap	= 0 ;

	/*==============================================================*/
	/*			  io_set_user_dmap			*/
	/*==============================================================*/

void io_set_user_dmap( int32 new_map )
	{
	io_orig_dmap = MAP_GET_DNUM ;		/*  save current DCH map  */
	MAP_SET_DNUM( (MAP_DMAP_ENABLED? ((new_map & 0x8000)? 2 : 1) : 0) ) ;	/*  0 = unmapped, 1 = A, 2 = B	*/
	}


	/*==============================================================*/
	/*			 io_reset_user_dmap			*/
	/*==============================================================*/

void io_reset_user_dmap( void )
	{
	MAP_SET_DNUM( io_orig_dmap ) ;
	}


/************************************************************************/
/*                           end of NOVA_CPU.C                          */
/************************************************************************/
