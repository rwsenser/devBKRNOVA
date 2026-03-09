/************************************************************************/
/*                                                                      */
/*                           N O V A _ D Z P . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2019-2025, Wild Hare Computer Systems, Inc.,           */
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

/* nova_dzp.c: NOVA "Zebra" moving head disk contoller simulator


   DZP          Data General "Zebra", "Vulcan" and "Kismet" moving head disks
		Models 6060, 6061, 6067, 6122, 6160, 6161, 6214, plus
		Lotus model 700 (40 MB for IRIS)


fix	- 'dzp_admask' now set to 0077777 [DG] by default rather than 0177777 [Lotus].
fix	- SWAP_BYTE() macro failed due to 'C' int sign extension handling.
enh	- added global container file offset (for IRIS/<other> backup file use as disk file)
chg	- cancel non-seek/recal operations on clear (i.e. read/write)
fix?
fix	RDZRO modifier now properly recognized.
chg	device initially disabled.

2024-May-21
fix	- DCH MAP B status got lost in multi-sector transfers (dzp_ma B0 was cleared) 
int	- dev_dib changed to dzp_ctx

2024-Mar-20

int	- new common 'cpu_boot_dch()' used for booting.
chg	- removed autosize support (don't trust it at this point)
enh	- Lotus 700 40 MB disk support added for IRIS
chg	- 'dzp_admask' now used to mask DCH memory address since Lotus 7xx
	  controllers support 64KW addresses.  Device table should change
	  in future rev to update this automagically.

----------


chg	- dzp_boot() now takes device code from table.
chg	- DEV_DG_REG_DEF used for common DG register def.
chg	- DEV_DIB_DEF used for DIB def.

   ??-???-??    BKR     next phase
   24-Mar-19    BKR     initial release


To Do:
	. multi-block reads (?) (optimized]
	. optimize SimH fxread()/fxwrite()
	. read non-UNIT_RDZRO feof error handling
	. support container-file offset (per unit)


		DG Models 6060/6061/6067/6122/6160/6161/6214
		============================================


    DIA:  Read data transfer status

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15    Model
            :           :           :           :           :           :   -----
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|CFL|RWD|   seek done   |PAR|ISE|ECC|BSE|CYL|SSE|VFY|TIM|DLT|FLT|   6060/6061/6067/6122
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|CFL|RWD|seek dn| -   - |PAR|ISE|ECC|BSE|CYL|SSE|VFY|TIM|DLT|FLT|   6160/6161/6214
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        :               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DIA:  read memory address (alternate instruction mode 1)

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15    Model
            :           :           :           :           :           :   -----
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |LSB|                        memory address			|   6060/6061/6067/6122/6160/6161/6214
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        :               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DIA:  read first ECC word (alternate instruction mode 2)

 	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15    Model
            :           :           :           :           :           :   -----
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |                         first ECC word                        |   6060/6061/6067/6122/6160/6161/6214
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        :               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DOA:  specify command, drive and extended address

 	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15    Model
           :            :           :           :           :           :    -----
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|R/W|clear seek done|    command    | drive |     EMA MSB's     |   6060/6061/6067
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|R/W|clear seek done|    command    | 0 |DRV|     EMA MSB's     |   6122
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|R/W| clear | -   - |    command    | 0 |DRV|     EMA MSB's     |   6160/6161/6214
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        :               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DIB:  Read drive status

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15    Model
            :           :           :           :           :           :    -----
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|INV|RES|TSP|RDY|BSY|OFF|WRD| ID|ILA|ILC|PWR|UNS|POS|CLK|WRF|DFL|   6060/6061/6067/6122
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   - |RDY|BSY|   |WRD| -   -   -   -   - |POS|       |DFL|   6160/6161/6214
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        :               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DIB:  read extended memory address (alternate instruction mode 1)

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15    Model
            :           :           :           :           :           :   -----
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|BMC| -   -   -   -   -   -   -   -   -   - |     EMA MSB's     |   6060/6061/6067
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|BMC| -   -   -   - |SMB| -   -   -   - |CMB|     EMA MSB's     |   6122
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|BMC| FD| SIZE1 |HMB|SMB| SIZE2 | -   - |CMB|     EMA MSB's     |   6160/6161/6214
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        :               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DIB:  read second ECC word (alternate instruction mode 2)

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15    Model
            :           :           :           :           :           :   -----
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |                         second ECC word                       |   6060/6061/6067/6122/6160/6161/6214
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        :               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DOB:  specify memory address

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15    Model
            :           :           :           :           :           :   -----
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |LSB|                        memory address			|   6060/6061/6067/6122/6160/6161/6214
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        :               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DIC:  Read surface/sector/count

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15    Model
            :           :           :           :           :           :   -----
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|BMC|      surface      |  starting sector  |   -sector count   |   6060/6061/6067/6122/6160/6161/6214
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        :               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
 

    DOC:  specify cylinder (previous DOA specified a seek operation)

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15    Model
            :           :           :           :           :           :   -----
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   -   -   -   - |              cylinder                 |   6060/6061/6067/6122
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| DM|   DF  | -   -   - |              cylinder                 |   6160/6161/6214
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        :               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DOC:  specify surface/sector/count (previous DOA did not specify a seek operation)

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15    Model
            :           :           :           :           :           :   -----
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|BMC|      surface      |  starting sector  |   -sector count   |   6060/6061/6067/6122 (only DOC used)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   -   -   - |SMB| -   -   -   - |CMB| -   -   -   -   - |   6122           (1st DOC after non-seek DOA)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   -   - |HMB|SMB| -   -   -   - |CMB| -   -   -   -   - |   6160/6161/6214 (1st DOC after non-seek DOA)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        :               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


	Item	Description
	----	-------------------------------------------------

	command	0000	read			1000	trespass
		0001	recalibrate		1001	set alternate mode 1
		0010	seek			1010	set alternate mode 2
		0011	stop drive		1011	no operation
		0100	offset forward		1100	verify
		0101	offset reverse		1101	read buffers
		0110	write disable		1110	write
		0111	release			1111	format

	BMC	1 = BMC operation (DG also names this bit "MAP")
	clear	clear seek done on specified unit(s)
	CMB	Count  value's Most Significant bit
	DRV	drive (0 = unit 0, 1 = unit 1)
	EMA...	Extended Memory Address, Most Significant Bits (LSB is in DOB word) (BMC only)
	DM	Diagnostic Mode
	DF	Diagnostic Function
	FD	fixed disk (Kismet)
	HMB	Head   value's Most Significant bit ("surface")
	LSB	Least Significant Bit of EMA
	SMB	Sector value's Most Significant bit
	R/W	clear R/W Done condition

    controller

	BSE	bad sector,  bad sector flag was detected during a sector header check
	CFL	controller full,  drive command started by previous IOPulse or IORESET not sent to selected drive
	CYL	bad cylinder,  cylinder address error detected during a sector header check
	seek	drive 0-3 done,  the drive executed a positioner command, have rejected an illegal positioner command,
	DLT	data late,  data late (buffer overflow) (FIFO overflowed during read or underflowed during write)
	done	     have been trespassed upon, or have changed ready status
	ECC	data error
	FLT	any controller fault, or drive fault on drive currently selected by read/write channel
	ISE	illegal sector,  exceeded drive capacity
	PAR	parity error,  in transfer between controller and adapter (or BMC channel)
	RWD	read/write done,  initiated by IOStart, same as device Done flag
	SSE	surface/sector error,  head (surface) or sector error detected during sector header check
	TIM	timeout,  read/write timeout (1 second) (operation initiated by previous IOStart)
	VFY	verify error,  data error during verify operation

    unit

*	BSY	busy,  drive is busy executing a position command, or reporting an aborted seek orr trespass by the other processor
	CLK	clock fault,  the servo clock malfunctioned
	INV	invalid status,  invalid status, command channel is busy, and bits 5-6 and 8-15 should be ignored
	ID	disk ID,  0 = 6060/6061/6067, 1 = 6122 
	ILA	invalid address,  the surface or cylinder capacity of the drive was exceeded
	ILC	illegal command,  the drive received an illegal read/write or position command
	OFF	offset,  the positioner is offset forward or reverse
*	POS	positioner fault,  the head positioner malfunctioned
	PWR	power fault,  the power supply malfunctioned
*	RDY	ready,  drive ready to accept commands
	RES	reserved,  drive reserved by other processor
	TSP	trespassed,  one of the drives was trespassed upon by the other processor
	UNS	pack unsafe,  a condition occurred which imperiled the heads and pack
*	WRD	write disable,  the write circuits are disabled
	WRF	write fault,  the write or head select circuits malfunctioned
*	DFL	drive fault,  any of the fault bits (8-14)

* = 6160/6161/6214 drive status bits (small subset of full 6060/6061/6067 status bits)

	SIZE1	size tables: drive 0: DIB<2,6> = 0 0: 147MB, 0 1: 600MB, 1 0: 73MB, 1 1: ???MB ("reserved by DG")
	SIZE2	size tables: drive 1: DIB<3,7> = 0 0: 147MB, 0 1: 600MB, 1 0: 73MB, 1 1: ???MB ("reserved by DG")


	STRT	set   BUSY
		clear DONE
		start following operations: read, write, format, read buffers, and verify

	CLR	clear BUSY
		clear DONE
		stops all data transfer operations

	IOPLS	(BUSY and DONE unaffected)
		start following operations: seek, recalibrate, offset, stop, write, disable, release, and trespass


	DG 6060/6061/6067
		. original DG "Zebra" drive (24 sectors/track)

	DG 6122
		. extra sector bit compared to 606x series
		. extra DOC "mode" compared to 606x series
		. 35 sectors/track vs. 24 in original Zebra
		. 35 sectors per transfer vs 32
		. (what about cylinder overflow handling?)
		. Vulcan drive
		. supports only two drives (rather than four)


    Notes:
		Disk drives manufactured by DG
		Top loading disk packs
		code-named "Zebra"
		6060	 96 MB
		6061	190 MB
		6067	 50 MB
		code-named "Vulcan"
		6067	277 MB

		primary device code: 027
		priority mask bit:     7


	CLR	clear BUSY
		clear DONE
		abort any I/O transfer
		clears transfer status (DIA) fault bits 6-15
		clear R/W done
		clears drive attention flags
		clears interrupt mask
		clears interrupt
		[clear alternate mode?]

	STRT	set   BUSY
		clear DONE
		clear interrupt request
		clear data transfer status (DIA) fault bits 6-15
		initiate command: read, write, format, read buffers, verify

	IOPLS	set control full flag
		(do not modify BUSY or DONE)
		initiate command: recal, seek, stop, offset, disable, release, trespass, exam controller RAM


	IORST	set memory address to 0
		set command to 0
		set ssc to 0
		perform device CLR



	command	0000	read			STRT
		0001	recalibrate	        IOPLS
		0010	seek		        IOPLS
		0011	stop drive	        IOPLS (1)
		0100	offset forward	        IOPLS (1)
		0101	offset reverse	        IOPLS (1)
		0110	write disable	        IOPLS (1)
		0111	release		        IOPLS (1)
		1000	trespass                IOPLS (1)
		1001	set alternate mode 1     - 
		1010	set alternate mode 2     - 
		1011	no operation             -    (2)
		1100	verify                  STRT
		1101	read buffers            STRT
		1110	write                   STRT
		1111	format                  STRT

		(1) ignored command
		(2) examine RAM for some 3rd-party controllers

		EMA (Extended Memory Address) is ignored, for use only with BMC
		MAP bit may be supported

		surface (head) overflow does not increment surface (head) counter
		sector indicates sector immediately following the last which was transferred
		no overlapped seeks in current implementation (command channel full flag is set for seeks/recals)
		a command other than alternate mode or IORST will clear alternate mode
		write disable function not supported (no-op)
		trespass and release not supported (no-ops)
		seek and recal sets command channel full flag, so no overlapped seeks implied
		read/write timeout not supported
		note that active read/write/verify/readheaders request disables drive attention interrupts
		we abort outstanding seek/recal if read/write/... issued to seeking drive

command
memory address
ssc
alt mode (or mode: 0, 1, 2)

controller status
unit status: [attached] ready (B3), busy? (B4), cylinder error or surface (head) exceeded (B8)


		support secret largest drive (512 MB)?
		support Zetaco or Spectra controller?
		support user-defined drive geometry?

	internal consistency/sanity check errors

		9999	aborting invalid I/O operation
		8888	unknown/invalid dzp_svc function
		7777	unknown/illegal dzp_svc function
 */

