/************************************************************************/
/*									*/
/*				R E G E N . C				*/
/*									*/
/************************************************************************/
/*									*/
/*	  Copyright (C) 2005-2022  Wild Hare Computer Systems, Inc.	*/
/*			All rights reserved worldwide			*/
/*									*/
/*	These coded instructions,  statements and  computer programs	*/
/*	contain  unpublished proprietary  information of  Wild Hare,	*/
/*	and are protected by United States of America Copyright Law.	*/
/*	They may NOT be  disclosed  to  third parties, or copied, or	*/
/*	duplicated in any form, in whole or part,  without the prior	*/
/*	written consent of Wild Hare Computer Systems, Inc.		*/
/*									*/
/************************************************************************/


#define	_REGEN_C_

#define	REGEN_VERSION	"0.1.03"


#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "hw.h"
#include "regen.h"
#include "config.h"
#include "whthread.h"

/*
	Special rev for reGenerate PIO ("Smart") mode support - development

	(if in smart mode, is 1B1 forced flag/indicator really needed?  Really?)
	PIO (SMART) mode result polling in this rev

	Newer Special rev for multi-threaded implementation(!)

		terminate thread when 
		isolate multi-thread from DIO
		Linux multi-thread implementation (WHthread.<c,h>)
		affinity
		priority
		DCH check loop delay
		general cleanup
		remove regen globals
		whthread.<c,h> cleanup
		MT startup errors to logFP
		Linux -lpthreads support
*/

/*
	- changed 'enum's to 'static enum's because some Linux C 
	  compilers/loaders give multiple-definition errors.
	 (Hmmm, appears that 'static' is the key)

	- regen_init() now gives error if Multithreading specified for RAW mode;
	- Config parameter "MVmode" change from integer to boolean;
	- REGEN_INIT_ERROR1/2/3() cleaned up a bit for better error messaging;
	- regen_init() now returns consistent and better error status;
	- Boolean DCHM1enable option to override (inhibit) using DCHM1 in
	  DCH mode calculation (default = FALSE) ;
	- Multi-threading support option MULTIDELAY=<integer> added to config file;
	- Best way to handle Windows 10 thread rescheduling so fars has been to
	  use the time() function (how cheesy);
	- _RGN_xxx def's changed to _REGEN_xxx def's;
	- Added global 'regen_thrdintr' for Q & D testing;
	- Multi-threading support option MULTIPRIORITY=<integer> added to config file;
	- Multi-threading support option MULTIAFFINITY=<integer> added to config file;
	- initial Linux support added;
	- log file creation always attempted, use default if not user-specified;
	- raw_init() now checks for all undefined RAW definitions;
	- raw_init() no longer fclose()s log file on error (calling code now responsible);
	- refactored/streamlined raw_init() error handling;
	- cfg_display() added for log file;
	- REGEN_S_ALREADY status code added;
	- RAW mode <REQUEST> function removed (possible conflict with rev 2 firmware
	  plus never used);
	- two defaults now used: DEFAULT_CFG_FILE, DEFAULT_LOG_NAME;
	- MODE and INTERFACE must be defined (to help minimize transition 'problems');
	- [<prefix>PIO] section name now supported;
	- config file processing now table driven,
	  separate pio_init() and raw_init() routines;
	- preliminary PIO DCH Load Map (later DG MV computers) support added
	  (similar to DCHI function);
	- now uses hw_last() for obtaining last P1/P2 value;
	- removed 'fastDCH' as PIO mode assumes it;
	- refactored regen_instruction();
	- regen_instruction() now tests for CPU instructions;
	- removed REGEN_SMART_SLOT/REGEN_SMART_LOC and corresponding code.
	- removed 'regen_status()'.
	- REGEN_SMART_MODE ---> REGEN_PIO_MODE.
	- regen_atoi now accepts octal numbers (leading 0).
	- atoi64 removed.
	- manual test mode added, allows symbolic instruction commands.

2020 reNOVAte/reGenerate/SimH

fix	- pio_instruction() smart mode DG instruction masking;
	- uses regenerate.cfg file for reGenerate setup by default;
	- removed global regen_debug variable, replaced with regen_options();
	- removed global regen_control variable due to lack of interest (use);
	- removed global regen_mode variable due to lack of interest (use);
	- Variable regen_direct changed to pio_mode as better indicator of its function;
	- regen_init now set at end of regen_init() [how did this work previously/where did it go?]
	- Linux stricmp() and strnicmp() added; no more case sensitivity
	- changed enum's to #defines to eliminate GCC compiler/loader conflicts. (<sigh>)
	- tty_gchar() commented out, no single-stepping through reGen microcode in this rev
	- RGNuint64 defined as t_uint64
	- added INIT_CHECK and regen_inited for simpler transition development, testing and control

*/

/*
control:
	_REGEN_TEST_	compile 'main' code for stand-alone debugging/testing.


assumptions:
	- 'C' int data types are at least 32 bits (tested at startup)
	- only Quancom PCITTL64IO external board supported in this rev
	  (debug/trace code exists); future revs may support the
	  secret serial port and USB options in future reGen boards

------
	* change 'MVmode' default value to 0 in later rev, it is 1 for compatibility with LMCO this rev
	* CLIenable needs to be implemented better than currently
	* change LOGFILE default to disable next rev
	* config module error return handling needs improving
	* runtime error handling: how 'bout 'regenerate.err' log file?
------


	- regen.h updated to new standard
	- removed PUBLIC definition
	- 64-bit unsigned int data type added to .H file
	- universal #include series added to .C file 
	- TRC_PAUSE commented out - displays message but continues

-----
	2017-Nov
	- RETAIN-DS option added for obscure compatibility with some DG CPUs (VHware)
	- NIO and OVFLO options added (but are essentially no-ops in current implementation). (VHware)
	- 'regen_inta()' returns full bus value (for Nova 3 IOTEST diagnostic compatibility).

0.1.00	2013-May-02

	- "CLIENABLE" option removed due to lack of use/interest.
	- "HWOPTIONS" configuration option added to control 'hw.c' module.
	- hw_p2invertmask should be used only as needed (i.e. raw mode,
	  smart mode may not require it)
	- 'smart_init()' and 'pio_request()' added.
	-  smart mode def's added.
	- 'P2_value' now updated on hw_P2_read().
	- REGEN_S_CFG_ERR added.

0.0.07+	---

	- <DELAY-P2> microstep added to interpreter.
	- <DELAY-P1> is now synonymous with <LAST-P1> for better documentation.
	- regen_instruction() now enforces the documentation of returning original AC (datum)
	  value for NIO and DOx instructions unless an error occurs.

0.0.07	2007-Jan-22

	- Quancom PCITTL64IO board interrupt state is now explicitly initialized
	  (to disabled) and edge trigger conditions explicitly set "just in case".
	- convenience macros added for handling cfg_getInteger() calls for setup

0.0.06	2007-Jan-10

	- hw_stats() update fixed;
	- callback routine addresses changed to 'void *'s for simplification, casts now used for invocation;
	- added DCH read/modify/write hooks (secret, undocumented MV feature)
	- INTERFACE = TRACE added (maybe add FAKE or SIMULATE or EXTERNAL or ... ???)
	- .h file status flags restructured;
	- added REGEN_S_CFG_OPT error status for option format error (boolean usually)
	- added LOGFILE=[<string>] startup option for tracing added; may be <null> string for 'regenerate.log';
	  better error handling support for log file errors;
	- added MVmode=<boolean> option for MV DCH mode with 'DS0' support (device Load DCH Map function)
	- sizeof (void *) now checked against sizeof( procedure address ) to insure callback routine
	  storage is okay (sanity check);  (int's still check for >= 32 bits)
	- added skeleton for 'regen_LEDs()', returns -1 for now (not yet implemented)
	- added hooks for "CLIenable" option for controlling x86 CLI/STI instruction support
	  (should be AUTO, ENABLE, DISABLE arguments)
	- removed [INTEN] and [INTDS] references due to lack of interest (and use)
	- removed regen_intds() and regen_inten()
	- new regen_setCallback() routine added to replace previous callback update routines,
	  corresponding new enum's added to .h file; previous regen_setxxxx() routines removed(!)
	- status codes added to indicate log file error(s) and timeout errors
	- old commented-out section definition code removed
	- =<integer> P1 CMD byte specifier supported added
	- <WAIT-DONE> meta-function added
	- WAIT_TIMEOUT macro definition value added for "smart" mode sanity check
	  (make this a config parameter some rev?)
	- <REQUEST> meta-function added
	- <LAST-P1> meta-function added; also good for PCI-write cycle delay
	- removed regen_LED() routine
	- maxSmartWait register added
	- removed <READ-DELAY> and <WRITE-DELAY> verbs due to lack of use, plus they
	  are really <READ-P2> and 'repeat-previous-write' operations if really needed;
	  code correspondingly simplified
	- regen_delay() now calls hw_P2_read() for both + and - numbers since some
	  I/O cards may hang the PCI bus if writes done to input ports and vise verse.
	- removed regen_display_raw() since not used
	- added hw_last_value()

0.0.05
	'hw_xxx' code now common for both Quancom and non-Quancom versions,
	non-Quancom code supported for debugging on non-hardware systems;
	full DIO module now always enabled;
	simplified version numbering scheme

0.0.04
	config file init implementation changed from requiring explicit
	'step_xx' entries to one-line-per-entry format;

to do:
	- separate two REGEN_S_xxx macros into different sections;
	- pio_request() return error status of some type
	  (0x00FFFFFF for timeout, not init'ed, or other error?)
	- improve config file error handling;

	hw_xxx level

	- move hw_invertP2mask to reGenerate level(?)
	- consolidate trace routine (common routine?)
	- trace/debug bits integrated with reGenerate
	- I/O simulation hooks (output/input sim files)(!?)

	- remove DCH INC and DCH ADD functions?
	- use whstring atoi routine and possibly other text handlers.
	- remove get last value().
	- hide most routines (static).
	- ?remove hw_total_time stuff due to lack of use/interest?
	- have USB/serial port open code flush vestigial input to/and re-sync
	  with reGen board.
	- consolidate 'smartwait' values and where used (timeout raw + smart modes).


	reGenerate level

	- clean up/simplify PIO type to def table (int table) type
	- allocate definition memory dynamically, free it upon termination
	- add routine to display definitions
	- add integral raw signal test routine
	- add general purpose raw test routine
	- DG hardware emulator(!) for [restored] hw_trace() subsystem
	- clean up/streamline/refactor DCH code handlers (smart mode variants).
	- test DCHLMP with smart mode
	- consolidate startup info logging/tracing (smart & dumb definitions).
	- smart mode uCode assembler and disassembler.
	- move test code into separate module/file.
	- log file options for init.

	. better error handling of bad configuration values (rather than just
	   testing CFG_S_GOOD, check for other error conditions and format errors)
	. clean up regen_intr_dch() code handling of special MV Load DCH Map function;
	  possibly tie in with secret MV read/modify/write
	. clean up/refactor regen_trace_exec() routine
	. make init .cfg file parameters table-driven (or use new config.c module)

	. Linux support
	. external trace/user simulation support(?)
	. formalize/consolidate high/mid/low-level options and configuration handling
	. allow full 32-bit P1 value specification via "=<integer>" token rather than just P1 CMD value
	. allow whitespace in '=' <integer> CMD byte specifier

	- DIO use configuration table?


To do:
	- consolidate/harmonize LMCO extDCH option and DCHM1enable option for handling
	  special conditions.
	- refactor and document raw_/pio_/regen_ init() routines;


Notes:
------
	- Default configuration file name is "regenerate.cfg".
	- Default log file name is "regenerate.log".
	- config file section for regenerate info is "REGENERATE"
	  (or more properly [REGENERATE]).
	- config file entries in [REGENERATE] section include:
	    [REGENERATE]
		MODE	= { DIRECT | RAW | SMART | PIO } // DIRECT is same as RAW, PIO is same as SMART
							// <required>
		INTERFACE = { PCI | SIM | SPI | <port_name> } // PCI is reGenerate/PCI board direct;
							// <port_name> is name of serial port (USB port);
							// <optional> (default is "PCI")
		DEBUG	= <integer>			// controls internal debug options;
							// <optional>
		P2INVERTMASK = <integer>		// controls P2 data inversion (according to hardware
							// setup and switch options)
							// <optional>
		LOGFILE	= <filename>			// specify log file name
							// <optional> (default is "regenerate.log")
		PREFIX					// specify prefix to section name
		P2INVERTMASK = <integer>		// inversion of P2 data (reGenerated-driven)
							// <optional> (default is 0xFFFFFFFF)


                 reNOVAte    eMV       user   ?stand-alone
                   DIO	     DIO     programs  diagnostics?

                    |         |         |         |
                    |         |         |         |
                    +---------+---------+---------+
                                   |
                                   |
                                   V

				 reGen

				   |
			           |
               +---------+---------+---------+---------+
               |         |         |         |         |
               |         |         |         |         |
               |         |         |         |         |
               V         V         V         V         V
	   PCITTL64IO  DIO96[H]  PCITEST   Serial     USB



regen_xxx level

hw_xxx level

	read  P1
	write P1
	read  P2
	write P2



stand-alone testing:

	regen.c
	config.c
	hw.c
 */

