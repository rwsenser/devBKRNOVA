/************************************************************************/
/*                                                                      */
/*                           N O V A _ D S K . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2025, Wild Hare Computer Systems, Inc.,           */
/*                          Bruce K. Ray                                */
/*                                                                      */
/* Copyright (c) 1993-2008, Robert M. Supnik                            */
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

/* nova_dsk.c: 4019 fixed head disk simulator  (and 6008 NovaDISC)

   dsk          fixed head disk


To Do:
	. add read-zeros option [as default]
	. remove autosize


chg	= device initially disabled.
int	= new common 'cpu_boot_dch()' used for booting.
int	- dsk_dib ---> dsk_ctx
chg	- dsk_boot() now takes device code from table.
chg	- DEV_DG_REG_DEF used for common DG register def.
chg	- DEV_DIB_DEF used for DIB def.
chg	- DCH access macros

			dev_debug
			dev_noint

   03-Sep-13    RMS     Added explicit void * cast
   04-Jul-07    BKR     device name changed to DG's DSK from DEC's DK,
                        DEV_xxx macros now used for consistency,
                        added secret DG DIC function,
                        fixed boot info table size calculation
   15-May-06    RMS     Fixed bug in autosize attach (David Gesswein)
   04-Jan-04    RMS     Changed sim_fsize calling sequence
   26-Jul-03    RMS     Fixed bug in set size routine
   14-Mar-03    RMS     Fixed variable capacity interaction with save/restore
   03-Mar-03    RMS     Fixed variable capacity and autosizing
   03-Oct-02    RMS     Added DIB
   06-Jan-02    RMS     Revised enable/disable support
   23-Aug-01    RMS     Fixed bug in write watermarking
   26-Apr-01    RMS     Added device enable/disable support
   10-Dec-00    RMS     Added Eclipse support
   15-Oct-00    RMS     Editorial changes
   14-Apr-99    RMS     Changed t_addr to unsigned

   The 4019 is a head-per-track disk.  To minimize overhead, the entire disk
   is buffered in memory.


To Do:
	- fix access problem if no unit attached(!) (DONE gets set!)
	  (no test for attach performed)
	- properly handle read request read-zeros option and wc < 0 error condition
*/

#define	_NOVA_DSK_C_


#include "nova_defs.h"

#include "nova_cpu.h"


#include <math.h>


#define UNIT_V_AUTO     (UNIT_V_UF + 0)                 /* autosize */
#define	UNIT_V_SWAP	(UNIT_V_UF + 1)			/* swap bytes */
#define UNIT_V_PLAT     (UNIT_V_UF + 2)                 /* #platters - 1 */
#define UNIT_M_PLAT     07

#define UNIT_AUTO       (1 << UNIT_V_AUTO)
#define	UNIT_SWAP	(1 << UNIT_V_SWAP)
/* UNIT_BUFABLE is SimH global definition */
#define UNIT_PLAT       (UNIT_M_PLAT << UNIT_V_PLAT)
#define UNIT_GETP(x)    ((((x) >> UNIT_V_PLAT) & UNIT_M_PLAT) + 1)

/* Constants */

#define DSK_NUMWD       256				/* words/sector */
#define DSK_NUMSC       8				/* sectors/track */
#define DSK_NUMTR       128				/* tracks/disk */
#define DSK_DKSIZE      (DSK_NUMTR*DSK_NUMSC*DSK_NUMWD)	/* words/disk */
#define DSK_AMASK       ((DSK_NUMDK*DSK_NUMTR*DSK_NUMSC) - 1)
							/* address mask */
#define DSK_NUMDK       8				/* disks/controller */
#define GET_DISK(x)     (((x) / (DSK_NUMSC * DSK_NUMTR)) & (DSK_NUMDK - 1))

/* Parameters in the unit descriptor */

#define FUNC		u4				/* function */

/* Status register */

#define DSKS_WLS	020				/* write lock status */
#define DSKS_DLT	010				/* data late error */
#define DSKS_NSD	004				/* non-existent disk */
#define DSKS_CRC	002				/* parity error */
#define DSKS_ERR	001				/* error summary */
#define DSKS_ALLERR	(DSKS_WLS | DSKS_DLT | DSKS_NSD | DSKS_CRC | DSKS_ERR)

