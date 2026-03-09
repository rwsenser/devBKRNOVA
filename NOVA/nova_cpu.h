/************************************************************************/
/*                                                                      */
/*                           N O V A _ C P U . H                        */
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
   The register state for the NOVA CPU is:

   AC[0:3]<0:15>        general registers
   C                    carry flag
   PC<0:14>             program counter


enh	- added IObus value

*/

#ifdef	TARGET_MV

#include <mv_cpu.h>

#else

#ifndef _NOVA_CPU_H_

#define _NOVA_CPU_H_


//%%% also used by CIS [and RDOS] modules
//%%%
#define	AC0	AC[0]
#define	AC1	AC[1]
#define	AC2	AC[2]
#define	AC3	AC[3]


//%%%
#define PCQ_SIZE        	64                              /* must be 2**n */
#define PCQ_MASK        	(PCQ_SIZE - 1)
#define PCQ_ENTRY		pcq[pcq_p = (pcq_p - 1) & PCQ_MASK] = (uint16) PC


// (may also be used by RDOS module)

#define INCREMENT_PC    { PC = (PC + 1) & AMASK ; }	/* increment PC */
#define DECREMENT_PC    { PC = (PC - 1) & AMASK ; }	/* decrement PC */


// (used by CIS code)

#define	PMEM_XCREMENT( x, op )	(S_word) (PMEM_WRITE( (x), ((PMEM_READ( (x) )) op 1) ))


// (used by CIS code)

#define	PMEM_READ_Z( x )	PMEM_READ( (x) )		/* (for future optimizations) */
#define	PMEM_WRITE_Z( x, d )	PMEM_WRITE( (x), (d) )

#define	E_SET_SP( x )		PMEM_WRITE_Z( 040, (x) )
#define	E_GET_SP		PMEM_READ_Z( 040 )
#define	E_SET_FP( x )		PMEM_WRITE_Z( 041, (x) )
#define	E_GET_FP		PMEM_READ_Z( 041 )
#define	E_SET_SL( x )		PMEM_WRITE_Z( 042, (x) )
#define	E_GET_SL		PMEM_READ_Z( 042 )

// (E_PUSH used by CIS routines)

#define	E_PUSH( x )		{ register int t ;		\
				t = (E_GET_SP + 1) & 0xFFFF ;	\
				E_SET_SP( t ) ;			\
				PMEM_WRITE( t , (x) ) ;		\
				}

#define	E_POP( x )		{ register int t ;		\
				t =  E_GET_SP ;			\
				x = PMEM_READ( t ) & 0xFFFF ;	\
				E_SET_SP( ((t - 1) & 0xFFFF) ) ;\
				}

#define AUTO_TOP        037                             /* top of autoindex    */
#define AUTO_DEC        030                             /* start autodecrement */
#define AUTO_INC        020                             /* start autoincrement */


//%%% used by nova_sys.c

/* ALU Instruction m */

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

//%%%
/* Architectural constants */

// Nova/Eclipse here

#define SIGN            0100000                         /* global 16-bit sign (Nova/Eclipse)      */
#define DMASK           0177777                         /* global 16-bit data mask (Nova/Eclipse) */
							/* (used by cpu and I/O modules           */

extern	UNIT 	cpu_unit ;

#define MEMSIZE         (cpu_unit.capac)                /* current memory size */
							/* (WARNING: must be at least 32-bit value) */
							/*$$$ optimize to separate scalar variable $$$*/


	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/

#undef	GBL_DEF
#undef	GBL_INIT

#ifdef	_NOVA_CPU_C_

#define	GBL_DEF				/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _NOVA_CPU_C_  */


C_NAME_BEGIN

	/*==============================================================*/
	/*                     NOVA_CPU global variables                */
	/*==============================================================*/

							/*  Memory system  */

GBL_DEF	uint16 *mem		GBL_INIT( NULL ) ;	// memory array pointer
GBL_DEF	uint32	mem_size	GBL_INIT( 0 ) ;		// current memory size [may also be max logical size]
GBL_DEF	uint32	mem_max		GBL_INIT( 32 ) ;	// max memory size for this CPU
GBL_DEF	uint16	mem_none	GBL_INIT( 0 ) ;		// 0x0000  [Nova 1200, Nova 800, Nova 2, Nova 3, Nova 4, most Eclipses]
							// 0xFFFF  [original Nova, microNova, microEclipse]


							/*  CPU  */

GBL_DEF	uint32	AC[4] ;					/* accumulators */
GBL_DEF	uint32	CARRY		GBL_INIT( 0 ) ;		/* carry flag */
GBL_DEF	uint32	PC ;					/* current program counter (for possible MAP use) */
GBL_DEF	uint32	saved_PC	GBL_INIT( 0 ) ;		/* program counter */
GBL_DEF	uint32	SP		GBL_INIT( 0 ) ;		/* stack pointer (N3, N4) */
GBL_DEF	uint32	FP		GBL_INIT( 0 ) ;		/* frame pointer (N3, N4)  */
GBL_DEF	uint32	SR		GBL_INIT( 0 ) ;		/* switch register */

