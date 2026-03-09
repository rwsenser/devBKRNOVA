/************************************************************************/
/*                                                                      */
/*                           N O V A _ M T A . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2024, Wild Hare Computer Systems, Inc.,           */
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

/* nova_mta.c: NOVA magnetic tape simulator

	Data General magnetic tape models 4030, 6020, 6026, 6125, 6231, 4307 and 6300


release

chg	- Trace options enhanced: trace all (1) or only non-SKP instructions (2) added,
	  function (4), and read/write (8).
fix	- trace function name correctly adjusted for extended commands (i.e. 6026)
fix	- AOS/VS II main MTA driver [not any initializer/initialization code] uses undocumented
	 'mta_ma' incrementing feature for forward/reverse commands.  <aarrrgggg!>

chg	default initial device.
fix	- rewind command now unconditionally calls tape_rewind() for specified
	  unit at time of STRT pulse rather than after possible rewind delay;
	  compensates for DTOS/AOS tape utilities immediately issuing IORST after DOAS
	  command with resulting bad tape container file position.
enh	- minimal instruction trace function added.
enh	- default I/O status register value ['RESULT'] added for debug/trace/break.
enh	- DCH B mask register value ['DCHB'] added.
int	- word count 'adjustment' register ['WCADJ'] added but not yet used (for DG some diagnostics).
enh	- special sequential [flat] file read/write support added

2024-Mar-20

int	- new common 'cpu_boot_dch()' used for booting.
enh	- added unit swap data bytes
int	- notes regarding Bytronix 435 QIC-02 controller support
chg	- mta_boot() now takes device code from table.
chg	- DEV_DG_REG_DEF used for common DG register def.
chg	- DEV_DIB_DEF used for DIB def.

DCHB
DCH memory access through macros
DEV_xxx macros used for BUSY/DONE/INTR

   13-Mar-17    RMS     Annotated fall through in switch
   04-Jul-07    BKR     fixed boot code to properly boot self-boot tapes;
                        boot routine now uses standard DG APL boot code;
                        device name changed to DG's MTA from DEC's MT.
   16-Aug-05    RMS     Fixed C++ declaration and cast problems
   18-Mar-05    RMS     Added attached test to detach routine
   22-Nov-03    CEO     DIB returns # records skipped after space fwd
   22-Nov-03    CEO     Removed cancel of tape events in IORST
   25-Apr-03    RMS     Revised for extended file support
   28-Mar-03    RMS     Added multiformat support
   28-Feb-03    RMS     Revised for magtape library
   30-Oct-02    RMS     Fixed BOT handling, added error record handling
   08-Oct-02    RMS     Added DIB
   30-Sep-02    RMS     Revamped error handling
   28-Aug-02    RMS     Added end of medium support
   30-May-02    RMS     Widened POS to 32b
   22-Apr-02    RMS     Added maximum record length test
   06-Jan-02    RMS     Revised enable/disable support
   30-Nov-01    RMS     Added read only unit, extended SET/SHOW support
   24-Nov-01    RMS     Changed POS, USTAT, FLG to an array
   26-Apr-01    RMS     Added device enable/disable support
   18-Apr-01    RMS     Changed to rewind tape before boot
   10-Dec-00    RMS     Added Eclipse support (Charles Owen)
   15-Oct-00    RMS     Editorial changes
   11-Nov-98    CEO     Removed clear of mta_ma on iopC 
   04-Oct-98    RMS     V2.4 magtape format
   18-Jan-97    RMS     V2.3 magtape format
   29-Jun-96    RMS     Added unit enable/disable support

   Magnetic tapes are represented as a series of variable records
   of the form:

        32b byte count                  byte count is little endian
        byte 0
        byte 1
        :
        byte n-2
        byte n-1
        32b byte count

   If the byte count is odd, the record is padded with an extra byte
   of junk.  File marks are represented by a byte count of 0 and are
   not duplicated; end of tape by end of file.
*/


/*
** Bytronix ESDI Disc/QIC-02 Tape Controller
** 
**	device code:  042
**	Mask bit:     B12
**
** Change  default MTA support to 435 QIC-02 controller
** 
**	enable  MTA
**	deposit MTA  devnum  042
**	deposit MTA  DEVMSK  010
**	disable MTA
**	enable  MTA
**


To do:
	. fix mta_vlock() for sequential mode
	. SHOW block (record) size on sequential file unit display
	. fix controller/unit model/attribute setup
	. clean up debug/trace
	. integrate SimH debug/trace into WH debug/trace
	. STOPIOE or BREAKIO or ... ? 
	. implement table-driven setup
	. Mapped system support [macros]
	. DCHB bit
	. DG bit macros for status bits DG_BIT0
	. 64 KW support
	. integrate Wild Hare code for different DG tape drives
	. AOS boot handling
	. 'new' standard device driver structure
	. fix DG rewind/ready + new operation request support
	. BMC support
	. return correct CPU-dependent I/O bus non-data value
	. container file offset
	. container file record byte skip count
	. older 4030/6020 do not have 2nd status word(?)
	. verify quirks of each MTA model


Divergence
	. # units varies in DG-land, we assume 8
	. 4030 maintenance mode not supported
	. BMC not supported
	. timing-dependencies not emulated
	. 

*/



/*$$$

	Data General 1/2", 9-track MTA models

		4030	L, M	---
		6020	M	---
		6026	M, H	Dual Mode
		6125	H	Slingshot
		6231		Oasis
		4307		Anchovy
		6299		Albacore
		6300		Albacore


    DOA:  Specify Command and Unit

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           :
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   -   -   -   -   -   -   - |PSL|  command  |    unit   |	4030, 6020
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| CI| -   -   -   -   -   -   - |HIC| - |  command  |    unit   |	6026 format 3
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   -   -   - | EP| DE| DA| 0 | - | 0   1   0 | -   -   - |	     format 1
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   -   -   -   -   - | PE| 1 | - | 0   1   0 |    unit   |	     format 2
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   -   -   -   -   -   -   -   - |  command  | -   -   - |	6125
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0   0   0   0   0   0   0   0   0   0 |  command  | 0   0   0 |	6231
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| - | BMC address bits  | DM|GCR| HI| DM|  command  | 0 | unit  |	4307, 6299, 6300
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DIA:  Read Status Register

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           :
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|ERR| DL|REW|ILL| HI|PAR|EOT|EOF|BOT|9TR|BAD|CLK|CHR|WRT|ODD|RDY|	4030, 6020 (, 6026?)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|ERR| DL|REW|ILL| 1 | DE|EOT|EOF|BOT| 1 |BAD| 0 | 0 |WRT|ODD|RDY|	6125, 6231
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|ERR| DL|REW|ILL|630|PAR|EOT|EOF|BOT|GTC|BAD|MDL| 0 |WRT|ODD|RDY|	4307, 6299, 6300
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DOB:  Specify Memory Address

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           :
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|MNT|                        memory address			|	4030, 6020
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|???|                        memory address			|	6026
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|RES|                        memory address			|	6125, 6231
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|MAP|                        memory address			|	(6299,?) 6300
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DIB:  Read Memory Address Register
	
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           :
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 |                        memory address			|	4030, 6020
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| ? |                        memory address			|	6026
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|RES|                        memory address			|	6125
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|MAP|                        memory address			|	(6299,?) 6300
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DOC:  Load Word Counter

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           :
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   -   - |                 -word count                   |	4030/6020	(MTA)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   -   - |                 -word count                   |	6026		(MTB)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| - |                       -word count                         |	6125/6231/6311	(MTC)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|                         -word count                           |	4307/(6299,?) 6300 (MTD)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DIC:  Read Word Counter Register

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           :
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |	4030/6020 - no DIC support, returns all 0's (or I/O bus undriven value)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|ERR|RWT| FG| HD|BMC| DC| DF| 0 |WCO|BAD|NRZ| CE|STE| FP| FE| PE|	6026
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |	6125/6231/6311 - no DIC support, returns all 0's (or I/O bus undriven value)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|ERR|RWT| FG| HD|BMC| DC| DF| 0 |WCO|BAD|NRZ| CE|STE| FP| FE| PE|	(6299,?) 4307/6300
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


	630	Model 6300 drive indicator: 0 = 4307, 1 = 6300
	9TR	selected transport is set to read or write 9-track tape
	BAD	excessive signal loss, noisy gap, tape format error or runaway tape
	BOT	tape is at the load point
	CHR	used for maintenance (first char)
	CI	Clear Status Interrupt (clear status check interrupt flag)
	CLK	used for maintenance (send clock)
	DE	Data Error (Parity error or other non-correctable condition)
	DA	Disable Auto-Retry
	DE	Disable Erase on Retry
	DL	data late, data channel did not respond in time
	DM	Diagnostic Mode enable: 0 = execute normal commands, 1 = diagnostic commands
	DM	used in Diagnostic Mode only
	EOF	End Of File code detected on read (6020 - or spacing) or successfully
		written by write EOF command 
	EOT	End Of Tape marker detected
		(6020 - space reverse or rewind will set this bit to 0)
	EP	Enable Polling
	ERR	error, at least one of these bits is 1: 1, 3, 5, 6, 7, 8, 10, 14
	GCR	0 = GCR/6250 BPI, 1 = PE/1600BPI
	GTC	"9-track flag": always 1.  If 0, then this is not a GCR tape controller
	HI	transport at "high density" (800 BPI for 6020)
	HIC	commands for Models 6026, 4307, 6299, 6300 (HI bit + command bits):
	ILL	command can not be executed because of drive condition or
		command is reserved;
			transport not ready,
			space reverse command while tape at BOT;
			write, write EOF or erase command and tape write-protected
	MAP	map select: if applicable, 0 = DCH map A, 1 = DCH map B
	MDL	0 = controller jumpered for Model 4307; if 1, jumpered for Model 6300
	MNT	0 = no effect, 1 = 4030 - read CRC at end of record, 6020 - place controller in maintenance mode
	ODD	record just read contained an odd number of bytes;
		ignore bits 8-15 of the last word read
	PAR	parity error or other condition not correctable by controller
	PE	Phase Encoded mode: 0 = 800 BPI [NRZI], 1 = 1600 BPI [PE]
	PSL	parity select: 0 selects odd, 1 selects even parity
	RDY	transport is on-line and not performing a command
	RES	"reserved"
	REW	transport is rewinding to BOT
	WRT	no write enable ring on tape

	 ? 	DG doc says 6026 memory address is 16-bit value, but....?

	unit	tape drive number, 0 - 7 (controller/drive dependent)

	command	Model 6020, 6125 and 6231 commands:

			000  read		100  space reverse
			001  rewind		101  write
			010  <reserved>		110  write EOF
			011  space forward	111  erase

	HIC	commands for Models 6026, 4307, 6299, 6300 (HI bit + command bits):

			0x000  read		1x000  erase one (1) 3-inch section of tape
			0x001  rewind		1x001  rewind and unload tape drive, go off-line
			0x010  special format	1x010  No operation	
			0x011  space forward	1x011  <reserved>
			0x100  space reverse	1x100  <reserved>
			0x101  write		1x101  <reserved>
			0x110  write EOF	1x110  <reserved>
			0x111  erase		1x111  <reserved>


	Yes, Model 6125 ("screamer" drive [Slingshot]) supports only one (1) unit.

	Manuals say that 6020 and 6026 controller's word count can be
	-32768 words, or 65536 bytes for PE mode record reads, but AOS/VS[II]
	does not seem to like record sizes > 32768.


$$$*/