/*
low-level 'hw_xxxxx' interface

HW procedures:

	int	hw_init		( const char * fname			) ;
	int	hw_term		( void					) ;
	int	hw_p1_write	( int datum				) ;
	int	hw_p2_read	( void					) ;

CONFIG procedures:

	<TBD>


What about:

	fake input/output for debugging/tracing/<etc.>

	PCI[x]
	USB[x]
	SIM input/output

	log file: default file name 'regenerate.log'


Development Environments:

	Windows, Cygwin, CL
		<TBD>

	Windows, MSVC++ 6, IDE [, Boundschecker]
		<TBD>

	Windows, MSVC++ 6, CL
		cl  /O2  /D _REGEN_TEST_  regen.c config.c hw.c whthread.c

	Windows, Visual Studio 2019, IDE
		<TBD>

	Windows, Visual Studio 2019, CL
		invoke the "Developer Command Prompt for VS 20xx"
		cl  /O2  /D _REGEN_TEST_  regen.c config.c hw.c whthread.c

	Windows 10, WLS 2, GCC (Debian) (64-bit)_
		gcc  -o regen  -O2  -D _REGEN_TEST_  regen.c config.c hw.c whthread.c

	Linux,RaPi, GCC, CL (32-bit)
		gcc  -o regen  -O2  -D _REGEN_TEST_  regen.c config.c hw.c whthread.c -lpthread

	Linux, Debian, CL (64-bit)
		gcc  -o regen  -O2  -D _REGEN_TEST_  regen.c config.c hw.c whthread.c -lpthread

*/

	//	    [REGENERATE]
	//		MODE	     = [ RAW | PIO ]			required
	//
	//		INTERFACE    = [ PCI | <something_else> ]	optional (default PCI)
	//		LOGFILE	     = <file_name>			optional
	//		PREFIX	     = <prefix_name>			optional
	//
	//		DEBUG	     = <boolean>	?		optional
	//		CONTROL	     = <integer>			optional
	//		READ-CYCLE   = <integer>			optional
	//		WRITE-CYCLE  = <integer>			optional
	//		P2INVERTMASK = <integer>			optional
	//		DCHAddrMask  = <integer>			optional
	//		DCHExtDCHBit = <integer>			optional
	//		LOGFILE      = <string>                 	optional
	//		MVMODE       = <boolean>			optional
	//		PREFIX       = <string>				optional
	//		HWOPTIONS    = <integer>			optional
	//		RETAIN-DS    = <boolean>			optional


	//	    [PIO]						<PIO mode definitions>
	//		T0
	//		T1
	//		T2
	//		T3
	//		T4
	//		T5
	//		T6
	//		RQENB
	//		D0
	//		D1
	//		D2
	//		D3


	//	##  [RAW]						<RAW mode definitions>
	//	    [INIT ]
	//	    [DIX  ]
	//	    [DIXY ]
	//	    [DOX  ]
	//	    [DOXY ]
	//	    [NIO  ]
	//	    [NIOY ]
	//	    [SKPXX]
	//	    [MSKO ]
	//	    [INTA ]
	//	    [IORST]
	//	    [INTR_DCHR]
	//	    [INTR_DCHR_NO]
	//	    [DCHA  ]
	//	    [DCHI  ]
	//	    [DCHO  ]
	//	    [DCHADD]
	//	    [DCHINC]
	//	    [DCHLMAP]
	//	    [STATUS]



/* Warning: last_p2 must be maintained in multi-thread environment for proper P2_DONE handling */


#ifdef	_WIN32

		/*------------------------------------------------------*/
		/*			   Windows			*/
		/*------------------------------------------------------*/

#include <io.h>
#include <conio.h>
#include <windows.h>

#include "WHregen.h"


#elif __linux__

		/*------------------------------------------------------*/
		/*			   Linux			*/
		/*------------------------------------------------------*/

#include <sys/ioctl.h>
#include <sys/mman.h>
#include <termios.h>
#include <unistd.h>

#include <stdint.h>				/* (for Linux standard explicit data types) */
#include <linux/spi/spidev.h>			/* (for SPI functions and parameters) */


		/*----------------------------------------------*/
		/*		      strnicmp			*/
		/*----------------------------------------------*/

	static int strnicmp( char * s1, char * s2, size_t n )
		{
		unsigned	t1, t2 ;
	
		/*--------------------------------------------------------------*/
		/* strnicmp --	compare first n bytes of s1 with s2 without	*/
		/*		regard to case.  Returns:			*/
		/*			-1	s1 < s2				*/
		/*			 0	s1 = s2				*/
		/*			+1	s1 > s2				*/
		/*		Not needed for MS-DOS.				*/
		/*--------------------------------------------------------------*/
	
		if ( (s1 == NULL) || (s2 == NULL ) )
			{
			return ( -1 ) ;
			}
		while( (int) (n--) > 0 )
			{
			t1 = (unsigned) (*(s1++)) ;
			t2 = (unsigned) (*(s2++)) ;
			if ( isalpha( (int)t1 ) )
				{
				t1 = (unsigned) toupper( (int) t1 ) ;
				}
			if ( isalpha( (int)t2 ) )
				{
				t2 = (unsigned) toupper( (int) t2 ) ;
				}
			if ( t1 != t2 )
				{
				return( (int) (t1 - t2) ) ;  /*  not equal	*/
				}
			else if ( t1 == (unsigned)('\0') )
				{
				return( (int) 0 ) ;	/*  equal up to end of string	*/
				}
			}
		return ( 0 ) ;			/*  equal for all n bytes	*/
		}


		/*----------------------------------------------*/
		/*		      stricmp			*/
		/*----------------------------------------------*/

	static int stricmp( const char * s1, const char * s2 )
		{
		register unsigned	t1, t2 ;

		/*--------------------------------------------------------------*/
		/* stricmp --	compare s1 with s2 without			*/
		/*		regard to case.  Returns:			*/
		/*			-1	s1 < s2				*/
		/*			 0	s1 = s2				*/
		/*			+1	s1 > s2				*/
		/*		Not needed for MS-DOS.				*/
		/*--------------------------------------------------------------*/

		if ( (s1 == NULL) || (s2 == NULL ) )
			{
			return ( -1 ) ;
			}
		do	{
			t1 = (unsigned)(*(s1++)) ;
			t2 = (unsigned)(*(s2++)) ;
			if ( isalpha( (int)t1 ) )
				{
				t1 = (unsigned)toupper( (int) t1 ) ;
				}
			if ( isalpha( (int)t2 ) )
				{
				t2 = (unsigned)toupper( (int) t2 ) ;
				}
			if ( t1 != t2 )
				{
				return( (int) (t1 - t2) ) ;  /*  not equal	*/
				}
			else if ( t1 == (unsigned)('\0') )
				{
				return( (int) 0 ) ;	/*  equal up to end of string	*/
				}
			}
		 while ( 1 ) ;
		}

#else
	[REGEN ERROR: _WIN32 or __linux__ not defined]
#endif	/*  _WIN32  */


		/*  debug/trace options  */

#define	TRC_INIT		(regen_debug & REGEN_T_DEBUG_INIT)
#define	TRC_MICRO		(regen_debug & REGEN_T_DEBUG_MICRO)	/*  single-step through uCode	*/
#define	TRC_DEBUG_DCH		(regen_debug & REGEN_T_DEBUG_DCH)	/*  trace DCH read/write ops	*/
#define	TRC_PAUSE		(regen_debug & REGEN_T_PAUSE)		/*  pause between each micro-instruction  */
#define	TRC_TRACE_HW		(regen_debug & REGEN_T_TRACE_HW)	/*  trace low-level 'hw_xxx'	*/
#define	TRC_DCH_TRACE		(regen_debug & REGEN_T_DCH_TRACE)

#define	REGEN_INIT_ERROR1( c, x       )	{ regen_errno = c ; regen_printf( -1, x       ) ; return ( -1 ) ; }
#define	REGEN_INIT_ERROR2( c, x, y    )	{ regen_errno = c ; regen_printf( -1, x, y    ) ; return ( -1 ) ; }
#define	REGEN_INIT_ERROR3( c, x, y, z )	{ regen_errno = c ; regen_printf( -1, x, y, z ) ; return ( -1 ) ; }


		/*  PIO mode stuff...  */

#define	REGEN_PIO_MODE		(pio_mode == 1)		/*  PIO mode (vs. RAW/direct)?    */
#define	REGEN_PIO_REQ		0x80000000		/*  P1 Request bit */
#define	REGEN_PIO_DONE		0x80000000		/*  P2 "request done" bit (toggle)  */


		/*  PIO mode command definitions  */

		/* PIO instruction base values */

#define	PIO_FLAG	(1u << 30)			/* PIO mode indicator bit */

#define	I_NIO		(0u << 26)
#define	I_DIA		(1u << 26)
#define	I_DOA		(2u << 26)
#define	I_DIB		(3u << 26)
#define	I_DOB		(4u << 26)
#define	I_DIC		(5u << 26)
#define	I_DOC		(6u << 26)
#define	I_SKP		(7u << 26)

#define	I_STRT		(1u << 24)
#define	I_CLR		(1u << 24)
#define	I_IOPLS		(1u << 24)

//#define SM_RAW ?
#define	SM_INSTRUCTION	(/* XIO | */ PIO_FLAG)			/* | (<DG I/O instruction> << 24) | (<DG DS> << 16) | <DG DATA> */
#  define SM_IORST	((I_DIC | (077 << 16)) | PIO_FLAG)
#  define SM_MSKO	((I_DOB | (077 << 16)) | PIO_FLAG)
#  define SM_INTA	((I_DIB | (077 << 16)) | PIO_FLAG)
#define	SM_GET_DATUM	(0x60000000 | PIO_FLAG)
#define	SM_SET_DATUM	(0x61000000 | PIO_FLAG)
#define	SM_DCH_PRE	(0x62000000 | PIO_FLAG)
#define	SM_DCH_POST	(0x63000000 | PIO_FLAG)

#define	SM_GET_STATUS	SM_GET_DATUM				/* get current INTR and DCHR status */
#define	SM_GET_REV	SM_GET_DATUM				/* get PIO mode firmware revision (item 0) */


static	int	regen_debug	= 0 ;
static	int	regen_affinity	= 0 ;
static	int	regen_priority	= 0 ;
static	int	regen_mdelay	= 0 ;


/************************************************************************/
/*			    PCITTL64IO interface			*/
/************************************************************************/

/*  Dummy/test hardware layer  */
/*  actual layer could optimize input/output (at least the output)  */

//	if ( p2_invertmask )
//		datum = ((datum & ~(p2_invertmask)) | (~datum & p2_invertmask)) ;

static	int	p2_invertmask= 0xFFFFFFFF ;
static	int	hw_read_time ;
static	int	hw_write_time ;

/************************************************************************/
#define	INVERT_P2( x )	if ( p2_invertmask ) x = (((x) & ~(p2_invertmask)) | (~(x) & p2_invertmask)) ;

	/*  external parameters  */

#define	DEFAULT_CFG_NAME	"regenerate.cfg"
#define	DEFAULT_LOG_NAME	"regenerate.log"


#define	REGEN_TIMEOUT		100		/*  arbitrary timeout	*/

#define	REGEN_STRING_SIZE	4096		/*  insure shorter than STRING_SIZE  */


	/*  internal/reGenerate parameters  */

#define	REGEN_LED_SHIFT		22		/*  LED shift value	*/


#define	REGEN_S_P1_OPT		0x80000000	/*  P1-OPTION: DCHR- or	*/
						/*  USRAW or ???	*/
#define	REGEN_S_P1_REQ		0x40000000	/*  P1-USREQ (toggling	*/
						/*   equest bit )	*/


	/*--------------------------------------------------------------*/
	/*			  local variables			*/
	/*--------------------------------------------------------------*/

static	int	regen_errno	=   -1 ;	/*  last regen error	*/
static	char *	regen_lastStr	= NULL ;	/*  last error message	*/
static	int	pio_mode	=    0 ;	/*  direct (raw)(0) or	*/
						/*  smart mode (1)?	*/
static	int	MVmode		=    0 ;	/*  MV DCH Mode?	*/
						/*  (change to 0 later)	*/
static	int	LEDvalue	=    0 ;	/*  reGen board LEDs	*/
static	int	retain_ds	=    0 ;	/*  retain DS value?	*/
						/*  (make DS persistent)*/
static	int	DCHM1enable	= FALSE ;	/*  use DCHM1 signal?	*/
						/*  (default = NO!)	*/
		/*  statistics  */

static	uint64	disable_count	= 0 ;
static	uint64	restore_count	= 0 ;
static	uint64	dchi_count	= 0 ;		/*  DCH in count	*/
static	uint64	dcho_count	= 0 ;		/*  DCH out count	*/
static	uint64	dcha_count	= 0 ;		/*  DCH add count	*/
static	uint64	dchl_count	= 0 ;		/*  DCH load map count	*/
static	uint64	dchrmw_count	= 0 ;		/*  DCH read/mod/write	*/
						/*  count (MV secret)	*/
static	uint64	pio_count	= 0 ;

int	maxSmartWait		= 0 ;

int	regen_inited		= 0 ;		/* <> if subsystem init'ed */

#define	INIT_CHECK	{ if (0 == regen_inited) return ( -1 ) ; } //### for development/testing; change to call init in future release


#if	defined(_OLD_CODE_)

static	int	(* regen_DCHread )( int address            ) = NULL ; /*  DCH read routine	*/
static	int	(* regen_DCHwrite)( int address, int datum ) = NULL ; /*  DCH write routine	*/
static	int	(* regen_DCHlmap )( int address, int datum ) = NULL ; /*  DCH load map routine  */
static	int	(* regen_DCHdone )( int DCHtype, int address, int datum ) = NULL ; /*  DCH operation done routine  */

#endif