#define	_NOVA_DZP_C_

#include "nova_defs.h"
#include "nova_cpu.h"

					/*------------------------------*/
					/*	       DZP		*/
					/*				*/
					/*  DG 6060/6061/6067/6122	*/
					/*  (Lotus 710 simplified)	*/
					/*  (Zetaco SCZ-2)		*/
					/*------------------------------*/

#define	DZP_SECT_BSIZE	512


		/*--------------------------------------*/
		/*	       DOA command word		*/
		/*--------------------------------------*/

#define	DZP_C_RWDN	DG_BIT0			/*  read/write done		*/
#define	DZP_C_SKDN0	DG_BIT1			/*  seek done, drive 0		*/
#define	DZP_C_SKDN1	DG_BIT2			/*             drive 1		*/
#define	DZP_C_SKDN2	DG_BIT3			/*             drive 2		*/
#define	DZP_C_SKDN3	DG_BIT4			/*             drive 3		*/
#define	DZP_C_ATTN	(DZP_C_SKDN0 | DZP_C_SKDN1 | DZP_C_SKDN2 | DZP_C_SKDN3)	 /*  drive attention mask	*/
#define	DZP_C_DRIVE	(DG_BIT9 | DG_BIT10)	/*  disk drive number		*/


		/*--------------------------------------*/
		/*    DIA, mode 0 - transfer status	*/
		/*--------------------------------------*/

#define	DZP_S_FULL	DG_BIT0			/*  controller full		*/
#define	DZP_S_RWDONE	DG_BIT1			/*  operation done		*/
#define	DZP_S_SEEKDN	DG_BIT2			/*  seek done bits		*/
#define	  DZP_S_SEEK0	DG_BIT2			/*		drive 1		*/
#define	  DZP_S_SEEK1	DG_BIT3			/*		drive 2		*/
#define	  DZP_S_SEEK2	DG_BIT4			/*		drive 2		*/
#define	  DZP_S_SEEK3	DG_BIT5			/*		drive 3		*/
#define	DZP_S_SEEKMSK	(DZP_S_SEEK0 | DZP_S_SEEK1 | DZP_S_SEEK2 | DZP_S_SEEK3)	/* mask for 4 seek bits	*/
#define	DZP_S_PAR_ERR	DG_BIT6			/*  parity error in cmd xfer	*/
#define	DZP_S_SECT_ERR	DG_BIT7			/*  bad sect address		*/
#define	DZP_S_ECC_ERR	DG_BIT8			/*  ECC error			*/
#define	DZP_S_BAD_ERR	DG_BIT9			/*  bad sector flag detected	*/
#define	DZP_S_CYL_ERR	DG_BIT10		/*  cylinder address error	*/
#define	DZP_S_SFC_ERR	DG_BIT11		/*  surface address error	*/
#define	DZP_S_VER_ERR	DG_BIT12		/*  verify disk/memory error	*/
#define	DZP_S_TIME_ERR	DG_BIT13		/*  read/write timeout		*/
#define	DZP_S_LATE_ERR	DG_BIT14		/*  data late error		*/
#define	DZP_S_ERROR	DG_BIT15		/*  controller error		*/

#define	DZP_S_EFLAGS	(DZP_S_PAR_ERR | DZP_S_SECT_ERR | DZP_S_ECC_ERR | DZP_S_CYL_ERR | DZP_S_SFC_ERR | DZP_S_VER_ERR | DZP_S_TIME_ERR | DZP_S_LATE_ERR)
#define	DZP_S_TFLAGS	(DZP_S_PAR_ERR | DZP_S_SECT_ERR | DZP_S_ECC_ERR | DZP_S_CYL_ERR | DZP_S_SFC_ERR | DZP_S_VER_ERR |                  DZP_S_LATE_ERR)

#define	DZP_S_ERWFLAGS	(DZP_S_PAR_ERR | DZP_S_SECT_ERR | DZP_S_ECC_ERR |                 DZP_S_SFC_ERR | DZP_S_VER_ERR | DZP_S_TIME_ERR | DZP_S_LATE_ERR)


		/*--------------------------------------*/
		/*	      DIB - unit status		*/
		/*--------------------------------------*/

#define	DZP_B_INVALID	DG_BIT0			/*  command channel is busy	*/
#define	DZP_B_RESERVED	DG_BIT1			/*  drive reserved by other CPU	*/
#define	DZP_B_TRESPASS	DG_BIT2			/*  a drive was trespassed on	*/
#define	DZP_B_READY	DG_BIT3			/*  drive is ready for commands	*/
#define	DZP_B_BUSY	DG_BIT4			/*  drive busy 			*/
#define	DZP_B_OFFSET	DG_BIT5			/*  positioner is offset +/-	*/
#define	DZP_B_WRTPROT	DG_BIT6			/*  drive is write protected	*/
#define	DZP_B_VULCAN	DG_BIT7			/*  Vulcan drive DIB status bit	*/
#define	DZP_B_ADD_ERR	DG_BIT8			/*  bad cylinder or head address*/
#define	DZP_B_BAD_CMD	DG_BIT9			/*  illegal read/write/pos cmd	*/
#define	DZP_B_PWR_FLT	DG_BIT10		/*  power fault			*/
#define	DZP_B_UNSAFE	DG_BIT11		/*  pack unsafe			*/
#define	DZP_B_POS_FLT	DG_BIT12		/*  positioner fault		*/
#define	DZP_B_CLK_FLT	DG_BIT13		/*  clock fault			*/
#define	DZP_B_WRT_FLT	DG_BIT14		/*  write fault			*/
#define	DZP_B_ERROR	DG_BIT15		/*  drive error			*/

#define	DZP_B_EFLAGS	(DZP_B_INVALID | DZP_B_ADD_ERR | DZP_B_BAD_CMD | DZP_B_PWR_FLT | DZP_B_UNSAFE | DZP_B_POS_FLT | DZP_B_CLK_FLT | DZP_B_WRT_FLT)



		/*--------------------------------------*/
		/*	      DG disk commands		*/
		/*--------------------------------------*/

#define	CMD_READ		 0
#define	CMD_RECAL		 1
#define	CMD_SEEK		 2
#define	CMD_STOP_DRIVE		 3
#define	CMD_OFFSET_PLUS		 4
#define	CMD_OFFSET_MINUS	 5
#define	CMD_WRITE_DISABLE	 6
#define	CMD_RELEASE		 7
#define	CMD_TRESPASS		 8
#define	CMD_SET_MODE_1		 9
#define	CMD_SET_MODE_2		10
#define	CMD_NO_OP		11
#define	CMD_VERIFY		12
#define	CMD_READ_BUFFERS	13
#define	CMD_WRITE		14
#define	CMD_FORMAT		15


		/*  optimize this, then account for Lotus 7xx controllers...  */

#define	DRIVE_MODEL		(DZP_U_MODEL)

#define	DRIVE_ZEBRA		((DRIVE_MODEL == 6060) || (DRIVE_MODEL == 6061) || (DRIVE_MODEL == 6067) || (DRIVE_MODEL == 571)|| (DRIVE_MODEL == 70040))
#define	DRIVE_VULCAN		 (DRIVE_MODEL == 6122)
#define	DRIVE_KISMET		((DRIVE_MODEL == 6160) || (DRIVE_MODEL == 6161))
#define	DRIVE_KISMET2		 (DRIVE_MODEL == 6214)


		/*--------------------------------------*/
		/*	       disk functions		*/
		/*--------------------------------------*/
								
#define	DZP_GET_CMD(x)		(((x) >> 7) & 000017)	/*  function from command word  */
#define DZP_GET_UNIT(x)		(((x) >> 5) & 000003)	/*  unit number from cmd word	*/

#define	DZP_GET_CYL(x)		((x) & 017777)		/* (DOC) cylinder from command word */
#define	DZP_GET_SURF		( (((dzp_ssc) >> 10) & 037) | (((dzp_ema & DZP_U_EMAMASK) >> 6) & 040) ) /*  get surface (head)  */
#define	DZP_GET_SECT		( (((dzp_ssc) >>  5) & 037) | (((dzp_ema & DZP_U_EMAMASK) >> 5) & 040) ) /*  get sector */
#define	DZP_GET_CNT		(  ((dzp_ssc)        & 037) |   (dzp_ema & DZP_U_EMAMASK        & 040) ) /*  get count  */

#define	DZP_GET_MAP		((dzp_ma & 0100000) ? 1 : 0)


	/* drive configuration access */

#define	DZP_U_MODEL		(drvp->tModel)
#define	DZP_U_CYLS		(drvp->tCylinders)
#define	DZP_U_SURFS		(drvp->tSurfaces)
#define	DZP_U_SECTS		(drvp->tSectors)
#define	DZP_U_XFER		(drvp->tXfer)
#define	DZP_U_ID		(drvp->tId)
#define	DZP_U_EMAMASK		(drvp->tEmask)
#define	DZP_U_SIZE		(drvp->tSize)

	/* unit data access */

#define	DRIVE_FLAGS		(uptr->flags)
#define	DRIVE_STATUS		(uptr->u3)
#define	DRIVE_CYL		(uptr->u4)
#define	DRIVE_FUNCTION		(uptr->u5)


#define	SET_SEEKING( s )	SET_BITS( dzp_seeking , s ) ; \
				CLR_BITS( dzp_status , s ) ; \
				CLR_BITS( DRIVE_STATUS, (DZP_B_READY | DZP_B_EFLAGS | DZP_B_ERROR | DZP_B_OFFSET) ) ; \
				SET_BITS( DRIVE_STATUS, (DZP_B_BUSY) ) ;

