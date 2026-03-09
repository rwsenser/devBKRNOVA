/************************************************************************/
/*									*/
/*				C P U I O . H				*/
/*									*/
/************************************************************************/
/*									*/
/*		     Copyright (C) 1985-2012  SimuLogics		*/
/*			All rights reserved worldwide			*/
/*									*/
/*	These coded instructions,  statements and  computer programs	*/
/*	contain  unpublished proprietary  information of SimuLogics,	*/
/*	and are protected by United States of America Copyright Law.	*/
/*	They may NOT be  disclosed  to  third parties, or copied, or	*/
/*	duplicated in any form, in whole or part,  without the prior	*/
/*	written consent of SimuLogics.					*/
/*									*/
/************************************************************************/


#ifndef	_CPUIO_H_

#define	_CPUIO_H_

#include "whtypes.h"

	/*--------------------------------------------------------------*/
	/*  requirements:	interrupting, has mask bit		*/
	/*			interrupting, unmaskable		*/
	/*			non-interrupting, BZ/DN flags valid	*/
	/*								*/
	/*--------------------------------------------------------------*/
	/*  define one unique bit for each device in our busy/done/	*/
	/*  mask/interrupt L_word structures, plus the ION flag and	*/
	/*  1 instruction delay (after ION set) flag.			*/
	/*								*/
	/*  Each device that has busy/done/interrupt bit must have a	*/
        /*  unique internal number.  The numbers should be associated	*/
	/*  with DG's hardware mask bits so that the INTA priority	*/
	/*  is faithfully emulated (lower numbers are higher priority).	*/
	/*								*/
	/*  (Other flags may be added in the future, such as XCT flag?)	*/
	/*--------------------------------------------------------------*/

/*				internal busy/
 *	Device			done/intr/mask	DG mask bit
 *	-------			-------		-----------
*/

#define	INT_DIO			0x00200000	/*  temporary for DIO subsystem  */

		/*  the following are position-dependent!		*/
		/*  - above devices are maskable, ones below are not -	*/

#define	INT_NO_ION_PENDING	0x10000000	/*  no interrupt delay	*/
						/*  or map ION inhibit	*/
#define INT_ION_IOC_ENABLE	0x20000000	/*  IOC enable bit	*/
#define	INT_ION			0x40000000	/*  interrupt on flag	*/

						/*  events below are do	*/
						/*  not depend on intrps*/

#define	INT_TRAP		0x80000000	/*  trap		*/

#define	INT_DEV			(INT_NO_ION_PENDING - 1)	/*  mask for all devices (not CPU internal stuff!) */
#define	INT_PENDING		(INT_ION | INT_NO_ION_PENDING | INT_NO_ION_MAP_DEFER | INT_ION_IOC_ENABLE)
						/*  value > us means interrupt waiting		*/
						/*  (i.e. all [3] bits must be set before	*/
						/*   interrupt system is considered turned on)	*/
#define	INT_mNOVA_RTC		0
#define	INT_STACK_FAULT		0
#define	INT_SINGLE_CYCLE	0
#define	INT_MAP			0
#define	INT_ECC			0
#define	INT_NO_ION_MAP_DEFER	0		/*  no map intrp inhibit*/

/* Busy/Done/Mask/Interrupt Definition bits "removed" from eMV:
**
**	INT_mNOVA_RTC
**	INT_STACK_FAULT
**	INT_SINGLE_CYCLE
**	INT_MAP
**	INT_NO_ION_MAP_DEFER
**	INT_ECC			(was same as 'INT_mNOVA_RTC')
**
** We could also use high-order bit of 'L_word' assuming unsigned bit testing
** is properly done on 32-bit values.
**
** All of these would free up an additional six (6) bits(!).
**
** The corresponding non-MV sections of CPU could also be removed.
*/

/*
	S/140 note:	interrupt system not enabled unless all of the following is false:

			ION is disabled
			console mode off (VC)
			single cycle mode off
			map state update mode disabled
 */

/*	New stuff:	required system stuff
				(i.e. stack fault to pico or parity)
			auto user bit assignment
			required/forced user bit assignment
			# words pre-incremented for write (memadd + this)
			file name template
			command line template
			spool delay value
			close/reopen or command line
			input ops
			output ops
			input bytes
			output bytes

			maximum unit file size (i.e. MTA max tape length)

			 * native byte mode, DG-byte (big-endian) byte mode, little-endian byte mode
			 * max file size (unit
 */

		/*----------------------------------------------*/
		/*		      dev_unit			*/
		/*----------------------------------------------*/

