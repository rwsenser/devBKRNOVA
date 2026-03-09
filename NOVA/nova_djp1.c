/************************************************************************/
/*                                                                      */
/*                           N O V A _ D J P . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2023-2024, Wild Hare Computer Systems, Inc.,           */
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

/* nova_djp.c: DJP 5.25" diskette controller [Jawa/Gnome]

   Copyright (c) 2023-2024, Bruce K. Ray, Wild Hare Computer Systems, Inc.

   Permission is hereby granted, free of charge, to any person obtaining a copy
   of this software and associated documentation files (the "Software"), to deal
   in the Software without restriction, including without limitation the rights
   to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
   copies of the Software, and to permit persons to whom the Software is
   furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included in
   all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL THE
   AUTHOR BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
   ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
   WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   Except as contained in this notice, the name of the author shall not be used
   in advertising or otherwise to promote the sale, use or other dealings in
   this Software without prior written authorization from the author.

   djp          Nova, Eclipse, Desktop Generation and DG/500 5.25" floppy diskettes


		Model	System			 Size		TPI	HDS	SEC	CYL	Endian	HD
		----	-------------		-------		---	---	---	---	---	--
DG		4513	S/20			0.37 MB		48	 2	 9	 40	Hi	0
standard	4514	Nova, Eclipse		0.37 MB
		6268	Desktop Generation	0.37 MB
		6510	DG/500			0.37 MB
		???	IBM XT			0.37 MB		48	 2	 9	 40	Hi	?

PC 	      *	6302	Desktop 10[/SP]		0.73 MB		96	 2	 9	 80	Hi	0
compatible    *	6303	Desktop 20, 30		0.73 MB	
		6511	DG/500			0.73 MB
		???	IBM AT			0.73 MB

DG MPT/100	???	MPT/100			0.36 MB		48	 2	10	 35	Lo	1
			(1 head hardware geometry possible/mentioned but not seen supported)

		???	IBM PC			0.32 MB		48	 2	 8	 40	Hi	?



		* never announced by DG

	Jawa/Gnome controller
	[DG/]RDOS DJx device name
	AOS/VS DAx device name
	dual diskette drive support


Mod:
	- added floppy numbers for completeness + documentation
	- removed auto size detection
	- consolidated different models into 4 groups (functional and help text)
	- initial state disabled


----
chg	- struct drvtyp changed to struct deptyp to fix MS Dev Studio problem.
chg	- djp_boot() now takes device code from table.
chg	- DEV_DG_REG_DEF used for common DG register def.
chg	- DEV_DIB_DEF used for DIB def.

   ??-???-??    BKR     next phase
   24-Mar-19    BKR     initial release



To Do:
	. support Write-Protect function and status bit
	. support Read Head + word count
	. consolidate model numbers
	. support Recal + status command
	.

Future:
	. possible use of common DEP routines?
	. head0/head1 compensation



   References:	014-000766  Desktop Generation Model 10 and 10/SP Technical Reference
		014-000767  Desktop Generation Model 20 and 30    Technical Reference
		014-001395  MPT/100 Desktop Computer Technical Reference
		DG/RDOS source code
		AOS/VS  source code


device code:	020
mask bit:	  7


	DOA	specify command
	DIA	read status (without previous "get sector count" command)
	DIA	read status (with    previous "get sector count" command)
	DOB	specify memory address
	DIB	read memory address
	DOC	specify word count

	S	set BZ
		clear DN
		initiate command in command register

	P	clear DN

	C	clear BZ
		clear DN
		"initialize controller"
		current head position is lost(!)

	IORST	"C" function, plus
		clear memory address


	  0   1   2   3   4   5   6   7   8   9  10  11  12  13  14  15
	:           :           :           :           :           :
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 | 0 | drive |  command  | 0 | 0 |           track           |	DOA:  seek
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 | 0 | drive |  command  | 0 | 0 | 0 | HD|      sector       |	      read, write, format
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 | 0 | drive |  command  | 0 | 0 | 0 | HD| 0   0   0   0   0 |	      read header
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 | 0 | drive |  command  | 0 | 0 | 0 | 0 |  diag operation   |	      diagnostic operation
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 | 0 | drive |  command  | 0 |   | -   -   -   -   -   -   - |	      recalibrate
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 | 0 | drive |  command  | 1 | FN| DH| SEC DESC      | HS|BSW|	      recalibrate
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| WP|T00|  Disk ID  |  Type |NOK|NPW| NR| SE| WF| AE| CE| OT| BS|	DIA:  read status, Status format 1
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| WP|T00|  Disk ID  |  Type |NOK|NPW| 0 | 0 | 0 | sector count  |	                   Status format 2 (after "get sector count" command)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 |                        memory address			|	DOB:  specify memory address
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 |                        memory address			|	DIB:  read memory address register
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 1 | 1 | 1 | 1 |              -word count			|	DOC:  specify word count
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|                              ???                              |	DIC:  read internal register (undefined)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9  10  11  12  13  14  15


	Type		diskette controller type
			0 0 1 	X X       -   .35 MB ELF diskette (GRIFFIN)
			0 1 0 	0 0       -   .41 MB GNOME diskette (JAWA)
				0 1       -   .82 MB GNOME diskette (JAWA)

	Flag		Description

	WP		write protect
	T00		Track (cylinder) zero
	Disk ID		disk ID number
	HD		head (0 or 1)
	Type		disk type
	NOK		not OK
	NR		not ready
	SE		seek error
	WF		write fault
	AE		address error
	CE		checkword error
	TO		timeout error
	BS		bad sector

*	FN		48/96 tracks,	0 = one step pulse  per pulse
					1 = two step pulses per track
					(allows 48 TPI diskettes to be read on 96 TPI drives)
	DH		Double Headed media:	0 = single-side media
						1 = double-sided media (default value)
	SD		Sector Descriptiion
			0000	8  sectors, logical 0-7, physical 1-8 (to access IBM PC formatted diskettes)
			0001	8  sectors, logical 1-8, physical 1-8 (to access IBM PC formatted diskettes)
			0010	9  sectors, logical 0-8, physical 1-9 (standard DG formatted diskettes)
			0011	9  sectors, logical 1-9, physical 1-9 (standard DG formatted diskettes)
			0100	10 sectors, logical 0-9, physical 0-9 (DG MPT/100 formatted diskettes)
			0101-1111  "reserved"
	HS		Head Swap:	0 = head 0 left,  head 1 right (label side of media) [default value]
					1 = head 0 right, head 1 left
	BSW		Byte Swap:	0 = high-order byte (bits 0- 7) first [default value]
					1 = low-order  byte (bits 8-15) first

	command		000	read disk
			001	read header
			010	write disk
			011	format track
			100	diagnostic operation
			101	get sector transferred count
			110	seek track
			111	recalibrate

	diagnostic code	<TBD>


* = to be checked for errors

	Are bits 0 and 1 in DOA word used for higher-order head bits?
	We assume so in this rev!




2007-Jul-25
	- substantially rewritten and enhanced driver to new driver template
	- DG/500 support for 6508, 6509 drives
	- support for Strobe Data container files and user-defined geometry
	- preliminary model number table
	- diagnostic command summary added

notes:
	- auto model number setup currently done only on init/term (enable/disable);
	  maybe defer until attach, or allow override option for attach
	- option exists to test for device busy when command output

to do:
	- integrate DPJ (floppy) controller into the DJP controller code
	- check proper word count transfer
	- complete model number handling on per-unit basis
	- determine Type and ID numbers for each model
	- model determination on per-unit basis on attach(?)
	- add text description to model table
	- table-based controller and unit handling
	- double/triple check DKINIT-type information
	- integrate with DKP driver(?)
	- make device code independent
	- 'djp_iorst' handling - set only on DOA/B/C or 
	  also on DIA/B/C?


DG/RDOS DJP driver notes:


; JAWA Controller Board

//	DG driver definitions
//	
//	DEVICE STATUS BITS
//	------------------
//	
//	WPROT=  1B00            ; WRITE PROTECTED
//	TRAK0=  1B01            ; HOME POSITION INDICATOR
//	DNTOK=  1B07            ; SELF TEST DIAGNOSTIC FAILURE
//	PWROF = 1B08            ; POWER IS OFF
//	DNRDY=  1B09            ; DISK NOT READY
//	SEKER=  1B10            ; SEEK ERROR
//	DLTER=  1B11            ; DATA LATE ERRORS (QUAD ONLY)
//	ADRER=  1B12            ; ADDRESS ERROR
//	CRCER=  1B13            ; CHECKSUM ERROR
//	OPTIM=  1B14            ; OPERATION TIMEOUT
//	BADSC=  1B15            ; BAD SECTOR


//       Drive I.D.  Disk Size
//       ----------  ---------
//          0 0 0      X X       -  1.26 MB quad density diskette (FOX)
//          0 0 1      X X       -   .35 MB ELF diskette (GRIFFIN)
//  --->    0 1 0      0 0       -   .41 MB GNOME diskette (JAWA)
//  --->               0 1       -   .82 MB GNOME diskette (JAWA)
//  --->    0 1 1      0 0       -  5.20 MB HAREM "mini-wini" (NOMAD)
//  --->               0 1       - 15.60 MB HAREM "mini-wini" (NOMAD)
//          1 0 0      X X       - 12.50 MB ECHO 1 (FOX)
//          1 0 1      0 0       -  5.20 MB CACTUS (GRIFFIN)
//                     0 1       - 10.40 MB CACTUS (GRIFFIN)
//                     1 0       - 15.60 MB CACTUS (GRIFFIN)
//          1 1 1      X X       - 25.00 MB ECHO 2 (FOX)

//       DIA Word Format - JAWA
//       ---------------
//	     |    |           |          |           |           |           |
//       ---------------------------------------------------------------------
//       |WP |Home| Drive ID     | 0   0 |DG |PWR|NOT|SK |DAT|ADR|CHK|OPT|BS <--bad sector?
//       |   |TK 0|              |       |MDE|OFF|RDY|ERR|LAT|ERR|SUM|TO |   |
//       ---------------------------------------------------------------------
//         0   1    2              5       7   8   9   10  11  12  13  14  15

        LDA     1,=34000        ; Mask for DRIVE ID bits in DIA
        AND     0,1             ; Get DRIVE ID bits
        LDA     2,=10000        ; Mask to identify JAWA controller

; The following values specify the various fields used by the
; JAWA controller to determine its current state and type of
; media being used.

; MOUNT/INIT indicator (0B0 = INIT, 1B0 = MOUNT)
;   Used internally to differentiate between INIT and the
;     various flavors of MOUNT
;   Used externally to differentiate between versions of
;     MOUNT flavor 1; 1B0 only requests automatic density
;     matching; 0B0!1B7!other bits requests specific
;     characteristics on DJn diskettes

.DUSR   MINIT=  1B0             ; MOUNT/INIT indicator

; MOUNT flavor bits (0 is INIT) (internal)

.DUSR   MNTF1=  1B2             ; MOUNT flavor 1
.DUSR   MNTF2=  2B2             ; MOUNT flavor 2
.DUSR   MNTF3=  3B2             ; MOUNT flavor 3

.DUSR   MNADM=  1B6             ; User requests
                                ;   automatic density matching

; Mode of operation (used externally)

.DUSR   CMODE=  0B7             ; Don't use bits 8-15 for mode
.DUSR   SMODE=  1B7             ; Set mode using bits 8-15

; Tracks per inch (used externally)

.DUSR   TPI48=  1B8             ; 2 step pulses to next track (48)
.DUSR   TPI96=  0B8             ; 1 step pulse to next track (96)

; Number of Heads (used externally)

.DUSR   NHED1=  0B9             ; 1 head (single sided media)
.DUSR   NHED2=  1B9             ; 2 heads (double sided media)

; Sectors per Track (used externally)

.DUSR   SPT08=  10B6            ;  8 sectors per track
.DUSR   SPT09=  11B6            ;  9 sectors per track
.DUSR   SPT10=  12B6            ; 10 sectors per track
.DUSR   SPT50=  62B6            ; 50 sectors per track

.DUSR   SPTMK=  77B6            ; Sectors/track mask

; Sector Descriptor (used internally only)

.DUSR   SD00=   00B13           ;  8 sectors,  512 bytes
.DUSR   SD02=   02B13           ;  9 sectors,  512 bytes
.DUSR   SD04=   04B13           ; 10 sectors,  512 bytes
.DUSR   SD12=   14B13           ; 50 sectors,  128 bytes
.DUSR   SD13=   15B13           ; 50 sectors,  256 bytes
.DUSR   SD14=   16B13           ; 50 sectors,  512 bytes
.DUSR   SD15=   17B13           ; 50 sectors, 1024 bytes

; Sector Size (used externally)

.DUSR   S0128=  0B13            ;  128 bytes per sector
.DUSR   S0256=  1B13            ;  256 bytes per sector
.DUSR   S0512=  2B13            ;  512 bytes per sector
.DUSR   S1024=  3B13            ; 1024 bytes per sector

; Head Swap (used externally)

.DUSR   HEAD0=  0B14            ; Head 0 is on the bottom (CP/M)
.DUSR   HEAD1=  1B14            ; Head 1 is on the top (rest of world)

; Byte Swap (used externally)

.DUSR   HBYTF=  0B15            ; High order byte first
.DUSR   LBYTF=  1B15            ; Low  order byte first


 */