#define	CLEAR_SEEKING( s )	CLR_BITS( dzp_seeking , s ) ; \
				SET_BITS( dzp_status , s ) ; \
				SET_BITS( DRIVE_STATUS, (DZP_B_READY) ) ; \
				CLR_BITS( DRIVE_STATUS, (DZP_B_BUSY)  ) ;

#define	DZP_UPDATE_SSC( surf, sect, count ) \
			dzp_ssc = (S_word)     ((surf & 037) << 10) | ((sect & 037) << 5) | (count & 037) ; \
			dzp_ema	= (S_word) ( ((((surf & 040) <<  6) | ((sect & 040) << 5) | (count & 040)) & DZP_U_EMAMASK) | (dzp_ema & (~DZP_U_EMAMASK)) ) ;

#define DZP_NUMDR       4                               /* # drives */
#define DZP_NUMWD       256                             /* words/sector */

	/* disk unit [drive] flags */

#define	UNIT_V_SWAP	(UNIT_V_UF + 0)			/* swap bytes */
#define	UNIT_V_RDZRO	(UNIT_V_UF + 1)			/* read '0's if valid disk block read but file not that large */
#define UNIT_V_DTYPE    (UNIT_V_UF + 2)                 /* disk type */
#define UNIT_M_DTYPE    017				/* drive type mask (up to 16. different types) */

#define	UNIT_SWAP	(1u           << UNIT_V_SWAP )
#define	UNIT_RDZRO	(1u           << UNIT_V_RDZRO)
#define UNIT_DTYPE	(UNIT_M_DTYPE << UNIT_V_DTYPE)

#define GET_DTYPE(x)    (((x) >> UNIT_V_DTYPE) & UNIT_M_DTYPE)

/* UNIT_BUFABLE is SimH global definition */

#define DZP_TRACE(x)    (dzp_trace & (1<<(x)))
#define DZP_TRACE_FP    stderr

#define	TRC_DZP_INST	DZP_TRACE(0)		/*  1	I/O instructions	*/
#define	TRC_DZP_FUNC	DZP_TRACE(1)		/*  2	command functions	*/
#define	TRC_DZP_IO	DZP_TRACE(2)		/*  4	read/write operations	*/
#define	TRC_DZP_SEEK	DZP_TRACE(3)		/*  8	seek operations		*/
#define	TRC_DZP_SECT	DZP_TRACE(4)		/* 16	read/write sector progress */


#define	TRC_DZP_BLOG(x)	{ if (TRC_DZP_INST) { fprintf(DZP_TRACE_FP,"  %-14s  ",(x) ) ; fflush(DZP_TRACE_FP) ; } }


static	int32	dzp_instr	(DEVICE * dptr, int32 pulse, int32 code, int32 AC);
static 	t_stat	dzp_svc		(UNIT *uptr);
static 	t_stat	dzp_reset	(DEVICE *dptr);
static 	t_stat	dzp_attach	(UNIT *uptr, CONST char *cptr);
static 	t_stat	dzp_detach	(UNIT *uptr);
static 	t_stat	dzp_set_size	(UNIT *uptr, int32 val, CONST char *cptr, void *desc);



static	int32	dzp_cmd		= 0 ;		/* command word */
static	int32	dzp_status	= 0 ;		/* controller status */
static	int32	dzp_mode	= 0 ;		/* current mode: 0 = regular, 1 = alt mode 1, 2 = alt mode 2 */
static	int32	dzp_ma		= 0 ;		/* memory address */
static	int32	dzp_ema		= 0 ;		/* EMA - extended memory address + Vulcan sector high bits */
static	int32	dzp_ssc		= 0 ;		/* (DOC) surface/sector/count word */
static	int32	dzp_seeking	= 0 ;
static	int32	dzp_doc_cnt	= 0 ;
static	int32	dzp_cyl		= 0 ;

static	int32	dzp_cyl_mask	= 0x03FF ;	/* default 10-bit cylinder addresses */

static	int32	dzp_swait	= 1000 ;	/* seek latency */
static	int32	dzp_rwait	= 1000 ;	/* rotate latency */
static	int32	dzp_map		= 0 ;		/* DCH map 0=A 1=B */
static	int32	dzp_trace	= 0 ;		/* debug/trace flags */
static	int32	dzp_admask	= 0077777 ;	/* memory address (DOB/DIB) mask */
						/* [possibly 0177777 for Lotus controllers] */
static	int32	dzp_stopioe	= 0 ;		/* stop on error */

static	int32	dzp_file_offset	= 0 ;		/* [global] container file optional offset (for IRIS, other backup util's) */


#define TYPE_6060 	 0		//### conforms to device table entry numbers below...
#define TYPE_6061	 1
#define TYPE_6067	 2
#define TYPE_6122	 3
#define	TYPE_571	 4		/* secret, customizable Zebra configuration */
#define TYPE_6160	 5
#define TYPE_6161	 6
#define TYPE_6214	 7
#define	TYPE_70040	 8

#define	TYPE_DFLT	TYPE_6060
#define	SIZE_DFLT	(19 * 24 * 411 * DZP_NUMWD)


struct drvtyp
	{
	int32	tModel ;		/*  DG model number		*/
	int32	tUnits ;		/*  max units			*/
	int32	tCylinders ;		/*  unit cylinders		*/
	int32	tSurfaces ;		/*  unit surfaces (heads)	*/
	int32	tSectors ;		/*  unit sectors		*/
	int32	tXfer ;			/*  unit sectors/xfer		*/
	int32	tMcylinders ;		/*  max cylinders		*/
	int32	tMsurfaces ;		/*  max surfaces (heads)	*/
	int32	tMsectors ;		/*  max sectors			*/
	int32	tMxfer ;		/*  max sectors/xfers		*/
	int32	tId ;			/*  unit 0 ID bits (Kismet/2)	*/
	int32	tEmask ;		/*  EMA mask			*/
	int32	tSize ;			/*  total block count		*/
	} ;


static struct drvtyp drv_tab[] =
	{
/*						_____________________________   ____________________________
					       /       model definition	     \ /        max possible	    \	DIB ID	  EMA
Entry	Name	  Size	   Model      Units   |	 cyls	surfs   sects	xfer  |	cyls	surfs   sects	xfer |	  word	  Mask	         Size (words)
-----	----	 -----	   -----      -----	-----	-----	-----	----	----	-----	-----	----	------	------	 --------------------------  */
/* 0 	Zebra	    96 */ { 6060,	4,	 411,	19,	24,	32,	1024,	32,	32,	32,	     0,	     0,	(19 * 24 *  411 * DZP_NUMWD) },
/* 1 	2/Zebra	   192 */ { 6061,	4,	 815,	19,	24,	32,	1024,	32,	32,	32,	     0,	     0,	(19 * 24 *  815 * DZP_NUMWD) },
/* 2 	Zebra2	    50 */ { 6067,	4,	 815,	 5,	24,	32,	1024,	32,	32,	32,	     0,	     0,	( 5 * 24 *  815 * DZP_NUMWD) },
/* 3	Vulcan	   277 */ { 6122,	2,	 815,	19,	35,	64,	2048,	32,	64,	32,	000400,	002040,	(19 * 35 *  815 * DZP_NUMWD) },
/* 4	custom Zebra   */ {  571,	4,	1024,	32,	32,	32,	1024,	32,	32,	32,	     0,	     0, (32 * 32 * 1024 * DZP_NUMWD) },
/* 5	Kismet I    73 */ { 6160,	2,	 823,    5,	35,	64,	2048,	64,	64,	64,	020000,	006040,	( 5 * 35 *  823 * DZP_NUMWD) },
/* 6	Kismet I   143 */ { 6161,	2,	 823,   10,	35,	64,	2048,	64,	64,	64,	000000,	006040,	(10 * 35 *  823 * DZP_NUMWD) },
/* 7	Kismet II  602 */ { 6214,	2,	 843,	40,	35,	64,	2048,	64,	64,	64,	001000,	006040,	(40 * 35 *  843 * DZP_NUMWD) },
/* 8 	Lotus 700   40 */ {70040,	4,	 442,	 5,	32,	32,	1024,	32,	32,	32,	     0,      0,	( 5 * 32 *  442 * DZP_NUMWD) }
	} ;

// add:	MA_MASK			15/16 bit mask for DCH transfers (DG = 15 bits, Lotus = 16 bits)
//	tresspass/release	DG = yes, Lotus = no


/* DZP data structures
**
**	dzp_dev		DZP device descriptor
**	dzp_ctx		DZP device information block (dzp_dib name used by code below)
**	dzp_unit	DZP unit list
**	dzp_reg		DZP register list
**	dzp_mod		DZP modifier list
*/


DEV_DIB_DEF( dzp_ctx, DEV_DZP, DG_MSK_BIT_DZP, INT_DZP, dzp_instr )


static UNIT dzp_unit[] =
	{
	{ UDATA (&dzp_svc, (UNIT_FIX | UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE | (TYPE_DFLT << UNIT_V_DTYPE)), SIZE_DFLT) },
	{ UDATA (&dzp_svc, (UNIT_FIX | UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE | (TYPE_DFLT << UNIT_V_DTYPE)), SIZE_DFLT) },
	{ UDATA (&dzp_svc, (UNIT_FIX | UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE | (TYPE_DFLT << UNIT_V_DTYPE)), SIZE_DFLT) },
	{ UDATA (&dzp_svc, (UNIT_FIX | UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE | (TYPE_DFLT << UNIT_V_DTYPE)), SIZE_DFLT) }
	} ;


static REG dzp_reg[] =
	{
	DEV_DG_REG_DEF( dzp_ctx, INT_V_DZP )

	{ ORDATA ( STATUS  , dzp_status , 16 ) },
	{ ORDATA ( MA	   , dzp_ma     , 16 ) },
	{ ORDATA ( MAMASK  , dzp_admask , 16 ) },
	{ DRDATA ( TRACE   , dzp_trace  , 32 ), PV_RSPC },
	{ DRDATA ( STIME   , dzp_swait  , 24 ), (REG_NZ | PV_RCOMMA) },
	{ DRDATA ( RTIME   , dzp_rwait  , 24 ), (REG_NZ | PV_RCOMMA) },
	{ FLDATA ( STOP_IOE, dzp_stopioe,  0 ) },

	{ DRDATA ( COMMAND , dzp_cmd     , 16 ), (REG_NZ | PV_RCOMMA) },
	{ DRDATA ( MODE    , dzp_mode    , 16 ), (REG_NZ | PV_RCOMMA) },
	{ DRDATA ( EMA     , dzp_ema     , 16 ), (REG_NZ | PV_RCOMMA) },
	{ ORDATA ( SSC	   , dzp_ssc     , 16 )                       },
	{ DRDATA ( DOC.CNT , dzp_doc_cnt , 16 ), (REG_NZ | PV_RCOMMA) },
	{ DRDATA ( CYL     , dzp_cyl     , 16 ), (REG_NZ | PV_RCOMMA) },
	{ ORDATA ( CYL.MASK, dzp_cyl_mask, 16 )                       },
	{ DRDATA ( MAP     , dzp_map     , 1  ), (REG_NZ | PV_RCOMMA) },

	{ DRDATA ( FILE.OFFSET, dzp_file_offset, 32), PV_RSPC },

	/* secret disk geometry items for custom Model 571 configurations
	** (standard Zebra only, not 6122 or 6160/6161/6214)
	*/
	{ DRDATA ( XCYLINDERS, drv_tab[TYPE_571].tCylinders, 32), (REG_NZ | PV_RCOMMA) },
	{ DRDATA ( XSURFACES , drv_tab[TYPE_571].tSurfaces , 32), (REG_NZ | PV_RCOMMA) },
	{ DRDATA ( XSECTORS  , drv_tab[TYPE_571].tSectors  , 32), (REG_NZ | PV_RCOMMA) },
	{ DRDATA ( XTRANSFER , drv_tab[TYPE_571].tXfer     , 32), (REG_NZ | PV_RCOMMA) },
	{ DRDATA ( XCAPACITY , drv_tab[TYPE_571].tSize     , 32), (REG_NZ | PV_RCOMMA) },

	{ NULL }
	} ;


