/************************************************************************/
/*                                                                      */
/*                           N O V A _ Q T Y . C                        */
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

/* nova_qty.c: NOVA multiplexor (QTY/ALM) simulator

   qty          multiplexor: QTY = 4060, ALM = 4255
		(no modem support or auto-disconnect support yet)
		comments

int	SIM_MAJOR test replaces __SIMH_3__ macro use
int	__SIMH_3__ now controlling macro
int	- qty_dib changed to qty_ctx
int	- alm_dib changed to alm_ctx
chg	- DEV_DG_REG_DEF used for common DG register def.
chg	- DEV_DIB_DEF used for DIB def.
chg	- common char_mod_tab now used for modifiers.

   28-Mar-15    RMS     Revised to use sim_printf
   14-Mar-12    RMS     Fixed dangling else clauses
   04-Jul-07    BKR     Fixed QTY output line number calculation (affected higher line numbers),
   25-Mar-04    RMS     Updated for V3.2
   12-Jan-04    BKR     Initial release
			includes both original DG "quad" multiplexor (QTY)
			and later Asynchronous Line Multiplexor (ALM) support.


Notes:
	- ALM quirk:	character can be sent to disabled line, then line can be enabled
			later and character will be transmitted.

To do:
	- tracing, in and out
	- refactor and streamline mux_init/_clear/_reset
	- disable input polling until ATTACHed?
	- unsupported input instructions (dib/dic) should return empty bus value (might not be 0)

Future:
	- add better ring buffer overflow error handling (or global error exception).
	- add xlate flag filter (and to nova_char() xlate code).
	- free up 2 unit flag positions so SYNC and LOOP use 'em.
	- round-robin polling option.
	- loopback option per line (out ---> in).
	- restore 'SYNC' per-line output option.
	- mux_update() performance.
	- modem support
	- overrun, framing, break support
*/

#define	_NOVA_QTY_C_

#include "nova_defs.h"

#include "nova_cpu.h"
#include "nova_char.h"

#include "sim_sock.h"
#include "sim_tmxr.h"

#include "nova_d200.h"
#include "nova_char.h"


#define MUX_MAX		32				/* max number of lines supported */
							/* (use 32 for # of bits that	*/
							/*  exist in int32 data type;	*/
							/*  Could use 64 with longs or	*/
							/*  structs of 2 32-bit ints)	*/

	/* possible future device MODifiers in addition to 'standard' character device modifiers... */

#define	UNIT_V_LOOP	(UNIT_V_CHAR + 0)		/* loopback support */
#define	UNIT_V_SYNC	(UNIT_V_CHAR + 1)		/* "SYNC" output: poll-time dependent */

#define	UNIT_LOOP	(1 << UNIT_V_LOOP)		/* !too many MODifiers defined for 32-bit int32    */
#define	UNIT_SYNC	(1 << UNIT_V_SYNC)		/*  data type, so do not support SYNC in this rev! */


	/*----------------------------------------------*/
	/*		   MUX line status		*/
	/*----------------------------------------------*/

#define MUX_L_RXE       0x00800000			/*  receiver enabled?           */
#define MUX_L_RXBZ      0x00400000			/*  receiver busy?              */
#define MUX_L_RXDN      0x00200000			/*  receiver done?              */
#define MUX_L_TXE       0x00080000			/*  transmitter enabled?        */
#define MUX_L_TXBZ      0x00040000			/*  transmitter busy?           */
#define MUX_L_TXDN      0x00020000			/*  transmitter done?           */
							/*  <0x00FF = character>        */
#define MUX_L_DMASK     0x000000FF			/*  data mask (always 8 bits)   */

			/* <future use> */

#define MUX_L_BREAK     0x00008000			/*  BREAK character received    */
#define MUX_L_RING      0x00004000			/*  Ring interrupt              */
#define MUX_L_CD        0x00002000			/*  Carrier Detect              */
#define MUX_L_DTR       0x00001000			/*  Data Terminal Ready         */
#define MUX_L_LOOPBK    0x00010000			/*  loopback mode               */
#define MUX_L_OVRERR    0x00020000			/*  overrun error               */
#define MUX_L_FRMERR    0x00040000			/*  framing error               */
#define MUX_L_PARERR    0x00080000			/*  parity error                */
#define MUX_L_MODEM     0x0080				/*  <not yet used>      */
#define MUX_L_AUTODIS   0x0040				/*  <not yet used>      */


#define IO_RETURN( status, data )   (int32)(((status) << IOT_V_REASON) | ((data) & 0x0FFFF) )

/*
**	mux_xxx	= common multiplexor routines
**	qty_xxx	= QTY-specific routines
**	qlm_xxx	= ALM-specific routines
*/

extern int32	tmxr_poll ;                             /* calibrated delay */

static	int32	mux_lines	= MUX_MAX ;		/* current number of mux lines	*/
							/* supported (<= MUX_MAX)	*/
static	int32	mux_poll_line	= MUX_MAX ;		/* current secret input poll	*/
							/* line (init'ed to MUX_MAX)	*/
static	int32	mux_rx_time	= 0 ;			/* input poll delay		*/
							/*   <= 0 = use tmxr_poll value	*/
							/*    > 0 = actual delay count	*/
static	int32	mux_tx_time	= 0 ;			/* output time delay		*/
							/*    < 0 = use tmxr_poll value	*/
							/*      0 = output directly	*/
							/*    > 0 = actual delay count	*/
static	TMLN    mux_ldsc[MUX_MAX] = { { 0 } } ;		/*  mux line descriptors	*/
static	TMXR    mux_desc   =	{			/* mux descriptor -----		*/
			MUX_MAX,			/* number of terminal lines	*/
			0,				/* listening port		*/
			0,				/* master socket		*/
			mux_ldsc			/* line descriptor table	*/
			} ;

static	int32	mux_tx_status[MUX_MAX] = { 0 } ;	/* line transmitter status */
static	int32	mux_rx_status[MUX_MAX] = { 0 } ;	/* line receiver status */
static	XLT_INFO  mux_id200  [MUX_MAX] = { { 0 } } ;	/* output line D200 control tables */
static	XLT_INFO  mux_od200  [MUX_MAX] = { { 0 } } ;	/* input  line D200 control tables */

static	UNIT mux_unit [MUX_MAX + 1] = { { NULL } } ;	/* mux units + 1 for secret input polling unit */
static	UNIT mux_iunit[MUX_MAX    ] = { { NULL } } ;	/* mux input shadow units (for D200 and ring buffer data) */

static	int32   mux_trace	= 0 ; 			/* global trace/debug flags	*/
static	int32   mux_polls   	= 0 ;       		/* total 'mux_isvc' polls 	*/
static	int32   mux_mdm     	= 0 ;       		/* mux modem control active?	*/
static	int32   mux_auto    	= 0 ;       		/* mux auto disconnect active?	*/
	
static	int32	mux_tx_bz	= 0 ;
static	int32	mux_tx_dn	= 0 ;
static	int32	mux_rx_dn	= 0 ;


#define	MUX_TX_SET_BIT( line, bit )	 mux_tx_status[ (line) ] |=  (bit)
#define	MUX_TX_CLR_BIT( line, bit )	 mux_tx_status[ (line) ] &= ~(bit)
#define	MUX_TX_CHAR( line, kar )	 mux_tx_status[ (line) ] = ((mux_tx_status[ (line) ] & (~MUX_L_DMASK)) | (kar & MUX_L_DMASK) )
#define	MUX_TX_BIT_SET( line, bit )	(mux_tx_status[ (line) ] &   (bit))
#define	MUX_TX_GET_CHAR( line )		(mux_tx_status[ (line) ]  & MUX_L_DMASK)

#define	MUX_RX_SET_BIT( line, bit )	 mux_rx_status[ (line) ] |=  (bit)
#define	MUX_RX_CLR_BIT( line, bit )	 mux_rx_status[ (line) ] &= ~(bit)
#define	MUX_RX_SET_CHAR( line, kar )	 mux_rx_status[ (line) ] = ((mux_rx_status[ (line) ] & (~MUX_L_DMASK)) | (kar & MUX_L_DMASK) )
#define	MUX_RX_BIT_SET( line, bit )	(mux_rx_status[ (line) ] &   (bit))
#define	MUX_RX_GET_CHAR( line )		(mux_rx_status[ (line) ]  & MUX_L_DMASK)


