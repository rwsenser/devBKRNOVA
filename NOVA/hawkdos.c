/************************************************************************/
/*                                                                      */
/*                           H A W K D O S . C                          */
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


#define	_HAWKDOS_C_

#include "nova_defs.h"
#include "nova_cpu.h"
#include "nova_io.h"

#include "whstring.h"


/*  This module handles the Strobe Data Hawk "DOS" device:
**
**
**     Device  Interrupt
**	Code      Mask		Description
**	-----	-------		--------------------
**	<015>	0100000		DOS interface
**
**  WARNING:	RDOS/NANOS assumes some amount of time to perform action -
**		i.e. can't just use delay of (< 100 instructions) - crock in NANOS
**
**
** DOS device is described in Strobe Data's TECHDOC.DOC file.
*/

/*
2025-05-01
	- endian adjustments added for DCH word transfers.
	- non-DOS device support removed,
	  DOS-device integrated into Wild Hare's SimH structure;
	- any file opened now closed on 'dos_reset()';
	- removed dos_DOA mystery register references;
	- changed dos_system's 'flushall()' to 'fflush(stderr/stdout)' for
	  cross-platform compatibility;

2008-Jul-10
	- DOS read/write routines now use word transfer rather than byte transfers;
	  matches (?) Strobe's definition of DOS device using the DCH;
	  odd byte handling implemented in non-endian'ess-specific fashion;
	  Strobe [N]DOSLINK program /I/O[/A] functions seems to work;

2008-Jun-27
	- HawkDOS updated for use with actual Strobe [N]DOSLINK program(!)
	- HawkDOS subsystem 'harmonization' with evolving driver standards.
	- HawkDOS DCH transfer ref's changed to program map (PMAP) ref's since
	  Strobe doc did not specify which map to use.
	- HawkDOS functions supported: get time (old + new), open, close, read, write,
	  execute command, check protected feature; only Binary xfer mode supported
	- NDOSLINK and NDOSBATCH supported

To do:
	- finish everything(!)


Warnings:
	<none yet>


Comments:
	<none yet>

 */

	/****************************************************************/
	/*			D O S    d e v i c e			*/
	/****************************************************************/
/*
Notes:
	- Data Channel map A used (if active) for parameter passing.
	- Word transfers to/from user data area are performed (rather than
	  byte transfers).
	- BUSY/DONE flags and Interrupt system supported.
	- event delay may be used for non-instantaneous function handling.
	  (crock in NANOS requires at least 20 instruction delay)
	- dev register devResult supported
	- dev register devErrBrk supported
	- dev register filename shows current native file name (not in SimH)
	- dev register omode shows current native file open mode (stream mode)
	- all "check protected feature" requests are honoured.
	- 'system()' call used by 'Execute command' handler
	- obsolete "get date/time [call # 0]" does not return status value
	- file names are 'strquote()'ed and 'strclean()'ed
	- max transfer of 8186 bytes done per Strobe documentation
	- trace feature supports display instructions and/or display DOS requests
	- I/O instructions:
		DOB    Set request structure address
		DOC    Set Outgoing structure size
		DIC    Get Incoming structure size
		NIOS   Start request
		NIOC   Clear device


Warnings:
	- File should be closed by user program
	- no DCH transfer errors detected
	- only single device instance supported, but
	  device code and mask bit can be dynamically changed
 */


#define	DOS_MAX_BYTES	8186		/*  max bytes transferred / request  */
#define	DOS_MAX_WORDS	((DOS_MAX_BYTES + 1) >> 1)	/*  (# bytes + 1) / 2  */


		/*----------------------------------------------*/
		/*	     Hawk DOS status word values	*/
		/*----------------------------------------------*/