/* Map logical sector numbers to physical sector numbers
   (indexed by track<2:0>'sector)
*/

static const int32 sector_map[] =
	{
	0, 2, 4, 6, 1, 3, 5, 7, 1, 3, 5, 7, 2, 4, 6, 0,
	2, 4, 6, 0, 3, 5, 7, 1, 3, 5, 7, 1, 4, 6, 0, 2,
	4, 6, 0, 2, 5, 7, 1, 3, 5, 7, 1, 3, 6, 0, 2, 4,
	6, 0, 2, 4, 7, 1, 3, 5, 7, 1, 3, 5, 0, 2, 4, 6
	};

#define DSK_MMASK       077
#define GET_SECTOR(x)   ((int) fmod(sim_gtime() / ((double) (x)), \
                        ((double) DSK_NUMSC)))

#define	DSK_MEMSK	077777		/* controller memory address register mask: 15 bits */

#define	DRIVE_FLAGS	(uptr->flags)

#define DSK_TRACE(x)    (dsk_trace & (1<<(x)))
#define DSK_TRACE_FP    stderr

#define	TRC_DSK_INST	DSK_TRACE(0)			/*  1	I/O instructions	*/
#define	TRC_DSK_IO	DSK_TRACE(1)			/*  2	read/write operations	*/

#define	TRC_DSK_FP	stderr


int32	dsk_stat	=   0 ;				/* status register */
int32	dsk_da		=   0 ;				/* disk address */
int32	dsk_ma		=   0 ;				/* memory address */
int32	dsk_wlk		=   0 ;				/* wrt lock switches */
int32	dsk_stopioe	=   0 ;				/* stop on error */
int32	dsk_time	= 100 ;				/* time per sector */
int32	dsk_trace	=   0 ;				/* trace/debug  */


int32	dsk_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC);
t_stat	dsk_svc (UNIT *uptr);
t_stat	dsk_reset (DEVICE *dptr);
static	t_stat dsk_boot (int32 unitno, DEVICE *dptr);
t_stat	dsk_attach (UNIT *uptr, CONST char *cptr);
t_stat	dsk_detach (UNIT *uptr);
t_stat	dsk_set_size (UNIT *uptr, int32 val, CONST char *cptr, void *desc);



/* DSK data structures
**
**	dsk_dev		DSK device descriptor
**	dsk_ctx		DSK "context" block (device information block)
**	dsk_unit	DSK unit list
**	dsk_reg		DSK register list
**	dsk_mod		DSK modifier list
*/


DEV_DIB_DEF( dsk_ctx, DEV_DSK, DG_MSK_BIT_DSK, INT_DSK, dsk_instr )


UNIT dsk_unit[] =
	{
	{ UDATA (&dsk_svc, (UNIT_FIX | UNIT_ATTABLE /* | UNIT_BUFABLE | UNIT_MUSTBUF */), DSK_DKSIZE) }
	};


REG dsk_reg[] =
	{
	DEV_DG_REG_DEF( dsk_ctx, INT_V_DSK )

	{ ORDATA ( STATUS  , dsk_stat   , 16 ) },
	{ ORDATA ( DA      , dsk_da     , 16 ) },
	{ ORDATA ( MA      , dsk_ma     , 16 ) },
	{ DRDATA ( TRACE   , dsk_trace  , 32 ) },
	{ ORDATA ( WLK     , dsk_wlk    ,  8 ) },
	{ DRDATA ( TIME    , dsk_time   , 24 ), (REG_NZ | PV_LEFT) },
	{ FLDATA ( STOP_IOE, dsk_stopioe,  0 ) },

	{ NULL }
	};