static MTAB dzp_mod[] =
	{
//###	   mask	                    match			              pstring  mstring  valid   disp
	{ (UNIT_DTYPE | UNIT_ATT), ((TYPE_6060  << UNIT_V_DTYPE) | UNIT_ATT),  "6060" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), ((TYPE_6061  << UNIT_V_DTYPE) | UNIT_ATT),  "6061" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), ((TYPE_6067  << UNIT_V_DTYPE) | UNIT_ATT),  "6067" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), ((TYPE_6122  << UNIT_V_DTYPE) | UNIT_ATT),  "6122" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), ((TYPE_6160  << UNIT_V_DTYPE) | UNIT_ATT),  "6160" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), ((TYPE_6161  << UNIT_V_DTYPE) | UNIT_ATT),  "6161" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), ((TYPE_6214  << UNIT_V_DTYPE) | UNIT_ATT),  "6214" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), ((TYPE_571   << UNIT_V_DTYPE) | UNIT_ATT),   "571" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), ((TYPE_70040 << UNIT_V_DTYPE) | UNIT_ATT), "70040" , NULL   , NULL },

	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6060   << UNIT_V_DTYPE)            ,  "6060" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6061   << UNIT_V_DTYPE)            ,  "6061" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6067   << UNIT_V_DTYPE)            ,  "6067" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6122   << UNIT_V_DTYPE)            ,  "6122" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6160   << UNIT_V_DTYPE)            ,  "6160" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6161   << UNIT_V_DTYPE)            ,  "6161" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6214   << UNIT_V_DTYPE)            ,  "6214" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_571    << UNIT_V_DTYPE)            ,   "571" , NULL   , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_70040  << UNIT_V_DTYPE)            , "70040" , NULL   , NULL },

	{ (UNIT_DTYPE)           , (TYPE_6060   << UNIT_V_DTYPE)            , NULL    ,  "6060", &dzp_set_size, NULL, NULL, "Model 6060 Zebra       96 MB" }, 
	{ (UNIT_DTYPE)           , (TYPE_6061   << UNIT_V_DTYPE)            , NULL    ,  "6061", &dzp_set_size, NULL, NULL, "Model 6061 Zebra      192 MB" },
	{ (UNIT_DTYPE)           , (TYPE_6067   << UNIT_V_DTYPE)            , NULL    ,  "6067", &dzp_set_size, NULL, NULL, "Model 6067 Zebra       50 MB" },
	{ (UNIT_DTYPE)           , (TYPE_6122   << UNIT_V_DTYPE)            , NULL    ,  "6122", &dzp_set_size, NULL, NULL, "Model 6122 Vulcan     277 MB" },
	{ (UNIT_DTYPE)           , (TYPE_6160   << UNIT_V_DTYPE)            , NULL    ,  "6160", &dzp_set_size, NULL, NULL, "Model 6160 Kismet I    73 MB" },
	{ (UNIT_DTYPE)           , (TYPE_6161   << UNIT_V_DTYPE)            , NULL    ,  "6161", &dzp_set_size, NULL, NULL, "Model 6161 Kismet I   143 MB" },
	{ (UNIT_DTYPE)           , (TYPE_6214   << UNIT_V_DTYPE)            , NULL    ,  "6214", &dzp_set_size, NULL, NULL, "Model 6214 Kismet II  602 MB" },
	{ (UNIT_DTYPE)           , (TYPE_571    << UNIT_V_DTYPE)            , NULL    ,   "571", &dzp_set_size, NULL, NULL, "custom Zebra disk       ? MB" },
	{ (UNIT_DTYPE)           , (TYPE_70040  << UNIT_V_DTYPE)            , NULL    , "70040", &dzp_set_size, NULL, NULL, "Lotus 700 [IRIS]       40 MB" },

	/* (these should be unit-specific, eh?) */

	{ UNIT_SWAP              , UNIT_SWAP                                , "swap"  ,        "swap", NULL, NULL, NULL, ". . .  swap data bytes"                 },
	{ UNIT_SWAP              , 0                                        , NULL    ,      "noswap", NULL, NULL, NULL, "do not swap data bytes [DEFAULT]"       },
	{ UNIT_RDZRO             , UNIT_RDZRO                               , "rdzro" ,   "readzeros", NULL, NULL, NULL, ". . .  read zeros"                      },
	{ UNIT_RDZRO             , 0                                        , NULL    , "noreadzeros", NULL, NULL, NULL, "do not read zeros [DEFAULT]"            },
	{ UNIT_BUFABLE           , UNIT_BUFABLE                             , "buffer",      "buffer", NULL, NULL, NULL, ". . .  buffer file in memory"           },
	{ UNIT_BUFABLE           , 0                                        , NULL    ,    "nobuffer", NULL, NULL, NULL, "do not buffer file in memory [DEFAULT]" },

	{ 0 }
	};


DEVICE dzp_dev =
	{
	"DZP",			/* device name */
	dzp_unit,		/* device unit table pointer */
	dzp_reg,		/* device registers */
	dzp_mod,		/* device modifiers */
	DZP_NUMDR,		/* number of units */
	 8,			/* address radix */
	30,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	16,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	dzp_reset,		/* reset   routine */
	cpu_boot_dch,		/* boot    routine */
	dzp_attach,		/* attach  routine */
	dzp_detach,		/* detach  routine */
	&dzp_ctx,		/* 'context' pointer */
	(DEV_DISABLE | DEV_DIS)	/* flags - device initially disabled */
	} ;


		/* update geometry of secret customizable Zebra drive */

	static void dzp_update_571( void )
		{
		//	{ DRDATA ( XCYLINDERS, drv_tab[TYPE_571].tCylinders, 32), (REG_NZ | PV_RCOMMA) },
		//	{ DRDATA ( XSURFACES , drv_tab[TYPE_571].tSurfaces , 32), (REG_NZ | PV_RCOMMA) },
		//	{ DRDATA ( XSECTORS  , drv_tab[TYPE_571].tSectors  , 32), (REG_NZ | PV_RCOMMA) },

		drv_tab[TYPE_571].tSize = drv_tab[TYPE_571].tCylinders * drv_tab[TYPE_571].tSurfaces * drv_tab[TYPE_571].tSectors * DZP_NUMWD ;
		}


/* Reset routine */