#define	DOS_OK		  0		/*  no error			*/
#define	DOS_ERFNM	  1		/*  illegal filename		*/
#define	DOS_ERICD	  3		/*  illegal command (to DOS dvc)*/
#define	DOS_EREOF	  6		/*  end of file			*/
#define	DOS_ERCRE	 11		/*  file already exists		*/
#define	DOS_ERDLE	 12		/*  file does not exist		*/
#define	DOS_ERFOP	 15		/*  file not open		*/
#define	DOS_ERFUE	 16		/*  fatal PC-DOS utility error	*/
#define	DOS_ERUFT	 21		/*  file already open		*/
#define	DOS_ERLLI	 22		/*  line or command too long	*/
#define	DOS_ERSPC	 27		/*  out of disk space		*/
#define	DOS_ERDSN	 53		/*  directory specifier unknown	*/
#define	DOS_ERFIU	 60		/*  file in use			*/
#define	DOS_ERSCP	 64		/*  file position error		*/
#define	DOS_ERUSZ	 73		/*  no more UFTs (!)		*/
#define	DOS_ERCSP	311		/*  no files match specifier	*/


		/*----------------------------------------------*/
		/*	     Hawk DOS status word values	*/
		/*----------------------------------------------*/

#define	DOS_O_RDONLY	0000000		/*  open read only		*/
#define	DOS_O_WRONLY	0000001		/*  open write only		*/
#define	DOS_O_RDWR	0000002		/*  open read/write		*/
#define	DOS_O_APPEND	0000010		/*  open append to file		*/
#define	DOS_O_SDRW	0000020		/*  share deny read/write	*/
#define	DOS_O_SDW	0000040		/*  share deny write		*/
#define	DOS_O_SDR	0000060		/*  share deny read		*/
#define	DOS_O_SDN	0000100		/*  share deny none		*/
#define	DOS_O_CREAT	0000400		/*  create file if not exist	*/
#define	DOS_O_TRUNC	0001000		/*  truncate on open		*/
#define	DOS_O_EXCL	0002000		/*  error if file exists (CREAT)*/
#define	DOS_O_SWAP	0010000		/*  swap bytes for read/write	*/
#define	DOS_O_RAW	0100000		/*  raw mode - no CR/LF xlation	*/



static char * DOS_funcName[] =
	{
/*  0 */	  "get system time (obsolete)"
/*  1 */	, "open DOS file"
/*  2 */	, "close DOS file"
/*  3 */	, "read data"
/*  4 */	, "write data"
/*  5 */	, "open first matching file"
/*  6 */	, "open next matching file"
/*  7 */	, "read 256-word blocks"
/*  8 */	, "write 256-word blocks"
/*  9 */	, "get file position"
/* 10 */	, "set file position"
/* 11 */	, "rename file"
/* 12 */	, "delete file"
/* 13 */	, "read line"
/* 14 */	, "write line"
/* 15 */	, "get file info"
/* 16 */	, "get system time"
/* 17 */	, "execute DOS command"
/* 18 */	, "check protected feature"
/* 19 */	, "create directory"
/* 20 */	, "remove directory"
		, NULL
		} ;


		/*  device trace/debug word bit definitions...  */


#define	TRC_DOS_INST	((1u << 0) & dos_trace)		/*  trace all I/O instructions	*/
#define	TRC_DOS_CALLS	((1u << 1) & dos_trace)		/*  trace function calls	*/

#define	TRC_DOS_FP	stderr


#define	HAWKDOS_DELAY	20	/*  default Hawk DOS device delay	*/
				/*  (change to 0 when NANOS fixed)	*/

// Note: usual IO_BUS value is not returned for DIB value 'cause
//	HAWK DOS is artificial device controlled by Strobe Data's
//	firmware and does not touch the I/O bus


	/*--------------------------------------------------------------*/
	/*			local prototypes			*/
	/*--------------------------------------------------------------*/

		/* 	<none in this release>		*/


	/*--------------------------------------------------------------*/
	/*			 local variables			*/
	/*--------------------------------------------------------------*/

static	uint32	dos_loc		= 0 ;			/* address of request structur */
static	uint32	dos_osize	= 0 ;
static	uint32	dos_isize	= 0 ;
static	int32	dos_delay	= HAWKDOS_DELAY ;
static	int32	dos_trace	= 0 ;
static	int32	dos_break	= SCPE_OK ;

static	uint32	dos_fwrites	= 0 ;			// File I/O statistics
static	uint32	dos_freads	= 0 ;
static	uint32	dos_writes	= 0 ;			// Total I/O statistics
static	uint32	dos_reads	= 0 ;