static	void * regen_DCHread	= NULL ;	/*  DCH read routine	*/
static	void * regen_DCHwrite	= NULL ;	/*  DCH write routine	*/
static	void * regen_DCHlmap	= NULL ;	/*  DCH load map routine  */
static	void * regen_DCHdone	= NULL ;	/*  DCH operation done routine  */

	/*--------------------------------------------------------------*/
	/*			local prototypes			*/
	/*--------------------------------------------------------------*/

			/*  <none in this release>  */

// #define	REGEN_ERROR( c, t )		regen_status( c, t ) ;
// #define	REGEN_ERROR			regen_status
// #define	REGEN_ERROR_RETURN( c, t )	{ REGEN_ERROR( c, t ) ; return ( -1 ) ; }


		/*----------------------------------------------*/
		/*		regen_status messages		*/
		/*----------------------------------------------*/

static struct
	{
	int	e_code ;	/*  reGen status code		*/
	char *	e_msg ;		/*  corresponding status text	*/
	}    regen_status_info[] =
		{
		  { REGEN_S_CONFIG	, "internal configuration error"	}
		, { REGEN_S_CFG_ERR	, "config file error: no file or no access" }
		, { REGEN_S_LOG_ERR	, "error opening/writing log file"	}
		, { REGEN_S_CFG_OPT	, "bad configuration option or arg"	}
		, { REGEN_S_BAD_DEF	, "invalid signal definition"		}
		, { REGEN_S_BAD_HW	, "hardware initialization"		}
		, { REGEN_S_TIMEOUT	, "hardware timeout"			}
		, { REGEN_S_ALREADY	, "regenerate already initialized"	}
		, { -1			, NULL					}
		} ;


#define	UNKNOWN_CODE_STRING	"<unknown reGenerate error code>" 


		/*----------------------------------------------*/
		/*		    regen_printf		*/
		/*----------------------------------------------*/

	static int regen_printf( int flag, char * fmt, ... )
		{
		va_list		ap ;
		int		a ;

		/*----------------------------------------------*/
		/*----------------------------------------------*/

		a = 0 ;
		if ( ((flag < 0) || (regen_options(-1) & flag)) && (fmt) )
			{ 
			printf( "\n\t") ;
			va_start( ap, fmt ) ;
			a = vfprintf( stdout, fmt, ap ) ;
			va_end( ap ) ;
			fflush( stdout ) ;
			}
		return ( a ) ;
		}


	/*==============================================================*/
	/*			    regen_errorStr			*/
	/*==============================================================*/

char * regen_errorStr( int code )
	{
	char *		p ;
	int		a ;

	/*--------------------------------------------------------------*/
	/*  Return either last error string or text associated with	*/
	/*  specified config error code.				*/
	/*								*/
	/*  enter:	code		 < 0, return last error string;	*/
	/*				>= 0, return string for 'code'	*/
	/*								*/
	/*  return:	char *		last error string (or NULL),	*/
	/*				description string ov 'code',	*/
	/*				or UNKNOWN_CODE_STRING value	*/
	/*--------------------------------------------------------------*/

	p = regen_lastStr ;
	if ( code >= CFG_S_GOOD )
	   for ( a = 0, p = UNKNOWN_CODE_STRING ; (regen_status_info[a].e_msg) ; ++a )
	     if ( regen_status_info[a].e_code == code )
		{
		return ( regen_status_info[a].e_msg ) ;
		}
	return ( p ) ;
	}


	/*==============================================================*/
	/*			    regen_lastError			*/
	/*==============================================================*/

int regen_lastError( void )
	{
	/*--------------------------------------------------------------*/
	/*  Return value of last cfg error code.			*/
	/*  (-1 probably means none set)				*/
	/*--------------------------------------------------------------*/

	return ( regen_errno ) ;
	}




	// clunky dev/debug versions...


#define	REGEN_CREATE_THREAD		regen_mt_init() ;
#define	REGEN_ENTER_CRITICAL_SECTION	regen_enter() ;
#define	REGEN_EXIT_CRITICAL_SECTION	regen_exit() ;

static int  regen_enter( void ) ;
static int  regen_exit( void ) ;
static int  regen_mt_init( void ) ;
static void regen_mt_dch( WH_OPAQUE unused ) ;


static	WHT_SECTION	section ;
static	WHT_THREAD	dch_thread ;


		/*----------------------------------------------*/
		/*		     regen_enter		*/
		/*----------------------------------------------*/

static int regen_enter( void )
	{
//### printf( "             <regen_enter()> enter \n" ) ; fflush( stdout ) ;
	if ( regen_threaded )
		{ WHT_SectionEnter(section) ; }
	return ( 0 ) ;
	}


		/*----------------------------------------------*/
		/*		     regen_exit			*/
		/*----------------------------------------------*/

static int regen_exit( void )
	{
//### printf( "             <regen_exit()> enter \n" ) ; fflush( stdout ) ;
	if ( regen_threaded )
		{ WHT_SectionLeave(section) ; }
	return ( 0 ) ;
	}


		/*----------------------------------------------*/
		/*		     regen_mt_init		*/
		/*----------------------------------------------*/

static int regen_mt_init( void )
	{
	if ( regen_threaded )
		{
		WH_STATUS	status ;
		WH_OPTIONS options[] =	/* (create dynamically for affinity) */
			{
		//$$$	use WHT_THREAD_ID       default
			{ WHT_THREAD_PRIORITY, regen_priority, NULL },
			{ WHT_THREAD_AFFINITY, regen_affinity, NULL },
			WH_OPTIONS_END
			} ;

		status = WHT_SectionCreate( &section ) ;
		if ( status != WH_OK )
			{
			printf( "\nREGEN ERROR: creating DCH thread critical section\n" ) ;
			return ( -1 ) ;
			}

		status = WHT_ThreadCreate( &dch_thread, regen_mt_dch, NULL, options ) ;
		if ( status != WH_OK )
			{
			printf( "\nREGEN ERROR: creating DCH thread \n" ) ;
			return ( -1 ) ;
			}
		}
	return ( 0 ) ;
	}


		/*----------------------------------------------*/
		/*		   regen_mt_dch			*/
		/*----------------------------------------------*/

static void regen_mt_dch( WH_OPAQUE unused )
	{
	int	status ;
	int	cnt ;
	time_t	tm ;

//###	printf( "\nregen_mt_dch() started \n" ) ; fflush(stdout) ;
	cnt = 0 ;
	while ( 1 )
	    if ( regen_inited )
		{
		status = regen_intr_dch( 0 ) ;
		regen_thrdintr = (REGEN_S_INTR & status) ;	/* update cheesy global INTR value */
		if ( (REGEN_S_DCHR & status) == 0 )
			{
			/* this has been to be the best way to permit thread
			** rescheduling (yielding) so far in platform-independent
			** fashion so far...  <ugh>
			*/
			for ( status = 0 ; status < regen_mdelay ; ++status )
				{ tm = time( NULL ) ; }
			}
		}
	}



#define	REGEN_ERROR_RETURN( x )	{ return ( regen_error_return((x)) ) ; }



#define	WHITESPACE_CHARS	" ,\t+|\r\n\f"
#define	COMMENT_CHARS		"/#;"


#define	MAX_ENTRIES		600
#define	SECTION_END		 -1


static	int	entry_table[ MAX_ENTRIES ] ;



		/*--------------------------------------*/
		/*	      struct Entry_def		*/
		/*--------------------------------------*/

typedef struct
	{
	char *	eSectionName ;		/*  section name	*/
	int	eSectionStart ;		/*  pointer to table	*/
	}	Entry_def ;		/* (array # in this rev)*/


		/*--------------------------------------*/
		/*	      struct Micro_def		*/
		/*--------------------------------------*/

typedef struct
	{
	char *	mName ;			/*  token name		*/
	int	mValue ;		/*  micro-definition	*/
	}	Micro_def ;



		/*----------------------------------------------*/
		/*		  regen_error_return		*/
		/*----------------------------------------------*/

	static int regen_error_return( int code )
		{
		/*------------------------------------------------------*/
		/*  Set error code and display any trace information,	*/
		/*  then return -1 error status to caller.		*/
		/*------------------------------------------------------*/

		regen_errno = code ;
		if ( TRC_INIT )
			{
			printf( "\nregen error code: %d \n", code ) ;
			fflush( stdout ) ;
			}
		return ( -1 ) ;
		}


#define	REGEN_E_INIT		 0
#define	REGEN_E_DIX		 1		/*  offsets in 'entry_defs[]' table for specific sequences  */
#define	REGEN_E_DIXY		 2
#define	REGEN_E_DOX		 3
#define	REGEN_E_DOXY		 4
#define	REGEN_E_NIO		 5
#define	REGEN_E_NIOY		 6
#define	REGEN_E_SKPXX		 7
#define	REGEN_E_MSKO		 8
#define	REGEN_E_INTA		 9
#define	REGEN_E_IORST		10

#define	REGEN_E_INTR_DCHR	11
#define	REGEN_E_INTR_DCHR_NO	12
#define	REGEN_E_DCHA		13
#define	REGEN_E_DCHI		14
#define	REGEN_E_DCHO		15
#define	REGEN_E_DCHADD		16
#define	REGEN_E_DCHINC		17
#define	REGEN_E_DCHLMAP		18

#define	REGEN_E_STATUS		19



// #define	REGEN_DEF( x )			&entry_table[ entry_defs[(x)].eSectionStart ]
// #define	REGEN_MICROCODE( x, y )	regen_exec( REGEN_DEF(x), y ) ;

//#define	REGEN_DEF( x )			&entry_table[ entry_defs[(x)].eSectionStart ]
#define	REGEN_MICROCODE( x, y, z )	regen_exec( (x), (y), (z) ) ;

#define	IF_MICROCODE_DEF( x )


	/*  configuration file RAW mode micro-sequence definitions  */

static Entry_def	entry_defs[] =
	{
	  { "INIT"	, 0		}
	, { "DIX"	, 0		}	/*  def's in the configuration file	*/
	, { "DIXY"	, 0		}
	, { "DOX"	, 0		}
	, { "DOXY"	, 0		}
	, { "NIO"	, 0		}
	, { "NIOY"	, 0		}
	, { "SKPXX"	, 0		}
	, { "MSKO"	, 0		}
	, { "INTA"	, 0		}
	, { "IORST"	, 0		}
	, { "INTR_DCHR"	, 0		}
	, { "INTR_DCHR_NO", 0		}
	, { "DCHA"	, 0		}
	, { "DCHI"	, 0		}
	, { "DCHO"	, 0		}
	, { "DCHADD"	, 0		}
	, { "DCHINC"	, 0		}
	, { "DCHLMAP"	, 0		}
/* $$$
 *	, { "DCHRMW"	, 0		}	<in next rev>
 */
	, { "STATUS"	, 0		}

	, { NULL	, 0		}
	} ;

	/*  P1 word signal definitions  */

#define	REGEN_B_LED1	(0x40 << 16)
#define	REGEN_B_LED2	(0x80 << 16)

#define	REGEN_B_USRAW	(0x80 << 24)
#define REGEN_B_P1_SIGS (REGEN_B_USRAW)
#define	REGEN_B_USREQ	(0x40 << 24)
#define	REGEN_B_RQENB	(0x20 << 24)
#define	REGEN_B_DCHA	(0x10 << 24)

#define	REGEN_B_NOSIG	(0x00 << 24)
#define	REGEN_B_DATIA	(0x01 << 24)
#define	REGEN_B_DATOA	(0x02 << 24)
#define	REGEN_B_DATIB	(0x03 << 24)
#define	REGEN_B_DATOB	(0x04 << 24)
#define	REGEN_B_DATIC	(0x05 << 24)
#define	REGEN_B_DATOC	(0x06 << 24)
#define	REGEN_B_STRT	(0x07 << 24)
#define	REGEN_B_CLR	(0x08 << 24)
#define	REGEN_B_IOPLS	(0x09 << 24)
#define	REGEN_B_IORST	(0x0A << 24)
#define	REGEN_B_MSKO	(0x0B << 24)
#define	REGEN_B_INTA	(0x0C << 24)
#define	REGEN_B_DCHI	(0x0D << 24)
#define	REGEN_B_DCHO	(0x0E << 24)
#define	REGEN_B_OVFLO	(0x0F << 24)

#define	REGEN_B_SIGMASK	(0x0F << 24)


	/*  define the 'meta' commands to simplify definitions
	**	the 0x1000 flags allows us to do convenient test
	**	for duplicates or conflicts (i.e. DIX | DOX) plus
	**	other signal def conflicts (i.e. DIX | DATIA),
	**	i.e. the 0x1000 bit set says do not combine with
	**	any other 0x1000 bit set item.
	*/
#define	REGEN_A_P1_DS				(0x8000)	/* determine if DS and/or DATA	*/
#define	REGEN_A_P1_DATA				(0x4000)	/* is enabled, combinable with	*/
								/* signals			*/
								/* 0x2000 was used REGEN_A_REQ	*/
								/*  low-level signal controL:	*/
#define	REGEN_A_SMASK				(0x1000)
#define	REGEN_A_DIX		((0x0F  << 24) | 0x1001)	/*  (0x1yyy indicates special	*/
#define	REGEN_A_DOX		((0x0F  << 24) | 0x1002)	/*   function not combinable	*/
#define	REGEN_A_SCP		((0x0F  << 24) | 0x1004)	/*   with other definitions)	*/
								/*  0 = not a special function	*/
								/*  high-level signal control	*/
#define	REGEN_A_PIO		((0x0F  << 24) | 0x1008)	/*  ("Smart" mode" for PIO)	*/

#define	REGEN_A_READP2		((0x3FF << 22) | 0x0101)
#define	REGEN_A_SKP		((0x0F  << 24) | 0x0102)