#define	MUX_TX_CLR_BUSY( line )		CLR_BITS( mux_tx_bz, (0x80000000 >> (line)) )
#define	MUX_TX_SET_BUSY( line )		SET_BITS( mux_tx_bz, (0x80000000 >> (line)) )

#define	MUX_TX_CLR_DONE( line )		CLR_BITS( mux_tx_dn, (0x80000000 >> (line)) )
#define	MUX_TX_SET_DONE( line )		SET_BITS( mux_tx_dn, (0x80000000 >> (line)) )

#define	MUX_RX_CLR_DONE( line )		CLR_BITS( mux_rx_dn, (0x80000000 >> (line)) )
#define	MUX_RX_SET_DONE( line )		SET_BITS( mux_rx_dn, (0x80000000 >> (line)) )



#define	MUX_POLL_UNIT		&mux_unit[ mux_poll_line ]
#define	MUX_IN_UNIT( line )	&mux_iunit[ (line) ]

#define	MUX_OUT_FLAGS	(UNIT_ATTABLE | UNIT_7B | UNIT_SPACE)
#define	MUX_OUT_TIME	0

#define	MUX_IN_FLAGS	(UNIT_ATTABLE | UNIT_7B | UNIT_SPACE)
#define	MUX_IN_TIME	-1


#define	RX_POLL_DELAY	((mux_rx_time <= 0) ? tmxr_poll : mux_rx_time)
#define	TX_OUT_DELAY	((mux_tx_time <  0) ? tmxr_poll : mux_tx_time)

#define	TRC_MUX_INST	(mux_trace & (1 << 0))
#define	TRC_MUX_OUT	(mux_trace & (1 << 1))
#define	TRC_MUX_IN	(mux_trace & (1 << 1))
#define	TRC_MUX_FP	stderr


static	t_stat	mux_attach	(DEVICE * devp, UNIT * unitp, CONST char * cptr) ;
static	t_stat	mux_detach	(DEVICE * devp, UNIT * unitp) ;
static	t_stat	mux_setnl	(UNIT * uptr, int32 val, CONST char * cptr, void * desc) ;
static	t_stat	mux_reset	(DEVICE * devp) ;
static	t_stat	mux_isvc	(UNIT * unitp) ;
static	t_stat	mux_osvc	(UNIT * unitp) ;
static	int32	mux_update	(DIB * dibp, TMXR * tmxr_desc) ;

static	int32	qty_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC) ;
static	t_stat	qty_attach	(UNIT * unitp, CONST char * cptr) ;
static	t_stat	qty_detach	(UNIT * unitp) ;

static	int32	alm_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC) ;
static	t_stat	alm_attach	(UNIT * unitp, CONST char * cptr) ;
static	t_stat	alm_detach	(UNIT * unitp) ;


		/*----------------------------------------------*/
		/*		    mux_set_int			*/
		/*----------------------------------------------*/

	static void mux_set_int (UNIT * unitp)
		{
		DEVICE * devp	= unitp->dptr ;
		DIB *	 dibp	= devp->ctxt ;

		/* set the device done flag, clear the device busy flag */

		DEV_CLR_BUSY( dibp->mask ) ;
		DEV_SET_DONE( dibp->mask ) ;
		DEV_UPDATE_INTR ;
		}


		/*----------------------------------------------*/
		/*		     mux_ln_att			*/
		/*----------------------------------------------*/

	static void mux_ln_att (UNIT * unitp, const char * cptr)
		{
		/* set or clear unit UNIT_ATT flag and filename */
		if (cptr == NULL)
			{
			// 'unattach' this mux unit
			unitp->flags &= ~UNIT_ATT ;
			if ((unitp->filename) != NULL)
				{ free (unitp->filename) ; }
			unitp->filename = NULL ;
			}
		else
			{
			// 'attach' this mux unit
			unitp->flags |= UNIT_ATT ;
			if ((unitp->filename) != NULL)
				{ free (unitp->filename) ; }
			unitp->filename = strdup (cptr) ;
			}
		}


		/*----------------------------------------------*/
		/*		  mux_char_trace		*/
		/*----------------------------------------------*/

	static void mux_char_trace (int32 line, int32 kar)
		{
		kar = kar & 0177 ;
		fprintf( TRC_MUX_FP,
			"\r\n  MUX[%2d]:  <%03o>  x%02x  %c",
			line, (unsigned) kar, (unsigned) kar, (char) (isprint(kar) ? kar : ' ') ) ;
		fflush( TRC_MUX_FP ) ;
		}


	/*--------------------------------------------------------------*/
	/*			     mux_init				*/
	/*--------------------------------------------------------------*/

static int32 mux_init (DEVICE * devp)
	{
	int32		i ;
	UNIT *		unitp ;
	static int32	inited	= 0 ;

	for ( i = 0 ; i < /* MUX_MAX */ mux_lines ; ++i )
		{
		unitp = &mux_unit[i] ;	/* set up TX section */
		if (! inited)
			{
			unitp->flags = MUX_OUT_FLAGS ;
			unitp->time  = MUX_OUT_TIME ;
			}
		unitp->action	= mux_osvc ;
		D200_INFO_PTR	= &mux_od200[i] ;
		unitp->dptr	= devp ;
		char_ring_init (unitp) ;
		d200_init (unitp) ;
		sim_cancel (unitp) ;			/* cancel any current request (just in case) */

		// update shadow input unit table
		// (unitp must now be set to shadow input unit table so macros will work)

		unitp = MUX_IN_UNIT( i ) ;		/*  set up RX section */
		if (! inited)
			{
			unitp->flags = MUX_IN_FLAGS ;
			unitp->time  = MUX_IN_TIME ;
			}
		unitp->action = NULL ;
		D200_INFO_PTR = &mux_id200[i] ;
		unitp->dptr   = devp ;
		char_ring_init (unitp) ;
		d200_init (unitp) ;

		/* (modem and auto-disconnect support comes later) */
		mux_tx_status[ i ] = MUX_L_TXE ;	/* always enable RX and TX sections in this rev */
		mux_rx_status[ i ] = MUX_L_RXE ;
		}

	// init the secret input polling unit (initially unit[MUX_MAX]) that exists at the
	// end of regular units 

	unitp = MUX_POLL_UNIT ;				/* set up separate input polling unit */
	unitp->action = mux_isvc ;			/* only used for SVC handling */
	unitp->dptr   = devp ;
	if (! inited)
		{
		unitp->flags = MUX_IN_FLAGS ;
		unitp->time  = MUX_IN_TIME ;
		}

	inited = 1 ;					/* table has been set up */
	sim_cancel (unitp) ;				/* cancel any current input (just in case) */
	if (unitp->flags & UNIT_ATT)			/* if unit is attached... */
		{					/* start input polling "real soon"  */
		sim_activate (unitp,1) ;		/* (wait 1 instruction for init'ing other parts */
		}					/*  of SimH including TXMR code) */
	return ( 0 ) ;					
	}


    /*--------------------------------------------------------------*/
    /*                            mux_clear                        */
    /*--------------------------------------------------------------*/