static	FILE *	DOS_fp		= NULL ;
static	char *	DOS_fname	= NULL ;
static	char *	DOS_omode	= NULL ;
static	int	DOS_mode	=    0 ;


		/*----------------------------------------------*/
		/*	endian correction for DCH transfers	*/
		/*----------------------------------------------*/

static union
	{
       	S_word	i ;
	char 	c[ 2 ] ;
	}    endian_test	= { 0x0102 } ;

#define	DG_LITTLE_ENDIAN	(endian_test.c[0] == 0x02)

//### #undef	DG_WORD
#define	DG_WORD( x )		(DG_LITTLE_ENDIAN) \
					? (S_word)((S_word)(((x)>>8)&0x00FF) | (S_word)(((x)<<8)&0xFF00)) \
					: (S_word)(x)


		/*----------------------------------------------*/
		/*		    get_userWords		*/
		/*----------------------------------------------*/

	static S_word * get_userWords( int usr_wadd, S_word * dptr, int size )
		{
		int		a ;
		S_word		t ;

		/*------------------------------------------------------*/
		/*  Copy user memory words (through user DCH) to buffer.*/
		/*							*/
		/*  enter:	usr_wadd	user word address	*/
		/*		dptr		local dest word buffer	*/
		/*		size		number of words		*/
		/*							*/
		/*  return:	S_word *	dest word pointer	*/
		/*							*/
		/*  notes:	No invalid user address detection done.	*/
		/*		No byte swapping/adjusting is done.	*/
		/*------------------------------------------------------*/

		if ((size) && (dptr))
		    for ( a = 0 ; a < size ; ++a )
			{
			t	= DMEM_READ( 0, (usr_wadd+a) ) ;
			dptr[a]	= DG_WORD( t ) ;
			}
		return ( dptr ) ;
		}


		/*----------------------------------------------*/
		/*		    get_userBytes		*/
		/*----------------------------------------------*/

	static char * get_userBytes( int usr_bptr, char * dptr, int size, int nullTerm )
		{
		int		a ;
		int		c ;

		/*------------------------------------------------------*/
		/*  Copy user memory bytes to local area.		*/
		/*							*/
		/*  enter:	usr_bptr	user address of string	*/
		/*		dptr		local dest string	*/
		/*		size		max size of string	*/
		/*		nullTerm	terminate on NULL byte?	*/
		/*							*/
		/*  return:	NULL		if size or mem error,	*/
		/*		char *		else ptr to string	*/
		/*							*/
		/*  notes:	If string size exceeded then 'fname'	*/
		/*		value is truncated and NULL returned.	*/
		/*							*/
		/*		No invalid user address detection done.	*/
		/*------------------------------------------------------*/

		if ((size) && (dptr))
			{
			for ( a = 0 ; a < size ; ++a )
				{
				c = DMEM_READ( 0, ((usr_bptr+a)/2) ) ;
				if (! (a & 1))
					{ c >>= 8 ; }
				dptr[a] = (char) (c & 0xFF) ;
				if ((nullTerm) && (c == 0))
					{ return ( dptr ) ; }
				}
			if (! nullTerm)
				{ return ( dptr ) ; }
			}
		return ( NULL ) ;
		}


		/*----------------------------------------------*/
		/*		    put_userWords		*/
		/*----------------------------------------------*/

	static S_word * put_userWords( int usr_wadd, S_word * dptr, int size )
		{
		int		a ;
		S_word		t ;

		/*------------------------------------------------------*/
		/*  Copy buffer to user memory words (through user DCH).*/
		/*							*/
		/*  enter:	usr_wadd	user word address	*/
		/*		dptr		local dest word buffer	*/
		/*		size		number of words		*/
		/*							*/
		/*  return:	S_word *	dest word pointer	*/
		/*							*/
		/*  notes:	No invalid user address detection done.	*/
		/*		No byte swapping/adjusting is done.	*/
		/*------------------------------------------------------*/

		if ((size) && (dptr))
		    for ( a = 0 ; a < size ; ++a )
			{
			t = dptr[a] ;
			t = DG_WORD( t ) ;
			DMEM_WRITE( 0, (usr_wadd+a), t ) ;
			}
		return ( dptr ) ;
		}


		/*----------------------------------------------*/
		/*		    put_userBytes		*/
		/*----------------------------------------------*/

	static char * put_userBytes( int usr_bptr, char * dptr, int size )
		{
		int		a ;
		int		c ;

		/*------------------------------------------------------*/
		/*  Copy user memory bytes to local area.		*/
		/*							*/
		/*  enter:	usr_bptr	user address of string	*/
		/*		dptr		local dest string	*/
		/*		size		max size of string	*/
		/*							*/
		/*  return:	NULL		if size or mem error,	*/
		/*		char *		else ptr to string	*/
		/*							*/
		/*  notes:	If string size exceeded then 'fname'	*/
		/*		value is truncated and NULL returned.	*/
		/*							*/
		/*		No invalid user address detection done.	*/
		/*------------------------------------------------------*/

		if ((size) && (dptr))
			{
			for ( a = 0 ; a < size ; ++a )
				{
				c = DMEM_READ( 0, ((usr_bptr+a)/2) ) ;
				c = (a & 1)
					? (c & 0xFF00) | (dptr[a] & 0x00FF)
					: (c & 0x00FF) | (dptr[a] << 8) ;
				DMEM_WRITE( 0, ((usr_bptr+a)/2), c ) ;
				if (! (a & 1))
					{ c >>= 8 ; }
				dptr[ a ] = (char) (c & 0xFF) ;
				}
			return ( dptr ) ;
			}
		return ( NULL ) ;
		}


		/*----------------------------------------------*/
		/*		      get_fname			*/
		/*----------------------------------------------*/

	static char * get_fname( char * dptr, int size, int wrdOffset )
		{
		if ((dptr) && (size))
			{
			*dptr = '\0' ;
			if (get_userBytes( (dos_loc + dos_loc + wrdOffset + wrdOffset), dptr,(size-1), 1 ))
				{
				}
			strclean( dptr ) ;
			strquote( dptr ) ;
			}
		return ( NULL ) ;
		}

