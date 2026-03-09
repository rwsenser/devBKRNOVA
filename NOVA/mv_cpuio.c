/************************************************************************/
/*									*/
/*				C P U I O . C				*/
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

#define	_CPUIO_C_

#include "renovate.h"

#include "capability.h"
#include "cpu.h"
#include "cpuio.h"
// #include "dap.h"
#include "dio.h"
// #include "dkb.h"
#include "dkp.h"
// #include "dsk.h"
#include "dssemble.h"
// #include "duart.h"
#include "dzp.h"
#include "event.h"
#include "fpu.h"
// #include "ilan.h"
#include "iotst.h"
// #include "lpj.h"
#include "lpt.h"
#include "map.h"
// #include "mca.h"
#include "mta.h"
// #include "mtj.h"
// #include "net.h"
#include "nsi.h"
#include "pit.h"
#include "ptx.h"
#include "rtc.h"
#include "tcp.h"
#include "tty.h"
#include "ttx.h"
#include "user.h"
#include "vc.h"
#include "whstring.h"

#if defined(PRODUCT_EMV)
#include "iac.h"			/*	eMV-specific devices	*/
#include "drt.h"
#include "iop.h"
#include "msiac.h"
#include "scp.h"
#endif  /*  PRODUCT_EMV  */


/*
	- 'io_attach()' code again creates non-existant file if VC
	  console user wishes. (various attach code consolidated)
	- 'io_detach[_ex]()' 
	- 'io_set_null_routine()' now defined as global (for EDO).
	- 'dev_mask' now cleared in 'io_reset()'.
	- 'xio_SetInfo()' call now made from 'io_attach_common()'.
	- added 'io_share_update()' routine.
	- fixed 'io_detach_ex()' UAE when detaching shared device that was already closed
	- consolidated 'io_detach()' and 'io_detach_ex()'.

to do:
	- remove 'io_dxx_attach()' due to lack of support/interest.
	- remove 'io_dxx_detach()' due to lack of support/interest.
	- VOID_PROTOs go to void, eh?
	- consolidate reNOVAte, eMV, and IAC 'cpuio.c' modules.
		. io_mask_out()
		. io_inta()
		. device def's
		. include files
		. macro def's
	- minimize/remove VC vestiges <sigh>
*/

#define SETUP_MEMADD(routine)			\
	unsigned	memadd ;		\
	unsigned	memaddMask ;		\
	memaddMask = addrMask_DCH;		\
	memadd = address;			\
	if ((memadd & memaddMask) != memadd) {	\
		printf( "\r\n<<<%s: extra address bits set: %06o [mask=%06o]>>>\r\n", \
			routine, address, memaddMask); \
		fflush( stdout ) ;		\
	}

#define INCREMENT_MEMADD	(memadd = (memadd+1) & memaddMask)

#define	INIT_EMV_IAC_ENHANCEMENTS	\
	IAC_initialize();	\
	MSIAC_initialize();





	/*==============================================================*/
	/*			   dev_init_table			*/
	/*==============================================================*/

PUBLIC Dev_def * dev_init_table[300];	/*  table of all devices to define  */

typedef struct {
    Dev_def	*devp;
    Boolean	demonstration;
} InitInfo;

static InitInfo the_real_dev_init_table[] = /*  table of all devices to define  */
	{
#if	defined(_WH_DEMO_)
					/*------------------------------*/
					/*	     demo system	*/
					/*------------------------------*/

	&cpu_dev,	/*  CPU functions				*/
	&tti_dev,	/*  standard  TTI console input			*/
	&tti1_dev,	/*  secondary TTI1				*/
	&tto_dev,	/*  primary   TTO console output		*/
	&tto1_dev,	/*  secondary TTO1				*/
	&ptr_dev,	/*  primary   PTR				*/
	&ptp_dev,	/*  primary   PTP				*/
	&lpt_dev,	/*  primary   LPT				*/
	&rtc_dev,	/*  primary   RTC				*/
	&dkp_dev,	/*  primary   DKP ("traditional" moving-head)	*/
	&mta_dev,	/*  primary   MTA (simplified 4020-style)	*/
	&pit_dev,	/*  primary   PIT (programmable interval timer)	*/
	&fpu1_dev,	/*  Nova FPU					*/
	&fpu2_dev,	/*  (enabling/disabling any of 'em should	*/
	&fpu3_dev,	/*   take care of all of 'em)			*/
#else
					/*------------------------------*/
					/*	     full system	*/
					/*------------------------------*/

	{ &cpu_dev  , TRUE  },	/*  CPU functions				*/

				/*  [somewhat] standard DG devices		*/

	{ &tti_dev  , TRUE  },	/*  standard  TTI console input			*/
	{ &tto_dev  , TRUE  },	/*  primary   TTO console output		*/
	{ &ptr_dev  , TRUE  },	/*  primary   PTR				*/
	{ &ptp_dev  , TRUE  },	/*  primary   PTP				*/
	{ &lpt_dev  , TRUE  },	/*  primary   LPT				*/
	{ &lpt1_dev	    },	/*  secondary LPT1				*/
	{ &rtc_dev  , TRUE  },	/*  primary   RTC				*/
	{ &plt_dev	    },	/*  primary   PLT				*/
	{ &mta_dev  , TRUE  },	/*  primary   MTA (simplified 4026-style)	*/
	{ &pit_dev  , TRUE  },	/*  primary   PIT (programmable interval timer)	*/
	{ &mcar_dev	    },	/*  primary   MCA (Multiprocessor Communications*/
	{ &mcat_dev	    },	/*		   Adapter) (rcvr + xmtr)	*/
	{ &dkb_dev	    },	/*  primary   DSK (6063-style "swapping disk")	*/
	{ &dsk_dev  , FALSE },	/*  primary   DSK (4019-style fixed head disk)	*/
	{ &dkp_dev  , TRUE  },	/*  primary   DKP ("traditional" moving-head)	*/
	{ &dzp_dev	    },	/*  primary   DZP ("Zebra"-style + Lotus 7xx)	*/
	{ &dzp1_dev	    },	/*  secondary DZP1				*/
	{ &dzp2_dev	    },	/*  secondary DZP2				*/
	{ &dzp3_dev	    },	/*  secondary DZP3				*/
	{ &dzp4_dev	    },	/*  secondary DZP4				*/

			/*  3rd party and more obscure devices		*/

	{ &ilan_dev	    },	/*  Interlan NI4010A command			*/
	{ &ilanr_dev	    },	/*  Interlan NI4010A receive			*/

#if defined(PRODUCT_EMV)
#if	IAC_DEVICE_COUNT != 30
[ ERROR: IAC_DEVICE_COUNT does not match assumed value of 30 ]
#endif
	{ &IAC_dev[ 0] },	/*  MV IAC processor				*/
	{ &IAC_dev[ 1] },
	{ &IAC_dev[ 2] },
	{ &IAC_dev[ 3] },
	{ &IAC_dev[ 4] },
	{ &IAC_dev[ 5] },
	{ &IAC_dev[ 6] },
	{ &IAC_dev[ 7] },
	{ &IAC_dev[ 8] },
	{ &IAC_dev[ 9] },
	{ &IAC_dev[10] },	/*  MV IAC processor				*/
	{ &IAC_dev[11] },
	{ &IAC_dev[12] },
	{ &IAC_dev[13] },
	{ &IAC_dev[14] },
	{ &IAC_dev[15] },
	{ &IAC_dev[16] },
	{ &IAC_dev[17] },
	{ &IAC_dev[18] },
	{ &IAC_dev[19] },
	{ &IAC_dev[20] },	/*  MV IAC processor				*/
	{ &IAC_dev[21] },
	{ &IAC_dev[22] },
	{ &IAC_dev[23] },
	{ &IAC_dev[24] },
	{ &IAC_dev[25] },
	{ &IAC_dev[26] },
	{ &IAC_dev[27] },
	{ &IAC_dev[28] },
	{ &IAC_dev[29] },

	{ &MSIAC_dev[0] },
	{ &MSIAC_dev[1] },
	{ &MSIAC_dev[2] },
	{ &MSIAC_dev[3] },
	{ &MSIAC_dev[4] },
	{ &MSIAC_dev[5] },

	{ &SCP_dev	    },	/*  MV SCP processor				*/
 	{ &drt_dev	    },	/*  MV Opus-style DRT driver			*/
	{ &duart_dev	    },	/*  MV Aardvark-style DUART driver		*/
#endif  /*  PRODUCT_EMV  */
	{ &dap_dev	    },	/*  Unicorn-type disk controller		*/


	{ &nsi_dev	    },	/*  special Native System Interface "device"	*/

	{ &tti0_dev	    },
	{ &tto0_dev	    },
	{ &tti1_dev , TRUE  },
	{ &tto1_dev , TRUE  },
	{ &tti2_dev	    },	/*  serial port type TTY interfaces		*/
	{ &tto2_dev	    },

#if	defined(PRODUCT_EMV) || defined(TARGET_MV)
		/*  only TTY0, TTY1 and TTY2 supported right now  */
#else
	{ &tti3_dev	    },
	{ &tto3_dev	    },
	{ &tti4_dev	    },
	{ &tto4_dev	    },
	{ &tti5_dev	    },
	{ &tto5_dev	    },
	{ &tti6_dev	    },
	{ &tto6_dev	    },
	{ &tti7_dev	    },
	{ &tto7_dev	    },
	{ &tti8_dev	    },
	{ &tto8_dev	    },
	{ &tti9_dev	    },
	{ &tto9_dev	    },
#endif	/*  (PRODUCT_EMV) || defined(TARGET_MV)  */

	{ &lpj_dev	    },	/*  LPJ						*/
	{ &mtj_dev	    },	/*  MTJ						*/

#if	defined(_CPU_ECLIPSE_)
	{ &ecc_dev	    },	/*  Eclipse memory parity or ERCC option	*/
#endif
#if	defined(PRODUCT_EMV) || defined(TARGET_MV)

	{ &map_dev  , TRUE  },	/*  Nova 4 MMPU					*/
	{ &fpu3_dev  , TRUE },	/*  Nova FPU (private init code sets up FPU1	*/

#else
	/*  Nova/Eclipse FPU  */
	{ &fpu3_dev  , TRUE },	/*  Nova FPU (private init code sets up FPU1	*/
			/*   and FPU2)					*/

#endif	/*  EMV  */


#endif	/*  _WH_DEMO_  */
#if	defined(_WH_DIO_)
			/*  ------ direct hardware access devs -------	*/
	
	                { &dio_dev01 }, { &dio_dev02 }, { &dio_dev03 }, { &dio_dev04 }, { &dio_dev05 }, { &dio_dev06 }, { &dio_dev07 },
	{ &dio_dev10 }, { &dio_dev11 }, { &dio_dev12 }, { &dio_dev13 }, { &dio_dev14 }, { &dio_dev15 }, { &dio_dev16 }, { &dio_dev17 },
	{ &dio_dev20 }, { &dio_dev21 }, { &dio_dev22 }, { &dio_dev23 }, { &dio_dev24 }, { &dio_dev25 }, { &dio_dev26 }, { &dio_dev27 },
	{ &dio_dev30 }, { &dio_dev31 }, { &dio_dev32 }, { &dio_dev33 }, { &dio_dev34 }, { &dio_dev35 }, { &dio_dev36 }, { &dio_dev37 },
	{ &dio_dev40 }, { &dio_dev41 }, { &dio_dev42 }, { &dio_dev43 }, { &dio_dev44 }, { &dio_dev45 }, { &dio_dev46 }, { &dio_dev47 },
	{ &dio_dev50 }, { &dio_dev51 }, { &dio_dev52 }, { &dio_dev53 }, { &dio_dev54 }, { &dio_dev55 }, { &dio_dev56 }, { &dio_dev57 },
	{ &dio_dev60 }, { &dio_dev61 }, { &dio_dev62 }, { &dio_dev63 }, { &dio_dev64 }, { &dio_dev65 }, { &dio_dev66 }, { &dio_dev67 },
	{ &dio_dev70 }, { &dio_dev71 }, { &dio_dev72 }, { &dio_dev73 }, { &dio_dev74 }, { &dio_dev75 }, { &dio_dev76 },
	/*  Note:  device codes <000> and <077> are internal codes (<000> may be used in later rev though)  */

#endif	/*  _WH_DIO_  */
	// original end of table indicator...

	{ NULL }
	} ;



	/*==============================================================*/
	/*			    io_null_routine			*/
	/*==============================================================*/

PUBLIC L_word io_null_routine( Dev_def * devp, S_word inst, S_word ac )
	{
	int		result ;

	/*--------------------------------------------------------------*/
	/*  undefined (null) device instruction handler			*/
	/*								*/
	/*  If 'inaction' in Dev_def struct is -1, return current	*/
	/*  value of 'dev_stop', else return value in 'inaction'	*/
	/*  (should be RET_OK or RET_IO_INSTRUCTION)			*/
	/*--------------------------------------------------------------*/

	result = (DEV_UNSUPPORTED_IO(devp) < 0)? dev_stop : DEV_UNSUPPORTED_IO(devp) ;
	if ( devp->code != 0 )
		{
		IO_TRACE_INST( dev_io_trace, stderr )
		IO_TRACE_RESULT( dev_io_trace, stderr, result )
		}
	DEV_RETURN( result, 0 )
	}	/*  end of 'io_null_routine'  */


	/*==============================================================*/
	/*		       io_set_null_routine			*/
	/*==============================================================*/