MTAB dsk_mod[] =
	{
	{ UNIT_PLAT, (0 << UNIT_V_PLAT), "1P" /* NULL */, "1P", &dsk_set_size },
	{ UNIT_PLAT, (1 << UNIT_V_PLAT), "2P" /* NULL */, "2P", &dsk_set_size },
	{ UNIT_PLAT, (2 << UNIT_V_PLAT), "3P" /* NULL */, "3P", &dsk_set_size },
	{ UNIT_PLAT, (3 << UNIT_V_PLAT), "4P" /* NULL */, "4P", &dsk_set_size },
	{ UNIT_PLAT, (4 << UNIT_V_PLAT), "5P" /* NULL */, "5P", &dsk_set_size },
	{ UNIT_PLAT, (5 << UNIT_V_PLAT), "6P" /* NULL */, "6P", &dsk_set_size },
	{ UNIT_PLAT, (6 << UNIT_V_PLAT), "7P" /* NULL */, "7P", &dsk_set_size },
	{ UNIT_PLAT, (7 << UNIT_V_PLAT), "8P" /* NULL */, "8P", &dsk_set_size },

	{ (UNIT_AUTO | UNIT_ATT), UNIT_AUTO   , "autosize", NULL        , NULL, NULL, NULL, "autosize disk drive [DEFAULT if no unit model specified]" },
	{  UNIT_AUTO            , 0           , NULL      , "noautosize", NULL, NULL, NULL, "do not autosize disk drive" },
	{ UNIT_SWAP             , UNIT_SWAP   , "swap"    ,       "swap", NULL, NULL, NULL, "       swap data bytes" },
	{ UNIT_SWAP             , 0           , NULL      ,     "noswap", NULL, NULL, NULL, "do not swap data bytes [DEFAULT]" },
	{ UNIT_BUFABLE          , UNIT_BUFABLE, "buffer"  ,     "buffer", NULL, NULL, NULL, "buffer file in memory"   },
	{ UNIT_BUFABLE          , 0           , NULL      ,   "nobuffer", NULL, NULL, NULL, "do not buffer file in memory [DEFAULT]" },
	{ 0 }
	};


DEVICE dsk_dev =
	{
	"DSK",			/* device name */
	dsk_unit,		/* device unit table pointer */
	dsk_reg,		/* device registers */
	dsk_mod,		/* device modifiers */
	 1,			/* number of units */
	 8,			/* address radix */
	21,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	16,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	dsk_reset,		/* reset   routine */
	cpu_boot_dch,		/* boot    routine */
	dsk_attach,		/* attach  routine */
	dsk_detach,		/* detach  routine */
	&dsk_ctx,		/* 'context' pointer */
	(DEV_DISABLE | DEV_DIS)	/* flags - device initially disabled */
	} ;



/* Reset routine */

t_stat dsk_reset (DEVICE *dptr)
	{
	dsk_stat = dsk_da = dsk_ma = 0;
	DEV_CLR_BUSY( INT_DSK ) ;
	DEV_CLR_DONE( INT_DSK ) ;
	DEV_UPDATE_INTR ;
	sim_cancel (dsk_unit);
	return ( SCPE_OK ) ;
	}


/* IOT routine */

