/************************************************************************/
/*                                                                      */
/*                           N O V A _ L P T . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2024, Wild Hare Computer Systems, Inc.,           */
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

/* nova_lpt.c: Data General Model 4014/4017/4034/4215 line printer simulator

	lpt		line printer

	Model 4014/4017	PIO (Programmed I/O) line printer controller
	Model 4034	PIO (Programmed I/O) line printer controller
	Model 4215	DCH (Data CHannel)   line printer controller


Release:

chg	device now initially disabled.
chg	- IObus value now returned for unsupported DIA/DIB/DIC instructions.

int	SimH doc wrong about MTAB_XTD display routine parameters;
	LPT MTAB + SET and SHOW routines now compensate as an
	interim (?) solution.
int	FlipperJabby - made flush Q&D until MTAB_XTD suss'ed out <WTF, over?>
	EXAM / DEP   LPT  { FLUSH | REOPEN }
fix	ignore characters were not being ignored (char_xlate() result not tested)
chg	delay changed from 300 to 2 (hopefully simulates PIO LPTs better)
int	simplified lpt_start() code;
chg	DIB and DIC now properly return '0' value for PIO LPTs
int	lpt_dib ---> lpt_bid to allow us to make lpt_dia/b/c() names
	(silly of me, I know)
int	lpt_svc()   now ignores I/O requests if no unit ATTACHed
int	lpt_start() now ignores I/O requests if no unit ATTACHed
enh	PIO and DCH 'FLUSH' modifier added to call 'fflush()' at end of
	each "line" or DCH output operation;  depends upon 'fflush()'
	to behave as expected but - WARNING - OS may not update file
	status until closed(!).
int	MegaAnnoyance (tm) for fudging around SimH available UNIT bit
	flag availability: re-using UNIT_200 and UNIT_BS bits are
	
	Undocumented SimH (4.x?) scp.h UNIT_V_RSV bit used for "special extended"
	purpose by SCP, so test made by 'lpt_reset()' for conflicts.

	'nova_char.h' modified: UNIT_BS moved from CHAR_MOD_COMMON to CHAR_MOD_D200.

int	'lpt_start()' refactored/simplified



   06-Feb-2023	BKR	new Nova/Eclipse code from Wild Hare Computer Systems.

   27-May-20	BKR	substantial rewrite and enhancements;
			added new DCH (Data Channel) controller support;
			use of new common character I/O routines;
			new character translation features and capabilities.
   04-Jul-07    BKR     DEV_SET/CLR macros now used,
                        <FF>, <CR>, <LF> output character delay now contingent upon non-zero TIME value,
                        LPT can now be DISABLED
   19-Jan-07    RMS     Added UNIT_TEXT
   25-Apr-03    RMS     Revised for extended file support
   30-May-02    RMS     Widened POS to 32b


To Do:
	. add other Wild Hare LPT support options
	. make re-entrant (for multiple LPA/LPB devices)
	. tab handling (for AOS-type systems)
	. VFU handling (for AOS-type systems)
	. 'clogic' for AOS[/VS] print queue handling


Notes:
	- if register TIME is non-zero, then delay TIME events if <FF>, <CR> or <LF> seen
	- register POS show the current output file position
	- register STOP_IOE determines return value issued if output to unattached LPT is attempted
	- code is not re-entrant: MEMADD, BCOUNT and CHANGED must be unit-specific variables
	  but SimH UNIT does not have enough user-defined locations, I did not want to modify SimH
	  mainline code and I was lazy to not create other temp area.  May be changed if we rev-lock
	  code to specific SimH version or our own mods, or...
	- should [no]BS MODifier be removed?  (Makes little sense for a line printer, but...)

Background:

		Model 4014/4017 (PIO) Line Printer Controller
		---------------------------------------------

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
            :           :           :           :           :           :
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0   0   0   0   0   0   0   0   0   0   0   0   0   0   0 |RDY|   DIA:  read  status
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+         
        | -   -   -   -   -   -   -   - |             DATA              |   DOA:  load character buffer
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   - |   DIB:  <ignored>
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+         
        | -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   - |   DOB:  <ignored>
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   - |   DIC:  <ignored>
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   - |   DOC:  <ignored>
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+         
            :           :           :           :           :           :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15



			Model 4215 (DCH) Line Printer Controller
			----------------------------------------

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
            :           :           :           :           :           :
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0   0   0   0   0   0   0   0   0   0   0   0   0 | SC|RDY|ONL|   DIA:  read  status
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+         
        | FD| -   -   -   -   -   -   -   -   -   -   -   -   -   -   - |   DOA:  format disable
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | BP|                      MEMORY ADDRESS                       |   DIB:  read memory address register
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+         
        |                      MEMORY ADDRESS                       | BP|   DOB:  load memory address register
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |                         BYTE COUNT                            |   DIC:  read byte count register
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |                         BYTE COUNT                            |   DOC:  load byte count register
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+         
            :           :           :           :           :           :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15

	BP		byte position: 0 = left byte, 1 = right byte
	BYTE COUNT	2's complement of the number of bytes to transfer
	DATA		ASCII character code 
	FD		format disable: 0 = enable format, 1 = disable format
	MEMORY ADDRESS	word address of output buffer
	ONL		printer "on-line" (same as RDY in this rev) (in CS Model 4215)
	RDY		line printer is on-line with no faults and is ready receive data
	SC		the printer RDY flag has changed state

*/

