/************************************************************************/
/*                                                                      */
/*			       M V _ D R T . C				*/
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 1985-2024, Wild Hare Computer Systems, Inc.            */
/*                          Bruce K. Ray                                */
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

#define	_MV_DRT_C_


#include "nova_defs.h"

#include "nova_cpu.h"
#include "nova_char.h"
#include "nova_d200.h"
#include "nova_io.h"
#include "mv_drt.h"

#include "sim_sock.h"
#include "sim_tmxr.h"


#define	DRT_MAX		4		/* maximum # mux lines */
					/* AARDVARK      2 lines */
					/* OPUS/BULLDOG  4 lines */

/* <move IO_RETURN to nova_io.h file?> */

#define IO_RETURN( status, data )   (int32)(((status) << IOT_V_REASON) | ((data) & 0x0FFFF) )



#define	TRC_MUX_INST	(mux_trace & (1 << 0))
#define	TRC_MUX_OUT	(mux_trace & (1 << 1))
#define	TRC_MUX_IN	(mux_trace & (1 << 1))
#define	TRC_MUX_FP	stderr

static	uint32	mux_trace	= 0 ;

static	UNIT	drt_unit[DRT_MAX + 1] = { { NULL } } ;	/* mux units + 1 for secret input polling unit */
static	UNIT	rt_iunit[DRT_MAX    ] = { { NULL } } ;	/* mux input shadow units (for D200 and ring buffer data) */


/* DRT data structures
**
**	drt_dev		DRT device descriptor
**	drt_ctx		DRT device information (context) block 
**	drt_unit	DRT unit descriptor
**	drt_mod		DRT modifier list
**	drt_reg		DRT register list
*/


DEV_DIB_DEF( drt_ctx, DEV_DRT, DG_MSK_BIT_DRT, INT_DRT, NULL /* drt_instr */)


REG drt_reg[] = 
	{
	DEV_DG_REG_DEF( drt_ctx, INT_V_DRT )

#ifdef	_NOT_US_
	{ DRDATAD( BUFF0, drt_unit[0].buf , "input buffer" , PV_LEF) },
	{ DRDATAD( BUFF1, drt_unit[1].buf , "input buffer" , PV_LEF) },
	{ DRDATAD( BUFF2, drt_unit[2].buf , "input buffer" , PV_LEF) },
	{ DRDATAD( BUFF3, drt_unit[3].buf , "input buffer" , PV_LEF) },

	{ DRDATAD( CALLS     , calls        , 32, "total requests" ), PV_LEFT },
	{ DRDATAD( COMMAND   , SCP_command  , 32, "command"        ), PV_LEFT },
	{ DRDATAD( DELAY     , SCP_delay    , 16, "delay"          ), PV_LEFT },
	{ DRDATAD( DIAGMODE  , diagMode     ,  1, "diagnostic mode"), PV_LEFT },
	{ DRDATAD( REPORTING , SCP_reporting,  1, "reporting"      ), PV_LEFT },
	{ DRDATAD( STATUS    , SCP_status   , 32, "status"         ), PV_LEFT },
	{ DRDATAD( SCPTOCPU  , SCPtoCPU     , 32, "SCP to CPU"     ), PV_LEFT },
	{ DRDATAD( CPUTOSCP  , CPUtoSCP     , 32, "CPU to SCP"     ), PV_LEFT },
	{ DRDATAD( BOOTHOUR  , bootHour     , 32, "hour"           ), PV_LEFT },
	{ DRDATAD( BOOTMINUTE, bootMinute   , 32, "minute"         ), PV_LEFT },
	{ DRDATAD( BOOTSECOND, bootSecond   , 32, "second"         ), PV_LEFT },
	{ DRDATAD( BOOTMONTH , bootMonth    , 32, "month"          ), PV_LEFT },
	{ DRDATAD( BOOTDAY   , bootDay      , 32, "day"            ), PV_LEFT },
	{ DRDATAD( BOOTYEAR  , bootYear     , 32, "year"           ), PV_LEFT },
	{ DRDATAD( TIMEZONE  , timeZone     , 32, "time zone"      ), PV_LEFT },

//	{ DRDATAD( ERRORBRK  , drt_dev.error_break,  1 , "break on error" ), PV_LEFT },
//	{ ORDATAD( devFlags  , drt_dev.flags      , 32 , "flags" ), PV_LEFT },
//	{ DRDATAD( RESULT    , drt_dev.result     , 32 , "default return result" ), PV_LEFT },

	{ DRDATAD( TRACE     , trace       , 32, "trace options"   ), PV_LEFT },
#endif	// _NOT_US_

	{ NULL }
	} ;


MTAB drt_mod[] =
	{
#ifdef	_NOT_US_
/*				       Print       Match
**	  Mask Value   Match Value    String      String  Validation   Display  Descriptor Help String
**	  ----------   -----------   --------   ---------  ----------- -------  ---------- ------------
*/	{ UNIT_TIME  , UNIT_TIME   , "time"  ,    "time", NULL       , NULL   , NULL     , "       use system time and zone" },
	{ UNIT_TIME  , 0           , NULL    , "notimep", NULL       , NULL   , NULL     , "do not use system time and zone [DEFAULT]" },
#endif	// _NOT_US_

	{ 0 }
	} ;


DEVICE drt_dev =
	{
	"DRT",			/* device name */
	drt_unit,		/* device unit table pointer */
	drt_reg,		/* device registers */
	drt_mod,		/* device modifiers */
	1,			/* number of units */
	0,			/* address radix */
	0,			/* address width */
	0,			/* address increment */
	0,			/* data radix */
	0,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	NULL,			/* reset   routine */
	NULL,			/* boot    routine */
	NULL,			/* attach  routine */
	NULL,			/* detach  routine */
	&drt_ctx,		/* 'context' pointer */
	(DEV_DISABLE | DEV_DIS /* | DEV_DEBUG */ | 0 /* DEV_MUX */) /* flags */
	} ;

		/*----------------------------------------------*/




		/*----------------------------------------------*/
		/*		    duart_update		*/
		/*----------------------------------------------*/

		static int duart_update( DEVICE * devp, int flags )
			{
#ifdef	_NOT_YET_
			Duart_def *	infop ;
			int		result ;

			infop = DEV_INFO( devp ) ;
			infop->dStatus |= flags ;
			result = infop->dStatus & infop->dIntMask ;
			if (result & DUART_INT_EVENTS)
				{ DEV_SET_DONE( devp ) }
			else
				{ DEV_CLEAR_DONE( devp ) }
			DEV_UPDATE_INTR
			return ( infop->dStatus ) ;
#endif	// _NOT_YET_
			return ( SCPE_OK ) ;
			}	/*  end of 'duart_update'  */



