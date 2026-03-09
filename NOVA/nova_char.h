/************************************************************************/
/*                                                                      */
/*                          N O V A _ C H A R . H                       */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2019-2025, Wild Hare Computer Systems, Inc.,           */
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
/* Except as contained in this notice, the name of the author shall     */
/* not be used in advertising or otherwise to promote the sale, use or  */
/* other dealings in this Software without prior written authorization  */
/* from	the author.                                                     */
/*                                                                      */
/************************************************************************/

/*
	- added PIO-oriented pio_mod_tab.

2024-Feb-22

	UNIT_BS moved to MOD_TAB_D200 from MOD_TAB_COMMON

*/

#ifndef	_NOVA_CHAR_H_

#define	_NOVA_CHAR_H_


	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/

#undef	GBL_DEF
#undef	GBL_INIT

#ifdef	_NOVA_CHAR_C_

#define	GBL_DEF				/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _NOVA_CHAR_C_  */


	/* device unit variables */
	//### (make common to all character [byte] devices

#define	CBUF		u3				/* character sent to pchar() or received from gchar() */
#define	STOPIOE		u4				/* stop on I/O error or some internal error */
#define	TRACE		u5				/* device instruction trace options */

#define	CHAR_RING_PTR	(unitp->up7)

#define	CHAR_RING_SIZE	50

//### #define	CHAR_RING_PTR	(unitp->up7)		<---- note  ('up7' does not exist in standard SimH 3x)


	/* common character device trace options */

#define	TRC_CHAR_INST	(unitp->TRACE & (1 << 0))
#define	TRC_CHAR_OUT	(unitp->TRACE & (1 << 1))
#define	TRC_CHAR_IN	(unitp->TRACE & (1 << 1))
#define	TRC_CHAR_FP	stderr


	/* common character device handler modifier options */

	/* WARNING: SimH rev 4.x allows only 15 user attribute bit positions */

#define UNIT_V_8B	(UNIT_V_UF +  0)		/* 7-bit or 8-bit output */
#define	UNIT_V_NONULL	(UNIT_V_UF +  1)		/* No <NULL>s in or out */
#define	UNIT_V_NORUB	(UNIT_V_UF +  2)		/* No <RUBOUT>s (\177) in or out */
#define	UNIT_V_NOCR	(UNIT_V_UF +  3)		/* No <CR>s in or out */
#define	UNIT_V_NOLF	(UNIT_V_UF +  4)		/* No <LF>s in or out */
#define	UNIT_V_SWAP	(UNIT_V_UF +  5)		/* swap <CR> <---> <LF> */
#define	UNIT_V_CRLF	(UNIT_V_UF +  6)		/* convert <CR> ---> <LF> */
#define	UNIT_V_LFCR	(UNIT_V_UF +  7)		/* convert <LF> ---> <CR> */
#define	UNIT_V_CRBLF	(UNIT_V_UF +  8)		/* send <CR> before <LF> */
#define	UNIT_V_UC	(UNIT_V_UF +  9)		/* convert to upper case */
#define	UNIT_V_D200	(UNIT_V_UF + 10)		/* DG D200 terminal emulation */
#define	UNIT_V_BS	(UNIT_V_UF + 11)		/* send '\b' when \031 (cursor left) seen */
#define	UNIT_V_PAR	(UNIT_V_UF + 12)		/* parity options */
#define	UNIT_W_PAR	2				/* width of parity option definitions */
  #define  UNIT_PAR_SPACE	0
  #define  UNIT_PAR_MARK 	1
  #define  UNIT_PAR_EVEN 	2
  #define  UNIT_PAR_ODD		3
#define	UNIT_V_CHAR	(UNIT_V_PAR + UNIT_W_PAR)	/* 1st bit location after common character I/O definitions */
//### add?:
//###    ?flush after each char?
//###    ?flush after <CR> or <LF> (7-bit mode)?
//###    ?input/output ASCII number value for each byte?


#define	UNIT_7B		(0 << UNIT_V_8B)		/* (for convenient commenting in listings even though = 0) */
#define UNIT_8B		(1 << UNIT_V_8B)
#define	UNIT_NONULL	(1 << UNIT_V_NONULL)
#define	UNIT_NORUB	(1 << UNIT_V_NORUB)
#define	UNIT_NOCR	(1 << UNIT_V_NOCR)
#define	UNIT_NOLF	(1 << UNIT_V_NOLF)
#define	UNIT_SWAP	(1 << UNIT_V_SWAP)
#define	UNIT_CRLF	(1 << UNIT_V_CRLF)
#define	UNIT_LFCR	(1 << UNIT_V_LFCR)
#define	UNIT_CRBLF	(1 << UNIT_V_CRBLF)
#define	UNIT_UC		(1 << UNIT_V_UC)
#define UNIT_D200       (1 << UNIT_V_D200)
#define	UNIT_BS		(1 << UNIT_V_BS)