#define	REGEN_A_CLEAR		((0x3FF << 22) | 0x0103)	/*  terminate immediately  */
#define	REGEN_A_END		((0x3FF << 22) | 0x0104)	/*  set P1 to 0, then terminate  */

#define	REGEN_A_DCHADDR		((0x3FF << 22) | 0x0105)
#define	REGEN_A_DCHREAD		((0x3FF << 22) | 0x0106)
#define	REGEN_A_DCHWRITE	((0x3FF << 22) | 0x0107)
#define	REGEN_A_DCHLMAP		((0x3FF << 22) | 0x0108)
#define	REGEN_A_INTDS		((0x3FF << 22) | 0x0109)
#define	REGEN_A_INTEN		((0x3FF << 22) | 0x010A)

#define	REGEN_A_WAIT_DONE	((0x3FF << 22) | 0x010D)	/*  wait for reGenerate DONE	*/
#define	REGEN_A_LAST_P1		((0x3FF << 22) | 0x010E)	/*  last P1 value written	*/
#define	REGEN_A_DELAY_P2	((0x3FF << 22) | 0x010F)	/*  delay one P2 PCI cycle	*/

#define	REGEN_A_METABIT				(0x0100)	/*  'special' function flag	*/
#define	REGEN_A_METAMASK			(0x00FF)	/*  special function number	*/

/*
** add:	<READ-DELAY>
**	<WRITE-DELAY>
**
**	for convenience and so values don't need to be changed
**	and noise is not introduced on the output buffers.
*/

static Micro_def	micro_defs[] =
	{
	  { "NOSIG"		, REGEN_B_NOSIG		}
	, { "IORST"		, REGEN_B_IORST		}
	, { "INTA"		, REGEN_B_INTA		}
	, { "MSKO"		, REGEN_B_MSKO		}
	, { "DCHI"		, REGEN_B_DCHI		}
	, { "DCHO"		, REGEN_B_DCHO		}
	, { "DATIA"		, REGEN_B_DATIA		}
	, { "DATIB"		, REGEN_B_DATIB		}
	, { "DATIC"		, REGEN_B_DATIC		}
	, { "DATOA"		, REGEN_B_DATOA		}
	, { "DATOB"		, REGEN_B_DATOB		}
	, { "DATOC"		, REGEN_B_DATOC		}
	, { "STRT"		, REGEN_B_STRT		}
	, { "CLR"		, REGEN_B_CLR		}
	, { "IOPLS"		, REGEN_B_IOPLS		}
	, { "OVFLO"		, REGEN_B_OVFLO		}

	, { "RQENB"		, REGEN_B_RQENB		}
	, { "DCHA"		, REGEN_B_DCHA		}
	, { "USREQ"		, REGEN_B_USREQ		}
	, { "USRAW"		, REGEN_B_USRAW		}
	, { "P1-SIGS"		, REGEN_B_P1_SIGS	}

	, { "LED-1"		, REGEN_B_LED1		}
	, { "LED-2"		, REGEN_B_LED2		}

	, { "<DIX>"		, REGEN_A_DIX		}
	, { "<DOX>"		, REGEN_A_DOX		}
	, { "<SCP>"		, REGEN_A_SCP		}
	, { "<PIO>"		, REGEN_A_PIO		}
	, { "<P1-DS>"		, REGEN_A_P1_DS		}
	, { "<P1-DATA>"		, REGEN_A_P1_DATA	}
	, { "<SKP>"		, REGEN_A_SKP		}
	, { "<READ-P2>"		, REGEN_A_READP2	}
	, { "<DCH-ADDR>"	, REGEN_A_DCHADDR	}
	, { "<DCH-READ>"	, REGEN_A_DCHREAD	}
	, { "<DCH-WRITE>"	, REGEN_A_DCHWRITE	}
	, { "<DCH-LMAP>"	, REGEN_A_DCHLMAP	}
	, { "<INT-DISABLE>"	, REGEN_A_INTDS		}
	, { "<INT-RESTORE>"	, REGEN_A_INTEN		}

	, { "<CLEAR>"		, REGEN_A_CLEAR		}
	, { "<END>"		, REGEN_A_END		}

	, { "<WAIT-DONE>"	, REGEN_A_WAIT_DONE	}
	, { "<LAST-P1>"		, REGEN_A_LAST_P1	}

	, { "<DELAY-P1>"	, REGEN_A_LAST_P1	}
	, { "<DELAY-P2>"	, REGEN_A_DELAY_P2	}

	, { NULL		, 0			}
	} ;


static int dixDox_2_p1[ 8 ] =
	{
	/* 0  NIO */	(0 << 24),	/*  reGenerate signal numbers (from 74x138s)  */
	/* 1  DIA */	(1 << 24),
	/* 2  DOA */	(2 << 24),
	/* 3  DIB */	(3 << 24),
	/* 4  DOB */	(4 << 24),
	/* 5  DIC */	(5 << 24),
	/* 6  DOC */	(6 << 24),
	/* 7  SKP */	(0 << 24)
	} ;

static int scp_2_p1[ 4 ] =
	{
	/* 0  0 */	0,		/*  reGenerate signal numbers (from 74x138s)  */
	/* 1  S */	(7 << 24),
	/* 2  C */	(8 << 24),
	/* 3  P */	(9 << 24)
	} ;


static char * p1_2_sigs[ 16 ] =
	{
	/*  0 */	"-",
	/*  1 */	"DIA",
	/*  2 */	"DOA",
	/*  3 */	"DIB",
	/*  4 */	"DOB",
	/*  5 */	"DIC",
	/*  6 */	"DOC",
	/*  7 */	"STRT",
	/*  8 */	"CLR",
	/*  9 */	"IOPLS",
	/* 10 */	"IORST",
	/* 11 */	"MSKO",
	/* 12 */	"INTA",
	/* 13 */	"DCHI",
	/* 14 */	"DCHO",
	/* 15 */	"OVFLO"
	} ;



#define	SPCL_CASE( x )	case ( (x) & REGEN_A_METAMASK ) :


static	int	addr ;					/*  retain value as DCH address for output and input segments	*/
//static int	addrMask	= 0x0000FFFF ;		/*  Nova and Eclipse DCH address map	*/
static	int	addrMask	= 0x0007FFFF ;		/*  MV DCH address map			*/
//static int	extDCHbit	= REGEN_S_XMAPSEL ;	/*  17th address bit's signal		*/
static	int	extDCHbit	= REGEN_S_DCHM1 ;	/*  17th address bit's signal - LMCO	*/

static	int	lastDCHaddress	= -1 ;
static	int	lastDCHdatum	= -1 ;
static	int	lastDCHtype	= -1 ;


		/*----------------------------------------------*/
		/*		   regen_trace_exec		*/
		/*----------------------------------------------*/

	static int regen_trace_exec( int step, int t, int value )
		{
		if ( TRC_MICRO )
			{
			if ( ! (t & REGEN_A_METABIT) )
				{
				printf( "\n\t\t%2d:  0x%08x ", step, value ) ;
				if ( t & REGEN_B_USRAW )   printf( " USRAW" ) ;
				if ( t & REGEN_B_USREQ )   printf( " USREQ" ) ;
				if ( t & REGEN_B_RQENB )   printf( " RQENB" ) ;
				if ( t & REGEN_B_DCHA  )   printf( " DCHA"  ) ;
				if ( t & REGEN_B_SIGMASK ) printf( " %s", p1_2_sigs[ ((value >> 24)& 0x0F) ] ) ;
				if ( t & REGEN_A_P1_DS  )  printf( " <P1-DS>"   ) ;
				if ( t & REGEN_A_P1_DATA)  printf( " <P1-DATA>" ) ;
				if ( t & REGEN_B_LED1   )  printf( " LED-1"     ) ;
				if ( t & REGEN_B_LED2   )  printf( " LED-2"     ) ;
				}
			else switch ( (t & REGEN_A_METAMASK) )
				{
			SPCL_CASE( REGEN_A_READP2 ) 
				printf( "\n\t\t%2d:  <READ-P2> = 0x%08x ", step, value ) ;
				break ;

			SPCL_CASE( REGEN_A_SKP )
				printf( "\n\t\t%2d:  <SKPXX> = %d ", step, value ) ;
				break ;

			SPCL_CASE( REGEN_A_CLEAR )
				printf( "\n\t\t%2d:  <CLEAR> ", step ) ;
				break ;

			SPCL_CASE( REGEN_A_END )
				printf( "\n\t\t%2d:  0x00000000  <END> ", step ) ;
				break ;

			SPCL_CASE( REGEN_A_DCHADDR )
				printf( "\n\t\t%2d:  <DCH-ADDR> = 0x%04x ", step, value ) ;
				break ;

			SPCL_CASE( REGEN_A_DCHREAD )
				printf( "\n\t\t%2d:  <DCH-READ>[0x%08x] = 0x%08x ", step, addr, (value & 0xFFFF) ) ;
				break ;

			SPCL_CASE( REGEN_A_DCHWRITE)
				printf( "\n\t\t%2d:  <DCH-WRITE> [0x%04x] = 0x%04x ", step, addr, (value & 0xFFFF) ) ;
				break ;

			SPCL_CASE( REGEN_A_DCHLMAP )
				printf( "\n\t\t%2d:  <DCH-LMAP> [0x%04x] = 0x%04x ", step, addr, (value & 0xFFFF) ) ;
				break ;

			SPCL_CASE( REGEN_A_INTEN )
				printf( "\n\t\t%2d:  <INT-RESTORE> ", step ) ;
				break ;

			SPCL_CASE( REGEN_A_INTDS )
				printf( "\n\t\t%2d:  <INT-DISABLE> ", step ) ;
				break ;

			SPCL_CASE( REGEN_A_WAIT_DONE )
				printf( "\n\t\t%2d:  <WAIT-DONE> ", step ) ;
				break ;

			SPCL_CASE( REGEN_A_LAST_P1 )
				printf( "\n\t\t%2d:   <LAST-P1> ", step ) ;
				break ;

			SPCL_CASE( REGEN_A_DELAY_P2 )
				printf( "\n\t\t%2d:   <DELAY-P2> ", step ) ;
				break ;

			default:
				printf( "\nREGEN: unknown special case: 0x%08x \n", t ) ;
				break ;
				}
			if ( TRC_PAUSE )
				{
				/*  <wait for user response to continue>  */
			//###	printf( "\n...  " ) ; fflush( stdout ) ;
			//###	tty_gchar( 0 ) ;
				}
			}
		return ( 0 ) ;
		}


