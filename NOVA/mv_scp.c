/************************************************************************/
/*                                                                      */
/*                             M V _ S C P . C                          */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2001-2024, Wild Hare Computer Systems, Inc.            */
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

#define	_MV_SCP_C_

#include "nova_defs.h"

#include "mv_cpu.h"
#include "nova_io.h"

#include <time.h>


/*
release

enh	SimH [no]Time modifier added (was bootClock).

WARN:	AOS/VS 7.73 needs SCP zone support if SCP time support enabled, else system panic on initializtion!



to do:
	- Linux get_timezone() fix
	- rest of SCP support (config, etc.)

------


	parameters/defines:

		CPUID value
		model # mask
		model # shift
		uCode mask
		uCode shift

	CPU model #s
	ERCC access type bit definitions

	info block definitions

	definable items:
		time
		date
		GMT offset

	SCP tracing/debugging
		all I/O instructions
		all non-skip I/O instructions
		higher-level function summary


	SCP debug:     0 = no trace/debug
		    0x01 = trace all instructions
		    0x02 = trace SCP functions


to do:
	support get system config command (function 012)
	use -1 for undefined SCPtoCPU/CPUtoSCP indicator since
	0 is a valid address.
	SCP/Host info blocks non-zero first word busy indicator.
	determine if VSCP support should update DN flag (i.e. if
	 delay is 0 then don't do DN and interrupts)?  What does
	 DG do?
	Support all of the various other nits and nats of a real SCP.
	Support "old" and "new" SCP block and function styles.

tests:
	E80PIOV is good test of the secret diagnostic mode.


new options
	new format or old format info blocks
	microcoded or separate SCP (delay == 0?)
	allow <set date + time> function
	allow <set GMT offset>  function
	allow <enter diag mode> function
	allow <get config info> function
		what devices, memory and functions?

Notes:	If SCP_DELAY is set (i.e. separate SCP exists) then
	boot time and date is not assumed available from the SCP?

	DG considers MV SCPs exist in two flavors:

	- SCP	an asynchronous, separate device that takes more than
		five (5) instructions to execute any SCP command;

	- VSCP	a firmware/microcoded SCP, SCP commands finished
		before next MV macroinstruction gets executed,
		DN flag may not get set (or even exist!)

	These are also called "Virtual SCPs" and "Attached SCPs".

	AOS/VS [II] does time-out checking of SCP commands and will
	issue a DOBS of command 0 (NO-OP) if a timeout occurs.

	SCP <---> Host memory area is in unmapped page zero (0 - 0377).

	SCP has some type of "diagnostic mode" but I don't believe that it
	is enabled by just doing an NIOC 0,45 since the interrupt service
	routines would execute this instruction by default.

	SCP diagnostic mode currently entered with function 127.  Is this right?

	SCP/Host info blocks use non-zero first word in some cases to indicate
	that the SCP is still busy in some cases... we do not fully implement
	this yet (or know all the permutations).

	bootHour/Minute/Second/Month/Day/Year overrides any corresponding native
	value; controlled by 'set SCP [no]time'.

	SCP secret "diagnostic mode" is entered with function code 127.  SCP
	reporting is disabled and returned status is -1.  The next SCP command
	information block is echoed back to the host in complemented form and
	diagnostic mode is cleared.  The info block is eight (8) words and other
	handshaking is performed (check code below for details).

	DG "Kite" MV provides additional DCH activity flags in some instructions
	that are undocumented.  I think these are in the upper accumulator bits
	in the DIB status word so are incompatible with standard 16-bit I/O real
	channel.

	This module was not intended to support multiple SCP instances.

	AOS/VS modules SCPDR.SR, SCPER.SR, SINIT.SR and SINIT1.SR are primary users of the SCP.

	We current pretend we support setting the SCP GMT offset and the set date/time functions
	but do not perform any parameter validation.

	E80PIOV rev 4 diagnostics test the SCP functions.  The program check the
	machine it is executing on by issuing a NCLID instruction (get machine # in AC0).
	RTC is required for proper diag operation (for proper independent time base).
	Machine codes tested for are:

		8760.	MV/4000
		8468.	MV/4000 IOC
		8764.	MV/4000 G
		9690.	MV/6000
		9670.	MV/8000 C
		9340.	MV/8000
		9680.	MV/8000 II
		8690.	MV/C350
		8780.	MV/10000
		
	Change E80PIOV 7117 / 000412  <--- 401
	to eliminate timing errors in the darn diagnostic.


	I/O instruction summary
	-----------------------

	DOA	<ignored>
	DOB	set SCP command
		    <left  byte> = command (0-0x7F) + logging bit (0x80)
		    <right byte> = (it depends on command) (1)
	DOC	<ignored>
	DIA	<ignored>
	DIB	get SCP status
		(0 = good status (normally), <> 0 = error status (normally))
	DIC	<ignored>

	S	execute SCP command (hopefully previously set via DOB instruction)
	C	clear BZ and DN flags  (does it stop operation?)
	P	<ignored>

	BZ	0 = SCP available (not busy)
		1 = SCP is busy
	DN	0 = SCP available or is busy,
		1 = SCP action is done (2)

	Interrupt mask bit: 1B15 or 1B14


	(1) if SCP <---> Host parameter block is used then the right byte of the
		command word contains the Host memory address
	(2) DN flag may not exist or get set in VSCP systems



	Get/Set Date + Time Info Block Format:


		Word		Contents

			+----------------------+
		0	|  block type:    1    |
			+----------------------+
		1	|  seconds (0-59.)     |
			+----------------------+
		2	|  minutes (0-59.)     |
			+----------------------+
		3	|  hours (0-23.)       |
			+----------------------+
		4	|  days (1-31.)        |
			+----------------------+
		5	|  months (1-12.)      |
			+----------------------+
		6	|  years (since 1900)  |
			+----------------------+

		Notes:	ALL OF THE ABOVE VALUES ARE IN PACKED DECIMAL
			(I.E., BINARY CODED DECIMAL) FORMAT!!!

			IF THE BOOT CLOCK DOES NOT KNOW WHAT THE CURRENT TIME/DATE
			IS, ALL 6 VALUES WILL BE ZERO.

			Set time function will have a non-zero value in word 0
			by convention.


	Get/Set GMT Offset Info Block Format:

		Word		Contents

			+----------------------+
		0	|  block type:  2      |
			+----------------------+
		1	|               0      |
			+----------------------+
		2	|  minutes (0-59.)     |
			+----------------------+
		3	|  hours (0-23.)       |
			+----------------------+
		4	|               0      |
			+----------------------+
		5	|               0      |
			+----------------------+
		6	|               0      |
			+----------------------+
		7	|   sign:  0 or 1      |
			+----------------------+

			Set time function will have a non-zero value in word 0
			by convention.


Reference:

	Somewhat accurate information provided in DG publication:

	014-001371-01 Eclipse MV/5000 DC Series Principles of Operation

	MV/4000 documentation, principles document(s)

	(AOS 7.70 ST, vol 1, has 'SCPI' init code - need to grok its details)

 */


#if	defined(_DG_DOCUMENTATION_)

