/************************************************************************/
/*                                                                      */
/*                           N O V A _ P L T . C                        */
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

/* nova_plt.c: NOVA plotter simulator

	plt	DG Model 4017 plotter controller


enh/chg	substantial redesign, now uses PIO rather than CHAR subsystem  
chg	new nova_io.h macros used
--------
chg	default is now initially disabled.
chg	removed register reference to device TRACE option
	(now use SimH debug feature instead)
enh	SimH debug/trace feature now used for trace 
int	test DEBUG code migration.
int	plt_dib ---> plt_ctx
fix	DEV_DG_REG_DEF() DEV_V_PLT ---> DEV_PLT for proper display
chg	remove unit UNIT_DIS flag, PLT now enabled by default
--------
chg	- DEV_DG_REG_DEF used for common DG register definitions.
chg	- DEV_DIB_DEF used for DIB def.
chg	- common char_mod_tab now used for device modifiers.


to do:
	. ASCII format output option (versus binary)
	  (i.e. input from text file that has binary/octal/decimal/hex input)


   06-Feb-2023	BKR	new Nova/Eclipse code from Wild Hare Computer Systems.

   17-Jun-21    BKR     substantially rewritten using new standards, features
                        and common character device I/O routines (nova_char.c)
   04-Jul-07    BKR     added 7B/8B support (default is 8B),
                        DEV_SET/CLR macros now used
   25-Apr-03    RMS     Revised for extended file support
   03-Oct-02    RMS     Added DIB
   30-May-02    RMS     Widened POS to 32b
   06-Jan-02    RMS     Revised enable/disable support
   26-Apr-01    RMS     Added device enable/disable support


Notes:
	- data masked to 7- or 8- bits, based on 7BIT or 8BIT, default is 8-bits
	- no byte tranlation occurs if in 8-bit (8b) mode (the default).
	- device register DELAY is the delay between character read or write operations
	- device register POS show the input/output file next character position
	- device register STOPIOE determines return value issued if output to unattached PTR is attempted
*/

#define	_NOVA_PLT_C_

#include "nova_defs.h"

#include "nova_cpu.h"
#include "nova_char.h"
#include "nova_d200.h"


	/* future SimH debug flags (?) */

#define DEB_TRACE	(1u << 0)		/* trace instructions */

#define	DEB_INSTRUCTION( devptr, flag )		{ if ((sim_deb != NULL) && ((devptr)->dctrl & (flag))) 	IO_TRACE_INST( 1, sim_deb ) }
#define	DEB_RESULT( devptr, flag, value )	{ if ((sim_deb != NULL) && ((devptr)->dctrl & (flag))) 	IO_TRACE_RESULT( 1, sim_deb, value ) }


/* PLT data structures
**
**	plt_dev		device descriptor
**     [dev_ctx]	macro/implicitly-defined device "context" block (old SimH device information block)
**	plt_unit	unit descriptor
**	plt_reg		register list
**	plt_deb		debug command table
**	pio_mod_tab	modifier list
*/

//%%% static DEBTAB ptp_deb [] =
//%%% 	{
//%%% 	{ "TRACE", DEB_TRACE, "trace instruction and data" },
//%%% 	{ NULL }
//%%% 	} ;


static NEW_DEV_DIB_DEF( PLT, pio_instr_out )


static UNIT plt_unit =
	{
	  UDATA (pio_svc_out, (UNIT_SEQ | UNIT_ATTABLE | UNIT_8B), 0)
	, 300 /* [arbitrary] output delay value */
	} ;


static REG plt_reg[] =
	{
	NEW_DEV_DG_REG_DEF( PLT )

	{ ORDATAD ( BREAK   , plt_unit.PIO_BREAK   ,  8      , "break after instruction executed"     )          },
	{ ORDATAD ( BUFFER  , plt_unit.PIO_BUFFR   ,  8      , "output buffer (after any conversions)")          },
	{ DRDATAD ( POS     , plt_unit.PIO_POS     , T_ADDR_W, "output byte position"                 ), PV_LEFT },
	{ DRDATAD ( LAST.POS, plt_unit.PIO_LAST_POS, T_ADDR_W, "last   byte position"                 ), PV_LEFT },
	{ DRDATAD ( OFFSET  , plt_unit.PIO_OFFSET  , 32      , "initial file output position offset"  ), PV_LEFT },
	{ DRDATAD ( STOPIOE , plt_unit.PIO_STOPIOE , 32      , "stop on I/O error"                    ), PV_LEFT },
	{ DRDATAD ( DELAY   , plt_unit.PIO_DELAY   , 32      , "delay count until input done"         ), PV_LEFT },
	{ DRDATAD ( TRACE   , plt_unit.PIO_TRACE   , 32      , "trace/debug value"                    ), PV_LEFT },

	{ NULL }
	} ;


DEVICE plt_dev =
	{
	"PLT",			/* device name */
	&plt_unit,		/* device unit table pointer */
	plt_reg,		/* device registers */
	pio_mod_tab,		/* device modifiers */
	 1,			/* number of units */
	10,			/* address radix */
	31,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	 8,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	pio_reset,		/* reset   routine */
	NULL,			/* boot    routine */
	pio_attach,		/* attach  routine */
	pio_detach,		/* detach  routine */
	&dev_ctx,		/* 'context' [DIB] pointer */
//%%%	(DEV_DISABLE | DEV_DIS | DEV_DEBUG),/* flags - initially disabled */
	(DEV_DISABLE | DEV_DIS),/* flags - initially disabled */
	0,			/* debug control flags */
//%%%	plt_deb,		/* debug flag name array */
	NULL,			/* debug flag name array */
	NULL,			/* memory size change routine */
	NULL			/* logical device name */
	} ;


/************************************************************************/
/*                           end of NOVA_PLT.C                          */
/************************************************************************/