#define	TRACE_EXEC( s, t, v )	if ( TRC_MICRO ) regen_trace_exec( s, t, v ) ;


		/*----------------------------------------------*/
		/*		      regen_exec		*/
		/*----------------------------------------------*/

	static int regen_exec( int function, int datum, int inst )
		{
		int *		mptr ;
		int		t ;
		int		dst ;
		uint32		result ;
		int *		microDefs ;
		int		step ;
		int		data ;

		/*------------------------------------------------------*/
		/*  Micro-sequence interpreter for RAW mode.		*/
		/*------------------------------------------------------*/

		step	= 0 ;			/*  current micro-instruction step number  */
		result	= 0 ;			/*  returned result (depends upon microcode)  */
		
		if ( TRC_MICRO )
			{ printf( "\n\t%s ", entry_defs[function].eSectionName ) ; }
		microDefs = &entry_table[ entry_defs[(function)].eSectionStart ] ;

		REGEN_ENTER_CRITICAL_SECTION

		if ( microDefs )
		    for ( mptr = microDefs, step = 0 ; (t=*mptr) != SECTION_END ; ++mptr, ++step )
			{
			/*
			 * (better performance if 0x1000 bit tested for "special function"
			 *  existance rather than multiple 'if' statements... next rev, eh?)
			 */

			if ( ! (t & REGEN_A_METABIT) )
				{
				/*  'standard' signal control function -
				 *  determine what DS and DATA should be sent to P1...
				 */

				//$$ BKR honour retain-last-P1-DS-value option
				dst = (retain_ds) ? (hw_last(HW_W_P1) & 0x003F0000) : 0 ;
				if (t & REGEN_A_P1_DS)	/*  determine P1-DS value  */
					{
					dst = (datum & 0x003F0000) ;
					}
				dst|= (t & REGEN_A_P1_DATA) ?	/*  determine P1-DATA value  */
					  (datum & 0x0000FFFF)
					: 0 ;

				dst|= (t & 0xFFC00000) ;	/*  determine signals + LEDs value  */

				/*  now test for special cases or handling... */

				if ( t & REGEN_A_SMASK )
					{
					if ( (t & REGEN_A_METAMASK) & (REGEN_A_DIX | REGEN_A_DOX) )
						{
						/*  perform DIA|B|C/DOA|B|C signal substitution  */
						dst = (dst & ~(0x0F  << 24))
						    | dixDox_2_p1[ ((datum >> 24) & 0x07) ] ;
						}
					else if ( (t & REGEN_A_METAMASK)  & REGEN_A_SCP )
						{
						/*  perform S|C|P signal substitution  */
						dst = (dst & ~(0x0F  << 24))
						    | scp_2_p1[ ((datum >> 22) & 0x03) ] ;
						}
					else if ( (t & REGEN_A_METAMASK)  & REGEN_A_PIO )
						{
						dst = (dst & ~(037  << 24))
						    | (((inst >> 6) & 037) << 24) ;
						}
					}

				/*  output the value  */
				TRACE_EXEC( step, t, dst )
//###
//### need to honour hw_p1_write() int result returned...

				hw_p1_write( dst ) ;
				}
			else switch ( t & REGEN_A_METAMASK )
				{

			SPCL_CASE( REGEN_A_READP2 ) 
				/*  read P2 value, save as returned result value  */
				hw_p2_read( &result ) ;
				INVERT_P2( result ) 
				TRACE_EXEC( step, t, result )
				break ;

			SPCL_CASE( REGEN_A_SKP )
				/*  higher-level SKPXX request - use 'result' value
				 *  from probably <READ-P2> command, then
				 *  update 'result' value [probably] returned
				 */
				switch ( ((datum >> 22) & 0x03) )
					{
				case 0:	/* BN */ result = (result & REGEN_S_SELB)? 1 : 0 ; break ;
				case 1:	/* BZ */ result = (result & REGEN_S_SELB)? 0 : 1 ; break ;
				case 2:	/* DN */ result = (result & REGEN_S_SELD)? 1 : 0 ; break ;
				case 3:	/* DZ */ result = (result & REGEN_S_SELD)? 0 : 1 ; break ;
					}
				TRACE_EXEC( step, t, result )
				break ;

			SPCL_CASE( REGEN_A_CLEAR )
				/*  clear P1 value  */
				TRACE_EXEC( step, t, result )
				hw_p1_write( 0 ) ;
				break ;

			SPCL_CASE( REGEN_A_END )
				/*  terminate micro sequence  */
				TRACE_EXEC( step, t, result )
				break ;

			SPCL_CASE( REGEN_A_DCHADDR )
				/*  save DCH address contained in current 'result'
				 *  probably loaded from previous <READ-P2> command
				 */
				/* (original code)
				 *
				 * addr = result & addrMask ;
				 */
				/*  address calculation now supports 15, 16, 17, and 19 bit
				 *  I/O addresses.  Refer to MV interface design specification
				 *  for complete rundown.  'addrMask' controls size of final value.
				 */
				addr = ( (result & REGEN_S_DATA_MASK)
				      | ((result & extDCHbit /* REGEN_S_DCHM1 - LMCO Demo _ONLY_! */) ? 0x00010000 : 0)
				      | ((result & 0x00030000) << 1)
					) & addrMask 
				      ;
				TRACE_EXEC( step, t, result )
				break ;


			SPCL_CASE( REGEN_A_DCHREAD )
				data = (regen_DCHread) ?
					  (* (int (*)(int))(regen_DCHread) )( addr )
					: 0 ;
				datum = (datum & 0xFFFF0000) | (data & 0x0000FFFF) ;
				if ( TRC_MICRO )
					{
					TRACE_EXEC( step, t, (datum & 0xFFFF) ) ;
					}
//###
//%%%		printf( "\n\t\t<DCH-READ>[0x%08x] = 0x%08x ", addr, (datum & 0xFFFF) ) ;

				lastDCHaddress	= addr ;
				lastDCHdatum	= datum & 0xFFFF ;
				lastDCHtype	= REGEN_DCH_OUTPUT ;
				break ;


			SPCL_CASE( REGEN_A_DCHWRITE)
				if ( regen_DCHwrite )
					{
//###
//%%%	printf( "\n\t\t<DCH-WRITE> [0x%04x] = 0x%04x ", addr, (result & 0xFFFF) ) ; fflush( stdout ) ;

					(* (int (*)(int,int))(regen_DCHwrite))( addr, (result & 0xFFFF) ) ;
					}
				if ( TRC_MICRO )
					{ TRACE_EXEC( step, t, (datum & 0xFFFF) ) ; }

				lastDCHaddress	= addr ;
				lastDCHdatum	= result & 0xFFFF ;
				lastDCHtype	= REGEN_DCH_INPUT ;
				break ;

			SPCL_CASE( REGEN_A_DCHLMAP )
				if ( regen_DCHlmap )
					{
					(* (int (*)(int,int))regen_DCHlmap)( addr, (result & 0xFFFF) ) ;
					}
				if ( TRC_MICRO )
					{ TRACE_EXEC( step, t, (datum & 0xFFFF) ) ; }
				lastDCHaddress	= addr ;
				lastDCHdatum	= result & 0xFFFF ;
				lastDCHtype	= REGEN_DCH_LMAP ;
				break ;

			SPCL_CASE( REGEN_A_INTEN )
				TRACE_EXEC( step, t, result )
				break ;

			SPCL_CASE( REGEN_A_INTDS )
				TRACE_EXEC( step, t, result )
				break ;

			SPCL_CASE( REGEN_A_WAIT_DONE )
				/*  wait for reGen DONE flag  */
				TRACE_EXEC( step, t, result )
				{
				int	z ;

				for ( z = 0 ; z < REGEN_TIMEOUT /* arbitrary time out */ ; ++z )
				    {
				    hw_p2_read( &result ) ;
				    if ( result & REGEN_S_DONE )
					{ 
					break ;
					}
				    }
				if ( z >= REGEN_TIMEOUT )
					{
					// TIMEOUT !!!
					printf( "\nREGEN: <WAIT-DONE> timeout \n" ) ;
					fflush( stdout ) ;
					}
				else if ( z > maxSmartWait )
					{
					maxSmartWait = z ;
					}
				// could "log" time required here: # 'hw_P2_read()'s done
				}
				/*  WARNING:  this rev returns last P2 value read in 'result'  */
				break ;

			SPCL_CASE( REGEN_A_LAST_P1 )
				TRACE_EXEC( step, t, result )
				hw_p1_write( hw_last(HW_W_P1) /*$$$ hw_last_value(0) */ ) ;
				break ;

			SPCL_CASE( REGEN_A_DELAY_P2 )
				hw_p2_read( &result ) ;	/*  ignore read result  */
				TRACE_EXEC( step, t, result )
				break ;

			default:
				TRACE_EXEC( step, t, result )
				printf( "\nREGEN: unknown special case: 0x%08x \n", t ) ;
				break ;
				}
			}

		REGEN_EXIT_CRITICAL_SECTION

		if ( TRC_MICRO )
			{ printf( " \n\t\treturn: 0x%08x \n", result ) ; }
		return ( result ) ;
		}	/*  end of 'regen_exec'  */


		/*----------------------------------------------*/
		/*		     regen_atoi			*/
		/*----------------------------------------------*/

	static int regen_atoi( char * str, unsigned * value )
		{
		unsigned	t ;
		char		c ;
		int		digCnt ;
		int		minus ;
		int		comp ;
		int		radix ;
		char *		goodDigits ;
		int		pos ;

		/*------------------------------------------------------*/
		/*  Convert ASCII string to integer.			*/
		/*							*/
		/*  enter:	str		char * to ASCII string,	*/
		/*		value		* to integer, or NULL.	*/
		/*							*/
		/*  return:	-1		str is NULL,		*/
		/*				bad digit for radix,	*/
		/*				no digits seen,		*/
		/*		 > 0		good conversion - count	*/
		/*				of digits seen;		*/
		/*				* value has number if	*/
		/*				specified.		*/
		/*							*/
		/*	handle '+', '-', '~' prefixes			*/
		/*	ignore embedded '_', ',' and '.' characters	*/
		/*	handle "0x" hex    numbers			*/
		/*	handle "0b" binary numbers			*/
		/*	handle "0"  octal  numbers			*/
		/*	else assume decimal number			*/
		/*------------------------------------------------------*/

		comp	= minus = digCnt = 0 ;
		t	=  0 ;
		radix	= 10 ;		/*  assume decimal number  */
		goodDigits = "0123456789" ;
		if ( ! (str) )
			{
			return ( -1 ) ;
			}
		c = *str ;
		if ( c == '+' )
			{
			minus = 0 ;
			++str ;
			}
		else if ( c == '-' )
			{
			minus = 1 ;
			++str ;
			}
		else if ( c == '~' )
			{
			comp = 1 ;
			++str ;
			}
		else if ( (c == '0') && ((*(str+1) == 'X') || (*(str+1) == 'x')) )
			{
			/*  hex number  */
			radix = 16 ;
			goodDigits = "0123456789ABCDEF" ;
			str += 2 ;
			}
		else if ( (c == '0') && ((*(str+1) == 'B') || (*(str+1) == 'b')) )
			{
			/*  binary number  */
			radix = 2 ;
			goodDigits = "01" ;
			str += 2 ;
			}
		else if ( c == '0' )
			{
			radix = 8 ;
			goodDigits = "01234567" ;
			}
		for ( ; (c=*str) ; ++str )
		    if ( (c != ',') && (c != '.') && (c != '_') )
			{
			if ( isalpha(c) )
				{
				c = (char) toupper( c ) ;	/*  convert to upper case  */
				}
			if ( strchr(goodDigits,c) == NULL )
				{
				return ( -1 ) ;	/*  illegal number character  */
				}
			/* the following works with dynamic string vars but not
			 * guaranteed if string constants are used:
			 * ('goodDigits' is a var)
			 */ 
			pos = (int) (strchr(goodDigits,c) - goodDigits) ;
			t = (unsigned) ((unsigned)(t * radix) + (unsigned)(pos)) ;
			++digCnt ;
			}

		if ( ! (digCnt) )
			{
			return ( -1 ) ;		/*  no digits seen */
			}
		if ( minus )
			{
			t = (unsigned) (- (int) t) ;
			}
		if ( comp )
			{
			t = ~ t ;
			}
		if ( value )
			{
			*value = t ;
			}
		return ( digCnt ) ;
		}	/*  end of 'regen_atoi'  */


		/*----------------------------------------------*/
		/*		     regen_def			*/
		/*----------------------------------------------*/

	static int regen_def( char * defPtr, int * intPtr )
		{
		int		t ;
		char *		p ;
		Micro_def *	mptr ;
		int		count ;
		int		a ;

		/*------------------------------------------------------*/
		/*							*/
		/*  return:	< 0	match error,			*/
		/*			or duplicate entry in item,	*/
		/*			or duplicate bits used		*/
		/*		  0	comment/nothing on the line	*/
		/*		> 0	at least one item set		*/
		/*------------------------------------------------------*/

		if ( (defPtr == NULL) || (intPtr == NULL) )
			{
			return ( -1 ) ;
			}
		t	= 0 ;			/*  default to nothing(!)  */
		count	= 0 ;
		for ( ; *defPtr ; )
			{
			/*  move past any initial whitespace  */

			for ( ; (*defPtr) && (strchr(WHITESPACE_CHARS,*defPtr)) ; ++defPtr )
				{
				}

			/*  check for end of string or comment indicator  */

			if ( (! *defPtr) || (strchr(COMMENT_CHARS,*defPtr)) )
				{
				break ;
				}

			/*  move past the next "word"  */

			for ( p = defPtr ; (*defPtr) && (! strchr(WHITESPACE_CHARS,*defPtr)) && (! strchr(COMMENT_CHARS,*defPtr)) ; ++defPtr )
				{
				/*  look for next whitespace character, comment character or \0 byte  */
				}

			/*  p - (defPtr-1) contains our 'word'.  Don't modify original string even if easier */

			a = (defPtr - p) ;

			if ( '=' == *p )
				{
				int		i ;
				int		z ;
				char		c1 ;

				c1	= *defPtr ;
				*defPtr	= '\0' ;
				z = regen_atoi( (++p), (unsigned *) &i ) ;
				*defPtr	= c1 ;
				if ( z < 0 )
					{
					return ( -1 ) ;
					}
				t |= ((i & 0xFF) << 24) /* shift data to P1 command byte */ ;
				}
			else
				{
				for ( mptr = micro_defs ; mptr->mName ; ++mptr )
				   if ( (int) strlen(mptr->mName) == (int) a )
				      if ( strnicmp(mptr->mName,p,a) == 0 )
					{
					if ( t & mptr->mValue )
						{
						/*  overwriting or defining duplicate bits */
	
						return ( -1 ) ;
						}
					t |= mptr->mValue ;
					++count ;
					break ;
					}
				if ( ! (mptr->mName) )
					{
					/*  unknown item, don't update value, return error  */
					/*  What about checking for pure numeric value that is
					 *  to be placed in the contents, eh?
					 */
					return ( -1 ) ;
					}
				}
			}

		/*  none or more items found  */

		*intPtr	= t ;
		return ( (count) ? 1 : 0 ) ;
		}	/*  end of 'regen_def'  */



		/*----------------------------------------------*/
		/*		     pio_request		*/
		/*----------------------------------------------*/

	static int pio_request( int request )
		{
		int		timeout ;
		uint32		last_done ;
		uint32		p2 ;

		if ( ! (request & 0x40000000) )
			{
			printf( "\n pio_request( 0x%08x ): raw mode command ", request ) ;
		//###	HW_WRITE_P1( request )
			if ( hw_p1_write(request) == -1 )
				{
		//###		// PIO_ERROR( REGEN_S_??? )
		//###		{ printf( "  regen P1 write error! \n" ) ; fflush( stdout ) ; }
		//###		return ( -1 ) ;
				}
			return ( 0 ) ;
			}
		if ( 0 /* trace */ )
		  if ( ! (request & 0x40000000) )
			{
			/* RAW mode request */
			char		tmp [256] ;
			static char *	hwsigs[16] =
				{
				  "",    "DATIA", "DATOA", "DATIB", "DATOB", "DATIC", "DATOC", "STRT"
				, "CLR", "IOPLS", "IORST", "MSKO",  "INTA",  "DCHI",  "DCHO",  "OVFLO"
				} ;
			sprintf(  tmp 
				, "\n  pio_request( 0x%08x ):  %02x_%02x_%04x    %02o  %06o  %s %s %s "
				//
				,   request
				, ((request >> 24) & 0x00FF)
				, ((request >> 16) & 0x00FF)
				, ( request        & 0xFFFF)
				//
				, ((request >> 16) & 0x003F)
				, ( request        & 0xFFFF)
				, ((request & 0x20000000) ? "RQENB" : "     ")
				, ((request & 0x10000000) ? "DCHA"  : "    " )
				, hwsigs[ ((request & 0x0F000000) >> 24) ]
				) ;
			printf( tmp ) ; fflush( stdout ) ;
			}
		else if ( (request & 0x60000000) == 0x40000000 )
			{
			/* PIO instruction */
			static char * parrot1[8] =
				{ "NIO", "DIA", "DOA", "DIB", "DOB", "DIC", "DOC", "SKP" } ;
			static char * parrot2[4] =
				{ "  ", "S ", "C ", "P " } ;
			static char * parrot3[4] =
				{ "BN", "BZ", "DN", "DZ" } ;

			printf( "\n pio_request( 0x%08x ): PIO instruction: %s%s =%07o [x%04x], %02o  %s ",
			  request
			, parrot1[ ((request >> 26) & 7) ]
			, ((request & 0x1C000000) == 0x1C000000)
				? (parrot3[ ((request >> 24) & 3) ])
				: (parrot2[ ((request >> 24) & 3) ]) 
			,  (request        & 0177777)
			,  (request        & 0177777)
			, ((request >> 16) & 077)
			,    ((request & 0x1C3F0000) == 0x143F0000)
			  ? "IORST"
			  :  ((request & 0x1C3F0000) == 0x103F0000)
			  ? "MSKO"
			  :  ((request & 0x1C3F0000) == 0x0C3F0000)
			  ? "INTA"
			  : ""
			) ;
			}
		else switch ( (request & 0x7F000000) | PIO_FLAG ) /* SM_CMD_MASK = 0???? */
			{
		case SM_GET_DATUM:
			printf( "\n pio_request( 0x%08x ): get datum( %2d )  ", request, ((request >> 16) & 0x0F) ) ;
			break ;
		case SM_SET_DATUM:
			printf( "\n pio_request( 0x%08x ): set datum( %2d ) = %d ", request, ((request >> 16) & 0x0F), (request & 0x0FFFF) ) ; 
			break ;
		case SM_DCH_PRE:
			printf( "\n pio_request( 0x%08x ): DCH PRE ", request ) ; 
			break ;
		case SM_DCH_POST:
			printf( "\n pio_request( 0x%08x ): DCH POST ", request ) ;
			break ;
		default:
			printf( "\n pio_request( 0x%08x ): invalid request! ", request ) ; break ;
			}
	//###	fflush( stdout ) ;

		if ( TRC_MICRO )
			{
			}

		REGEN_ENTER_CRITICAL_SECTION

		/*  get last P2 'P2_DONE' bit value  */
		last_done = hw_last(HW_W_P2) & REGEN_PIO_DONE ;

//### printf( "last_done = %08x \n", last_done ) ; fflush( stdout ) ;

		/*  make sure our command byte is unique so it will be
		**  recognized by reGenerate as a new command;
		**  complement high-order bit ('P1_REQ' bit)
		**  if it is a repeat of the last command.
		*/
		if ( (hw_last(HW_W_P1) & 0xFFFFFFFF) == (request & 0xFFFFFFFF) )
			{
			request &= (~REGEN_PIO_REQ) ;
			request |= (~hw_last(HW_W_P1)) & REGEN_PIO_REQ ;
			}		/*  get current/last P2 done value to check when command done  */

//### printf( "   write P1: 0x%08x \n", request ) ; fflush( stdout ) ;

		if ( hw_p1_write(request) == -1 )
			{
	//###		// SMART_ERROR( REGEN_S_??? )
	//###		{ printf( "  regen P1 write error! \n" ) ; fflush( stdout ) ; }
	//###		return ( -1 ) ;
			}
		timeout	= 0 ;
		do	{	/* (assume at least one time through loop */
			if ( (++timeout) > REGEN_TIMEOUT )
				{
				// SMART_ERROR( REGEN_S_TIMEOUT )
				{
				printf( "  regen timeout - P1 command: 0x%08X ! \n", request ) ;
				fflush( stdout ) ;
				}

				REGEN_EXIT_CRITICAL_SECTION
				return ( p2 ) ;
				//$$$ should we return 0x00FFFFFF as error indicator?
				}
			hw_p2_read( &p2 ) ;
			}
		    while ( (p2 & REGEN_PIO_DONE) == last_done ) ;

		REGEN_EXIT_CRITICAL_SECTION

		INVERT_P2( p2 )	//$$$$ 
		if ( 0 /* trace */ )
			{ printf( "  [0%06o, x%08x] ", (unsigned) p2 & 0x0FFFF, (unsigned) p2 ) ; fflush( stdout ) ; }
		return ( p2 /* & 0x7FFFFFFF */ ) ;
		}	/*  end of 'pio_request'  */



	/*==============================================================*/
	/*			      regen_iorst			*/
	/*==============================================================*/