#define	_NOVA_MTA_C_

#include "nova_defs.h"
#include "nova_cpu.h"

#include "sim_tape.h"



//### #define	UNIT_SEQ	(1u << UNIT_V_SEQ)	/*       fixed-record-size sequential file */


#define	SWAP_BYTES( t )	{ if (uptr->flags & UNIT_SWAP) { t = (uint16) (((t >> 8) & 0x00FF) | ((t & 0x00FF) << 8)) ; } }

#define	SEQ_FILE(uptr)	(uptr->flags & UNIT_SEQ)	/* is this sequential file */


#define MTA_NUMDRV	8				/* # drives */
#define MTA_MAXLEN	(1u << 16)			/* max record length */
#define USTAT		u3				/* unit status */

#define	WRDMSK		(0xFFFF)			/* 16-bit word mask */

/* Command/unit */

#define CU_CI		0100000				/* clear interrupt */
#define CU_EP		0002000				/* poll enable */
#define CU_DE		0001000				/* disable erase */
#define CU_DA		0000400				/* disable autoretry */
#define CU_PE		0000400				/* PE mode */
#define CU_V_CMD	3				/* command */
#define CU_M_CMD	027
#define    CU_READ	  000
#define    CU_REWIND	  001
#define    CU_CMODE	  002
#define    CU_SPACEF	  003
#define    CU_SPACER	  004
#define    CU_WRITE	  005
#define    CU_WREOF	  006
#define    CU_ERASE	  007
#define    CU_READNS	  020
#define    CU_UNLOAD	  021
#define    CU_DMODE	  022
#define CU_V_UNIT	0				/* unit */
#define CU_M_UNIT	07
#define GET_CMD(x)	((((x) >> CU_V_CMD) | (((x) >> CU_V_CMD) & (S_word)(mta_cmd_hi))) & CU_M_CMD)
#define GET_UNIT(x)	(((x) >> CU_V_UNIT) & CU_M_UNIT)


/* Status 1 - stored in mta_sta<31:16> or (*) uptr->USTAT<31:16> */

#define STA_ERR1	(0100000u << 16)		/* error */
#define STA_DLT 	(0040000u << 16)		/* data late */
#define STA_REW 	(0020000u << 16)		/* *rewinding */
#define STA_ILL 	(0010000u << 16)		/* illegal */
#define STA_HDN 	(0004000u << 16)		/* high density */
#define STA_DAE 	(0002000u << 16)		/* data error */
#define STA_EOT 	(0001000u << 16)		/* *end of tape */
#define STA_EOF 	(0000400u << 16)		/* *end of file */
#define STA_BOT 	(0000200u << 16)		/* *start of tape */
#define STA_9TK 	(0000100u << 16)		/* nine track */
#define STA_BAT 	(0000040u << 16)		/* bad tape */
#define STA_CHG 	(0000010u << 16)		/* status change */
#define STA_WLK 	(0000004u << 16)		/* *write lock */
#define STA_ODD 	(0000002u << 16)		/* odd character */
#define STA_RDY 	(0000001u << 16)		/* *drive ready */

/* Status 2 - stored in mta_sta<15:0> or (*) uptr->USTAT<15:0> */

#define STA_ERR2	0100000				/* error */
#define STA_RWY		0040000				/* runaway tape */
#define STA_FGP		0020000				/* false gap */
#define STA_CDL		0004000				/* corrected dlt */
#define STA_V_UNIT	8				
#define STA_M_UNIT	07				/* unit */
#define STA_WCO		0000200				/* word count overflow */
#define STA_BDS		0000100				/* bad signal */
#define STA_OVS		0000040				/* overskew */
#define STA_CRC		0000020				/* check error */
#define STA_STE		0000010				/* single trk error */
#define STA_FPR		0000004				/* false preamble */
#define STA_FMT		0000002				/* format error */
#define STA_PEM		0000001				/* *PE mode */

#define STA_EFLGS1	(STA_DLT | STA_ILL | STA_DAE | STA_EOT | \
			 STA_EOF | STA_BOT | STA_BAT | STA_ODD)
#define STA_EFLGS2	(STA_FGP | STA_CDL | STA_BDS | STA_OVS | \
			 STA_CRC | STA_FPR | STA_FPR)	/* set error 2 */
#define STA_CLR		((020 << 16) | 0010000)		/* always clear */
#define STA_SET		(STA_HDN | STA_9TK)		/* always set */
#define STA_DYN		(STA_REW | STA_EOT | STA_EOF | STA_BOT | \
			 STA_WLK | STA_RDY | STA_PEM)	/* kept in USTAT */
#define STA_MON		(STA_REW | STA_BOT | STA_WLK | STA_RDY | \
			 STA_PEM)			/* set status chg */


#define MTA_TRACE(x)    (mta_trace & (1<<(x)))
#define MTA_TRACE_FP    stderr

#define	TRC_MTA_INST	MTA_TRACE(0)			/*  1	I/O instructions	*/
#define	TRC_MTA_FUNC	MTA_TRACE(1)			/*  2	command functions	*/
#define	TRC_MTA_IO	MTA_TRACE(2)			/*  4	read/write operations	*/


	/* main DG 1/2" 9-track [or emulating] tape drive models */

	/* controller options */

#define MTA_TYPE_4030	(1u << (DEV_V_UF + 0))
#define MTA_TYPE_6020	(1u << (DEV_V_UF + 1))
#define MTA_TYPE_6026	(1u << (DEV_V_UF + 2))
#define MTA_TYPE_6125	(1u << (DEV_V_UF + 3))
#define	MTA_TYPE_6231	(1u << (DEV_V_UF + 4))
#define MTA_TYPE_6311	(1u << (DEV_V_UF + 5))
#define MTA_TYPE_4307	(1u << (DEV_V_UF + 6))
#define MTA_TYPE_6299	(1u << (DEV_V_UF + 7))
#define	MTA_TYPE_6300	(1u << (DEV_V_UF + 8))

#define MTA_TYPE_MASK	(MTA_TYPE_4030 | MTA_TYPE_6020 | MTA_TYPE_6026 | MTA_TYPE_6125 | MTA_TYPE_6231 | MTA_TYPE_6311 | MTA_TYPE_4307 | MTA_TYPE_6299 | MTA_TYPE_6300)


	/* unit options */

#define	UNIT_SWAP	(1u << (UNIT_V_UF + 0))		/* unit: swap data bytes */
#define	UNIT_CRLF	(1u << (UNIT_V_UF + 1))		/* unit: change <CR> to <LF> */
#define	UNIT_LFCR	(1u << (UNIT_V_UF + 2))		/* unit: change <LF> to <CR> */



struct	{
	int			tEntry ;	/* SimH tape model internal #	*/
	int			tModel ;	/*  Tape controller model #	*/
	int			tMaxUnits ;	/*  Max units for this model	*/
	int			tWCmask ;	/*  max # words/transfer - 1	*/
 	int			tMAmask ;
	int			tDoaHi ;
	int			tDiaStat ;
	int			tDoaMnt ;
	int			tDoaDchB ;
	int			tDobMntRes ;
	int			tDobDchB ;
	int			tDocRtn ;
	int			tDicStat ;

//	int			tStatus2 ;
//	int			tFixedStatus ;
//	int			tFlags ;	/*  64 KW support, Multi-Density  */
//	int			tWriteAdjust ;	
//	int			tBootTiming ;	/*  special boot inter-record	*/
//						/*  delay count (default = 0,	*/
//						/*   AOS/VS [II] needs > xx?)	*/
	}   mta_table[] =

	{
//                                                  Max    Max #    Mem      DOA      DIA      DOA      DOA      DOB      DOB     OC     DIC
//	Internal   AOS         SimH           DG     #     xfer     Addr    HI CMD   Status    MNT     DCH B   MNT/RES   DCH B    tn    Status
//	Codename  Name	    Internal Value   Model Units  words-1   Mask      Bit     Bits     Bit      Bit      Bit      Bit     LU     Bits  },
//	--------  ----      --------------   ----  ----   ------   ------   ------   ------   ------   ------   ------   ------   ---   ------ },
// 0	standard   MTA    {               ,  4030,    8,  0x0FFF,  0x7FFF,  0x0000,  0x0000,  0x0000,  0x0000,  0x0000,  0x0000,    0,  0x0000 },
/* 1	standard   MTA */ { MTA_TYPE_6020 ,  6020,    8,  0x0FFF,  0x7FFF,  0x0000,  0x0000,  0x0000,  0x0000,  0x0000,  0x0000,    0,  0x0000 },
/* 2	dual mode  MTB */ { MTA_TYPE_6026 ,  6026,    8,  0x0FFF,  0x7FFF,  0x0020,  0x0000,  0x0000,  0x0000,  0x0000,  0x0000,    1,  0x0000 },
/* 3	Slingshot  MTC */ { MTA_TYPE_6125 ,  6125,    1,  0x7FFF,  0xFFFF,  0x0000,  0x0840,  0x0000,  0x0000,  0x0000,  0x0000,    0,  0x0000 },
/* 4	Oasis	   MTC?*/ { MTA_TYPE_6231 ,  6231,    1,  0x7FFF,  0xFFFF,  0x0000,  0x0840,  0x0000,  0x0000,  0x0000,  0x0000,    1,  0x0000 },
// 5	Anchovy	   MTD    {               ,  4307,    4,  0xFFFF,  0xFFFF,  0x0020,  0x0000,  0x0000,  0x0000,  0x0000,  0x0000,    1,  0x0000 },
// 6	Albacore   MTD    {               ,  6300,    4,  0xFFFF,  0xFFFF,  0x0020,  004120,  0x0000,  0x0000,  0x0000,  0x0000,    1,  014000 },
			  { 0 }
	} ;