#define	UNIT_SPACE	(UNIT_PAR_SPACE << UNIT_V_PAR)
#define	UNIT_MARK	(UNIT_PAR_MARK  << UNIT_V_PAR)
#define	UNIT_EVEN	(UNIT_PAR_EVEN  << UNIT_V_PAR)
#define	UNIT_ODD	(UNIT_PAR_ODD   << UNIT_V_PAR)
#define	UNIT_M_PAR	((UNIT_PAR_SPACE | UNIT_PAR_MARK | UNIT_PAR_EVEN | UNIT_PAR_ODD) << UNIT_V_PAR)


	/*  common character device MOD table convenience definitions  */
	/*  (define here in case non-standard devices want to use subset [i.e. tty1, line printer])  */

#define	CHAR_MOD_D200 \
	{ UNIT_D200,         0, "ANSI",  "ANSI", char_set_d200, NULL, NULL, "set terminal to ANSI mode [DEFAULT]" }, \
	{ UNIT_D200, UNIT_D200, "D200",  "D200", char_set_d200, NULL, NULL, "set terminal to DG D200 mode" }, \
	{ UNIT_BS  , UNIT_BS  ,   "BS",    "BS",          NULL, NULL, NULL, "       change <cursor left> to <backspace>" }, \
	{ UNIT_BS  ,        0 ,   NULL,  "noBS",          NULL, NULL, NULL, "do not change <cursor left> to <backspace> [DEFAULT]" }, \


	/* 7-bit character conversion options... */

#define	CHAR_MOD_BITS \
	{ UNIT_8B  ,   UNIT_7B, "7BIT",  "7Bit",          NULL, NULL, NULL, "Mask data to 7 bits with possible conversion" }, \
	{ UNIT_8B  ,   UNIT_8B, "8BIT",  "8Bit",          NULL, NULL, NULL, "Mask data to 8 bits, no conversion [DEFAULT]" },


/*				       Print       Match                                                 */
/*	  Mask Value   Match Value    String      String  Validation   Display  Descriptor  Help String  */
/*	  ----------   -----------  --------   ---------  -----------  -------  ----------  ------------ */

#define	CHAR_MOD_COMMON \
	{ UNIT_NONULL, 0          ,      NULL,    "NULL",         NULL, NULL, NULL, "allow  <NUL> [DEFAULT]" }, \
	{ UNIT_NONULL, UNIT_NONULL,  "noNULL",  "noNULL",         NULL, NULL, NULL, "ignore <NUL>" }, \
	{ UNIT_NOLF  , 0          ,      NULL,      "LF",         NULL, NULL, NULL, "allow  <LF>  [DEFAULT]" }, \
	{ UNIT_NOLF  , UNIT_NOLF  ,    "noLF",    "noLF",         NULL, NULL, NULL, "ignore <LF>" }, \
	{ UNIT_NOCR  , 0          ,      NULL,      "CR",         NULL, NULL, NULL, "allow  <CR>  [DEFAULT]" }, \
	{ UNIT_NOCR  , UNIT_NOCR  ,    "noCR",    "noCR",         NULL, NULL, NULL, "ignore <CR>" }, \
	{ UNIT_NORUB , 0          ,      NULL,  "RUBOUT",         NULL, NULL, NULL, "allow  <RUB> [DEFAULT]" }, \
	{ UNIT_NORUB , UNIT_NORUB ,"noRUBOUT","noRUBOUT",         NULL, NULL, NULL, "ignore <RUB> " }, \
	{ UNIT_UC    , UNIT_UC    ,      "UC",      "UC",         NULL, NULL, NULL, ". . .  convert lower to upper case" }, \
	{ UNIT_UC    , 0          ,      NULL,    "noUC",         NULL, NULL, NULL, "do not convert lower to upper case [DEFAULT]" }, \
	{ UNIT_LFCR  , UNIT_LFCR  ,    "LFCR",    "LFCR",         NULL, NULL, NULL, ". . .  convert <LF> to <CR>" }, \
	{ UNIT_LFCR  , 0          ,      NULL,  "noLFCR",         NULL, NULL, NULL, "do not convert <LF> to <CR> [DEFAULT]" }, \
	{ UNIT_CRLF  , UNIT_CRLF  ,    "CRLF",    "CRLF",         NULL, NULL, NULL, ". . .  convert <CR> to <LF>" }, \
	{ UNIT_CRLF  , 0          ,      NULL,  "noCRLF",         NULL, NULL, NULL, "do not convert <CR> to <LF> [DEFAULT]" }, \