#define	SET_WORD( offset, value )	if (dos_osize >= offset) { DMEM_WRITE( 0, (dos_loc+offset), value ) ; }

		/*----------------------------------------------*/
		/*		      dos_gtod			*/
		/*----------------------------------------------*/

	static void dos_gtod()
		{
		time_t		ltime ;
		struct tm *	today ;

		/*  Note that there is no status word in this call!  */

		time( &ltime ) ;
		today = localtime( &ltime ) ;
		SET_WORD( 1, today->tm_hour )
		SET_WORD( 2, today->tm_min  )
		SET_WORD( 3, today->tm_sec  )
		SET_WORD( 4, today->tm_year )
		SET_WORD( 5, today->tm_mon  )
		SET_WORD( 6, today->tm_mday )
		}


		/*----------------------------------------------*/
		/*		      dos_open			*/
		/*----------------------------------------------*/

	static void dos_open()
		{
		int	a ;

		a = DOS_ERUFT ;
		if (! (DOS_fp) )
			{
			int		mode ;
			String		fname ;
			String		omode ;
			int		c ;

			fname[ 0 ] = '\0' ;
			omode[ 0 ] = '\0' ;
			c = (dos_loc + 3) ;
			c = c + c ;
			if (get_userBytes( c, fname,(sizeof(fname)-1), 1 ))
				{
				}
			mode = DMEM_READ( 0 /* no B map */, (dos_loc+2) ) ;
			/*  calculate open mode  */
			switch( (mode & (DOS_O_RDONLY | DOS_O_WRONLY | DOS_O_RDWR)) )
				{
			case DOS_O_RDONLY :
				strcat( omode, "r" ) ;
				break ;

			case DOS_O_WRONLY :
				strcat( omode, "w" ) ;
				break ;

			case DOS_O_RDWR :
			/*$$$	strcat( omode, ((mode & DOS_O_APPEND) ? "a+" : "r+") ) ;	/*  append?  */
			/*$$$	strcat( omode, ((mode & DOS_O_CREAT ) ? "a+" : "r+") ) ;	/*  create?  */
			/*$$$	strcat( omode, ((mode & DOS_O_TRUNC ) ? "w+" : "r+") ) ;	/*  truncate?*/

				strcat( omode, ((mode & DOS_O_CREAT ) ? "w+" : "r+") ) ;	/*  create?  */
				break ;

			default :
				a = DOS_ERFNM ;		/*  bad file open mode - best guess error  */
				break ;
				}
			strcat( omode, ((mode & DOS_O_RAW) ? "b" : "t") ) ;

			if (TRC_DOS_CALLS)
				{ printf( "            fname: %s,  mode: %06o  omode: %s \r\n", fname, mode, omode ) ; }

			DOS_fp = fopen( fname, omode ) ;
			a = errno ;			// (assume error, eh?)
			if (DOS_fp)
				{
				DOS_fname   = strdup( fname ) ;
				DOS_omode   = strdup( omode ) ;
				DOS_mode    = mode ;
				a           = DOS_OK ;	// Yeehah - good open!
				dos_freads  = 0 ;
				dos_fwrites = 0 ;
				}
			}
		DMEM_WRITE( 0, (dos_loc+1), a ) ;
		}


			/*------------------------------*/
			/*	  dos_close_common	*/
			/*------------------------------*/

		static int dos_close_common()
			{
			int	a ;

			// (used by DOS close call and reset routine)
			a = DOS_ERFOP ;
			if (DOS_fp)
				{
				a = fclose( DOS_fp ) ;
				if (a)
					{ a = errno ; }
				DOS_fp = NULL ;
				if (DOS_fname)
					{
					free( DOS_fname ) ;
					DOS_fname = NULL ;
					}
				if (DOS_omode)
					{
					free( DOS_omode ) ;
					DOS_omode = NULL ;
					}
				DOS_mode = 0 ;
				}
			return ( a ) ;
			}


		/*----------------------------------------------*/
		/*		      dos_close			*/
		/*----------------------------------------------*/

	static void dos_close()
		{
		int	a ;		// (for debugging)

		a = dos_close_common() ;
		DMEM_WRITE( 0, (dos_loc+1), a ) ;
		}


		/*----------------------------------------------*/
		/*		      dos_rds			*/
		/*----------------------------------------------*/

	static void dos_rds()
		{
		int		count ;
		int		actual ;
		int		result ;
		char		buffer[ DOS_MAX_BYTES ] ;	/*  (keep as char rather than S_word so fwrite() count is okay)  */


		result = DOS_ERFOP ;				/*  assume no file open  */
		count  = DMEM_READ( 0, (dos_loc + 2) ) ;
		actual = 0 ;
		if (DOS_fp)
			{
			result = DOS_ERLLI ;			/*  assume bad byte count  */
			if (count <= DOS_MAX_BYTES)
				{
				result = DOS_OK ;
				if (count > 0)
					{
					/*  Note Strobe uses strange word-oriented vs byte transfer technique,
					**  'buffer' is 'char' rather than 'word' so fwrite() counts work
					**  okay for byte count comparison;
					**  endian-ess is dependent upon platform in this case;
					**  word transfers are done since Strobe says the DOS device uses
					**  DCH transfers (which are, of course, word transfers).
					*/
					result = DOS_ERFUE ;	/*  assume read error (not EOF)  */
					actual = fread( buffer, 1, count, DOS_fp ) ;
					if (actual > 0)
						{
						dos_reads  += actual ;	// update stats
						dos_freads += actual ;
					//###	if ((actual & 0x0001) /* odd byte count? */)
					//###		{
					//###		S_word *	wp ;
					//###
					//###		/*  DG packs bytes left/right in words, so last
					//###		 *  [odd] byte should be in left byte of last word
					//###		 *  regardless of platform endian'ess.
					//###		 */
					//###
					//###		wp = (S_word *) &buffer[0] ;
					//###		*(wp + (actual >> 1) ) = (buffer[ (actual-1) ] << 8) & 0xFF00 ;
					//###		}
						put_userWords( (dos_loc + 3), (S_word *) buffer, ((actual + 1) >> 1) ) ;
						result = DOS_OK ;
						}
					else if (! actual)
						{
						result = DOS_EREOF ;	/*  0 bytes read - assume EOF  */
						}
					}
				}			}
		if (TRC_DOS_CALLS)
			{ printf( "            request: %d,  actual: %d \r\n", count, actual ) ; fflush( stdout ) ; }
		DMEM_WRITE( 0, (dos_loc + 1), result ) ;
		DMEM_WRITE( 0, (dos_loc + 2), actual ) ;
		}


		/*----------------------------------------------*/
		/*		      dos_wrs			*/
		/*----------------------------------------------*/

	static void dos_wrs()
		{
		int		count ;
		int		actual ;
		int		result ;
		char		buffer[ DOS_MAX_BYTES ] ;	/*  (keep as char rather than S_word so fwrite() count is okay)  */

		result = DOS_ERFOP ;				/*  assume no file open  */
		count  = DMEM_READ( 0, (dos_loc + 2) ) ;
		actual = 0 ;
		if (DOS_fp)
			{
			result = DOS_ERLLI ;			/*  assume bad byte count  */
			if (count <= DOS_MAX_BYTES)
				{
				result = DOS_OK ;
				if (count > 0)
					{
					/*  Note Strobe uses strange word-oriented vs byte transfer technique
					**
					**  'buffer' is 'char' rather than 'word' so fwrite() counts work
					**  okay for byte count comparison;
					**  endian-ess is dependent upon platform in this case;
					**  word transfers are done since the DOS device uses
					**  DCH transfers (which are, of course, word transfers).
					**  'get_userWords()' handles the endian-ness adjustments.
					*/
					get_userWords( (dos_loc + 3), (S_word *) buffer, ((count + 1) >> 1) ) ;
					actual = fwrite( buffer, 1, count, DOS_fp ) ;
					if (actual > 0)
						{ dos_writes += actual ; dos_fwrites += actual ; }
					if (actual != count)
						{ result = DOS_ERSPC ; }
					}
				}
			}
		if (TRC_DOS_CALLS)
			{ printf( "          request: %d,  actual: %d \r\n", count, actual ) ; }
		DMEM_WRITE( 0, (dos_loc + 1), result ) ;
		DMEM_WRITE( 0, (dos_loc + 2), actual ) ;
		}


		/*----------------------------------------------*/
		/*		      dos_system		*/
		/*----------------------------------------------*/

	static void dos_system()
		{
		String		cmd ;
		int		a ;

		cmd[ 0 ] = '\0' ;
		a = (dos_loc + 2) ;
		a = a + a ;
		if (get_userBytes( a, cmd,(sizeof(cmd)-1), 1 ))
			{
			}
		if (TRC_DOS_CALLS)
			{ printf( "            command: %s \r\n", cmd ) ; }
		/*
		** ERICD	! Privilege = Strobe is missing in .CNF file
		** ERFUE	DOS services are not available, or bad filename
		*/
		fflush( stdout ) ;
		fflush( stderr ) ;
		if (system(cmd) < 0)
			{ DMEM_WRITE( 0, (dos_loc+1), DOS_ERFUE ) ; }	/*  error of some type!  */
		}


		/*----------------------------------------------*/
		/*		     dos_feature		*/
		/*----------------------------------------------*/

	static void dos_feature()
		{
		String		fname ;

		get_fname( fname, sizeof(fname), 2 /* word */ );
		if (TRC_DOS_CALLS)
			{ printf( "            feature name: %s \r\n", fname ) ; }
		/*
		** ERFUE	no valid readable .KEY file
		** ERDLE	feature not licensed
		** ERFNM	feature does not require license
		*/
		DMEM_WRITE( 0, (dos_loc+1), DOS_ERFNM ) ;	/*  assume all features enabled  */
		}


	/*--------------------------------------------------------------*/
	/*			      dos_svc				*/
	/*--------------------------------------------------------------*/