/*
**	mux_update (&qty_ctx, &mux_desc) ;
**	MUX_RX_CLR_BIT( ln, (MUX_L_RXBZ | MUX_L_RXDN) ) ;
**	MUX_RX_CLR_DONE( ln ) ;
**	c = MUX_RX_GET_CHAR( ln ) ;
**	mux_lines
**	r = mux_pchar( line, (AC & 0377) ) ; /- (QTY lines are always enabled) -/
**
*/
		/*----------------------------------------------*/
		/*	  	      drt_clear			*/
		/*----------------------------------------------*/

	static int drt_clear (DEVICE * devp, int result)
		{
#ifdef	_NOT_YET_
		mux_update (&qty_ctx, &mux_desc) ;
#endif	// _NOT_YET_
		return ( result ) ;
		}




		/*----------------------------------------------*/
		/*	  	      drt_dia			*/
		/*----------------------------------------------*/

	static int drt_dia (DEVICE * devp, int32 * AC)
		{
#ifdef	_NOT_YET_
		int32		iodata ;
		int32		ln ;
		int32		c ;

		iodata = mux_update (&qty_ctx, &mux_desc) ;
		if (iodata & QTY_S_RI)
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
#endif	// _NOT_YET_
		return ( SCPE_OK ) ;
		}


		/*----------------------------------------------*/
		/*	  	      drt_doa			*/
		/*----------------------------------------------*/

	static int drt_doa (DEVICE * devp, int32 AC)
		{
#ifdef	_NOT_YET_
		int32		line ;
		int32		r ;

		line = QTY_LINE_EXTRACT( AC ) ;
		if (line >= mux_lines)
			{ return (SCPE_IOERR) ; }
		r = mux_pchar( line, (AC & 0377) ) ; /* (QTY lines are always enabled) */
		return ( r  ) ;
#endif	// _NOT_YET_
		}


		/*----------------------------------------------*/
		/*	  	      drt_dob			*/
		/*----------------------------------------------*/

	static int drt_dob (DEVICE * devp, int32 AC)
		{
#ifdef	_NOT_YET_
		MUX_TX_CLR_BIT( (QTY_LINE_EXTRACT(AC)), (MUX_L_TXBZ | MUX_L_TXDN) ) ;
		MUX_TX_CLR_BUSY( (QTY_LINE_EXTRACT(AC)) ) ;
		MUX_TX_CLR_DONE( (QTY_LINE_EXTRACT(AC)) ) ;
		mux_update (&qty_ctx, &mux_desc) ;
#endif	// _NOT_YET_
		return ( SCPE_OK ) ;
		}


/*
**  proposed device [perhaps unit?] options:
**
**	trace
**	default result
**
**	A, B, C register values? (i.e. last DOA, last DOB, last DOC?)
**
**  proposed common defines:
**
**	initial result		result = IO_RESULT( devp ) ;
**	return value		result = IO_RETURN (result, AC) ;
**
**	IO_TRACE_INST()		trace
**	IO_TRACE_RETURN_AC()
**	IO_TRACE_RESULT()
**
**	IO_TRACE_OPT_INST	(1u << 0)	instructions
**	IO_TRACE_OPT_RETURN_AC	(1u << 1)	returned in AC (maybe SKP{B|D}{Z|N} results?)
**	IO_TRACE_OPT_RESULT	(1u << 2)	maybe add: if (result != SCPE_OK) result = device_default_result ;
**							instead of IO_RESULT() for initial result
*/

	/*--------------------------------------------------------------*/
	/*			     drt_instr				*/
	/*--------------------------------------------------------------*/

static int32 drt_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	uint32	result ;

	/*--------------------------------------------------------------*/
	/*  Execute I/O instruction for specified DUART device.		*/
	/*								*/
	/*  Notes	a single unit is used for each DUART device	*/
	/*								*/
	/*  WARNING:	We ignore the 'P' (IOPLS) pulse for DOB/DOC	*/
	/*		instructions when performing functions.		*/
	/*		This is supposedly for Alpha interface		*/
	/*		"attention" purposes.				*/
	/*--------------------------------------------------------------*/

	result = SCPE_OK ;	/* ### make device-specific: devResult*/
	IO_TRACE_INST( TRC_MUX_INST, TRC_MUX_FP )
	switch ( code )
		{
	case ioNIO: 	/*  <nothing to do>  */			break ;
	case ioDIA:	result = drt_dia( devp, &AC ) ;		break ;
	case ioDOA:	result = drt_doa( devp,  AC ) ;		break ;
	case ioDIB:	AC     = (S_word) IObus ;		break ;
	case ioDOB:	result = drt_dob( devp,  AC ) ;		break ;
	case ioDIC:	AC     = (S_word) IObus ;		break ;
	case ioDOC:	/* <ignored by DG> */			break ;
	case ioSKP:	DEV_RETURN( SCPE_IOERR, AC ) /* (should never come here!) */
		}
	IO_TRACE_RETURN_AC( TRC_MUX_INST, TRC_MUX_FP )
	switch ( pulse )
	    {
	case iopN:	/* <ignored by DG> */			break ;
	case iopS:	/* <ignored by DG> */			break ;
	case iopC:	result = drt_clear( devp, result ) ;	break ;
	case iopP:	/* <ignored by DG> */			break ;
	    }
	result = IO_RETURN (result, AC) ;
	IO_TRACE_RESULT( TRC_MUX_INST, TRC_MUX_FP, result )
	return ( result ) ;
	}


#ifdef	_NOT_YET_


#include "renovate.h"

#include "cpu.h"
#include "dssemble.h"
#include "duart.h"
#include "event.h"

#include "xio.h"


