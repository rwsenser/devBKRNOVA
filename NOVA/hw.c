/************************************************************************/
/*									*/
/*				   H W . C				*/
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


/*

Description:
------------

	Low-level reGenerate access using 32-bit programming interface.
	Rev 02.00.00 or later firmware for reGenerate board.
	API defined in 'regen.v'.
	Embedded test program code enabled using '_HW_TEST_' definition.

Releases:
---------

2021-Mar	0.00.0		internal development

To Do:
------

Warnings:
---------

Notes:
------
	PCI, SIM, SPI or other file specifier may specify HW options
	suffixed to the file name.:

		[...] contain HW initialization options
		{...} contain HW communications setup options

		Initialization options are:

		   control

			HW.P2INVERT
			HW.P2MASK=<uint32>

		   trace options

			HW.INIT
			HW.ERRORS
			HW.DATA
			HW.SIGS
			HW.FILEIO

		   firmware configuration options

			HW.AUTOREPLY
			HW.REQREPLY
			HW.OPTREPLY
			HW.INITSYNC

		- Options may be separated by characters (' ', ',', ';').
		- HW_P2MASK is only option with argument; required binary, octal, decimal, hexadecimal
		  uint32 number.


Questions:
----------
	- <none>

Future:
-------

Defines:
--------

	_WIN32
	__linux__

	_HW_TEST_

Uses:
-----
	WHregen.h


*/
#define	_HW_C_

#define	HW_VERSION	"2.00.01pr-11"


#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hw.h"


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


#else
	[HW ERROR: _WIN32 or __linux__ not defined]
#endif	/*  _WIN32  */

#ifdef _HW_TEST_

#include <time.h>				/* used by stand-alone test program */

#endif


/*
	- comparison now masks off DS and DATA bits.


	"Raw" (low-level) access to reGenerate(tm) hardware from external controller.
	

	P1:  HW          ===> reGenerate
	P2:  reGenerate <===  HW

	data types:

	32-bit unsigned int	P1/P2 datum
	64-bit unsigned int	statistics
	int (native)		procedure return status code

	Open options (via hw_init() filename):

	PCI		reGenerate hardware (PCI "classic" board)
	SIM		internal wrap-around test (P1 ===> P2)
	SPI		SPI interface (Raspberry Pi) (any others?)
	<filename>	serial or USB (serial [LV]TTL) interface (legacy)
			(special ASCII text protocol, reGenerate)

	All open options (I/O sources) support '[...]' and '{...}' option strings.

	possible future:

	HSI	HSI (High-Speed Interface) (not yet implemented)
	SERIAL	serial port (8-bit binary) (not yet implemented)

	user interface

		open
		close
		write to   P1
		read  from P2


	not optimized for speed;


	operating environments:

		Windows, MSVC++ 6
		Windows, Visual Studio 2019 (not yet)
		Windows, Cygwin 64
		Windows 10, WSL 1 or 2
		Linux, RaPi, GCC 32
		Linux, x86,  GCC 32
		Linux, x86,  GCC 64


	Stand-alone'able module for low-level access of reGenerate board 32-bit 
	P1 (input) and P2 (output) registers.
	
	uint32   is 32-bit datum
	uint32 *   is uint32 * (pointer)
	PCI_HANDLE is Windows HANDLE or Linux file descriptor (usually 'int')


Linux needs these Win routines if HW test program defined:

	kbhit()		used only by optional internal test program
	getch()		used only by optional internal test program

	...plus PCI reGenerate board

controlling macros:

	_WIN32		if Windows environment
	__linux__	if Linux environment

	_HW_TEST_	include stand-alone HW test program (end of this module)


Release:
--------
	- added [HW.P2MASK=<uint32>] option;
	- unused procedure atoi64() removed; regen_atoi() renamed to hw_atoi();
	- added [HW.P2INVERT] init option, hw_option() and corresponding HW_O_P2INVERT definition
	  (mainly for internal debug and test);
	- restored hw_last() for regen's convenience;
	- HWT_<option> def's changed to HW_O_<option>;
	- atoi now accepts octal numbers (leading '0');
	- added #def's HWS_P1/P2 for hw_stats() and hw_last() routines;
	- last_raw_cmd and P1_RAW_CMD and signal refactoring added to REGEN RAW mode for legacy compatibility;
	- fixed DCH POST logic not properly clearing 'dch_r' (it is negative-asserted ya know);
	- now support separate DCHI and DCHO pulse width values,
	  corresponding set/get values support added;
	- DCH delay functions now use user-modifiable internal values rather than constants (oops!);
	- changed 'last_p1' update location to eliminate loosing changes during fast updates;
	- PIO IORST now clears any DCH PRE (and hence POST) setup (i.e. AUTO RQENB and 'dch_r');
	- AUTO RQENB now resumes after PIO DCH POST function.

2016-Oct-01	2.01.00
	- <blah, blah, blah>
	... primordial ooze ...

changes:
	- added 'hw_last()' function for convenience of other modules; returns last P1 or P2 value;
	- all open/trace/debug options now have HW.xxx prefix (i.e. hw.DATA, hw.SIGS open options)
	- removed USB optimized P2 handling + macros due to lack of use/interest
	- miscelllaneous comment cleanups
	- trace/debug option external def's now properly bit-defined rather than number;
	- 'county' value now decreased if trace output active;
	- com_block() replaced with simpler bytes_waiting() routines for input flushing;
	- added 'T' display toggle function for P1/P2 read/write tracing;
	- added HW_O_SIGS option to HW_O_DATA to optionally display RAW mode signals;
	- added HW_O_FILE_IO-controlled trace support for file I/O;
	- HW_O_NOINITSYNC changed to HW_O_INITSYNC;
	- {...} and [...] init options now apply to all open options;
	- 'fixed' multiple [...] option handling;
	- added hw_stristr() and extract routines;
	- interactive mode name changed to manual for consistency with other programs;
	- simplified exposed data types to only uint32 and uint64;
	- SPI support for Linux added, dummy/error for Win
	- additional argument to hw_printf to incorporate HW_TRACE(),
	  hw_printf() changed accordingly, -1 indicates forced output;
	- uint32, uint32 *, PCI_HANDLE defs added to streamline;
	- ULONG macro/references removed, use PCI_xxxx macro def's;
	- random() changed to hw_random() to eliminate Linux conflict;
	- smart_init() [over]shifts eliminated;
	- stricmp() created for internal use by Linux;
	- many Win/Linux macros moved to .h file;

To do:
------
	clean up hw_read_line();
	add HW_FLUSH option(?)
standardize hw_printf()
use fixed-length max for init filenames + setup? (internal/external)
PCI[<filename>] option
static PCI struct for Linux?
SPI[<filename>] option
HSI support?
bit-bang SPI support for slow RaPi (or other) units?
	(https://www.bigmessowires.com/2018/05/26/raspberry-pi-gpio-programming-in-c/)
	(https://elinux.org/RPi_GPIO_Code_Samples)
	(https://www.raspberrypi.org/forums/viewtopic.php?t=245517)
	(http://d-fence.sytes.net/raspberry-pis-gpio-speed/)
	(https://www.raspberrypi.org/forums/viewtopic.php?t=181071)

	fd
	P1_ptr
	P2_ptr
	sim_ptr
	spi_fd


Files:
	hw.c
	hw.h
	WHregen.h	(Windows-only)


Development Environments:

	Windows, Cygwin, CL
		gcc  -o hw  -D __linux__  -D _HW_TEST_  -D FIONREAD=TIOCINQ  hw.c

	Windows, MSVC++ 6, IDE [, Boundschecker]
		open hw.dsw (hw.dsp)

	Windows, MSVC++ 6, CL
		cl  /O2  /D _HW_TEST_  hw.c
 
	Windows, Visual Studio 2019, IDE
		<to be done>

	Windows, Visual Studio 2019, CL
		invoke the "developer command prompt"
		cl  /O2  /D _HW_TEST_  hw.c

	Windows 10, WLS 2, GCC (Debian) (64-bit)_
		gcc  -o hw  -D _HW_TEST_  hw.c

	Linux,RaPi, GCC, CL (32-bit)
		gcc  -o hw  -O2  -D _HW_TEST_  hw.c

	Linux, Debian, CL (64-bit)
		gcc  -o hw  -O2  -D _HW_TEST_  hw.c

*/