\
	{ UNIT_BS    , UNIT_BS    ,      "BS",      "BS",         NULL, NULL, NULL, ". . .  convert <BS> to <RUB>" }, \
	{ UNIT_BS    , 0          ,      NULL,    "noBS",         NULL, NULL, NULL, "do not convert <BS> to <RUB> [DEFAULT]" }, \
\
	{ UNIT_SWAP  , UNIT_SWAP  ,    "SWAP",    "SWAP",         NULL, NULL, NULL, ". . .  swap <CR> and <LF>"   }, \
	{ UNIT_SWAP  ,          0 ,      NULL,  "noSWAP",         NULL, NULL, NULL, "do not swap <CR> and <LF> [DEFAULT]" }, \
\
	{ UNIT_CRBLF , UNIT_CRBLF ,   "CRbLF",   "CRbLF",         NULL, NULL, NULL, ". . .  send <CR> before <LF>" }, \
	{ UNIT_CRBLF , 0          ,      NULL, "noCRbLF",         NULL, NULL, NULL, "do not send <CR> before <LF> [DEFAULT]" }, \
\
	{ UNIT_M_PAR , UNIT_EVEN  ,    "EVEN",    "EVEN", char_set_par, NULL, NULL, "if 7-bit: generate even parity" }, \
	{ UNIT_M_PAR , UNIT_ODD   ,     "ODD",     "ODD", char_set_par, NULL, NULL, "if 7-bit: generate odd  parity" }, \
	{ UNIT_M_PAR , UNIT_MARK  ,    "MARK",    "MARK", char_set_par, NULL, NULL, "if 7-bit: generate mark parity" }, \
	{ UNIT_M_PAR , UNIT_SPACE ,   "SPACE",   "SPACE", char_set_par, NULL, NULL, "if 7-bit: generate space (no) parity [DEFAULT]" },


#define	CHAR_MOD_BUFFER \
	{ UNIT_BUFABLE, UNIT_BUFABLE, "buffer",   "BUFFER", NULL, NULL, NULL, ". . .  buffer file in memory"   }, \
	{ UNIT_BUFABLE, 0           , NULL    , "NOBUFFER", NULL, NULL, NULL, "do not buffer file in memory [DEFAULT]" },


#define	CHAR_MOD_END \
	{ 0          , 0          ,      NULL,      NULL,         NULL, NULL, NULL, NULL }


C_NAME_BEGIN

	/*==============================================================*/
	/*                    NOVA_CHAR global prototypes               */
	/*==============================================================*/

GBL_DEF	int32	char_ring_init	(UNIT * unitp) ;
GBL_DEF	int32	char_ring_putc	(UNIT * unitp, int32 kar) ;
GBL_DEF	int32	char_ring_getc	(UNIT * unitp) ;
GBL_DEF	int32	char_ring_pushc	(UNIT * unitp, int32 kar) ;
GBL_DEF	int32	char_ring_cnt	(UNIT * unitp) ;

GBL_DEF	int32	char_gen_parity	(int32 flags, int32 kar) ;

GBL_DEF	int32	char_out_xlate	(UNIT * unitp, int32 kar) ;
GBL_DEF	int32	char_out_instr_ex(DEVICE * devp, int32 pulse, int32 code, int32 AC, int32 delay) ;
GBL_DEF	int32	char_out_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC) ;
GBL_DEF	t_stat	char_out_svc_ex	(UNIT * unitp, int32 (*routine)(UNIT *, int32), int32 delay) ;
GBL_DEF	t_stat	char_out_svc	(UNIT * unitp) ;
GBL_DEF	t_stat	char_out_clear	(DEVICE * devp) ;
GBL_DEF	t_stat	char_out_reset	(DEVICE * devp) ;

GBL_DEF	int32	char_in_xlate	(UNIT * unitp, int32 kar) ;
GBL_DEF	int32	char_in_instr_ex(DEVICE * devp, int32 pulse, int32 code, int32 AC, int32 queue) ;
GBL_DEF	int32	char_in_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC) ;
GBL_DEF	t_stat	char_in_svc_ex	(UNIT * unitp, int32 (*routine)(UNIT *), int32 retry) ;
GBL_DEF	t_stat	char_in_svc	(UNIT * unitp) ;
GBL_DEF	t_stat	char_in_reset	(DEVICE * devp, int32 poll) ;