int regen_iorst( void )
	{
	int		result ;

	/*--------------------------------------------------------------*/
	/*  Issue IORST signal.						*/
	/*								*/
	/*  enter:	no parameter					*/
	/*								*/
	/*  return:	 0	signal sent				*/
	/*								*/
	/*  Warning:	Some silly vendor controllers depend upon the	*/
	/*		data bus lines to be 0 during the IORST signal	*/
	/*		as they load data from the bus during the	*/
	/*		IORST signal time period!!!			*/
	/*--------------------------------------------------------------*/

	INIT_CHECK
	result = (REGEN_PIO_MODE)
			? pio_request( SM_IORST )
			: REGEN_MICROCODE( REGEN_E_IORST, 0, 0 ) ;
	return ( result ) ;
	}	/*  end of 'regen_iorst'  */


	/*==============================================================*/
	/*			      regen_msko			*/
	/*==============================================================*/

int regen_msko( int mask )
	{
	int		result ;

	/*--------------------------------------------------------------*/
	/*  Execute MSKO function.					*/
	/*								*/
	/*  enter:	mask	new DG device interrupt mask		*/
	/*			(lowest 16-bits)			*/
	/*								*/
	/*  return:	 0	signal sent				*/
	/*--------------------------------------------------------------*/

	INIT_CHECK
	result = (REGEN_PIO_MODE)
			? pio_request( (SM_MSKO | (mask & 0x0000FFFF)) )
			: REGEN_MICROCODE( REGEN_E_MSKO, (mask & 0xFFFF), 0 ) ;
	return ( result ) ;
	}	/*  end of 'regen_msko'  */


	/*==============================================================*/
	/*			      regen_inta			*/
	/*==============================================================*/

int regen_inta( void )
	{
	int		result ;

	/*--------------------------------------------------------------*/
	/*  Return value of INTA instruction.				*/
	/*								*/
	/*  enter:	no parameter					*/
	/*								*/
	/*  return:	int	DG data bus value			*/
	/*								*/
	/*  WARNING:	We assume that device code 0 or 0xFFFF		*/
	/*		means nobody wants attention and that		*/
	/*		these are floating data bus values.		*/
	/*--------------------------------------------------------------*/

	INIT_CHECK
	result = (REGEN_PIO_MODE)
			? pio_request( SM_INTA )
			: REGEN_MICROCODE( REGEN_E_INTA, 0, 0 ) ;
	/* should a test for < 0 be done? */

//%%%	return ( result ) ;
/*$$$
IOTEST - return hardware for N3IOV
$$$*/
	if ( ((result & 0xFFFF) == 0) || ((result & 0xFFFF) == 0xFFFF) )
		{
		result = -1 ;
		}
	return ( result ) ;
	}	/*  end of 'regen_inta'  */


	/*==============================================================*/
	/*			  regen_instruction			*/
	/*==============================================================*/

int regen_instruction( int inst, int datum )
	{
	int		result ;

	/*--------------------------------------------------------------*/
	/*  Execute I/O instruction specified via reGenerate hardware.	*/
	/*								*/
	/*  enter:	inst		instruction to execute (assumed	*/
	/*				 to be DG I/O instruction)	*/
	/*		datum		possible data to use		*/
	/*								*/
	/*  return:	skip instruction:				*/
	/*		 0		skip not taken for condition	*/
	/*		 1		skip     taken for condition	*/
	/*								*/
	/*		non-skip instruction:				*/
	/*								*/
	/*		result		returned [P2] DATA value	*/
	/*--------------------------------------------------------------*/

	INIT_CHECK
	if ( 062677 == inst /* IORST */ )
		{ return ( regen_iorst() ) ; }
	if ( 062077 == inst /* MSKO */ )
		{ return ( regen_msko(datum) ) ; }
	if ( 061477 == inst /* INTA */ )
		{ return ( regen_inta() ) ; }

	if (REGEN_PIO_MODE )
		{
		result = pio_request( (SM_INSTRUCTION | (datum & 0x0000FFFF) | ((inst & 077) << 16) | (((inst & 003700) << 18))) ) ;
		if ( (inst & (07 << 8)) == (07 << 8) /* SKP? (What about CPU <077> instructions?) */ )
			{
			switch ( ((inst >> 6) & 0x03) )
				{
			case 0:	/* BN */ result = (result & REGEN_S_SELB)? 1 : 0 ; break ;
			case 1:	/* BZ */ result = (result & REGEN_S_SELB)? 0 : 1 ; break ;
			case 2:	/* DN */ result = (result & REGEN_S_SELD)? 1 : 0 ; break ;
			case 3:	/* DZ */ result = (result & REGEN_S_SELD)? 0 : 1 ; break ;
				}
			}
		}
	else
		{
		datum = (((inst & 0xFFFF) << 16) | (datum & 0xFFFF)) ;
		result = (inst & (07 << 8)) ;  /* isolate instruction */
		if      ( result == (07 << 8) /* SKP? (What about CPU <077> instructions?) */ )
			{ result = REGEN_MICROCODE( REGEN_E_SKPXX, datum, inst ) ; }
		else if ( result == (00 << 8) /* NIO */ )
			{ result = REGEN_MICROCODE( ((inst & (0x03 << 6)) ? REGEN_E_NIOY : REGEN_E_NIO), datum, inst ) ; }
		else if ( inst & (01 << 8) /* DIx */ )
			{ result = REGEN_MICROCODE( ((inst & (0x03 << 6)) ? REGEN_E_DIXY : REGEN_E_DIX), datum, inst ) ; }
		else  /* DOx */
			{ result = REGEN_MICROCODE( ((inst & (0x03 << 6)) ? REGEN_E_DOXY : REGEN_E_DOX), datum, inst ) ; }
		}
	return ( result & 0xFFFF ) ;
	}  /*  end of 'regen_instruction'  */




#define	UPDATE_CALLBACK( addr )				\
		old_routine = (void *) addr ;		\
		if ( routine ) addr  = routine ;	\
		break ;


	/*==============================================================*/
	/*			 regen_setCallback			*/
	/*==============================================================*/

void * regen_setCallback( int which, void * routine )
	{
	void *		old_routine ;

	/*--------------------------------------------------------------*/
	/*  Get and optionally set set specified regen callback		*/
	/*  routine address.						*/
	/*								*/
	/*  enter:	which		callback routine specifier	*/
	/*		routine		NULL to only retrieve current	*/
	/*				routine address, else address	*/
	/*				of appropriate callback routine	*/
	/*								*/
	/*  return:	NULL		invalid 'which' (callback)	*/
	/*				value;				*/
	/*		<> NULL		previous callback routine	*/
	/*				address (may also be NULL if	*/
	/*				 not previously set)		*/
	/*--------------------------------------------------------------*/

	old_routine = NULL ;
	switch ( which )
		{
	case REGEN_CB_DCH_READ :	UPDATE_CALLBACK( regen_DCHread	)
	case REGEN_CB_DCH_WRITE :	UPDATE_CALLBACK( regen_DCHwrite	)
	case REGEN_CB_DCH_LMAP :	UPDATE_CALLBACK( regen_DCHlmap	)
	case REGEN_CB_DCH_DONE :	UPDATE_CALLBACK( regen_DCHdone	)
		}
	return ( old_routine ) ;
	}	/*  end of 'regen_setCallback'  */


	/*==============================================================*/
	/*			    regen_intr_dch			*/
	/*==============================================================*/