/*
	MV/4000	Aardvark	DUART		low-level, Signetics 2681 chip




			DUART PIO Instruction Summary
			=============================

	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
            :           :           :           :           :           :
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |HSB| 0   0 |R/W|    register   | -   -   -   -   -   -   -   - |   DOB:  read specified register's value
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | - | 0   0 |R/W|    register   |             value             |   DOC:  write register and value
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |               |    register   |             value             |   DIA:  read interrupt register
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |BSY| ?   ? |R/W|    register   |             value             |   DIB:  Read DUART register value (from previous DOB)
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |                             BUSY                              |   DIC:  get interface status
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
            :           :           :           :           :           :
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


	HSB	0 = ??? "handshake" bit
.		1 = are you ready?
	BSY	0 = not busy
		1 =     busy
	R/W	0 = SCN2681 write register (register select)
		1 = SCN2681 read  register
	BUSY	   0 = not busy
		<> 0 =     busy

	register SCN2681 register number


	S	<ignored>
	C	clear [Host] interrupt
	P	ignored by this code (only used on Alpha-controlled I/O boards)

DUART
	- Two serial ports per IC: A and B
	- A has hardware "modem control"
	- programmed using "registers"
	- TX and Rx enables
	- TX and RX interrupt enables

	===============================================


    ISR (Interrupt Status Register) and IMR (Interrupt Mask Register)

	  0   1   2   3   4   5   6   7
                :           :           :
        +---+---+---+---+---+---+---+---+
        |CHG|DBB|RXB|TXB|CTR|DBA|RXA|TXA|
        +---+---+---+---+---+---+---+---+

	CHG	input port change
	DBB	Delta BREAK B
	RXB	Rx Ready (or FFULL) B
	TXB	Tx Ready B
	CTR	Counter Ready
	DBA	Delta BREAK A
	RXA	Rx Ready (or FFULL) A
	TXA	Tx Ready A

    CRA (Control Register A) and CRB (Control Register B)

	  0   1   2   3   4   5   6   7
                :           :           :
        +---+---+---+---+---+---+---+---+
        | 0 |  command  |TxD|TxE|RxD|RxE|
        +---+---+---+---+---+---+---+---+

	TxD		Tx Disable
	TxE		Tx Enable
	RxD		Rx Disable
	RxE		Rx Enable
	commmand	000	no command
			001	Reset MR pointer
			010	Reset receiver
			011	Reset transmitter
			100	Reset error status
			101	Reset Channel A break change interrupt
			110	Start Break
			111	Stop  Break



	ECL-BUS DUART (SCN2681) Information
	-----------------------------------


SCN2681 Register Address

		Read			Write
		------			------
	 0	Mode register A		Mode register A
	 1	Status register A	Clock select register A
	 2	BRG test		Command register A
	 3	Rx holding register A	Tx holding register A
	 4	Input port change A	Auxilliary control
	 5	Interrrupt Status	Interrupt Mask
	 6	Counter/timer, high	C/T preset value, high
	 7	Counter/timer, low	C/T preset value, low
	 8	Mode register B	mode register B
	 9	Status register B	Clock select register B
	10	1X/16X test		Command register B
	11	Rx holding register B	Tx holding register B
	12	<reserved>		<reserved>
	13	Input Ports IP0-IP6	Output port configuration register	
	14	Start counter command	Set   output port bits command
	15	Stop  counter command	Reset output port bits


Mode Register A

	0x80	Rx RTS control
	0x40	Rx Int select
	0x20	Error mode
	0x10	Parity mode
	0x08	"
	0x04	Parity type
	0x02	bits per character
	0x01	"

Mode Register B

	0x80	Channel mode
	0x40	"
	0x20	Tx RTS control
	0x10	Tx CTS enable
	0x08	Stop bit length
	0x04	"
	0x02	"
	0x01	"

Status Register A

	0x80	BREAK received
	0x40	framing error
	0x20	parity error
	0x10	overrun error
	0x08	Tx EMT
	0x04	Tx RDY
	0x02	FFULL
	0x01	Rx RDY

Status Register B

	0x80	BREAK received
	0x40	framing error
	0x20	parity error
	0x10	overrun error
	0x08	Tx EMT
	0x04	Tx RDY
	0x02	FFULL
	0x01	Rx RDY

Command Register A

	0x80	<undefined>
	0x40	"Miscellaneous commands"
	0x20	"
	0x10	"
	0x08	Disable Tx
	0x04	Enable  Tx
	0x02	Disable Rx
	0x01	Enable  Rx

Command Register B

	0x80	<not used - should be 0>
	0x40	"see text"
	0x20	"
	0x10	"
	0x08	Disable Tx
	0x04	Enable  Tx
	0x02	Disable Rx
	0x01	Enable  Rx

Interrupt Status Register

	0x80	input port change
	0x40	Delta BREAK B
	0x20	Rx RDY / FFULL B
	0x10	Tx RDY B
	0x08	Counter ready
	0x04	Delta Break A
	0x02	Rx RDY / FFULL A
	0x01	Tx RDY A



	Command Register A/B Command Bits

	000	no command
	001	set   Channel x MR pointer (set Channel x MR pointer to point to MR1)
	010	reset Channel x receiver
	011	reset Channel x transmitter
	100	reset Channel x error status
	101	reset Channel x break change interrupt
	110	start Channel x break
	111	stop  Channel x break


2007-Dec-10, bkr
 */

#define	DUART_DEBUG(x)		(DEV_DEBUG(devp) & (1<<(x)))
#define	DUART_DEBUG_FP		stderr

#define	DEB_PRINTF		if ( DUART_DEBUG(1) ) printf


#define	DUART_UNITP( devp, line)	((devp)->units + line)


#define	DUART_ENABLE		(infop->dEnable)
#define	DUART_STATUS		(infop->dStatus)
#define	DUART_INT_MASK		(infop->dIntMask)
#define	DUART_DIA_VALUE		(infop->dDIAvalue)
#define	DUART_DIB_VALUE		(infop->dDIBvalue)
#define	DUART_DOB_VALUE		(infop->dDOBvalue)
#define	DUART_DOC_VALUE		(infop->dDOCvalue)

#define	DUART_A_MODE_REG_NUM	(infop->dAmodeRegNum)
#define	DUART_A_XMIT_DATA	(infop->dAxmitData)
#define	DUART_A_RECV_DATA	(infop->dArecvData)

#define	DUART_B_MODE_REG_NUM	(infop->dBmodeRegNum)
#define	DUART_B_XMIT_DATA	(infop->dBxmitData)
#define	DUART_B_RECV_DATA	(infop->dBrecvData)

#define	DUART_DELAY		(infop->dDelay)


	/*  ISR status and IMR mask bits  */

#define	D_S_A_XMIT_READY	0001
#define	D_S_A_RECV_READY	0002
#define	D_S_A_DELTA_BRK		0004	/* (unused) */
#define	D_S_A_CNTR_READY	0010	/* (unused) */
#define	D_S_B_XMIT_READY	0020
#define	D_S_B_RECV_READY	0040
#define	D_S_B_DELTA_BRK		0100	/* (unused) */
#define	D_S_CHANGE		0200	/* (only channel A) */


#define	DUART_INT_EVENTS	(D_S_CHANGE | D_S_A_XMIT_READY | D_S_A_RECV_READY | D_S_B_XMIT_READY | D_S_B_RECV_READY)

	/*  CRA/CRB  */

#define	D_C_TX_DISABLE		010
#define	D_C_TX_ENABLE		004
#define	D_C_RX_DISABLE		002
#define	D_C_RX_ENABLE		001


		/*----------------------------------------------*/
		/*		     Duart_def			*/
		/*----------------------------------------------*/

typedef struct duart_def
	{
	int	dDIAvalue ;		/*  [last] DIA value		*/
	int	dDIBvalue ;		/*  [last] DIB value		*/
	int	dDOBvalue ;		/*  [last] DOB value		*/
	int	dDOCvalue ;		/*  [last] DOC value		*/
	int	dEnable	;		/*  DUART enable state		*/
	int	dStatus	;		/*  DUART status		*/
					/*  should match interrupt mask	*/
	int	dIntMask ;		/*  DUART interrupt mask	*/

	int	dAmodeRegNum ;		/*  A mode register number	*/
	int	dAxmitData ;		/*  A transmit data		*/
	int	dArecvData ;		/*  A receive  data		*/

	int	dBmodeRegNum ;		/*  B mode register number	*/
	int	dBxmitData ;		/*  B transmit data		*/
	int	dBrecvData ;		/*  B receive  data		*/

	int	dDelay ;		/*  input polling delay (sync)	*/


	int	dLineCnt ;		/*  max lines we can support	*/
					/*  (maybe use Dev_def value?)	*/
	int	dLineMax ;		/*  max lines we allow		*/
	int	dCmd ;			/*  last command (DOA)		*/
	int	dSendData ;		/*  last send data (DOB)	*/
	int	dIntSrc ;		/*  last 'Read Interrupt Source'*/
	int	dRtrvData ;		/*  last retrieve data (DIB)	*/
	}    Duart_def ;


	/*--------------------------------------------------------------*/
	/*			local prototypes			*/
	/*--------------------------------------------------------------*/

static	int	duart_attach	( Dev_unit * unitp, char * fname	) ;
static	int	duart_detach	( Dev_unit * unitp			) ;
static	int	duart_event	( Dev_def * devp, Dev_unit * unitp	) ;
static	int	duart_reset	( Dev_def * devp			) ;
static	int	duart_init	( Dev_def * devp			) ;
static	int	duart_term	( Dev_def * devp			) ;
static	L_word	duart_instruction( Dev_def * devp, S_word instr, S_word ac ) ;



	/*--------------------------------------------------------------*/
	/*			     duart_info				*/
	/*--------------------------------------------------------------*/