int32 dsk_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	int32		t ;
	int32		iodata ;

	iodata = 0 ;
	IO_TRACE_INST( TRC_DSK_INST, TRC_DSK_FP )
	switch ( code )
		{
	case ioNIO:						break ;	/*  NIO   DSK  -  no operation (maybe pulse!) */
	case ioDIA: iodata = dsk_stat & DSKS_ALLERR ;		break ; /*  DIA x,DSK  -  read status  */
	case ioDOA: dsk_da = AC & DSK_AMASK ;			break ;	/*  DOA x,DSK  -  save disk addr  */
	case ioDIB: iodata = dsk_ma & DSK_MEMSK ;      		break ;	/*  DIB x,DSK  -  read mem addr  */
	case ioDOB: dsk_ma = AC & DSK_MEMSK ;                  	break ;	/*  DOB x,DSK  -  save mem addr  */
	case ioDIC: iodata = 256 ;				break ; /*  DIC x,DSK  -  undocumented DG feature(!) return fixed sector size  */
	case ioDOC: /* <ignored> */				break ; /*  DOC x,DSK  -  <ignored>  */
	case ioSKP: return (iodata | (SCPE_IERR << IOT_V_REASON)) ; 	/*  SKPxx DSK  -  should never come here  */
		}
	IO_TRACE_RETURN_AC( TRC_DSK_INST, TRC_DSK_FP )
	switch ( pulse )
		{
	case iopN:
		break ;						/*     -  <ignored by DG>  */

	case iopC:						/*  C  -  clear  */
		DEV_CLR_BUSY( INT_DSK ) ;
		DEV_CLR_DONE( INT_DSK ) ;
		DEV_UPDATE_INTR ;
		dsk_stat = 0; 					/* clear status */
		sim_cancel (dsk_unit) ;				/* stop I/O */
		break ;

	case iopP: 						/*  P  -  write  */
		DEV_SET_BUSY( INT_DSK ) ;
		DEV_CLR_DONE( INT_DSK ) ;
		DEV_UPDATE_INTR ;
		if ( ((dsk_wlk >> GET_DISK (dsk_da)) & 1) )	/* wrt lock? */
			{
			DEV_CLR_BUSY( INT_DSK ) ;
			DEV_SET_DONE( INT_DSK ) ;
			DEV_UPDATE_INTR ;
			dsk_stat = DSKS_ERR + DSKS_WLS;		/* set status */
			break ;
			}
		/*  fall into common read/write code below...  */

	case iopS:						/*  S  - start  */
		DEV_SET_BUSY( INT_DSK ) ;
		DEV_CLR_DONE( INT_DSK ) ;
		if (((uint32) (dsk_da * DSK_NUMWD)) >= dsk_unit[0].capac)  /* inv sev? */
			{
			DEV_CLR_BUSY( INT_DSK ) ;
			DEV_SET_DONE( INT_DSK ) ;
			DEV_UPDATE_INTR ;
			dsk_stat = DSKS_ERR + DSKS_NSD ;	/* set status */
			break ;
			}
		dsk_unit[0].FUNC = pulse ;			/* save command */
		t = sector_map[dsk_da & DSK_MMASK] - GET_SECTOR (dsk_time);
		if (t < 1)
			t = t + DSK_NUMSC ;			/* insure value > 1 (for DG boot ROM crock) */
		sim_activate (dsk_unit, t * dsk_time);		/* activate */
		break ;
		}
	IO_TRACE_RESULT( TRC_DSK_INST, TRC_DSK_FP, iodata )
	return ( iodata ) ;
	}


#define	SWAP_BYTES( d )	if (uptr->flags & UNIT_SWAP) { d = ((d & 0xFF00) >> 8) | (d & 0x00FF) << 8 ; }

/* Unit service */