/*
Description:
------------

This module implements the low-level hardware communication interface for
reGENerate-based products.

Currently communication with the reGenerate board is accomplished with
either the PCI bus interface, serial port or virtual serial port (sometimes referred
 to as USB herein).

A simple 32-bit parallel port input and 32-bit parallel port output scheme is used,
with data transfers from the program to the uberGen board being sent to the "P1"
(output) port and 32-bit input transfers received from the "P2" port.

Open functions include:	PCI		PCI hardware interface
			SIM		simulated (fake) PCI interface, loopback
			SPI		Linux SPI device
			<filename>	filename (usually [virtual] serial port)


Open options may be specified by appending text to the function name:

			{...}		Win-OS compatible serial port configuration options,
					SPI speed configuration option
			[...]		'hw' module options


Release:
--------

- read_line() changed to hw_read_line() to avoid conflict with C libraries.
- READ_WRITE_BINARY now defined for Windows and Linux


------
	- 'hw_trace()' includes additional information.
	- added "SIM" support (woohoo!).
	- added <filename> function option NOINITSYNC.

2013-Apr-30	1.10.00
	- added additional size checks for address, ULONG and int
	  (until data type consistency is accomplished between this module and
	   caller (pcitest, regen, etc.)).
	- 'pci_close()' added, called by 'pci_term()'.
	- Com port setup and block/noblock routines added (Windows support for now
	- Com port open now tries to flush input buffer.
	- Port name "{...}" com mode specification string support.
	- 'hw' option string "[...]" support added.

2012-May-??	1.00.00
	- significant streamlining/changes:
	- all internal and external QLIB references removed,
	- removed 'volatile' attribute from PCI-referencing variables.
	- 'hw_p2_read()' now returns data through pointer parameter so full
	  32-bit data can be handled (versus old method of returning -1 for error).
	- "optimized" USB/serial/<file> handling.

2011-Feb-??	0.00.00
	- initial release: low-level interface separated into this independent module.


Fix:
----
	- <nothing>

To do:
------
	- add RAW mode signal display option.
	- standardize/simplify trace bit assignments.
	- tighen up error reporting for non-PCI systems.
	- simplify smart mode initial sync code.
	- better internal error handling and messages (?and log file?).
	- log file
	- fstream() I/O using XIO?
	- test file
	- ?use XIO module?
	- move test code into separate module/file?
	- timeout on USB init read.
	- add Linux com_setup() and com_block() routines.


Warnings:
---------
	- USB/serial port code tied to reGenerate 'usb_interface.v' module;
	  any functional change to one requires corresponding change in other.
	- USB open sync code assumes data lines can be looped by default;
	  use [NOINITSYNC] ([NoInitSync]) to bypass this.

Notes:
------
	- P1 and P2 values are 'raw' values and not inverted or modified.
	- 'hw_options'	bit 0 (LSB) controls P1_write/P2_read trace display;
			bit 1 controls init/term trace display;
			bit 2 controls no-auto-reply specification.
	- low-level hw_xxxx routines:

		GBL_DEF	int	hw_init		( const char * fname			) ;
		GBL_DEF	int	hw_term		( void					) ;
		GBL_DEF	int	hw_p1_write	( int   datum				) ;
		GBL_DEF	int	hw_p2_read	( int * datum				) ;

	- self-contained COM port handling used rather than XIO due to substantial increased
	  include-file/library overhead with XIO.  This may be changed in the future.
	- tty port setup string is in OS-appropriate format; i.e. "115200,n,8" for Windows
	  (like Windows MODE command).
	- PCI device currently uses Windows device "\\.\WHregen0",
	  assumes Windows or Linux driver properly installed.

	- Windows COM port setup string format:

		[\\.\]COMx[:][baud=b][parity=p][data=d][stop=s][to={on|off}][xon={on|off}]
		[odsr={on|off}][octs={on|off}][dtr={on|off|hs}][rts={on|off|hs|tg}][idsr={on|off}]

	  For example, the following string specifies a baud rate of 1200, no parity, 8 data bits, and 1 stop bit:

		baud=1200 parity=N data=8 stop=1

	- [...] options are:

		    // control

			HW.P2INVERT
			HW.P2MASK

		    // trace

			HW.INIT
			HW.ERRORS
			HW.DATA
			HW.SIGS
			HW.FILEIO

		    // firmware configuration options

			HW.AUTOREPLY
			HW.REQREPLY
			HW.OPTREPLY
			HW.INITSYNC

	- SPI support:
		SPI supports default SPI frequency (20 MHz?),
		SPI[<integer>{'k'|'K'|'m'|'M'}] to specify freq in range of 1KHz - 100MHz,
		or <integer> in range of 1..100000000,
		default SPI file name: "/dev/spidev0.0"

Future:
-------
	- add or expand s[t]im file support for testing/validation support.

Macros
------
	_WIN32		implicit MSVC compiler def for window environment
	__linux__	defined for/by Linux environments

Comments
--------
	reGenerate firmware through rev 1.05.00 USB/serial protocol
	feature supports:

	    input:
		15,200 baud (may be different than output baud rate)
		7-bit characters (8th bit ignored)
		auto reply for all input
		reply with current P2 value if no digits seen in input line
		input ASCII data characters are 0-9, A-F, and a-f;
		input value terminated with \r or \n;
		'_', ' ' and \t input characters ignored;
		input value is accumulated modulo 32-bits.
		control/A and 7-bit RUBOUT (\177) clear input		

	    output:
		15,200 baud (may be different than input baud rate)
		output format:  XX YYYY_ZZZZ\r\n


	reGenerate firmware differences after rev 1.05.00 USB/serial protocol
	feature support:

	    input:
		no default reply for all input
		<control/R> support for P1 write reply

	    output:
		output baud rate same as input baud rate (or vice versa ;-) )
		same output format

*/


		/*----------------------------------------------*/
		/*	DATA STRUCTURES and DEFINITIONS		*/
		/*----------------------------------------------*/

						/*----------------------*/
						/*	Windows		*/
						/*----------------------*/
#ifdef _WIN32

typedef HANDLE		PCI_HANDLE ;			/* Windows "HANDLE" */

#elif	__linux__
						/*----------------------*/
						/*	  LINUX		*/
						/*----------------------*/

typedef struct
	{
	int	fd ;
	void *	P1P2 ;
	}    PCI_CONTEXT ;

typedef PCI_CONTEXT *	PCI_HANDLE ;			/* Linux version */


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

#endif	// __linux__


	/*--------------------------------------------------------------*/
	/*			  local variables			*/
	/*--------------------------------------------------------------*/

static	PCI_HANDLE	pci_handle	= 0 ;		/*  device handle to PCI board	*/
static	uint32 *	pci_base	= NULL ;	/*  PCI Base Address value	*/
							/*  (unused if USB or other)	*/
static	uint32 *	p1_ptr		= NULL ;	/*  "P1" address pointer	*/
							/* (output from memory to PCI)	*/
static	uint32 *	p2_ptr		= NULL ;	/*  "P2" address pointers	*/
							/*  (input from memory to PCI)	*/
static	uint32 *	sim_ptr		= NULL ;	/* sim wrap-around active	*/
static	int		spi_fd		= -1 ;		/* SPI device file descriptor	*/
							/*	 -1 = not open		*/
							/*	>=0 = file descriptor	*/
static	uint32		spi_last_P1	=  0 ;		/* last SPI P1 datum written	*/
							/* (for SPI read P2 function)	*/
static	uint32		spi_last_P2	=  0 ;		/* last SPI P2 datum read	*/
static	int		fd		= -1 ;		/* USB/TTL file descriptor	*/
							/*	 -1 = not open		*/
							/*	>=0 = USB (or other)	*/
							/*	      file descriptor	*/
static	uint32		last_p1		=  0 ;		/* last P1 value written	*/
static	uint32		last_p2		=  0 ;		/* last P2 value read		*/

static	int		p2_waiting	=  0 ;		/*  USB/serial pre-read P2	*/
							/*  waiting? (0 = none waiting)	*/
static	int		p2_preread	=  0 ;		/*  USB P2 pre-read's value	*/
static	int		options		=  0 ;		/* debug/trace options		*/
static	uint64		p1_writes	=  0 ;		/* total P1 writes		*/
static	uint64		p2_reads	=  0 ;		/* total P2 reads		*/

static	char *		commp		= NULL ;	/* <filename>{...} options	*/
static	char *		optionp		= NULL ;	/* <filename>[...] options	*/

static	uint32		p2_mask		= 0xFFFFFFFF ;	/* default P2 mask: use all bits*/

static	FILE *		hw_logfp	= NULL ;	/* crock: optional log file	*/
							/*	for initialization	*/

typedef struct
	{
	char *	name ;
	int	value ;
	}   Opt_def ;

static Opt_def opt_table[] =
		{
		// control

		  { "HW.P2INVERT", HW_O_P2INVERT}
		, { "HW.P2MASK=" , HW_O_P2MASK	}	/* special case: requires uint32 argument */

		// trace options

		, { "HW.INIT"	 , HW_O_INIT	}
		, { "HW.ERRORS"	 , HW_O_ERRORS	}
		, { "HW.DATA"	 , HW_O_DATA	}
		, { "HW.SIGS"	 , HW_O_SIGS	}
		, { "HW.FILEIO"	 , HW_O_FILE_IO	}

		// firmware configuration options

		, { "HW.AUTOREPLY", HW_O_AUTOREPLY}
		, { "HW.REQREPLY" , HW_O_REQREPLY }
		, { "HW.OPTREPLY" , HW_O_OPTREPLY }
		, { "HW.INITSYNC" , HW_O_INITSYNC }
		, { NULL          , 0		  }
		} ;


#define	HW_TRACE( x )			(options & (x))
#define	HW_ACCESS( kind, datum )	if ( HW_TRACE(HW_O_DATA) ) { hw_trace( kind, datum ) ; }