int regen_intr_dch( int count )
	{
	int		status ;
	int		dchMode ;
	int		datum ;

	/*--------------------------------------------------------------*/
	/* process any outstanding DCH requests.			*/
	/*								*/
	/*  enter:	count	number of time to re-check DCH line	*/
	/*			after successful DCH transfer (kinda	*/
	/*			 like high-speed DCH checking)		*/
	/*								*/
	/*  return:	<> -1	DCHR/INTR status to caller (he can	*/
	/*			 handle INTR as he desires!)		*/
	/*								*/
	/*  notes:	EXTMAP is not used in this release.		*/
	/*		DATA0  is not used in this release.		*/
	/*		HSDCH  is not used in this release.		*/
	/*		Non-inverted flags are assumed (DCHR, INTR)	*/
	/*--------------------------------------------------------------*/

	/* (make DCH rechecking some countdown value so infinite loop
	**  can not hang the system)
	**
	**  status<16..31> = DCHA mem address word,
	**  status<22..23> = DCHM0, DCHM1 mode values
	** 
	**  DS0	DCHM0	DCHM1	Description
	**  ---	-----	-----	------------
	**   0	  0	  0	output
	**   0	  0	  1	increment
	**   0	  1	  0	input
	**   0	  1	  1	add
	**   1	  0	  0	"reserved" <undefined>
	**   1	  0	  1	"reserved" <undefined>
	**   1	  1	  0	load data channel map (from device controller)
	**   1	  1	  1	load data channel map (from device controller)
	**  			(same as 1 1 0 above)
	*/

	INIT_CHECK
	REGEN_ENTER_CRITICAL_SECTION

check_DCH_request:

	if ( REGEN_PIO_MODE )
		{
		/*----------------------------------------------*/
		/*		      PIO mode			*/
		/*----------------------------------------------*/

		status = pio_request( SM_DCH_PRE ) ;
		if ( status & REGEN_S_DCHR )
			{
			/*  address calculation now supports 15, 16, 17, and 19 bit
			**  I/O addresses.  Refer to MV interface design specification
			**  for complete rundown.  'addrMask' controls size of final value.
			*/
			datum = 0 ;
			addr = ( (status & REGEN_S_DATA_MASK)
			      | ((status & extDCHbit /* REGEN_S_DCHM1 - LMCO Demo _ONLY_! */) ? 0x00010000 : 0)
			      | ((status & 0x00030000) << 1)
				) & addrMask ;
			/*
			** <check for secret MV Read/Modify/Write mode in future rev?>
			*/
			dchMode = (status & (REGEN_S_DCHM0 | REGEN_S_DCHM1)) >> 24 ;
			if ( MVmode && (status & REGEN_S_DS0) )
				{
				dchMode = 4 ;
				}
			if ( ! DCHM1enable )		/* exclude DCHM1 from DCH mode? */
				{ dchMode = dchMode & 06 ; } /* mask out shifted DCHM1 bit */
			switch ( dchMode )
				{
			case 0:	/*------------------------------*/
				/*	      OUTPUT		*/
				/*------------------------------*/
			case 1:	/*------------------------------*/
				/*	      INCREMENT		*/
				/*------------------------------*/
				/*  increment memory location	*/
				/*  <not yet supported>		*/
				/*  same as OUTPUT in this rev  */

				++dcho_count ;
				datum = (regen_DCHread) ?
					  (* (int (*)(int))(regen_DCHread) )( addr )
					: 0 ;
				lastDCHaddress	= addr ;
				lastDCHdatum	= datum & 0x0000FFFF ;
				lastDCHtype	= REGEN_DCH_OUTPUT ;
				status = pio_request( SM_DCH_POST | lastDCHdatum ) ;
				/*  (nothing in DS with SM_DCHO in this rev)  */
				break ;

			case 2:	/*------------------------------*/
				/*	        INPUT		*/
				/*------------------------------*/
			case 3:	/*------------------------------*/
				/*	   ADD-TO-MEMORY	*/
				/*------------------------------*/
				/*  same as INPUT in this rev	*/

				++dchi_count ;
				status = pio_request( SM_DCH_POST ) ;	/*  get data word  */
				if ( regen_DCHwrite )
					{
					(* (int (*)(int,int))(regen_DCHwrite))( addr, (status & 0xFFFF) ) ;
					/* do not exit - critical section still active */
					}
				lastDCHaddress	= addr ;
				lastDCHdatum	= status & 0xFFFF ;
				lastDCHtype	= REGEN_DCH_INPUT ;
				break ;

			case 4:	/*------------------------------*/
				/*    Load DCH map from device	*/
				/*------------------------------*/

				++dchl_count ;
				status = pio_request( SM_DCH_POST ) ;	/*  get data word  */
				if ( regen_DCHlmap )
					{
					(* (int (*)(int,int))regen_DCHlmap)( addr, (status & 0xFFFF) ) ;
					/* do not exit - critical section still active */
					}
				lastDCHaddress	= addr ;
				lastDCHdatum	= status & 0xFFFF ;
				lastDCHtype	= REGEN_DCH_LMAP ;
				break ;
				}
			/*
			**  DCH debug/trace in here rather than DIO so that
			**  transfer is completed before trace statements are
			**  executed.
			*/
			if ( regen_DCHdone )
				{
				(* (int (*)(int,int,int)) regen_DCHdone)( lastDCHtype, lastDCHaddress, lastDCHdatum ) ;
				/* do not exit - critical section still active */
				}

			/*  check for another DCH request in case High Speed
			**  Data Channel is active?  This klunky code insures
			**  that 'count' is not tested unless we have handled
			**  a DCH transfer.  This behaviour may be changed as
			**  we may want to wait for a DCH for some number of
			**  checks, then wait for another number of checks
			**  after DCH transfer?
			*/
			if ( (count--) )
				{
				goto check_DCH_request ;
				}
			}
		}
	else
		{
		/*----------------------------------------------*/
		/*		      RAW mode			*/
		/*----------------------------------------------*/

		status = REGEN_MICROCODE( REGEN_E_INTR_DCHR, 0, 0 )
		if ( ! (status & REGEN_S_DCHR) )
			{
			/*	DCHR not seen	*/

			REGEN_MICROCODE( REGEN_E_INTR_DCHR_NO, 0, 0 )
			}
		else
			{
			/*	DCHR seen	*/

			status = REGEN_MICROCODE( REGEN_E_DCHA, 0, 0 )
			/*
			** <check for secret MV Read/Modify/Write mode in future rev?>
			*/
			dchMode = (status & (REGEN_S_DCHM0 | REGEN_S_DCHM1)) >> 24 ;
			if ( MVmode )
			    if ( status & REGEN_S_DS0 )
				{
				dchMode = 4 ;
				}
			if ( ! DCHM1enable )		/* exclude DCHM1 from DCH mode? */
				{ dchMode = dchMode & 06 ; } /* mask out shifted DCHM1 bit */
			switch ( dchMode )
				{
			case 0:	/*------------------------------*/
				/*	      OUTPUT		*/
				/*------------------------------*/
				++dcho_count ;
				REGEN_MICROCODE( REGEN_E_DCHO, status, 0 )
				break ;

			case 1:	/*------------------------------*/
				/*	      INCREMENT		*/
				/*------------------------------*/
				/*  increment memory location  */
				/*  <not yet supported>  */
				/*  same as OUTPUT in this rev  */
				++dcho_count ;
				REGEN_MICROCODE( REGEN_E_DCHO, status, 0 )
				break ;

			case 2:	/*------------------------------*/
				/*	        INPUT		*/
				/*------------------------------*/
				++dchi_count ;
				REGEN_MICROCODE( REGEN_E_DCHI, status, 0 )
				break ;

			case 3:	/*------------------------------*/
				/*	   ADD-TO-MEMORY	*/
				/*------------------------------*/
				/*  same as INPUT in this rev	*/
				++dchi_count ;
				REGEN_MICROCODE( REGEN_E_DCHI, status, 0 )
				break ;

			case 4:	/*------------------------------*/
				/*    Load DCH map from device	*/
				/*------------------------------*/

				++dchl_count ;
				REGEN_MICROCODE( REGEN_E_DCHLMAP, status, 0 )
				break ;
				}
			/*
			**  DCH debug/trace in here rather than DIO so that
			**  transfer is completed before trace statements are
			**  executed.
			*/
			if ( regen_DCHdone )
				{
				(* (int (*)(int,int,int)) regen_DCHdone)( lastDCHtype, lastDCHaddress, lastDCHdatum ) ;
				/* do not exit - critical section still active */
				}
			/*
			**  check for another DCH request in case High Speed
			**  Data Channel is active?  This klunky code insures
			**  that 'count' is not tested unless we have handled
			**  a DCH transfer.  This behaviour may be changed as
			**  we may want to wait for a DCH for some number of
			**  checks, then wait for another number of checks
			**  after DCH transfer?
			*/
			if ( (count--) )
				{
				goto check_DCH_request ;
				}
			}
		}
	REGEN_EXIT_CRITICAL_SECTION
	return ( status ) ;
	}	/*  end of 'regen_intr_dch'  */



	/*==============================================================*/
	/*			    regen_delay 			*/
	/*==============================================================*/

int regen_delay( int count )
	{
	uint32		p2 ;

	/*--------------------------------------------------------------*/
	/*  Delay for specified "time" period - really number of hard-	*/
	/*  ware [PCI bus] read or write cycles.			*/
	/*								*/
	/*  enter:	count	< 0 is -count of hw read  cycles;	*/
	/*			> 0 is  count of hw write cycles	*/
	/*								*/
	/*  return:	0						*/
	/*--------------------------------------------------------------*/


	if ( count < 0 )
		{
		do	{
			hw_p2_read( &p2 ) ;
			}
		    while ( (++count) ) ;
		}
	else if ( count > 0 )
		{
		do	{
			hw_p1_write( hw_last(HW_W_P1) /* hw_last_value(0) */ ) ;
			hw_p2_read( &p2 ) ;
			}
		    while ( (--count) ) ;
		}
	return ( 0 ) ;
	}	/*  end of 'regen_delay'  */


	/*==============================================================*/
	/*			     regen_term				*/
	/*==============================================================*/

int regen_term( void )
	{
	/*--------------------------------------------------------------*/
	/*  Terminate the REGEN system.					*/
	/*								*/
	/*  enter:	no parameters					*/
	/*								*/
	/*  return:	-1	termination error (regen_errno has	*/
	/*			 reason, regen_get_errno() and/or	*/
	/*			 regen_get_errstr() returns value/string)*/
	/*		 0	terminated okay.			*/
	/*--------------------------------------------------------------*/

	if (! regen_inited)
		{ REGEN_ERROR_RETURN( REGEN_S_ALREADY ) }
	regen_errno  = -1 ;		/*  set no-last-error value	*/
	regen_inited =  0 ;		/* (in case multi-threaded)	*/
	if (hw_term() < 0)
		{ REGEN_ERROR_RETURN( REGEN_S_BAD_HW ) }
	return ( 0 ) ;
	}	/*  end of 'regen_term'  */


		/*----------------------------------------------*/
		/*		     pio_init			*/
		/*----------------------------------------------*/

	static int pio_init( char * fptr, FILE * logfp, char * prefix )
		{
		uint32		p2 ;
		int		t ;
		int		i ;
		int		a ;
		int		c ;
		char		sectionName[ REGEN_STRING_SIZE ] ;
		static struct
			{
			char *	item_name ;		/* PIO item name	*/
			int	item_num ;		/* PIO item number	*/
			char *	item_desc ;		/* PIO item description	*/
			}  pio_item[] =
				{
				{ "REV"  ,  0, "reGenerate firmware revision"	},
				{ "T0"	 ,  1, "pre-/post-instruction delay (before/after DS)"	},
				{ "T1"	 ,  2, "pre-/post-DS_n delay"		},
				{ "T2"	 ,  3, "pre-/post-DATA setup delay"	},
				{ "T3"	 ,  4, "DOx and MSKO pulse width"	},
				{ "T4"	 ,  5, "DIx and INTA pulse width"	},
				{ "T5"	 ,  6, "STRT/CLR/IOPLS pulse width"	},
				{ "T6"	 ,  7, "IORST pulse width"		},
				{ "RQENB",  8, "RQENB pulse width"		},
				{ "D0"	 ,  9, "DCHA pulse width"		},
				{ "D1"	 , 10, "pre/post DCHI/DCHO pulse delay"	},
				{ "D2"	 , 11, "DCHI pulse width"		},
				{ "D3"	 , 12, "DCHO pulse width"		},
				{ NULL   ,  0, NULL				}
				} ;	

		/* return:	  0	good
		**		< 0	error (of some type)
		*/
		c = 0 ;
		sectionName[0] = '\0' ;
		if ( prefix != NULL )
			{ strcpy( sectionName, prefix ) ; }
		strcat( sectionName, "PIO" ) ;

		hw_p2_read( &p2 ) ;			/* get known P2 value */
		a = pio_request( SM_GET_REV ) ;
		if ( a == -1 )
			{
			/*  timeout or other init error?  try command again 
			**  so we will synchronize (toggle) the P2_DONE flag.
			*/
			a = pio_request( SM_GET_REV ) ;
			if ( a == -1 )
				{
				/*  oops - more serious error  */
				return ( a ) ;
				}
			}

		for ( i = 0 ; pio_item[i].item_name != NULL ; ++i )
			{
			a = cfg_getInteger( fptr, sectionName, pio_item[i].item_name, &t ) ;
			if ( CFG_S_GOOD == a  )
				{
				if ( logfp != NULL )
					{
					if ( c == 0 )
						{
						fprintf( logfp,	"\n\nPIO definitions for [%s]: \n\n"
								"           Name    Value  \n"
								"           ----    -----  \n",
								sectionName
							) ;
						}
					fprintf( logfp, "           %-5s   %5d  \n", pio_item[i].item_name, (t & 0xFFFF) ) ;
					}
				a = pio_request( SM_SET_DATUM | (pio_item[i].item_num << 16) | (t & 0xFFFF) ) ;
				if ( a == -1 )
					{
					//$$$ error!
					}
				++c ;
				}
			}

		if ( logfp )
			{
			fprintf( logfp,	"\n\nPIO configuration: \n\n"
					"   Item    Name    Value       Hex \n"
					"   ----    ----    -----    --------- \n" ) ;
			for ( i = 0 ; pio_item[i].item_name != NULL ; ++i )
				{
				a = pio_request( SM_GET_DATUM | (pio_item[i].item_num << 16) | (t & 0xFFFF) ) ;
		//###		INVERT_P2( a )  NO! we get positive-asserted data.
				fprintf( logfp, "    %2d     %-5s   %5d   [x%08x]", pio_item[i].item_num, pio_item[i].item_name, (a & 0xFFFF), a ) ;
				if ( i > 0 )
					{ fprintf( logfp, "  %6d ns   %s", (20 * (a & 0xFFFF)), pio_item[i].item_desc ) ; }
				fprintf( logfp, " \n" ) ;
				}
			fprintf( logfp, "\n    (Times calculated for a 20 ns clock cycle) \n\n" /* , (20 * (a & 0xFFFF)) */ ) ;
			fflush( logfp ) ;
			}
		return ( 0 ) ;
		}	/*  end of 'pio_init'  */


		/*----------------------------------------------*/
		/*		     raw_init			*/
		/*----------------------------------------------*/

	static int raw_init( char * fnptr, FILE * logfp, char * prefix )
		{
		Entry_def *	edPtr ;
		int		nextEntry ;
		int		a ;
		int		stepValue ;
		char *		pSection ;
		int		sectionLine ;

		/*  for ( each regen function name [i.e. IORST, DIX, DIXY, ...] )
		**	{
		**	calculate final function name
		**	define this function's microSteps
		**	}
		*/
		nextEntry	= 1 ;			/*  0 is reserved - means "no definition"  */
		pSection	= "REGENERATE" ;	/*  our section name  */

#define	LOG_ERROR( x )	if ( logfp ) 						\
				{						\
				fprintf( logfp,					\
					"    %-12s   %2d   %s \n%s \n"		\
					, sectionName				\
					, sectionLine				\
					, (stepDef) ? stepDef : "<nothing>"	\
					, x					\
					) ;					\
				}

		if ( logfp )
			{ fprintf( logfp, "\n\nRAW mode definitions: \n" ) ; }

		for ( edPtr = entry_defs ; (edPtr->eSectionName) ; ++edPtr )
			{
			char		sectionName[ REGEN_STRING_SIZE ] ;
			char		stepDef    [ REGEN_STRING_SIZE ] ;

			strcpy( sectionName, prefix ) ;			/*  create full section name  */
			strcat( sectionName, edPtr->eSectionName ) ;

			if ( logfp )
				{
				fprintf( logfp, "\n\n[%s] \n"
					, sectionName
					) ;
				}

			edPtr->eSectionStart = nextEntry ;
			for ( sectionLine = 1 ; ; ++sectionLine )
				{
				a = cfg_getLine( fnptr, sectionName, sectionLine, stepDef, (sizeof(stepDef)-1) ) ;
				if ( a == CFG_S_GOOD )
					{
					stepValue = -1 ;
					if ( stepDef[0] )	/*  definition found?  */
						{
						/*  some type of definition specified (non-null string)  */

						if ( regen_def(stepDef,&stepValue) < 0 )
							{
							LOG_ERROR( "<<< microStep definition error >>>" )
							REGEN_ERROR_RETURN( REGEN_S_CONFIG )
							}
						if ( nextEntry >= (MAX_ENTRIES - 1) )
							{
							/*  too many entries defined!!!  */
							LOG_ERROR( "<<< too many definition entries >>>" )
							REGEN_ERROR_RETURN( REGEN_S_CONFIG )
							}
						if ( logfp )
							{
							fprintf( logfp, "    %2d   0x%08x   %s \n"
								, sectionLine
								, stepValue
								, (stepDef) ? stepDef : "<no definition>"
								) ;
							}
						entry_table[ (nextEntry++) ] = stepValue ;
						}
					}
				else if ( a != CFG_S_NOT_FOUND )
					{
					LOG_ERROR( "<<< unknown definition error >>>" )
					REGEN_ERROR_RETURN( REGEN_S_CONFIG )
					}
				else
					{
					break ;		/*  no more lines in this section(?)  */
					}
				}
			entry_table[ (nextEntry++) ] = SECTION_END ;
			}

		/*  check for definition for each 'section'  */

		if ( logfp )
			{ fprintf( logfp, "\n\n" ) ; }
		a = 0 ;
		for ( edPtr = entry_defs ; edPtr->eSectionName ; ++edPtr )
		    if ( entry_table[ edPtr->eSectionStart ] == SECTION_END )
			{
			if ( logfp )
				{
				fprintf( logfp, "Warning: no definition for '%s' \n", edPtr->eSectionName ) ;
				}
			if ( TRC_INIT )
				{
				REGEN_INIT_ERROR2( REGEN_S_CFG_OPT, "no definition for '%s' \n", edPtr->eSectionName )
		//###		printf( "Warning: no definition for '%s' \n", edPtr->eSectionName ) ;
				}
		//###	if ( logfp )
		//###		{
		//###		fprintf( logfp, "Warning: no definition for '%s' \n", edPtr->eSectionName ) ;
		//###		}
			a = -1 ;
			}
		return ( a ) ;
		}


	/*==============================================================*/
	/*			      regen_init			*/
	/*==============================================================*/