#define	_NOVA_DJP_C_

#include "nova_defs.h"

#include "nova_cpu.h"
#include "nova_cis.h"
#include "nova_fpu.h"
#include "nova_map.h"

//       ---------------------------------------------------------------------
//       |WP |Home| Drive ID     | 0   0 |DG |PWR|NOT|SK |DAT|ADR|CHK|OPT|BS <--bad sector?
//       |   |TK 0|              |       |MDE|OFF|RDY|ERR|LAT|ERR|SUM|TO |   |
//       ---------------------------------------------------------------------
//         0   1    2              5       7   8   9   10  11  12  13  14  15
		/*--------------------------------------*/
		/*	  controller status flags	*/
		/*--------------------------------------*/

#define	DJP_S_WP	DG_BIT( 0)		/*  diskette Write Protected	*/
#define	DJP_S_T00	DG_BIT( 1)		/*  heads on track (cyl) zero	*/
						/*  B2-4 identifies disk system,*/
						/*  (DG says always 011)	*/
						/*  B5-6 disk type + capacity	*/
						/*	000 = DS, 48TPI floppy?	*/
						/*	001 = 15 MB		*/
						/*	010 = 38 MB		*/
						/*	011 = 70 MB		*/
#define	DJP_S_NOT_OK	DG_BIT( 7)		/*  controller failed self-test	*/
#define	DJP_S_PWR_OFF	DG_BIT( 8)		/*  power is off		*/
#define	DJP_S_NOT_RDY	DG_BIT( 9)		/*  drive not ready for commands*/
#define	DJP_S_SERROR	DG_BIT(10)		/*  seek error			*/
#define	DJP_S_DERROR	DG_BIT(11)		/*  data late error		*/
#define	DJP_S_AERROR	DG_BIT(12)		/*  address error		*/
#define	DJP_S_CERROR	DG_BIT(13)		/*  checkword error		*/
#define	DJP_S_TERROR	DG_BIT(14)		/*  timeout error		*/
#define	DJP_S_BERROR	DG_BIT(15)		/*  bad sector error		*/