static Duart_def duart_info = { 0, 0 } ;


	/*--------------------------------------------------------------*/
	/*			     duart_unit				*/
	/*--------------------------------------------------------------*/

static Dev_unit duart_unit[ 2 ] =
	{
	{	DEV_UNIT( duart_dev, duart_event, 0 )	},
	{	DEV_UNIT( duart_dev, duart_event, 0 )	},
	} ;

static	int	new_status	= 0 ;		// debug status interrupt

	/*--------------------------------------------------------------*/
	/*			     duart_regs				*/
	/*--------------------------------------------------------------*/

static Reg_def	duart_regs[] =
	REG_BEGIN

	REG_LWORD(	gblBusy,	dev_busy,	 2,	0	)
	REG_LWORD(	gblDone,	dev_done,	 2,	0	)
	REG_LWORD(	gblInt,		dev_intr,	 2,	0	)
	REG_LWORD(	gblMask,	dev_mask,	 2,	0	)

	REG_H_LWORD(	devBit,		duart_dev.intbit			)
	REG_LWORD(	devBusy,	dev_busy,	2,	-1 /*init sets*/)
	REG_O_INT(	devCode,	duart_dev.code			)
	REG_D_INT(	devDebug,	duart_dev.debug			)
	REG_LWORD(	devDone,	dev_done,	2,	-1 /*init sets*/)
	REG_BOOLEAN(	devErrBrk,	duart_dev.error_break		)
	REG_LWORD(	devIntr,	dev_intr,	2,	-1 /*init sets*/)
	REG_O_INT(	devMask,	duart_dev.mask			)
	REG_D_INT(	devResult,	duart_dev.result			)
	REG_D_INT(	devUnits,	duart_dev.unit_count		)

	REG_O_INT(	lastDIA		, duart_info.dDIAvalue		)
	REG_O_INT(	lastDIB		, duart_info.dDIBvalue		)
	REG_O_INT(	lastDOB		, duart_info.dDOBvalue		)
	REG_O_INT(	lastDOC		, duart_info.dDOCvalue		)

	REG_O_INT(	enable		, duart_info.dEnable		)
	REG_O_INT(	status		, duart_info.dStatus		)
	REG_O_INT(	intMask		, duart_info.dIntMask		)

	REG_D_INT(	A.modeRegNum	, duart_info.dAmodeRegNum	)
	REG_O_INT(	A.xmitData	, duart_info.dAxmitData		)
	REG_O_INT(	A.recvData	, duart_info.dArecvData		)

	REG_D_INT(	B.modeRegNum	, duart_info.dBmodeRegNum	)
	REG_O_INT(	B.xmitData	, duart_info.dBxmitData		)
	REG_O_INT(	B.recvData	, duart_info.dBrecvData		)

	REG_D_INT(	delay		, duart_info.dDelay		)

	REG_O_INT(	newStatus	, new_status			)

	REG_END


	/*==============================================================*/
	/*			     duart_dev				*/
	/*==============================================================*/

PUBLIC Dev_def duart_dev =
	{
	"DUART",		/*  device file name		*/
	   034,			/*  device code			*/
        000002,			/*  hardware interrupt mask B14	*/
	-1L,			/*  internal busy/done/intr bit	*/
	&duart_unit[0],		/*  pointer to unit table	*/
	2,			/*  how many unit tables max?	*/
	0,			/*  device flags		*/
	&duart_regs[0],		/*  register info pointer	*/
	duart_init,		/*  device init routine		*/
	duart_term,		/*  device term routine		*/
	duart_reset,		/*  device reset routine	*/
	duart_attach,		/*  attach file to device	*/
	duart_detach,		/*  detach file from device	*/
	NULL,			/*  boot-from-device routine	*/
	duart_instruction,	/*  instruction handler routine	*/
	0,			/*  async flag			*/
	NULL,			/*  async event routine		*/
	RET_OK,			/*  default result code		*/
	0,			/*  default debug status	*/
	0,			/*  default break-on-error flag	*/
	&duart_info,		/*  controller-specific info	*/
	NULL,			/*  log subsystem info pointer	*/
	NULL			/*  multi-task/thread info ptr	*/
	} ;



		/*----------------------------------------------*/
		/*		    duart_update		*/
		/*----------------------------------------------*/

	static int duart_update( Dev_def * devp, int flags )
		{
		Duart_def *	infop ;
		int		result ;

		infop = DEV_INFO( devp ) ;
		infop->dStatus |= flags ;
		result = infop->dStatus & infop->dIntMask ;
		if ( result & DUART_INT_EVENTS )
			{
			DEV_SET_DONE( devp )
			}
		else
			{
			DEV_CLEAR_DONE( devp )
			}
		DEV_UPDATE_INTR
		return ( infop->dStatus ) ;
		}	/*  end of 'duart_update'  */



	/*--------------------------------------------------------------*/
	/*			    duart_attach			*/
	/*--------------------------------------------------------------*/

static int duart_attach( Dev_unit * unitp, char * fname )
	{
	Dev_def *	devp	= unitp->owner ;
	Duart_def *	infop	= DEV_INFO( devp ) ;
	int		a ;

	/*
	if ( unit # > supported units )
		error
	if ( already attached )
		error
	*/

	a = io_attach( unitp, fname ) ;
	if ( a == 0 )
		{
		// (which UART side: A or B?)
		a = unitp - unitp->owner->units ;
		if ( a & 1 )
			{
			DUART_A_MODE_REG_NUM =  0 ;
			DUART_A_XMIT_DATA    = -1 ;
			DUART_A_RECV_DATA    = -1 ;
			}
		else
			{
			DUART_A_MODE_REG_NUM =  0 ;
			DUART_A_XMIT_DATA    = -1 ;
			DUART_A_RECV_DATA    = -1 ;
			}
		// if we are polling input...
		if ( DUART_DELAY != 0 )
		    if ( IS_EVENT_INACTIVE(devp->units) )
			{
			EVENT_ACTIVATE( devp->units, DUART_DELAY )
			}
		}
	return ( RET_OK ) ;
	}	/*  end of 'duart_attach'  */


	/*--------------------------------------------------------------*/
	/*			    duart_detach			*/
	/*--------------------------------------------------------------*/

static int duart_detach( Dev_unit * unitp )
	{
	/*
	if ( unit # > supported units )
		error
	if ( not attached )
		error
	*/
	return ( io_detach(unitp) ) ;
	}	/*  end of 'duart_detach'  */



		/*----------------------------------------------*/
		/*		      duart_send		*/
		/*----------------------------------------------*/

	static int duart_send( Dev_def * devp, int unitNum, int datum )
		{
		Dev_unit *	unitp ;

		unitp = devp->units + (unitNum & 0x0001) ;	/*  only 2 units: 0 and 1  */
// DEB_PRINTF( "%c", datum ) ;
		if ( unitp->fp )
			{
			if ( putc(datum,unitp->fp) < 0 )
				{
				return ( -1 ) ;
				}
			++unitp->fpos ;
			}
		return ( 0 ) ;
		}	/*  end of 'duart_send'  */