struct dev_unit
	{
	struct dev_def * owner ;		/*  device definition pointer	*/
	struct dev_unit * link ;		/*  link to next unit		*/
						/*  (used in event handling by	*/
						/*   EVENT module - reserved)	*/
	int		(*event_routine)(struct dev_def *, struct dev_unit *) ;
						/*  event handler		*/
	char *		fname ;			/*  attached file name		*/
	FILE *		fp ;			/*  attached file's FILE *	*/
	L_int		fpos ;			/*  attached file's position	*/
	L_word		flags ;			/*  unit flags			*/
	L_int		timeout ;		/*  timeout value		*/
	L_int		delay ;			/*  delay value			*/
/* EVENT_T */ L_int	time ;			/*  dynamic event time value	*/
						/*  (used by EVENT module)	*/
	L_int		tmp1 ;			/*  unit-specific temporary	*/
	L_int		tmp2 ;			/*  unit-specific temporary	*/
	L_int		tmp3 ;			/*  unit-specific temporary	*/
	L_int		tmp4 ;			/*  unit-specific temporary	*/
						/*========= new stuff ==========*/
	void *		uptr1 ;			/*  user pointer 1		*/
	void *		uptr2 ;			/*  user pointer 2		*/
	void *		udata ;			/*  unit-specific struct ptr	*/
	/*  event structure pointer?  */
	void *		regs ;			/*  unit register definitions	*/
	} ;

typedef	struct dev_unit	Dev_unit ;



		/*----------------------------------------------*/
		/*		  unit characteristics		*/
		/*----------------------------------------------*/

#define	DEV_U_ATTACHABLE	0x00001
#define	DEV_U_ATTACHED		0x00002
#define	DEV_U_WRITE_LOCKED	0x00004
#define	DEV_U_POLLABLE		0x00008
#define	DEV_U_NATIVE		0x00010
#define DEV_U_SUPPRESS_OPEN	0x00020
#define	DEV_U_USER_1		0x01000
#define	DEV_U_USER_2		0x02000
#define	DEV_U_USER_3		0x04000
#define	DEV_U_USER_4		0x08000
#define	DEV_U_BLOCK		0x00100
#define	DEV_U_SHARED		0x10000		/*  shared with another device  */


/*
 * #define	DEF_U_BLOCK_DELAY	0x0000100	/-  read multiple blocks in blocks -/
 */
#define	DEV_U_VARIABLE	(DEV_U_POLLABLE | DEV_U_WRITE_LOCKED | DEV_U_ATTACHED)


		/*----------------------------------------------*/
		/*		       dev_def			*/
		/*----------------------------------------------*/

struct dev_def
	{					/*------------------------------*/
	char *		name ;			/*  device name			*/
	int		code ;			/*  device code			*/
	int		mask ;			/*  priority mask (hardware)	*/
						/*------------------------------*/
	L_word		intbit ;		/*  device busy/done/interrupt	*/
						/*  bit mask (internal)		*/
	struct dev_unit * units ;		/*  unit table pointer		*/
	int		unit_count ;		/*  number of units		*/
	int		flags ;			/*  status flags (?)		*/
	void *		regs ;			/*  device register definitions	*/
						/*------------------------------*/
	int		(*init_routine)  (struct dev_def *) ;		/*  initialization routine	*/
	int		(*term_routine)  (struct dev_def *) ;		/*  termination routine		*/
	int		(*reset_routine) (struct dev_def *) ;		/*  device reset routine	*/
	int		(*attach_routine)(struct dev_unit *, char *) ;	/*  device/file attach routine	*/
	int		(*detach_routine)(struct dev_unit *) ;		/*  device/file detach routine	*/
	int		(*boot_routine)  (struct dev_def *) ;		/*  boot-from-device routine	*/
	L_word		(*io_routine)    (struct dev_def *, S_word, S_word) ; /*  I/O instruction routine  */
	int		async_flag ;
	int		(*async_routine) (struct dev_def * ) ;	/*  async event routine		*/
	int		result ;		/*  default result code		*/
	int		debug ;			/*  default debug status	*/
						/*  (may indicate level also)	*/
	int		error_break ;		/*  default break-on-error flag	*/
	void *		dev_info ;		/*  controller-specific info	*/
	void *		log_info ;		/*  LOG subsystem info pointer	*/
	void *		mt_info ;		/*  multi-task/thread info ptr	*/
	char *		description;		/*  informational description	*/

	/*  remove log subsystem maybe?
	 *  add devInfo?
	 *  IOC would have new format dName, dCode, dMask, dUnits, dUnitPtr, dFlags, dDCHmask,
	 */
	} ;