#define	DJP_S_ERRORS	(DJP_S_NOT_OK | DJP_S_SERROR | DJP_S_DERROR | DJP_S_AERROR | DJP_S_CERROR | DJP_S_TERROR | DJP_S_BERROR)


//--------------------------------------------------------------------
//       DOA Word Format - JAWA/NOMAD (Deja Vu)
//       ---------------
//       -----------------------------------------------------------------
//       |Cylind.| Drive | Command   |     Cylinder # (low order)        | seek
//       |(high) | select|           |     Head      |      Sector       | r/w
//       -----------------------------------------------------------------
//        0     1 2     3 4         6 7           10   11              15
//
//       Note: JAWA supports only two diskette drives per controller
//
//       DIA Word Format - JAWA
//       ---------------
//       ---------------------------------------------------------------------
//       |WP !Home| Drive ID     | Drive |NOT|PWR|NOT|SK |DAT|ADR|CHK|OPT|BS |
//       |   |TK 0|              | Size  |OK |OFF|RDY|ERR|LAT|ERR|SUM|TO |   |
//       ---------------------------------------------------------------------
//       0   1    2              5       7   8   9   10  11  12  13  14  15
//
//       Drive I.D.  Disk Size
//       ----------  ---------
//          0 0 0      X X       -  1.26 MB quad density diskette (FOX)
//          0 0 1      X X       -   .35 MB ELF diskette (GRIFFIN)
//  --->    0 1 0      0 0       -   .41 MB GNOME diskette (JAWA)
//  --->               0 1       -   .82 MB GNOME diskette (JAWA)
//  --->    0 1 1      0 0       -  5.20 MB HAREM "mini-wini" (NOMAD)
//  --->               0 1       - 15.60 MB HAREM "mini-wini" (NOMAD)
//          1 0 0      X X       - 12.50 MB ECHO 1 (FOX)
//          1 0 1      0 0       -  5.20 MB CACTUS (GRIFFIN)
//                     0 1       - 10.40 MB CACTUS (GRIFFIN)
//                     1 0       - 15.60 MB CACTUS (GRIFFIN)
//          1 1 1      X X       - 25.00 MB ECHO 2 (FOX)
//
//
//
//       DIA Word Format - JAWA
//       ---------------
//
//       ---------------------------------------------------------------------
//       |WP |Home| Drive ID     | 0   0 |DG |PWR|NOT|SK |DAT|ADR|CHK|OPT|BS |
//       |   |TK 0|              |       |MDE|OFF|RDY|ERR|LAT|ERR|SUM|TO |   |
//       ---------------------------------------------------------------------
//       0   1    2              5       7   8   9   10  11  12  13  14  15
//
//
//
//----------------------------------------------------------------------------

		/*--------------------------------------*/
		/*	       disk functions		*/
		/*--------------------------------------*/
								
#define	DJP_F_READ	0			/*  read			*/
#define	DJP_F_RDHEADER	1			/*  read header			*/
						/*  <unused by hard drive>	*/
#define	DJP_F_WRITE	2			/*  write			*/
#define	DJP_F_FORMAT	3			/*  format track		*/
#define	DJP_F_DIAGS	4			/*  diagnostic operation	*/
#define	DJP_F_GETSECT	5			/*  get sector count		*/
#define	DJP_F_SEEK	6			/*  seek cylinder		*/
#define	DJP_F_RECAL	7			/*  recalibrate			*/



#define DJP_GET_UNIT(x)	(((x) >> 12) & 03)		/*  unit number from cmd word	*/
#define	DJP_GET_FUNC(x)	((x >> 9) & 0x0007)		/*  function from command word  */
#define	DJP_GET_CYL(x)	((x & 0777) | ((x & 0140000) >> 10)) /* cylinder from command word */
#define	DJP_GET_SURF(x)	(((x >> 5) & 00017) | ((x & 0140000) >> 5))	/* get head (surface) */
#define	DJP_GET_SECT(x)	(x & 037)			/*  B11-B15: 32 sector max	*/
#define	DJP_GET_DIAG(x)	(x & 037)			/*  B11-B15: diag operation	*/


#define	DJP_USTAT	u4				/* unit status */
#define	DJP_UCYL	u6				/* unit cylinder */


#define	MAX_SURF	drvp->surf	
#define	MAX_SECT	drvp->sect
#define	MAX_CYLS	drvp->cyls


#define DJP_NUMDR         2				/* #drives */
#define DJP_NUMWD       256				/* words/sector */

#define UNIT_V_AUTO     (UNIT_V_UF + 0)                 /* autosize */
#define	UNIT_V_SWAP	(UNIT_V_UF + 1)			/* swap bytes */
#define	UNIT_V_WP	(UNIT_V_UF + 2)			/* write protected */
#define UNIT_V_DTYPE	(UNIT_V_UF + 3)                 /* disk type */

#define UNIT_M_DTYPE    017				/* drive type mask */
							/* allocate 4 bits for type */
#define UNIT_AUTO       (1 << UNIT_V_AUTO)
#define	UNIT_SWAP	(1 << UNIT_V_SWAP)
#define UNIT_WPRT       (1 << UNIT_V_WP  )
/* UNIT_BUFABLE is SimH global definition */