PUBLIC int io_set_null_routine( void * routine )
	{
	int		a ;

	/*--------------------------------------------------------------*/
	/*  Change I/O instruction handler for NULL devices.		*/
	/*								*/
	/*  enter:	routine		NULL if restore to original	*/
	/*				internal reNOVAte routine;	*/
	/*				else address of new I/O		*/
	/*				instruction handler.		*/
	/*--------------------------------------------------------------*/

	if ( routine == NULL )
		{
		routine = (void *) io_null_routine ;
		}

	for ( a = 0 ; a < 64 ; a++ )
		{
		null_dev[ a ].io_routine = routine ;
		}
	return ( 0 ) ;
	}	/*  end of 'io_set_null_routine'  */


	/*==============================================================*/
	/*			       io_inta				*/
	/*==============================================================*/

PUBLIC S_word io_inta( VOID_PROTO )
	{
	register int		a ;
	register Dev_def *	p ;
	register L_int		bmask ;
	register S_word		ac ;

	/*--------------------------------------------------------------*/
	/*  INTA (interrupt acknowledge) handler.			*/
	/*								*/
	/*  enter:	no parameters					*/
	/*								*/
	/*  return:	S_word		16-bit word of highest priority	*/
	/*				device interrupting, else 0.	*/
	/*								*/
	/*  Note:	Search from low bits (LSB) to high bits (MSB)	*/
	/*		in internal busy/done/intr/mask format to find	*/
        /*		highest priority device with done set and not	*/
	/*		masked out.  This means that priority is from	*/
	/*		LSB to MSB, just opposite of DG hardware mask.	*/
	/*		This -must- be reflected in INT_xxx definitions	*/
	/*		for all devices (i.e. unique, but in mask	*/
	/*		priority) or else funny things may happen in	*/
	/*		sensitive DG code.				*/
	/*								*/
	/*	In-line this in the main CPU code someday?		*/
	/*								*/
	/*	How can we optimize this later on?  Bit word to index	*/
	/*	table lookup?						*/
	/*								*/
	/*	External hardware devices have priority in this		*/
	/*	scheme in this implementation.				*/
	/*--------------------------------------------------------------*/

	ac = (S_word) nullINTA ;
			/*  (MicroNova returns -1 for no device!	*/
			/*   others may return 0, so let user control	*/
			/*   this option)				*/
	/*
	 * dev_intr = ((dev_intr & ~(INT_DEV)) | (dev_done & ~(dev_mask))) ;
	 */
	DEV_UPDATE_INTR
	if ( (a=DIO_INTA) != -1 )
		{
		ac = (S_word) a ;
		return ( (S_word) (lastINTA = ac) ) ;	/*  save & return device code  */
		}
	bmask = ((dev_intr & INT_DEV) /* & (-(L_int)(dev_intr & INT_DEV)) */ ) ;  /*  create LSB bit  */
	for ( a = 0 ; (p=dev_active[a]) != NULL ; a++ )
	    if ( (bmask & p->intbit) != 0 )
		{
		ac = (S_word) p->code ;
		break ;
		}

	return ( (S_word) (lastINTA = ac) ) ;		/*  save & return device code  */
	}	/*  end of 'io_inta'  */


	/*==============================================================*/
	/*			     io_mask_out			*/
	/*==============================================================*/

PUBLIC int io_mask_out( int nmask, Boolean hardware )
	{
	register int		i ;
	register Dev_def *	p ;

 	/*--------------------------------------------------------------*/
	/*  Mask out (disable) device interrupts according to masks.	*/
	/*								*/
	/*  enter:	nmask		Nova/Eclipse 16-bit device mask	*/
	/*				(hardware, not internal, format)*/
	/*								*/
        /*  return:	S_word		inputted device mask		*/
	/*								*/
	/*  All "active" devices will be tested for a priority interrupt*/
	/*  mask that matches the mask specified;  the corresponding	*/
	/*  internal (32-bit) mask bit is set accordingly.		*/
	/*								*/
	/*  'dev_intr' is updated with new 'done' status of all		*/
	/*  unmasked devices.						*/
	/*								*/
	/*  Global 'lastMSKO' is updated with new DG mask.		*/
	/*								*/
	/*  In-line this in the main CPU code someday?			*/
	/*--------------------------------------------------------------*/

	dev_mask = 0 ;	/*  start with no masked out devices	*/
	for ( i = 0 ; (p=dev_active[i]) != NULL ; i++ )
	    if ( (nmask & p->mask) != 0 )
		{
		/*  Note masking with INT_DEV to insure only valid	*/
		/*  device bits through...				*/

		dev_mask |= (L_word) (p->intbit & INT_DEV) ;
		}
	DEV_UPDATE_INTR
	if (hardware) {
	    DIO_MSKO( nmask )	/*  do it in hardware if supported	*/
	}
	return ( (lastMSKO=nmask) ) ;
	}	/*  end of 'io_mask_out'  */


	/*==============================================================*/
	/*			       io_reset				*/
	/*==============================================================*/

PUBLIC int io_reset( Boolean clear_ion )
	{
	register Dev_def *	p ;
        register int		a ;

	/*--------------------------------------------------------------*/
	/*  Reset I/O device(s) defined and active in the system.	*/
	/*--------------------------------------------------------------*/

	dev_mask = 0 ;	/*  start with no masked out devices	*/
	for ( a = 0 ; (p=dev_active[a]) != NULL ; a++ )
	    if ( p->reset_routine != NULL )
		{
		/*------------------------------------------------------*/
		/*  do any cleanup action needed for active devices,	*/
		/*  (not those defined in the 'dev_init_table')		*/
		/*------------------------------------------------------*/

		(*p->reset_routine)( p ) ;
		}

	if ( IS_NULL_DEV(dev_table[63]) )
		{
		/*  CPU was not in table, so force I/O reset to CPU	*/
		/*  (i.e. CPU "device" was not enabled by user)		*/

		(*cpu_dev.reset_routine)( &cpu_dev) ;
		}

	if ( clear_ion )
		{
		DEV_CLEAR_INTR( INT_ION )
		DEV_SET_INTR( INT_NO_ION_PENDING )
		}

	/*  CPU reset_routine should clear busy, done, mask, intr and	*/
	/*  'io_mask_out()'.						*/

	user_reset() ;

	/* no more RDOS, eh?
	 *
	 * rdos_mode = FALSE ;
	 */

	DIO_IORST		/*  do it in hardware if supported	*/

	return ( 0 ) ;
	}	/*  end of 'io_reset'  */


		/*----------------------------------------------*/
		/*		   io_next_name			*/
		/*----------------------------------------------*/

	static char * io_next_name( char * init )
		{
		static char *	next_ptr	= NULL ;
		static char	next_name[30]	= { 0 } ;
		int		a ;

		/*------------------------------------------------------*/
		/*  Simple string tokenization routine: pass [next]	*/
		/*  token in string back to caller.			*/
		/*							*/
		/*	Maximum string size is 29 chars in this rev;	*/
		/*	separators are ",;:/ \t"			*/
		/*------------------------------------------------------*/

		if ( init != NULL )
			{
			next_ptr = init ;
			return ( NULL ) ;
			}
		if ( next_ptr == NULL )
			{
			return ( NULL ) ;
			}
		if ( *next_ptr == '\0' )
			{
			return ( NULL ) ;
			}
		memset( &next_name[0], 0, sizeof(next_name) ) ;
		for ( a = 0 ;  *next_ptr != '\0' ; next_ptr++, a++ )
			{
			if ( strchr(",;:/ \011",*next_ptr) != NULL )
				{
				next_ptr++ ;
				break ;
				}
			if ( a < (sizeof(next_name) - 1) )
				{
				next_name[a] = *next_ptr ;
				}
			}
		return ( &next_name[0] ) ;
		}	/*  end of 'io_next_name'  */


		/*----------------------------------------------*/
		/*		      io_error			*/
		/*----------------------------------------------*/

	static int io_error( char * message, char * arg )
		{
		if ( message != NULL )
			{
			printf( "\r\n  Error: " ) ;
			}
		if ( arg != NULL )
			{
			printf( message, arg ) ;
			}
		else if ( message != NULL )
			{
			printf( message ) ;
			}
		fflush( stdout ) ;
		return ( -1 ) ;
		}	/*  end of 'io_error'  */


	/*==============================================================*/
	/*			     io_get_bit				*/
	/*==============================================================*/

PUBLIC L_word io_get_bit( VOID_PROTO )
	{
	int		a ;
	L_word		bits ;
	L_word		m ;

	/*--------------------------------------------------------------*/
	/*  Return unused 'dev_int' bit.				*/
	/*								*/
	/*  enter:	no parameters					*/
	/*								*/
	/*  return:	   0	no bit available(!) - all are in use	*/
	/*		!= 0	valid device bit to use			*/
	/*								*/
	/*	Bits are currently returned from right (LSB) to left	*/
	/*	(MSB), but may be changed or be more sophisticated	*/
	/*	later on.  This may affect the INTA (io_inta()) code	*/
	/*	found earlier in this module.				*/
	/*--------------------------------------------------------------*/

	/*  find all internal device bits currently in use  */

	for ( bits = a = 0 ; a < 64 ; a++ )
		{
		bits |= dev_table[a]->intbit ;
		}
	bits &= (INT_STACK_FAULT - 1) ;		/*  mask to user bits	*/
						/*  (this could be	*/
						/*   sanity check)	*/
	for ( m = 1 ; m != 0 ; m <<= 1 )	/*  find faster alg eh?	*/
	    if ( (m & bits) == 0 )
		{
		return ( m ) ;			/*  found available bit	*/
		}
	return ( 0 ) ;				/*  OOPS, no bit free!	*/
	}	/*  end of 'io_get_bit'  */


	/*==============================================================*/
	/*			    io_find_dev				*/
	/*==============================================================*/

PUBLIC Dev_def * io_find_dev( char * name )
	{
	Dev_def *	p ;
	Dev_def *	m ;
        int		a ;
	int		d ;

	/*--------------------------------------------------------------*/
	/*  Find device table entry corresponding to device name passed	*/
	/*  else return NULL.						*/
	/*								*/
	/*  enter:	name		char * to device name string	*/
	/*								*/
	/*  return:	NULL		no such device name found	*/
	/*		!= NULL		Dev_def * to device structure	*/
	/*								*/
	/*								*/
	/*	Name string testing is case INsensitive.		*/
	/*	Make sure name is non-null and is not a null string.	*/
	/*	Device name is that defined in device init table;	*/
	/*	Device number that is in the current interrupt table.	*/
	/*								*/
	/*  search in following order:					*/
	/*								*/
	/*	1) full match of device name				*/
	/*	2) if name is 2 characters, then search for the first	*/
	/*		two characters of device name in the active	*/
	/*		device table [NOT the whole device table]	*/
	/*--------------------------------------------------------------*/

	/*  search for full match  */

	m = NULL ;
	/*
	if ( name )
	    if ( *name )
		{
		for ( v = d = a = 0, base = 8 ; isdigit(name[a]) ; ++a )
			{
			if ( (name[a] == '8') || (name[a] == '9') )
			   if ( base != 10 )
			      for ( v = 0L, b = 1 ; num != 0 ; num >>= 3, b *= 10 )
				{
				v += ((num & 0x07) * b) ;
				}
			v = (v * base) + (name[a] - '0') ;
			}
		if ( name[a] == '.' )
			{
			if ( a > 0 )
				{
				++a ;
				}
			}
		if ( name[a] == '\0' )
			{
			some type of number
			}
		do other checking 
		}
	 */
	/*  check for absolute octal number specified, device must be	*/
	/*  already in interrupt table to eliminate ambiguity		*/
	/*  (what about a hex, decimal number, or number with trailing	*/
	/*   '.'?)							*/

	d = 0 ;
	for ( a = 0 ; isdigit(name[a]) ; a++ )
		{
		d = (d * 8) + (name[a] - '0') ;
		if ( (name[a] == '8') || (name[a] == '9') )
			{
			d = 0 ;
			break ;
			}
		}
	if ( name[a] == '\0' )
	    if ( d != 0 )
		{
		if ( (d < 0) || (d > 63) )
			{
			return ( NULL ) ;
			}
		if ( IS_NULL_DEV(dev_table[d]) )
			{
			return ( NULL ) ;
			}
		return ( dev_table[d] ) ;
		}

	/*  no device number found - now check for actual name  */

	if ( name != NULL )
	   for ( a = 0 ; (p=dev_init_table[a]) != NULL ; a++ )
	      if ( stricmp(p->name,name) == 0 )	
		{
		/*  found a match  */

		if ( m != NULL )
			{
			m = NULL ;	/*  oops - dup name found -	*/
			break ;		/*  see if a 2-char name, else	*/
			}		/*  fail the search		*/
		m = p ;
		}

	/*  full name match not found - search for 2-character match in	*/
	/*  the ACTIVE device table for user convenience		*/

	if ( m == NULL )
	  if ( strlen(name) == 2 )
	    for ( a = 0 ; (p=dev_active[a]) != NULL ; a++ )
	      if ( strnicmp(p->name,name,2) == 0 )	
		{
		/*  found a match  */

		if ( m != NULL )
			{
			return ( NULL ) ;  /*  oops, ambiguous name!  */
			}
		m = p ;
		}

	return ( m ) ;		/*  return our findings  */
	}	/*  end of 'io_find_dev'  */


	/*==============================================================*/
	/*			     io_find_unit			*/
	/*==============================================================*/