#define	_NOVA_LP_C_

#include "nova_defs.h"

#include "nova_cpu.h"
#include "nova_char.h"
#include "nova_d200.h"


#define UNIT_V_DCH	(UNIT_V_CHAR + 0)	/* PIO/DCH mode (after common character I/O def's) */

#define	UNIT_V_FLUSH	(UNIT_V_CHAR + 1)	/* flush buffer with 'fflush()' at end of each "line" */
#define	UNIT_V_REOPEN	(UNIT_V_CHAR + 2)	/* force file close/[re]open at end of each "line" <yuk!> */

#define UNIT_DCH	(1u << UNIT_V_DCH   )	/* PIO/DCH mode (after common character I/O def's) */

#define	UNIT_FLUSH	(1u << UNIT_V_FLUSH )	/* flush buffer at end of line */
#define	UNIT_REOPEN	(1u << UNIT_V_REOPEN)	/* force file close/[re]open at end of each "line" <yuk!> */

#define	UNIT_LAST_V_BIT		UNIT_V_DCH //### UNIT_V_FLUSH	/* (for testing damn SimH bit assignment limitation) */


#define	LPT_DCH		(unitp->flags & UNIT_DCH)
#define	LPT_PIO		(! LPT_DCH)
//###  #define	LPT_FLUSH	(unitp->flags & UNIT_FLUSH)
//###  #define	LPT_REOPEN	(unitp->flags & UNIT_REOPEN)


#define	LPT_FLUSH	(lpt_flush )
#define	LPT_REOPEN	(lpt_clsopn)


#define	LPT_ATTACHED	(unitp->flags & UNIT_ATT)	/* unit attached? */


#define	PIO_EOL_CHAR	(((unitp->buf & 0177) == 015) || ((unitp->buf & 0177) == 014) || ((unitp->buf & 0177) == 012))


static	int32	lpt_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC) ;
static	t_stat	lpt_svc		(UNIT * unitp) ;
static	t_stat	lpt_reset	(DEVICE *devp) ;
static	t_stat	lpt_attach	(UNIT * unitp, CONST char * cp) ;
static	t_stat	lpt_detach	(UNIT * unitp) ;
static	t_stat	lpt_set_dch	(UNIT * unitp, int32 val, CONST char *cptr, void *desc) ;


	/* device unit variables */

	/* this device driver, like most of 'em, was written to be re-entrant and re-usable, but...
	** not enough convenient user-usable storage locations in the UNIT table.
	** So place these in unit-specific structure when space becomes available,
	** otherwise this code remains non-re-entrant <sigh>
	*/

#define	MEMADD		lpt_memadd			/* DCH byte address */
#define	BCOUNT		lpt_bcount			/* DCH byte count */
#define	CHANGED		lpt_changed			/* printer status has changed */
			/* u3, u4, u5, etc. ? */



	/* debug/trace options */

#define	TRC_LPT_INST	(lpt_unit.TRACE & (1 << 0))
#define	TRC_LPT_OUT	(lpt_unit.TRACE & (1 << 1))
#define	TRC_LPT_IN	(lpt_unit.TRACE & (1 << 2))
#define	TRC_LPT_FP	stderr

#define IO_RETURN( status, data )   (int32)(((status) << IOT_V_REASON) | ((data) & 0x0FFFF) )


