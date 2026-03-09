/************************************************************************/
/*									*/
/*				 H A W K . C				*/
/*									*/
/************************************************************************/
/*									*/
/*		      Copyright (C) 1998-2008  SimuLogics		*/
/*			 all rights reserved worldwide			*/
/*									*/
/*	These coded instructions,  statements and  computer programs	*/
/*	contain  unpublished proprietary  information of SimuLogics,	*/
/*	and are protected by United States of America Copyright Law.	*/
/*	They may NOT be  disclosed  to  third parties, or copied, or	*/
/*	duplicated in any form, in whole or part,  without the prior	*/
/*	written consent of SimuLogics.					*/
/*									*/
/************************************************************************/


#define	_HAWK_C_

#include "renovate.h"

#include "cpu.h"
#include "dssemble.h"
#include "event.h"
#include "hawk.h"
#include "map.h"
#include "rdos.h"
#include "whstring.h"


/*  This module handles the following Strobe Data Hawk devices:
 *
 *
 *     Device  Interrupt
 *	Code      Mask		Description
 *	-----	-------		--------------------
 *	<003>			???
 *	<004>			???
 *	<005>			Hawk hyperspace area
 *	<013>	0001000		WIN interface
 *	<015>	0100000		DOS interface
 *	<021>	0400000		DSF interface
 *
 *  WARNING:	RDOS/NANOS assumes some amount of time to perform action -
 *		i.e. can't just can't (< 100 instructions) - crock in NANOS
 */

/*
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

#if	defined(PRODUCT_EMV) || defined(TARGET_MV)

	/*  Hawk boards do not emulate an MV computer!			*/

	/*==============================================================*/
	/*			    hawk_instruction			*/
	/*==============================================================*/

PUBLIC Boolean hawk_instruction( S_word inst )
	{
	inst ;				/*  (keep compiler happy)  */
	return ( FALSE ) ;
	}	/*  end of 'hawk_instruction'  */

#else



#define	HAWKDOS_DELAY	20	/*  default Hawk DOS device delay	*/
				/*  (change to 0 when NANOS fixed)	*/
#define	HAWKDSF_DELAY	20	/*  default Hawk DSF device delay	*/
#define	HAWKWCM_DELAY	20	/*  default Hawk WIN device delay	*/


	/*--------------------------------------------------------------*/
	/*			 local variables			*/
	/*--------------------------------------------------------------*/

static	S_word	dos_loc		= (S_word) -1 ;	/*  address of req blk	*/
static	S_word	dos_osize	= (S_word) -1 ;
static	S_word	dos_isize	= (S_word) -1 ;
static	int	dos_chan	= -1 ;		/*  1 file at a time	*/
						/*  (init'ed unused)	*/
static	S_word	dos_DOA		= 0 ;		/*  unknown register	*/


static	S_word	dsf_loc		= (S_word) -1 ;	/*  address of req blk	*/


	/*--------------------------------------------------------------*/
	/*			local prototypes			*/
	/*--------------------------------------------------------------*/

PRIVATE	int	hawkun1_init	( Dev_def * p				) ;
PRIVATE	int	hawkun1_term	( Dev_def * p				) ;
PRIVATE	L_word	hawkun1_instruction( Dev_def * p, S_word instr, S_word ac) ;

PRIVATE	int	hawkun2_init	( Dev_def * p				) ;
PRIVATE	int	hawkun2_term	( Dev_def * p				) ;
PRIVATE	L_word	hawkun2_instruction( Dev_def * p, S_word instr, S_word ac) ;

PRIVATE	int	hawkhyp_init	( Dev_def * p				) ;
PRIVATE	int	hawkhyp_term	( Dev_def * p				) ;
PRIVATE	L_word	hawkhyp_instruction( Dev_def * p, S_word instr, S_word ac) ;


static	int	hawkdos_function( Dev_def * devp			) ;
static	int	hawkdos_event	( Dev_def * d, Dev_unit * u		) ;
static	int	hawkdos_reset	( Dev_def * p				) ;
static	int	hawkdos_init	( Dev_def * p				) ;
static	int	hawkdos_term	( Dev_def * p				) ;
static	L_word	hawkdos_instruction( Dev_def * p, S_word instr, S_word ac) ;

PRIVATE	int	hawkdsf_event	( Dev_def * d, Dev_unit * u		) ;
PRIVATE	int	hawkdsf_reset	( Dev_def * p				) ;
PRIVATE	int	hawkdsf_init	( Dev_def * p				) ;
PRIVATE	int	hawkdsf_term	( Dev_def * p				) ;
PRIVATE	L_word	hawkdsf_instruction( Dev_def * p, S_word instr, S_word ac) ;
PRIVATE int	hawkdsf_function( void					) ;

PRIVATE	int	hawkwcm_event	( Dev_def * d, Dev_unit * u		) ;
PRIVATE	int	hawkwcm_reset	( Dev_def * p				) ;
PRIVATE	int	hawkwcm_init	( Dev_def * p				) ;
PRIVATE	int	hawkwcm_term	( Dev_def * p				) ;
PRIVATE	L_word	hawkwcm_instruction( Dev_def * p, S_word instr, S_word ac) ;
PRIVATE int	hawkwcm_function( void					) ;



	/*==============================================================*/
	/*			     hawkun1_dev			*/
	/*==============================================================*/

PUBLIC Dev_def hawkun1_dev =
	{
	"HawkUN1",			/*  device file name		*/
	   003,				/*  device code			*/
	000000,				/*  hardware interrupt mask	*/
	0,				/*  internal busy/done/intr bit	*/
	NULL,				/*  pointer to unit table	*/
	0,				/*  how many unit tables?	*/
	0,				/*  device flags		*/
	NULL,				/*  register info pointer	*/
	hawkun1_init,			/*  device init routine		*/
	hawkun1_term,			/*  device term routine		*/
	NULL,				/*  device reset routine	*/
	NULL,				/*  attach file to device	*/
	NULL,				/*  detach file from device	*/
	NULL,				/*  boot-from-device routine	*/
	hawkun1_instruction,		/*  instruction handler routine	*/
	0,				/*  async flag			*/
	NULL,				/*  async routine		*/
	RET_OK,				/*  default result code		*/
	FALSE,				/*  default debug status	*/
	0				/*  default "break-on-error"	*/
	} ;


	/*--------------------------------------------------------------*/
	/*			     hawkun1_init			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkun1_init( Dev_def * devp )
	{
	_WH_UNUSED_( devp )
	return ( RET_OK ) ;
	}	/*  end of 'hawkun1_init'  */


	/*--------------------------------------------------------------*/
	/*			      hawkun1_term			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkun1_term( Dev_def * devp )
	{
	_WH_UNUSED_( devp )
	return ( RET_OK ) ;
	}	/*  end of 'hawkun1_term'  */


	/*--------------------------------------------------------------*/
	/*			  hawkun1_instruction			*/
	/*--------------------------------------------------------------*/

