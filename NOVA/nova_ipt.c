/************************************************************************/
/*                                                                      */
/*                           N O V A _ I P T . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2020-2025, Wild Hare Computer Systems, Inc.,           */
/*                          Bruce K. Ray                                */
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
/* from	the author.                                                     */
/*                                                                      */
/************************************************************************/

/*
nova_ipt.c	Support for secret IPT software protection device
		[used by IPT 'C' compiler]

Releases:

	- new macros used.

2025-Mar-20	bkr	substantially rewritten for SimH 'standard' I/O framework

	- trace option added
	- registers added
	- break on instruction option added ('ipt_break')
	- device initially disabled.
	- ipt_dib ---> ipt_ctx.
	- DEV_DG_REG_DEF used for common DG register def.
	- DEV_DIB_DEF used for DIB def.


2020-Mar-25    BKR     initial release


Notes:	secret IPT security device uses device code <071>
	BUSY, DONE flags used
	no interrupts
	no STRT, CLR, or IOPLS pulses used
	only DOC output instruction (seen so far)

	instructions seen when tracing 'C' compiler [CCP1.SV]:

		DOC 0, 071
		SKPBN 071
		SKPDZ 071

*/

#define	_NOVA_IPT_C_

#include "nova_defs.h"
#include "nova_cpu.h"

	/*--------------------------------------------------------------*/
	/*			 local variables			*/
	/*--------------------------------------------------------------*/

static	int32	ipt_doa		= 0 ;
static	int32	ipt_dob		= 0 ;
static	int32	ipt_doc		= 0 ;
static	int32	ipt_strt	= 0 ;
static	int32	ipt_clr		= 0 ;
static	int32	ipt_iopls	= 0 ;
static	int32	ipt_trace	= 0 ;
static	int32	ipt_break	= SCPE_OK ;


#define	TRC_IPT_INST	ipt_trace
#define	TRC_IPT_FP	stderr


		/*----------------------------------------------*/
		/*		     ipt_reset			*/
		/*----------------------------------------------*/

	static t_stat ipt_reset(DEVICE * devp)
		{
		DEV_SET_NOINT( INT_IPT ) ;	/* (not absolutely necessary, but...) */
		DEV_SET_BZDN( INT_IPT, 0, 0 )
		return ( SCPE_OK ) ;
		}


	/*--------------------------------------------------------------*/
	/*			     ipt_instr				*/
	/*--------------------------------------------------------------*/

static int32 ipt_instr(DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	int32		result ;

	IO_TRACE_INST( TRC_IPT_INST, TRC_IPT_FP )
	switch ( code )
		{
	case ioNIO:	/*  <nothing to do>  */			break ;
	case ioDIA:	AC	= ipt_doa ;			break ;
	case ioDOA:	ipt_doa = AC ;				break ;
	case ioDIB:	AC	= ipt_dob ;			break ;
	case ioDOB:	ipt_dob = AC ;				break ;
	case ioDIC:	AC	= ipt_doc ;			break ;
	case ioDOC:	ipt_doc = AC ;
			DEV_SET_BUSY( INT_IPT ) ;		break ;
	case ioSKP:	DEV_RETURN( SCPE_IOERR, AC ) /* (should never come here!) */
		}
	IO_TRACE_RETURN_AC( TRC_IPT_INST, TRC_IPT_FP )
	switch ( pulse )
		{
	case iopN:	/* <nothing to do> */			break ;
	case iopS:	++ipt_strt ;				break ;
	case iopC:	++ipt_clr ;				break ;
	case iopP:	++ipt_iopls ;				break ;
		}
	result = (ipt_break << 16) | (AC & 0177777) ;
	IO_TRACE_RESULT( TRC_IPT_INST, TRC_IPT_FP, result )
	return ( result ) ;
	}



/* IPT data structures
**
**	ipt_dev		IPT device descriptor
**     [dev_ctx]	macro/implicitly-defined device "context" block (old SimH device information block)
**	ipt_unit	IPT unit descriptor
**	ipt_reg		IPT register list
*/


static NEW_DEV_DIB_DEF( IPT, ipt_instr )


static	UNIT ipt_unit =
	{
	  UDATA (NULL, UNIT_DISABLE, 0)
	, 0
	} ;


static	REG ipt_reg[] =
	{
	NEW_DEV_DG_REG_DEF( IPT )

	{ ORDATAD( DOA	, ipt_doa  , 16, "last DOA value"	) },
	{ ORDATAD( DOB	, ipt_doa  , 16, "last DOB value"	) },
	{ ORDATAD( DOC	, ipt_doa  , 16, "last DOC value"	) },
	{ ORDATAD( STRT	, ipt_strt , 32, "STRT  pulse count"	) },
	{ ORDATAD( CLR	, ipt_clr  , 32, "CLR   pulse count"	) },
	{ ORDATAD( IOPLS, ipt_iopls, 32, "IOPLS pulse count"	) },
	{ DRDATAD( TRACE, ipt_trace, 32, "trace/debug value"    ), PV_LEFT },
	{ DRDATAD( BREAK, ipt_break, 32, "I/O return status"    ), PV_LEFT },
	{ NULL }
	} ;


DEVICE ipt_dev =
	{
	  "IPT"			/* device name */
	, &ipt_unit		/* device unit table pointer */
	, ipt_reg		/* device registers */
	, NULL			/* device modifiers */
	,  1			/* number of units */
	,  8			/* address radix */
	, 32			/* address width */
	,  1			/* address increment */
	,  8			/* data radix */
	,  8			/* data width */
	, NULL			/* exam    routine */
	, NULL			/* deposit routine */
	, &ipt_reset		/* reset   routine */
	, NULL			/* boot    routine */
	, NULL			/* attach  routine */
	, NULL			/* detach  routine */
	, &dev_ctx		/* 'context' pointer */
	, (DEV_DISABLE | DEV_DIS)/* flags - initially disabled */
	, DEV_DISABLE		/* flags */
	} ;


/************************************************************************/
/*                           end of NOVA_IPT.C                          */
/************************************************************************/