/*###

- MTA container file offset
- MTA max container file size

- DIC word returns "0" (or non-existant I/O bus value)
- write data MA adjustment count (2 or 0?)
- BMC support?
- different diagnostic modes
- IOPLS functions?
- 2nds status word support?
- DOA maint
- DIC value
- DOC value | <bits>

- DG's 6231 programmer manual states/implies that max record size is 8192 bytes



6020	standard	MTA	8	15	  Y	  -	 -	N/E single-density 7- or 9-track (556 or 800 BPI) (also Model 4030)
6026	dual mode	MTB						N/E dual-density 9-track (800/1600 BPI)
6123	uP  Slingshot		1	15	  Y	  -	 -	uP streamer
6125	N/E Slingshot	MTC	1					N/E streamer
6230	uP  Oasis
6231	N/E Oasis
4307	Anchovy		MTD	4	16	  Y	  Y	 Y	DIA 0B11 <000020> == 4307; 
									DIC 1B4  <004000> == BMC (rather than DCHA+DCHB)
									DOC 06666, DIC 1B3 <010000> == 4307 or 6300
6300	Albacore	MTD	4	16	  Y	  Y	 Y	DIA 1B11 <000020> == 6300
									DIC 1B4  <004000> == BMC (rather than DCHA+DCHB)
									DOC 06666, DIC 1B3 <010000> == 4307, 6299 or 6300
###*/	


extern t_stat  cpu_boot(int32 unitno, DEVICE * dptr ) ;


static	int32	mta_ma		=   0 ;			/* memory address */
static	int32	mta_ma_mask	= 0077777 ;		/* memory address mask: 15 bits [0077777] or 16 bits [0177777] [default Model 6026] */
static	int32	mta_ma_dchb	= 0000000 ;		/* DCH B bit: 0 = only DCHA, 0100000 = DCHB in address */
static	int32	mta_dchb	=   0 ;			/* DCHB in use? */
static	int32	mta_wc		=   0 ;			/* word count */
static	int32	mta_wc_mask	= 0x0FFF ;		/* word count mask - how many bits in WC register (i.e. 0x0FFF, 0xFFFF) [default Model 6026] */
static	int32	mta_cu		=   0 ;			/* command + unit */
static	int32	mta_sta		=   0 ;			/* status register */
static	int32	mta_ep		=   0 ;			/* enable polling */
static	int32	mta_cwait	= 100 ;			/* command latency */
static	int32	mta_rwait	= 100 ;			/* record latency */
static	int32	mta_trace	= 0 ;			/* debug/trace flags */
static	int32	mta_stopioe	= 0 ;			/* stop-on-I/O-error flags */
static	int32	mta_result	= SCPE_OK ;		/* default I/O result (for tracing/debugging/break) */
							/* (SimH SCPE_OK=0, SCPE_BASE=64, SCPE_STOP=SCPE_BASE+13 [77.]) */

static	int32	mta_model	= 6026 ;		/* default MTA model */
static	int32	mta_simh	= MTA_TYPE_6026 ;	/* default MTA model */

static	int32	mta_DIA_bits	=    0 ;		/* DIA status word always-set bits */
static	int32	mta_cmd_hi	=    0 ;		/* DIA command high-bit mask */

static	int32	mta_bootDelay	=  100 ;		/* tape boot delay: if <> 0, then delay after first 256 words of boot read in */
static	int32	mta_booting	=    0 ;		/* is this a tape boot request */
							/* (set by mta_boot() procedure) */

static	uint8 *	mtxb		= NULL ;		/* transfer buffer */
static	uint32	mtxb_rbc	= 0 ;			/* last read record byte count (used by special boot code) */


/*

static	int32	ma		= 0 ;
static	int32	ma_mask		= 0077777 ;
static	int32	ma_dchb		= 0 ;			// 0 or 0x8000
static	int32	dia_6300	= 0 ;			// 0 or 004120
static	int32	doa_bmc		= 0 ;			// 0 or !=0
static	int32	doa_hi		= 0 ;			// 0 or 0200
static	int32	dib_64k		= 0 ;			// 0 or 0x8000
static	int32	dob_bmc		= 0 ;			// 0 or !=0
static	int32	dob_mnt		= 0 ;			// 0 or 0x8000
static	int32	dob_64K		= 0 ;			// 0 or 0x8000
static	int32	dob_dchb	= 0 ;			// 0 or 0x8000
static	int32	dic_6300	= 0 ;			// 0 or 014000


unit
	max size
	sequential file
	fixed block size


*/

static	int32	mta_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC);
static	t_stat	mta_svc		(UNIT * uptr);
static	t_stat	mta_reset	(DEVICE * dptr);
static	t_stat	mta_boot	(int32 unitno, DEVICE * dptr);
static	t_stat	mta_attach	(UNIT * uptr, CONST char * cptr);
static	t_stat	mta_detach	(UNIT * uptr);
static	int32	mta_updcsta	(UNIT * uptr);
static	void	mta_upddsta	(UNIT * uptr, int32 newsta);
static	t_stat	mta_map_err	(UNIT * uptr, t_stat st);
static	t_stat	mta_vlock	(UNIT * uptr, int32 val, CONST char * cptr, void * desc);

static	t_stat	mta_set_model	(UNIT * uptr, int32 val, CONST char * cptr, void * desc) ;
static	t_stat	mta_dsp_model	(FILE * st, UNIT * uptr, int32 value, CONST void * desc) ;


static const int ctype[32] = {                          /* c vs r timing */
	0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0,
	0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1
	};


		/*----------------------------------------------*/
		/*		 mta_tape_set_fmt		*/
		/*----------------------------------------------*/

	static t_stat mta_tape_set_fmt (UNIT * uptr, int32 val, CONST char * cptr, void * desc)
		{
		if (SEQ_FILE(uptr))
			{ return ( SCPE_OK ) ; }
		return ( sim_tape_set_fmt(uptr, val, cptr, desc) ) ;
		}


		/*----------------------------------------------*/
		/*		 mta_tape_show_fmt		*/
		/*----------------------------------------------*/

	static t_stat mta_tape_show_fmt (FILE * st, UNIT * uptr, int32 val, CONST void * desc)
		{
		if (SEQ_FILE(uptr))
			{
			fprintf (st, "sequential format") ;
			return ( SCPE_OK ) ;
			}
		return ( sim_tape_show_fmt(st, uptr, val, desc) ) ;
		}



		/*  SimH interface  */

/*
** MTA data structures
**	
**	mta_dev		MTA device descriptor
**	mta_ctx		MTA device information (context) block 
**	mta_unit	MTA unit list
**	mta_reg		MTA register list
**	mta_mod		MTA modifier list
*/


DEV_DIB_DEF( mta_ctx, DEV_MTA, DG_MSK_BIT_MTA, INT_MTA, mta_instr )

UNIT mta_unit[] =
	{
	{ UDATA (&mta_svc, (UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE), 0) },
	{ UDATA (&mta_svc, (UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE), 0) },
	{ UDATA (&mta_svc, (UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE), 0) },
	{ UDATA (&mta_svc, (UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE), 0) },
	{ UDATA (&mta_svc, (UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE), 0) },
	{ UDATA (&mta_svc, (UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE), 0) },
	{ UDATA (&mta_svc, (UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE), 0) },
	{ UDATA (&mta_svc, (UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE), 0) }
	} ;

REG mta_reg[] =
	{
	{ DRDATA ( MTA.model, mta_model        , 32), PV_LEFT },

	DEV_DG_REG_DEF( mta_ctx, INT_V_MTA )

	/* Macro   Name    Location         Radix     Width         Offset      Depth            Flags        */
	/* ------  -----   ---------------  -----     ------------  ------  -------------  ------------------ */

	{ ORDATA ( CU     , mta_cu           , 16) },
	{ ORDATA ( MA     , mta_ma           , 16) },
	{ ORDATA ( MA.MASK, mta_ma_mask      , 16) },
	{ ORDATA ( WC     , mta_wc           , 16) },
	{ ORDATA ( WC.MASK, mta_wc_mask      , 16) },
	{ GRDATA ( STATUS1, mta_sta          ,  8,       16, 16) },
	{ ORDATA ( STATUS2, mta_sta          , 16) },
	{ FLDATA ( EP     , mta_ep           ,  0) },
	{ DRDATA ( C.TIME , mta_cwait        , 24), PV_LEFT },
	{ DRDATA ( R.TIME , mta_rwait        , 24), PV_LEFT },
	{ DRDATA ( TRACE  , mta_trace        , 32), PV_RSPC },
	{ DRDATA ( RESULT , mta_result       , 32), PV_RSPC },
	{ ORDATA ( DCHB   , mta_ma_dchb      , 16), PV_RSPC },
	{ URDATA ( UST    , mta_unit[0].USTAT,  8,       32, 0, MTA_NUMDRV, 0) },
	{ URDATA ( POS    , mta_unit[0].pos  ,  8, T_ADDR_W, 0, MTA_NUMDRV, REG_RO | PV_LEFT) },
	{ FLDATAD( STOPIOE, mta_stopioe      ,  0, "stop on error flag") },

	{ DRDATAD ( BOOTDELAY    , mta_bootDelay    , 32 , "tape boot record reading delay"  ), PV_LEFT },
	{ DRDATAD ( BOOTING      , mta_booting      ,  1 , "tape boot record delay requested"), PV_LEFT },
	{ DRDATAD ( READBYTES    , mtxb_rbc         , 32 , "last read record byte count"     ), PV_LEFT },

	{ NULL }
	} ;


/*

swap bytes
convert <CR> ---> <LF>  (-C?)
convert <LF> ---> <CR>  (-L?)

tape drive type controls all units
all drives same model

*/