PRIVATE L_word hawkun1_instruction( Dev_def * devp, S_word instr, S_word ac )
	{
	int		ourResult ;

	ourResult = DEV_RESULT( devp ) ;
	DEV_TRACE_INST( devp )

	switch ( (instr >> 8) & 0x07 )
		{
	case 0:	/*	NIO	*/
		break ;

	case 1:	/*	DIA	*/
		ac = IO_NO_REGISTER ;		/*  return non-existant data	*/
		break ;

	case 2:	/*	DOA	*/
		break ;

	case 3:	/*	DIB	*/
		ac = IO_NO_REGISTER ;		/*  return non-existant data	*/
		break ;

	case 4:	/*	DOB	*/
		break ;

	case 5:	/*	DIC	*/
		ac = IO_NO_REGISTER ;		/*  return non-existant data	*/
		break ;

	case 6:	/*	DOC	*/
        	break ;

	case 7:	/*	SKPxx DOSDEV	*/
		DEV_RETURN( RET_IO_INSTRUCTION, 0 )	/*  shouldn't come here!  */
		}

	DEV_TRACE_RETURN_AC( devp )

	switch ( (instr >> 6) & 0x03 )
		{
	case 0:	/*  -  */
		break ;

	case 1:	/*  S  */
		break ;

	case 2:	/*  C  */
		break ;

	case 3:	/*  P  */
		break ;
		}

	DEV_TRACE_RESULT( devp, ourResult )
	DEV_RETURN( ourResult, ac ) ;
	}	/*  end of 'hawkun1_instruction'  */

	/*==============================================================*/
	/*			     hawkun2_dev			*/
	/*==============================================================*/

PUBLIC Dev_def hawkun2_dev =
	{
	"HawkUN2",			/*  device file name		*/
	   003,				/*  device code			*/
	000000,				/*  hardware interrupt mask	*/
	0,				/*  internal busy/done/intr bit	*/
	NULL,				/*  pointer to unit table	*/
	0,				/*  how many unit tables?	*/
	0,				/*  device flags		*/
	NULL,				/*  register info pointer	*/
	hawkun2_init,			/*  device init routine		*/
	hawkun2_term,			/*  device term routine		*/
	NULL,				/*  device reset routine	*/
	NULL,				/*  attach file to device	*/
	NULL,				/*  detach file from device	*/
	NULL,				/*  boot-from-device routine	*/
	hawkun2_instruction,		/*  instruction handler routine	*/
	0,				/*  async flag			*/
	NULL,				/*  async routine		*/
	RET_OK,				/*  default result code		*/
	FALSE,				/*  default debug status	*/
	0				/*  default "break-on-error"	*/
	} ;


	/*--------------------------------------------------------------*/
	/*			     hawkun2_init			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkun2_init( Dev_def * devp )
	{
	_WH_UNUSED_( devp )
	return ( RET_OK ) ;
	}	/*  end of 'hawkun2_init'  */


	/*--------------------------------------------------------------*/
	/*			      hawkun2_term			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkun2_term( Dev_def * devp )
	{
	_WH_UNUSED_( devp )
	return ( RET_OK ) ;
	}	/*  end of 'hawkun2_term'  */


	/*--------------------------------------------------------------*/
	/*			  hawkun2_instruction			*/
	/*--------------------------------------------------------------*/

PRIVATE L_word hawkun2_instruction( Dev_def * devp, S_word instr, S_word ac )
	{
	int		ourResult ;

	ourResult = DEV_RESULT( devp ) ;
	DEV_TRACE_INST( devp )

	switch ( (instr >> 8) & 0x07 )
		{
	case 0:	/*	NIO	*/
		break ;

	case 1:	/*	DIA	*/
		ac = IO_NO_REGISTER ;		/*  return non-existant data	*/
		break ;

	case 2:	/*	DOA	*/
		break ;

	case 3:	/*	DIB	*/
		ac = IO_NO_REGISTER ;		/*  return non-existant data	*/
		break ;

	case 4:	/*	DOB	*/
		break ;

	case 5:	/*	DIC	*/
		ac = IO_NO_REGISTER ;		/*  return non-existant data	*/
		break ;

	case 6:	/*	DOC	*/
        	break ;

	case 7:	/*	SKPxx DOSDEV	*/
		DEV_RETURN( RET_IO_INSTRUCTION, 0 )	/*  shouldn't come here!  */
		}

	DEV_TRACE_RETURN_AC( devp )

	switch ( (instr >> 6) & 0x03 )
		{
	case 0:	/*  -  */
		break ;

	case 1:	/*  S  */
		break ;

	case 2:	/*  C  */
		break ;

	case 3:	/*  P  */
		break ;
		}

	DEV_TRACE_RESULT( devp, ourResult )
	DEV_RETURN( ourResult, ac ) ;
	}	/*  end of 'hawkun2_instruction'  */

	/*==============================================================*/
	/*			     hawkhyp_dev			*/
	/*==============================================================*/

PUBLIC Dev_def hawkhyp_dev =
	{
	"HawkHYP",			/*  device file name		*/
	   005,				/*  device code			*/
	000000,				/*  hardware interrupt mask	*/
	0,				/*  internal busy/done/intr bit	*/
	NULL,				/*  pointer to unit table	*/
	0,				/*  how many unit tables?	*/
	0,				/*  device flags		*/
	NULL,				/*  register info pointer	*/
	hawkhyp_init,			/*  device init routine		*/
	hawkhyp_term,			/*  device term routine		*/
	NULL,				/*  device reset routine	*/
	NULL,				/*  attach file to device	*/
	NULL,				/*  detach file from device	*/
	NULL,				/*  boot-from-device routine	*/
	hawkhyp_instruction,		/*  instruction handler routine	*/
	0,				/*  async flag			*/
	NULL,				/*  async routine		*/
	RET_OK,				/*  default result code		*/
	FALSE,				/*  default debug status	*/
	0				/*  default "break-on-error"	*/
	} ;


	/*--------------------------------------------------------------*/
	/*			     hawkhyp_init			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkhyp_init( Dev_def * devp )
	{
	/*  init any hyperspace locations needed in here  */

	_WH_UNUSED_( devp )
	return ( RET_OK ) ;
	}	/*  end of 'hawkhyp_init'  */


	/*--------------------------------------------------------------*/
	/*			      hawkhyp_term			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkhyp_term( Dev_def * devp )
	{
	_WH_UNUSED_( devp )
	return ( RET_OK ) ;
	}	/*  end of 'hawkhyp_term'  */


	/*  [define hyperspace structure in here someday...]  */


	/*--------------------------------------------------------------*/
	/*			  hawkhyp_instruction			*/
	/*--------------------------------------------------------------*/

PRIVATE L_word hawkhyp_instruction( Dev_def * devp, S_word instr, S_word ac )
	{
	int		ourResult ;

	ourResult = DEV_RESULT( devp ) ;
	DEV_TRACE_INST( devp )

	/*  hyperspace handling  */

	switch ( instr )
		{
	case 075705 :	/*  DIBP 3,5	peek in hyperspace  */
			break ;

	case 076305 :	/*  DOBP 3,5	poke in hyperspace  */
			break ;
		}

	DEV_TRACE_RESULT( devp, ourResult )
	DEV_RETURN( ourResult, ac ) ;
	}	/*  end of 'hawkhyp_instruction'  */

	/****************************************************************/
	/*			D O S    d e v i c e			*/
	/****************************************************************/