#define	OPT_SET( x )			(options |=   (x))
#define	OPT_CLR( x )			(options &= ~ (x))


	/*  Note:							*/
	/*								*/
	/*  'pci_handle' is primary indicator that PCI (board) is used	*/
	/*  rather than USB/Serial/<some other> file.  'fd' should be	*/
	/*  -1 if system not init'ed, else file descriptor to file.	*/
	/*  ('p1_ptr' and 'p2_ptr' are used internally as indicators.)	*/



		/*----------------------------------------------*/
		/*		      hw_printf			*/
		/*----------------------------------------------*/

	static int hw_printf( int flag, char * fmt, ... )
		{
		va_list		ap ;
		int		a ;

		/*----------------------------------------------*/
		/*----------------------------------------------*/

		a = 0 ;
		if ( ((flag < 0) || HW_TRACE(flag)) && (fmt) )
			{ 
			fprintf( stdout, "\r\n\t\t") ;
			if ( hw_logfp )
				{ fprintf( hw_logfp, "\r\n\t\t") ; }
			va_start( ap, fmt ) ;
			a = vfprintf( stdout, fmt, ap ) ;
			if ( hw_logfp )
				{
				vfprintf( hw_logfp, fmt, ap ) ;
				fflush( hw_logfp ) ;
				}
			va_end( ap ) ;
			fflush( stdout ) ;
			}
		return ( a ) ;
		}


		/*----------------------------------------------*/
		/*		   print_P2_status		*/
		/*----------------------------------------------*/

	static void print_P2_status( uint32 datum )
		{
		int	i ;
		static struct
			{
			unsigned	bit ;
			char *		name ;
			}   p2_fields[] =
				{
				{ P2_DONE ,	"DONE"	},
				{ P2_RES  ,	"RES"	},
				{ P2_HSDCH,	"HSDCH"	},
				{ P2_INTR ,	"INTR"	},
				{ P2_DCHR ,	"DCHR"	},
				{ P2_DCHM0,	"DCHM0"	},
				{ P2_DCHM1,	"DCHM1"	},
				{ P2_SELB ,	"SELB"	},
				{ P2_SELD ,	"SELD"	},
				{       0 , 	NULL	}
				} ;

		/* Warning: inverted value here */

		for ( i = 0 ; p2_fields[i].bit != 0 ; ++i )
		    if ( (datum & p2_fields[i].bit) == 0 )
			{
			printf( "%s  ", p2_fields[i].name ) ;
			}
		fflush( stdout ) ;
		}


		/*----------------------------------------------*/
		/*		      hw_trace			*/
		/*----------------------------------------------*/

	static void hw_trace( int kind, uint32 datum )
		{
		char		tmp [256] ;
		static char *	hwsigs[16] =
			{
			  "     ", "DATIA", "DATOA", "DATIB", "DATOB", "DATIC", "DATOC", "STRT "
			, "CLR  ", "IOPLS", "IORST", "MSKO ", "INTA ", "DCHI ", "DCHO ", "OVFLO"
			/* (signal names are 5 characters long for cosmetic printing below) */
			} ;
		static char * parrot1[8] =
			{ "NIO", "DIA", "DOA", "DIB", "DOB", "DIC", "DOC", "SKP" } ;
		static char * parrot2[4] =
			{ "  ", "S ", "C ", "P " } ;
		static char * parrot3[4] =
			{ "BN", "BZ", "DN", "DZ" } ;
		int	i ;
		static struct
			{
			unsigned	bit ;
			char *		name ;
			}   p2_fields[] =
				{
				{ P2_DONE ,	"DONE"	},
				{ P2_RES  ,	"RES"	},
				{ P2_HSDCH,	"HSDCH"	},
				{ P2_INTR ,	"INTR"	},
				{ P2_DCHR ,	"DCHR"	},
				{ P2_DCHM0,	"DCHM0"	},
				{ P2_DCHM1,	"DCHM1"	},
				{ P2_SELB ,	"SELB"	},
				{ P2_SELD ,	"SELD"	},
				{       0 , 	NULL	}
				} ;

		/*----------------------------------------------*/
		/* enter:	kind	<> 0 	P1		*/
		/*			   0	P2		*/
		/*						*/
		/* trace options used:				*/
		/*		HW_O_SIGS			*/
		/*		HW_O_ALWAYS			*/
		/*----------------------------------------------*/

		if ( kind )
			{
			/* P1 write */
			sprintf(  tmp 
				, "hw_P1_write: %02x_%02x_%04x    "
				//
				, ((datum >> 24) & 0x00FF)
				, ((datum >> 16) & 0x00FF)
				, ( datum        & 0xFFFF)
				) ;
			hw_printf( HW_O_ALWAYS, "%s", tmp ) ;
			tmp[0] = '\0' ;

			if ( HW_TRACE(HW_O_SIGS) )
				{
				if ( datum & P_MODE )
					{
					/* PIO mode signals */

					if ( datum & P_CMD )
						{
						switch ( datum & 0x7F000000 ) //### P_MODE_MASK )
							{
						case P_GET:
							sprintf( tmp, "get datum[ %2d ]  "
								, ((datum >> 16) & 0x01F) ) ;
							break ;

						case P_SET:
							sprintf( tmp, "set datum[ %2d ] = %d. "
								, ((datum >> 16) & 0x01F)
								,  (datum & 0x0FFFF) ) ; 
							break ;

						case P_DCH_PRE:
							sprintf( tmp, "DCH PRE 0%06o "
								, (datum & 0x0FFFF) ) ; 
							break ;

						case P_DCH_POST:
							sprintf( tmp, "DCH POST 0%06o"
								, (datum & 0x0FFFF) ) ;
							break ;

						default:
							sprintf( tmp, "<invalid PIO request: %03o>"
								, ((datum >> 16) & 0x07F) ) ;
							break ;
							}
						}
					else
						{
						sprintf( tmp
							, "%s%s =%07o, 0%02o  %s "
							, parrot1[ ((datum >> 26) & 7) ]
							, ((datum & 0x1C000000) == 0x1C000000)
								? (parrot3[ ((datum >> 24) & 3) ])
								: (parrot2[ ((datum >> 24) & 3) ])
							,  (datum & 0177777)
							, ((datum >> 16) & 077)
							,    ((datum & 0x1C3F0000) == 0x143F0000)
							  ? "IORST"
							  :  ((datum & 0x1C3F0000) == 0x103F0000)
							  ? "MSKO"
							  :  ((datum & 0x1C3F0000) == 0x0C3F0000)
							  ? "INTA"
							  : ""
							) ;
						}
					}
				else
					{
					/* RAW mode signals */

					sprintf( tmp, "%s %s %s %s %s  0%02o  0%06o"
						, (datum & R_RQENB) ? "RQENB" : "     "
						, (datum & R_DCHA ) ? "DCHA " : "     "
						, hwsigs[ ((datum & R_SIG_MASK) >> 24) ]
						, (datum & R_LED1 ) ? "LED1 " : "     "
						, (datum & R_LED2 ) ? "LED2 " : "     "
						, ((datum >> 16) & 077)
						, (datum & 0177777)
						) ;
					}
				printf( tmp ) ; fflush( stdout ) ;
				fflush( stdout ) ;
				}
			}
		else
			{
			/* P2 read */
			sprintf(  tmp 
				, "hw_P2_read : %02x_%02x_%04x "
				//
				, ((datum >> 24) & 0x00FF)
				, ((datum >> 16) & 0x00FF)
				, ( datum        & 0xFFFF)
				) ;
			hw_printf( HW_O_ALWAYS, "%s   ", tmp ) ;
			if ( HW_TRACE(HW_O_SIGS) )
				{
				printf( "  0%02o  0%06o  "
					, ((datum >> 16) & 077)
					, (datum & 0177777)
					) ;
				// check for negative or positive logic
				for ( i = 0 ; p2_fields[i].bit != 0 ; ++i )
				    if ( (datum & p2_fields[i].bit) != 0 )
					{
					printf( "%s  ", p2_fields[i].name ) ;
					}
				}
			}
		}	/*  end of 'hw_trace'  */


#ifdef _WIN32

		/*------------------------------------------------------*/
		/*			   Windows			*/
		/*------------------------------------------------------*/

#define	READ_WRITE_BINARY	(_O_BINARY | _O_RDWR)


		/*----------------------------------------------*/
		/*		   bytes_waiting		*/
		/*----------------------------------------------*/

	static int bytes_waiting( int filed )
		{
		HANDLE		hFile ;
		DWORD		errors ;
		COMSTAT		stat ;
		int		byteswaiting ;

		/*----------------------------------------------*/
		/* return number of bytes waiting in input	*/
		/* buffer.					*/
		/*----------------------------------------------*/

		byteswaiting = 0 ;
		hFile = (HANDLE) _get_osfhandle( filed ) ;
		if ( ClearCommError(hFile,&errors,&stat) )
			{ byteswaiting = stat.cbOutQue ; }
		return ( byteswaiting ) ;
		}


		/*----------------------------------------------*/
		/*		      pci_open			*/
		/*----------------------------------------------*/

static PCI_HANDLE pci_open( void )
	{
	HANDLE	hRegen ;

	/*
	** open the Wild Hare reGenerate PCI board file
	**
	** return:	   0 = error
	**		<> 0 = Windows handle to file
	*/

	hRegen = CreateFile
			(
			  "\\\\.\\WHregen0"
			, GENERIC_READ | GENERIC_WRITE
			, 0
			, NULL
			, OPEN_EXISTING
			, 0
			, NULL
			) ;
	return (PCI_HANDLE) (hRegen == INVALID_HANDLE_VALUE ? 0 : hRegen) ;
	}


		/*----------------------------------------------*/
		/*		     pci_address		*/
		/*----------------------------------------------*/

static uint32 * pci_address( PCI_HANDLE cdl )
	{
	uint32 *	address = NULL ;
	DWORD		length ;

	DeviceIoControl
		(
		  (HANDLE) cdl
		, IOCTL_WHREGEN_P1P2
		, (void *) 0
		, 0
		, &address
		, sizeof address
		, &length
		, (void *) 0
		) ;
	return ( address ) ;
	}


		/*----------------------------------------------*/
		/*		     pci_close			*/
		/*----------------------------------------------*/

static int pci_close( PCI_HANDLE handle )
	{
	int	result ;

	/*
	** close the Wild Hare reGenerate PCI board file
	**
	** return:	 0 = successful
	**		-1 = Windows handle to file
	*/

	result = 0 ;
	if ( handle )
		{
		result = CloseHandle
				(
				(HANDLE) handle
				) ;
		result = (result == 0) ? -1 /* fail */ : 0 /* okay */ ;
		}
	return ( result ) ;
	}



		/*----------------------------------------------*/
		/*		      spi_open			*/
		/*----------------------------------------------*/