#ifdef	_SOME_DAY_SOON_

	static int duart_read( Dev_def * devp, Dev_unit * unitp, int unitNum )
		{
		int	result ;
		int	a ;
		char	kar ;

		result	= 0 ;
		kar	= 0 ;
		if ( devp )
		   if ( unitp )
		      if ( unitp->fp )
			{
			// ++active ;
			//$$$
			// if ( receiver active )
			//    if ( input buffer empty )
			//
			a = -1 ;
			if ( ((unitNum == 0) ? DUART_A_RECV_DATA : DUART_B_RECV_DATA) == -1 )
				{
				a = fread(&kar, 1, 1, unitp->fp) ;
				}
			// -1 = error of some type (not yet connected?)
			//  0 = no character waiting
			//  1 = character received
			if ( a == 1 )
				{
				/* (7-bit vs. 8-bit mask?) */
				if ( unitNum == 0 )
					{
					DUART_A_RECV_DATA = kar ;
					duart_update( devp, D_S_A_RECV_READY ) ;
					}
				else
					{
					DUART_B_RECV_DATA = kar ;
					duart_update( devp, D_S_B_RECV_READY ) ;
					}
				}
			}
		return ( result )
		}

#endif	// _SOME_DAY_SOON_


static int	inport_int = 0 ;	// (Q & D modem/inport change interrupt)


	/*--------------------------------------------------------------*/
	/*			    duart_event				*/
	/*--------------------------------------------------------------*/

static int duart_event( Dev_def * devp, Dev_unit * unitp )
	{
	int		ioResult ;
	Duart_def *	infop ;
	int		a ;
	int		c ;
	int		active ;
	char		kar ;

	ioResult= DEV_RESULT( devp ) ;
	infop	= DEV_INFO( devp ) ;

// This is not really an I/O instruction, so do not return an I/O instruction
// status code when doing polling or async operations rather than executing
// a DUART I/O instruction. (at least until we are debugged)

ioResult = 0 ;

	active = 0 ;
	kar    = 0 ;
	for ( c = 0 ; c < duart_dev.unit_count /* (could be max enabled unit) */ ; c += 2 )
		{
		/* test DUART 'A' side */
		// (put this in separate procedure?)
		if (unitp->fp)
			{
			++active ;
			//$$$
			// if ( receiver active )
			//    if ( input buffer empty )
			//
			a = 0 ;
			if (DUART_A_RECV_DATA == -1)
				{ a = fread(&kar, 1, 1, unitp->fp) ; }
			// -1 = error of some type (not yet connected?)
			//  0 = no character waiting
			//  1 = character received
			if (a == 1)
				{
				/* (7-bit vs. 8-bit mask?) */
				DUART_A_RECV_DATA = kar ;
				duart_update( devp, D_S_A_RECV_READY ) ;
				}
			}
		unitp = unitp + 1 ;

		/* test DUART 'B' side */

		if (unitp->fp)
			{
			//$$$
			++active ;
			// if ( receiver active )
			//    if ( input buffer empty )
			//
			a = 0 ;
			if (DUART_B_RECV_DATA == -1)
				{ a = fread(&kar, 1, 1, unitp->fp) ; }
			if (a == 1)
				{ DUART_B_RECV_DATA = kar ;
				duart_update( devp, D_S_B_RECV_READY ) ; }
			}
		unitp = unitp + 1 ;
		}

	if (new_status)
		{
		// (debug so we can emulate MODEM or other change interrupt
		//  using virtual console)

		duart_update( devp, new_status ) ;
		new_status = 0 ;
		}

	if (active != 0)
		{ EVENT_ACTIVATE( devp->units, DUART_DELAY ) }
	return ( ioResult ) ;
	}	/*  end of 'duart_event'  */


	/*--------------------------------------------------------------*/
	/*			      duart_reset			*/
	/*--------------------------------------------------------------*/

static int duart_reset( Dev_def * devp )
	{
	DEV_CLEAR_BUSY( devp )		/*  clear device busy/done flags  */
	DEV_CLEAR_DONE( devp )
	DEV_UPDATE_INTR

	/*  keep any active synchronous event queued  */

	return ( RET_OK ) ;
	}	/*  end of 'duart_reset'  */


	/*--------------------------------------------------------------*/
	/*			      duart_init			*/
	/*--------------------------------------------------------------*/

static int duart_init( Dev_def * devp )
	{
	Duart_def *	infop ;

	/*--------------------------------------------------------------*/
	/*  Initialize specified DUART device.				*/
	/*--------------------------------------------------------------*/

	/*  This check may not be needed in future revs in case we	*/
	/*  support from 1 to 8 devices controlled by command line	*/
	/*  option(s) along with current VC options			*/

	infop	= DEV_INFO( devp ) ;
	if ((devp->unit_count != 2))
		{ init_error( "%s unit count not 2", devp->name ) ; }
	if (devp->units == NULL)
		{ init_error( "%s has a NULL 'units' pointer", devp->name ) ; }
	duart_reset( devp ) ;

	DUART_ENABLE		=  D_S_A_XMIT_READY | D_S_B_XMIT_READY ;
	DUART_STATUS		=  D_S_A_XMIT_READY | D_S_B_XMIT_READY ; ;
	DUART_INT_MASK		=  0 ;
	DUART_DIA_VALUE		=  0 ;
	DUART_DIB_VALUE		=  0 ;
	DUART_DOB_VALUE		=  0 ;
	DUART_DOC_VALUE		=  0 ;

	DUART_A_MODE_REG_NUM	=  0 ;	/* init to 0 (MR1A) (1 = MR2A) */
	DUART_A_XMIT_DATA	= -1 ;
	DUART_A_RECV_DATA	= -1 ;

	DUART_B_MODE_REG_NUM	=  0 ;	/* init to 0 (MR1A) (1 = MR2A) */
	DUART_B_XMIT_DATA	= -1 ;
	DUART_B_RECV_DATA	= -1 ;

	return ( RET_OK ) ;
	}	/*  end of 'duart_init'  */


	/*--------------------------------------------------------------*/
	/*			      duart_term			*/
	/*--------------------------------------------------------------*/

static int duart_term( Dev_def * devp )
	{
	EVENT_CANCEL( devp->units )	/*  just in case  */
	duart_reset( devp ) ;
	io_close_file( devp ) ;
	return ( RET_OK ) ;
	}	/*  end of 'duart_term'  */


/*

pre-defined constants used by DG driver:

00000001004       TURN ON  CHANNEL A TRANSMITTER
00000005004       TURN ON  CHANNEL B TRANSMITTER
00000001010       TURN OFF CHANNEL A TRANSMITTER
00000005010       TURN OFF CHANNEL B TRANSMITTER
00000001001       TURN ON  CHANNEL A RECEIVER
00000005001       TURN ON  CHANNEL B RECEIVER
00000001002       TURN OFF CHANNEL A RECEIVER
00000005002       TURN OFF CHANNEL B RECEIVER
00000007003       OUTPUT PORT BITS (MODEM CONTROL) THAT MUST BE SET
00000007403       OUTPUT PORT BITS (MODEM CONTROL) THAT MUST BE RESET
00000001012       TURN OFF BOTH RECEIVER AND TRANSMITTER IN CHANNEL A
00000005012       TURN OFF BOTH RECEIVER AND TRANSMITTER IN CHANNEL B
00000001100       CLEAR A ERROR STATUS
00000005100       CLEAR B ERROR STATUS
00000005120       CLEAR B BREAK STATUS IN THE ISR
00000001120       CLEAR A BREAK STATUS IN THE ISR
00000007003       OUTPUT PORT BITS (MODEM CONTROL) THAT MUST BE SET
00000007403       OUTPUT PORT BITS (MODEM CONTROL) THAT MUST BE RESET
*/