static t_stat dzp_reset (DEVICE * dptr)
	{
	int32	u ;
	UNIT *	uptr ;

	dzp_cmd		= 0 ;			/* command word */
	dzp_ma		= 0 ;			/* memory address */
	dzp_ema		= 0 ;			/* EMA bits */
	dzp_ssc		= 0 ;
	dzp_mode	= 0 ;
	dzp_doc_cnt	= 0 ;
	dzp_status	= 0 ;			/* status register */
	dzp_map		= 0 ;			/* DCH map 0=A 1=B */
	dzp_seeking	= 0 ;
	dzp_cyl		= 0 ;
	dzp_ssc		= 0 ;

	DEV_CLR_BUSY( INT_DZP ) ;		/*  clear busy    */
	DEV_CLR_DONE( INT_DZP ) ;		/*  clear done    */
	DEV_UPDATE_INTR ;        		/*  update ints    */

	for (u = 0 ; u < DZP_NUMDR ; u++)
		{				 /* loop thru units */
		uptr = dzp_dev.units + u ;
		sim_cancel (uptr) ;		/* cancel activity */
		DRIVE_STATUS = DRIVE_CYL = DRIVE_FUNCTION = 0 ;
		}
	dzp_update_571() ;			/* (in case user changed secret geometry) */
	return ( SCPE_OK ) ;
	}


	static const char * dzp_cmd_name( int cmd )
		{
		static const char * cmd_names[16] =
			{
			"read",		"recalibrate",		"seek",			"stop drive",
			"offset +",	"offset -",		"write disable",	"release",
			"trespass",	"set alt mode 1",	"set alt mode 2",	"no op",
			"verify",	"read buffers",		"write",		"format"
			} ;

		return ( cmd_names[(cmd & 0x0F)] ) ;
		}


		/*----------------------------------------------*/
		/*		  dzp_unit_status		*/
		/*----------------------------------------------*/

	static int dzp_unit_status( DEVICE * dptr, UNIT * uptr /* int unit */)
		{
//		int32		dtype ;
//		struct drvtyp *	drvp ;

		/*------------------------------------------------------*/
		/*  Update unit status.					*/
		/*							*/
		/*  Clear unit Busy, Ready and Error flags.		*/
		/*  if file attached exists then set Ready.		*/
		/*  if unit active then clear READY & set BUSY		*/
		/*  if DG61xx then set 35SECTOR flag			*/
		/*  if any EFLAGS set then set DZP_B_ERROR		*/
		/*------------------------------------------------------*/

//		dtype	= GET_DTYPE (uptr->flags) ;
//		drvp	= &drv_tab[ dtype ] ;

		CLR_BITS( DRIVE_STATUS, (DZP_B_ERROR | DZP_B_READY /* retain DZP_B_BUSY */) ) ;
		if (DRIVE_FLAGS & UNIT_ATT)
		   if ( ! (DRIVE_STATUS & DZP_B_BUSY) )
			{ SET_BITS( DRIVE_STATUS, (DZP_B_READY) ) ; }
		if (DRIVE_STATUS & DZP_B_EFLAGS)
			{ SET_BITS( DRIVE_STATUS, (DZP_B_ERROR) ) ; }
		/*  following are non-error flags...		*/
		/* (procedure 'dzp_dib()' will set appropriate unit ID/status bits) */
//###
//#
		if ( (DRIVE_STATUS & DZP_B_BUSY) )
			SET_BITS( DRIVE_STATUS, (DRIVE_STATUS | DZP_B_READY) ) ;
//#
//###
		return ( DRIVE_STATUS ) ;
		}	/*  end of 'dzp_unit_status'  */


		/*----------------------------------------------*/
		/*		dzp_controller_status		*/
		/*----------------------------------------------*/

	static S_word dzp_controller_status( DEVICE * dptr, UNIT * uptr /* int unit */)
		{
		S_word		cstatus ;

		/*----------------------------------------------*/
		/*  Update disk controller status.		*/
		/*						*/
		/*  preserve EFLAGS				*/
		/*  set EFLAGS based on controller EFLAGS or'ed	*/
		/*	with unit ERROR flag			*/
		/*  update unit status				*/
		/*  udpate Done based on RWDONE			*/
		/*----------------------------------------------*/

		cstatus	= (S_word) dzp_status ;
		CLR_BITS( cstatus, DZP_S_ERROR ) ;
		SET_BITS( cstatus, ((dzp_status & DZP_S_EFLAGS) ? DZP_S_ERROR : 0) ) ;
		SET_BITS( cstatus, (dzp_unit_status(dptr,uptr) & DZP_S_ERROR) ) ;
		DEV_CLR_DONE( INT_DZP ) ;
		if (cstatus & DZP_S_RWDONE)
			{
			DEV_CLR_BUSY( INT_DZP ) ;  /*  (per DG schematics)  */
			DEV_SET_DONE( INT_DZP ) ;
			}
		DEV_UPDATE_INTR ;
		dzp_status = cstatus ;
		return ( (S_word) dzp_status ) ;
		}	/*  end of 'dzp_controller_status'  */


		/*----------------------------------------------*/
		/*		   dzp_cmd_done			*/
		/*----------------------------------------------*/

	static int dzp_cmd_done( DEVICE * dptr, int unit, int cflags, int uflags )
		{
		UNIT *		uptr ;
//		int32		dtype ;
//		struct drvtyp *	drvp ;

		/*----------------------------------------------*/
		/*  Finish controller command operation:	*/
		/*						*/
		/*	set any controller flags specified	*/
		/*	set any unit flags specified		*/
		/*	clear controller-full flag		*/
		/*	set unit error flag if any unit error	*/
		/*	set controller error flag if any error	*/
		/*	if set interrupt flag			*/
		/*	    if controller is not busy		*/
		/*		if read/write or seek done	*/
		/*			set done flag		*/
		/*	check for break to VC on error		*/
		/*----------------------------------------------*/

		uptr	= dzp_dev.units + unit ;	/* point to correct disk drive unit */
//		dtype	= GET_DTYPE (DRIVE_FLAGS) ;
//		drvp	= &drv_tab[ dtype ] ;
		SET_BITS( dzp_status , cflags ) ;
		SET_BITS( DRIVE_STATUS, uflags ) ;
		dzp_controller_status( dptr, uptr ) ;
		if ( (dzp_status & DZP_S_SEEKMSK) && (! DEV_IS_BUSY(INT_DZP)) )
			{
			/*  (Busy not set due to above's test)  */
			DEV_SET_DONE( INT_DZP ) ;
			DEV_UPDATE_INTR ;
			}
		return ( SCPE_OK ) ;
		}	/*  end of 'dzp_cmd_done'  */


		/*----------------------------------------------*/
		/*		      dzp_done			*/
		/*----------------------------------------------*/

	static void dzp_done( DEVICE * dptr, int unit )
		{
		/*  Common 'main-level' routine to handle post-I/O	*/
		/*  status updates after sequential, workers or thread	*/
		/*  operation.						*/
		/*  Called from async event [callback] code or seq-	*/
		/*  uential code.					*/

		if ( DEV_IS_BUSY(INT_DZP) )
			{
			DEV_CLR_BUSY( INT_DZP );
			dzp_cmd_done( dptr, unit, (DZP_S_RWDONE), 0 ) ;
			}
		/* in later rev:
		 *
		 *  return DZP_VCSTATUS( PTX_UNIT(devp) ) ;
		 */
		}


#define	SWAP_BYTES( d )	if (uptr->flags & UNIT_SWAP) { d = ((d & 0xFF00) >> 8) | (d & 0x00FF) << 8 ; }

	/*--------------------------------------------------------------*/
	/*			      dzp_svc				*/
	/*--------------------------------------------------------------*/