static int spi_open( char * opts )
	{
	/*$$$
	if ( spi_fd < 0 )
		{
		spi_fd = 0 ;
		return ( 0 ) ;
		}
	$$$*/
	return ( -1 ) ;
	}


		/*----------------------------------------------*/
		/*		     spi_close			*/
		/*----------------------------------------------*/

static int spi_close( void )
	{
	/*$$$
	if ( spi_fd >= 0 )
		{
		spi_fd = -1 ;
		return ( 0 ) ;
		}
	$$$*/
	return ( -1 ) ;
	}


		/*----------------------------------------------*/
		/*		     spi_write			*/
		/*----------------------------------------------*/

static int spi_write( uint32 datum )
	{
	datum = datum ;			/* (keep compiler happy) */
	return ( -1 ) ;
	}


		/*----------------------------------------------*/
		/*		     spi_read			*/
		/*----------------------------------------------*/

static int spi_read( uint32 * datap )
	{
	datap = datap ;		/* (keep compiler happy) */
	return ( -1 ) ;
	}

#elif	__linux__

		/*------------------------------------------------------*/
		/*			   Linux			*/
		/*------------------------------------------------------*/

#define	READ_WRITE_BINARY	(O_RDWR)

		/*----------------------------------------------*/
		/*		   bytes_waiting		*/
		/*----------------------------------------------*/

	static int bytes_waiting( int fd )
		{
		int	byteswaiting ;

		byteswaiting = 0 ;
		ioctl(0, FIONREAD, &byteswaiting) ;
		return ( byteswaiting ) ;
		}


		/*----------------------------------------------*/
		/*		      pci_open			*/
		/*----------------------------------------------*/

static PCI_HANDLE pci_open( void )
	{
	/*
	** search /proc/bus/pci/device file for reGenerate board "80083305" with rev 21(?)
	** (read line operations)
	** get memory address from found entry (convert 3rd entry (?) to binary from hex ASCII)
	** memory map absolute address to our logical address (mmap or such)
	** set pci_base to PCI config base address (from above)
	** set pci_handle to some non-zero value, 
	** (p1_ptr and p2_ptr will be set to correct address in pci_init())
	**
	** pci_base should exit with pointer to PCI BAR0 (memory access pointer)
	** the we can access from user program
	*/

	const char * const filename = "/dev/whregen0/resource0";
	PCI_HANDLE pci = malloc(sizeof(PCI_HANDLE*));

	if (!pci)
		return ( 0 ) ;

	if ((pci->fd = open(filename, O_RDWR | O_SYNC)) == -1) {
		free (pci) ;
		return ( 0 ) ;
	}

	hw_printf( HW_O_INIT, "pci_opened:  filename = '%',  commp = '%s',  optionp = '%s' ", filename, (commp? commp : "<NULL>"), (optionp? optionp : "<NULL>") ) ;

    	pci->P1P2 = mmap(0, sizeof(uint32 *), PROT_READ | PROT_WRITE, MAP_SHARED, pci->fd, 0);

	if (pci->P1P2 == (void *) -1) {
		close (pci->fd);
		free (pci);
		return ( 0 ) ;
	}

	hw_printf( HW_O_INIT, "PCI Memory mapped to address %p \n", (uint32 *) pci->P1P2 );

	return ( pci ) ;
	}


		/*----------------------------------------------*/
		/*		     pci_address		*/
		/*----------------------------------------------*/

static uint32 * pci_address( PCI_HANDLE pci )
	{
	return (uint32 *) pci->P1P2;
	}


		/*----------------------------------------------*/
		/*		     pci_close			*/
		/*----------------------------------------------*/

static int pci_close( PCI_HANDLE pci )
	{
	int	result ;

	/*
	** close the Wild Hare reGenerate PCI board file
	**
	** return:	 0 = successful
	**		-1 = error
	*/

	/*
	** release Linux memory area acquired in pci_open() (mmap)
	*/
	munmap(pci->P1P2, sizeof (long));
	close (pci->fd);
	free (pci);

	return ( 0 ) ;
	}




/* SPI Notes (based on Debian spidev.h)
**
** (always 8 bits per SPI "word")
**
** IOCTL functions
**
**	SPI read/write mode (SPI mode 0..3)
**	SPI bit justification (LSB or MSB first)
**	SPI word length
**	SPI max speed (Hz)
**	SPI read/write of SPI mode field (huh?)
**
**			GPIO	Physical
**	Signal		pin	pin
**	-----------	---	---
**	SPI0_MOSI	10	19
**	SPI0_MISO	 9	21
**	SPI0_SCLK	11	23
**	SPI0_CEO_N	 8	24
**	SPI0_CE1_N	 7	26
**
**	GND			 6, 9, 14, 20, 25, 30, 34, 39
**
** RaPi devices: /dev/spidev0.0
**		 /dev/spidev0.1
**
**	Mode	CPOL	CPHA	Description
**	----	----	----	---------------------------------------------------------
**	 0	 0	 0	data is sampled at the leading  rising  edge of the clock	
**	 1	 0	 1	data is sampled on the trailing falling edge of the clock	
**	 2	 1	 0	data is sampled on the leading  falling edge of the clock	
**	 3	 1	 1	data is sampled on the trailing rising  edge of the clock	
**
**
** CROCK: SPI transfer structure uses 64-bit integer for TX and RX buffer addresses - ouch(!).
**	  SPI_LSB_FIRST returns invalid mode argument
**
** https://www.sigmdel.ca/michel/ha/rpi/spi_on_pi_en.html
** https://raspberry-projects.com/pi/programming-in-c/spi/using-the-spi-interface
** https://www.raspberrypi.org/documentation/hardware/raspberrypi/spi/README.md
** https://www.kernel.org/doc/Documentation/spi/spidev
** https://raw.githubusercontent.com/raspberrypi/linux/rpi-3.10.y/Documentation/spi/spidev_test.c
** https://github.com/rm-hull/spidev-test
** https://raw.githubusercontent.com/raspberrypi/linux/rpi-3.10.y/Documentation/spi/spidev_test.c
** 
*/

/*
			RaPi Timing Guidelines
			======================
							Between
Pi	  Hz		4 bytes		Delta		Bytes
---	------		-------		------		-------
0 W	10 MHz		~3.5 uS		~67 uS		~118 nS
	20 MHz		~1.7 uS		~67 uS		~ 59 nS
	32 MHz		~1.2 uS		~67 uS		~ 31 nS
	40 MHz		~0.9 uS		~67 uS		~ 24 nS
	50 MHz		~0.7 uS		~67 uS		~ 21 nS
	60 MHz		<approximately same as 50 MHz>
	70 MHz		~0.5 uS		~80 uS		~ 13 nS	  ERRORS may occur in wrap-around tests (or not)!
	80 MHz		<approximately same as 70 MHz>		  ERRORS may occur in wrap-around tests (or not)!
	90 MHz		<approximately same as 80 MHz>		  ERRORS in wrap-around tests!
	100 MHz		~0.35 uS	~80 uS		~  8 ns	  ERRORS in wrap-around tests!


Notes:	Siglent 200 MHz 'scope used so instrument limits encountered
	Delta   = time between P1/P2 requests, HW_TEST random tests
	4 bytes = time to send 4 bytes (32 bits)
	*** RaPi 0 W  CS- enable takes about 7 uS at 1-100 MHz, proportionately longer in 1-99 KHz range
		(search online for Linux SPI CS delay [SPI_NO_CS mode may help very, very slightly])
		(further reading: https://github.com/torvalds/linux/blob/master/drivers/spi/spidev.c)
		(https://01.org/linuxgraphics/gfx-docs/drm/driver-api/spi.html)
		(https://www.kernel.org/doc/html/latest/driver-api/spi.html)
		Changing transfer .delay value does not seem to change CS timing
		raising CS- after transfer seems to take about 0.5 uS (!)
	Linux may have minimum SPI Hz independent of user-specified [slow] Hz

	compile command:  GCC -o hw -D _HW_TEST_ -O2 hw.c

*/


static const char *	spi_device	= "/dev/spidev0.0" ;
static uint32_t		spi_mode	=        0 ;		/* Warning: SPI_LSB_FIRST is invalid argument!? */
static uint8_t		spi_bits	=        8 ;
static uint32_t		spi_speed	= 20000000 ;		/* default: 20 MHz */



#define	SPI_INIT_ERROR( m )	{ return ( spi_open_err( m ) ) ; }


		/*----------------------------------------------*/
		/*		    spi_open_err		*/
		/*----------------------------------------------*/

	static int spi_open_err( char * m )
		{
		/*----------------------------------------------*/
		/*----------------------------------------------*/

		printf( "spi error:  %s, errno = %d \n", m, errno ) ;
		fflush( stdout ) ;
		return ( -1 ) ;
		}


		/*----------------------------------------------*/
		/*		      spi_open			*/
		/*----------------------------------------------*/