GBL_DEF	t_stat	char_reset	(DEVICE * devp) ;
GBL_DEF	t_stat	char_attach	(UNIT * unitp, CONST char * cptr) ;

GBL_DEF	t_stat	char_set_par	(UNIT * unitp, int32 val, CONST char * cptr, void * desc) ;
GBL_DEF	t_stat	char_set_d200	(UNIT * unitp, int32 val, CONST char * cptr, void * desc) ;


	/*==============================================================*/
	/*                    NOVA_CHAR global variables                */
	/*==============================================================*/

GBL_DEF	MTAB char_mod_tab_d200[]	/*  character device MOD tables for global use  */
	GBL_INIT(			/*  ...with D200 support  */
		{
		CHAR_MOD_BITS
		CHAR_MOD_D200
		CHAR_MOD_COMMON
		CHAR_MOD_END
		}
		) ;

GBL_DEF	MTAB char_mod_tab[]		/*  PIO device MOD tables for global use  */
	GBL_INIT(
		{
		CHAR_MOD_BITS		// 7/8 bits
		CHAR_MOD_COMMON		// character translations
		CHAR_MOD_END
		}
		) ;


C_NAME_END

	/*==============================================================*/
	/* new, interim "PIO" character device subsystem */
	/* PIO [non-D200 supporting] subsystem definitions [temporarily here] */

#define	PIO_UNIT_FLAGS		(unitp->flags)
#define	PIO_UNIT_FILE_REF	(unitp->fileref)


#define	PIO_BREAK		us9			/* default to SCPE_OK [= 0] */
#define	PIO_BUFFR		buf
#define	PIO_DELAY		wait
#define	PIO_OFFSET		u3
#define	PIO_LAST_POS		u6
#define	PIO_POS			pos
#define	PIO_STOPIOE		u5
#define	PIO_TRACE		u4
#define	PIO_D200		?			/* for future integration with D200 support */


#define	PIO_UNIT_BREAK		(unitp->PIO_BREAK)
#define	PIO_UNIT_BUFFR		(unitp->PIO_BUFFR)
#define	PIO_UNIT_DELAY		(unitp->PIO_DELAY)
#define	PIO_UNIT_OFFSET		(unitp->PIO_OFFSET)
#define	PIO_UNIT_LAST_POS	(unitp->PIO_LAST_POS)
#define	PIO_UNIT_POS		(unitp->PIO_POS)
#define	PIO_UNIT_STOPIOE	(unitp->PIO_STOPIOE)
#define	PIO_UNIT_TRACE		(unitp->PIO_TRACE)
#define	PIO_UNIT_D200		?



#define	TRC_PIO_INST		(PIO_UNIT_TRACE & (1u << 0))	/* trace all    instructions */
#define	TRC_PIO_INPUT		(PIO_UNIT_TRACE & (1u << 1))	/* trace output instructions */
#define	TRC_PIO_OUTPUT		(PIO_UNIT_TRACE & (1u << 1))	/* trace input  instructions */
#define	TRC_PIO_FP		stderr


#define IO_RETURN( status, data )   (int32)(((status) << IOT_V_REASON) | ((data) & 0x0FFFF) )


/*
	- set PIO_BREAK to SCPE_OK on attach?
	  (So... any break handling would need to be set after attach done)
	- use D200 table pointer to determine D200 support in future rev?
	- if PIO_OFFSET set [non-zero], PIO_POS should be set to the offset
	  value and PIO_LAST_POS should be 0.
	- remove UNIT_BUFABLE attribute since size is not conveniently available;
	  support in next rev?  (get file size, set in unitp->capac)?
	- integrate with/in CHAR subsystem
	- uses UNIT_SEQ cautiously
	- ?use SimH debug in some future rev?
*/