From AOS/RT-32 source code: 071-001665-00__AOS-RT32_rev_5.10_ST__3917-30-H__1982-1992.9trk



; CPUID PARAMETERS FOR DETERMINING THE CURRENT UCODE REVISION

.DUSR   MV4000=         8760.           ; MODEL # FOR MV4000 (NEXUS)
.DUSR   MV4000F=        8761.           ; MODEL # FOR MV4000 W/FPU
.DUSR   MV4000A=        8468.           ; MODEL # FOR MV4000 ARIES
.DUSR   MV4000AF=       8469.           ; MODEL # FOR MV4000 ARIES W/FPU
.DUSR   MV6000=         9690.           ; MODEL # FOR MV6000 (LX)
.DUSR   MV8000=         9340.           ; MODEL # FOR MV8000 (L)
.DUSR   MV8001=         9341.           ; MODEL # FOR MV8000 (L+1)
.DUSR   MV10000=        8780.           ; MODEL # FOR MV10000 (WIDGEON)
.DUSR   MV10000SX=      8880.           ; MODEL # FOR MV10000SX (HAWK)
.DUSR   MV8002=         9680.           ; MODEL # FOR MV8000-2 (L19)
.DUSR   MV8002F=        9681.           ; MODEL # MV8000-2 W/FPU
.DUSR   MV800C=         9670.           ; MODEL # FOR MV8000-C (OEM 6000)
.DUSR   MV800CF=        9671.           ; MODEL # FOR MV8000-C W/FPU
.DUSR   MV4000G=        8764.           ; MODEL # FOR MV4000SC W/GIS   [internally called MV/4200]
.DUSR   MV4000GF=       8765.           ; MODEL # FOR MV4000SC W/GIS AND W/FPU
.DUSR   MV2000=         8936.           ; MODEL # FOR MV2000
.DUSR   MV2000F=        8937.           ; MODEL # FOR MV2000 W/FPU
.DUSR   DS7700=         8930.           ; MODEL # FOR DS7700 (OPUS)
.DUSR   DS7700F=        8931.           ; MODEL # FOR DS7700 W/FPU (OPUS)
.DUSR   DS7500 =        8976.           ; MODEL # FOR DS7500 (GUSS)
.DUSR   MV20000=        8998.           ; MODEL # FOR MV/20000
.DUSR   MV20000F=       8999.           ; MODEL # FOR MV/20000 W/FPU
.DUSR   MV7800=         8883.           ; FOR THE KITE MV7800
.DUSR   MV15000_8=      8950.           ; -------
.DUSR   MV15000_8F=     8951.           ;       |
.DUSR   MV15000_10=     8954.           ;       |- MODEL NUMBERS FOR SCORPIO
.DUSR   MV15000_10F=    8955.           ;       |
.DUSR   MV15000_20=     8960.           ;       |
.DUSR   MV15000_20F=    8961.           ; -------
.DUSR   MV7800_II=      8889.           ; MV7800 II - FAST KITE
.DUSR   MV1400=         8928.           ; MV1400 - BARON
.DUSR   MV2000_II=      8938.           ; MV2000 II - ENHANCED BULLDOG
.DUSR   DS7500_II=      8978.           ; DS7500 II - ENHANCED GUSS
.DUSR   MV40000=        8980.           ; MV40000 - OBELISK
.DUSR   MV2500=         8932.           ; MV2500  - BIGBULL
.DUSR   MV2500_II=      8933.           ; MV2500  - BIGBULL MEGA MEMORY
.DUSR   MV1000DC=       8878.           ; MV1000DC - AMNESIA
.DUSR   MV5500DC=       8620.           ; MV5500DC - CAMELOT A
.DUSR   MV5600DC=       8600.           ; MV5600DC - CAMELOT B
.DUSR   DS8500=         8972.           ; DS8500 - BIG GUSS
.DUSR   MV9500=         8700.           ; MV9500 - SPUDS
.DUSR   MV18000=        8970.           ; MV18000 - RAMBO
.DUSR   MV18000F=       8971.           ;  ditto, with FPU
.DUSR   MV30000=        8800.           ; MV30000 - CONSTELLATION
.DUSR   MV3500=         8640.           ; MV3500 - MALAMUTE
.DUSR   MV9300=         8710.           ; MV9300 - LYRIC
.DUSR   MV9600=         8720.           ; MV9600 - EPIC
.DUSR   MV9650=         8740.           ; MV9650 - DUAL EPIC
.DUSR   MV3200=         8642.           ; MV3200
.DUSR   MV3600=         8644.           ; MV3600


.DUSR   MODELSHF=16.            ; SHIFT COUNT TO R JUSTIFY MODEL #
.DUSR   REVSHF= 8.              ; SHIFT COUNT TO R JUSTIFY REV #

; FOLLOWING ARE MINIMUM ACCEPTABLE REVS OF MICROCODE TO RUN AOS/VS

.DUSR   MCREVN=         2               ; REVISION 2 FOR MV/4000
.DUSR   MCREVNF=        2               ; REVISION 2 FOR MV/4000 W/FPU
.DUSR   MCREVNA=        2               ; REVISION 2 FOR MV/4000 ARIES
.DUSR   MCREVNAF=       2               ; REVISION 2 FOR MV/4000 ARIES W/FPU
.DUSR   MCREVLX=        8.              ; REVISION 8 FOR MV/6000
.DUSR   MCREVL=         8.              ; REVISION 8 FOR MV/8000
.DUSR   MCREVL1=        5               ; REVISION 5 FOR MV/8000 WITH FLOATING
                                        ; POINT
.DUSR   MCREVW=         1               ; REVISION 1 FOR MV/10000
.DUSR   MCREVHWK=       0               ; REVISION 0 FOR MV/10000SX
.DUSR   MCREV8=         8.              ; REVISION 8 FOR MV/8000-2
.DUSR   MCREV8F=        5               ; REVISION 5 FOR MV/8000-2 W/FPU
.DUSR   MCREV8C=        8.              ; REVISION 8 FOR MV/8000-C
.DUSR   MCREV8CF=       5               ; REVISION 5 FOR MV/8000-C W/FPU
.DUSR   MCREVG=         1               ; REVISION 1 FOR MV/4000SC W/GIS
.DUSR   MCREVGF=        1               ; REVISION 1 FOR MV/4000SC W/GIS & FPU
.DUSR   MCREV2  =       2               ; REVISION 2 FOR MV/2000  [Bulldog?]
.DUSR   MCREV2F =       2               ; REVISION 2 FOR MV/2000 W/FPU
.DUSR   MCREV77 =       2               ; REVISION 2 FOR DS/7700 (OPUS)
.DUSR   MCREV77F=       2               ; REVISION 2 FOR DS/7S00 W/FPU (OPUS)
.DUSR   MCREV75 =       2               ; REVISION 2 FOR DS7500 (GUSS)
.DUSR   MCREV20 =       7               ; REVISION 7 FOR MV/20000
.DUSR   MCREV20F=       7               ; REVISION 7 FOR MV/20000 W/FPU
.DUSR   MCREV78 =       0               ; FOR THE KITE
.DUSR   MCREV15_8  =    0               ; -------
.DUSR   MCREV15_10 =    0               ;       |-- MINIMUM MICROCODE REVISON
.DUSR   MCREV15_20 =    0               ; -------   NUMBERS FOR SCORPIO
.DUSR   MCREV78_II =    0               ; MV7800 II - FAST KITE
.DUSR   MCREV14 =       0               ; MV1400 - BARON
.DUSR   MCREV2_II =     0               ; MV2000 II - ENHANCED BULLDOG
.DUSR   MCREV75_II =    0               ; DS7500 II - ENHANCED GUSS
.DUSR   MCREV40 =       0               ; MV40000 - OBELISK
.DUSR   MCREV25 =       0               ; MV2500  - BIGBULL
.DUSR   MCREV25_II =    0               ; MV2500 II - BIGBULL   MEGA MEMORY