/*

Notes:
	- Data Channel map A used (if active) for parameter passing purposes.
	- Word transfers to/from user data area are performed (rather than
	  byte transfers).
	- BUSY/DONE flags and Interrupt system supported.
	- event delay may be used for non-instantaneous function handling.
	- dev register devResult supported
	- dev register devErrBrk supported
	- dev register filename shows current native file name
	- dev register omode shows current native file open mode (stream mode)
	- all "check protected feature" requests are honoured.
	- 'system()' call used by 'Execute command' handler
	- get date/time call # 0 does not return status value
	- file names are 'strquote()'ed and 'strclean()'ed
	- max transfer of 8186 bytes done per Strobe documentation

Warnings:
	- File must be closed by user program(!)
	- no detection of DCH transfer errors exists(!)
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

static	FILE *	DOS_fp		= NULL ;
static	char *	DOS_fname	= NULL ;
static	char *	DOS_omode	= NULL ;
static	int	DOS_mode	=    0 ;



#define	HWK_DEBUG( x )		(DEV_DEBUG(devp) & (1 << (x)))
#define	HWK_DEBUG_FP( dp )	(stderr)


		/*  device trace/debug word bit definitions...  */


#define	HWK_TRC_INSTRUCTIONS	0		/*  trace all I/O instructions	*/
#define	HWK_TRC_NOSKIP		1		/*  trace non-skip I/O inst's	*/
						/* <for future use and standards> */
#define	HWK_TRC_CALLS		2		/*  trace function calls	*/
#define	HWK_TRC_XFERS		3		/*  trace OS I/O transfers	*/
#define	HWK_TRC_DATA		4		/*  trace data values		*/



#include <sys/types.h>		/*  for various time definitions  */
#include <sys/timeb.h>


		/*----------------------------------------------*/
		/*		    get_userWords		*/
		/*----------------------------------------------*/

	static S_word * get_userWords( int usr_wadd, S_word * dptr, int size )
		{
		int		a ;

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

		if ( (size) && (dptr) )
		    for ( a = 0 ; a < size ; ++a )
			{
			dptr[ a ] = (RD_DMEM( (usr_wadd+a) ) & 0xFFFF) ;
			}
		return ( dptr ) ;
		}	/*  end of 'get_userWords'  */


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

		if ( (size) && (dptr) )
			{
			for ( a = 0 ; a < size ; ++a )
				{
				c = RD_DMEM( ((usr_bptr+a)/2) ) ;
				if ( ! (a & 1)  )
					{
					c >>= 8 ;
					}
				dptr[ a ] = (char) (c & 0xFF) ;
				if ( (nullTerm) && (c == 0) )
					{
					return ( dptr ) ;
					}
				}
			if ( ! (nullTerm) )
				{
				return ( dptr ) ;
				}
			}
		return ( NULL ) ;
		}	/*  end of 'get_userBytes'  */


		/*----------------------------------------------*/
		/*		    put_userWords		*/
		/*----------------------------------------------*/

	static S_word * put_userWords( int usr_wadd, S_word * dptr, int size )
		{
		int		a ;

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

		if ( (size) && (dptr) )
		    for ( a = 0 ; a < size ; ++a )
			{
			WR_DMEM( (usr_wadd+a) ) = (dptr[ a ] & 0xFFFF) ;
			}
		return ( dptr ) ;
		}	/*  end of 'put_userWords'  */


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

		if ( (size) && (dptr) )
			{
			for ( a = 0 ; a < size ; ++a )
				{
				c = RD_DMEM( ((usr_bptr+a)/2) ) ;
				if ( a & 1 )
					{
					c = (c & 0xFF00) | (dptr[a] & 0x00FF) ;
					}
				else
					{
					c = (c & 0x00FF) | (dptr[a] << 8) ;
					}
				WR_DMEM( ((usr_bptr+a)/2) ) = (S_word) c ;
				if ( ! (a & 1)  )
					{
					c >>= 8 ;
					}
				dptr[ a ] = (char) (c & 0xFF) ;
				}
			return ( dptr ) ;
			}
		return ( NULL ) ;
		}	/*  end of 'put_userBytes'  */


		/*----------------------------------------------*/
		/*		      get_fname			*/
		/*----------------------------------------------*/

	static char * get_fname( char * dptr, int size, int wrdOffset )
		{
		if ( (dptr) && (size) )
			{
			*dptr = '\0' ;
			if ( get_userBytes( (dos_loc + dos_loc + wrdOffset + wrdOffset), dptr,(size-1), 1 ) )
				{
				}
			strclean( dptr ) ;
			strquote( dptr ) ;
			}
		return ( NULL ) ;
		}	/*  end of 'get_fname'  */


	/*--------------------------------------------------------------*/
	/*			    hawkdos_function			*/
	/*--------------------------------------------------------------*/