static int spi_open( char * opts )
	{
	if ( spi_fd < 0 )
		{
		// set read/write mode
		// set justification (default to MSB first)
		// set word length (really?  Only 8-bit support?)
		// set speed
		// set mode field(?)

		// check for file name override (SPI[<filename>] option?)
		if ( (spi_fd = open( spi_device, O_RDWR )) < 0 )
			{
			SPI_INIT_ERROR( "can't find or open file (need sudo?)" )
			}
		hw_printf( HW_O_INIT, "spi_open(%s) ", (opts ? opts : "<NULL>") ) ;
		if (opts != NULL)
			{
			long	num ;
			char *	eptr ;

			// speed = default speed (20 MHz?)
			// update SPI speed
			// <integer>[ { 'K' | 'M' } ]
			// convert integer
			// if error SP_INIT_ERROR(invalid SPI frequency)
			// if # < 1 or > 100 SP_INIT_ERROR(invalid SPI frequency range)
			// if term == 'K' speed = speed * 1000
			// else if term == 'M' speed = speed * 1000000
			// else if term != '\0 SP_INIT_ERROR(invalid SPI frequency)

			num = strtol( opts, &eptr, 10 ) ;
			if ( toupper(*eptr) == 'M'  )
				num = num * 1000000 ;
			else if ( toupper(*eptr) == 'K'  )
				num = num *    1000 ;
			else if ( *eptr != '\0' )
				SPI_INIT_ERROR( "invalid SPI frequency number" )
			if ( (num < 1) || (num > 100000000) )
				SPI_INIT_ERROR( "invalid SPI frequency specified" )
			spi_speed = (uint32_t) num ;
			}
		/*
		** spi mode
		*/
		if ( ioctl(spi_fd, SPI_IOC_WR_MODE, &spi_mode) < 0 )
			SPI_INIT_ERROR( "can't set spi mode" )
		if ( ioctl(spi_fd, SPI_IOC_RD_MODE, &spi_mode) < 0 )
			SPI_INIT_ERROR( "can't get spi mode" )
		/*
		** bits per word
		*/
		if ( ioctl(spi_fd, SPI_IOC_WR_BITS_PER_WORD, &spi_bits) < 0 )
			SPI_INIT_ERROR( "can't set bits per word" )
		if ( ioctl(spi_fd, SPI_IOC_RD_BITS_PER_WORD, &spi_bits) < 0 )
			SPI_INIT_ERROR( "can't get bits per word" )
		/*
		** max speed hz
		*/
		if ( ioctl(spi_fd, SPI_IOC_WR_MAX_SPEED_HZ, &spi_speed) < 0 )
			SPI_INIT_ERROR( "can't set max speed hz" )
		if ( ioctl(spi_fd, SPI_IOC_RD_MAX_SPEED_HZ, &spi_speed) < 0 )
			SPI_INIT_ERROR( "can't get max speed hz" )

		hw_printf( HW_O_INIT, "     spi mode: 0x%x ", spi_mode ) ;
		hw_printf( HW_O_INIT, "    max speed: %d Hz (%d KHz) ", spi_speed, spi_speed/1000 );

		return ( 0 ) ;
		}
	return ( -1 ) ;
	}


		/*----------------------------------------------*/
		/*		     spi_close			*/
		/*----------------------------------------------*/

static int spi_close( void )
	{
	if ( spi_fd >= 0 )
		{
		if ( close(spi_fd) < 0 )
			{
			SPI_INIT_ERROR( " file close error" )
			}
		spi_fd = -1 ;
		return ( 0 ) ;
		}
	return ( -1 ) ;
	}


		/*----------------------------------------------*/
		/*		     spi_write			*/
		/*----------------------------------------------*/

static int spi_write( uint32 datum )
	{
	struct spi_ioc_transfer tr ;

	memset( (char *) &tr, 0, sizeof(tr) ) ;	/* (required by kernel driver) */
	tr.tx_buf	 = (unsigned long) &spi_last_P1 ; //### (uint64) &spi_last_P1 ; /* follow Linux API CROCK! */
	tr.rx_buf	 = (unsigned long) &spi_last_P2 ; //### (uint64) &spi_last_P2 ; /* follow Linux API CROCK! */
	tr.len		 = 4 ;		/* 4 bytes [32 bits] */
//###	tr.delay_usecs 	 = 0 ;
//###	tr.speed_hz	 = spi_speed ;
//###	tr.bits_per_word = spi_bits ;

	spi_last_P1 = (uint32) datum ;

	if ( ioctl(spi_fd,SPI_IOC_MESSAGE(1),&tr) < 1 )
		{
		hw_printf( HW_O_ALWAYS, " ioctl() error: %d \n", errno ) ;
		return ( -1 ) ;
		}
	/* Note: spi_last_P2 contains received data at this point */
	return ( 0 ) ;
	}


		/*----------------------------------------------*/
		/*		     spi_read			*/
		/*----------------------------------------------*/

static int spi_read( uint32 * datump )
	{
	struct spi_ioc_transfer tr ;

	memset( (void *) &tr, 0, sizeof(tr) ) ;	/* (required by kernel driver) */
	tr.tx_buf	 = (unsigned long) &spi_last_P1 ; //### (uint64) &spi_last_P1 ; /* follow Linux API CROCK! */
	tr.rx_buf	 = (unsigned long) &spi_last_P2 ; //### (uint64) &spi_last_P2 ; /* follow Linux API CROCK! */
	tr.len		 = 4 ;		/* 4 bytes [32 bits] */
//###	tr.delay_usecs 	 = 0 ;
//###	tr.speed_hz	 = spi_speed ;
//###	tr.bits_per_word = spi_bits ;

	/* write spi_last_P1 value and get P2 value */
	if ( ioctl(spi_fd, SPI_IOC_MESSAGE(1), &tr) < 1 )
		{ return ( -1 ) ; }
	*datump = spi_last_P2 ;
	return ( 0 ) ;
	}

#endif	/*  _WIN32  */



	/*--------------------------------------------------------------*/
	/*				pci_init			*/
	/*--------------------------------------------------------------*/

static int pci_init( void )
	{
	pci_handle = pci_open() ;	
	if ( pci_handle == 0 )
		{ hw_printf( HW_O_INIT, "pci_init() open error \n" ) ; return ( -1 ) ; }

	/* get pointer for byte access to registers */

	pci_base = (uint32 *) pci_address( pci_handle ) ;
	if ( pci_base == NULL )
		{ hw_printf( HW_O_ALWAYS, "\npci_init() get address error \n" ) ; return ( -1 ) ; }

	/*  P1 is output  to the PCI card,
	**  P2 is input from the PCI card.
	**  'hard-code' this test routine for:
	**
	**	P2 = TTL bits  1-32, memory offsets 0xFC - 0xFF
	**	P1 = TTL bits 33-64, memory offsets 0x00 - 0x03
	**
	**  Warning:	All words and lwords are little-endian!
	**
	**		This is all reGenerate board dependent.
	**
	*/
						/*  P1 = output to PCI card	*/
						/*  (output from memory to PCI)	*/
	p1_ptr	   = (uint32 *) ((char *) pci_base + 0x00) ;
						/*  P2 = input from PCI card	*/
						/*  (input from PCI card to memory)  */
	p2_ptr	   = (uint32 *) ((char *) pci_base + 0xFC) ;

	return ( 0 ) ;
	}


	/*--------------------------------------------------------------*/
	/*				pci_term			*/
	/*--------------------------------------------------------------*/