.DUSR   MCREV1DC=       0               ; MV1000DC - AMNESIA
.DUSR   MCREV55DC=      0               ; MV5200 - CAMELOT A
.DUSR   MCREV56DC=      0               ; MV5400 - CAMELOT B
.DUSR   MCREV85=        0               ; DS8500 - BIG GUSS
.DUSR   MCREV95=        0               ; MV9500 - SPUDS
.DUSR   MCREV18=        0               ; MV18000 - RAMBO
.DUSR   MCREV18F=       0               ;  ditto, with FPU
.DUSR   MCREV30=        0               ; MV30000 - CONSTELLATION
.DUSR   MCREV35=        0               ; MV3500 - MALAMUTE
.DUSR   MCREV93=        0               ; MV9300 - LYRIC
.DUSR   MCREV96=        0               ; MV9600 - EPIC
.DUSR   MCREV965=       0               ; MV9650 - DUAL EPIC
.DUSR   MCREV32=        0               ; MV3200
.DUSR   MCREV36=        0               ; MV3600

;    Special case flags to indicate the "flavor".
.DUSR   NCBFLAG=  1S31  ;Use new context block.
.DUSR   AARDFLG=  1S30  ;System is an Aardvark.




; COPYRIGHT (C) DATA GENERAL CORPORATION, 1978 - 1986.
; ALL RIGHTS RESERVED.
; LICENSED MATERIAL - PROPERTY OF DATA GENERAL CORPORATION
; PARAMETERS FOR ANALYZING CPUID INSTRUCTION OUTPUT

        .TITLE   PARMV

;========================================;
; MAGIC REVISION 7.00 SYSTEM PARAMETERS  ;
;========================================;


;PARAMETERS FOR ANALYZING CPUID INSTRUCTION OUTPT

.DUSR	MODEL	= 37777600000	; MASK FOR MODEL #
.DUSR	UCODE	= 177400     	; MASK FOR UCODE REV #
.DUSR	MODELSHF= 16.  		; SHIFT COUNT TO R JUSTIFY MODEL #
.DUSR	REVSHF	=  8.		; SHIFT COUNT TO R JUSTIFY REV #

; MODEL # S FOR DETECTING WHEN MODEL-SPECIFIC ACTIONS ARE REQUIRED

.DUSR	DS7X00	= 8930.		; MODEL # FOR DS7x00 (OPUS)
.DUSR	DS7540	= 8976.		; MODEL # FOR DS7540 (GUSS)
.DUSR	MV2000	= 8936.		; MODEL # FOR MV2000 (BULLDOG)
.DUSR	MV4000	= 8760.		; MODEL # FOR MV4000 (NEXUS)
.DUSR	MV4000F	= 8761.		; MODEL # FOR MV4000 W/FPU
.DUSR	MV4000A	= 8468.		; MODEL # FOR MV4000 (ARIES)
.DUSR	MV4000AF= 8469.		; MODEL # FOR MV4000 (ARIES W/FPU)
.DUSR	MV6000	= 9690.		; MODEL # FOR MV6000 (LX)
.DUSR	MV8000	= 9340.		; MODEL # FOR MV8000 (L)
.DUSR	MV8001	= 9341.		; MODEL # FOR MV8000 (L+1)
.DUSR	MV10000	= 8780.		; MODEL # FOR MV10000 (WIDGEON)
.DUSR	MV10SX	= 8880.		; MODEL # FOR MV10000 W/FAST FPU (HAWK)
.DUSR	MV8002	= 9680.		; MODEL # FOR MV8000-2 (L19)
.DUSR	MV8002F	= 9681.		; MODEL # MV8000-2 W/FPU
.DUSR	MV800C	= 9670.		; MODEL # FOR MV8000-C (OEM 6000)
.DUSR	MV800CF	= 9671.		; MODEL # FOR MV8000-C W/FPU
.DUSR	MV4000G	= 8764.		; MODEL # FOR MV4000SC W/GIS
.DUSR	MV4000GF= 8765.		; MODEL # FOR MV4000SC W/GIS AND W/FPU
.DUSR	MV20000	= 8998.		; MODEL # FOR MV20000 (VIKING)
.DUSR	MV20000F= 8999.		; MODEL # FOR MV20000 W/FPU

; DEVICE INTERRUPT MASKS

.DUSR	MKTTO	= 1B15+1B14		; TTO
.DUSR	MKTTI	= MKTTO			; TTI
.DUSR	MKQTY	= MKTTI			; QTY
.DUSR	MKPTP	= 1B13+MKTTI		; PTP
.DUSR	MKMCA	= 1B12+MKPTP		; MCA
.DUSR	MKPLT	= MKMCA			; PLT
.DUSR	MKLPT	= MKPLT-MKPTP		; LPT
.DUSR	MKDPO	= 1B08+MKMCA		; DPO
.DUSR	MKDPI	= MKDPO			; DPI
.DUSR	MKDKP	= 1B7+1B9+MKMCA		; MHD
.DUSR	MKMUX	= 377			; MUX(SLM AND ALM)
.DUSR	MKDRT	= 377			; DUART TWO LINE MUX
.DUSR	MKDSK	= MKDKP			; FHD
.DUSR	MKIPB	= 1B06+MKDSK		; IPB
.DUSR	MKPTR	= 1B11+MKIPB		; PTR
.DUSR	MKCDR	= 1B10+MKPTR		; CDR
.DUSR	MKMTA	= MKCDR			; MTA
.DUSR	MKCAS	= MKMTA			; CAS
.DUSR	MKDCU	= 7777			; DCU
.DUSR	MKIOP	= 1B5+1B10+MKPLT+1B11	; IOP INCLUDES IAC IN MASK
.DUSR	MKIAC	= 1B11+1B10+MKPLT	; IAC
.DUSR	MKRTC	= 1B13			; RTC
.DUSR	MKPIT	= 1B6			; INTERVAL TIMER
.DUSR	MKSCP	= MKTTO			; SCP/CPU ERROR REPORTING
.DUSR	MKUPSC	= 1B13			; UPSC-UNIVERSAL POWER SUPPLY CONTROLLER


; HARDWARE CONSTANTS