PUBLIC Dev_unit * io_find_unit( char * name )
	{
	Dev_def *	p ;
        int		a ;
	char *		bp ;
	char *		bp1 ;
	String		tmp ;

	/*--------------------------------------------------------------*/
	/*  Find device unit entry corresponding to device name plus	*/
	/*  optional unit number passed, else return NULL.		*/
	/*								*/
	/*  enter:	name		char * to device unit string	*/
	/*								*/
	/*  return:	NULL		no such device name found	*/
	/*		!= NULL		Dev_def * to device structure	*/
	/*								*/
	/*								*/
	/*	Name string testing is case INsensitive.		*/
	/*	Make sure name is non-null and is not a null string.	*/
	/*	Device name may be used for devices with only single	*/
	/*		unit associated with the device.		*/
	/*	Device name is that defined in device definition table	*/
	/*		plus a unit number (in range of 0-xx) within	*/
	/*		the bounds specified by 'unit_count'.		*/
	/*--------------------------------------------------------------*/

	if ( name != NULL )
	   if ( *name != '\0' )
	      if ( strlen(name) < (STRING_SIZE - 1) )
		{
		strcpy( tmp, name ) ;
		p = io_find_dev( tmp ) ;
		if ( p != NULL )
			{
			/*  found device, but no unit number specified	*/
			/*  this is okay if only one unit exists on	*/
			/*  device, otherwise it is ambiguous		*/

			return ( (p->unit_count != 1)? NULL : p->units ) ;
			}

		/*  check for device with unit number (name is >= 1	*/
		/*   character per above); search for ':' separator	*/

		bp = strchr( tmp, ':' ) ;
		if ( bp == NULL )
			{
			/*  no ':' found, so see if this is the short	*/
			/*  format name...				*/

			for ( bp1 = &tmp[0] ; *bp1 != '\0' ; bp1++ )
			    if ( isdigit(*bp1) )
				{
				strinsrt( ':', bp1, 0 ) ;
				bp = bp1 ;
				break ;
				}

			/*  now have name in form X1X2[X3]:N1N2..  */

			if ( bp == NULL )
				{
				return ( NULL ) ;/*  no ':' and no	*/
						 /*  ASCII digit found	*/
				}
			}

		*bp = '\0' ;		/*  terminate dev name at ':'	*/
		p = io_find_dev( tmp ) ;
		*bp = ':' ;		/*  restore original name's ':'	*/
		if ( p == NULL )
			{
			return ( NULL ) ;	/*  no such device!	*/
			}

		/*  get unit number or default to unit 0  */

		for ( a = 0, bp++ ; *bp != '\0' ; bp++ )
			{
			if ( ! isascii(*bp) )
				{
				return ( NULL ) ;	/* illegal char	*/
				}
			if ( ! isdigit(*bp) )
				{
				return ( NULL ) ;	/* illegal char	*/
				}
			a = (a * 10) + (int) (*bp - '0') ;
			}

		if ( p->unit_count > a )
			{
			/*  unit is valid  */

			return ( &p->units[a] ) ;
			}
		/*  bad unit # specified  */
		}
	return ( NULL ) ;
	}	/*  end of 'io_find_unit'  */


	/*==============================================================*/
	/*			       io_enable			*/
	/*==============================================================*/

PUBLIC int io_enable( Dev_def * devp )
	{
	Dev_def *	p2 ;
	Dev_unit *	p3 ;
	int		a, b, c ;
	String		info ;

	/*--------------------------------------------------------------*/
	/*  Enable recognition of specified I/O device			*/
	/*								*/
	/*  enter:	devp	Dev_dev * of device to enable		*/
	/*								*/
	/*  return:	-1	error encountered (message displayed)	*/
	/*		 0	all OK, Harvey				*/
	/*								*/
	/*	Do test for following conditions:			*/
	/*								*/
	/*		1	invalid device code			*/
	/*		2	duplicate device name			*/
	/*		3	duplicate device code			*/
	/*		4	duplicate busy/done/interrupt bit	*/
	/*			(unless bit is INT_DIO)			*/
	/*		5	invalid internal interrupt priority bit	*/
	/*		6	unit count difference			*/
	/*								*/
	/*  Notes:	user device init routine called -before- this	*/
	/*		device has been placed in the device table.	*/
	/*--------------------------------------------------------------*/

	if ( devp == NULL )
		{
		io_error( "invalid <NULL> 'io_enable' pointer", NULL ) ;
		return ( -1 ) ;
		}

	if ( devp->name == NULL )
		{
		sprintf( &info[0], "invalid device name for device <%03o>", devp->code ) ;
		io_error( info, NULL ) ;
		return ( -1 ) ;
		}

	if ( devp->io_routine == NULL )
		{
		sprintf( &info[0], "NULL I/O handler for device %s <%03o>", devp->name, devp->code ) ;
		io_error( info, NULL ) ;
		return ( -1 ) ;
		}

	if ( (devp->code < 0) || (devp->code > 077) )
		{
		sprintf( &info[0], "invalid device code for device %s <%03o>", devp->name, devp->code ) ;
		io_error( info, NULL ) ;
		return ( -1 ) ;
		}

	/*  test for valid priority interrupt mask  */

	if ( devp->mask != 0 )
	    if ( (devp->mask & ~(0x0FFFF)) != 0 )
		{
		sprintf( &info[0], "illegal priority interrupt mask value %d for %s", devp->mask, devp->name ) ;
		io_error( info, NULL ) ;
		return ( -1 ) ;
		}

	/*  test for unit count/pointer conflict  */

	if ( devp->unit_count != 0 )
		{
		if ( devp->units == NULL )
			{
			sprintf( &info[0], "%d unit(s) defined but no buffer(s) for device %s <%03o>", devp->unit_count, devp->name, devp->code ) ;
			io_error( info, NULL ) ;
			return ( -1 ) ;
			}

		/*  place owning Dev_def pointer into each unit table		*/
		/*  Don't init any other items at this point			*/

		for ( c = 0, p3 = devp->units ; c < devp->unit_count ; c++, p3++ )
			{
			p3->owner = devp ;
			}
		}

	/*  device already enabled?  */

	if ( IS_NOT_NULL_CODE( devp->code ) )
		{
		sprintf( &info[0], "device %s <%03o> already enabled", devp->name, devp->code ) ;
		io_error( info, NULL ) ;
		return ( -1 ) ;
		}

	sprintf( info, "%-8s %03o   ", devp->name, devp->code ) ;
	if (devp->description)
		{
		free (devp->description) ;
		}
	devp->description = strdup(info);

	/*  perform any device-specific initialization  */

	if ( devp->init_routine != NULL )
		{
		a = (*devp->init_routine)( devp ) ;
		if ( a < 0 )
			{
			sprintf( &info[0], "error from initialization routine for device %s <%03o>", devp->name, devp->code ) ;
			io_error( info, NULL ) ;
			return ( -1 ) ;
			}
		}

	/*  if the device is an externally-interrupting device with a device code then
	 *  dynamically allocate an internal bit for him...
	 *  but only if it is not a special DIO device.
	 */

	if ( devp->intbit & INT_DEV )
	    if ( devp->intbit != INT_DIO )
		{
		L_word		z ;
		Reg_def *	rp ;

		/*  dynamically allocate a bit for us  */

		z = io_get_bit() ;
		if ( z == 0 )
			{
			io_error( "no int bits available", NULL ) ;
			}
		devp->intbit = z ;
		if ( devp->regs )
			{

			for ( rp = devp->regs ; rp->name != NULL ; rp++ )
			  if ( rp->kind == REG_T_LWORD )
			    if (((void *) rp->addr == (void *) &dev_busy)
						||
				((void *) rp->addr == (void *) &dev_done)
						||
				((void *) rp->addr == (void *) &dev_intr)
						||
				((void *) rp->addr == (void *) &dev_busy)
			       )
				{
				rp->offset = (unsigned long) z ;
				}
			}
		}

	/*  test for valid internal busy/done/interrupt bit  */

	if ( devp->intbit != 0 )		/*  if internal interrupt bit defined...  */
	  if ( devp->intbit != INT_DIO )	/*  if not special DIO device...  */
	    if ( (stricmp(devp->name,"MMU") != 0) && (stricmp(devp->name,"MMPU") != 0) /* memory map */ )
	      if ( ((devp->intbit & INT_DEV) == 0) || (devp->intbit >= INT_DEV) )
		{
		sprintf( &info[0], "Warning: illegal internal device busy/done/interrupt bit 0x%08x for %s", devp->intbit, devp->name ) ;
		io_error( info, NULL ) ;
		/*
		return ( -1 ) ;
		 */
		}

	/*  (have special "already init'ed" bit for internal use someday?)  */

	/*----------------------------------------------------------------------*/
	/*  allow any device-dependent init code to execute before we do our	*/
	/*  own processing; device code and other items may be changed by init	*/
	/*  code(!)								*/
	/*----------------------------------------------------------------------*/
	/*									*/
	/*  WARNINGS:	this may cause a problem with devices that are really	*/
	/*		multiple devices or define multiple device codes because*/
	/*		error conditions caught below will not be know to the	*/
	/*		device-specific init code.  This currently affects the	*/
	/*		Nova FPU, but only FPU3 is defined in the init table at	*/
	/*		the beginning of this module and the FPU definition is	*/
	/*		very well controlled, but just watch out.  If only FPU3	*/
	/*		is defined then we will init FPU1 and FPU2, but let the	*/
	/*		following code set FPU3 in the active table.		*/
	/*									*/
	/*		The MUX driver might need the device-specific init	*/
	/*		to execute before the general checking code so special	*/
	/*		device table modifications are made.			*/
	/*----------------------------------------------------------------------*/

	/*  check for valid device code AFTER device-specific init routine	*/
	/*  in case modified above.						*/

	/*  WARNING:	device code must be specified and be in range of 0 - 63	*/
	/*		so VC display routines will properly work!		*/

	if ( (devp->code < 0) || (devp->code > 077) )
		{
		sprintf( &info[0], "invalid device code for device %s <%03o>", devp->name, devp->code ) ;
		io_error( info, NULL ) ;
		return ( -1 ) ;
		}

	for ( b = 0 ; b < 64 /*  */ ; b++ )
	    if ( IS_NOT_NULL_CODE(b) )
		{
		/*  check for duplicate name  */

		p2 = dev_table[ b ] ;
		if ( stricmp(devp->name,p2->name) == 0 )
			{
			sprintf( &info[0], "duplicate device names for device %s <%03o> and <%03o>", devp->name, devp->code, p2->code ) ;
			io_error( info, NULL ) ;
			return ( -1 ) ;
			}

		/*  check for duplicate device code  */

		if ( devp->code == p2->code )
			{
			sprintf( &info[0], "duplicate device code <%03o> for %s and %s", devp->code, devp->name, p2->name ) ;
			io_error( info, NULL ) ;
			return ( -1 ) ;
			}

		/*  check for duplicate busy/done/interrupt bit flag  */

		if ( (devp->intbit & p2->intbit) != 0 )
		    if ( devp->intbit != INT_DIO )
			{
			sprintf( &info[0], "duplicate internal busy/done/interrupt bit 0x%0x for %s and %s", devp->intbit, devp->name, p2->name ) ;
			io_error( info, NULL ) ;
			return ( -1 ) ;
			}
		}	/*  end of checking against every other enabled device  */

	/*  (use generic bit indicating enable/disable, then	*/
	/*   use io_enable/disable common code to do dirty	*/
	/*   work?)						*/

	/*  device table register refs to dev_xxx need to be	*/
	/*  modified with dynamically assigned bit value;	*/
	/*  regs LWORD, dev_xxx, and base 2.			*/

	/*  everything OK according to simple checks made...	*/

	dev_table[ devp->code ] = devp ;		/*  set our device table, by code	*/
	for ( a = 0 ; dev_active[a] != NULL ; a++ )
		;
	dev_active[ a     ] = devp ;
	dev_active[ (a+1) ] = NULL ;

	return ( 0 ) ;
	}	/*  end of 'io_enable'  */


	/*==============================================================*/
	/*			       io_disable			*/
	/*==============================================================*/