MTAB mta_mod[] =
	{
/*	 Entry Flags                  Value           Pstring          Mstring   Validation     Display                    Descriptor           Help  */
/*	 -----------                  -----           -------          -------   ------------   -------------              -----------------    ----- */

//         Mask                                  Match           Pstring          Mstring   Validation      Display         Descriptor


	{ (MTAB_XTD | MTAB_VDV | MTA_TYPE_6020), MTA_TYPE_6020 , "Model 6020"   , "6020"  , &mta_set_model, &mta_dsp_model, "6020" , "DG 800      BPI 75 IPS vacuum column" },
	{ (MTAB_XTD | MTAB_VDV | MTA_TYPE_6026), MTA_TYPE_6026 , "Model 6026"   , "6026"  , &mta_set_model, &mta_dsp_model, "6026" , "DG 800/1600 BPI 75 IPS vacuum column [DEFAULT]" },
	{ (MTAB_XTD | MTAB_VDV | MTA_TYPE_6125), MTA_TYPE_6125 , "Model 6125"   , "6125"  , &mta_set_model, &mta_dsp_model, "6125" , "DG 1600 BPI small-reel streamer" },
	{ (MTAB_XTD | MTAB_VDV | MTA_TYPE_6231), MTA_TYPE_6231 , "Model 6231"   , "6231"  , &mta_set_model, &mta_dsp_model, "6231" , "150 MB Cartridge drive with 9-track emulation" },

#ifdef	_NO_
	{ (MTAB_XTD | MTAB_VDV | MTA_TYPE_6020), (MTAB_XTD | MTAB_VDV | MTA_TYPE_6020), "Model 6020"   , "6020"  , &mta_set_model, &mta_dsp_model, "6020" , "DG 800      BPI 75 IPS vacuum column" },
	{ (MTAB_XTD | MTAB_VDV | MTA_TYPE_6026), (MTAB_XTD | MTAB_VDV | MTA_TYPE_6026), "Model 6026"   , "6026"  , &mta_set_model, &mta_dsp_model, "6026" , "DG 800/1600 BPI 75 IPS vacuum column [DEFAULT]" },
	{ (MTAB_XTD | MTAB_VDV | MTA_TYPE_6125), (MTAB_XTD | MTAB_VDV | MTA_TYPE_6125), "Model 6125"   , "6125"  , &mta_set_model, &mta_dsp_model, "6125" , "DG 1600 BPI small-reel streamer" },
	{ (MTAB_XTD | MTAB_VDV | MTA_TYPE_6231), (MTAB_XTD | MTAB_VDV | MTA_TYPE_6231), "Model 6231"   , "6231"  , &mta_set_model, &mta_dsp_model, "6231" , "150 MB Cartridge drive with 9-track emulation" },

	{ (MTAB_XTD | MTAB_VDV | MTA_TYPE_6020), (MTA_TYPE_6020), "Model 6020"   , "6020"  , &mta_set_model, NULL, NULL, "DG 800      BPI 75 IPS vacuum column" },
	{ (MTAB_XTD | MTAB_VDV | MTA_TYPE_6026), (MTA_TYPE_6026), "Model 6026"   , "6026"  , &mta_set_model, NULL, NULL, "DG 800/1600 BPI 75 IPS vacuum column [DEFAULT]" },
	{ (MTAB_XTD | MTAB_VDV | MTA_TYPE_6125), (MTA_TYPE_6125), "Model 6125"   , "6125"  , &mta_set_model, NULL, NULL, "DG 1600 BPI small-reel streamer" },
	{ (MTAB_XTD | MTAB_VDV | MTA_TYPE_6231), (MTA_TYPE_6231), "Model 6231"   , "6231"  , &mta_set_model, NULL, NULL, "150 MB Cartridge drive with 9-track emulation" },
#endif

/*
	{ (MTAB_VDV), 4030, NULL   , "4030" , (void *) &mta_set_model, NULL                    , (void *) &mta_model, "Ampex/Wang 800 BPI tension arm drives" }, 
	{ (MTAB_VDV), 6020, NULL   , "6020" , (void *) &mta_set_model, NULL                    , (void *) &mta_model, "DG 800      BPI 75 IPS vacuum column" },
	{ (MTAB_VDV), 6026, NULL   , "6026" , (void *) &mta_set_model, NULL                    , (void *) &mta_model, "DG 800/1600 BPI 75 IPS vacuum column [DEFAULT]" },
	{ (MTAB_VDV), 6125, NULL   , "6125" , (void *) &mta_set_model, NULL                    , (void *) &mta_model, "DG 1600 BPI small-reel streamer" },
	{ (MTAB_VDV), 6231, NULL   , "6231" , (void *) &mta_set_model, NULL                    , (void *) &mta_model, "DG cartridge tape drives with 9-track emulation" },
	{ (MTAB_VDV), 4307, NULL   , "4307" , (void *) &mta_set_model, NULL                    , (void *) &mta_model, "1600/6250 BPI dual-density" },
	{ (MTAB_VDV), 6300, NULL   , "6300" , (void *) &mta_set_model, NULL                    , (void *) &mta_model, "1600/6250 BPI dual-density" },

*/
	{ MTUF_WLK           ,        0, "write enabled", "WRITEENABLED", &mta_vlock },
	{ MTUF_WLK           , MTUF_WLK, "write locked" , "LOCKED"      , &mta_vlock },
	{ MTAB_XTD | MTAB_VUN,        0, "FORMAT"       , "FORMAT"      , &mta_tape_set_fmt, &mta_tape_show_fmt, NULL },

	{ UNIT_SWAP          , UNIT_SWAP, "SWAP"      ,       "SWAP", NULL, NULL, NULL, "       swap data bytes" },
	{ UNIT_SWAP          , 0        , NULL        ,     "NOSWAP", NULL, NULL, NULL, "do not swap data bytes [DEFAULT]" },

	{ UNIT_SEQ           , UNIT_SEQ , NULL        , "SEQUENTIAL", NULL, NULL, NULL, "sequential (flat) data file" },
	{ UNIT_SEQ           , 0        , NULL        , "SIMH"      , NULL, NULL, NULL, "SimH tape container file format [DEFAULT]" },

	{ 0 }
	};

DEVICE mta_dev =
	{
	"MTA",			/* device name */
	mta_unit,		/* device unit table pointer */
	mta_reg,		/* device registers */
	mta_mod,		/* device modifiers */
	MTA_NUMDRV,		/* number of units */
	10,			/* address radix */
	31,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	 8,			/* data width */
	NULL, 			/* exam    routine */
	NULL, 			/* deposit routine */
	&mta_reset,		/* reset   routine */
	&mta_boot,		/* boot    routine */
	&mta_attach,		/* attach  routine */
	&mta_detach,		/* detach  routine */
	&mta_ctx,		/* 'context' pointer */
	(DEV_DISABLE | DEV_DIS), //### | DEV_TAPE,	/* flags - initially disabled */
	0,			/* debug control flags */
	NULL, //### mta_deb,		/* debug flag name array */
	NULL,			/* memory size change routine */
	NULL			/* logical device name */
	};



/* Unit service

   If rewind done, reposition to start of tape, set status
   else, do operation, clear busy, set done, interrupt
*/

#define	MTA_GET_MAP		((mta_ma >> 15) & 0001)

static char *	mta_cmd_name[16] =
	{
	"read",			"rewind",	"set control mode",	"space forward",
	"space backward",	"write",	"write EOF",		"erase",
	/* (extended functions: 020 + <code>) */
	"read non-stop",	"rewind/unload", "drive mode",		"illegal",
	"illegal",		"illegal",	"illegal",		"illegal",
	} ;



	/*--------------------------------------------------------------*/
	/*			      mta_svc				*/
	/*--------------------------------------------------------------*/