t_stat dsk_svc (UNIT * uptr)
	{
	uint16		tbuf[DSK_NUMWD]; 			/* sector transfer buffer */
	int32		wc ;
	uint16		tw ;
	int		err ;

	if (TRC_DSK_IO)
		{
		fprintf( TRC_DSK_FP, "\r\n   DSK %s sector %05d %s %06o  ",
			(uptr->FUNC == iopS) ? "read " : "write",
			dsk_da,
			(uptr->FUNC == iopS) ? "into" : "from",
			dsk_ma
			) ;
		}
	if ((uptr->flags & UNIT_ATT) == 0) { 			/* not buf? abort */
		dsk_stat = DSKS_ERR + DSKS_NSD; 		/* set status */
		DEV_CLR_BUSY( INT_DSK ) ;
		DEV_SET_DONE( INT_DSK ) ;
		DEV_UPDATE_INTR ;
		return ( IORETURN (dsk_stopioe, SCPE_UNATT) ) ;
		}
	err = fseek (uptr->fileref, (dsk_da * DSK_NUMWD * sizeof(uint16)), SEEK_SET) ;	/* position drive */
	if (uptr->FUNC == iopS)					/* read? */
		{
//###		awc = fxread (tbuf, sizeof(uint16), DSK_NUMWD, uptr->fileref);
//### WHAT? what if 'wc' is negative?
//###
		wc = fread (tbuf, sizeof(uint16), DSK_NUMWD, uptr->fileref);
		for ( wc = ((wc < 0) ? 0 : wc) ; wc < DSK_NUMWD; wc++ )
			tbuf[wc] = 0;
		if ((err = ferror (uptr->fileref)))
			{
			//### dsk_stopioe?
			err = err ;
			}
		//### (test for dsk_ma overflow in here?)
		else for ( wc = 0 ; wc < DSK_NUMWD ; wc++ )
			{				 	/* loop thru buffer */
			tw = tbuf[wc] ;
			SWAP_BYTES( tw )
			DMEM_WRITE( 0, (dsk_ma & 077777), tw ) ;
			dsk_ma = (uint16) ((dsk_ma + 1) & DSK_MEMSK) ;
			}
		}
	else if (uptr->FUNC == iopP)
		{
		for ( wc = 0 ; wc < DSK_NUMWD ; wc++ )
			{        /* loop into buffer */
			tw = (uint16) DMEM_READ( 0 /* no B map */, (dsk_ma & 077777) ) ;
			SWAP_BYTES( tw )
			tbuf[wc] = tw ;
			dsk_ma = (uint16) ((dsk_ma + 1) & DSK_MEMSK) ;
			}
		//### (test for dzp_ma overflow in here?)
//###		fxwrite (tbuf, sizeof(int16), DSK_NUMWD, uptr->fileref);
		fwrite (tbuf, sizeof(int16), DSK_NUMWD, uptr->fileref);
		if ( (err = ferror(uptr->fileref)) )
			{
			//### dsk_stopioe?
			err = err ;
			}
		}
	else
		{
		//### WTF?  dsk_stopioe?
		err = err ;
		}

	DEV_CLR_BUSY( INT_DSK ) ;
	DEV_SET_DONE( INT_DSK ) ;
	DEV_UPDATE_INTR ;
	dsk_stat = 0; 						/* set status */
	return ( SCPE_OK ) ;
	}



	/*--------------------------------------------------------------*/
	/*			      dsk_attach			*/
	/*--------------------------------------------------------------*/

t_stat dsk_attach (UNIT * uptr, CONST char * cptr)
	{
	t_stat		r ;
	uint32		sz, p;
	uint32		ds_bytes = DSK_DKSIZE * sizeof (int16);

	CLR_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ;
	if (DRIVE_FLAGS & UNIT_BUFABLE)
		{ SET_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ; }
	if ((uptr->flags & UNIT_AUTO) && (sz = sim_fsize_name(cptr))) {
		p = (sz + ds_bytes - 1) / ds_bytes;
		if (p >= DSK_NUMDK)
			{ p = DSK_NUMDK - 1 ; }
		uptr->flags = (uptr->flags & ~UNIT_PLAT) | (p << UNIT_V_PLAT);
		}
	uptr->capac = UNIT_GETP(uptr->flags) * DSK_DKSIZE;	/* set capacity */
	r = attach_unit(uptr, cptr) ;
	if (r != SCPE_OK)
		{ CLR_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ; }
	return ( r ) ;
	}


	/*--------------------------------------------------------------*/
	/*			      dsk_detach			*/
	/*--------------------------------------------------------------*/

t_stat dsk_detach (UNIT * uptr)
	{
	t_stat		r ;

	r = detach_unit( uptr ) ;
	CLR_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ;	/* clear 'must buffer' flag, retain 'may buffer' flag */
	return ( r ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    dsk_set_size			*/
	/*--------------------------------------------------------------*/

t_stat dsk_set_size (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
	{
	if (val < 0)
		{ return ( SCPE_IERR ) ; }
	if (uptr->flags & UNIT_ATT)
		{ return ( SCPE_ALATT ) ; }
	uptr->capac = UNIT_GETP(val) * DSK_DKSIZE;
	CLR_BITS( uptr->flags, (UNIT_AUTO | UNIT_PLAT) ) ;
	SET_BITS( uptr->flags, val ) ;
	return ( SCPE_OK ) ;
	}


/************************************************************************/
/*                           end of NOVA_DSK.C                          */
/************************************************************************/