static t_stat dzp_svc (UNIT * uptr)
	{
	int		result ;
	int		s ;
	int		t ;
	DEVICE *	dptr ;
	int32		unit ;
	int32		dtype ;
	struct drvtyp *	drvp ;
	int32		err ;
	int32		blk ;
	int32		awc ;
	uint16		tbuf[DZP_NUMWD]; 		/* sector transfer buffer */
	uint32		tw ;
	int32		dx ;
//###
extern int32	hist_cnt ;

	result = SCPE_OK ;
	dptr	= uptr->dptr ;
	unit	= uptr - dptr->units ;			/* get unit number */
	dtype	= GET_DTYPE (DRIVE_FLAGS) ;
	drvp	= &drv_tab[ dtype ] ;

	switch ( DRIVE_FUNCTION )
		{
	case CMD_RECAL:
	case CMD_SEEK:
		s = (DZP_S_SEEK0 >> unit) ;
		CLEAR_SEEKING( s )
		t = DZP_B_READY ;
		if ( (DRIVE_FLAGS & UNIT_ATT) == 0 )
			{ t = (/* DZP_B_READY | */ DZP_B_UNSAFE | DZP_B_ERROR) ; }
		dzp_cmd_done( dptr, unit, s, t ) ;
		CLR_BITS( dzp_status, (DZP_S_FULL) ) ;
		if (TRC_DZP_SECT)
			{
			fprintf( DZP_TRACE_FP,
				" \r\n		[%s:%c  seek done: %4d ]  ",
				"DZP",
				(char) (unit + '0'),
				(unsigned) DRIVE_CYL
				) ;
			fflush( DZP_TRACE_FP ) ;
			}
		break ;

	case CMD_READ:
	case CMD_WRITE:
	case CMD_VERIFY:
	case CMD_FORMAT:

		CLR_BITS( dzp_status , (DZP_S_SECT_ERR | DZP_S_VER_ERR) ) ;
		CLR_BITS( DRIVE_STATUS, (DZP_B_ERROR | DZP_S_ERWFLAGS) ) ; //### was: /* DZP_B_EFLAGS */ DZP_S_ERWFLAGS) ) ;

		if ((DRIVE_FLAGS & UNIT_ATT) == 0)
			{
			SET_BITS( dzp_status, (DZP_S_RWDONE) ) ;
			SET_BITS( DRIVE_STATUS, (/* DZP_B_READY | */ DZP_B_UNSAFE | DZP_B_ERROR) ) ;
			}
		else if (DRIVE_CYL >= DZP_U_CYLS)		/* bad cylinder */
			{
			/*  invalid cylinder  */
			SET_BITS( dzp_status, (DZP_S_RWDONE | DZP_S_CYL_ERR | DZP_S_ERROR) ) ;
			SET_BITS( DRIVE_STATUS, (DZP_B_ADD_ERR | DZP_B_ERROR) ) ;
			}
		else if (DZP_GET_SURF >= DZP_U_SURFS)		/* bad surface */
			{
			/*  invalid surface [head] - DG says no unit error gets set  */
			/*  but it really does and diags check for it.		     */
			SET_BITS( dzp_status, (DZP_S_RWDONE | DZP_S_SECT_ERR | DZP_S_ERROR) ) ;
			SET_BITS( DRIVE_STATUS, (DZP_B_ADD_ERR  | DZP_B_ERROR) ) ;
			}
		else if (DZP_GET_SECT >= DZP_U_SECTS)		/* or bad sector? */
			{
			/*  invalid sector - DG says no unit error gets set  */
			SET_BITS( dzp_status, (DZP_S_SECT_ERR | DZP_S_ERROR) ) ;
			}
		else
			{
			/* perform read, verify or write request */
			int	surf ;
			int	sect ;
			int	count ;

			err	= 0 ;				/* assume no error */
			surf	= DZP_GET_SURF ;
			sect	= DZP_GET_SECT ;
			count	= DZP_GET_CNT ;
			count	= (-1 & (~(DZP_U_XFER - 1))) | (count & (DZP_U_XFER - 1)) ;

			/* (cylinder should be in unit accessed by DRIVE_CYL) */
			if (count != -1)
				{
				count = count ; //### debug me!
				}
			dzp_map = DZP_GET_MAP ;	//### depends upon controller (hard or soft)
			do  	{
				if (TRC_DZP_IO)
					{
					fprintf( DZP_TRACE_FP,
						"\r\n             |  (%4d/%2d/%2d  %2d) %s %c %06o ",
						(unsigned) DRIVE_CYL,
						(unsigned) surf,
						(unsigned) sect,
						(unsigned) (-count), //(DZP_U_XFER - DZP_GET_CNT)
						(DRIVE_FUNCTION == 0)? "into"
							: ((DRIVE_FUNCTION == 14)? "from" : "of  "),
						(char) DMAP_CHAR,
						(unsigned) dzp_ma
						) ;
					fflush( DZP_TRACE_FP ) ;
					}
				blk = ((DRIVE_CYL * DZP_U_SURFS) * DZP_U_SECTS) + (DZP_U_SECTS * surf) + sect ;  /* get disk block */
				err = fseek (uptr->fileref, (blk * DZP_NUMWD * sizeof(uint16)) + dzp_file_offset, SEEK_SET);         /* position drive */
				if (TRC_DZP_IO)
					fprintf( DZP_TRACE_FP, "  [%9ld] ", (unsigned long) blk ) ; //### ((blk * DZP_NUMWD * sizeof(uint16)) + dzp_file_offset) ) ;

/*
	read
	if >= 0 && < 256 && read_zeros
		zero-fill buffer
	if ferror
		break ;
	move buffer to user area
*/
				if (DRIVE_FUNCTION == CMD_READ)
					{
			//###		awc = fxread (tbuf, sizeof(uint16), DKP_NUMWD, uptr->fileref);
					awc = fread (tbuf, sizeof(uint16), DZP_NUMWD, uptr->fileref);
					if (awc >= 0)
						{
						/* at least something was read into 'tbuf' */
						/* so zero-fill any partial block */
						for ( ; awc < DZP_NUMWD ; ++awc)
							{ tbuf[awc] = 0 ; }
						}
					else if (feof(uptr->fileref))
						{
						/* read beyond end of block -
						**
						*/
						if (uptr->flags & UNIT_RDZRO)
							{
							for (awc = 0 ; awc < DZP_NUMWD ; ++awc)
								{ tbuf[awc] = 0 ; }
							}
						else
							{
							/* read beyond EOF! */
							//### dzp_stopioe?
							break;
							}
						}
					else if ((err = ferror(uptr->fileref)))
						{
						/* other error of some type! */
						//### dzp_stopioe?
						break;
						}
					//### (test for dzp_ma overflow in here?)
					//### (Lotus 7xx controllers support 64KW)
					for (dx = 0 ; dx < DZP_NUMWD ; ++dx)
						{		/* loop thru buffer */
						tw = tbuf[dx] ;
						SWAP_BYTES( tw )
						DMEM_WRITE( dzp_map, (dzp_ma & dzp_admask), tw ) ;

		if (0 && (blk == 41))
			{ printf( "\n       %3d   %06o / %06o  ", dx, dzp_ma, tw ) ; }

						dzp_ma = (uint16) ((dzp_ma + 1) & dzp_admask) ;
						}
					}
				else if (DRIVE_FUNCTION == CMD_WRITE)
					{
					for (dx = 0; dx < DZP_NUMWD; dx++)
						{	/* loop into buffer */
						tw = (uint16) DMEM_READ( dzp_map, (dzp_ma & dzp_admask) );
						SWAP_BYTES( tw )
						tbuf[dx] = tw ;
						dzp_ma = (uint16) ((dzp_ma + 1) & dzp_admask) ;
						}
					//### (test for dzp_ma overflow in here?)
					//### (Lotus 7xx controllers support 64KW)
					fwrite (tbuf, sizeof(int16), DZP_NUMWD, uptr->fileref);
					if ( (err = ferror(uptr->fileref)) )
						{
						//### dzp_stopioe?
						break;
						//### update ssc + ema
						}
					}
				else if (DRIVE_FUNCTION == CMD_VERIFY)
					{
					int	a ;

					a = 0 ;  /* assume no compare errors */
					awc = fxread (tbuf, sizeof(uint16), DZP_NUMWD, uptr->fileref);
					for ( ; awc < DZP_NUMWD; awc++)
						{ tbuf[awc] = 0 ; }
					if ((err = ferror (uptr->fileref)))
						{ break ; }		//### dzp_stopioe?
					for (dx = 0; dx < DZP_NUMWD; dx++)
						{			/* loop thru buffer */
						SWAP_BYTES( tw )
						if ( (S_word) (tbuf[dx]) != (S_word) (DMEM_READ(dzp_map,(dzp_ma & dzp_admask))) )
							{ a = 1 ; }	/* !comparison error! */
						dzp_ma = (uint16) ((dzp_ma + 1) & dzp_admask) ;
						}
					if (a > 0)
						{ SET_BITS( dzp_status, (DZP_S_VER_ERR | DZP_S_ERROR) ) ; }  /*  set verify error  */
					}
				else if (DRIVE_FUNCTION != CMD_FORMAT)
					{
					/*  don't do anything in this rev - we map be	*/
					/*  formatting a large drive but do not want to	*/
					/*  extend the container file - other functions	*/
					/*  are an error				*/
					result = 7777 ;
					}
				if (err != 0)
					{
					sim_perror ("DZP I/O error");
					clearerr (uptr->fileref);
					result = SCPE_IOERR;
					break ;
					//### update ssc + ema?
					}
				if (TRC_DZP_SECT)
					{
					fprintf( DZP_TRACE_FP, "  (%3d, %7d)", count, blk ) ;
					fflush(DZP_TRACE_FP) ;
					}
				++count ;
				++sect ;
				if (sect >= DZP_U_SECTS)
					{
					++surf ;
					sect = 0 ;	//(assumes only one sector transferred at a time and will overflow to 0)
					if ((surf >= DZP_U_SURFS) && (count != 0) && (sect != 0))
						{
						--surf ;
						SET_BITS( dzp_status, (DZP_S_CYL_ERR | DZP_S_ERROR) ) ;
						SET_BITS( DRIVE_STATUS, (DZP_B_ADD_ERR | DZP_B_ERROR) ) ;
						}
					}
				}  /*  end read/write loop  */
			    while (count != 0) ;
			dzp_map = 0 ;
			DZP_UPDATE_SSC( surf, sect, count )
			}
		break ;

	default:
		result = 8888 ;  /* internal error! */
		}
	dzp_done( dptr, unit ) ;
	return ( result ) ;
	}	/*  end of 'dzp_svc'  */



			/*--------------------------------------*/
			/*		 seek_setup		*/
			/*--------------------------------------*/

		static int seek_setup( DEVICE * dptr, int pulse, int result )
			{
			int		s ;

			UNIT *		uptr ;
			int32		dtype ;
			struct drvtyp *	drvp ;
			int32		unit_num ;

			unit_num= DZP_GET_UNIT( dzp_cmd ) ;
			uptr	= dzp_dev.units + unit_num ;	/* point to correct disk drive unit */
			dtype	= GET_DTYPE (DRIVE_FLAGS) ;
			drvp	= &drv_tab[ dtype ] ;

			/*  set up seek or recal operation		*/

			if (pulse == 0)
				{
				/*  No 'P'ulse given!  controller registers	*/
				/*  may have been modified but no 'P'ulse seen	*/
				/*  so do NOT start the bubble machine!		*/

				return ( result ) ;	
				}
			s = (DZP_S_SEEK0 >> unit_num) ;	  /*  (common calc)  */
			if (dzp_seeking & s)
				{
				/*  Another undocumented DG feature...	*/
				/*  we can recal a seeking drive(!)	*/
				/*  but tell somebody if we are seeking	*/
				/*  All seeks/recals use seq event	*/
				/*  delay if it is specified, so	*/
				/*  EVENT_CANCEL can be used here for	*/
				/*  all seq, worker or thread modes.	*/

				sim_cancel (uptr) ;		/* cancel activity */
				CLEAR_SEEKING( s )
				// clear drive read; if attached, set drive ready, clear busy
				}

			/*  clear drive error flags and busy flag;
			 *  controller 'drive seeking' flag should be 
			 *  cleared at this point
			 */
			CLR_BITS( DRIVE_STATUS, (DZP_B_BUSY | DZP_B_OFFSET | DZP_B_EFLAGS) ) ;
			if  ((DRIVE_FLAGS & UNIT_ATT) == 0)
				{
				/*  unit UNSAFE!  (somebody closed the drive's file on us)  */
				CLR_BITS( DRIVE_STATUS, (DZP_B_BUSY | DZP_B_EFLAGS) ) ;
				dzp_cmd_done( dptr, unit_num, s, (/* DZP_B_READY | */ DZP_B_UNSAFE | DZP_B_ERROR) ) ;
				return ( result ) ;
				}
			if (dzp_cyl >= DZP_U_CYLS)
				{
				/*  clear unit busy, set ready, set cylinder error */
				CLR_BITS( DRIVE_STATUS, (DZP_B_BUSY | DZP_B_EFLAGS) ) ;
				dzp_cmd_done( dptr, unit_num, s, (DZP_B_READY | DZP_B_ADD_ERR | DZP_B_ERROR) ) ;
				return ( result ) ;
				}

			/*  at this point we have passed tests and will seek  */

			if (DZP_GET_CMD(dzp_cmd) == CMD_RECAL)
				{ CLR_BITS( dzp_status, (DZP_S_EFLAGS) ) ; }
			DRIVE_FUNCTION	= CMD_SEEK ;		/* recal is considered a seek  */
			/*  set controller status 'drive seeking' flag an start the seek  */
			if (TRC_DZP_SEEK)
				{
				fprintf( DZP_TRACE_FP,
					"\r\n  %s:%c %5s:  %4d ",
					dptr->name,
					(char) (unit_num + '0'),
					dzp_cmd_name( DZP_GET_CMD(dzp_cmd) ),
					(unsigned) dzp_cyl
					) ;
				fflush( DZP_TRACE_FP ) ;
				}

			SET_SEEKING( s )
	//###		SET_BITS( dzp_status, (DZP_S_FULL) ) ;
			DRIVE_CYL = dzp_cyl ;
			sim_activate (uptr, dzp_swait) ;	/* schedule read or write request */
			return ( result ) ;
			}	/*  end of 'seek_setup'  */


			/*--------------------------------------*/
			/*		  io_setup		*/
			/*--------------------------------------*/

		static int io_setup( int function, DEVICE * dptr, int pulse, int result )
			{
			UNIT *		uptr ;
			int32		dtype ;
			struct drvtyp *	drvp ;
			int32		unit_num ;
			int32		cmd ;
			int		s ;
			int		a ;

			unit_num= DZP_GET_UNIT( dzp_cmd ) ;
			uptr	= dzp_dev.units + unit_num ;	/* point to correct disk drive unit */
			dtype	= GET_DTYPE (DRIVE_FLAGS) ;
			drvp	= &drv_tab[ dtype ] ;
			cmd	= DZP_GET_CMD( dzp_cmd ) ;

			if (pulse)
				{
				/*  No 'S'tart given!  controller registers	*/
				/*  may have been modified but no 'S'tart seen	*/
				/*  so do NOT start the bubble machine!		*/
				return ( result ) ;
				}

			if (sim_is_active(uptr))
				{
				sim_cancel (uptr) ;	/* cancel read/write/seek/recal activity */
				a = DRIVE_FUNCTION ;
				if ( (a == CMD_SEEK) || (a == CMD_RECAL) )
					{
					//### abort operation
					s = (DZP_S_SEEK0 >> unit_num) ;
					CLEAR_SEEKING( s )
					CLR_BITS( dzp_status, (DZP_S_FULL) ) ;
					SET_BITS( DRIVE_STATUS, (DZP_B_READY) ) ;
					CLR_BITS( DRIVE_STATUS, (DZP_B_UNSAFE | DZP_B_ERROR) ) ;
					if ( (DRIVE_FLAGS & UNIT_ATT) == 0 )
						{
						CLR_BITS( DRIVE_STATUS, (DZP_B_READY) ) ;
						SET_BITS( DRIVE_STATUS, (DZP_B_UNSAFE | DZP_B_ERROR) ) ;
						}
					if ( TRC_DZP_SECT )
						{
						fprintf( DZP_TRACE_FP,
							" \r\n		[%s:%c  seek ABORTED: %4d ]  ",
							"DZP",
							(char) (unit_num + '0'),
							(unsigned) DRIVE_CYL
							) ;
						fflush( DZP_TRACE_FP ) ;
						}
					}
				else if ( ! ((DRIVE_FUNCTION == CMD_READ  ) || (DRIVE_FUNCTION == CMD_WRITE)
				          || (DRIVE_FUNCTION == CMD_VERIFY) || (DRIVE_FUNCTION == CMD_READ_BUFFERS))
				       )
					{
					result = 9999 ; /*  not seek or recal - WTF?  */
					}
				}

			if (TRC_DZP_IO)
				{
				fprintf( DZP_TRACE_FP,
					"\r\n  %s:%c %-5s:  (%4d/%2d/%2d  %2d) %s %c %06o ",
					dptr->name,
					(char) (unit_num + '0'),
					dzp_cmd_name( cmd ),
					(unsigned) DRIVE_CYL,
					(unsigned) DZP_GET_SURF,
					(unsigned) DZP_GET_SECT,
					(unsigned) (DZP_U_XFER - DZP_GET_CNT),
					(cmd == 0)? "into"
						: ((cmd == 14)? "from" : "of  "),
					(char) DMAP_CHAR,
					(unsigned) dzp_ma
					) ;
				fflush( DZP_TRACE_FP ) ;
				}

			// add sector count

			/* no IO active at this point */

			CLR_BITS( dzp_status, (DZP_S_RWDONE) ) ;
			if ((DRIVE_FLAGS & UNIT_ATT) == 0)
				{
				/*  unit UNSAFE!  (somebody closed the drive's file on us)  */

				dzp_cmd_done( dptr, unit_num, (DZP_S_RWDONE), (DZP_B_READY | DZP_B_UNSAFE | DZP_B_ERROR) ) ;
				return ( result ) ;
				}
		//###	if ( DRIVE_WRTPROT /* || (DRIVE_STATUS && DZP_B_OFFSET) cylinder offset? */)
		//	    if ( (function == CMD_WRITE) || (function == CMD_FORMAT) )
		//		{
		//		/*  unit write protected!  */
		//		dzp_cmd_done( dptr, unit_num, (DZP_S_RWDONE), (DZP_B_READY | DZP_B_WRTPROT | DZP_B_ERROR) ) ;
		//		return ( result ) ;
		//###		}
			if (drvp && (! pulse) /* valid disk drive info present */ /* DRIVE_EXISTS() */)
				{
				/*  WARNING:	undocumented DG feature!		*/
				/*		If 'S' pulse used to get here, check	*/
				/*		surface and head for validity regardless*/
				/*		of the actual function/command.  This	*/
				/*		is done whether or not the unit is on-	*/
				/*		line, available or valid		*/

				if (DZP_GET_SURF >= DZP_U_SURFS)
					{
					/*  invalid surface [head] - DG says no unit error gets set	*/
					/*  but it really does and diags check for it.			*/
					/*  other checks get done during I/O operation; this code	*/
					/*  could be removed 'cause I/O code does this check also	*/

 					dzp_cmd_done( dptr, unit_num, (DZP_S_RWDONE | DZP_S_SECT_ERR | DZP_S_ERROR), (DZP_B_ADD_ERR  | DZP_B_ERROR) ) ;
					return ( result )  ;
					}
				if (DZP_GET_SECT >= DZP_U_SECTS)
					{
					/*  other checks get done during I/O operation; this code	*/
					/*  could be removed 'cause I/O code does this check also	*/

					dzp_cmd_done( dptr, unit_num, (DZP_S_RWDONE), (DZP_B_READY | DZP_B_ADD_ERR | DZP_B_ERROR) ) ;
					return ( result )  ;
					}
				/*  check surface (head) also?  */
				}
			/* if (drive busy and ! seeking) or (drive not busy and seeking)
			 *	sanity check error or optimization
			 */

			DRIVE_FUNCTION	= function ;
			sim_activate (uptr, dzp_rwait) ;	/* schedule read or write request */
			return ( result ) ;
			}	/*  end of 'io_setup'  */


		/*------------------------------------------------------*/
		/*			 dzp_command			*/
		/*------------------------------------------------------*/

	static int dzp_command( DEVICE * dptr, int pulse, int result )
		{
		UNIT *		uptr ;
//		int32		dtype ;
//		struct drvtyp *	drvp ;
		int32		unit_num ;
		int32		func ;

		/*     0 = Start (STRT)
		**  <> 0 = Pulse (IOPLS)
		**
		**  DG says 'S'tart starts the following operations:
		**
		**  read, write, format, read buffers, verify;
		**
		**  and 'P'ulse starts the following operations:
		**
		**  seek, recal, offset+, offset-, stop, write, disable, release, trespass.
		*/

		unit_num= DZP_GET_UNIT( dzp_cmd ) ;
		func	= DZP_GET_CMD( dzp_cmd ) ;
		uptr	= dzp_dev.units + unit_num ;	/* point to correct disk drive unit */
//		dtype	= GET_DTYPE (DRIVE_FLAGS) ;
//		drvp	= &drv_tab[ dtype ] ;

		if (TRC_DZP_FUNC)
			{
			fprintf( DZP_TRACE_FP,
				"\r\n		(unit %d, cmd %2d, %5s, %s) ",
				(unsigned) unit_num /* unit_num */,
				(unsigned) func,
				(pulse)? "IOPLS" : "STRT",
				dzp_cmd_name( func )
				) ;
			fflush( DZP_TRACE_FP ) ;
			}

		switch(func)
			{
		case CMD_FORMAT:	/*  format  */
		case CMD_VERIFY:	/*  verify  */
		case CMD_READ:		/*  read    */
		case CMD_WRITE:		/*  write   */
			result = io_setup( func, dptr, pulse, result ) ;
			break ;

		case CMD_RECAL:		/*  recalibrate  */
			dzp_cyl		= 0 ;
			/*  <drop into seek code below>  */

		case CMD_SEEK:		/*  seek  */
			result = seek_setup( dptr, pulse, result ) ;
			break ;

		case CMD_WRITE_DISABLE:	/*  write disable  */
			if (pulse)
				{ dzp_cmd_done( dptr, unit_num, 0, 0 ) ; }
			break ;

		case CMD_STOP_DRIVE:	/*  stop drive  */
			/*  unload heads, stop spindle rotation		*/
			/*  detach drive				*/
			if (pulse)
				{ dzp_cmd_done( dptr, unit_num, 0, 0 ) ; }
			break ;

		case CMD_OFFSET_PLUS:	/*  offset forward  */
		case CMD_OFFSET_MINUS:	/*  offset reverse  */
			/*  DG sends command to unit in fashion similar	*/
			/*  to 'seek' using current unit cylinder, but	*/
			/*  we just need to set our done flags here	*/
			/*  DG hardware manual says that:		*/
			/*  should be used, but MVSYSTEMX likes no flag	*/
			/*  and programmer's manual is silent, so...	*/
			/*  (old code: dzp_cmd_done( dptr, 0, 0 ) ; )	*/

			SET_BITS( DRIVE_STATUS, DZP_B_OFFSET ) ;
			if (pulse)
				{ dzp_cmd_done( dptr, unit_num, (DZP_S_SEEK0 >> unit_num), 0 ) ; }
			break ;

		case CMD_RELEASE:	/*  release  */
		case CMD_TRESPASS:	/*  trespass  */
			if (pulse)
				{ dzp_cmd_done( dptr, unit_num, 0, 0 ) ; }
			break ;

		case CMD_SET_MODE_1:	/*  set alternate mode 1  */
			dzp_mode = 1 ;
			break ;

		case CMD_SET_MODE_2:	/*  set alternate mode 2  */
			dzp_mode = 2 ;
			break ;

		case CMD_NO_OP:		/*  no operation  */
			dzp_cmd_done( dptr, unit_num, 0, 0 ) ;
			break ;

		case CMD_READ_BUFFERS:	/*  read buffers  */
			/*  (not yet supported.  Check BMC if/when we do)  */
			if (pulse == 0)
				{ dzp_cmd_done( dptr, unit_num, (DZP_S_RWDONE), 0 ) ; }
			break ;
			}
		return ( result ) ;
		}


		/*----------------------------------------------*/

	static int32 dzp_dia( DEVICE * dptr, int32 * acptr )
		{
		UNIT *		uptr ;
//		int32		dtype ;
//		struct drvtyp *	drvp ;

		uptr	= dzp_dev.units + DZP_GET_UNIT(dzp_cmd) ;	/* point to correct disk drive unit */
//		dtype	= GET_DTYPE (DRIVE_FLAGS) ;
//		drvp	= &drv_tab[ dtype ] ;

		if (dzp_mode == 0)
			{  /* read controller status */
			*acptr = (S_word) dzp_controller_status( dptr, uptr ) ;
			TRC_DZP_BLOG( "read ctlr stat" ) 
			}
		else if (dzp_mode == 1)
			{ /* read EMA LSB and memory address */
			/*  read EMA LSB + memory address  */
//@@@@			*acptr = (S_word) ((((dzp_ema & 0x0001) << 15) | (dzp_ma & 0x7FFF)) & 0x7FFF /* no BMC! */) ;
			*acptr = (S_word) (((dzp_ema & 0x0001) << 15) | (dzp_ma & 0x7FFF)) ;
			TRC_DZP_BLOG( "read mem  addr" ) 
			}
		else if (dzp_mode == 2)
			{ /* read ECC word 1 (just return 0 in this rev) */
			*acptr = (S_word) 0 ;
			TRC_DZP_BLOG( "read ECC wrd 1" ) 
			}
		return ( SCPE_OK ) ;
		}


	static int32 dzp_doa( DEVICE * dptr, int32  ac )
		{
//		int32		dtype ;
//		struct drvtyp *	drvp ;
//		UNIT *		uptr ;
		int		c ;

		dzp_cmd = (S_word) ac ;	
//		uptr	= dzp_dev.units + DZP_GET_UNIT(dzp_cmd) ;	/* point to correct disk drive unit */
//		dtype	= GET_DTYPE (DRIVE_FLAGS) ;
//		drvp	= &drv_tab[ dtype ] ;

		dzp_ema = ((ac & 00037) << 1) | (dzp_ema & (~(0037 << 1) /* 0x0001 */) ) ;
		CLR_BITS( dzp_status, ((ac & (DZP_C_RWDN | DZP_C_ATTN)) >> 1) ) ;
//###		dzp_cmd = (S_word) ac ;
		c = DZP_GET_CMD(dzp_cmd) ;
		dzp_mode = 0 ;	/* assume not alt mode 1 or alt mode 2 command - reset mode */
		if (c == CMD_SET_MODE_1)
			{ dzp_mode = 1 ; }
		else if (c == CMD_SET_MODE_2)
			{ dzp_mode = 2 ; }
		dzp_doc_cnt = 0 ;	//###
	//	dzp_doc_cnt = ((DRIVE_VULCAN | DRIVE_KISMET | DRIVE_KISMET2) && (c != CMD_SEEK))
	//			? 0	/* "previous DOA did not specify seek" and Vulcan drive */
	//			: 1 ;	/* all other drives */
	//	if (c != CMD_SEEK)
	//		? 0
	//		: 1 ;
		TRC_DZP_BLOG( dzp_cmd_name(DZP_GET_CMD(ac)) )
		return ( SCPE_OK ) ;
		}


	static int32 dzp_dib( DEVICE * dptr, int32 * acptr )
		{
		UNIT *		uptr ;
		int32		dtype ;
		struct drvtyp *	drvp ;

		uptr	= dzp_dev.units + DZP_GET_UNIT(dzp_cmd) ;	/* point to correct disk drive unit */
		dtype	= GET_DTYPE (DRIVE_FLAGS) ;
		drvp	= &drv_tab[ dtype ] ;

		if (dzp_mode == 0)
			{ /* mode 0: read drive status */
			*acptr = (S_word) dzp_unit_status( dptr, uptr ) ;
			if ( DRIVE_VULCAN )
				{ *acptr |= (S_word) (DZP_B_VULCAN) ; }
			TRC_DZP_BLOG( "read drv stats" ) 
			}
		else if (dzp_mode == 1)
			{ /* mode 1: read BMC + SMB + CMP + EMA + SIZE bits */

			*acptr	= (S_word)
				( 0 /* ((DZP_BMC) ? 0x8000 : 0) */  /* BMC hardware not supported, so return a 0 bit */
				|  (DZP_GET_CNT  & 0x0020)
				| ((DZP_GET_SECT & 0x0020) << 5)
				| ((DZP_GET_SURF & 0x0020) << 6)
				) ;
			// (don't test or add Kismet drive bits in this rev)
#ifdef _WH_CODE_
			*acptr = (S_word) ((dzp_ema) & 0x7FFF) /* no BMC!*/  ;	/* BMC hardware not supported */
										/* but retain EMA bits */
			/*  add in Kismet Unit 0 and Unit 1 size  */
			/*  unit 0 uIDbits << 12 + unit 0 uID bits << 8  */
			if ( DRIVE_KISMET || DRIVE_KISMET2 )
				{
				/*  add in FD + unit 0 or 1 size bits  */
//				*acptr |= 0x4000 ;	/* secret "fixed disk" status bit */
//				*acptr |= (
//					  (DZP_U_MODEL == 6160) ?
//					: (DZP_U_MODEL == 6161) ?
//					: (DZP_U_MODEL == 6214) ?
//					: 0
//					) ;
//
				*acptr |= (S_word) ( ((DZP_GET_UNIT(dzp_cmd) == 0)
							?  DZP_U_ID	  /* unit 0 */
							: (DZP_U_ID >> 1) /* unit 1 */
						   )
						 | 0x4000		 /* fixed disk */  //### parameterize
						 ) ;
				}
#endif // _WH_CODE_
			TRC_DZP_BLOG( "read EMA crap " )
			}
		else if (dzp_mode == 2)
			{ /* mode 2: read ECC word 2 (0 in this rev) */
			*acptr = (S_word) 0 ;
			TRC_DZP_BLOG( "read ECC wrd 2" ) 
			}
		return ( SCPE_OK ) ;
		}


	static int32 dzp_dob( DEVICE * dptr, int32  ac )
		{
//@@@		DZP_DOC_COUNT	= 0 ;
		dzp_ma	= ac & 0177777 ;
		dzp_ema	= ((ac >> 15) & 000001) | (dzp_ema & 0xFFFE) ;
		TRC_DZP_BLOG( "set mem addr  " ) 
		return ( SCPE_OK ) ;
		}


	static int32 dzp_dic( DEVICE * dptr, int32 * acptr )
		{
		UNIT *		uptr ;
		int32		dtype ;
		struct drvtyp *	drvp ;
		char		tmp[100] ;	/* (insure large enough) */

		uptr	= dzp_dev.units + DZP_GET_UNIT(dzp_cmd) ;	/* point to correct disk drive unit */
		dtype	= GET_DTYPE (DRIVE_FLAGS) ;
		drvp	= &drv_tab[ dtype ] ;

		*acptr = (S_word) dzp_ssc ;
		sprintf( tmp, "get  %2d %2d %2d ", DZP_GET_SURF, DZP_GET_SECT, DZP_GET_CNT ) ;
		TRC_DZP_BLOG( tmp ) 
		return ( SCPE_OK ) ;
		}


	static int32 dzp_doc( DEVICE * dptr, int32  ac )
		{
		UNIT *		uptr ;
		int32		dtype ;
		struct drvtyp *	drvp ;
		char		tmp[100] ;	/* (insure large enough) */

		uptr	= dzp_dev.units + DZP_GET_UNIT(dzp_cmd) ;	/* point to correct disk drive unit */
		dtype	= GET_DTYPE (DRIVE_FLAGS) ;
		drvp	= &drv_tab[ dtype ] ;

		if (DZP_GET_CMD(dzp_cmd) == CMD_SEEK)
			{
			/*  previous command was a seek  */
			dzp_cyl = ac & dzp_cyl_mask /*//### model-specific */ ;
			/* (test for DM diagnostic mode flag?) */
			TRC_DZP_BLOG( "set cylinder  " ) 
			}
		else if (DRIVE_ZEBRA || (dzp_doc_cnt != 0))
			{
			dzp_ssc	= ac ;
			sprintf( tmp, "set  %2d %2d %2d ", DZP_GET_SURF, DZP_GET_SECT, DZP_GET_CNT ) ;
			TRC_DZP_BLOG( tmp ) 
			}
		else
			{
			/* Vulcan large sector address */
			dzp_ema = (ac & DZP_U_EMAMASK) ;
			dzp_doc_cnt = 1 ;
			sprintf( tmp, "set ema %2d %2d ", (dzp_ema >> 10), (dzp_ema >> 5) ) ;
			TRC_DZP_BLOG( tmp ) 
			}
		return ( SCPE_OK ) ;
		}
 

	static int32 dzp_clear( DEVICE * devp, int32 result )
		{
		int32	u ;
		UNIT *	uptr ;

		/* clear/cancel any queued read/write/verify/format operation */

		DEV_CLR_BUSY( INT_DZP ) ;
		DEV_CLR_DONE( INT_DZP ) ;
		DEV_UPDATE_INTR ;

		for (u = 0; u < DZP_NUMDR; u++)
			{				 /* loop thru units */
			uptr = dzp_dev.units + u ;
			if (DRIVE_STATUS & DZP_B_BUSY)
			    if ((DRIVE_FUNCTION != CMD_SEEK) && (DRIVE_FUNCTION != CMD_RECAL))
				{ sim_cancel (uptr) ; }		/* cancel non-seek/recal activity */
			}
		dzp_seeking = 0 ;		/*  (for DG compatibility)  */
		CLR_BITS( dzp_status, (DZP_S_FULL | DZP_S_RWDONE | DZP_S_SEEKMSK | DZP_S_EFLAGS | DZP_S_ERROR) ) ;
		return ( SCPE_OK ) ;
		}


	static int32 dzp_start( DEVICE * dptr, int32 result )
		{
		int32	u ;
		UNIT *	uptr ;

		// starts READ, WRITE, FORMAT, READ BUFFERS and VERIFY

		if ( DEV_IS_BUSY(INT_DZP) )
			{
			// read/write operation active
			}
		DEV_SET_BUSY( INT_DZP ) ;
		DEV_CLR_DONE( INT_DZP ) ;
		DEV_UPDATE_INTR ;
		for ( u = 0 ; u < DZP_NUMDR ; u++ )	/* loop thru units */
			{
			uptr = dzp_dev.units + u ;
			if (sim_is_active(uptr))
			    if ((DRIVE_FUNCTION == CMD_READ  ) || (DRIVE_FUNCTION == CMD_WRITE)
			     || (DRIVE_FUNCTION == CMD_VERIFY) || (DRIVE_FUNCTION == CMD_READ_BUFFERS)
			     || (DRIVE_FUNCTION == CMD_FORMAT)
			       )
				{ sim_cancel (uptr) ; }		/* cancel transfer activity */
			}
		dzp_seeking = 0 ;		/*  (for DG compatibility)  */
		CLR_BITS( dzp_status, (DZP_S_FULL | DZP_S_RWDONE /* do not clear DZP_S_SEEKMSK */ | DZP_S_EFLAGS | DZP_S_ERROR) ) ;
		result = dzp_command( dptr, 0 /* STRT */, result ) ;
		return ( result ) ;
		}


	static int32 dzp_iopls( DEVICE * dptr, int32 result )
		{
		// starts SEEK, RECALIBRATE, OFFSET, STOP, WRITE DISABLE, RELEASE and TRESPASS

		result = dzp_command( dptr, 1 /* IOPLS */, result ) ;
		return ( result ) ;
		}


	/*--------------------------------------------------------------*/
	/*			     dzp_instr				*/
	/*--------------------------------------------------------------*/