static t_stat dos_svc (UNIT * unitp)
	{
	DEVICE * devp	= unitp->dptr ;
	DIB *	 dibp	= devp->ctxt ;
	int	a ;

	a = DMEM_READ( 0 /* no B map */, dos_loc ) ;
	if (TRC_DOS_CALLS)
		{
		char *		p ;

		p = "<illegal call>" ;
		if ( (a >= 0) && (a <= 20) )
			{ p = DOS_funcName[a] ; }
		printf( "\r\n          HawkDOS: [%2d]  %s \r\n", a, p ) ;
		}
	DMEM_WRITE( 0, (dos_loc+1), 0 ) ;		/*  assume good return	*/
	switch ( a )
		{
	case  0 :	dos_gtod() ;		break ;	/*  get system time (obsolete)  */
	case  1 :	dos_open() ;		break ;	/*  open DOS file  */
	case  2 :	dos_close() ;		break ;	/*  close DOS file  */
	case  3 :	dos_rds() ;		break ;	/*  read data  */
	case  4 :	dos_wrs() ;		break ;	/*  write data  */

//###	case  5 :	/*  open first matching filename  */
//###	case  6 :	/*  open next matching filename  */
//###	case  7 :	/*  read blocks from a file  */
//###	case  8 :	/*  write blocks  */
//###	case  9 :	/*  get file position  */
//###	case 10 :	/*  set file position  */
//###	case 11 :	/*  rename a DOS file  */
//###	case 12 :	/*  delete a DOS file  */
//###	case 13 :	/*  read line  */
//###	case 14 :	/*  write line  */
//###	case 15 :	/*  get file statistics from UFT structure  */

	case 16 :	dos_gtod() ;		break ;	/*  get system time  */
	case 17 :	dos_system() ;		break ;	/*  execute command  */
	case 18 :	dos_feature() ;		break ;	/*  check protected feature  */

//###	case 19 :	/*  create directory  */
//###	case 20 :	/*  remove directory  */

	default :	/*  huh?  */
		DMEM_WRITE( 0, (dos_loc+1), DOS_ERICD ) ;	/*  bad function  */
		}

	a = DMEM_READ( 0, (dos_loc+1) ) ;
	if (TRC_DOS_CALLS)
		{ printf( "           status: %d \r\n", a ) ; }
	DEV_SET_BZDN( dibp->mask, 0, 1 ) ;
	return ( SCPE_OK ) ;
	}


		/*----------------------------------------------*/
		/*		      dos_clr			*/
		/*----------------------------------------------*/

	static void dos_clr( DEVICE * devp )
		{
		DIB  *	dibp	= devp->ctxt ;

		sim_cancel(devp->units) ;		// cancel any outstanding delay
		DEV_SET_BZDN( dibp->mask, 0, 0 )	// clear BUSY and DONE + update interrupts
		}


		/*----------------------------------------------*/
		/*		      dos_strt			*/
		/*----------------------------------------------*/

	static void dos_strt( DEVICE * devp )
		{
		DIB  *	dibp	= devp->ctxt ;

		DEV_SET_BZDN( dibp->mask, 1, 0 )	// set BUSY, clear DONE + update interrupts
		sim_activate(devp->units,dos_delay) ;	// perform the request
		}


		/*----------------------------------------------*/
		/*		    dos_reset			*/
		/*----------------------------------------------*/

	static t_stat dos_reset( DEVICE * devp )
		{
		dos_clr( devp ) ;			// clear DOS device
		dos_close_common() ;			// close any opened file
		return ( SCPE_OK ) ;
		}


	/*--------------------------------------------------------------*/
	/*			     dos_instr				*/
	/*--------------------------------------------------------------*/