GBL_DEF	uint32	indx_top	GBL_INIT( 037 ) ;	//### AUTO_TOP ; /* Novas, most Eclipses: 037; microEclipses: 0 [no autoindex support] */
							//### MVs - ?
GBL_DEF	uint32	AMASK		GBL_INIT( 077777 ) ;	/* current memory address mask	*/
							/* (077777 for 32KW, 0177777 for 64KW mode) */
							// MV = 2^x - 1


							/*  I/O system  */

GBL_DEF	uint32	dev_busy	GBL_INIT( 0 ) ;		/* device busy */
GBL_DEF	uint32	dev_done	GBL_INIT( 0 ) ;		/* device done */
GBL_DEF	uint32	dev_noint	GBL_INIT( 0 ) ;		/* device does not cause interrupts */
GBL_DEF	uint32	dev_masked	GBL_INIT( 0 ) ;		/* device interrupts masked out */
GBL_DEF	uint32	dev_intr	GBL_INIT( 0 ) ;		/* device interrupt request */
							/* (MV has a few additional things) */

GBL_DEF	uint32	pimask		GBL_INIT( 0 ) ;		/* DG priority int mask (16 bits) */
GBL_DEF	uint32	pwr_low 	GBL_INIT( 0 ) ;		/* power fail flag */

GBL_DEF	NDEV	dev_table[64] ;				/* I/O device dispatch table */
GBL_DEF	uint32	IObus		GBL_INIT( 0 ) ;		/* I/O bus value (for unsupported DIA/DIB/DIC) */

GBL_DEF	uint32	lastMSKO	GBL_INIT( 0 ) ;		/* last MSKO value sent */
GBL_DEF	uint32	lastINTA	GBL_INIT( 0 ) ;		/* last INTA value received */


							/* control/monitoring */

GBL_DEF	uint32	ind_max 	GBL_INIT( 65536 ) ;	/* indirect memory reference nest limit */

GBL_DEF	uint64	totalInsts	GBL_INIT( 0 ) ; 	/* total number of instructions executed */
							/* [used by 'nova_cpu.c' and 'nova_rtc.c'] */


	/*==============================================================*/
	/*                    NOVA_CPU global prototypes                */
	/*==============================================================*/

extern	t_stat	set_dev_enbdis	(DEVICE *dptr, UNIT *uptr, int32 flag, CONST char *cptr) ;

//### GBL_DEF	int32	indirect	( uint32 addr, uint32 chkmap, uint32 chkindx, uint32 addrmsk ) ;


	/*  Q & D common external prototypes */

GBL_DEF	S_word	phys_rd		( L_word addr ) ;
GBL_DEF	S_word	phys_wr		( L_word addr, S_word datum ) ;

GBL_DEF	S_word	pmem_rd		( S_word addr ) ;
GBL_DEF	S_word	pmem_wr		( S_word addr, S_word datum ) ;
GBL_DEF	S_word	dmem_rd		( int dnum, S_word addr ) ;
GBL_DEF	S_word	dmem_wr		( int dnum, S_word addr, S_word datum ) ;

GBL_DEF	int	pmem_rd_valid	( S_word addr ) ;
GBL_DEF	int	pmem_wr_valid	( S_word addr ) ;
GBL_DEF	int	dmem_rd_valid	( int dnum, S_word addr ) ;
GBL_DEF	int	dmem_wr_valid	( int dnum, S_word addr ) ;

GBL_DEF	unsigned char get_byte	( int bp ) ;
GBL_DEF	unsigned char put_byte	( int bp, int datum ) ;


GBL_DEF	t_stat	cpu_boot_pio	( int32 unitno, DEVICE * devp ) ;
GBL_DEF	t_stat	cpu_boot_dch	( int32 unitno, DEVICE * devp ) ;


	/*  I/O trace subsystem  */

GBL_DEF	char	dmap_char	( void ) ;
GBL_DEF	char	pmap_char	( void ) ;

GBL_DEF	void	trc_io_pre	( FILE * fp, L_word pulse, L_word code, L_word AC ) ;
GBL_DEF	void	trc_io_post	( FILE * fp, L_word result ) ;

GBL_DEF	void	nova_init	( void ) ;		/* One time initialization called from 'cpu_reset()' */

C_NAME_END

#endif	// _NOVA_CPU_H_

#endif	// if not MV


/************************************************************************/
/*                            end of NOVA_CPU.H                         */
/************************************************************************/