.DUSR	SCBPB	=    8.		; BITS PER BYTE
.DUSR	SCBPW	=   16.		; BITS PER WORD
.DUSR	SCDBS	=  256.		; PHYSICAL DISK BLOCK SIZE (IN WORDS)
.DUSR	SCMBS	= 1024.		; PHYSICAL MEMORY BLOCK SIZE (IN WORDS)
.DUSR	SCNBP	= 2048.		; NUMBER OF BYTES PER PAGE

;
; SCP (DEVICE CODE 45) FUNCTION CODES
;
; (ANY MACHINES THAT DO NO HAVE BATTERY BACKED BOOT CLOCKS WILL
;  NOT UNDERSTAND FUNCTION CODES 13-16.
;  IF THEY DO UNDERSTAND CODES 13-16, THEY WILL NOT UNDERSTAND THE
;  OLD FORMAT FOR SETTING TIME; FUNCTION CODE 1.)

.DUSR	SNOOP	=   0		; NO-OP
.DUSR	SDATI	=   1		; SET DATE AND TIME
.DUSR	SSPDM	=   2		; SELECT POWER DOWN MODE
.DUSR	SDPDM	=   3		; DESELECT POWER DOWN MODE
.DUSR	SSPZA	=   4		; SET PAGE ZERO ADDR
.DUSR	SEECA	=   5		; ENABLE ERCC ALL (ALL ERCC ERRORS)
.DUSR	SMECP	=   6		; MASK ERCC PAGE
.DUSR	SMSEC	=   7		; MASK SOFT ERCC S (ALL)
.DUSR	SMOSN	=  10		; MASK OUT SNIFF (SINGLE BIT ERCC S)
.DUSR	SDECA	=  11		; DISABLE ERCC ALL
.DUSR	SCNFG	=  12		; GET CPU/MEMORY CONFIG INFO
.DUSR	SSDTT	=  13		; SET BOOT CLOCK DATE AND TIME
.DUSR	SGDTT	=  14		; GET BOOT CLOCK DATE AND TIME
.DUSR	SSGMO	=  15		; SET GMT OFFSET
.DUSR	SGGMO	=  16		; GET GMT OFFSET
.DUSR	SVSPN	=  17		; AOSVS PANIC OCCURED

.DUSR	SEREN	= 200		; ERROR REPORTING ENABLE

; ERCC ACCESS TYPE BIT DEFINITIONS IN OFFSET 1 OF THE NEW INFO-BLOCK
; SENT TO THE HOST BY THE SCP IN THE EVENT OF AN ERCC ERROR.
; (THESE ARE DEFINED BY THE HARDWARE.)

.DUSR	CPUAC	= 16.+12.	; CPU ACCESS (WIDGEON)
.DUSR	IOACC	= 16.+13.	; I/O ACCESS (WIDGEON)
.DUSR	OTAC 	= 16.+14.	; OTHER (NEXUS--> CPU OR IO ACCESS)
.DUSR	SNFAC	= 16.+15.	; SNIFF ACCESSS (WIDGEON,NEXUS)
;
;
;  SCP (DEVICE CODE 45) DIB STATUSES
;
.DUSR	SLOGI	= 0		; SCP LOG INFO BEING RETURNED
.DUSR	SCRST	= 1		; THE SCP HAS BEEN RESET
.DUSR	SFACK	= 2		; FUNCTION REQUEST ACKNOWLEDGE
.DUSR	SFRQE	= 3		; FUNCTION REQUEST ERROR
.DUSR	SRQIN	= 4		; REQUESTED INFORMATION BEING RETURNED

.DUSR	SCPLS	= SLOGI		;LOWEST SCP DIB STATUS
.DUSR	SCPHS	= SRQIN		;HIGHEST SCP DIB STATUS

;  DIB STATUS SUB CODES FOR REQUESTED INFO RETURNED (SRQIN)
;
.DUSR	GTTIM	= 1		; TIME AND DATE BEING RETURNED
.DUSR	GTGMO	= 2		; GMT OFFSET BEING RETURNED

	.EOT

#endif	/*  _DG_DOCUMENTATION_  */


		/*----------------------------------------------*/
		/*		SCP function codes		*/
		/*----------------------------------------------*/

#define	SCP_F_SNOOP	   0		/*  no operation		*/
#define	SCP_F_SDATI	  01		/*  set date and time		*/
#define	SCP_F_SSPDM	  02		/*  select power down mode	*/
#define	SCP_F_SDPDM	  03		/*  deselect power down mode	*/
#define	SCP_F_SSPZA	  04		/*  set page zero address	*/
#define	SCP_F_SEECA	  05		/*  enable all ERCC errors	*/
#define	SCP_F_SMECP	  06		/*  mask ERCC page		*/
#define	SCP_F_SMSEC	  07		/*  mask all soft ERCC errors	*/
#define	SCP_F_SMOSN	 010		/*  mask out sniffer single-bit ERCC errors  */
#define	SCP_F_SDECA	 011		/*  disable all ERCC errors	*/
#define	SCP_F_SCNFG	 012		/*  get system config info	*/
#define	SCP_F_SSDTT	 013		/*  set boot clock date & time	*/
#define	SCP_F_SGDTT	 014		/*  get boot clock date & time	*/
#define	SCP_F_SSGMO	 015		/*  set GMT offset		*/
#define	SCP_F_SGGMO	 016		/*  get GMT offset		*/
#define	SCP_F_SVSPN	 017		/*  AOS/VS PANIC occurred	*/
#define	SCP_F_MI	 020		/*  initiate MI call		*/
					/*  (Machine Initiated call to	*/
					/*   Remote Assistance Center!)	*/
#define	SCP_F_RES1	 021		/*  <reserved>			*/
#define	SCP_F_RES2	 022		/*  <reserved>			*/
#define	SCP_F_AUTORST	 023		/*  set auto-restart		*/

#define	SCP_F_DIAG	0177		/*  enter diagnostic mode	*/

#define	SCP_F_MASK	0177		/*  SCP function code mask	*/

#define	SCP_F_SEREN	0200		/*  logging active flag bit	*/


		/*----------------------------------------------*/
		/*		  SCP status codes		*/
		/*----------------------------------------------*/

#define	SCP_S_SLOGI	0		/*  SCP log info being returned	*/
#define	SCP_S_SCRST	1		/*  SCP has been reset		*/
#define	SCP_S_SFACK	2		/*  request acknowledge		*/
#define	SCP_S_SFRQE	3		/*  request error(!)		*/
#define	SCP_S_SRQIN	4		/*  requested info returned	*/
#define	SCP_S_DIAGMD	(S_word) 0xFFFF	/*  SCP in diagnostic sequence	*/


		/*----------------------------------------------*/
		/*	      SCP return block types		*/
		/*----------------------------------------------*/

#define	SCP_T_GTTIM		1			/*  date + time being returned	*/
#define	SCP_T_GTGMO		2			/*  GMT offset being returned	*/




#define SCP_UNIT		(devp->units)
#define SCP_CMD			SCP_command		/* (SCP_UNIT->tmp1) */
#define SCP_STATUS		SCP_status		/* (SCP_UNIT->tmp2) */

