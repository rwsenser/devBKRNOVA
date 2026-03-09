/************************************************************************/
/*                                                                      */
/*                           N O V A _ S Y S . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2026, Wild Hare Computer Systems, Inc.,           */
/*                          Bruce K. Ray                                */
/*                                                                      */
/* Copyright (c) 2000-2015, Robert M. Supnik                            */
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
	- rewrite and expansion of load/save memory features.
	- fixed load_abs() multiple data block handling.
	- WTF: load_mem() binary format file had name test backwards(?!?)
	- save_mem() skeleton added for future save absolute binary
	- TARGET_RDOS conditions 'rdos_savefile()' compilation, else SCPE_ARG returned.
	- load_mem() and save_mem() now support 0 and 016-based load/save
	  memory options, -S = swap bytes, -R = start load/save at location 016,
	  -M = start load/save at location 0
	- Separated MV and Nova/Eclipse device table tables.
	- added new djp_dev (5.25" floppy device)
	- instruction [de]code tables modified for Nova/Eclipse-dependant functions
	- clk_dev ---> rtc_dev
	- -M load/save mem added to SimH load options, including -S byte-swap switch;
	  default is still -A (load absolute binary format)


   06-Feb-2023	BKR	new Nova/Eclipse code from Wild Hare Computer Systems.

   09-Mar-17    RMS     Fixed missing break in loader (COVERITY)
                        Fixed overlook case in address parse (COVERITY)
   25-Mar-12    RMS     Fixed declaration (Mark Pizzolato)
   04-Jul-07    BKR     DEC's IOF/ION changed to DG's INTDS/INTEN mnemonic,
                        Fixed QTY/ADCV device name
                        RDSW changed to DDG's READS mnemonic,
                        fixed/enhanced 'load' command for DG-compatible binary tape format
   26-Mar-04    RMS     Fixed warning with -std=c99
   14-Jan-04    BKR     Added support for QTY and ALM
   04-Jan-04    RMS     Fixed 64b issues found by VMS 8.1
   24-Nov-03    CEO     Added symbolic support for LEF instruction
   17-Sep-01    RMS     Removed multiconsole support
   31-May-01    RMS     Added multiconsole support
   14-Mar-01    RMS     Revised load/dump interface (again)
   22-Dec-00    RMS     Added second terminal support
   10-Dec-00    RMS     Added Eclipse support
   08-Dec-00    BKR     Added plotter support
   30-Oct-00    RMS     Added support for examine to file
   15-Oct-00    RMS     Added stack, byte, trap instructions
   14-Apr-99    RMS     Changed t_addr to unsigned
   27-Oct-98    RMS     V2.4 load interface
   24-Sep-97    RMS     Fixed bug in device name table (Charles Owen)
*/

#define	_NOVA_SYS_C_


#include <ctype.h>

#include "nova_defs.h"

#include "nova_cpu.h"
#include "nova_rdos.h"


extern	DEVICE	cpu_dev ;
extern	DEVICE	ptr_dev ;
extern	DEVICE	ptp_dev ;
extern	DEVICE	plt_dev ;
extern	DEVICE	tti_dev ;
extern	DEVICE	tto_dev ;
extern	DEVICE	tti1_dev ;
extern	DEVICE	tto1_dev ;
extern	DEVICE	rtc_dev ;
extern	DEVICE	lpt_dev ;
extern	DEVICE	dsk_dev ;
extern	DEVICE	djp_dev ;
extern	DEVICE	mta_dev ;
extern	DEVICE	dep_dev ;
extern  DEVICE  dzp_dev ;
extern	DEVICE	qty_dev ;
extern	DEVICE	dkp_dev ;
extern	DEVICE	alm_dev ;
extern	DEVICE	drt_dev ;		/* use #include "mv_drt.h" in future? */
extern	DEVICE	pit_dev ;

#ifdef	TARGET_NOVA

extern	DEVICE	map02_dev ;
extern	DEVICE	map03_dev ;
extern	DEVICE	fpu74_dev ;
extern	DEVICE	fpu75_dev ;
extern	DEVICE	fpu76_dev ;

extern	DEVICE	ipt_dev ;		// (secret IPT security device)
extern	DEVICE	dos_dev ;		// (secret Hawk DOS device)
extern	DEVICE	rdos_dev ;		//###

#endif	// TARGET_NOVA


#ifdef TARGET_ECLIPSE

extern	DEVICE	map02_dev ;
extern	DEVICE	map03_dev ;
//### extern	DEVICE	fpu_dev ;
extern	DEVICE	pit_dev ;
//### extern	int32	Usermap ;
//### extern	int32	MapStat ;

extern	DEVICE	ipt_dev ;		// (secret IPT security device)
extern	DEVICE	dos_dev ;		// (secret Hawk DOS device)
extern	DEVICE	rdos_dev ;		//###

#endif	// TARGET_ECLIPSE


#ifdef	TARGET_MV

extern	DEVICE	scp_dev ;

#endif	// TARGET_MV

	/*  nuFusion devices */
/*
	   nuFusion devices

			Default
	Memonic		  Code
	-------		-------
	  TTI		 <010>
	  TTO		 <011>
	  TTI1	 	 <050>
	  TTO1		 <051>
	  PTR		 <012>
	  PTP		 <013>
	  RTC		 <014>
	  PLT		 <015>
	  LPT		 <017>
	  ADC		 <021>
	  DAC		 <023>
	  QTY		 <030>

	  DIO		 <042>
	  PIT		 <043>
	  CIR		 <040>
	  CIT		 <041>
	  MTA		 <022>
	  DSK		 <020>
	  DSK1		 <060>
	  DKP		 <033>
	  DKP1		 <073>
	  DZP		 <027>
	  DZP1		 <067>
	  CFG		 <071> [?]
	  IOT		 <000>

	 DEVPIO		 <064>
	 DEVDCH		 <065>
	 DEVBLK		 <066>
*/


/*
extern	DEVICE	dio_dev_010 ;
extern	DEVICE	dio_dev_011 ;
extern	DEVICE	dio_dev_012 ;
extern	DEVICE	dio_dev_013 ;
extern	DEVICE	dio_dev_014 ;
extern	DEVICE	dio_dev_015 ;
extern	DEVICE	dio_dev_017 ;
extern	DEVICE	dio_dev_020 ;
extern	DEVICE	dio_dev_060 ;
extern	DEVICE	dio_dev_022 ;
extern	DEVICE	dio_dev_027 ;
extern	DEVICE	dio_dev_067 ;
extern	DEVICE	dio_dev_030 ;
extern	DEVICE	dio_dev_033 ;
extern	DEVICE	dio_dev_073 ;
extern	DEVICE	dio_dev_050 ;
extern	DEVICE	dio_dev_051 ;
 */

#ifdef	_WH_DIO_

extern	DEVICE	dio_dev_00 ;
extern	DEVICE	dio_dev_20 ;
extern	DEVICE	dio_dev_21 ;
extern	DEVICE	dio_dev_22 ;
extern	DEVICE	dio_dev_23 ;
extern	DEVICE	dio_dev_27 ;
extern	DEVICE	dio_dev_33 ;
extern	DEVICE	dio_dev_42 ;
extern	DEVICE	dio_dev_50 ;
extern	DEVICE	dio_dev_51 ;
extern	DEVICE	dio_dev_71 ;

#endif	// _WH_DIO_


extern	REG cpu_reg[];


#ifdef	_SimH_Info_

	*** these are the emulator items SimH SCP expects: ***

extern char	sim_name[64] ;
extern REG *	sim_PC ;		set by the RUN <address> command (usually set to &dev_reg[0] which is PC)
extern int32	sim_emax ;
extern DEVICE *	sim_devices[] ;

extern const char *sim_stop_messages[SCPE_BASE] ;

extern t_stat	sim_instr (void) ;

extern t_stat	sim_load (FILE *ptr, CONST char *cptr, CONST char *fnam, int flag) ;
extern t_stat	fprint_sym (FILE *ofile, t_addr addr, t_value *val, UNIT *uptr, int32 sw) ;
extern t_stat	parse_sym (CONST char *cptr, t_addr addr, UNIT *uptr, t_value *val, int32 sw) ;

#endif	// _SimH_Info_


/*  SCP data structures
**
**  sim_name		simulator name string
**  sim_PC		pointer to saved PC register descriptor
**  sim_emax		number of words needed for examine
**  sim_devices		array of pointers to simulated devices
**  sim_stop_messages	array of pointers to stop messages
**  sim_load		binary loader, memory image loader, [RDOS] image loader
*/

char	sim_name[]	= NOVA_BANNER ;
REG *	sim_PC		= &cpu_reg[0] ;
int32	sim_emax	= 4 ;

	/* update this with possible, active and CPU-dependent device curating */
	/* [CPU/device matrix for initialization]  */

	/* Note: table is sorted in device code assending order [for us old DG'ers] */


#ifdef	TARGET_MV
					/*----------------------*/
					/*	   MV		*/
					/*----------------------*/
DEVICE * sim_devices[] =
	{
	&cpu_dev,
	&tti_dev,
	&tto_dev,
	&rtc_dev,
	&lpt_dev,
	&mta_dev,
	&dzp_dev,
	&drt_dev,
	&scp_dev,		/* (needed by later DG diagnostics) */
	&pit_dev,

	/* "secret" DIO devices */

#if	_WH_DIO_
	&dio_dev_00,
	&dio_dev_20,
	&dio_dev_21,
	&dio_dev_22,
	&dio_dev_23,
	&dio_dev_27,
	&dio_dev_33,
	&dio_dev_42,
	&dio_dev_50,
	&dio_dev_51,
	&dio_dev_71,
#endif	// _WH_DIO_

	NULL
	} ;

#else	// ! TARGET_MV
					/*----------------------*/
					/*      Nova/Eclipse	*/
					/*----------------------*/

#ifdef	TARGET_RDOS
  #define	RDOS_DEV_PTR	&rdos_dev,
#else
  #define	RDOS_DEV_PTR	/* <not defined> */
#endif

DEVICE *sim_devices[] =
	{
	&cpu_dev,

	/* [What about exposing device code <001> for Nova hardware MUL/DIV device?] */
	/* (Currently transparently handled in 'nova_cpu.c') */

#ifdef	TARGET_NOVA
	RDOS_DEV_PTR		//###
	&dos_dev,		//###

	&map02_dev,		/* Nova 840 Map, Nova 3, Nova 4 Map */
	&map03_dev,		/* Nova 3, Nova 4 Map */
#endif	// TARGET_NOVA

#ifdef	TARGET_ECLIPSE
	RDOS_DEV_PTR		//###
	&dos_dev,		//###
//###	<001>	S/140 BMC
//###	<002>	S/140 ERCC
//###	<003>	Eclipse MAP
	&map02_dev,
	&map03_dev,
#endif	// TARGET_ECLIPSE

	&tti_dev,
	&tto_dev,

	&ptr_dev,
	&ptp_dev,
	&rtc_dev,
	&plt_dev,
	&lpt_dev,
	&dsk_dev,		/* original DG FHD [Alpha Data], then NovaDISC, plus Wild Hare "Solution" boards */
	&djp_dev,		/* later Desktop Generation MHD disk drives [DG dropped support for original FHD] */
	&mta_dev,
	&dep_dev,		/* (really only for Desktop Generation and DG/500, but...) */
	&dzp_dev,
	&qty_dev,
	&dkp_dev,
	&alm_dev,
	&pit_dev,

	&tti1_dev,
	&tto1_dev,

#ifdef	TARGET_NOVA
	&fpu74_dev,
	&fpu75_dev,
	&fpu76_dev,
#endif	// TARGET_NOVA

	&ipt_dev,		// (secret IPT security device)

	/* "secret" DIO devices */

#if	_WH_DIO_
	&dio_dev_00,
	&dio_dev_20,
	&dio_dev_21,
	&dio_dev_22,
	&dio_dev_23,
	&dio_dev_27,
	&dio_dev_33,
	&dio_dev_42,
	&dio_dev_50,
	&dio_dev_51,
	&dio_dev_71,
#endif	// _WH_DIO_

	NULL
	} ;

#endif	// ! TARGET_MV


	/* STOP_xxx code text messages (must match offsets defined in 'nova_defs.h') */

const char * sim_stop_messages[] =
	{
/* 0 */	"Unknown error",
/* 1 */	"reserved error",
/* 2 */	"HALT instruction",
/* 3 */	"indirect address reference limit exceeded in program",
/* 4 */	"indirect address reference limit exceeded during interrupt or trap",
/* 5 */	"execution address breakpoint",
/* 6 */	"instruction value breakpoint",
/* 7 */ "map violation",
/* 8 */ "double fault",
/* 9 */ "trap"

	, "stop message  10"
	, "stop message  11"
	, "stop message  12"
	, "stop message  13"
	, "stop message  14"
	, "stop message  15"
	, "stop message  16"
	, "stop message  17"
	, "stop message  18"
	, "stop message  19"
	, "stop message  20"
	, "stop message  21"
	, "stop message  22"
	, "stop message  23"
	, "stop message  24"
	, "stop message  25"
	, "stop message  26"
	, "stop message  27"
	, "stop message  28"
	, "stop message  29"
	, "stop message  30"
	, "stop message  31"
	, "stop message  32"
	, "stop message  33"
	, "stop message  34"
	, "stop message  35"
	, "stop message  36"
	, "stop message  37"
	, "stop message  38"
	, "stop message  39"
	, "stop message  40"
	, "stop message  41"
	, "stop message  42"
	, "stop message  43"
	, "stop message  44"
	, "stop message  45"
	, "stop message  46"
	, "stop message  47"
	, "stop message  48"
	, "stop message  49"
	, "stop message  50"
	, "stop message  51"
	, "stop message  52"
	, "stop message  53"
	, "stop message  54"
	, "stop message  55"
	, "stop message  56"
	, "stop message  57"
	, "stop message  58"
	, "stop message  59"
	, "stop message  60"
	, "stop message  61"
	, "stop message  62"
#ifdef	__MSVC_CROCK_TOO_MANY_INITIALIZERS_ERROR_
	, "stop message  63"
	, "stop message  64"
	, "stop message  65"
	, "stop message  66"
	, "stop message  67"
	, "stop message  68"
	, "stop message  69"
	, "stop message  70"
	, "stop message  71"
	, "stop message  72"
	, "stop message  73"
	, "stop message  74"
	, "stop message  75"
	, "stop message  76"
	, "stop message  77"
	, "stop message  78"
	, "stop message  79"
	, "stop message  80"
	, "stop message  81"
	, "stop message  82"
	, "stop message  83"
	, "stop message  84"
	, "stop message  85"
	, "stop message  86"
	, "stop message  87"
	, "stop message  88"
	, "stop message  89"
	, "stop message  90"
	, "stop message  91"
	, "stop message  92"
	, "stop message  93"
	, "stop message  94"
	, "stop message  95"
	, "stop message  96"
	, "stop message  97"
	, "stop message  98"
	, "stop message  99"
	, "stop message 100"
#endif	// MSVC CROCK
	} ;

#define STOP_RSRV			1		/* must be 1 */
#define STOP_HALT			2		/* HALT */
#define STOP_IND			3		/* indirect loop */
#define STOP_IND_INT			4		/* ind loop during interrupt or trap */
#define STOP_EBKPT			5		/* execution (logical address) breakpoint */
#define STOP_IBKPT			6		/* instruction (value) breakpoint */

//%%%
#define	STOP_MAP_VIOLATION		7
#define	STOP_DOUBLE_FAULT		8
#define	STOP_TRAP			9

//%%% #define	RET_OK			SCPE_OK
//%%% #define	RET_MAP_VIOLATION	SCPE_NOFNC	/* fix me */
//%%% #define	RET_INFINITE		SCPE_NOFNC	/* fix me */
//%%% #define	RET_DOUBLE_FAULT	SCPE_NOFNC	/* fix me */
//%%% #define	RET_TRAP		SCPE_NOFNC	/* fix me */
//%%% #define	RET_HALT		SCPE_NOFNC	/* fix me */



			/*------------------------------*/
			/*	      get_word		*/
			/*------------------------------*/

		static int32 get_word( FILE * fp )
			{
			int	a ;
			int	b ;
			/*
			** returns next 16-bit 'word' from 'fp',
			** or full 32-bit -1 if error.
			** Word bytes are packed right-to-left.
			*/
			a = fgetc( fp ) ;	// left  byte
			b = fgetc( fp ) ;	// right byte
			if ((a < 0) || (b < 0) || feof(fp) || ferror(fp))
				{ return ( -1 ) ; }
			return ( (int) ((a & 0x00FF) | ((b << 8) & 0xFF00)) ) ;
			}


			/*------------------------------*/
			/*	      put_word		*/
			/*------------------------------*/

		static int32 put_word( FILE * fp, int word )
			{
			int	a ;
			int	b ;
			/*
			** writes next 16-bit 'word' to 'fp';
			** returns original 16-bit word or 
			** full 32-bit -1 if error.
			**
			** These are written as little-endian values.
			*/
			a = fputc(  (word       & 0xFF), fp ) ;
			b = fputc( ((word >> 8) & 0xFF), fp ) ;
			if ((a < 0) || (b < 0) || feof(fp) || ferror(fp))
				{ return ( -1 ) ; }
			return ( (word & 0x0FFFF) ) ;
			}


			/*------------------------------*/
			/*	    cmd_get_int		*/
			/*------------------------------*/

		int32 cmd_get_int(char sw, char ** cptr, char * buff, int32 * intp, int32 base, char * msg)
			{
			int32	r ;
			char *	tptr ;

			tptr = *cptr ;
			while ((*tptr == ' ') || (*tptr == '\t') || (*tptr == ','))
				{ tptr++ ; }

			/* use quoted version since it may return proper error for int's */
			*cptr = get_glyph( tptr, buff, 0 ) ;
			if (buff[0] == 0)
				{ printf("No -%c argument \n",sw) ; return ( -1 ) ; }
		//###	printf( "%s: %s \n", msg, buff ) ;
			*intp = (int32) get_uint (buff, base, AMASK, &r);
			if (r != SCPE_OK)
				{ printf( "invalid %s value: %s \n", msg, buff ) ; return ( -1 ) ; }
			return ( SCPE_OK ) ;
			}


/*
** 			    [ -F <first address> ]
** 			    [ -L <last  address> ]
** LOAD MEM[ORY] <filename> [ -S ]
** 			    [ -V ]
**
** Load memory contents from file.
**
**
** 	<address>	octal memory address
**
** 	<number>	decimal number
**
** 	-F		first memory location to load
**
** 	-L		last memory location to load
**
**	-S		swap bytes in each word (little-endian)
**
** 	-V		verbose, display information
**
**
** Defaults:
** 	Allow loading in all of logical memory space.
** 	No byte swapping - big-endian data [no -S option]).
** 	Arguments may be provided in any order in the command string.
**
**
** status:
** 	SCPE_OK		okay
** 	SCPE_ARG	missing argument or argument error
** 	SCPE_FMT	incomplete/corrupted file
**
*/

		/*----------------------------------------------*/
		/*		   cmd_loadmem			*/
		/*----------------------------------------------*/

	static t_stat cmd_loadmem (int32 flg, CONST char * cptr)
		{
		FILE *		fp ;
		int32		status ;
		char		fbuff[ CBUFSIZE ] ;
		char		gbuff[ CBUFSIZE ] ;

		int32		first ;
		int32		last ;
		int32		verbose ;
		int32		swap ;
		int32		fpos ;
		int32		i ;
		int		fsize ;

		if (cptr == NULL)
			{ return ( SCPE_ARG ) ; }

		fbuff[0] = 0 ;
		gbuff[0] = 0 ;
		first    = 0 ;				// default to first physical memory location
		last     = MEMSIZE-1 ;			// default to last  physical memory location
		swap     = 0 ;
		verbose  = 0 ;
		fpos	 = 0 ;
		fsize	 = 0 ;
		status   = SCPE_ARG ;			// default initial error return value

		while (*cptr != 0)
			{
			while ((*cptr == ' ') || (*cptr == '\t') || (*cptr == ','))
				{ cptr++ ; }
			if (*cptr == '-')
				{
				switch ( toupper(*(++cptr)) )
					{
				case 'F': cptr++ ; if (cmd_get_int('F',&cptr,gbuff,&first,8,"first") < 0) return ( status ) ;  break ;

				case 'L': cptr++ ; if (cmd_get_int('L',&cptr,gbuff,&last,8,"last ") < 0) return ( status ) ;  break ;

				case 'S': cptr++ ; swap = (! 0) ; break ;

				case 'V': verbose = (! 0) ; cptr++ ;  break ;

				default: sim_printf( "unknown option: -%s \n", cptr ) ;  break ;
					}
				}
			else
				{
				if (fbuff[0] != 0)
					{ sim_printf( "duplicate input files specified: '%s' and '%s' \n", fbuff, cptr ) ; return ( status ) ; }
				else
					{ cptr = get_glyph_nc( cptr, fbuff, 0 ) ; }
				}
			}
		if (fbuff[0] == 0)
			{ sim_printf( "no input file specified \n" ) ; return ( status) ; }

		// perform some sanity checks...
		if (first < 0)
			{ sim_printf("first address is less than zero: %d \n", first) ; return ( status ) ; }
		if (last < 0)
			{ sim_printf("last address is less than zero: %d \n", last) ; return ( status ) ; }
		if (first > last)
			{ sim_printf("first address is greater than last address: %d > %d \n", first, last) ; return ( status ) ; }
		if (last >= MEMSIZE)
			{ sim_printf("address exceeds memory size: %d > %d \n", last, MEMSIZE) ; return ( status ) ; }

		if (! (fp=fopen(fbuff,"rb")))
			{ sim_printf("could not find or open input file \n" ) ; return ( status ) ; }

		status = SCPE_OK ;

		fseek(fp,0L,SEEK_END) ;
		fsize = ftell(fp) ;
		fseek(fp,0L,SEEK_SET) ;		// (I could use 'rewind()' to remember its history)

		// -------------------------------------------------------

		for ( i = first ; i <= last ; ++i )
			{
			int	c1, c2 ;
			uint16	data ;

			c1 = getc(fp) ;
			c2 = getc(fp) ;
			if ((c1 == EOF) || (c2 == EOF))
				{
				if (fpos != fsize)
					{ sim_printf( "EOF reached at 7%d.  [0x%x] \n", fpos, fpos ) ; }
				break ;
				}
			data = (uint16)(swap)
				? ((c2 & 0xFF) << 8) | (c1 & 0xFF)
				: ((c1 & 0xFF) << 8) | (c2 & 0xFF) ;
			PHYS_WRITE(i, data) ;
			fpos += 2 ;
			}

		// -------------------------------------------------------

		if (fp)
			{ fclose( fp ) ; }
		if (verbose)
			{
			sim_printf( "\nfile : %s \n", (fbuff[0] == '\0') ? "<none>" : fbuff ) ;
			sim_printf( "first: %06o \n", first  ) ;
			sim_printf( "last : %06o \n", i ) ;
			sim_printf( "memsz: %06o \n", (MEMSIZE-1) ) ;
			sim_printf( "swap : %s \n", (swap) ? "enable" : "disable"  ) ;
			sim_printf( "fpos : %d.  [0x%x] \n", fpos, fpos ) ;
			sim_printf( "fsize: %d.  [0x%x] \n\n", fsize, fsize ) ;
			}
		return ( status ) ;
		}

/*
** 			    [ -F <first address>    ]
** 			    [ -L <last  address>    ]
** SAVE MEM[ORY] <filename> [ -S ]
** 			    [ -V ]
**
** Save memory contents to file.
**
**
** 	<address>	octal memory address
**
** 	<number>	decimal number
**
** 	-F		first memory location to save
**
** 	-L		last memory location to save
**
**	-S		swap bytes in each word (little-endian)
**
** 	-V		verbose, display information
**
**
** Defaults:
** 	Allow loading in all of logical memory space.
** 	No byte swapping - big-endian data [no -S option]).
** 	Arguments may be provided in any order in the command string.
**
**
** status:
** 	SCPE_OK		okay
** 	SCPE_ARG	missing argument or argument error
** 	SCPE_FMT	incomplete/corrupted file
**
*/

		/*----------------------------------------------*/
		/*		   cmd_savemem			*/
		/*----------------------------------------------*/

	static t_stat cmd_savemem (int32 flg, CONST char * cptr)
		{
		FILE *		fp ;
		int32		status ;
		char		fbuff[ CBUFSIZE ] ;
		char		gbuff[ CBUFSIZE ] ;

		int32		first ;
		int32		last ;
		int32		verbose ;
		int32		swap ;
		int32		i ;
		int		fpos ;


		if (cptr == NULL)
			{ return ( SCPE_ARG ) ; }
		fbuff[0] = 0 ;
		gbuff[0] = 0 ;
		first    = 0 ;				// default to first physical memory location
		last     = MEMSIZE-1 ;			// default to last  physical memory location
		swap     = 0 ;
		verbose  = 0 ;
		status   = SCPE_ARG ;			// default initial error return value
		fpos	 = 0 ;

		while (*cptr != 0)
			{
			while ((*cptr == ' ') || (*cptr == '\t') || (*cptr == ','))
				{ cptr++ ; }
			if (*cptr == '-')
				{
				switch ( toupper(*(++cptr)) )
					{
				case 'F': cptr++ ; if (cmd_get_int('F',&cptr,gbuff,&first,8,"first") < 0) return ( status ) ;  break ;

				case 'L': cptr++ ; if (cmd_get_int('L',&cptr,gbuff,&last,8,"last ") < 0) return ( status ) ;  break ;

				case 'S': cptr++ ; swap = (! 0) ; break ;

				case 'V': verbose = (! 0) ; cptr++ ;  break ;

				default: sim_printf( "unknown option: -%s \n", cptr ) ;  break ;
					}
				}
			else
				{
				if (fbuff[0] != 0)
					{ sim_printf( "duplicate output files specified: '%s' and '%s' \n", fbuff, cptr ) ; return ( status ) ; }
				else
					{ cptr = get_glyph_nc( cptr, fbuff, 0 ) ; }
				}
			}
		if (fbuff[0] == 0)
			{ sim_printf( "no output file specified \n" ) ; return ( status) ; }

		// perform some sanity checks...
		if (first < 0)
			{ sim_printf("first address is less than zero: %d \n", first) ; return ( status ) ; }
		if (last < 0)
			{ sim_printf("last address is less than zero: %d \n", last) ; return ( status ) ; }
		if (first > last)
			{ sim_printf("first address is greater than last address: %d > %d \n", first, last) ; return ( status ) ; }
		if (last >= MEMSIZE)
			{ sim_printf("address exceeds memory size: %d > %d \n", last, MEMSIZE) ; return ( status ) ; }

		if (! (fp=fopen(fbuff,"wb")))
			{ sim_printf("could not create or open output file \n" ) ; return ( status ) ; }

		status = SCPE_OK ;

		// -------------------------------------------------------

		for ( i = first ; i <= last ; ++i )
			{
			int	c1, c2 ;
			uint16	data ;

			data = PHYS_READ( i ) ;
			if (swap)
				{
				// little endian
				c1 = putc( (data     ) & 0x00FF, fp ) ;
				c2 = putc( (data >> 8) & 0x00FF, fp ) ;
				}
			else
				{
				// big endian
				c1 = putc( (data >> 8) & 0x00FF, fp ) ;
				c2 = putc( (data     ) & 0x00FF, fp ) ;
				}
			if ((c1 == EOF) || (c2 == EOF))
				{
				sim_printf( "error writing to output file: 7%d.  [0x%x] \n", fpos, fpos ) ;
				status = SCPE_FMT ;
				break ;
				}
			fpos += 2 ;
			}
		--i ;	// (compensate for loop counter incrementing)

		// -------------------------------------------------------

		if (fp)
			{ fclose( fp ) ; }

		if (verbose)
			{
			sim_printf( "file : %s \n", (fbuff[0] == '\0') ? "<none>" : fbuff ) ;
			sim_printf( "first: %06o \n", first  ) ;
			sim_printf( "last : %06o \n", i ) ;
			sim_printf( "memsz: %06o \n", (MEMSIZE-1)  ) ;
			sim_printf( "swap : %s \n", (swap) ? "enable" : "disable"  ) ;
			}

		return ( status ) ;
		}

/*
	Load and Save files in DG Absolute Loader format
	------------------------------------------------

	DG's absolute binary loader supports four (4) block types
	optionally separated with NULL characters:

		1) data block			000 < -WC <= 000020 
		2) multiple-data block		020 < -WC <= 077777
		3) error block			WC = 000001
		4) start block			WC > 000001

	
Notes:
	- Each block starts with a word count (WC),
	  an address, and a checksum.
	  Subsequent word content(s) depend upon block type.

	- Start Block indicates end of absolute loader data
	  (rest of file is ignored).

	- 16-bit [signed] Word Count (WC) indicates block type:

		  1	Start block
		> 1	Error block
		< 0	Data block or Multiple data block

	- Data blocks typically have 16 words per block.
	- Multiple blocks may specify 16 - 32767 words
	  (negative WC value).
	- Starting character of each new block must be non-zero!
	  (Multiple block start byte were sometimes zero in old
	   DG and some 3rd-party code, giving amusing "results".)
	  (SAVEABS tests for and correctly handle this situation.)

   Loader format consists of blocks, optionally preceded, separated, and
   followed by zeroes.  Each block consists of:

        lo_count
        hi_count
        lo_origin
        hi_origin
        lo_checksum
        hi_checksum
        lo_data byte    ---
        hi_data byte     |
        :                > -count words
        lo_data byte     |
        hi_data byte    ---

   If the word count is [  0,-20], then the block is normal data.
   If the word count is [-21, -n], then the block is repeated data.
   If the word count is  1, the block is the start address.
   If the word count is >1, the block is an error block.

Notes:
    'start' block terminates loading.
    'start' block starting address 1B0 = do not auto-start, 0B0 = auto-start.
    'start' block starting address is saved in 'save_PC' so a "continue"
      should start the program.

    specify -i switch ignores checksum errors


internal state machine:

    0,1 get byte count (low and high), ignore leader bytes (<000>)
    2,3 get origin
    4,5 get checksum
    6,7 process data block
    8   process 'ignore' (error) block
    9,10 process multiple data block
    11   test block checksums

Reference: DG manual 093-000003-06, Binary Loader, 1969-1973

Specify -i switch to ignore checksum errors.
Note: sim_switches contains switches(!)
Return value:

	Status
	Code		Description
	---------	---------------
	SCPE_OK		successful load
	SCPE_ARG	load command argument specified (not supported)
	SCPE_NXM	repeat block count beyond max memory
	SCPE_CSUM	checksum error
	SCPE_FMT	incomplete/corrupted tape image

What about loading into 64KW memmory?


To do:
	- optional start/nostart (NOSTART)
	- optional display error blocks (ERRORBLOCKS)
	- output info to file?

Reference documents:
	093-000003-06 Binary Loader User's Manual
	093-000001-00 Binary Format Punch User's Manual
 */

/*
**				[ -F <first address>    ]
**				[ -L <last  address>    ]
** LOAD ABS[OLUTE] <filename>	[ -I ]
**				[ -M ]
**				[ -N ]
**				[ -V ]
**
** Load DG absolute binary file.
**
**
**	<address>	octal memory address
**
**	<number>	decimal number
**
**	-F		first memory location to save
**
**	-L		last memory location to save
**
**	-I		ignore checksum errors
**
**	-M		display memory load map
**
**	-N		do not auto-start
**
**	-R		terminate ignore [we us for "title"] blocks with 0177
**			rather than 0377.  May be required by some DG disk-
**			based software or 3rd-party software.
**
**	-V		verbose, display information
**
**
** Defaults:
**	Allow loadin in all of logical memory space.
**	No starting address.
**	No title/error block.
**	Arguments may be provided in any order in the command string.
**
**
** To do:
**	format error code
**	test for non-null chars after start?
**	phase error warning?
**	do Keronix/DCC et al support 64KW address? If so, how?
**	use 'sim_printf()' rather than 'printf()' [why?]
**	update return codes to better match activity
**
**
** status:
**	SCPE_OK		okay
**	SCPE_NXM	repeat block count beyond max memory
**	SCPE_CSUM	checksum error
**	SCPE_FMT	incomplete/corrupted tape image
**
*/

		/*----------------------------------------------*/
		/*		    cmd_loadabs			*/
		/*----------------------------------------------*/

	static t_stat cmd_loadabs (int32 flag, CONST char * cptr)
		{
		FILE *	fp ;
		int32	data, checksum, count, state, i;
		int32	origin;
		int	pos ;
		int	block_start ;
		int	done ;
		int32	status ;

		int32		ignore ;
		int32		first ;
		int32		last ;
		int32		ibeob ;
		int32		start ;
		int32		verbose ;
		char		fbuff[ CBUFSIZE ] ;
		char		gbuff[ CBUFSIZE ] ;
		int32		mem_map[ 1024 ] ;
		int32		show_map ;
		int32		datablocks ;
		int32		multiblocks ;
		int32		errblocks ;
		int32		startblocks ;
		int32		highest ;
		int32		lowest ;

		// add checksum error or overrun recovery option?
	//###	if ((*cptr != 0) || (fileref == NULL))
	//###		{ return ( SCPE_ARG ) ; }
		state	= 0;
		done	= 0 ;
		block_start = -1 ;

		fbuff[0] = 0 ;
		gbuff[0] = 0 ;
		first    = 0 ;				// default to first physical memory location
		last     = MEMSIZE-1 ;			// default to last  physical memory location
		start    = -1 ;				// default to no starting address
		verbose  = 0 ;
		ibeob    = 0377 ;			// default ignore-block termination character
		status   = SCPE_ARG ;			// default initial error return value
		show_map = 0 ;
		datablocks  = 0 ;
		multiblocks = 0 ;
		errblocks   = 0 ;
		startblocks = 0 ;
		lowest   = MEMSIZE-1 ;
		highest  = 0 ;

		for ( i = 0 ; i < 1024 ; ++i )
			{ mem_map[i] = 0 ; }

		while (*cptr != 0)
			{
			while ((*cptr == ' ') || (*cptr == '\t') || (*cptr == ','))
				{ cptr++ ; }
			if (*cptr == '-')
				{
				switch ( toupper(*(++cptr)) )
					{
				case 'I':	ignore = (! 0) ; cptr++ ;  break ;

				case 'F':	cptr++ ; if (cmd_get_int('F',&cptr,gbuff,&first,8,"first") < 0) return ( status ) ;  break ;

				case 'L':	cptr++ ; if (cmd_get_int('L',&cptr,gbuff,&last,8,"last ") < 0) return ( status ) ;  break ;

				case 'M':	show_map = (! 0) ; cptr++ ;  break ;

				case 'R':	ibeob = 0177 ; cptr++ ;  break ;

				case 'S':	cptr++ ; if (cmd_get_int('S',&cptr,gbuff,&start,8,"start") < 0) return ( status ) ; break ;

				case 'V':	verbose = (! 0) ; cptr++ ;  break ;

				default:	sim_printf( "unknown option: -%s \n", cptr ) ;  break ;
					}
				}
			else
				{
				if (fbuff[0] != 0)
					{ sim_printf( "duplicate input files specified: '%s' and '%s' \n", fbuff, cptr ) ; return ( status ) ; }
				else
					{ cptr = get_glyph_nc( cptr, fbuff, 0 ) ; }
				}
			}
		if (fbuff[0] == 0)
			{ sim_printf( "no input file specified \n" ) ; return ( status) ; }

		// perform some sanity checks...
		if (first < 0)
			{ sim_printf("first address is less than zero: %d \n", first) ; return ( status ) ; }
		if (last < 0)
			{ sim_printf("last address is less than zero: %d \n", last) ; return ( status ) ; }
		if (first > last)
			{ sim_printf("first address is greater than last address: %d > %d \n", first, last) ; return ( status ) ; }
		if (last > MEMSIZE)
			{ sim_printf("address exceeds memory size: %d > %d \n", last, MEMSIZE) ; return ( status ) ; }

		if (! (fp=fopen(fbuff,"rb")))
			{ sim_printf("could not find or open input file \n" ) ; return ( status ) ; }

		// -------------------------------------------------------

		for ( pos = 0 ; (! done) && ((i=getc(fp)) != EOF) ; ++pos )
			{
			i &= 0x00FF ; 					/* (insure no sign extension) */
			switch (state)
				{
			case 0:						/* leader */
				count = i ;
				if (count != 0)
					{
					state = 1 ;
					block_start = pos ;
					}
				break ;

			case 1:						/* high count */
				checksum  = count = ((i << 8) | count) & 0xFFFF ;
				state = 2 ;
				break ;

			case 2:						/* low origin */
				origin = i;
				state  = 3;
				break ;

			case 3:						/* high origin */
				origin = ((i << 8) | origin) & 0xFFFF ;
				checksum = (checksum + origin) & 0xFFFF ;
				state = 4;
				break;

			case 4:						/* low checksum */
				checksum = (checksum + i) & 0xFFFF ;
				state = 5 ;
				break ;

			case 5:						/* high checksum */
				checksum = (checksum + (i << 8)) & 0xFFFF;
				if (count == 1)
					{
					/*  'start' block  */
					/*  do any auto-start check or inhibit check  */

					++startblocks ;
					saved_PC = (origin & 077777) ;	/*  0B0 = auto-start program    */
									/*  1B0 = do not auto start */
					state	 = 0 ;			/*  indicate okay state */
					done 	 = (! 0) ;		/*  we're done! */
					if (! (origin & 0x8000) )
						{
						start = saved_PC ;	// say we have a starting address
						sim_printf( "auto-start address specified: %05o \n", (origin & 0x7FFF) ) ;
						}
					break ;
					}
				if (((count & 0x8000) == 0) && (count > 1))
					{
					/*  'ignore' block  */
					++errblocks ;
					state = 8 ;
					break ;
					}
				count = (-count) & 0xFFFF ;
				if (count <= 020)
					{
					++datablocks ;
					state	= 6 ;
					}
				else
					{
					++multiblocks ;
					state	= 9 ;
					}
			//	state = (count <= 020)
			//			? 6
			//			: 9 ;
				break ;

			case 6:						/* low data  */
				data  = i ;
				state = 7 ;
				break ;

			case 7:						/* high data */
				data = (i << 8) | data ;
				checksum = (checksum + data) & 0xFFFF ;

				if (origin > MEMSIZE)
					{ return ( SCPE_NXM ) ; }
				PHYS_WRITE( origin, data) ;

				mem_map[ (origin / 32) ] |= (0x80000000 >> (origin % 32)) ;
				if (origin > highest)
					{ highest = origin ; }
				if (origin < lowest)
					{ lowest  = origin ; }

				origin	= origin + 1 ;
				count	= count - 1 ;
				state	= 6 ;
				if (count == 0)
					{
					if (checksum != 0)
						{
						sim_printf( "checksum error: block start at %d [0x%x] \n", block_start, block_start ) ;
						sim_printf( "calculated: 0%o [0x%4x]\n", checksum, checksum ) ;
						if (! ignore)
							{ return ( SCPE_CSUM ) ; }
						}
					state = 0 ;
					}
				break ;

			case 8:						/* error (ignore) block */
				if (i == ibeob)
					{ state = 0; }
				break ;


				//### handle multiple-data block properly - get
				//### data word then write data word into memory...

			case 9:						/* */
				data  = i ;
				state = 10 ;
				break ;

			case 10:					/* */
				data = (i << 8) | data ;
				checksum = (checksum + data) & 0xFFFF ;
				if (checksum != 0)
					{
					sim_printf( "checksum error: block start at %d [0x%x] \n", block_start, block_start ) ;
					sim_printf( "calculated: 0%o [0x%4x]\n", checksum, checksum ) ;
					if (! ignore)
						{ return ( SCPE_CSUM ) ; }
					break ;		// WARNING: do NOT load the block!
					}
			
				for ( /* count is 1 more than # of words */ ; count > 1 ; count--)
					{
					if (origin >  MEMSIZE)
						{ return ( SCPE_NXM ) ; }
					PHYS_WRITE( origin, data) ;

					mem_map[ (origin / 32) ] |= (0x80000000 >> (origin % 32)) ;
					if (origin > highest)
						{ highest = origin ; }
					if (origin < lowest)
						{ lowest  = origin ; }

					origin = origin + 1 ;
					}
				state = 0 ;
				break ;
				}	/* end switch */
			}	/* end of for */

		// -------------------------------------------------------

		/* Ok to find end of tape between blocks or in error state */

		status = ((state == 0) || (state == 8))
				? SCPE_OK
				: SCPE_FMT ;
		if (verbose)
			{
			sim_printf( "file  : %s \n", (fbuff[0] == '\0') ? "<none>" : fbuff ) ;
			sim_printf( "lowest  address :  %06o \nhighest address :  %06o \n", lowest, highest ) ;
			sim_printf( "starting address: " ) ;
			if (start != -1)
				{ sim_printf( "%06o \n", start ) ; }
			else
				{ sim_printf( "<not defined> (PC set to %5o) \n", saved_PC ) ; }


			sim_printf( "\nfirst : %06o \n", first  ) ;
			sim_printf( "last  : %06o \n", last  ) ;

			sim_printf( "\ndata  blocks: %6d \nmulti blocks: %6d \nerror blocks: %6d \nstart blocks: %6d \n",
					datablocks, multiblocks, errblocks, startblocks ) ;
			}
		if (show_map)
			{
			int		last ;
			int		address ;
			int		data ;

			last = 0 ;
			sim_printf( "\n " ) ;
			for ( address = 0 ; address < 1024 ; address += 8 )
				{
				data = 0 ;
				if ( 1 /* show_map > 1 */ )
				  if ((address > 0) && (address < (1024-8)))
				    for ( data = 0 ; data < 8 ; ++data )
				      if (mem_map[(address+data)] != mem_map[(address-8+data)])
					break ;
				if (data >= 8)
					{
					/*  don't print duplicate stuff  */
					}
				else
					{
					if (last > 0)
					    if ((last + 8) != address)
						{
						sim_printf( "\n    ..... " ) ;
						}
					sim_printf( "\n    %05o  ", (address * 32) ) ;
					for ( data = 0 ; data < 8 ; ++data )
						{
						sim_printf( "%08x ", mem_map[ (address + data) ] ) ;
						}
					last = address ;
					}
				}
			sim_printf( "\n\n" ) ;
			}
		return ( status ) ;
		}

/*
**			[ -F <first address>	]
**			[ -L <last  address>	]
**			[ -S <starting address>	]
** SAVEABS <filename>	[ -T <title_name>       ]
**			[ -I <number>		]
**			[ -N			]
**			[ -P <number>		]
**			[ -R			]
**			[ -V			]
**
** Save contents of memory area specified in DG absolute
** binary file format.
** Command arguments may be placed anywhere on the command line.
**
**
**	<address>	octal memory address
**
**	<number>	decimal number
**
**	-F		first memory location to save
**
**	-L		last memory location to save
**
**	-N		disable creating optimized "multiple data" blocks since
**			some DG and 3rd party software may not handle all
**			multi-data block permutations (i.e. mod 00400 values).
**
**	-P		<number> of NULLs punched for leader/trailer.
**
**	-R		terminate ignore [we us for "title"] blocks with 0177
**			rather than 0377.  May be required by some DG disk-
**			based software or 3rd-party software.
**
**	-S		auto-start address
**
**	-T <title_name>	optionally single- or double- quoted string for ignore/title block
**
**	-V		verbose, display information
**
**
** Defaults:
**	Save all of logical memory space.
**	No starting address.
**	No title/error block.
**	32 NULL (<000>) characters for leader/trailer.
**	4 NULL (<000>) characters for inter-block separator.
**
**
** To do:
**	multiple first/last save areas?
**	update return codes to better match activity
**
**
** status:
**	SCPE_OK		okay
**	SCPE_NXM	repeat block count beyond max memory
**	SCPE_FMT	incomplete/corrupted tape image
**
*/

		/*----------------------------------------------*/
		/*		   cmd_saveabs			*/
		/*----------------------------------------------*/

	static t_stat cmd_saveabs (int32 flg, CONST char * cptr)
		{
		FILE *		fp ;
		int32		first ;
		int32		last ;
		int32		start ;
		char *		titlep ;
		char		gbuff[ CBUFSIZE ] ;
		char		fbuff[ CBUFSIZE ] ;
		char		tbuff[ CBUFSIZE ] ;
		t_stat		r ;
		int		a, b ;
		int32		address ;
		int32		checksum ;
		int32		count ;
		int32		wc ;
		int32		multi ;
		int32		verbose ;
		int32		ibeob ;
		int32		interblk ;
		int32		leader ;
		int32		status ;

		first    =  0 ;				// default to first physical memory location
		last     =  MEMSIZE-1 ;			// default to last  physical memory location
		start    = -1 ;				// default to no starting address
		titlep   = NULL ;			// and no "error/ignore" block (we use as a "title block")
		fbuff[0] = 0 ;
		tbuff[0] = 0 ;
		gbuff[0] = 0 ;
		multi    = (! 0) ;			// default multi-block data blocks are supported
		verbose  = 0 ;
		ibeob    = 0377 ;			// default ignore-block termination character
		interblk = 4 ;				// default NULL count between blocks
		leader   = 32 ;				// default leader/trailer NULL characters
		status   = SCPE_ARG ;			// default initial error return value

		while (*cptr != 0)
			{
			while ((*cptr == ' ') || (*cptr == '\t') || (*cptr == ','))
				{ cptr++ ; }
			if (*cptr == '-')
				{
				switch ( toupper(*(++cptr)) )
					{
				case 'V':	verbose = (! 0) ; cptr++ ;	break ;

				case 'N':	multi = 0 ; cptr++ ;		break ;

				case 'R':	ibeob = 0177 ; cptr++ ;		break ;

				case 'I':	cptr++ ; if (cmd_get_int('I',&cptr,gbuff,&interblk,10,"inter-block") < 0) return ( status ) ; break ;

				case 'P':	cptr++ ; if (cmd_get_int('P',&cptr,gbuff,&leader,10,"leader") < 0) return ( status ) ; break ;

				case 'F':	cptr++ ; if (cmd_get_int('F',&cptr,gbuff,&first,8,"first") < 0) return ( status ) ; break ;

				case 'L':	cptr++ ; if (cmd_get_int('L',&cptr,gbuff,&last,8,"last ") < 0) return ( status ) ; break ;

				case 'S':	cptr++ ; if (cmd_get_int('S',&cptr,gbuff,&start,8,"start") < 0) return ( status ) ; break ;

				case 'T':	cptr++ ; cptr = get_glyph_quoted( cptr, gbuff, 0 ) ;
						if (gbuff[0] == 0)
							{ sim_printf("No -T argument \n" ) ; return ( status ) ; }
						sim_printf( "title: %s \n", gbuff ) ;
						titlep = gbuff ;
						break ;

				default:	sim_printf( "unknown option: -%s \n", cptr ) ; break ;
					}
				}
			else
				{
				if (fbuff[0] != 0)
					{ sim_printf( "duplicate output files specified: '%s' and '%s' \n", fbuff, cptr ) ; return ( status ) ; }
				else
					{ cptr = get_glyph_nc( cptr, fbuff, 0 ) ; }
				}
			}
		if (fbuff[0] == 0)
			{ sim_printf( "no output file specified \n" ) ; return ( status) ; }
		// perform some sanity checks...
		if (first < 0)
			{ sim_printf("first address is less than zero: %d \n", first) ; return ( status ) ; }
		if (last < 0)
			{ sim_printf("last address is less than zero: %d \n", last) ; return ( status ) ; }
		if (first > last)
			{ sim_printf("first address is greater than last address: %d > %d \n", first, last) ; return ( status ) ; }
		if (last > MEMSIZE)
			{ sim_printf("address exceeds memory size: %d > %d \n", last, MEMSIZE) ; return ( status ) ; }

		if (verbose)
			{
			sim_printf( "first : %06o \n", first ) ;
			sim_printf( "last  : %06o \n", last  ) ;
			if (start != -1)
				{ sim_printf( "start : %06o \n", start ) ; }
			else
				{ sim_printf( "start : <not defined> \n" ) ; }
			if (titlep == NULL)
				{ sim_printf( "title : <not defined> \n" ) ; }
			else
				{ sim_printf( "title : '%s' \n", titlep) ; }
			sim_printf( "multi : %s \n", (multi) ? "enabled" : "disabled" ) ;
			sim_printf( "file  : %s \n", (fbuff[0] == '\0') ? "<none>" : fbuff ) ;
			}

		if (! (fp=fopen(fbuff,"wb")))
			{ sim_printf("could not create or open output file \n" ) ; return ( status ) ; }

		// -------------------------------------------------------

		/*  write leader... */
		for ( count = 0 ; count < leader ; ++count )
			{  fputc(0,fp) ; }

		/*  write our secret title (if one specified)... */
		if (titlep)
			{
			put_word( fp, 2 /* use a value > 1 */ ) ;
			for ( ; *titlep != 0 ; ++titlep )
				{ if ((*titlep != '"') && (*titlep != '\'')) fputc(*titlep,fp) ; }
			fputc( ibeob, fp ) ;
			for ( a = 0 ; a < 2 ; ++a )
				{ put_word( fp, 0 ) ; }
			}

		/* write all data blocks... */
		for ( address = first ; address <= last ; address = address + count )
			{
			int32	ident ;			// (for our convenience)

			count = last - address + 1 ;

			// <check for possible multiple data block here>
			ident = checksum = PHYS_READ( address ) & 0xFFFF ;	// get first word
			for ( a = 1 ; a < count ; ++a )				// see how many duplicates exist
			    if ((PHYS_READ(address+a) & 0xFFFF) != checksum)
				{ break ; }

			// a = # of same words as our initial word...
		moxy:	if ((a >= 020) && (a < 077777) && (multi))
				{ count = a + 1 ; }
			else if (count > 16)
				{ count = 16 ; }
			wc = (-count) & 0xFFFF ;
			if ((wc & 0x00FF) == 0)
				{
				// insure every block starts with a non-zero byte
				// so blocks are not treated as leading null byte(s)...
				//
				// (related fun comment from DG CLI MKSAVE code area:
				//
				//  ; RST- IF THE WORD COUNT RETURNED IS A MULTIPLE OF 400
				//  ; RST- (OCTAL), THE LOADER IGNORES THE NULL BYTE, CAUSING
				//  ; RST- THE REST OF THE DATA TO BE INTERPRETED WITH AN
				//  ; RST- OFFSET OF ONE BYTE. (HILARIOUS RESULT - REF. STR
				//  ; RST- 1365.)

				if (a     > 0) 	{ a-- ; }
				if (count > 1)	{ count-- ; goto moxy ; }	// try next lower word count
				sim_printf( "checksum calculation error \n" ) ;
				return ( SCPE_FMT ) ;
				}

			/*  wc = -(word count  ) for data blocks,
			**       -(word count+1) for multiple data blocks
			** count = actual # words to transfer
			*/

			// write data block's word count
			a = put_word( fp, wc ) ;

			// write data block's starting memory address
			b = put_word( fp, address ) ;
			if ((a < 0) || (b < 0))
				{ sim_printf( "error writing data block \n" ) ; return ( status ) ; }

			checksum = (wc + address) & 0xFFFF ;
			if (count > 16)
				{
				// multiple data block
				checksum = (checksum + ident) & 0xFFFF ;
				checksum = (-checksum) & 0xFFFF ;
				put_word( fp, checksum ) ;
				put_word( fp, ident ) ;
				count-- ;		// adjust for correct amount (address uses count below)
				}
			else
				{
				// standard data block
				// calculate block's checksum, negate it and write it
				for ( a = 0 ; a < count ; ++a )
					{ checksum = (checksum + PHYS_READ(address+a)) & 0xFFFF ; }
				checksum = (-checksum) & 0xFFFF ;
				put_word( fp, checksum ) ;
	
				// write all data block's word data values
				for ( a = 0 ; a < count ; ++a )
					{ put_word( fp, PHYS_READ(address+a) ) ; }
				}
			// write inter-block NULL bytes
			for ( a = 0 ; a < interblk ; ++a )
				{ fputc(0,fp) ; }
			}

		// -------------------------------------------------------

		// end of writing data blocks, now create
		// the "start block"
		//
		// write starting address
		// 1B0 =    program auto-starting address
		// 0B0 = no program auto-starting address

		a = put_word( fp, 1 ) ;
		start  = (start >= 0) ? start : 0x8000 ;
		start &= 0x0FFFF ;

		/* write data block starting address */
		b = put_word( fp, start ) ;

		/* write block checksum */
		checksum = -( 1 + start ) ;
		b = put_word( fp, checksum ) ;

		/*  write trailer... */
		for ( count = 0 ; count < leader ; ++count )
			{ fputc(0,fp) ; }

		if ((feof(fp)) || (ferror(fp)))
			{ sim_printf( "error writing output file \n" ) ; return ( status ) ; }
		fclose( fp ) ;
		return ( SCPE_OK ) ;
		}

		/*----------------------------------------------*/
		/*		     cmd_show			*/
		/*----------------------------------------------*/

	static t_stat cmd_show (int32 flg, CONST char * cptr)
		{
		char		gbuf[ CBUFSIZE ] ;
		int32		i ;

		GET_SWITCHES (cptr) ;
		for ( i = 'A' ; i <= 'Z' ; i++ )
		    if (sim_switches & SWMASK ((char)i))
			sim_printf( "switch: %c \n", i ) ;
		while (*cptr != 0)
			{
			while ((*cptr == ' ') || (*cptr == '\t') || (*cptr == ','))
				{ cptr++ ; }
			if (*cptr == '-')
				{
				}
			else
				{
				}
			cptr = get_glyph (cptr, gbuf, 0);	/* get glyph */
			sim_printf( "'%s' \n",cptr ) ;
			}
	//###	sim_printf( "Not yet supported, but remaining command line is: '%s' \n", cptr ) ;
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		    cmd_load			*/
		/*----------------------------------------------*/

extern	t_stat load_cmd (int32 flag, CONST char * cptr) ;	/* SimH LOAD command handler */

	static t_stat cmd_load (int32 flag, CONST char * cptr)
		{
		char		gbuff[ CBUFSIZE ] ;
		int32		status ;
		char *		fcptr ;

		status   = SCPE_OK ;
		gbuff[0] = 0 ;
		fcptr    = cptr ;

		cptr = get_glyph_quoted( cptr, gbuff, 0 ) ;
		if ((stricmp(gbuff,"ABS") == 0) || (stricmp(gbuff,"ABSOLUTE") == 0))
			{ return ( cmd_loadabs(flag,cptr) ) ; }
		if ((stricmp(gbuff,"MEM") == 0) || (stricmp(gbuff,"MEMORY") == 0))
			{ return ( cmd_loadmem(flag,cptr) ) ; }

		// no function specified - call SimH default LOAD command

		return ( load_cmd(flag,fcptr) ) ;
		}


		/*----------------------------------------------*/
		/*		    cmd_save			*/
		/*----------------------------------------------*/

extern	t_stat save_cmd (int32 flag, CONST char * cptr) ;	/* SimH SAVE command handler */

	static t_stat cmd_save (int32 flag, CONST char * cptr)
		{
		char		gbuff[ CBUFSIZE ] ;
		int32		status ;
		char *		fcptr ;

		status   = SCPE_OK ;
		gbuff[0] = 0 ;
		fcptr    = cptr ;
		cptr = get_glyph_quoted( cptr, gbuff, 0 ) ;

		if ((stricmp(gbuff,"ABS") == 0) || (stricmp(gbuff,"ABSOLUTE") == 0))
			{ return ( cmd_saveabs(flag,cptr) ) ; }
		if ((stricmp(gbuff,"MEM") == 0) || (stricmp(gbuff,"MEMORY") == 0))
			{ return ( cmd_savemem(flag,cptr) ) ; }

		// no function specified - call SimH default SAVE command

		return ( save_cmd(flag,fcptr) ) ;
		}

/*
	New memory load/save interface

	LOAD
		load MEM[ory]
		load ABS[olute]
		load <old way>

	SAVE
		save MEM[ory]
		save ABS[olute]
		save <old way>

Warning:	calling native command (i.e. LOAD or SAVE) must
		match the SimH SCP command table flag argument too!

*/

static CTAB our_cmd_table[] =
	{
	// command      handler      argument        help group         base    help message routine
 
//###	{ "SHOW"   ,	&cmd_show   ,	0,	0,	NULL,	NULL },

	{ "LOAD",	&cmd_load /* &cmd_loadabs */,	0 /* must match SCP LOAD argument */, 0, NULL, NULL },
	{ "SAVE",	&cmd_save /* &cmd_saveabs */,	0 /* must match SCP SAVE argument */, 0, NULL, NULL },
	{ NULL     ,	 NULL    ,	0,	0,	NULL,	NULL }
	} ;



	/*==============================================================*/
	/*			      sim_load				*/
	/*==============================================================*/

t_stat sim_load (FILE * fileref, CONST char * cptr, CONST char * fname, int32 flag)
	{
	int		i ;
	char		gbuff[ CBUFSIZE ] ;

	/* "Standard" SimH LOAD command interface to reNOVAte routines
	**
	** "Translate" from default SimH LOAD command to our expanded load
	** functions.
	**
	** SimH command line:
	**
	** 	Official SimH LOAD command format:
	**
	**		LOAD <filename>
	**
	**	Secret command formats supported:
	**
	*	    load memory file
	**
	**		LOAD {-R | -M} <filename> [-S] [-V] [-F <number>] [-L <number>]
	**
	**	    load absolute binary file
	**
	**		LOAD [-A] <filename> [-I] [-M] [-N] [-S] [-V] [-F <number>] [-L <number>]
	**			(LOADABS -R option can't be use due to conflict)
	**
	**	-M		LOAD memory file, starting at location   0
	**	-R		LOAD memory file, starting at location 016 (RDOS file)
	**	-A or nothing	LOAD absolute binary file (old SimH default)
	*/

        //### what about setting PC to mem[ UST+USTSA ] for LOAD -R file?

	if (fileref == NULL)
		{ return ( SCPE_OPENERR ) ; }
	if ((cptr == NULL) || (fname == NULL) || (flag != 0))
		{ return ( SCPE_OPENERR ) ; }

	gbuff[0] = 0 ;
	i	 = 0 ;

	if ( (sim_switches & SWMASK('A')) && (sim_switches & ((SWMASK('M')) | (SWMASK('R')))))
		{ return ( SCPE_ARG ) ; }
	if ((sim_switches & (SWMASK('M'))) && (sim_switches & (SWMASK('R'))))
		{ return ( SCPE_ARG ) ; }

	if ((strlen(cptr) + strlen(fname) + 18) > sizeof(gbuff))  // possibly "-V ", "-I ", "-S ", "-F 016 " option space
		{ return ( SCPE_ARG ) ; }

	strcpy(gbuff,fname) ;
	strcat(gbuff," ") ;
	strcat(gbuff,cptr) ;
	if (sim_switches & SWMASK('V'))
		{ strcat(gbuff," -V") ; }

	// ignore 'fileref', it will be closed by calling routine (I hope),
	// use 'flag' of 0.

	if (sim_switches & (SWMASK('M') | SWMASK('R')))
		{
		// load memory - options include -S, -V, we add '-F 016' for -R
		if (sim_switches & SWMASK('R'))
			{ strcat(gbuff," -F 016") ; }
		if (sim_switches & SWMASK('S'))
			{ strcat(gbuff," -S") ; }
		return ( cmd_loadmem(0,gbuff) ) ;
		}
	// load absolute - options include -I, -N, -V

	if (sim_switches & SWMASK('I'))
		{ strcat(gbuff," -I") ; }
//#	if (sim_switches & SWMASK('N'))
//#		{ strcat(gbuff," -I") ; }
	return ( cmd_loadabs(0,gbuff) ) ;
	}


	/*==============================================================*/
	/*			      nova_init				*/
	/*==============================================================*/

void nova_init( void )
	{
	// sim_vm_release		= hp_vm_release ;
	// sim_vm_release_message	= hp_vm_release_message ;
	// sim_vm_cmd			= aux_cmds ;		/* set up the auxiliary command table */
	// sim_vm_fprint_stopped	= &fprint_stopped ;	/* set up the simulation-stop printer */
	// sim_vm_fprint_addr		= &fprint_addr ;	/* set up the address printer */
	// sim_vm_parse_addr		= &parse_addr ;		/* set up the address parser */
	// 
	// sim_brk_types		= BP_SUPPORTED ;	/* register the supported breakpoint types */
	// sim_brk_dflt			= BP_EXEC ;		/* the default breakpoint type is "execution" */

	sim_vm_cmd	= our_cmd_table ;			/* set up our command table */
	}


	//----------------------------------------------------------------


static	int	eclipse_mode	= 0 ;

#define	TABLE_END	-1
#define	ECLIPSE_INST	-2
#define	NOVA_INST	-3
#define	ALL_INST	-4


#define	ECLIPSE_START	"+E"
#define	ECLIPSE_STOP	"-E"

/* Symbol tables */

#define I_V_FL          18                              /* flag bits */
#define I_M_FL          037                             /* flag width */
#define I_V_NPN         000                             /* no operands */
#define I_V_R           001                             /* reg */
#define I_V_D           002                             /* device */
#define I_V_RD          003                             /* reg,device */
#define I_V_M           004                             /* mem addr */
#define I_V_RM          005                             /* reg,mem addr */
#define I_V_RR          006                             /* operate */
#define I_V_BY          007                             /* Nova byte pointer */
#define I_V_2AC         010                             /* reg,reg */
#define I_V_RSI         011                             /* reg,short imm */
#define I_V_LI          012                             /* long imm */
#define I_V_RLI         013                             /* reg,long imm */
#define I_V_LM          014                             /* long mem addr */
#define I_V_RLM         015                             /* reg,long mem addr */
#define I_V_FRM         016                             /* flt reg,long mem addr */
#define I_V_FST         017                             /* flt long mem, status */
#define I_V_XP          020                             /* XOP */

#define I_NPN           (I_V_NPN << I_V_FL)
#define I_R             (I_V_R   << I_V_FL)
#define I_D             (I_V_D   << I_V_FL)
#define I_RD            (I_V_RD  << I_V_FL)
#define I_M             (I_V_M   << I_V_FL)
#define I_RM            (I_V_RM  << I_V_FL)
#define I_RR            (I_V_RR  << I_V_FL)
#define I_BY            (I_V_BY  << I_V_FL)
#define I_2AC           (I_V_2AC << I_V_FL)
#define I_RSI           (I_V_RSI << I_V_FL)
#define I_LI            (I_V_LI  << I_V_FL)
#define I_RLI           (I_V_RLI << I_V_FL)
#define I_LM            (I_V_LM  << I_V_FL)
#define I_RLM           (I_V_RLM << I_V_FL)
#define I_FRM           (I_V_FRM << I_V_FL)
#define I_FST           (I_V_FST << I_V_FL)
#define I_XP            (I_V_XP  << I_V_FL)

static const int32 masks[] = {
 0177777, 0163777, 0177700, 0163700,
 0174000, 0160000, 0103770, 0163477,
 0103777, 0103777, 0177777, 0163777,
 0176377, 0162377, 0103777, 0163777,
 0100077
 };


static const char * opcode[] = {
 "JMP", "JSR", "ISZ", "DSZ",
 "LDA", "STA",

ECLIPSE_START,

 "ADI", "SBI", "DAD", "DSB",
 "IOR", "XOR", "ANC", "XCH",
 "SGT", "SGE", "LSH", "DLSH",
 "HXL", "HXR", "DHXL", "DHXR",
 "BTO", "BTZ", "SBZ", "SZBO",
 "LOB", "LRB", "COB", "LDB",
 "STB", "PSH", "POP",
 "LMP", "SYC",
 "PSHR", "POPB", "BAM", "POPJ",
         "RTN", "BLM", "DIVX",
 "MUL", "MULS", "DIV", "DIVS",
 "SAVE", "RSTR",
 "XOP",
 "FAS", "FAD", "FSS", "FSD",
 "FMS", "FMD", "FDS", "FDD",
 "FAMS", "FAMD", "FSMS", "FSMD",
 "FMMS", "FMMD", "FDMS", "FDMD",
 "FLDS", "FLDD", "FSTS", "FSTD",
 "FLAS", "FLMD", "FFAS", "FFMD",
 "FNOM", "FRH", "FAB", "FNEG",
 "FSCAL", "FEXP", "FINT", "FHLV",
 "FNS", "FSA", "FSEQ", "FSNE",
 "FSLT", "FSGE", "FSLE", "FSGT",
 "FSNM", "FSND", "FSNU", "FSNUD",
 "FSNO", "FSNOD", "FSNUO", "FSNER",
 "FSST", "FLST",
 "FTE", "FTD", "FCLE",
 "FPSH", "FPOP",
 "FCMP", "FMOV",
 "CMV", "CMP", "CTR", "CMT",
 "EJMP", "EJSR", "EISZ", "EDSZ",
         "ELDA", "ESTA", "ELEF",
 "ELDB", "ESTB", "DSPA",
 "PSHJ", "CLM", "SNB",
 "MSP", "XCT", "HLV",
 "IORI", "XORI", "ANDI", "ADDI",

ECLIPSE_STOP,

 "COM", "COMZ", "COMO", "COMC",
 "COML", "COMZL", "COMOL", "COMCL",
 "COMR", "COMZR", "COMOR", "COMCR",
 "COMS", "COMZS", "COMOS", "COMCS",
 "COM#", "COMZ#", "COMO#", "COMC#",
 "COML#", "COMZL#", "COMOL#", "COMCL#",
 "COMR#", "COMZR#", "COMOR#", "COMCR#",
 "COMS#", "COMZS#", "COMOS#", "COMCS#",
 "NEG", "NEGZ", "NEGO", "NEGC",
 "NEGL", "NEGZL", "NEGOL", "NEGCL",
 "NEGR", "NEGZR", "NEGOR", "NEGCR",
 "NEGS", "NEGZS", "NEGOS", "NEGCS",
 "NEG#", "NEGZ#", "NEGO#", "NEGC#",
 "NEGL#", "NEGZL#", "NEGOL#", "NEGCL#",
 "NEGR#", "NEGZR#", "NEGOR#", "NEGCR#",
 "NEGS#", "NEGZS#", "NEGOS#", "NEGCS#",
 "MOV", "MOVZ", "MOVO", "MOVC",
 "MOVL", "MOVZL", "MOVOL", "MOVCL",
 "MOVR", "MOVZR", "MOVOR", "MOVCR",
 "MOVS", "MOVZS", "MOVOS", "MOVCS",
 "MOV#", "MOVZ#", "MOVO#", "MOVC#",
 "MOVL#", "MOVZL#", "MOVOL#", "MOVCL#",
 "MOVR#", "MOVZR#", "MOVOR#", "MOVCR#",
 "MOVS#", "MOVZS#", "MOVOS#", "MOVCS#",
 "INC", "INCZ", "INCO", "INCC",
 "INCL", "INCZL", "INCOL", "INCCL",
 "INCR", "INCZR", "INCOR", "INCCR",
 "INCS", "INCZS", "INCOS", "INCCS",
 "INC#", "INCZ#", "INCO#", "INCC#",
 "INCL#", "INCZL#", "INCOL#", "INCCL#",
 "INCR#", "INCZR#", "INCOR#", "INCCR#",
 "INCS#", "INCZS#", "INCOS#", "INCCS#",
 "ADC", "ADCZ", "ADCO", "ADCC",
 "ADCL", "ADCZL", "ADCOL", "ADCCL",
 "ADCR", "ADCZR", "ADCOR", "ADCCR",
 "ADCS", "ADCZS", "ADCOS", "ADCCS",
 "ADC#", "ADCZ#", "ADCO#", "ADCC#",
 "ADCL#", "ADCZL#", "ADCOL#", "ADCCL#",
 "ADCR#", "ADCZR#", "ADCOR#", "ADCCR#",
 "ADCS#", "ADCZS#", "ADCOS#", "ADCCS#",
 "SUB", "SUBZ", "SUBO", "SUBC",
 "SUBL", "SUBZL", "SUBOL", "SUBCL",
 "SUBR", "SUBZR", "SUBOR", "SUBCR",
 "SUBS", "SUBZS", "SUBOS", "SUBCS",
 "SUB#", "SUBZ#", "SUBO#", "SUBC#",
 "SUBL#", "SUBZL#", "SUBOL#", "SUBCL#",
 "SUBR#", "SUBZR#", "SUBOR#", "SUBCR#",
 "SUBS#", "SUBZS#", "SUBOS#", "SUBCS#",
 "ADD", "ADDZ", "ADDO", "ADDC",
 "ADDL", "ADDZL", "ADDOL", "ADDCL",
 "ADDR", "ADDZR", "ADDOR", "ADDCR",
 "ADDS", "ADDZS", "ADDOS", "ADDCS",
 "ADD#", "ADDZ#", "ADDO#", "ADDC#",
 "ADDL#", "ADDZL#", "ADDOL#", "ADDCL#",
 "ADDR#", "ADDZR#", "ADDOR#", "ADDCR#",
 "ADDS#", "ADDZS#", "ADDOS#", "ADDCS#",
 "AND", "ANDZ", "ANDO", "ANDC",
 "ANDL", "ANDZL", "ANDOL", "ANDCL",
 "ANDR", "ANDZR", "ANDOR", "ANDCR",
 "ANDS", "ANDZS", "ANDOS", "ANDCS",
 "AND#", "ANDZ#", "ANDO#", "ANDC#",
 "ANDL#", "ANDZL#", "ANDOL#", "ANDCL#",
 "ANDR#", "ANDZR#", "ANDOR#", "ANDCR#",
 "ANDS#", "ANDZS#", "ANDOS#", "ANDCS#",
 "INTEN", "INTDS",
 "READS", "INTA", "MSKO", "IORST", "HALT",

ECLIPSE_STOP,

 "MUL" , "DIV" , "MULS", "DIVS",
 "PSHA", "POPA", "SAV" , "RET" ,
 "MTSP", "MTFP", "MFSP", "MFFP",
 "LDB" , "STB" ,

ECLIPSE_STOP,

 "NIO"  , "NIOS" , "NIOC" , "NIOP" ,
 "DIA"  , "DIAS" , "DIAC" , "DIAP" ,
 "DOA"  , "DOAS" , "DOAC" , "DOAP" ,
 "DIB"  , "DIBS" , "DIBC" , "DIBP" ,
 "DOB"  , "DOBS" , "DOBC" , "DOBP" ,
 "DIC"  , "DICS" , "DICC" , "DICP" ,
 "DOC  ", "DOCS" , "DOCC" , "DOCP" ,
 "SKPBN", "SKPBZ", "SKPDN", "SKPDZ",

ECLIPSE_START,

  "LEF", "LEF", "LEF", "LEF",

ECLIPSE_STOP,

 NULL
 };


static const int32 opc_val[] = {
 0000000+I_M, 0004000+I_M, 0010000+I_M, 0014000+I_M,
 0020000+I_RM, 0040000+I_RM,

ECLIPSE_INST,

 0100010+I_RSI, 0100110+I_RSI, 0100210+I_2AC, 0100310+I_2AC,
 0100410+I_2AC, 0100510+I_2AC, 0100610+I_2AC, 0100710+I_2AC,
 0101010+I_2AC, 0101110+I_2AC, 0101210+I_RSI, 0101310+I_RSI,
 0101410+I_RSI, 0101510+I_RSI, 0101610+I_RSI, 0101710+I_RSI,
 0102010+I_2AC, 0102110+I_2AC, 0102210+I_2AC, 0102310+I_2AC,
 0102410+I_2AC, 0102510+I_2AC, 0102610+I_2AC, 0102710+I_2AC,
 0103010+I_2AC, 0103110+I_2AC, 0103210+I_2AC,
 0113410+I_NPN, 0103510+I_2AC,
 0103710+I_NPN, 0107710+I_NPN, 0113710+I_NPN, 0117710+I_NPN,
                0127710+I_NPN, 0133710+I_NPN, 0137710+I_NPN,
 0143710+I_NPN, 0147710+I_NPN, 0153710+I_NPN, 0157710+I_NPN,
 0163710+I_LI, 0167710+I_NPN,
 0100030+I_XP,
 0100050+I_2AC, 0100150+I_2AC, 0100250+I_2AC, 0100350+I_2AC,
 0100450+I_2AC, 0100550+I_2AC, 0100650+I_2AC, 0100750+I_2AC,
 0101050+I_FRM, 0101150+I_FRM, 0101250+I_FRM, 0101350+I_FRM,
 0101450+I_FRM, 0101550+I_FRM, 0101650+I_FRM, 0101750+I_FRM,
 0102050+I_FRM, 0102150+I_FRM, 0102250+I_FRM, 0102350+I_FRM,
 0102450+I_2AC, 0102550+I_FRM, 0102650+I_2AC, 0102750+I_FRM,
 0103050+I_R, 0123050+I_R, 0143050+I_R, 0163050+I_R,
 0103150+I_R, 0123150+I_R, 0143150+I_R, 0163150+I_R,
 0103250+I_NPN, 0107250+I_NPN, 0113250+I_NPN, 0117250+I_NPN,
 0123250+I_NPN, 0127250+I_NPN, 0133250+I_NPN, 0137250+I_NPN,
 0143250+I_NPN, 0147250+I_NPN, 0153250+I_NPN, 0157250+I_NPN,
 0163250+I_NPN, 0167250+I_NPN, 0173250+I_NPN, 0177250+I_NPN,
 0103350+I_FST, 0123350+I_FST,
 0143350+I_NPN, 0147350+I_NPN, 0153350+I_NPN,
 0163350+I_NPN, 0167350+I_NPN,
 0103450+I_2AC, 0103550+I_2AC,
 0153650+I_NPN, 0157650+I_NPN, 0163650+I_NPN, 0167650+I_NPN,
 0102070+I_LM, 0106070+I_LM, 0112070+I_LM, 0116070+I_LM,
                0122070+I_RLM, 0142070+I_RLM, 0162070+I_RLM,
 0102170+I_RLM, 0122170+I_RLM, 0142170+I_RLM,
 0102270+I_LM,  0102370+I_2AC, 0102770+I_2AC,
 0103370+I_R, 0123370+I_R, 0143370+I_R,
 0103770+I_RLI, 0123770+I_RLI, 0143770+I_RLI, 0163770+I_RLI, 

NOVA_INST,

 0100000+I_RR, 0100020+I_RR, 0100040+I_RR, 0100060+I_RR,
 0100100+I_RR, 0100120+I_RR, 0100140+I_RR, 0100160+I_RR,
 0100200+I_RR, 0100220+I_RR, 0100240+I_RR, 0100260+I_RR,
 0100300+I_RR, 0100320+I_RR, 0100340+I_RR, 0100360+I_RR,
 0100010+I_RR, 0100030+I_RR, 0100050+I_RR, 0100070+I_RR,
 0100110+I_RR, 0100130+I_RR, 0100150+I_RR, 0100170+I_RR,
 0100210+I_RR, 0100230+I_RR, 0100250+I_RR, 0100270+I_RR,
 0100310+I_RR, 0100330+I_RR, 0100350+I_RR, 0100370+I_RR,
 0100400+I_RR, 0100420+I_RR, 0100440+I_RR, 0100460+I_RR,
 0100500+I_RR, 0100520+I_RR, 0100540+I_RR, 0100560+I_RR,
 0100600+I_RR, 0100620+I_RR, 0100640+I_RR, 0100660+I_RR,
 0100700+I_RR, 0100720+I_RR, 0100740+I_RR, 0100760+I_RR,
 0100410+I_RR, 0100430+I_RR, 0100450+I_RR, 0100470+I_RR,
 0100510+I_RR, 0100530+I_RR, 0100550+I_RR, 0100570+I_RR,
 0100610+I_RR, 0100630+I_RR, 0100650+I_RR, 0100670+I_RR,
 0100710+I_RR, 0100730+I_RR, 0100750+I_RR, 0100770+I_RR,
 0101000+I_RR, 0101020+I_RR, 0101040+I_RR, 0101060+I_RR,
 0101100+I_RR, 0101120+I_RR, 0101140+I_RR, 0101160+I_RR,
 0101200+I_RR, 0101220+I_RR, 0101240+I_RR, 0101260+I_RR,
 0101300+I_RR, 0101320+I_RR, 0101340+I_RR, 0101360+I_RR,
 0101010+I_RR, 0101030+I_RR, 0101050+I_RR, 0101070+I_RR,
 0101110+I_RR, 0101130+I_RR, 0101150+I_RR, 0101170+I_RR,
 0101210+I_RR, 0101230+I_RR, 0101250+I_RR, 0101270+I_RR,
 0101310+I_RR, 0101330+I_RR, 0101350+I_RR, 0101370+I_RR,
 0101400+I_RR, 0101420+I_RR, 0101440+I_RR, 0101460+I_RR,
 0101500+I_RR, 0101520+I_RR, 0101540+I_RR, 0101560+I_RR,
 0101600+I_RR, 0101620+I_RR, 0101640+I_RR, 0101660+I_RR,
 0101700+I_RR, 0101720+I_RR, 0101740+I_RR, 0101760+I_RR,
 0101410+I_RR, 0101430+I_RR, 0101450+I_RR, 0101470+I_RR,
 0101510+I_RR, 0101530+I_RR, 0101550+I_RR, 0101570+I_RR,
 0101610+I_RR, 0101630+I_RR, 0101650+I_RR, 0101670+I_RR,
 0101710+I_RR, 0101730+I_RR, 0101750+I_RR, 0101770+I_RR,
 0102000+I_RR, 0102020+I_RR, 0102040+I_RR, 0102060+I_RR,
 0102100+I_RR, 0102120+I_RR, 0102140+I_RR, 0102160+I_RR,
 0102200+I_RR, 0102220+I_RR, 0102240+I_RR, 0102260+I_RR,
 0102300+I_RR, 0102320+I_RR, 0102340+I_RR, 0102360+I_RR,
 0102010+I_RR, 0102030+I_RR, 0102050+I_RR, 0102070+I_RR,
 0102110+I_RR, 0102130+I_RR, 0102150+I_RR, 0102170+I_RR,
 0102210+I_RR, 0102230+I_RR, 0102250+I_RR, 0102270+I_RR,
 0102310+I_RR, 0102330+I_RR, 0102350+I_RR, 0102370+I_RR,
 0102400+I_RR, 0102420+I_RR, 0102440+I_RR, 0102460+I_RR,
 0102500+I_RR, 0102520+I_RR, 0102540+I_RR, 0102560+I_RR,
 0102600+I_RR, 0102620+I_RR, 0102640+I_RR, 0102660+I_RR,
 0102700+I_RR, 0102720+I_RR, 0102740+I_RR, 0102760+I_RR,
 0102410+I_RR, 0102430+I_RR, 0102450+I_RR, 0102470+I_RR,
 0102510+I_RR, 0102530+I_RR, 0102550+I_RR, 0102570+I_RR,
 0102610+I_RR, 0102630+I_RR, 0102650+I_RR, 0102670+I_RR,
 0102710+I_RR, 0102730+I_RR, 0102750+I_RR, 0102770+I_RR,
 0103000+I_RR, 0103020+I_RR, 0103040+I_RR, 0103060+I_RR,
 0103100+I_RR, 0103120+I_RR, 0103140+I_RR, 0103160+I_RR,
 0103200+I_RR, 0103220+I_RR, 0103240+I_RR, 0103260+I_RR,
 0103300+I_RR, 0103320+I_RR, 0103340+I_RR, 0103360+I_RR,
 0103010+I_RR, 0103030+I_RR, 0103050+I_RR, 0103070+I_RR,
 0103110+I_RR, 0103130+I_RR, 0103150+I_RR, 0103170+I_RR,
 0103210+I_RR, 0103230+I_RR, 0103250+I_RR, 0103270+I_RR,
 0103310+I_RR, 0103330+I_RR, 0103350+I_RR, 0103370+I_RR,
 0103400+I_RR, 0103420+I_RR, 0103440+I_RR, 0103460+I_RR,
 0103500+I_RR, 0103520+I_RR, 0103540+I_RR, 0103560+I_RR,
 0103600+I_RR, 0103620+I_RR, 0103640+I_RR, 0103660+I_RR,
 0103700+I_RR, 0103720+I_RR, 0103740+I_RR, 0103760+I_RR,
 0103410+I_RR, 0103430+I_RR, 0103450+I_RR, 0103470+I_RR,
 0103510+I_RR, 0103530+I_RR, 0103550+I_RR, 0103570+I_RR,
 0103610+I_RR, 0103630+I_RR, 0103650+I_RR, 0103670+I_RR,
 0103710+I_RR, 0103730+I_RR, 0103750+I_RR, 0103770+I_RR,
 0060177+I_NPN, 0060277+I_NPN,
 0060477+I_R, 0061477+I_R, 0062077+I_R, 0062677+I_NPN, 0063077+I_NPN,

NOVA_INST,

 0073301+I_NPN, 0073101+I_NPN, 0077201+I_NPN, 0077001+I_NPN,
 0061401+I_R, 0061601+I_R, 0062401+I_NPN, 0062601+I_NPN,
 0061001+I_R, 0060001+I_R, 0061201+I_R, 0060201+I_R,
 0060401+I_BY, 0062001+I_BY,

NOVA_INST,

 0060000+I_RD, 0060100+I_RD, 0060200+I_RD, 0060300+I_RD,
 0060400+I_RD, 0060500+I_RD, 0060600+I_RD, 0060700+I_RD,
 0061000+I_RD, 0061100+I_RD, 0061200+I_RD, 0061300+I_RD,
 0061400+I_RD, 0061500+I_RD, 0061600+I_RD, 0061700+I_RD,
 0062000+I_RD, 0062100+I_RD, 0062200+I_RD, 0062300+I_RD,
 0062400+I_RD, 0062500+I_RD, 0062600+I_RD, 0062700+I_RD,
 0063000+I_RD, 0063100+I_RD, 0063200+I_RD, 0063300+I_RD,
 0063400+I_D, 0063500+I_D, 0063600+I_D, 0063700+I_D,

ECLIPSE_INST,

 0064000+I_D, 0070000+I_D, 0074000+I_D, 0076000+I_D,

NOVA_INST,

TABLE_END
 };
 
static const char * skip[] = {
 "SKP", "SZC", "SNC", "SZR", "SNR", "SEZ", "SBN",
 NULL
 };

	/* Note [Warning?]  -	all device names supported,
	**			Nova and Eclipse, so be careful of
	**			what device name you use.  This may be
	**			filtered in a later rev, but for now...
	*/

static const char * device[] = {
//### #if defined (ECLIPSE_INST)
	 "ERCC", "MAP",
//### #else
	 "MAP", "MAP1",
//### #endif
	 "TTI", "TTO", "PTR", "PTP", "RTC", "PLT", "CDR", "LPT",
	 "DSK", "MTA", "DCM", "QTY" /* "ADCV" */, "DKP", "CAS",
	 "TTI1", "TTO1",
//### #ifndef	ECLIPSE_INST
	 "FPU1", "FPU2", "FPU",
//### #endif
	 "CPU",
	 NULL
	 };

static const int32 dev_val[] = {
//### #if defined (ECLIPSE_INST)
	 002, 003,
//### #else
	 002, 003,
//### #endif
	 010, 011, 012, 013, 014, 015, 016, 017,
	 020, 022, 024, 030, 033, 034, 
	 050, 051,
//### #ifndef	ECLIPSE_INST
	 074, 075, 076,
//### #endif
	 077,
	 -1
	 };

/* Address decode

   Inputs:
        *of     =       output stream
        addr    =       current PC
        ind     =       indirect flag
        mode    =       addressing mode
        disp    =       displacement
        ext     =       true if extended address
        cflag   =       true if decoding for CPU
   Outputs:
        return  =       error code
*/

t_stat fprint_addr (FILE * of, t_addr addr, int32 ind, int32 mode,
			int32 disp, t_bool ext, int32 cflag)
	{
	int32 dsign, dmax;

	dmax  = (ext)
		? dmax = AMASK + 1			/* get max disp */
		: I_M_DISP + 1;
	dsign = dmax >> 1;				/* get disp sign */
	if (ind)					/* indirect? */
		fprintf (of, "@");
	switch (mode & 03) {				/* mode */

	case 0:						/* absolute */
		fprintf (of, "%-o", disp);
		break;
	
	case 1: 					/* PC rel */
		if (disp & dsign) {
			if (cflag)
				{ fprintf (of, "%-o", (addr - (dmax - disp)) & AMASK); }
			else
				{ fprintf (of, ".-%-o", dmax - disp); }
			}
		else {
			if (cflag)
				{ fprintf (of, "%-o", (addr + disp) & AMASK); }
			else
				{ fprintf (of, ".+%-o", disp); }
			}
		break;
	
	case 2:						/* AC2 rel */
		if (disp & dsign)
			fprintf (of, "-%-o,2", dmax - disp);
		else
			fprintf (of, "%-o,2", disp);
		break;
	
	case 3: 					/* AC3 rel */
		if (disp & dsign)
			fprintf (of, "-%-o,3", dmax - disp);
		else
			fprintf (of, "%-o,3", disp);
		break;
		}					/* end switch */
	
	return SCPE_OK;
	}


/* Symbolic output

   Inputs:
        *of     =       output stream
        addr    =       current PC
        *val    =       pointer to values
        *uptr   =       pointer to unit
        sw      =       switches
   Outputs:
        status  =       error code
*/

//%%% extern	int cpu_is_any_nova	(void) ;	/* (cheap trick to get things done quickly <sigh>) */


t_stat fprint_sym (FILE * of, t_addr addr, t_value *val,
			UNIT *uptr, int32 sw)
{
int32 cflag, i, j, c1, c2, inst, inst1, dv, src, dst, skp;
int32 ind, mode, disp, dev;
int32 byac, extind, extdisp, xop;

cflag	= (uptr == NULL) || (uptr == &cpu_unit);
c1	= ((int32) val[0] >> 8) & 0177;
c2	= (int32) val[0] & 0177;
if (sw & SWMASK ('A')) {                                /* ASCII? */
	fprintf (of, (c2 < 040)? "<%03o>": "%c", c2);
	return SCPE_OK;
	}
if (sw & SWMASK ('C')) {                                /* character? */
	fprintf (of, (c1 < 040)? "<%03o>": "%c", c1);
	fprintf (of, (c2 < 040)? "<%03o>": "%c", c2);
	return SCPE_OK;
	}
if (!(sw & SWMASK ('M')))                               /* mnemonic? */
	return SCPE_ARG;

/* Instruction decode */

inst  = (int32) val[0];
inst1 = (int32) val[1];

//### for (i = 0; opc_val[i] >= 0; i++) {                     /* loop thru ops */
for (i = 0; opc_val[i] != TABLE_END; i++) {                     /* loop thru ops */
	if (opc_val[i] == ECLIPSE_INST)
		{ eclipse_mode = 1 ; continue ; }
	else if (opc_val[i] == NOVA_INST)
		{ eclipse_mode = 0 ; continue ; }
	if (CPU_IS_ANY_NOVA && eclipse_mode && ((sw & SWMASK ('E')) == 0))
		{ continue ; }

    j = (opc_val[i] >> I_V_FL) & I_M_FL;                /* get class */
    if ((opc_val[i] & 0177777) == (inst & masks[j])) {  /* match? */
        src	= I_GETSRC (inst);                          /* opr fields */
        dst	= I_GETDST (inst);
        skp	= I_GETSKP (inst);
        ind	= inst & I_IND;                             /* mem ref fields */
        mode	= I_GETMODE (inst);
        disp	= I_GETDISP (inst);
        dev	= I_GETDEV (inst);                          /* IOT fields */
        byac	= I_GETPULSE (inst);                       /* byte fields */
        xop	= I_GETXOP (inst);                          /* XOP fields */
        extind	= inst1 & A_IND;                         /* extended fields */
        extdisp	= inst1 & AMASK;

        for (dv = 0; (dev_val[dv] >= 0) && (dev_val[dv] != dev); dv++) ;

        switch (j) {                                    /* switch on class */

        case I_V_NPN:                                   /* no operands */
            fprintf (of, "%s", opcode[i]);              /* opcode */
            break;

        case I_V_R:                                     /* reg only */
            fprintf (of, "%s %-o", opcode[i], dst);
            break;

        case I_V_D:                                     /* dev only */
		if ((sw & SWMASK ('L')) != 0)
			{
			/* if (Usermap && (MapStat & 0100)) - the sneaky LEF mode */
			fprintf (of, "LEF %-o,", dst);
			fprint_addr (of, addr, ind, mode, disp, FALSE, cflag);
			break;
			}

            if (dev_val[dv] >= 0)
                fprintf (of, "%s %s", opcode[i], device[dv]);
            else fprintf (of, "%s %-o", opcode[i], dev);
            break;

        case I_V_RD:                                    /* reg, dev */
            if (dev_val[dv] >= 0)
                fprintf (of, "%s %-o,%s", opcode[i], dst, device[dv]);
            else fprintf (of, "%s %-o,%-o", opcode[i], dst, dev);
            break;

        case I_V_M:                                     /* addr only */
            fprintf (of, "%s ", opcode[i]);
            fprint_addr (of, addr, ind, mode, disp, FALSE, cflag);
            break;

        case I_V_RM:                                    /* reg, addr */
            fprintf (of, "%s %-o,", opcode[i], dst);
            fprint_addr (of, addr, ind, mode, disp, FALSE, cflag);
            break;

        case I_V_RR:                                    /* operate */
            fprintf (of, "%s %-o,%-o", opcode[i], src, dst);
            if (skp)
                fprintf (of, ",%s", skip[skp-1]);
            break;

        case I_V_BY:                                    /* byte */
            fprintf (of, "%s %-o,%-o", opcode[i], byac, dst);
            break;

        case I_V_2AC:                                   /* reg, reg */
            fprintf (of, "%s %-o,%-o", opcode[i], src, dst);
            break;

        case I_V_RSI:                                   /* reg, short imm */
            fprintf (of, "%s %-o,%-o", opcode[i], src + 1, dst);
            break;

        case I_V_LI:                                    /* long imm */
            fprintf (of, "%s %-o", opcode[i], inst1);
            return -1;

        case I_V_RLI:                                   /* reg, long imm */
            fprintf (of, "%s %-o,%-o", opcode[i], inst1, dst);
            return -1;

        case I_V_LM:                                    /* long addr */
            fprintf (of, "%s ", opcode[i]);
            fprint_addr (of, addr, extind, mode, extdisp, TRUE, cflag);
            return -1;

        case I_V_RLM:                                   /* reg, long addr */
            fprintf (of, "%s %-o,", opcode[i], dst);
            fprint_addr (of, addr, extind, mode, extdisp, TRUE, cflag);
            return -1;

        case I_V_FRM:                                   /* flt reg, long addr */
            fprintf (of, "%s %-o,", opcode[i], dst);
            fprint_addr (of, addr, extind, src, extdisp, TRUE, cflag);
            return -1;

        case I_V_FST:                                   /* flt status */
            fprintf (of, "%s ", opcode[i]);
            fprint_addr (of, addr, extind, dst, extdisp, AMASK + 1, cflag);
            return -1;

        case I_V_XP:                                    /* XOP */
            fprintf (of, "%s %-o,%-o,%-o", opcode[i], src, dst, xop);
            break;                                      /* end case */

        default:
            fprintf (of, "??? [%-o]", inst);
            break;
            }
        return SCPE_OK;
        }                                               /* end if */
    }                                                   /* end for */
return SCPE_ARG;
}


/* Address parse

   Inputs:
        *cptr   =       pointer to input string
        addr    =       current PC
        ext     =       extended address
        cflag   =       true if parsing for CPU
        val[3]  =       output array
   Outputs:
        optr    =       pointer to next char in input string
                        NULL if error
*/

#define A_FL    001                                     /* CPU flag */
#define A_NX    002                                     /* index seen */
#define A_PER   004                                     /* period seen */
#define A_NUM   010                                     /* number seen */
#define A_SI    020                                     /* sign seen */
#define A_MI    040                                     /* - seen */

CONST char * get_addr (CONST char *cptr, t_addr addr, t_bool ext, int32 cflag, int32 *val)
{
int32 d, x, pflag;
t_stat r;
char gbuf[CBUFSIZE];
int32 dmax, dsign;

	dmax = (ext)					/* get max disp */
		? AMASK + 1
		: I_M_DISP + 1 ;
	dsign = dmax >> 1;				/* get disp sign */
	val[0] = 0;					/* no indirect */
	val[1] = 0;					/* PC rel */
	val[2] = 0;					/* no addr */

	pflag = cflag & A_FL;				/* isolate flag */
	if (*cptr == '@') {				/* indirect? */
		val[0] = 1;
		cptr++;
		}           
	if (*cptr == '.') {				/* relative? */
		pflag = pflag | A_PER;
		x = 1;					/* "index" is PC */
		d = 0;					/* default disp is 0 */
		cptr++;
		}
	if (*cptr == '+') {				/* + sign? */
	pflag = pflag | A_SI;
	cptr++;
	}
	else if (*cptr == '-') {			/* - sign? */
		pflag = pflag | A_MI | A_SI;
		cptr++;
		}   
	if (*cptr != 0) {				/* number? */
		cptr = get_glyph (cptr, gbuf, ',');	/* get glyph */
		d = (int32) get_uint (gbuf, 8, AMASK, &r);
		if (r != SCPE_OK)
			return NULL;
		pflag = pflag | A_NUM;
		}
	if (*cptr != 0) {				/* index? */
		cptr = get_glyph (cptr, gbuf, 0);	/* get glyph */
		x = (int32) get_uint (gbuf, 8, I_M_DST, &r);
		if ((r != SCPE_OK) || (x < 2))
			return NULL;
		pflag = pflag | A_NX;
		}

	switch (pflag) {				/* case on flags */
	
	case A_NUM: case A_NUM+A_SI:			/* ~CPU, (+)num */
		if (d < dmax)
			val[2] = d;
		else
			return NULL;
		break;
	
	case A_NUM+A_FL: case A_NUM+A_SI+A_FL:		/* CPU, (+)num */
		if (d < dmax)
			val[2] = d;
		else if (((d >= (((int32) addr - dsign) & AMASK)) &&
			(d < (((int32) addr + dsign) & AMASK))) ||
			(d >= ((int32) addr + (-dsign & AMASK)))) {
			val[1] = 1;			/* PC rel */
			val[2] = (d - addr) & (dmax - 1);
			}
		else
			return NULL;
		break;
	
	case A_PER:
	case A_PER+A_FL:				/* . */
	case A_PER+A_SI+A_NUM:
	case A_PER+A_SI+A_NUM+A_FL:			/* . + num */
	case A_PER+A_SI+A_MI+A_NUM:			/* . - num */
	case A_PER+A_SI+A_MI+A_NUM+A_FL:
	case A_NX+A_NUM:
	case A_NX+A_NUM+A_FL:				/* num, ndx */
	case A_NX+A_SI+A_NUM:
	case A_NX+A_SI+A_NUM+A_FL:			/* +num, ndx */
	case A_NX+A_SI+A_MI+A_NUM:			/* -num, ndx */
	case A_NX+A_SI+A_MI+A_NUM+A_FL:
		val[1] = x;				/* set mode */
		if (((pflag & A_MI) == 0) && (d < dsign))
			val[2] = d;
		else if ((pflag & A_MI) && (d <= dsign))
			val[2] = (dmax - d);
		else
			return NULL;
		break;
	
	default:
		return NULL;
		}					/* end case */
	
	return cptr;
	}


/* Parse two registers 

   Inputs:
        *cptr   =       input string
        term    =       second terminating character
        val     =       output array
   Outputs:
        optr    =       pointer to next char in input string
                        NULL if error
*/

CONST char *get_2reg (CONST char *cptr, char term, int32 *val)
	{
	char gbuf[CBUFSIZE];
	t_stat r;
	
	cptr = get_glyph (cptr, gbuf, ',');		/* get register */
	val[0] = (int32) get_uint (gbuf, 8, I_M_SRC, &r);
	if (r != SCPE_OK)
		return NULL;
	cptr = get_glyph (cptr, gbuf, term);		/* get register */
	val[1] = (int32) get_uint (gbuf, 8, I_M_DST, &r);
	if (r != SCPE_OK)
		return NULL;
	return cptr;
	}


/* Symbolic input

   Inputs:
        *cptr   =       pointer to input string
        addr    =       current PC
        *uptr   =       pointer to unit
        *val    =       pointer to output values
        sw      =       switches
   Outputs:
        status  =       error status
*/

t_stat parse_sym (CONST char *cptr, t_addr addr, UNIT *uptr, t_value *val, int32 sw)
{
int32 cflag, d, i, j, amd[3];
t_stat r, rtn;
char gbuf[CBUFSIZE];

cflag = (uptr == NULL) || (uptr == &cpu_unit);
while (isspace (*cptr)) cptr++;                         /* absorb spaces */
if ((sw & SWMASK ('A')) || ((*cptr == '\'') && cptr++)) { /* ASCII char? */
    if (cptr[0] == 0)                                   /* must have 1 char */
        return SCPE_ARG;
    val[0] = (t_value) cptr[0];
    return SCPE_OK;
    }
if ((sw & SWMASK ('C')) || ((*cptr == '"') && cptr++)) { /* ASCII string? */
    if (cptr[0] == 0)                                   /* must have 1 char */
        return SCPE_ARG;
    val[0] = ((t_value) cptr[0] << 8) + (t_value) cptr[1];
    return SCPE_OK;
    }

/* Instruction parse */

rtn = SCPE_OK;                                          /* assume 1 word */
cptr = get_glyph (cptr, gbuf, 0);                       /* get opcode */

//### for (i = 0; (opcode[i] != NULL) && (strcmp (opcode[i], gbuf) != 0) ; i++) ;
for (i = 0; opcode[i] != NULL ; i++)
	{
	if (strcmp(opcode[i], ECLIPSE_START) == 0)
		eclipse_mode = 1 ;
	else if (strcmp(opcode[i], ECLIPSE_STOP ) == 0)
		eclipse_mode = 1 ;
	if ( 0 /* we are nova but in eclipse_mode */)
		{
		// ignore Eclipse instruction definition
		}
	else if (strcmp (opcode[i], gbuf) == 0)
		break ;
	}

if (opcode[i] == NULL)
    return SCPE_ARG;
val[0] = opc_val[i] & 0177777;                          /* get value */
j = (opc_val[i] >> I_V_FL) & I_M_FL;                    /* get class */

switch (j) {                                            /* case on class */

    case I_V_NPN:                                       /* no operand */
        break;

    case I_V_R:                                         /* IOT reg */
        cptr = get_glyph (cptr, gbuf, 0);               /* get register */
        d = (int32) get_uint (gbuf, 8, I_M_DST, &r);
        if (r != SCPE_OK)
            return SCPE_ARG;
        val[0] = val[0] | (d << I_V_DST);               /* put in place */
        break;

    case I_V_RD:                                        /* IOT reg,dev */
        cptr = get_glyph (cptr, gbuf, ',');             /* get register */
        d = (int32) get_uint (gbuf, 8, I_M_DST, &r);
        if (r != SCPE_OK)
            return SCPE_ARG;
        val[0] = val[0] | (d << I_V_DST);               /* put in place */

	case I_V_D:                                         /* IOT dev */
		cptr = get_glyph (cptr, gbuf, 0);	/* get device */
		for (i = 0;
			(device[i] != NULL) && (strcmp (device[i], gbuf) != 0);
				i++)
			{
			// some future rev can filter on CPU-dependent instructions
			// or override, but not now.
			// sample code (but not accurate):
			//
			//	if (opc_val[i] == ECLIPSE_INST)
			//		{
			//		eclipse_mode = 1 ;
			//		continue ;
			//		}
			//	else if (opc_val[i] == NOVA_INST)
			//		{
			//		eclipse_mode = 0 ;
			//		continue ;
			//		}
			//	if (cpu_is_any_nova() && eclipse_mode && ((sw & SWMASK ('O')) == 0))
			//		{ continue ; }
			//
			//
			}
		if (device[i] != NULL)
			val[0] = val[0] | dev_val[i];
		else {
			d = (int32) get_uint (gbuf, 8, I_M_DEV, &r);
			if (r != SCPE_OK)
				return SCPE_ARG;
			val[0] = val[0] | (d << I_V_DEV);
			}
		break;

    case I_V_RM:                                        /* reg, addr */
        cptr = get_glyph (cptr, gbuf, ',');             /* get register */
        d = (int32) get_uint (gbuf, 8, I_M_DST, &r);
        if (r != SCPE_OK)
            return SCPE_ARG;
        val[0] = val[0] | (d << I_V_DST);               /* put in place */
    case I_V_M:                                         /* addr */
        cptr = get_addr (cptr, addr, FALSE, cflag, amd);
        if (cptr == NULL)
            return SCPE_ARG;
        val[0] = val[0] | (amd[0] << I_V_IND) | (amd[1] << I_V_MODE) | amd[2];
        break;

    case I_V_RR:                                        /* operate */
        cptr = get_2reg (cptr, ',', amd);               /* get 2 reg */
        if (cptr == NULL)
            return SCPE_ARG;
        val[0] = val[0] | (amd[0] << I_V_SRC) | (amd[1] << I_V_DST);
        if (*cptr != 0) {                               /* skip? */
            cptr = get_glyph (cptr, gbuf, 0);           /* get skip */
            for (i = 0; (skip[i] != NULL) &&
                (strcmp (skip[i], gbuf) != 0); i++) ;
            if (skip[i] == NULL)
                return SCPE_ARG;
            val[0] = val[0] | (i + 1);
            }                                           /* end if */
        break;

    case I_V_BY:                                        /* byte */
        cptr = get_2reg (cptr, 0, amd);                 /* get 2 reg */
        if (cptr == NULL)
            return SCPE_ARG;
        val[0] = val[0] | (amd[0] << I_V_PULSE) | (amd[1] << I_V_DST);
        break;

    case I_V_2AC:                                       /* reg, reg */
        cptr = get_2reg (cptr, 0, amd);                 /* get 2 reg */
        if (cptr == NULL)
            return SCPE_ARG;
        val[0] = val[0] | (amd[0] << I_V_SRC) | (amd[1] << I_V_DST);
        break;

    case I_V_RSI:                                       /* reg, short imm */
        cptr = get_glyph (cptr, gbuf, ',');             /* get immediate */
        d = (int32) get_uint (gbuf, 8, I_M_SRC + 1, &r);
        if ((d == 0) || (r != SCPE_OK))
            return SCPE_ARG;
        val[0] = val[0] | ((d - 1) << I_V_SRC);         /* put in place */
        cptr = get_glyph (cptr, gbuf, 0);               /* get register */
        d = (int32) get_uint (gbuf, 8, I_M_DST, &r);
        if (r != SCPE_OK)
            return SCPE_ARG;
        val[0] = val[0] | (d << I_V_DST);               /* put in place */
        break;

    case I_V_RLI:                                       /* reg, long imm */
        cptr = get_glyph (cptr, gbuf, ',');             /* get immediate */
        val[1] = (int32) get_uint (gbuf, 8, DMASK, &r);
        if (r != SCPE_OK)
            return SCPE_ARG;
        cptr = get_glyph (cptr, gbuf, 0);               /* get register */
        d = (int32) get_uint (gbuf, 8, I_M_DST, &r);
        if (r != SCPE_OK)
            return SCPE_ARG;
        val[0] = val[0] | (d << I_V_DST);               /* put in place */
        rtn = -1;
        break;

    case I_V_LI:                                        /* long imm */
        cptr = get_glyph (cptr, gbuf, 0);               /* get immediate */
        val[1] = (int32) get_uint (gbuf, 8, DMASK, &r);
        if (r != SCPE_OK)
            return SCPE_ARG;
        rtn = -1;
        break;

    case I_V_RLM:                                       /* reg, long mem */
        cptr = get_glyph (cptr, gbuf, ',');             /* get register */
        d = (int32) get_uint (gbuf, 8, I_M_DST, &r);
        if (r != SCPE_OK)
            return SCPE_ARG;
        val[0] = val[0] | (d << I_V_DST);               /* put in place */
    case I_V_LM:                                        /* long mem */
        cptr = get_addr (cptr, addr, TRUE, cflag, amd);
        if (cptr == NULL)
            return SCPE_ARG;
        val[0] = val[0] | (amd[1] << I_V_MODE);
        val[1] = (amd[0] << A_V_IND) | amd[2];
        rtn = -1;
        break;

    case I_V_FRM:                                       /* flt reg, long mem */
        cptr = get_glyph (cptr, gbuf, ',');             /* get register */
        d = (int32) get_uint (gbuf, 8, I_M_DST, &r);
        if (r != SCPE_OK)
            return SCPE_ARG;
        val[0] = val[0] | (d << I_V_DST);               /* put in place */
        cptr = get_addr (cptr, addr, TRUE, cflag, amd);
        if (cptr == NULL)
            return SCPE_ARG;
        val[0] = val[0] | (amd[1] << I_V_SRC);
        val[1] = (amd[0] << A_V_IND) | amd[2];
        rtn = -1;
        break;

    case I_V_FST:                                       /* flt status */
        cptr = get_addr (cptr, addr, TRUE, cflag, amd);
        if (cptr == NULL)
            return SCPE_ARG;
        val[0] = val[0] | (amd[1] << I_V_DST);
        val[1] = (amd[0] << A_V_IND) | amd[2];
        rtn = -1;
        break;

    case I_V_XP:                                        /* XOP */
        cptr = get_2reg (cptr, ',', amd);               /* get 2 reg */
        if (cptr == NULL)
            return SCPE_ARG;
        val[0] = val[0] | (amd[0] << I_V_SRC) | (amd[1] << I_V_DST);    
        cptr = get_glyph (cptr, gbuf, 0);               /* get argument */
        d = (int32) get_uint (gbuf, 8, I_M_XOP, &r);
        if (r != SCPE_OK)
            return SCPE_ARG;
        val[0] = val[0] | (d << I_V_XOP);
        break;
        }                                               /* end case */

if (*cptr != 0)                                         /* any leftovers? */
    return SCPE_ARG;
return rtn;
}


/*
DIB
	DG device code			[0..63]
	SimH device bit			simh_bit
	DG device interrupt mask	device_mask
	DG I/O instruction handler	handler


*/

/*
**	sim_devices[]		array of all possible devices
**	dev_table[0..63]	created array of devices that are DEV_ENabled, have DIB [ctxt]
**
*	future rev:
**		inta_table[]	future table of interruptable devices
**
**		some other routine  (cpu_reset()? cpu_set_cpu()?) checks devices against devices
*/

/*
**	sim_devices[x].flags	DEVICE flags
**
**	dibp.dnum		DG device code (0..63)
**	dibp.ctxt		"context' pointer: ptr to device DIB
**
*/

/* Build dispatch table */
/* ("some day" build optimized table for MSKO / INTA performance improvements) */
/* (create "active interruptable device" table) */

t_stat build_devtab (void)
	{
	DEVICE * dptr;
	DIB *    dibp;
	int32    i, dn ;
	uint32	 j ;

	memset( dev_table, 0, sizeof(dev_table) ) ;		/* clear entire dev_table */
	for (i = 0 ; (dptr = sim_devices[i]) != NULL ; i++)	/* loop thru all possible devices */
	    if (!(dptr->flags & DEV_DIS) && ( (dibp = (DIB *) dptr->ctxt)) )  /* if enabled and has DIB */
		{
		dn = dibp->dnum;				/* get DG device number */
		if (  (dev_table[dn].mask    != 0)		/* (not sure if all these tests */
		   || (dev_table[dn].pi      != 0)		/*  are needed, maybe only */
		   || (dev_table[dn].routine != NULL)		/*  '.routine'?) */
		   )
			{
			char *	d1 ;
			char *	d2 ;

			// another device already defined here!

			d1 = (char *) (dev_table[dn].devptr)->name ; /* current device's name */
			if (d1 == NULL)
				{ d1 = "unknown device" ; }
			d2 = (char *) dptr->name ;		/* new device's name */
			if (d2 == NULL)
				{ d2 = "unknown device" ; }
			printf( "\n  FATAL device configuration error:  devices have same codes \n" ) ;
			printf( "    already defined: <%03o> %s\n", dn, d1 ) ;
			printf( "    new device     : <%03o> %s\n", dn, d2 ) ;

			memset( dev_table, 0, sizeof(dev_table) ) ;  /* clear the device table */	
			return ( SCPE_ALATT ) ;			/* return "already attached" status */
			}
		dev_table[dn].mask    = dibp->mask;		/* copy entries */
		dev_table[dn].pi      = dibp->pi;
		dev_table[dn].routine = dibp->routine;
		dev_table[dn].devptr  = dptr ;
		// init unit tables with DEVICE dptr "just in case"...
		if ( (dptr->units) && (dptr->numunits) )
		    for ( j = 0 ; j < dptr->numunits ; ++j )
			{ dptr->units[j].dptr = dptr ; }
		}
	return ( SCPE_OK ) ;
	}

/*
	device definition contained in a structure of DEVICE
	device information block contained in a structure of DIB

	sim_devices[]	= all possible devices

	NDEV	dev_table[64]	= active devices (for I/O and interrupt routines)


	to be considered an active device:

	sim_devices.flags	DEV_DIS not set
	sim_devices.ctxt	context pointer exits (DIB pointer != NULL)

	sim_devices.units	pointer to unit table (of 'numunit' entries)
	sim_devices.numunits	number of units in unit table
	sim_devices.units[]	table of unit entries (structures)

		unit.dptr	pointer to sim_devices entry
!!! (should this be pointer to dev_table[dn]?

	therefore multiple device tables with same device code may simultaneously
	exist, but should not be (! DEV_DIS)'ed [enabled] at same time.
!!!	Code above should check for this error!
*/


/************************************************************************/
/*                           end of NOVA_SYS.C                          */
/************************************************************************/