static int pci_term( void )
	{
	if ( pci_handle )
		{
		/*  PCI handle is active - release it  */
		/*
		** (do nothing in current implementation) ;
		*/
		/* <what about possible errors in here?>  */

		pci_close( pci_handle ) ;
		pci_handle = 0 ;
		p1_ptr = p2_ptr = NULL ;
		}
	return ( 0 ) ;
	}



		/*----------------------------------------------*/
		/*		    hw_read_line		*/
		/*----------------------------------------------*/

	static int hw_read_line( int chan, char * buff, int max )
		{
		int		a ;
		int		c ;
		char		t ;

		/*----------------------------------------------*/
		/* Read characters into buffer until <012> ('\n') seen or
		** buffer size encountered.
		**
		** Retry if errno code 22 (EINVAL) encountered.
		** strip terminating <012> from buffer.
		**
		** return:	  -1 = error
		**		>= 0 = # characters read
		*/
		/*----------------------------------------------*/

		if ( max > 0 )
			{
			--max ;		/*  compensate for terminating NULL byte  */
			}
		for ( c = 0, t = '\0' ; (c < max) && (t != '\012') ; )
			{
			a = read( chan, &t, 1 ) ;
			if (a == 0)
				{
				c = 0 ;
				t = '\0' ;
				}
			else if (a == 1)
				{
				buff[ (c++) ] = (char) ((t == '\012') ? '\0' : t) ;
				}
			else /* a != 1 */ if ( errno == EINVAL )
				{
				c = 0 ;
				t = '\0' ;
				}
			else
				{
				buff[c] = '\0' ;
				hw_printf( HW_O_ALWAYS, "\nhw_read_line() error: errno = %d, buff = '%s' ", errno, buff ) ;
				return ( -1 ) ;
				}
			}
		buff[c] = '\0' ;
		hw_printf( HW_O_FILE_IO, "      read : %s ", buff ) ;
		return ( c ) ;
		}


		/*----------------------------------------------*/
		/*		     datum_read			*/
		/*----------------------------------------------*/

	static int datum_read( uint32 * datum )
		{
		/*----------------------------------------------*/
		/*
		** return:	 0 = good
		**		-1 = bad operation
		**
		**  This code is co-dependent with the reGenerate
		**  board's USB (TTL serial) I/O interface and must
		**  be modified to match any change to the corresponding
		**  board verilog code.
		**
		**  current data string format:
		**
		**	"SS XX_YY_ZZZZ<015><012>"
		**
		**  where
		**
		**	SS	2-hex-digit line sequence number
		**		(currently ignored by this code)
		**	XX	2-hex-digit high-order byte (usually P2 "status" byte)
		**	YY	2-hex-digit next byte       (usually P2 "DS" byte)
		**	ZZZZ	4-hex-digit final bytes     (usually P2 "DATA" word)
		**	<015>	<carriage return>, octal 015
		**	<012>	<new line>, octal 012, end-of-line character
		**
		**  15 character string received from reGenerate board.
		*/
		/*----------------------------------------------*/

		*datum	= 0 ;
		if ( fd < 0 )
			{
			return ( -1 ) ;
			}
		if ( p2_waiting )
			{
			*datum     = p2_preread ;
			p2_preread = 0 ;
			p2_waiting = 0 ;
			return ( 0 ) ;
			}
		if ( fd > 0 )
			{
			char		buff[ 40 ] ;
			int		a ;
			int		seq_num ;
			int		d1, d2, d3 ;

/*$$$*/			a = write( fd, "\001\n", 2 ) ;
			if ( a != 2 )
				{
				return ( -1 ) ;
				}
			*datum = (uint32) -1 ;		/*  assume error, eh?  */
			if ( hw_read_line(fd,buff,sizeof(buff)) < 0 )
				{
				return ( -1 ) ;
				}
			a = sscanf( &buff[0], "%2x", &seq_num ) ;
			a = sscanf( &buff[3], "%8x", &d1 ) ;
			a = sscanf( &buff[6], "%2x", &d2 ) ;
			a = sscanf( &buff[9], "%4x", &d3 ) ;
			*datum = ((d1 & 0x000000FF) << 24) | ((d2 & 0x000000FF) << 16) | (d3 & 0x0000FFFF) ;
			if ( a != 1 )
				{
				hw_printf( HW_O_ALWAYS, "\nP2_read error: input format error, buff = '%s' ", buff ) ;
				}
#ifdef	_NOT_YET_
		{
		uint32	r ;
		uint32	k ;
		char	t ;

		for ( p = &buff[3], r = 0 ; *p != '\0' ; ++p )
			{
			k = -1 ;
			t = *p ;
			if ( (t >= '0') && (t <= '9') )
				k = t - '\0' ;
			else if ( (t >= 'A') && (t <= 'Z') )
				k = (t - 'A') + 10 ;
			else if ( (t >= 'a') && (t <= 'z') )
				k = (t - 'a') + 10 ;
			/* (else ignore all other characters!) */
			if ( (int32) k >= 0 )
				r = (r << 4) + (k ;
			}

		}
#endif	// _NOT_YET_
			}
		return ( 0 ) ;
		}


		/*----------------------------------------------*/
		/*		     datum_write		*/
		/*----------------------------------------------*/

	static int datum_write( int datum )
		{
		char		buff[ 40 ] ;
		int		a ;
		int		c ;
		/*----------------------------------------------*/
		/*----------------------------------------------*/

		/*
		** return:	 0 = good
		**		-1 = bad operation
		**
		**  This code is co-dependent with the reGenerate/uberGen
		**  board's USB (TTL serial) I/O interface and must
		**  be modified to match any change to the corresponding
		**  board Verilog code.
		**
		**  current data string format:
		**
		**	"<001>XXXXXXXX<012>"
		**		-or-
		**	"<001><016>XXXXXXXX<012>"
		**
		**  where
		**
		**	<001>	(control/A, octal 001) tells reGen to start new P1 command line
		**		(ignore anything in its input buffer up to that point)
		**	XXXXXXXX 8-hex-digit ASCII number of 32-bit value to send
		**	<012>	<new line>, octal 012, end-of-line character
		**	<016>	(<control/N>, octal 016) tells reGen to not perform the
		**		auto-reply return P2 value after receiving the new P1 data.
		**
		**  10 or 11 character string sent to reGenerate board.
		**
		**	if USB unoptimized, inhibit reGen response to P1 update (write);
		**	if USB   optimized, request reGen response to P2 update (write)
		**		and save response as P2 pre-read value. (no longer supported - removed)
		**
		**	Optimize current controlled by 'hw_option' bit 5, value 32 (0x20).
		*/

 		if ( fd < 0 )
			{
//$$$ error
			return ( -1 ) ;
			}
		sprintf( buff, ((HW_TRACE(HW_O_REQREPLY)) ? "\001\016%08x\n" /* reply */ : "\001%08x\n" /*no reply*/), datum ) ;
		a = strlen( buff ) ;
		hw_printf( HW_O_FILE_IO, "      write: %s ", buff ) ;
/*$$$*/		c = write( fd, buff, a ) ;
		if ( c != a )
			{
			return ( -1 ) ;
			}
		/*  read the returned value		*/
		/*  "SS XX_YY_ZZZZ\r\n"			*/
		/*  (ignore response in this rev)	*/

		if ( HW_TRACE(HW_O_AUTOREPLY) )
			{
			uint32	d ;

			/*  P1 write has corresponding reply... */
			a = datum_read( &d ) ;
			if ( a < 0 )
				{
				return ( -1 ) ;
				}
			p2_preread = d ;
			p2_waiting = (HW_TRACE(HW_O_OPTREPLY)) ;
			}
		//    if ( hw_read_line(fd,buff,sizeof(buff)) < 0 )
		//	{
		//	return ( -1 ) ;
		//	}
		return ( 0 ) ;
		}


	/*==============================================================*/
	/*			      hw_p1_write			*/
	/*==============================================================*/

int hw_p1_write( uint32 datum )
	{
	/*--------------------------------------------------------------*/
	/*  Send 'datum' to P1
	**
	**  return:	 0 = good return
	**		-1 = bad result
	**
	**  Updates 'last_p1' regardless of 'success' of writing the data;
	*/
	/*--------------------------------------------------------------*/

	HW_ACCESS( 1, datum )
	++p1_writes ;
	last_p1 = datum ;
	if ( p1_ptr )
		{
		/*  PCI board memory transfer  */
		*p1_ptr = (uint32) datum ;
		return ( 0 ) ;
		}
	if ( sim_ptr )
		{
		/* internal wrap-around test transfer */
		*sim_ptr = (uint32) datum ;
		return ( 0 ) ;
		}
	if ( spi_fd >= 0 )
		{
		return( spi_write(datum) ) ;
		}
	if ( fd < 0 )
		{
		/* */
		return ( -1 ) ;
		}
	/*  USB/serial port/<other> transfer  */
	p2_waiting = 0 ;		/* no more USB/serial pre-read	*/
	p2_preread = 0 ;		/* value			*/
	return ( datum_write(datum) ) ;
	}


	/*==============================================================*/
	/*			      hw_p2_read			*/
	/*==============================================================*/

int hw_p2_read( uint32 * datum )
	{
	int	result ;

	/*--------------------------------------------------------------*/
	/*  Read 'datum' from P2, return in *datum.
	**
	**  return:	 0 = good return
	**		-1 = bad result
	**
	**  Updates 'last_p2' regardless of 'success' of reading the data ;
	*/
	/*--------------------------------------------------------------*/

	result = 0 ;
	if ( p2_ptr )
		{
		/*  PCI board memory transfer  */
		*datum = (uint32) *p2_ptr ;
		}
	else if ( sim_ptr )
		{
		*datum = (uint32) *sim_ptr ;
		}
	else if ( spi_fd >= 0 )
		{
		// options: use spi_last_P1 unless SPI fast P2 read mode active
		// (and avoid the transfer by using last P1 return value)
		result = spi_read(datum) ;
		}
	else
		{
		/*  USB/serial port/<other> transfer  */
		result = datum_read(datum) ;
		}
	++p2_reads ;
	if ( HW_TRACE(HW_O_P2INVERT) )
		{ *datum = ~ *datum ; }
	*datum &= p2_mask ;				// apply data mask
	last_p2 = *datum ;
	HW_ACCESS( 0, *datum )
	return ( result ) ;
	}


	/*==============================================================*/
	/*			       hw_term				*/
	/*==============================================================*/

int hw_term( void )
	{
	/*--------------------------------------------------------------*/
	/* return:	-1	if HW module not active			*/
	/*--------------------------------------------------------------*/

	hw_printf( HW_O_INIT, "\nhw_term() \n" ) ;
	if ( (fd < 0) && (pci_handle == 0) && (p1_ptr == NULL) && (p2_ptr == NULL) && (sim_ptr == NULL) && (spi_fd < 0) )
		{ hw_printf( HW_O_INIT, "hw not in use \n" ) ; return ( -1 ) ; }

	hw_p1_write( 0 ) ;		/*  clear output value  */
	if ( pci_handle != 0 )
		{ pci_term() ; }
	if ( spi_fd >= 0 )
		{ spi_close() ; }
	if ( fd >= 0 )
		{ close( fd ) ; }
	if ( sim_ptr != NULL )
		{ sim_ptr = NULL ; }
	pci_handle = 0 ;		/* (better be done by 'pci_term', but...) */
	pci_base   = NULL ;
	p1_ptr	   = NULL ;		/* (output from memory to PCI)	*/					
	p2_ptr	   = NULL ;		/* (input  from PCI to memory)	*/
	fd	   = -1 ;		/* no longer "open"		*/
	sim_ptr    = NULL ;		/* no more internal sim */
	p2_waiting = 0 ;		/* no more USB/serial pre-read	*/
	p2_preread = 0 ;		/* value			*/
	return ( 0 ) ;
	}


	/*==============================================================*/
	/*			      hw_options			*/
	/*==============================================================*/

int hw_options( int new_options )
	{
	/*--------------------------------------------------------------*/
	/* get/set hw options
	**
	**	 < 0	just get options
	**	>= 0	set options then get options
	*/
	/*--------------------------------------------------------------*/

	if ( new_options >= 0 )
		{ options = new_options ; }
	return ( options ) ;
	}


	/*==============================================================*/
	/*			   hw_options_str			*/
	/*==============================================================*/

char * hw_options_str( int options, char * buffr, int buffsz )
	{
	int	i ;

	if ( buffr != NULL )
		{
		if ( buffsz <= 0 )
			{ buffr = NULL ; }
		else
			{
			*buffr = '\0' ;
			if ( options == HW_O_ALWAYS )
				// WARNING: assumes at least 12 ch
				{ strcpy( buffr, "HW_O_ALWAYS  " ) ; }
			else for ( i = 0 ; opt_table[i].name != NULL ; ++i )
			    if ( opt_table[i].value & options )
				{
				if ( (int)((int)strlen(buffr) + (int)strlen(opt_table[i].name) + 3) > buffsz )
					{ buffr = NULL ; break ; }
				strcat( buffr, opt_table[i].name ) ;
				strcat( buffr, "  " ) ;
				}
			i = strlen(buffr) ;
			if ( (i + 19) >= buffsz )
				{ buffr = NULL ; }	// buffer over-run
			else
				{
				sprintf( (buffr + i), "P2mask=0x%08X", p2_mask ) ;
				}
			}
		}
	return ( buffr ) ;
	}


	/*==============================================================*/
	/*			      hw_stats				*/
	/*==============================================================*/

uint64 hw_stats( int which )
	{
	/*--------------------------------------------------------------*/
	/* Get statistics for P1 or P2.					*/
	/*--------------------------------------------------------------*/
	
	return( (HW_W_P1 == which) ? p1_writes : p2_reads ) ;
	}


	/*==============================================================*/
	/*			      hw_last				*/
	/*==============================================================*/

uint32 hw_last( int which )
	{
	/*--------------------------------------------------------------*/
	/* Get last P1 or P2 value.					*/
	/*--------------------------------------------------------------*/
	
	return( (HW_W_P1 == which) ? last_p1 : last_p2 ) ;
	}


	
#define	COM_BUFFSZ		1024	/*  default COM buffer size	*/

	/*--------------------------------------------------------------*/
	/*			     com_setup				*/
	/*--------------------------------------------------------------*/

static int com_setup( int chan, char * cmode )
	{
	/*--------------------------------------------------------------*/
	/*  If file associated with 'chan' is a "tty" device, set up	*/
	/*  its configuration to that specified by the 'cmode' string.	*/
	/*								*/
	/*  enter:	chan		file channel			*/
	/*		cmode		tty configuration text string	*/
	/*				in format appropriate to native	*/
	/*				OS.				*/
	/*								*/
	/*  return:	 0		not a tty device, or success;	*/
	/*		-1		error setting tty configuration	*/
	/*								*/
	/*  notes:	Windows sets input and output buffers to	*/
	/*		COM_BUFFSZ bytes each.				*/
	/*		Windows sets com port according to text string	*/
	/*		'cmode'						*/
	/*		Windows sets com port timeout to max value	*/
	/*		(that is 'blocking' mode).			*/
	/*--------------------------------------------------------------*/

#ifdef _WIN32
	if ( cmode != NULL )
	   if ( *cmode != '\n' )
	      if ( isatty(chan) )
		{

		/*------------------------------------------------------*/
		/*			   Win/32			*/
		/*------------------------------------------------------*/

		HANDLE		hand ;
		COMMTIMEOUTS	timeouts ;
	   	DCB		commdcb ;
		DWORD		comm_errs ;

		if ( (hand = (HANDLE)_get_osfhandle(chan)) != (HANDLE) -1 )
		    if ( GetCommTimeouts(hand,&timeouts) != 0 )
			{
			/*  reset errors  */

			ClearCommError( hand, &comm_errs, NULL ) ;

			//  Initialize the DCB structure

			memset((char *)&commdcb, sizeof(commdcb), 0);
			commdcb.DCBlength = sizeof(commdcb);

			/*  set I and O timeouts to pend  */

			timeouts.ReadIntervalTimeout	     = 0L ;
			timeouts.ReadTotalTimeoutMultiplier  = 0L ;
			timeouts.ReadTotalTimeoutConstant    = 0L ;
			timeouts.WriteTotalTimeoutMultiplier = 0L ;
			timeouts.WriteTotalTimeoutConstant   = 0L ;

			if ( SetCommTimeouts(hand,&timeouts) == 0 )
				{
				hw_printf( HW_O_ALWAYS, "\n'com_setup' SetCommTimeouts error: %ld ", (unsigned long) GetLastError() ) ;
				errno = EINVAL ;
				return ( -1 ) ;
				}
			else if ( SetupComm(hand,(DWORD)COM_BUFFSZ,(DWORD)COM_BUFFSZ) == 0 )
				{
				if ( GetLastError() != ERROR_INVALID_PARAMETER )
					{
/*$$$*/					hw_printf( HW_O_ALWAYS, "\n'com_setup' SetupComm buffer allocation error: %ld ", (unsigned long) GetLastError() ) ;
					errno = EINVAL ;
					return ( -1 ) ;
					}
				}
			else if ( GetCommState(hand,&commdcb) == 0 )
				{
/*$$$*/				hw_printf( HW_O_ALWAYS, "\n'com_setup' GetCommState error: %ld ", (unsigned long) GetLastError() ) ;
				errno = EINVAL ;
				return ( -1 ) ;
				}
			else if ( BuildCommDCB(cmode,&commdcb) == 0 )
				{
				/* */
				hw_printf( HW_O_ALWAYS, "\n'com_setup' BuildCommDCB [%s] error: %ld ", cmode, (unsigned long) GetLastError() ) ;
				 /**/
				errno = EINVAL ;
				return ( -1 ) ;
				}
			else if ( SetCommState(hand,&commdcb) == 0 )
				{
				/* */
				hw_printf( HW_O_ALWAYS, "\n'com_setup' SetCommState error: %ld ", (unsigned long) GetLastError() ) ;
				/* */
				errno = EINVAL ;
				return ( -1 ) ;
				}
			}
		}
#elif __linux__
		/*------------------------------------------------------*/
		/*			   Linux			*/
		/*------------------------------------------------------*/

/*### what do we want to do here... if anything */

#endif		/* _WIN32 */
	return ( 0 ) ;
	}	/*  end of 'com_setup'  */


		/*----------------------------------------------*/
		/*		     hw_stristr			*/
		/*----------------------------------------------*/

	static char * hw_stristr( char * s1, char * s2 )
		{
		char	* p, * q ;

		/*--------------------------------------------------------------*/
		/*  Find first occurance of 's2' in string 's1', returning	*/
		/*  char pointer to said position, else a NULL pointer.		*/
		/*  This test is case INsensitive.				*/
		/*--------------------------------------------------------------*/

		if ( (s1 != NULL) && (s2 != NULL) )
		    do	{
			p = s1 ;
			if ( (s1=strchr(s1,toupper(*s2))) == (char *) NULL )
			    if ( (s1=strchr(p,tolower(*s2))) == (char *) NULL )
				{
				return ( NULL ) ;
				}
			for ( p = s1, q = s2 ; *q != '\0' ; p++, q++ )
			    if ( ((unsigned)toupper(*q) != (unsigned)toupper(*p)) || (*p == '\0') )
				{
				break ;
				}
			if ( *q == '\0' )
				{
				return ( (char *) s1 ) ;
				}
			s1++ ;
			}
		  while ( *s1 != '\0' ) ;
		return ( NULL ) ;		/*  just in case "" s1...	*/
		}


		/*----------------------------------------------*/
		/*		       extract			*/
		/*----------------------------------------------*/

	static void extract( char * namep, char ** extractedp, char left, char right )
		{
		char *	p  = NULL ;
		char *	p1 = NULL ;
		char *	p2 = NULL ;
		
		/*----------------------------------------------*/
		/* Extract substring from 'namep' bounded by	*/
		/* characters 'left' and 'right'.		*/
		/*----------------------------------------------*/

		p = NULL ;
		if ( (p1=strchr(namep,left)) != NULL )
		   if ( (p2=strchr(p1,right)) != NULL )
			{
			*p2 = '\0' ;
			 p  = strdup( (p1+1) ) ;
			*p2 = right ;
			if ( p == NULL )
				{ hw_printf( HW_O_ALWAYS, "hw error: no memory for extracting %c..%c option \n", left, right ) ; }
			}
		*extractedp = p ;
		}



		/*----------------------------------------------*/
		/*		     atouint32			*/
		/*----------------------------------------------*/

	static int atouint32( char * str, uint32 * value )
		{
		uint32		t ;
		char		c ;
		int		digCnt ;
		int		minus ;
		int		comp ;
		int		radix ;
		char *		goodDigits ;
		int		pos ;

		/*------------------------------------------------------*/
		/*  Convert ASCII string to int32.			*/
		/*							*/
		/*  enter:	str		char * to ASCII string,	*/
		/*		value		* to uint32, or NULL.	*/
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

		if ( digCnt == 0 )
			{
			return ( -1 ) ;		/*  no digits seen */
			}
		if ( minus )
			{
			t = (uint32) (- (int32) t) ;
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
		}	/*  end of 'atouint32'  */


	/*==============================================================*/
	/*			       hw_init				*/
	/*==============================================================*/

int hw_init( char * fname, FILE * log_fp )
	{
	int		result ;
	uint32		datum ;
	char *		namep ;
	int		mask ;
	int		opts ;
	int		i ;
	char * 		tp ;

	/*--------------------------------------------------------------*/
	/*  Initialize access to the reGenerate board.			*/
	/*								*/
	/*  fname		"PCI" if PCI hardware to be used,	*/
	/*			"SIM" if internal wrap-around test,	*/
	/*			else name of USB/serial port (could	*/
	/*			 be pipe or file or ???).		*/
	/*								*/
	/*  return:	-1	error of some type			*/
	/*		 0	good return				*/
	/*--------------------------------------------------------------*/

#define	HW_INIT_ERROR	{ result = -1 ; goto GO_AWAY /* <AAARG!> */ ; }

	result	= 0 ;				/* assume good return */
	opts	= 0 ;				/* assume no options in filename */
	namep	= NULL ;			/* final target file name */
	optionp	= NULL ;			/* [...] board setup/trace options */
	commp	= NULL ;			/* (?communications) file setup options */

	hw_logfp = log_fp ;

	hw_printf( HW_O_INIT, "hw_init(%s) ", (fname) ? fname : " <NULL> " ) ;

	/* test sanity checks and implementation assumptions */

	if ( sizeof(int) < 4 /* bytes, 32-bits */ )
		{ hw_printf( HW_O_ALWAYS, "hw error: sizeof(int) = %d, < 4 \n", sizeof(int) ) ; HW_INIT_ERROR }
	if ( sizeof(uint64) != 8 /* bytes, 64-bits */)
		{ hw_printf( HW_O_ALWAYS, "hw error: sizeof(uint64) = %d, not 8 \n", sizeof(uint64) ) ; HW_INIT_ERROR }
	if ( sizeof(uint32) != 4 /* bytes, 32-bits */)
		{ hw_printf( HW_O_ALWAYS, "hw error: sizeof(uint32) = %d, not 4 \n", sizeof(uint32) ) ; HW_INIT_ERROR }
	if ( fname == NULL )
		{ hw_printf( HW_O_ALWAYS, "hw error: no filename specified \n" ) ; HW_INIT_ERROR }
	if ( *fname == '\0' )
		{ hw_printf( HW_O_ALWAYS, "hw error: null filename specified \n" ) ; HW_INIT_ERROR }
	if ( (HW_O_INIT | HW_O_ERRORS | HW_O_DATA | HW_O_AUTOREPLY | HW_O_REQREPLY | HW_O_OPTREPLY | HW_O_INITSYNC) < 0 )
		{ hw_printf( HW_O_ALWAYS, "hw error: invalid HW_O_xxx options definition \n" ) ; HW_INIT_ERROR }

	if ( (fd >= 0) || (pci_handle != 0) || (sim_ptr != NULL) || (p1_ptr != NULL) || (p2_ptr != NULL) )
		{ hw_printf( HW_O_INIT, "hw error: already initialized \n" ) ; HW_INIT_ERROR }

	namep = strdup( fname ) ;
	if ( namep == NULL )
		{ hw_printf( HW_O_ALWAYS, "hw error: memory exhausted for filename \n" ) ; HW_INIT_ERROR }

	/*  isolate any "{...}" (COM port or other) configuration string  */

	extract( namep, &optionp, '[', ']' ) ;	/* extract any [...] board setup/trace options */
	extract( namep, &commp  , '{', '}' ) ;	/* extract any {...} (?communications) file setup options */
	/* if (optionp == NULL)
	** 	printf( "no [...] options \n" ) ;
	** else
	** 	printf( "extracted options: [%s] \n", optionp ) ;
	** if (commp == NULL)
	** 	printf( "no {...} options \n" ) ;
	** else
	** 	printf( "extracted options: {%s} \n", commp ) ;
	** fflush( stdout ) ;
	*/

	if ( optionp != NULL )
		{
		/* process reGenerate options */
		/* (Q & D version - just look for raw option name(s) in optionp */

		for ( i = 0 ; opt_table[i].name != NULL ; ++i )
		    if ( (tp=hw_stristr(optionp,opt_table[i].name)) != NULL )
			{
			OPT_SET( opt_table[i].value ) ;
			if ( stricmp(opt_table[i].name,"HW.P2MASK=") == 0 )
				{
				int	a ;
				char *	te ;
				char	tc ;

				/* special case: HW.P2MASK requires integer argument
				** (make this more generalized at some point so that
				**  other options may support arguments)
				*/
				tp += 10 ;	/* point past trailing '=' */

				// find separator or terminating null

				if ( (te=strchr(tp,' ')) == NULL )	// find terminator char
				  if ( (te=strchr(tp,',')) == NULL )	// or null byte
				    if ( (te=strchr(tp,';')) == NULL )
					{
					te = tp + strlen(tp) ;
					}
				tc = *te ;				// save terminating char
				*te = '\0' ;				// terminate argument string 
				a = atouint32( tp, &p2_mask ) ;		// perform conversion
				*te = tc ;				// restore terminating char
				if ( a < 0 )
					{
					hw_printf( HW_O_ALWAYS, "hw error: invalid HW.P2MASK argument '%s' \n", tp ) ;
					HW_INIT_ERROR
					}
				}
			}
		}

	// remove any file ({...}) or trace/debug ([...]) option from indicator/file name;
	// leave result in 'namep'

	if ( (tp=strchr(namep,'{')) != NULL )
		{ *tp = '\0' ; }
	if ( (tp=strchr(namep,'[')) != NULL )
		{ *tp = '\0' ; }

//  ( (namep)? (*namep ? namep : "\"\"" ) : "<NULL>" )
	hw_printf( HW_O_INIT, "hw_init   namep: %s ", (namep  ) ? namep   : "<NULL>" ) ;
	hw_printf( HW_O_INIT, "hw_init optionp: %s ", (optionp) ? optionp : "<NULL>" ) ;
	hw_printf( HW_O_INIT, "hw_init   commp: %s ", (commp  ) ? commp   : "<NULL>" ) ;

	if ( stricmp("PCI",namep) == 0 )		/* what about trace/config options? */
		{
		if ( pci_init() < 0 )
			{ HW_INIT_ERROR }		/* PCI init error - message already displayed(?) */
		/* pci_handle, p1_ptr and p2_ptr set */
		}
	else if ( stricmp("SIM",namep) == 0 )
		{
		static uint32	pci_sim = 0 ;		/* used as target of 32-bit reads/writes */

		sim_ptr = (uint32 *) (&pci_sim) ;	/* sim_ptr set for P1 and P2 wrap-around */
		}
	else if ( stricmp("SPI",namep) == 0 )
		{
		if ( spi_open(commp) < 0 )
			{ HW_INIT_ERROR }
		}
	else
		{
		/* assume name of USB file or serial port (or mailslot or other file?) */
		
		fd = open( namep, (READ_WRITE_BINARY) ) ;
		if ( fd < 0 )
			{
			hw_printf( HW_O_INIT, "hw error: error %d opening file '%s' \n", errno, namep ) ;
			HW_INIT_ERROR
			}

		/*  setup any com port parameters  */
		if ( commp )
		    if ( *commp )
			{
			com_setup( fd, commp /* "115200,n,8" */ ) ;
			}

		if ( 1 /* HW_TRACE(HW_O_FLUSH) ? */ )
			{
			// read any bytes in input buffer
			int	a ;
			char	t ;

			for ( ; bytes_waiting(fd) != 0 ; )
				{
				a = read( fd, &t, 1 ) ;
				}
			}

		/*  write P1 values ignoring errors  */

		/* try to synchronize with the reGenerate board
		** (this is very simplistic)...
		**
		** look only at the DS [Device Select] and DATA lines as
		** firmware may return complement values of DS and DATA
		** or 'positive-asserted' values just depending upon
		** reGenerate board switch options. So check for 
		** positive or negative DS & DATA assertion here...
		*/
		if ( HW_TRACE(HW_O_INITSYNC) )
			{
			hw_printf( HW_O_INIT, "hw: starting INITSYNC " ) ;
			hw_p1_write( 0x0000BEEF ) ;
			mask = 0 ;
			do	{
				datum = 0xA5A5A5A5 ;
 				if ( hw_p2_read(&datum) < 0 )
					{ HW_INIT_ERROR }
				datum = datum ^ mask ;	/* see if complemented */
				mask  = ~mask ;
				}
			    while ( 0x0000BEEF != (datum & 0x003FFFFF) ) ;

			hw_p1_write( 0x0000FEED ) ;
			mask = 0 ;
			do	{
				datum = 0xA5A5A5A5 ;
				if ( hw_p2_read(&datum) < 0 )
					{ HW_INIT_ERROR }
				datum = datum ^ mask ;	/* see if complemented */
				mask  = ~mask ;
				}
			    while ( 0x0000FEED != (datum & 0x003FFFFF) ) ;

			hw_p1_write( 0x00000000 ) ;
			datum = 0xA5A5A5A5 ;
			if ( hw_p2_read(&datum) < 0 )
				{ HW_INIT_ERROR }
			if ( (0x00000000 != (  datum  & 0x003FFFFF))
						&&
			     (0x00000000 != ((~datum) & 0x003FFFFF))
			   )
				{ HW_INIT_ERROR }
			hw_printf( HW_O_INIT, "hw: INITSYNC complete " ) ;
			}
		}

GO_AWAY: /* (sorry 'bout the label, but error cleanup is currently easier this way) */
	hw_logfp = NULL ;
	if ( result != 0 )
		{ hw_term() ; }
	if ( namep   )	free( namep   ) ;
	if ( optionp )	free( optionp ) ;
	if ( commp   )	free( commp   ) ;
	return ( result ) ;
	}	/*  end of 'hw_init'  */


/************************************************************************/
/*				end of HW.C				*/
/************************************************************************/