#define UNIT_DTYPE	(UNIT_M_DTYPE << UNIT_V_DTYPE)
#define GET_DTYPE(x)    (((x) >> UNIT_V_DTYPE) & UNIT_M_DTYPE)

#define CYL             u4                              /* cylinder in unit */

#define	DRIVE_FLAGS	(uptr->flags)

#define	DJP_MEMSK	077777				/* controller memory address register mask */


#define DJP_DEBUG(x)    (djp_debug & (1<<(x)))

#define	TRC_DJP_INST	DJP_DEBUG(0)
#define	TRC_DJP_FUNC	DJP_DEBUG(1)
#define	TRC_DJP_SECT	DJP_DEBUG(2)
#define	TRC_DJP_POST	DJP_DEBUG(3)

#define	TRC_DJP_FP	stderr



static	int32	djp_instr	(DEVICE * dptr, int32 pulse, int32 code, int32 AC);
static 	t_stat	djp_svc		(UNIT *uptr);
static 	t_stat	djp_reset	(DEVICE *dptr);
static 	t_stat	djp_boot	(int32 unitno, DEVICE *dptr);
static 	t_stat	djp_attach	(UNIT *uptr, CONST char *cptr);
static	t_stat	djp_detach	(UNIT * uptr) ;
static 	t_stat	djp_go		(int32 pulse);
static 	t_stat	djp_set_size	(UNIT *uptr, int32 val, CONST char *cptr, void *desc);


static	int32	djp_cmd		=   0 ;		/* command word */
static	int32	djp_ma		=   0 ;		/* memory address */
static	int32	djp_wc		=   0 ;		/* word count */

static	int32	djp_status	=   0 ;		/* status register */
static	int32	djp_getsect	=   0 ;		/* last instruction a DOC? */
static	int32	djp_swait	= 100 ;		/* seek latency */
static	int32	djp_rwait	= 100 ;		/* rotate latency */
static	int32	djp_diagmode	=   0 ;		/* diagnostic mode */
static	int32	djp_map		=   0 ;		/* DCH map 0=A 1=B (no map B for floppy controller)*/
static	int32	djp_debug	=   0 ;		/* debug/trace flags */
static	int32	djp_admask	= 077777 ;	/* memory address (DOB/DIB) mask */

static	int	djp_id		= 02 ;		/*  disk ID:		*/
						/*	2   = diskette	*/
						/*	0-1 = ?		*/
						/*	  3 = 15 MB	*/
						/*      4-7 = ?		*/
static	int	djp_type	= 00 ;		/*  disk type:		*/
						/*	00 = DS, 48TPI	*/
						/*	01 = 15 MB	*/
						/*	10 = 38 MB	*/
						/*	11 = 70 MB	*/
static	int32	djp_func	= 0 ;		/* function (note no 	*/
						/*  overlapped seek	*/
						/*  supported by this	*/
						/*  controller)		*/



		/* device configuration table */

struct deptyp
	{
	int32	model ;				/* DG model */
	int32	surf ;				/* surfaces ("heads") */
	int32	sect ;				/* sectors */
	int32	cyls ;				/* cylinders */
	int32	size ;				/* total # blocks */
	int32	id ;				/* internal disk ID */
	int32	tipe ;				/* internal disk type */
	} ;

		//### conforms to 'drv_tab' device table entry numbers...

#define	TYPE_4513	0		/* [2/ 9/40] S/20 */
#define	TYPE_4514	0		/* [2/ 9/40] Nova, Eclipse */
#define	TYPE_6268	0		/* [2/ 9/40] Desktop Generation */
#define TYPE_6510	0		/* [2/ 9/40] DG/500 */

#define	TYPE_6302	1		/* [2/ 9/40] Desktop Generation 10[/SP], never announced */
#define	TYPE_6303	1		/* [2/ 9/40] Desktop Generation 20, 30,  never announced */
#define	TYPE_6511	1		/* [2/ 9/40] DG/500 */

#define	TYPE_MPT100	2		// [1/10/35] MP/100   0.36 MB floppy (2 surfaces)

#define	TYPE_IBMPC	3		// [2/ 8/40] IBM PC   0.32 MB floppy
#define	TYPE_IBMXT	0		// [1/ 8/40] IBM XT   0.64 MB floppy
#define	TYPE_IBMAT	1

#define	TYPE_DFLT	TYPE_6268
#define	SIZE_DFLT	(2 * 9 * 40 * DJP_NUMWD)


static struct deptyp drv_tab[] =
	{
/*	  Model	     Surfs   Sects	Cyls	Size			       ID    Type	   Description
TYPE_xxx  -----	     -----   -----	----	-----			       --    ----	   --------------------- */
/* 0 */	{  4514,	 2,	 9,	  40,	(( 2 *  9 *   40) * 512),	2,	0	},  // [2/ 9/40] DG STND  0.36 MB floppy
	/* 4513 */
	/* 6268 */
	/* 6510 */
	/* IBM XT */

/* 1 */	{  6511,	 2,	 9,	  80,	(( 2 *  9 *   80) * 512),	2,	1	},  // [2/ 9/80] DG DBL   0.73 MB floppy
	/* 6302 */
	/* 6303 */
	/* IBM AT */

/* 2 */	{  9998,	 2,	10,	  35,	(( 2 * 10 *   35) * 512),	2,	0	},  // [2/10/35] MP/100   0.36 MB floppy
	/* MP/100 (1 head support someday?) */

/* 3 */	{  9999,	 2,	 8,	  40,	(( 2 *  8 *   40) * 512),	2,	0	},  // [2/ 8/40] IBM PC   0.32 MB floppy
	/* IBM PC */

/*EOT*/	{  0  }
	} ;


/* DJP data structures
**	  
**	djp_dib		DJP device information block
**	djp_dev		DJP device descriptor
**	djp_unit	DJP unit list
**	djp_reg		DJP register list
**	djp_mod		DJP modifier list
*/



DEV_DIB_DEF( djp_dib, DEV_DJP, DG_MSK_BIT_DJP, INT_DJP, djp_instr )


static UNIT djp_unit[] =
	{
	{ UDATA (&djp_svc, (UNIT_FIX | UNIT_ATTABLE | UNIT_DISABLE | UNIT_AUTO | UNIT_ROABLE | (TYPE_DFLT << UNIT_V_DTYPE)), SIZE_DFLT) },
	{ UDATA (&djp_svc, (UNIT_FIX | UNIT_ATTABLE | UNIT_DISABLE | UNIT_AUTO | UNIT_ROABLE | (TYPE_DFLT << UNIT_V_DTYPE)), SIZE_DFLT) },
	} ;