static char * read_regs[16] =
	{
	"MR1A",
	"SRA ",
	"BRG ",
	"RHRA",
	"PCR ",
	"ISR ",
	"CTU ",
	"CTL ",
	"MR1B",
	"SRB ",
	"1X16",
	"RHRB",
	"resv",
	"IP06",
	"SCMD",
	"ECMD"
	} ;

static char * write_regs[16] =
	{
	"MR1A",
	"CSRA",
	"CRA ",
	"THRA",
	"ACR ",
	"IMR ",
	"CRUR",
	"CTLR",
	"MR1B",
	"CSRB",
	"CRB ",
	"THRB",
	"resv",
	"OPCR",
	"SOPB",
	"ROPB"
	} ;

typedef struct	{
		int	bMask ;
		char *	bOn ;
		char *	bOff ;
		}  Bit_codes ;

static Bit_codes	mr1_bits[] =
	{
	  {	000200	, "Rx RTS enable"	, "Rx RTS disable"	}
//$$$	, {	000100	, "rcvr INT on FIFO full", "rcvr INT on Ready"	}
//$$$	, {	000040	, "error mode is block"	, "error mode is character" }
	// parity, data word, address, bits/char  //
	, {	0	,  NULL			, NULL			}
	} ;

static Bit_codes	mr2_bits[] =
	{
	// can't do channel modes right now  //
	  {	000040	, "Tx RTS enable"	, "Tx RTS disable"	}
	, {	000020	, "Tx CTS enable"	, "Tx CTS disable"	}
	, {	0	,  NULL			, NULL			}
	} ;

static Bit_codes	CRA_bits[] =
	{
	  {	000010	, "Tx disable"		, NULL			}
	, {	000004	, "Tx enable"		, NULL			}
	, {	000002	, "Rx disable"		, NULL			}
	, {	000001	, "Rx enable"		, NULL			}
	, {	0	,  NULL			, NULL			}
	} ;