t_stat mta_svc (UNIT * uptr)
	{
	int32		c, p, u ;
	t_mtrlnt	i, cbc, tbc, wc ;
	t_stat		st, r = SCPE_OK ;
	
	u  = uptr - mta_dev.units ;			/* get unit number */
	c  = GET_CMD(mta_cu) ;				/* command */
	p  = (-1 & ~(mta_wc_mask)) | (mta_wc & mta_wc_mask) ;
	wc = (t_mtrlnt) (-p) ;

	/*
	** u  = unit pointer
	** c  = command
	** p  = word count (negative number)
	** wc = word count (positive number)
	*/
	if (TRC_MTA_FUNC)
		{
		fprintf( MTA_TRACE_FP,
			"\r\n              %s:%c  cu: %06o   c: %2d  %-14s    wc: %5d    ma: %s%06o  ",
			"MTA",		//### d->name,
			(char)(u + '0'),
			mta_cu,
			((c & 7) | ((c & 020) >> 1)),
			mta_cmd_name[ (c & 7) | ((c & 020) >> 1) ],
			wc,	//### (unsigned) (w + w),
			0 /* (MMPU_DMAP_ENABLED) */
				? ((mta_ma & 0x8000) ? "B" : "A")
				: " ",
			(unsigned) mta_ma
			) ;
		fflush( MTA_TRACE_FP ) ;
		}
	if (uptr->USTAT & STA_REW)			/* rewind? */
		{
		mta_upddsta(uptr, (uptr->USTAT & ~STA_REW) | STA_BOT | STA_RDY) ;
		if (u == GET_UNIT(mta_cu))
			{ mta_updcsta(uptr) ; }
		return ( SCPE_OK ) ;
		}
	if ((uptr->flags & UNIT_ATT) == 0) {		/* not attached? */
		mta_upddsta (uptr, 0);			/* unit off line */
		mta_sta = mta_sta | STA_ILL;		/* illegal operation */
		}
	else switch (c) {				/* case on command */
	
	case CU_CMODE:					/* controller mode */
		mta_ep = mta_cu & CU_EP;
		break;
	
	case CU_DMODE:					/* drive mode */
		if (! sim_tape_bot(uptr))		/* must be BOT */
			{ mta_sta = mta_sta | STA_ILL ; }
		else
			{ mta_upddsta (uptr, (mta_cu & CU_PE)       /* update drv status */
				? uptr->USTAT | STA_PEM
				: uptr->USTAT & ~ STA_PEM) ; }
		break;
	
	case CU_READ:					/* read */
	case CU_READNS:					/* read non-stop */

		cbc = wc + wc ;				/* expected or max [user-requested] byte count */
		p   = 0 ;				/* assume transfer full record to caller */
		tbc = 0 ;				/* (WARNING: tape library needs this to be pre-initialized) */

		/*
		**  If this is a boot, and we have a boot delay, and the initial record is more than 256
		**  words long, then segment the I/O to simulate traditional DG mag tape boot behavior:
		**
		**  	Read the first 256 words into memory, starting at location 0.
		**
		**  	Then activate an event to execute bootDelay instructions.  This allows the code in the
		**  	initial data to execute and do whatever setup it requires.
		**
		**  	Then complete the read by moving the rest of the data.  If the initial code set up
		** 	a branch to self to wait, this read should overwrite it, allowing the boot sequence
		** 	to continue.
		*/

		if (TRC_MTA_FUNC)
			{
			fprintf(MTA_TRACE_FP, "  [bpos: %8d] ", (unsigned)uptr->pos) ;
			fflush(MTA_TRACE_FP) ;
			}
		if (SEQ_FILE(uptr))
			{
			/*
			** - sequential file mode -
			** (simulate fixed-size records in sequential file)
			*/
			tbc = (uptr->recsize == 0)
				? cbc			/* use user byte count */
				: uptr->recsize ;	/* use fixed record size */
			st = MTSE_OK ;
			if (fread(mtxb, 1 /* 1 byte */, tbc, uptr->fileref) != tbc)
				{ st = MTSE_TMK ; }	/* consider it EOT or EOF */
			mtxb_rbc = tbc ;
			}
		else if ((mta_bootDelay == 0) || (! mta_booting))
			{
			/*
			** - SimH tape mode - not in special delay bootstrap mode
			*/
			st = sim_tape_rdrecf (uptr, mtxb, &tbc, MTA_MAXLEN); /* read rec */
			mtxb_rbc = tbc ;
			}
		else
			{
			/*
			** - SimH tape mode - special delay bootstrap mode
			*/
			if (mta_ma == 0)
				{
				/*
				** read tape record into buffer
				** transfer 256 words to user
				** queue request to transfer remainder of record
				*/
				st       = sim_tape_rdrecf (uptr, mtxb, &tbc, MTA_MAXLEN); /* read rec */
				mtxb_rbc = tbc ;
				if (MTSE_OK != st)
					{
					mta_booting = FALSE ;	 /* short read - consider it EOT */
					st          = MTSE_TMK ; /* and terminate boot request   */
					/* ...use regular processing for error handling */
					}
				else
					{
					// transfer the first 256 words (512 bytes) of record to memory
					// then queue the final portion to be transferred later
					// (leave 'mta_booting' asserted)

					// <optimize: swap bytes in buffer rather than on each word transfer?>

					IO_SET_USER_DMAP( 0 )		/*  user DCH map A if mapped system  */
									/*  (no DCH B support this rev)  */

					for (i = p = 0 ; i < 256 ; i++)
						{
						uint16	tw ;

						tw =              mtxb[p++] & 0xFF  ;
						tw = (tw << 8) | (mtxb[p++] & 0xFF) ;
						SWAP_BYTES( tw )
						DMEM_WRITE(MTA_GET_MAP, mta_ma, tw) ;
						mta_ma = (mta_ma + 1) & mta_ma_mask ;
						mta_wc = (mta_wc + 1) & mta_wc_mask ;
						}

					IO_RESET_USER_DMAP		/* restore previous DCH map state */

					if (mta_ma == 0)
						{ mta_ma = mta_ma ; }	/* debug - breakpoint */
					if (TRC_MTA_FUNC)
						{
						fprintf(MTA_TRACE_FP, "  [ma: %6o] ", (unsigned)mta_ma) ;
						fflush(MTA_TRACE_FP) ;
						}
					sim_activate(uptr, mta_bootDelay) ; /* queue remaining read */
					return ( MTSE_OK )  ;		/* do not run common code below */
					}
				}
			else
				{
				/*
				** - SimH tape mode - special delay bootstrap mode
				** transfer remaining words to user
				** record already read in and transferred first 256 words
				** of boot record; now transfer remaining words in record
				** (assumes that buffer still in memory, and wc and ma are valid)
				*/
				p   = 512 ;
				tbc = mtxb_rbc - 512 ;
				wc  = wc - 256 ;
//%%%				for (i = 256, p = 512 ; i < wc ; i++ )
//%%%					{
//%%%					uint16	tw ;
//%%%
//%%%					tw =              mtxb[p++] & 0xFF  ;
//%%%					tw = (tw << 8) | (mtxb[p++] & 0xFF) ;
//%%%					SWAP_BYTES( tw )
//%%%					DMEM_WRITE(MTA_GET_MAP, mta_ma, tw) ;
//%%%					mta_ma = (mta_ma + 1) & mta_ma_mask ;
//%%%					mta_wc = (mta_wc + 1) & mta_wc_mask ;
//%%%					}
				st = MTSE_OK ;
				}
			}

		mta_booting = FALSE ;			/* past any possible boot record at this point */

		/* st  = status
		** wc  = user/controller [max] word count (positive #)
		** cbc = max # bytes controller wants to read (= wc + wc)
		** tbc = # bytes in tape record (may be odd #)
		** p   = starting byte to transfer from mta record buffer 
		*/
		if (st == MTSE_RECE)			/* rec in err? */
			{ mta_sta = mta_sta | STA_DAE ; }
		else if (st != MTSE_OK) {		/* other error? */
			r = mta_map_err(uptr, st) ;	/* map error */
			break;
			}
		if (tbc & 1) 				/* odd byte count? */
			{ mta_sta = mta_sta | STA_ODD ; }
		if (tbc > cbc)				/* too big? */
			{ mta_sta = mta_sta | STA_WCO ; }
		else if (tbc < cbc)
			{ wc  = (tbc + 1) / 2 ; }	/* no - too small or equal: adjust wc */
		if (TRC_MTA_FUNC)
			{
			fprintf( MTA_TRACE_FP, "  [tbc %6d]  wc %5d", (unsigned) tbc, wc ) ;
			fflush( MTA_TRACE_FP ) ;
			}
		/* wc = word count (positive number) */

		IO_SET_USER_DMAP( 0 )			/*  user DCH map A if mapped system  */
							/*  (no DCH B support this rev)  */
							/* WARNING: IO_SET_USER_DMAP/IO_RESET_USER_DMAP is non-reentrant code! */
		mta_wc = mta_wc & mta_wc_mask ;
		mta_ma = mta_ma & mta_ma_mask ;
		for (i = 0 ; i < wc ; i++)
			{				/* copy buffer to mem */
			uint16	tw ;

			tw     =              mtxb[p++] & 0xFF  ;
			tw     = (tw << 8) | (mtxb[p++] & 0xFF) ;
			/* (?<CR>/<LF> conversion, or other conversion, at this point?) */
			SWAP_BYTES( tw )
			DMEM_WRITE(MTA_GET_MAP, mta_ma, tw) ;
			mta_ma = (mta_ma + 1) & mta_ma_mask ;
			mta_wc = (mta_wc + 1) & mta_wc_mask ;
			}

		IO_RESET_USER_DMAP			/* restore previous DCH map state */

		if (TRC_MTA_FUNC)
			{
			fprintf(MTA_TRACE_FP, "  [ma %6o] ", (unsigned)mta_ma) ;
			fflush(MTA_TRACE_FP) ;
			}
		mta_upddsta(uptr, uptr->USTAT | STA_RDY) ;
		break ;

	case CU_WRITE:					/* write */
		/* [re]calculate (negative) word count in case user tried
		** to fool us...
		**
		** wc = word count (positive number, user-specified)
		*/

		mta_wc = mta_wc & mta_wc_mask;
		mta_ma = mta_ma & mta_ma_mask;
		p = 0;

		IO_SET_USER_DMAP( 0 )			/*  user DCH map A if mapped system  */
							/*  (no DCH B support this rev)  */
							/* WARNING: IO_SET_USER_DMAP/IO_RESET_USER_DMAP is non-reentrant code! */
		p   = 0 ;				/* buffer pointer */
		tbc = wc + wc ;				/* tape byte count */
		for (i = 0 ; i < wc ; i++)
			{				/* copy buffer to mem */
			uint16	tw ;

			tw        = DMEM_READ(MTA_GET_MAP, mta_ma) ;
			SWAP_BYTES( tw )
			/* (?<CR>/<LF> conversion, or other conversion using same # characters, at this point?) */
			mtxb[p++] = (tw >> 8) & 0377 ;
			mtxb[p++] =  tw       & 0377 ;
			mta_ma	  = (mta_ma + 1) & mta_ma_mask;
			mta_wc	  = (mta_wc + 1) & mta_wc_mask;
			}

		IO_RESET_USER_DMAP			/* restore previous DCH map state */

		if (! SEQ_FILE(uptr))
			{
			st = sim_tape_wrrecf(uptr, mtxb, tbc) ;	/* SimH tape handling */
			}
		else
			{
			/* ?if sequential file, have option to clear rest of buffer
			** in case fixed record size is > user record size specified?
			*/
			tbc = (uptr->recsize == 0)
					? wc + wc	  /* use user byte count */
					: uptr->recsize ; /* use fixed record size */
			st = MTSE_OK ;
			if (fwrite(mtxb, 1 /* 1 byte */, tbc, uptr->fileref) != tbc)
				{ st = MTSE_RECE ; }
			}
		if (MTSE_OK != st)			/* write rec, err? */
			{ r = mta_map_err(uptr, st) ; }	/* map error - WC [mta_wc] can't be relied upon */
		mta_upddsta(uptr, uptr->USTAT | STA_RDY) ;
		break ;
	
	case CU_WREOF:					/* write eof */
		//### SEQ file - test for write protected
		st = (SEQ_FILE(uptr))
			? MTSE_OK			/* sequential file (should move off BOT) */
			: sim_tape_wrtmk(uptr) ;	/* SimH tape file */
		if (MTSE_OK != st)			/* write tmk, err? */
			{ r = mta_map_err(uptr, st) ; }	/* translate error */
		else
			{ mta_upddsta(uptr, uptr->USTAT | STA_EOF | STA_RDY) ; }
		break ;
	
	case CU_ERASE:					/* erase */
		//### SEQ file - test for write protected
		st = (SEQ_FILE(uptr))
			? MTSE_OK			/* sequential file (should move off BOT) */
			: sim_tape_wrp(uptr) ;		/* SimH tape file */
		if (MTSE_OK != st)			/* write protected? */
			{ r = mta_map_err(uptr, MTSE_WRP) ; }	/* map error */
		else
			{ mta_upddsta(uptr, uptr->USTAT | STA_RDY) ; }
		break ;
	
	case CU_SPACEF: 				/* space forward */
		do	{
			mta_ma = (mta_ma + 1) & mta_ma_mask ;	/* <undocumented DG feature - increment skip count> */
								/* WARNING:	AOS/VS II uses this 'feature', nobody else does! */
								/*		and 'mta_ma' must be pre-incremented */
			mta_wc = (mta_wc + 1) & mta_wc_mask ;	/* incr wc */
			st = (SEQ_FILE(uptr))
				? MTSE_OK			/* sequential file (should move off BOT) */
				: sim_tape_sprecf(uptr, &tbc) ;	 /* SimH tape file */
			if (MTSE_OK != st)
				{				/* space rec fwd, err? */
				r = mta_map_err(uptr, st);	/* map error */
				break;
				}
			}
		    while (mta_wc != 0) ;
		mta_upddsta(uptr, uptr->USTAT | STA_RDY) ;
		break ;
	
	case CU_SPACER:					/* space reverse */
		do	{
			mta_ma = (mta_ma + 1) & mta_ma_mask ;	/* <undocumented DG feature - increment skip count> */
								/* WARNING:	AOS/VS II uses this 'feature', nobody else does! */
								/*		and 'mta_ma' must be pre-incremented */
			mta_wc = (mta_wc + 1) & mta_wc_mask ;	/* incr wc */
			st = (SEQ_FILE(uptr))
				? MTSE_OK			/* sequential file (should move off BOT) */
				: sim_tape_sprecr(uptr, &tbc) ;	/* SimH tape file */
			if (MTSE_OK != st) {		 	/* space rec rev, err? */
				r = mta_map_err(uptr, st) ;	/* map error */
				break;
				}
			}
		    while (mta_wc != 0) ;
		mta_upddsta(uptr, uptr->USTAT | STA_RDY) ;
		break ;
	
	default:					/* reserved */
		mta_sta = mta_sta | STA_ILL ;
		mta_upddsta(uptr, uptr->USTAT | STA_RDY) ;
		break ;
		}					/* end case */
	
	mta_updcsta (uptr);				/* update status */
	DEV_CLR_BUSY( INT_MTA ) ;
	DEV_SET_DONE( INT_MTA ) ;
	DEV_UPDATE_INTR ;
	return ( r ) ;
	}


		/*----------------------------------------------*/
		/*	mta_updcsta - Update controller status	*/
		/*----------------------------------------------*/

	static int32 mta_updcsta (UNIT * uptr)
		{
		mta_sta = (mta_sta & ~(STA_DYN | STA_CLR | STA_ERR1 | STA_ERR2)) |
			(uptr->USTAT & STA_DYN) | STA_SET ;
		if (mta_sta & STA_EFLGS1)
			{ mta_sta = mta_sta | STA_ERR1 ; }
		if (mta_sta & STA_EFLGS2)
			{ mta_sta = mta_sta | STA_ERR2 ; }
		return ( mta_sta ) ;
		}


		/*----------------------------------------------*/
		/*	mta_upddsta - Update drive status	*/
		/*----------------------------------------------*/

	static void mta_upddsta (UNIT * uptr, int32 newsta)
		{
		int32 change;

		if ((uptr->flags & UNIT_ATT) == 0)		/* offline? */
			{ newsta = 0 ; }
		change = (uptr->USTAT ^ newsta) & STA_MON ; 	/* changes? */
		uptr->USTAT = newsta & STA_DYN ;		/* update status */
		if (0) { //%%% change) {
		/*  if (mta_ep) {				*//* if polling */
		/*      u = uptr - mta_dev.units;		*//* unit num */
		/*      mta_sta = (mta_sta & ~STA_UNIT) | (u << STA_V_UNIT); */
		/*      set polling interupt...			*/
		/*      }   					*/
			mta_sta = mta_sta | STA_CHG ;		/* flag change */
			}
		}

	/* Map tape error status */