static REG djp_reg[] =
	{
	DEV_DG_REG_DEF( djp_dib, INT_V_DJP )

	{ ORDATA ( STATUS	, djp_status	, 16	) },
	{ ORDATA ( MA		, djp_ma	, 16	) },
	{ ORDATA ( MAMASK	, djp_admask	, 16	) },

	{ DRDATA ( TRACE	, djp_debug	, 32	) },
	{ FLDATA ( DIAG		, djp_diagmode	, 0	) },
	{ URDATA ( CAPAC	, djp_unit[0].capac, 10, T_ADDR_W, 0, DJP_NUMDR, PV_LEFT | REG_HRO) },
	{ DRDATA ( STIME	, djp_swait	, 24	), (REG_NZ | PV_LEFT) },
	{ DRDATA ( RTIME	, djp_rwait	, 24	), (REG_NZ | PV_LEFT) },
//###	{ FLDATA ( STOP_IOE	, djp_stopioe,  0 ) },

	{ NULL }
	} ;


static MTAB djp_mod[] =
	{
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_4514   << UNIT_V_DTYPE) + UNIT_ATT, "4514"   , NULL, NULL },
//	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_4513   << UNIT_V_DTYPE) + UNIT_ATT, "4513"   , NULL, NULL },
//	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6268   << UNIT_V_DTYPE) + UNIT_ATT, "6268"   , NULL, NULL },
//	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6510   << UNIT_V_DTYPE) + UNIT_ATT, "6510"   , NULL, NULL },

//	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6302   << UNIT_V_DTYPE) + UNIT_ATT, "6302"   , NULL, NULL },
//	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6303   << UNIT_V_DTYPE) + UNIT_ATT, "6303"   , NULL, NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6511   << UNIT_V_DTYPE) + UNIT_ATT, "6511"   , NULL, NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_MPT100 << UNIT_V_DTYPE) + UNIT_ATT, "MPT/100", NULL, NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_IBMPC  << UNIT_V_DTYPE) + UNIT_ATT, "IBM PC" , NULL, NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_IBMXT  << UNIT_V_DTYPE) + UNIT_ATT, "IBM XT" , NULL, NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_IBMAT  << UNIT_V_DTYPE) + UNIT_ATT, "IBM AT" , NULL, NULL },


	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_4514   << UNIT_V_DTYPE),  "4514"   , NULL, NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6268   << UNIT_V_DTYPE),  "6268"   , NULL, NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6510   << UNIT_V_DTYPE),  "6510"   , NULL, NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_MPT100 << UNIT_V_DTYPE),  "MPT/100", NULL, NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_IBMPC  << UNIT_V_DTYPE),  "IBM PC" , NULL, NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_IBMXT  << UNIT_V_DTYPE),  "IBM XT" , NULL, NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_IBMAT  << UNIT_V_DTYPE),  "IBM AT" , NULL, NULL },

	{ (UNIT_DTYPE), (TYPE_4514 << UNIT_V_DTYPE), NULL, "4514"   , &djp_set_size  , NULL, NULL, "Model 4514/4524/6268/6510 Nova-Eclipse/S20/Desktop/DG-500  368 KB" },

//	{ (UNIT_DTYPE), (TYPE_4514 << UNIT_V_DTYPE), NULL, "4514"   , &djp_set_size, NULL, NULL, "Model 4514 Nova/Eclipse  Jawa diskette,  368 KB" },
//	{ (UNIT_DTYPE), (TYPE_4513 << UNIT_V_DTYPE), NULL, "4513"   , &djp_set_size, NULL, NULL, "Model 4513 S/20          Jawa diskette,  368 KB" },
//	{ (UNIT_DTYPE), (TYPE_6268 << UNIT_V_DTYPE), NULL, "6268"   , &djp_set_size, NULL, NULL, "Model 6268 Desktop       Jawa diskette,  368 KB" },
//	{ (UNIT_DTYPE), (TYPE_6510 << UNIT_V_DTYPE), NULL, "6510"   , &djp_set_size, NULL, NULL, "Model 6510 DG/500        Jawa diskette,  368 KB" },

	{ (UNIT_DTYPE), (TYPE_6302   << UNIT_V_DTYPE), NULL, "6302"   , &djp_set_size, NULL, NULL, "Model 6302/6303/6511      Desktop/DG-500                   730 KB" },
//	{ (UNIT_DTYPE), (TYPE_6302   << UNIT_V_DTYPE), NULL, "6302"   , &djp_set_size, NULL, NULL, "Model 6302 Desktop 10    Jawa diskette,  730 KB (never announced)" },
//	{ (UNIT_DTYPE), (TYPE_6303   << UNIT_V_DTYPE), NULL, "6303"   , &djp_set_size, NULL, NULL, "Model 6303 Desktop 20/30 Jawa diskette,  730 KB (never announced)" },
//	{ (UNIT_DTYPE), (TYPE_6511   << UNIT_V_DTYPE), NULL, "6511"   , &djp_set_size, NULL, NULL, "Model 6511 DG/500        Jawa diskette,  730 KB" },

	{ (UNIT_DTYPE), (TYPE_MPT100 << UNIT_V_DTYPE), NULL, "MPT/100", &djp_set_size, NULL, NULL, "Model MPT/100                                              360 KB" },

	{ (UNIT_DTYPE), (TYPE_IBMPC  << UNIT_V_DTYPE), NULL, "IBM PC" , &djp_set_size, NULL, NULL, "IBM PC  [2/8/40  48 TPI]                                   320 KB" },
	{ (UNIT_DTYPE), (TYPE_IBMXT  << UNIT_V_DTYPE), NULL, "IBM XT" , &djp_set_size, NULL, NULL, "IBM XT  [2/9/40  96 TPI]                                   368 KB" },
	{ (UNIT_DTYPE), (TYPE_IBMAT  << UNIT_V_DTYPE), NULL, "IBM AT" , &djp_set_size, NULL, NULL, "IBM AT  [2/9/80  96 TPI]                                   730 KB" },


	{ UNIT_SWAP   , UNIT_SWAP   , "swap"  ,     "swap", NULL, NULL, NULL, "swap data bytes"                        },
	{ UNIT_SWAP   , 0           , NULL    ,   "noswap", NULL, NULL, NULL, "do not swap data bytes [DEFAULT]"       },
	{ UNIT_BUFABLE, UNIT_BUFABLE, "buffer",   "buffer", NULL, NULL, NULL, "buffer file in memory"                  },
	{ UNIT_BUFABLE, 0           , NULL    , "nobuffer", NULL, NULL, NULL, "do not buffer file in memory [DEFAULT]" },
	
	{ 0 }
	};


/*	DEVICE
**		...
**		ctx	---> DIB
**		...		DG device code
**				DG interrupt mask
**				DG instruction handler
**				SimH device mask bit
**
**	DEVICE	defined in SimH 'simh_defs.h'
**	UNIT	defined in SimH 'simh_defs.h'
**
**	
*/