static int hawkdos_function( Dev_def * devp )
	{
	int		a ;

	a = RD_DMEM( dos_loc ) ;
	if ( HWK_DEBUG(HWK_TRC_CALLS) )
		{
		char *		p ;

		p = "<illegal call>" ;
		if ( (a >= 0) && (a <= 20) )
			{
			p = DOS_funcName[a] ;
			}
		printf( "\n  HAWKDOS: %s \n", p ) ;
		}
	WR_DMEM( (dos_loc+1) ) = 0 ;		/*  assume good return	*/
	switch ( RD_DMEM(dos_loc) )
		{
	case 0 :	/*  get system time (obsolete)  */
		{
		time_t		ltime ;
		struct tm *	today ;

		/*  Note that there is no status word in this call!  */

		time( &ltime ) ;
		today = localtime( &ltime ) ;

#define	SET_WORD( offset, value )	if ( dos_osize >= offset ) { WR_DMEM( (dos_loc+offset) ) = (S_word) value ; }

		SET_WORD( 1, today->tm_hour )
		SET_WORD( 2, today->tm_min )
		SET_WORD( 3, today->tm_sec )
		SET_WORD( 4, today->tm_year )
		SET_WORD( 5, today->tm_mon )
		SET_WORD( 6, today->tm_mday )
		}
		break ;

	case 1 :	/*  open DOS file  */
		a = DOS_ERUFT ;
		if ( ! (DOS_fp) )
			{
			int		mode ;
			String		fname ;
			String		omode ;
			int		c ;


			fname[ 0 ] = '\0' ;
			omode[ 0 ] = '\0' ;
			c = (dos_loc + 3) ;
			c = c + c ;
			if ( get_userBytes( c, fname,(sizeof(fname)-1), 1 ) )
				{
				}
			mode = RD_DMEM( (dos_loc+2) ) ;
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

			if ( HWK_DEBUG(HWK_TRC_CALLS) )
				{
				printf( "  fname: %s,  mode: %06o  omode: %s \n", fname, mode, omode ) ;
				}

			DOS_fp = fopen( fname, omode ) ;
			if ( DOS_fp )
				{
				DOS_fname = strdup( fname ) ;
				DOS_omode = strdup( omode ) ;
				DOS_mode  = mode ;
				a = DOS_OK ;
				}
			else
				{
				a = errno ;
				}
			}
		WR_DMEM( (dos_loc+1) ) = a ;
		break ;

	case 2 :	/*  close DOS file  */
		a = DOS_ERFOP ;
		if ( DOS_fp )
			{
			a = fclose( DOS_fp ) ;
			if ( a )
				{
				a = errno ;
				}
			DOS_fp = NULL ;
			if ( DOS_fname )
				{
				free( DOS_fname ) ;
				DOS_fname = NULL ;
				}
			if ( DOS_omode )
				{
				free( DOS_omode ) ;
				DOS_omode = NULL ;
				}
			DOS_mode = 0 ;
			}
		WR_DMEM( (dos_loc+1) ) = a ;
		break ;

	case 3 :	/*  read data  */
		{
		int		count ;
		int		actual ;
		int		result ;
		char		buffer[ DOS_MAX_BYTES ] ;	/*  (keep as char rather than S_word so fwrite() count is okay)  */


		result = DOS_ERFOP ;				/*  assume no file open  */
		count  = RD_DMEM( (dos_loc + 2) ) ;
		actual = 0 ;
		if ( DOS_fp )
			{
			result = DOS_ERLLI ;			/*  assume bad byte count  */
			if ( count <= DOS_MAX_BYTES )
				{
				result = DOS_OK ;
				if ( count > 0 )
					{
					/*  Note Strobe uses strange word-oriented vs byte transfer technique,  */
					/*  'buffer' is 'char' rather than 'word' so fwrite() counts work
					 *  okay for byte count comparison;
					 *  endian-ess is dependent upon platform in this case;
					 *  word transfers are done since Strobe says the DOS device uses
					 *  DCH transfers (which are, of course, word transfers).
					 */
					result = DOS_ERFUE ;	/*  assume read error (not EOF)  */
					actual = fread( buffer, 1, count, DOS_fp ) ;
					if ( actual > 0 )
						{
						if ( (actual & 0x0001) /* odd byte count? */ )
							{
							S_word *	wp ;

							/*  DG packs bytes left/right in words, so last
							 *  [odd] byte should be in left byte of last word
							 *  regardless of platform endian'ess.
							 */

							wp = (S_word *) &buffer[0] ;
							*(wp + (actual >> 1) ) = (buffer[ (actual-1) ] << 8) & 0xFF00 ;
							}
						put_userWords( (dos_loc + 3), (S_word *) buffer, ((actual + 1) >> 1) ) ;
						result = DOS_OK ;
						}
					else if ( ! (actual) )
						{
						result = DOS_EREOF ;	/*  0 bytes read - assume EOF  */
						}
					}
				}			}
		if ( HWK_DEBUG(HWK_TRC_CALLS) )
			{
			printf( "  request: %d,  actual: %d \n", count, actual ) ;
			fflush( stdout ) ;
			}
		WR_DMEM( (dos_loc + 1) ) = (S_word) result ;
		WR_DMEM( (dos_loc + 2) ) = (S_word) actual ;
		}
		break ;

	case 4 :	/*  write data  */
		{
		int		count ;
		int		actual ;
		int		result ;
		char		buffer[ DOS_MAX_BYTES ] ;	/*  (keep as char rather than S_word so fwrite() count is okay)  */

		result = DOS_ERFOP ;				/*  assume no file open  */
		count  = RD_DMEM( (dos_loc + 2) ) ;
		actual = 0 ;
		if ( DOS_fp )
			{
			result = DOS_ERLLI ;			/*  assume bad byte count  */
			if ( count <= DOS_MAX_BYTES )
				{
				result = DOS_OK ;
				if ( count > 0 )
					{
					/*  Note Strobe uses strange word-oriented vs byte transfer technique,  */
					/*  'buffer' is 'char' rather than 'word' so fwrite() counts work
					 *  okay for byte count comparison;
					 *  endian-ess is dependent upon platform in this case;
					 *  word transfers are done since Strobe says the DOS device uses
					 *  DCH transfers (which are, of course, word transfers).
					 */
					get_userWords( (dos_loc + 3), (S_word *) buffer, ((count + 1) >> 1) ) ;
					actual = fwrite( buffer, 1, count, DOS_fp ) ;
					if ( actual != count )
						{
						result = DOS_ERSPC ;
						}
					}
				}
			}
		if ( HWK_DEBUG(HWK_TRC_CALLS) )
			{
			printf( "  request: %d,  actual: %d \n", count, actual ) ;
			fflush( stdout ) ;
			}
		WR_DMEM( (dos_loc + 1) ) = (S_word) result ;
		WR_DMEM( (dos_loc + 2) ) = (S_word) actual ;
		}
		break ;

	case 5 :	/*  open first matching filename  */
	case 6 :	/*  open next matching filename  */
	case 7 :	/*  read blocks from a file  */
	case 8 :	/*  write blocks  */
	case 9 :	/*  get file position  */
	case 10 :	/*  set file position  */
	case 11 :	/*  rename a DOS file  */
	case 12 :	/*  delete a DOS file  */
	case 13 :	/*  read line  */
	case 14 :	/*  write line  */
	case 15 :	/*  get file statistics from UFT structure  */
		WR_DMEM( (dos_loc+1) ) = DOS_ERICD ;	/*  not yet implemented  */
		break ;

	case 16 :	/*  get system time  */
		{
		time_t		ltime ;
		struct tm *	today ;

		/*  This call has a returned status word (unlike call # 0)  */
		
		time( &ltime ) ;
		today = localtime( &ltime ) ;

#define	SET_WORD( offset, value )	if ( dos_osize >= offset ) { WR_DMEM( (dos_loc+offset) ) = (S_word) value ; }

		SET_WORD( 2, today->tm_hour )
		SET_WORD( 3, today->tm_min )
		SET_WORD( 4, today->tm_sec )
		SET_WORD( 5, today->tm_year )
		SET_WORD( 6, today->tm_mon )
		SET_WORD( 7, today->tm_mday )
		}
		break ;

	case 17 :	/*  execute command  */
		{
		String		cmd ;
		int		a ;

		cmd[ 0 ] = '\0' ;
		a = (dos_loc + 2) ;
		a = a + a ;
		if ( get_userBytes( a, cmd,(sizeof(cmd)-1), 1 ) )
			{
			}
		if ( HWK_DEBUG(HWK_TRC_CALLS) )
			{
			printf( "  command: %s \n", cmd ) ;
			}
		/*
		 * ERICD	! Privilege = Strobe is missing in .CNF file
		 * ERFUE	DOS services are not available, or bad filename
		 */
		flushall() ;
		if ( system(cmd) < 0 )
			{
			WR_DMEM( (dos_loc+1) ) = DOS_ERFUE ;	/*  error of some type!  */
			}
		}
		break ;

	case 18 :	/*  check protected feature  */
		{
		String		fname ;

		get_fname( fname, sizeof(fname), 2 /* word */ );
		if ( HWK_DEBUG(HWK_TRC_CALLS) )
			{
			printf( "  feature name: %s \n", fname ) ;
			}
		/*
		 * ERFUE	no valid readable .KEY file
		 * ERDLE	feature not licensed
		 * ERFNM	feature does not require license
		 */
		WR_DMEM( (dos_loc+1) ) = DOS_ERFNM ;	/*  assume all features enabled  */
		}
		break ;

	case 19 :	/*  create directory  */
	case 20 :	/*  remove directory  */
	default :	/*  huh?  */
		WR_DMEM( (dos_loc+1) ) = DOS_ERICD ;	/*  bad function  */
		break ;
		}
	a = RD_DMEM( (dos_loc+1) ) ;
	if ( HWK_DEBUG(HWK_TRC_CALLS) )
		{
		printf( "  status: %d \n", a ) ;
		fflush( stdout ) ;
		}
	return ( a ) ;
	}	/*  end of 'hawkdos_function'  */


	/*--------------------------------------------------------------*/
	/*			      hawkdos_unit			*/
	/*--------------------------------------------------------------*/