static int32 dzp_instr (DEVICE * dptr, int32 pulse, int32 code, int32 AC)
	{
	int		result ;

	result = SCPE_OK ;
	IO_TRACE_INST( TRC_DZP_INST, DZP_TRACE_FP )
	switch ( code )
		{
	case ioNIO:	/*  <nothing to do>  */			break ;
	case ioDIA:	result = dzp_dia( dptr, &AC ) ;		break ;
	case ioDOA:	result = dzp_doa( dptr,  AC ) ;		break ;
	case ioDIB:	result = dzp_dib( dptr, &AC ) ;		break ;
	case ioDOB:	result = dzp_dob( dptr,  AC ) ;		break ;
	case ioDIC:	result = dzp_dic( dptr, &AC ) ;		break ;
	case ioDOC:	result = dzp_doc( dptr,  AC ) ;		break ;
	case ioSKP:	DEV_RETURN( SCPE_IOERR, AC ) /* (should never come here) */
		}
	IO_TRACE_RETURN_AC( TRC_DZP_INST, DZP_TRACE_FP )
	switch ( pulse )
		{
	case iopN:	/* <nothing to do> */			break ;
	case iopS:	result = dzp_start( dptr, result ) ;	break ;
	case iopC:	result = dzp_clear( dptr, result ) ;	break ;
	case iopP:	result = dzp_iopls( dptr, result ) ;	break ;
		}
	result = (result << 16) | (AC & 0177777) ;
	IO_TRACE_RESULT( TRC_DZP_INST, DZP_TRACE_FP, result )
	return ( result ) ;
	}



	/*--------------------------------------------------------------*/
	/*			      dzp_attach			*/
	/*--------------------------------------------------------------*/