DEVICE djp_dev =
	{
	"DJP",			/* device name */
	djp_unit,		/* device unit table pointer */
	djp_reg,		/* device registers */
	djp_mod,		/* device modifiers */
	DJP_NUMDR,		/* number of units */
	 8,			/* address radix */
	30,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	16,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	djp_reset,		/* reset   routine */
	djp_boot,		/* boot    routine */
	djp_attach,		/* attach  routine */
	djp_detach,		/* detach  routine */
	&djp_dib,		/* 'context' pointer */
	DEV_DISABLE		/* flags */
	} ;



	/*--------------------------------------------------------------*/
	/*			     djp_reset				*/
	/*--------------------------------------------------------------*/

static t_stat djp_reset (DEVICE * dptr)
	{
	int32	u ;
	UNIT *	uptr ;

	djp_cmd		=  0 ;			/* command word */
	djp_ma		=  0 ;			/* memory address */
	djp_wc		=  0 ;			/* word count */
	djp_status	=  0 ;			/* status register */
	djp_getsect	=  0 ;			/* last instruction a DOC? */
	djp_diagmode	=  0 ;			/* diagnostic mode */
	djp_map		=  0 ;			/* DCH map 0=A 1=B */

	DEV_CLR_BUSY( INT_DJP ) ;		/*  clear busy    */
	DEV_CLR_DONE( INT_DJP ) ;		/*  clear done    */
	DEV_UPDATE_INTR ;        		/*  update ints    */

	for (u = 0; u < DJP_NUMDR; u++)
		{				 /* loop thru units */
		uptr = djp_dev.units + u ;
		sim_cancel (uptr) ;		/* cancel activity */
		uptr->DJP_UCYL = 0 ;		/* [re]set any other status? */
		}
	return ( SCPE_OK ) ;
	}


#define	SWAP_BYTES( t )	if (uptr->flags & UNIT_SWAP) { t = (uint16) (((t >> 8) & 0x00FF) | ((t & 0x00FF) << 8)) ; }

	/*--------------------------------------------------------------*/
	/*			     djp_svc				*/
	/*--------------------------------------------------------------*/