/*
 ideas for table-driven error handler
 (with possible model dependencies?)

	for MTSE_xxx code
	USTAT 'or' with STA_xxx flag(s)
	update 'mta_stat' with 'or'ed STA_xxx
	SCPE_xxx return code

	error code	mta_upddsta()		mta_sta		return
	----------	----------------	----------	----------
	MTSE_FMT	, STA_WLK | STA_RDY	, STA_ILL	, SCPE_IERR
	MTSE_UNATT	, 0			, STA_ILL	, SCPE_IERR
	MTSE_OK		, 0			, 0		, SCPE_IERR
	MTSE_TMK	, STA_RDY | STA_EOF	, 0		, SCPE_OK
	MTSE_IOERR	, STA_RDY		, STA_DAE	, SCPE_IOERR
	MTSE_INVRL	, STA_RDY		, STA_DAE	, SCPE_IOERR
	MTSE_RECE	, STA_RDY		, STA_DAE	, SCPE_OK
	MTSE_EOM	, STA_RDY		, STA_BAT	, SCPE_OK
	MTSE_BOT	, STA_RDY | STA_BOT	, 0		, SCPE_OK
	MTSE_WRP	, STA_RDY | STA_WLK	, STA_ILL	, SCPE_OK

*/

	/*--------------------------------------------------------------*/
	/*			     mta_map_err			*/
	/*--------------------------------------------------------------*/