#define	PIO_MOD_COMMON \
	{ UNIT_NONULL, 0          ,      NULL,    "NULL",         NULL, NULL, NULL, "allow  <NUL> [DEFAULT]" }, \
	{ UNIT_NONULL, UNIT_NONULL,  "noNULL",  "noNULL",         NULL, NULL, NULL, "ignore <NUL>" }, \
	{ UNIT_NOLF  , 0          ,      NULL,      "LF",         NULL, NULL, NULL, "allow  <LF>  [DEFAULT]" }, \
	{ UNIT_NOLF  , UNIT_NOLF  ,    "noLF",    "noLF",         NULL, NULL, NULL, "ignore <LF>" }, \
	{ UNIT_NOCR  , 0          ,      NULL,      "CR",         NULL, NULL, NULL, "allow  <CR>  [DEFAULT]" }, \
	{ UNIT_NOCR  , UNIT_NOCR  ,    "noCR",    "noCR",         NULL, NULL, NULL, "ignore <CR>" }, \
	{ UNIT_NORUB , 0          ,      NULL,  "RUBOUT",         NULL, NULL, NULL, "allow  <RUB> [DEFAULT]" }, \
	{ UNIT_NORUB , UNIT_NORUB ,"noRUBOUT","noRUBOUT",         NULL, NULL, NULL, "ignore <RUB> " }, \
	{ UNIT_UC    , UNIT_UC    ,      "UC",      "UC",         NULL, NULL, NULL, ". . .  convert lower to upper case" }, \
	{ UNIT_UC    , 0          ,      NULL,    "noUC",         NULL, NULL, NULL, "do not convert lower to upper case [DEFAULT]" }, \
	{ UNIT_LFCR  , UNIT_LFCR  ,    "LFCR",    "LFCR",         NULL, NULL, NULL, ". . .  convert <LF> to <CR>" }, \
	{ UNIT_LFCR  , 0          ,      NULL,  "noLFCR",         NULL, NULL, NULL, "do not convert <LF> to <CR> [DEFAULT]" }, \
	{ UNIT_CRLF  , UNIT_CRLF  ,    "CRLF",    "CRLF",         NULL, NULL, NULL, ". . .  convert <CR> to <LF>" }, \
	{ UNIT_CRLF  , 0          ,      NULL,  "noCRLF",         NULL, NULL, NULL, "do not convert <CR> to <LF> [DEFAULT]" }, \
	{ UNIT_BS    , UNIT_BS    ,      "BS",      "BS",         NULL, NULL, NULL, ". . .  convert <BS> to <RUB>" }, \
	{ UNIT_BS    , 0          ,      NULL,    "noBS",         NULL, NULL, NULL, "do not convert <BS> to <RUB> [DEFAULT]" }, \
	{ UNIT_SWAP  , UNIT_SWAP  ,    "SWAP",    "SWAP",         NULL, NULL, NULL, ". . .  swap <CR> and <LF>"   }, \
	{ UNIT_SWAP  ,          0 ,      NULL,  "noSWAP",         NULL, NULL, NULL, "do not swap <CR> and <LF> [DEFAULT]" }, \
	{ UNIT_M_PAR , UNIT_EVEN  ,    "EVEN",    "EVEN", char_set_par, NULL, NULL, "if 7-bit: generate even parity" }, \
	{ UNIT_M_PAR , UNIT_ODD   ,     "ODD",     "ODD", char_set_par, NULL, NULL, "if 7-bit: generate odd  parity" }, \
	{ UNIT_M_PAR , UNIT_MARK  ,    "MARK",    "MARK", char_set_par, NULL, NULL, "if 7-bit: generate mark parity" }, \
	{ UNIT_M_PAR , UNIT_SPACE ,   "SPACE",   "SPACE", char_set_par, NULL, NULL, "if 7-bit: generate space (no) parity [DEFAULT]" },


C_NAME_BEGIN

	/*==============================================================*/
	/*                     PIO global prototypes			*/
	/*==============================================================*/


GBL_DEF	t_stat	pio_reset	(DEVICE * devp) ;
GBL_DEF	t_stat	pio_attach	(UNIT * unitp, CONST char * cptr) ;
GBL_DEF	t_stat	pio_detach	(UNIT * unitp) ;
GBL_DEF	t_stat	pio_svc_in	(UNIT * unitp) ;
GBL_DEF	int32	pio_instr_in	(DEVICE * devp, int32 pulse, int32 code, int32 AC ) ;
GBL_DEF	t_stat	pio_svc_out	(UNIT * unitp) ;
GBL_DEF	int32	pio_instr_out	(DEVICE * devp, int32 pulse, int32 code, int32 AC ) ;


	/*==============================================================*/
	/*                    PIO global variables 			*/
	/*==============================================================*/

GBL_DEF	MTAB pio_mod_tab[]		/*  character device MOD tables for global use  */
	GBL_INIT(			/*  ...without D200 support  */
		{
		CHAR_MOD_BITS		// 7/8 bits
		PIO_MOD_COMMON		// character translations
		CHAR_MOD_BUFFER		// buffer file in memory
		CHAR_MOD_END
		}
		) ;

C_NAME_END


#endif		/*  _NOVA_CHAR_H_  */


/************************************************************************/
/*                           end of NOVA_CHAR.H                         */
/************************************************************************/