static Bit_codes	ISR_IMR_bits[] =
	{
	  {	000200	, "input port change"	, NULL			}
	, {	000100	, "BREAK B"		, NULL			}
	, {	000040	, "Rx RDY B"		, NULL			}
	, {	000020	, "Tx RDY B"		, NULL			}
	, {	000010	, "Counter RDY"		, NULL			}
	, {	000004	, "BREAK A"		, NULL			}
	, {	000002	, "Rx RDY A"		, NULL			}
	, {	000001	, "Tx RDY A"		, NULL			}
	, {	0	,  NULL			, NULL			}
	} ;


		/*------------------------------*/
		/*	      bit_text		*/
		/*------------------------------*/

	static char * bit_text( char * buffp, Bit_codes * bp, int value )
		{
		char *		p ;

		/*----------------------------------------------*/
		/*  Append text strings to buffer based upon	*/
		/*  value and bit-definition array.		*/
		/*						*/
		/*  Stuff ", " between multiple outputs.	*/
		/*----------------------------------------------*/

		if ((buffp) && (bp) && (value))
		      for ( ; (bp->bMask) ; ++bp )
			{
			p = (bp->bMask & value) ? bp->bOn : bp->bOff ;
			if (p)
				{
				if (*buffp)
					{ strcat( buffp, ", " ) ; }
				strcat( buffp, p ) ;
				}
			}
		return ( buffp ) ;
		}	/*  end of 'bit_text'  */



			/*------------------------------*/
			/*	      crx_bits		*/
			/*------------------------------*/

		static void crx_bits( Dev_def * devp, int a )
			{
			char		buff[300] ;
			char *		p ;

			if (! DUART_DEBUG(1))
				{ return ; }
			switch ( (a >> 4) & 0x0007 )
				{
			case 0:	p = "no-op" ;				break ;
			case 1:	p = "reset mode register pointer" ;	break ;
			case 2:	p = "reset receiver" ;			break ;
			case 3:	p = "reset transmitter" ;		break ;
			case 4:	p = "reset error status" ;		break ;
			case 5:	p = "reset BREAK change interrupt" ;	break ;
			case 6:	p = "start BREAK" ;			break ;
			case 7:	p = "stop BREAK" ;			break ;
				}
			DEB_PRINTF( " [cmd: %s", p ) ;
			buff[0] = (char) 0 ;
			bit_text( buff, CRA_bits, a ) ;
			DEB_PRINTF( "] %s ", buff ) ;
			}


			/*------------------------------*/
			/*	      isr_bits		*/
			/*------------------------------*/

		static void isr_bits( Dev_def * devp, int a )
			{
			char		buff[300] ;

			if (! DUART_DEBUG(1))
				{ return ; }
			DEB_PRINTF( " [" ) ;
			buff[0] = (char) 0 ;
			bit_text( buff, ISR_IMR_bits, a ) ;
			DEB_PRINTF( "%s] ", buff ) ;
			}


			/*------------------------------*/
			/*	      mrx_bits		*/
			/*------------------------------*/

		static void mrx_bits( Dev_def * devp, int a, int which )
			{
			char		buff[300] ;

			if (! DUART_DEBUG(1))
				{ return ; }
			buff[0] = (char) 0 ;
			bit_text( buff, (which) ? mr2_bits : mr1_bits, a ) ;
			DEB_PRINTF( "MR%d  %s ", which, buff ) ;
			}


		/*----------------------------------------------*/
		/*		      duart_dob			*/
		/*----------------------------------------------*/

	static int duart_dob( Dev_def * devp, S_word ac )
		{
		int		ioResult ;
		Duart_def *	infop ;
		char *		p ;

		DEB_PRINTF( "   DOB:  %06o %s reg %2d [%s]  %3o ",
			ac,
			(ac & 010000) ? "read " : "write",
			((ac >> 8) & 0x000F),
			(ac & 010000) ? read_regs[((ac >> 8) & 0x000F)] : write_regs[((ac >> 8) & 0x000F)],
			(ac & 0x00FF)
			) ;
		if ( ! (ac & 010000) )
			{
			DEB_PRINTF( " write bit not set!  " ) ;
			}

		ioResult= DEV_RESULT( devp ) ;
		infop	= DEV_INFO( devp ) ;

		p = "<unsupported>" ;
		switch ( (ac >> 8) & 0x000F )
			{
		case  0:
		case  1:
		case  2:
			break ;
		case  3: ac = (ac & 0xFF00) | (DUART_A_RECV_DATA & 0x00FF) ;
			DEV_CLEAR_BITS( DUART_STATUS, D_S_A_RECV_READY ) ;
			duart_update( devp, 0 ) ;
			DUART_A_RECV_DATA = -1 ;

			DEB_PRINTF( ((ac & 0x00FF) < 040)
					? "<%03o>"
					: "%c"
					, (ac & 0x00FF)
				 ) ;
			p = NULL ;
			break ;
		case  4:
		case  5:
		case  6:
		case  7:
		case  8:
		case  9:
		case 10:
			break ;
		case 11: ac = (ac & 0xFF00) | (DUART_B_RECV_DATA & 0x00FF) ;
			DEV_CLEAR_BITS( DUART_STATUS, D_S_B_RECV_READY ) ;
			duart_update( devp, 0 ) ;
			DUART_B_RECV_DATA = -1 ;

			if ((ac & 0x00FF) < 040)
				DEB_PRINTF( "<%03o>", (ac & 0x00FF) ) ;
			else
				DEB_PRINTF( "%c", (ac & 0x00FF) ) ;
			p = NULL ;
			break ;

		case 12:
		case 13:
		case 14:
		case 15:
		default:
			break ;
			}

		if (p)
			DEB_PRINTF( "%s", p ) ;
		DEB_PRINTF( "  \n" ) ;

		duart_update( devp, 0 ) ;

		DUART_DIB_VALUE = ac ;
		return ( ioResult ) ;
		}	/*  end of 'duart_dob'  */


		/*----------------------------------------------*/
		/*		      duart_doc			*/
		/*----------------------------------------------*/

	static int duart_doc( Dev_def * devp, S_word ac )
		{
		int		ioResult ;
		Duart_def *	infop ;
		char *		p ;

		ioResult= DEV_RESULT( devp ) ;
		infop	= DEV_INFO( devp ) ;

		DEB_PRINTF( "   DOC:  %06o %s reg %2d [%s]  %3o ",
			ac,
			(ac & 010000) ? "     " : "write",
			((ac >> 8) & 0x000F),
			write_regs[((ac >> 8) & 0x000F)],
			(ac & 0x00FF)
			) ;

		if ( (! (ac & 010000)) && (((ac >> 8) & 0x000F) == 3))
			{
			DEB_PRINTF( ( (ac & 0x00FF) < 040 ) ? "<%03o>" : "%c   ", (ac & 0x00FF) ) ;
			}

		switch ( ac )
			{
			// fixed constants used by DG for various functions //
			// (may be removed after code is substantially debugged ) //
		case 01004: p = "TURN ON  CHANNEL A TRANSMITTER" ;			break ;
		case 05004: p = "TURN ON  CHANNEL B TRANSMITTER" ;			break ;
		case 01010: p = "TURN OFF CHANNEL A TRANSMITTER" ;			break ;
		case 05010: p = "TURN OFF CHANNEL B TRANSMITTER" ;			break ;
		case 01001: p = "TURN ON  CHANNEL A RECEIVER" ;				break ;
		case 05001: p = "TURN ON  CHANNEL B RECEIVER" ;				break ;
		case 01002: p = "TURN OFF CHANNEL A RECEIVER" ;				break ;
		case 05002: p = "TURN OFF CHANNEL B RECEIVER" ;				break ;
		case 07003: p = "OUTPUT PORT BITS (MODEM CONTROL) THAT MUST BE SET" ;	break ;
		case 07403: p = "OUTPUT PORT BITS (MODEM CONTROL) THAT MUST BE RESET" ;	break ;
		case 01012: p = "TURN OFF BOTH RECEIVER AND TRANSMITTER IN CHANNEL A" ;	break ;
		case 05012: p = "TURN OFF BOTH RECEIVER AND TRANSMITTER IN CHANNEL B" ;	break ;
		case 01100: p = "CLEAR A ERROR STATUS" ;				break ;
		case 05100: p = "CLEAR B ERROR STATUS" ;				break ;
		case 05120: p = "CLEAR B BREAK STATUS IN THE ISR" ;			break ;
		case 01120: p = "CLEAR A BREAK STATUS IN THE ISR" ;			break ;
		default:    p = "<unknown DUART function>" ;
			if ( ((ac >> 8) & 0x0F) ==  3 /*THRA*/ )
				p = "" ;
			if ( ((ac >> 8) & 0x0F) == 11 /*THRB*/ )
				p = "" ;
			}
		if (p != NULL)
			DEB_PRINTF( " %s ", p ) ;

		switch ( (ac >> 8) & 0x000F )
			{
		case  0:// MR1A, MR2A
			mrx_bits( devp, ac, DUART_A_MODE_REG_NUM ) ;
			DUART_A_MODE_REG_NUM = 1 ;
			break ;
		case  1:// CSRA
			break ;
		case  2:// CRA
			crx_bits( devp, ac ) ;
			if ((ac & 0x0160) == 0x0020 )
				{
				DUART_A_MODE_REG_NUM = 0 ;
				}
			if (ac & D_C_TX_DISABLE)
				{
				DEV_CLEAR_BITS( DUART_ENABLE, D_S_A_XMIT_READY ) ;
				DEV_CLEAR_BITS( DUART_STATUS, D_S_A_XMIT_READY ) ;
				}
			if (ac & D_C_TX_ENABLE)
				{
				DEV_SET_BITS( DUART_ENABLE, D_S_A_XMIT_READY ) ;
				DEV_SET_BITS( DUART_STATUS, D_S_A_XMIT_READY ) ;
				}
			if (ac & D_C_RX_DISABLE)
				{
				DEV_CLEAR_BITS( DUART_ENABLE, D_S_A_RECV_READY ) ;
				DEV_CLEAR_BITS( DUART_STATUS, D_S_A_RECV_READY ) ;
				}
			if (ac & D_C_RX_ENABLE)
				{
				DEV_SET_BITS( DUART_ENABLE, D_S_A_RECV_READY ) ;
			//$$$	DEV_SET_BITS( DUART_STATUS, D_S_A_RECV_READY ) ;
				}
			duart_update( devp, 0 ) ;
			break ;

		case  3:// THRA
			// (Alpha on IOB will automatically enable transmitter)

			DEV_SET_BITS( DUART_ENABLE, D_S_A_XMIT_READY ) ;
			DEV_SET_BITS( DUART_STATUS, D_S_A_XMIT_READY ) ;

			DUART_A_XMIT_DATA = (ac & 0x00FF) ;
			duart_send( devp, 0, DUART_A_XMIT_DATA ) ;
			duart_update( devp, D_S_A_XMIT_READY ) ;
			if ((ac & 0x00FF) < 040)
				DEB_PRINTF( " A:<%03o>", (ac & 0x00FF) ) ;
			else
				DEB_PRINTF( " A:<%c>  ", (ac & 0x00FF) ) ;
			break ;
		case  4:// ACR
			break ;
		case  5:// IMR
			DUART_INT_MASK = (ac & 0x00FF) ;
			{
			char	buff[300] ;

			buff[0] = (char) 0 ;
			bit_text( buff, ISR_IMR_bits, DUART_INT_MASK ) ;
			DEB_PRINTF( " %s ", buff ) ;
			}
			break ;

		case  6:// CRUR
		case  7:// CRLR
			break ;
		case  8:// MR1B, MR2B
			mrx_bits( devp, ac, DUART_B_MODE_REG_NUM ) ;
			DUART_B_MODE_REG_NUM = 1 ;
			break ;
		case  9:// CSRB
			break ;
		case 10:// CRB
			crx_bits( devp, ac ) ;
			if ((ac & 0x0160) == 0x0020)
				{
				DUART_B_MODE_REG_NUM = 0 ;
				}
			if (ac & D_C_TX_DISABLE)
				{
				DEV_CLEAR_BITS( DUART_ENABLE, D_S_B_XMIT_READY ) ;
				DEV_CLEAR_BITS( DUART_STATUS, D_S_B_XMIT_READY ) ;
				}
			if (ac & D_C_TX_ENABLE)
				{
				DEV_SET_BITS( DUART_ENABLE, D_S_B_XMIT_READY ) ;
				DEV_SET_BITS( DUART_STATUS, D_S_B_XMIT_READY ) ;
				}
			if (ac & D_C_RX_DISABLE)
				{
				DEV_CLEAR_BITS( DUART_ENABLE, D_S_B_RECV_READY ) ;
				DEV_CLEAR_BITS( DUART_STATUS, D_S_B_RECV_READY ) ;
				}
			if (ac & D_C_RX_ENABLE)
				{
				DEV_SET_BITS( DUART_ENABLE, D_S_B_RECV_READY ) ;
			//$$$	DEV_SET_BITS( DUART_STATUS, D_S_B_RECV_READY ) ;
				}
			duart_update( devp, 0 ) ;
			break ;

		case 11:// THRB
			// (Alpha on IOB will automatically enable transmitter)

			DEV_SET_BITS( DUART_ENABLE, D_S_B_XMIT_READY ) ;
			DEV_SET_BITS( DUART_STATUS, D_S_B_XMIT_READY ) ;

			DUART_B_XMIT_DATA = (ac & 0x00FF) ;
			duart_send( devp, 1, DUART_B_XMIT_DATA ) ;
			duart_update( devp, D_S_B_XMIT_READY ) ;
			if ((ac & 0x00FF) < 040)
				DEB_PRINTF( " B:<%03o>", (ac & 0x00FF) ) ;
			else
				DEB_PRINTF( " B:<%c>  ", (ac & 0x00FF) ) ;
			break ;
		case 12:// "reserved"
		case 13:// OPCR
		case 14:// SOPB  set   output port bits command
		case 15:// ROPB  reset output port bits command
		default:
			break ;
			}
		DEB_PRINTF( "  \n" ) ;

		duart_update( devp, 0 ) ;

		DUART_DOC_VALUE = ac ;
		ioResult= DEV_RESULT( devp ) ;
		return ( ioResult ) ;
		}	/*  end of 'duart_doc'  */


		/*----------------------------------------------*/
		/*		      duart_dia			*/
		/*----------------------------------------------*/

	static int duart_dia( Dev_def * devp )
		{
		Duart_def *	infop ;

		/*------------------------------------------------------*/
		/*  Return DUART 'interrupt status'.			*/
		/*							*/
		/*  Current interrupt status is status register << 8.	*/
		/*  What is in lower half?				*/
		/*------------------------------------------------------*/

		// MODEM INTERRUPT - INTERRUPT STATUS REG/INPUT PORT CHANGE REG
		// RECVR INTERRUPT - INTERRUPT STATUS REG/STATUS REGISTER
		// TRANS INTERRUPT - INTERRUPT STATUS REG/ZEROS

		infop = DEV_INFO( devp ) ;
		DUART_DIA_VALUE = (DUART_STATUS << 8) | (DUART_DIA_VALUE & 0x00FF) ;
		DEB_PRINTF( "   DIA:  %06o ", DUART_DIA_VALUE ) ;
		isr_bits( devp, DUART_STATUS ) ;
		duart_update( devp, 0 ) ;
		return ( DUART_DIA_VALUE ) ;
		}	/*  end of 'duart_dia'  */


		/*----------------------------------------------*/
		/*		      duart_dib			*/
		/*----------------------------------------------*/

	static int duart_dib( Dev_def * devp )
		{
		Duart_def *	infop ;

		/*------------------------------------------------------*/
		/*  Return DUART 'busy' status and possible data value.	*/
		/*------------------------------------------------------*/

		infop	= DEV_INFO( devp ) ;

		DEB_PRINTF( "   DIB:  %06o \n", DUART_DIB_VALUE & 017777 ) ;

		duart_update( devp, 0 ) ;

		return ( DUART_DIB_VALUE & 017777 ) ;
		}	/*  end of 'duart_dib'  */


		/*----------------------------------------------*/
		/*		      duart_dic			*/
		/*----------------------------------------------*/

	static int duart_dic( Dev_def * devp )
		{
		Duart_def *	infop ;

		/*------------------------------------------------------*/
		/*  Return DUART 'busy' status.				*/
		/*  We always return "we are idle and ready" status.	*/
		/*------------------------------------------------------*/

		infop	= DEV_INFO( devp ) ;

		if ( DUART_DEBUG(2) ) printf( "      DIC:  %06o \n", 0 ) ;

		duart_update( devp, 0 ) ;
		return ( 0 /* we are always ready */ ) ;
		}	/*  end of 'duart_dic'  */



		/*----------------------------------------------*/
		/*		     duart_clear		*/
		/*----------------------------------------------*/

	static int duart_clear( Dev_def * devp )
		{
		Duart_def *	infop ;
		int		ioResult ;

		infop	 = DEV_INFO( devp ) ;
		ioResult = DEV_RESULT( devp ) ;

		DEV_CLEAR_BUSY( devp )
		DEV_CLEAR_DONE( devp )
		DEV_UPDATE_INTR

		DEB_PRINTF( "   CLR:  %03o \n", DUART_STATUS ) ;

		duart_update( devp, 0 ) ;

		DEB_PRINTF( "   CLR (post):  %03o \n", DUART_STATUS ) ;
		return ( ioResult ) ;
		}	/*  end of 'duart_clear'  */



	/*--------------------------------------------------------------*/
	/*			   duart_instruction			*/
	/*--------------------------------------------------------------*/