static t_stat djp_svc (UNIT * uptr)
	{
	int32	dtype ;
	uint16	tbuf[DJP_NUMWD] ;				/* transfer buffer */
	int32	rval ;
	int	sk, ss, sf, sc, block, ba ;
	int32	err ;
	struct deptyp *	drvp ;
	int	u ;
	uint32	wc ;
	uint16	tw ;

	rval	= SCPE_OK ;
	u 	= uptr - djp_dev.units ;			/* get unit number */
	dtype	= GET_DTYPE(uptr->flags) ;			/* get drive type */
	drvp	= &drv_tab[ dtype ] ;

	if ( (uptr->flags & UNIT_ATT) == 0 )			/* not attached? */
		{
		djp_status = djp_status | DJP_S_NOT_RDY ;	/* error (changed during queue time?) */
		return ( SCPE_OK ) ;
		}

	switch (djp_func)
		{
	case 0:	/* read */
	case 1:	/* read header */
	case 2:	/* write */
		sk	= ((djp_wc & 0xFF00) >> 8) ;
		sk	= ((-1 - 0x0FFF) | (djp_wc & 0xFFFF)) ;
		ss	= DJP_GET_SECT( djp_cmd ) ;
		sf	= DJP_GET_SURF( djp_cmd ) ;
		sc	= uptr->DJP_UCYL ;
		block	= (((MAX_SURF * MAX_SECT) * sc) + (MAX_SECT * sf) + ss) ;

		if ( TRC_DJP_FUNC )
			{
			fprintf( TRC_DJP_FP,
				"  [%s:%c  %-5s:  %3d / %2d / %2d   %2d   %08d   %06o ] \r\n",
				"DJP",
				(char) (u + '0'),
				(
				  (djp_func == 0) ?	"read"
				: (djp_func == 1) ?	"read header"
				: (djp_func == 2) ?	"write"
				:			"<?>"
				),
				(unsigned) (sc),
				(unsigned) (sf),
				(unsigned) (ss),
				(unsigned) ((-sk) >> 8),
				(unsigned) (block),
				(unsigned) (djp_ma & 0xFFFF) /* show all 16-bits in case DCH B erroneously specified */
				) ;
			}

		if ((uptr->flags & UNIT_ATT) == 0)			/* not attached? */
			{
			djp_status = djp_status | DJP_S_NOT_RDY ;
			}
		else if (
			   (uptr->DJP_UCYL        >= MAX_CYLS)	/* bad cylinder */
			|| (DJP_GET_SURF(djp_cmd) >= MAX_SURF)	/* bad surface */
			|| (DJP_GET_SECT(djp_cmd) >= MAX_SECT)	/* or bad sector? */
			)
			{
			SET_BITS( djp_status, DJP_S_AERROR ) ;
			}
		else for ( ; sk < 0 ; sk += 256, ss++, block++ )
			{
			err = MAX_SURF ;
			err = MAX_SECT ;
			err = MAX_CYLS ;

			/* do for each sector to transfer... */
			if (djp_ma & 0x8000)
				{
				SET_BITS( djp_status, (DJP_S_NOT_OK | DJP_S_AERROR) ) ;
				}
			if (ss >= MAX_SECT)
				{
				ss = 0 ;
				if ((++sf) >= MAX_SURF)
					{
					sf-- ;
					SET_BITS( djp_status, DJP_S_AERROR ) ;
					}
				}
			ba  = block * 512 ;
			err = fseek (uptr->fileref, ba, SEEK_SET);         /* position drive */
			if (djp_status & DJP_S_ERRORS)
				{
				break ;
				}
			if (djp_func == 0)
				{
				/* read from "disk" */

		//###		wc = fxread (tbuf, sizeof(uint16), DSK_NUMWD, uptr->fileref);
				wc = fread (tbuf, sizeof(uint16), DJP_NUMWD, uptr->fileref);
				for ( ; wc < DJP_NUMWD ; wc++ )
					tbuf[wc] = 0;
				if ((err = ferror(uptr->fileref)))
					{
					//### djp_stopioe?
					SET_BITS( djp_status, DJP_S_NOT_OK ) ;
					break ;
					}
				//### (test for djp_ma overflow in here?)
				for ( wc = 0 ; wc < DJP_NUMWD ; wc++ )
					{				 /* loop thru buffer */
					tw = tbuf[wc] ;
					SWAP_BYTES( tw )
					DMEM_WRITE( 0 /* no B map */, (djp_ma & DJP_MEMSK), tw ) ;
					djp_ma = (uint16) ((djp_ma + 1) & DJP_MEMSK) ;
					}
				}
			else if (djp_func == 1)
				{
				/* read header */

				if (djp_wc != 0)
					{

					sk	= ((-1 - 0x0FFF) | (djp_wc & 0xFFFF)) ;
					ss	= DJP_GET_SECT( djp_cmd ) ;
					sf	= DJP_GET_SURF( djp_cmd ) ;
					sc	= uptr->DJP_UCYL ;
					block	= (((MAX_SURF * MAX_SECT) * sc) + (MAX_SECT * sf) + ss) ;

					DMEM_WRITE( 0 /* no B map */, (djp_ma & DJP_MEMSK), ((sc << 8) | sf) ) ;
					djp_ma = (uint16) ((djp_ma + 1) & DJP_MEMSK) ;
					++djp_wc ;
					}
				if (djp_wc != 0)
					{
					DMEM_WRITE( 0 /* no B map */, (djp_ma & DJP_MEMSK), ((ss << 8) | 2 /* 512 bytes */) ) ;
					djp_ma = (uint16) ((djp_ma + 1) & DJP_MEMSK) ;
					++djp_wc ;
					}
				if (djp_wc != 0)
					{
					DMEM_WRITE( 0 /* no B map */, (djp_ma & DJP_MEMSK), 0 ) ;
					djp_ma = (uint16) ((djp_ma + 1) & DJP_MEMSK) ;
					++djp_wc ;
					}
				if (djp_wc != 0)
					{
					// should we tell the user?
					}
				break ;
				}
			else if (djp_func == 2)
				{
				/* write to "disk" */
				for ( wc = 0 ; wc < DJP_NUMWD ; wc++ )
					{        /* loop into buffer */
					tw = (uint16) DMEM_READ( 0 /* no B map */, (djp_ma & DJP_MEMSK) );
					SWAP_BYTES( tw )
					tbuf[wc] = tw ;
					djp_ma = (uint16) ((djp_ma + 1) & DJP_MEMSK) ;
					}
				//### (test for djp_ma overflow in here?)
		//###		fxwrite (tbuf, sizeof(int16), DJP_NUMWD, uptr->fileref);
				fwrite (tbuf, sizeof(int16), DJP_NUMWD, uptr->fileref);
				if ( (err = ferror(uptr->fileref)) )
					{
					//### djp_stopioe?
					SET_BITS( djp_status, DJP_S_NOT_OK ) ;
					break;
					}
				}
			else
				{
				// internal error!
				//### djp_stopioe?
				SET_BITS( djp_status, DJP_S_NOT_OK ) ;
				}
			}
		break ;

//	case 6:	/* seek */
//	case 7:	/* recal */
		/* <clear BUSY, set DONE, then leave!> */
		}
	DEV_CLR_BUSY( INT_DJP ) ;
	DEV_SET_DONE( INT_DJP ) ;
	DEV_UPDATE_INTR ;
	return ( SCPE_OK ) ;
	}


		/*----------------------------------------------*/
		/*		      djp_io			*/
		/*----------------------------------------------*/

	static int32 djp_io(  DEVICE * dptr )
		{
		UNIT *		uptr ;
		int32		dtype ;
		struct deptyp *	drvp ;
		int32		result ;
		S_word		statum ;
		int32		cylnum ;

		result	= SCPE_OK ;					/* assume good result */
		uptr	= djp_dev.units + DJP_GET_UNIT(djp_cmd) ;	/* point to correct disk drive unit */
		dtype	= GET_DTYPE(uptr->flags) ;
		drvp	= &drv_tab[ dtype ] ;
		statum	= (S_word) ((drvp->id << 11) | (drvp->tipe << 9)) ;
		djp_func= DJP_GET_FUNC(djp_cmd) ;

		if (djp_func == 5)
			{
			/* diagnostic operation */
			/* ignore these commands since AOS uses them(!) */
			DEV_CLR_BUSY( INT_DJP ) ;
			DEV_SET_DONE( INT_DJP ) ;
			DEV_UPDATE_INTR ;
			return ( result ) ;
			}
		if ( ((uptr->flags & UNIT_ATT) == 0) || sim_is_active(uptr) )
			{
			SET_BITS( statum, DJP_S_NOT_RDY ) ;
			DEV_CLR_BUSY( INT_DJP ) ;
			DEV_SET_DONE( INT_DJP ) ;
			DEV_UPDATE_INTR ;
			return ( result ) ;
			}

		switch ( djp_func )
			{
		case 1:	/* reserved (for floppies) */
		case 3:	/* format */
			DEV_CLR_BUSY( INT_DJP ) ;
			DEV_SET_DONE( INT_DJP ) ;
			DEV_UPDATE_INTR ;
			return ( SCPE_IOERR ) ;

		case 0:	/* read */
		case 2:	/* write */
			if (DJP_GET_SURF(djp_cmd) >= MAX_SURF)		/* bad surface */
				{
				djp_status = djp_status | DJP_S_AERROR ;	/* older drives may not even do this... */
				DEV_CLR_BUSY( INT_DJP ) ;
				DEV_SET_DONE( INT_DJP ) ;
				DEV_UPDATE_INTR ;
				break ;
				}
			if (DJP_GET_SECT(djp_cmd) >= MAX_SECT)		/* or bad sector? */
				{
				djp_status = djp_status | DJP_S_AERROR ;	/* newer disks give this error  */
				DEV_CLR_BUSY( INT_DJP ) ;
				DEV_SET_DONE( INT_DJP ) ;
				DEV_UPDATE_INTR ;
				break ;
				}
			if (djp_rwait)
				{
				sim_activate( uptr, djp_rwait ) ;
				}
			else
				{
				djp_svc( uptr ) ;
				}
			break ;

		case 4:	/* diagnostic operation */
			/* ignore these commands since AOS uses them(!) */
			DEV_CLR_BUSY( INT_DJP ) ;
			DEV_SET_DONE( INT_DJP ) ;
			DEV_UPDATE_INTR ;
			break ;

		case 5:	/* get sector count */
			djp_getsect = 1 ;
			DEV_CLR_BUSY( INT_DJP ) ;
			DEV_SET_DONE( INT_DJP ) ;
			DEV_UPDATE_INTR ;
			break ;

		case 7:	/* recalibrate */
		case 6:	/* seek */
			cylnum = (djp_func == 7 /* recal? */)
					? 0
					: DJP_GET_CYL( djp_cmd ) ;
			if (cylnum >= drv_tab[dtype].cyls)     /* bad cylinder? */
				{
				djp_status = djp_status | DJP_S_SERROR ;
				DEV_CLR_BUSY( INT_DJP ) ;
				DEV_SET_DONE( INT_DJP ) ;
				DEV_UPDATE_INTR ;
				/* update unit status */
				}
			else
				{
				if ((djp_func == 7) /* recal? */ && (cylnum & DG_BIT(7)))
					{
					}
				uptr->DJP_UCYL  = cylnum ;
				djp_func	= 6 ;		/* force to 'seek' function */
				if (djp_swait)
					{
					sim_activate ( uptr, djp_swait ) ;
					}
				else
					{
					djp_svc( uptr ) ;
					}
				}
			}
		//### update unit status from global status?
		return ( result ) ;
		}


		/*----------------------------------------------*/

	static int32 djp_dia( DEVICE * dptr, int32 * ac )
		{
		UNIT *		uptr ;
		int32		dtype ;
		struct deptyp *	drvp ;
		S_word		statum ;
		S_word		tmp ;


		uptr	= djp_dev.units + DJP_GET_UNIT(djp_cmd) ;	/* point to correct disk drive unit */
		dtype	= GET_DTYPE (uptr->flags) ;
		drvp	= &drv_tab[ dtype ] ;
		statum	= (S_word) ((drvp->id << 11) | (drvp->tipe << 9)) ;
		if (! (uptr->flags & UNIT_ATT) )			/* update unit ready flag */
			{
			SET_BITS( statum, DJP_S_NOT_RDY ) ;
			}
		else
			{
			/* add WP - Write Protect bit support */
			if (uptr->DJP_UCYL == 0)
				{
				SET_BITS( statum, DJP_S_T00 ) ;
				}
			tmp = (djp_getsect)
				? (djp_status & 0037)
				: ((uptr->DJP_USTAT >> 16) & DJP_S_ERRORS) ;
			SET_BITS( statum, tmp ) ;
			}
		djp_status = statum ;
		*ac = statum ;
		return ( SCPE_OK ) ;
		}


	static int32 djp_doa( DEVICE * dptr, int32  ac )
		{
		djp_cmd  = (S_word) ac ;

		/*  big bunch'o things need to go here!  */

		djp_getsect = (DJP_GET_FUNC(djp_cmd) == 5) ;	/* set 'get sector count' flag */
		return ( SCPE_OK ) ;
		}


	static int32 djp_ddib( DEVICE * dptr, int32 * ac )
		{
		*ac = (djp_ma & djp_admask) ;
		return ( SCPE_OK ) ;
		}


	static int32 djp_dob( DEVICE * dptr, int32  ac )
		{
		djp_ma = (ac & djp_admask) ;
		return ( SCPE_OK ) ;
		}


	static int32 djp_dic( DEVICE * dptr, int32 * ac )
		{
		*ac = (djp_wc & 0177777) ;
		return ( SCPE_OK ) ;
		}


	static int32 djp_doc( DEVICE * dptr, int32  ac )
		{
		djp_wc = (ac & 0177777) ;
		return ( SCPE_OK ) ;
		}


	static int32 djp_start( DEVICE * dptr, int32 result )
		{
		DEV_SET_BUSY( INT_DJP ) ;
		DEV_CLR_DONE( INT_DJP ) ;
		DEV_UPDATE_INTR ;
		result = djp_io(dptr) ;
		return ( result ) ;
		}


	static int32 djp_clear( DEVICE * dptr, int32 result )
		{
		djp_reset( dptr ) ;
		return ( result ) ;
		}


	static int32 djp_iopls( DEVICE * dptr, int32 result )
		{
		DEV_CLR_DONE( INT_DJP ) ;
		DEV_UPDATE_INTR ;
		return ( result ) ;
		}


	/*--------------------------------------------------------------*/
	/*			       djp_instr			*/
	/*--------------------------------------------------------------*/