typedef struct dev_def	Dev_def ;

	/* New stuff:
	 *
	 *  types of devices:
	 *	mass storage
	 *		tape
	 *		disk
	 *		other (MCA?)
	 *	character
	 *		tty [connected]
	 *		PTR input
	 *		PTP output [PLT/LPT]
	 *	others
	 *

	 *  Proposed new device table items:
	 *
	 *	struct dev_mod *
	 *	void * dependent
	 *	async flag
	 *	multi-tasking struct *
	 *	[ default return code? ]
	 *	[ debug flag? ]
	 *	[ timer void *? ]
	 *	(*timer_routine) (struct dev_unit *) for common code
	 *	(*event_routine) (struct dev_unit *) for common code
	 *	(*async_routine) (struct dev_unit *) for common code

		struct dev_mod *
		void * dependent
		async event flag
		async/multi-tasking struct *
		timer struct *
	 	[ default return code ]
		[ debug flag ]
		[ (*event_routine)() ]
		[ (*aevent_routine)() ]


	 *  char devices, Device or Unit table:
	 *
	 *	(*event_routine) (struct dev_unit *) for common code
	 *	(*async_routine) (struct dev_unit *) for common code
	 *	[dynamic internal int bit assignment - same as intbit]
	 *	default return result
	 *	debugging/tracing options
	 *	[debugging/tracing file]
	 *	output or input delay [unit or device level?]
	 *	struct * to device struct
	 *	generic void * item [for custom use]
	 *	  multi-tasking void * (?)
	 *	  multi-tasking async flag
	 *	linked in Dev_def *
	 *	timer event count
	 *	timer event routine
	 *
	 *
	 *	unit:	character buffer
	 *		character mask
	 *		FILE * or handle
	 *		char * ignore char string
	 *		ignore char mask
	 *		output or input delay [unit or device level?]
	 *		output position [for combined device, i.e. QTY]
	 *		polled vs other [multi-tasking?  separate CPU IAC?]
	 *		timer event count
	 *		timer event routine
	 *		spooling subsystem items:
	 *			command line char *
	 *			spool file name template
	 *			spool routine
	 *			time
	 *			count down
	 *			misc item[s]
	 *			new file or close/reopen
	 *
	 *		fancy fast memory subsystem:
	 *			buffer *
	 *			buffer size
	 *			buffer current
	 *
	 *  disk [block] devices
	 *	unit:	geometry
	 *			cyls
	 *			heads
	 *			sectors
	 *		max sectors transfer
	 *		interleave
	 *		cyl overflow
	 *		special flags
	 *			top loaders
	 *			separate files
	 *		fast memory subsystem
	 *			buffer *
	 *			buffer size
	 *			[ buffer current ]
	 *		endianness
	 *		break on device error
	 *		read zeros
	 *		write lock
	 *		64 KW addressing
	 *		DCH B [/C/D?]
	 *		timing
	 *			seek
	 *			command
	 *			misc [rewind]
	 *
	 *	per-unit initial file name
	 *
	 *  device - associated device link (i.e. DP0F for DP0, TTO for TTI, TTI for TTO, mux line handling)
	 *  device/unit rewind routine (MTA)?
	 *  device/unit write lock/unlock routine?
	 *
	 *  debug structure pointer:
	 * Boolean	debug			debug device flag
	 * FILE *	debug_fp		debug output file
	 * int		ret_results ;		default instruction return results
	 * void *	unit_regs ;		unit register definitions
	 *
	 *  machine-dependent struct pointer
	 * int		sec_timer_value		seconds timer value
	 * int(*)(Dev_def *) sec_timer_callback	seconds timer event handler
	 *					(like other (*xxx) routines above?)
	 * cache memory pointer (if using main memory, not disk)
	 * spool template file name
	 * (*)() device modification table routine (a la Supnik)
	 * spool command template string
	 * spool command or close/reopen
	 * per-unit initial file name (like mta_file0)
	 * S_word	uregs ;			unit register definitions iA, iB, iC, oA, oB, oC + temps
	 * tmps:	heads/cyls/sects/sects-xfer/
	 *		cylinder overflow OK
	 *		other disk-specific items
	 *		delay 1/2/3
	 *		unit read/write/verify/seek counts (others?)
	 *		endian for unit: little, big, DG, native
	 *		memory ptr in addition to FILE *
	 *		device type
	 *		make tmps 'void *' which should be >= size to L_word
	 *		how 'bout having command line variable ptr in dev table:
	 *			init of system dynamically creates ARG_XXX-type
	 *			table from different items; so RENOVATE doesn't
	 *			have to be modified each time
	 *		RDOS temporaries(?)
	 */