static t_stat dzp_attach (UNIT *uptr, CONST char *cptr)
	{
	t_stat   r;

	dzp_update_571() ;			/* (in case user changed secret geometry) */
	uptr->capac = drv_tab[ GET_DTYPE(DRIVE_FLAGS) ].tSize; 	/* restore capac */

	CLR_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ;
	if ( DRIVE_FLAGS & UNIT_BUFABLE )
		{ SET_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ; }
	r = attach_unit (uptr, cptr) ;                  	/* attach */
	if (r != SCPE_OK)
		{
		CLR_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ;
		return ( r ) ;
		}
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			      dzp_detach			*/
	/*--------------------------------------------------------------*/

static t_stat dzp_detach (UNIT * uptr)
	{
	t_stat   r ;

	dzp_update_571() ;				/* (in case user changed secret geometry) */
	uptr->capac = drv_tab[ GET_DTYPE(DRIVE_FLAGS) ].tSize; 	/* restore capac */
	r = detach_unit (uptr);                   	/* detach */
	CLR_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ;	/* clear 'must buffer' flag, retain 'may buffer' flag */
	return ( r ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    dzp_set_size			*/
	/*--------------------------------------------------------------*/

static t_stat dzp_set_size (UNIT * uptr, int32 val, CONST char * cptr, void * desc)
	{
	if (DRIVE_FLAGS & UNIT_ATT)
		{ return ( SCPE_ALATT ) ; }	/* unit already attached */
	dzp_update_571() ;			/* (in case user changed secret geometry) */
	uptr->capac = drv_tab[GET_DTYPE(val)].tSize ;
	return ( SCPE_OK ) ;
	}


/************************************************************************/
/*                           end of NOVA_DZP.C                          */
/************************************************************************/
