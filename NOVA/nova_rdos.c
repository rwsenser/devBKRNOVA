/************************************************************************/
/*                                                                      */
/*                          N O V A _ R D O S . C                       */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/*        Copyright (C) 1998-2025  Wild Hare Computer Systems, Inc.	*/
/*                             Bruce K. Ray                             */
/*                      All rights reserved worldwide                   */
/*                                                                      */
/*     These coded instructions,  statements and  computer programs     */
/*     contain  unpublished proprietary  information of  Wild Hare,     */
/*     and are protected by United States of America Copyright Law.     */
/*     They may NOT be  disclosed  to  third parties, or copied, or     */
/*     duplicated in any form, in whole or part,  without the prior     */
/*     written consent of Wild Hare Computer Systems, Inc.		*/
/*                                                                      */
/************************************************************************/

#ifdef	TARGET_RDOS

#define	_NOVA_RDOS_C_

/*
**	define TARGET_RDOS to enable Native RDOS mode support
**
**		nova_cpu.c
**		nova_rdos.c
**
*/


#define	_WH_CONSOLE_		_WIN32		/* wake me up when it's ready... */


	// SimH-required include files...

#include "nova_defs.h"
#include "nova_cpu.h"
#include "nova_rdos.h"

	// OS environment include files...

#include <math.h>
#include <ctype.h>


#if	defined(_WH_DOS_) || (_WH_CONSOLE_)

#undef	_WH_UNIX_

#include <direct.h>
#include <fcntl.h>

#else

#define	_WH_UNIX_		1

#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>

#endif

	// RDOS-specific include files...
	// (order is important)

#include "whstring.h"
#include "logtran.h"
#include "filename.h"
#include "direntry.h"
//### #include "config.h"

/*
Now uses SimH console functions:

	sim_ttcmd()
	sim_ttrun()
	sim_putchar( int32 kar )
	sim_poll_kbd( void )

*/

#ifndef STRING_SIZE
#define	STRING_SIZE	2000
typedef	char	String[STRING_SIZE] ;
#endif


//### #include "rdos.h"

void vc_error()
	{
	}

#define	EOS	'\0'

static	int	devnum	= 0 ;

/*

Equidex transition

    WH modules needed:

	direntry.<c,h>
	filename.<c,h>
	logtran.<c,h>
	whstring.<c,h>

*/



/*

strdel()
strinsrt()

log_tran()

tty_gchar()
tty_pchar()
tty_kready()

isatty()

fn_find()

*/

/*$$$

#include "renovate.h"

#include "args.h"
#include "config.h"
#include "cpu.h"
#include "direntry.h"
#include "vc.h"
#include "event.h"
#include "filename.h"
#include "logtran.h"
#include "map.h"
#include "rdos.h"
#include "rtc.h"
#include "whstring.h"

$$$*/

/*
fix:
	- RDOS delay call
	- implement Linux RDOS_SetFileTime()
	- override file creation if .SDAY active
	- DG/L self-compile problem [Eclipse]


to do:
	- multi-task option - run if unmapped TCBMON [TMAX] exists
	- remove filename<c,h> use; bring xlate and dir search routines in-house
	- USTNM | USTSS | USTES need to be used for HMA finish determination
	- <control>/S/Q support

	- determine 'time_t' time override handling 
	- store 063077 in locations 0,3,..015.
	- rev # + RDOS indicator
	- U/L case program names
	- ".DR" in DIR commands
	- search list rules
	- directory path / link emulation?
	- search list rules
	- simplify RDOS Native setup
	- nova_cpu.c support intrusion: INTEN/INTDS or INT_MAP_NO_ION or ???
	- signal break/int handling
	- LINK file handling - native links default
	- VC/SCP entry/exit
	- internal defines 
	- link file vs path ?link path?
	- SimH backspace single char, not word
	- SimH [opensimh] new rev?
	- xlate files to u/c, lc
	- MIPS meter (none?)
	- <CR>/<LF> swap
	- .STAT, .LSTAT random file vs. CLI LIST command
	- .STAT treats all files as Random (for CLI size calculation purposes)
	- config.<c,h> pause, 
	- logtran.<c,h> alternative or enhancements?
	- new common macros(?):
		CHECK_MEM_OVERWRITE
		CHECK_BAD_CHAN
		CHECK_FILE_OPEN
		CHECK_FILE_CLOSED

	Link emulation default is now LINK_NATIVE
	- DGT_TAPE handling of Supnik tapes


possible enhancements:

	TRACE ON
	TRACE OFF
	TRACE <filename>[/A]
	TRACE LEVEL[/<level>]
	TRACE <options?> <system call[s]?>


Notes:
	- if sequential file and if DKP 3330, then words/block == 0376, else 0377,
	  else random is 0400 words/block. <yowser>


Releases:
	- RDOS command line with only '!' is now ignored.
	- Linux now supports 'RDOS_setFileTime()'
	- create file now honours RDOS_date option, but review of overall
	  file time handling is needed
	- .SPOS() and .GPOS() now directly use [and trust] 'lseek()' functions
	  for all platforms.
	- RDOS_rdl() fgets now returns correct byte count on console <CTL/Z> EOF.
	- cmd_linkmode added for LINKMODE command (default NATIVE).
	- .GDAY/.SDAY and 'rdos_date' override fixed/harmonized.
	- file creation calls now supports 'rdos_date' override.
	- logtran/L, /D, /C and log show support added;
	  logtran.c display format cosmetic cleanup,
	  logtran.c error display modified.
	- tab expansion option added to .WRL.
	- 'rdos_loadprog()' now properly closes *.SV file upon error;
	  now returns ERADR [NO STARTING ADDRESS] if read header error.
	- DT_UNKNOWN conflicts with <direct.h>, changed to DGT_xxxx.
	- update vestigial '_FL( ( xxx, yyy, zzz ) )' syntax from 1981
	- minor [s]printf statement lint cleanups

2025-May-02	(internal)
	- initial SimH version.

2019-May-29
	-  DGCRTMODE command ['toggle_dgcrt()'] added for Equidex.

2018-Dec-10

	- Added .SDAY [rdos_sday()] support to allow convenient
	  dynamic override of default system day.

2011-Nov-xx

	- .DELAY call processing cleaned up a bit;

2008-Aug-20

	- new tracefile command added to control destination of RDOS trace.
	  TRACEFILE [<filename>]
	  can not be specified when tracing active;
	  <filename> can be STDERR, STDOUT, CON, CONSOLE to revert to console.
	  'fn_xxx' processing done so maybe append control is possible.
	- fixed 'RDOS_xlate_filename()' handling of multiple directory specifiers
	  if 'dir_entry' option specified.
	- rdos_rdl_echo option no longer tested: all console .RDL input is pre-
	  processed through internal routine.
	- <control/Z> from console is now handled similar to RDOS, but must be
	  followed with a line terminator key (under MS Windows at least).
	  chars from control/Z through line term (either <NL> or <CR>) will be ignored.
	- 'RDOS_link()' now prefixes "@:" to link resolution name if AC1 = 0 to indicate
	  primary partition reference.
	- 'link depth exceeded' check added to 'RDOS_open()' (ERLDE).
	- RDOS .POPEN call now uses 'RDOS_open()' rather than 'RDOS_popen()' (now deleted)
	  (only affects INFOS systems?)
	- 'link_create()' created + used for link file/contents creation (refactoring),
	  ditto with new 'link_ufd()' routine; 'RDOS_ufd()' and 'RDOS_SYS_DR()' routine
	  use 'link_ufd()';
	- .STAT now properly returns link resolution file info rather than link file name

2008-Aug-10

	- <CR> to <LF> translation for .WRS to console now conditional upon 'RDOS_TTO_device'
	  (register 'TTO_device')
	- New 'TTO_device' register determines if TTY.C TTO device used for output;
	  (also in [RDOS] configuration),
	  (default is FALSE to maintain compatibility with prior rev);
	  TTO must be VC enabled to be properly init'ed.
	- 'rdos_dev_interrupt()' calling sequence changed; now interfaces with CPU.C
	  (reNOVAte so far) for RTC handling (TTI/TTO and others in future rev?);
	  it handles RTC interrupts and clears all others at this point
	  (hooks for TTI and TTO exist but unused)
	- path command line handlers now support '!' and '=' meta-characters:
		!	insert current <path_list> value here;
		=	insert current 'cur_path'/ value here;
		^	insert superior directory reference here ("..'").
	  'exec_path_action()' modified to handle this (and does string size checking)
	- Directory handling substantially modified; RDOS_xlate_filename now handles
	  RDOS directory path ;
	- 'RDOS_copy_filename()' / 'RDOS_xlate_filename()' now handles RDOS directory
	  path lists; eliminates most of 'dir_name()' routine.
	- 'str_from_user()' now has defensive STRING_SIZE bounds checking;
	  'str_to_user()'   now has defensive STRING_SIZE bounds checking.
	- 'com_args()' now uses return string to pass file name if bad open;
	  'path_action()' now uses this info if error is encountered;


2008-Jul-24

	- map free and used space now defaults to about 1,000 blocks each.
	- .TCREA/.TCRND/.TCONN time support added(!!!), with UTC or local time
	  creation options.  ('RDOS_setFileTime()' routine added and 'RDOS_create()' modified).
	  controlled by [RDOS] createTimeUTC=<boolean> option.
	- RDOS_uft (file status) routine now allows either native file creation or file modification
	  time to be placed in RDOS last modification location;
	  controlled by [RDOS] UFTmodTime=<boolean> option.
	- fixed .RLSE (dir_rlse()) to not check for directory existance in current directory
	  since DG-style directory can be release from any other dir (not in hierarchy).
	  This lets multi-level RDOS dump tapes be loaded properly by RDOS module
	  (master dir + subpart + subdir + files(!)).
	- dir_name() searches for ':', '\' and '/' for dir stripping purposes rather than
	  just ':'.


2008-Jul-14

	- consolidation and standardization of Link Entry File calls: .LINK, .ULNK, and .CHLAT
	- [RDOS] LINKMODE=<integer> support added to control new link file handling options:

		0	ignore
		1	illegal system call
		2	use native capability
		3	emulate link calls

	  Default is (3) 'emulate link calls', any other number defaults to value 1 (illegal call).
	- RDOS_open() now looks for LINK emulate option and opens a .lnk file's resolution.
	  (preliminary test version)
	- Added documentation for .TCREA, .TCRND, .TCCON (transparent create) system calls
	  and preliminary support for internal handling.


2008-Jul-11

	- EACCES, EEXIST and other 'errno' now translated to RDOS counterparts;
	- ERFNM (illegal file name) now returned for .CDIR/.CPART/.CCONN filenames > 10 characters.
	- attempt to delete a subdirectory/subpartition (x.dr) gives a FILE IN USE error (ERFIU);
	- .CDIR()/.CPART() now have common disk block size specified so partition size can be
	  tested just like RDOS does (must be >= 060 blocks or error ERD2S returned);
	- .DELETE now removes subdirectories providing they are not:
		current working directory,
		contains file,
		is not master device
	- MOVE L TEST.DP (where L is a directory [L.DR]) will give error FILE DOES NOT EXIST
	  whereas MOVE L.DR TEST.DP will be okay.


To do:
	. add RDOS_setFileTime() for Linux.
	. add disk directory name handling (i.e. DPx, DKx)
	  (logical name translation subsystem a Q & D fix?)
	. USTNM, USTSS, USTES should all be used to determine top mem location used.

Warning:
	. SYS.DR file/entry creation does not include create and access date/time info.


for documentation:

default MDIR:	DP0
directory paths:
- .DR suffixes need to be put on *PATH parameters in native path names
- DIR separators: ';'
- Windows: backslashes '\' must be used in path specifiers.
- DP0:FORT:DP0:blivet treated as DP0:blivet due to non-hierarchichal RDOS directory 
 handling; we behave differently.
PUSH files:
- PUSH file temp name template: %spush%04d.%1d  : ${TMP} dir (or cwd), PID, PUSH level
- PUSH level max:  5
RDOS Channels per PUSH level: 64
User program HMA: 077777
SYS.DR directory info (where located, single one overwrites all?)
- device names not currently placed in SYS.DR (i.e. $TTI, $TTO, $LPT, $PTR, $PTP, $TTI1, $TTO1)
MAP.DR control
- MAPfree = <integer> (contiguous, mod 16)
- MAPused = <integer> (mod 16)

Ignored system calls (no error):

		.STOD
		.SDAY
		.SPKL
		.SPDA
		.SPEA
		.STMAP
		.WRPR
		.WREBL
		.SECI
		.RHIST
		.SHIST
		.TUON
		.TUOF

Illegal system calls (returns ERICM - illegal command):

		.EQIV
		.SYSI
		.WCHAR
		.RDOPR
		.WROPR
		.ULNK
		.OVRP
		.GMCA
		.IINFOS


	- MAP.DR creator streamlined, cleaned and configured.
	- SYS.DR creator streamlined, cleaned, uses new DIRENTRY module(!)
	- RDOS_init() routine now uses CONFIG module to init things.
	- DATE override added [DATE=<date_specifier>]
	- MAP.DR parameters/override added [MAP.DRfree=<integer>, MAP.DRused=<integer>]
	- removed implementation structs/defs from .H file

 */


/*		DG Reference Material


		OSID.SR

;
; COPYRIGHT (C) DATA GENERAL CORPORATION 1977, 1978, 1979, 1984
; ALL RIGHTS RESERVED.
; LICENSED MATERIAL-PROPERTY OF DATA GENERAL CORPORATION.
; THIS SOFTWARE IS MADE AVAILABLE SOLELY PURSUANT TO THE TERMS OF A
; DGC LICENSE AGREEMENT WHICH GOVERNS ITS USE.
;
; DEFINE AS PERMANENT SYMBOLS ALL MONITOR RELATED SYMBOLS


; DEFINE THE NOVA SYSTEM CALL

	.DUSR	.SYSTM=	JSR	@17


; DEFINE THE USER STACK POINTER LOCATION

	.DUSR	USP=	16



; DEFINE THE MONITOR CALLS


; COMMANDS WHICH DO NOT REQUIRE DEVICE ACTION OR CHANNEL NUMBER

	.DUSR	.CREAT=	0B7		; CREATE FILE
	.DUSR	.DELET=	1B7		; DELETE FILE
	.DUSR	.RENAM=	2B7		; RENAME A FILE
	.DUSR	.MEM=	3B7		; RETURN MEMORY LIMITS
	.DUSR	.BREAK=	4B7		; BREAK
	.DUSR	.RLSE=	5B7		; RELEASE A DEVICE
	.DUSR	.DIR=	6B7		; CHANGE BASE DIRECTORY
	.DUSR	.EXEC=	7B7		; EXECUTE A PROGRAM OVERLAY
	.DUSR	.INIT=	10B7		; INIT DISK DEVICE
	.DUSR	.RTN=	11B7		; SYSTEM RETURN
	.DUSR	.RESET=	12B7		; I/O RESET
	.DUSR	.ERTN=	15B7		; ERROR RETURN FROM PROGRAM
	.DUSR	.CRAND=	16B7		; CREATE RANDOM
	.DUSR	.GCHAR=	17B7		; GET TTY CHAR
	.DUSR	.PCHAR=	20B7		; TTY PUT CHAR
	.DUSR	.DELAY= 21B7		; WAIT N CYCLES
	.DUSR	.MEMI=	22B7		; ALLOCATE MEMORY INCREMENT
	.DUSR	.CCON=	41B7		; CREATE CONTIGUOUS
	.DUSR	.EXFG=	43B7		; EXECUTE FOREGROUND
	.DIO	.IOCS=	44B7		; IOCS SYSTEM CALL
	.DUSR	.IOCO=	45B7		; IOCS OPEN
	.DUSR	.EXBG=  55B7		; EXEC IN BG
	.DUSR	.IOCP=	57B7		; IOCS PRE-OPEN
;	.DUSR	.XXXX=	60B7		; RESERVED
	.DUSR	.MOUNT=	64B7		; MOUNT FLOPPY

;	COMMANDS WHICH REQUIRE CHANNEL NUMBER

	.DIO	.ROPEN= 23B7		; OPEN FOR READING
	.DIO	.MTOPD= 52B7		; OPEN MAG TAPE FOR DIRECT I/O
	.DIO	.OVOPN=	24B7		; OPEN OVERLAYS
	.DIO	.CHATR=	26B7		; CHANGE THE FILE ATTRIBUTES
	.DIO	.GTATR=	27B7		; GET THE FILE/DEVICE ATTRIBUTES
	.DIO	.RDB=   13B7		; READ BLOCK
	.DIO	.WRB=   14B7		; WRITE BLOCK
	.DIO	.APPEND=25B7		; OPEN FILE FOR APPENDING
	.DIO	.OPEN=	30B7		; OPEN FILE
	.DIO	.CLOSE=	31B7		; CLOSE FILE
	.DIO	.RDS=	32B7		; READ SEQUENTIAL CHARACTERS
	.DIO	.RDL=	33B7		; READ SEQUENTIAL LINE
	.DIO	.RDR=	34B7		; READ RANDOM
	.DIO	.WRS=	35B7		; WRITE SEQUENTIAL CHARACTERS
	.DIO	.WRL=	36B7		; WRITE SEQUENTIAL LINE
	.DIO	.WRR=	37B7		; WRITE RANDOM
	.DIO	.OVLOD=	40B7		; LOAD OVERLAY
	.DIO	.SCALL=	42B7		; GENERAL CALL
	.DIO	.MTDIO= 46B7		; MAG TAPE DIRECT I/O
	.DIO	.SPOS=	47B7		; SET FILE POSITION
	.DIO	.GPOS=	50B7		; GET FILE'S CURRENT POSITION
	.DIO	.EOPEN=	51B7		; OPEN FOR EXCLUSIVE USE
	.DIO	.TOPEN=	52B7		; TRANSPARENT OPEN
	.DIO	.CHLAT= 53B7		; CHANGE LINK ACCESS ATTRIBUTES
	.DIO	.CHSTS= 54B7		; GET CHANNEL STATUS
	.DIO	.UPDAT= 56B7		; UPDATE FILE SIZE INFORMATION
	.DIO	.EWRB=	61B7		; EXTENDED MEM WRITE
	.DIO	.ERDB=	62B7		; EXTENDED MEM READ
	.DIO	.POPEN=	63B7		; PHYSICAL I/O OPEN

; THE FOLLOWING CALLS ARE SCALLS

	.DUSR	.GHRZ=	.SCALL 0	; GET CLOCK FREQ
	.DUSR	.DUCLK=	.SCALL 1	; DEF USER CLOCK
	.DUSR	.RUCLK=	.SCALL 2	; REMAOVE USER CLOCK
	.DUSR	.GTOD=	.SCALL 3	; GET TOD
	.DUSR	.STOD=	.SCALL 4	; SET TOD
	.DUSR	.SDAY=	.SCALL 5	; SET DAY
	.DUSR	.GDAY=	.SCALL 6	; GET DAY
	.DUSR	.IDEF=	.SCALL 7	; DEFINE DEVICE INT
	.DUSR	.IRMV=	.SCALL 10	; REMOVE DEV INT
	.DUSR	.SPKL=	.SCALL 11	; SPOOL KILL
	.DUSR	.SPDA=	.SCALL 12	; SPOOL DISABLE
	.DUSR	.SPEA=	.SCALL 13	; SPOOL ENABLE
	.DUSR	.RSTAT=	.SCALL 14	; STATUS OF RESOLUTION ENTRY
	.DUSR	.CPART=	.SCALL 15	; CREATE PARTITION
	.DUSR	.CDIR=	.SCALL 16	; CREATE SUBDIRECTORY
	.DUSR	.LINK=	.SCALL 17	; LINK ENTRY
	.DUSR	.EQIV=	.SCALL 20	; CHANGE DIRECTORY SPECIFIER
	.DUSR	.GDIRS=	.SCALL 21	; GET DIRECTORY SPECIFIER
	.DUSR	.SYSI=	.SCALL 22	; SOS COMPATIBLE CALL
	.DUSR	.WCHAR=	.SCALL 23	; WAIT FOR TTY CHAR
	.DUSR	.ICMN=	.SCALL 24	; INIT COMMON
	.DUSR	.WRCMN=	.SCALL 25	; WRITE TO COMMON
	.DUSR	.RDCMN=	.SCALL 26	; READ COMMON
	.DUSR	.ODIS=	.SCALL 27	; DISABLE INT (CONTL A,C,F)
	.DUSR	.OEBL=	.SCALL 30	; ENABLE INT
	.DUSR	.DEBL=	.SCALL 31	; ENABLE MAPPED DEV ACCESS
	.DUSR	.DDIS=	.SCALL 32	; DISABLE MAPPED DEV ACCESS
	.DUSR	.RDOPR=	.SCALL 33	; READ OPERATOR
	.DUSR	.WROPR=	.SCALL 34	; WRITE OPERATOR
	.DUSR	.STMAP=	.SCALL 35	; DCH MAP REQ FOR USER
	.DUSR	.GCIN=	.SCALL 36	; GET CONSOLE INPUT DEV
	.DUSR	.GCOUT=	.SCALL 37	; GET CONSOLE OUTPUT DEV
	.DUSR	.STAT=	.SCALL 40	; GET STATUS OF FILE
	.DUSR	.ECLR=	.SCALL 41	; RELEASE A FILE
	.DUSR	.TCRET=	.SCALL 42	; TRANSPARENT .CREATE
	.DUSR	.TCRND=	.SCALL 43	; TRANSPARENT .CRAND
	.DUSR	.TCCON=	.SCALL 44	; TRANSPARENT .CCON
	.DUSR	.FGND=	.SCALL 45	; IS THERE A FOREGROUND
	.DUSR	.GMEM=	.SCALL 46	; GET MEM PARTITIONS
	.DUSR	.SMEM=	.SCALL 47	; SET MEM PARTITIONS
	.DUSR	.BOOT=	.SCALL 50	; INVOKE BOOT
	.DUSR	.MDIR=	.SCALL 51	; GET MASTER DIR. SPECIFIER
	.DUSR	.GCHN=	.SCALL 52	; GET A FREE CHANNEL
	.DUSR	.ULNK=	.SCALL 53	; DELETE A LINK ENTRY
	.DUSR	.WRPR=	.SCALL 54	; WRITE PROTECT MEMORY
	.DUSR	.WREBL=	.SCALL 55	; WRITE ENABLE MEMORY
	.DUSR	.GSYS=	.SCALL 56	; GET CURRENT OPERATING SYSTEM NAME
	.DUSR	.OVRP=	.SCALL 57	; REPLACE AN OVERLAY
	.DUSR	.ABTC=	.SCALL 60	; ABORT A TCB CALL
	.DUSR	.GMCA=	.SCALL 61	; WHAT MCA AM I
	.DUSR	.SECI=	.SCALL 62	; RESCHEDULE EVERY SEC
	.DUSR	.HSTRU=	.SCALL 63	; RUN HISTOGRAM
	.DUSR	.HSTST=	.SCALL 64	; STOP HISTOGRAM
	.DUSR	.RDSW=	.SCALL 65	; READ SWITCHES
	.DUSR	.VMEM=	.SCALL 66	; GET VIRTUAL MEMORY
	.DUSR	.MAPDF=	.SCALL 67	; VIRTUAL DATA MAP DEF
	.DUSR	.TUOFF=	.SCALL 70	; TURN TUNING OFF
	.DUSR	.TUON=	.SCALL 71	; TURN TUNING ON
	.DUSR	.INTAD=	.SCALL 72	; DEFINE INT TASK
	.DUSR	.IOCI=	.SCALL 73	; IOCS MAGTAPE INIT
	.DUSR	.CONN=	.SCALL 74	; CREATE CONTIGUOUS NO INIT

	.EOT

*/


/*
To do:
	refactor all uses of console_gchar()/check() in
		various place (including abort + interrupt)
	console_gchar() checks for char first
	consistent use of user memory reference (PMEM vs mem[])
	memory mapped handling
	multi-tasking
	hardware interrupt/RDOS integration
	DG/RDOS system calls
	ENVIRON, SCP, VC, other help calls
	additional command line controls
	console_check()/multicheck() wait loop integration (message check)
	link file handling (.lnk file or other extension? file contents + signature?)

	releasing of master directory during MOVE DP0 xxxx ops
		terminates system when .RELSE call done(!)

New To do:
	- dynamic channel table support
	- configuration (.ini/.cfg) search ([RDOS] section)
	- remove implementation (local) details from *.H file
	- consistent utility command line format (rather than just toggle):
		i.e. TRACERDOS [ ON | OFF ]
	- remove implementation/setup from renovate.c
	- new path command us /quiet and /force global switches

statistics tables
I/O channels
directories
	master
	[current?]
	[new paths]
logical name translation
trace [TRACERDOS] (what about debug and stats?)
PUSH defs
	PID
	directory
RDOS environment word (USTEN)

	Major types of support:

	unmapped
	mapped
		no extended memory
		extended memory
	user clocks
	user devices
	tasking
		single task
		single task + .INTAD
		single task + .DUCLK (user clock)
		single task + .IDEF  (user device)
	multi-task
		single task + .DUCLK (user clock)
		single task + .IDEF  (user device)
	QTY support
	MTDIO support

DOS, RTOS, SOS, RDOS [URDOS, MRDOS, NRDOS, ERDOS, TRDOS], DG/RDOS, MV/RDOS

 */



/*
interfaces:

	user program:


		memory locations:

		mem[0001]
		mem[0012]	= mem[ USTP  ]

		UST:
				= mem[ USTCT ]
				= mem[ USTNM ]
				= mem[ USTHA ]
				= mem[ USTOD ]
				= mem[ USTBR ]
				= mem[ USTIA ]
				= mem[ USTSA ]
				= mem[ USTDA ]

		overlay node area:

		mem[us_node + OVDIS]
		mem[us_node + OVDIS]
		mem[us_node + OVBLK]
		mem[us_node + OVNAD]

		Task offsets:

			TPRST
			TAC0
			TAC1
			TAC2
			TAC3
			TSYS
			TTMP

	calling RDOS system:

		SCL/SVC/NIOC MAP
		stack fault
		FPU fault
		
	external:
	
		device interrupts: RTC, QTY, MTA (.MTDIO), MCA
		user device interrupts: <whatever>


RDOS States
===========
1) user code
   - user code ("top level")
   - interrupt code
	. user clock  (.DUCLK)
	. user device (.IDEF)
	. user power fail
2) RDOS code
   - SVC request
   - RDOS call
	. SYS call
	. I/O call

user code	Mapped		Unmapped
database	loc 1		loc 1
				loc 2
		loc 12		loc 12
		loc 405		loc 405
		loc 414		loc 414 (B0)

		TCB layout

		user memory

		NIOC MAP/	.UCEX (dedicated locations/functions)
		SCL/SVC		.UMASK
				.UPFL
				.UDEX	

Notes:	
	- nested user device code execution possible
	- MAP A for user code so .REMAP support possible
	- AC2 = Mapped Nova SVC code,
	  AC0 = Mapped Nova 3, Nova 4, and Eclipse SVC code

init:
	- init (all) user map(s) to logical = physical
	- init (all) DCH  map(s) to logical = physical

 */

	/*----------------------------------------------*/
	/* user program User Status Table (UST) layout	*/
	/*----------------------------------------------*/

#define	USTP		0012		/*  pointer to UST area		*/

#define	USTPC		0400		/*  temporary (PC) (FG/BG flag)	*/
#define	USTZM		0401		/*  ZMAX - next available page 0*/
#define	USTSS		0402		/*  start of symbol table	*/
#define	USTES		0403		/*    end of symbol table	*/
#define	USTNM		0404		/*  NMAX - end of NREL		*/
#define	USTSA		0405		/*  TMIN/TMAX scheduler address	*/
#define	USTDA		0406		/*  debugger starting address	*/
#define	USTHU		0407		/*  highest save file location	*/
#define	USTCS		0410		/*  FORTRAN common area size	*/
#define	USTIT		0411		/*  console interrupt address	*/
#define	USTBR		0412		/*  control break address	*/
#define	USTCH		0413		/*  <# tasks> | <# channels>	*/
#define	USTCT		0414		/*  current TCB			*/
#define	USTAC		0415		/*  active TCB chain		*/
#define	USTFC		0416		/*  free TCB chain		*/
#define	USTIN		0417		/*  initial NREL value		*/
#define	USTOD		0420		/*  overlay directory address	*/
#define	USTSV		0421		/*  FORTRAN extended save code	*/
#define	USTRV		0422		/*  revision/environment word	*/
#define	USTIA		0423		/*  TCB of '.INTAD' task	*/


	/*----------------------------------------------*/
	/*	      environment status bits		*/
	/*----------------------------------------------*/

#define	ENMAP		0x8000		/* MAPPED MACHINE	*/
#define	ENMIC		0x4000		/* MICRO-ECLIPSE (S/20 OR DESKTOP) */
#define	ENUEC		0x2000		/* UNMAPPED ECLIPSE	*/
#define	ENMEC		0x1000		/* MAPPED ECLIPSE	*/
#define	ENUNV		0x0800		/* UNMAPPED NOVA	*/
#define	ENMNV		0x0400		/* MAPPED NOVA		*/
#define	ENUN3		0x0200		/* UNMAPPED NOVA 3	*/
#define	ENMN3		0x0100		/* MAPPED NOVA 3	*/
#define	ENUMN		0x0080		/* UNMAPPED MICRO NOVA	*/

#define	ENCTD		0x0040		/* #MSB# ^D FROM TTY FOR ICOS SYSTEMS */
#define	ENDOS		0x0010		/* DOS SYSTEM		*/
#define	ENINFO		0x0008		/* INFOS SYSTEM		*/
#define	ENDGR		0x0008		/* DG/RDOS SYSTEM	*/
#define	ENSOS		0x0004		/* STAND ALONE SYSTEM	*/
#define	ENRTOS		0x0002		/* RTOS SYSTEM		*/
#define	ENRDOS		0x0001		/* RDOS SYSTEM		*/


	/*----------------------------------------------*/
	/* user program Task Control Block (TCB) layout	*/
	/*----------------------------------------------*/

#define	TPC		000		/*  PC * 2 plus carry		*/
#define	TAC0		001		/*  ac0				*/
#define	TAC1		002		/*  ac1				*/
#define	TAC2		003		/*  ac2				*/
#define	TAC3		004		/*  ac3				*/
#define	TPRST		005		/*  <task status> | <priority>	*/
#define	TSYS		006		/*  system call word		*/
#define	TLNK		007		/*  link to next TCB		*/
#define	TUSP		010		/*  user's stack pointer	*/
#define	TELN		011		/*  TCB extension address	*/
#define	TID		012		/*  task ID			*/
#define	TTMP		013		/*  temp word (for TPC use)	*/
#define	TKLAD		014		/*  user kill process address	*/
					/*  ----  end of short TCB ----	*/
#define	TSP		015		/*  stack pointer		*/
#define	TFP		016		/*  frame pointer		*/
#define	TSL		017		/*  stack limit			*/
#define	TSO		020		/*  stack overflow handler addr	*/
					/*  ----  end of long TCB  ----	*/

#ifdef	DOCUMENTATION
;
; TASK CONTROL BLOCK (TCB) TEMPLATE
;

.DUSR	TPC	=  0		;USER PC (B0-14) + CARRY (B15)
.DUSR	TAC0	=  1		;AC0
.DUSR	TAC1	=  2		;AC1
.DUSR	TAC2	=  3		;AC2
.DUSR	TAC3	=  4		;AC3
.DUSR	TPRST	=  5		;STATUS BITS (LEFT) + PRIORITY (RIGHT)
.DUSR	TSYS	=  6		;SYSTEM CALL WORD
.DUSR	TLNK	=  7		;LINK WORD
.DUSR	TUSP	= 10		;USP
.DUSR	TELN	= 11		;TCB EXTENSION ADDR
.DUSR	TID	= 12		;TASK ID
.DUSR	TTMP	= 13		;SCHEDULER TEMPORARY
.DUSR	TKLAD	= 14		;USER KILL PROC ADDR
.DUSR   TSP	= 15		;STACK POINTER
.DUSR   TFP	= 16		;FRAME POINTER
.DUSR   TSL	= 17		;STACK LIMIT
.DUSR   TSO	= 20		;OVERFLOW ADDR

.DUSR	TLN	= TKLAD-TPC+1	;SHORT TCB LENGTH
.DUSR	TLNB	= TSO-TPC+1	;LONG TCB LENGTH
        

; TASK STATUS BITS  (IN TPRST)

.DUSR   TSSYS	= 1B0		;SYSTEM BIT
.DUSR   TSSUSP	= 1B1		;SUSPEND BIT
.DUSR   TSXMT	= 1B2		;XMT/REC AND OVERLAY BIT
.DUSR   TSRDOP	= 1B3		;.TRDOP BIT
.DUSR   TSABT	= 1B4		;ABORT LOCK BIT
.DUSR   TSRSV	= 1B5		;RESERVED
.DUSR   TSUPN	= 1B6		;USER PEND BIT
.DUSR   TSUSR	= 1B7		;USER FLAG BIT

#endif	/*  DOCUMENTATION  */


	/*----------------------------------------------*/
	/*	overlay information displacements	*/
	/*----------------------------------------------*/

#define	OVRES	 0		/*  for each overlay: current #	*/
#define	OVDIS	 1		/*  <# overlays> | <block size>	*/
#define	OVBLK	 2		/*  first block number		*/
#define	OVNAD	 3		/*  node address (1B0=virtual)	*/


	/*----------------------------------------------*/
	/*		  RDOS error codes		*/
	/*----------------------------------------------*/

#define	ERFNO	  00		/*  illegal channel number		*/
#define	ERFNM	  01		/*  illegal file name			*/
#define	ERICM	  02		/*  illegal system command		*/
#define	ERICD	  03		/*  illegal command for device		*/
#define	ERSV1	  04		/*  file requires Save attribute	*/
#define	ERWR0	  05		/*  attempt to write an existent file	*/
#define	EREOF	  06		/*  end of file				*/
#define	ERRPR	  07		/*  file read protected			*/
#define	ERWPR	 010		/*  file is write protected		*/
#define	ERCRE	 011		/*  attempt to create exist file	*/
#define	ERDLE	 012		/*  reference non-existant file		*/
#define	ERDE1	 013		/*  attempt to alter perm file  	*/
#define	ERCHA	 014		/*  illegal attribute change		*/
#define	ERFOP	 015		/*  reference of unopened file		*/
#define	ERFUE	 016		/*  fatal utility error			*/
#define	EREXQ	 017		/*  -- execute CLI.CM (not an error)	*/
#define	ERNUL	 020		/*  -- invisible error code		*/
#define	ERUFT	 021		/*  channel already in use		*/
#define	ERLLI	 022		/*  line limit exceeded			*/
#define	ERRTN	 023		/*  attempt to restore non-existent image */
#define	ERPAR	 024		/*  parity error on read line		*/
#define	ERCM3	 025		/*  trying to push too many level	*/
#define	ERMEM	 026		/*  trying to use too much memory	*/
#define	ERSPC	 027		/*  out of disk/tape space		*/
#define	ERFIL	 030		/*  file read error			*/
#define	ERSEL	 031		/*  unit improperly selected		*/
#define	ERADR	 032		/*  illegal starting address		*/
#define	ERRD 	 033		/*  attempt to read into system		*/
#define	ERDIO	 034		/*  file accessible only by direct I/O	*/
#define	ERDIR	 035		/*  files on different devices		*/
#define	ERDNM	 036		/*  device not in system		*/
#define	EROVN	 037		/*  illegal overlay number		*/
#define	EROVA	 040		/*  not accessible by direct I/O	*/
#define	ERTIM	 041		/*  illegal time or date		*/
#define	ERNOT	 042		/*  out of TCBs				*/
#define	ERXMT	 043		/*  signal already busy			*/
#define	ERSQF	 044		/*  file already squashed		*/
#define	ERIBS	 045		/*  device already in system		*/
#define	ERICB	 046		/*  not enough contiguous blocks	*/
#define	ERSIM	 047		/*  simultaneous mux line read or write	*/
#define	ERQTS	 050		/*  error in user task queue table	*/
#define	ERNMD	 051		/*  no more DCBs			*/
#define	ERIDS	 052		/*  illegal directory specifier		*/
#define	ERDSN	 053		/*  directory specifier unknown		*/
#define	ERD2S	 054		/*  directory is too small		*/
#define	ERDDE	 055		/*  directory depth exceeded		*/
#define	ERDIU	 056		/*  directory in use			*/
#define	ERLDE	 057		/*  link depth exceeded			*/
#define	ERFIU	 060		/*  file is in use			*/
#define	ERTID	 061		/*  task ID error			*/
#define	ERCMS	 062		/*  common size error			*/
#define	ERCUS	 063		/*  common usage error			*/
#define	ERSCP	 064		/*  file position error			*/
#define	ERDCH	 065		/*  data channel map space too small	*/
#define	ERDNI	 066		/*  directory not initialized		*/
#define	ERNDD	 067		/*  no default directory		*/
#define	ERFGE	 070		/*  foreground already exists		*/
#define	ERMPT	 071		/*  error in partition set		*/
#define	EROPD	 072		/*  directory in use by other program	*/
#define	ERUSZ	 073		/*  no room for UFTs on EXEC or EXFG	*/
#define	ERMPR	 074		/*  address outside address space	*/
#define	ERNLE	 075		/*  not a link entry			*/
#define	ERNTE	 076		/*  current BG is not checkpointable	*/
#define	ERSDE	 077		/*  error in SYS.DR			*/
#define	ERMDE	0100		/*  error in MAP.DR			*/
#define	ERDTO	0101		/*  device time-out			*/
#define	ERENA	0102		/*  entry not accessible via link	*/
#define	ERMCA	0103		/*  MCA request outstanding		*/
#define	ERSRR	0104		/*  incomplete transmission by receiver	*/
#define	ERSDL	0105		/*  system deadlock			*/
#define	ERCLO	0106		/*  I/O terminated by channel close	*/
#define	ERSFA	0107		/*  spool files active			*/
#define	ERABT	0110		/*  task not found for abort		*/
#define	ERDOP	0111		/*  mag tape unit already opened	*/
#define	EROVF	0112		/*  system stack overflow		*/
#define	ERNMC	0113		/*  no MCA receive request outstanding	*/
#define	ERNIR	0114		/*  no INIT/RELEASE on opened tape 	*/
#define	ERXMZ	0115		/*  .XMT & .IXMT messages must be != 0	*/
#define	ERCANT	0116		/*  "gross" system error		*/
#define	ERQOV	0117		/*  .TOVLD not loaded for queued task	*/
#define	EROPM	0120		/*  operator message module not 'gened	*/
#define	ERFMT	0121		/*  disk format error			*/
#define	ERBAD	0122		/*  disk has invalid bad block table	*/
#define	ERBSPC	0123		/*  insufficient space in bad block pool*/
#define	ERZCB	0124		/*  zero block contiguous file		*/
#define	ERNSE	0125		/*  program is not swappable		*/
#define	ERBLT	0126		/*  blank tape				*/
#define	ERRDY	0127		/*  line not ready (DSR low ?)		*/
#define	ERINT	0130		/*  console interrupt received		*/
#define	EROVR	0131		/*  hardware overrun error		*/
#define	ERFRM	0132		/*  hardware framing error		*/
#define	ERSPT	0133		/*  too many soft diskette err's	*/


	/*----------------------------------------------*/
	/*		UFT attribute flags		*/
	/*----------------------------------------------*/

#define	ATRP		0x8000		/*  read protected		*/
#define	ATCHA		0x4000		/*  change attribute protected	*/
#define	ATSAV		0x2000		/*  save file format		*/
#define	ATLNK		0x1000		/*  link entry			*/
#define	ATPAR		0x0800		/*  partition entry		*/
#define	ATDIR		0x0400		/*  subdirectory entry		*/
#define	ATRES		0x0200		/*  link resolution (temporary)	*/
#define	ATNRS		0x0100		/*  can't be a resolution entry	*/
#define	ATxx1		0x0080		/*  not used now		*/
#define	ATUS1		0x0040		/*  user attribute # 1		*/
#define	ATUS2		0x0020		/*  user attribute # 2		*/
#define	ATxx2		0x0010		/*  not used now		*/
#define	ATCON		0x0008		/*  contiguous file		*/
#define	ATRAN		0x0004		/*  random file			*/
#define	ATPER		0x0002		/*  permanent file		*/
#define	ATWP		0x0001		/*  write protected		*/


	/*----------------------------------------------*/
	/*		file attribute flags		*/
	/*----------------------------------------------*/

#define	DCSPC		0x8000		/*  spooling enabled		*/
#define	DCDIO		0x8000		/*  MCA protocol suspended	*/
#define	DCC80		0x4000		/*  80 column device		*/
#define	DCLTU		0x2000		/*  device forces upper case	*/
#define	DCFFO		0x1000		/*  device requires FF on open	*/
#define	DCFWD		0x0800		/*  full word device		*/
#define	DCSPO		0x0400		/*  spoolable device		*/
#define	DCLAC		0x0200		/*  output device needs LF+CR	*/
#define	DCPCK		0x0100		/*  I/O parity check needed 	*/
#define	DCRAT		0x0080		/*  rubout after tab output	*/
#define	DCNAF		0x0040		/*  nulls after FF output	*/
#define	DCKEY		0x0020		/*  disable input line editing	*/
#define	DCTO		0x0010		/*  TTO device (or $PTP stuff)	*/
#define	DCCNF		0x0008		/*  no FF hardware output	*/
#define	DCLCD		0x0004		/*  6053 input terminal		*/
#define	DCIDI		0x0004		/*  input op intervention r'q'd	*/
#define	DCCGN		0x0002		/*  no tabbing output hardware	*/
#define	DCCPO		0x0001		/*  $TTR/$TTP needs trailer	*/
#define	DCSTO		0x0001		/*  MCA xmitter timeout		*/
#define	DCNI		0x0001		/*  MUX console int disable	*/
#define	DCSTB		0x0001		/*  $CDR trailing blank suppress*/


#if	defined(_WH_DOS_) || defined(_WH_WINDOWS_) || defined(WIN32) || defined(_WIN32)
						/*----------------------*/
						/*	DOS/Windows	*/
						/*----------------------*/
#define	_PATH_SEP_CHR_		';'
#define	_PATH_SEP_STR_		";"
#define	_PATH_DIR_CHR_		'/'
#define	_PATH_DIR_STR_		"/"
#define	_FILENAME_COMPARE_	stricmp		/*  case INsensitive	*/
#endif	/*  _WH_DOS_  ||  _WH_WINDOWS_  */

#if	defined(_WH_OS2_)
						/*----------------------*/
						/*	   OS/2		*/
						/*----------------------*/
#define	_PATH_SEP_CHR_		';'
#define	_PATH_SEP_STR_		";"
#define	_PATH_DIR_CHR_		'/'
#define	_PATH_DIR_STR_		"/"
#define	_FILENAME_COMPARE_	stricmp		/*  case INsensitive	*/
#endif	/*  _WH_DOS_  ||  _WH_WINDOWS_  */

#if	defined(_WH_UNIX_)
						/*----------------------*/
						/*	   U*IX		*/
						/*----------------------*/
#define	_PATH_SEP_CHR_		':'
#define	_PATH_SEP_STR_		":"
#define	_PATH_DIR_CHR_		'/'
#define	_PATH_DIR_STR_		"/"
#define	_FILENAME_COMPARE_	strcmp		/*  case sensitive	*/
#endif	/*  _WH_UNIX_  */


#if	defined(WIN32) || defined(_WIN32)
						/*----------------------*/
						/*        Windows	*/
						/*----------------------*/

		/*----------------------------------------------*/
		/*		  RDOS_setFileTime		*/
		/*----------------------------------------------*/

	static int RDOS_setFileTime( const char * fName, int crYear, int crMonth, int crDay, int crHour, int crMinute, int acYear, int acMonth, int acDay, int UTC )
		{
		SYSTEMTIME	createTime ;
		SYSTEMTIME	accessTime ;
		FILETIME	cLfTime ;	/*  local create file time  */
		FILETIME	aLfTime ;	/*  local access file time  */
		FILETIME	createFTime ;	/*  final times (UTC or local)  */
		FILETIME	accessFTime ;
		HANDLE		hFile ;	
		int		result ;

		result = -1 ;			/*  assume error  */
		hFile = CreateFile
				(
				  fName
				, (GENERIC_READ | GENERIC_WRITE)
				, 0
				, NULL
				, OPEN_ALWAYS
				, FILE_ATTRIBUTE_NORMAL
				, NULL
				) ;
		if (hFile)
			{
			result = 0 ;		/*  now assume okay return  */

			createTime.wYear	= crYear ;
			createTime.wMonth	= crMonth ;
			createTime.wDay		= crDay ;
			createTime.wHour	= crHour ;
			createTime.wMinute	= crMinute ;
			createTime.wSecond	= 0 ;
			createTime.wMilliseconds = 0 ;
			createTime.wDayOfWeek	= 0 ;

			accessTime.wYear	= acYear ;
			accessTime.wMonth	= acMonth ;
			accessTime.wDay		= acDay ;
			accessTime.wHour	= 0 ;
			accessTime.wMinute	= 0 ;
			accessTime.wSecond	= 0 ;
			accessTime.wMilliseconds = 0 ;
			accessTime.wDayOfWeek	= 0 ;

			if (! SystemTimeToFileTime(&createTime,&cLfTime))
				{ result = -1 ;	}	/*  error  */
			if (! SystemTimeToFileTime(&accessTime,&aLfTime))
				{ result = -1 ; }	/*  error  */
			createFTime = cLfTime ;		/*  assume UTC time  */
			accessFTime = aLfTime ;
			if (UTC)
				{
				LocalFileTimeToFileTime( &createFTime, &cLfTime ) ;
				LocalFileTimeToFileTime( &accessFTime, &aLfTime ) ;
				}
			if (! SetFileTime(hFile,&createFTime,&accessFTime,&accessFTime))
				{ result = -1 ;	}	/*  error  */
			CloseHandle( hFile ) ;
			}		
		return ( result ) ;
		}	/*  end of 'RDOS_setFileTime'  */


		/*----------------------------------------------*/
		/*			symlink			*/
		/*----------------------------------------------*/

	int symlink( char * target_filename, char * link_filename )
		{
		BOOL		r ;
		DWORD		err ;

		r = CreateSymbolicLinkA( (LPCSTR) link_filename, (LPCSTR) target_filename, SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE ) ;
		if (r)
			{ return ( 0 ) ; }		// link was created
		err = GetLastError() ;			// probably not enough privilege  :-(
		return ( -1 ) ;
		}

#else
						/*----------------------*/
						/*      U*IX/Linux	*/
						/*----------------------*/


		/*----------------------------------------------*/
		/*		  RDOS_setFileTime		*/
		/*----------------------------------------------*/

#include <utime.h>

	static int RDOS_setFileTime( const char * fName, int crYear, int crMonth, int crDay, int crHour, int crMinute, int acYear, int acMonth, int acDay, int UTC )
		{
		// (need to check file ownership?)
		// (should we check for 1900 vs. 1968 vs. 1970 date limits?)
		//
		// struct utimbuf
		//	{
		//	time_t actime;  	// usually 'long int'
		//	time_t modtime;		// (ditto)
		//	} ;

		struct utimbuf	times ;			// contains two 'time_t' elements
		struct tm *	timeinfo ;
		int		result ;

		result		= 0 ;

		time( &times.actime ) ;			// start with current system date/time
		timeinfo = localtime(&times.actime) ;	// convert 'time_t' to 'tm'
		timeinfo->tm_year = crYear  - 1900 ;
		timeinfo->tm_mon  = crMonth - 1 ;
		timeinfo->tm_mday = crDay ;
	//	timeinfo->tm_hour = hour ;
	//	timeinfo->tm_min  = min ;
	//	timeinfo->tm_sec  = sec ;

		times.actime  = mktime( timeinfo ) ;	// convert 'tm' back to 'time_t'
		times.modtime = times.actime ;		// both use ame value
		//
		if (utime(fName, &times) < 0)
			{ result = 1 ; }
		return ( result ) ;
		}

#endif	/*  ! defined(WIN32) || defined(_WIN32)  */


#define	TRACE_RDOS	(rdos_trace_fp != NULL)
#define	int_on		dev_intr |=  (INT_ION | INT_NO_ION_PENDING) ;
#define	int_off		dev_intr &= ~(INT_ION | INT_NO_ION_PENDING) ;
#define	if_int_on	((dev_intr & INT_ION) != 0)
#define	if_int_off	((dev_intr & INT_ION) == 0)


#define	DEF_MDIR	"DZ0"


	/*----------------------------------------------*/
	/*	    UFT_entry - UFT entry layout	*/
	/*----------------------------------------------*/

struct UFT_entry
	{
	char	name [10] ;		/*  file name (null padded)	*/
	char	ext  [ 2] ;		/*  extension			*/
	S_word	attrib ;		/*  file attributes		*/
	S_word	link ;			/*  link attributes		*/
	S_word	blocks ;		/*  file size in blocks		*/
	S_word	last_bytes ;		/*  bytes in last block		*/
	S_word	first ;			/*  logical address of 1st blk	*/
	S_word	date_accessed ;		/*  date last accessed		*/
	S_word	date_mod ;		/*  date created or modified	*/
	S_word	time_mod ;		/*  time created or modified	*/
	S_word	UFD_1 ;			/*  internal stuff		*/
	S_word	UFD_wb ;		/*  words/block for .STAT	*/
	S_word	use_count ;		/*  file use count		*/
	S_word	DCT_link ;		/*  DCT link (internal stuff)	*/
	} ;


	/*----------------------------------------------*/
	/*	     RDOS file channel structure	*/
	/*----------------------------------------------*/

typedef struct
	{
	short	status ;		/*  current status		*/
	int	chan ;			/*  OS channel (if any)		*/
	S_word	inmask ;		/*  attribute inhibit		*/
					/*  mask (RDOS word)		*/
	char	last_char ;		/*  last rdl char		*/
	L_word	base_pos ;		/*  fast rdl position		*/
	int	kind ;			/*  special handling		*/
	S_word	tcb ;			/*  owner's TCB			*/
	char *	name ;			/*  file name			*/
	short	dev_num ;		/*  QTY device number or -1	*/
	short	column ;		/*  .WRL column counter		*/
	}    RDOS_chan_info ;


#define	CHN_UNUSED	-1		/*  entry is unused		*/
#define	CHN_OPEN	 2		/*  file is opened		*/
#define	CHN_TTY		 4		/*  file is a tty-type device	*/


	/*----------------------------------------------*/
	/*	     RDOS QTY file handling		*/
	/*----------------------------------------------*/

#define	QTY_MAX		65			/*  max QTY entries	*/

#define	QTY_A_UNDEF	-1			/*  action undefined	*/
#define	QTY_A_PEND	 0			/*  pend on request	*/
#define	QTY_A_NOPEND	 1			/*  no pend on request	*/



	/*--------------------------------------------------------------*/
	/*			local RDOS prototypes...		*/
	/*--------------------------------------------------------------*/

static	void	pop_and_stop	( void					) ;

PRIVATE	int	RDOS_gtcb	= 0 ;	/*  RDOS .GCHAR task's TCB	*/
					/*  (or .RDS 1 byte)		*/
					/*  (-1 == not supported,	*/
					/*    0 == not outstanding,	*/
					/*   >0 == TCB of caller)	*/
					/*	0b0 == .GCHAR		*/
					/*	1b0 == .RDS 1 byte(!)	*/
					/*	(Q & D trick)		*/

PRIVATE void	RDOS_update	( VOID_PROTO	) ;
//### PRIVATE int	common_reset	( VOID_PROTO	) ;
//### PRIVATE int	remap_cleanup	( VOID_PROTO	) ;

/*
	This version has numbers assigned to Link Mode:

	0	ignore
	1	illegal system call
	2	use native capability
	3	emulate link calls

	Default is (3) 'emulate link calls'
 */

	/*----------------------------------------------*/
	/*		     LINK_MODES			*/
	/*----------------------------------------------*/

enum	{
	  LINK_IGNORE		= 0			/*  ignore link-type requests	*/
	, LINK_ILLEGAL		= 1			/*  return ERICM errors		*/
	, LINK_NATIVE		= 2			/*  try native link function	*/
	, LINK_EMULATE		= 3			/*  fake links with .LNK names	*/
	}    LINK_MODES ;

static	int32	rdos_link_mode		= LINK_NATIVE ;	/* link mode supported	*/
static	int32	rdos_link_code		= ERENA ;	/* RDOS link error code	*/

static	int	createTimeUTC		= FALSE ;	/*  default to local time  */
static	int	UFTmodTime		= FALSE ;	/*  default UFT mod time to	*/


		/*----------------------------------------------*/
		/*		RDOS system call stuff		*/
		/*----------------------------------------------*/

#define	SCL_CALL_MAX	 61
#define	IO_CALL_MAX	 53

#define	RDOS_PUSH_MAX	  5		/*  maximum # push levels	*/
#define	RDOS_CHAN_MAX	 64		/*  maximum channels/push level	*/
#define	RDOS_TOTAL_CHANS	(RDOS_PUSH_MAX * RDOS_CHAN_MAX)

S_word	ctcb		= 0 ;		/*  current SYSCALL TCB		*/
S_word	HMA		= 077777 ;	/*  assume 32KW system (even	*/
					/*  though we may support 64KW)	*/
S_int	error_code	= -1 ;
S_int	io_chan		= -1 ;

long	svc_call_stats [ 16 ] ;		/*  hard-coded for now		*/
char *	svc_call_names [ 16 ] =
		{
		"TMIN idle",	"TMAX idle",	".UCEX",	".UIEX",
		".UPEX",	"INT.EN",	"reschedule",	"INT.DS",
		".SMSK",	".REMAP",	".LEFE",	".LEFD",
		".LEFS",	"GTWRD"		, "Nanos .IXMT"	, "???"
		} ;
long	scl_call_stats [ SCL_CALL_MAX ] ;
char *	scl_call_names [ SCL_CALL_MAX ] =
		{
		"GHRZ",		"DUCLK",	"RUCLK",	"GTOD",
		"STOD",		"SDAY",		"GDAY",		"IDEF",
		"IRMV",		"SPKL",		"SPDA",		"SPEA",
		"RSTAT",	"CPART",	"CDIR",		"LINK",
		"EQIV",		"GDIR",		"SYSI",		"WCHAR",
		"ICMN",		"WRCMN",	"RDCMN",	"ODIS",
		"OEBL",		"DEBL",		"DDIS",		"RDOPR",
		"WROPR",	"STMAP",	"GCIN",		"GCOUT",
		"STAT",		"ECLR",		"TCRET",	"TCRND",
		"TCONN",	"FGND",		"GMEM",		"SMEM",
		"BOOT",		"MDIR",		"GCHN",		"ULNK",
		"WRPR",		"WREBL",	"GSYS",		"OVRP",
		"ABTC",		"GMCA",		"SECI",		"RHIST",
		"SHIST",	"RDSW",		"VMEM",		"MAPDF",
		"TUON",		"TUOF",		"INTAD",	"IOCI",
		"CONN"
		} ;
long	io_call_stats [ IO_CALL_MAX ] ;
char *	io_call_names [ IO_CALL_MAX ] =
		{
		"CREAT",	"DELETE",	"RENAME",	"MEM",
		"BREAK",	"RELSE",	"DIR",		"EXEC",
		"INIT",		"RTN",		"RESET",	"RDB",
		"WRB",		"ERTN",		"CRAND",	"GCHAR",
		"PCHAR",	"DELAY",	"MEMI",		"ROPEN",
		"OVOPN",	"APPND",	"CHATR",	"GTATR",
		"OPEN",		"CLOSE",	"RDS",		"RDL",
		"RDR",		"WRS",		"WRL",		"WRR",
		"OVLOD",	"CCONT",	"SCALL",	"EXFG",
		"IOCS",		"IOCO",		"MTDIO",	"SPOS",
		"GPOS",		"EOPEN",	"TOPEN",	"CHLAT",
		"CHSTS",	"EXBTG",	"UPDATE",	"IOCP",
		"?",		"EWRB",		"ERDB",		"POPEN",
		"MOUNT"
		} ;

		/*  Globals just to make things a lil' easier  */


static int32	rdos_mode_inited	= FALSE ;	/* global 'are we initialized' flag */

static	Boolean	rdos_exit		= FALSE ;	/* exit session?	*/
							/* (enter SCP/VC?)	*/
Boolean	RDOS_intsok			= FALSE ;	/*  console int enable?	*/
String	RDOS_fname ;					/*  current file name	*/
int	RDOS_dev_type			= -1 ;		/*  what type of device?*/
short	RDOS_dev_num			= -1 ;		/*  device # (QYT?)	*/

int	RDOS_chan_base			= 0 ;		/*  current channel base*/
int	RDOS_chan_entry			= 0 ;		/*  chan table pointer	*/
int	RDOS_os_chan			= 0 ;		/*  current OS channel	*/
S_word	RDOS_os_mask			= 0 ;		/*  ...current mask	*/
short	RDOS_os_status			= 0 ;		/*  ...current status	*/
char *	RDOS_os_fname			= NULL ;	/*  ...current fn ptr	*/
int	RDOS_chan			= 0 ;		/*  current RDOS channel*/
							
RDOS_chan_info	RDOS_chans[ (RDOS_PUSH_MAX * RDOS_CHAN_MAX) ] ;

/* */

static	int32	map_free		=  1000 ;	/*  MAP.DR free blocks	*/
							/*  (all contiguous!)	*/
static	int32	map_used		=  1000 ;	/*  MAP.DR used blocks	*/
static	int	rdos_date		= -1 ;		/*  .GDAY override:	*/
							/*    <day>    << 24	*/
							/*  + <month>  << 16	*/
							/*  + <year> - 1968	*/
							/*			*/
							/* (note that '0' is	*/
							/*  valid but unlikely!)*/

static	int32	rdos_rdlMax		= 133 ;		/* read  line char max		*/
static	int32	rdos_rdlMask		= 0177 ;	/* line read mask (7 or 8 bits)	*/
static	int32	rdos_rdlSwap		= 0 ;		/* swap <CR> <---> <LF>		*/
							/* (for AOS / Linux)		*/


static	int32	rdos_wrlMax		= 133 ;		/* write line char max		*/
static	int32	rdos_wrlMask		= 0177 ;	/* line write mask (7 or 8 bits)*/
static	int32	rdos_wrlTabs		= TRUE ;	/* emulate tab stops		*/

static	int32	rdos_env		= 0 ;		/* USTRV environment		*/
							/* (0 = we calculate it)	*/
int32	rdos_push_level			= 0 ;		/* current prog level		*/

static	int32	RDOS_DG_tto		= FALSE ;	/*  TTO DG emulator for	*/
							/*  character output?	*/
							/*  Default to prior	*/
							/*  rev's value		*/

							/*----- trace feature		*/
static	int32	rdos_trace		= FALSE ;	/*  trace initial RDOS prgm?	*/
static	char *	rdos_trace_file		= NULL ;	/*  trace file name		*/
static	FILE *	rdos_trace_fp		= NULL ;	/*  local trace file *		*/

							/*----- directories/searchpaths	*/
static	char *	rdos_mdir		= NULL ;	/*  master dir name (i.e. DZ0)	*/
static	char *	rdos_mpath		= NULL ;	/*  master dir path		*/
static	char *	rdos_path		= NULL ;	/*  common file path		*/
static	char *	rdos_data_path		= NULL ;	/*  data file path		*/
static	char *	rdos_prog_path		= NULL ;	/*  program file path		*/
static	char *	rdos_dir_path		= NULL ;	/*  directory file path		*/

static	String	cur_dir			= { 0 } ; 	/*  current DG directory	*/
static	String	cur_path		= { 0 } ;	/*  current path		*/

static	Boolean	rdos_lf2cr		= FALSE ;
static	Boolean rdos_cr2lf		= FALSE ;


static	Boolean	rdos_consoleupper	=  TRUE ;	/*  convert lower to upper case?*/
static	Boolean	rdos_DGcrt		=  TRUE ;	/*  is console DG crt?		*/
static	Boolean	rdos_stats		= FALSE ;	/*  keep RDOS & instruction stats*/
static	int32	rdos_execnative		=  TRUE ;	/*  execute native call		*/
static	Boolean	rdos_foreground		= FALSE ;	/*  default foreground?		*/
static	char *	rdos_program		= FALSE ;	/*  initial RDOS program to run	*/
static	Boolean	rdos_reldir		=  TRUE ;	/*  add relative dir?		*/
static	int32	rdos_xfirst		=  TRUE ;	/*  logtran names first?	*/
static	Boolean	rdos_remapdisk		= FALSE ;	/*  remap using fake file?	*/
static	Boolean	rdos_remapcheck		= FALSE ;	/*  duplicate page checking wanted?  */
static	Boolean	rdos_remapcmpr		= FALSE ;	/*  duplicate pages should be tested for identical contents? */
static	S_word	rdos_remappages		=     0 ;	/*  number of pages for mapping, excluding program memory	*/

static	Boolean	rdos_svcbreak		= FALSE ;	/*  break on SVC calls?		*/
static	Boolean	rdos_multitask		= FALSE ;	/*  multi-tasking support?	*/
static	S_word	rdos_rev		=     0 ;	/*  no default RDOS env word	*/
static	Boolean	rdos_breakthru		=  TRUE ;	/*  INTs & BREAKs --> RDOS?	*/
static	int32	rdos_pid		=     0 ;	/*  pid for push files		*/
static	char *	rdos_tdir		=  NULL ;	/*  temp dir for push files	*/
							/*  (and break files?)		*/

static	Boolean	rdos_localtime		=  TRUE ;	/*  UTC or local time: .GTOD	*/
static	Boolean	rdos_localday		=  TRUE ;	/*  UTC or local time: .GDAY	*/

static	int32	rdos_rdl_echo		= FALSE ;	/*  echo console RDL input?	*/

static	int32	rdos_init_ac2		= 017 ;		/* initial CLI AC2 value	*/
							/* (use this if it is != 0)	*/

static	int32	loc_zero		= 063077 ;	/* value stored in location 0	*/
							/* after system call or 0177777	*/
							/* if nothing to be stored	*/
static int32	svc_break		= SCPE_OK ;	/* 'break to VC after after svc'*/
							/* requested?  SCPE_OK [0] no,	*/
							/* other non-0 code means yes	*/


static	int	link_ufd	( char * fname, struct UFT_entry * uftp ) ;
static	char *	mem_from_user	( char * dst, S_word src, S_word cnt	) ;
static	char *	mem_to_user	( S_word dst, char * src, S_word cnt	) ;


/*
**	RDOS_chan
**	error_code
*/

#define	RDOS_CHECK_CHAN_INUSE	{ if (! RDOS_chan_inuse(RDOS_chan))	\
					{				\
					if (error_code == -1)		\
						{ error_code = ERFOP; }	\
					return  ;			\
					}				\
				}


#define	RDOS_CHECK_CHAN_NOT_INUSE { if (RDOS_chan_inuse(RDOS_chan))	\
					{				\
					if (error_code == -1)		\
						{ error_code = ERUFT ;}	\
					}				\
				}

#define	RETURN_ERROR( x )	{ error_code = (x) ; return ; }






#define	VALIDATE_CHANNEL_NUMBER( chan )		if (chan >= RDOS_CHAN_MAX)                                { return(error_code = ERFNO) ; }

#define	VALIDATE_CHAN_OPEN( chnl )		{ 								\
						if (RDOS_chans[RDOS_chan_base+chnl].status == CHN_UNUSED)	\
							RETURN_ERROR( ERFOP )					\
						RDOS_os_chan  = RDOS_chans[RDOS_chan_base+chnl].chan ;		\
						RDOS_dev_type = RDOS_chans[RDOS_chan_base+chnl].kind ;		\
						}

#define	VALIDATE_CHAN_CLOSED( chan )		{ if (RDOS_chans[RDOS_chan_base+chan].status != CHN_UNUSED) RETURN_ERROR( ERUFT ) }

#define	VALIDATE_WORD_ADDRESS( addr, size )	{ if (( (L_word)(S_word)(addr) + (L_word)(S_word)(size)           ) > (L_word)(S_word)(mem[USTNM])) RETURN_ERROR( ERMPR) }
#define	VALIDATE_BYTE_ADDRESS( addr, size )	{ if ((((L_word)(S_word)(addr) + (L_word)(S_word)(size) + 1L) >> 1) > (L_word)(S_word)(mem[USTNM])) RETURN_ERROR( ERMPR) }





#ifdef	_WH_DOS_

[MS-DOS not supported by this system]

#else


#if	defined(_WH_WINDOWS_)  ||  defined(_WH_CONSOLE_)
					/*------------------------------*/
					/*	   Win/32 systems	*/
					/*------------------------------*/

#define	FLUSH_FILE_INFO( x )	/*  don't know what to do yet  */
#define	GCHAR			getch()
#define	PCHAR( x )		putchar( (x) )

#define	SHELL_LINE		"command.com "
#define	THIS_DIR_PREFIX		"..\\"

#else
					/*------------------------------*/
					/*  Non-DOS and Win/32 systems	*/
					/*------------------------------*/

#define	FLUSH_FILE_INFO( x )	fsync( x )
#define	GCHAR			getch()
#define	PCHAR( x )		putchar( (x) )

#define	SHELL_LINE		"sh "
#define	THIS_DIR_PREFIX		"../"

#endif	/*  _WH_WINDOWS_  ||  _WH_CONSOLE_  */

#ifndef	O_BINARY
#define	O_BINARY		0
#endif

#endif	/*  _WH_DOS_  */


#ifndef	O_BINARY
#define	O_BINARY	_O_BINARY
#endif

#ifndef	O_RDONLY
#define	O_RDONLY	_O_RDONLY
#endif

#ifndef	INTERRUPT
#define	INTERRUPT
#endif

#ifndef	_S_IFDIR
#define	_S_IFDIR	S_IFDIR
#endif


#define	OPEN_IN_BIN	(O_BINARY | O_RDONLY)
#define	OPEN_OUT_BIN	(O_BINARY | O_WRONLY)
#define	OPEN_OUT	(O_WRONLY)
#define	OPEN_IO_BIN	(O_BINARY | O_RDWR)
#define	OPEN_CRE_BIN	(O_BINARY | O_RDWR | O_CREAT), (S_IREAD | S_IWRITE)


#if	defined(_WH_UNIX_)

#define	MKDIR( x )	mkdir( x, 0 )

#else

#define	MKDIR( x )	mkdir( x )

#endif	/*  _WH_UNIX_  */



#ifndef	SET_PC
#define	SET_PC( x )		PC = (x) & 0x7FFF
#endif

#ifndef	SET_AC
#define	SET_AC( a, d )		AC[ (a) ] = (d) & 0xFFFF
#endif



		/*--------------------------------------*/
		/*		DG file types		*/
		/*--------------------------------------*/

#define	DGT_UNKNOWN	 0		/*  unknown or disk file	*/
#define	DGT_TTI		 1
#define	DGT_TTO		 2
#define	DGT_LPT		 3
#define	DGT_TTI1	 4
#define	DGT_TTO1	 5
#define	DGT_LPT1	 6
#define	DGT_QTY		 7
#define	DGT_TAPE	 8		/* Supnik tape format */


/*	WARNING:	This is a lookup table plus a fixed-entry	*/
/*			indexed table - make sure you know exactly what	*/
/*			you are doing if it is modified!		*/
/*									*/
/*			Each type of DG device has an entry in "lower"	*/
/*			portion of table, and lower table area is	*/
/*			probably directly indexed by 'RDOS_dev_type'	*/
/*			variable by .GTATR/.STAT/.RSTAT code.		*/
/*			Remaining table area (after maximum DGT_QTY or	*/
/*			other highest entry/value) can be used for	*/
/*			special name testing.				*/

static struct dentry
	{
	char *		dname ;		/*  device name			*/
	int		dtype ;		/*  internal number		*/
	S_word		dattrib ;	/*  device UFT attributes	*/
	}    dtable[] =
		{
		/*  DON'T change values unless 'RDOS_console' gets	*/
		/*  changed also.					*/

		{	"~@~@~",	DGT_UNKNOWN,	ATRAN			} ,  /*  default disk file  */
		{	"$TTI",		DGT_TTI,		ATCHA | ATPER | ATWP	} ,
		{	"$TTO",		DGT_TTO,		ATCHA | ATPER | ATRP	} ,
		{	"$LPT",		DGT_LPT,		ATCHA | ATPER | ATRP	} ,
		{	"$TTI1",	DGT_TTI1,	ATCHA | ATPER | ATWP		} ,
		{	"$TTO1",	DGT_TTO1,	ATCHA | ATPER | ATRP		} ,
		{	"$LPT1",	DGT_LPT1,	ATCHA | ATPER | ATRP		} ,
		{	"~@~@~",	DGT_QTY,		ATCHA | ATPER		} ,

			/*  DOS-specific special files  */

		{	"CON",		DGT_TTO,		ATCHA | ATPER 		} ,
		{	"COM1",		DGT_TTO1,	ATCHA | ATPER		} ,
		{	"COM2",		DGT_TTO1,	ATCHA | ATPER		} ,
		{	"LPT1",		DGT_LPT,		ATCHA | ATPER | ATRP	} ,

			/*  UNIX-specific special files  */

		{	"/dev/tty",	DGT_TTO,		ATCHA | ATPER 		} ,
		{	"/dev/lp",	DGT_LPT,		ATCHA | ATPER | ATRP	} ,
		{	"/dev/lp0",	DGT_LPT,		ATCHA | ATPER | ATRP	} ,

		{	NULL,	0,		0			}
		} ;



	static char * vc_putstr( char * text )
		{
		printf( "%s", text ) ;
		return ( text ) ;
		}

	static char * init_error( char * fmt, char * text )
		{
		printf( fmt, text ) ;
		exit ( 255 ) ;
		return ( fmt ) ; // keep compiler happy
		}



//##	{
//##	/*  determine "endian"ness of our CPU, save in global 'little_endian'  */
//##
//##	union	{
//##        	S_word		i ;
//##		char 		c[ 2 ] ;
//##		}    end_test ;
//##
//##	end_test.i = 0x0102 ;			/* test endian-ness */
//##	if ( (end_test.c[0] == 0x02) && (end_test.c[1] == 0x01) )
//##		{
//##		little_endian = TRUE ;	/*  low-order byte stored first  */
//##		}
//##	else if ( (end_test.c[0] == 0x01) && (end_test.c[1] == 0x02) )
//##		{
//##		little_endian = FALSE ;	/*  high-order byte stored first  */
//##		}
//##	else
//##		{
//##		/*  What the *bleep* endian are we, over?  */
//##
//##		init_error( "CPU endian test results error", NULL ) ;
//##		}
//##	}



#ifdef	_WH_LITTLE_ENDIAN_
		/*--------------------------------------*/
		/*		byte swap defs...	*/
		/*--------------------------------------*/

#define	STR_TO_USER		str_to_user
#define	STR_FROM_USER		str_from_user
#define	MEM_TO_USER		mem_to_user
#define	MEM_FROM_USER		mem_from_user
#define	MEM_SET_USER		mem_set_user

#ifndef	DG_WORD
#define	DG_WORD( x )	(S_word)( (S_word)(((x)>>8)&0x00FF) | (S_word)(((x)<<8)&0xFF00) )
#endif


#else
		/*--------------------------------------*/
		/*	     non-byte swap defs...	*/
		/*--------------------------------------*/

#define	STR_TO_USER		str_to_user
#define	STR_FROM_USER		str_from_user
#define	MEM_TO_USER		mem_to_user
#define	MEM_FROM_USER		mem_from_user
#define	MEM_SET_USER		mem_set_user

#ifdef	_SOME_LATER_REV

#define	STR_TO_USER		strcpy
#define	STR_FROM_USER		strcpy
#define	MEM_TO_USER		memcpy
#define	MEM_FROM_USER		memcpy
#define	MEM_SET_USER		memset

#define	DG_WORD( x )		(S_word)(x)	/*  no byte swapping  */

#endif


#endif	/*  _WH_LITTLE_ENDIAN_  */




#define	DG_LITTLE_ENDIAN	(endian_test.c[0] == 0x02)

#undef	DG_WORD
#define	DG_WORD( x )		(DG_LITTLE_ENDIAN) \
					? (S_word)((S_word)(((x)>>8)&0x00FF) | (S_word)(((x)<<8)&0xFF00)) \
					: (S_word)(x)
	static union
		{
        	S_word	i ;
		char 	c[ 2 ] ;
		}    endian_test	= { 0x0102 } ;



#define	DG_TMP_BUFF	2048	/*  size of temp buffer  */



	/*==============================================================*/
	/*			     dg_swab				*/
	/*==============================================================*/

PUBLIC void dg_swab( char * from, char * to, int n )
	{
	/*--------------------------------------------------------------*/
	/*  Swap bytes if this is a little-endian machine...		*/
	/*  if odd byte count increment count so last byte gets swapped	*/
	/*  with whatever is in the buffer (unless count is -1!).	*/
	/*  This is different than standard 'swab' which ignores last	*/
	/*  byte on odd byte counts.					*/
	/*--------------------------------------------------------------*/

	if (DG_LITTLE_ENDIAN)
		{
		if (n != -1)
		    if ((n & 0x0001) != 0)
			{ n++ ; }
		swab( from, to, n ) ;
		}
	}


	/*==============================================================*/
	/*			   dg_read_words			*/
	/*==============================================================*/

PUBLIC int dg_read_words( int chan, void * ptr, unsigned n )
	{
	unsigned 	a ;

	/*--------------------------------------------------------------*/
	/*  Read bytes from low-level channel, swap bytes if little-	*/
	/*  endian system.						*/
	/*								*/
	/*  similar to low-level lib 'read' routine.			*/
	/*--------------------------------------------------------------*/

	a = read( chan, ptr, n ) ;
	if (DG_LITTLE_ENDIAN)	/*  (a bit'o'optimization - plus presume non-zero count)  */
		{ dg_swab(ptr,ptr,n) ; }
	return ( a ) ;
	}


	/*==============================================================*/
	/*			  dg_write_words			*/
	/*==============================================================*/

PUBLIC int dg_write_words( int chan, void * ptr, unsigned n )
	{
	char		tmp[ DG_TMP_BUFF ] ;

	/*--------------------------------------------------------------*/
	/*  Write words to low-level channel, swap bytes if little-	*/
	/*  endian system.						*/
	/*								*/
	/*  Note:	n = number of bytes to transfer			*/
	/*								*/
	/*  Do a bit of optimization by using a temporary buffer if	*/
	/*  size of data is small enough to fit in area; this		*/
	/*  eliminates re-swapping data bytes.				*/
	/*								*/
	/*  similar to low-level lib 'read' routine.			*/
	/*--------------------------------------------------------------*/

	if (DG_LITTLE_ENDIAN)
		{
		unsigned	a ;

		if (n <= sizeof(tmp))
			{
			dg_swab( ptr, &tmp[0], n ) ;
			a = write( chan, &tmp[0], n ) ;
			}
		else // (optimize this some day - how bout blocking writes?)
			{
			dg_swab( ptr, ptr, n ) ;
			a = write( chan, ptr, n ) ;
			dg_swab( ptr, ptr, n ) ;
			}
		return ( a ) ;
		}
	return ( write(chan,ptr,n) ) ;
	}



#include <sys/types.h>
#include <sys/timeb.h>

#ifdef	OLD_STUFF
#ifdef	_MSC_VER
#define	TIMEB	_timeb			/*  MS VC definition	*/
#else
#define	TIMEB	timeb			/*  all other defs	*/
#endif
#endif


	static char * RDOS_link_name( char * p )
		{
		int		a ;

		if ((a=strlen(p)) < (STRING_SIZE - 4))
			{
			// check for '.' suffix already (if no DG extension)
			// else append full '.lnk' suffix
			strcat( p, (p[(a-1)] != '.') ? ".lnk" : "lnk" ) ;
			}
		return ( p ) ;
		}


		/*--------------------------------------*/
		/*		Dir_entry		*/
		/*--------------------------------------*/

typedef struct
	{
	char *		dDG_dir ;		/*  DG dir name		*/
	char *		dLocal_dir ;		/*  native OS dir name	*/
	int		dFlags ;		/*  flags/attributes	*/
	void *		dLink ;			/*  next one in line	*/
	}    Dir_entry ;

static	Dir_entry *	dir_list	= NULL ;

#define	DIR_T_MDIR	0x0001		/*  Master directory (only 1)	*/
#define	DIR_T_PDIR	0x0002		/*  Primary directory (disks)	*/
#define	DIR_T_UDIR	0x0004		/*  user-INIT'ed directory	*/


			/*------------------------------*/
			/*	    dir_massage		*/
			/*------------------------------*/

		static char * dir_massage( char * dg_fname )
			{
			char *		p ;

			/*  remove any leading ':'-delimited directory	*/
			/*  names...					*/

			if (! (dg_fname) )
				{ }
			while ( (p=strchr(dg_fname,':')) )
				{ strdel( dg_fname, 0, (int)((p - dg_fname) + 1) ) ; }

			/*  truncate name at first '.' seen (i.e.	*/
			/*  remove any extension)			*/

			if ((p=strchr(dg_fname,'.')))
				{ *p = '\0' ; }
			/*
			if ( strlen(dg_fname) > 10 )
				{
			 *	return ( NULL ) ;
				}
			 */
			return ( dg_fname ) ;
			}	/*  end of 'dir_massage'  */


		/*----------------------------------------------*/
		/*		     dir_search			*/
		/*----------------------------------------------*/

	static char * dir_search( char * dg_fname )
		{
		register Dir_entry *	p ;

		/*------------------------------------------------------*/
		/*  Search for DG directory 'dg_fname' in our INIT'ed	*/
		/*  directory list.					*/
		/*							*/
		/*  enter:	dg_fname	char * to DG dir name	*/
		/*							*/
		/*  return:	char *		NULL if directory not	*/
		/*				already found, else	*/
		/*				char * to native OS name*/
		/*------------------------------------------------------*/

		dir_massage( dg_fname ) ;
		for ( p = dir_list ; (p) ; p = (Dir_entry *) p->dLink )
		    if ( stricmp(p->dDG_dir,dg_fname) == 0 )
			{ return ( p->dLocal_dir ) ; }
		return ( NULL ) ;
		}	/*  end of 'dir_search'  */


		/*----------------------------------------------*/
		/*		      dir_add			*/
		/*----------------------------------------------*/

	static char * dir_add( char * dg_fname, char * local_name )
		{
		register Dir_entry *	p ;

		dir_massage( dg_fname ) ;
		for ( p = dir_list ; (p) ; p = (Dir_entry *) p->dLink )
		    if (stricmp(p->dDG_dir,dg_fname) == 0)
			{ return ( NULL ) ; }
		p = malloc( sizeof(Dir_entry) ) ;
		if (p)
			{
			p->dDG_dir	= strdup( dg_fname ) ;
			p->dLocal_dir	= strdup( local_name ) ;
			p->dLink	= dir_list ;
			dir_list	= p ;
			}
		return ( NULL ) ;
		}	/*  end of 'dir_add'  */


		/*----------------------------------------------*/
		/*		     dir_remove			*/
		/*----------------------------------------------*/

	static char * dir_remove( char * dg_fname )
		{
		register Dir_entry *	p ;

		dir_massage( dg_fname ) ;
		for ( p = dir_list ; (p) ; p = (Dir_entry *) p->dLink )
		    if ( stricmp(p->dDG_dir,dg_fname) == 0 )
			{ return ( p->dLocal_dir ) ; }
		return ( NULL ) ;
		}	/*  end of 'dir_remove'  */


		/*----------------------------------------------*/
		/*		     dir_display		*/
		/*----------------------------------------------*/

	static void dir_display( FILE * fp )
		{
		register Dir_entry *	p ;

		if (! (fp))
			{ fp = stdout ; }
		for ( p = dir_list ; (p) ; p = (Dir_entry *) p->dLink )
			{ fprintf( fp, "%14s  %s \n", p->dDG_dir, p->dLocal_dir ) ; }
		}	/*  end of 'dir_display'  */


	/*==============================================================*/
	/*			  RDOS_displaystats			*/
	/*==============================================================*/

PUBLIC void RDOS_displaystats( void )
	{
	register int	a ;
	FILE *		fp ;
	String	stats_fname ;

#ifndef	ORIGINAL_CODE
	strcpy( stats_fname, "rdosstat.inf" ) ;
#endif
	fp = (stats_fname[0] == EOS)
        	? stderr
		: fopen( stats_fname, "w" ) ;
	if (fp != NULL)
		{
		fprintf( fp, "--- RDOS SCL calls ---\n\n" ) ;
		for ( a = 0 ; a < SCL_CALL_MAX ; a++ )
			{ fprintf( fp, "%10lu  .%-8s  [%3d <%03o>]\n", scl_call_stats[a], scl_call_names[a], a, a ) ; }

		fprintf( fp, "\n\n--- RDOS IO calls ---\n\n" ) ;
		for ( a = 0 ; a < IO_CALL_MAX ; a++ )
			{ fprintf( fp, "%10lu  .%-8s  [%3d <%03o>]\n", io_call_stats[a], io_call_names[a], a, a ) ; }

		fprintf( fp, "\n--- SVC calls ---\n" ) ;
		for ( a = 0 ; a < 15 /* oops, hard-coded! */ ; a++ )
		    if (svc_call_names[a] != NULL)
			{ fprintf( fp, "%10lu  %-8s\n", svc_call_stats[a], svc_call_names[a] ) ; }
		/*  sort the SCL array		*/
		/*  sort the IO_CALL array	*/
		/*  print out arrays again	*/

		fclose( fp ) ;
		}

	}	/*  end of 'RDOS_displaystats'  */



#define	DG_MODE_1	1
#define	DG_MODE_2	2
#define	DG_MODE_3	3



static	int	dg_mode	= DG_MODE_1 ;
static	int	dg_x	= 0 ;
static	int	dg_y	= 0 ;


		/*----------------------------------------------*/
		/*		  dg_goto_xy_local		*/
		/*----------------------------------------------*/

static int dg_goto_xy_local( int row, int col )
	{
	/*
	 *  goto row / col, zero-based
	 */
	fprintf( stdout, "\033[%d;%dH", (row+1), (col+1) ) ;
	fflush( stdout ) ;
	return ( 1 ) ;		/*  don't know what to return yet  */
	}	/*  end of 'dg_goto_xy_local'  */


		/*  (combine with TTO [TTI] driver someday?)  */

		/*----------------------------------------------*/
		/*		   dg_pchar_local		*/
		/*----------------------------------------------*/

static int dg_pchar_local( char kar )
	{
	register int		t ;
	register char *		p ;

	/*
	 *  Simple emulation of DG terminal for our console user.
	 *
	 *  Currently assume ANSI-style terminal, and therefore issues
	 *  ANSI terminal control codes in response to DG CRT codes.
	 *
	 *  Passed character is masked down to 7 bits before sending output
	 *  to 'stdout'.
	 *
	 *  supports:		<007>		bell
	 *			<010>		home
	 *			<011>		tab - ignored
	 *			<012>		new line
	 *			<013>		erase to end of line
	 *			<014>		clear screen (+ home + attrib reset)
	 *			<015>		carriage return
	 *			<020>		position cursor
	 *			<027>		cursor up
	 *			<030>		cursor right
	 *			<031>		cursor left
	 *			<032>		cursor down
	 *			<034>		dim on
	 *			<035>		dim off
	 *
	 *			All other codes below <040> are ignored.
	 *
	 *  limitations:	does NOT know current screen position, so
	 *			line 24/25 wrapping and scrolling cosmetic
	 *			problems may occur.
	 *
	 *  notes:		'fflush(stdout)' is done after output operation
	 *			to insure characters are sent out immediately -
	 *			this takes care of Watcom 32 console buffering
	 *			crock, plus that of some UNIX-type systems.
	 *			(the extra overhead is worth it)
	 *
	 *			Next version may just use our UNICRT system
	 *			for a complete, rich DG CRT emulation!
	 */

	t = -1 ;
	p = (char *) NULL ;
	switch ( dg_mode )
		{
	case DG_MODE_1:	/*  regular mode  */
			switch( (kar & 0177) )
				{
			case 000 :
			case 001 :	break ;

			case 002 :	/*  end reverse video (old rev)  */
					break ;

			case 003 :
			case 004 :
			case 005 :
			case 006 :	break ;

			case 007 :	/*  audible bell  */
					t = 7 ;
					break ;

			case 010 :	/*  home  */
					p = "\033[H" ;
					break ;			

			case 011 :	/*  (horizontal) tab  */
					/*  emulate in here?  */
					break ;

			case 012 :	/*  <LF>  */
					p = "\r\n" ;
					break ;

			case 013 :	/*  erase EOL  */
					p = "\033[K" ;
					break ;

			case 014 :	/*  <FF>  */
					p = "\033[0;1m\033[2J" ;
					break ;

			case 015 :	t = 015 ;
					break ;

			case 016 :	/*  start blink  */
					break ;

			case 017 :	/*  stop blink  */
					break ;

			case 020 :	/*  position cursor  */
					dg_mode = DG_MODE_2 ;	/*  get position  */
					break ;

			case 021 :	break ;

			case 022 :	/*  roll enable  */
			case 023 :	/*  roll disable  */
					break ;

			case 024 :	/*  underline on   */
					break ;

			case 025 :	/*  underline off  */
					break ;

			case 026 :	/*  reverse video on (old rev) */
					break ;

			case 027 :	/*  cursor up  */
					p = "\033[A" ;
					break ;

			case 030 :	/*  cursor right  */
					p = "\033[C" ;
					break ;

			case 031 :	/*  cursor left  */
					p = "\033[D" ;
					break ;

			case 032 :	/*  cursor down  */
					p = "\033[B" ;
					break ;

			case 033 :	break ;

			case 034 :	/*  dim on  */
					p = "\033[0m" ;
					break ;

			case 035 :	/*  dim off  */
					p = "\033[1m" ;
					break ;

			case 036 :	/*  special leadin character  */
			case 037 :	/*  read cursor cursor address */
					break ;
			default :
					if ( (kar & 0177) >= (int) ' ' )
						{
						t = (int) kar & 0177 ;
						}
				}

			/*  should we put 'p' string checking in here?  */
			break ;

	case DG_MODE_2:	/*  <x> cursor info now seen  */
			dg_x = kar ;
			dg_mode = DG_MODE_3 ;
			break ;

	case DG_MODE_3:	/*  full <x><y> position info seen  */
			dg_y = kar ;
			dg_goto_xy_local( (int)(unsigned) dg_y, (int)(unsigned) dg_x ) ;
			dg_mode = DG_MODE_1 ;
			break ;

	      default :
			printf( "internal invalid dg_pchar mode: %d \n", dg_mode ) ;
			exit( 1 ) ;
			}

		if (p != NULL)
			{
			fprintf( stdout, "%s", p ) ;
			fflush( stdout ) ;
			}
		if ( t != -1 )
			{
			/*  send character out  */

			fputc( t, stdout ) ;
			fflush( stdout ) ;
			}
		return ( (int) t ) ;	/*  character typed, perhaps  */
		}	/*  end of 'dg_pchar_local'  */



	static int tty_gchar( int fd )
		{
		t_stat		status ;

		do	{
			status = sim_poll_kbd();		/* then we must poll for a console interrupt */
			if (status >= SCPE_KFLAG)		/* if the result is not a character */
				return ( status & (~SCPE_KFLAG) ) ; /* then return the resulting status */
			}
		    while ( TRUE ) ;
		}

	static int tty_kready( int fd )
		{
		t_stat		status ;

		status = sim_poll_kbd();		/* then we must poll for a console interrupt */
		if (status >= SCPE_KFLAG)		/* if the result is not a character */
			return ( TRUE ) ; /* then return the resulting status */
		return ( FALSE ) ;
		}

	static int tto_pchar( FILE * fp, int c )
		{
		sim_putchar( c ) ;
		return ( c ) ;
		}


		/*----------------------------------------------*/
		/*		      dg_pchar			*/
		/*----------------------------------------------*/

PUBLIC int dg_pchar( char kar )
	{
	int	k ;

	/*------------------------------------------------------*/
	/*  use internal RDOS routine or DG emulator in TTY.C	*/
	/*  to output character to master console...		*/
	/*							*/
	/*  'RDOS_DG_tto' controls which to use (default TTY.C)	*/
	/*------------------------------------------------------*/

	if (RDOS_DG_tto)
		{ sim_putchar( kar ) ; }
	else
		{ k = dg_pchar_local(kar) ; }
	return (kar) ;

	return  ( (RDOS_DG_tto)	? tto_pchar( stdout, (char) kar )
				: dg_pchar_local(kar)
		) ;
	}


			/*------------------------------*/
			/*	    RDOS_putchar	*/
			/*------------------------------*/

	PRIVATE void RDOS_putchar( S_word kar )
		{
		if (! rdos_DGcrt)
			{ PCHAR( kar ) ; }
		else
			{ dg_pchar( (char) kar ) ; }
		}


		/*----------------------------------------------*/
		/*		   console_check		*/
		/*----------------------------------------------*/

	PRIVATE int console_check( void )
		{
		int		a ;

		/*  (clean up with PMEM refs rather than mem[] or
		 *   MOVE_TO_USER macros)
		 */
		a = -1 ;
		if (RDOS_gtcb)
		    if ((a=tty_kready(0)) > 0)
			{
			a -= 0x0100 ;	/*  remove 'valid char' indicator  */
			if (rdos_DGcrt)
				{
				if (a == 010 /* PC's backspace */)
					{ a = 0177 ;  /* DG <delete> */ }
				/*  make this a separate test?  */
				a = a & 0177 ;
				}

			if ((RDOS_gtcb & 0x8000) != 0)
				{
				S_word		uloc ;

				/*  .RDS of 1 byte - AC0 has address  */

				uloc = mem[ (S_word)(RDOS_gtcb & 0x7FFF) + TAC0 ] ;
				put_byte( uloc, (char) a ) ;
				}
			else
				{
				/*  Simple .GCHAR - return datum in AC0  */
			
				mem[ RDOS_gtcb + TAC0  ]  = (S_word) a ;
				}
			/*  unpend task  */

			mem[ (S_word)(RDOS_gtcb & 0x7FFF) + TPRST ] &= 0x7FFF ;
			RDOS_gtcb = 0 ;
			}
		return ( a ) ;
		}


		/*----------------------------------------------*/
		/*		   console_gchar		*/
		/*----------------------------------------------*/

	PRIVATE int console_gchar( Boolean rds )
		{
		int		a ;
		char		t ;

		/*
		if ( tty_kready(0) )
			{
			optimize this
			}
		else
		 */
		if (rdos_multitask)
			{
			if (RDOS_gtcb != 0)
				{ vc_error( "duplicate .GCHAR or .RDS system calls" ) ; }
			RDOS_gtcb = (S_word) (ctcb | ((rds)? 0x8000 : 0)) ;
			ctcb = 0 ;
			}
		else
			{
			a = tty_gchar( 0 ) ;
			if (rdos_DGcrt)
				{
				if (a == 010 /* PC's backspace */)
					{ a = 0177 ;  /* DG <delete> */ }
				a = a & 0177 ;
				}

			if (rds)
				{
				if (a >= 0)
					{
					AC1 = 1 ;
					t   = (char) (a & ((rdos_DGcrt)? 0x7F : 0xFF)) ;
					}
				MEM_TO_USER( AC0, &t, 1 ) ;
				}
			else
				{ AC0 = (S_word) (a & 0x00FF) ; }
			}
		return ( ctcb ) ;
		}	/*  end of 'console_gchar'  */

			/*------------------------------*/
			/*	    str_to_user		*/
			/*------------------------------*/

		char * str_to_user ( S_word dst, char * src )
			{
			register char *		s ;
			register S_word		d ;
			int			a ;

			for ( s = src, d = dst, a = 0 ; (put_byte(d,*s) != EOS) && (a < STRING_SIZE) ; a++, d++, s++ )
				;
			return ( src ) ;
			}


			/*------------------------------*/
			/*	    str_from_user	*/
			/*------------------------------*/

		char * str_from_user ( char * dst, S_word src )
			{
			register char *		d ;
			register S_word		s ;
			int			a ;

			for ( s = src, d = dst, a = 0 ; ((*d=get_byte(s)) != EOS) && (a < STRING_SIZE) ; a++, s++, d++ )
				;
			return ( dst ) ;
			}


			/*------------------------------*/
			/*	    mem_to_user		*/
			/*------------------------------*/

		PUBLIC char * mem_to_user ( S_word dst, char * src, S_word cnt )
			{
			register char *		s ;
			register S_word		d ;

			for ( s = src, d = dst ; (cnt--) != 0 ; put_byte( (d++), *(s++) ) )
				;
			return ( src ) ;
			}


			/*------------------------------*/
			/*	    mem_from_user	*/
			/*------------------------------*/

		PUBLIC char * mem_from_user ( char * dst, S_word src, S_word cnt )
			{
			register char *		d ;
			register S_word		s ;

			for ( s = src, d = dst ; (cnt--) != 0 ; *(d++) = get_byte( (s++) ) )
				;
			return ( dst ) ;
			}


			/*------------------------------*/
			/*	    mem_set_user	*/
			/*------------------------------*/

		PUBLIC char * mem_set_user ( S_word dst, S_word val, S_word cnt )
			{
			register S_word		d ;

			for ( d = dst ; (cnt--) != 0 ; put_byte( (++d), (char)val ) )
				;
			return (  ((char*)((char*)&mem[0])+(unsigned)dst) ) ;
			}



			/*------------------------------*/
			/*	 RDOS_str_to_user	*/
			/*------------------------------*/

	static char *  RDOS_str_to_user ( S_word wdest, char * text )
		{
		if ( ((wdest + (S_word)(strlen(text))) >> 1) > mem[USTNM] )
			{
			error_code = ERMPR ;
			return ( NULL ) ;
			}
		return ( STR_TO_USER(wdest,text) ) ;
		}



			/*------------------------------*/
			/*	 RDOS_str_from_user	*/
			/*------------------------------*/

	static char * RDOS_str_from_user ( char * dst, S_word wsrc )
		{
		/*------------------------------------------------------*/
		/*  copy text string from user memory area.		*/
		/*  Check for user memory overflow and set error_code	*/
		/*  if it occurs.					*/
		/*------------------------------------------------------*/

		if ( ((wsrc + 1) >> 1) > mem[USTNM] )
			{
			error_code = ERMPR ;
			return ( NULL ) ;
			}
		return ( STR_FROM_USER(dst,wsrc) ) ;
		}


			/*------------------------------*/
			/*	 RDOS_mem_to_user	*/
			/*------------------------------*/

	static char *  RDOS_mem_to_user ( S_word dest, char * text, S_word cnt )
		{
		if ( ((dest + cnt) >> 1) > mem[USTNM] )
			{
			error_code = ERMPR ;
			return ( NULL ) ;
			}
		return ( MEM_TO_USER(dest,text,cnt) ) ;
		}


			/*------------------------------*/
			/*	 RDOS_mem_from_user	*/
			/*------------------------------*/

	static char * RDOS_mem_from_user ( char * dst, S_word wsrc, S_word cnt )
		{
		if ( ((wsrc + cnt + 1) >> 1) > mem[USTNM] )
			{
			error_code = ERMPR ;
			return ( NULL ) ;
			}
		return ( MEM_FROM_USER(dst,wsrc,cnt) ) ;
		}


			/*------------------------------*/
			/*	   RDOS_set_mem		*/
			/*------------------------------*/

	static char *  RDOS_set_mem ( S_word wdest, S_word val, S_word cnt )
		{
		if (((wdest + cnt + 1) >> 1) > mem[USTNM])
			{
			error_code = ERMPR ;
			return ( NULL ) ;
			}
		return ( MEM_SET_USER(wdest,val,cnt) ) ;
		}


static	int	prefixMasterDir		= 0 ;

/*
	Directory translation pseudo-code:

	clear subdir count ;
	if ( RDOS directory specifiers exist )  // i.e. no '/' or '\' or initial '.' in name //
		{
		for ( each directory specifier )
			{
			if ( MDIR or Disk DIR )
				{
				delete all previous dirs ;
				insert MDIR (or Disk DIR) ;
				clear subdir count ;
				}
			else
				{
				if ( no .DR extension )  add ".DR" extension ;
				if ( first subdir )
					insert MDIR
				}
			increment subdir count ;
			}
		}


	Notes:	if string size overflow, return NULL;
		Master directory name matching is case insensitive;
		RDOS_mpath (and other path names) are assumed to not have a trailing '/' character;
		assumes hierarchical directory structure rather than RDOS DCB-oriented structure
 */

	static char * RDOS_xlate_filename( int dirName )
		{
		int		subdir_count ;
		char *		p ;
		char *		p1 ;
		char *		p2 ;
		int		a ;
		int		b ;
		int		t ;

		subdir_count = 0 ;
		a = strlen( rdos_mdir ) ;
		b = strlen( rdos_mpath ) ;
		if ( ! ((RDOS_fname[0] == '.') || (strchr(RDOS_fname,'/')) || (strchr(RDOS_fname,'\\'))  ) )
		    for ( p = RDOS_fname ; (p1 = (dirName)
							? ((p2=strchr(p,':')) ? p2 : ((strlen(p) == 0) ? NULL : (p + strlen(p))) )
							/* ((strlen(p) == 0) ? NULL : (p + strlen(p))) */
							: strchr(p,':') )
				 /* (p1=strchr(p,':')) */ ; )
			{
			/*  RDOS name has at least one more subdirectory specifier...
			 *  p  = current insertion point, start of [next] subdirectory substring
			 *      (initially start of RDOS_fname string)
			 *  p1 = ptr to trailing ':'
			 */	
			t = *p1 ;
			*p1 = '\0' ;				/*  isolate [next] subdirectory  */
			if ( ((strlen(p)) == a) && (stricmp(p,rdos_mdir) == 0) )
				{
				/*  master directory specified  */
				*p1 = t ;
				strdel( RDOS_fname, 0, ((p1-RDOS_fname)+1) ) ;	/*  delete all previous subdirs + MDIR + ':' chars  */
				/*  check for trailing '\' or '/' existance rather than assuming none  */
				strsinsrt( RDOS_fname, "/", 0 ) ;
				strsinsrt( RDOS_fname, rdos_mpath, 0 ) ;

				p = RDOS_fname + (b + 1) ;	/*  move past inserted text to next part of original name  */
				subdir_count = 0 ;
				}
			else
				{
				*p1 = t ;
				strdel( p1, 0, 1 ) ;		/*  remove ':'  */
				if ( ((p1 - p) < 2) || (((p1-p) >= 2) && (strnicmp((p1-3),".DR",3)!= 0)) )
				    if ( strnicmp((p1-3),".DR",3) != 0 )
					{
					strsinsrt(p1,".DR",0) ;
					p1 += 3 ;
					}
				strsinsrt( p1, "/", 0 ) ;
				p = p1 + 1 ;
				if ( subdir_count == 0 )
					{
					/*  check for trailing '\' or '/' existance rather than assuming none  */
					strsinsrt( RDOS_fname, "/", 0 ) ;
					strsinsrt( RDOS_fname, rdos_mpath, 0 ) ;
					p += (b + 1) ;		/*  move past inserted text to next part of original name  */
					}
				}
			++subdir_count ;
			}
		return ( RDOS_fname ) ;
		}	/*  end of 'RDOS_xlate_filename'  */


		/*----------------------------------------------*/
		/*		 RDOS_copy_filename		*/
		/*----------------------------------------------*/

	static char * RDOS_copy_filename( S_word bptr, int dirName )
		{
		register char *			p ;
		register char *			p1 ;
		register struct dentry *	t ;
		int				f_tipe ;
		int				s ;

		/*------------------------------------------------------*/
		/*  Copy user program file name from program area to	*/
		/*  internal global 'RDOS_fname' area.			*/
		/*							*/
		/*  enter:	bptr	user memory area DG-style byte	*/
		/*			pointer (!)			*/
		/*							*/
		/*  return:	char *	to internal static file name	*/
		/*			area (happens to be RDOS_fname),*/
		/*			NULL if bad user byte pointer	*/
		/*							*/
		/*		RDOS_dev_type	type of file found	*/
		/*		RDOS_dev_num	if QTY-type device	*/
		/*							*/
		/*  WARNING:	No string overflow currently done!	*/
		/*							*/
		/*  Notes:	The user string is converted in the	*/
		/*		following order:			*/
		/*							*/
		/*		1) copy string from user to temp area	*/
		/*		2) truncate string at <CR>, <LF>, <FF>,	*/
		/*		   ' ', or '\0' (<NULL>).		*/
		/*		3) remove any trailing '.' character(!)	*/
		/*		4) if (rdos_xfirst) set			*/
		/*		   perform logical translation of name	*/
		/*		   (so special name checks done on	*/
		/*		    translated names)			*/
		/*		5) find last ':' in filename, if any,	*/
		/*		   then search our special $xxx names;	*/
		/*		   if found in table, indicate original	*/
		/*		   file type				*/
		/*		6) fn_convert filename, including:	*/
		/*			- logtran			*/
		/*			- special {x} prefix		*/
		/*			- /dev/xxx checks		*/
		/*			- OS name testing		*/
		/*			- case conversion		*/
		/*		7) if /FILENAME=reldirectory set, then	*/
		/*		   prefix disk/unknown files with "./"	*/
		/*		   (not if x: prefix set, however)	*/
		/*------------------------------------------------------*/

		/*
		**  RDOS filenames may consist of 5 parts:
		**
		**  [<master_dir>:] [<sub_part>:] [<sub_dir>:] <filename> [.<ext>]
		**
		**  This gets translated to a UNIX-type system as:
		**
		**  ../ [<sub_part>:] [<sub_dir>:] <filename> [.<ext>]
		*/

		RDOS_dev_type = DGT_UNKNOWN ;	/*  assume a disk file or non-specific	*/
		RDOS_dev_num  = -1 ;		/*  no number yet			*/
		if (RDOS_str_from_user( RDOS_fname, bptr ) == NULL)
			{ return ( NULL ) ; }
		RDOS_fname[ (STRING_SIZE-1) ] = '\0' ;	/* (just in case unterminated string)  */
		if (TRACE_RDOS) { fprintf( rdos_trace_fp, " '%s' --> ", &RDOS_fname[0] ) ; }

		/*  truncate at first <CR>, <LF>, <FF>, <space> or <null> byte  */

		for ( p = &RDOS_fname[0] ; *p != '\0' ; p++ )
		    if (strchr("\012\014\015\040",*p) != (char *) NULL)
			{
			*p = '\0' ;
			break ;
			}
		/*
		** check if '.' is last character of file name - this means that
		** there is no RDOS filename extension but Windows and U*IX/Linux
		** will include it in the target file name.  This is especially bad/wrong
		** for RDOS LOAD/DUMP command handlers that get sloppy with file names!
		*/
		if ((s=strlen(RDOS_fname)) > 0)
		    if (RDOS_fname[s-1] == '.')
			{ RDOS_fname[s-1] = '\0' ; }

		/* now perform any logical name translation if/as requested */

		if (rdos_xfirst)
			{ log_tran( RDOS_fname, RDOS_fname ) ; 	}

		/*  find last ':' in the filename (assume RDOS convention)  */

		for ( p1 = NULL, p = RDOS_fname ; (p1=strchr(p,':')) != NULL ; p = p1 + 1 )
			{ }

		/*  see if special device name by checking device table  */

		if (p1 == (char *) NULL)
			{ p1 = &RDOS_fname[0] ; }

		/*  p and p1 points to actual filename following any directory specifier(s)  */

		for ( t = &dtable[0] ; t->dname != NULL ; t++ )
		    if (stricmp(t->dname,p1) == 0)
			{
			RDOS_dev_type = t->dtype ;
			break ;
			}

		/*  p has final name past directory or &RDOS_fname[0]	*/
		/*  pointer						*/

		/*
		dir_prefix = NULL ;
		if ( RDOS_lastdir )
		    if ( p != &RDOS_fname[0] )
			{
			for ( p1 = p ; p1 != &RDOS_fname[0] ; p1-- )
			    if ( *p1 == ':' )
				break ;
			if ( p1 != &RDOS_fname[0] )
				p1++ ;
			*p = EOS ;
			p1 = dir_search ( p1 ) ;
			if ( p1 != NULL )
				{
				}
			else
				{
				}
			strdel ( &RDOS_fname[0], 0, (int)(p1 - &RDOS_fname[0]) ) ;
			strinsrt( ) ;
			}
		 */

		f_tipe = FT_UNKNOWN ;
		//$$$ f_tipe = fn_convert( RDOS_fname, f_tipe ) ;

		/*  global 'RDOS_dev_type' should be set at this point	*/
		/*  to our final value					*/

		/*  one final look at the file name to see if special	*/
		/*  type of device if still unknown type of device	*/

		switch ( f_tipe )
			{
		case FT_PRINTER :	RDOS_dev_type = DGT_LPT ;
					break ;
		case FT_UNKNOWN :	/*  all others keep default value  */
		case FT_DISK :
		case FT_TTY :
		case FT_PIPE :
		default :		break ;
			}

		/*  if relative directory support wanted...		*/
		/*  prefix the current filename with a "./" string if:	*/
		/*							*/
		/*	file is a disk file				*/
		/*	first character in final name is alphabetic	*/
		/*	second character is not a ':'			*/
		/*	RDOS relative directory support wanted (!)	*/
		/*	a '/', ':' or '\\' is found in name		*/
/*$$$
		if ( RDOS_dev_type == DGT_UNKNOWN )
		  if ( isalpha(RDOS_fname[0]) )
		    if ( RDOS_fname[1] != ':' )
		      if ( rdos_reldir )
			if ( (strchr(RDOS_fname,'/') != NULL)
					||
			     (strchr(RDOS_fname,'\\') != NULL)
					||
			     (strchr(RDOS_fname,':') != NULL)
			    )
				{
				strsinsrt( RDOS_fname, "./", 0 ) ;
				}
$$$*/
		if (DGT_UNKNOWN == RDOS_dev_type)
			{ RDOS_xlate_filename(dirName) ; }
		if (TRACE_RDOS)
			{ fprintf( rdos_trace_fp, " '%s' <%d> ", &RDOS_fname[0], RDOS_dev_type ) ; }
		return ( &RDOS_fname[0] ) ;
		}	/*  end of 'RDOS_copy_filename'  */



		/*----------------------------------------------*/
		/*		 RDOS_chan_inuse		*/
		/*----------------------------------------------*/

	static Boolean RDOS_chan_inuse( int chan )
		{
		register Boolean		r ;
		register RDOS_chan_info *	p ;

		/*------------------------------------------------------*/
		/*  enter:	chan		RDOS channel #		*/
		/*							*/
		/*  return:	FALSE		channel not in use	*/
		/*		TRUE		channel in use		*/
		/*							*/
		/*		error_code	error code (if any)	*/
		/*		RDOS_os_chan	internal OS handle	*/
		/*		RDOS_os_mask	internal OS mask	*/
		/*		RDOS_os_fname	file name *		*/
		/*		RDOS_os_status	file type/status	*/
		/*		RDOS_dev_type	type of device		*/
		/*		RDOS_dev_num	QTY device number	*/
		/*------------------------------------------------------*/

		r		= FALSE ;
		RDOS_os_chan	= -1 ;
		RDOS_os_mask	=  0 ;
		RDOS_os_fname	= NULL ;
		RDOS_os_status  =  0 ;
		RDOS_dev_type   = DGT_UNKNOWN ;
		RDOS_dev_num	= -1 ;
		if (chan >= RDOS_CHAN_MAX)
			{ error_code = ERFNO ; r = TRUE ; }
		else if ((p=&RDOS_chans[RDOS_chan_base + chan])->status != CHN_UNUSED)
			{ error_code = ERFOP ; r = TRUE ; }
		else
			{
			RDOS_os_chan   = p->chan ;
			RDOS_os_mask   = p->inmask ;
			RDOS_os_fname  = p->name ;
			RDOS_os_status = p->status ;
			RDOS_dev_type  = p->kind ;
			RDOS_dev_num   = p->dev_num ;
			r              = TRUE ;
			}
		return ( r ) ;
		}

		
			/*--------------------------------------*/
			/*	       RDOS_chan_set		*/
			/*--------------------------------------*/

		PRIVATE int RDOS_chan_set( int chan, char * name, int handle, S_word mask, int devtype, int num )
			{
			if (chan >= RDOS_CHAN_MAX)
				{ error_code = ERFNO ; }
			else if (RDOS_chans[ RDOS_chan_base + chan].status != CHN_UNUSED)
				{ error_code = ERUFT ; }
			else
				{
				register RDOS_chan_info *	p ;

				p = &RDOS_chans[ RDOS_chan_base + chan ] ;
				p->status   = CHN_OPEN ;
				if (isatty(handle))
					{ p->status |= CHN_TTY ; }
				p->chan     = handle ;
				p->inmask   = mask ;
				p->last_char= 0 ;
				p->column   = 0 ;
				p->tcb      = 0 ;
				p->kind     = devtype ;
				p->dev_num  = devnum ;
				p->name     = strdup( name ) ;
				if (p->name == NULL)
					{
					error_code = ERFNO ;
					p->status  = CHN_UNUSED ;
					p->chan    = 0 ;
					p->inmask  = 0 ;
					}
				}
			return ( error_code ) ;
			}	/*  end of 'RDOS_chan_set'  */


			/*--------------------------------------*/
			/*	       RDOS_chan_get		*/
			/*--------------------------------------*/

		static int RDOS_chan_get( void )
			{
			register int		a ;

			for ( a = 0 ; a < RDOS_CHAN_MAX ; a++ )
			    if (RDOS_chans[ RDOS_chan_base + a ].status == CHN_UNUSED)
				{ return ( a ) ; }
			return ( -1 ) ;
			}


			/*--------------------------------------*/
			/*	       RDOS_chan_clr		*/
			/*--------------------------------------*/

		static int RDOS_chan_clr( int chan )
			{
			/*
			** Clear the specified RDOS channel entry
			**
			** Note:	This should be called BEFORE low-level
			**		system call clear is done
			*/

			if (chan >= RDOS_CHAN_MAX)
				{ error_code = ERFNO ; }
			else if (RDOS_chans[RDOS_chan_base+chan].status == CHN_UNUSED)
				{ error_code = ERFOP ; }
			else
				{
				register RDOS_chan_info *	p ;

				p = &RDOS_chans[ RDOS_chan_base + chan ] ;
				RDOS_os_chan = p->chan ;	//### wart!
				if (p->status & CHN_TTY)
					{
					/*  reset TTY to normal mode  */
#ifdef	ORIGINAL_CODE
					tty_reset( p->chan ) ;
#endif
					}
				if (p->name != NULL)
					{
					free( p->name ) ;
					p->name = NULL ;
					}
				p->status    = CHN_UNUSED ;
				p->chan      =  0 ;
				p->inmask    =  0 ;
				p->last_char =  0 ;
				p->kind      =  0 ;
				p->tcb       =  0 ;
				p->name      = NULL ;
				}
			return ( error_code ) ;
			}


			/*--------------------------------------*/
			/*	        RDOS_error		*/
			/*--------------------------------------*/

		static void RDOS_error( void )
			{
			/*----------------------------------------------*/
			/*  use 'errno' to convert to RDOS error code	*/
			/*----------------------------------------------*/

			static struct err_entry
				{
				short int	code ;	/*  UNIX[-like] code	*/
				short int	rcode ;	/*  RDOS code		*/
				}
				    err_tab [] =
					{
#ifdef	EPERM
					{	EPERM	,	ERCHA	} ,
#endif
#ifdef	ENOENT
					{	ENOENT	,	ERDLE	} ,
#endif
#ifdef	ESRCH
					{	ESRCH	,	ERTID	} ,
#endif
#ifdef	EINTR
					{	EINTR	,	ERINT	} ,
#endif
#ifdef	EIO
					{	EIO	,	ERBAD	} ,
#endif
#ifdef	ENXIO
					{	ENXIO	,	ERSEL	} ,
#endif
#ifdef	E2BIG
					{	E2BIG	,	ERNSE	} ,
#endif
#ifdef	ENOEXEC
					{	ENOEXEC	,	ERNSE	} ,
#endif
#ifdef	EBADF
					{	EBADF	,	ERDE1	},
#endif
#ifdef	EAGAIN
					{	EAGAIN	,	ERFIU	} ,
#endif
#ifdef	EACCES
					{	EACCES	,	ERFIU	} ,
#endif
#ifdef	EEXIST
					{	EEXIST	,	ERCRE	} ,
#endif
#ifdef	EBADF
					{	EBADF	,	ERUFT	} ,
#endif
#ifdef	EMFILE
					{	EMFILE	,	ERUFT	} ,
#endif
#ifdef	ENOSPC
					{	ENOSPC,		ERSPC	} ,
#endif
#ifdef	ENOMEM
					{	ENOMEM	,	ERMEM	} ,
#endif
#ifdef	ENOTEMPTY
					{	ENOTEMPTY,	ERFIU	},
#endif
					{	-1	,	-1	}
					} ;

#if	defined(_DOCUMENTATION_)

#define ECHILD          10
#define EFAULT          14
#define EBUSY           16
#define EXDEV           18
#define ENODEV          19
#define ENOTDIR         20
#define EISDIR          21
#define EINVAL          22
#define ENFILE          23
#define EMFILE          24
#define ENOTTY          25
#define EFBIG           27
#define ESPIPE          29
#define EROFS           30
#define EMLINK          31
#define EPIPE           32
#define EDOM            33
#define ERANGE          34
#define EDEADLK         36
#define ENAMETOOLONG    38
#define ENOLCK          39
#define ENOSYS          40
#define EILSEQ          42

/*
 * Support EDEADLOCK for compatibiity with older systems.
 */
#define EDEADLOCK       EDEADLK

#endif	/*  _DOCUMENTATION_  */

			register struct err_entry *	p ;

			error_code = ERICM ;
			for ( p = &err_tab[0] ; p->code != -1 ; p++ )
			    if ((short) p->code == (short) errno)
				{
				error_code = (int) p->rcode ;
				break ;
				}
			}	/*  end of 'RDOS_error'  */

/*
 *	anything to DG RDOS date conversion
 */

	static S_word RDOS_date( int month, int day, int year )
		{
		S_int		days_month [12] =  { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 } ;
		register int	a ;
		register int	total_days ;

		/*
		**  convert date specified to RDOS date word
		**
		**  enter:	month		number of month, 0 - 11
		**		day		day of the month, 1 - 31
		**		year		years since 1900 (may overflow century?)
		**				(must be >= 68)
		**
		**  return:	S_word		RDOS format date word,
		**				0 == bad input value.
		*/

		if ((month > 11) || (month < 0) || (day > 31) || (day < 1) || (year > 200) || (year < 68))
			{ return ( 0 ) ; }
		for ( a = year - 68, total_days = 0 ; a > 0 ; a-- )
			{ total_days += ( ((a % 4) == 0 ) ? 366 : 365 ) ; }
		/*  a now equals day within year  */

		if ((a % 4) == 0)
			{ days_month [1] = 29 ; }	/*  leap year  */
		if (day > days_month[month])
			{ return ( 0 ) ; }
		while ((--month) >= 0)
			{ total_days += days_month [ month ] ; }
		total_days += day ;
		return ( (S_word) total_days ) ;
		}


	static S_word RDOS_time( int hour, int min )
		{
		return ( (S_word) (((S_word) hour << 8) | (S_word) min ) ) ;
		}


		/*--------------------------------------*/
		/*	         RDOS_ufd		*/
		/*--------------------------------------*/

	static void RDOS_ufd( int chan, S_word ufdp, int use_cnt ) 
		{
		struct stat		buff ;
		struct UFT_entry	out ;
		register int		a ;
		time_t			tmp_t ;
		struct tm *		tmp_tm ;
		char *			p ;
		int			c ;
		int			link_entry ;
		String			link_name ;

		time_t			acc_time ;	// last accessed
		time_t			mod_time ;	// created or modified

		/*----------------------------------------------*/
		/*  handle the back end of the .STAT/.RSTAT	*/
		/*  and .CHSTS system call, giving the user 	*/
		/*  best effort of file information.		*/
                /*  (RDOS_stat and RDOS_chatr)			*/
		/*----------------------------------------------*/

		/*
		buff.st_mode & S_IFMT
			S_IFBLK
			S_IFCHR
			S_IFDIR
			S_IFIFO
			S_IFLNK
			S_IFREG
			S_IFSOCK
			else ???
		*/
		link_name[0] = '\0' ;
		link_entry   = 0 ;			/*  assume not special link entry file  */
		if ((S_word)(022) + ufdp > mem[USTNM])
			{
			error_code = ERMPR ;
			return ;
			}
		if (chan != -1)
			{
			RDOS_fname[0] = EOS ;
			if (RDOS_os_fname != NULL)
				{ strcpy( RDOS_fname, RDOS_os_fname ) ; }
			}
		p = NULL ;
		if (rdos_data_path)
			{ p = rdos_data_path ; }
		if (rdos_path)
			{ p = rdos_path ; }

			c = -1 ;
			p = fn_find( &RDOS_fname[0], NULL, p, FN_ACCESS_R, NULL) ;

		if (p == NULL)
		    if (rdos_link_mode == LINK_EMULATE)  /* if special ".lnk" file emulation... */
			{
			RDOS_link_name( RDOS_fname ) ;
			p = fn_find( &RDOS_fname[0], NULL, p, FN_ACCESS_R, NULL) ;
			if (p)
				{ link_entry = 1 ; }	/*  we found an emulated link entry  */
			}
		if (p == NULL)
			{
			RDOS_error() ;
			return ;
			}
		if (stat(p,&buff) != 0)
			{
			RDOS_error() ;
			return ;
			}
		if (link_entry)
			{ RDOS_fname[ (strlen(RDOS_fname) - 4) ] = '\0' ; }

		/*  Warning:
		**	Unix / MS Dos starts at Jan-1-70 but
		**	RDOS starts at Jan-1-68, so older
		**	DG dates are forced to Jan-1-70.
		**	This is a crock, but compatible across
		**	U*IX/MS-DOS/MS-Win systems.
		**
		**
		** Linux file times:
		**	atime	access		file read, not edited or extended
		**	mtime	modified	change to file contents (changed, deleted, extended)
		**	ctime	change		file metadata changed
		*/

		acc_time = buff.st_ctime ;	// last accessed
		if (acc_time < buff.st_mtime)
			acc_time = buff.st_mtime ;
		if (acc_time < buff.st_atime)
			acc_time = buff.st_atime ;

		mod_time = buff.st_ctime ;	// created or modified
		if (mod_time > buff.st_mtime)
			mod_time = buff.st_mtime ;

	//###	if (buff.st_ctime < 0)	{ buff.st_ctime = 0 ; }
	//###	if (buff.st_mtime < 0)	{ buff.st_mtime = 0 ; }
	//###	if (buff.st_atime < 0)	{ buff.st_atime = 0 ; }

		memset( (char *) &out, 0, sizeof( out ) ) ;

		/*  (could be simplified)  */
		for ( a = 0 ; a < 10 ; a++ )
                	{
			if ((RDOS_fname[a] == '.') || (RDOS_fname[a] == EOS))
				{ break ; }
			out.name[a] = RDOS_fname[a] ;
			}
		for ( ; (RDOS_fname[a] != EOS) && (RDOS_fname[a] != '.') ; a++ )
			;
		if (RDOS_fname[a] == '.')
			{
			out.ext[0] = RDOS_fname[++a] ;
			if (RDOS_fname[++a] != EOS)
				{ out.ext[1] = RDOS_fname[a] ; }
			}
		/*  calculate # blocks in file, but large files > 32MB need
		 *  block size > 512 bytes to fit # blocks in single 16-bit
		 *  word, so calculate "scaling factor" to use rather than
		 *  assume smaller file, eh?
		 */
		out.first      = DG_WORD( 1 ) ;

		for ( a = 512 ; ((buff.st_size / a) > 65535) ; a += a )
			;
		out.blocks     = DG_WORD( (S_word) (buff.st_size / a) ) ;
		out.last_bytes = DG_WORD( (S_word) (buff.st_size % a) ) ;
		out.UFD_wb     = DG_WORD( (a >> 1) ) ;

//%%%%%		out.blocks     = DG_WORD( (S_word) (buff.st_size / 512) ) ;
//%%%%%		out.last_bytes = DG_WORD( (S_word) (buff.st_size % 512) ) ;
//%%%%%		out.UFD_wb     = DG_WORD( (512 >> 1) ) ;

		if (rdos_link_mode == LINK_NATIVE)
			{
			// stat() versus lstat()
			}
		out.attrib  = (link_entry) ? ATLNK : 0 ;
	/**/
//%%%%%		out.attrib |= DG_WORD(ATRAN) ;
	/* */
//$$$BKR
		if (buff.st_mode & _S_IFDIR)
			{ out.attrib |= ATDIR ; }
	//###	out.attrib    = DG_WORD( out.attrib ) ;
		out.attrib    = DG_WORD( out.attrib ) ; //###
		out.use_count = DG_WORD( use_cnt )  ;  /*  set up fake use count  */

	//###	tmp_t = buff.st_atime ;
	//###	if (buff.st_mtime > tmp_t) { tmp_t = buff.st_mtime ; }
	//###	if (buff.st_ctime > tmp_t) { tmp_t = buff.st_ctime ; }
	//###	tmp_tm = gmtime( &tmp_t ) ;

		tmp_tm = gmtime( &acc_time ) ;
		out.date_accessed = RDOS_date( tmp_tm->tm_mon, tmp_tm->tm_mday, tmp_tm->tm_year ) ;
		out.date_accessed = DG_WORD( out.date_accessed ) ;

	//###	tmp_tm = gmtime( (UFTmodTime) ? &buff.st_mtime : &buff.st_ctime ) ;
		tmp_tm = gmtime( &mod_time ) ;
		if (tmp_tm == NULL)
			{
			/*  Win/32 and others may return bad mod time if not modified,
			**  so use create time in this case.  WARNING:  this is undocumented!
			*/
			tmp_tm = gmtime( &buff.st_ctime ) ;
			}
//###		if (rdos_date != -1)
//###			{
//###			tmp_tm->tm_mon	= (rdos_date >> 24) & 0x00FF ;
//###			tmp_tm->tm_mday	= (rdos_date >> 16) & 0x00FF ;
//###			tmp_tm->tm_year	= (rdos_date      ) & 0xFFFF ;
//###			}
		out.date_mod = RDOS_date( tmp_tm->tm_mon, tmp_tm->tm_mday, tmp_tm->tm_year ) ;
		out.date_mod = DG_WORD( out.date_mod ) ;
		out.time_mod = RDOS_time( tmp_tm->tm_hour, tmp_tm->tm_min ) ;
		out.time_mod = DG_WORD( out.time_mod ) ;

		/*  if extension is ".SV" then assume save file that is random and save  */

		if ((toupper(out.ext[0]) == 'S') && (toupper(out.ext[1]) == 'V'))
			{ out.attrib |= DG_WORD(ATSAV | ATRAN) ; }

		/*  if extension is ".DR" then assume extention that is random and dir  */

		if ((toupper(out.ext[0]) == 'D') && (toupper(out.ext[1]) == 'R'))
			{ out.attrib |= DG_WORD(ATDIR | ATRAN) ; }

		/*  any file with extension or that does not begin with '$' is considered ranDom  */

		if ((out.ext[0] != '\0') || (out.name[0] != '$'))
			{ out.attrib |= DG_WORD( ATRAN ) ; }
		if (link_entry)
			{
			/*  do any special ".lnk" file processing  */
			/*  This rev just indicates link to itself in master directory  */

			link_ufd( RDOS_fname, &out ) ;
			}
		MEM_TO_USER( (S_word) (ufdp + ufdp), (char*) &out, 36 ) ;
		}	/*  end of 'RDOS_ufd'  */

#if	defined( _DOCUMENTATION_ )

0-4	char	name [ 10 ] ;		/*  file name (null padded)	*/
 05	char	ext  [  2 ] ;		/*  extension			*/
 06	S_word	attrib ;		/*  file attributes		*/
 07	S_word	link ;			/*  link attributes		*/
010	S_word	blocks ;		/*  file size in blocks		*/
011	S_word	last_bytes ;		/*  bytes in last block		*/
012	S_word	first ;			/*  logical address of 1st blk	*/
013	S_word	date_accessed ;		/*  date last accessed		*/
014	S_word	date_mod ;		/*  date created or modified	*/
015	S_word	time_mod ;		/*  time created or modified	*/
016	S_word	UFD_1 ;			/*  internal stuff		*/
017	S_word	UFD_wb ;		/*  words/block for .STAT	*/
020	S_word	use_count ;		/*  file use count		*/
021	S_word	DCT_link ;		/*  DCT link (internal stuff)	*/

#endif	/*  _DOCUMENTATION_  */

		/*--------------------------------------*/
		/*	      RDOS_dev_ufd		*/
		/*--------------------------------------*/

	static void RDOS_dev_ufd( S_word ufdp )
		{
		struct UFT_entry	out ;
		register int		a ;

		/*----------------------------------------------*/
		/*  handle the back end of the .STAT/.RSTAT	*/
		/*  system call, giving user best effort of	*/
		/*  file information.				*/
		/*----------------------------------------------*/

		if ((S_word)(022) + ufdp > mem[USTNM])
			{
			error_code = ERMPR ;
			return ;
			}
		memset( (char *) &out, (int) 0, (int) sizeof( out ) ) ;
		for ( a = 0 ; a < 10 ; a++ )
			{
			if ((RDOS_fname[a] == '.') || (RDOS_fname[a] == EOS))
				{ break ; }
			out.name[a] = RDOS_fname[a] ;
			}
		for ( ; (RDOS_fname[a] != EOS) && (RDOS_fname[a] != '.') ; a++ )
			{
			}
		if (RDOS_fname[a] == '.')
			{
			out.ext[0] = RDOS_fname[++a] ;
			if (RDOS_fname[++a] != EOS)
				{ out.ext[1] = RDOS_fname[a] ; }
			}
		out.first = DG_WORD( (S_word) 1 ) ;
		if (RDOS_dev_type < 0)
			{ RDOS_dev_type = 0 ; }	/*  save table access  */
		out.attrib = DG_WORD( (S_word) dtable[ RDOS_dev_type ].dattrib ) ;

		/*  if extension is ".SV" then assume save file that is random and save  */

		if ((toupper(out.ext[0]) == 'S') && (toupper(out.ext[1]) == 'V'))
			{ out.attrib |= DG_WORD(ATSAV | ATRAN) ; }

		/*  if extension is ".DR" then assume extention that is random and dir  */

		if ((toupper(out.ext[0]) == 'D') && (toupper(out.ext[1]) == 'R'))
			{ out.attrib |= DG_WORD(ATDIR | ATRAN) ; }

		/*  any file with extension or that does not begin with '$' is considered ranDom  */

		if ((out.ext[0] != '\0') || (out.name[0] != '$'))
			{ out.attrib |= DG_WORD( ATRAN ) ; }

		MEM_TO_USER( (S_word) (ufdp + ufdp), (char*) &out, 36 ) ;
		}	/*  end of 'RDOS_dev_ufd'  */

		/*----------------------------------------------*/
		/*		  create_SYS_DR			*/
		/*----------------------------------------------*/

	static void create_SYS_DR( void )
		{
		int			chan ;
		int			a ;
		int			z ;
		String			fname ;
		struct stat		buff ;
		struct UFT_entry	out ;
		int			name_base ;
		int			name_ext ;
		int			linkAttr ;
		char			block [512] ;
		Boolean			more ;
		DIR_FILE *		dp ;

		/*------------------------------------------------------*/
		/*  create a new SYS.DR of our current directory making	*/
		/*  sure it is in the form of a question.		*/
		/*							*/
		/*  RDOS_fname should contain the name of the affected	*/
		/*  file (i.e. SYS.DR).					*/
		/*							*/
		/*  WARNINGS:	DG expects all names to be in upper	*/
		/*		case, so convert in here before SYS.DR	*/
		/*		entry is written;			*/
		/*		CLI wildcard matches only work on upper	*/
		/*		case names.				*/
		/*		This may cause funny things!		*/
		/*							*/
		/*  Notes:	Device names are not created in SYS.DR.	*/		
		/*------------------------------------------------------*/

		unlink( RDOS_fname ) ;			// delete any current SYS.DR
		if ( (chan=open(&RDOS_fname[0],OPEN_CRE_BIN)) < 0 )
			RETURN_ERROR( ERSDE )

		/*  add special devices to this directory  */

#ifdef	NOT_YET
		for ( a = 0 ; a < 64 ; a++ )
		   if ( IS_NOT_NULL_DEV( (dp=dev_table[a]) ) )
		    if ( (dp->flags & (DR_RDOS_READP | DR_RDOS_WRITEP)) != 0 )
			{
			/*  create device  */

			fname[0] = '$' ;
			strcpy( &fname[1], dp->name ) ;
			z = open( fname, O_CREAT, ((dp->flags & DR_RDOS_READP) != 0)? (_S_IREAD ) : (_S_IWRITE) ) ;
			close( z ) ;
			}
#endif
			/*  end of adding special devices - will be removed later  */

		dp = dir_open( NULL /* current default directory */) ;
		if ( ! (dp) )
			{ error_code = ERSDE ; }
		else
			{
			for ( more = TRUE ; (more) ; )
			    {
			memset( &block[0], 0, sizeof(block) ) ;
			for ( z = 0 ; z < 14 ; )
				{
				if ( ! (dir_read(dp,fname,(sizeof(fname)-1))) )
					{
					more = FALSE ;
					break ;
					}
				/*  'fname' should contain the next directory entry filename  */

				if ( fname[0] != '.' )
				     if ( stat(&fname[0],&buff) == 0 )
					{
					linkAttr = 0 ;
					if ( (a=strlen(fname)) > 3 )
					   if ( rdos_link_mode == LINK_EMULATE )  /* if special ".lnk" file emulation... */
					      if ( stricmp(&fname[a-4],".lnk") == 0 )
						{
						/*  special link entry (?)  */
						fname[(a-4)]	= '\0' ;
						buff.st_size	= 0 ;
						linkAttr = 1 ;
						}
					memset( &out, 0, sizeof( out ) ) ;
					strupr( fname ) ;
					for ( a = 0 ; a < 10 ; a++ )
					    if ( (fname[a] == '.') || (fname[a] == EOS) )
						{ break ; }
					    else
						{ out.name[a] = fname[a] ; }
					name_base = a ;
					for ( ; (fname[a] != EOS) && (fname[a] != '.') ; a++, name_base++ )
						{
						}
					name_ext = 0 ;
					if ( fname[a] == '.' )
						{
						name_ext++ ;
						out.ext[0] = fname[++a] ;
						if ( fname[++a] != EOS )
							{
							name_ext++ ;
							out.ext[1] = fname[a] ;
							if ( fname[a+1] != EOS )
								{ name_ext++ ; }
							}
						}
					if ( (name_base <= 10) && (name_ext <= 2) )
						{
						out.first	= 1 ;
						out.first	= DG_WORD( out.first ) ;
						out.blocks	= (S_word)(buff.st_size / 512) ;
						out.blocks	= DG_WORD( out.blocks ) ;
						out.last_bytes	= (S_word)(buff.st_size % 512) ;
						out.last_bytes	= DG_WORD( out.last_bytes ) ;
						out.UFD_wb	= 256 ;
						out.UFD_wb	= DG_WORD( out.UFD_wb ) ;
						out.attrib	= (linkAttr) ? ATLNK : ATRAN ;
						if ( buff.st_mode & _S_IFDIR )
							{ out.attrib |= ATDIR ; }
						if ( (buff.st_mode & S_IREAD) == 0 )
							{ out.attrib |= ATWP ; }
						if ( (buff.st_mode & S_IWRITE) == 0 )
							{ out.attrib |= ATRP ; 	}
						out.attrib = DG_WORD( out.attrib ) ;
						if ( linkAttr )
							{ link_ufd( fname, &out ) ; }
						memmove( &block[2 + (z * 36) ], (char*) &out, 36 ) ;
						block[1]++ ;
						z++ ;
						}
					}
				}
			if ( write( chan, &block[0], 512 ) != 512 )
				{
				more = FALSE ;
				error_code = ERSDE ;
				}
			    }
			dir_close( dp ) ;
			}
		close( chan ) ;
		}	/*  end of 'create_SYS_DR'  */


		/*----------------------------------------------*/
		/*		  create_MAP_DR			*/
		/*----------------------------------------------*/

	static void create_MAP_DR( void )
		{
		int			chan ;
		int			a, b ;
		int			c, d, z ;
		S_word			buffer [ 512 ] ;

		/*------------------------------------------------------*/
		/*  create a new MAP.DR in current directory, making	*/
		/*  sure it is in the form of a question.		*/
		/*							*/
		/*  RDOS_fname should contain the name of the affected	*/
		/*  file (i.e. MAP.DR).					*/
		/*							*/
		/*  Error ERSDE returned if bad open or write.		*/
		/*------------------------------------------------------*/
		/*
		create MAP.DR, deleting old if exists ;
		find disk space ;
		convert to words/bits ;
		write info to MAP.DR
		close MAP.DR
		*/
		unlink( RDOS_fname ) ;			// delete any current MAP.DR
		if ((chan=open(&RDOS_fname[0],OPEN_CRE_BIN)) < 0)
			RETURN_ERROR( ERSDE )

		/*  write only actual number of words	*/
		/*  required to support number of used	*/
		/*  and free blocks;			*/
		/*  subsequent .RDB of MAP.DR will still*/
		/*  be able to read blocks.		*/

		a = (map_used + 15) / 16 ;	/*  # words of 'used' blocks	*/
		b = (map_free + 15) / 16 ;	/*  # words of 'free' blocks	*/
		if ( a == 0 ) a = 1 ;		/*  minimum of 1 word, please	*/
		if ( b == 0 ) b = 1 ;		/*  ditto.			*/
		c = a + b ;			/*  total # words in MAP.DR	*/
		d = (c + 255) / 256 ;		/*  total # MAP.DR disk blocks	*/
		buffer[0] = 0xFFFF ;
		for ( z = 0 ; z < a ; ++z )
		    if (write(chan,&buffer[0],2) != 2)
			{
			error_code = ERSDE ;
			break ;
			}
		buffer[0] = 0x0000 ;
		for ( z = 0 ; z < b ; ++z )
		    if (write(chan,&buffer[0],2) != 2)
			{
			error_code = ERSDE ;
			break ;
			}
		close ( chan ) ;
		}	/*  end of 'create_MAP_DR'  */


		/*--------------------------------------*/
		/*	      RDOS_sys_file		*/
		/*--------------------------------------*/

	static int RDOS_sys_file( char * fname )
		{
		int		isSysFile ;

		/*------------------------------------------------------*/
		/*  Perform emulation of the magic RDOS SYS.DR or 	*/
		/*  MAP.DR system files if needed by some operation.	*/
		/*							*/
		/*  Called before an open operation is attempted by:	*/
		/*							*/
		/*	.OPEN, .TOPEN, .RSTAT, .STAT			*/
		/*							*/
		/*  Return:	0	if not SYS.DR or MAP.DR name,	*/
		/*		1	if     SYS.DR or MAP.DR name.	*/
		/*------------------------------------------------------*/

		// ignore any RDOS ...:[...:]... directory specifier prefix?
		isSysFile = 0 ;
		if (strlen(fname) == 6)
			{
			if (stricmp(fname,"SYS.DR") == 0)
				{
				create_SYS_DR() ;
				isSysFile = 1 ;
				}
			else if (stricmp(fname,"MAP.DR") == 0)
				{
				create_MAP_DR() ;
				isSysFile = 1 ;
				}
			}
		return ( isSysFile ) ;
		}



/*----------------------------------------------------------------------*/
/*			     RDOS directory handlers			*/
/*----------------------------------------------------------------------*/

/*
 *  Directory handling and emulation code  -  now with new but simplified
 *  capabilities.
 *
 *  Following directory services available and emulated:
 *
 *									.DR	last
 *		System Call	Description			     stripped?  name
 *		-----------	---------------------------------    ---------	----
 *		.INIT		make directory known to RDOS		both	 yes
 *		.RLSE		release directory			both	 yes
 *		.DIR		change default directory		both	 yes
 *		.GDIR		get current default directory name	 -	  -
 *		.MDIR		get master directory name		 -	  -
 *		.CDIR		create subdirectory			no	 yes
 *		.CPART		create subpartition			no	 yes
 *		.DELETE		delete file/subdirectory/subpartition
 *		.CREAT		different file creation options
 *
 *  Current implementation does NOT follow multiple prefix directories
 *  during accesses which means that DP0:JERK and DE0:JERK are considered
 *  the same directory.
 *
 *  Logtran can translate final subdirectory name through the call to 'fn_find'.
 *
 *  Create subpartition does NOT currently use block count.
 *
 *  "Releasing" a directory only checks for directory existance;
 *
 *  Releasing master directory currently releases all directories
 *  and shuts down the system;
 *
 *  Releasing a master disk directory does not release subordinate directories.
 *
 *  CLI uses exact filename/directory name user types, with or without a .DR extension.
 *
 *			DG
 *			filename	path
 *			------		-----
 *	dir_init	FALSE		rdos_dir_path
 *	dir_rlse	FALSE		rdos_dir_path
 *	dir_dir		FALSE		rdos_dir_path
 *	dir_cdir/_cpart	FALSE		NULL
 */

/*
	.INIT
	.DIR
	.RLS
	.CDIR
	.CPART
	.DELETE
	.GDIR
	.MDIR

.CDIR/.CPART	create subdirectory/subpartition;
		if not RDOS filename, pass name through unmodified
		  else strip name, test length, force .DR extension
		create subdirectory;

.DELETE		delete specified file;
		if EACCES then rmdir.  (.DR must be explicitly specified)

.INIT		if not RDOS filename, pass name through unmodified
		  else strip name, test length, force .DR extension
		test subdirectory existance

.RLSE		if master directory then pop up level
		 else if not RDOS filename, pass name through unmodified
			else strip name, test length, force .DR extension
			test subdirectory existance
			(not strictly DG compatible)

.DIR



New (?) simplified (??) system:
-------------------------------

	DG directory types:

		MDIR
		PDIRs (Primary Dir's not master device- i.e. disk devices DK0
		user INIT'ed DIRs


	.INIT	{
		if ( defined )
			{ ERROR - already INIT'ed }
		else if ( directory not accessible )
			{ ERROR - no such directory or access error }
		else
			{
			if ( current directory )
				{ make MDIR our pwd }
			get absolute directory name
			create DIR entry
			add to end of list
			}
		}


	.RLSE	{
		if ( ! defined )
			{ ERROR - not INIT'ed ; }
		else if ( MDIR )
			{ terminate system }
		else
			{
			unlink DIR entry
			free item (put on free list?)
			}
		}


	.DIR	{
		}


	.CREATE/.CRAND/.CONN/.TCREA/.TCRAND/.TCON <etc.>
		{
		}

	.DELETE	{
		if ( defined )
			{ ERROR - file (directory) in use }
		}

	.CPART	{
		// to do
		}

	.CDIR	{
		// to do
		}


 RDOS Directory Types
	- Master partition/directory
	- partition (user)
	- device (DP0, DK0) partition
	- SYS.DR
	- MAP.DR
	- user directory
 */

#if	defined(_WH_UNIX_)
#define	MKDIR_MODE	, 0777
#else
#define	MKDIR_MODE
#endif
		/*----------------------------------------------*/
		/*		 RDOS_dir_filename		*/
		/*----------------------------------------------*/

	static char * RDOS_dir_filename( S_word bptr, int dirName )
		{
		register char *			p ;
		register char *			p1 ;
		register struct dentry *	t ;
		int				f_tipe ;

		RDOS_dev_type = DGT_UNKNOWN ;	/*  assume a disk file or non-specific	*/
		RDOS_dev_num  = -1 ;		/*  no number yet			*/
		if (RDOS_str_from_user( &RDOS_fname[0], bptr ) == NULL)
			{ return ( NULL ) ; }
		RDOS_fname[ (STRING_SIZE-1) ] = '\0' ;	/* (just in case unterminated string)  */
		if (TRACE_RDOS) { fprintf( rdos_trace_fp, " '%s' --> ", &RDOS_fname[0] ) ; }

		/*  truncate at first <CR>, <LF>, <FF>, <space> or <null> byte  */

		for ( p = &RDOS_fname[0] ; *p != '\0' ; p++ )
		    if ( strchr("\012\014\015\040",*p) != (char *) NULL )
			{
			*p = '\0' ;
			break ;
			}
		/*
		 *  don't do logtran yet - see what the initial (intended)
		 *  file name is first...
		 */

		if (rdos_xfirst)
			{ log_tran( RDOS_fname, RDOS_fname ) ; 	}

		/*  find last ':' in the filename (assume RDOS convention)  */

		for ( p1 = NULL, p = RDOS_fname ; (p1=strchr(p,':')) != NULL ; p = p1 + 1 )
			{ }

		/*  see if special device name by checking device table  */

		if (p1 == (char *) NULL)
			{ p1 = &RDOS_fname[0] ; }

		/*  p and p1 points to actual filename following any directory specifier(s)  */

		for ( t = &dtable[0] ; t->dname != NULL ; t++ )
		    if (stricmp(t->dname,p1) == 0)
			{
			RDOS_dev_type = t->dtype ;
			break ;
			}

		/*  p has final name past directory or &RDOS_fname[0]	*/
		/*  pointer						*/

		/*
		dir_prefix = NULL ;
		if ( RDOS_lastdir )
		    if ( p != &RDOS_fname[0] )
			{
			for ( p1 = p ; p1 != &RDOS_fname[0] ; p1-- )
			    if ( *p1 == ':' )
				break ;
			if ( p1 != &RDOS_fname[0] )
				p1++ ;
			*p = EOS ;
			p1 = dir_search ( p1 ) ;
			if ( p1 != NULL )
				{
				}
			else
				{
				}
			strdel ( &RDOS_fname[0], 0, (int)(p1 - &RDOS_fname[0]) ) ;
			strinsrt( ) ;
			}
		 */

		f_tipe = FT_UNKNOWN ;
		//$$$ f_tipe = fn_convert( RDOS_fname, f_tipe ) ;

		/*  global 'RDOS_dev_type' should be set at this point	*/
		/*  to our final value					*/

		/*  one final look at the file name to see if special	*/
		/*  type of device if still unknown type of device	*/

		switch ( f_tipe )
			{
		case FT_PRINTER :	RDOS_dev_type = DGT_LPT ;	break ;
		case FT_UNKNOWN :	/*  all others keep default value  */
		case FT_DISK :
		case FT_TTY :
		case FT_PIPE :
		default :		break ;
			}

		/*  if relative directory support wanted...		*/
		/*  prefix the current filename with a "./" string if:	*/
		/*							*/
		/*	file is a disk file				*/
		/*	first character in final name is alphabetic	*/
		/*	second character is not a ':'			*/
		/*	RDOS relative directory support wanted (!)	*/
		/*	a '/', ':' or '\\' is found in name		*/
/*$$$
		if ( RDOS_dev_type == DGT_UNKNOWN )
		  if ( isalpha(RDOS_fname[0]) )
		    if ( RDOS_fname[1] != ':' )
		      if ( rdos_reldir )
			if ( (strchr(RDOS_fname,'/') != NULL)
					||
			     (strchr(RDOS_fname,'\\') != NULL)
					||
			     (strchr(RDOS_fname,':') != NULL)
			    )
				{
				strsinsrt( RDOS_fname, "./", 0 ) ;
				}
$$$*/
		if (DGT_UNKNOWN == RDOS_dev_type)
			{ RDOS_xlate_filename( dirName ) ; }
		if (TRACE_RDOS)
			{ fprintf( rdos_trace_fp, " '%s' <%d> ", &RDOS_fname[0], RDOS_dev_type ) ; }
		return ( &RDOS_fname[0] ) ;
		}	/*  end of 'RDOS_dir_filename'  */



		/*----------------------------------------------*/
		/*		      dir_find			*/
		/*----------------------------------------------*/

	static int dir_find( char * path )
		{
		String			tmp ;
		register int		a ;

		/*------------------------------------------------------*/
		/*  Find a user directory based on RDOS_fname and	*/
		/*  possible path.					*/
		/*							*/
		/*  enter:	path		char * to search path	*/
		/*				(or NULL)		*/
		/*		RDOS_fname	set to directory name	*/
		/*							*/
		/*  exit:	-1		directory found, name	*/
		/*				replaces RDOS_fname	*/
		/*		ERFNM		bad path/no path, no	*/
		/*				name updated		*/
		/*		ERDLE		directory not found, no	*/
		/*				name updated		*/
		/*							*/
		/*	Assumes directory name size is <= STRING_SIZE.	*/
		/*------------------------------------------------------*/

		if (path == NULL)
			{ path = "" ; }
		/*  make worst case sanity check  */

		if ((strlen(RDOS_fname) + strlen(path)) >= (STRING_SIZE-4) /* for .DR */)
			{ return ( ERFNM ) ; }	/*  string length error  */
		strcpy( tmp, path ) ;
		strcat( tmp, RDOS_fname ) ;

		/*
		 *  Try directory first with no suffix, then with ".DR"
		 *  suffix.
		 */

		a = access( tmp, F_OK ) ;
		if (a == -1)
			{
			RDOS_error() ;
			//$$$ return ( ERDLE ) ;	/*  file not found  */
			}
		strcpy( RDOS_fname, tmp ) ;
		return ( -1 ) ;				/*  file found, O Boy!	*/
		}	/*  end of 'dir_find'  */


		/*----------------------------------------------*/
		/*		      dir_strip			*/
		/*----------------------------------------------*/

	static char * dir_strip( char * dir )
		{
		register char *		p ;
		register int		a ;
		register char *		p1 ;
		char *			seps ;

		/*------------------------------------------------------*/
		/*  Strip specified DG directory name down to minimal	*/
		/*  component(s).					*/
		/*							*/
		/*	1)	strip any trailing ':' character	*/
		/*	2)	remove all leading directory names	*/
		/*		(as separated by ':' characters)	*/
		/*	3)	remove any trailing ".DR" suffix	*/
		/*							*/
		/*  enter:	dir	char * to DG name to process	*/
		/*		native	test for file name like A:	*/
		/*							*/
		/*  return:	char *	to original string passed to us	*/
		/*------------------------------------------------------*/

		seps = ":\\/" ;
		a = strlen( dir ) ;		/*  remove trailing ':'  */
		if (a > 1)
		    if (strchr(seps,dir[a-1]))
			{ dir[a-1] = EOS ; }

		/*  find and isolate the final ':'-separated directory	*/
		/*  name in the string.					*/

		for ( p = dir, p1 = NULL ; *p != EOS ; p++ )
		    if (strchr(seps,*p) != NULL)
			{ p1 = p ; }
		if (p1)
			{ strdel( dir, 0, (int) (p1 - dir) + 1 ) ; }
		a = strlen( dir ) ;		/*  remove trailing ".DR" suffix  */
		if (a > 3)
		    if (stricmp(&dir[a-3],".DR") == 0)
			{ dir[a-3] = EOS ; }
		return ( dir ) ;
		}


		/*----------------------------------------------*/
		/*		      dir_name			*/
		/*----------------------------------------------*/

	static int dir_name( Boolean searchDir, char * path )
		{
		/*------------------------------------------------------*/
		/*  Set up subdirectory or subpartition name and	*/
		/*  optionally determine if it exists.			*/
		/*							*/
		/*  enter:	searchDir	search for directory?	*/
		/*		path		char * to search path	*/
		/*				(or NULL or "")		*/
		/*							*/
		/*  return:	-1		directory found,	*/
		/*				name in	'RDOS_fname'	*/
		/*		ERFNM		bad path/no path, name	*/	
		/*				too long;		*/
		/*				no name updated		*/
		/*		ERDLE		directory not found, no	*/
		/*				name updated		*/
		/*							*/
		/*  notes:						*/
		/*							*/
		/*	'RDOS_fname' set to directory name if no error.	*/
		/*							*/
		/*	If directory name contains a  '.', '/', '\\' or	*/
		/*	"<alpha>:", then assume "native" dir name and	*/
		/*	don't do any translation (or case conversion).	*/
		/*------------------------------------------------------*/

		if (RDOS_copy_filename(AC0,1))
		   if (searchDir)
		      if (dir_find(path) != -1)
			{ RDOS_error() ; }
		if (TRACE_RDOS) { fprintf( rdos_trace_fp, "['%s'] ", &RDOS_fname[0] ) ; }
		return ( error_code ) ;
		}



		/*

typedef struct	{
		void *		dLink ;
		char *		dRDOSdir ;
		char *		dNativeDir ;
		}  Dir_entry ;


static Dir_entry *	dir_list	= NULL ;


	static int dir_entry( char * dName, int action )
		{
		clean our dName ;
		for ( each defined directory )
		    if match 
			{
			if ( add )
				{
				return ( already defined )
				}
			else if ( remove )
				{
				remove entry ;
					free name
					free entry (?)
					relink chain (last with next )
				}
			return ( found ) ;
			}
		if ( add )
			{
			add dName
				malloc entry
				strcat()
				link to beginning of chain
			return ( added ) ;
			}
		return ( not found ) ;
		}	/*  end of 'dir_define'  */


	/*--------------------------------------------------------------*/
	/*			      dir_init				*/
	/*--------------------------------------------------------------*/

static void dir_init( void )
	{
	/*--------------------------------------------------------------*/
	/*  This version simply check whether the directory specified	*/
	/*  exists (following our various rules and such).		*/
	/*--------------------------------------------------------------*/

	dir_name( TRUE, rdos_dir_path ) ;
	if (error_code == -1)
		{
		}
	}	/*  end of 'dir_init'  */


	/*--------------------------------------------------------------*/
	/*			      dir_rlse				*/
	/*--------------------------------------------------------------*/

static void dir_rlse( void )
	{
	/*--------------------------------------------------------------*/
	/*  This version does not check whether the directory specified	*/
	/*  exists because the dir could be released from any other	*/
	/*  directory.							*/
	/*								*/
	/*  Do not convert DG dir name to internal expanded or native	*/
	/*  name so test for master directory release can be done.	*/
	/*--------------------------------------------------------------*/

	if (RDOS_copy_filename(AC0,0))
		{
		if (error_code == -1)
			{
			}
		if (stricmp(RDOS_fname,"MT0") == 0)
			{
			}
		else if (stricmp(RDOS_fname,rdos_mdir) == 0)
			{ pop_and_stop() ; }	/*  release of master directory  */
		else
			{ dir_name( FALSE, rdos_dir_path ) ; }
		}
	}	/*  end of 'dir_rlse'  */


	/*--------------------------------------------------------------*/
	/*			      dir_dir				*/
	/*--------------------------------------------------------------*/

static void dir_dir( void )
	{
	dir_name( TRUE, rdos_dir_path ) ;
	if (error_code == -1)
		{
		if (stricmp(RDOS_fname,"MT0") == 0)
			{
			}
		else if (chdir(RDOS_fname) == -1)
			{ RDOS_error() ; }
		else
			{
			getcwd( cur_path, STRING_SIZE-1 ) ;
			strcpy( cur_dir,  cur_path ) ;
			dir_strip( cur_dir ) ;
			}
		}
	if (TRACE_RDOS) { fprintf( rdos_trace_fp, "'%s'] ", &RDOS_fname[0] ) ; }
	}	/*  end of 'dir_dir'  */



	static char * dir_native_to_DG( char * p )
		{
		char *		p1 ;

		/*------------------------------------------------------*/
		/*  create stripped "DG directory" name from current	*/
		/*  working directory name.				*/
		/*------------------------------------------------------*/

		/*  strip through leading ':' characters  */

		for ( ; (p1=strchr(p,':')) ; )
			{ strdel( p, 0, (int) (p1 - p) + 1 ) ; }

		/*  strip through leading '\' characters  */

		for ( ; (p1=strchr(p,'\\')) ; )
			{ strdel( p, 0, (int) (p1 - p) + 1 ) ; 	}

		/*  strip through leading '/' characters  */

		for ( ; (p1=strchr(p,'/')) ; )
			{ strdel( p, 0, (int) (p1 - p) + 1 ) ; }
		return ( p ) ;
	/*$$$
		could also be done like...

		char *		lastp ;
		char		c ;
		for ( p1 = p, lastp = NULL ; (c=*p1) ; ++p1 )
		    if ( (c == ':') || (c == '\\') || (c == '/') )
			{
			lastp = p1 ;
			}
		if ( p1 )
			{
			strdel( p, 0, (int) (lastp - p) + 1 ) ;
			}
	$$$*/
		}	/*  end of 'dir_native_to_DG'  */


	/*--------------------------------------------------------------*/
	/*			      dir_gdir				*/
	/*--------------------------------------------------------------*/

static void dir_gdir( Boolean master )
	{
	char *		p ;

	if (RDOS_set_mem(AC0,0,013))
		{
		p = rdos_mdir ;	/*  assume master directory wanted  */
		if (! master)
			{
			p = cur_dir ;	/*  nope - get current directory  */
			if (p)
			if (stricmp(cur_path,rdos_mpath) == 0)
				{ p = rdos_mdir ; }
			}
		dir_native_to_DG( p ) ;
		RDOS_str_to_user( AC0, p ) ;
		if (TRACE_RDOS)
			{ fprintf( rdos_trace_fp, " ['%s'] ", p ) ; }
		}
	}	/*  end of 'dir_gdir'  */


	/*--------------------------------------------------------------*/
	/*			      dir_cdir				*/
	/*--------------------------------------------------------------*/

static void dir_cdir( int blocks )
	{
	/*--------------------------------------------------------------*/
	/*  Create subdirectory or subpartition.			*/
	/*								*/
	/*  enter:	blocks		  -1 = create subdirectory	*/
	/*				>= 0 = create subpartition with	*/
	/*				       size specified (blocks)	*/
	/*				       size must be >= 060 per	*/
	/*				       RDOS documentation.	*/
	/*								*/
	/*  Note:	'error_code' assumed to be already set to -1.	*/
	/*								*/
	/*  A ".DR" extension will be automatically added in the name's	*/
	/*  case if this is an RDOS file name and one does not exist.	*/
	/*  Non-DG filenames will be passed through unmodified.		*/
	/*  ('.', '/', '\' and "<letter>:" formats)			*/
	/*--------------------------------------------------------------*/

	if ( (blocks >= 0) /* .CPART */ && (blocks < 060) /* invalid .CPART block count */ )
		{
		/*  RDOS error - partition size too small (< 060 blocks)  */
		error_code = ERD2S ;
		}
	else if ( dir_name(FALSE,NULL) < 0 /* != ERDLE */ )
		{
		if ( mkdir(RDOS_fname MKDIR_MODE) == -1 )
			{ RDOS_error() ; }
		}
	if (TRACE_RDOS)
		{ fprintf( rdos_trace_fp, " ['%s'] ", &RDOS_fname[0] ) ; }
	}	/*  end of 'dir_cdir'  */


	/*--------------------------------------------------------------*/
	/*			      dir_setup				*/
	/*--------------------------------------------------------------*/

static int dir_setup( void )
	{
	/*--------------------------------------------------------------*/
	/*
	**  Initialize the directory subsystem
	**
	**  return:	0		everything OK.
	**		1		no memory for directory table or
	**				initial master directory entry.
	**		2		master directory path not found
	**
	**	initialize dir subsystem variables with malloc'ed strings:
	**
	**	rdos_mdir		(malloc'ed string)
	**	rdos_mpath		(malloc'ed string)
	**
	**	cur_dir			(String array)
	**	cur_path		(String array)
	**
	**  Warning:	current directory -MUST- be less than STRING_SIZE
	**		in length or else memory overwrite could occur.
	**
	**		Master directory name is cleaned up with 'dir_strip'.
	**
	**		If no user-specified MDIR specified, use "DP0".
	**
	**		If no user-specified MPATH specified, use current
	**		default directory.
	**/
	/*--------------------------------------------------------------*/

	error_code = -1 ;

	if (rdos_mdir == NULL)
		{ rdos_mdir = strdup(DEF_MDIR) ; }	/*  default master directory 	*/
	if (rdos_mpath == NULL)
		{ rdos_mpath = getcwd( NULL, STRING_SIZE-1 ) ; }

	if (rdos_mdir == NULL)
		{ init_error( "error setting up the master directory name", NULL ) ; }
	if (strlen(rdos_mdir) > 13 )
		{ init_error( "master directory name too long: ", rdos_mdir ) ; }
	if (rdos_mpath == NULL)
		{ init_error( "error setting up the master directory path: ", NULL ) ; }
	if (strlen(rdos_mpath) >= STRING_SIZE)
		{ init_error( "master directory path too long: ", rdos_mpath ) ; }

	dir_strip( rdos_mdir ) ;
	strupr( rdos_mdir ) ;			/*  force DG name to upper case	*/

	if (! cur_dir[0])				/* update current directories */
		{ strcpy(cur_dir,rdos_mdir) ; }
	if (! cur_path[0])
		{ strcpy(cur_path,rdos_mpath) ; }
	if (error_code != -1)
		{ init_error( "error setting up working directory", NULL ) ; }
	return ( 0 ) ;
	}	/*  end of 'dir_setup'  */

		/*--------------------------------------*/
		/*		RDOS_clear		*/
		/*--------------------------------------*/

	static void RDOS_clear( void )
		{
		if ( RDOS_copy_filename(AC0,0) )
		    if ( access(RDOS_fname,0) == -1 )
			{ RDOS_error() ; }
		}



static int	days_month [12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 } ;


		/*----------------------------------------------*/
		/*		   calc_RDOS_date		*/
		/*----------------------------------------------*/

	static void calc_RDOS_date( int rdos_date, int * year, int * month, int * day )
		{
		int	a, b ;

		/*
		** enter:	rdos_date	date in internal RDOS format
		**
		** return:	year		year - 1968 (i.e. year 1969 would be year 1)
		**		month		month (0 - 11)
		**		day		day   (0 - 27/30)
		*/

		*year	= 0 ;
		a 	= rdos_date ;
		while (a >= 0)
			{
			b = ((a % 4) == 0) ? 366 : 365 ;
			a -= b ;
			(*year)++ ;
			}
		(*year)-- ;
		a = (a + b) & 0xFFFF ;
		(*year) += 1968 ;
		/*  (what about 100 years?)  */
		if ((a % 4) == 0)
			{ days_month[ 1 ] = 29 ; }
		*month = 1 ;
		while (a >= 0)
			{
			a -= days_month[ (*month)-1 ] ;
			(*month)++ ;
			}
		(*month)-- ;
		(*day) = ((a + days_month[ (*month)-1] ) + 1) & 0xFFFF ;
		}


		/*----------------------------------------------*/
		/*		    calc_RDOS_time		*/
		/*----------------------------------------------*/

	static void calc_RDOS_time( int RDOS_time, int * hour, int * min )
		{
		*hour = ((RDOS_time >> 8) & 0x00FF) ;
		*min  =  (RDOS_time       & 0x00FF) ;
		if ((*hour > 23) || (*min > 59))
			{
			printf( "\ninvalid time: %d:%d converted to 00:00 \n", *hour, *min) ;
			*hour = 0 ;
			*min  = 0 ;
			}
		}	/*  end of 'calc_RDOS_time'  */


		/*--------------------------------------*/
		/*	         RDOS_create		*/
		/*--------------------------------------*/

	static void RDOS_create( int blocks, int info )
		{
		int		a ;
		int		a_y, a_m, a_d ;
		int		c_y, c_m, c_d ;
		int		c_hr, c_mn ;
		time_t		clock ;
		struct tm *	stime ;

		/*------------------------------------------------------*/
		/*  Create a new [RDOS] file.				*/
		/*							*/
		/*  enter:	blocks		# of continuous blocks,	*/
		/*				or -1 if none;		*/
		/*		info		user area word pointer	*/
		/*				to 'transparent create'	*/
		/*				parameter block, or	*/
		/*				or -1 if none;		*/
		/*							*/
		/*		ERTIM	returned if .TCxxx post-create	*/
		/*			time set routine gets an error.	*/
		/*							*/
		/*  RDOS .TCRE/.TCRND/.TCCON parameter block:		*/
		/*							*/
		/*	AC2 -->	0) year/day last accessed		*/
		/*		1) year/day created			*/
		/*		2) <hour> + <minute> created		*/
		/*------------------------------------------------------*/

		a_y = a_m = a_d = c_y = c_m = c_d = c_hr = c_mn = -1 ;	/*  (set to impossible value)  */
		if (RDOS_copy_filename(AC0,0))
			{
			if (info >= 0)
				{
				char	cr_info[6] ;	/*  optional file creation date/time info  */
				int	ayd ;
				int	cyd ;
				int	chm ;

				/*  RDOS creation + access time specified  */

				RDOS_mem_from_user( &cr_info[0], (info + info    ), 1 ) ;
				RDOS_mem_from_user( &cr_info[1], (info + info + 1), 1 ) ;
				RDOS_mem_from_user( &cr_info[2], (info + info + 2), 1 ) ;
				RDOS_mem_from_user( &cr_info[3], (info + info + 3), 1 ) ;
				RDOS_mem_from_user( &cr_info[4], (info + info + 4), 1 ) ;
				RDOS_mem_from_user( &cr_info[5], (info + info + 5), 1 ) ;
				if (error_code == -1)
					{
					ayd = ((cr_info[0] & 0xFF) << 8) | (cr_info[1] & 0xFF) ;
					cyd = ((cr_info[2] & 0xFF) << 8) | (cr_info[3] & 0xFF) ;
					chm = ((cr_info[4] & 0xFF) << 8) | (cr_info[5] & 0xFF) ;

					calc_RDOS_date( ayd, &a_y, &a_m, &a_d ) ;
					calc_RDOS_date( cyd, &c_y, &c_m, &c_d ) ;
					calc_RDOS_time( chm, &c_hr, &c_mn ) ;
					}
				}
			else if (rdos_date != -1)
				{

                                a_d = c_d =  (rdos_date >> 24) & 0x00FF;
                                a_m = c_m =  (rdos_date >> 16) & 0x00FF ;
				a_y = c_y = ((rdos_date      ) & 0xFFFF) + 1968 ;
				/*    <day>   << 24	*/
				/*  + <month> << 16	*/
				/*  + <year> - 1968	*/
				clock = time( NULL ) ;
				stime = rdos_localtime ? localtime( &clock ) : gmtime( &clock ) ;
				c_hr  = stime->tm_hour ;
				c_mn  = stime->tm_min ;
				}
			if (error_code == -1)
				{
				if (RDOS_dev_type == DGT_UNKNOWN)
					{
					//$$$ RDOS_xlate_filename() ;
					if (access(RDOS_fname,0) == -1)
						{
						/*  file does NOT exist  */

						if ((a=open(RDOS_fname,OPEN_CRE_BIN)) < 0)
							{ RDOS_error() ; }
						else if (blocks > 0)
							{
							char	buff[ 512 ] ;

							/*  if contiguous file then	*/
							/*  write out number of blocks	*/
							/*  requested.			*/

							memset( (char *) &buff[0], (int) 0, (int) 512 ) ;
							while ( (blocks--) > 0 )
							    if (write(a,&buff[0],512) != 512)
								{
								errno = EREOF ;
								RDOS_error() ;
								break ;
								}
							if (lseek( a, 0L, SEEK_SET ) == -1L)
								{ RDOS_error() ; }
							}
						if (a >= 0)
							{ close ( a ) ; }
						if (a_m >= 0)
							{
							if (RDOS_setFileTime(RDOS_fname,c_y,c_m,c_d,c_hr,c_mn,a_y,a_m,a_d,createTimeUTC) < 0)
								{ error_code = ERTIM ; }
							}
						}
					else
						{
						/*  file DOES exist  */

						error_code = ERCRE ;
						}
					}
				}
			}  /*  end of file creation time option testing  */
		}	/*  end of 'RDOS_create'  */


		/*--------------------------------------*/
		/*		 RDOS_delete		*/
		/*--------------------------------------*/

	static void RDOS_delete( void )
		{
		if (RDOS_copy_filename(AC0,0))
		    if (unlink(RDOS_fname) == -1)
			{
			int	unlinkErrno ;

			unlinkErrno = errno ;
			if (errno != EACCES)
				{
				/*  not an access (subdirectory file) error  */
				RDOS_error() ;
				}
			else if (rmdir(RDOS_fname) == -1)
				{
				/*  error removing directory - does it have files in it?  */

				if (errno != ENOTEMPTY)
					{ errno = unlinkErrno ; }
				RDOS_error() ;
				}
			}
		}


		/*--------------------------------------*/
		/*		 RDOS_rename		*/
		/*--------------------------------------*/

	static void RDOS_rename( void )
		{
		String		temp ;

		if (RDOS_copy_filename(AC0,0))
			{
			strcpy( temp, RDOS_fname ) ;
			/*  what about link file handling?  */
			if (RDOS_copy_filename(AC1,0))
			    if (rename(temp,RDOS_fname))
				{ RDOS_error() ; }
			}
		}


/*
RDOS Link resolution file handling quirks:

1) ':' separator character
2) extension stripped from any directory specifier
3) only first two 'names' are used, any others are truncated
4) file/dir names truncated to 10 characters;
5) only name has extension (any directory has suffix dropped)

i.e.  link JJ BLING1.3:FIB3:BB   ---> BLING1:FIB3

6) single name with trailing ":' is illegal file name:

i.e.  link JJ  BLING:

7) leading ':' is illegal

i.e.  link JJ :BLING


 */
	static char * clean_link( char * p )
		{
		char *		p1 ;
		char *		p2 ;

		if ( p )
			{
			if ( (p1=strchr(p,':')) )
				{
				if ( (p2=strchr(p,'.')) )
					{ strdel( p, 0, (p1-p2)+1 ) ; }
				if ( (p2=strchr(p1,':')) )
					{
					}
				}
			if ( p2 )
				{ *p2 = '\0' ; }
			}
		return ( p ) ;
		}



			/*--------------------------------------*/
			/*		  link_read		*/
			/*--------------------------------------*/

		static int link_read( char * fname, char * link_name )
			{
			int		c ;
			int		chan ;
			String		tmpname ;

			strcpy( tmpname, fname ) ;
			if ( (c=strlen(&tmpname[0])) > 3 )
			    if ( stricmp(&tmpname[c-3],".lnk") != 0 )
				{
				strcat( tmpname, ".lnk" ) ;
				}
			if ( (chan=open(tmpname,OPEN_CRE_BIN)) < 0 )
				{
				RDOS_error() ;
				return ( -1 ) ;
				}
			*link_name = '\0' ;
			c = read( chan, link_name, (STRING_SIZE-2) ) ;
			if ( c > 0 )
				{
				*(link_name + c) = '\0' ;
				}
			close ( chan ) ;
			return ( 0 ) ;
			}	/*  end of 'link_read'  */


			/*--------------------------------------*/
			/*		link_create		*/
			/*--------------------------------------*/

		static int link_create( char * fname, char * link_name )
			{
			int		c ;
			int		chan ;

			String		tmpname ;

			strcpy( tmpname, fname ) ;
			if ( (c=strlen(tmpname)) > 3 )
			    if ( stricmp(&tmpname[c-4],".lnk") != 0 )
				{
				strcat( tmpname, ".lnk" ) ;
				}
			if ( (chan=open(tmpname,OPEN_CRE_BIN)) < 0 )
				{
				RDOS_error() ;
				return ( -1 ) ;
				}
			c = strlen( link_name ) ;
			if ( c )
			    if ( write(chan,link_name,c) != c )
				{
				errno = EREOF ;
				RDOS_error() ;
				}
			close ( chan ) ;
			return ( 0 ) ;
			}	/*  end of 'link_create'  */


			/*--------------------------------------*/
			/*		  link_ufd		*/
			/*--------------------------------------*/

		static int link_ufd( char * fname, struct UFT_entry * uftp )
			{
			String		link_file ;
			char *		dptr ;
			char *		rptr ;
			int		remain ;
			char *		fptr ;
			char		t ;

			/*----------------------------------------------*/
			/*  Copy link resolution file information to	*/
			/*  UFD.					*/
			/*						*/
			/*  returns only the last directory in full	*/
			/*  name to the UFT's directory name area;	*/
			/*----------------------------------------------*/


			uftp->link	= 0 ;
			uftp->blocks	= 0 ;
			uftp->last_bytes= 0 ;
			uftp->first	= 0 ;
			uftp->date_accessed = 0 ;
			uftp->date_mod	= 0 ;
			uftp->time_mod	= 0 ;
			uftp->UFD_1	= 0 ;
			uftp->UFD_wb	= 0 ;
			uftp->use_count	= 0 ;
			uftp->DCT_link	= 0 ;

			if ( link_read(fname,link_file) >= 0 )
				{
				fptr = link_file ;
				if ( (rptr=strrchr(link_file,':')) )
					{
					remain = 10 ;
					for ( dptr = (char *) &uftp->link ; fptr != rptr ; )
						{
						if ( (t=*(fptr++)) == ':' )
							{
							uftp->link	= 0 ;
							uftp->blocks	= 0 ;
							uftp->last_bytes= 0 ;
							uftp->first	= 0 ;
							uftp->date_accessed = 0 ;
							remain		= 10 ;
							dptr		= (char *) &uftp->link ;
							}
						else if ( (remain--) > 0 )
							{
							*(dptr++) = t ;
							}
						}
					++fptr ;
					}

				/*  'fptr' should be set to first char past ':' or start of file name  */

				remain = 10 ;
				for ( dptr = (char *) &uftp->date_mod ; (t=*(fptr++)) ; )
					{
					if ( t == '.' )
						{
						remain = 2 ;
						dptr= (char *) &uftp->DCT_link ;
						}
					else if ( (remain--) > 0 )
						{
						*(dptr++) = t ;
						}
					}
				}
			return ( -1 ) ;
			}	/*  end of 'link_ufd'  */

	/*

	AC0	byte pointer to link entry name
	AC1	if AC1 == 0 then
			link name and resolution name are the same,
			resultion file resides in the parent partition
			(what if the file has directory specifier?)
		else if resolution name contains ':, '\' or '/' then
			use unmodified resolution name (already has directory specifier)
		else 
			prefix resolution name with "@:" indicating located in primary partition

	This is good approximation of DG's link handling, but not perfect due to directory
	handling differences.
	*/
		/*--------------------------------------*/
		/*		 RDOS_link		*/
		/*--------------------------------------*/

	static void RDOS_link( void )
		{
		String		link_name ;

		/*------------------------------------------------------*/
		/*  Create a link entry for the specified file.		*/
		/*							*/
		/*	AC0		byte pointer to link entry name	*/
		/*	AC1		0 if link and resolution file	*/
		/*			have same name, and if the	*/
		/*			resolution file is in the parent*/
		/*			partition;			*/
		/*			Byte pointer to the name string	*/
		/*			if link entry has an alias name	*/
		/*			or is not in the parent dir.	*/
		/*------------------------------------------------------*/

		if (RDOS_copy_filename(AC0,0))
			{
			link_name[0] = '\0' ;
			if (AC1)
				{
				if (! (RDOS_str_from_user(link_name,(AC1 & 0xFFFF))))
					{
					RDOS_error() ;
					return ;
					}
				}
			else
				{
				strcpy( link_name, RDOS_fname ) ;
				strsinsrt( link_name, "@:", 0 ) ;
				}
			switch ( rdos_link_mode )
				{
			case LINK_IGNORE :
				break ;

			case LINK_ILLEGAL :
				error_code = rdos_link_code ;
				break ;

			case LINK_NATIVE :
				/*  Windows:  */
			//	error_code = ERICM ;
				/*  Linux will use native commands  */
				if (symlink( link_name, RDOS_fname ) != 0)
					{ error_code = rdos_link_code ; }
				break ;

			case LINK_EMULATE :
				RDOS_link_name( RDOS_fname ) ;		/*  verify ".lnk" suffix exists	*/
				link_create( RDOS_fname, link_name ) ;	/*  create link file + contents	*/
				break ;

			default :
				error_code = ERICM ;
				break ;
				}
			}
		}	/*  end of 'RDOS_link'  */


		/*--------------------------------------*/
		/*		 RDOS_unlink		*/
		/*--------------------------------------*/

	static void RDOS_unlink( void )
		{
		/*------------------------------------------------------*/
		/*  Delete the link entry for the specified file.	*/
		/*------------------------------------------------------*/

		if ( RDOS_copy_filename(AC0,0) )
			{
			switch ( rdos_link_mode )
				{
			case LINK_IGNORE :
				break ;

			case LINK_ILLEGAL :
				error_code = rdos_link_code ;
				break ;

			case LINK_NATIVE :
				if (unlink(RDOS_fname))
					{ RDOS_error() ; }
			//###	error_code = ERICM ;
				break ;

			case LINK_EMULATE :
				RDOS_link_name( RDOS_fname ) ;
				if ( unlink(RDOS_fname) == -1 )
					{ RDOS_error() ; }
				break ;

			default :
				error_code = ERICM ;
				break ;
				}
			}
		}



		/*--------------------------------------*/
		/*		 RDOS_chlat		*/
		/*--------------------------------------*/

	static void RDOS_chlat( void )
		{
		VALIDATE_CHAN_OPEN( RDOS_chan )
		if (RDOS_os_chan < 2)
			{
			}
		else
			{
			switch ( rdos_link_mode )
				{
			case LINK_IGNORE :
				break ;

			case LINK_ILLEGAL :
				error_code = rdos_link_code ;
				break ;

			case LINK_NATIVE :
                               break ;

			case LINK_EMULATE :
				break ;

			default :
				error_code = ERICM ;
				break ;
				}
			}
		}


		/*----------------------------------------------*/
		/*		     RDOS_mount			*/
		/*----------------------------------------------*/

	static void RDOS_mount( char * first_path, char * second_path )
		{
		int		c ;
		int		a ;

		/*------------------------------------------------------*/
		/*  Next rev we should add open mode (i.e. read, write,	*/
		/*  read/write, exclusive, etc.)			*/
		/*							*/
		/*  Check for pending QTY:XX and QTY:64 open requesting	*/
		/*  tasks.						*/
		/*							*/
		/*  Next rev should add LINK entry resolution handling.	*/
		/*							*/
                /*  Use 'first_path' if defined/appropriate, then check	*/
		/*  'second_path' argument.				*/
		/*------------------------------------------------------*/

		if ( RDOS_copy_filename(AC0,0) )
			{
			c = RDOS_dev_type ;
			a = RDOS_dev_num ;
			if (RDOS_chan_inuse(RDOS_chan))
				{
				if (error_code == -1)
                        		{ error_code = ERUFT ; }
				}
			else
				{
				RDOS_sys_file( RDOS_fname ) ;
				error_code = -1 ;

				/*  assume chans 0 and 1 are consoles!!!!!  */

				RDOS_dev_type = c ;
				RDOS_dev_num  = a ;
				c = -1 ;

				/*  console input/output channels are re-used  */

				if (RDOS_dev_type == DGT_TTI)
					{ c = 0 ; }		/*  stdin  */
				else if (RDOS_dev_type == DGT_TTO)
					{ c = 1 ; }		/*  stdout  */
				else
					{
					char *		p ;

					p = NULL ;
					if (first_path != NULL)
						{
						if (first_path[0] != EOS)
							{ p = first_path ; }
						else if (second_path != NULL)
							{
							if (second_path[0] != EOS)
								{ p = second_path ; }
							}
						}
					else if ( second_path != NULL )
						{
						if ( second_path[0] != EOS )
							{ p = second_path ; }
						}
					c = -1 ;
					p = fn_find( &RDOS_fname[0], NULL, p, FN_OPEN_RW, &c) ;
					if ( ((p == NULL) && (c != -1))
							  ||
					     ((p != NULL) && (c == -1))
					   )
						{
						vc_error( "RDOS_open fn_find error, p != c" ) ;
						}
					}
				if ( c == -1 )
					{
					/*
					 * c = open( &RDOS_fname[0], OPEN_IO_BIN ) ;
					 */
					}
				if ( rdos_trace_fp != NULL )
					{
					fprintf( rdos_trace_fp, " [%d,%d] ", c, errno ) ;
					}
				if ( c == -1 )
					{
					/*  if directory, strip .DR?	*/
					c = access( &RDOS_fname[0], 0 ) ;
					}
				if ( c == -1 )
					{
					RDOS_error() ;
					}
				else
					{
					if (c > 2)
						{
#ifdef	ORIGINAL_CODE
						tty_raw( c ) ;
#endif
						}
					RDOS_chan_set( RDOS_chan, RDOS_fname, c, AC1, RDOS_dev_type, RDOS_dev_num ) ;
					RDOS_os_chan = c ;	/*  for possible .APPEND use  */
					}
				}
			}
		}	/*  end of 'RDOS_mount'  */


		/*----------------------------------------------*/
		/*		      RDOS_open			*/
		/*----------------------------------------------*/

	static void RDOS_open( char * first_path, char * second_path )
		{
		int		c ;
		int		a ;
		int		inhibitPath ;
		int		link_count ;

		/*------------------------------------------------------*/
		/*  General open RDOS user file.			*/
		/*							*/
		/*  Next rev we should add open mode (i.e. read, write,	*/
		/*  read/write, exclusive, etc.)			*/
		/*							*/
		/*  Check for pending QTY:XX and QTY:64 open requesting	*/
		/*  tasks.						*/
		/*							*/
		/*  Next rev should add LINK entry resolution handling.	*/
		/*							*/
                /*  Use 'first_path' if defined/appropriate, then check	*/
		/*  'second_path' argument.				*/
		/*  Inhibit path search on open if SYS.DR or MAP.DR.	*/
		/*------------------------------------------------------*/

		link_count  = 0 ;
		inhibitPath = 0 ;

		if (RDOS_copy_filename(AC0,0))
			{
			c = RDOS_dev_type ;		// save these values
			a = RDOS_dev_num ;

			VALIDATE_CHAN_CLOSED( RDOS_chan )

	//###		RDOS_CHECK_CHAN_NOT_INUSE
	//###		if (error_code == -1)
				{
				inhibitPath = RDOS_sys_file( &RDOS_fname[0] ) ;
				error_code = -1 ;

				/*  assume chans 0 and 1 are consoles!!!!!  */

				RDOS_dev_type = c ;
				RDOS_dev_num  = a ;
				c             = -1 ;

				/*  console input/output channels are re-used  */

				if (RDOS_dev_type == DGT_TTI)
					{ c = 0 ; }	/*  stdin  */
				else if (RDOS_dev_type == DGT_TTO)
					{ c = 1 ; }	/*  stdout  */
				else
					{
					char *		p ;
					char *		p1 ;

					p = NULL ;
					if (first_path)
						{
						if (first_path[0])
							{ p = first_path ; }
						else if (second_path)
							{
							if (second_path[0])
								{ p = second_path ; }
							}
						}
					else if (second_path)
						{
						if (second_path[0])
							{ p = second_path ; }
						}
				link_again:
					if ((link_count++) > 10)
						RETURN_ERROR( ERLDE )	/*  "Link Depth Exceeded" error (hardcoded to 10 in RDOS)  */
									/*  EXIT routine <sorry 'bout this dangling exit>  */

					/* if RDOS filename already has native path specifier, then do NOT
					 * use directory list; assume absolute directory/file name given
					 */
					if ((RDOS_fname[0] == '.') || (strchr(RDOS_fname,'/')) || (strchr(RDOS_fname,'\\')))
						{ p = NULL ; }
					c = -1 ;
					p1 = fn_find( RDOS_fname, NULL, ((inhibitPath) ? NULL : p), FN_OPEN_RW, &c) ;
					if ( ((p1 == NULL) && (c != -1))
							  ||
					     ((p1 != NULL) && (c == -1))
					   )
						{ vc_error( "RDOS_open fn_find error, p1 != c" ) ; }
					if (c == -1)
					    if (LINK_EMULATE == rdos_link_mode)
						{
						String		linkFile ;

						strcpy( linkFile, RDOS_fname ) ;
						RDOS_link_name( linkFile ) ;
						p1 = fn_find( linkFile, NULL, ((inhibitPath) ? NULL : p), FN_OPEN_RW, &c) ;
						if ( ((p1 == NULL) && (c != -1))
								  ||
						     ((p1 != NULL) && (c == -1))
						   )
							{
							vc_error( "RDOS_open fn_find error, p1 != c" ) ;
							}
						if (c >= 0)
							{
							a = read( c, linkFile, sizeof(linkFile)-2 ) ;
							if (a > 0)
								{ linkFile[ a ] = '\0' ; }
							close ( c ) ;
							strcpy( RDOS_fname, linkFile ) ;
							RDOS_xlate_filename( 0 ) ;
							goto link_again ;	/*  uh-oh!  */
							}
						}
					}
				if (c == -1)
					{ c = open( RDOS_fname, OPEN_IO_BIN ) ; }
				if (c == -1)
					{
					/*  if directory, strip .DR?	*/
					/* (c == 0 if okay,  c == -1 if error) */
					// if this is a directory and this is Windows, then
					c = access(RDOS_fname, F_OK) ;
					if ((c == 0) && ((a=strlen(RDOS_fname)) > 3))
					    if (strnicmp(&RDOS_fname[a-3],".DR",3) == 0)
							{
							// c = open(RDOS_fname, _O_BINARY | _O_RDONLY ) ;
							// no can do.  use fake channel 0 that will not be
							// close()ed by other code

							c = 0 ;
							}
					}
				if (TRACE_RDOS) { fprintf( rdos_trace_fp, " [%d,%d] ", c, errno ) ; }
				if (c < 0)
					{
					RDOS_error() ;
					}
				else
					{
					if (c > 2)
						{
#ifdef	ORIGINAL_CODE
						tty_raw( c ) ;
#endif
						}
				//###	RDOS_chan_set( int chan, char * name, int handle, S_word mask, int devtype, int num )

					RDOS_chan_set( RDOS_chan, RDOS_fname, c, AC1, RDOS_dev_type, RDOS_dev_num ) ;
					RDOS_os_chan = c ;	/*  for possible .APPEND use  */
					}
				}
			}
		}	/*  end of 'RDOS_open'  */


		/*--------------------------------------*/
		/*		 RDOS_topen		*/
		/*--------------------------------------*/

	static void RDOS_topen( void )
		{
		int		c ;

		/*
		 *  Open RDOS tape file for direct I/O
		 *
		 *  Change file names "MT0:xx" to "MT0_xx" so that opens
		 *  may be done on the file as transparently as
		 *  possible.
		 */

		if ( RDOS_copy_filename(AC0,0) )
			{
			RDOS_CHECK_CHAN_NOT_INUSE
			RDOS_sys_file( &RDOS_fname[0] ) ;
			error_code = -1 ;

			/*  assume chans 0 and 1 are consoles!!!!!  */

			if ( strnicmp(RDOS_fname,"MT0:",4) != 0 )
				{
				error_code = ERFNM ;
				}
			else
				{
				RDOS_fname[3] = '_' ;
				c = open( &RDOS_fname[0], OPEN_IO_BIN ) ;
				if ( c == -1 )
					{
					printf("\r\n.MTOPD failed: %s \r\n",RDOS_fname) ;
					RDOS_error() ;
					}
				else
					{
					RDOS_chan_set( RDOS_chan, RDOS_fname, c, AC1, RDOS_dev_type, RDOS_dev_num ) ;
					}
				}
			}
		}	/*  end of 'RDOS_topen'  */


		/*--------------------------------------*/
		/*		 RDOS_appnd		*/
		/*--------------------------------------*/

	PRIVATE void RDOS_appnd( void )
		{
		/*  (maybe combine to RDOS_open as option to append?)  */

		RDOS_open( rdos_data_path, rdos_path ) ;
		if (error_code == -1)
			{
			/*  assumes 'RDOS_open' sets 'RDOS_os_chan'  */

			if (RDOS_os_chan == -1)
				{ error_code = ERFNO ; }	/*  let user know!  */
			else if (lseek(RDOS_os_chan,0,SEEK_END) == -1L)
				{ error_code = -1 ; }	/*  eat error - may be device  */
			}
		}


		/*--------------------------------------*/
		/*		 RDOS_close		*/
		/*--------------------------------------*/

	static void RDOS_close( void )
		{
		VALIDATE_CHAN_OPEN( RDOS_chan )

		/*
		**  Notes:	RDOS_chan_clr called BEFORE low-level
		**		operating system close is done so
		**		any unusual modes may be cleared up.
		**
		**		We assume that RDOS_os_chan retains
		**		OS-level file channel after RDOS_chan_clr
		**		procedure call.
		*/

		RDOS_chan_clr( RDOS_chan ) ;
		if (RDOS_os_chan >= 2)
			{ close( RDOS_os_chan ) ; }
		}


		/*--------------------------------------*/
		/*		 RDOS_reset		*/
		/*--------------------------------------*/

	static void RDOS_reset( void )
		{
		register int		a ;

		for ( a = 0 ; a < RDOS_CHAN_MAX ; a++ )
		    if (RDOS_chans[RDOS_chan_base+a].status != CHN_UNUSED)
			{
			RDOS_chan    = a ;
			RDOS_os_chan = RDOS_chans[RDOS_chan_base+a].chan ;
			if (TRACE_RDOS) fprintf(rdos_trace_fp,"        closing: %2d  /  %2d \r\n", RDOS_chan, RDOS_os_chan ) ;
			RDOS_close() ;
			}
		error_code = -1 ;
		}



		/*--------------------------------------*/
		/*	  RDOS_xblk - .RDB/.WRB		*/
		/*--------------------------------------*/

	static void RDOS_xblk( int wrb )
		{
		unsigned	w ;
		unsigned	k ;
		unsigned	a ;

		// wrb != 0 if writing
		//     == 0 if reading

		VALIDATE_WORD_ADDRESS( AC0, (AC2 & 0xFF00) )
		VALIDATE_CHAN_OPEN( RDOS_chan )
		if (RDOS_os_chan < 2)
			RETURN_ERROR( ERICD )
		if ((AC2 & 0xFF00) != 0)
			{
			/* channel is in use,
			** not console in or console out,
			** no memory over-read/-write,
			** and at least one block to transfer...
			**
			** k = file [byte] position to start transfer
			** w = word count of transfer, then byte count
			*/
			k = (unsigned)(AC1 & 0xFFFF) ;		
			k = k * 512 ;			// (256 words = 512 bytes)
			w = (unsigned)(AC2 & 0xFF00) ;	// word count,
			w = w + w ;			// then byte count

			if (lseek(RDOS_os_chan,k, SEEK_SET) == -1L)
				{ RDOS_error() ; return ; }
			if (wrb)
				{	/* .WRB  */
				if ((a=dg_write_words(RDOS_os_chan,(char*)&mem[AC0],w)) != w)
					{
					if (a < 0)
						a = 0 ;
					error_code = (((ERSPC) & 0x00FF) | (((a + 511) >> 1) & 0xFF00)) ;
					}
				}
			else
				{	/* .RDB  */
				if ((a=(unsigned)dg_read_words(RDOS_os_chan,(char*)&mem[AC0],w)) != w)
					{
					/*  EOF only if insufficient full blocks read; partial block
					 *  is considered not EOF regardless of # bytes in block
					 *  seen with .RDS command.
					 */
					if (a < 0)
						a = 0 ;
					a = (a + 511) & 0xFE00 ;
					if (a != w)
						{ error_code = (((EREOF) & 0x00FF) | ((a >> 1) & 0xFF00)) ; }
					}
				}
			}
		}	/*  end of 'RDOS_xblk'  */



		/*--------------------------------------*/
		/*	  RDOS_xrec - .RDR/.WRR		*/
		/*--------------------------------------*/

	static void RDOS_xrec( int wrr )
		{
		unsigned	k ;

		// wrr != 0 if writing
		//     == 0 if reading

		VALIDATE_BYTE_ADDRESS( AC0, 64 )
		VALIDATE_CHAN_OPEN( RDOS_chan )
		if (RDOS_os_chan < 2)
			RETURN_ERROR( ERICD )
		k = (unsigned)(AC1 & 0xFFFF) ;		
		k = k * 128 ;				// (64 words = 128 bytes)
		if (lseek(RDOS_os_chan,k, SEEK_SET) == -1L)
			{ RDOS_error() ; return ; }
		k = (wrr)
			? dg_write_words( RDOS_os_chan, (char*)&mem[AC0], 128)
			: dg_read_words ( RDOS_os_chan, (char*)&mem[AC0], 128) ;
		if (k != 128)
			{ error_code = (wrr) ? ERSPC : EREOF ; }
		}



			/*----------------------*/
			/*   RDOS_trace_data	*/
			/*----------------------*/

		static void RDOS_trace_data( S_word bdsp, S_word bcnt, int lineTerm )
		     	{
			S_word		b ;
			unsigned char	c ;

			fprintf( rdos_trace_fp, "\n%d: ", (AC1 & 0xFFFF) ) ;
			for ( b = 0 ; b < bcnt ; b++ )
				{
				c = get_byte( (bdsp + b) ) ;
				fprintf( rdos_trace_fp, (isprint((c & 0xFF))) ? "%c" : "<%03o>", (c & 0xFF) ) ;
				if (lineTerm)
				    if (((c &= 0177) == 015) || (c == 014) || (c == 0))
					{ break ; }
				}
			fprintf( rdos_trace_fp, "\n" ) ;
			}




/*

	Notes for refactored disk file WRL processing

	WARNING:	Prior to RDOS 7.20 (1982) RDOS masked WRL characters transferred
			to user buffer to 7-bits, after that 8-bit character "support"
			was added to RDOS and all transfers were 8-bits.  <gak!>

	NOTE:		Old[er] RDOS versions returned ERLLI error if line too long
			and did NOT write any data, and did NOT update AC1 with
			byte count.

			DG/RDOS will return ERLLI but will write the max line length data
			and update AC1.

	NULL, FF, CR

RDOS disk file WRL

	DG special characters:

		<NULL>	EOL
		<FF>	EOL
		<CR>	EOL

		Note:	<LF> is -NOT- ignored
			8-bit characters transferred

	DG error conditions:

		OS EOF EREOF
		line length exceeded
		invalid destination address
		buffer size < rdos_wrlMax (max line length)


	WH character options:

		<TAB>	tab character expansion


	WH control options:

	Max line length		133. (DG: 133.  , WH: sizeof(buff) [currently 1024]))
	data mask:		0377 (DG: 8-bits, WH: 8-bits)
	swap <CR> and <LF>	

*/

		/*--------------------------------------*/
		/*		 RDOS_wrl		*/
		/*--------------------------------------*/

	static void RDOS_wrl( void )
		{
		char			buff[ 1024 ] ;		// Note arbitrary max line length
		S_word			src ;
		char *			dst ;
		RDOS_chan_info *	p ;
		char			t ;
		int			a ;
		int			b ;

		VALIDATE_BYTE_ADDRESS( AC0, rdos_wrlMax )
		VALIDATE_CHAN_OPEN( RDOS_chan )
		if (sizeof(buff) < rdos_wrlMax)
			{
			// buffer size error: return error ERLLI and set AC1 to 0
			error_code = ERLLI ;
			AC1	   = 0 ;
			return ;
			}
		p = &RDOS_chans[ RDOS_chan_base + RDOS_chan ] ;

		src = AC0 ;
		dst = buff ;
		for ( a = 0 ; a <= rdos_wrlMax ; )
			{
			t	= get_byte(AC0 + (a++)) ;
			*dst++	= (char) (t & rdos_wrlMask) ;
			t      &= 0177 ;		// mask to 7 bits for tests
			if ((t == 011 /* tab */) && (RDOS_os_chan < 2))
				{
				if (rdos_wrlTabs)
					{
					--dst ;		// back up over the <TAB>
					do
					    { *(dst++) = ' ' ; }
					while (((++(p->column)) & 0x07) != 0) ;
					}
				}
			else if ((t == 015) || (t == 014))
				{
				/*  reset column counter and terminate .WRL */
				p->column = 0 ;
				break ;
				}
			else if (t == 0)
				{ break ; }
			else
				{
				p->column++ ;
				}
			}
		b = dst - buff ;

		// a = total bytes read from user area
		// b = total bytes to write (including any tab expansion)
		// t = last user byte read

		// (could have option to not transfer if size > max_line_size to match
		//  older RDOS function)

		if ((a > rdos_wrlMax) && (error_code == -1))
			{ error_code = ERLLI ; }

		if (RDOS_os_chan < 2)
			{
			if (t /* last byte read from previous loop */ == 015)
				{ *(dst-1) = '\n' ; /* modern system interpretation: make it a <LF> also */ }
			/*
			** if ( tto_trc != NULL )
			** 	{ for ( b = 0 ; b <= a ; tto_trace( (int) buff[ (b++) ] ) ) ; }
			*/
			if (rdos_DGcrt)
				{
				/*  DG CRT emulation wanted  */
				for ( a = 0 ; a < b ; dg_pchar( buff[ (a++) ] ) ) ;
				}
			else
				{
				/*  general/unknown assumed file or terminal  */
				if ((a=write(1,buff,b)) != b)
					{
					// (?compensate for any tab expansion?)
					error_code = ERLLI ;
					}
				}
			fflush( stdout ) ;	/*  insure data is displayed now  */
			}
		else
			{ /*  general purpose file write  */
			if ((a=write(RDOS_os_chan,buff,b)) != b)
					{
					// (?compensate for any tab expansion?)
					error_code = EREOF ;
					}
			}
		AC1 = a ;
		if (TRACE_RDOS)
			{ RDOS_trace_data( AC0, AC1, TRUE ) ; }
		}	/*  end of 'RDOS_wrl'  */


/*
**	Win 10 returns <ESC>[OP ... type character string for function keys,
**	<ESC>[A..D for cursor keys,
*/
		/*----------------------------------------------*/	
		/*  Q & D for testing COMM port handling	*/
		/*----------------------------------------------*/	

	static char * rdl_fgets( char * buff, int max, FILE * fp )
		{
		int		a ;
		int		c ;

		if (! rdos_rdl_echo)
			{
			char *	p ;

sim_ttcmd() ;
			buff[0] = '\0' ;
			fgets(buff,max,fp) ;
sim_ttrun() ;
			// check for control characters and special conditions???
			p = strchr(buff,'\012') ;
			if (p == NULL)
				{
				p  = buff ;
				*p = '\0' ;
				}
			else if ((p = strchr(buff,'\012')) != NULL)
				{
				if (rdos_lf2cr)
					{ *p = '\015' ; }
				}
			else if ((p = strchr(buff,'\015')) != NULL)
				{
				if (rdos_cr2lf)
					{ *p = '\012' ; }
				}
			else if ((p = strchr(buff,'\014')) != NULL)
				{
				*p = '\000' ;
				}
			else if ((p = strchr(buff,'\032')) != NULL)
				{
				error_code = EREOF ;
				*p = '\000' ;
				}
			*(p+1) = '\000' ;
			return ( buff ) ;
			}

		/*  emulate RDOS console input  */

		buff[0] = '\0' ;
sim_ttrun() ;
		for ( a = 0 ; a <= max ; a++ )
			{
			do	{
				// wait for character to be typed
				// (special -2 error return from XIO)
				c = getc( stdin ) ;
				}
			    while ( c == -2 ) ;

			if ((c == '\032' /* add <control/D> option sometime? */)
				||
			    (c < 0)  /*  (treat all errors as EOF since MS-Win errno's are bogus!)  */
			   )
				{
				/*  control/Z is EOF  */

			//###	if (EREOF != errno)
			//###		{
			//###		do	{
			//###			c = getc( stdin ) ;
			//###			}
			//###		    while ( (c == -2) || ((c != '\012') && (c != '\015')) ) ;
			//###		}
				if (error_code == -1)
					{ error_code = EREOF ; }
				else
					{ RDOS_error() ; }
				break ;
				}
			/*  (should we mask to 7-bits for tests?)  */
			if (c == '\177')
				{ /*  <del>ete (<rub>out)  */ }
			if (c == '\010')
				{ /*  sometime normal  */ }

			putc( c, stdout ) ;

			if (/* (c == '\012') || */ (c == '\015') || (c == '\014'))
				{
				/*  line terminator  */

				if (c == '\012')
					{c = '\015' ; }	/*  <NL> ---> <CR> for RDOS compatibility  */
				buff[ (a++) ] = (char) c ;
				break ;
				}
			if (a > 132)
				{
				/*  line too long  */

				error_code = ERLLI ;
				break ;
				}
			/*  good character so far  */

			buff[ a ] = (char) c ;
			}
		buff[a] = '\0' ;
sim_ttcmd() ;
		return ( buff ) ;
		}	/*  end of 'rdl_fgets'  */

/*

	RDOS 7.6 .RDL

	(implicit mask byte to 7 bits?)

	if <012>	ignore
	if <177>	ignore
	store byte
	increment pointer
	increment count
	if <000>	done
	if <015>	done
	if <014>	done
	if count > max
			ERLLI error

	DG/RDOS 2.6/3.0

	if <012>	ignore
	if <177>	ignore
	store byte
	increment pointer
	increment count
	if <000> <014> <015>	EOL
	if count > max
			done

	Note:		DG/RDOS counts ignored <NL> and <177> characters as part of
			the line count, RDOS does not(!)

	Warning:	Prior to RDOS 7.20 (1982) RDOS masked RDL characters transferred
			to user buffer to 7-bits, after that 8-bit character "support"
			was added to RDOS and all transfers were 8-bits.  <gak!>

	Line Terminators

		RDOS		<CR>
		AOS+		<NL>
		Linux		<NL>
		U*IX		<NL>
		MS-DOS		<CR><LF>
		MS-Win		<CR><LF>



	RDOS 7.5 .WRL

	June-1982, changed to mask to 8-bits rather than 7-bits

	use character mask

	if <NULL>	done
	if <CR>		done
	if <FF>		done
	if count > max
			error

	Note:		RDOS did not transfer any bytes if line length exceeded
			error condition encountered(!),
			but DG/RDOS transferred the bytes(!!).

	DG/RDOS Notes

	<NUL>		000, NULL, terminator
	<NL>		012, Line Feed, optionally ignored
	<FF>		014, Form Feed, terminator
	<CR>		015, Carriage Return, terminator
	<RUB>		0177, RUBOUT, optionally ignored
*/

		/*--------------------------------------*/
		/*		 RDOS_rdl		*/
		/*--------------------------------------*/

	static void RDOS_rdl( void )
		{
		register int	a ;		/*  temporaries  */
		int		b ;
		char		line[ 1024 ] ;	/*  input line - DG max is 132 chars  */

		/*------------------------------------------------------*/
		/*  .RDL - read line handler				*/
		/*							*/
		/*  user's receiving area MUST be at least		*/
		/*  'rdos_rdlMax' bytes long.  This is 133. bytes	*/
		/*  for DG RDOS compatibility, but may be modified for	*/
		/*  extenuating circumstances.				*/
		/*							*/
		/*  Disk file terminators:	<cr>, <lf>, <ff>,<null>	*/
		/*  other terminators:		EOF and parity errors.	*/
		/*  Undocumented DG feature:	<177> characters are	*/
		/*				ignored (7-bit masked)	*/
		/*				from disk files		*/
		/*							*/
		/*  special $TTI[1] input editing not explicitly 	*/
		/*  simulated in here, but OS fgets may do such stuff.	*/
		/*							*/
		/*  enter:	AC0	DG bptr to buffer		*/
		/*		AC1	<unused>			*/
		/*		AC2	<unsued> or channel		*/
		/*							*/
		/*  exit:	AC0	<unchanged> (buffer ptr)	*/
		/*		AC1	number of bytes read		*/
		/*		AC2	<unchanged>			*/
		/*							*/
		/*  AC1 returns with total byte count, including final	*/
		/*  terminating character.				*/
		/*------------------------------------------------------*/

		VALIDATE_BYTE_ADDRESS( AC0, rdos_rdlMax )
		VALIDATE_CHAN_OPEN( RDOS_chan )
		AC1 = 0 ;			/*  in case error seen  */
		if (RDOS_os_chan < 2)
			{
			/*----------------------------------------------*/
			/*		user console input(?)		*/
			/*----------------------------------------------*/

			/*  set echo mode for device?  */
			/*  (what about lines > 133 characters someday?)  */

	//$$$		tty_cmdstate() ;
	//$$$		tty_linestate() ;
//### sim_ttcmd() ; //###
			/*  (maybe create new 'tty_linestate()' for
			 *   MS Win/32 systems)
			 */
			if (rdl_fgets(&line[0],(rdos_rdlMax + 1 /*134*/),stdin) /* fgets(&line[0],134,stdin) */ == NULL)
				{
//### sim_ttrun() ; //###
				if (ferror(stdin))
					{ RDOS_error() ; }
				else
					{ error_code = EREOF ; }
				}
			else
				{
//### sim_ttrun() ; //###
				a = strlen( &line[0] ) ;
				if (a > 0)
				    if ((line[a-1] & 0177) == '\n')
					{ line[a-1] = (char) 015 ; }
				if (a > rdos_rdlMax /* 133 */)
					{ error_code = ERLLI ; }
				/*  convert to upper case if so desired by user
				 *  global option...
				 *  (make this an .CHATR issue later on?)
				 */
				if (rdos_consoleupper)
				    for ( b = 0 ; b < a ; b++ )
					{ line[b] = toupper( line[b] ) ; }

				/* test for <control/Z> EOF, eh? */
				{
				char *	p ;
				if (p=strchr(line,'\032'))
					{
					*p = '\0' ;
					a =  p - line + 1 ;
					error_code = EREOF ;
					}
				}
				RDOS_mem_to_user( AC0, &line[0], a ) ;
				AC1 = a ;
				}
//$$$			tty_runstate() ;	/*  back to raw input mode  */
			}
		else
			{
			/*----------------------------------------------*/
			/*  disk files get treated differently		*/
			/*  This is the [new] fast code that tries to	*/
			/*  minimize OS calls, so we read a buffer full	*/
			/*  of data at once, process it and reset the	*/
			/*  file position when we are done - usually	*/
			/*  improves performance about 5%-10% in 	*/
			/*  compiler applications.			*/
			/*----------------------------------------------*/

#define	_FAST_RDL_

#ifdef	_FAST_RDL_

#define	RDL_BUFF	256			/*  input buffer size	*/

			char			buff [RDL_BUFF] ;
			unsigned char		t ;
			unsigned char		k ;
			int			c ;

			// c = # characters read
			// a = # characters moved to user

			if ((c = read(RDOS_os_chan,&buff[0],sizeof(buff))) <= 0)
				RETURN_ERROR( EREOF )
			for ( a = 0 ; a < c ; a++ )
				{
				// our own line terminator compensation
				// (note we retain original parity if swap occurs)

                                k = buff[a] ;
				t = k & 0177 ;
				if (rdos_rdlSwap)
					{
					if (t == '\012')
						{ t = '\015' ; k = (unsigned char)((k & 0x80) | 015) ; }
					else if (t == '\015')
						{ t = '\012' ; k = (unsigned char)((k & 0x80) | 012) ; }
					}

				// DG handling follows...

				k = k & rdos_rdlMask ;
				if (t == '\177')
					{ /* all DG systems ignore these */ }
				else if (t == '\012') /* && rdos_rdlNoLF */
					{ /* if Linux or AOS file, <LF> is terminator */ }
				else if (t == '\032') /* && rdos_rdlCtlZ) - Wild Hare extension for MS-DOS/MS-Win files */
					{ error_code = EREOF ; break ; }
				else
					{
					put_byte( (S_word) (AC0 + AC1), k ) ;
					AC1 = (AC1 + 1) ;
					if ((t == '\0') || (t == '\014') || (t == '\015'))
						{ break ; }	// found our EOL
					if (AC1 >= rdos_rdlMax)
						{ error_code = ERLLI ; 	break ; }
					}
				}
			// if a = c and error_code == -1, then EOF from buffer
			// a < c  then terminator seen or ERLLI
			//	position past terminator or last char

			if (a >= c)				// if all data read into 'buff' transferred 
				{ error_code = EREOF ; }	// without terminator we are EOF
			else
				{ lseek( RDOS_os_chan, (long)((a+1)-c), SEEK_CUR ) ; } ;
			if (TRACE_RDOS) if (AC1) { RDOS_trace_data( AC0, AC1, TRUE ) ; }

#else
			char			t ;
			int			b ;

			RDOS_chans[ RDOS_chan_base + RDOS_chan ].last_char = 0 ;
			for ( a = 0 ; a < rdos_rdlMax /* 133 */ ; )
				{
				t = 0 ;
				b = read( RDOS_os_chan, &t, 1 ) ;
				t = t & 0177 ;
				if ((b != 1) || (t == '\032'))
					{
					if (error_code == -1)
						{ error_code = EREOF ; }
					else
						{ RDOS_error() ; }
					break ;
					}
				if (t == '\012')
					{
				/*
				 *	if ( RDOS_chans[ RDOS_chan_base + RDOS_chan ].last_char == '\015' )
				 *		t = '\177' ;
				 *	continue ;
				 */
					continue ;
					}
				if (t == '\177')
					{
				/*
				 *	if ( RDOS_chans[ RDOS_chan_base + RDOS_chan ].last_char == '\015' )
				 *		t = '\177' ;
				 *	continue ;
				 */
					continue ;
					}

				RDOS_chans[ RDOS_chan_base + RDOS_chan ].last_char = t ;
				put_byte( AC0 + (S_word)a, t ) ;
				a++ ;
				if ((t == '\015') || (t == '\0') || (t == '\014'))
					{ break ; }
				}
			SET_AC(1, (S_word)(a)) ;
			if (a > rdos_rdlMax /* 133 */)
			    if (error_code == -1)
				{ error_code = ERLLI ; }
			if (TRACE_RDOS) if (AC1) { RDOS_trace_data( AC0, AC1, TRUE ) ; }

#endif	// ! _FAST_RDL_

			}
		}	/*  end of 'RDOS_rdl'  */




#define	WRITE_BUFF	2048

		/*--------------------------------------*/
		/*		 RDOS_wrs		*/
		/*--------------------------------------*/

	static void RDOS_wrs( void )
		{
		S_word		a ;
		S_word		l ;
		S_word		pos ;
		S_word		c ;
		char		temp [ WRITE_BUFF ] ;


		VALIDATE_BYTE_ADDRESS( AC0, AC1 )
		VALIDATE_CHAN_OPEN( RDOS_chan )
		pos = AC0 ;
		l   = AC1 ;
		AC1 = 0 ;
		while ( (a = l) != 0 )
			{
			if (a > WRITE_BUFF)
				{ a = WRITE_BUFF ; }
			l -= a ;
			MEM_FROM_USER( &temp[0], pos, a ) ;
			if (RDOS_os_chan < 2)
				{
				/*
				if ( tto_trc != NULL )
					{
					for ( c = 0 ; c < a ; c++ )
						{
						tto_trace( (int) temp[c] ) ;
						}
					}
				 */
				if (! rdos_DGcrt)
					{
					/*  no special emulation	*/

					if (temp[ (a-1) ] == '\015')
						{ temp[ (a-1) ] = '\015' /* '\n' */ ; }
				/*  Analytics crock
					if ( temp[ (a-1) ] == '\0' )
						{
						a-- ;
						}
				 */
					c = write( 1, &temp[0], a ) ;
					}
				else
					{
					/*  DG terminal emulation -	*/
					/*  send to emulator		*/

					for ( c = 0 ; c < a ; c++ )
						{
						if (! RDOS_DG_tto)
						    if (temp[c] == '\015')
							{ temp[c] = '\012' ; }
						RDOS_putchar( temp[c] ) ;
						}
					c = a ;  /*  just in case  */
					}
				fflush( stdout ) ;	/*  insure data is displayed now  */
				}
			else
				{
				c = (S_word) write( RDOS_os_chan, &temp[0], (unsigned)a ) ;
				}
			if (c != (unsigned) a)
				{
				if (a == (S_word) -1)
					{
					c = 0 ;
					RDOS_error() ;
					}
				else
					{ error_code = EREOF ; }
				AC1 = (AC1 + c) ;
				break ;
				}
			pos += a ;
			AC1 = (AC1 + c) ;
			}
		}	/*  end of 'RDOS_wrs'  */


		/*--------------------------------------*/
		/*		 RDOS_rds		*/
		/*--------------------------------------*/

	static void RDOS_rds( void )
		{
		S_word		a ;
		S_word		l ;
		S_word		pos ;
		char		temp [ WRITE_BUFF ] ;
		int		z ;

		VALIDATE_BYTE_ADDRESS( AC0, AC1 )
		VALIDATE_CHAN_OPEN( RDOS_chan )
		if (RDOS_os_chan == 0)
		   if (AC1 == 1)
		      if (RDOS_dev_type == DGT_TTI)
			{
			/*  get one byte from console, no echo  */

			console_gchar( TRUE ) ;
			return ;
			}
		pos = AC0 ;
		l   = AC1 ;
		if (l == 1)
		   if (rdos_multitask)
		      if (RDOS_os_status & CHN_TTY)
			{
#ifdef	ORIGINAL_CODE
			tty_cbreak( RDOS_chans[RDOS_chan_base+RDOS_chan].chan ) ;
#endif
			RDOS_chans[ RDOS_chan_base + RDOS_chan].tcb = ctcb ;
			ctcb = 0 ;
			return ;	/*  outta here!  */
			}

		/* $$$ mapped mode! $$$ */

		/*
		a = RD_PHYSW( AC0 ) ;
		a = dg_read_words( RDOS_os_chan, &mem[a], (unsigned) AC1 ) ;
		 */

		SET_AC(1, 0) ;
		while ( ((a = l) != 0) && (error_code == -1) )
			{
			if (a > WRITE_BUFF)
				{ a = WRITE_BUFF ; }
			l -= a ;
			if ((unsigned) (z=read( RDOS_os_chan, &temp[0], (unsigned)a )) != (unsigned) a)
				{
				if ((S_word) z == (S_word) -1)
					{
					z = 0 ;
					RDOS_error() ;
					}
				else
					{
					error_code = EREOF ;
					}
				}
			SET_AC(1, AC1 + (S_word) z) ;
			if (z != 0)
				{
				if (RDOS_os_chan < 2)
				    if (rdos_DGcrt)
					{
					register int	c ;

					for ( c = 0 ; c < z ; c++ )
						{
						if (temp[c] == 010)
							{ temp[c] = 0177 ; }
						temp[c] &= 0177 ;
						}
					}
				MEM_TO_USER( pos, &temp[0], z ) ;
				}
			pos += z ;
			}
		}	/*  end of 'RDOS_rds'  */

/*----------------------------------------------------------------------*/
/*			     RDOS .MTDIO information			*/
/*----------------------------------------------------------------------*/

/*
 *	(Integrate this code with low-level MTA device driver for common
 *	 code someday, eh?)
 *
 *  Direct mag tape I/O uses separate file that has been loaded by third
 *  party utilities onto a disk.  Current legacy "tape-file-on-disk" format is:
 *
 *		+-----------+-----------|
 *		|    tape block size	|	two-byte tape byte block size
 *		+-----------+-----------|
 *		|	tape data	|	tape record (1 - 8192 bytes)
 *		+-----------+-----------|
 * 
 *		+-----------+-----------|
 *		|    tape block size	|	two-byte tape byte block size
 *		+-----------+-----------|
 *		|	tape data	|	tape record (1 - 8192 bytes)
 *		+-----------+-----------|
 *			   ...			(repeat as necessary)
 *		+-----------+-----------|
 *		|        0xFFFF		|	EOF tape mark
 *		+-----------+-----------|
 *
 *  The files are created by various 3rd party utilities, i.e. Computer Logic
 *  tape handling programs.  We have submitted to this format, but a better
 *  (read that quicker) format for dynamic access would have the block size
 *  both before and after the data record info so backward ops can be handled
 *  more efficiently.
 *
 *  Notes:	New format would have block count at beginning and end of
 *		the data block to simplify reverse spacing.
 *
 *		Current (legacy) format space reverse is a bit slow, but
 *		format was kept compatible with 3rd party utilities.
 *
 *		DG "fast" utilities (IMOVE, BURST, etc.) may change files
 *		when a rewind command is done so compatibity and flexibility
 *		is supported with minimal implact (only RDOS so far).
 *
 *		The hardware tape driver (MTA.C) should substantially reflect this
 *		code since they do the same logical functions.
 *
 *		Return a "Bad Tape" error status if the disk file is found corrupt
 *		just so somebody knows the problem.
 *
 *		Rewind command allows current file to be closed and new file to
 *		be opened (simulating new tape to be mounted); just hit <enter>
 *		"end" or "ignore" to ignore/continue.
 */


	/*  Generic tape drive status word flags  */

#define	MTA_S_ERROR	0x8000
#define	MTA_S_DATA_LATE	0x4000
#define	MTA_S_REWINDING	0x2000
#define	MTA_S_ILLEGAL	0x1000
#define	MTA_S_HDENSITY	0x0800
#define	MTA_S_PAR_ERROR	0x0400
#define	MTA_S_EOT	0x0200
#define	MTA_S_EOF	0x0100
#define	MTA_S_BOT	0x0080
#define	MTA_S_9TRACK	0x0040
#define	MTA_S_BAD_TAPE	0x0020
#define	MTA_S_SEND_CLK	0x0010
#define	MTA_S_CHAR_1	0x0008
#define	MTA_S_WRITEPROT	0x0004
#define	MTA_S_ODD_CHAR	0x0002
#define	MTA_S_ONLINE	0x0001


#define	MTA_S_BADSTUFF	(MTA_S_DATA_LATE | MTA_S_ILLEGAL | MTA_S_PAR_ERROR | MTA_S_EOT | MTA_S_EOF | MTA_S_BOT | MTA_S_BAD_TAPE | MTA_S_ODD_CHAR)

PRIVATE	S_word	rdos_tape_stat	= 0 ;
PRIVATE	long	rdos_tape_pos	= 0L ;

#ifdef	_NOT_YET_

			/*------------------------------*/
			/*	   rdos_rdtblksz	*/
			/*------------------------------*/

		PRIVATE S_word rdos_rdtblksz( void )
			{
			int		a ;
			char		temp[ 2 ] ;
			S_word		size ;

			/*----------------------------------------------*/
			/*  Read size of [next] tape block in the disk	*/
			/*  file.					*/
			/*						*/
			/*  return:	1- 096	valid block size	*/
			/*		0xFFFF	tape EOF mark		*/
			/*			(EOF flag set)		*/
			/*		0xFFFE	end of disk file(!)	*/
			/*			(EOT flag set)		*/
			/*----------------------------------------------*/

			rdos_tape_stat &= (S_word) ~(MTA_S_EOF | MTA_S_EOT) ;
			rdos_tape_pos = lseek( RDOS_os_chan, 0L, SEEK_CUR ) ;
			a = read( RDOS_os_chan, &temp[0], (unsigned) 2 ) ;
			if ( a != 2 )
				{
				/*  assume end of tape's disk file  */

				rdos_tape_stat |= MTA_S_EOT ;
				temp[0] = '\377' ;
				temp[1] = '\376' ;
				}
			/*
			size = (S_word) (temp[0] << 8) | (S_word) temp[1] ;
			 */
			size = (S_word) (temp[1] << 8) | (S_word) temp[1] ;
			if ( size == 0xFFFF )
				{
				/*  EOF mark found  */

				rdos_tape_stat |= MTA_S_EOF ;
				}
			else if ( size > 8192 )
				{
				/*  end of disk file - set EOT flag  */

				rdos_tape_stat |= MTA_S_EOT ;
				}
			return ( size ) ;
			}	/*  end of 'rdos_rdtblksz'  */


			/*------------------------------*/
			/*	   rdos_wrtblksz	*/
			/*------------------------------*/

		PRIVATE S_word rdos_wrtblksz( S_word size )
			{
			int		a ;
			char		temp[ 2 ] ;

			/*----------------------------------------------*/
			/*  Write size of [next] tape block to the disk	*/
			/*  file.					*/
			/*						*/
			/*  enter:	size	S_word tape block size	*/
			/*			or special indicator	*/
			/*						*?
			/*  return:	S_word	value of 'size' param	*/
			/*----------------------------------------------*/

			rdos_tape_pos = lseek( RDOS_os_chan, 0L, SEEK_CUR ) ;
			temp[0] = (char) ((size >> 8) & 0x00FF) ;
			temp[1] = (char)  (size       & 0x00FF) ;
			a = write( RDOS_os_chan, &temp[0], (unsigned) 2 ) ;
			if ( a != 2 )
				{
				/*  any error is assumed EOT - premature eof	*/
				/*  (no more disk space?)			*/
				/*  Give "bad tape" error indicating bad file!	*/

				rdos_tape_stat |= MTA_S_BAD_TAPE ;
				}
			return ( size ) ;
			}	/*  end of 'rdos_wrtblksz'  */


			/*------------------------------*/
			/*	    rdos_tspace		*/
			/*------------------------------*/

		PRIVATE S_word rdos_tspace( int direction, S_word count )
			{
			S_word		tbytes ;
			S_word		a ;

			/*----------------------------------------------*/
			/*  "Space" the tape the specified direction	*/
			/*  for specified count of records from the	*/
			/*  current tape position.			*/
			/*						*/
			/*  enter:	direction	< 0 == reverse,	*/
			/*				else forward	*/
			/*		count		12-bit record	*/
			/*				count (0 = 4096)*/
			/*						*/
			/*  return:	int		0 in this rev	*/
			/*						*/
			/*  WARNING:	Assumes 'rdos_tape_pos' has	*/
			/*		current tape position for	*/
			/*		reverse function!		*/
			/*----------------------------------------------*/

			count = (S_word) (0x0FFF & count) ;
			if ( count == 0 )
				{
				count = 4096 ;
				}
			for ( a = 0 ; a < count ; )
				{
				/*  for each record specified do...  */

				a++ ;
				if ( direction >= 0 )
					{
					/*  forward  */

					tbytes = rdos_rdtblksz() ;
					if ( tbytes <= 8192 )
						{
						rdos_tape_pos = lseek( RDOS_os_chan, (long) tbytes, SEEK_CUR ) ;
						}
					}
				else
					{
					long		this_pos ;
					long		last_pos ;

					/*  reverse  */

					/*  remember current position -	*/
					/*  read from beginning of file	*/
					/*  to just before our position	*/
					/*  (slow, but compatible with	*/
					/*   old tape file formats)	*/

					this_pos = rdos_tape_pos ;		/*  current record position  */
					if ( (rdos_tape_pos=lseek(RDOS_os_chan,0L,SEEK_SET)) != 0L )  /*  "rewind" tape  */
						{
						rdos_tape_stat |= MTA_S_BAD_TAPE ;
						}
					else for ( ; rdos_tape_pos < this_pos ;  )
						{
						last_pos = rdos_tape_pos ;

						/*  read next record and then calculate  */

						tbytes = rdos_rdtblksz() ;
						if ( tbytes > 8192 )
							{
							tbytes = 0 ;
							}
						/*  move past tape data  */

						rdos_tape_pos = lseek( RDOS_os_chan, (long) tbytes, SEEK_CUR ) ;
						}
					/*  position to previously-seen tape item (EOF, tape record)  */

					if ( (rdos_tape_pos=lseek(RDOS_os_chan,last_pos,SEEK_SET)) != 0L )  /*  "rewind" tape  */
						{
						rdos_tape_stat |= MTA_S_BAD_TAPE ;
						}
					}
				if ( tbytes > 8192 )
					{
					/*  EOF or EOT - status already set  */
					break ;
					}
				}
			return ( a ) ;		/*  return record skipped count  */
			}	/*  end of 'rdos_tspace'  */


		/*----------------------------------------------*/
		/*		      RDOS_mtdio		*/
		/*----------------------------------------------*/

	PRIVATE void RDOS_mtdio( void )
		{
		static	S_word	tbytes		= 0 ;
		int		a ;

		/*------------------------------------------------------*/
		/*  Emulate the RDOS direct mag tape I/O support.	*/
		/*							*/
		/*  block size indicators:				*/
		/*							*/
		/*		1-8192	tape record byte size		*/
		/*		0xFFFF	tape EOF mark			*/
		/*		0xFFFE	end of tape file seen		*/
		/*------------------------------------------------------*/

		VALIDATE_CHAN_OPEN( RDOS_chan )
		if ( (rdos_tape_pos=lseek(RDOS_os_chan,0L,SEEK_CUR)) == -1L )
			{ RDOS_error() ; }
		rdos_tape_stat = 0 ;	/*  clear status word  */
		switch ((AC1 >> 12) & 0x07)
			{
		case 0:	/*  read  */

			tbytes = rdos_rdtblksz() ;
			if ( tbytes > 8192 )
				{
				/*  EOF or EOT - status already set  */
				break ;
				}

			SET_AC(1, (S_word) (0x0FFF & AC1)) ;
			if ( AC1 == 0 )
				{ SET_AC(1, 4096) ; }

			if ( (S_word) (AC0 + AC1) > (S_word) mem[USTNM] )
				{
				/*  mem address should be valid (but isn't)!  */

				error_code = ERMPR ;

				/*  don't update or return tape status - use ERMPR  */

				return ;
				}

			SET_AC(1, AC1 + AC1) ;		/*  calc byte count  */

			if ((S_word) tbytes < (S_word) AC1)
				{ SET_AC(1, tbytes) ; }

			/* $$$ mapped mode! $$$ */

			/*
			a = RD_PHYSW( AC0 ) ;
			*/
			a = dg_read( RDOS_os_chan, RD_PHYSW( AC0 ) /* &mem[a] */, (unsigned) AC1 ) ;
			if ( a == -1 )
				{
				/*  any error is assumed EOT - premature eof	*/
				/*  (file is corrupt?)				*/
				/*  Give "bad tape" error indicating bad file!	*/

				rdos_tape_stat |= MTA_S_BAD_TAPE ;
				break ;
				}
			SET_AC(1, (S_word) ((a + 1) >> 1)) ;
			break ;

		case 1:	/*  rewind tape  */
			rdos_tape_stat  = 0 ;
			rdos_tape_stat &= (S_word) ~(MTA_S_EOT | MTA_S_EOF) ;
			if ( (rdos_tape_pos=lseek(RDOS_os_chan,0L,SEEK_SET)) != 0L )
				{ rdos_tape_stat |= MTA_S_BAD_TAPE ; }

			/*  do we want to allow changing tapes here?	*/

			vc_putstr( "\r\n.MTDIO Tape unit rewind request...\r\n" ) ;

			for ( ; ; )
				{
				String		msg ;
				char *		p ;

				vc_putstr( "new tape file name (or <enter> to ignore): " ) ;
				RDOS_fname[0] = '\0' ;
				vc_getstr( &RDOS_fname[0], STRING_SIZE-1, 0 ) ;
				vc_putstr( "\r\n" ) ;
				if ( ! (isdigit(RDOS_fname[0]) || isalpha(RDOS_fname[0]) || (RDOS_fname[0] == '/') || (RDOS_fname[0] == '\\')) )
					{ break ; }
				if ( (stricmp(RDOS_fname,"none") == 0) || (stricmp(RDOS_fname,"end") == 0) || (stricmp(RDOS_fname,"no") == 0) )
					{ break ; }

				/*  Note 'fn_find' processes filename fully, including logtran  */

				p = fn_find( &RDOS_fname[0], NULL, NULL, FN_OPEN_RW, &a) ;
				if (a != -1)
					{
					close( RDOS_os_chan ) ;	/*  close previous channel  */
					RDOS_chans[ RDOS_chan_base + RDOS_chan ].chan = a ;
					RDOS_os_chan = a ;	/*  for possible .APPEND use  */
					/*
					 * sprintf( msg, "file '%s' opened \r\n", p ) ;
					 * vc_putstr( msg ) ;
					 */
					break ;
					}
				sprintf( msg, "error %d openeing file '%s' \r\n", errno, RDOS_fname ) ;
				vc_putstr( msg ) ;
				}
			break ;

		case 2:	/*  unused!  (diagnostics?)  */
			rdos_tape_stat |= MTA_S_ILLEGAL ;
			break ;

		case 3:	/*  space forward  */
			SET_AC(1, rdos_tspace(  0, AC1 )) ;
			if ( (rdos_tape_stat & MTA_S_EOT) != 0 )
				{
				rdos_tape_stat &= (S_word) ~(MTA_S_EOT) ;
				rdos_tape_stat |= (S_word)   MTA_S_BAD_TAPE ;
				}
			break ;

		case 4:	/*  space backward  */
			rdos_tape_stat &= (S_word) ~(MTA_S_EOT | MTA_S_EOF) ;
			if ( rdos_tape_pos <= 0 )
				{
				/*  backspace from BOT is error  */

				rdos_tape_stat |= MTA_S_ILLEGAL ;
				}
			else
				{
				SET_AC(1, rdos_tspace( -1, AC1 )) ;
				if ( (rdos_tape_stat & MTA_S_EOT) != 0 )
					{
					/*  indicate tape file corruption  */

					rdos_tape_stat &= (S_word) ~(MTA_S_EOT) ;
					rdos_tape_stat |= (S_word)   MTA_S_BAD_TAPE ;
					}
				}
			break ;

		case 5:	/*  write words  */
			SET_AC(1, (S_word) (0x0FFF & AC1)) ;
			if ( AC1 == 0 )
				{ SET_AC(1, 4096) ; }

			if ( (S_word) (AC0 + AC1) > (S_word) mem[USTNM] )
				{
				/*  mem address should be valid (but isn't)!  */

				error_code = ERMPR ;
				return ;
				}

			rdos_wrtblksz( (S_word) (AC1 + AC1) ) ;

			/*  what about error check?  */

			/* $$$ mapped mode! $$$ */

///				a = WR_PHYSW( AC0 ) ;
			a = RD_PHYSW( AC0 ) ;
			a = dg_write( RDOS_os_chan, /* WR_PHYSW( AC0 ) */ &mem[a], (unsigned) ((unsigned) AC1 + (unsigned) AC1) ) ;
			if ( a == -1 )
				{
				/*  any error is assumed EOT - premature eof	*/
				/*  (no more disk space?)			*/
				/*  Give "bad tape" error indicating bad file!	*/

				rdos_tape_stat |= MTA_S_BAD_TAPE ;
				}
			rdos_wrtblksz( 0xFFFD ) ;
			lseek( RDOS_os_chan, -2L, SEEK_CUR ) ;
			break ;

		case 6:	/*  write EOF mark  */
			rdos_tape_stat &= (S_word) ~(MTA_S_EOT | MTA_S_EOF) ;
			rdos_tape_stat |= (S_word) (MTA_S_EOF) ;
			rdos_wrtblksz( 0xFFFF ) ;
			SET_AC(1, 1) ;
			break ;

		case 7:	/*  read device status  */
			break ;
			}

		rdos_tape_stat |= (S_word) (MTA_S_ONLINE | MTA_S_9TRACK | MTA_S_HDENSITY) ;
		if ( (rdos_tape_pos=lseek(RDOS_os_chan,0L,SEEK_CUR)) == 0L )
			{ rdos_tape_stat |= MTA_S_BOT ; }  /*  at BOT  */
		if ( (rdos_tape_stat & MTA_S_BADSTUFF) != 0 )
			{
			rdos_tape_stat |= MTA_S_ERROR ;
			error_code = rdos_tape_stat ;
			}
		SET_AC(2, rdos_tape_stat) ;		/*  return status  */
		}	/*  end of 'RDOS_mtdio'  */
#endif	// _NOT_YET_

		/*--------------------------------------*/
		/*		 RDOS_gpos		*/
		/*--------------------------------------*/

	static void RDOS_gpos( void )
		{
		off_t		pos ;

		VALIDATE_CHAN_OPEN( RDOS_chan )
		if (RDOS_os_chan < 2)
			{ SET_AC(0, 0) ; SET_AC(1, 0) ; }  /* console return dummy */
		else if ((pos=lseek( RDOS_os_chan, (off_t) 0, SEEK_CUR)) == (off_t) -1)
			{ RDOS_error() ; }
		else
			{
			SET_AC(0, (S_word) ((pos >> 16L) & 0x0000FFFF) ) ;
			SET_AC(1, (S_word) ((pos       ) & 0x0000FFFF)) ;
			}
		}


		/*--------------------------------------*/
		/*		 RDOS_spos		*/
		/*--------------------------------------*/

	static void RDOS_spos( void )
		{
		off_t		newpos ;
		off_t		size ;

		/* WARNING:	conflicting documentation says position beyond EOF will
		**		be honored and writes will extend file, reads will return <NUL>.
		*/
		VALIDATE_CHAN_OPEN( RDOS_chan )
		if (RDOS_os_chan < 2)
			{ /* ? error or ignore here ? */ }
		else
			{
			newpos = ((AC0 << 16) & 0xFFFF0000) | (AC1 & 0x0000FFFF) ;
			size = lseek(RDOS_os_chan, newpos, SEEK_SET) ;
			if (size == (off_t) -1)
				{ RDOS_error() ; }
			}
		}


		/*--------------------------------------*/
		/*		 RDOS_gchn		*/
		/*--------------------------------------*/

	static void RDOS_gchn( void )
		{
		int		a ;

		if ((a=RDOS_chan_get()) == -1)
			{ error_code = ERUFT ; }
		else
			{ SET_AC(2, (S_word) a) ; }
		}


		/*--------------------------------------*/
		/*		RDOS_gchar		*/
		/*--------------------------------------*/

	static void RDOS_gchar( void )
		{
		/*
		if ( multi-tasking environment )
			{
			create parallel input thread
			}
		 */

		console_gchar( FALSE ) ;

#if	defined(_ORIGINAL_CODE_)
		if ( rdos_multitask )
			{
			/*  pseudo-multitasking handling of this get	*/
			/*  character call...				*/

			if ( RDOS_gtcb != 0 )
				{
				vc_error( "duplicate .GCHAR system calls" ) ;
				}

			/*  make cbreak an option?  */

#ifdef	ORIGINAL_CODE
			tty_cbreak( STDIN_FILENO ) ;
#endif
			RDOS_gtcb = ctcb ;
			ctcb = 0 ;
			}
		else
			{
			/*  single-thread handling of get character...	*/

			SET_AC(0, (S_word) (tty_gchar(0) & 0x00FF)) ;

			/*  use TTI flags for this  */

			if (rdos_DGcrt)
				{
				if ( AC0 == 010 /* PC's backspace */ )
					{ SET_AC(0, 0177) ;  /* DG <delete> */ }
				}
			}
#endif	/*  _ORIGINAL_CODE_  */
		}	/*  end of 'RDOS_gchar'  */



		/*--------------------------------------*/
		/*		RDOS_pchar		*/
		/*--------------------------------------*/

	static void RDOS_pchar( void )
		{
		RDOS_putchar( (S_word) AC0 ) ;
#ifdef	ORIG_CODE
		tto_trace( (int) AC0 ) ;
#endif
		fflush( stdout ) ;	/*  insure data is displayed now  */
		}	/*  end of 'RDOS_pchar'  */


		/*--------------------------------------*/
		/*		 RDOS_stat		*/
		/*--------------------------------------*/

	static void RDOS_stat( Boolean linkstat )
		{

		/*------------------------------------------------------*/
                /*  .STAT or .RSTAT system call
		 *
		 *  enter:	linkstat	TRUE if .RSTAT, FALSE if .STAT
		 *
		 *  exit:	int		-1 = no error, else RDOS error code
		 *
		 *	If 'linkstat' is FALSE, on system without link entries
		 *	we need to get only the initial name's info.  UNIX
		 *	POSIX standard, however, provides no way for the caller
		 *	to tell if info is from link entry or resolution entry,
		 *	so we may be SOL.
		 */
		/*------------------------------------------------------*/

		if (RDOS_copy_filename(AC0,0))
			{
			/*  Check for SYS.DR or MAP.DR references...
			 *  create fake ones only if one doesn't exist
			 *  what about case sensitivity?
			 */
			if (stricmp(&RDOS_fname[0],"SYS.DR") == 0)
				{
				if (access("SYS.DR",0) == -1)
					{ RDOS_sys_file( RDOS_fname ) ; }
				}
			else if (stricmp(&RDOS_fname[0],"MAP.DR") == 0)
				{
				if (access("MAP.DR",0) == -1)
					{ RDOS_sys_file( RDOS_fname ) ; }
				}
			/*
			 * dir_path () ;
			 */
			if (RDOS_dev_type != DGT_UNKNOWN)
				{
				/*  can't be SYS.DR or MAP.DR  */

				RDOS_dev_ufd( AC1 ) ;	/*  assume exists even though not searched for  */
				error_code = -1 ;
				}
			else if (error_code == -1)
				{ RDOS_ufd( -1, AC1, 0 ) ; }
			}
		}	/*  end of 'RDOS_stat'  */



		/*--------------------------------------*/
		/*		 RDOS_chsts		*/
		/*--------------------------------------*/

	static void RDOS_chsts( void )
		{
		VALIDATE_CHAN_OPEN( RDOS_chan )
		RDOS_update() ;	/*  flush info to disk first  */
		RDOS_ufd( RDOS_os_chan, AC0, 1 ) ;
		}


		/*--------------------------------------*/
		/*		 RDOS_gtatr		*/
		/*--------------------------------------*/

	static void RDOS_gtatr( void )
		{
		S_word	a ;

		VALIDATE_CHAN_OPEN( RDOS_chan )
		a = (S_word) dtable[ RDOS_dev_type ].dattrib ;
		if (RDOS_os_chan == 0)
			{
			SET_AC(0, a) ;	/*  assume input file  */
			SET_AC(1, 0) ;
			}
		else if (RDOS_os_chan == 1)
			{
			SET_AC(0, a) ;	/*  assume output file  */
			SET_AC(1, 0) ;
			}
		else
			{
			SET_AC(0, a | ATSAV) ;	/*  try our best guess  */
			SET_AC(1, 0) ;
			}
		}


		/*--------------------------------------*/
		/*		 RDOS_chatr		*/
		/*--------------------------------------*/

	static void RDOS_chatr( void )
		{
		VALIDATE_CHAN_OPEN( RDOS_chan )
		if (RDOS_os_chan < 2)
			{ }
		else
			{ }
		}


		/*--------------------------------------*/
		/*		 RDOS_update		*/
		/*--------------------------------------*/

	static void RDOS_update( void )
		{
		VALIDATE_CHAN_OPEN( RDOS_chan )
		FLUSH_FILE_INFO( RDOS_os_chan ) ;
		}

		/*--------------------------------------*/
		/*		RDOS_ovload		*/
		/*--------------------------------------*/

	static void RDOS_ovload( void )
		{
		S_word		ov_base ;
		S_word		ov_nodes ;
		S_word		ov_num ;
		S_word		us_node ;
		S_word		us_num ;
		S_word		cur_ov ;
		S_word		ov_size ;
		S_word		ov_blk ;
		S_word		ov_addr ;
		long		l1 ;
		long		l2 ;

		/*
		 *	us_node		our node
		 *	us_num		our number
		 */

		VALIDATE_CHAN_OPEN( RDOS_chan )
		if (RDOS_os_chan < 2)
			RETURN_ERROR( EROVA )
		us_node = (S_word) ( (S_word)AC0 >> (S_word)8 ) ;
		us_num	= (S_word) ( AC0 & (S_word)0x00FF ) ;

		ov_base = mem[ USTOD ] ;
		ov_nodes= mem[ ov_base ] ;
		/*
		 * if ( RDOS_trace )
		 * 	{
		 *	fprintf( rdos_trace_fp, " node: %d, num: %d, cond: %d ", (AC0 >> 8), (AC0 & 0xFF), AC1 ) ;
		 *	}
		 */
		if (us_node > ov_nodes)
			RETURN_ERROR( EROVN )

		/*  now 'us_node' is base of this ovly nodes	*/
		/*  table info area...				*/

		us_node = (S_word) ( ov_base + (S_word) 1 + (us_node * (S_word) 4) ) ;
		cur_ov	= (S_word) ( mem[us_node        ] >> (S_word) 8 ) ;
		ov_num	= (S_word) ( mem[us_node + OVDIS] >> (S_word) 8 ) ;
		ov_size	= (S_word) ( mem[us_node + OVDIS] & (S_word) 0x007F ) ;
		ov_blk	= (S_word) ( mem[us_node + OVBLK] ) ;
		ov_addr	= (S_word) ( mem[us_node + OVNAD] & (S_word) 0x7FFF ) ;
		if (us_num > ov_num)
			RETURN_ERROR( EROVN )
		if ((us_num != cur_ov) || (AC1 != 0) || (mem[us_node+OVDIS] & 0200) /* multi-tasking ovly loading flag */)
			{
#ifdef	NOT_YET
			if ((mem[us_node+OVNAD] & 0x8000) != 0)
				{
				/*  virtual overlay needs special handling  */
				}
			else
#endif
				{
				l1 = (long)(unsigned long) ((unsigned long) ov_blk * (unsigned long) 512L) ;
				ov_size = (S_word) ( ov_size * 256 ) ;
				if ( (S_word) (ov_size + ov_addr) > mem[USTNM] )
					RETURN_ERROR( ERMPR )
				ov_size += ov_size ;	/*  256 * 2 = 512  */
				l2 = l1 + (long) ( (unsigned long)us_num * (unsigned long)ov_size ) ;
				if (lseek( RDOS_os_chan, l2, SEEK_SET ) == -1L)
					{
					RDOS_error() ;
					return ;
					}
				if ((us_num=(S_word)dg_read_words( RDOS_os_chan, (char*)&mem[ov_addr], ov_size)) != ov_size)
					{
					if (error_code == -1)
						{ error_code = EREOF ; }
					else
						{ RDOS_error() ; }
					}
				if (TRACE_RDOS)
					{ fprintf( rdos_trace_fp, "  mem: %5o,  pos: %ld,  cnt: %d ", ov_addr, l2, us_num ) ; }
				mem[ us_node ] = (S_word)( (S_word)(mem[us_node] & 0x00FF) | (S_word)(AC0 << 8) ) ;
				}
			}
		mem[ us_node + OVDIS ] &= ~(0200) ;  /*  remove overlay load bit  */
		}	/*  end of 'RDOS_ovload'  */


			/*--------------------------------------*/
			/*	    RDOS_cleanup_level		*/
			/*--------------------------------------*/

	PUBLIC void RDOS_cleanup_level( void )
		{
		/*
		 *  WARNING:	This should be called -BEFORE- the current
		 *		program is replaced in main memory, since TCB
		 *		info may be updated.  This would corrupt a
		 *		new program that was loaded, or cleanup code
		 *		could rely on bad info at best.
		 */

//###		uclk_reset() ;
//###		common_reset() ;
//###		remap_cleanup() ;
//###		qty_cleanup() ;		/*  diverge from DG - DG would return error 0126  */
		/*  cleanup any virtual overlay memory when it is implemented  */
		RDOS_gtcb   = 0 ;
		RDOS_intsok = TRUE ;
		}



			/*--------------------------------------*/
			/*	      rdos_pushfile_name	*/
			/*--------------------------------------*/

		PRIVATE char * rdos_pushfile_name( char * fname, int level )
			{
			/*----------------------------------------------*/
			/*  Create RDOS user program push file name.	*/
			/*						*/
			/*  Combine master directory with temp name,	*/
			/*  along with PID number and level.		*/
			/*----------------------------------------------*/

			sprintf( &fname[0], "%spush%04d.%1d",
				(rdos_tdir == NULL)? "" : rdos_tdir,
				rdos_pid,
				level ) ;
			log_tran( fname, fname ) ;
			return ( fname ) ;
			}


		/*--------------------------------------*/
		/*	    RDOS_push_common		*/
		/*--------------------------------------*/

	PUBLIC int RDOS_push_common ( char * fname )
		{
		int		k ;
		int		c ;

		/*----------------------------------------------*/
		/*  Open push file, write current user memory	*/
		/*  contents to file, then close file.		*/
		/*  Set global RDOS error status code if bad op.*/
		/*----------------------------------------------*/

		if ((c=open( &fname[0], OPEN_CRE_BIN)) < 0)
			{ RDOS_error() ; }
		else
			{
			/*  what about USTSS checking next rev?	*/

			k = (mem[USTNM] - 016) << 1 ;
			if ( write( c, (char *) &mem[016], k ) != k )
       				{ RDOS_error() ; }
			close( c ) ;
			}
		return ( error_code ) ;
		}


			/*--------------------------------------*/
			/*	       RDOS_pushprog		*/
			/*--------------------------------------*/

		PRIVATE int RDOS_pushprog ( void )
			{
			String		fname ;

			/*  need to put in complete path name rather	*/
			/*  than just relative path name...		*/
			/*
			 *  Notes:	logtran is called for our push name
			 */

			rdos_pushfile_name( &fname[0], rdos_push_level ) ;
			unlink( &fname[0] ) ;
			return ( RDOS_push_common(fname) ) ;
			}


			/*--------------------------------------*/
			/*	       RDOS_popprog		*/
			/*--------------------------------------*/

		PRIVATE int RDOS_popprog( void )
			{
			String		fname ;
			int		k ;
			int		c ;
			int		k1 ;

			/*  need to put in complete path name rather	*/
			/*  than just relative path name...		*/

			/*
			 *  Notes:	logtran of push filename is done
			 *
			 *		RDOS_cleanup_level is called BEFORE previous level is restored
			 */

			rdos_pushfile_name( &fname[0], rdos_push_level ) ;
			if ((c=open( &fname[0], OPEN_IN_BIN)) < 0)
				{ RDOS_error() ; }
			else
				{
				RDOS_cleanup_level() ;	/*  MUST be called before old program level reloaded  */
				k = (HMA - 016) << 1 ;
				if ((k1=read( c, (char *)&mem[016], k )) == -1)
					{ RDOS_error() ; }
				else if ((unsigned) k1 != (unsigned) ((mem[USTNM] - 016) << 1 ))
					{ error_code = EREOF ; }
				close( c ) ;
				unlink( &fname[0] ) ;
				}
			return ( error_code ) ;
			}


			/*--------------------------------------*/
			/*	       rdos_loadprog		*/
			/*--------------------------------------*/

		static int rdos_loadprog( S_word start_word )
			{
			S_word		buff [512] ;
			int		c ;
			int		k ;
			int		r ;

			/*
			 *		start_word	016 for regular programs,
			 *				000 for special OS programs
			 *
			 *  Note:	current program level is NOT modified
			 *
			 *		current user files are NOT closed
			 */
			if ((c = open(&RDOS_fname[0],OPEN_IN_BIN)) == -1)
				{ RDOS_error() ; }
			else
				{
				k = (USTIA - start_word) * 2 ;
				r = dg_read_words( c, &buff[start_word], k ) ;
				if (r != k)
					{
					close( c ) ;
					return( error_code = ERADR ) ;
					}
				k = (buff[USTCH] >> 8) & 0xFF ;
				if (k > 1)				// Warning: more than one (1) task
					{
					// could test for unmapped RDOS TMAX -
					//	if @(017) = ADC 3,3 (0176000) then unmapped TCBMON

					printf( "\r\n>>> RDOS-mode ERROR: multi-tasking program has %d tasks <<< \r\n", k ) ;
					close( c ) ;
					return ( error_code = ERNOT ) ;
					}
				if (buff[USTNM] >= rdos_mode)
					{
					close( c ) ;
					return ( error_code = ERMPR ) ;
					}
				// also check USTSS and USTES

				// if USTSA == 0
				//	ERADR
				// if USTDA [debugger address] & 077777 == 0 or 017777, and 1B0
				//	ERADR

				/*--------------------------------------*/
				/*  check standard starting address	*/
				/*  check debug address if wanted	*/
				/*--------------------------------------*/
				RDOS_cleanup_level() ;
				lseek( c, 0L, SEEK_SET ) ;
				k = (HMA - start_word) << 1 ;
				if ((r = dg_read_words( c, (char *)&mem[start_word], k )) == -1)
					{
					RDOS_error() ;
					close( c ) ;
					return( error_code ) ;
					}
				else
					{
					mem[USTRV] = rdos_rev ;	/* [un]mapped RDOS?	*/
					mem[000] = 063077 ;	/* HALT in location 0 [trap errant user program?] */
					mem[001] = 077777 ;	/* unmapped system setup*/
					mem[002] = rdos_mode ;	/* RDOS handler address	*/
					mem[012] = 000400 ;	/* USTP	*/
					saved_PC = PC = mem[USTSA] ; /* start at TMIN/TMAX */
					}
				close( c ) ;
				}
			return ( error_code ) ;
			}


		/*--------------------------------------*/
		/*		  rdos_rtn		*/
		/*--------------------------------------*/

	PUBLIC int rdos_rtn( Boolean err )
		{
		/*------------------------------------------------------*/
		/*  WARNING:	all acs may be modified in this	code	*/
		/*		since the previous program level's	*/
		/*		registers are restored.			*/
		/*------------------------------------------------------*/

#ifdef	ORIG_CODE
		tty_reset( STDIN_FILENO ) ;
#endif
		/*  what about DG terminal emulation?  */

		if (TRACE_RDOS) { fprintf( rdos_trace_fp, "\n        <<< program POP from level %d >>> \n", rdos_push_level ) ; }
		if (rdos_push_level <= 0)
			{
			stop_cpu = 0 ;
			return ( error_code ) ;
			}
		rdos_push_level-- ;
		RDOS_reset() ;
		RDOS_chan_base -= RDOS_CHAN_MAX ;
		if (RDOS_popprog() == -1)
			{
			ctcb = mem[ USTCT ] ;
			AC0 = mem[ctcb + TAC0] ;
			AC1 = mem[ctcb + TAC1] ;
			AC3 = mem[ctcb + TAC3] ;
			if (err)
				{ error_code = AC2 ; }
			else
				{ SET_AC(2, mem[ ctcb + TAC2 ]) ; }
			}
		PC = mem[USTSA] ;	/*  return to user old TMIN/TMAX  */
		return ( error_code ) ;
		}	/*  end of 'rdos_rtn'  */


		/*----------------------------------------------*/
		/*		      rdos_break		*/
		/*----------------------------------------------*/

	PUBLIC void rdos_break( void )
		{
		/*------------------------------------------------------*/
		/*  Process the .BREAK system call			*/
		/*------------------------------------------------------*/

		// delete [F]BREAK.SV
		// create [F]BREAK>SV
		// write 0 - (higher of USTBR or USTES)
		// if error writing
		//		use USTBR - 1
		// while (USTBR == -1) && (push level != 0)
		//	pop up on level
		// if USTBR == -1
		//	panic - top level does not have handler
		// if write error, USTBR - 1
		// continue execution with this level

		/*  tell user what is happening!  */

		printf( "\r\n- %sBREAK -\r\n", (rdos_foreground)? "F" : "" ) ;

		/*  save current memory to [f]break.sv file  */

		RDOS_push_common( (rdos_foreground)? "fbreak.sv" : "break.sv" ) ;

		/*  pop up until valid USTBR found or no more levels to pop  */

		while ( ((mem[USTBR] == 0) && (mem[USTBR] == 0xFFFF)) && (rdos_push_level >= 0) )
			{ rdos_rtn( FALSE ) ; }		/*  pop up next level	*/
		if ((mem[USTBR] != 0) && (mem[USTBR] != 0xFFFF))
			{
			/*  BREAK address found - so use it  */

			ctcb		 = mem[ USTCT ] ;
			mem[ctcb+TTMP ]	 = mem[ ctcb + TPC ] ;
			mem[ctcb+TPC  ]  = (S_word) (mem[USTBR] << 1) ;
			mem[ctcb+TPRST] &= 0x7FFF ;
			PC               = mem[ USTSA ] ;
			ctcb		 = 0 ;
			}
		else
			{
			/*  No BREAK address found - probably popped	*/
			/*  all the way up so should issue error	*/

			pop_and_stop() ;
			}
		}



			/*------------------------------*/
			/*	    com_next_arg	*/
			/*------------------------------*/

		static int com_next_arg( FILE * fp, char * arg, L_word * swtchp )
			{
			int		a ;
			int		b ;
			unsigned char	sw[ 4 ] ;

			/*----------------------------------------------*/
                        /*  Get [next] argument from RDOS CLI's		*/
			/*  [F]COM.CM file.  File name has any switch	*/
			/*  appended to it.				*/
                        /*						*/
                        /*  enter:	fp	FILE * of [f]COM.CM	*/
                        /*		arg	char * to receiving	*/
			/*			STRING			*/
                        /*						*/
                        /*  return:	 0	arg has next argument	*/
                        /*		-1	eof or bad argument	*/
			/*						*/
			/*		*argp = '\0' if no file name	*/
			/*		specified in argument.		*/
			/*----------------------------------------------*/

			if (arg == NULL)		// (sanity check)
				{ return ( -1 ) ; }
			arg[0] = '\0' ;
			if (swtchp != NULL)
				{ *swtchp = 0 ; }

			if (feof(fp))
				{ return ( -1 ) ; }
			for ( a = 0 ; a < (STRING_SIZE-1) ; a++ )
				{
				arg[a  ] = '\0' ;
				arg[a+1] = '\0' ;
				b = fread( &arg[a], 1, 1, fp ) ;
				if (b != 1)
					{ return ( -1 ) ; }

				/*  EOF indicated by <377> character  */
				// (might want to double-check this 'a' vs. 'b')

				if ((a == 0) && ((char)arg[0] == (char)0xFF))
					{ return ( -1 ) ; }

				if (arg[a] == '\0')
					{
					L_word		switch_lword ;
					L_word		m ;
					static char	switch_char[32] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ,\0\0\0\0!" ;
							/*  Note special comma and batch indicators in string  */
					if (a == 0)
						{
						/*  no file name specified - perhaps pre-defined system command in [F]COM.CM?  */
						b = fread( &sw[1], 1, 3, fp ) ;
						sw[0] = '\0' ;	/*  we read a <NULL> here  */
						if ( b == 3 )
							{ b = 4 ; }	/*  good read - use common code  */
						}
					else
						{
						/*  file name read, now read the switches  */
						b = fread( &sw[0], 1, 4, fp ) ;
						}
					if (b == 4)
                        			{
						switch_lword =  (L_word) (sw[0] << 24L) |
								(L_word) (sw[1] << 16L) |
								(L_word) (sw[2] <<  8L) |
								(L_word) (sw[3]       ) ;

						for ( b = 0, m = 0x80000000L ; m != 0L ; m >>= 1, b++ )
						    if ((m & switch_lword) != 0)
							{
							arg[(a++)] = '/' ;
							arg[(a++)] = switch_char[b] ;
							arg[ a   ] = '\0' ;
							}
						if (swtchp)
							{ *swtchp = switch_lword ; }
						}
					return ( 0 ) ;
					}
				}
			return ( -1 ) ;	/*  (for compiler's sanity)  */
			}	/*  end of 'com_next_arg'  */



			/*------------------------------*/
			/*	      com_args		*/
			/*------------------------------*/

		static int com_args( char * cmdline, L_word * swtp, Boolean ignoreFirst, Boolean foreground )
			{
			char *		p ;
			FILE *		fp ;
			String		arg ;
			int		result ;
			int		a ;

			/*------------------------------------------------------*/
			/*	open [F]COM.CM (change for NANOS or CalmaDOS)   */
			/*	read initial arg                                */
			/*	if don't ignore initial arg                     */
			/*		copy to argument string                 */
			/*	for each additional arg                         */
			/*		read arg text                           */
			/*		append to command text                  */
			/*		append any switch(es) to text           */
			/*	close file                                      */
			/*                                                      */
			/*		   0 = can't run/nothing to run		*/
			/*		<> 0 = args created okay		*/
			/*							*/
			/*	'cmdline' contains file name created by this	*/
			/*	code to open.  If open error, file name is	*/
			/*	retained for possible use by caller.		*/
			/*------------------------------------------------------*/

			result = 0 ;		/*  assume bad return	*/
			p = strcpy( cmdline, "FCOM.CM" ) ;
			if (! foreground)
				{ p++ ; }
			fp = fopen( p, "rb" ) ;
			if (fp)
				{
				*cmdline = '\0' ;
				com_next_arg( fp, arg, swtp ) ;	/*  move past command itself  */
				a = strlen( arg ) ;
				if (a == 0)
					{
					/*  no global name - 'result' already set to 0  */
					}
				else
					{
					if (! ignoreFirst)
						{
						if (strlen(arg) >= (STRING_SIZE - 2))
							{ }
						else
							{ strcat( cmdline, arg ) ; }
						}

					while ( com_next_arg(fp,arg,NULL) == 0 )
					   if (arg[0] != '\0')
					      if ((strlen(arg) + strlen(cmdline) + 2) < STRING_SIZE)
					      	{
					      	if (strlen(cmdline) > 0)
                                                        { strcat( cmdline, " " ) ; }
					      	strcat( cmdline, arg ) ;
					      	}
					result = 1 ;
					}
				fclose ( fp ) ;
				}
			return ( result ) ;
			}	/*  end of 'com_args'  */


			/*------------------------------*/
			/*	    call_system		*/
			/*------------------------------*/

		static int call_system( char * cmd )
			{
			int		a ;
			String		cwd_pre ;
			String		cwd_post ;

			/*----------------------------------------------*/
			/*  Execute native command 'cmd'.		*/
			/*  Give warning if default directory is	*/
			/*  changed.					*/
			/*  Return 'C' status code to caller.		*/
			/*						*/
			/*	  -1	= error calling shell		*/
			/*	>= 0	= return from executed command	*/
			/*----------------------------------------------*/

			getcwd( &cwd_pre[0],  (STRING_SIZE-1) ) ;
			a = system( cmd ) ;
			getcwd( &cwd_post[0], (STRING_SIZE-1) ) ;
			cwd_pre [STRING_SIZE] = '\0' ;	/*  make sure strings are terminated  */
			cwd_post[STRING_SIZE] = '\0' ;
			if (strcmp(cwd_pre,cwd_post) != 0)
				{
				/*  change to RDOS_message() when developed...  */
				vc_putstr("\r\nWARNING:  default directory has changed from '" ) ;
				vc_putstr( cwd_pre ) ;
				vc_putstr( "' to '" ) ;
				vc_putstr( cwd_post ) ;
				vc_putstr( "' \r\n" ) ;
				}
			return ( a ) ;
			}


		/*----------------------------------------------*/
		/*		     call_native		*/
		/*----------------------------------------------*/

	static int call_native( char * fname, Boolean foreground )
		{
		int		a ;
		int		result ;
		String		cmd ;
		L_word		global_sw ;

		/*------------------------------------------------------*/
                /*  execute native operating system call		*/
		/*							*/
		/*  return:	-1		called shell OK,	*/
		/*				no [F]COM.CM program	*/
		/*				name (internal call?)	*/
		/*		ERFNM		illegal file name	*/
		/*				(< 4 bytes or > 	*/
		/*					STRING_SIZE)	*/
		/*		error_code	any other error returns	*/
		/*				original error status	*/
		/*------------------------------------------------------*/

		result = error_code ;	/*  initially propagate error code  */
		a = strlen( fname ) ;
		if ((a < 4) || (a > STRING_SIZE))
			{ return ( ERFNM ) ; }

		/*  'fname' >= 4 characters based on test above... */

		strcpy( cmd, fname ) ;
		a -= 3 ;
		if (stricmp(&cmd[a],".SV") == 0)
			{ cmd[a] = '\0' ; }
		if (com_args(cmd,&global_sw,FALSE,foreground))
			{
			result = -1 ;		/*  assume good return  */
			if ( call_system(cmd) == -1 )
				{ result = ERDLE ; }	/*  couldn't find shell or other problem  */
			}
		return ( result ) ;	/*  executed 'system' OK  */
		}


		/*----------------------------------------------*/
		/*		RDOS_find_program		*/
		/*----------------------------------------------*/

	static char * RDOS_find_program( void )
		{
		char *		pth ;

		/*------------------------------------------------------*/
		/*  Search for RDOS program name using progpath or	*/
		/*  path as applicable.					*/
		/*							*/
		/*  enter:	no parameters passed,			*/
		/*		'RDOS_fname' contains file name		*/
		/*							*/
		/*  return:	NULL	program not found, using either	*/
		/*			progpath or path if defined	*/
		/*		!= NULL	ptr to full path name if found	*/
		/*------------------------------------------------------*/

		pth = NULL ;
		if (rdos_prog_path != NULL)
			{ pth = rdos_prog_path ; }
		else if (rdos_path != NULL)
			{ pth = rdos_path ; }
		if ((pth = fn_find(&RDOS_fname[0],NULL,pth,FN_ACCESS_R,NULL)) == NULL)
			{ return ( NULL ) ; }
		return ( pth ) ;
		}


		/*----------------------------------------------*/
		/*		    print_environ		*/
		/*----------------------------------------------*/

	static void print_environ( FILE * fp )
		{
		if (fp)
			{
			fprintf( fp, "\r\n%s \r\n\r\n", NOVA_BANNER ) ;
			fprintf( fp, "MDIR: %10s,  %s \r\n",     (rdos_mdir     )? rdos_mdir      : "<none>", (rdos_mpath)? rdos_mpath : "<none>" ) ;
			fprintf( fp, "GDIR: %10s,  %s \r\n\r\n", (cur_dir       )? cur_dir        : "<none>", (cur_path  )? cur_path   : "<none>" ) ;
			fprintf( fp, "        pwd: %s \r\n", getcwd(RDOS_fname,STRING_SIZE-1) ) ;
			fprintf( fp, "       path: %s \r\n",     (rdos_path     )? rdos_path      : "<none>" ) ;
			fprintf( fp, "programpath: %s \r\n",     (rdos_prog_path)? rdos_prog_path : "<none>" ) ;
			fprintf( fp, "   datapath: %s \r\n",     (rdos_data_path)? rdos_data_path : "<none>" ) ;
			fprintf( fp, "    dirpath: %s \r\n\r\n", (rdos_dir_path )?  rdos_dir_path : "<none>" ) ;
			dir_display( fp ) ;
			fprintf( fp, "      memory size: %5d  [%5o] \r\n\r\n", rdos_mode+1, rdos_mode+1 ) ;
			fprintf( fp, " read line   mask: 0%3o \r\n", rdos_rdlMask ) ;
			fprintf( fp, " read line length: 0%3d. \r\n", rdos_rdlMax ) ;
			fprintf( fp, " read line   swap: %d \r\n", rdos_rdlSwap ) ;
			fprintf( fp, " read line keybrd: %d \r\n", rdos_rdl_echo ) ;
			fprintf( fp, "write line   mask: 0%3o \r\n", rdos_wrlMask ) ;
			fprintf( fp, "write line length: 0%3d. \r\n", rdos_wrlMax ) ;
			fprintf( fp, "write line   tabs: %d \r\n", rdos_wrlTabs ) ;
			fprintf( fp, "             PID: %d \r\n", rdos_pid ) ;
			fprintf( fp, "  execute native: %d \r\n", rdos_execnative ) ;
			fprintf( fp, "  link file mode: %d \r\n", rdos_link_mode ) ;
			fprintf( fp, "   location zero: %06o \r\n", loc_zero ) ;
			fprintf( fp, " break after SVC: %d \r\n", svc_break ) ;
			}
		}


		/*----------------------------------------------*/
		/*		      trace_file		*/
		/*----------------------------------------------*/

	static void trace_file( void )
		{
		int		result ;
		String		cmd ;
		L_word		global_sw ;

		result = error_code ;	/*  initially propagate error code  */
		if (com_args(cmd,&global_sw,TRUE,rdos_foreground))
			{
			if (*cmd)
				{
				if (rdos_trace_fp)
					{  printf( "Error: tracing is active \n" ) ; }
				else
					{
					if (rdos_trace_file)
						{
						free( rdos_trace_file ) ;
						rdos_trace_file = NULL ;
						}
					strclean( cmd ) ;
					strquote( cmd ) ;
					strclean( cmd ) ;
					if (strlen(cmd))
						{
						if (! (stricmp(cmd,"stderr") || stricmp(cmd,"stdout") || stricmp(cmd,"con") || stricmp(cmd,"console")))
							{
							/*  use NULL rdos_trace_file value  */
							}
						else if (! (rdos_trace_file=strdup(cmd)))
							{ printf( "Error: file name copy error - '%s' \n", cmd ) ; }
						}
					else
						{ printf( "Error: invalid file name - '%s' \n", cmd ) ; }
					}
				}
			else
				{ printf( "%s \n", (rdos_trace_file)? rdos_trace_file : "stderr" ) ; }
			result = -1 ;		/*  assume good return  */
			}
		else
			{ printf( "Error opening file '%s' \n", cmd ) ; }
		}


		/*----------------------------------------------*/
		/*		     toggle_trace		*/
		/*----------------------------------------------*/

	static void toggle_trace( void )
		{
		String		ebuff ;
		struct tm *	ttmp ;
		time_t		tsec ;
		char *		p ;
		char *		p1 ;

		if (rdos_trace_fp == NULL)
			{
			if (rdos_trace_file == NULL)
				{ rdos_trace_fp = stderr ; }
			else
				{
				/*  check for append or standard out  */
				/*  logtran or strquote in here next rev?  */

				p1 = "a" ;	/*  assume append  */
				if ((p=fn_append_ptr(rdos_trace_file)) == NULL)
					{
					p = rdos_trace_file ;  /*  nope - overwrite  */
					p1 = "w" ;
					}
				rdos_trace_fp = fopen( p, p1 ) ;
				if (rdos_trace_fp == NULL)
					{
					sprintf( &ebuff[0], "error opening trace file '%s', errno = %d", rdos_trace_file, errno ) ;
					vc_error( ebuff ) ;
					}
				else
					{
					time( &tsec ) ;
					ttmp = localtime( &tsec ) ;
				//###	fprintf( rdos_trace_fp, renovate_banner ) ;
					sprintf( &ebuff[0],"\nRDOS trace started on %s\n", asctime(ttmp) ) ;
					fprintf( rdos_trace_fp, "%s", &ebuff[0] ) ;
					print_environ( rdos_trace_fp ) ;
					}
				}
			}
		else
			{
			if ((rdos_trace_fp != stdout) && (rdos_trace_fp != stderr))
				{
				time( &tsec ) ;
				ttmp = localtime( &tsec ) ;
				sprintf( &ebuff[0],"\nRDOS trace stopped on %s\n", asctime(ttmp) ) ;
				fprintf( rdos_trace_fp, "%s", &ebuff[0] ) ;
				fclose( rdos_trace_fp ) ;
				}
			rdos_trace_fp = NULL ;
			}
		}	/*  end of 'toggle_trace'  */


		/*----------------------------------------------*/
		/*		     toggle_dgcrt		*/
		/*----------------------------------------------*/

	static void toggle_dgcrt( void )
		{
		RDOS_DG_tto = ! RDOS_DG_tto ;
		}


		/*----------------------------------------------*/
		/*		     toggle_exec		*/
		/*----------------------------------------------*/

	static void toggle_exec( void )
		{
		/*  nothing in this rev yet  */
		}


		/*----------------------------------------------*/
		/*		     toggle_break		*/
		/*----------------------------------------------*/

	static void toggle_break( void )
		{
		rdos_svcbreak = ! rdos_svcbreak ;
		}


		/*----------------------------------------------*/
		/*		     toggle_rdlecho		*/
		/*----------------------------------------------*/

	static void toggle_rdlecho( void )
		{
		rdos_rdl_echo = ! rdos_rdl_echo ;
		}


		/*----------------------------------------------*/
		/*		    pop_and_stop		*/
		/*----------------------------------------------*/

	static void pop_and_stop( void )
		{
		error_code = -1 ;
		while ( rdos_push_level > 0 )
			{ rdos_rtn( FALSE ) ; }
		vc_putstr( "\r\n- session terminated - \r\n" ) ;
		rdos_exit = TRUE ;
		stop_cpu  = TRUE ;
		}


		/*----------------------------------------------*/
		/*		      call_shell		*/
		/*----------------------------------------------*/

	static void call_shell( void )
		{
		call_system( SHELL_LINE ) ;
		}


		/*----------------------------------------------*/
		/*			call_vc			*/
		/*----------------------------------------------*/

	static void call_vc( int entryCode )
		{
		rdos_exit = TRUE ;
		}


		/*----------------------------------------------*/
		/*		     call_environ		*/
		/*----------------------------------------------*/

	static void call_environ( void )
		{
		print_environ( stdout ) ;
		}



			/*--------------------------------------*/
			/*	      exec_path_action		*/
			/*--------------------------------------*/

		static int exec_path_action( char ** path )
			{
			String		newValue ;
			L_word		global_sw ;
			char *		p ;

			/*----------------------------------------------*/
			/*						*/
			/*----------------------------------------------*/

			if (com_args(newValue,&global_sw,TRUE,rdos_foreground))
				{
				strclean( newValue ) ;
				strquote( newValue ) ;
				strclean( newValue ) ;
			//###	strrplc( newValue, ' ', _PATH_SEP_CHR_ ) ;

				if (newValue[0])
					{
					// create/modify path
					// '!'  -  substitute current path value
					for ( p = newValue ; (p=strchr(p,'!')) ; )
						{
						strdel( p, 0, 1 ) ;
						if (*path)
							{
							if (! (strsinsrt(p,*path,0)))
								{ printf( "Error: string too long \n" ) ; return ( -1 ) ; }
							p += strlen(*path) ;
							}
						}
					// '='  -  current directory path
					for ( p = newValue ; (p=strchr(p,'=')) ; )
						{
						*p = _PATH_DIR_CHR_ ;
						if (! (strsinsrt(p,cur_path,0)))
							{ printf( "Error: string too long \n" ) ; return ( -1 ) ; }
						p += (strlen(cur_path) + 1) ;
						}
					// '^'  -  insert "../"
					for ( p = newValue ; (p=strchr(p,'^')) ; )
						{
						*p = _PATH_DIR_CHR_ ;	/*  1st of 3 characters ("..\") */
						if (! (strsinsrt(p,"..",0)))
							{ printf( "Error: string too long \n" ) ; return ( -1 ) ; }
						p += (4) ;
						}
					// '|'  -  directory character
					strrplc( newValue, '|', _PATH_DIR_CHR_ ) ;
					// ' '  [\b]
					strrplc( newValue, ' ', _PATH_SEP_CHR_ ) ;
					p = strdup( newValue ) ;	// create final [new | updated] dir string
					if (p)
						{
						if (*path)
							free( *path ) ;
						*path = p ;
						}
					else
						{ printf( "Error: no memory for new string (strdup error) \n" ) ; }
					}
				else
					{ printf( "%s \n", (*path)? *path : "<none>" ) ; }
				}
			else
				{
				/*  error opening [F]COM.CM (or Nanos or CalmaDOS com file)  */
				printf( "Error opening file '%s' \n", "[F]COM.CM" ) ;
				return ( -1 ) ;
				}
			return ( 0 ) ;
			}	/*  end of 'exec_path_action'  */


		/*----------------------------------------------*/
		/*		     call_progpath		*/
		/*----------------------------------------------*/

	static void call_progpath( void )
		{
		exec_path_action( &rdos_prog_path ) ;
		}


		/*----------------------------------------------*/
		/*		     call_datapath		*/
		/*----------------------------------------------*/

	static void call_datapath( void )
		{
		exec_path_action( &rdos_data_path ) ;
		}


		/*----------------------------------------------*/
		/*		  call_searchpath		*/
		/*----------------------------------------------*/

	static void call_searchpath( void )
		{
		char *		p ;

		exec_path_action( &rdos_path ) ;
		// if [DG] search path mode (rather than [UNIX] search path mode)
		//	insure path has current directory as 1st entry

		if (rdos_path)
		    if (*rdos_path != _PATH_SEP_CHR_)
			{
			p = malloc( strlen(rdos_path) + 2 ) ;
			if (p == NULL)
				{ error_code = 8888 ; }
			else
				{
				*p = _PATH_SEP_CHR_ ;
				strcpy(p+1, rdos_path) ;
				free( rdos_path ) ;
				rdos_path = p ;
				}
			}
		}


		/*----------------------------------------------*/
		/*		      call_path			*/
		/*----------------------------------------------*/

	static void call_path( void )
		{
		exec_path_action( &rdos_path ) ;	// >>> this is dangerous <<< 
							// user may not find files after doing this!
		}

		/*----------------------------------------------*/
		/*		     call_dirpath		*/
		/*----------------------------------------------*/

	static void call_dirpath( void )
		{
		exec_path_action( &rdos_dir_path ) ;
		}


		/*----------------------------------------------*/
		/*		     call_mpath			*/
		/*----------------------------------------------*/

	static void call_mpath( void )
		{
		exec_path_action( &rdos_mpath ) ;
		}

		/*----------------------------------------------*/
		/*		     call_mdir			*/
		/*----------------------------------------------*/

	static void call_mdir( void )
		{
		exec_path_action( &rdos_mdir ) ;
		}


		/*----------------------------------------------*/
		/*		      call_logtran		*/
		/*----------------------------------------------*/

	static void call_logtran( void )
		{
		String		newValue ;
		String		resValue ;
		L_word		global_sw ;
		L_word		local_sw ;
		char *		p ;
		int		s ;

		// logtran   [<log_name>]
		// logtran/L  <filename>
		// logtran/C  <log_name> <res_name>
		// logtran/D  <log_name>

		// get # args
		// get global switches
		// get local switches

		if (com_args(newValue,&global_sw,TRUE,rdos_foreground))
			{
			strclean( newValue ) ;
			strquote( newValue ) ;
			strclean( newValue ) ;
			if (global_sw & 0x20000000)
				{
				// C'reate logical entry
				char *		token = strtok(newValue," ") ;

				if (token == NULL)
					{ printf( "no logical name specified \r\n" ) ; }
				else
					{
					strcpy( resValue, token ) ;
					token = strtok(NULL, " ") ;
					if (token == NULL)
						{ printf( "no resolution name specified \r\n" ) ; }
					else
						{
						s = log_def( resValue, token ) ;
						if (s != LOG_OK)
							{ log_error( newValue, 0, NULL, s ) ; }
						}
					}
				}
			else if (global_sw & 0x10000000)
				{
				// D'elete logical entry
				if (newValue[0] == 0)
					{ printf( "no logical name specified \r\n" ) ; }
				else if ((s = log_rmv(newValue)) != LOG_OK) ;
					{ log_error( newValue, 0, NULL, s ) ; }
				}
			else if (global_sw & 0x00100000)
				{
				// L'oad new logical file
				if (newValue[0] == 0)
					{ printf( "no filename specified \r\n" ) ; }
				else if (access(newValue,0) == -1)
					{ printf( "file does NOT exist or is not accessible: %s \r\n", newValue ) ; }
				else if ((s = log_init(newValue,TRUE,0,NULL)) != LOG_OK)
					{ log_error( newValue, 0, NULL, s ) ; }
				}
			else
				{
				// show or display with optional argument
				log_display( stdout, (newValue[0] == 0) ? NULL : newValue ) ;
				}

#ifdef	_NO_MORE_
			for ( p = newValue ; (p=strchr(p,'^')) ; )
				{
				*p = _PATH_DIR_CHR_ ;		/*  1st of 3 characters ("..\") */
				if (! (strsinsrt(p,"..",0)))
					{ printf( "Error: string too long \n" ) ; }
				p += (4) ;
				}
			strrplc( newValue, '|', _PATH_DIR_CHR_ ) ;
			strrplc( newValue, ' ', '\0' ) ;
			if (newValue[0])
				{
				// create/modify path
				// '!': substitute current path value
                                printf( "%s \n", newValue ) ;

				log_init( newValue, TRUE, 0, NULL ) ;
				}
			else
				{
				log_display( stdout ) ;
				}
#endif	// _NO_MORE_
			}
		else
			{
			/*  error opening [F]COM.CM (or Nanos or CalmaDOS com file)  */
			printf( "Error opening file '%s' \n", "[F]COM.CM" ) ;
			}
		}


	static void toggle_lf2cr( void )
		{
		rdos_lf2cr = ! rdos_lf2cr ;
		}


	static void toggle_cr2lf( void )
		{
		rdos_cr2lf = ! rdos_cr2lf ;
		}


		static void convert_dir_chars( char * newValue )
			{
			char *		p ;
			char *		path ;

			// assumes 'newValue' is pointer to 'String' data type

			path = "<test_path>" ;
			if (newValue)
				{
				strclean( newValue ) ;
				strquote( newValue ) ;
				strclean( newValue ) ;
				strrplc ( newValue, ' ', _PATH_SEP_CHR_ ) ;

				for ( p = newValue ; (p=strchr(p,'!')) ; )
					{
					strdel( p, 0, 1 ) ;
					if (! (strsinsrt(p,((path)? path : ""),0)))
						{ printf( "Error: string too long \n" ) ; }
					if (path)
						{ p += strlen(path) ; }
					}
				for ( p = newValue ; (p=strchr(p,'=')) ; )
					{
					*p = '/' ;
					if (! (strsinsrt(p,cur_path,0)))
						{ printf( "Error: string too long \n" ) ; }
					p += (strlen(cur_path) + 1) ;
					}
				for ( p = newValue ; (p=strchr(p,'^')) ; )
					{
					*p = '\\' ;		/*  1st of 3 characters ("..\") */
					if (! (strsinsrt(p,"..",0)))
						{ printf( "Error: string too long \n" ) ; }
					p += (4) ;
					}
				strrplc( newValue, '|', _PATH_DIR_CHR_ ) ;
				strrplc( newValue, ' ', _PATH_SEP_CHR_ ) ;
				}
			}


			static void test_printme( Boolean noFirst, char * p, L_word swt, Boolean pathChars )
				{
				L_word		a ;

				printf( "\r\n       %s  %s   \r\n",
					(noFirst   ? "noFirst"  : "  First"),
					(pathChars ? "  Path"   : "noPath" )
					);
				printf( "[%3d]  '%s' \n", (int) strlen(p), p ) ;
				printf( "       0x%08X \n", swt ) ;
				printf( "       " ) ;
				for ( a = 0x80000000 ; a != 0 ; a >>= 1 )
					printf( "%c", (a & swt) ? '1' : '0' ) ;
				printf( " \r\n" ) ;
				}


		static void test_common( Boolean noFirst )
			{
			String		cmdline ;
			L_word		swtch ;

			com_args( cmdline, &swtch, noFirst, 0 ) ;
			test_printme( noFirst, cmdline, swtch, FALSE ) ;
			com_args( cmdline, &swtch, noFirst, 0 ) ;
			convert_dir_chars( cmdline ) ;
			test_printme( noFirst,cmdline, swtch, TRUE ) ;
			}


	static void test_commands( void )
		{
		test_common( TRUE  ) ;
		test_common( FALSE ) ;
		}


	static void rdos_commands( void ) ;


	static void rdos_state( void )
		{
		printf( "<not yet implemented>\r\n" ) ;
		}


	static void cmd_linkmode( void )
		{
		String		newValue ;
		L_word		global_sw ;

		/*
		** LINKMODE				display current link mode
		** LINKMODE  IGNORE		0	ignore link-type requests
		** LINKMODE  ILLEGAL		1	return ERICM errors
		** LINKMODE  NATIVE		2	try native link function
		** LINKMODE  EMULATE		3	fake links with .LNK names
		*/

		if (com_args(newValue,&global_sw,TRUE,rdos_foreground) == 0)
			{
			/*  error opening [F]COM.CM (or Nanos or CalmaDOS com file)  */
			printf( "Error opening file '%s' \n", "[F]COM.CM" ) ;
			return ;
			}
		strclean( newValue ) ;
		strquote( newValue ) ;
		strclean( newValue ) ;
		if (newValue[0] == 0)
			{
			printf( "LINK mode: %s \r\n",	(rdos_link_mode == 0) ? "IGNORE"  :
							(rdos_link_mode == 1) ? "ILLEGAL" :
							(rdos_link_mode == 2) ? "NATIVE"  :
							(rdos_link_mode == 3) ? "EMULATE" :
									        "<unknown>" 
				) ;
			}
		else if (stricmp(newValue,"IGNORE") == 0)
			{ rdos_link_mode = 0 ; }
		else if (stricmp(newValue,"ILLEGAL") == 0)
			{ rdos_link_mode = 1 ; }
		else if (stricmp(newValue,"NATIVE") == 0)
			{ rdos_link_mode = 2 ; }
		else if (stricmp(newValue,"EMULATE") == 0)
			{ rdos_link_mode = 3 ; }
		else
			{ printf( "unknown LINKMODE option: %s \r\n", newValue ) ; }
		}


#define	EXEC_COMMAND( n, p, d )	{ EXEC_PREFIX n ".SV", p, d },
#define	EXEC_PREFIX		"!"

	static struct 
		{
		char *	name ;
		void (*	proc) ( /* void */ ) ;
		char *	description ;
		} internal_cmd [] =
		{
		EXEC_COMMAND( "BYE"         , pop_and_stop	, "quit RDOS session" )
		EXEC_COMMAND( "EXIT"        , pop_and_stop	, "quit RDOS session" )
		EXEC_COMMAND( "QUIT"        , pop_and_stop	, "quit RDOS session" )
		EXEC_COMMAND( "SCP"         , call_vc		, "invoke SCP"		)
		EXEC_COMMAND( "VC"          , call_vc		, "invoke SCP"		)
		EXEC_COMMAND( "ENVIRONMENT" , call_environ	, "display RDOS environment" )
		EXEC_COMMAND( "SHELL"       , call_shell		, "invoke native command shell"	)
		EXEC_COMMAND( "TRACERDOS"   , toggle_trace	, "toggle RDOS system call trace"	)
		EXEC_COMMAND( "DGCRTMODE"   , toggle_dgcrt	, "" )
		EXEC_COMMAND( "EXECBREAK"   , toggle_exec	, "" )
		EXEC_COMMAND( "RDLECHO"     , toggle_rdlecho	, "" )
		EXEC_COMMAND( "SVCBREAK"    , toggle_break	, "" )
		EXEC_COMMAND( "TRACEFILE"   , trace_file	, "" 	)
		EXEC_COMMAND( "RDOSSTATS"   , RDOS_displaystats	, "display RDOS system call statistics"	 )
		EXEC_COMMAND( "SEARCHLIST"  , call_searchpath	, "display/modify DG-like search path"		)
		EXEC_COMMAND( "PROGRAMPATH" , call_progpath	, "display/modify program path"			)
		EXEC_COMMAND( "DATAPATH"    , call_datapath	, "display/modify data file path"		)
		EXEC_COMMAND( "PATH"        , call_path		, "display/modify U*IX-like path [caution!]"	)
		EXEC_COMMAND( "DIRPATH"     , call_dirpath	, "display/modify directory search path" 	)
		EXEC_COMMAND( "LOGTRAN"     , call_logtran	, "display/modify logical name translations"	)
		EXEC_COMMAND( "TOGGLELF2CR" , toggle_lf2cr	, "" 	)
		EXEC_COMMAND( "TOGGLECR2LF" , toggle_cr2lf	, "" 	)
		EXEC_COMMAND( "HELP"        , rdos_commands	, "display native mode RDOS command summary"	)
		EXEC_COMMAND( "STATE"       , rdos_state        , "display RDOS internal state"			)
		EXEC_COMMAND( "TEST"        , test_commands	, "test native command line handling"		)
		EXEC_COMMAND( "MDIR"        , call_mdir		, "display/modify master device [i.e. DZ0, DP0]")
		EXEC_COMMAND( "MPATH"       , call_mpath	, "display/modify master device path"		)
		EXEC_COMMAND( "LINKMODE"    , cmd_linkmode	, "display/modify LINK emulation mode"		)
		{ NULL,	NULL, NULL }
		} ;


	static void rdos_commands( void )
		{
		int	a ;
		char *	p ;

		for ( a = 0 ; internal_cmd[a].name ; ++a )
			{
			// strip .SV
			p = internal_cmd[a].description ;
			if (p == NULL)
				{ p = "" ; }
			printf( "  %-19s  %s \r\n", internal_cmd[a].name, p ) ;
			}
		}

	/*--------------------------------------------------------------*/
	/*			     RDOS_exec				*/
	/*--------------------------------------------------------------*/

static void RDOS_exec( void )
	{
	char *		pth ;
	char *		p ;
	int		a ;

	/*
	**  Execute a new program or perform special function
	**
	**	if program path specified
	**		use it for file search
	**	else if general path specified
	**		use it for file search
	**	else
	**		use no path for search
	**
	**		CHAIN/PUSH/RTN actions
	**		----------------------
	**
	**   		closes all user I/O channels (chain or return ONLY)
	**			(implicitly closes QTY line 64 + QTY lines)
	**		$TTI[1] input is halted
	**			.GCHAR
	**			.TRDOP
	**			.RDOP
	**		disable system device access (.DEBL activated)
	**		console interrupts are enabled
	**		FPU state is NOT saved
	**		all .IXMT message transmissions are removed
	**		.DELAY call(s) are removed
	**		any .DUCLK is removed
	**		OPCOM operator messages are lost
	**		user defined interrupts are removed (.IDEF)
	**		user defined data channel maps are removed (.STMAP)
	**  (mapped)	memory write protections are removed (.WRPR)
	**  (mapped)	virtual overlay extended space is released
	**  (mapped)	window map extended space is release
	**  (mapped)	dual program intercom area is removed (.ICMN)
	*/

	// >>>  if pushing, check here if pushing to level lower than our lowest allowed level
	 
	pth = RDOS_copy_filename( AC0, 0 ) ;
	if (TRACE_RDOS)
		{
		fprintf( rdos_trace_fp, " [%s,", ((AC1 & 0x8000) != 0) ? "chain" : "swap" ) ;
		fprintf( rdos_trace_fp, "%s] " , ((AC1 & 0x0001) != 0) ? "debug" : "normal" ) ;
		}
	if (pth != NULL)
		{
        	if ((p=RDOS_find_program()) != NULL)
			{
			/*  found RDOS program to execute!  */

			if (rdos_push_level >= (RDOS_PUSH_MAX - 1))
				{ error_code = ERCM3 ; }
			else
				{
				strcpy( RDOS_fname, p ) ;
				if ((AC1 & 0x8000) == 0)
					{ RDOS_pushprog() ; }
				if (error_code == -1)
				    if (rdos_loadprog(016) == -1)
					{
					if (AC1 & 0x8000)
						{ RDOS_reset() ; }
					else
						{
						rdos_push_level++ ;
						RDOS_chan_base += RDOS_CHAN_MAX ;
						}
					if (AC1 & 0x0001)
					    if ((mem[USTDA] != 0) && (mem[USTDA] != 0xFFFF))
						{
						register S_word	t ;

						t	   = mem[USTSA] ;
						mem[USTSA] = mem[USTDA] ;
						mem[USTDA] = t ;
						}
					ctcb= mem[ USTCT ] ;
					AC0 = mem[ ctcb + TAC0 ] ;
					AC1 = mem[ ctcb + TAC1 ] ;
					/*  pass AC2 to new program  */
					AC3 = mem[ ctcb + TAC3 ] ;
					PC  = mem[ USTSA ] ;	/*  return to user TMIN/TMAX	*/
					mem[  USTP ] = 0400 ;
					mem[ USTPC ] = 0 ;
				//###	a = (PHYS_READ(USTCH) >> 8) & 0xFF ;
				//###	if (a > 1)					// Warning: more than one (1) task
				//###		{ printf( "\r\n    >>> WARNING: program may have %d tasks <<< \r\n", a ) ; }
					if (rdos_foreground )
						{ mem[ USTPC ] = 1 ; }
					/*  if Eclipse, set LEF mode  */
				//###	mmpu_status &= MMPU_S_LEF ;
					}
				}

			}
		else
			{
			/*  no RDOS program found, test special cases and
			 *  then possibly native program
			 */
			/*  (assume no DOS 8.3 name conversions)  */

			void (*	our_match) ( /* void */ ) ;
			int	our_len ;
			int	cmd_len ;

			our_match = NULL ;
			our_len   = strlen( RDOS_fname ) ;
			if (our_len > 3)
				our_len -= 3 ;		// compensate for ".SV" suffix
			if ((our_len == 1) && (RDOS_fname[0] = '!'))
				{ return ; }		// only '!' on command line - ignore line
			for ( a = 0 ; internal_cmd[a].name ; ++a )
				{
				cmd_len = strlen(internal_cmd[a].name) ;
				if (our_len <= cmd_len)
					{
					if (strnicmp(RDOS_fname,internal_cmd[a].name,our_len) == 0)
						{
						if (our_match != NULL)
							{
							printf( "\r\n ambiguous command \r\n" ) ;
							return ;
							}
						our_match = internal_cmd[a].proc ;
						}
					}
				}
			if (our_match != NULL)
				{
				(*our_match)() ;
				return ;
				}
			/* no match found */
			RDOS_error() ;		/*  convert any error so far  */
			if (rdos_execnative)
				{ error_code = call_native( RDOS_fname, rdos_foreground ) ; }
			}
		}
	}	/*  end of 'RDOS_exec'  */


	/*==============================================================*/
	/*			    rdos_conint				*/
	/*==============================================================*/

PUBLIC int rdos_conint( S_word loc, Boolean force )
	{
	S_word		ctcb ;

	/*--------------------------------------------------------------*/
	/*  enter:	loc	UST location of our interrrupt		*/
	/*			or break address of user handler,	*/
	/*			will normally be either USTIT or USTBR	*/
	/*		force	FALSE if we should honor user program	*/
	/*			console int/break control (.OEBL/.ODIS)	*/
	/*			or TRUE if we should force operation	*/
	/*								*/
	/*  return:	0	at least one level handled		*/
	/*		1	no force and user inhibited int/break	*/
	/*								*/
	/*		'error_code' set to ERCM3 if we try to pop off	*/
	/*		the top program push level without a int/break	*/
	/*		address defined.				*/
	/*								*/
	/*								*/
	/*		Error codes/return status could be enhanced	*/
	/*		to give us plenty more status info.		*/
	/*								*/
	/*  notes:	current task (USTCT) is unpended and takes	*/
	/*		the error return plus gets EREOF in AC2 if	*/
	/*		valid TCB and RDOS pend bit set.		*/
	/*		(Should this be done for each user TCB?)	*/
	/*								*/
	/*		If break/int handler address is 0 or -1, then	*/
	/*		call 'RDOS_rtn' to pop up [next] level.		*/
	/*								*/
	/*		If break/int handler address is non-zero, then	*/
	/*		grab first TCB on active chain and stuff our	*/
	/*		info in that TCB, unpend him, make him the	*/
	/*		first guy to run.				*/
	/*								*/
	/*		Dedicated USTIA (user interrupt task) IS 	*/
	/*		supported in this release.			*/
	/*--------------------------------------------------------------*/


	if (! RDOS_intsok)
	    if (! force)
		{ return ( 1 ) ; }		/*  user break/int inhibited	*/
	SET_AC(2, EREOF) ;
	ctcb = mem[ USTCT ] ;
	if ((ctcb > 0) && (ctcb < 02000))
	    if ((mem[ctcb+TPRST] & 0x8000) != 0)
		{
		/*  unpend any "current" task - should we go through	*/
		/*  the whole user TCB chain and do this?		*/

		mem[ctcb+TPC]  -= 2 ;
		mem[ctcb+TPRST]&= 0x7FFF ;
		mem[ctcb+TAC0]	= AC0 ;
		mem[ctcb+TAC1]	= AC1 ;
		mem[ctcb+TAC2]	= AC2 ;
		mem[ctcb+TAC3]	= AC3 ;
		}

	/*  $$$ What about .RDS or .GCHAR of console?  */

	ctcb = (RDOS_gtcb & 0x7FFF) /* mask 1B0 that indicates .RDS or .GCHAR call */ ;
	if ((ctcb > 0) && (ctcb < 02000))
	    if ((mem[ctcb+TPRST] & 0x8000))
		{
		mem[ ctcb+TPC  ] -= 2 ;
		mem[ ctcb+TPRST]&= 0x7FFF ;
		mem[ ctcb+TAC0 ] = AC0 ;
		mem[ ctcb+TAC1 ] = AC1 ;
		mem[ ctcb+TAC2 ] = AC2 ;
		mem[ ctcb+TAC3 ] = AC3 ;
		RDOS_gtcb = 0 ;
		}

	do	{
		if ((mem[loc] == 0) || ((S_word) mem[loc] == (S_word) 0xFFFF))
			{ rdos_rtn( FALSE ) ; }
		else
			{
			if (mem[USTIA] != 0)
				{
				/*  use dedicated user TCB plus disable	*/
				/*  further ints/breaks			*/

				ctcb	= mem[USTIA] ;
				RDOS_intsok = FALSE ;
				}
			else
				{
				ctcb	= mem[USTAC] ;
				mem[ctcb+TAC0]	= AC0 ;
				mem[ctcb+TAC1]	= AC1 ;
				mem[ctcb+TAC2]	= AC2 ;
				mem[ctcb+TAC3]	= AC3 ;
				}
			mem[ctcb+TTMP]	 = mem[ctcb+TPC] ;
			mem[ctcb+TPC]	 = (S_word) (mem[loc] << 1) ;
			mem[ctcb+TPRST] &= 0x7FFF ;
			PC = mem[USTSA] ;
			return ( 0 ) ;
			}
		}
	    while ( rdos_push_level >= 0 ) ;

	error_code = ERCM3 ;
	return ( 0 ) ;

	/*  This should really be a system PANIC according to DG!  */

	}	/*  end of 'RDOS_conint'  */


		/*--------------------------------------*/
		/*		RDOS_intad		*/
		/*--------------------------------------*/

	static void RDOS_intad( void )
		{
		RDOS_intsok = TRUE ;
		ctcb	    = mem[ USTCT ] ;
		mem[ctcb+TPRST] |= 0x8000 ;
		ctcb = 0 ;		/*  calling TCB stays pended  */
		}	/*  end of 'RDOS_intad'  */


		/*--------------------------------------*/
		/*		 RDOS_abtc		*/
		/*--------------------------------------*/

	static void RDOS_abtc( void )
		{
		register S_word		tcb ;

		/*
		 *  Abort system call  -  undocumented DG call
		 *
		 *  Tear down an user task RDOS system call
		 *
		 *  	AC0		tcb of guy to unpend
		 *
		 * 	ERABT should be issued if a multiplexor, MCA I/O
		 *	or operator message call was in effect.
		 *
		 *	EREOF plus error return taken if target TCB unpended
		 *	from polled I/O.
		 */

		tcb = 0 ;
		if ( (AC0 == (S_word)(RDOS_gtcb & 0x7FFF)) && (RDOS_gtcb != 0) )
			{
			/*  our tcb is an independent .GCHAR or .RDS  */

			tcb = RDOS_gtcb ;
			RDOS_gtcb = 0 ;
			}
		else
			{
	//###		tcb = delay_unlink( AC0 ) ;
			}
		if ( tcb == 0 )
			{
			register int			a ;
			register RDOS_chan_info *	p ;

			for ( a = 0 ; a < RDOS_CHAN_MAX ; a++ )
			  if ( (p=&RDOS_chans[ RDOS_chan_base + a])->tcb != 0 )
			    if ( p->status != CHN_UNUSED )
			      if ( p->tcb == AC0 )
				{
				/*------------------------------------------------------*/
				/*  current RDOS channel is detached input task that	*/
				/*  needs to be checked...signal [another] detached	*/
				/*  input task active and see data is ready for us.	*/
				/*							*/
				/*  This rev only assumes single-byte input...		*/
				/*------------------------------------------------------*/

				mem[ p->tcb + TPC   ] -= 2 ;
				mem[ p->tcb + TPRST ] &= 0x7FFF ;
				mem[ p->tcb + TAC2  ]  = EREOF ;
				tcb = p->tcb ;
				p->tcb = 0 ;
#ifdef	ORIGINAL_CODE
				tty_reset( RDOS_chans[RDOS_chan_base+RDOS_chan].chan ) ;
#endif
				}
			}
		if ( tcb == 0 )
			{ error_code = ERABT ; }
		else
			{ mem[ tcb + TPRST ] &= 0x7FFF ; }
		}	/*  end of 'RDOS_abtc'  */



	/*==============================================================*/
	/*			  rdos_call_name			*/
	/*==============================================================*/

PUBLIC char * rdos_call_name( S_word rcall )
	{
	register S_word		t ;
	register char *		p ;

	/*
	 *  Display name of passed RDOS system call number without
	 *  any formatting,  give error if not valid call (huh?)
	 */

	t = (S_word) ( rcall >> (S_word) 8 ) ;
	p = (char *)
			(
			(t == 34) ?
			        (char *) ( (t < SCL_CALL_MAX) ? scl_call_names[ (rcall & 0x00FF) ] : "illegal RDOS call" )
				:
			        (char *) ( (t < IO_CALL_MAX ) ? io_call_names[t] : "illegal RDOS call" )
			) ;
	return ( p ) ;
	}	/*  end of 'rdos_call_name'  */


	/*==============================================================*/
	/*			     tcb_display			*/
	/*==============================================================*/

PUBLIC int tcb_display( void )
	{
	register S_word		t ;
	register int		a ;

	for ( a = 0, t = mem[USTAC] ; (t != 0) && (t != 0xFFFF) && (a < 50) ; t = mem[t+TLNK], a++ )
		{
		if ( (a % 20) == 0 )
			{
			printf("<more...> " ) ;
		//###	tty_gchar( 0 ) ;
			printf("\r\n") ;
			printf("     TCB   FLG  PRI   TPC    TSYS \r\n" ) ;
			printf("    -----  ---  ---  -----  ------ \r\n" ) ;
			}
		printf( "%2d %6o  %3o  %3o  %5o  %6o [%s] \r\n",
			(unsigned) a,
			(unsigned) t, (unsigned) ((mem[t+TPRST] >> 8) & 0x00FF),
			(unsigned) (mem[t+TPRST] & 0x00FF), (unsigned)( (mem[t+TPC] >> 1) & 0x7FFF),
			(unsigned) (mem[t+TSYS]),
			(char *) rdos_call_name( (mem[t+TSYS]) )
			) ;
		}
	return ( 0 ) ;
	}	/*  end of 'tcb_display'  */


	/*==============================================================*/
	/*			     file_display			*/
	/*==============================================================*/

PUBLIC void file_display( void )
	{
	register int			a ;
	register int			b ;
	register RDOS_chan_info *	p ;
	static	char *			file_tipe [ 8 ] =
		{
		"DISK",	"TTI",	"TTO",	"LPT",	"TTI1",	"TTO1",	"LPT1",	"QTY"
		} ;

	for ( a = b = 0 ; a < RDOS_CHAN_MAX ; a++ )
	    if ( RDOS_chans[ RDOS_chan_base + a ].status != CHN_UNUSED )
		{
		p = &RDOS_chans[ RDOS_chan_base + a ] ;
		if ( (b % 20) == 0 )
			{
			printf( "<more...> " ) ;
		//###	tty_gchar( 0 ) ;
			printf( "\r\n" ) ;
			printf( "chan   kind  chan    tcb   name                \r\n" ) ;
			printf( "----  -----  ----  ------  --------------------\r\n" ) ;
			}
		printf( "%4d: %5s,  %4d  %6o %s \r\n",
			(unsigned) a,
			(char *)  file_tipe[ (p->kind+1) ],
			(unsigned) p->chan,
			(unsigned) p->tcb,
			(char *) p->name
			) ;
		b++ ;
		}
	}

/*----------------------------------------------------------------------*/
/*		    RDOS overlay and virtual overlay handling		*/
/*----------------------------------------------------------------------*/

/*

if virtual file then load in overlays in "extended" memory and remap
areas as needed.  Regular overlays get standard treatment.  Virtual
overlays areas may be modified, which can be used (viciously) by
programmers to to clever and tricky things.  V.O.s are not reloaded
after the initial overlay open call!

virtual overlays are "closed" if a swap, chain or [e]rtn is done, and
must be reopened if they are to be used later.

Be sure to add a virtual overlay memory release call in 'RDOS_cleanup_level'
when this is finally implemented.

char * ov_vnodes [ OV_MAX ] ; 


PRIVATE VOID ov_virtual ( VOID_PROTO )
	{
	}


PRIVATE VOID ov_open ( VOID_PROTO )
	{
	open file
	for each overlay area
	    if area is virtual
		{
		allocate extended memory - 1 block in logical, (N-1) in xmem
		read logical and swap
		read xmem and swap
		set table ov_vnode[node] = malloc'ed memory
		}
	}


PRIVATE VOID ov_load ( VOID_PROTO )
	{
	if ( virtual )
		{
		if ! valid
			error
		if not same ov_num or TOVLD
		    if not zero
			{
			calc ovlay size (upped to 2048)
			calc xmem area
			calc logical mem area
			exchange original "page zero"
			exchange two new areas
			set new ov_num
			}
		clear bits ;
		}
	else
		{
		do standard processing
		}
	}


PRIVATE VOID ov_reset ( VOID_PROTO )
	{
	for each ov_vnode
	    if ( set )
		free ( )
	ov_init() ;
	}

PRIVATE VOID ov_init ( VOID_PROTO )
	{
	for each ov_node
		clear
	}
 */


	/*--------------------------------------------------------------*/
	/*			      RDOS_mem				*/
	/*--------------------------------------------------------------*/

static void RDOS_mem( void )
	{
	SET_AC(0, HMA) ;
	SET_AC(1, mem[ USTNM ]) ;
	}


	/*--------------------------------------------------------------*/
	/*			      RDOS_memi				*/
	/*--------------------------------------------------------------*/

static void RDOS_memi( void )
	{
	register S_word		i ;

	i = (S_word) (mem[USTNM] + AC0) ;
	if ( i <= (HMA + 1) )
		{ SET_AC(1, mem[USTNM] = i) ; }
	else
		{ error_code = ERMPR ; }
	}


		/*----------------------------------------------*/
		/*		      RDOS_debl			*/
		/*----------------------------------------------*/

	static void RDOS_debl( void )
		{
		int		i ;

		i = AC0 ;
		if ( AC0 > 077 )
			{ error_code = ERDNM ; }
		}
		

		/*----------------------------------------------*/
		/*		      RDOS_ddis			*/
		/*----------------------------------------------*/

	static void RDOS_ddis( void )
		{
		int		i ;

		i = AC0 ;
		if ( AC0 > 077 )
			{ error_code = ERDNM ; }
		}




//%%%%%%%%%%%

	/*==============================================================*/
	/*			       rdos_term			*/
	/*==============================================================*/

PUBLIC int rdos_term( void )
	{
	if ( rdos_stats )
		{ RDOS_displaystats() ; }
	return ( 0 ) ;
	}



static char * date_override	= NULL ;

#ifdef	_NOT_HERE_

		/*----------------------------------------------*/
		/*		    RDOS_cfg_table		*/
		/*----------------------------------------------*/

static CfgEntry RDOS_cfg_table[] =
	CFG_TABLE_BEGIN

	CFG_SECTION( "[RDOS]" )
	CFG_STRPTR(	"PROGRAM"	, rdos_program		, CFG_O_OPTIONAL	)
	CFG_STRPTR(	"MDIR"		, rdos_mdir		, CFG_O_OPTIONAL	)
	CFG_STRPTR(	"MPATH"		, rdos_mpath		, CFG_O_OPTIONAL	)
	CFG_STRPTR(	"PROGRAMPATH"	, rdos_prog_path	, CFG_O_OPTIONAL	)
	CFG_STRPTR(	"DATAPATH"	, rdos_data_path	, CFG_O_OPTIONAL	)
	CFG_STRPTR(	"PATH"		, rdos_path		, CFG_O_OPTIONAL	)
	CFG_STRPTR(	"DIRPATH"	, rdos_dir_path		, CFG_O_OPTIONAL	)
	CFG_STRPTR(	"PUSHDIR"	, rdos_tdir		, CFG_O_OPTIONAL	)
	CFG_INTEGER(	"MAPDRfree"	, map_free		, CFG_O_OPTIONAL	)
	CFG_INTEGER(	"MAPDRused"	, map_used		, CFG_O_OPTIONAL	)
	CFG_STRPTR(	"DATE"		, date_override		, CFG_O_OPTIONAL	)
	CFG_INTEGER(	"lineMaxIn"	, rdos_rdlMax		, CFG_O_OPTIONAL	)
	CFG_INTEGER(	"lineMaxOut"	, rdos_wrlMax		, CFG_O_OPTIONAL	)

	CFG_INTEGER(	"rdl.Swap"	, rdos_rdlSwap		, CFG_O_OPTIONAL	)

	CFG_INTEGER(	"linkMode"	, rdos_link_mode	, CFG_O_OPTIONAL	)
	CFG_BOOLEAN(	"createTimeUTC"	, createTimeUTC		, CFG_O_OPTIONAL	)
	CFG_BOOLEAN(	"UFTmodTime"	, UFTmodTime		, CFG_O_OPTIONAL	)
	CFG_BOOLEAN(	"trace"		, rdos_trace		, CFG_O_OPTIONAL	)
	CFG_BOOLEAN(	"TTO_device"	, RDOS_DG_tto		, CFG_O_OPTIONAL	)
	CFG_BOOLEAN(	"LogFirst"	, rdos_xfirst		, CFG_O_OPTIONAL	)
	CFG_BOOLEAN(	"statistics"	, rdos_stats		, CFG_O_OPTIONAL	)
	CFG_BOOLEAN(	"ExecNative"	, rdos_execnative	, CFG_O_OPTIONAL	)
	CFG_BOOLEAN(	"foreground"	, rdos_foreground	, CFG_O_OPTIONAL	)
//###	CFG_BOOLEAN(	"mode"		, rdos_mode		, CFG_O_OPTIONAL	)
	CFG_BOOLEAN(	"break"		, rdos_breakthru	, CFG_O_OPTIONAL	)
	CFG_INTEGER(	"PID"		, rdos_pid		, CFG_O_OPTIONAL	)
	CFG_BOOLEAN(	"localTime"	, rdos_localtime	, CFG_O_OPTIONAL	)
	CFG_BOOLEAN(	"localDay"	, rdos_localday		, CFG_O_OPTIONAL	)
	CFG_BOOLEAN(	"multiTask"	, rdos_multitask	, CFG_O_OPTIONAL	)

	CFG_TABLE_END

#endif	// _NOT_HERE_


		/*----------------------------------------------*/
		/*		  rdos_init_error		*/
		/*----------------------------------------------*/

	static void rdos_init_error( char * msg )
		{
		init_error( "RDOS initialization error: %s", msg ) ;
		}


extern	DEVICE 	tti_dev ;
extern	DEVICE 	rtc_dev ;

	/*==============================================================*/
	/*			       rdos_init			*/
	/*==============================================================*/

PUBLIC t_stat rdos_init( void /* char * fileName */)
	{
	register int	a ;

	/*--------------------------------------------------------------*/
	/*  Initialize RDOS subsystem.					*/
	/*	must be called AFTER CPU info has been set up		*/
	/*								*/
	/*	clear system call statistics,				*/
	/*	file I/O channel structures				*/
	/*								*/
	/*  WARNING:	modifies 'PC' and 'saved_PC'			*/
	/*--------------------------------------------------------------*/

	/*  (init all user + DCH maps to logical = physical)  */

	if (rdos_dev.flags & DEV_DIS)
		{
		rdos_mode = -1 ;			// RDOS mode not (or no longer) active
		return ( SCPE_OK ) ;
		}
	// TTI
	// TTO
	// RTC
	{
	DEVICE *	devp ;

	devp = &tti_dev ;
	devp->reset(devp) ;
	sim_cancel(devp->units) ;
	devp = &rtc_dev ;
	devp->reset(devp) ;
	sim_cancel(devp->units) ;
	}

	// set RDOS mode indicator [fake address of unmapped RDOS request handler]
	// last location of memory is our fake RDOS mode indicator

	rdos_mode = (mem_size > 077777)			// user may change memory size!
			? 077777			// (0 - 32 KW logical size)
			: (mem_size - 1) ;

	HMA = rdos_mode - 1 ;				// Highest user address available

	if (rdos_mode_inited)
		{ return ( SCPE_OK ) ; }		// already initialized!

	memset( (char *) &scl_call_stats[0], (unsigned) 0, (unsigned) sizeof(scl_call_stats) ) ;
	memset( (char *)  &io_call_stats[0], (unsigned) 0, (unsigned) sizeof( io_call_stats) ) ;
	memset( (char *) &svc_call_stats[0], (unsigned) 0, (unsigned) sizeof(svc_call_stats) ) ;

//###	rdos_trace_fp = stderr ;

	/*
	** set our environment word to default value but
	** let user override default value.
	**
	** Default value is unmapped { Eclipse | Eclipse S/120 | Nova | Nova 3[or 4] } RDOS system.
	*/
	if (rdos_env == 0)
		{
		rdos_env = ENRDOS
		         | ((CPU_IS_ECLIPSE_S120) ? ENMIC : 0)
		         | ((CPU_IS_ANY_ECLIPSE ) ? ENUEC :
			    (CPU_IS_NOVA_3_OR_4 ) ? ENUN3
			                          : ENUNV ) ;
		}
		
//###	if (fileName != NULL)
//###	    if (cfg_process(fileName,RDOS_cfg_table))
//###		{ rdos_init_error( cfg_errorStr(cfg_lastError()) ) ; }

	if (date_override)
		{
		int		m, d, y ;

		if (strdate(date_override,&m,&d,&y))
			{ rdos_init_error( "bad date specification" ) ; }

		free( date_override ) ;
		date_override = NULL ;
		rdos_date = (m << 24)
			  | (d << 16)
			  | (y - 1968) ;
		}

	/*  RDOS Statistics file or channel?  */
	/* check for successful mallocs  */
	/*  if not, rdos_term and exit */
	/*  dynamic RDOS channels, eh?  */

	for ( a = 0 ; a < RDOS_TOTAL_CHANS ; a++ )
		{ RDOS_chans[a].status = RDOS_chans[a].chan = CHN_UNUSED ; }

	dir_setup() ;		/*  init the directory subsystem  */
	if (rdos_trace) { toggle_trace() ; }

	rdos_pid = getpid() ;
	if (rdos_tdir == NULL)
		{
		char *	p ;

		p = getenv( "TMP" ) ;
		if (p != NULL)
			{
			a = strlen( p ) ;
			rdos_tdir = malloc( a + 2 ) ;
			if (rdos_tdir == NULL)
				{ init_error( "error allocating 'TMP' directory name: '%s'", p ) ; }
			strcpy( rdos_tdir, p ) ;
			if ((p[a-1] != '\\') && (p[a-1] != '/'))
				{ strcat( rdos_tdir, "/" ) ; }
			}
		}

	PHYS_WRITE( 00000, 063077 ) ;			/* HALT in location 0 to trap errant user program? */
	PHYS_WRITE( 00001, 077777 ) ;			/* show we are unmapped system [interrupt handler pointer] */
	PHYS_WRITE( 00002, rdos_mode ) ;		/* 'address' of unmapped RDOS request handler */
	PHYS_WRITE( USTP , 000400 ) ;			/* point to unmapped background UST */
	PHYS_WRITE( USTRV, 000000 ) ;			// set as background
	saved_PC  = PHYS_READ( USTSA ) ;
	a = (PHYS_READ(USTCH) >> 8) & 0xFF ;
	if (a > 1)					// Warning: more than one (1) task
		{ printf( "\r\n    >>> WARNING: program may have %d tasks <<< \r\n", a ) ; }
	if (saved_PC > HMA)
		{
		printf( "\r\n    >>> ERROR: PC [%6o] beyond HMA [%6o] <<< \r\n", saved_PC, HMA ) ;
		return ( SCPE_STOP ) ;
		}
	if (rdos_init_ac2)				// initial CLI.CM option
		{ PHYS_WRITE(  PHYS_READ(USTCT) + TAC2, rdos_init_ac2 ) ; }
	rdos_mode_inited = TRUE ;
	return ( SCPE_OK ) ;
	}	/*  end of 'rdos_init'  */



/*
	trap_inst( void )
		entered from CPU trap interrupt

		return:	resume execution of hardware trap instruction
			execute next instruction (@PC)
			exit to VC/SCP

		CPU state accessible
			CPU type (unmapped [?], Nova 840, Nova 3, Nova 4, Eclipse, MV)
			register (PC, AC0..AC3, Carry, etc.)
		memory accessible (current memory state, including memory map (w/o protection))

		DG-OS knowledge 
			RDOS (DG/RDOS, DISCOS, NanOS, GE, etc.)
			MP/OS
			[MP/AOS]
			AOS
		host OS

	VC/SCP 
		set/show modifiers
		set/show state
		load/save programs
		load/save memory state


"trap"
	Nova 840 NIOC instruction
	Nova 3 SVC
	Nova 4 SVC
	Eclipse SVC
	Eclipse SCL
	MV ???

	transparent
		no OS emulation active,
		processing hardware instruction
	handle hardware trap
		OS emulation active
		execute next hardware instruction
	terminate emulation
		something going on
		exit emulation  (enter VC)

derived from RDOS/Sim in 1981

  feature possibilities

	single task
	multi task

	line read/write options
		7/8 bit (RDOS rev 7.2 change)
		<CR>/<LF> conversion
	native shell support
	searchlist/path options
	time/date options
	Nova 840, Nova 3, Nova 4, Eclipse support
	direct mag tape support
	extended memory (VMEM) support
	system call tracing
	system call statistics
	directory/disk/partition emulations
	file name translation
	DG D200 terminal emulation
	QTY emulation
	overlay/virtual overlay handling
	console I/O
	push/pop levels
	LEF mode support
	User device interrupts
	User RTC interrupts
	foreground/background
	initial user program load
	file system link support
	read/write common

    possible OSes
	RDOS
		RDOS, ZRDOS, NANOS, NANOS/MV, DISCOS, DG/RDOS, GE RDOS, MV/RDOS
	AOS support
	MP/OS


CPU type
	Nova [mapped 3/D or 4/X]
	Eclipse (what type though?  RDOS environment word)
	[MV]
Operating System supported
	[URDOS 7.6 - if JMP/JSR @ 2 test supported]
	NRDOS 7.6
	DG/RDOS 3.0
	MV/RDOS
	Nanos
	Discos
	MP/OS
	AOS
	[
memory
accumulators

OS parameters
	SVC/SCL calls
	OS system calls
	error codes

minimum
	NRDOS 7.6
	single-task

*/


/*
Unmapped RDOS

	user program setup

		(loc 1)		> 1 (interrupt handler address)
		(loc 2)		address of RDOS call
		(USTP : 12)	Pointer to UST: 0400 = BG UFT, 042063 <or some number> = FG UFT
		(USTRV: 422)	RDOS environment word

	user program request

	INTDS
	AC2 	0 - 14(8)	OS service call
				0 = idle, 1 = idle with waiting TCBs,
				> 1 service call of some type
		> 14(8)		TCB address with system call

	if (os_mode)
	    if (PC == os_address)
		{ execute system call ; continue }

use nova_cpu 'put_byte()' and 'get_byte()' routines for endian compatibility

*/

//%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
// Globals used
//
// S_word
//
// AC0, AC1, AC2, AC3
// SET_PC
// SET_AC
// mem[1]
// CPU_IS_ANY_ECLIPSE
// NEW_CLEAR_CARRY
// NEW_SET_CARRY
// vc_error()
// mmpu_status
// VC_RUN

		/*----------------------------------------------*/
		/*		RDOS system call stuff		*/
		/*----------------------------------------------*/


#define	SCL_CALL_MAX	 61
#define	IO_CALL_MAX	 53

#define	RDOS_PUSH_MAX	  5		/*  maximum # push levels	*/
#define	RDOS_CHAN_MAX	 64		/*  maximum channels/push level	*/
#define	RDOS_TOTAL_CHANS	(RDOS_PUSH_MAX * RDOS_CHAN_MAX)



//### S_word	ctcb		= 0 ;		/*  current SYSCALL TCB		*/
//### S_word	HMA		= 077777 ;	/*  assume 32KW system (even	*/
					/*  though we may support 64KW)	*/
//### S_int	io_chan		= -1 ;

//###static	FILE *	rdos_trace_fp	= NULL ;	/*  local trace file *	*/

//### static	int32	error_code ;
//### static	int32	RDOS_chan ;


typedef struct
	{
	S_word		tcb ;
	S_word		o_tpc ;
	S_word		o_ac0 ;
	S_word		o_ac1 ;
	S_word		o_ac2 ;
	S_word		o_ac3 ;
	unsigned int	syscall ;
	unsigned int	rdos_chan ;
	unsigned int	status ;
	unsigned int	error_code ;
	}  SYS_CALL ;


static	SYS_CALL	sys_call ;
//### static	SYS_CALL *	callp	= &sys_call ;

#ifdef	_NOT_HERE_

#define	STR_TO_USER		str_to_user
#define	STR_FROM_USER		str_from_user
#define	MEM_TO_USER		mem_to_user
#define	MEM_FROM_USER		mem_from_user
#define	MEM_SET_USER		mem_set_user


			/*------------------------------*/
			/*	    str_to_user		*/
			/*------------------------------*/

		static char * str_to_user ( S_word dst, char * src )
			{
			register char *		s ;
			register S_word		d ;
			int			a ;

			for ( s = src, d = dst, a = 0 ; (put_byte(d,*s) != EOS) && (a < STRING_SIZE) ; a++, d++, s++ )
				;
			return ( src ) ;
			}


			/*------------------------------*/
			/*	    str_from_user	*/
			/*------------------------------*/

		static char * str_from_user ( char * dst, S_word src )
			{
			register char *		d ;
			register S_word		s ;
			int			a ;

			for ( s = src, d = dst, a = 0 ; ((*d=get_byte(s)) != EOS) && (a < STRING_SIZE) ; a++, s++, d++ )
				;
			return ( dst ) ;
			}


			/*------------------------------*/
			/*	    mem_to_user		*/
			/*------------------------------*/

		PUBLIC char * mem_to_user ( S_word dst, char * src, S_word cnt )
			{
			register char *		s ;
			register S_word		d ;

			for ( s = src, d = dst ; (cnt--) != 0 ; put_byte( (d++), *(s++) ) )
				;
			return ( src ) ;
			}


			/*------------------------------*/
			/*	    mem_from_user	*/
			/*------------------------------*/

		PUBLIC char * mem_from_user ( char * dst, S_word src, S_word cnt )
			{
			register char *		d ;
			register S_word		s ;

			for ( s = src, d = dst ; (cnt--) != 0 ; *(d++) = get_byte( (s++) ) )
				;
			return ( dst ) ;
			}


			/*------------------------------*/
			/*	    mem_set_user	*/
			/*------------------------------*/

		PUBLIC char * mem_set_user ( S_word dst, S_word val, S_word cnt )
			{
			register S_word		d ;

			for ( d = dst ; (cnt--) != 0 ; put_byte( (++d), (char)val ) )
				;
			return (  ((char*)((char*)&mem[0])+(unsigned)dst) ) ;
			}

#endif	// _NOT_HERE_


			/*------------------------------*/
			/*	 RDOS_str_to_user	*/
			/*------------------------------*/

	static char * RDOS_str_to_user_new ( SYS_CALL * callp, S_word wdest, char * text )
		{

		if (((wdest + (S_word)(strlen(text))) >> 1) > mem[USTNM])
			{
			callp->error_code = ERMPR ;
			return ( NULL ) ;
			}
		return ( STR_TO_USER(wdest,text) ) ;
		}



			/*------------------------------*/
			/*	 RDOS_str_from_user	*/
			/*------------------------------*/

	static char * RDOS_str_from_user_new ( SYS_CALL * callp, char * dst, S_word wsrc )
		{
		/*------------------------------------------------------*/
		/*  copy text string from user memory area.		*/
		/*  Check for user memory overflow and set error_code	*/
		/*  if it occurs.					*/
		/*------------------------------------------------------*/

		if (((wsrc + 1) >> 1) > mem[USTNM])
			{
			callp->error_code = ERMPR ;
			return ( NULL ) ;
			}
		return ( STR_FROM_USER(dst,wsrc) ) ;
		}


			/*------------------------------*/
			/*	 RDOS_mem_to_user	*/
			/*------------------------------*/

	static char * RDOS_mem_to_user_new ( SYS_CALL * callp, S_word dest, char * text, S_word cnt )
		{
		if (((dest + cnt) >> 1) > mem[USTNM])
			{
			callp->error_code = ERMPR ;
			return ( NULL ) ;
			}
		return ( MEM_TO_USER(dest,text,cnt) ) ;
		}


			/*------------------------------*/
			/*	 RDOS_mem_from_user	*/
			/*------------------------------*/

	static char * RDOS_mem_from_user_new ( SYS_CALL * callp, char * dst, S_word wsrc, S_word cnt )
		{
		if (((wsrc + cnt + 1) >> 1) > mem[USTNM])
			{
			callp->error_code = ERMPR ;
			return ( NULL ) ;
			}
		return ( MEM_FROM_USER(dst,wsrc,cnt) ) ;
		}


			/*------------------------------*/
			/*	   RDOS_set_mem		*/
			/*------------------------------*/

	static char * RDOS_set_mem_new ( SYS_CALL * callp, S_word wdest, S_word val, S_word cnt )
		{
		if (((wdest + cnt + 1) >> 1) > mem[USTNM])
			{
			callp->error_code = ERMPR ;
			return ( NULL ) ;
			}
		return ( MEM_SET_USER(wdest,val,cnt) ) ;
		}




	static void dir_gdir_new( SYS_CALL * callp, Boolean master )
		{
		char *		p ;

		if (RDOS_set_mem(AC0,0,013))
			{
			p = rdos_mdir ;	/*  assume master directory wanted  */
			if (! master)
				{
				p = cur_dir ;	/*  nope - get current directory  */
				if (stricmp(cur_path,rdos_mpath) == 0)
					{ p = rdos_mdir ; }
				}
			dir_native_to_DG( p ) ;
			RDOS_str_to_user(AC0, p ) ;
			if (TRACE_RDOS)
				{ fprintf( rdos_trace_fp, " ['%s'] ", p ) ; }
			}
		}



	static void mem_call( SYS_CALL * callp )
		{
		AC0 = HMA ;
		AC1 = mem[USTNM] ;
		}


	static void memi_call( SYS_CALL * callp )
		{
		S_word		i ;

		i = (S_word) (mem[USTNM] + AC0) ;
		if ((S_word) i <= (S_word) (HMA + 1))
			{ AC1 = mem[USTNM] = i ; }
		else
			{ callp->error_code = ERMPR ; }

//###		L_word		i ;
//###		L_word		j ;
//###
//###		i = (L_word)(S_word)(mem[USTNM]) + (L_word)(S_word)(AC0) ;
//###		j = (L_word)(S_word)(HMA) + (L_word)1L ;
//###	//###	i = (S_word) (mem[USTNM] + AC0) ;
//###		if (i <= j)
//###			{ AC1 = mem[USTNM] = i ; }
//###		else
//###			{ callp->error_code = ERMPR ; }
		}


	static void debl( SYS_CALL * callp )
		{
		if (AC0 > 077 )
			{ callp->error_code = ERDNM ; }
		}


	static void ddis( SYS_CALL * callp )
		{
		if (AC0 > 077 )
			{ callp->error_code = ERDNM ; }
		}

// overrides
// static	int32	rdos_localtime	= 0 ;
//static	int32	rdos_date	= 0 ;
// static	int32	rdos_localday	= 0 ;


	static void rdos_gtod( SYS_CALL * callp )
		{
		time_t		clock ;
		struct tm *	stime ;

		/*------------------------------------------------------*/
		/*			.GTOD				*/
		/*							*/
		/*  Notes:	Option to use UTC or local time	to	*/
		/*		handle confusion or problems with local	*/
		/*		time assumptions/conversions.		*/
		/*------------------------------------------------------*/

		clock = time( NULL ) ;
		stime = rdos_localtime ? localtime( &clock ) : gmtime( &clock ) ;
		AC2   = (S_word) stime->tm_hour ;
		AC1   = (S_word) stime->tm_min ;
		AC0   = (S_word) stime->tm_sec ;
		}


	static void rdos_gday( SYS_CALL * callp )
		{
		time_t		clock ;
		struct tm *	stime ;

		/*------------------------------------------------------*/
		/*			.GDAY				*/
		/*							*/
		/*  Notes:	Y2K stuff still returns year - 1900	*/
		/*		minus 68 in AC2.			*/
		/*							*/
		/*		Option to use UTC or local time	to	*/
		/*		handle confusion or problems with local	*/
		/*		time assumptions/conversions.		*/
		/*							*/
		/*		AC0	day				*/
		/*		AC1	month				*/
		/*		AC2	year (- 1968)			*/
		/*------------------------------------------------------*/

		if (rdos_date != -1)
			{
			AC0 = (S_word) ((rdos_date >> 24) & 0x00FF) ;
			AC1 = (S_word) ((rdos_date >> 16) & 0x00FF) ;
			AC2 = (S_word) ( rdos_date        & 0xFFFF) ;
			}
		else
			{
			clock = time( NULL ) ;
			stime = (rdos_localday)? localtime( &clock ) : gmtime( &clock ) ;
			AC0 = (S_word) (stime->tm_mday) ;
			AC1 = (S_word) (stime->tm_mon + 1) ;	/*  0 based results  */
			AC2 = (S_word) (stime->tm_year - 68) ;
			}
		}


	static void rdos_sday( SYS_CALL * callp )
		{
		int	d, m, y ;

		/*------------------------------------------------------*/
		/*			.SDAY				*/
		/*							*/
		/*  Notes:	Y2K stuff still returns year - 1900	*/
		/*		minus 68 in AC2.			*/
		/*							*/
		/*		Set [override] current system date to	*/
		/*		that specified in AC0/AC1/AC2.		*/
		/*							*/
		/*		AC0	day				*/
		/*		AC1	month (Jan=1...Dec=12)		*/
		/*		AC2	year (- 1968)			*/
		/*------------------------------------------------------*/

		d = AC0 ;
		m = AC1 ;
		y = AC2 ;
		if ((m > 12) || (m < 1) || (d > 31) || (d < 1) || (y > 200) || (y < 0))
			{ error_code = ERTIM ; }
		else
			{
			rdos_date = (d << 24)
				  | (m << 16)
				  | (y      ) ;
			}
		}


	static void RDOS_delay( void )
		{
		time_t		this, last ;
		int		d ;

		d = ((AC1 & 0xFFFF) + 9) / 10 ;
		last = time(NULL) ;
		do	{
			if (last != (this=time(NULL)))
				{
				--d ;
				last = this ;
				}
			}
		    while ( d ) ;
		}



	void vmem( void )
		{
		error_code = ERICM ;
	//###	SET_AC(0, 32 /* rdos_remappages */ ) ;
		}

	void mapdf( void )
		{
		error_code = ERICM ;
		}



#define	CALL_OK		break ;
#define	CALL_ILLEGAL	error_code = ERICM ;  break ;  /* callp->error_code = ERICM */


static	uint32	last_call_num ;
static	char *	last_call_name ;


static int scl_call( SYS_CALL * callp )
	{
	uint32	call	= callp->syscall & 0x00FF ;
	char *	p	= "illegal SCL" ;

	if (call < SCL_CALL_MAX)
		{
		/*  maintain some trace and statistics information*/
		scl_call_stats[call]++ ;
		p = scl_call_names[call] ;
		}
	last_call_num	= call ;
	last_call_name	= p ;
	if (TRACE_RDOS) { fprintf( rdos_trace_fp, "[%2d] %-7s ", (unsigned) call, p  ) ; }
	switch (call)
		{
	case  0:  /* .GHRZ  */	AC0 = 1 ; /* 10 Hz [user-defined?] */	break ;
	case  1:  /* .DUCLK */	CALL_ILLEGAL
	case  2:  /* .RUCLK */	CALL_ILLEGAL
	case  4:  /* .STOD  */	CALL_ILLEGAL ;				break ;
	case  3:  /* .GTOD  */	rdos_gtod(callp) ;			break ;
	case  5:  /* .SDAY  */	rdos_sday(callp) ;			break ;
	case  6:  /* .GDAY  */	rdos_gday(callp) ;			break ;
	case  7:  /* .IDEF  */  	CALL_ILLEGAL
	case  8:  /* .IRMV  */  	CALL_ILLEGAL
	case  9:  /* .SPKL  */	CALL_OK
	case 10:  /* .SPDA  */	CALL_OK
	case 11:  /* .SPEA  */	CALL_OK
	case 12:  /* .RSTAT */	RDOS_stat( TRUE ) ;			break ;
	case 13:  /* .CPART */	dir_cdir ( (AC1 & 0xFFFF) ) ;		break ;
	case 14:  /* .CDIR  */	dir_cdir (            -1  ) ;		break ;
	case 15:  /* .LINK  */	RDOS_link() ;				break ;
	case 16:  /* .EQIV  */	CALL_ILLEGAL
	case 17:  /* .GDIR  */	dir_gdir ( FALSE ) ;			break ;
	case 18:  /* .SYSI  */	CALL_ILLEGAL	// (should be CALL_OK?)
	case 19:  /* .WCHAR */	CALL_ILLEGAL	// [Nanos .LPART system call]
	case 20:  /* .ICMN  */	CALL_ILLEGAL
	case 21:  /* .WRCMN */	CALL_ILLEGAL
	case 22:  /* .RDCMN */	CALL_ILLEGAL
	case 23:  /* .ODIS  */	RDOS_intsok = FALSE ;			break ;
	case 24:  /* .OEBL  */	RDOS_intsok = TRUE ;			break ;
	case 25:  /* .DEBL  */	debl(callp) ;				break ;
	case 26:  /* .DDIS  */	ddis(callp) ;				break ;
	case 27:  /* .RDOPR */	CALL_ILLEGAL
	case 28:  /* .WROPR */	CALL_ILLEGAL
	case 29:  /* .STMAP */	CALL_ILLEGAL
	case 30:  /* .GCIN  */	RDOS_str_to_user(AC0,"$TTI") ;		break ;
	case 31:  /* .GCOUT */	RDOS_str_to_user(AC0,"$TTO") ;		break ;
/*?*/	case 32:  /* .STAT  */	RDOS_stat( FALSE ) ;			break ;
	case 33:  /* .ECLR  */	RDOS_clear() ;				break ;
	case 34:  /* .TCRET */	RDOS_create( -1, (AC2 & 0xFFFF) ) ;	break ;
	case 35:  /* .TCRND */	RDOS_create( -1, (AC2 & 0xFFFF) ) ;	break ;
	case 36:  /* .TCONN */	RDOS_create( (AC1 & 0xFFFF), (AC2 & 0xFFFF) ) ;	break ;
	case 37:  /* .FGND  */	AC0 = 0 ; AC1 =  ((S_word) (rdos_push_level + 1)) ;
					// if ( rdos_foreground )
					// 	{ SET_AC(0, (S_word) -1) ;  SET_AC(1, AC(1) + 5) ; }
										break ;
	case 38:  /* .GMEM  */	CALL_ILLEGAL	// gmem() ;		break ;
	case 39:  /* .SMEM  */	CALL_ILLEGAL	// smem() ;		break ;
	case 40:  /* .BOOT  */	CALL_ILLEGAL	// rdos_boot_new() ;	break ;
	case 41:  /* .MDIR  */	dir_gdir( TRUE ) ;			break ;
	case 42:  /* .GCHN  */	RDOS_gchn() ;				break ;
	case 43:  /* .ULNK  */	RDOS_unlink() ;				break ;
	case 44:  /* .WRPR  */	CALL_ILLEGAL	// CALL_OK
	case 45:  /* .WREBL */	CALL_ILLEGAL	// CALL_OK
	case 46:  /* .GSYS  */	RDOS_str_to_user(AC0,"RDOS" ) ;		break ;
	case 47:  /* .OVRP  */	CALL_ILLEGAL
	case 48:  /* .ABTC  */	CALL_ILLEGAL	// RDOS_abtc() ;
	case 49:  /* .GMCA  */	CALL_ILLEGAL
	case 50:  /* .SECI  */	CALL_OK
	case 51:  /* .RHIST */	CALL_ILLEGAL	// CALL_OK
	case 52:  /* .SHIST */	CALL_ILLEGAL	// CALL_OK
	case 53:  /* .RDSW  */	AC0 = SR ;				break ;	/*  get CPU register  */
	case 54:  /* .VMEM  */	vmem() ;				break ;
	case 55:  /* .MAPDF */	mapdf() ;				break ;
	case 56:  /* .TUON  */	CALL_OK
	case 57:  /* .TUOF  */	CALL_OK
	case 58:  /* .INTAD */	CALL_ILLEGAL	// RDOS_intad() ; break ;
	case 59:  /* .IINFOS*/	CALL_ILLEGAL
	case 60:  /* .CONN  */	RDOS_create( (AC1 & 0xFF), -1 ) ;	break ;
	default:  /*  What? */	CALL_ILLEGAL
		}
	return ( 0 ) ;
	}



static int io_call( SYS_CALL * callp )
	{
	uint32	subcall		= (callp->syscall >> 8) & 0x00FF ;
	char *	p		= "illegal I/O call" ;

	RDOS_chan = callp->syscall & 0xFF ;		//### through transition
	if (RDOS_chan == 077)
		{ RDOS_chan = AC2 & 0x00FF ; }
	callp->rdos_chan = RDOS_chan ;

//###	if ((callp->rdos_chan = (callp->syscall & 077)) == 077)
//###		{ callp->rdos_chan = AC2 & 0xFF ; }

	if (callp->rdos_chan >= RDOS_CHAN_MAX)
		{
		callp->error_code = ERFNO ;	/*  illegal chan #  */
		return ( SCPE_OK ) ;
		}

	if (subcall < IO_CALL_MAX)
		{
		/*  maintain some trace and statistics information*/

		io_call_stats    [subcall] ++ ;
		p = io_call_names[subcall] ;
		}

	last_call_num	= subcall ;
	last_call_name	= p ;

	if (TRACE_RDOS)	{ fprintf( rdos_trace_fp, "[%2d] .%-7s %o ", (unsigned) subcall, p, (unsigned) RDOS_chan  ) ; }
	switch (subcall)
		{
	case  0:  /* .CREATE */	RDOS_create( -1, -1 ) ;			break ;
	case  1:  /* .DELETE */	RDOS_delete() ;				break ;
	case  2:  /* .RENAME */	RDOS_rename() ;				break ;
	case  3:  /* .MEM    */	mem_call(callp) ;			break ;
	case  4:  /* .BREAK  */	CALL_ILLEGAL	// rdos_break() ;	break ;
	case  5:  /* .RLSE   */	dir_rlse () ;				break ;
	case  6:  /* .DIR    */	dir_dir() ;				break ;
	case  7:  /* .EXEC   */	RDOS_exec() ;				break ;
	case  8:  /* .INIT   */	dir_init() ;				break ;
	case  9:  /* .RTN    */	rdos_rtn( FALSE ) ;			break ;
	case 10:  /* .RESET  */	RDOS_reset() ;				break ;
	case 11:  /* .RDB    */	RDOS_xblk( FALSE ) ;			break ;
	case 12:  /* .WRB    */	RDOS_xblk( TRUE  ) ;			break ;
	case 13:  /* .ERTN   */	rdos_rtn( TRUE ) ;			break ;
	case 14:  /* .CRAND  */	RDOS_create( -1, -1 ) ;			break ;
	case 15:  /* .GCHAR  */	RDOS_gchar() ;				break ;
	case 16:  /* .PCHAR  */	RDOS_pchar() ;				break ;
	case 17:  /* .DELAY  */	RDOS_delay() ;				break ;
	case 18:  /* .MEMI   */	memi_call(callp) ;			break ;
	case 19:  /* .ROPEN  */	RDOS_open( rdos_data_path, rdos_path );	break ;
	case 20:  /* .OVOPN  */	RDOS_open( rdos_prog_path, rdos_path );	break ;
	case 21:  /* .APPND  */	RDOS_appnd() ;				break ;
	case 22:  /* .CHATR  */	RDOS_chatr() ;				break ;
	case 23:  /* .GTATR  */	RDOS_gtatr() ;				break ;
	case 24:  /* .OPEN   */	RDOS_open( rdos_data_path, rdos_path );	break ;
	case 25:  /* .CLOSE  */	RDOS_close() ;				break ;
	case 26:  /* .RDS    */	RDOS_rds() ;				break ;
	case 27:  /* .RDL    */	RDOS_rdl() ;				break ;
	case 28:  /* .RDR    */	RDOS_xrec(FALSE) ;			break ;
	case 29:  /* .WRS    */	RDOS_wrs() ;				break ;
	case 30:  /* .WRL    */	RDOS_wrl() ;				break ;
	case 31:  /* .WRR    */	RDOS_xrec(TRUE) ;			break ;
	case 32:  /* .OVLOD  */	RDOS_ovload() ;				break ;
	case 33:  /* .CCON   */	RDOS_create( (AC1 & 0xFFFF), -1 ) ;	break ;
	case 34:  /* .SCALL  */	CALL_ILLEGAL		// ?WTF, over?
	case 35:  /* .EXFG   */	CALL_ILLEGAL		// exec_fg_bg( TRUE ) ;	break ;
	case 36:  /* .INFOS  */	CALL_ILLEGAL
	case 37:  /* .OINFOS */	CALL_ILLEGAL
	case 38:  /* .MTDIO  */	CALL_ILLEGAL		// RDOS_mtdio() ;				break ;
	case 39:  /* .SPOS   */	RDOS_spos() ;				break ;
	case 40:  /* .GPOS   */	RDOS_gpos() ;				break ;
	case 41:  /* .EOPEN  */	RDOS_open( rdos_data_path, rdos_path );	break ;
#ifdef	WHAT_TH_
	case 42:  /*  .MTOPD (sometimes break ; // also called .TOPEN)   */
					break ; // RDOS_topen() ;		break ;
#endif
	case 42:  /* .TOPEN  */	RDOS_open( rdos_data_path, rdos_path ); break ;
	case 43:  /* .CHLAT  */	RDOS_chlat() ;				break ;
	case 44:  /* .CHSTS  */	RDOS_chsts() ;				break ;
	case 45:  /* .EXBG   */	CALL_ILLEGAL	// exec_fg_bg( FALSE );	break ;
	case 46:  /* .UPDATE */	RDOS_update() ;				break ;
	case 47:  /* .PINFOS */	CALL_ILLEGAL
	case 48:  /* .XXXX   */	CALL_ILLEGAL
	case 49:  /* .EWRB   */	CALL_ILLEGAL	// remap_ewrb()
	case 50:  /* .ERDB   */	CALL_ILLEGAL	// remap_erdb()
	case 51:  /* .POPEN  */	CALL_ILLEGAL	// RDOS_open( rdos_data_path, rdos_path ) ;	break ;
	case 52:  /* .MOUNT  */	CALL_ILLEGAL	// RDOS_mount( rdos_data_path, rdos_path ) ;	break ;
	default:  /*  What?  */	CALL_ILLEGAL	// ?WTF, over?
		}
	return ( SCPE_OK ) ;
	}



		char * trace_octal( S_word v )
			{
			static char	buff[13] ;

			sprintf( buff, "%06o", (unsigned) v ) ;
			return ( &buff[0] ) ;
			}


	static void trace_call( SYS_CALL * callp )
		{
		if (callp)
		    if (TRACE_RDOS) /* (or per-task trace option) */
			{
			/*------------------------------------------------------*/
			/*  Post system-call trace information wanted...	*/
			/*------------------------------------------------------*/

			fflush( stdout ) ;
			if ( 1 )
				{
				fprintf( rdos_trace_fp, " status: %3d / %3d, %s  chans: %3d / %3d  \r\n", errno, callp->error_code,
					(callp->error_code != -1) ? "<error>" : "", RDOS_chan, RDOS_os_chan ) ;
				fprintf( rdos_trace_fp, "              PC: %06o   AC0: %06o   AC1: %06o   AC2: %06o   TCB: %06o \r\n",
					(unsigned) ( mem[ mem[USTCT] + TPC ] >> 1 ), (unsigned) callp->o_ac0, (unsigned) callp->o_ac1, (unsigned) callp->o_ac2, (unsigned) mem[USTCT] ) ;
				if ( 1 ) //%%% (callp->o_ac0 != AC0) || (callp->o_ac1 != AC1) || (callp->o_ac2 != AC2) )
					{
					fprintf( rdos_trace_fp, "                                %s",
						(callp->o_ac0 == AC0) ? "......" : trace_octal( AC0 ) ) ;
					fprintf( rdos_trace_fp, "        %s",
						(callp->o_ac1 == AC1) ? "......" : trace_octal( AC1 ) ) ;
					fprintf( rdos_trace_fp, "        %s \r\n",
						(callp->o_ac2 == AC2) ? "......" : trace_octal( AC2 ) ) ;
					}
				if (callp->tcb == 0) { fprintf( rdos_trace_fp, "        <multi-tasking call, return TCB == 0> \r\n" ) ; }
				}
			else
				{ fprintf( rdos_trace_fp, "  \r\n" ) ; 	}

			fflush( rdos_trace_fp ) ;
			}
		}



	static SYS_CALL * setup_tcb( S_word tcb )
		{
		SYS_CALL *	callp ;

		// single-task environment support only [at this time]
		// get "free" system call struct

		callp              = &sys_call ;
		callp->tcb         = tcb ;
		callp->o_tpc       = mem[tcb + TPC ] ;
		AC0 = callp->o_ac0 = mem[tcb + TAC0] ;
		AC1 = callp->o_ac1 = mem[tcb + TAC1] ;
		AC2 = callp->o_ac2 = mem[tcb + TAC2] ;
		callp->syscall     = mem[tcb + TSYS] ;
		callp->status      =  0 ;
		callp->rdos_chan   =  0 ;
		callp->error_code  = -1 ;  			// RDOS error codes are >= 0
		return ( callp ) ;
		}


	/*--------------------------------------------------------------*/
	/*			     RDOS_call				*/
	/*--------------------------------------------------------------*/

static int RDOS_call( S_word tcb )
	{
	int		result ;
	SYS_CALL *	callp ;

	result = SCPE_OK ;
	callp  = setup_tcb( tcb ) ;

//###
	ctcb       = tcb ;	// if CLI POP level this gets set to 0 since no TCB exists
	error_code = -1 ;

	last_call_num  = -1 ;
	last_call_name = "none" ;

	if (((callp->syscall >> 8) & 0x00FF) == 34)
		{
		/*------------------------------------------------------*/
		/* 			.SCL				*/
		/*------------------------------------------------------*/

		result = scl_call(callp) ;
		}
	else
		{
		/*------------------------------------------------------*/
		/*			IO call				*/
		/*------------------------------------------------------*/

		/* Multi-threaded system could start up another task at this
		** point and continue setup in local task environment...
		*/
		result = io_call( callp ) ;
		}

	if (ctcb)	// TCB still around? (Not a POP to higher level?)
		{
		/*------------------------------------------------------*/
		/*  if TCB still valid (or set), not a multi-tasking	*/
		/*  (multi-thread) call being handled, so restore info	*/
		/*  back to the calling TCB				*/
		/*------------------------------------------------------*/

		callp->error_code = error_code ;  	// RDOS error codes are >= 0
		if (callp->error_code != -1)
			{
			AC2 = callp->error_code ;
			mem[callp->tcb + TPC] -= 2 ;   // Warning: what about possible wrap-around?
			}
		mem[callp->tcb + TAC0 ]  = AC0 ;
		mem[callp->tcb + TAC1 ]  = AC1 ;
		mem[callp->tcb + TAC2 ]  = AC2 ;
		mem[callp->tcb + TPRST] &= 0x7FFF ;
		}

	if (TRACE_RDOS)
		{ trace_call( callp ) ; }
	else if ((callp->error_code != -1) && 0 /* trace_errors */)
		{
		int	last_code ;
		FILE *	last_fp ;

		last_code = callp->error_code ;
		last_fp   = rdos_trace_fp ;
		fprintf( stderr, "[%2d] %-7s ", (unsigned) last_call_num, last_call_name ) ;
		rdos_trace_fp = stderr ;
		trace_call( callp ) ;
		callp->error_code = last_code ;
		rdos_trace_fp     = last_fp ;
		}
	return ( result ) ;
	}

	/*==============================================================*/
	/*			     rdos_svc				*/
	/*==============================================================*/

int32 rdos_svc( void )
	{
	int32	result	= SCPE_OK ;		// [SimH] good status code
	S_word	tcb	= AC2 ;			// unmapped RDOS system call
						//   mapped RDOS system call: AC0
	if (! rdos_mode_inited)
		{ rdos_init() ; }		//### temporary(?) crock

	switch(tcb)
		{
	case 0:
	case 1:
		PC  = mem[USTSA] ;		// start at user TMIN/TMAX scheduler
		AC1 = 0xFFFF ;			// last TQTSK value
		break ;				// (return TOD info in next iteration)

	default:
		if (tcb < 014)
			{
			// Oops - unsupported SVC call in unmapped systems
			printf( "\r\n    >>> unsupported SVC call: 0%3o <<< \r\n", tcb ) ;
			}
		if ((tcb < 0400) || (tcb > 01773))
			{
			// not typical RDOS program TCB address...
			// could be unmapped TSS though (woohaa!)
			}
		PC     = mem[USTSA] ;			// return to user's TMIN/TMAX
		result = RDOS_call(tcb) ;		// if system call error...
		if (loc_zero != 0177777)
			{ mem[0] = loc_zero ; }
		if (rdos_exit)
	//###	    if (result == SCPE_OK)
			{
			rdos_exit = FALSE ;
			result    = SCPE_STOP ;		// enter the SCP
			}
		if (result == SCPE_OK)			// if result ok so far,
			{ result = svc_break ; }	// see if break-on-svc requested
		}
	return ( result ) ;
	}


	/*--------------------------------------------------------------*/
	/*			   rdos_boot				*/
	/*--------------------------------------------------------------*/

t_stat rdos_boot (int32 unitno, DEVICE * devp)
	{
	rdos_init() ;
	return ( SCPE_OK ) ;
	}


/*
	initrdos_mode_init
		for ( a = 0 ; a < RDOS_TOTAL_CHANS ; a++ )
			{ RDOS_chans[a].status = RDOS_chans[a].chan = CHN_UNUSED ; }
		rest of init code

	rdos_mode_enable
		if (! inited)
			rdos_mode_init
		set rdos mode
		loc  1		
		loc  2
		loc 12		FG/BG
		loc UST[USTRV]
		rdos mode address

	rdos_mode_disable
		set rdos mode address invalid (32-bit -1?)

	rdos_mode_set

		if (RDOS mode set)
			{
			if (RDOS mode not inited)
				{ init RDOS mode }
			}
		else if (RDOS mode was set)
			{
			// disable RDOS mode
			}

	rdos_mode_update() (else <do nothing>)

		if (PC == rdos_mode_address)
			{
			perform RDOS system call
			continue
			}

	SimH interface

		void rdos_mode_update()

		int32	rdos_mode_address

		extern DEVICE rdos_dev ;

*/

#ifdef	_NOT_YET_

	RDOS console [TTI] modes:

		.GCHAR
		.RDS
		.RDL

		.WRS
		.WRL
		.PCHAR


#endif	// _NOT_YET_

extern	UNIT	tti_unit ;

// UNIT tti_unit =
// 	{
// 	  UDATA (tti_svc, (UNIT_ROABLE | UNIT_IDLE | UNIT_7B | UNIT_SPACE), 0) /*### , KBD_POLL_WAIT ###*/
// 	} ;


// init keyboard task

static t_stat rdos_tti_start( void )
	{
	sim_activate(&tti_unit, tti_unit.wait) ;	/* continue poll */
	}


// keyboard task

static t_stat rdos_tti_task(UNIT *uptr)
	{
	int32 temp;

	sim_activate(uptr/* &tti_unit*/, uptr->wait /*tti_unit.wait*/) ;	/* continue poll */
	if ((temp = sim_poll_kbd ()) < SCPE_KFLAG)
		{ return temp ; }			/* no char or error? */
	uptr->buf /* tti_unit.buf */ = temp & 0177 ;
/*
	swap <CR>/<LF>

	control/A
	control/B
	control/C
	control/D
	control/F
	control/S
	control/Q
	control/X
	[control/Z?]
	control/<alpha>
	'\'
	\177
*/
	return ( SCPE_OK ) ;
	}


// term keyboard task

static t_stat rdos_tti_stop( void )
	{
	sim_cancel(&tti_unit) ;				/* deactivate unit */
	}


	/*==============================================================*/
	/*			SimH device data structures		*/
	/*==============================================================*/

	/* DOS data structures
	**
	**	rdos_dev	RDOS device descriptor
	**     [rdev_ctx]	macro/implicitly-defined device "context" block (old SimH device information block)
	**	rdos_unit	RDOS unit descriptor
	**	rdos_reg	RDOS register list
	*/


static UNIT rdos_unit =
	{
	UDATA( NULL, 0, 0 ), 0
	} ;


static REG rdos_regs[] =
	{
	{ ORDATAD(RDOS.MODE	, rdos_mode	 , 32, "Unmapped RDOS emulation" ) },
	{ DRDATA( MAP.FREE	, map_free	 , 32 ), PV_LEFT },
	{ DRDATA( MAP.USED	, map_used	 , 32 ), PV_LEFT },
	{ DRDATA( RDL.MAX	, rdos_rdlMax    , 32 ), PV_LEFT },
	{ DRDATA( WRL.MAX	, rdos_wrlMax    , 32 ), PV_LEFT },
	{ ORDATA( LINE.RMASK	, rdos_rdlMask   , 32 ), PV_LEFT },
	{ ORDATA( LINE.WMASK	, rdos_wrlMask   , 32 ), PV_LEFT },
	{ ORDATA( LINE.WTABS	, rdos_wrlTabs   , 32 ), PV_LEFT },
	{ ORDATA( USTENV	, rdos_env       , 16 ), PV_LEFT },
	{ DRDATA( PID		, rdos_pid       , 32 ), PV_LEFT },
	{ DRDATA( PUSH.LEVEL	, rdos_push_level, 32 ), PV_LEFT },
	{ DRDATA( TRACE		, rdos_trace	 , 32 ), PV_LEFT },
	{ ORDATA( INITIAL.AC2	, rdos_init_ac2  , 16 ), PV_LEFT },
	{ DRDATA( EXEC.NATIVE	, rdos_execnative, 32 ), PV_LEFT },
	{ DRDATA( LOG.TRANSLATE	, rdos_xfirst    , 32 ), PV_LEFT },
	{ DRDATA( LINK.MODE	, rdos_link_mode , 32 ), PV_LEFT },
	{ DRDATA( LINK.CODE	, rdos_link_code , 32 ), PV_LEFT },
	{ ORDATA( LOC.ZERO	, loc_zero       , 16 ), PV_LEFT },
	{ DRDATA( SVC.BREAK	, svc_break      , 32 ), PV_LEFT },
	{ NULL }
	} ;


//###	REG_BEGIN
//###	REG_BOOLEAN(	foreground,	rdos_foreground		)
//###	REG_D_INT(	intLevel,	rdos_intlevel		)
//###	REG_BOOLEAN(	localDay,	rdos_localday		)
//###	REG_BOOLEAN(	localTime,	rdos_localtime		)
//###	REG_BOOLEAN(	multiTask,	rdos_multitask		)
//###	REG_D_INT(	resched,	rdos_resched		)
//###	REG_BOOLEAN(	statistics,	rdos_stats		)
//###	REG_BOOLEAN(	svcBreak,	rdos_svcbreak		)
//###
//###	REG_BOOLEAN(	TTO_device	, RDOS_DG_tto		)
//###
//###	REG_BOOLEAN(	break		, rdos_breakthru	)
//###	REG_END


static MTAB rdos_mod[] = 
	{
	{ 0 , 0, NULL, NULL }
	} ;


DEVICE rdos_dev =
	{
	  "RDOS"
	, &rdos_unit
	, rdos_regs
	, rdos_mod
	, 1
	, 0
	, 0
	, 0
	, 0
	, 0
	, NULL			/* exam    routine */
	, NULL			/* deposit routine */
	, NULL			/* reset   routine */
	, rdos_boot		/* boot    routine */
	, NULL			/* attach  routine */
	, NULL			/* detach  routine */
	, NULL			/* 'context' [DIB] pointer */
	, (DEV_DISABLE | DEV_DIS)/* flags - initially disabled */
	, 0			/* debug control flags */
	, NULL			/* debug flag name array */
	, NULL			/* memory size change routine */
	, NULL			/* logical device name */
	};

#endif	// TARGET_RDOS


/************************************************************************/
/*				end of RDOS.C				*/
/************************************************************************/