/* TTI stuff

	name [new options?]
	device code
	interrupt mask
	internal flag bit
	register def table pointer
	[unit register def table pointer]
	[unique pointer]

	break on error
	default status
	debug

	input buffer
	input char mask (or -1)
	input ignore string
	input ingore string char mask
	input waiting
	FILE *
	position / count
	delay [if synchronous, else async handling]
	debug flag
	default return status
	[async pending flag]
	["linked" or "associated" Dev_table or FILE *]
	status word (modem signals)
	what about temp FILE * for $TTR on $TTI?
 */


		/*  device characteristics	*/

#define	DEV_D_PIO		0x8000		/*  controller type	*/
#define	DEV_D_DCH		0x4000
#define	DEV_D_DCHB		0x2000
#define	DEV_D_BMC		0x1000

#define	DEV_D_CHAR		0x0800		/*  device type		*/
#define	DEV_D_DISK		0x0400
#define	DEV_D_TAPE		0x0200
#define	DEV_D_TAPEFIX		0x0100

#define	DEV_D_RDONLY		0x0001		/*  I/O options		*/
#define	DEV_D_WRONLY		0x0002


	/*  change to DA or DS or DF or DEV_S_?  */

#define	DEV_ASSIGN		0x0001		/*  dynamically assign	*/
						/*  internal bit	*/
#define	DR_READ_ONLY		0x0010
#define	DR_WRITE_ONLY		0x0020

#define	DR_RDOS_READP		0x0100		/*	set RDOS ATRP		*/
#define	DR_RDOS_WRITEP		0x0200		/*	set RDOS ATWP		*/

#define	DR_USER_DEV		0x0400		/*  user device (.IDEF'able)	*/

#define	DR_DISABLE		0x8000		/*  device disabled	*/




#define	DEV_IS_RDONLY( devp )	((devp->flags) & DEV_D_RDONLY )
#define	DEV_IS_WRONLY( devp )	((devp->flags) & DEV_D_WRONLY)

#define	DEV_SET_BUSY( devp )	dev_busy |= (L_word) ((devp)->intbit) ;
#define	DEV_SET_DONE( devp )	dev_done |= (L_word) ((devp)->intbit) ;
#define	DEV_SET_MASK( devp )	dev_mask |= (L_word) ((devp)->intbit) ;
#define	DEV_CLEAR_BUSY( devp )	dev_busy &= (L_word) (~(devp)->intbit) ;
#define	DEV_CLEAR_DONE( devp )	dev_done &= (L_word) (~(devp)->intbit) ;
#define	DEV_CLEAR_MASK( devp )	dev_mask &= (L_word) (~(devp)->intbit) ;
#define	DEV_IS_BUSY( devp )	((dev_busy & (devp)->intbit) != 0)
#define	DEV_IS_NOT_BUSY( devp )	((dev_busy & (devp)->intbit) == 0)
#define	DEV_IS_DONE( devp )	((dev_done & (devp)->intbit) != 0)
#define	DEV_IS_NOT_DONE( devp )	((dev_done & (devp)->intbit) == 0)
#define	DEV_UPDATE_INTR		dev_intr = (L_word) ((dev_intr & ~(INT_DEV /* retain non-interrupting device flags */)) | (dev_done & ~(dev_mask) & INT_DEV)) ;

#define	DEV_RETURN( v, ac )	return ( (L_word) ((L_word)(v << 16) | (L_word)(ac)) ) ;

#define	DEV_SET_INTR( b )	dev_intr |= (L_word)  (b) ;  /*  directly set   'intr'  */
#define	DEV_CLEAR_INTR( b )	dev_intr &= (L_word) ~(b) ;  /*  directly clear 'intr'  */