PUBLIC int io_disable( Dev_def * devp )
	{
	int		a ;
	String		info ;

	/*--------------------------------------------------------------*/
	/*  disable support of specified I/O device			*/
	/*								*/
	/*  enter:	devp	Dev_dev * of device to enable		*/
	/*								*/
	/*  return:	-1	error encountered (message displayed)	*/
	/*		 0	all OK, Harvey				*/
	/*								*/
	/*  WARNING:	Nova FPU code co-ordinated with this code to	*/
	/*		modify 'dev_active[]' table, so if this code	*/
	/*		changes so must the Nova FPU disable code in	*/
	/*		FPU.C module.					*/
	/*--------------------------------------------------------------*/

	/*  check/set other status flag here?  */

	if ( devp == NULL )
		{
		io_error( "invalid <NULL> 'io_disable' pointer", NULL ) ;
		return ( -1 ) ;
		}

	if ( IS_NULL_DEV(dev_table[devp->code]) )
		{
		sprintf( &info[0], "device %s <%03o> not enabled", devp->name, devp->code ) ;
		io_error( info, NULL ) ;
		return ( -1 ) ;
		}

	/*  reset the device  */

	if ( devp->reset_routine != NULL )
		{
		(*devp->reset_routine)( devp ) ;
		}

	/*  clean up all event queue entries  */

	for ( a = 0 ; a < devp->unit_count ; a++ )
		{
		EVENT_CANCEL( &devp->units[a] )
		}

	io_close_file( devp ) ;

	DEV_CLEAR_BUSY( devp )		/*  clear BZ and DN	*/
	DEV_CLEAR_DONE( devp )		/*  just in case	*/
	DEV_UPDATE_INTR			/*  update interrupts	*/

	/*  perform any device-specific termination code, eh?	*/
	/*  (make this call after all other cleanups)	s	*/

	if ( devp->term_routine != NULL )
		{
		(*devp->term_routine)( devp ) ;
		}

	sprintf( info, "%-8s <disabled>", devp->name) ;
	if (devp->description)
		{
		free (devp->description);
		}
	devp->description = strdup(info);

	dev_table[ devp->code ] = &null_dev[ devp->code ] ;
	DEV_UNSUPPORTED_IO( dev_table[ devp->code ] ) = -1 ;	/*  set to default 'dev_stop' operation  */
	for ( a = 0 ; dev_active[a] != NULL ; a++ )
	    if ( devp == dev_active[a] )
		{
		/*  shuffle items up  */
		for ( ; dev_active[a] != NULL ; a++ )
			{
			dev_active[ a ] = dev_active[ (a+1) ] ;
			}
		break ;
		}

	/*  if internal bit is to standard device then set our table's bit
	 *  to indicate dynamically allocated internal bit...
	 */

	if ( devp->intbit & INT_DEV )
		{
		devp->intbit = -1L ;
		}

	return ( 0 ) ;
	}	/*  end of 'io_disable'  */


	/*==============================================================*/
	/*			  io_not_supported			*/
	/*==============================================================*/

PUBLIC int io_not_supported( char * dname, int mode )
	{
	String		info ;
	Dev_def *	devp ;
	int		devnum ;

	/*--------------------------------------------------------------*/
	/*  Set system action to I/O instruction to unsupported device	*/
	/*								*/
	/*  enter:	devp	Dev_dev * of device to enable		*/
	/*		mode	-1 = default				*/
	/*			 0 = ignore (changed here to RET_OK	*/
	/*			      in case values change)		*/
	/*			>0 = break to VC (changed here to	*/
	/*			      RET_IO_INSTRUCTION)		*/
	/*								*/
	/*  return:	-1	error encountered (message displayed)	*/
	/*		 0	all OK, Harvey				*/
	/*--------------------------------------------------------------*/

	if ( dname == NULL )
		{
		io_error( "invalid <NULL> 'io_not_supported' name pointer", NULL ) ;
		return ( -1 ) ;
		}

	devp = io_find_dev( dname ) ;
	if ( devp == NULL )
	    if ( strisinteger(dname) )
		{
		sscanf( dname, "%i", &devnum ) ;
		if ( (devnum >= 0) && (devnum <= 63) )
			{
			devp = dev_table[ devnum ] ;
			}
		}

	if ( devp == NULL )
		{
		io_error( "invalid device name or number", NULL ) ;
		return ( -1 ) ;
		}

	if ( IS_NOT_NULL_DEV(devp) )
		{
		/*  device exists - see if it enabled  */

		if ( dev_table[devp->code] != &null_dev[devp->code] )
			{
			sprintf( &info[0], "device %s <%03o> already enabled", devp->name, devp->code ) ;
			io_error( info, NULL ) ;
			return ( -1 ) ;
			}
		/*  not enabled - let's continue  */
		}
	if ( mode < 0 )
		{
		mode = -1 ;			/*  use whatever default (dev_stop) at time instruction hit  */
		}
	else if ( mode == 0 )
		{
		mode = RET_OK ;			/*  ignore I/O reference  */
		}
	else
		{
		mode = RET_IO_INSTRUCTION ;	/*  break to VC  */
		}
	DEV_UNSUPPORTED_ACTION( devp->code ) = mode ;	/*  set final result  */
	return ( 0 ) ;
	}	/*  end of 'io_not_supported'  */



	/*==============================================================*/
	/*			  io_attach_common			*/
	/*==============================================================*/

PUBLIC int io_attach_common( Dev_unit * unitp, char * fname, Dev_unit * unitp1 )
	{
	FILE *		fp ;
	char *		modep ;
	String		buff ;
	int		r ;

	/*--------------------------------------------------------------*/
	/*  Attach or share specified file to the designated device	*/
	/*  unit.							*/
	/*								*/
	/*  enter:	uptr	device unit pointer			*/
	/*		fname	file name to associate with unit	*/
	/*								*/
	/*  return:	-1	file already attached to unit		*/
	/*		 0	file attached successfully		*/
	/*		 1	error attaching file to unit, or	*/
	/*			internal unit table consistency error	*/
	/*								*/
	/*  Notes:	Unit 'tmp1' - 'tmp4' are cleared!		*/
	/*		DEV_U_VARIABLE cleared.				*/
	/*		DEV_U_SUPPRESS_OPEN is checked for open.	*/
	/*		DEV_U_ATTACHED set				*/
	/*		DEV_U_POLLABLE pollable if 'isatty' set		*/
	/*			(should this be fisatty() some rev?)	*/
	/*								*/
	/*  Future:	pass error FILE * or NULL.			*/
	/*		reset or not to reset in code?			*/
	/*			(at least move it to end of this code)	*/
	/*--------------------------------------------------------------*/

	if ( unitp == NULL )
		{
		return ( -1 ) ;			/*  no unit specified  */
		}
	if ( unitp->owner == NULL )
		{
		sprintf( buff, "  Error: invalid device table pointer, file '%s'", fname ) ;
		vc_error( buff ) ;
		return ( 1 ) ;			/*  invalid device structure	*/
		}
	if ( (fname) && (unitp1) )
		{
		return ( -1 ) ;			/*  both fname and unitp set (shared and open)  */
		}
	if ( (fname == NULL) && (unitp1 == NULL) )
		{
		return ( -1 ) ;
		}
	if ( unitp->fname != NULL )
		{
		sprintf( buff, "\r\n  detaching %s file '%s'", unitp->owner->name, unitp->fname ) ;
		vc_putstr( buff ) ;

		if ( unitp->owner->detach_routine != NULL )
			{
			r = (*unitp->owner->detach_routine)( unitp ) ;
			}
		else
			{
			r = io_detach( unitp ) ;
			}
		if ( r < 0 )
			{
			sprintf( buff, "  Error:  detaching '%s' file '%s'", unitp->owner->name, unitp->fname ) ;
			vc_error( buff ) ;
			return ( -1 ) ;
			}
//$$$		return ( -1 ) ;			/*  device already attached	*/
		}
	if ( unitp1 )
		{
		if ( (unitp1->owner == NULL) || (unitp1->fp == NULL) )
			{
			return ( -1 ) ;		/*  bad unitp1 or not opened  */
			}
		}
	if ( unitp->fp == NULL )
		{
		unitp->flags &= (S_word) ~(DEV_U_VARIABLE) ;
		fp = NULL ;		/*  assume not pre-opened and	*/
		modep = "r+b" ;		/*  read, write, binary mode	*/
		/*  ($$$ do read/write mode check here someday)  */

		if ( fname )
			{
			if ( ! (unitp->flags & DEV_U_SUPPRESS_OPEN))
			    for ( ; ! (fp) ; )
				{
				fp = fopen( fname, modep ) ;

				if ( ! (fp) )
					{
					/*  create file if it doesn't exist and user wants to  */

					if ( errno == ENOENT )
						{
						/*  try to create file if it does not already exist  */
						/*  ($$$ do read/write mode check here someday  */

						/*  check with user first!  */

						r = vc_yes_no( "file does not exist - shall I create it" ) ;
						if ( r == 1 )
							{
							//$$$ modep = "w+b" ;	retain original open mode
							fp = fopen( fname, "w+b" ) ;
							if ( ! (fp) )
								{
								vc_printf( "\r\n  Error:  file '%s' could not be created ", fname ) ;
								return ( 1 ) ;
								}
							vc_printf( "\r\n  file '%s' created ", fname ) ;
							/* close file so can re-open in proper mode */
							fclose( fp ) ;
							fp = NULL ;
							}
						else
							{
							return ( -1 ) ;
							}
						}
					else if ( errno == EACCES )
						{
						vc_printf( "\r\n  Error:  file '%s' can't be accessed", fname ) ;
						return ( 1 ) ;
						}
					else
						{
						/*  use perror in here sometime?  */
						vc_printf( "\r\n  Error:  file '%s' open error [errno = %d]", fname, errno ) ;
						return ( 1 ) ;		/*  bad open		*/
						}
					}
				else
					{
					Dev_def *devp = unitp->owner;
					char tag[100];
					WH_OPTIONS options[] =
						{
						{ XIO_TAG, 0, (void *) tag },
						WH_OPTIONS_END
						};

					if (devp->unit_count < 2) {
						strcpy (tag, devp->name);
					} else {
						sprintf (tag, "%s:%d", devp->name, unitp - devp->units);
					}
					xio_SetInfo (fp, options);
					}
				}

			/*  file opened up OK, save the info	*/

			unitp->fp = fp ;
			unitp->fname = strdup( fname ) ;
			if ( unitp->fname == NULL )
				{
				sprintf( buff, "  Error: memory allocation error for name '%s'", fname ) ;
				vc_error( buff ) ;
				fclose( fp ) ;
				unitp->fp = NULL ;
				}
			}
		else
			{
			sprintf( buff, "<shared with %s>", unitp1->owner->name ) ;
			unitp->fp = unitp1->fp ;
			unitp->fname = strdup( buff ) ;
			if ( unitp->fname == NULL )
				{
				sprintf( buff, "  Error: memory allocation error for name '%s'", fname ) ;
				vc_error( buff ) ;
				unitp->fp = NULL ;
				}
			unitp->flags |= DEV_U_SHARED ;
			}
		/*  do an I/O reset (needed to start polling events for some devices)  */

		/*  what if multiple unit device - do reset then or only
		 *  for first unit??
		 */
		if ( unitp->owner->reset_routine != NULL )
			{
			/* (should not do a RESET here, move in later rev) */
			/*  This does start polling if pollable!	*/
			(*unitp->owner->reset_routine)( unitp->owner ) ;
			}
		unitp->flags &= (S_word) ~(DEV_U_VARIABLE) ;
		unitp->flags |= (S_word)  (DEV_U_ATTACHED) ;
		if (fp && isatty(fileno(fp)) )
			{
			unitp->flags |= (S_word) (DEV_U_POLLABLE) ;
			}
		unitp->tmp1 = 0 ;		/*  clear temporaries	*/
		unitp->tmp2 = 0 ;
		unitp->tmp3 = 0 ;
		unitp->tmp4 = 0 ;
		return ( 0 ) ;			/*  good return		*/
		}
	return ( -1 ) ;				/*  already open	*/
	}	/*  end of 'io_attach_common'  */


	/*==============================================================*/
	/*			     io_attach				*/
	/*==============================================================*/

PUBLIC int io_attach( Dev_unit * unitp, char * fname )
	{
	return ( io_attach_common( unitp, fname, NULL ) ) ;
	}	/*  end of 'io_attach'  */


	/*==============================================================*/
	/*			      io_share				*/
	/*==============================================================*/

PUBLIC int io_share( Dev_unit * unitp, Dev_unit * unitp1 )
	{
	return ( io_attach_common( unitp, NULL, unitp1 ) ) ;
	}	/*  end of 'io_share'  */


/*
	add deferred open
	add close if opened

 */

#define	IO_NL	"\r\n"

	/*==============================================================*/
	/*			     io_attach_ex			*/
	/*==============================================================*/