static Dev_unit hawkdos_unit =
	{
	NULL,				/*  device def table pointer	*/
					/*  (io_init fills this in)	*/
	NULL,				/*  event chain link		*/
	hawkdos_event,			/*  event handler		*/
	NULL,				/*  file name pointer		*/
	NULL,				/*  file's FILE *		*/
	0,				/*  file pointer or position	*/
	0,				/*  flags			*/
	0,				/*  internal time left info	*/
	HAWKDOS_DELAY,			/*  event delay after start	*/
	0,				/*  used as output buffer	*/
	0,				/*  unused			*/
	0,
	0,
	0,
	NULL				/*  unit-specific data struct	*/
	} ;


	/*--------------------------------------------------------------*/
	/*			       hawkdos_regs			*/
	/*--------------------------------------------------------------*/

static Reg_def hawkdos_regs [] =
	REG_BEGIN

	REG_LWORD(	gblBusy,	dev_busy,	 2,	0	)
	REG_LWORD(	gblDone,	dev_done,	 2,	0	)
	REG_LWORD(	gblInt,		dev_intr,	 2,	0	)
	REG_LWORD(	gblMask,	dev_mask,	 2,	0	)

	REG_H_LWORD(	devBit,		hawkdos_dev.intbit			)
	REG_LWORD(	devBusy,	dev_busy,	2,	-1 /*init sets*/)
	REG_O_INT(	devCode,	hawkdos_dev.code			)
	REG_D_INT(	debug		, hawkdos_dev.debug			)
	REG_LWORD(	devDone,	dev_done,	2,	-1 /*init sets*/)
	REG_BOOLEAN(	devErrBrk,	hawkdos_dev.error_break		)
	REG_H_LWORD(	devFlags,	hawkdos_dev.flags			)
	REG_LWORD(	devIntr,	dev_intr,	2,	-1 /*init sets*/)
	REG_O_INT(	devMask,	hawkdos_dev.mask			)
	REG_D_INT(	devResult,	hawkdos_dev.result			)
	REG_D_INT(	devUnits,	hawkdos_dev.unit_count		)

	REG_O_SWORD(	loc,		dos_loc				)
	REG_O_SWORD(	iSize,		dos_isize			)
	REG_O_SWORD(	oSize,		dos_osize			)
	REG_STRPTR(	filename	, DOS_fname			)
	REG_STRPTR(	oMode		, DOS_omode			)
	REG_O_INT(	mode		, DOS_mode			)
	REG_D_INT(	delay		, hawkdos_unit.delay		)
	REG_END


	/*==============================================================*/
	/*			     hawkdos_dev			*/
	/*==============================================================*/

PUBLIC Dev_def hawkdos_dev =
	{
	"HawkDOS",		/*  device file name		*/
	   015,			/*  device code			*/
        0100000,		/*  hardware interrupt mask	*/
	-1,			/*  internal busy/done/intr bit	*/
	&hawkdos_unit,		/*  pointer to unit table	*/
	1,			/*  how many unit tables max?	*/
	0,			/*  device flags		*/
	&hawkdos_regs[0],	/*  register info pointer	*/
	hawkdos_init,		/*  device init routine		*/
	hawkdos_term,		/*  device term routine		*/
	hawkdos_reset,		/*  device reset routine	*/
	NULL,			/*  attach file to device	*/
	NULL,			/*  detach file from device	*/
	NULL,			/*  boot-from-device routine	*/
	hawkdos_instruction,	/*  instruction handler routine	*/
	0,			/*  async flag			*/
	NULL,			/*  async event routine		*/
	RET_OK,			/*  default result code		*/
	0,			/*  default debug status	*/
	0,			/*  default break-on-error flag	*/
	NULL,			/*  controller-specific info	*/
	NULL,			/*  log subsystem info pointer	*/
	NULL			/*  multi-task/thread info ptr	*/
	} ;


	/*--------------------------------------------------------------*/
	/*			     hawkdos_reset			*/
	/*--------------------------------------------------------------*/

static int hawkdos_reset( Dev_def * devp )
	{
	/*  Reset HawkDOS device  */

	DEV_CLEAR_BUSY( devp )
	DEV_CLEAR_DONE( devp )
	DEV_UPDATE_INTR
	return ( RET_OK ) ;
	}	/*  end of 'hawkdos_reset'  */


	/*--------------------------------------------------------------*/
	/*			     hawkdos_init			*/
	/*--------------------------------------------------------------*/

static int hawkdos_init( Dev_def * devp )
	{
	if ( devp->unit_count != 1 )
		{
		init_error( "%s has invalid unit count", devp->name ) ;
		}
	if ( devp->units == NULL )
		{
		init_error( "%s has a NULL 'units' pointer", devp->name ) ;
		}
	hawkdos_reset( devp ) ;
	return ( RET_OK ) ;
	}	/*  end of 'hawkdos_init'  */


	/*--------------------------------------------------------------*/
	/*			      hawkdos_term			*/
	/*--------------------------------------------------------------*/

static int hawkdos_term( Dev_def * devp )
	{
	hawkdos_reset( devp ) ;
	EVENT_CANCEL( devp->units ) ;
	io_close_file( devp ) ;
	return ( RET_OK ) ;
	}	/*  end of 'hawkdos_term'  */


	/*--------------------------------------------------------------*/
	/*			      hawkdos_event			*/
	/*--------------------------------------------------------------*/

static int hawkdos_event( Dev_def * devp, Dev_unit * unitp )
	{
	int		ioResult ;
	int		a ;

	_WH_UNUSED_( unitp )			/*  keep compiler quiet	*/
	a = hawkdos_function( devp ) ;
	DEV_CLEAR_BUSY( devp )
	DEV_SET_DONE( devp )
	DEV_UPDATE_INTR

	ioResult= DEV_RESULT( devp ) ;
	DEV_CLEAR_BUSY( devp )			/*  clear BUSY		*/
	DEV_SET_DONE( devp )			/*  set DONE		*/
	DEV_UPDATE_INTR				/*  update intrp status	*/

	if ( a != DOS_OK)
		{
		/*  some type of error occurred so set global error	*/
		/*  flag and check for the errorBreak being set...	*/

		if ( DEV_ERROR_BREAK(devp) )
		    if ( ioResult == RET_OK )
			{
			ioResult = RET_IO_ERROR ;
			}
		}
	return ( ioResult ) ;
	}	/*  end of 'hawkdos_event'  */


	/*--------------------------------------------------------------*/
	/*			  hawkdos_instruction			*/
	/*--------------------------------------------------------------*/