#define	IS_NULL_DEV( x )	x == &null_dev[(x)->code]
#define	IS_NOT_NULL_DEV( x )	x != &null_dev[(x)->code]

#define	IS_NULL_CODE( x )	dev_table[x] == &null_dev[x]
#define	IS_NOT_NULL_CODE( x )	dev_table[x] != &null_dev[x]

#define	IS_DEV_ACTIVE( devp )	(dev_table[ (devp)->code ] == devp)


		/*  convenient macros for re-entrant, multi-device,	*/
		/*  single-unit device drivers with some assumptions...	*/

		/*  (Remove this or alter them for later rev)		*/

#define	DEV_D_UNIT	(p->units)
#define	DEV_D_BUFFER	DEV_D_UNIT->tmp1	/*  device table buffer reference	*/
#define	DEV_D_FILE	DEV_D_UNIT->fp		/*  device table FILE * reference	*/
#define	DEV_D_FNAME	DEV_D_UNIT->fname	/*  device table file name		*/

#define	DEV_U_BUFFER	u->tmp1			/*  unit table buffer reference		*/
#define	DEV_U_FILE	u->fp			/*  unit table FILE * reference		*/
#define	DEV_U_FNAME	u->fname		/*  unit table file name		*/
#define	DEV_U_POS	u->fpos			/*  unit table file position		*/


#define	DEV_TRACE_INST( devp)		IO_TRACE_INST( DEV_DEBUG(devp), stderr )
#define	DEV_TRACE_RETURN_AC( devp )	IO_TRACE_RETURN_AC( DEV_DEBUG(devp), stderr )
#define	DEV_TRACE_RESULT( devp, r )	IO_TRACE_RESULT( DEV_DEBUG(devp), stderr, r )


		/*  <new(er) Dev_def and Dev_unit macros>  */

#define	DEV_NAME( devp )		(devp)->name
#define	DEV_CODE( devp )		(devp)->code
#define	DEV_MASK( devp)			(devp)->mask
#define	DEV_UNITS( devp )		(devp)->units
#define	DEV_UNIT_COUNT( devp )		(devp)->unit_count
#define	DEV_REGS( devp )		(devp)->regs
#define	DEV_RESULT( devp )		(devp)->result
#define	DEV_DEBUG( devp )		(devp)->debug
#define	DEV_ERROR_BREAK( devp )		(devp)->error_break
#define	DEV_INFO( devp )		(devp)->dev_info


#define	DEV_UNIT_OWNER( unitp )		(unitp)->owner
#define	DEV_UNIT_FNAME( unitp )		(unitp)->fname
#define	DEV_UNIT_FP( unitp )		(unitp)->fp
#define	DEV_UNIT_FPOS( unitp )		(unitp)->fpos
#define	DEV_UNIT_FLAGS( unitp )		(unitp)->flags
#define	DEV_UNIT_DELAY( unitp )		(unitp)->delay


	/*  more convenience macros...  bit set/clear/mask this time  */

#define	DEV_CLEAR_BITS( datum, bits )	((datum) &= ~(bits))
#define	DEV_SET_BITS(   datum, bits )	((datum) |=  (bits))
#define	DEV_MASK_BITS(  datum, bits )	((datum) &=  (bits))


	/*  New device <code> + <ioc> + <slot> + <dch?> format decoders  */

#define	DEV_SET_CODE( devp, code )	(devp)->code = (((devp)->code & 0xFF00) &  (code & 0x3F)) ;
#define	DEV_SET_IOC(  devp, ioc  )	(devp)->code = (((devp)->code & 0xF0FF) & ((ioc  & 0x0F) <<  8)) ;
#define	DEV_SET_SLOT( devp, ioc  )	(devp)->code = (((devp)->code & 0x8FFF) & ((ioc  & 0x07) << 12)) ;
#define	DEV_SET_DCH(  devp, dch  )	(devp)->code = (((devp)->code & 0x7F3F) & ((dch)? 0x8000 : 0  )) ;

#define	DEV_GET_CODE( devp )		  (devp)->code          & 0x3F)
#define	DEV_GET_IOC(  devp )		(((devp)->code >>  8) & 0x000F)
#define	DEV_GET_SLOT( devp )		(((devp)->code >> 12) & 0x0007)
#define	DEV_GET_DCH(  devp )		(((devp)->code >> 15) & 0x0001)