PUBLIC int io_attach_ex( Dev_unit * unitp, char * fname, Boolean autoClose, FILE * fpin, FILE * fpout )
	{
	Dev_def *	devp	= unitp->owner ;
	FILE *		fp ;
	char *		modep ;
	int		r ;

	/*--------------------------------------------------------------*/
	/*  Attach specified file to the designated device unit.	*/
	/*								*/
	/*  enter:	uptr	device unit pointer			*/
	/*		fname	file name to associate with unit	*/
	/*		fpin	FILE * to user input stream		*/
	/*			(or NULL if default wanted)		*/
	/*		fpout	FILE * to error stream			*/
	/*			(or NULL if no error report wanted)	*/
	/*								*/
	/*  return:	-1	file already attached to unit		*/
	/*		 0	file attached successfully		*/
	/*		 1	error attaching file to unit, or	*/
	/*			internal unit table consistency error	*/
	/*								*/
	/*  Notes:	Unit 'tmp1' - 'tmp4' are cleared!		*/
	/*--------------------------------------------------------------*/


	if ( devp == NULL )
		{
		if ( fpout )
			{
			fprintf( fpout, IO_NL "ATTACH error:  invalid owner value" ) ;
			fflush( fpout ) ;
			}
		return ( 1 ) ;
		}

	if ( ! autoClose )
	    if ( (unitp->fname != NULL) || (unitp->fp != NULL) )
		{
		if ( fpout )
			{
			fprintf( fpout, IO_NL "ATTACH error:  unit already attached" ) ;
			fflush( fpout ) ;
			}
		return ( 1 ) ;
		}

	/*  detach any currently-attached file first...  */

	if ( unitp->fname != NULL )
		{
		if ( fpout )
			{
			fprintf( fpout, IO_NL "DETACHing %s file '%s'", devp->name, unitp->fname ) ;
			fflush( fpout ) ;
			}
		if ( devp->detach_routine != NULL )
			{
			r = (*devp->detach_routine)( unitp ) ;
			}
		else
			{
			r = io_detach( unitp ) ;
			}
		if ( r < 0 )
			{
			if ( fpout )
				{
				fprintf( fpout, IO_NL "ATTACH error:  detaching '%s' file '%s'", devp->name, unitp->fname ) ;
				fflush( fpout ) ;
				}
			return ( -1 ) ;
			}
		}
	if ( unitp->fp )
		{
		/*  <some other error occurred?>  */
		return ( -1 ) ;
		}

	unitp->flags &= (S_word) ~(DEV_U_VARIABLE) ;
	fp = NULL ;		/*  assume not pre-opened and	*/
	modep = "r+b" ;		/*  read, write, binary mode	*/
	/*  ($$$ do read/write mode check here someday)  */
	if ( ! (unitp->flags & DEV_U_SUPPRESS_OPEN))
		{
		fp = fopen( fname, modep ) ;
		if ( ! (fp) )
			{
			/*  create file if it doesn't exist and user wants to  */

			if ( errno == ENOENT )
				{
				char	yesno[ 133 ] ;

				/*  try to create file if it does not already exist  */
				/*  ($$$ do read/write mode check here someday  */

				/*  check with user first!  */

				fprintf( fpout, IO_NL "file does not exist - shall I create it (Y/N)? " ) ;
				fflush( fp ) ;
				yesno[ 0 ] = '\0' ;
				fgets( yesno, (sizeof(yesno)-1), fpin ) ;
				vc_getstr( yesno, (sizeof(yesno) - 1), FALSE ) ;
				if ( (stricmp(yesno,"Y") == 0) || (stricmp(yesno,"YE") == 0) || (stricmp(yesno,"YES") == 0) || (stricmp(yesno,"1") == 0) )
					{
					modep = "w+b" ;
					fp = fopen( fname, modep ) ;
					if ( ! (fp) )
						{
						fprintf( fpout, IO_NL "ATTACH error:  file '%s' could not be created", fname ) ;
						fflush( fpout ) ;
						return ( 1 ) ;
						}
					fprintf( fpout, IO_NL "file '%s' created ", fname ) ;
					fflush( fpout ) ;
					}
				else
					{
					return ( -1 ) ;
					}
				}
			else if ( errno == EACCES )
				{
				fprintf( fpout, IO_NL "ATTACH error:  file '%s' can not be accessed", fname ) ;
				fflush( fpout ) ;
				return ( 1 ) ;
				}
			else
				{
				/*  use perror in here sometime?  */
				fprintf( fpout, IO_NL "ATTACH error:  file '%s' open error [errno = %d]", fname, errno ) ;
				fflush( fpout ) ;
				return ( 1 ) ;		/*  bad open		*/
				}
			}
		}

		/*  file opened up OK, save the info	*/

	unitp->fp = fp ;
	unitp->fname = strdup( fname ) ;
	if ( unitp->fname == NULL )
		{
		fprintf( fpout, IO_NL "ATTACH error: memory allocation error for '%s'", fname ) ;
		fflush( fpout ) ;
		fclose( fp ) ;
		unitp->fp = NULL ;
		}

	/*  do an I/O reset (needed to start polling events for some devices)  */

	/*  what if multiple unit device - do reset then or only
	 *  for first unit??
	 */
	if ( unitp->owner->reset_routine != NULL )
		{
		(*unitp->owner->reset_routine)( unitp->owner ) ;
		}
	unitp->flags &= (S_word) ~(DEV_U_VARIABLE) ;
	unitp->flags |= (S_word)  (DEV_U_ATTACHED) ;
	if (fp && isatty(fileno(fp)) )
		{
		unitp->flags |= (S_word) (DEV_U_POLLABLE) ;
		}
	unitp->tmp1 = 0 ;		/*  clear temporaries	*/
	unitp->tmp2 = 0 ;
	unitp->tmp3 = 0 ;
	unitp->tmp4 = 0 ;
	return ( 0 ) ;			/*  good return		*/
	}	/*  end of 'io_attach_ex'  */



		/*----------------------------------------------*/
		/*		   io_share_update		*/
		/*----------------------------------------------*/

	static int io_share_update( Dev_unit * unitp )
		{
		int		d ;
		int		u ;
		Dev_def *	dp ;
		Dev_unit *	up ;
		FILE *		our_fp ;

		/*
		** check for another device sharing our unit's "fp",
		** make first such found device the new "master".
		**
		** for each device
		**  for each unit
		**   if not us
		**    if ( file same as our file )
		**	{
		**	that unit just became "master" unit
		**	if ( unit fname != "<shared" )
		**		?huh? - error
		**	else if ( our unit fname == NULL )
		**		?huh? - error
		**	else if ( our unit fname == "<shared..." )
		**		?huh? - error
		**	else
		**		free shared unit's fname
		**		copy our fname to shared unit fname
		**		(must COPY, not move, since our fname may be free()'ed later)
		**	}
		**
		** return:	-1	error of some type: consistency, malloc, or ???
		**		 0	no match found
		**		 1	match found
		*/

		our_fp	= unitp->fp ;
		for ( d = 0 ; d < 64 ; ++d )
		 if ( IS_NOT_NULL_DEV((dp=dev_table[d])) )
		  for ( u = 0 ; u < dp->unit_count ; ++u )
		   if ( (up=&dp->units[u])->fp == our_fp )
		    if ( up != unitp /* if not us */ )
			{
			/*  we've found another user of our FILE *!  */

			if ( ! (up->fname) ) 
				{
				return ( -1 ) ;
				}
			if ( strstr(up->fname,"<shared with ") == NULL )
				{
				return ( -1 ) ;
				}
		//$$$ This is not a reliable test yet(!)
		//$$$
		//$$$	if ( ! (up->flags & DEV_U_SHARED) )
		//$$$		{
		//$$$		return ( -1 ) ;
		//$$$		}
			if ( (unitp->fname != NULL) && (strstr(unitp->fname,"<shared with ") != NULL) )
				{
				return ( -1 ) ;
				}
			free( up->fname ) ;
			if ( (up->fname = strdup( unitp->fname )) == NULL )
				{
				return ( -1 ) ;
				}
			return ( 1 ) ;
			}
		return ( 0 ) ;
		}	/*  end of 'io_share_update'  */


	/*==============================================================*/
	/*			     io_detach_ex			*/
	/*==============================================================*/

PUBLIC int io_detach_ex( Dev_unit * unitp, FILE * fpin, FILE * fpout )
	{
	int		a ;
	int		r ;

	/*--------------------------------------------------------------*/
	/*  Detach file associated with specified device unit.		*/
	/*								*/
	/*  enter:	unitp	device unit pointer			*/
	/*								*/
	/*  return:	-1	no file attached to unit or error from	*/
	/*			'fclose' while detaching file		*/
	/*		 0	file detached successfully		*/
	/*								*/
	/*  Notes:	fp set to NULL					*/
	/*		fname free'ed and set to NULL			*/
	/*		fancy 'fclose' routine used for full effect	*/
	/*		any queued event is canceled			*/
	/*								*/
	/*		consistently use DEV_U_SHARED bit in future	*/
	/*		rev rather than silly "<shared with" test!!!	*/
	/*								*/
	/*		What about deferred open device bit?		*/
	/*								*/
	/*		(create/)use common io_xxx() error print code?	*/
	/*								*/
	/*		Any DEV_U_SUPPRESS_OPEN handling needed?	*/
	/*--------------------------------------------------------------*/

	a = -1 ;
	if ( (unitp->fp == NULL) && (unitp->fname == NULL) )
		{
		/*  error: device is not open (ATTACHed)  */
		if ( fpout )
			{
			fprintf( fpout, IO_NL "DETACH error: '%s' unit not currently attached", unitp->owner->name ) ;
			fflush( fpout ) ;
			}
		}
	else
		{
		a = 0 ;				/* unit ATTACHed, check name and fp... */
		if ( unitp->fp != NULL )
			{
			/* (note: C left-to-right evaluation assumed here...)
			** check for a "shared" device (shared bit set or special shared name exists);
			** perform fclose() if not shared
			*/
			if ( ! (
			          (unitp->flags & DEV_U_SHARED)
			       || ((unitp->fname) && (strstr(unitp->fname,"<shared with ") != NULL))
			       )
			   )
				{
				/* not a slave (shared) unit, so check for shared ("subordinate") users
				** (unitp->fp is not yet changed...)
				*/
				if ( (r=io_share_update(unitp)) < 0 )
					{
					/*  found shared, but error in transfering control to him  */
					a = -1 ;
					}
				else if ( r == 0 )
					{
					/*  no shared match found - close this file  */
				if ( (a=fclose(unitp->fp)) != 0 )
					{
					if ( fpout )
						{
							fprintf( fpout, IO_NL "DETACH error: fclose() for '%s',  errno = %d",
							((unitp->fname == NULL)? "<null>" : unitp->fname), (int) errno ) ;
						fflush( fpout) ;
						}
					a = -1 ;
					}
					}
				else
					{
					/*  r > 0 (probably 1)  */
					}
				}
			unitp->fp = NULL ;
			}
		if ( unitp->fname != NULL )
			{
			free( unitp->fname ) ;
			unitp->fname = NULL ;
			}
		unitp->flags &= ~(DEV_U_SHARED | DEV_U_VARIABLE) ;	/*  clear "shared" flag  */
		EVENT_CANCEL( unitp ) ;
		}
	return ( a ) ;
	}	/*  end of 'io_detach_ex'  */


	/*==============================================================*/
	/*			     io_detach				*/
	/*==============================================================*/

PUBLIC int io_detach( Dev_unit * unitp )
	{
	/*--------------------------------------------------------------*/
	/*  Detach file associated with specified device unit.		*/
	/*								*/
	/*  enter:	unitp	device unit pointer			*/
	/*								*/
	/*  return:	-1	no file attached to unit or error from	*/
	/*			'fclose' while detaching file		*/
	/*		 0	file detached successfully		*/
	/*								*/
	/*  Notes:	fp set to NULL					*/
	/*		fname free'ed and set to NULL			*/
	/*		fancy 'fclose' routine used for full effect	*/
	/*		any queued event is canceled			*/
	/*								*/
	/*		consistently use DEV_U_SHARED bit in future	*/
	/*		rev rather than silly "<shared with" test!!!	*/
	/*								*/
	/*		What about deferred open device bit?		*/
	/*								*/
	/*		(create/)use common io_xxx() error print code?	*/
	/*--------------------------------------------------------------*/

	return ( io_detach_ex(unitp,/*vc_stdin*/ stdin,/*vc_stdout*/ stderr) ) ;
	}	/*  end of 'io_detach'  */


	/*==============================================================*/
	/*			    io_dxx_attach			*/
	/*==============================================================*/