static int32 djp_instr (DEVICE * dptr, int32 pulse, int32 code, int32 AC)
	{
	int		result ;

	result = SCPE_OK ;
	IO_TRACE_INST( TRC_DJP_INST, TRC_DJP_FP )
	switch ( code )
		{
	case ioNIO:	/*  <nothing to do>  */			break ;
	case ioDIA:	result = djp_dia( dptr, &AC ) ;		break ;
	case ioDOA:	result = djp_doa( dptr,  AC ) ;		break ;
	case ioDIB:	result = djp_ddib( dptr, &AC ) ;	break ;
	case ioDOB:	result = djp_dob( dptr,  AC ) ;		break ;
	case ioDIC:	result = djp_dic( dptr, &AC ) ;		break ;
	case ioDOC:	result = djp_doc( dptr,  AC ) ;		break ;
	case ioSKP:	DEV_RETURN( SCPE_IOERR, AC ) /* (should never come here) */
		}
	IO_TRACE_RETURN_AC( TRC_DJP_INST, TRC_DJP_FP )
	switch ( pulse )
		{
	case iopN:	/* <nothing to do> */			break ;
	case iopS:	result = djp_start( dptr, result ) ;	break ;
	case iopC:	result = djp_clear( dptr, result ) ;	break ;
	case iopP:	result = djp_iopls( dptr, result ) ;	break ;
		}
	result = (result << 16) | (AC & 0177777) ;
	IO_TRACE_RESULT( TRC_DJP_INST, TRC_DJP_FP, result )
	return ( result ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    djp_attach				*/
	/*--------------------------------------------------------------*/

static t_stat djp_attach (UNIT *uptr, CONST char *cptr)
	{
	int32 i, p;
	t_stat   r;

	uptr->capac = drv_tab[ GET_DTYPE(uptr->flags) ].size;    /* restore capac */

	CLR_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ;
	if ( DRIVE_FLAGS & UNIT_BUFABLE )
		{ SET_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ; }
	r = attach_unit (uptr, cptr);                           /* attach */

//	if file is read-only
//		uptr->flags |= UNIT_WP

	if ((r != SCPE_OK) || !(uptr->flags & UNIT_AUTO))	/* autosize? */
		{
		CLR_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ;	/* nope */
		return ( r ) ;
		}
	if ((p = sim_fsize (uptr->fileref)) == 0)               /* get file size */
		return ( SCPE_OK ) ;
	for (i = 0; drv_tab[i].sect != 0; i++)
	    if (p == (drv_tab[i].size * (int32) sizeof (uint16)))
		{
		uptr->flags = (uptr->flags & ~UNIT_DTYPE) | (i << UNIT_V_DTYPE);
		uptr->capac = drv_tab[i].size;
		return ( SCPE_OK ) ;
		}
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    djp_detach				*/
	/*--------------------------------------------------------------*/

static t_stat djp_detach (UNIT * uptr)
	{
	t_stat	r ;

	r = detach_unit( uptr ) ;
	CLR_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ;	/* clear 'must buffer' flag, retain 'may buffer' flag */
	return ( r ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    djp_set_size			*/
	/*--------------------------------------------------------------*/

static t_stat djp_set_size (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
	{
	if (uptr->flags & UNIT_ATT)
		{ return ( SCPE_ALATT ) ; }	/* unit already attached */
	uptr->capac = drv_tab[GET_DTYPE(val)].size ;
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			      djp_boot				*/
	/*--------------------------------------------------------------*/

static t_stat djp_boot (int32 unitno, DEVICE * devp)
	{
	DIB  *	dibp ;

	/* use DG bootstrap because some DG OSes rely upon its side-effects(!) */
	if ( unitno != 0 )
		{ return ( SCPE_ARG ) ; }	/* boot only from unit 0 */
	dibp = devp->ctxt ;
	if (dibp == NULL)
		{ return ( SCPE_ARG ) ; }	/* what?  no context pointer? */
	djp_reset( devp ) ;
	boot_device( devp, (0100000 /* Data Channel device */ + ((dibp->dnum) & 077) /* device code */) ) ;
	return ( SCPE_OK ) ;
	}


/************************************************************************/
/*                           end of NOVA_DJP.C                          */
/************************************************************************/