static L_word hawkdos_instruction( Dev_def * devp, S_word instr, S_word ac )
	{
	int		ioResult ;

	ioResult= DEV_RESULT( devp ) ;
	IO_TRACE_INST( HWK_DEBUG(HWK_TRC_INSTRUCTIONS), HWK_DEBUG_FP(devp) )

	switch ( (instr >> 8) & 0x07 )
		{
	case 0:	/*	NIO	*/
		break ;

	case 1:	/*	DIA	*/
		ac = (S_word) dos_DOA ;
		break ;

	case 2:	/*	DOA	*/
		dos_DOA = ac ;
		break ;

	case 3:	/*	DIB	*/
		break ;

	case 4:	/*	DOB	*/
		dos_loc = ac ;			/*  set address of DOS request structure  */
		break ;

	case 5:	/*	DIC	*/
		ac = (S_word) dos_isize ;	/*  get incoming structure size  */
		break ;

	case 6:	/*	DOC	*/
		dos_osize = ac ;		/*  set outgoing structure size  */
        	break ;

	case 7:	/*	SKPxx DSK	*/
		DEV_RETURN( RET_IO_INSTRUCTION, 0 )		/*  shouldn't come here in this rev!  */
								/*  <future rev may use code like this...>
								 */
		switch ( ( inst >> 6) & 0x03 )
			{
		case 0:	/* BN */  ac = (S_word) ((DEV_IS_BUSY(devp))? 1 : 0) ;	break ;
		case 1:	/* BZ */  ac = (S_word) ((DEV_IS_BUSY(devp))? 0 : 1) ;	break ;
		case 2:	/* DN */  ac = (S_word) ((DEV_IS_DONE(devp))? 1 : 0) ;	break ;
		case 3:	/* DZ */  ac = (S_word) ((DEV_IS_DONE(devp))? 0 : 1) ;	break ;
			}
		IO_TRACE_RETURN_AC( HWK_DEBUG(HWK_TRC_INSTRUCTIONS), HWK_DEBUG_FP(devp) )
		DEV_RETURN( RET_IO_INSTRUCTION /* ioResult */, ac ) ;
		}

	IO_TRACE_RETURN_AC( HWK_DEBUG(HWK_TRC_INSTRUCTIONS), HWK_DEBUG_FP(devp) )

	switch ( (instr >> 6) & 0x03 )
		{
	case 0:	/*  -  */
		break ;

	case 1:	/*  S  */
		DEV_SET_BUSY( devp )   /*  set busy  */
		DEV_UPDATE_INTR
		if ( devp->units[0].delay == 0 )
			{
			/*  no delays for any request so no post-processing required...
			 *  and no event queue entry required - handle request immediately!
			 */
			DEV_RETURN( hawkdos_event(devp,devp->units), ac )
			}

                /*  delay is non-zero, so queue event  */

		EVENT_ACTIVATE( devp->units, devp->units[0].delay )
		break ;

	case 2:	/*  C  */
		hawkdos_reset( devp ) ;
		break ;

	case 3:	/*  P  */
		break ;
		}

	IO_TRACE_RESULT( HWK_DEBUG(HWK_TRC_INSTRUCTIONS), HWK_DEBUG_FP(devp), ioResult )
	DEV_TRACE_RESULT( devp, ioResult )
	DEV_RETURN( ioResult, ac ) ;
	}	/*  end of 'hawkdos_instruction'  */

	/*--------------------------------------------------------------*/
	/*			       hawkdsf_regs			*/
	/*--------------------------------------------------------------*/

PRIVATE Reg_def hawkdsf_regs [] =
	REG_BEGIN
	REG_H_LWORD(	devBit,		hawkdsf_dev.intbit				)
	REG_LWORD(	devBusy,	dev_busy,		 2,	-1 /*init sets*/)
	REG_O_INT(	devCode,	hawkdsf_dev.code				)
	REG_BOOLEAN(	devDebug,	hawkdsf_dev.debug				)
	REG_LWORD(	devDone,	dev_done,		 2,	-1 /*init sets*/)
	REG_H_LWORD(	devFlags,	hawkdsf_dev.flags				)
	REG_H_LWORD(	devIntr,	dev_intr					)
	REG_O_INT(	devMask,	hawkdsf_dev.mask				)
	REG_D_INT(	devResult,	hawkdsf_dev.result				)
	REG_O_SWORD(	loc,		dsf_loc						)
	REG_END


	/*--------------------------------------------------------------*/
	/*			      hawkdsf_unit			*/
	/*--------------------------------------------------------------*/

PRIVATE Dev_unit hawkdsf_unit =
	{
	NULL,				/*  device def table pointer	*/
					/*  (io_init fills this in)	*/
	NULL,				/*  event chain link		*/
	hawkdsf_event,			/*  event handler		*/
	NULL,				/*  file name pointer		*/
	NULL,				/*  file's FILE *		*/
	0,				/*  file pointer or position	*/
	0,				/*  flags			*/
	0,				/*  internal time left info	*/
	HAWKDSF_DELAY,			/*  event delay after start	*/
	0,				/*  used as output buffer	*/
	0,				/*  unused			*/
	0,				/*  unused			*/
	0,				/*  unused			*/
	0,				/*  unused			*/
	NULL				/*  unit-specific data struct	*/
	} ;


	/*==============================================================*/
	/*			    hawkdsf_dev				*/
	/*==============================================================*/

PUBLIC Dev_def hawkdsf_dev =
	{
	"HawkDSF",			/*  device file name		*/
	   021,				/*  device code			*/
	040000,	/* (?) */		/*  hardware interrupt mask	*/
	-1L,				/*  internal busy/done/intr bit	*/
	&hawkdsf_unit,			/*  pointer to unit table	*/
	1,				/*  how many unit tables?	*/
	0,				/*  device flags		*/
	&hawkdsf_regs,			/*  register info pointer	*/
	hawkdsf_init,			/*  device init routine		*/
	hawkdsf_term,			/*  device term routine		*/
	hawkdsf_reset,			/*  device reset routine	*/
	NULL,				/*  attach file to device	*/
	NULL,				/*  detach file from device	*/
	NULL,				/*  boot-from-device routine	*/
	hawkdsf_instruction,		/*  instruction handler routine	*/
	0,				/*  async flag			*/
	NULL,				/*  async routine		*/
	RET_OK,				/*  default result code		*/
	FALSE,				/*  default debug status	*/
	0				/*  default "break-on-error"	*/
	} ;


	/*--------------------------------------------------------------*/
	/*			     hawkdsf_reset			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkdsf_reset( Dev_def * devp )
	{
	/*  Reset HawkDSF device  */

	dsf_loc = (S_word) -1 ;
	DEV_CLEAR_BUSY( devp )
	DEV_CLEAR_DONE( devp )
	DEV_UPDATE_INTR
	return ( RET_OK ) ;
	}	/*  end of 'hawkdsf_reset'  */


	/*--------------------------------------------------------------*/
	/*			     hawkdsf_init			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkdsf_init( Dev_def * devp )
	{
	if ( devp->unit_count != 1 )
		{
		init_error( "%s has a zero unit count", devp->name ) ;
		}
	if ( devp->units == NULL )
		{
		init_error( "%s has a NULL 'units' pointer", devp->name ) ;
		}
	hawkdsf_reset( devp ) ;
	return ( RET_OK ) ;
	}	/*  end of 'hawkdsf_init'  */


	/*--------------------------------------------------------------*/
	/*			     hawkdsf_term			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkdsf_term( Dev_def * devp )
	{
	hawkdsf_reset( devp ) ;
	EVENT_CANCEL( devp->units ) ;
	io_close_file( devp ) ;
	return ( RET_OK ) ;
	}	/*  end of 'hawkdsf_term'  */


	/*--------------------------------------------------------------*/
	/*			     hawkdsf_event			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkdsf_event( Dev_def * devp, Dev_unit * unitp )
	{
	_WH_UNUSED_( unitp )
	hawkdsf_function() ;
	DEV_CLEAR_BUSY( devp ) ;
	DEV_SET_DONE( devp )
	DEV_UPDATE_INTR
	return ( RET_OK ) ;
	}	/*  end of 'hawkdsf_event'  */


	/*--------------------------------------------------------------*/
	/*			  hawkdsf_instruction			*/
	/*--------------------------------------------------------------*/