/*
How 'bout this here or in RENOVATE.H?

#define	B00		0x8000
#define	B01		0x4000
#define	B02
...
#define	B15		0x0001

for device bit field definitions?
  */


#define	DEV_UNIT( devp, evnt, flags )		&devp, NULL, evnt, NULL, NULL, 0, (flags), 0, 0, 0, 0, 0, 0, 0 /*tmp4*/, NULL, NULL, NULL


#define	DEV_UNSUPPORTED_IO( d )	d->unit_count	/*  unsupported I/O action flag	*/
						/*  (null_dev's don't use this	*/
						/*   entry, so it's OK)		*/
#define	DEV_UNSUPPORTED_ACTION( x ) DEV_UNSUPPORTED_IO( (&null_dev[x]) ) 



				/*  (x B0 == 0 for DCH map A, B0 == 1 for DCH map B)  */

#define	IO_SET_USER_DMAP( x )	MMPU_GET_DMAP( io_orig_dmap )		/*  save current DCH map	*/ \
				MMPU_SET_DMAP( (MMPU_DMAP_ENABLED? ((x & 0x8000)? 2 : 1) : 0) )	/*  0 = unmapped, 1 = A, 2 = B	*/

#define	IO_RESET_USER_DMAP	MMPU_SET_DMAP( io_orig_dmap )	/*  restore original DCH map  */



#define	IO_TRACE_STRING( flag, fp, text )	\
				if ( flag )	\
					{ \
					fprintf( (fp)? fp : stderr, "] \r\n      [%s]  ", text ) ; \
					}

#define	IO_TRACE_INST( flag , fp )		\
				if ( flag )	\
					{	\
					fprintf( (fp)? fp : stderr, "\r\n      [%s instruction: %c%06o / %-10s  =%06o]  ", \
						 devp->name, \
						(char)((mmpu_pnum == 0)? ' ' : ('@' + mmpu_pnum) ), \
						(unsigned) ((PC - 1)), \
						dissemble( &inst, 1, PC, 0, 0 ), \
						(unsigned) ac ) ; \
					}

#define	IO_TRACE_RETURN_AC( flag, fp )		\
				if ( flag && (inst & 0x0100 /* DIA/DIB/DIC */) )	\
					{  \
					fprintf( (fp)? fp : stderr, "[%06o] ", ac ) ; \
					}

#define	IO_TRACE_RESULT( flag, fp, result )  \
				if ( flag )	\
					{	\
					if ( ((result >> 16) & 0x0FFFF) != RET_OK ) \
						{ fprintf( (fp)? fp : stderr, " IO return status %d ", ((result >> 16) & 0x0FFFF) ) ; } \
					fprintf( (fp)? fp : stderr, "\r\n" ) ;  fflush( (fp)? fp : stderr ) ; \
					}


#define	IO_TRACE_RESULT_AC( flag, fp, result )  \
				if ( flag )	\
					{	\
					if ( (inst & 0x0100 /* DIA/DIB/DIC */) ) \
						{  fprintf( (fp)? fp : stderr, "[%06o] ", ac ) ;  } \
					if ( ((result >> 16) & 0x0FFFF) != RET_OK ) \
						{ fprintf( (fp)? fp : stderr, " IO return status %d ", ((result >> 16) & 0x0FFFF) ) ; } \
					fprintf( (fp)? fp : stderr, "\r\n" ) ;  fflush( (fp)? fp : stderr ) ; \
					}


#define	IO_NO_REGISTER	nonExistant	/*  value returned on I/O bus from non-existant device register  */


	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/

#undef	GBL_DEF
#undef	GBL_INIT

#ifdef	_CPUIO_C_

#define	GBL_DEF				/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _CPUIO_C_  */



C_NAME_BEGIN

	/*==============================================================*/
	/*			  IO global variables			*/
	/*==============================================================*/

extern	Dev_def * dev_init_table[] ;

GBL_DEF	Dev_def		null_dev[64] ;	/*  used for undefined devices  */
GBL_DEF	L_word		dev_busy	GBL_INIT(  0L ) ;	/*  device busy flags	*/
GBL_DEF	L_word		dev_done	GBL_INIT(  0L ) ;	/*  device done flags	*/
GBL_DEF	L_word		dev_mask	GBL_INIT(  0L ) ;	/* devices masked out	*/
GBL_DEF	L_word		dev_intr	GBL_INIT(  (INT_NO_ION_PENDING | INT_NO_ION_MAP_DEFER | INT_ION_IOC_ENABLE) ) ;
								/*  interrupt ready +	*/
								/*  ION flag		*/