static	int32	lpt_memadd	= 0 ;			/* DCH byte address */
static	int32	lpt_bcount	= 0 ;			/* DCH byte count */
static	int32	lpt_changed	= 0 ;			/* printer status has changed */
static	int32	lpt_trace	= 0 ;			/* trace/debug flags */
static	int32	lpt_flush	= 0 ;			// fflush() at "end of line"?
static	int32	lpt_clsopn	= 0 ;			// fclose()/fopen(a+) at "end of line"?


		/*----------------------------------------------*/
		/*		     dsp_opt			*/
		/*----------------------------------------------*/

	static t_stat dsp_opt (FILE * st, UNIT * uptr, int32 val, CONST void * desc)
		{
		uint32 *	iptr ;
		char *		p ;

		// SimH documentation is wrong: 'desc' points to MTAB 'desc' value, not
		//	a pointer to the MTAB itself!
		//
		// WARNING:	This routine should change if/when re-entrant (UNIT-oriented)
		//		code is used (i.e. for multiple-LPT support)

		iptr = (uint32 *) desc ;		// (easier to debug like this)
		p    = NULL ;
		if (NULL != iptr)
		    if (*iptr != 0)
			{
			if (iptr == (void *)&lpt_flush)
				{ p = "flush" ; }
			else if (iptr == (void *)&lpt_clsopn)
				{ p = "reopen" ; }
			}
		if (NULL != p)
			{
			fprintf( st, "%s", p ) ;
			return ( SCPE_OK ) ;
			}
		return ( ~SCPE_OK ) ;
		}



/* LPT data structures
**
**	lpt_dev		LPT device descriptor
**	lpt_ctx		LPT "context" block (device information block)
**	lpt_unit	LPT unit descriptor
**	lpt_mod		LPT modifier list
**	lpt_reg		LPT register list
*/


DEV_DIB_DEF( lpt_ctx, DEV_LPT, DG_MSK_BIT_LPT, INT_LPT, lpt_instr )

UNIT lpt_unit =
	{
	  UDATA (lpt_svc, (UNIT_SEQ | UNIT_ATTABLE | UNIT_7B), 0)
	, 2 /* arbitrary delay value - fast [PIO] printer? */
	} ;


REG lpt_reg[] =
	{
	DEV_DG_REG_DEF( lpt_ctx, INT_V_LPT )

	{ ORDATAD ( MEMADD , MEMADD          , 16       , "DCH mode memory address") },
	{ ORDATAD ( BCOUNT , BCOUNT          , 16       , "DCH mode transfer byte counter") },
	{ ORDATAD ( CHANGED, CHANGED         , 16       , "DCH printer status changed") },
	{ ORDATAD ( BUF    , lpt_unit.buf    , 8        , "output buffer") },
	{ DRDATAD ( POS    , lpt_unit.pos    , T_ADDR_W , "output byte count"), PV_LEFT },
	{ FLDATAD ( STOPIOE, lpt_unit.STOPIOE, 0        , "stop on error flag") },
	{ DRDATAD ( TIME   , lpt_unit.wait   , 24       , "output done delay"), PV_LEFT },
	{ DRDATAD ( TRACE  , lpt_unit.TRACE  , 32       , "device trace options" ), PV_LEFT },

	{ DRDATAD ( FLUSH  , lpt_flush       , 32       , "Q&D flush on end-of-line" ), PV_LEFT },
	{ DRDATAD ( REOPEN , lpt_clsopn      , 32       , "Q&D close/reopen on end-of-line test" ), PV_LEFT },

	{ NULL }
	} ;


	/* (add controller model numbers here?) */

MTAB lpt_mod[] =
	{
/*				       Print       Match                                                 */
/*	  Mask Value   Match Value    String      String  Validation   Display  Descriptor  Help String  */
/*	  ----------   -----------  --------   ---------  -----------  -------  ----------  ------------ */
	{ UNIT_DCH   , UNIT_DCH   ,   "DCH" ,      "DCH", &lpt_set_dch, NULL   , NULL      , "set controller to DCH mode" },
	{ UNIT_DCH   , 0          ,   "PIO" ,      "PIO", &lpt_set_dch, NULL   , NULL      , "set controller to PIO mode" },

/* 	  Entry Flags            Value  Print String  Match String  Validation     Display         (uint32 *) 'Descriptor'   Help  */
/*	  --------------------   -----  ------------  ------------  -------------  --------------  ----------   ----  */
	{ (MTAB_XTD | MTAB_VDV), 1,  "flush",    "flush", NULL, &dsp_opt, &lpt_flush , "       flush output data"   },
	{ (MTAB_XTD | MTAB_VDV), 0,  NULL   ,  "noflush", NULL, &dsp_opt, &lpt_flush , "do not flush output data"   },
	{ (MTAB_XTD | MTAB_VDV), 1, "reopen",   "reopen", NULL, &dsp_opt, &lpt_clsopn, "       reopen output file each line" },
	{ (MTAB_XTD | MTAB_VDV), 0,  NULL   , "noreopen", NULL, &dsp_opt, &lpt_clsopn, "do not reopen output file each line [DEFAULT]" },

	CHAR_MOD_BITS
	CHAR_MOD_COMMON
	CHAR_MOD_END
	} ;