static t_stat mux_clear( t_bool flag )
	{
	int	line ;

	/* clear all input and output character register data,
	** set in and out registers to enabled,
	** cancel all possible output events
	*/
	for ( line = 0 ; line < mux_lines ; ++line )
		{
//###		mux_ldsc[line].xmte = 0 ;
//		mux_ldsc[line].rcve = 0 ;
//		if ( ! mux_ldsc[line].conn )
//			{
//			mux_ldsc[line].xmte = 1 ;	/* set xmt enb */
//			mux_ldsc[line].rcve = 1 ;	/* clr rcv enb */
//###			}
		mux_tx_status[line] = MUX_L_TXE ;	/* always enable RX and TX sections in this rev */
		mux_rx_status[line] = MUX_L_RXE ;
		sim_cancel( &mux_unit[line] ) ;
		}
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			     mux_reset				*/
	/*--------------------------------------------------------------*/

static t_stat mux_reset (DEVICE * devp)
	{
	UNIT *	unitp	= devp->units ;
	DIB  *	dibp	= devp->ctxt ;

	mux_init (devp) ;
	DEV_CLR_BUSY( dibp->mask ) ;
	DEV_CLR_DONE( dibp->mask ) ;
	DEV_UPDATE_INTR ;
	if ( devp->flags & DEV_DIS )
		{
		// we are disable - do we need to do anything else?
		}
	else
		{
		mux_clear (TRUE) ;			/* clear all lines */
		}
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    mux_pchar				*/
	/*--------------------------------------------------------------*/

static int32 mux_pchar (int32 line, int32 kar)
	{
	UNIT *	unitp ;

	//### do line sanity check here
	unitp = &mux_unit[line] ;
	if ( MUX_TX_BIT_SET( line, MUX_L_TXBZ ) )
		{
		// character still waiting to be sent! (who did this?)
		kar = kar ;	//### debug me
		}
	if ( MUX_TX_BIT_SET( line, MUX_L_TXDN ) )
		{
		// character sent but not cleared (processed) yet!
		kar = kar ;	//### debug me
		}
	MUX_TX_SET_BIT( line, MUX_L_TXBZ ) ;
	MUX_TX_CLR_BIT( line, MUX_L_TXDN ) ;
	MUX_TX_SET_BUSY( line )	;
	MUX_TX_CLR_DONE( line )	;

	kar = kar & 0377 ;
	if ( TRC_MUX_OUT )
		{ mux_char_trace (line,kar) ; }
	MUX_TX_CHAR( line, kar ) ;
	char_out_xlate(unitp,kar) ;
	// character(s) should be in ring buffer at this point
	// or else nothing in the buffer but let the event
	// handler sort things out...
	if (TX_OUT_DELAY == 0)				/* a bit of optimization? */
		{ return ( (*unitp->action)(unitp) ) ; }
	return ( sim_activate(unitp, TX_OUT_DELAY) ) ;
	}


	/*--------------------------------------------------------------*/
	/*			     mux_osvc				*/
	/*--------------------------------------------------------------*/

static t_stat mux_osvc (UNIT * unitp)
	{
	int32		ln ;
	TMLN *		lp ;
	int32		c ;
	int32		r ; 

	/* output character interrupt */

	ln = unitp - mux_unit ;				/* calculate line # */
	lp = &mux_ldsc[ln] ;				/* calculate line descriptor table pointer */
	if (lp->conn)
	    if (lp->xmte)
		{
		// line connected and transmitter is enabled...
		c = char_ring_getc(unitp) ;		// get [next] output character
		if (c >= 0)
			{
			/* another character to transmit... */
			/* (loopback code could be inserted here) */
			r = tmxr_putc_ln( lp, c ) ;
			if (r != SCPE_OK)
				{
				// not attached?  not present? hung-up?
				// put (push) character into ring buffer and
				// re-poll some time later...
				char_ring_pushc (unitp,c) ;
				return ( sim_activate( unitp, tmxr_poll ) ) ;
				}
			tmxr_poll_tx( &mux_desc) ;
			++(unitp->pos) ;
			}
		if (char_ring_cnt(unitp) > 0)		// output ring buffer empty?
			{
			/* at least one more character to send to output device; */
			/* do not clear the busy and set the done flags yet */
			sim_activate (unitp, TX_OUT_DELAY) ;
			return ( SCPE_OK ) ;
			}
		// finished with output - clear our busy flag, set our done flag
		MUX_TX_CLR_BIT( ln, MUX_L_TXBZ ) ;
		MUX_TX_SET_BIT( ln, MUX_L_TXDN ) ;
		MUX_TX_CLR_BUSY( ln ) ;
		MUX_TX_SET_DONE( ln ) ;
		mux_set_int (unitp) ;
		return ( SCPE_OK ) ;
		}
	// output sent to un-connected line or
	// connected line with transmitter disabled -
	// ring buffer should have character(s) so wait until line
	// is connected and ready, then resume output request
	sim_activate (unitp, tmxr_poll) ;
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			     mux_isvc				*/
	/*--------------------------------------------------------------*/

static t_stat mux_isvc (UNIT * unitp)
	{
	int32		ln ;
	int32		t ;
	UNIT *		iunitp ;
	int32		intrp ;

	/* unit input polling event handler */

	++mux_polls ;					// keep some stat's
	if ((unitp->flags & UNIT_ATT) == 0)
		{ //return( SCPE_OK ) ; 
		}
	ln = tmxr_poll_conn( &mux_desc ) ;
	if (ln >= 0)
		{
		// somebody wants to connect
		mux_ldsc[ln].rcve = 1 ;			// enable receiver
		// check modem other status changes
		// something already sent to him?
		if ( MUX_TX_BIT_SET(ln, MUX_L_TXBZ) )
			{
			// send waiting character
			}
		}
	tmxr_poll_rx (&mux_desc) ;			// check all mux lines for input
	intrp = 0 ;					// assume no input
	unitp = &mux_unit[ 0 ] ;
	for ( ln = 0 ; ln < mux_lines /* MUX_MAX */ ; ++ln, ++unitp )
		{
		if (mux_ldsc[ln].conn)
			{
			/* indicate unit is attached */
			/* (could be optimized) */
			mux_ln_att (unitp, mux_ldsc[ln].ipad) ;
			iunitp = MUX_IN_UNIT( ln ) ;
			iunitp->flags = unitp->flags ;

			/* (following code is similar to 'nova_char.c' 'char_in_svc_ex()' routine) */
			/* (refactor and combine in future rev) */

			if ( (t=char_ring_getc(iunitp)) < 0 )
				{
				// nothing in waiting in ring buffer,
				// check for input from multiplexor line
				if ( (t=tmxr_getc_ln(&mux_ldsc[ln])) )
					{
					t = (t & 0377) | SCPE_KFLAG ;
					}
				/*		0		no key ready
				** SCPE_KFLAG + character	key ready,
				**				SCPE_BREAK may also be set
				*/
				if (t == 0)
					{
					t = -1 ;		/* no char or error */
					}
				else if ( t & SCPE_BREAK )	/* BREAK code? */
					{
					t = 0 ;			/* (what should we really do here?) */
					}

				/* t = input char or -1 at this point */
				if ( t >= 0 )
					{
					t = char_in_xlate (iunitp, t) ;
					}
				if ( t >= 0 )
					{
					t = char_ring_getc (iunitp) ;	// and get results
					}
				}

			// if t < 0 then no character waiting yet but not EOF, so read another time
			//		(maybe something in ring buffer or something should be ignored)
			// if t >= 0 then we have valid character of some type

			if ( t >= 0 )
				{
				// character ready for us
				if ( MUX_RX_BIT_SET(ln,MUX_L_RXDN) )
					{
					// input overrun!
					}
				// add other checks here?
				++(iunitp->pos) ;
				MUX_RX_CLR_BIT( ln, MUX_L_RXBZ ) ;
				MUX_RX_SET_BIT( ln, MUX_L_RXDN ) ;
			//###	MUX_RX_CLR_BUSY( ln ) ;
				MUX_RX_SET_DONE( ln ) ;
				MUX_RX_SET_CHAR( ln, t ) ;
				if ( TRC_MUX_IN )
					{ mux_char_trace (ln,t) ; }
				intrp = 1 ;
				}
			}  // end of unit connected section
		else if (unitp->flags & UNIT_ATT)
			{
			// connection has dropped(!)
			// (modem support code could go here)
			mux_ln_att (unitp, NULL) ;
			}
		}
	if ( intrp )
		{ mux_set_int (unitp) ;	}		// at least one line needs attention!
	sim_activate( MUX_POLL_UNIT, RX_POLL_DELAY ) ;	// check up on us again
	return ( SCPE_OK ) ;
	}



	/*--------------------------------------------------------------*/
	/*			     mux_enbdis				*/
	/*--------------------------------------------------------------*/

static void mux_enbdis (UNIT * unitp, int32 dis)
	{
	int32	ln ;

	ln = unitp - mux_unit ;
	if (ln < mux_lines /* MUX_MAX */ )
		{
		mux_unit [ ln ].flags &= ~DEV_DIS ;
		mux_iunit[ ln ].flags &= ~DEV_DIS ;
		mux_unit [ ln ].flags |= dis ;
		mux_iunit[ ln ].flags |= dis ;
		}
	}


	/*----------------------------------------------*/
	/*	QTY and mux in/out table status flags	*/
	/*----------------------------------------------*/

#define QTY_S_RI        0x8000                          /*  Receiver Interrupt          */
#define QTY_S_TI        0x4000                          /*  Transmitter interrupt       */
#define QTY_S_LMASK     0x3F00                          /*  line mask                   */
#define QTY_S_DMASK     0x00FF                          /*  data mask (received char)   */

#define QTY_LINE_EXTRACT( x )       (((x) & QTY_S_LMASK) >> 8)


	/*--------------------------------------------------------------*/
	/*			     mux_update				*/
	/*--------------------------------------------------------------*/

static int32 mux_update (DIB * dibp, TMXR * tmxr_desc)
	{
	int32	line ;
	int32	status ;
	
	/*--------------------------------------------------------------*/
	/*  return global device status for current qty state.		*/
	/*								*/
	/*  Receiver interrupts have higher priority than transmitter	*/
	/*  according to DG but this routine could be modified to use   */
	/*  different priority criteria.  				*/
	/*								*/
	/*  Round-robin polling could also be used in some future	*/
	/*  release rather than starting with line 0 each time.		*/
	/*								*/
	/*  Return <QTY_S_RI + line # + character> of first waiting	*/
	/*  character, else return <QTY_S_TI + line #> of first		*/
	/*  finished line output, else return 0.			*/
	/*								*/
	/*  This routine does -not- clear input line BZ/DN flags.	*/
	/*								*/
	/*  Global device done and busy flags are updated.		*/
	/*--------------------------------------------------------------*/

	//### calculate controller transmitter BUSY state first
	//### (use bitmaps in future for better performance)

//###	for ( txbusy = line = 0 ; line < mux_lines ; ++line )
//###		{
//###		txbusy |= (MUX_TX_BIT_SET(line,MUX_L_TXBZ)) ;
//###		}
	for ( status = line = 0 ; line < mux_lines ; ++line )
	    if ( MUX_RX_BIT_SET(line,MUX_L_RXDN) )
		{
		status = MUX_RX_GET_CHAR(line) | QTY_S_RI ;
		status = status | (line << 8) ;
		break ;
		}
	if ( status == 0 )
	   for ( line = 0 ; line < mux_lines ; ++line )
	      if ( MUX_TX_BIT_SET(line,MUX_L_TXDN) )
		{
		status = QTY_S_TI ;
		status = status | (line << 8) ;
		break ;
		}

	/*  <we could check each line for TX busy to set DEV_SET_BUSY)?>  */
	
	DEV_CLR_BUSY( dibp->mask ) ; //### INT_QTY or INT_ALM ) ;
	DEV_CLR_DONE( dibp->mask ) ;
//###	if ( txbusy )
	if ( mux_tx_bz )
		{ DEV_SET_BUSY( dibp->mask ) ; }
	if ( status & (QTY_S_RI | QTY_S_TI) )
		{ DEV_SET_DONE( dibp->mask ) ; 	}
	DEV_UPDATE_INTR ;                                   /*  update final intr status  */
	return ( status ) ;
	}


/*----------------------------------------------------------------------*/
/*                      QTY [4060-compatible] multiplexor               */
/*----------------------------------------------------------------------*/

/*
	Emulate the DG 4060 "quad" (QTY) serial port multiplexor.  DG modem
	control is not supported in this revision due to its obtuse nature
	of using a separate [semi-secret] device MDM which is actually part
	of the DG 4026/4027 multiplexor hardware(!).
	(Full modem support is provided in the ALM driver.)

	Name:		QTY: Quad TeleType interface (4 lines/board)
	Model:		4060 - 4064
	device code:    030 [primary   device],
			070 [secondary device]
	interrupt mask: B14 [000002]
	mnemonic:	QTY

	I/O instructions
	
	DIA     read status, line and [possible] character
	DOA     transmit character to specified line
	DIB     <ignored>
	DOB     clear line transmitter
	DIC     <ignored>
	DOC     <ignored>


			Model 4060 "Quad" Multiplexor (QTY)
			===================================

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           : 
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| RI| TI|          line         |           character           |  DIA:  Read status and character
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 | 0 |          line         |           character           |  DOA:  Transmit character
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0 |  DIB:  <ignored>
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 | 0 |          line         | -   -   -   -   -   -   -   - |  DOB:  Clear QTY line
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0 |  DIC:  <ignored>
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   - |  DOC:  <ignored>
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15

		RI      - receiver interrupt
		TI      - transmitter interrupt
		line	- channel number, 0 - 63.
		character - 8-bit character (valid if receiver interrupt, undefined if transmitter)

   Notes:

      Maximum 64 lines supported.
      DONE set whenever any received character fully assembled and ready,
              or when any output character transmitted and line is ready
              to accept another output character.
      Device BUSY set whenever output character is being sent on any line.
      Note that early 4060 revisions did NOT have a device BUSY flag(!)
      IORST clears device DONE, no other user instruction does.
      IORST clears each line's individual RI (receiver interrupt and TI
		(transmitter interrupt) flags.

      Instructions:

      DIA     get multiplexor status word [format defined above]
      DOA     send character to QTY line  [format defined above]
      DIB     <ignored> [returns backplane bus noise]
      DOB     clear QTY line
      DIC     <ignored>
      DOC     <ignored>
      STRT    <ignored>
      CLR     clears device DONE, then checks for any line RI and TI flags
      IOPLS   <ignored>
*/


/* QTY data structures
**
**	qty_dev		QTY device descriptor
**	qty_ctx		QTY "context" block (device information block)
**	mux_unit	QTY unit list
**	qty_reg		QTY register list
**	qty_mod		QTY modifier list
*/


DEV_DIB_DEF( qty_ctx, DEV_QTY, DG_MSK_BIT_QTY, INT_QTY, qty_instr )


REG qty_reg[] =  /*  ('alm_reg' should be similar to this except for device code related items)  */
	{
	DEV_DG_REG_DEF( qty_ctx, INT_V_QTY )

	{ DRDATA ( LINES  , mux_lines    , 32), PV_LEFT },
	{ DRDATA ( POLL_LN, mux_poll_line, 32), PV_LEFT },

	{ DRDATA ( RX_TIME, mux_rx_time  , 32), PV_LEFT },
	{ DRDATA ( TX_TIME, mux_tx_time  , 32), PV_LEFT },
	{ DRDATA ( XR_TIME, tmxr_poll    , 32), PV_LEFT },
	{ DRDATA ( TRACE  , mux_trace	 , 32), PV_LEFT },
	{ FLDATA ( MDMCTL , mux_mdm      ,  0), PV_LEFT },
	{ FLDATA ( AUTODS , mux_auto     ,  0), PV_LEFT },
	{ DRDATA ( POLLS  , mux_polls    , 32), PV_LEFT },

	{ HRDATA ( TX_BUSY, mux_tx_bz    , 32), PV_LEFT },
	{ HRDATA ( TX_DONE, mux_tx_dn    , 32), PV_LEFT },
	{ HRDATA ( RX_DONE, mux_rx_dn    , 32), PV_LEFT },
	{ NULL }
	} ;


MTAB qty_mod[] =
	{
	CHAR_MOD_BITS
	CHAR_MOD_D200
	CHAR_MOD_COMMON

//###	{ UNIT_SYNC  ,          0  , NULL    , "noSYNC" , NULL           , NULL, NULL, "disable synchronized output support" },
//###	{ UNIT_SYNC  , UNIT_SYNC   , "SYNC"  , "SYNC"   , NULL           , NULL, NULL, "enable  synchronized output support" },
//###	{ UNIT_LOOP  ,          0  , NULL    , "noLOOP" , NULL           , NULL, NULL, "disable loopback support" },
//###	{ UNIT_LOOP  , UNIT_LOOP   , "LOOP"  , "LOOP"   , NULL           , NULL, NULL, "enable  loopback support" },

#if	(SIM_MAJOR != 3)
	{ (MTAB_XTD | MTAB_VDV)           , 1       , NULL         , "DISCONNECT" , &tmxr_dscln, NULL            , (void *) &mux_desc, "disconnect ALM line" },
	{  UNIT_ATT                       , UNIT_ATT, "CONNECTIONS", "CONNECTIONS", NULL       , &tmxr_show_summ , (void *) &mux_desc, "display ALM line connection" },
//###??	{ (MTAB_XTD | MTAB_VDV | MTAB_NMO), 1       , "CONNECTIONS", "CONNECTIONS", NULL       , &tmxr_show_cstat, (void *) &mux_desc },
	{ (MTAB_XTD | MTAB_VDV | MTAB_NMO), 0       , "STATISTICS" , "STATISTICS" , NULL       , &tmxr_show_cstat, (void *) &mux_desc, "display ALM statistics" },
	{ (MTAB_XTD | MTAB_VDV)           , 0       , "LINES"      , "LINES"      , &mux_setnl , &tmxr_show_lines, (void *) &mux_desc, "display ALM line count" },
#endif
	CHAR_MOD_END
	} ;


DEVICE qty_dev =
	{
	"QTY",			/* device name */
	mux_unit,		/* device unit table pointer */
	qty_reg,		/* device registers */
	qty_mod,		/* device modifiers */
	MUX_MAX,		/* number of units (plus secret input polling unit) */
	10,			/* address radix */
	31,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	 8,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	mux_reset,		/* reset   routine */
	NULL,			/* boot    routine */
	qty_attach,		/* attach  routine */
	qty_detach,		/* detach  routine */
	&qty_ctx,		/* 'context' pointer */
	(DEV_DISABLE | DEV_DIS /* | DEV_DEBUG */ | DEV_MUX) /* flags */
	} ;


	/*--------------------------------------------------------------*/
	/*			     qty_attach				*/
	/*--------------------------------------------------------------*/

static t_stat	qty_attach (UNIT * unitp, CONST char * cptr)
	{
	return ( mux_attach(&qty_dev,unitp,cptr) ) ;
	}


	/*--------------------------------------------------------------*/
	/*			     qty_detach				*/
	/*--------------------------------------------------------------*/

static t_stat	qty_detach (UNIT * unitp)
	{
	return ( mux_detach(&qty_dev,unitp) ) ;
	}


		/*----------------------------------------------*/

	static int qty_dia (DEVICE * devp, int32 * AC)
		{
		int32		iodata ;
		int32		ln ;
		int32		c ;

		iodata = mux_update (&qty_ctx, &mux_desc) ;
		if ( iodata & QTY_S_RI )
			{
			//### refactor this, eh?
			/*  clear line's input buffer  */
			ln = QTY_LINE_EXTRACT(iodata) ;
			MUX_RX_CLR_BIT( ln, (MUX_L_RXBZ | MUX_L_RXDN) ) ;
			MUX_RX_CLR_DONE( ln ) ;
			c = MUX_RX_GET_CHAR( ln ) ;
			iodata = (iodata & 0xFF00) | (c & 0x00FF) ;
			mux_update (&qty_ctx, &mux_desc) ;
			}
		*AC = iodata ;
		return ( SCPE_OK ) ;
		}


	static int qty_doa (DEVICE * devp, int32 AC)
		{
		int32		line ;
		int32		r ;

		line = QTY_LINE_EXTRACT( AC ) ;
		if (line >= mux_lines)
			{ return (SCPE_IOERR) ; }
		r = mux_pchar( line, (AC & 0377) ) ; /* (QTY lines are always enabled) */
		return ( r  ) ;
		}


	static int qty_dob (DEVICE * devp, int32 AC)
		{
		MUX_TX_CLR_BIT( (QTY_LINE_EXTRACT(AC)), (MUX_L_TXBZ | MUX_L_TXDN) ) ;
		MUX_TX_CLR_BUSY( (QTY_LINE_EXTRACT(AC)) ) ;
		MUX_TX_CLR_DONE( (QTY_LINE_EXTRACT(AC)) ) ;
		mux_update (&qty_ctx, &mux_desc) ;
		return ( SCPE_OK ) ;
		}


	static int qty_clear (DEVICE * devp, int result)
		{
		mux_update (&qty_ctx, &mux_desc) ;
		return ( result ) ;
		}


	/*--------------------------------------------------------------*/
	/*			     qty_instr				*/
	/*--------------------------------------------------------------*/

static int32 qty_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	int	result ;

	result = SCPE_OK ;
	IO_TRACE_INST( TRC_MUX_INST, TRC_MUX_FP )
	switch ( code )
		{
	case ioNIO: 	/*  <nothing to do>  */			break ;
	case ioDIA:	result = qty_dia( devp, &AC ) ;		break ;
	case ioDOA:	result = qty_doa( devp,  AC ) ;		break ;
	case ioDIB:	AC     = 0 ;	/* <ignored by DG> */	break ;
	case ioDOB:	result = qty_dob( devp,  AC ) ;		break ;
	case ioDIC:	AC     = 0 ;	/* <ignored by DG> */	break ;
	case ioDOC:			/* <ignored by DG> */	break ;
	case ioSKP:	DEV_RETURN( SCPE_IOERR, AC ) /* (should never come here) */
		}
	IO_TRACE_RETURN_AC( TRC_MUX_INST, TRC_MUX_FP )
	switch ( pulse )
	    {
	case iopN:	/* <ignored by DG> */			break ;
	case iopS:	/* <ignored by DG> */			break ;
	case iopC:	result = qty_clear( devp, result ) ;	break ;
	case iopP:	/* <ignored by DG> */			break ;
	    }
	result = IO_RETURN (result, AC) ;
	IO_TRACE_RESULT( TRC_MUX_INST, TRC_MUX_FP, result )
	return ( result ) ;
	}

/*----------------------------------------------------------------------*/
/*                       ALM [4255-compatible] multiplexor              */
/*----------------------------------------------------------------------*/

/*	Name:		ALM: Asynchronous Line Multiplexor
	Model:		4255 - 4258
	device code:    034 [primary   device],
			074 [secondary device]
	interrupt mask: B14 [000002]
	mnemonic:	ALM
	
		I/O instructions
	
	DIA     read line and section requesting service
	DOA     select line and section (lines 0-255, 8-bits) + rcvr/xmit
	DIB     receive data
	DOB     00  transmit data
		01  transmit BREAK
		10  set modem control status
		11  <ignored>
	DIC     read receiver or modem status
	DOC     00  control line section and diag mode
		01  
		10  specify line characteristics
		11


		   Model 4255 Asynchronous Line Multiplexor (ALM)
		   ==============================================

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           : 
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0   0   0   0   0   0   0 |              line             |SEC|  DIA:  Read line and section
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| -   -   -   -   -   -   - |              line             |SEC|  DOA:  Set line and section
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0   0   0   0   0   0   0   0 |         character             |  DIB:  Read character
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 | 0 | -   -   -   -   -   - |         character             |  DOB:  00 - transmit character
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 | 1 | -   -   -   -   -   - | 0   0   0   0   0   0   0   0 |        01 - transmit BREAK
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 1 | 0 | -   -   -   -   -   -   -   -   -   -   -   - |RTS|DTR|        10 - Set modem control and status
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0   0   0   0   0   0   0 | D | 0   0   0   0 |FRM|PAR|OVR| 0 |  DIC:  0B15 - receiver section
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0   0   0   0   0   0   0 | D | 0   0   0 |CD |CTS|DSR|RI | 1 |        1B15 - modem section
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 | 0 | -   -   -   -   - | DIAG  | -   -   -   -   -   - |ON |  DOC:  Control line section
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 1 | 0 | -   -   -   -   - | CLOCK | STOP  | LEVEL |PARITY |LUP|        Specify line characteristics
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15

		SEC	- 0 = receiver section, 1 = transmitter section
		RI      - receiver    interrupt
		TI      - transmitter interrupt
		line	- channel number, 0 - 63.
		character - character (valid if receiver interrupt, undefined if transmitter)

		D	- diagnostic mode
		FRM	- framing error
		PAR	- parity  error
		OVR	- overrun error
		CLOCK	- clock rate (00 - 11)
		STOP	- stop bits
		LEVEL	- code level
		PARITY	- parity 
		LUP	- loopback mode


	STRT	set BUSY to 1,
		place all lines in offliine mode
		set all line DONE flags to 0
		initialize board logic
		set BUSY to 0

	CLR	set current line DONE to 0,
		place all lines to online mode

	IOPLS	step internal clock state if in diagnostic and off-line modes


	Undocumented DG "features":

		Lines scanned from low to high line number;
		if line is "serviced", scanner freezes;
		scanner resets to lowest line number when service is complete

		Modem control signal state change can signal interrupt
		explicit line section and line number selection with DOA
		implicit line section and line number selection with DIA
	
		Service priorities:	receiver (highest)
					transmitter
					modem (lowest)

		If any receiver interrupts, scanner goes into receive-only scan
		mode and scans all lines and services all receiver interrupts
		before scanning for transmitter and modem eents.

	We support 64 lines maximum in this release although some ALM's could
	theoretically support up to 256 lines.  (MUX_MAX [or MUX_MAX] should reflect this.)
*/

#define ALM_LINE_EXTRACT( x )	(((x) >> 1) & 0377)
#define ALM_SECT_EXTRACT( x )	((x) & 0x0001)


int	alm_section	= 0 ;				/*  current line "section"		*/
							/*  (0 = RX, 1 = TX)			*/
int	alm_line	= MUX_MAX + MUX_MAX ;		/*  current line [0-MUX_MAX]		*/
							/*  (init to invalid line # in case ALM	*/
							/*   is diddled before being init'ed)	*/

/* ALM data structures
**
**	alm_dev 	ALM device descriptor
**	alm_ctx		ALM "context" block (device information block)
**	mux_unit	ALM unit list
**	alm_reg		ALM register list
**	qty_mod		ALM modifier list
*/


DEV_DIB_DEF( alm_ctx, DEV_ALM, DG_MSK_BIT_ALM, INT_ALM, alm_instr )


REG alm_reg[] =  /*  ('qty_reg' should be similar to this except for device code related items)  */
	{
	DEV_DG_REG_DEF( alm_ctx, INT_V_ALM )

	{ DRDATA ( LINES  , mux_lines    , 32), PV_LEFT },
	{ DRDATA ( POLL_LN, mux_poll_line, 32), PV_LEFT },

	{ DRDATA ( RX_TIME, mux_rx_time  , 32), PV_LEFT },
	{ DRDATA ( TX_TIME, mux_tx_time  , 32), PV_LEFT },
	{ DRDATA ( XR_TIME, tmxr_poll    , 32), PV_LEFT },
	{ DRDATA ( TRACE  , mux_trace	 , 32), PV_LEFT },
	{ FLDATA ( MDMCTL , mux_mdm      ,  0), PV_LEFT },
	{ FLDATA ( AUTODS , mux_auto     ,  0), PV_LEFT },
	{ DRDATA ( POLLS  , mux_polls    , 32), PV_LEFT },

	{ HRDATA ( TX_BUSY, mux_tx_bz    , 32), PV_LEFT },
	{ HRDATA ( TX_DONE, mux_tx_dn    , 32), PV_LEFT },
	{ HRDATA ( RX_DONE, mux_rx_dn    , 32), PV_LEFT },

	{ DRDATA ( LINE   , alm_line     , 32), PV_LEFT },
	{ DRDATA ( SECTION, alm_section  , 32), PV_LEFT },
	{ NULL }
	} ;


DEVICE alm_dev =
	{
	"ALM",			/* device name */
	mux_unit,		/* device unit table pointer */
	alm_reg,		/* device registers (uses INT_ALM) */
	qty_mod,		/* device modifiers */
	MUX_MAX,		/* number of units */
	10,			/* address radix */
	31,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	 8,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	mux_reset,		/* reset   routine */
	NULL,			/* boot    routine */
	alm_attach,		/* attach  routine */
	alm_detach,		/* detach  routine */
	&alm_ctx,		/* 'context' pointer */
	(DEV_DISABLE | DEV_DIS /* | DEV_DEBUG */ | DEV_MUX) /* flags */
	} ;



	/*--------------------------------------------------------------*/
	/*			   alm_attach				*/
	/*--------------------------------------------------------------*/

static t_stat	alm_attach (UNIT * unitp, CONST char * cptr)
	{
	return ( mux_attach(&alm_dev,unitp,cptr) ) ;
	}


	/*--------------------------------------------------------------*/
	/*			   alm_detach				*/
	/*--------------------------------------------------------------*/

static t_stat	alm_detach (UNIT * unitp)
	{
	return ( mux_detach(&alm_dev,unitp) ) ;
	}


		/*----------------------------------------------*/
		/*		     alm_dia			*/
		/*----------------------------------------------*/

	static int alm_dia (DEVICE * devp, int32 * AC)
		{
		int		statum ;

		/*  read line and section requesting service  */
		/* (optimize this - coordinate with mux_svc level code) */
		statum = mux_update (&alm_ctx, &mux_desc) ;
		alm_line = QTY_LINE_EXTRACT(statum) ;
		/*  (mask with 'alm_line_mask' in case ALM mask is different than QTY */
		alm_section = (statum & QTY_S_RI)
				? 0			/* receiver */
				: (statum & QTY_S_TI)
					? 1		/* transmitter */
					: 0 ;		/* huh? */
							/* (no modem or other support in this rev) */
		*AC = (alm_line << 1) | alm_section ;
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		     alm_doa			*/
		/*----------------------------------------------*/

	static int alm_doa (DEVICE * devp, int32 AC)
		{
		alm_section = ALM_SECT_EXTRACT( AC ) ;
		alm_line    = ALM_LINE_EXTRACT( AC ) ;
		return ( SCPE_OK  ) ;
		}


		/*----------------------------------------------*/
		/*		     alm_dib			*/
		/*----------------------------------------------*/

	static int alm_dib (DEVICE * devp, int32 * AC)
		{
		*AC = 0 ;
		if ( alm_line < mux_lines )
			{
			int	datum ;

			datum = MUX_RX_GET_CHAR( alm_line ) ;
			MUX_RX_CLR_BIT( alm_line, MUX_L_RXDN ) ;
			MUX_RX_CLR_DONE( alm_line ) ;

		//###	c = datum & 0377 ;
		//###	*AC = (datum & 0xFF00) | (c & 0x00FF) ;
			*AC = (datum & 0x00FF) ;
		//###	trace here?
			}
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		     alm_dob			*/
		/*----------------------------------------------*/

	static int alm_dob (DEVICE * devp, int32 AC)
		{
		TMLN *	tmlnp ;

		if ( alm_line < mux_lines )
			{
			switch ( (AC >> 14) & 03 )
			    {
			case 0:	/*  transmit data  */
				if ( alm_line < mux_lines )
			//###	    if ( MUX_LINE_BIT_SET(alm_line,MUX_L_TXE) )
					{
					mux_pchar( alm_line, (AC & 0377) ) ;
					}
				break ;
		
			case 1:	/*  transmit break  */
				if ( alm_line < mux_lines )
			//$##	    if ( MUX_LINE_BIT_SET(alm_line,MUX_L_TXE) )
					{
					tmlnp = &mux_ldsc[ alm_line ] ;
					/*
					//### a = mux_txmr_putc( alm_line, tmlnp, kar ) ;
					//### if ( a != SCPE_OK)
					//###	{
					//###	}
					//###
					*/
					mux_update (&alm_ctx, &mux_desc) ;
					}
				break ;
		
			case 2:	/*  set modem control status  */
				break ;
		
			case 3:	/*  unused  */
				break ;
			    }
			}
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		     alm_dic			*/
		/*----------------------------------------------*/

	static int alm_dic (DEVICE * devp, int32 * AC)
		{
		int32	datum ;

		datum = *AC ;
		if ( alm_line < mux_lines )
			{
			if ( alm_section )
				{
				/*  get modem section status  */
				if ( mux_ldsc[ alm_line ].xmte )
					{
		//##			datum = 0035 ;	/*  set CD, CTS, DSR, MDM flags  */
					datum = 0 ;	/*  set CD, CTS, DSR, MDM flags  */
					}
				}
			else
				{
				/*  get receiver section status  */
				datum = 0 ;		/*  receiver error status - no errors by default  */
				}
			}
		*AC = datum ;
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		     alm_doc			*/
		/*----------------------------------------------*/

	static int alm_doc (DEVICE * devp, int32 AC)
		{
		switch ( (AC >> 14) & 03 )
		    {
		case 0:	/*  control line section  */
			/* control current line section according to bit 15 */
			if ( alm_line < mux_lines /* MUX_MAX */ )
				{
				int32	bit ;

				/* (diagnostic bit is ignored) */

				bit = (alm_section)
					? MUX_L_TXE
					: MUX_L_RXE ;
			//###	CLR_BITS( mux_status[alm_line], bit ) ;
			//###	if (AC & 001)
			//###		{
			//###		SET_BITS( mux_status[alm_line], bit ) ;
			//###		}
				}
			break ;

		case 1:	/*  unused  */
			break ;
	
		case 2:	/*  set line characteristics  */
			break ;
	
		case 3:	/*  unused  */
			break ;
		    }
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*		     alm_start			*/
		/*----------------------------------------------*/

	static int alm_start (DEVICE * devp, int result)
		{
		/* STRT pulse is same as IORST in this twisted, undocumented DG world.
		**
		** reset board and "start scanner"
		** set device busy
		** set all lines on board offline
		** clear each line's done
		** clear internal system
		** clear device busy
		*/
		mux_reset( devp ) ;
		return ( result ) ;
		}


		/*----------------------------------------------*/
		/*		     alm_clear			*/
		/*----------------------------------------------*/

	static int alm_clear (DEVICE * devp, int result)
		{
		/* clear current section DONE flag and set board online */
		MUX_TX_CLR_BIT( alm_line, ((alm_section) ? MUX_L_TXDN : MUX_L_RXDN) ) ;
		if (alm_section)
			{ MUX_TX_CLR_DONE( alm_line ) ; }
		else
			{ MUX_RX_CLR_DONE( alm_line ) ; }
		mux_update (&alm_ctx, &mux_desc) ;
		return ( result ) ;
		}


		/*----------------------------------------------*/
		/*		     alm_iopls			*/
		/*----------------------------------------------*/

	static int alm_iopls (DEVICE * devp, int result)
		{
		// if diag mode then pulse internal on-board clock
		return ( result ) ;		/* <ignored by DG> */
		}


	/*--------------------------------------------------------------*/
	/*			     alm_instr				*/
	/*--------------------------------------------------------------*/

static int32 alm_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	int	result ;

	result = SCPE_OK ;
	IO_TRACE_INST( TRC_MUX_INST, TRC_MUX_FP )
	switch ( code )
		{
	case ioNIO:	/*  <nothing to do>  */			break ;
	case ioDIA:	result = alm_dia( devp, &AC ) ;		break ;
	case ioDOA:	result = alm_doa( devp,  AC ) ;		break ;
	case ioDIB:	result = alm_dib( devp, &AC ) ;		break ;
	case ioDOB:	result = alm_dob( devp,  AC ) ;		break ;
	case ioDIC:	result = alm_dic( devp, &AC ) ;		break ;
	case ioDOC:	result = alm_doc( devp,  AC ) ;		break ;
	case ioSKP:	DEV_RETURN( SCPE_IOERR, AC ) /* (should never come here) */
		}
	IO_TRACE_RETURN_AC( TRC_MUX_INST, TRC_MUX_FP )
	switch ( pulse )
	    {
	case iopN:	/* <nothing to do> */			break ;
	case iopS:	result = alm_start( devp, result ) ;	break ;
	case iopC:	result = alm_clear( devp, result ) ;	break ;
	case iopP:	result = alm_iopls( devp, result ) ;	break ;
	    }
	result = IO_RETURN (result, AC) ;
	IO_TRACE_RESULT( TRC_MUX_INST, TRC_MUX_FP, result )
	return ( result ) ;
	}

	/*--------------------------------------------------------------*/
	/*			     mux_attach				*/
	/*--------------------------------------------------------------*/

static t_stat mux_attach (DEVICE * devp, UNIT * unitp, CONST char * cptr)
	{
	t_stat  r ;

	/* attach MUX "master" unit
	**
	**  To do:
	**
	**  switches:	A       auto-disconnect (not yet supported)
	**		L	loopback        (not yet supported)
	** 		M       modem control   (not yet supported)
	*/
	if (unitp != &mux_unit[0])			/* only allow device or unit 0 reference */
		{ return ( SCPE_NXUN ) ; }
	unitp = MUX_POLL_UNIT ;				/* (switch to our dedicated input polling unit) */
	if (unitp->flags & UNIT_ATT)			/* already attached? */
		{ return ( SCPE_ALATT ) ; }
	if (unitp->filename != NULL)			/* already attached? */
		{ return ( SCPE_ALATT ) ; }

	// check if opposite ALM/QTY already enabled
	r = tmxr_attach( &mux_desc, unitp, cptr ) ;	/* attach to special input polling unit */
	if ( r != SCPE_OK )
		{
		return ( r ) ;				/* error! */
		}
//###	if ( sim_switches & SWMASK('L') )		/* loopback control? */
//		{
//		}
//	[else] if ( sim_switches & SWMASK('M') )	/* modem control? */
//		{
//		mux_mdm = 1;
//		sim_printf( "Modem control activated\n" ) ;
//		if ( sim_switches & SWMASK ('A') )	/* autoDisconnect? */
//			{
//			mux_auto = 1 ;
//			sim_printf( "Auto disconnect activated\n" ) ;
//			}
//###		}
	mux_mdm = mux_auto = 0;				/* modem ctl off */
	mux_polls = 0 ;
	mux_init (devp) ;				/* switch mux units to this device */
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			     mux_detach				*/
	/*--------------------------------------------------------------*/

static t_stat mux_detach (DEVICE * devp, UNIT * unitp)
	{
	t_stat  r ;
	int	a ;

	// detach MUX "master" unit

	if (unitp != &mux_unit[0])			/* only allow device or unit 0 reference */
		{ return ( SCPE_NXUN ) ; }
	unitp = MUX_POLL_UNIT ;				/* (switch to our dedicated input polling unit) */
	if ((unitp->flags & UNIT_ATT) == 0)		/* attached? */
		{ return ( SCPE_UNATT ) ; }		/* (nope!) */

	r = tmxr_detach (&mux_desc,unitp) ;;
	sim_cancel (unitp) ;
	for ( a = 0 ; a < /* MUX_MAX */ mux_desc.lines ; ++a )
		{
		mux_ldsc[a].rcve = 0 ;			/* no more receiving on line */
		mux_ln_att (&mux_unit[a], NULL) ;	/* 'unattach' this mux line unit */
		}
	/* (clean up modem and auto-disconnect when supported) */
	return ( r ) ;
	}


	/*--------------------------------------------------------------*/
	/*			     mux_setnl				*/
	/*--------------------------------------------------------------*/

static t_stat mux_setnl (UNIT * unitp, int32 val, CONST char * cptr, void * desc)
	{
	int32   	newln, i, t ;
	t_stat 		r ;
	int32		oldln ;

	if (unitp != &mux_unit[0])			/* only allow device or unit 0 reference */
		{ return ( SCPE_NXUN ) ; }
	if ( cptr == NULL )				/* any argument given? */
		{ return ( SCPE_ARG ) ; }

	newln = (int32) get_uint( cptr, 10, MUX_MAX, &r ) ;
	if (r != SCPE_OK)				/* what crap did he type? */
		{ return ( r ) ; }
	if (newln == mux_desc.lines)			/* same count as current count? */
		{ return ( SCPE_ARG ) ; }
	if ( (newln == 0) || (newln > MUX_MAX) )	/* invalid line count? */
		{ return ( SCPE_ARG ) ; }

	oldln = mux_lines ;
	if ( newln < mux_desc.lines )
		{
		char	s[200] ;

		for ( i = newln, t = 0 ; i < mux_desc.lines ; ++i )
		    if ( mux_ldsc[i].conn != 0 )
			{
			++t ;		/* count # users (assume less than 4 billion) */
			}
		sprintf( s, "This will disconnect %d %s - proceed [N]?", t, ((t == 1) ? "user" : "users") ) ;
		if ( t && (! get_yn(s, FALSE)) )
			{
			return ( SCPE_OK ) ;
			}
		for ( i = newln ; i < mux_desc.lines ; ++i )
			{
			if ( mux_ldsc[i].conn )
				{                                       /* reset line */
				tmxr_msg( mux_ldsc[i].conn, "\r\nOperator disconnected line\r\n" ) ;
				tmxr_reset_ln( &mux_ldsc[i] ) ;
				}
#if	(SIM_MAJOR == 3)
			tmxr_reset_ln( &mux_ldsc[i] ) ;
#else
			tmxr_detach_ln( &mux_ldsc[i] ) ;	/* completely reset line */
#endif
//### bad!		mux_clear( TRUE ) ;			/* reset mux */
			mux_ln_att (&mux_unit[i], NULL) ;	/* 'unattach' the line also */
			}
		}
	mux_desc.lines	= newln ;
	mux_lines	= newln ;
	qty_dev.numunits= newln ;
	alm_dev.numunits= newln ;

	/*  Huh, I don't understand this yet...
	**  mux_lines = ((qty_dev.flags & DEV_DIS)? 0 : (mux_desc.lines / MUX_MAX)) ;
	*/
	return ( SCPE_OK ) ;
	}


#ifdef	_DOCUMENTATION_

---------------------------------------------------
Future QTY/ALM/DRT Support?

I)  Use current ALM/QTY driver
II) Add individual line support option

Two main implementation methods
  1) common UNIT polling code controls all lines
  2) separate polling code for each line


Possible modes:
	one svc for all lines and I/O
	per-line I/O model, input
	per-line I/O model, output
	async event per line, I/O
		better per-line control
		higher overhead
attach/detach <input line> also attaches/detaches <output line>
how to enable/disable entire device
per-line handling or shared line handling [polling] option?
output speed [baud rate] matching option? (clock based)
TELNET or serial port [or <something else>] line attach options?
note difference between attached TELNET line and DG ALM/ULM line enabled
currently non-reentrant code

HP3000 ATC.C controller might be good for ideas
SDS 940 sds_mux.c also might be good to review



muxi_units[MUX_MAX]	= { 0 } ;
muxi_busy ;	/* 0 - 31 or 0 - 63 (if 64-bit int used) */
muxi_done ;	/* 0 - 31 or 0 - 63 (if 64-bit int used) */

muxo_units[MUX_MAX]	= { 0 } ;
muxo_busy ;	/* 0 - 31 or 0 - 63 (if 64-bit int used) */
muxo_done ;	/* 0 - 31 or 0 - 63 (if 64-bit int used) */

mux_desc		= 0 ;	/* shared in/out TELNET descriptor */
mux_ldesc[MUX_MAX]	= { 0 } ;

SimH 3.x TTI1/TTO1 code



	/* Unit service */

t_stat tti1_svc (UNIT *uptr)
	{
	int32 temp, newln;

	if (tt1_ldsc.conn)
		{                                    /* connected? */
		tmxr_poll_rx (&tt_desc);                            /* poll for input */
		if ((temp = tmxr_getc_ln (&tt1_ldsc)))
			{            /* get char */ 
			uptr->buf = temp & 0177;
			if ((uptr->flags & UNIT_DASHER) &&
			(uptr->buf == '\r'))
			uptr->buf = '\n';                           /* Dasher: cr->nl */
			dev_busy = dev_busy & ~INT_TTI1;                /* clear busy */
			dev_done = dev_done | INT_TTI1;                 /* set done */
			int_req = (int_req & ~INT_DEV) | (dev_done & ~dev_disable);
			}
		sim_activate (uptr, uptr->wait);                    /* continue poll */
		}
	if (uptr->flags & UNIT_ATT)
		{					/* attached? */
		newln = tmxr_poll_conn (&tt_desc); 	/* poll connect */
		if (newln >= 0)
			{                                   /* got one? */
			sim_activate (&tti1_unit, tti1_unit.wait);
			tt1_ldsc.rcve = 1;                              /* rcv enabled */
			}
		sim_activate (uptr, tmxr_poll);                     /* sched poll */
		}
	return SCPE_OK;
	}


	/* reset */

t_stat tti1_reset (DEVICE *dptr)
	{
	ttx1_enbdis (dptr->flags & DEV_DIS);                    /* sync devices */
	tti1_unit.buf = 0;                                      /* <not DG compatible>  */
	dev_busy = dev_busy & ~INT_TTI1;                        /* clear busy */
	dev_done = dev_done & ~INT_TTI1;                        /* clear done, int */
	int_req = int_req & ~INT_TTI1;
	if (tt1_ldsc.conn)
		{                                    /* if conn, */
		sim_activate (&tti1_unit, tti1_unit.wait);          /* activate, */
		tt1_ldsc.rcve = 1;                                  /* enable */
		}
	else if (tti1_unit.flags & UNIT_ATT)                    /* if attached, */
		{
		sim_activate (&tti1_unit, tmxr_poll);               /* activate */
		}
	else
		{
		sim_cancel (&tti1_unit);                           /* else stop */
		}
	return SCPE_OK;
	}


	/* Attach routine */

t_stat tti1_attach (UNIT *uptr, char *cptr)
	{
	t_stat r;

	r = tmxr_attach (&tt_desc, uptr, cptr);                 /* attach */
	if (r != SCPE_OK)                                       /* error */
		return r;
	sim_activate (uptr, tmxr_poll);                         /* start poll */
	return SCPE_OK;
	}


	/* Detach routine */

t_stat tti1_detach (UNIT *uptr)
	{
	t_stat r;

	r = tmxr_detach (&tt_desc, uptr);                       /* detach */
	tt1_ldsc.rcve = 0;                                      /* disable rcv */
	sim_cancel (uptr);                                      /* stop poll */
	return r;
	}



	/* Terminal output: IOT routine */

int32 tto1 (int32 pulse, int32 code, int32 AC)
	{
	if (code == ioDOA)
		tto1_unit.buf = AC & 0377;
	switch (pulse)
		{                                        /* decode IR<8:9> */
	    case iopS:                                          /* start */
		dev_busy = dev_busy | INT_TTO1;                 /* set busy */
		dev_done = dev_done & ~INT_TTO1;                /* clear done, int */
		int_req = int_req & ~INT_TTO1;
		sim_activate (&tto1_unit, tto1_unit.wait);      /* activate unit */
		break;

	    case iopC:                                          /* clear */
		dev_busy = dev_busy & ~INT_TTO1;                /* clear busy */
		dev_done = dev_done & ~INT_TTO1;                /* clear done, int */
		int_req = int_req & ~INT_TTO1;
		sim_cancel (&tto1_unit);                        /* deactivate unit */
		break;
		}                                               /* end switch */
	return 0;
	}


	/* Unit service */

t_stat tto1_svc (UNIT *uptr)
	{
	int32 c;
	
	dev_busy = dev_busy & ~INT_TTO1;                        /* clear busy */
	dev_done = dev_done |  INT_TTO1;                         /* set done */
	int_req = (int_req & ~INT_DEV) | (dev_done & ~dev_disable);
	c = tto1_unit.buf & 0177;
	if ((tto1_unit.flags & UNIT_DASHER) && (c == 031))
		c = '\b';
	if (tt1_ldsc.conn)
		{                                    /* connected? */
		if (tt1_ldsc.xmte)
			{                                /* tx enabled? */
			tmxr_putc_ln (&tt1_ldsc, c);                    /* output char */
			tmxr_poll_tx (&tt_desc);                        /* poll xmt */
			}
		else
			{
			tmxr_poll_tx (&tt_desc);                        /* poll xmt */
			sim_activate (&tto1_unit, tmxr_poll);           /* wait */
			}
		}
	return SCPE_OK;
	}


	/* Reset routine */

t_stat tto1_reset (DEVICE *dptr)
	{
	ttx1_enbdis (dptr->flags & DEV_DIS);                    /* sync devices */
	tto1_unit.buf = 0;                                      /* <not DG compatible>  */
	dev_busy = dev_busy & ~INT_TTO1;                        /* clear busy */
	dev_done = dev_done & ~INT_TTO1;                        /* clear done, int */
	int_req = int_req & ~INT_TTO1;
	sim_cancel (&tto1_unit);                                /* deactivate unit */
	return SCPE_OK;
	}

#endif	// _DOCUMENTATION_


/************************************************************************/
/*                           end of NOVA_QTY.C                          */
/************************************************************************/