static int32 dos_instr(DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	int32		result ;
	static char * dos_cmd_name[] =
		{
		  ""					/* NIO */
		, "<ignored>"				/* DIA */
		, "<ignored>"				/* DOA */
		, "<ignored>"				/* DIB */
		, "Set request structure address"	/* DOB */
		, "Get incoming structure size"		/* DIC */
		, "Set outgoing structure size"		/* DOC */
		, ""					/* SKP */
		} ;

	IO_TRACE_INST( TRC_DOS_INST, TRC_DOS_FP )
	switch ( code )
		{
	case ioNIO:	/*  <nothing to do>  */			break ;
	case ioDIA:	/*  <nothing to do>  */			break ;
	case ioDOA:	/*  <nothing to do>  */			break ;
	case ioDIB:	/*  <nothing to do>  */			break ;
	case ioDOB:	dos_loc = AC ;				break ;
	case ioDIC:	AC	= dos_isize ;			break ;
	case ioDOC:	dos_osize = AC ;			break ;
	case ioSKP:	DEV_RETURN( SCPE_IOERR, AC ) /* (should never come here!) */
		}
	IO_TRACE_RETURN_AC( TRC_DJP_INST, TRC_DJP_FP )
	switch ( pulse )
		{
	case iopN:	/* <do nothing> */			break ;
	case iopS:	dos_strt(devp) ;			break ;
	case iopC:	dos_clr(devp) ;				break ;
	case iopP:	/* <do nothing> */			break ;
		}
	result = (dos_break << 16) | (AC & 0177777) ;
	IO_TRACE_RESULT( TRC_DOS_INST, TRC_DOS_FP, result )
	if (TRC_DOS_INST) fprintf( TRC_DOS_FP, " %s ", dos_cmd_name[code & 07] ) ;
	return ( result ) ;
	}

	/*==============================================================*/
	/*			SimH device data structures		*/
	/*==============================================================*/

	/* DOS data structures
	**
	**	dos_dev		DOS device descriptor
	**     [dev_ctx]	macro/implicitly-defined device "context" block (old SimH device information block)
	**	dos_unit	DOS unit descriptor
	**	dos_reg		DOS register list
	*/