DEVICE lpt_dev =
	{
	"LPT",			/* device name */
	&lpt_unit,		/* device unit table pointer */
	lpt_reg,		/* device registers */
	lpt_mod,		/* device modifiers */
	 1,			/* number of units */
	10,			/* address radix */
	31,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	 8,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	lpt_reset,		/* reset   routine */
	NULL,			/* boot    routine */
	lpt_attach,		/* attach  routine */
	lpt_detach,		/* detach  routine */
	&lpt_ctx,		/* 'context' pointer */
	(DEV_DISABLE | DEV_DIS),/* flags */
	} ;


		/*----------------------------------------------*/
		/*		     lpt_dia			*/
		/*----------------------------------------------*/

	static int lpt_dia (DEVICE * devp, int32 * AC)
		{
		UNIT *	unitp	= devp->units ;
		uint32	value ;				// accumulated status value
		
		value	= (LPT_ATTACHED)
				? 1			// ready
				: 0 ;			// not ready
		if (LPT_DCH)
			{
			value |= (value << 1) ;		/* (undocumented DG "feature") */
			value |= CHANGED ;
			}
		CHANGED = 0 ;				/* clear our "status changed" flag */
		*AC	= value ;			/* return final value */
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		     lpt_doa			*/
		/*----------------------------------------------*/

	static int lpt_doa (DEVICE * devp, int32 AC)
		{
		UNIT *	unitp	= devp->units ;

		if (LPT_PIO)
			{ unitp->buf = AC & 0377 ; }	// PIO: send character
		else
			{
			// ignore FD (Format Disable) flag in this rev
			// (note that it gets asserted by IORST on DG)
			}
		return ( SCPE_OK  ) ;
		}


		/*----------------------------------------------*/
		/*		     lpt_dib			*/
		/*----------------------------------------------*/

	static int lpt_dib (DEVICE * devp, int32 * AC)
		{
		UNIT *	unitp	= devp->units ;		// pointer to our LPT unit
		uint32	value	= IObus ;		// assume PIO printer - no memory buffer

		if (LPT_DCH)				// DCH: get memory address + which byte
			{ value = ((MEMADD >> 1) & 0x7FFF) | ((MEMADD & 0x0001) << 15) ; }
		*AC = value ;				// return final result
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		     lpt_dob			*/
		/*----------------------------------------------*/

	static int lpt_dob (DEVICE * devp, int32 AC)
		{
		UNIT *	unitp	= devp->units ;

		if (LPT_DCH)
			{ MEMADD = AC & 0xFFFF ; }	// DCH: set memory address
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		     lpt_dic			*/
		/*----------------------------------------------*/

	static int lpt_dic (DEVICE * devp, int32 * AC)
		{
		UNIT *	unitp	= devp->units ;
		uint32	value	= IObus ;		// assume PIO printer - no byte count

		if (LPT_DCH)
			{ value = BCOUNT ; }		// DCH: get byte count [remaining]
		*AC = value ;				// return final result
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		     lpt_doc			*/
		/*----------------------------------------------*/

	static int lpt_doc (DEVICE * devp, int32 AC)
		{
		UNIT *	unitp	= devp->units ;

		if (LPT_DCH)
			{ BCOUNT = AC & 0xFFFF ; }	// DCH: set byte count (negative)
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		     lpt_start			*/
		/*----------------------------------------------*/

	static int lpt_start (DEVICE * devp, int result)
		{
		UNIT *	unitp	= devp->units ;
		DIB  *	dibp	= devp->ctxt ;

		DEV_SET_BUSY( dibp->mask ) ;
		DEV_CLR_DONE( dibp->mask ) ;
		DEV_UPDATE_INTR ;
		if (! LPT_ATTACHED)
			{ return ( SCPE_OK ) ; }		/* not attached - do nothing! */
		if (unitp->wait)
		    if (LPT_DCH || (PIO_EOL_CHAR))
			{
			sim_activate (unitp, unitp->wait) ;
			return ( result ) ;
			}
		/* if we get here no delay exists - so start the bubble machine */
		return ( lpt_svc(unitp) << IOT_V_REASON ) ;
		}


		/*----------------------------------------------*/
		/*		     lpt_clear			*/
		/*----------------------------------------------*/

	static int lpt_clear (DEVICE * devp, int result)
		{
		CHANGED = 0 ;				/* (undocumented DG "feature") */
		char_out_clear(devp) ;
		return ( result ) ;
		}


	/*--------------------------------------------------------------*/
	/*			     lpt_instr				*/
	/*--------------------------------------------------------------*/

static int32 lpt_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	int	result ;

	result = SCPE_OK ;
	IO_TRACE_INST( TRC_LPT_INST, TRC_LPT_FP )
	switch ( code )
		{
	case ioNIO:	/*  <nothing to do>  */			break ;
	case ioDIA:	result = lpt_dia( devp, &AC ) ;		break ;
	case ioDOA:	result = lpt_doa( devp,  AC ) ;		break ;
	case ioDIB:	result = lpt_dib( devp, &AC ) ;		break ;
	case ioDOB:	result = lpt_dob( devp,  AC ) ;		break ;
	case ioDIC:	result = lpt_dic( devp, &AC ) ;		break ;
	case ioDOC:	result = lpt_doc( devp,  AC ) ;		break ;
	case ioSKP:	DEV_RETURN( SCPE_IOERR, AC ) /* (should never come here) */
		}
	IO_TRACE_RETURN_AC( TRC_LPT_INST, TRC_LPT_FP )
	switch ( pulse )
	    {
	case iopN:	/* <nothing to do> */			break ;
	case iopS:	result = lpt_start( devp, result ) ;	break ;
	case iopC:	result = lpt_clear( devp, result ) ;	break ;
	case iopP:	/* <ignored> */				break ;
	    }
	result = IO_RETURN (result, AC) ;
	IO_TRACE_RESULT( TRC_LPT_INST, TRC_LPT_FP, result )
	return ( result ) ;
	}



		/*----------------------------------------------*/
		/*		    lpt_reopen			*/
		/*----------------------------------------------*/

	static t_stat lpt_reopen(UNIT * unitp)
		{
		int32		r ;
	//	char *		p ;
		static char	t[ 300 ] ;

		/* extremely crude but only known way to force
		** updating file size information on 'disk'
		*/
		/*
		** Note: optimize this? static char area?  close/re-open only on <LF> or <CR>, not both?
		*/
		strncpy( t, unitp->filename, sizeof(t)-2 ) ;
	//###	p = strdup(unitp->filename) ;
	//	if (p == NULL)
	//		{ return ( SCPE_OK ) ; }
		r = detach_unit(unitp) ;
		if (r == SCPE_OK)
			{
			sim_switches = SWMASK( 'A' ) ;		// append request
			r = char_attach(unitp,t) ;		// re-open the file
			}
	//###	free( p ) ;					// (make this static to reduce overhead?)
		return ( r ) ;
		}


	/*--------------------------------------------------------------*/
	/*			      lpt_svc				*/
	/*--------------------------------------------------------------*/

static t_stat lpt_svc (UNIT * unitp)
	{
	DEVICE * devp	= unitp->dptr ;
	DIB *	 dibp	= devp->ctxt ;
	int32		t ;
	int32		r ;

	r = SCPE_OK ;					/* assume good return */
	if (! LPT_ATTACHED)
		{ return ( r ) ; }			/* not attached - do nothing! */
							/* (BUSY and DONE remain unchanged) */
	if (LPT_PIO)
		{
		/* Programmed I/O (PIO) */
		if (char_out_xlate(unitp,unitp->buf) < 0) /* stuff byte into ring buffer... maybe */
			{
			/* Oh - ignore this character (but continue processing) */
			DEV_SET_BUSY(dibp->mask) ;
			DEV_CLR_DONE(dibp->mask) ;
			DEV_UPDATE_INTR ;
			}
		else if ((r=char_out_svc(unitp)) != SCPE_OK) /* 'print' character */
			{
			DEV_SET_BUSY(dibp->mask) ;	/* error - set BUSY, clear DONE */
			DEV_CLR_DONE(dibp->mask) ;	/* so error message gets noticed */
			DEV_UPDATE_INTR ;
			}
		else if (PIO_EOL_CHAR)
			{				/* end of "line" seen */
			if (LPT_FLUSH)			
				{ fflush(unitp->fileref) ; }
			if (LPT_REOPEN)
				{ r = lpt_reopen(unitp) ; }
			}
		}
	else
		{
		/* Data Channel I/O (DCH) */
		/* (optimize this in future rev...?) */
		do	{
			t = (MEMADD >> 1) & 0x7FFF ;	/* (eliminate possible macro side-effects) */
			t = DMEM_READ( 0, t ) ;
			if (! (MEMADD & 0x0001))
				{ t = t >> 8 ; }
			unitp->buf = t & 0xFF ;
			if (char_out_xlate(unitp,unitp->buf) >= 0)	/* stuff byte into ring buffer... maybe */
			    if ((r=char_out_svc(unitp)) != SCPE_OK)	/* not ignored - so 'print' character */
				{
				DEV_SET_BUSY(dibp->mask) ;	/* error - set BUSY, clear DONE */
				DEV_CLR_DONE(dibp->mask) ;	/* so error message gets noticed */
				DEV_UPDATE_INTR ;
				return ( r ) ;
				}
			MEMADD = (MEMADD + 1) & 0xFFFF ;	/* (note DG "traditional" byte pointer */
			BCOUNT = (BCOUNT + 1) & 0xFFFF ;	/*  is maintained internally) */
			}
		    while (BCOUNT != 0) ;

		if (LPT_FLUSH)				/* flush output every "line" if requested */
			{ fflush(unitp->fileref) ; }
		if (LPT_REOPEN)
			{ r = lpt_reopen(unitp) ; }	/* brute force technique(!) */

		DEV_CLR_BUSY(dibp->mask) ;
		DEV_SET_DONE(dibp->mask) ;
		DEV_UPDATE_INTR ;
		}
	return ( r ) ;
	}


	/*--------------------------------------------------------------*/
	/*			      lpt_reset				*/
	/*--------------------------------------------------------------*/

static t_stat lpt_reset (DEVICE * devp)
	{
	MEMADD  = 0 ;					/* (undocumented DG "feature") */
	BCOUNT  = 0 ;					/* (undocumented DG "feature") */
	CHANGED = 0 ;					/* (undocumented DG "feature") */
	char_out_reset( devp ) ;

	if (UNIT_V_RSV <= UNIT_LAST_V_BIT)		/* check for too many or conflicting bits... */
		{
		printf( "\n*** '%s' Configuration error: UNIT_V_RSV <= UNIT_LAST_V_BIT *** \n", devp->name ) ;
		return ( SCPE_IERR ) ;			/* <gak!> not enough bits available to us */
		}
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			  lpt_set_changed			*/
	/*--------------------------------------------------------------*/

static void lpt_set_changed (UNIT * unitp)
	{
	if (LPT_DCH)
		{
		DEVICE * devp	= unitp->dptr ;
		DIB *	 dibp	= devp->ctxt ;

		CHANGED = 04 ;
		DEV_SET_DONE(dibp->mask) ;
		DEV_UPDATE_INTR ;
		}
	}


	/*--------------------------------------------------------------*/
	/*			    lpt_set_dch				*/
	/*--------------------------------------------------------------*/

static t_stat lpt_set_dch (UNIT * unitp, int32 val, CONST char * cptr, void * desc)
	{
	unitp->flags = (unitp->flags & (~UNIT_DCH)) | val ;
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    lpt_attach				*/
	/*--------------------------------------------------------------*/

static t_stat lpt_attach (UNIT * unitp, CONST char * cp)
	{
	t_stat		r ;

	if ((r=char_attach(unitp,cp)) == SCPE_OK)
		{ lpt_set_changed( unitp ) ; }
	return ( r ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    lpt_detach				*/
	/*--------------------------------------------------------------*/

static t_stat lpt_detach (UNIT * unitp)
	{
	t_stat		r ;

	// clear unitp->file (set to NULL)?

	if ((r=detach_unit(unitp)) == SCPE_OK)
		{ lpt_set_changed( unitp ) ; }
	return ( r ) ;
	}


/************************************************************************/
/*                           end of NOVA_LPT.C                          */
/************************************************************************/