#define	SCP_DELAY		SCP_delay

#define SCP_GETMEM16(x)		mem[x]
#define SCP_GETMEM32(x)		((L_word) ((SCP_GETMEM16(x) << 16) | SCP_GETMEM16((x)+1)))
#define SCP_SETMEM16(x,y)	(mem[x] = (S_word)(y))


#define	SCP_DEBUG_FP( dp )	stderr
#define	SCP_DEBUG( dp )		DEV_DEBUG( dp )
#define	SCP_DEB_INST( dp )	(SCP_DEBUG(dp) & 0x0001)	/*  trace instructions	*/
#define	SCP_DEB_FUNC( dp )	(SCP_DEBUG(dp) & 0x0002)	/*  trace functions	*/


	/*--------------------------------------------------------------*/
	/*			  local variables			*/
	/*--------------------------------------------------------------*/

static	int32	SCP_command	= 0 ;		/*  yup, command	*/
static	int32	SCP_status	= 0 ;		/*  and status		*/
static	int32	SCP_delay	= 0 ;		/*  default delay	*/
static	int32	SCPtoCPU	= 0 ;		/*  interface block	*/
static	int32	CPUtoSCP	= 0 ;		/*  interface block	*/
static	int32	SCP_reporting	= FALSE ;	/*  error reporting?	*/
static	int32	diagMode	= FALSE ;	/*  diagnostic mode	*/

						/* (must be int32 here)	*/
static	int32	bootHour	= -1 ;		/*  initial boot time	*/
static	int32	bootMinute	= -1 ;		/* (will/may override	*/
static	int32	bootSecond	= -1 ;		/*  individual values)	*/
static	int32	bootMonth	= -1 ;
static	int32	bootDay		= -1 ;
static	int32	bootYear	= -1 ;		/*  (full 4-digit year)	*/

static	int32	timeZone	= -1 ;		/*  timezone (minutes)	*/

static	uint64	calls		= 0L ;		/*  total SCP calls	*/
						/* (make uint64 when SimH can support it */
static	uint32	trace		= 0 ;		/* debug/trace		*/


	/*--------------------------------------------------------------*/
	/*			local prototypes			*/
	/*--------------------------------------------------------------*/

static	t_stat	scp_reset	(DEVICE * devp				) ;
static	t_stat	scp_request	(UNIT * unitp				) ;
static	int32	scp_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC) ;



#define	TRC_SCP_INST		(trace & (1 << 0))
#define	TRC_SCP_REQUEST		(trace & (1 << 1))
#define	TRC_SCP_FP		stderr

#define IO_RETURN( status, data )   (int32)(((status) << IOT_V_REASON) | ((data) & 0x0FFFF) )



	/*  SimH interface cruft  */


#define UNIT_V_TIME     (UNIT_V_UF + 0)                 /* support system time */

#define UNIT_TIME       (1u << UNIT_V_TIME)



/* SCP data structures
**
**	scp_dev		SPC device descriptor
**	scp_ctx		SPC device information (context) block 
**	scp_unit	SPC unit descriptor
**	scp_mod		SPC modifier list
**	scp_reg		SPC register list
*/


DEV_DIB_DEF( scp_ctx, DEV_SCP, DG_MSK_BIT_SCP, INT_SCP, scp_instr )


UNIT scp_unit =
	{
	UDATA (&scp_request, UNIT_DISABLE, 0)
	} ;


REG scp_reg[] = 
	{
	DEV_DG_REG_DEF( scp_ctx, INT_V_SCP )

	{ DRDATAD( CALLS     , calls        , 64, "total requests" ), PV_LEFT },
	{ DRDATAD( COMMAND   , SCP_command  , 32, "command"        ), PV_LEFT },
	{ DRDATAD( DELAY     , SCP_delay    , 16, "delay"          ), PV_LEFT },
	{ DRDATAD( DIAGMODE  , diagMode     ,  1, "diagnostic mode"), PV_LEFT },
	{ DRDATAD( REPORTING , SCP_reporting,  1, "reporting"      ), PV_LEFT },
	{ DRDATAD( STATUS    , SCP_status   , 32, "status"         ), PV_LEFT },
	{ DRDATAD( SCPTOCPU  , SCPtoCPU     , 32, "SCP to CPU"     ), PV_LEFT },
	{ DRDATAD( CPUTOSCP  , CPUtoSCP     , 32, "CPU to SCP"     ), PV_LEFT },
	{ DRDATAD( BOOTHOUR  , bootHour     , 32, "hour"           ), PV_LEFT },
	{ DRDATAD( BOOTMINUTE, bootMinute   , 32, "minute"         ), PV_LEFT },
	{ DRDATAD( BOOTSECOND, bootSecond   , 32, "second"         ), PV_LEFT },
	{ DRDATAD( BOOTMONTH , bootMonth    , 32, "month"          ), PV_LEFT },
	{ DRDATAD( BOOTDAY   , bootDay      , 32, "day"            ), PV_LEFT },
	{ DRDATAD( BOOTYEAR  , bootYear     , 32, "year"           ), PV_LEFT },
	{ DRDATAD( TIMEZONE  , timeZone     , 32, "time zone"      ), PV_LEFT },

//	{ DRDATAD( ERRORBRK  , scp_dev.error_break,  1 , "break on error" ), PV_LEFT },
//	{ ORDATAD( devFlags  , scp_dev.flags      , 32 , "flags" ), PV_LEFT },
//	{ DRDATAD( RESULT    , scp_dev.result     , 32 , "default return result" ), PV_LEFT },

	{ DRDATAD( TRACE     , trace       , 32, "trace options"   ), PV_LEFT },

	{ NULL }
	} ;


MTAB scp_mod[] =
	{
/*				       Print       Match
**	  Mask Value   Match Value    String      String  Validation   Display  Descriptor Help String
**	  ----------   -----------   --------   ---------  ----------- -------  ---------- ------------
*/	{ UNIT_TIME  , UNIT_TIME   , "time"  ,    "time", NULL       , NULL   , NULL     , "       use system time and zone" },
	{ UNIT_TIME  , 0           , NULL    , "notimep", NULL       , NULL   , NULL     , "do not use system time and zone [DEFAULT]" },

	{ 0 }
	} ;


DEVICE scp_dev =
	{
	"SCP",			/* device name */
	&scp_unit,		/* device unit table pointer */
	scp_reg,		/* device registers */
	scp_mod,		/* device modifiers */
	1,			/* number of units */
	0,			/* address radix */
	0,			/* address width */
	0,			/* address increment */
	0,			/* data radix */
	0,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	&scp_reset,		/* reset   routine */
	NULL,			/* boot    routine */
	NULL,			/* attach  routine */
	NULL,			/* detach  routine */
	&scp_ctx,		/* 'context' pointer */
	DEV_DISABLE		/* flags - default disabled */
	} ;