static NEW_DEV_DIB_DEF( DOS, dos_instr )


static	UNIT dos_unit =
	{
	UDATA( dos_svc, 0, 0 ), 0
	} ;


static	REG dos_reg[] =
	{
	NEW_DEV_DG_REG_DEF( DOS )

	{ ORDATAD( LOC	, dos_loc  , 16, "location"		) },
	{ ORDATAD( OSIZE, dos_osize, 16, "input  size"		) },
	{ ORDATAD( ISIZE, dos_isize, 16, "output size"		) },
	{ DRDATAD( DELAY, dos_delay, 32, "request delay"	), PV_LEFT },
	{ DRDATAD( TRACE, dos_trace, 32, "trace/debug value"    ), PV_LEFT },

	{ HRDATAD( ENDIAN      , endian_test, 16, "endian value"       ), PV_LEFT   },
	{ DRDATAD( FILE.READS  , dos_freads , 32, "file bytes read"    ), PV_RCOMMA },
	{ DRDATAD( FILE.WRITES , dos_fwrites, 32, "file bytes written" ), PV_RCOMMA },
	{ DRDATAD( TOTAL.READS , dos_reads  , 32, "total bytes read"   ), PV_RCOMMA },
	{ DRDATAD( TOTAL.WRITES, dos_writes , 32, "total bytes written"), PV_RCOMMA },

	{ NULL }
	} ;


DEVICE dos_dev =
	{
	  "DOS"			/* device name */
	, &dos_unit		/* device unit table pointer */
	, dos_reg		/* device registers */
	, NULL			/* device modifiers */
	, 1			/* number of units */
	, 0			/* address radix */
	, 0			/* address width */
	, 0			/* address increment */
	, 0			/* data radix */
	, 0			/* data width */
	, NULL			/* exam    routine */
	, NULL			/* deposit routine */
	, &dos_reset		/* reset   routine */
	, NULL			/* boot    routine */
	, NULL			/* attach  routine */
	, NULL			/* detach  routine */
	, &dev_ctx		/* 'context' pointer */
	, (DEV_DISABLE | DEV_DIS)/* flags - initially disabled */
	, 0			/* debug control flags */
	, NULL			/* debug flag name array */
	, NULL			/* memory size change routine */
	, NULL			/* logical device name */
	} ;


/************************************************************************/
/*			      end of HAWKDOS.C				*/
/************************************************************************/