PUBLIC int io_dxx_attach( Dev_unit * uptr, char * fname, Boolean dxx_cache, char ** dxx_cacheptr, int dxx_endian,
			Boolean dxx_discutil, int * dxx_cyls, int * dxx_heads, int * dxx_sects, int * dxx_offset )
    	{
	int		a ;
	char		fmt[ 200 ] ;
	int		totalBlocks;
	int		sz;

	/*--------------------------------------------------------------*/
	/*  Attach disk (?) [block-oriented] file to specified unit,	*/
	/*  handle any in-memory file caching requested.		*/
	/*								*/
	/*  enter:	uptr		Dev_unit * of specified unit	*/
	/*		fname		file name to attach		*/
	/*		dxx_cache	do memory caching?		*/
	/*		dxx_cacheptr	ptr to memory pointer		*/
	/*		dxx_endian	byte endianess of file:		*/
	/*					-1 == native,		*/
	/*					 0 == big endian,	*/
	/*					 1 == little endian	*/
	/*				(make this unit entry next rev)	*/
	/*		dxx_discutil	TRUE if IRIS/BITS disk util fmt	*/
	/*		dxx_cyls	ptr to max cylinders		*/
	/*		dxx_heads	ptr to max heads		*/
	/*		dxx_sects	ptr to max sectors		*/
	/*		dxx_offset	ptr to file offset		*/
	/*								*/
	/*  return:	 -1		unit already attached		*/
	/*		  0		file attached to unit		*/
	/*								*/
	/*  Notes:	if caching desired, read current disk contents	*/
	/*		into cache;  any prior cache is lost		*/
	/*--------------------------------------------------------------*/

	totalBlocks = 1 ;
	if ( dxx_cyls != NULL )
	    totalBlocks = *dxx_cyls;
	if ( dxx_heads != NULL )
	    totalBlocks *= *dxx_heads;
	if ( dxx_sects != NULL )
	    totalBlocks *= *dxx_sects;

	if (!CapaReserve (CAPA_DISKSTORAGE, (CAPA_VALUE) totalBlocks * (CAPA_VALUE) 512))
	    return -1;

	a = io_attach( uptr, fname ) ;

	/*  return:	-1	file already attached to unit		*/
	/*		 0	file attached successfully		*/
	/*		 1	error attaching file to unit		*/

	if ( (a == 0) && dxx_discutil )
		{
		char	tmp[ 512 ] ;

		rewind( uptr->fp ) ;
		a = fread( &tmp[0], 512, 1, uptr->fp ) ;
		if ( a != 1 )
			{
			vc_error( "error reading first block" ) ;
			}
		else
			{
			if ( dxx_heads == NULL )
				{
				sprintf( fmt, "no %s head variable specified", (uptr->owner)->name ) ;
				vc_error( fmt ) ;
				}
			else
				{
				*dxx_heads = (int) ((tmp[166] << 8) & 0xFF00) | (tmp[167] & 0x00FF) ;
				}
			if ( dxx_sects == NULL )
				{
				sprintf( fmt, "no %s sector variable specified", (uptr->owner)->name ) ;
				vc_error( fmt ) ;
				}
			else
				{
				*dxx_sects = (int) ((tmp[168] << 8) & 0xFF00) | (tmp[169] & 0x00FF) ;
				}
			if ( dxx_cyls == NULL )
				{
				sprintf( fmt, "no %s cylinder variable specified", (uptr->owner)->name ) ;
				vc_error( fmt ) ;
				}
			else
				{
				*dxx_cyls  = (int) ((tmp[170] << 8) & 0xFF00) | (tmp[171] & 0x00FF) ;
				}
			if ( dxx_offset == NULL )
				{
				sprintf( fmt, "no %s file offset variable specified", (uptr->owner)->name ) ;
				vc_error( fmt ) ;
				}
			else
				{
				*dxx_offset  = 512 ;
				}
			}
		rewind( uptr->fp ) ;
		}

	if ( dxx_cache && (a >= 0) )
		{
		/*  calculate number of blocks  */

		if ( dxx_cacheptr == NULL )
			{
			sprintf( fmt, "no %s cache pointer specified", (uptr->owner)->name ) ;
			vc_error( fmt ) ;
			}
		else if ( totalBlocks <= 1 )
			{
			sprintf( fmt, "invalid %s disk block count specified: %d", (uptr->owner)->name, totalBlocks ) ;
			vc_error( fmt ) ;
			}
		else
			{
			/*  caller wants memory caching support for disk file	*/

			if ( *dxx_cacheptr != NULL )
				{
				free( (char *) *dxx_cacheptr ) ;
				*dxx_cacheptr = NULL ;
				}
			sz = totalBlocks * 512;
			*dxx_cacheptr = (char *) malloc( sz ) ;
			if ( *dxx_cacheptr != NULL )
				{
				memset( (char *) *dxx_cacheptr, sz, 0 ) ;
				rewind( uptr->fp ) ;		/*  (just in case!)  */
				if ( dxx_endian < 0 )
					{
					/*  if device/unit endian flag indicates "native" or	*/
					/*  no swapping (for speed's sake?), then force endian	*/
					/*  flag to match our CPU's endianess so no swap done.	*/

					dxx_endian = little_endian ;	/* say disk same as CPU	*/
					}

				a = fread( *dxx_cacheptr, 1, sz, uptr->fp ) ;
				if ( a > 1 )
				    if ( dxx_endian != little_endian )
					{
					swab( (char *) *dxx_cacheptr, (char *) *dxx_cacheptr, a ) ;
					}

				if ( a != sz )
					{
					/*  might not be full disk worth of data  */

					sprintf( fmt, "%s disk file read error - only %d bytes read", (uptr->owner)->name, a ) ;
					vc_error( fmt ) ;
					}
				}
			else
				{
				/*  couldn't allocate main memory for cache	*/

				sprintf( fmt, "couldn't allocate %s cache", (uptr->owner)->name ) ;
				vc_error( fmt ) ;
				io_detach( uptr ) ;
				}
			}
		}
	if (a)
		{
		CapaRelease (CAPA_DISKSTORAGE, (CAPA_VALUE) totalBlocks * (CAPA_VALUE) 512);
		}
	return ( a ) ;
	}	/*  end of 'io_dxx_attach'  */


	/*==============================================================*/
	/*			    io_dxx_detach			*/
	/*==============================================================*/

PUBLIC int io_dxx_detach( Dev_unit * uptr, Boolean dxx_cache, char ** dxx_cacheptr, int dxx_endian, int dxx_blocks )
    	{
	int		a ;
	int		sz ;
	char		fmt[ 200 ] ;

	/*--------------------------------------------------------------*/
	/*  Detach disk (?) [block-oriented] file from specified unit.	*/
	/*  handle any in-memory file caching cleanup needed.		*/
	/*								*/
	/*  enter:	uptr		Dev_unit * of specified unit	*/
	/*		dxx_cache	do memory caching?		*/
	/*		dxx_cacheptr	ptr to memory pointer		*/
	/*		dxx_endian	true if native byte endian	*/
	/*					-1 == native,		*/
	/*					 0 == big endian,	*/
	/*					 1 == little endian	*/
	/*				(make this unit entry next rev)	*/
	/*		dxx_blocks	number of blocks		*/
	/*								*/
	/*  return:	 -1	unit not attached to any file		*/
	/*		  0	file detached from unit			*/
	/*								*/
	/*  Notes:	if caching active, write current contents to	*/
	/*		disk file, then free cache			*/
	/*--------------------------------------------------------------*/

	if ( (uptr->fp != NULL) && dxx_cache )
		{
		if ( dxx_cacheptr == NULL )
			{
			sprintf( fmt, "no %s cache pointer specified", (uptr->owner)->name ) ;
			vc_error( fmt ) ;
			}
		else if ( dxx_blocks < 1 )
			{
			sprintf( fmt, "invalid %s disk block count specified: %d", (uptr->owner)->name, dxx_blocks ) ;
			vc_error( fmt ) ;
			}
		else
			{
			sz = (512 * dxx_blocks) ;
			rewind( uptr->fp ) ;
			if ( dxx_endian < 0 )
				{
				/*  if device/unit endian flag indicates "native" or	*/
				/*  no swapping (for speed's sake?), then force endian	*/
				/*  flag to match our CPU's endianess so no swap done.	*/

				dxx_endian = little_endian ;	/* say disk same as CPU	*/
				}
			if ( dxx_endian != little_endian )
				{
				swab( *dxx_cacheptr, *dxx_cacheptr, sz ) ;
				}

			a = fwrite( *dxx_cacheptr, 1, sz, uptr->fp ) ;
			if ( a != sz )
				{
				/*  might not be bad?  */

				sprintf( fmt, "%s disk file write error - only %d bytes written", (uptr->owner)->name, a ) ;
				vc_error( fmt ) ;
				}
			free( (char *) dxx_cacheptr ) ;
			*dxx_cacheptr = NULL ;
			}
		}
	a = io_detach( uptr ) ;
	if ( a == 0 )
		{
		CapaRelease (CAPA_DISKSTORAGE, (CAPA_VALUE) dxx_blocks * (CAPA_VALUE) 512);
		}
	return ( a ) ;
	}	/*  end of 'io_dxx_detach'  */


	/*==============================================================*/
	/*			    io_close_file			*/
	/*==============================================================*/

PUBLIC int io_close_file( Dev_def * devp )
	{
	int		a ;
	int		r ;
	Dev_unit *	unitp ;

	/*--------------------------------------------------------------*/
	/*  Close all files "attached" to units of specified device.	*/
	/*--------------------------------------------------------------*/

	if ( devp->units != NULL )
	   for ( a = 0 ; a < devp->unit_count ; a++ )
		{
		unitp = &devp->units[a] ;
		if ( (unitp->fp != NULL) || (unitp->fname != NULL) )
			{
			if ( devp->detach_routine != NULL )
				{
				/*  special attach routine  */

				r = (*devp->detach_routine)( unitp ) ;
				}
			else
				{
				/*  [re]set some status flag?  */
				/*  put back in interrupt table  */

				r = io_detach( unitp ) ;
				}
			if ( r < 0 )
				{
				return ( -1 ) ;
				}
			}
		}
	return ( 0 ) ;
	}	/*  end of 'io_close_file'  */


	/*==============================================================*/
	/*			      io_init				*/
	/*==============================================================*/

PUBLIC int io_init( VOID_PROTO )
	{
	int		a ;
	char *		p ;
	Dev_def *	d ;
	Boolean		demonstration;
	InitInfo	*ii;

	/*--------------------------------------------------------------*/
	/*  Initialize all I/O devices defined in the system.		*/
	/*--------------------------------------------------------------*/

	demonstration = CapaText(CAPA_DEMONSTRATION) != NULL;

/*
**  Build the device table for VC.
*/
	for (ii = the_real_dev_init_table; ii->devp; ii++) {
	    if (demonstration && !ii->demonstration)
		continue;
	    device_add (ii->devp);
	}

	memset( (char *) &null_dev[0], 0, sizeof(null_dev) ) ;
	for ( a = 0 ; a < 64 ; a++ )		/*  and different device*/
		{				/*  tables		*/
		dev_active[ a ] = NULL ;
		dev_table [ a ] = &null_dev[ a ] ;
		null_dev[ a ].name = "NULL" ;
		null_dev[ a ].code = a ;
		null_dev[ a ].io_routine = io_null_routine ;
		DEV_UNSUPPORTED_IO( (&null_dev[a])) = -1 ;
		}


//$$$ DEBUG CODE $$$

/*
**	device_test() ;
*/

	INIT_EMV_IAC_ENHANCEMENTS

//$$$	IAC_initialize();
//$$$	MSIAC_initialize();

	/*  process any device(s) on the device enable list  */

	for ( p = io_next_name( dev_en_list ) ; (p = io_next_name(NULL)) != NULL ; )
	    if ( *p != '\0' )
		{
		d = io_find_dev( p ) ;
		if ( d == NULL )
			{
			init_error( "could not find device '%s' to enable", p ) ;
			}
		if ( io_enable(d) < 0 )
			{
			init_error( "error enabling device", d->name ) ;
			}
		}

	/*  process any device(s) on the device disable list  */

	for ( p = io_next_name( dev_dis_list ) ; (p = io_next_name(NULL)) != NULL ; )
	    if ( *p != '\0' )
		{
		d = io_find_dev( p ) ;
		if ( d == NULL )
			{
			init_error( "could not find device '%s' to disable", p ) ;
			}
		if ( io_disable(d) < 0 )
			{
			init_error( "error disabling device", d->name ) ;
			}
		}

	/*  process any device(s) on the device ignore list  */

	for ( p = io_next_name( dev_ign_list ) ; (p = io_next_name(NULL)) != NULL ; )
	   if ( *p != '\0' )
	     if ( io_not_supported(p,0) < 0 )
		{
		init_error( "error 'ignoring' device", p ) ;
		}

	/*  process any device(s) on the device break list  */

	for ( p = io_next_name( dev_brk_list ) ; (p = io_next_name(NULL)) != NULL ; )
	   if ( *p != '\0' )
	     if ( io_not_supported(p,1) < 0 )
		{
		init_error( "error 'breaking' device", p ) ;
		}

	user_init() ;		/*  $$$  maybe have status code affect us  */
	return ( 0 ) ;
	}	/*  end of 'io_init'  */


	/*==============================================================*/
	/*			      io_term				*/
	/*==============================================================*/

PUBLIC int io_term( VOID_PROTO )
	{
        int		a ;

	/*--------------------------------------------------------------*/
	/*  Terminate all I/O devices defined in the system.		*/
	/*--------------------------------------------------------------*/

	/*  WARNING:	This only goes through the current interrupt	*/
	/*		table, not all possible devices.		*/

	for ( a = 0 ; a < 64 ; a++ )
	    if ( IS_NOT_NULL_DEV(dev_table[a]) )
		{
		io_disable( dev_table[a] ) ;
		}

	user_term() ;		/*  $$$  maybe have status code affect us  */
	return ( 0 ) ;
	}	/*  end of 'io_term'  */


	/*==============================================================*/
	/*			      io_readx				*/
	/*==============================================================*/

PUBLIC int io_readx( Dev_unit * unitp, int endian, char * ptr, int bytes, char * memptr )
	{
	int		c ;

	/*--------------------------------------------------------------*/
	/*  Read byte data from specified Device unit specified into	*/
	/*  memory area designated.					*/
	/*								*/
	/*  enter:	unitp		Dev_unit * of affected unit	*/
	/*		endian		byte endianess of file:		*/
	/*					-1 == native,		*/
	/*					 0 == big endian,	*/
	/*					 1 == little endian	*/
	/*				(make this unit entry next rev)	*/
	/*		ptr		char pointer to first word to	*/
	/*				receive data			*/
	/*		bytes		number of bytes to read		*/
	/*		memptr		memory pointer of source, else	*/
	/*				NULL if not appropriate (FILE *	*/
	/*				 in 'unitp' is used instead)	*/
	/*				(make this unit entry next rev)	*/
	/*								*/
	/*  return:	int		byte count of # bytes read;	*/
	/*				-1 = bad file or mem ptr, or	*/
	/*				if both specified, or if bad	*/
	/*				file operation			*/
	/*								*/
	/*  WARNING:	- file position is set if 'memptr' == NULL	*/
	/*		- unit's 'fp' used				*/
	/*		- unit's 'fpos' used				*/
	/*		- unit's 'native' used in future rev(?)		*/
	/*		- unit's 'memptr' used in future rev(?)		*/
	/*--------------------------------------------------------------*/

	if ( (NULL == memptr) && (NULL == unitp->fp) )
		{
		return ( -1 ) ;		/*  neither mem or file active!	*/
		}

	if ( (NULL != memptr) && (NULL != unitp->fp) )
		{
		return ( -1 ) ;		/*  both mem and file active!	*/
		}

	if ( NULL != unitp->fp)
	    if ( 0 != fseek(unitp->fp,unitp->fpos,SEEK_SET) )
		{
		return ( -1 ) ;		/*  error in file seek!		*/
		}

	if ( endian < 0 )
		{
		/*  if device/unit endian flag indicates "native" or	*/
		/*  no swapping (for speed's sake?), then force endian	*/
		/*  flag to match our CPU's endianess so no swap done.	*/

		endian = little_endian ;	/* say disk same as CPU	*/
		}

	if ( NULL != memptr )
		{
		/*  fully cached read operation(!)		*/

		c = bytes ;
		memcpy( ptr, (memptr + unitp->fpos), bytes ) ;
		}
	else
		{
		/*  stream input with native byte orientation	*/

		c = fread( ptr, 1, bytes, unitp->fp ) ;
		}

	if ( c > 0 )
		{
		/*  at least some bytes were read, so update the	*/
		/*  position and possibly swap bytes			*/

		unitp->fpos += c ;

		if ( endian != little_endian )
			{
			swab( (char *) ptr, (char *) ptr, c ) ;
			}
		}

	return ( c ) ;		/*  return total words read  */
	}	/*  end of 'io_readex'  */


	/*
					    disk file
					    =========

				| little endian	|  big endian
		----------------+---------------+---------------+
		little endian	|   no swap	|      swap	|
	CPU	----------------+---------------+---------------+
	===	big endian	|     swap	|    no swap	|
		----------------+---------------+---------------+
	*/

	/*==============================================================*/
	/*			       io_read				*/
	/*==============================================================*/