static struct 
	{
	short	fCode ;		/*  SCP function code		*/
	char *	fDesc ;		/*  SCP name text		*/
	} scp_fun_table[] =
		{
		{ SCP_F_SNOOP	,	"no operation"				},
		{ SCP_F_SDATI	,	"set date and time"			},
		{ SCP_F_SSPDM	,	"select power down mode"		},
		{ SCP_F_SDPDM	,	"deselect power down mode"		},
		{ SCP_F_SSPZA	,	"set page zero address"			},
		{ SCP_F_SEECA	,	"enable all ERCC errors"		},
		{ SCP_F_SMECP	,	"mask ERCC page"			},
		{ SCP_F_SMSEC	,	"mask all soft ERCC errors"		},
		{ SCP_F_SMOSN	,	"mask out sniffer ERCC errors"		},
		{ SCP_F_SDECA	,	"disable all ERCC errors"		},
		{ SCP_F_SCNFG	,	"get CPU/memory config info"		},
		{ SCP_F_SSDTT	,	"set boot clock date & time"		},
		{ SCP_F_SGDTT	,	"get boot clock date & time"		},
		{ SCP_F_SSGMO	,	"set GMT offset"			},
		{ SCP_F_SGGMO	,	"get GMT offset"			},
		{ SCP_F_SVSPN	,	"AOS/VS PANIC occurred"			},
		{ SCP_F_DIAG	,	"enter diagnostic mode"			},
		{ SCP_F_MI	,	"initiate MI call"  /* ET phone home */	},
		{ SCP_F_AUTORST	,	"set auto-restart"			},
		{          -1	,	NULL  /*  <end of table>  */		}
		} ;


		/*--------------------------------------*/
		/*		scp_func_desc		*/
		/*--------------------------------------*/

	static char * scp_func_desc( int code )
		{
		int		a ;

		/*------------------------------------------------------*/
		/*  Return text string describing SCP function code	*/
		/*  'code', or else appropriate error messasge.		*/
		/*							*/
		/*  Use more complex struct rather than simpler table	*/
		/*  in case we add additional non-DG-compatible		*/
		/*  features to the SCP module.				*/
		/*------------------------------------------------------*/

		code &= SCP_F_MASK ;			/*  only use function bits  */
		for ( a = 0 ; (scp_fun_table[a].fDesc) ; ++a )
		    if ( (short) code == (short) scp_fun_table[a].fCode )
			{ return ( scp_fun_table[a].fDesc ) ; }
		return ( "<unknown SCP function>" ) ;
		}


static struct 
	{
	short	fCode ;		/*  SCP error/status code	*/
	char *	fDesc ;		/*  SCP error/status text	*/
	} scp_err_table[] =
		{
		{ SCP_S_SLOGI	,	"SCP log info being returned"		},
		{ SCP_S_SCRST	,	"SCP has been reset"			},
		{ SCP_S_SFACK	,	"request acknowledge"			},
		{ SCP_S_SFRQE	,	"request error"				},
		{ SCP_S_SRQIN	,	"requested info returned"		},
		{ SCP_S_DIAGMD	,	"SCP in diagnostic sequence"		},
		{           -1	,	NULL  /*  <end of table>  */		}
		} ;


		/*--------------------------------------*/
		/*	       scp_error_desc		*/
		/*--------------------------------------*/

	static char * scp_error_desc( int code )
		{
		int		a ;

		for ( a = 0 ; (scp_err_table[a].fDesc) ; ++a )
		    if ((short) code == (short) scp_err_table[a].fCode)
			{ return ( scp_err_table[a].fDesc ) ; }
		return ( "<unknown SCP status>" ) ;
		}


#define GET_BLOCK { usesBlock = TRUE; \
	if (block) { SCP2CPU = SCP_GETMEM32(block + 0); CPU2SCP = SCP_GETMEM32(block + 2); } \
	      else { SCP2CPU = SCPtoCPU; CPU2SCP = CPUtoSCP; } }


		/*--------------------------------------*/
		/*		    BCD			*/
		/*--------------------------------------*/

	static S_word BCD (int value)
		{
		int	i ;
		int	d ;
		int	x ;
		S_word	result;

		for ( i = 4, d = 1000, result = 0, x = value; i ; i--, x %= d, d /= 10 )
			{ result = (S_word) ((result << 4) + (x/d)) ; }
		return ( result ) ;
		}



	/*--------------------------------------------------------------*/
	/*			    scp_request				*/
	/*--------------------------------------------------------------*/