GBL_DEF	Dev_def *	dev_table [64]	GBL_INIT( {0} ) ;	/*  device tables	*/
GBL_DEF	Dev_def *	dev_active[64]	GBL_INIT( {0} ) ;	/*  active device table	*/
GBL_DEF	int		dev_stop	GBL_INIT( RET_OK ) ;	/*  ignore unsupported	*/
								/*  IO instruction,else	*/
								/*  RET_IO_INSTRUCTION	*/
GBL_DEF	Boolean		dev_io_trace	GBL_INIT( FALSE ) ;	/*  trace NULL I/O insts*/
GBL_DEF	char *		dev_brk_list	GBL_INIT( NULL ) ;	/*  device break list	*/
GBL_DEF	char *		dev_en_list	GBL_INIT( NULL ) ;	/*  device enable list	*/
GBL_DEF	char *		dev_dis_list	GBL_INIT( NULL ) ;	/*  device disable list	*/
GBL_DEF	char *		dev_ign_list	GBL_INIT( NULL ) ;	/*  device ignore list	*/

GBL_DEF	int		io_orig_dmap	GBL_INIT(    0 ) ;	/*  tmp for IO_SET_DMAP	*/
								/*  and IO_RESET_DMAP	*/
								/*  macros		*/

GBL_DEF	uint32		dev_null_inta	GBL_INIT(    0 ) ;	/* returned if no INTA	*/
								/* device found - bus 	*/
								/* or machine specific	*/


	/*==============================================================*/
	/*			  IO global prototypes			*/
	/*==============================================================*/

GBL_DEF	L_word	io_null_routine	( Dev_def * p, S_word instr, S_word ac	) ;
GBL_DEF	int	io_set_null_routine( void * routine			) ;
GBL_DEF	S_word	io_inta		( void 					) ;
GBL_DEF	int	io_mask_out	( int newmask, Boolean hardware		) ;
GBL_DEF	int	io_reset	( Boolean clear_ion			) ;
GBL_DEF	Dev_def  * io_find_dev	( char *				) ;
GBL_DEF Dev_unit * io_find_unit	( char *				) ;
GBL_DEF	int	io_enable	( Dev_def * dptr			) ;
GBL_DEF	int	io_disable	( Dev_def * dptr			) ;
GBL_DEF	int	io_not_supported( char * devname, int mode		) ;
GBL_DEF	int	io_attach	( Dev_unit * uptr, char * fname		) ;
GBL_DEF	int	io_detach	( Dev_unit * uptr			) ;
GBL_DEF	int	io_share	( Dev_unit * unit1p, Dev_unit * unit2p	) ;

GBL_DEF	int	io_dxx_attach	( Dev_unit * uptr, char * fname, Boolean dxx_cache,
				  char ** dxx_cacheptr, int dxx_endian, Boolean dxx_discutil,
				  int * dxx_cyls, int * dxx_heads, int * dxx_sects, int * dxx_offset ) ;
GBL_DEF	int	io_dxx_detach	( Dev_unit * uptr, Boolean dxx_cache, char ** dxx_cacheptr, int dxx_endian, int dxx_blocks ) ;
GBL_DEF	int	io_close_file	( Dev_def * p				) ;
GBL_DEF	int	io_init		( void 					) ;
GBL_DEF	int	io_term		( void					) ;
GBL_DEF	int	io_readx	( Dev_unit * unitp, Boolean native, char * ptr, int bytes, char * memptr ) ;
GBL_DEF	int	io_writex	( Dev_unit * unitp, Boolean native, char * ptr, int bytes, char * memptr ) ;
GBL_DEF	int	io_read		( Dev_unit * unitp, Boolean native, unsigned address, int words, char * memptr ) ;
GBL_DEF	int	io_write	( Dev_unit * unitp, Boolean native, unsigned address, int words, char * memptr ) ;

GBL_DEF	void	device_add	( Dev_def * devp			) ;
GBL_DEF	Dev_def * device_list	( WH_OPAQUE * context			) ;
GBL_DEF	void	device_test	( void ) ;

C_NAME_END

#endif	/*  _CPUIO_H_  */


/************************************************************************/
/*				   end of CPUIO.H			*/
/************************************************************************/