PRIVATE L_word hawkdsf_instruction( Dev_def * devp, S_word instr, S_word ac )
	{
	int		ourResult ;

	ourResult = DEV_RESULT( devp ) ;
	DEV_TRACE_INST( devp )

	switch ( (instr >> 8) & 0x07 )
		{
	case 1:	/*	DIA	*/
	case 3:	/*	DIB	*/
	case 5:	/*	DIC	*/
		break ;

	case 2:	/*	DOA	*/
		dsf_loc = ac ;
		break ;

	case 0:	/*	NIO	*/
	case 4:	/*	DOB	*/
	case 6:	/*	DOC	*/
        	break ;

	case 7:	/*	SKPxx DOSDEV	*/
		DEV_RETURN( RET_IO_INSTRUCTION, 0 )	/*  shouldn't come here!  */
		}

	DEV_TRACE_RETURN_AC( devp )

	switch ( (instr >> 6) & 0x03 )
		{
	case 0:	/*  -  */
		break ;

	case 1:	/*  S  */
		DEV_SET_BUSY( devp )   /*  set busy  */
		if ( devp->units[0].delay == 0 )
			{
			/*  no delays for any request so no post-processing required...
			 *  and no event queue entry required - handle request immediately!
			 */
			DEV_RETURN( hawkdsf_event(devp,devp->units), ac )
			}

                /*  delay is non-zero, so queue event  */

		EVENT_ACTIVATE( devp->units, devp->units[0].delay )
		break ;

	case 2:	/*  C  */
		hawkdsf_reset( devp ) ;
		break ;

	case 3:	/*  P  */
		break ;
		}

	DEV_TRACE_RESULT( devp, ourResult )
	DEV_RETURN( ourResult, ac ) ;
	}	/*  end of 'hawkdsf_instruction'  */

typedef struct
	{
	S_word		cmd ;
	S_word		status ;
	S_word		address ;
	S_word		file ;
	S_word		block ;
	S_word		number ;
	S_word		bytes ;
	}    DSF_struct ;


	/*--------------------------------------------------------------*/
	/*			    hawkdsf_function			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkdsf_function( void )
	{
	SETMEM( dos_loc+1, 0 );				/*  assume good return	*/
	switch ( DMEM_WRITE( (dos_loc) ) )
		{
	case 0 :	/*  open DOS file  */
		SETMEM( dos_loc+1, ERICD );		/*  not yet implemented  */
		break ;

	case 1 :	/*  close DOS file  */
		SETMEM( dos_loc+1, ERICD );		/*  not yet implemented  */
		break ;

	case 2 :	/*  read data  */
		SETMEM( dos_loc+1, ERICD );		/*  not yet implemented  */
		break ;

	case 3 :	/*  write data  */
		SETMEM( dos_loc+1, ERICD );		/*  not yet implemented  */
		break ;

	case 4 :	/*  create file  */
		SETMEM( dos_loc+1, ERICD );		/*  not yet implemented  */
		break ;

	case 5 :	/*  delete file  */
		SETMEM( dos_loc+1, ERICD );		/*  not yet implemented  */
		break ;

	case 6 :	/*  rename file  */
		SETMEM( dos_loc+1, ERICD );		/*  not yet implemented  */
		break ;

	case 7 :	/*  get file status  */
		SETMEM( dos_loc+1, ERICD );		/*  not yet implemented  */
		break ;

	case 8 :	/*  update file status  */
		SETMEM( dos_loc+1, ERICD );		/*  not yet implemented  */
		break ;

	default :	/*  huh?  */
		SETMEM( dos_loc+1, ERICD );		/*  not yet implemented  */
		break ;
		}
	return ( 0 ) ;
	}	/*  end of 'hawkdsf_function'  */


PRIVATE	Boolean	hawkwcm_enable		= TRUE ;


	/*--------------------------------------------------------------*/
	/*			       hawkwcm_regs			*/
	/*--------------------------------------------------------------*/

PRIVATE Reg_def hawkwcm_regs [] =
	REG_BEGIN
	REG_H_LWORD(	devBit,		hawkwcm_dev.intbit				)
	REG_LWORD(	devBusy,	dev_busy,		 2,	-1 /*init sets*/)
	REG_O_INT(	devCode,	hawkwcm_dev.code				)
	REG_BOOLEAN(	devDebug,	hawkwcm_dev.debug				)
	REG_LWORD(	devDone,	dev_done,		 2,	-1 /*init sets*/)
	REG_H_LWORD(	devFlags,	hawkwcm_dev.flags				)
	REG_H_LWORD(	devIntr,	dev_intr					)
	REG_O_INT(	devMask,	hawkwcm_dev.mask				)
	REG_D_INT(	devResult,	hawkwcm_dev.result				)
	REG_BOOLEAN(	enable,		hawkwcm_enable					)
	REG_END


	/*--------------------------------------------------------------*/
	/*			      hawkwcm_unit			*/
	/*--------------------------------------------------------------*/

PRIVATE Dev_unit hawkwcm_unit =
	{
	NULL,				/*  device def table pointer	*/
					/*  (io_init fills this in)	*/
	NULL,				/*  event chain link		*/
	hawkwcm_event,			/*  event handler		*/
	NULL,				/*  file name pointer		*/
	NULL,				/*  file's FILE *		*/
	0,				/*  file pointer or position	*/
	0,				/*  flags			*/
	0,				/*  internal time left info	*/
	HAWKWCM_DELAY,			/*  event delay after start	*/
	0,				/*  used as output buffer	*/
	0,				/*  unused			*/
	0,				/*  unused			*/
	0,				/*  unused			*/
	0,				/*  unused			*/
	NULL				/*  unit-specific data struct	*/
	} ;


	/*==============================================================*/
	/*			     hawkwcm_dev			*/
	/*==============================================================*/