int regen_init( char * fileName )
	{
	char *		fnPtr ;
	int		a ;
	FILE *		logFP ;
	int		tmp_threaded ;
	static char *	mode_str	= NULL ;
	static char *	interface_str	= NULL ;
	static char *	prefix_str	= NULL ;
	static char *	logfile_str	= NULL ;
	time_t		rawtime ;
	struct tm *	info ;
	char		buff[ 120 ] ;

	static CfgEntry cfg_table[] =
		CFG_TABLE_BEGIN
		CFG_SECTION( "[REGENERATE]" )
		CFG_INTEGER( 	"DEBUG"		,	regen_debug	,	CFG_O_OPTIONAL )
		CFG_INTEGER( 	"DCHAddrMask"	,	addrMask	,	CFG_O_OPTIONAL )
		CFG_INTEGER( 	"DCHExtDCHBit"	,	extDCHbit	,	CFG_O_OPTIONAL )
		CFG_BOOLEAN(	"DCHM1enable"	,	DCHM1enable	,	CFG_O_OPTIONAL )
		CFG_STRPTR ( 	"INTERFACE"	,	interface_str	,	CFG_O_REQUIRED )
		CFG_STRPTR ( 	"LOGFILE"	,	logfile_str	,	CFG_O_OPTIONAL )
		CFG_STRPTR ( 	"MODE"		,	mode_str	,	CFG_O_REQUIRED )
		CFG_BOOLEAN(	"MULTITHREAD"	,	regen_threaded	,	CFG_O_OPTIONAL )
		CFG_INTEGER( 	"MULTIAFFINITY"	,	regen_affinity	,	CFG_O_OPTIONAL )
		CFG_INTEGER( 	"MULTIPRIORITY"	,	regen_priority	,	CFG_O_OPTIONAL )
		CFG_INTEGER( 	"MULTIDELAY"	,	regen_mdelay	,	CFG_O_OPTIONAL )
		CFG_BOOLEAN( 	"MVMODE"	,	MVmode		,	CFG_O_OPTIONAL )
		CFG_INTEGER( 	"P2INVERTMASK"	,	p2_invertmask	,	CFG_O_OPTIONAL )
		CFG_STRPTR ( 	"PREFIX"	,	prefix_str	,	CFG_O_OPTIONAL )
		CFG_INTEGER( 	"READ-CYCLE"	,	hw_read_time	,	CFG_O_OPTIONAL )
		CFG_INTEGER( 	"RETAIN-DS"	,	retain_ds	,	CFG_O_OPTIONAL )
		CFG_INTEGER( 	"WRITE-CYCLE"	,	hw_write_time	,	CFG_O_OPTIONAL )
		CFG_TABLE_END

	/*--------------------------------------------------------------*/
	/*  Initialize the reGenerate system.				*/
	/*								*/
	/*  enter:	fname	optional initialization file name	*/
	/*			(if NULL default to 'regenerate.cfg')	*/
	/*								*/
	/*  return:	-1	initialization error (regen_errno has	*/
	/*			 reason, regen_get_errno() and/or	*/
	/*			 regen_get_errstr() returns value/string)*/
	/*		 0	initialized okay.			*/
	/*								*/
	/*  Default values:						*/
	/*		LOGFILE			DEFAULT_LOG_NAME	*/
	/*		configuration file	DEFAULT_CFG_NAME	*/
	/*								*/
	/*		MODE and INTERFACE are now required def's.	*/
	/*								*/
	/*								*/
	/*  notes:	"regenerate.cfg" is default filename if NULL	*/
	/*		 parameter passed.				*/
	/*		sizeof(int) must be >= 4.			*/
	/*								*/
	/*	Refer to 'cfg_table' for configuration file options	*/
	/*--------------------------------------------------------------*/

	if ( sizeof(int) < 4 )
		{ REGEN_INIT_ERROR2( REGEN_S_CONFIG, "regen error: sizeof(int) = %d, < 4 bytes \n", sizeof(int) ) }
	if ( sizeof(regen_DCHread) < sizeof(&regen_init) )
		{ REGEN_INIT_ERROR3( REGEN_S_CONFIG, "regen error: sizeof(regen_DCHread) = %d, < sizeof(&regen_init) = %d \n", sizeof(regen_DCHread), sizeof(&regen_init) ) }
	if ( regen_inited )
		{ REGEN_INIT_ERROR1( REGEN_S_ALREADY, "regen error: subsystem already initialized \n" ) }

	cfg_init() ;
	memset( entry_table, 0, sizeof(entry_table) ) ;
	logFP	= NULL ;
	fnPtr	= (fileName)
			? fileName
			: DEFAULT_CFG_NAME ;
	a = cfg_process( fnPtr, cfg_table ) ;
	if ( a < 0 )
		{ REGEN_INIT_ERROR2( REGEN_S_CFG_OPT, "\nregen error: %s \n", cfg_errorStr(-1) ) }

	// --- MODE
	if ( mode_str == NULL )
		{ REGEN_INIT_ERROR1( REGEN_S_CFG_OPT, "regen error: MODE not specified \n" ) }
	else if ( (stricmp(mode_str,"DIRECT") == 0) || (stricmp(mode_str,"RAW") == 0) )
		{ pio_mode = 0 ; }
	else if ( (stricmp(mode_str,"SMART") == 0) || (stricmp(mode_str,"PIO") == 0))
		{ pio_mode = 1 ; }
	else
		{ REGEN_INIT_ERROR2( REGEN_S_CFG_OPT, "regen error: unknown MODE specified: %s \n", mode_str ) }

	// --- LOGFILE
	logFP = NULL ;
	if ( logfile_str == NULL )
		{ logfile_str = strdup( DEFAULT_LOG_NAME ) ; }
	logFP = fopen( logfile_str, "wt" ) ;
	if ( ! (logFP) )
		{ REGEN_INIT_ERROR3( REGEN_S_LOG_ERR, "regen error opening log file %s,  errno = %d \n", logfile_str, errno ) }
	time( &rawtime );
	info = localtime( &rawtime );
	strftime( buff, sizeof(buff), "%A, %B-%d-%Y, %H:%M:%S \n", info ) ;
	fprintf( logFP, "reGenerate configuration log file\n%s\n", buff ) ;

	// --- PREFIX
	if ( prefix_str == NULL )
		{ prefix_str = strdup( "" ) ; }
	cfg_display( fnPtr, cfg_table, logFP ) ;

	// --- low[er] level HW initialization
	a = hw_options( -1 ) ;
	hw_options( (HW_O_INIT | a) ) ;
	if ( hw_init(interface_str,logFP) < 0 )
		{ REGEN_INIT_ERROR1( REGEN_S_BAD_HW, "hw_init error \n" ) }
	/* Note: threading/critical region not yet set up so indicate no threading
	**	 in effect yet so PIO_/RAW_ INIT() can work properly
	*/

	if ( regen_threaded && (pio_mode == 0) )
		{ REGEN_INIT_ERROR1( REGEN_S_CFG_OPT, "Multithreading defined for RAW mode" ) }

	tmp_threaded   = regen_threaded ;
	regen_threaded = 0 ;

	if ( pio_mode )
		{
		a = pio_init( fnPtr, logFP, prefix_str ) ;
		if ( a < 0 )
			{
			if ( logFP )
				{ fclose( logFP ) ; }
			REGEN_INIT_ERROR1( REGEN_S_CFG_OPT, "PIO definition error" )
			}
		}
	a =  raw_init( fnPtr, logFP, prefix_str ) ;
	if ( a < 0 )
		{
		if ( logFP )
			{ fclose( logFP ) ; }
		REGEN_INIT_ERROR1( REGEN_S_CFG_OPT, "RAW definition error" )
		}
//	a = (pio_mode)
//		? pio_init( fnPtr, logFP, prefix_str )	// PIO mode command
//		: 0 ;					//
//	a |= raw_init( fnPtr, logFP, prefix_str ) ;	// RAW and PIO both can issue RAW commands
//	if ( a != 0 )
//		{
//		if ( logFP )
//			{ fclose( logFP ) ; }
//		REGEN_ERROR_RETURN( REGEN_S_CFG_OPT )
//		}
//	else
		{
		regen_inited = 1 ;			// a == 0, good so far but...
		if ( tmp_threaded )
			{
			regen_threaded = tmp_threaded ;
			if ( regen_mt_init() < 0 )
				{
				REGEN_INIT_ERROR1( REGEN_S_BAD_HW, "hw_init error \n" )
				regen_term() ;
				regen_inited = 0 ;
				a = -1 ;
				}
			}
		}
	if ( logFP )
		{ fclose( logFP ) ; }
	return ( a ) ;
	}	/*  end of 'regen_init'  */


	/*==============================================================*/
	/*			     regen_options			*/
	/*==============================================================*/

int regen_options( int new_options )
	{
	/* get/set regen options
	**
	**	 < 0	just get options
	**	>= 0	set options then get options
	*/

	if ( new_options >= 0 )
		{ regen_debug = new_options ; }
	return ( regen_debug  ) ;
	}


/************************************************************************/
/*				end of REGEN.C				*/
/************************************************************************/