static L_word duart_instruction( Dev_def * devp, S_word inst, S_word ac )
	{
	int		ioResult	= DEV_RESULT( devp ) ;

	/*--------------------------------------------------------------*/
	/*  Execute I/O instruction for specified DUART device.		*/
	/*								*/
	/*  Notes	single unit used for each DUART device		*/
	/*								*/
	/*  WARNING:	We ignore the 'P' (IOPLS) pulse for DOB/DOC	*/
	/*		instructions when performing functions.		*/
	/*		This is supposedly for Alpha interface		*/
	/*		"attention" purposes.				*/
	/*--------------------------------------------------------------*/

	IO_TRACE_INST( DUART_DEBUG(0), DUART_DEBUG_FP )
	switch ( (inst >> 8) & 0x07 )
		{
	case 0:	/*  NIO  */	/* <ignored> */				break ;
	case 1:	/*  DIA  */	ac = (S_word) duart_dia( devp ) ;	break ;
	case 2:	/*  DOA  */	/* <ignored> */				break ;
	case 3:	/*  DIB  */	ac = (S_word) duart_dib( devp ) ;	break ;
	case 4:	/*  DOB  */	ioResult = duart_dob( devp, ac ) ;     	break ;
	case 5:	/*  DIC  */	ac = (S_word) duart_dic( devp ) ;	break ;
	case 6:	/*  DOC  */	ioResult = duart_doc( devp, ac ) ;     	break ;
	case 7:	/* SKPxx */	DEV_RETURN( RET_IO_INSTRUCTION, 0 )
		}		/* (shouldn't come here in this rev!) */

	IO_TRACE_RETURN_AC( DUART_DEBUG(0), DUART_DEBUG_FP )

	switch ( (inst >> 6) & 0x03 )
		{
	case 0:	/*  -  */	/* <ignored> */				break ;
	case 1:	/*  S  */	/* <ignored> */				break ;
	case 2:	/*  C  */	ioResult = duart_clear( devp ) ;	break ;
	case 3:	/*  P  */	/* <ignored> */				break ;
		}

	IO_TRACE_RESULT( DUART_DEBUG(0), DUART_DEBUG_FP, ioResult )
	DEV_RETURN( ioResult, ac )
	}	/*  end of 'duart_instruction'  */

#endif	// _MV_DRT_C_


/************************************************************************/
/*			       end of MV_DRT.C				*/
/************************************************************************/