PUBLIC int io_read( Dev_unit * unitp, int endian, unsigned address, int words, char * memptr )
	{
	S_word		buff [ 1024 ] ;
	int		a ;
	int		b ;
	int		c ;
	int		wc ;
	char *		p ;

	SETUP_MEMADD ("io_read")

	/*--------------------------------------------------------------*/
	/*  Read data from specified Data Channel Device unit specified.*/
	/*								*/
	/*  enter:	unitp		Dev_unit * of affected unit	*/
	/*		endian		byte endianess of file:		*/
	/*					-1 == native,		*/
	/*					 0 == big endian,	*/
	/*					 1 == little endian	*/
	/*				(make this unit entry next rev)	*/
	/*		address		logical user memory address of	*/
	/*				first word to receive data	*/
	/*				(make this unit entry next rev)	*/
	/*		words		number of words to read		*/
	/*		memptr		memory pointer of source, else	*/
	/*				NULL if not appropriate (FILE *	*/
	/*				 in 'unitp' is used instead)	*/
	/*								*/
	/*  return:	int		word count of # words read	*/
	/*								*/
	/*  WARNING:	- file position is set if 'memptr' == NULL	*/
	/*								*/
	/*  Notes:	- only 32KW support currently (user logical 1K	*/
	/*		   pages 0 - 31[10])				*/
	/*		- DCH map supported, uses current active map.	*/
	/*--------------------------------------------------------------*/

	if ( (NULL == memptr) && (NULL == unitp->fp) )
		{
		return ( -1 ) ;		/*  neither mem or file active!	*/
		}

	if ( (NULL != memptr) && (NULL != unitp->fp) )
		{
		return ( -1 ) ;		/*  both mem and file active!	*/
		}

	if ( NULL != unitp->fp)
	    if ( 0 != fseek(unitp->fp,unitp->fpos,SEEK_SET) )
		{
		return ( -1 ) ;		/*  error in file seek!		*/
		}

	if ( endian < 0 )
		{
		/*  if device/unit endian flag indicates "native" or	*/
		/*  no swapping (for speed's sake?), then force endian	*/
		/*  flag to match our CPU's endianess so no swap done.	*/

		endian = little_endian ;	/* say disk same as CPU	*/
		}

	for ( b = wc = 0, p = (memptr + unitp->fpos) ; wc < words ; wc += a )
		{
		/*  call 'io_readx' in next rev, eh?  */

		a = (words - wc) ;
		if ( a > (sizeof(buff)/2) /* assume 2 bytes per word */ )
			{
			a = (sizeof(buff)/2) ;
			}

		c = (a + a) ;
		if ( memptr != NULL )
			{
			/*  fully cached read operation(!)		*/

			memcpy( (char *) &buff[0], p, c ) ;
			p += c ;
			}
		else
			{
			c = fread( &buff[0], 1, c, unitp->fp ) ;
			if ( (c & 0x0001) != 0 )
				{
				/*  odd number of bytes - pad right side to <NULL>  */

				buff[ (c++) ] = '\0' ;
				}
			}
		if ( endian != little_endian )
			{
			swab( (char *) &buff[0], (char *) &buff[0], c ) ;
			} 
		c >>= 1 ;	/*  convert to word count  */
		
		for ( b = 0 ; b < c ; b++ )
			{
			/*  (this alone could be optimized, eh?)	*/

			WR_DMEM( memadd ) = buff[ b ] ;
			INCREMENT_MEMADD;
			}
		/*
		if ( c > 0 )
			{
			wc += c ;
			}
		 */

		if ( c != a )
			{
			if ( c > 0 )
				{
				wc += c ;
				}
			break ;		/*  didn't get all we wanted	*/
			}
		}

	return ( wc ) ;		/*  return total words read  */
	}	/*  end of 'io_read'  */


	/*==============================================================*/
	/*			      io_writex				*/
	/*==============================================================*/

PUBLIC int io_writex( Dev_unit * unitp, int endian, char * ptr, int bytes, char * memptr )
	{
	int		c ;

	/*--------------------------------------------------------------*/
	/*  Write data to specified Data Channel Device unit specified.	*/
	/*								*/
	/*  enter:	unitp		Dev_unit * of affected unit	*/
	/*		endian		byte endianess of file:		*/
	/*					-1 == native,		*/
	/*					 0 == big endian,	*/
	/*					 1 == little endian	*/
	/*				(make this unit entry next rev)	*/
	/*		ptr		char pointer to first word to	*/
	/*				receive data			*/
	/*		bytes		number of bytes to read		*/
	/*		memptr		memory pointer of source, else	*/
	/*				NULL if not appropriate (FILE *	*/
	/*				 in 'unitp' is used instead)	*/
	/*				(make this unit entry next rev)	*/
	/*								*/
	/*  return:	int		byte count of # bytes write;	*/
	/*				-1 = bad file or mem ptr, or	*/
	/*				if both specified, or if bad	*/
	/*				file operation			*/
	/*								*/
	/*  WARNING:	- file position is set if 'memptr' == NULL	*/
	/*		- unit's 'fp' used				*/
	/*		- unit's 'fpos' used				*/
	/*		- unit's 'native' used in future rev(?)		*/
	/*		- unit's 'memptr' used in future rev(?)		*/
	/*--------------------------------------------------------------*/

	if ( (NULL == memptr) && (NULL == unitp->fp) )
		{
		return ( -1 ) ;		/*  neither mem or file active!	*/
		}

	if ( (NULL != memptr) && (NULL != unitp->fp) )
		{
		return ( -1 ) ;		/*  both mem and file active!	*/
		}

	if ( NULL != unitp->fp)
	    if ( 0 != fseek(unitp->fp,unitp->fpos,SEEK_SET) )
		{
		return ( -1 ) ;		/*  error in file seek!		*/
		}

	if ( endian < 0 )
		{
		/*  if device/unit endian flag indicates "native" or	*/
		/*  no swapping (for speed's sake?), then force endian	*/
		/*  flag to match our CPU's endianess so no swap done.	*/

		endian = little_endian ;	/* say disk same as CPU	*/
		}

	if ( endian != little_endian )
		{
		swab( ptr, ptr, bytes ) ;
		}

	if ( NULL != memptr )
		{
		/*  fully cached read operation(!)		*/

		c = bytes ;
		memcpy( (memptr + unitp->fpos), ptr, bytes ) ;
		}
	else
		{
		/*  stream output  */

		c = fwrite( ptr, 1, bytes, unitp->fp ) ;
		}

	if ( endian != little_endian )
		{
		swab( ptr, ptr, bytes ) ;
		}

		/*
		if ( c > 0 )
			{
			wc += c ;
			}
		 */

	if ( c > 0 )
		{
		/*  at least some bytes were written, so update the position  */

		unitp->fpos += c ;
		}

	return ( c ) ;		/*  return total bytes written  */
	}	/*  end of 'io_writex'  */


	/*==============================================================*/
	/*			      io_write				*/
	/*==============================================================*/

PUBLIC int io_write( Dev_unit * unitp, int endian, unsigned address, int words, char * memptr )
	{
	S_word		buff [ 1024 ] ;
	int		a ;
	int		b ;
	int		c ;
	int		wc ;
	char *		p ;

	SETUP_MEMADD ("io_write")

	/*--------------------------------------------------------------*/
	/*  Write data to specified Data Channel Device unit specified.	*/
	/*								*/
	/*  enter:	unitp		Dev_unit * of affected unit	*/
	/*		endian		byte endianess of file:		*/
	/*					-1 == native,		*/
	/*					 0 == big endian,	*/
	/*					 1 == little endian	*/
	/*				(make this unit entry next rev)	*/
	/*		address		logical user memory address of	*/
	/*				first word to receive data	*/
	/*		words		number of words to write	*/
	/*		memptr		memory pointer of source, else	*/
	/*				NULL if not appropriate (FILE *	*/
	/*				 in 'unitp' is used instead)	*/
	/*								*/
	/*  return:	int		word count of # words written	*/
	/*								*/
	/*  WARNING:	- file position is set if 'memptr' == NULL	*/
	/*								*/
	/*  Notes:	- only 32KW support currently (user logical 1K	*/
	/*		   pages 0 - 31[10])				*/
	/*		- DCH map supported, uses current active map.	*/
	/*--------------------------------------------------------------*/

	if ( (NULL == memptr) && (NULL == unitp->fp) )
		{
		return ( -1 ) ;		/*  neither mem or file active!	*/
		}

	if ( (NULL != memptr) && (NULL != unitp->fp) )
		{
		return ( -1 ) ;		/*  both mem and file active!	*/
		}

	if ( NULL != unitp->fp)
	    if ( 0 != fseek(unitp->fp,unitp->fpos,SEEK_SET) )
		{
		return ( -1 ) ;		/*  error in file seek!		*/
		}

	if ( endian < 0 )
		{
		/*  if device/unit endian flag indicates "native" or	*/
		/*  no swapping (for speed's sake?), then force endian	*/
		/*  flag to match our CPU's endianess so no swap done.	*/

		endian = little_endian ;	/* say disk same as CPU	*/
		}

	for ( a = wc = 0, p = (memptr + unitp->fpos) ; wc < words ; wc += a )
		{
		a = (words - wc) ;
		if ( a > (sizeof(buff)/2) )
			{
			a = (sizeof(buff)/2) ;
			}

		for ( b = 0 ; b < a ; b++ )
			{
			/*  (this alone could be optimized, eh?)	*/

			buff[ b ] = RD_DMEM( memadd ) ;
			INCREMENT_MEMADD;
			}

		c = (a + a) ;
		if ( endian != little_endian )
			{
			swab( (char *) &buff[0], (char *) &buff[0], c ) ;
			}

		if ( memptr != NULL )
			{
			/*  fully cached read operation(!)		*/

			memcpy( p, (char *) &buff[0], c ) ;
			p += c ;
			}
		else
			{
			/*  stream output  */

			c = fwrite( &buff[0], 1, c, unitp->fp ) ;
			}
		c >>= 1 ;	/*  convert to word count  */

		if ( c != a )
			{
			if ( c > 0 )
				{
				wc += c ;
				}
			break ;		/*  didn't get all we wanted	*/
			}
		}

	return ( wc ) ;		/*  return total words written  */
	}	/*  end of 'io_write'  */


#if	defined(_OPTIMIZED_STUFF_)
								(forced)
				native		non-native	swapped
				----------	-----------	-----------
	within 1KW boundary	direct read	direct read	direct read
						swap if needed	swap

	cross 1KW boundary	for each 1KW	for each 1KW	for each 1KW
				page:		page:		page:
				read direct	direct read	direct read
						swap if needed	swap

	or	for as many 1KW boundaries possible do
		read across the boundaries



	/*==============================================================*/
	/*			      io_write				*/
	/*==============================================================*/