static t_stat mta_map_err (UNIT * uptr, t_stat st)
	{
	// use table-driven implementation in "future rev"(?)
	//
	//	  error code  mta_sta  mta_upddsta()      return
	//	  ----------  -------  ----------------   ---------
	//	{ MTSE_FMT  , STA_ILL, STA_RDY | STA_WLK, SCPE_IERR  },  // illegal format
	//	{ MTSE_UNATT, STA_ILL, 0                , SCPE_ERROR },  // unattached
	//	{ MTSE_OK   , 0      , 0                , SCPE_IERR  },  // OK - no error (should never get here)
	//	{ MTSE_TMK  , 0      , STA_RDY | STA_EOF, SCPE_OK    },  // tape mark - end of file (EOF)
	//	{ MTSE_IOERR, STA_DAE, STA_RDY          , SCPE_IOERR },  // I/O error
	//	{ MTSE_INVRL, STA_DAE, STA_RDY          , SCPE_IOERR },  // invalid record length
	//	{ MTSE_RECE , STA_DAE, STA_RDY          , SCPE_OK    },  // record error
	//	{ MTSE_EOM  , STA_BAT, STA_RDY          , SCPE_OK    },  // end of medium
	//	{ MTSE_BOT  ,       0, STA_RDY | STA_BOT, SCPE_OK    },  // reverse/rewind into beginning of tape (BOT)
	//	{ MTSE_WRP  , STA_ILL, STA_RDY | STA_WLK, SCPE_OK    },  // write protect

	switch (st) {
	
	case MTSE_FMT:					/* illegal fmt */
		mta_upddsta (uptr, uptr->USTAT | STA_WLK | STA_RDY) ;
		/* <<< fall through >>> */
	case MTSE_UNATT:				/* unattached */
		mta_sta = mta_sta | STA_ILL ;
		/* <<< fall through >>> */
	case MTSE_OK:					/* no error */
		return SCPE_IERR ;			/* never get here! */
	
	case MTSE_TMK:					/* end of file */
		mta_upddsta (uptr, uptr->USTAT | STA_RDY | STA_EOF) ;
		break ;
	
	case MTSE_IOERR:				/* IO error */
		mta_sta = mta_sta | STA_DAE ;		/* data error */
		mta_upddsta (uptr, uptr->USTAT | STA_RDY) ; /* ready */
		return SCPE_IOERR ;
	
	case MTSE_INVRL:				/* invalid rec lnt */
		mta_sta = mta_sta | STA_DAE ;		/* data error */
		mta_upddsta (uptr, uptr->USTAT | STA_RDY) ; /* ready */
		return SCPE_MTRLNT ;
	
	case MTSE_RECE:					/* record in error */
		mta_sta = mta_sta | STA_DAE ;		/* data error */
		mta_upddsta (uptr, uptr->USTAT | STA_RDY) ; /* ready */
		break ;
	
	case MTSE_EOM:					/* end of medium */
		mta_sta = mta_sta | STA_BAT ;		/* bad tape */
		mta_upddsta (uptr, uptr->USTAT | STA_RDY) ; /* ready */
		break ;
	
	case MTSE_BOT:					/* reverse into BOT */
		mta_upddsta (uptr, uptr->USTAT | STA_RDY | STA_BOT) ;
		break ;
	
	case MTSE_WRP:					/* write protect */
		mta_upddsta (uptr, uptr->USTAT | STA_WLK | STA_RDY) ;
		mta_sta = mta_sta | STA_ILL ;		/* illegal operation */
		break ;
		}
	
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			     mta_reset				*/
	/*--------------------------------------------------------------*/

static t_stat mta_reset (DEVICE * dptr)
	{
	int32	u ;
	UNIT *	uptr ;

// 	DEV_BZ_DN( INT_MTA, 0, 0 )	// set BZ, DN and INTR to specified values

	DEV_CLR_BUSY( INT_MTA ) ;
	DEV_CLR_DONE( INT_MTA ) ;
	DEV_UPDATE_INTR ;
	mta_cu = mta_wc = mta_ma = mta_sta = 0 ;		/* clear registers */
	mta_ep = 0 ;
	
	/* Some DTOS and the AOS[/VS] Installer(s) do an IORST after a tape rewind command but 
	** before it can be serviced, yet expects the tape to have been rewound.
	** (different SimH revs have different tape libraries and active queues and 
	**  the 'sim_is_active()' call is not definitive, so a REWIND command
	**  should reset the tape file position at time of command start
	**  to emulate the REWIND command followed by an IORST instruction)
	*/
	
	for (u = 0; u < MTA_NUMDRV; u++) {                       /* loop thru units */
		uptr = mta_dev.units + u ;
		if (sim_is_active(uptr) && 			/* active and */
				(uptr->flags & STA_REW))	/* rewinding? */
			{
			uptr->flags &= (~STA_REW) ;
			uptr->flags |= ( STA_BOT) ;
			}
/* ? */		sim_tape_reset(uptr) ;				/* clear pos flag */
		sim_cancel(uptr) ;				/* cancel activity */
		if (uptr->flags & UNIT_ATT)
			{
			uptr->USTAT = STA_RDY
				| (uptr->USTAT & STA_PEM)
				| (sim_tape_wrp (uptr)? STA_WLK: 0)
				| (sim_tape_bot (uptr)? STA_BOT: 0) ;
			}
		else
			{ uptr->USTAT = 0; }
		}
	mta_updcsta(&mta_unit[0]) ;			/* update status */
	if (mtxb == NULL)
		{ mtxb = (uint8 *) calloc(MTA_MAXLEN, sizeof (uint8)) ; }
	if (mtxb == NULL)
		{ return ( SCPE_MEM ) ; }
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			     mta_attach				*/
	/*--------------------------------------------------------------*/

static t_stat mta_attach (UNIT * uptr, CONST char * cptr)
	{
	t_stat	r ;
	uint32	recsize ;
	char	gbuf[CBUFSIZE] ;

	uptr->recsize = 0 ;
	recsize       = 0 ;
	if (SEQ_FILE(uptr))
		{
		// sequential [flat] file handling
		// if -S then set sequential [flat] flag
		if (sim_switches & SWMASK ('B'))
			{
			cptr = get_glyph(cptr, gbuf, 0) ;	/* get record size [bytes] */
			if (*cptr == 0)				/* must be more */
				{ return sim_messagef(SCPE_2FARG, "Missing Record Size and filename to attach\n") ; }
			recsize = (uint32) get_uint(gbuf, 10, 65536, &r) ;
			if ((r != SCPE_OK) || (recsize == 0))
				{ return sim_messagef(SCPE_ARG, "Invalid sequential Tape Record Size: %s\n", gbuf) ; }
			uptr->recsize = recsize;
			sim_switches = sim_switches & ~(SWMASK ('B'));	/* remove Record Blocking Factor switch */
			}
		r = attach_unit(uptr, (CONST char *)cptr) ;	/* attach unit */
		// test for any <CR>/<LF> conversion
		}
	else
		{ r = sim_tape_attach(uptr, cptr) ; }
	if ((r == SCPE_OK) && (! sim_is_active(uptr)))
		{ mta_upddsta(uptr, STA_RDY | STA_BOT | STA_PEM | (sim_tape_wrp (uptr)? STA_WLK: 0)) ; }
	return ( r ) ;
	}


	/*--------------------------------------------------------------*/
	/*			     mta_detach				*/
	/*--------------------------------------------------------------*/

static t_stat mta_detach (UNIT * uptr)
	{
	if (! (uptr->flags & UNIT_ATT))			/* attached? */
		{ return ( SCPE_OK ) ; }
	if (! sim_is_active(uptr))
		{ mta_upddsta(uptr,0) ; }
	if (SEQ_FILE(uptr))
		{ return ( detach_unit(uptr) ) ; }
	return ( sim_tape_detach(uptr) ) ;
	}


	/*--------------------------------------------------------------*/
	/*	mta_vlock - Write lock/unlock validate routine		*/
	/*--------------------------------------------------------------*/

static t_stat mta_vlock (UNIT * uptr, int32 val, CONST char * cptr, void * desc)
	{
	if ((uptr->flags & UNIT_ATT) && (val || sim_tape_wrp (uptr)))
		{ mta_upddsta(uptr, uptr->USTAT |  STA_WLK) ; }
	else
		{ mta_upddsta(uptr, uptr->USTAT & ~STA_WLK) ; }
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			     mta_boot				*/
	/*--------------------------------------------------------------*/

static t_stat mta_boot (int32 unitno, DEVICE * devp)
	{
	DIB  *	dibp ;

	/* use DG bootstrap because some DG OSes rely upon its side-effects(!) */
	if (unitno != 0)
		{ return ( SCPE_ARG ) ; }	/* boot only from unit 0 */
	dibp = devp->ctxt ;
	if (dibp == NULL)
		{ return ( SCPE_ARG ) ; }	/* what?  no context pointer? */
	sim_tape_rewind( &mta_unit[unitno] ) ;	/* WARNING: not DG compatible */
	mta_reset( devp ) ;
	mta_booting = TRUE ;			/* enable special DG OS feature */
	return ( cpu_boot_dch(unitno,devp) ) ;
	}

 
		/*----------------------------------------------*/
		/*		      mta_dia			*/
		/*----------------------------------------------*/

	static int32 mta_dia( DEVICE * dptr )
		{
		UNIT *	uptr ;

		uptr = mta_dev.units + GET_UNIT(mta_cu) ;	/* get unit */
		return ( (mta_updcsta(uptr) >> 16) & WRDMSK | (S_word) mta_DIA_bits ) ;	/* return status 1 */
		}


		/*----------------------------------------------*/
		/*		      mta_doa			*/
		/*----------------------------------------------*/

	static void mta_doa( DEVICE * dptr, int32  ac )
		{
		UNIT *	uptr ;

		uptr = mta_dev.units + GET_UNIT(mta_cu) ; 	/* get unit */
	/*      if (ac & CU_CI) ... clear ep int */
		mta_cu = ac ;					/* save cmd/unit */
		uptr = mta_dev.units + GET_UNIT(mta_cu) ;	/* get unit */
		mta_updcsta (uptr);				/* update status */
		}


		/*----------------------------------------------*/
		/*		      mta_dib			*/
		/*----------------------------------------------*/

	static int32 mta_dib( DEVICE * dptr )
		{
		return ( mta_ma & mta_ma_mask ) ;		/* return ma */
		}


		/*----------------------------------------------*/
		/*		      mta_dob			*/
		/*----------------------------------------------*/

	static void mta_dob( DEVICE * dptr, int32  ac )
		{
		mta_ma   = ac & mta_ma_mask ;		/* save ma */
		mta_dchb = ac & mta_ma_dchb ;		/* set DCH MAP B flag */
		}


		/*----------------------------------------------*/
		/*		      mta_dic			*/
		/*----------------------------------------------*/

	static int32 mta_dic( DEVICE * dptr )
		{
		UNIT *	uptr ;

		uptr = mta_dev.units + GET_UNIT(mta_cu) ; 	/* get unit */
		return ( mta_updcsta(uptr) & WRDMSK ) ;		/* return status 2 */
		}


		/*----------------------------------------------*/
		/*		      mta_doc			*/
		/*----------------------------------------------*/

	static void mta_doc( DEVICE * dptr, int32  ac )
		{
//&&&		mta_wc = (ac & mta_wc_mask) | (0xFFFF & (~mta_wc_mask)) ;
		mta_wc = ac & mta_wc_mask ;
		}


		/*----------------------------------------------*/
		/*		     mta_clear			*/
		/*----------------------------------------------*/

	static int32 mta_clear( DEVICE * devp, int32 result )
		{
		UNIT *	uptr ;
		int	u ;

		for (u = 0 ; u < MTA_NUMDRV ; u++)	/* loop thru units */
			{
			uptr = mta_dev.units + u ;	/* cancel IO */
//###			if (sim_is_active(uptr) && (! (uptr->USTAT & STA_REW)))
			if (sim_is_active(uptr))
				{
				mta_upddsta (uptr, uptr->USTAT | STA_RDY) ;
				sim_cancel (uptr) ;
				if (TRC_MTA_FUNC)
					{
					fprintf( MTA_TRACE_FP,
						"\r\n              %s:%c    %s canceled  \r\n",
						"MTA",		//### d->name,
						(char)(GET_UNIT(mta_cu) + '0'),
						(uptr->USTAT & STA_REW) ? "rewind" : "read or write"
						) ;
					fflush( MTA_TRACE_FP ) ;
					}
				if (uptr->USTAT & STA_REW)
					{ uptr->USTAT &= ~(STA_REW) ; }
				}
			}
		DEV_CLR_BUSY( INT_MTA ) ;
		DEV_CLR_DONE( INT_MTA ) ;
		DEV_UPDATE_INTR ;
		mta_sta = mta_cu = 0 ;			/* clear registers */
		mta_updcsta (&mta_unit[0]) ;		/* update status */
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		     mta_start			*/
		/*----------------------------------------------*/

	static int32 mta_start( DEVICE * dptr, int32 result )
		{
		UNIT *	uptr ;
		int	c ;

		if (dev_busy & INT_MTA)				/* ignore if busy */
			{ return ( SCPE_OK ) ; }
		c    = GET_CMD (mta_cu);			/* get command */
		uptr = mta_dev.units + GET_UNIT(mta_cu) ; 	/* get unit */


		if (TRC_MTA_FUNC)
			{
			fprintf( MTA_TRACE_FP,
				"\r\n              %s:%c    %-14s   cu: %06o   wc: %06o   ma: %c%06o  \r\n",
				"MTA",		//### d->name,
				(char)(GET_UNIT(mta_cu) + '0'),
				mta_cmd_name[ (c & 7) | ((c & 020) >> 1) ],
				mta_cu,
				mta_wc,	//### (unsigned) (w + w),
				0 /* (MMPU_DMAP_ENABLED) */
					? ((mta_ma & 0x8000) ? 'B' : 'A')
					: ' ',
				(unsigned) mta_ma
				) ;
			fflush( MTA_TRACE_FP ) ;
			}


		if ((uptr->USTAT & STA_RDY) == 0)		/* drive not ready? */
			{
			mta_sta = mta_sta | STA_ILL;		/* illegal op */
			DEV_CLR_BUSY( INT_MTA ) ;
			DEV_SET_DONE( INT_MTA ) ;
			DEV_UPDATE_INTR ;
			}
		/*
		** else if (CU_REWIND == c)
		** 	{
		** 	}
		** else if (CU_UNLOAD == c)
		** 	{
		** 	}
		*/
		else if ((c == CU_REWIND) || (c == CU_UNLOAD))	/* rewind, unload? */
			{
			mta_upddsta (uptr, (uptr->USTAT & 	/* update status */
		//###		~(           STA_BOT | STA_EOF | STA_EOT /*| STA_RDY */)) | STA_REW) ;
				~(STA_ERR1 | STA_BOT | STA_EOF | STA_EOT | STA_RDY)) | STA_REW) ;
			/* DG quirk: rewinding unit may still accept read/write
			** commands(!)
			**
			** Some DTOS and the AOS Installer do an IORST after a tape rewind command but 
			** before it can be serviced, yet expects the tape to have been rewound.
			** (different SimH revs have different tape libraries and active queues and 
			**  the 'sim_is_active()' call is not definitive, so a REWIND command
			**  should reset the tape file position at time of command start
			**  to emulate the REWIND command followed by an IORST instruction)
			*/
			/* reposition now (due to IORST quirk) */

			if (SEQ_FILE(uptr))
				{ fseek(uptr->fileref, 0, SEEK_SET) ; }
			else
				{ sim_tape_rewind(uptr) ; }	/* update tape */
			sim_activate(uptr, mta_rwait) ; 	/* start IO */
			if (c == CU_UNLOAD)
				{ detach_unit(uptr) ; }
			}
		else
			{
			mta_sta = 0;			/* clear errors */
		
			DEV_SET_BUSY( INT_MTA ) ;
			DEV_CLR_DONE( INT_MTA ) ;
			DEV_UPDATE_INTR ;
		
			if (ctype[c])
				{ sim_activate(uptr, mta_cwait) ; }
			else 
				{
				mta_upddsta(uptr, uptr->USTAT &	~(STA_BOT | STA_EOF | STA_EOT | STA_RDY)) ;
				sim_activate(uptr, mta_rwait) ;
				}
			}
		mta_updcsta(uptr) ;			/* update status */
		return ( result ) ;
		}



	/*--------------------------------------------------------------*/
	/*			     mta_instr				*/
	/*--------------------------------------------------------------*/

static int32 mta_instr (DEVICE * dptr, int32 pulse, int32 code, int32 AC)
	{
	int32		result ;

	/*
	** default return status in case tracing/breaking/debugging
	** rewind issue (DTOS vs. ADES vs. AOS[/VS]
	** sequential file transfer
	** character translation (a la character devices, <CR>/<LF>)
	*/
	result = mta_result ;		//### integrate SimH debug/trace/break option here, controller- or unit- specific ###//
	IO_TRACE_INST( TRC_MTA_INST, MTA_TRACE_FP )
	switch ( code )
		{
	case ioNIO:	/*  <nothing to do>  */			break ;
	case ioDIA:	AC = mta_dia( dptr ) ;			break ;
	case ioDOA:	     mta_doa( dptr, AC ) ;		break ;
	case ioDIB:	AC = mta_dib( dptr ) ;			break ;
	case ioDOB:	     mta_dob( dptr, AC ) ;		break ;
	case ioDIC:	AC = mta_dic( dptr ) ;			break ;
	case ioDOC:	     mta_doc( dptr, AC ) ;		break ;
	case ioSKP:	DEV_RETURN( SCPE_IOERR, AC ) /* (should never come here) */
		}
	IO_TRACE_RETURN_AC( TRC_MTA_INST, MTA_TRACE_FP )
	switch ( pulse )
		{
	case iopN:	/* <nothing to do> */			break ;
	case iopS:	result = mta_start( dptr, result ) ;	break ;
	case iopC:	result = mta_clear( dptr, result ) ;	break ;
	case iopP:	/* <nothing to do [diagnostics?]> */	break ;
		}
	result = (result << 16) | (AC & 0177777) ;
	IO_TRACE_RESULT( TRC_MTA_INST, MTA_TRACE_FP, result )
	return ( result ) ;
	}




		/*----------------------------------------------*/
		/*		   mta_set_model		*/
		/*----------------------------------------------*/

	static	t_stat mta_set_model (UNIT * uptr, int32 val, CONST char * cptr, void * desc)
		{
		int		i ;
		int		u ;

		// if current model != new model
		//	look up model number ['val'] in tape controller table
		//	 if not found
		//		big huh? - internal error
		//	// found [new] model
		//	if any units attached
		//		error - units are attached
		//	rewind/release all tapes (detach?)
		//	set controller charateristics
		//		set # units
		//		wc mask
		//		DCH stuff
		//		64KW support
		//		2nd status word?
		//		write adjust
		//		diagnostic bit
		//		<anything/everything else in table>
		for (i = 0 ; mta_table[i].tModel != 0 ; ++i)
		    if (mta_table[i].tEntry & val)
			{
			// check for attached units...
			for (u = 0; u < MTA_NUMDRV; u++)		/* loop thru units */
			    if (mta_dev.units[u].flags & UNIT_ATT)	/* if unit attached... */
				{ return ( sim_messagef(SCPE_ARG, "unit still attached: %d \n", u) ) ; }
			mta_model	= mta_table[i].tModel ;
			mta_simh	= mta_table[i].tEntry & MTA_TYPE_MASK ;
			mta_wc_mask	= mta_table[i].tWCmask ;
			mta_ma_mask	= mta_table[i].tMAmask ;
			mta_DIA_bits	= mta_table[i].tDiaStat ;
			mta_cmd_hi	= mta_table[i].tDoaHi ;

			// ?set # units here? [tMaxUnits]
			// ?set DoaHI mask

//	int		tModel ;	/*  Tape controller model #	*/
//	int		tMaxUnits ;	/*  Max units for this model	*/
//	int		tDoaHi ;
//	int		tDiaStat ;
//	int		tDoaMnt ;
//	int		tDoaDchB ;
//	int		tDobMntRes ;
//	int		tDobDchB ;
//	int		tDocRtn ;
//	int		tDicStat ;

			return ( SCPE_OK ) ;
			}
		sim_messagef( SCPE_ARG, "Unknown model number: %d \n", val ) ;
		return ( SCPE_OK ) ;
		}



		/*----------------------------------------------*/
		/*		   mta_dsp_model		*/
		/*----------------------------------------------*/

	static	t_stat mta_dsp_model (FILE * st, UNIT * uptr, int32 value, CONST void * desc)
		{
		if ((mta_simh & MTA_TYPE_MASK) == (value & MTA_TYPE_MASK))
			{ fprintf (st, "Model %d", mta_model ) ; }
		return (SCPE_IERR) ;
		}


#ifdef	__DOCUMENTATION__

			Major DG Magnetic Tape Drive Types
			==================================

			AOS[VS[II]]
Model	Codename	Name	Units	Address	DCHA	DCHB	BMC	Description / quirks
----	-----------	----	-----	------	----	----	---	--------------------
6020	standard	MTA	8	15	  Y	  -	 -	N/E single-density 7- or 9-track (556 or 800 BPI) (also Model 4030)
6026	dual mode	MTB						N/E dual-density 9-track (800/1600 BPI)
6123	uP  Slingshot		1	15	  Y	  -	 -	uP streamer
6125	N/E Slingshot	MTC	1					N/E streamer
6230	uP  Oasis
6231	N/E Oasis

4307	Anchovy		MTD	4	16	  Y	  Y	 Y	DIA 0B11 <000020> == 4307; 
									DIC 1B4  <004000> == BMC (rather than DCHA+DCHB)
									DOC 06666, DIC 1B3 <010000> == 4307 or 6300
6300	Albacore	MTD	4	16	  Y	  Y	 Y	DIA 1B11 <000020> == 6300
									DIC 1B4  <004000> == BMC (rather than DCHA+DCHB)
									DOC 06666, DIC 1B3 <010000> == 4307, 6299 or 6300

Notes:
	DG model numbers are decimal.
	N/E = Nova or Eclipse (and MV unless explicitly indicated otherwise)
	uP  = micro Products (microNova or microEclipse)
	4307, 6299 and 6300 are same 'family'.


Device Codes:

	022
	032
	042
	052
	062

  Consolidated AOS/VS [II] non-MTJ (non-Unicorn) controller types:
  (called "Eclipse-Bus Tape Units" in DG AOS/VS II documentation)

	Name	Model	Units
	----	-----	-----
	[MTA]	 403x	    8	original DG-branded Ampex and Wangco 1025/1037/1045 units
	 MTA	 6020       8	original DG-built 800 BPI 75 IPS drives
	 MTB	 6026       8	DG-built 800/1600 BPI dual density 75 IPS drives
	 MTC	 6125       1	DG-built 9-track "Screamer"
		 6231		cartridge tape
		 6311		cartridge tape
	 MTD	 4307       4	1600/6250 units
		 6299
		 6300
 */



SimH not-well-documented mag tape fixed

	ATTACH
		MTUF_F_TAR

		MTUF_F_FIXED
			-F -B 510

	ATTACH -F <tape_unit> <format> <filename>

	ATTACH	-A <append>
		-E <new + announce creation>
		-N <new>
		-R <read only>
		-F <format>


		<formats>

		SIMH       0,       sizeof (t_mtrlnt) - 1, sizeof (t_mtrlnt) },
		E11        0,       sizeof (t_mtrlnt) - 1, sizeof (t_mtrlnt) },
		TPC        UNIT_RO, sizeof (t_tpclnt) - 1, sizeof (t_tpclnt) },
		P7B        0,       0,                     0                 },
		AWS        0,       0,                     0                 },
		TAR        UNIT_RO, 0,                     0                 },
		ANSI       UNIT_RO, 0,                     0                 },
		FIXED      UNIT_RO, 0,                     0                 },


	The tape format can also be set with the SET command prior to ATTACH:

		SET <tape_unit> FORMAT=<format>
		ATT <tape_unit> <filename>

	The format of an attached file can be displayed with the SHOW command:

		SHOW <tape_unit> FORMAT


	maybe:	ATTACH <device> -S -B 510 <filename>

	Open SimH sets  uptr->recsize  by the -B option


	Proposed rev-independent enhancements:

		swap bytes (all modes)
		sequential file with optional record size