static t_stat scp_request (UNIT * unitp)
	{
	int		command ;
	int		block ;
	Boolean		usesBlock ;
	int		SCP2CPU ;
	int		CPU2SCP ;
	char *		cmd ;
	char		info[ 100 ] ;

	DEVICE *	devp	= unitp->dptr ;		//%%%%

	/*--------------------------------------------------------------*/
	/*  Handle SCP command (from Host).				*/
	/*								*/
	/*  enter:	devp			device table pointer	*/
	/*		unitp			unit table pointer	*/
	/*					(unused in this rev)	*/
	/*								*/
	/*  return:	DEV_RESULT		if good return,		*/
	/*		RET_IO_ERROR		if called when SCP was	*/
	/*					not busy(!)		*/
	/*--------------------------------------------------------------*/

	/*
	**  If we aren't busy, just punt.
	**  (why is this here - was there a diagnostic that did this?)
	*/
	if (! DEV_IS_BUSY(INT_SCP))
		{ return ( SCPE_IERR ) ; }  /*  (return some other error code here?)  */
	SCP_reporting	= ((SCP_CMD & MSB16) != 0) ;
	command		= (SCP_CMD >> 8) & SCP_F_MASK ;
	block		= (SCP_CMD & 0377) ;
	usesBlock	= FALSE;
	SCP2CPU		= -1 ;
	CPU2SCP		= -1 ;
	info[0]		=  0 ;
	cmd		= "" ;
	++calls ;					/*  another SCP request  */

	/*
	**  If we are in diagnostic mode, handle it.
	*/
	if (diagMode)
		{
		int		i ;

		cmd	= "echo diagnostic data" ;
		command = SCP_CMD ;
		SCP_reporting = 0 ;
		block	= 0 ;
		usesBlock = TRUE ;
		SCP2CPU	= SCPtoCPU ;
		CPU2SCP = CPUtoSCP ;

		SCP_SETMEM16( (SCPtoCPU+0), SCP_CMD ) ;
		for ( i = 1 ; i <= 7 ; ++i )
			{
			S_word datum = SCP_GETMEM16( (CPUtoSCP+i) ) ;
			SCP_SETMEM16( (SCPtoCPU+i), ~datum ) ;
			}
		SCP_SETMEM16( CPUtoSCP, 0 ) ;
		SCP_STATUS = SCP_S_SLOGI ;
		diagMode   = FALSE ;
		}
	else
		{
		cmd = scp_func_desc( command ) ;
		switch ( command )
			{
		case SCP_F_SNOOP :			/*  no operation  */
			GET_BLOCK
			SCPtoCPU   = SCP2CPU ;
			CPUtoSCP   = CPU2SCP ;
			SCP_STATUS = SCP_S_SFACK ;
			break;

		case SCP_F_SDATI :			/*  set date and time  */
			SCP_STATUS = SCP_S_SFRQE ;	/*  we don't support this  */
			break ;

		case SCP_F_SSPDM :			/*  select power down mode  */
			SCP_STATUS = SCP_S_SFRQE ;
			break ;

		case SCP_F_SDPDM :			/*  deselect power down mode  */
			SCP_STATUS = SCP_S_SFRQE ;
			break ;

		case SCP_F_SSPZA :			/*  set page zero address  */
			GET_BLOCK
			SCPtoCPU   = SCP2CPU ;
			CPUtoSCP   = CPU2SCP ;
			SCP_STATUS = SCP_S_SFACK ;
			break;

		case SCP_F_SEECA :			/*  enable all ERCC errors  */
			SCP_STATUS = (SCPtoCPU) ? SCP_S_SFACK : SCP_S_SFRQE;	/*  pretend we support this  */
			break ;

		case SCP_F_SMECP :			/*  mask ERCC page  */
			SCP_STATUS = SCP_S_SFACK ;	/*  pretend we support this  */
			break ;

		case SCP_F_SMSEC :			/*  mask all soft ERCC errors  */
			SCP_STATUS = SCP_S_SFACK ;	/*  pretend we support this  */
			break ;

		case SCP_F_SMOSN :			/*  mask out sniffer ERCC errors  */
			SCP_STATUS = SCP_S_SFACK ;	/*  pretend we support this  */
			break ;

		case SCP_F_SDECA :			/*  disable all ERCC errors  */
			SCP_STATUS = (SCPtoCPU) ? SCP_S_SFACK : SCP_S_SFRQE;	/*  pretend we support this  */
			break ;

		case SCP_F_SCNFG :		/*  get system config info  */
			/*  (MV/5000 DC P.o.O. has good description, section 8)  */
			switch ( block )
				{
			case 1:	/*  CPU type  */
				break ;
			case 2:	/*  memory type  */
				/*
				**  CPU-to-SCP buffer:
				**
				**  word 1   (high-order) physical page number which must
				**       2   (low -order) be at the beginning of a module
				**
				**
				**  SCP-to-CPU
				**
				**  word 0   non-zero "protocol" word
				**       1   error code
				**       2   (high-order) number of pages
				**       3   (low -order) 
				**       4   (high-order) memory type: 0B0 = host memory, 1B0 = special memory;
				**       5   (low -order) B1-  B9 = <reserved>,
				**                        B10-B15 = slot number (encoded),
				**                        B16-B31 = memory type
				**       6   (high-order) memory status: 0 = memory believed to be good,
				**       7   (low -order) non-zero if memory status undefined
				**       8   model number (only for localbus memory)
				**       9   device code, when interrupting (only for localbus memory)
				*/
				{
				int	a = SCP_GETMEM32(CPUtoSCP) ;
				a = a ;
				}
				break ;
			case 3:	/*  I/O device type  */
				break ;
			case 4:	/*  High-availability type  */
				break ;
			default :
				break ;
				}
			SCP_STATUS = SCP_S_SFRQE ;
			break ;

		case SCP_F_SSDTT :			/*  set boot clock date & time  */
			SCP_STATUS = SCP_S_SFRQE;	/*  pretend we support this  */
			break ;

		case SCP_F_SGDTT :			/*  get boot clock date & time  */
			{
			time_t		now_t	= time(NULL) ;
			struct tm *	now	= localtime(&now_t) ;

			GET_BLOCK

			/*  possibly override native current date/time with individual
			 *  item values...
			 */
			if (bootHour   >= 0) now->tm_hour = bootHour ;
			if (bootMinute >= 0) now->tm_min  = bootMinute ;
			if (bootSecond >= 0) now->tm_sec  = bootSecond ;
			if (bootMonth  >= 0) now->tm_mon  = bootMonth ;
			if (bootDay    >= 0) now->tm_mday = bootDay ;
			if (bootYear   >= 0) now->tm_year = bootYear ;
			if (now->tm_year > 1900) 
				{ now->tm_year -= 1900 ; }
			if (unitp->flags & UNIT_TIME)
				{
				SCP_reporting = 0 ;	/*  disable error reporting  */
				SCP_STATUS = SCP_S_SRQIN ;

				SCP_SETMEM16 ( SCP2CPU+0, SCP_T_GTTIM      );
				SCP_SETMEM16 ( SCP2CPU+1, BCD(now->tm_sec ) );
				SCP_SETMEM16 ( SCP2CPU+2, BCD(now->tm_min ) );
				SCP_SETMEM16 ( SCP2CPU+3, BCD(now->tm_hour) );
				SCP_SETMEM16 ( SCP2CPU+4, BCD(now->tm_mday) );
				SCP_SETMEM16 ( SCP2CPU+5, BCD(now->tm_mon+1));
				SCP_SETMEM16 ( SCP2CPU+6, BCD(now->tm_year) );
				}
			else
				{
				SCP_STATUS = SCP_S_SFRQE ;
				}

			if (TRC_SCP_REQUEST)
				{
				strcpy ( info, asctime(now) ) ;
				info[ strlen(info)-1 ] = 0;
				if (! (unitp->flags & UNIT_TIME))
					{ strcat( info, " (disabled)" ) ; }
				}
			}
			break;

		case SCP_F_SSGMO :	/*  set GMT offset  */
			SCP_STATUS = (SCPtoCPU) ? SCP_S_SFACK : SCP_S_SFRQE;	/*  pretend we support this  */
			break ;

/*
**  FCS 03/02/2009  Time zone notes
**
**  The handling of a time zone is not consistent or straightforward.
**
**  While a timezone west of GMT is normally displayed as negative (and east positive), offsets are quite often
**  defined as the number of minutes (sometimes seconds) west of GMT.  This results in a positive number for
**  negative time zones. (and vice versa)
**
**  This is what the SCP does.  So, a timezone of -06:00 is represented by 6 hours with an offset of zero.
**  A timezone of +06:00 is represented by 6 hours with an offset of 1.
**
**  The ftime() call returns an offset of 360 (minutes) for a timezone of -06:00.  
**
**  Checking to see whether or not ftime() is the best call to use, I found:
**
**  1) ftime() exists in *NIX, but is not considered reliable.  Several *NIXs are known to return zero for the timezone.
**
**  2) The recommended function in *NIX is gettimeofday().  This does not exist in Windows.
**
**  3) In Windows, time.h defines a _timezone variable that contains the time zone information.  This is only valid
**  after a call to a time routine, so it may be necessary to call tzset() before using this variable.
**
**  4) It is not clear to me if _timezone exists in *NIX.
**
**  5) Visual C 2005 depreciates _timezone, replacing it with the function _get_timezone().  I assume that the
**  advantage to _get_timezone() is that you don't have to figure out whether or not you have previously called
**  a time function.
**
**  It appears that at this time, there is NOT a best function to use.
**
**  Checking comments on the internet, the consensus seems to be to use _timezone in Windows and gettimeofday() in
**  *NIX.
*/
		case SCP_F_SGGMO :	/*  get GMT offset  */
			SCP_STATUS = SCP_S_SFRQE;	/* assume we do not support this  */
							/* (overridden later if supported) */
			if (unitp->flags & UNIT_TIME)
				{
				int sign;
				long tz;

				tzset();			/*  force _timezone to be valid		*/
				tz = (timeZone == -1)
				    ?
#ifdef _WIN32
				_timezone		/* Windows */
#else
				0 //%%% gettimeofday()		/* Linux */
#endif // ! _WIN32
						 / 60	/*  convert from seconds to minutes	*/
				    : timeZone;

				if (tz > 0)
					{ sign = 0 ; }
				else
					{ sign = 1 ; tz = -tz ; }

				GET_BLOCK

				SCP_reporting = 0 ;	/*  disable error reporting  */
				SCP_STATUS = SCP_S_SRQIN ;

				SCP_SETMEM16 (SCP2CPU+0, SCP_T_GTGMO ) ;
				SCP_SETMEM16 (SCP2CPU+1, 0           ) ;
				SCP_SETMEM16 (SCP2CPU+2, BCD(tz % 60)) ;
				SCP_SETMEM16 (SCP2CPU+3, BCD(tz / 60)) ;
				SCP_SETMEM16 (SCP2CPU+4, 0           ) ;
				SCP_SETMEM16 (SCP2CPU+5, 0           ) ;
				SCP_SETMEM16 (SCP2CPU+6, 0           ) ;
				SCP_SETMEM16 (SCP2CPU+7, sign        ) ;

				if ( TRC_SCP_REQUEST )
					{ sprintf( info, "GMT%c%02d:%02d", sign ? '+' : '-', (int)(tz / 60), (int)(tz % 60)) ; }
				}
			break;

		case SCP_F_SVSPN :	/*  AOS/VS PANIC occurred"  */
			SCP_STATUS = SCP_S_SFRQE ;
			break ;

		case SCP_F_AUTORST:	/*  set auto-restart
					**
					**  CPU-to-SCP buffer:
					**
					**  word 0   non-zero "protocol" word
					**       1   (high-order) auto-reboot physical word address (32-bits)
					**       2   (low -order) or '-1' to disable auto restart
					**
					**  CPU-to-SCP word 0 cleared to 0.
					**  SCP-to-CPU buffer not used.
					*/
			SCP_STATUS = SCP_S_SFRQE ;
			break ;

		case SCP_F_DIAG:	/*  enter secret, undocumented diagnostic sequence  */
			diagMode	= TRUE ;
			SCP_reporting	= FALSE ;
			SCP_STATUS	= SCP_S_DIAGMD ;
			break;

		default :
			SCP_STATUS = SCP_S_SFRQE ;
			break ;
			}
		}

	if (TRC_SCP_REQUEST)
		{
		printf("\r\n      [SCP function (%d.): %s (%o/%o/%o",
			command,
			cmd,
			SCP_reporting,
			command,
			block
			) ;

		if ( usesBlock ) printf( " %o/%o", SCP2CPU, CPU2SCP ) ;

		printf( ")" ) ;
		if (info[0]) printf( " %s", info ) ;
		printf( ",  result = <%s> (%d.)] \r\n", scp_error_desc(SCP_STATUS), SCP_STATUS ) ;
		fflush( stdout ) ;
		}

	DEV_SET_DONE(INT_SCP) ;			/*  set done, clear busy*/
	DEV_CLR_BUSY(INT_SCP) ;			/*  and don't start	*/
	DEV_UPDATE_INTR	;			/*  another event	*/

	return ( SCPE_OK ) ;
	}


		/*----------------------------------------------*/
		/*	  	     scp_reset			*/
		/*----------------------------------------------*/

	static t_stat scp_reset (DEVICE * devp)
		{
		/*--------------------------------------------------------------*/
		/*  Reset operation of SCP device.				*/
		/*--------------------------------------------------------------*/

		if (DEV_IS_BUSY(INT_SCP))	/* dequeue any pending request	*/
			{ sim_cancel( SCP_UNIT ) ; }
		diagMode = FALSE;		/*  clear diagnostic mode	*/
		DEV_CLR_BUSY(INT_SCP) ;		/*  clear busy, done and	*/
		DEV_CLR_DONE(INT_SCP) ;		/*  interrupt flags;		*/
		DEV_UPDATE_INTR	;		/*  cancel any queued event	*/
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*	  	      scp_start			*/
		/*----------------------------------------------*/

	static uint32 scp_start( DEVICE * devp )
		{
		DEV_SET_BUSY( INT_SCP ) ;		/*  set busy,		*/
		DEV_CLR_DONE( INT_SCP ) ;		/*  clear done,		*/
		DEV_UPDATE_INTR	;			/*  update interrupts	*/
		if (SCP_DELAY != 0)
			{
			sim_activate (SCP_UNIT, SCP_DELAY) ;
			return ( SCPE_OK ) ;
			}
		return ( scp_request( SCP_UNIT ) ) ;
		}


		/*----------------------------------------------*/
		/*	  	      scp_clear			*/
		/*----------------------------------------------*/

	static uint32 scp_clear( DEVICE * devp, int32 code )
		{
		/*  cancel any outstanding SCP event	*/
		if (DEV_IS_BUSY(INT_SCP))
			{ sim_cancel( SCP_UNIT ) ; }
		DEV_CLR_BUSY( INT_SCP ) ;		/*  clear busy,		*/
		DEV_CLR_DONE( INT_SCP ) ;		/*  clear done,		*/
		DEV_UPDATE_INTR	;			/*  update interrupts	*/
		if (code == ioNIO /* huh? NIOC 0,45? */)
			{ /*  NIOC => set diagnostic mode(?)  */ }
		return ( SCPE_OK ) ;
		}


	/*--------------------------------------------------------------*/
	/*			     scp_instr				*/
	/*--------------------------------------------------------------*/

static int32 scp_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	uint32		result ;

	result = SCPE_OK ;
	IO_TRACE_INST( TRC_SCP_INST, TRC_SCP_FP )
	switch ( code )
		{
	case ioNIO:	/*  <nothing to do>  */			break ;
	case ioDIA:	AC = (S_word) IObus ; 			break ;
	case ioDOA:	/*  <ignored>  */			break ;
	case ioDIB:	AC = (S_word) SCP_STATUS ;		break ;
	case ioDOB:	SCP_CMD = AC ;				break ;
	case ioDIC:	AC = (S_word) IObus ; 			break ;
	case ioDOC:	/*  <ignored>  */			break ;
	case ioSKP:	DEV_RETURN( SCPE_IOERR, AC ) /* (should never come here) */
		}
	IO_TRACE_RETURN_AC( TRC_SCP_INST, TRC_SCP_FP )
	switch ( pulse )
		{
	case iopN:	/* <nothing to do> */			break ;
	case iopS:	result = scp_start(devp) ;		break ;
	case iopC:	result = scp_clear(devp, code) ;	break ;
	case iopP:	/* <ignored> */				break ;
		}
	result = IO_RETURN (result, AC) ;
	IO_TRACE_RESULT( TRC_SCP_INST, TRC_SCP_FP, result )
	return ( result ) ;
	}


/************************************************************************/
/*				end of MV_SCP.C				*/
/************************************************************************/