PUBLIC Dev_def hawkwcm_dev =
	{
	"HawkWCM",			/*  device file name		*/
	   013,				/*  device code			*/
	0001000,	/*?*/		/*  hardware interrupt mask [B6]*/
	-1L,				/*  internal busy/done/intr bit	*/
	&hawkwcm_unit,			/*  pointer to unit table	*/
	1,				/*  how many unit tables?	*/
	0,				/*  device flags		*/
	&hawkwcm_regs,			/*  register info pointer	*/
	hawkwcm_init,			/*  device init routine		*/
	hawkwcm_term,			/*  device term routine		*/
	hawkwcm_reset,			/*  device reset routine	*/
	NULL,				/*  attach file to device	*/
	NULL,				/*  detach file from device	*/
	NULL,				/*  boot-from-device routine	*/
	hawkwcm_instruction,		/*  instruction handler routine	*/
	0,				/*  async flag			*/
	NULL,				/*  async routine		*/
	RET_OK,				/*  default result code		*/
	FALSE,				/*  default debug status	*/
	0				/*  default "break-on-error"	*/
	} ;


	/*--------------------------------------------------------------*/
	/*			     hawkwcm_reset			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkwcm_reset( Dev_def * devp )
	{
	/*  Reset HawkDSF device  */

	DEV_CLEAR_BUSY( devp )
	DEV_CLEAR_DONE( devp )
	DEV_UPDATE_INTR
	hawkwcm_enable = FALSE ;
	return ( RET_OK ) ;
	}	/*  end of 'hawkwcm_reset'  */


	/*--------------------------------------------------------------*/
	/*			     hawkwcm_init			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkwcm_init( Dev_def * devp )
	{
	if ( devp->unit_count != 1 )
		{
		init_error( "%s has a zero unit count", devp->name ) ;
		}
	if ( devp->units == NULL )
		{
		init_error( "%s has a NULL 'units' pointer", devp->name ) ;
		}
	hawkwcm_reset( devp ) ;
	return ( RET_OK ) ;
	}	/*  end of 'hawkwcm_init'  */


	/*--------------------------------------------------------------*/
	/*			     hawkwcm_term			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkwcm_term( Dev_def * devp )
	{
	hawkwcm_reset( devp ) ;
	EVENT_CANCEL( devp->units ) ;
	return ( RET_OK ) ;
	}	/*  end of 'hawkwcm_term'  */


	/*--------------------------------------------------------------*/
	/*			     hawkwcm_event			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkwcm_event( Dev_def * devp, Dev_unit * unitp )
	{
	_WH_UNUSED_( unitp )

	hawkwcm_function() ;
	DEV_CLEAR_BUSY( devp ) ;
	DEV_SET_DONE( devp )
	DEV_UPDATE_INTR

	return ( RET_OK ) ;
	}	/*  end of 'hawkwcm_event'  */


	/*--------------------------------------------------------------*/
	/*			  hawkwcm_instruction			*/
	/*--------------------------------------------------------------*/

PRIVATE L_word hawkwcm_instruction( Dev_def * devp, S_word instr, S_word ac )
	{
	int		ourResult ;

	ourResult = DEV_RESULT( devp ) ;
	DEV_TRACE_INST( devp )

	switch ( (instr >> 8) & 0x07 )
		{
	case 1:	/*	DIA	*/
	case 3:	/*	DIB	*/
	case 5:	/*	DIC	*/
		ac = 0 ;
		break ;

	case 2:	/*	DOA	*/
		dsf_loc = ac ;
		break ;

	case 0:	/*	NIO	*/
		break ;

	case 4:	/*	DOB	*/
		/*  enable/disable Win communnications  */
 		hawkwcm_enable = (ac != 0)? TRUE : FALSE ;
		break ;

	case 6:	/*	DOC	*/
        	break ;

	case 7:	/*	SKPxx DOSDEV	*/
		DEV_RETURN( RET_IO_INSTRUCTION, 0 )	/*  shouldn't come here!  */
		}

	DEV_TRACE_RETURN_AC( devp )

	switch ( (instr >> 6) & 0x03 )
		{
	case 0:	/*  -  */
		break ;

	case 1:	/*  S  */

		if ( devp->units[0].delay == 0 )
			{
			/*  no delays for any request so no post-processing required...
			 *  and no event queue entry required - handle request immediately!
			 */
			DEV_RETURN( hawkwcm_event(devp,devp->units), ac )
			}

                /*  delay is non-zero, so queue event  */

		EVENT_ACTIVATE( devp->units, devp->units[0].delay )
		break ;

	case 2:	/*  C  */
		hawkwcm_reset( devp ) ;
		break ;

	case 3:	/*  P  */
		break ;
		}

	DEV_TRACE_RESULT( devp, ourResult )
	DEV_RETURN( ourResult, ac ) ;
	}	/*  end of 'hawkwcm_instruction'  */

typedef struct
	{
	S_word		tid_grnd ;
	S_word		rid_grnd ;
	S_word		datum ;
	S_word		request ;
	}    WIN_struct ;


	/*--------------------------------------------------------------*/
	/*			    hawkwcm_function			*/
	/*--------------------------------------------------------------*/

PRIVATE int hawkwcm_function( void )
	{
	switch ( 1 )
		{
	case 0:	/*  create a receive GENE  */
		break ;

	case 1:	/*  remove a receive GENE  */
		break ;

	case 2:	/*  transmit  */
		break ;

	case 3:	/*  receive message  */
		break ;

	case 4:	/*  transmit completed  */
		break ;

	default :	/*  huh?  */
		break ;
		}
	return ( 0 ) ;
	}	/*  end of 'hawkwcm_function'  */


	/*==============================================================*/
	/*			    hawk_instruction			*/
	/*==============================================================*/

PUBLIC Boolean hawk_instruction( S_word inst )
	{
	switch ( inst )
		{

	case 0177710 :	/*  breakpoint  */

	case 077777 :	/*  read serial number  */

	case 073777 :	/*  quick read serial number  */	

	case 077677 :	/*  microsecond delay  */
			break ;
	case 074310 :	/*  buffered character read  */	
			break ;

	case 074350 :	/*  buffered character read  */	
			break ;
	case 074340 :	/*  buffered character read  */	

#if	defined(_NOT_HERE_)

	these are handled in the TTY module

	case 074311 :	/*  buffered character output: TTO  */
			if ( hawk_enable )
				{
				/* --- WARNING: no ptty support yet --- */
				for ( AC1 = 0 ; (S_word) AC1 < (S_word) AC0 ; AC1++ )
					{
					S_word		t ;

					t = RD_DMEM( (unsigned) ((AC2 + AC1) >> 1) ) ;
					if ( ((AC2 + AC1) & 0x0001) == 0 )
						{
						t = (char) (t >> 8) ;
						}
					TTO_DATA( devp ) = t & (S_word) TTO_MASK(devp) ;
					result = tto_event( devp, TTO_UNIT(devp) ) ;
					}
				fflush( TTO_FP(devp) ) ;	/*  force output flush	*/
				return ( TRUE ) ;
				}
			return ( FALSE ) ;

	case 074351 :	/*  buffered character output: TTO1  */

#endif
	case 074341 :	/*  buffered character output: TTX0  */

	case 075705 :	/*  hyperspace peek  */

	case 076305 :	/*  hyperspace poke  */

	case 067777 :	/*  SKPDZ 1, CPU  (?)  */

	case 067677 :	/*  SKPDN 1, CPU  (?)  */

	case 061503 :	/*  DIBS 0,<003>  */

	case 061603 :	/*  DIBC 0,<003>  */

	case 061703 :	/*  DIBP 0,<003>  */

	case 074334 :	/*  NIOP 3,<034>  */

	case 066330 :	/*  DOBP 1,<030>  */

	case 072330 :	/*  DOBP 2,<030>  */

	case 067330 :	/*  DOCP 1,<030>  */

	case 077330 :	/*  DOCP 3,<030>  */

	case 073370 :	/*  DOCP 2,<070>  */

	case 077370 :	/*  DOCP 3,<070>  */
			break ;

	default :	/*  not one I know of, yet  */
			if ( (inst & 0160077) == 060005 )
				{
				break ;
				}
			return ( FALSE ) ;
		}

	return ( TRUE ) ;
	}	/*  end of 'hawk_instruction'  */

#endif	/*  (PRODUCT_EMV) || defined(TARGET_MV)  */

/************************************************************************/
/*			      end of HAWK.C				*/
/************************************************************************/