SimH 4 tape formats

    { "SIMH",       0,       sizeof (t_mtrlnt) - 1, sizeof (t_mtrlnt) },
    { "E11",        0,       sizeof (t_mtrlnt) - 1, sizeof (t_mtrlnt) },
    { "TPC",        UNIT_RO, sizeof (t_tpclnt) - 1, sizeof (t_tpclnt) },
    { "P7B",        0,       0,                     0                 },
    { "AWS",        0,       0,                     0                 },
    { "TAR",        UNIT_RO, 0,                     0                 },
    { "ANSI",       UNIT_RO, 0,                     0                 },
    { "FIXED",      UNIT_RO, 0,                     0                 },


SimH 3 tape formats

    { "SIMH",  MT_F_STD,            sizeof (t_mtrlnt) - 1 },    /* 0 = MTUF_F_STD */
    { "E11",   MT_F_E11,            sizeof (t_mtrlnt) - 1 },    /* 1 = MTUF_F_E11 */
    { "TPC",   MT_F_TPC | UNIT_RO,  sizeof (t_tpclnt) - 1 },    /* 2 = MTUF_F_TPC */
    { "P7B",   MT_F_P7B,            0                     },    /* 3 = MTUF_F_P7B */
    { "   ",   MT_F_TDF | UNIT_RO,  0                     },    /* 4 = MTUF_F_TDF (not implemented) */
    { "SIMH",  MT_F_EXT,            sizeof (t_mtrlnt) - 1 }     /* 5 = MTUF_F_EXT */




MTA characteristics:

	Device (controller) attributes
		model
			# units
		enable/disable
		tracing/debugging
		stop on error
		stop on not attached
	Unit attributes
		attach/detach
		byte swap
		sequential file
			block size
		[character translation]


#endif	// __DOCUMENTATION__


/************************************************************************/
/*                           end of NOVA_MTA.C                          */
/************************************************************************/