PUBLIC int io_write( Dev_unit * unitp, int endian, S_word memadd, int words, char * memptr )
	{
	int		wc ;		/*  initial/desired word count	*/
	int		awc ;		/*  final word count read	*/
	int		p1 ;		/*  1st logical page		*/
	int		p2 ;		/*  last logical page		*/
	char *		bptr ;		/*  destination memory ptr	*/

	/*--------------------------------------------------------------*/
	/*  Write data to specified Data Channel Device unit specified.	*/
	/*								*/
	/*  enter:	unitp		Dev_unit * of affected unit	*/
	/*		native		TRUE if native byte endian	*/
	/*				mode, else FALSE if DG endian	*/
	/*				(make this unit entry next rev)	*/
	/*		memadd		logical user memory address of	*/
	/*				first word to receive data	*/
	/*		memptr		memory pointer of source, else	*/
	/*				NULL if not appropriate (FILE *	*/
	/*				 in 'unitp' is used instead)	*/
	/*								*/
	/*  return:	int		word count of # words written	*/
	/*								*/
	/*  WARNING:	- file position is set if 'memptr' == NULL	*/
	/*								*/
	/*  Notes:	- only 32KW support currently (user logical 1K	*/
	/*		   pages 0 - 31[10])				*/
	/*		- DCH map supported, uses current active map.	*/
	/*--------------------------------------------------------------*/

	wc  = 256 ;						/*  (param later on)	*/
	awc = 0 ;						/*  in case of problem?	*/
	p1 =  (((memadd           & mem_mask) >> 10) & 31) ;	/*  first logical page	*/
	p2 = ((((memadd + (wc-1)) & mem_mask) >> 10) & 31) ;	/*  last  logical page	*/
	bptr = (char *) WR_DMEM( memadd ) ;
	if ( (unitp->fp != NULL) && (memptr == NULL) )
		{
		fseek( unitp->fp, unitp->fpos, SEEK_SET) ;	/*  set file position!	*/
		}

#if	defined(_MAPPED_)

	if ( DMAP_ENABLED /* $$$ map_dnum != 0 */ )
		{
		int		l1, l2 ;

		l1 = WR_DMAP(  memadd ) ;
		l2 = WR_DMAP( (memadd + (wc-1)) ) ;

		if ( p1 == p2 )
			{
			/*  block in one 1K memory page  */

			if ( l1 >= map_mem_size )
				{
				/*  should never happen - read into invalid map page  */
				printf( "\r\n  Error:  'io_write' into invalid map page \r\n" ) ;
				}
			else
				{
				/*  'bptr' should already have been properly mapped with 'RD_DMEM'  */
				}
			}
		else  if ( (l1 + 1) == l2 )
			{
			/*  block spans two 1K memory pages but DCH map does also  */
			}
		else
			{
			int		mwc ;

			/*  block spans two 1K memory pages - but DCH map is non-contigous!  */

			/*  calc # words in 1st 1K memory page  */

			mwc = (  ((memadd + (wc)) & 076000) - memadd) ;
			if ( memptr != NULL )
				{
				memcpy( bptr, memptr, (mwc + mwc) ) ;
				}
			else if ( native )
				{
				awc =    fwrite( bptr, 2, mwc, unitp->fp ) ;
				}
			else
				{
				awc = dg_fwrite( bptr, 2, mwc, unitp->fp ) ;
				}
			if ( awc > 0 )
				{
				mwc = ((memadd + (wc)) & 00377) ;
				memadd += awc ;
				bptr = (char *) RD_DMEM( memadd ) ;	/*  2nd [extended] ptr	*/
				if ( memptr != NULL )
					{
					memcpy( bptr, memptr, (mwc + mwc) ) ;
					}
				else if ( native )
					{
					mwc =    fwrite( bptr, 2, mwc, unitp->fp ) ;
					}
				else
					{
					mwc = dg_fwrite( bptr, 2, mwc, unitp->fp ) ;
					}
				awc += mwc ;
				}
			p1 = p2 = -1 ;
			}
		}

#endif	/*  _MAPPED_  */

	if ( p1 < 0 )
		{
		/*  some reason not to read anything in (maybe mapped system)?  */
		}
	else if ( p1 == p2 )
		{
		/*  same 1K memory page  */

		if ( memptr != NULL )
			{
			memcpy( memptr, bptr, (wc + wc) ) ;
			}
		else if ( native )
			{
			awc =    fwrite( bptr, 2, wc, unitp->fp ) ;
			}
		else
			{
			awc = dg_fwrite( bptr, 2, wc, unitp->fp ) ;
			}
		}
	else if ( p2 != 0 )
		{
		/*  block spans 1K boundaries - no logical wrap-around  */

		if ( memptr != NULL )
			{
			memcpy( bptr, memptr, (wc + wc) ) ;
			}
		else if ( native )
			{
			awc =    fwrite( bptr, 2, wc, unitp->fp ) ;
			}
		else
			{
			awc = dg_fwrite( bptr, 2, wc, unitp->fp ) ;
			}
		}
	else
		{
		int		wc1 ;

		/*  block spans 1K boundaries - logical wrap-around to mem page 0  */

		wc1 = ((p2 << 10) - memadd) ;
		if ( memptr != NULL )
			{
			memptr = memcpy( memptr, bptr, (wc1 + wc1) ) ;
			memptr += (wc1 + wc1) ;
			}
		else if ( native )
			{
			awc =    fwrite( bptr, 2, wc1, unitp->fp ) ;
			}
		else
			{
			awc = dg_fwrite( bptr, 2, wc1, unitp->fp ) ;
			}
		if ( awc == wc1 )
			{
			wc = ((memadd + 255) - (p2 << 10)) ;
			bptr = (char *) WR_DMEM( 0 ) ;
			if ( memptr != NULL )
				{
				memcpy( memptr, bptr, (wc + wc) ) ;
				}
			else if ( native )
				{
				wc =    fwrite( bptr, 2, wc, unitp->fp ) ;
				}
			else
				{
				wc = dg_fwrite( bptr, 2, wc, unitp->fp ) ;
				}
			wc += awc ;		/*  create total count  */
			}
		}

	return ( awc ) ;			/*  return final result!  */
	}	/*  end of 'io_write'  */


	/*==============================================================*/
	/*			       io_read				*/
	/*==============================================================*/

PUBLIC int io_read( Dev_unit * unitp, Boolean native, S_word memadd, int words, char * memptr )
	{
	int		wc ;		/*  initial/desired word count	*/
	int		awc ;		/*  final word count read	*/
	int		p1 ;		/*  1st logical page		*/
	int		p2 ;		/*  last logical page		*/
	char *		bptr ;		/*  destination memory ptr	*/

	wc  = 256 ;						/*  (param later on)	*/
	awc = 0 ;						/*  in case of problem?	*/
	p1 =  (((memadd           & mem_mask) >> 10) & 31) ;	/*  first logical page	*/
	p2 = ((((memadd + (wc-1)) & mem_mask) >> 10) & 31) ;	/*  last  logical page	*/
	bptr = (char *) RD_DMEM( memadd ) ;			/*  1st [extended] ptr	*/
	if ( (unitp->fp != NULL) && (memptr == NULL) )
		{
		fseek( unitp->fp, unitp->fpos, SEEK_SET) ;	/*  set file position!	*/
		}

#if	defined(_MAPPED_)

	if ( DMAP_ENABLED /* $$$ map_dnum != 0 */ )
		{
		int		l1, l2 ;

		l1 = RD_DMAP(  memadd ) ;
		l2 = RD_DMAP( (memadd + (wc-1)) ) ;

		if ( p1 == p2 )
			{
			/*  block in one 1K memory page  */

			if ( l1 >= mmpu_area_size )
				{
				/*  should never happen - read into invalid map page  */
				printf( "\r\n  Error:  'io_read' into invalid map page \r\n" ) ;
				}
			else
				{
				/*  'bptr' should already have been properly mapped with 'RD_DMEM'  */
				}
			}
		else  if ( (l1 + 1) == l2 )
			{
			/*  block spans two 1K memory pages but DCH map does also  */
			}
		else
			{
			int		mwc ;

			/*  block spans two 1K memory pages - but DCH map is non-contigous!  */

			/*  calc # words in 1st 1K memory page  */

			mwc = (  ((memadd + (wc)) & 076000) - memadd) ;
			if ( memptr != NULL )
				{
				memcpy( bptr, memptr, (mwc + mwc) ) ;
				}
			else if ( native )
				{
				awc =    fread( bptr, 2, mwc, unitp->fp ) ;
				}
			else
				{
				awc = dg_fread( bptr, 2, mwc, unitp->fp ) ;
				}
			if ( awc > 0 )
				{
				mwc = ((memadd + (wc)) & 00377) ;
				memadd += awc ;
				bptr = (char *) RD_DMEM( memadd ) ;	/*  2nd [extended] ptr	*/
				if ( memptr != NULL )
					{
					memcpy( bptr, memptr, (mwc + mwc) ) ;
					}
				else if ( native )
					{
					mwc =    fread( bptr, 2, mwc, unitp->fp ) ;
					}
				else
					{
					mwc = dg_fread( bptr, 2, mwc, unitp->fp ) ;
					}
				awc += mwc ;
				}
			p1 = p2 = -1 ;
			}
		}

#endif	/*  _MAPPED_  */

	if ( p1 < 0 )
		{
		/*  some reason not to read anything in (maybe mapped system)?  */
		}
	else if ( p1 == p2 )
		{
		/*  same 1K memory page  */

		if ( memptr != NULL )
			{
			memcpy( bptr, memptr, (wc + wc) ) ;
			}
		else if ( native )
			{
			awc =    fread( bptr, 2, wc, unitp->fp ) ;
			}
		else
			{
			awc = dg_fread( bptr, 2, wc, unitp->fp ) ;
			}
		}
	else if ( p2 != 0 )
		{
		/*  block spans 1K boundaries - no logical wrap-around  */

		if ( memptr != NULL )
			{
			memcpy( bptr, memptr, (wc + wc) ) ;	/*  huh??  */
			}
		else if ( native )
			{
			awc =    fread( bptr, 2, wc, unitp->fp ) ;
			}
		else
			{
			awc = dg_fread( bptr, 2, wc, unitp->fp ) ;
			}
		}
	else
		{
		int		wc1 ;

		/*  block spans 1K boundaries - logical wrap-around to mem page 0  */

		wc1 = ((p2 << 10) - memadd) ;
		if ( memptr != NULL )
			{
			memcpy( bptr, memptr, (wc1 + wc1) ) ;	/*  huh??  */
			memptr += (wc1 + wc1) ;
			}
		else if ( native )
			{
			awc =    fread( bptr, 2, wc1, unitp->fp ) ;
			}
		else
			{
			awc = dg_fread( bptr, 2, wc1, unitp->fp ) ;
			}
		if ( awc == wc1 )
			{
			wc = ((memadd + 255) - (p2 << 10)) ;
			bptr = (char *) RD_DMEM( 0 ) ;
			if ( memptr != NULL )
				{
				memcpy( bptr, memptr, (wc + wc) ) ;	/*  huh??  */
				}
			else if ( native )
				{
				wc =    fread( bptr, 2, wc, unitp->fp ) ;
				}
			else
				{
				wc = dg_fread( bptr, 2, wc, unitp->fp ) ;
				}
			wc += awc ;		/*  create total count  */
			}
		}

	return ( awc ) ;			/*  return final result!  */
	}	/*  end of 'io_read'  */

#endif	/*  _OPTIMIZED_STUFF_  */






/*
**	preliminary device add/list code
**
**	not thread safe
**	single-user only
**	minimal error checking
**	devices added/deleted during device list operations may or may
**		not be recognized
*/


#define	DEV_SLOT_EMPTY	NULL
#define	DEV_SLOT_FIRST	0
//#define	DEV_SLOT_LAST	sizeof(dev_init_table) / sizeof( Dev_def *)
#define	DEV_SLOT_LAST	(sizeof dev_init_table / sizeof dev_init_table[0])


	/*==============================================================*/
	/*			     device_add				*/
	/*==============================================================*/

PUBLIC void device_add( Dev_def * devp )
	{
	int		a ;

	/*
	** add device into device table.
	** ignore NULL or EMPTY SLOT calls.
	** ignore if device alread in table.
	*/

	if ( devp )
		{
		/*
		** search entire list for match
		** if match, ignore
		** search entire list for empty slot
		** if none, too many devices defined
		** stuff device into empty slot.
		** always leave at least one NULL entry at end of table
		** for compatibility with 'old' system (and transition system)
		*/
		for ( a = DEV_SLOT_FIRST ; a < DEV_SLOT_LAST - 1 ; a++ )
			{
			if ( dev_init_table[a] == devp )
				{
				/*  already defined  */
				return ;
				}
			if ( dev_init_table[a] == DEV_SLOT_EMPTY )
				{
				/*  end of entries - we can place  */
				dev_init_table[a] = devp ;
				return ;
				}
			}
		/*
		** no room in table!
		*/
		io_error( "\nConfiguration ERROR: device table full adding device ", (devp->name) ? devp->name : "<unknown>" ) ;
		}
	}	/*  end of 'device_add'  */


	/*==============================================================*/
	/*			     device_list			*/
	/*==============================================================*/

PUBLIC Dev_def * device_list( WH_OPAQUE * context )
	{
	int		a ;

	/* return [next] device definition in table
	** 
	** some simple sanity checks are done:
	**
	**	NULL context returns NULL;
	**	invalid context value returns NULL ;
	*/

	if ( context )
		{
		if ( *context == NULL )
			{
			*context = (WH_OPAQUE) 1 ;
			}
		a = (int) *context ;
		if ( (a > DEV_SLOT_FIRST) && (a < DEV_SLOT_LAST ) )
			{
			if ( dev_init_table[a-1] != NULL )
				{
				++a ;
				*context = (WH_OPAQUE) a ;
				return ( dev_init_table[a-1] ) ;
				}
			}
		}
	return ( NULL ) ;
	}	/*  end of 'device_list'  */




PUBLIC void device_test( void )
	{
	WH_OPAQUE	param ;
	Dev_def *	devp ;

	// test code

	device_add( NULL ) ;		// should be ignored
	device_add( &tti_dev ) ;	// remove '&tti_dev' from 'dev_init_table[]' to test adding this
	device_add( &tto_dev ) ;	// remove '&tti_dev' from 'dev_init_table[]' to test adding this

	for ( param = NULL ; (devp = device_list(&param)) ; )
		{
		printf( "<%03o>  %s \n", devp->code, (devp->name) ? (devp->name) : "<no name>" ) ;
		}
	}	/*  end of 'device_test'  */



/************************************************************************/
/*				  end of CPUIO.C			*/
/************************************************************************/
