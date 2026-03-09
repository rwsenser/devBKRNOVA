/************************************************************************/
/*                                                                      */
/*                          N O V A _ C H A R . C                       */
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

/* nova_char.c: common character I/O support routines


	- created interim PIO subsystem for non-D200 character devices.
	- IObus now used for unsupported DIA/B/C instructions

2022-???-??	BKR	(next phase)

enh	- added common char_mod_tab_d200 and char_mod_tab for common character devices.

2019-Mar-19	BKR	initial release


To do:
	- output STOPIOER: WTF?
	- support char_out_svc trace option
	- char_reset and char_clear identical?
	- char_xlate buffer full error condition needs support
	- remove CHAR_RING_PTR NULL testing(?)
	- correct/generalize char_set_d200() unit association/interaction.

Notes:
				Common Character Translation Options
				------------------------------------

	1) ignore characters:	<NULL>, <LF>, <CR>, <RUB>   (what about <FF>?)

	2) translate:		<CR> ---> <LF>, <LF> ---> <CR>, <031> ---> BS ('\b'), <lowercase> ---> <uppercase>

	3) swap:		<CR> ---> <LF>, <LF> ---> <CR>

	4) options:		<LF>      ---> <CR><LF>
				lowercase ---> uppercase

		Note:	can use <CR> ---> <LF>, then <LF> ---> <CR><LF>


					Text Line Termination Conversion Options
					----------------------------------------

						Target Line Termination Format

				+-----------------------+-----------------------+-----------------------+
				|	RDOS		|     AOS, Linux	|	Windows		|
				|	<CR>		|	 <LF>		|	<CR><LF>	|
		+---------------+-----------------------+-----------------------+-----------------------+
		|<LF>		| xlate <LF> ---> <CR>	|<nothing>		|<CR> before <LF>	|
		+---------------+-----------------------+-----------------------+-----------------------+
Source		|<CR>		| <nothing>		|xlate <CR> ---> <LF>	|xlate <CR> ---> <LF>   |
Text		|		| 			|			|<CR> before <LF>       |
Line		+---------------+-----------------------+-----------------------+-----------------------+
Termination	|<CR>..<CR><LF>	| ignore <CR>		|ignore <CR>		|ignore <CR>            |
		|		| xlate <LF> ---> <CR>	|			|<CR> before <LF>       |
		+---------------+-----------------------+-----------------------+-----------------------+
		|<CR><LF>	| ignore <LF>		|ignore <CR>		|<nothing>              |
		+---------------+-----------------------+-----------------------+-----------------------+
*/

#define	_NOVA_CHAR_C_


#include "nova_defs.h"
#include "nova_cpu.h"
#include "nova_char.h"
#include "nova_d200.h"


#include <ctype.h>


extern	DEVICE	tti_dev ;
extern	DEVICE	tto_dev ;

extern	int32	tmxr_poll ;				/* calibrated poll */


	/* ring buffer structure */
	/* (could optimize with CHAR_RING_SIZE an integral power of 2) */

typedef struct
	{
	int32		head ;
	int32		tail ;
	char		ring[ CHAR_RING_SIZE ] ;
	}    CHAR_RINGBF ;


	/*==============================================================*/
	/*			  char_ring_init			*/
	/*==============================================================*/

int32 char_ring_init (UNIT * unitp)
	{
	CHAR_RINGBF *	ringp ;

	if ((ringp=CHAR_RING_PTR) == NULL)
		{
		ringp = CHAR_RING_PTR = malloc( sizeof(CHAR_RINGBF) ) ;
		}
	if ((ringp=CHAR_RING_PTR) != NULL)
		{
		ringp->head = 0 ;
		ringp->tail = 0 ;
		return ( 0 ) ;
		}
	return ( -1 ) ;		/* (make this a fatal error somehow?) */
	}


	/*==============================================================*/
	/*			  char_ring_putc			*/
	/*==============================================================*/

int32 char_ring_putc (UNIT * unitp, int32 kar)
	{
	CHAR_RINGBF *	ringp ;
	int32		next ;

	/*
	**  return	  -1	no ring buffer or could not allocate ring buffer
	**			or ring buffer overrun [overflow]
	**		   0	datum added to ring buffer
	*/
	if  ((ringp=CHAR_RING_PTR) == NULL)		//### (remove this test in next rev?)
		{ return ( -1 ) ; }			// somebody screwed up!
	next = ringp->head + 1 ;			// next is where head will point to after this write.
	if (next >= CHAR_RING_SIZE)
		{ next = 0 ; }
	if (next == ringp->tail)			// if the head + 1 == tail, circular buffer is full
		{ return ( -1 ) ; }
	ringp->ring[ ringp->head ] = kar ;		// Load data and then move
	ringp->head = next ;				// head to next data offset.
	return ( 0 ) ;
	}


	/*==============================================================*/
	/*			  char_ring_getc			*/
	/*==============================================================*/

int32 char_ring_getc (UNIT * unitp)
	{
	CHAR_RINGBF *	ringp ;
	int32		datum ;
	int32		next ;

	/*
	**  return	  -1	ring buffer empty or no ring buffer(!)
	**		>= 0	datum from ring buffer
	*/
	datum = -1 ;				// assume no buffer or no data
	if  ((ringp=CHAR_RING_PTR) == NULL)	//### (remove this test in next rev?)
		{ return ( -1 ) ; }		// somebody screwed up!
	if (ringp->head != ringp->tail)	// ring buffer have data?
		{
		datum = ringp->ring[ringp->tail] & 0377 ;
		next  = ringp->tail + 1 ;
		if (next >= CHAR_RING_SIZE)
			{ next = 0 ; }
		ringp->tail = next ;
		}
	return ( datum ) ;
	}


	/*==============================================================*/
	/*			 char_ring_pushc			*/
	/*==============================================================*/

int32 char_ring_pushc (UNIT * unitp, int32 kar)
	{
	CHAR_RINGBF *	ringp ;
	int32		next ;

	/*
	**  return	  -1	no ring buffer or could not allocate ring buffer
	**		   0	datum put back into top of ring buffer
	*/
	if  ((ringp=CHAR_RING_PTR) == NULL)		//### (remove this test in next rev?)
		{ return ( -1 ) ; }			// somebody screwed up!
	next = ringp->tail - 1 ;			// next is where head will point to after this write.
	if (next < 0)
		{ next = CHAR_RING_SIZE-1 ; }
	ringp->ring[ next ] = kar ;			// Load data and then move
	ringp->tail = next ;
	return ( 0 ) ;
	}


	/*==============================================================*/
	/*			   char_ring_cnt			*/
	/*==============================================================*/

int32 char_ring_cnt (UNIT * unitp)
	{
	CHAR_RINGBF *	ringp ;

	/*
	**  return	  -1	no ring buffer(!)
	**		   0	ring buffer empty
	**		   1	ring buffer has data
	*/

	if ((ringp=CHAR_RING_PTR) == NULL)
		{ char_ring_init( unitp ) ; }
	if ((ringp=CHAR_RING_PTR) == NULL)
		{ return ( -1 ) ; }
	return ( (ringp->head != ringp->tail) ? 1 : 0 ) ;
	}

#define	CHAR_CHECK_PARITY( flags, kar )	if ((flags & UNIT_8BIT) != UNIT_8BIT) { kar = char_gen_parity (flags,kar) ; }


	/*==============================================================*/
	/*			   char_gen_parity			*/
	/*==============================================================*/

int32 char_gen_parity (int32 flags, int32 kar)
	{
	static	int32 nibble_even_parity = 0x699600 ;   /* bit array indicating the even parity for each index (offset by 8) */

	kar = kar & 0177 ;			/* insure we are 7 bits */
	if ((flags & UNIT_M_PAR) == UNIT_EVEN)
		{ kar |= (((nibble_even_parity >> ((kar & 0xF) + 1)) ^ (nibble_even_parity >> (((kar >> 4) & 0xF) + 1))) & 0x80) ; }
	else if ((flags & UNIT_M_PAR) == UNIT_ODD)
		{ kar |= ((~((nibble_even_parity >> ((kar & 0xF) + 1)) ^ (nibble_even_parity >> (((kar >> 4) & 0xF) + 1)))) & 0x80) ; }
	else if ((flags & UNIT_M_PAR) == UNIT_MARK)
		{ kar = kar | 0200 ; }
	return ( kar ) ;
	}


		/*----------------------------------------------*/
		/*		    char_error			*/
		/*----------------------------------------------*/

	static int32 char_error (DEVICE * devp, char * text, FILE * filep)
		{
		static char	name[100] ;

		snprintf( name, 98, "%s EOF error\n", devp->name ) ;
		sim_perror(name) ;
		clearerr(filep) ;
		return ( SCPE_IOERR ) ;
		}


		/*----------------------------------------------*/
		/*		    char_trace			*/
		/*----------------------------------------------*/

	static void char_trace (DEVICE * devp, int32 kar)
		{
		fprintf( TRC_CHAR_FP, "\r\n  %s:  <%03o>  x%02x ", devp->name, (unsigned)kar, (unsigned)kar ) ;
		kar = kar & 0177 ;
		if (isprint(kar))
			{ fprintf( TRC_CHAR_FP, "  %c  ", (char) kar ) ; }
		fflush( TRC_CHAR_FP ) ;
		}


		// UNIT flags checked
		//
		//	UNIT_8B
		//	UNIT_D200
		//
		//	UNIT_NONULL
		//	UNIT_NOLF
		//	UNIT_NOCR
		//	UNIT_NORUB
		//	UNIT_UC
		//	UNIT_LFCR
		//	UNIT_CRLF
		//	UNIT_BS
		//	UNIT_SWAP
		//	UNIT_CRBLF


		/*----------------------------------------------*/
		/*		  char_xlate_7bit		*/
		/*----------------------------------------------*/

	static int32 char_xlate_7bit (UNIT * unitp, int32 kar)
		{
		int32	flags ;

		/* return:	  -1	ignore this character; nothing stuffed in ring buffer,
		**			or ring buffer overflow (who hired the kid?)
		**		>= 0	translated character, parity as required,
		**			NOT stuffed into buffer
		**			additional character possibly stuffed into buffer
		**
		** ?Add flags mask in future rev?:
		**
		**	UNIT_UC | UNIT_BS | UNIT_SWAP | UNIT_NONULL | UNIT_NOLF | UNIT_NOCR | UNIT_NORUB | UNIT_CRBLF | UNIT_M_PAR | UNIT_LFACR | UNIT_LFCR | UNIT_CRLF
		**
		**	UNIT_DASHER not checked in here
		**
		**	(left unoptimized code for clarity)
		*/

		flags = unitp->flags ;
		kar   = kar & 0177 ;	// insure we are only 7 bits
		if (	   (( 000 == kar) && (flags & UNIT_NONULL))	// <NUL>
			|| (( 012 == kar) && (flags & UNIT_NOLF))	// <LF>
			|| (( 015 == kar) && (flags & UNIT_NOCR))	// <CR>
			|| ((0177 == kar) && (flags & UNIT_NORUB))	// <RUB>
		   )
			{ kar = -1 ; }					// one of the above - ignore the character
		else
			{
			if ((flags & UNIT_UC) && islower(kar))		// lower-to-upper case
				{ kar = toupper(kar) ; }		// (therefore not one of the following characters)
			else if ((012 == kar) && (flags & UNIT_LFCR))	// convert <LF> to <CR>
				{ kar = 015 ; }
			else if ((015 == kar) && (flags & UNIT_CRLF))	// convert <CR> to <LF>
				{ kar = 012 ; }
			else if ((010 == kar) && (flags & UNIT_BS))	// convert Backspace to RUBOUT 
				{ kar = 0177 ; }

			if ((015 == kar) && (flags & UNIT_SWAP))	// swap <CR>/<LF>
				{ kar = 012 ; }
			else if ((012 == kar) && (flags & UNIT_SWAP))	// swap <CR>/<LF> (other possibility)
				{ kar = 015 ; }

			if ((012 == kar) && (flags & UNIT_CRBLF))	// send <CR> before <LF>
				{					// (stuff <CR> before a <LF>)
				if (char_ring_putc(unitp,char_gen_parity(flags,015)) < 0)
					{ return ( -1 ) ; }
				kar = 012 ;
				}
			kar = char_gen_parity( flags, kar ) ;		// handle any parity option
			}
		return ( kar ) ;
		}


	/*==============================================================*/
	/*			    char_in_xlate			*/
	/*==============================================================*/

int32 char_in_xlate (UNIT * unitp, int32 kar)
	{
	int32	flags ;

	/* return:	  -1	ignore character (character not put in ring buffer)
	**			or ring buffer overflow
	**		>= 0	character(s) stuffed into ring buffer,
	**			parity added as appropriate
	*/
	kar   = kar & 0377 ;					// assume 8 bit data
	flags = unitp->flags ;					// get unit flags
	if (0 == (flags & UNIT_8B))
		{
		// perform possible 7-bit conversions (unoptimized)
		kar = kar & 0177 ;				// mask to 7 bits
		if (unitp->flags & UNIT_D200)
			{
			/* translate ANSI ---> Dasher D100/D200 code sequences
			** output
			**	if not in special sequence  (D200_OUT_MODE == D200_M_NORM)
			**		translate char
			**	 d200_pchar
			**	
			** post-process the character if not in special mode
			*/
			if (d200_kbd_normal(unitp))
				{ kar = char_xlate_7bit (unitp,kar) ; }
			if (kar >= 0)
				{
				if ( (kar=d200_putc(unitp,kar)) <= 0 )
					{
					/*   1	character added to ring buffer, no match
					**   0	partial match so far, need more characters to match
					**  -1	ring buffer full while saving character
					**
					*/
					if ( kar == 0 )
						{ kar = -1 ; }		// indicate we need another character
					}
				}
			if (kar >= 0)
				{
				/* put character in buffer one way or another */
				if ( (kar=d200_pchar(unitp,kar)) <= 0 )
					{
					/* -1 = ring buffer full
					**  0 = another character needed
					**  1 = character exists in buffer
					** (need [better] handling of error condition!)
					*/
					if ( kar == 0 )
						{ kar = -1 ; }
					}
				kar = -1 ;
				}
			}
		else
			{
			kar = char_xlate_7bit (unitp, kar) ;
			}
		}  // end of 7-bit processing
	// maybe stuff 7-bit or 8-bit character into ring buffer
	if (kar >= 0)
		{
	//###	CHAR_CHECK_PARITY (unitp->flags,kar) ;
		kar = char_ring_putc (unitp, kar) ;
		}
	return ( kar ) ;
	}


	/*==============================================================*/
	/*			   char_out_xlate			*/
	/*==============================================================*/

int32 char_out_xlate (UNIT * unitp, int32 kar)
	{
	int32	flags ;

	/* return:	   -1	ignore character (character not put in ring buffer)
	**			or ring buffer overflow
	**		 >= 0	char translated and stuffed into buffer
	*/
	kar   = kar & 0377 ;					// assume 8 bit data
	flags = unitp->flags ;					// get unit flags
	if (! (flags & UNIT_8B))
		{
		// perform possible 7-bit conversions (unoptimized)
		kar = kar & 0177 ;				// mask to 7 bits
		if (unitp->flags & UNIT_D200)
			{
			/* translate Dasher D100/D200 ---> ANSI code sequences
			** output
			**	if not in special sequence  (D200_OUT_MODE == D200_M_NORM)
			**		translate char
			**	 d200_pchar
			**	
			** pre-process the character if not in special mode
			*/
			if (d200_dsp_normal(unitp))
				{ kar = char_xlate_7bit (unitp,kar) ; }
			if (kar >= 0)
				{
				/* put character in buffer one way or another */
				if ( (kar=d200_pchar(unitp,kar)) <= 0 )
					{
					/* -1 = ring buffer full
					**  0 = another character needed
					**  1 = character exists in buffer
					** (need [better] handling of error condition!)
					*/
					if ( kar == 0 )
						{ kar = -1 ; }
					}
				kar = -1 ;
				}
			}
		else
			{
			kar = char_xlate_7bit (unitp, kar) ;
			}
		}  // end of 7-bit processing
	// maybe stuff 7-bit or 8-bit character into ring buffer
	if (kar >= 0)
		{
	//###	CHAR_CHECK_PARITY (unitp->flags,kar) ;
		kar = char_ring_putc (unitp, kar) ;
		}
	return ( kar ) ;
	}


	/*==============================================================*/
	/*			 char_out_instr_ex			*/
	/*==============================================================*/

int32 char_out_instr_ex (DEVICE * devp, int32 pulse, int32 code, int32 AC, int32 delay)
	{
	UNIT *	unitp	= devp->units ;
	DIB  *	dibp	= devp->ctxt ;
	int32	iodata	= AC ;				/* returned data (plus IO_TRACE_RESULT variable) */

	IO_TRACE_INST( TRC_CHAR_INST, TRC_CHAR_FP )
	if ((code == ioDIA) || (code == ioDIB) || (code == ioDIC))
		{ iodata = IObus ; }			/* DIA/DIB/DIC - only I/O bus noise returned! */
	else if (code == ioDOA)
		{ unitp->buf = AC & 0377 ; }		/* retain full byte, process it later */
	IO_TRACE_RETURN_AC( TRC_CHAR_INST, TRC_CHAR_FP )
	switch (pulse)
		{						/* decode IR<8:9> */
	    case iopS:					/* start */
		if (DEV_IS_BUSY(dibp->mask))
			{
			//### do we want a sanity check here?
			}
		DEV_SET_BUSY( dibp->mask ) ;
		DEV_CLR_DONE( dibp->mask ) ;
		DEV_UPDATE_INTR ;
		char_out_xlate(unitp,unitp->buf) ;	/* stuff byte into ring buffer... maybe */
		if (delay == 0)
			{ (*unitp->action)(unitp) ; }	/* output now - no delay! */
		else
			{ sim_activate (unitp, delay) ;	} /* activate unit */
		break;

	    case iopC: 					/* clear */
		DEV_CLR_BUSY( dibp->mask ) ;
		DEV_CLR_DONE( dibp->mask ) ;
		DEV_UPDATE_INTR ;
		sim_cancel (unitp) ;			/* deactivate unit */
		break;
		}
	IO_TRACE_RESULT( TRC_CHAR_INST, TRC_CHAR_FP, iodata )
	return ( iodata ) ;
	}


	/*==============================================================*/
	/*			  char_out_instr			*/
	/*==============================================================*/

int32 char_out_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	return ( char_out_instr_ex(devp,pulse,code,AC,(devp->units)->wait) ) ;
	}


	/*==============================================================*/
	/*			  char_out_svc_ex			*/
	/*==============================================================*/

t_stat char_out_svc_ex (UNIT * unitp, int32 (*routine)(UNIT *, int32), int32 delay)
	{
	DEVICE * devp	= unitp->dptr ;
	DIB *	 dibp	= devp->ctxt ;
	FILE *	 filep	= unitp->fileref ;
	int32	 t ;
	int32	 flags ;
	int32	 r ;

	/*
	** the attach test should actually be placed before BUSY/DONE get
	** updated since that would reflect the true hardware
	*/

	flags = unitp->flags ;				// get unit flags
	if ((flags & UNIT_ATT) == 0)			// is unit attached?
	    if (devp != &tto_dev)			// no - and not special TTO device
		{ return ( SCPE_OK ) ; }		// that may not require "attachment"
							// nope - ignore the request
	if (filep != NULL)
	    if ((flags & UNIT_ATT) == 0)		/* attached? */
		{ return ( IORETURN (unitp->STOPIOE, SCPE_UNATT) ) ; } // Nope!

	t = char_ring_getc( unitp ) ;
	if (t >= 0)					// output anything?
		{
		if (routine == NULL)
			{
			if ( putc(t,filep) == EOF )
				{ return ( char_error(devp,"%s EOF error\n",filep) ) ; }
			}
		else
			{
			r = (*routine)(unitp,t) ;
			if (r != SCPE_OK)		/* output char; error? */
				{
				//### should be/could be: tmxr_poll
				char_ring_pushc (unitp,t) ;		/* space okay, we just did 'getc */
				sim_activate (unitp, tmxr_poll) ;	/* try again later */
				return ((r == SCPE_STALL)? SCPE_OK: r);	/* if ! stall, report */
				}
			}
		++(unitp->pos) ;
		}
	if ( char_ring_cnt(unitp) > 0 )
		{
		// more data in output buffer, we are not done yet!
		sim_activate (unitp, delay) ;		/* activate unit */
		}
	else
		{
		DEV_CLR_BUSY( dibp->mask ) ;
		DEV_SET_DONE( dibp->mask ) ;
		DEV_UPDATE_INTR ;
		}
	return ( SCPE_OK ) ;
	}


	/*==============================================================*/
	/*			    char_out_svc			*/
	/*==============================================================*/

t_stat char_out_svc (UNIT * unitp)
	{
	return ( char_out_svc_ex(unitp,NULL,unitp->wait) ) ;
	}


	/*==============================================================*/
	/*			   char_out_clear			*/
	/*==============================================================*/

t_stat char_out_clear (DEVICE * devp)
	{
	UNIT *	unitp	= devp->units ;
	DIB  *	dibp	= devp->ctxt ;
	int32	r	= SCPE_OK ;

	DEV_CLR_BUSY( dibp->mask ) ;			/* clear device BUSY/DONE */
	DEV_CLR_DONE( dibp->mask ) ;
	DEV_UPDATE_INTR ;				/* update interrupts */
	sim_cancel (unitp) ;				/* deactivate unit */
	if (char_ring_init(unitp) < 0)			/*### (remove this in later rev?) */
		{ r = SCPE_MEM ; }			/*### return 'no memory' error */
	if (d200_init(unitp) < 0)			/*### (remove this sin later rev?) */
		{ r = SCPE_MEM ; }			/*### return 'no memory' error */
	return ( r ) ;
	}


	/*==============================================================*/
	/*			   char_out_reset			*/
	/*==============================================================*/

t_stat char_out_reset (DEVICE * devp)
	{
	return ( char_reset(devp) ) ;
	}


	/*==============================================================*/
	/*			  char_in_instr_ex			*/
	/*==============================================================*/

int32 char_in_instr_ex (DEVICE * devp, int32 pulse, int32 code, int32 AC, int32 delay)
	{
	UNIT *	unitp	= devp->units ;
	DIB  *	dibp	= devp->ctxt ;
	int32	iodata	= 0 ;				/* returned data (plus IO_TRACE_RESULT variable) */

	IO_TRACE_INST( TRC_CHAR_INST, TRC_CHAR_FP )
	iodata = (code == ioDIA)
			? unitp->buf & 0377
			: IObus ;
	IO_TRACE_RETURN_AC( TRC_CHAR_INST, TRC_CHAR_FP )
	switch (pulse)
	    {						/* decode IR<8:9> */
	  case iopS:					/* start */
		DEV_SET_BUSY( dibp->mask ) ;
		DEV_CLR_DONE( dibp->mask ) ;
		DEV_UPDATE_INTR ;
		if ( delay )
			{ sim_activate (unitp, delay) ; } /* activate unit */
		/* (optimize by testing for 0 wait time?) */
		break;

	  case iopC: 					/* clear */
		DEV_CLR_BUSY( dibp->mask ) ;
		DEV_CLR_DONE( dibp->mask ) ;
		DEV_UPDATE_INTR ;
		if ( delay )
			{ sim_cancel (unitp) ; }	/* deactivate unit */
		break;
	    }
	IO_TRACE_RESULT( TRC_CHAR_INST, TRC_CHAR_FP, iodata )
	return ( iodata ) ;
	}


	/*==============================================================*/
	/*			   char_in_instr			*/
	/*==============================================================*/

int32 char_in_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	/* for devices that want us to control queue invocations
	** (i.e. disk file or other high-speed FILE * input)
	*/
	return ( char_in_instr_ex(devp,pulse,code,AC,1 /* involve queue */ ) ) ;
	}


	/*==============================================================*/
	/*			  char_in_svc_ex			*/
	/*==============================================================*/

t_stat char_in_svc_ex (UNIT * unitp, int32 (*routine)(UNIT *), int32 retry)
	{
	DEVICE *devp	= unitp->dptr ;
	DIB *	dibp	= devp->ctxt ;
	FILE *	filep	= unitp->fileref ;
	int32	flags ;
	int32	t ;
	char *	p ;

	flags = unitp->flags ;				// get unit flags
	if ((flags & UNIT_ATT) == 0)			// is unit attached?
	    if (devp != &tti_dev)			// no - and not special TTI device
		{					// that may not require "attachment"
		return ( SCPE_OK ) ;			// nope - ignore the request
		}
	if (filep != NULL)
	    if ((flags & UNIT_ATT) == 0)		/* attached? */
		{ return ( IORETURN (unitp->STOPIOE, SCPE_UNATT) ) ; } // Nope!
	if ((t=char_ring_getc(unitp)) < 0)
		{
		// nothing in waiting in ring buffer,
		// check for input from file

		if (routine == NULL)
			{
			if ((t=getc(filep)) == EOF)
				{
				p = "%s I/O error\n" ;	// assume not EOF error
				if (feof(filep))	/* end of file? */
					{
					p = "%s end of file\n" ;
					if (! unitp->STOPIOE)
						{ return ( SCPE_OK ) ; }
					}
				return ( char_error(devp,p,filep) ) ;
				/* (do not update BUSY and DONE) */
				}
			}
		else
			{
			t = (*routine)(unitp) ;
			
			/* Return values
			**
			** SCPE_OK					no key ready
			** SCPE_STOP					interrupt key seen			
			** SCPE_BREAK					break key seen
			** SCPE_LOST
			** SCPE_KFLAG [| SCPE_BREAK] | character	key ready
			**
			** Note:
			**	SimH rev 3.7 does NOT set global 'stop_run' flag if 'interrupt'
			**	key seen,  SimH rev 4.x sets global 'stop_run' flag (!) if key seen.
			*/
			if (t < SCPE_KFLAG)
				{
				/* no character, error or special situation */
				if ( retry > 0 )
					{
					/* try again in a bit */
					sim_activate (unitp, retry) ;
					}
				return ( t ) ;		/* return special condition */
				}
			if (t == 0)			/* (account for various SimH quirks) */
				{
				t = -1 ;		/* no char or error? */
				}
			else if ( t & SCPE_BREAK )
				{
				t = 0 ;			/* what do we want do to here? */
				}
			}

		/* we should have common input indicator at this point */

		if (t >= 0)
			{
			// perform normal translations
			t = char_in_xlate (unitp, t) ;
			}
		if (t >= 0)
			{
			t = char_ring_getc (unitp) ;	// and get results
			//###	CHAR_CHECK_PARITY (unitp->flags,kar) ;
			//### is this needed?  Perhaps for D200 support purposes
			}
		}

	// if t < 0 then no character waiting yet but not EOF, so read another time
	//			(maybe something in ring buffer or something should be ignored)
	// if t >= 0 then we have valid character of some type

	if (t >= 0)
		{
		unitp->buf = t ;
		++(unitp->pos) ;
		if (TRC_CHAR_IN)
			{ char_trace(devp,t) ; }
		DEV_CLR_BUSY( dibp->mask ) ;		/* update BUSY and DONE */
		DEV_SET_DONE( dibp->mask ) ;
		DEV_UPDATE_INTR ;			/* update interrupts */
		}
	else if (retry > 0)
		{
		/* not EOF but maybe ignored character - try again in a bit */
		sim_activate (unitp, retry) ;		/* activate unit */
		}
	return ( SCPE_OK );
	}


	/*==============================================================*/
	/*			    char_in_svc				*/
	/*==============================================================*/

t_stat char_in_svc (UNIT * unitp)
	{
	return ( char_in_svc_ex(unitp,NULL,unitp->wait) ) ;
	}


	/*==============================================================*/
	/*			   char_in_reset			*/
	/*==============================================================*/

t_stat char_in_reset (DEVICE * devp, int32 poll)
	{
	UNIT *	unitp	= devp->units ;
	DIB  *	dibp	= devp->ctxt ;
	int32	r	= SCPE_OK ;

	if (char_ring_init(unitp) < 0)		/* (remove this sin later rev?) */
		{ r = SCPE_MEM ; }			/* return 'no memory' error */
	if (d200_init(unitp) < 0)			/* (remove this sin later rev?) */
		{ r = SCPE_MEM ; }			/* return 'no memory' error */
	DEV_CLR_BUSY( dibp->mask ) ;			/* clear device BUSY/DONE */
	DEV_CLR_DONE( dibp->mask ) ;
	DEV_UPDATE_INTR ;				/* update interrupts */
	if (poll >= 0)
		{ sim_activate (unitp,poll) ; }		/* activate unit */
	return ( r ) ;
	}



	/*==============================================================*/
	/*			      char_clear			*/
	/*==============================================================*/

t_stat char_clear (DEVICE * devp)
	{
	UNIT *	unitp	= devp->units ;
	DIB  *	dibp	= devp->ctxt ;
	int32	r	= SCPE_OK ;

	DEV_CLR_BUSY( dibp->mask ) ;			/* clear device BUSY/DONE */
	DEV_CLR_DONE( dibp->mask ) ;
	DEV_UPDATE_INTR ;				/* update interrupts */
	sim_cancel (unitp) ;				/* deactivate unit */
	if (char_ring_init(unitp) < 0)			/* (remove this sin later rev?) */
		{ r = SCPE_MEM ; }			/* return 'no memory' error */
	if (d200_init(unitp) < 0)			/* (remove this sin later rev?) */
		{ r = SCPE_MEM ; }			/* return 'no memory' error */
	return ( r ) ;
	}


	/*==============================================================*/
	/*			     char_reset				*/
	/*==============================================================*/

t_stat char_reset (DEVICE * devp)
	{
	UNIT *	unitp	= devp->units ;
	DIB  *	dibp	= devp->ctxt ;
	int32	r	= SCPE_OK ;

	if (char_ring_init(unitp) < 0)			/* (remove this sin later rev?) */
		{ r = SCPE_MEM ; }			/* return 'no memory' error */
	if (d200_init(unitp) < 0)			/* (remove this sin later rev?) */
		{ r = SCPE_MEM ; }			/* return 'no memory' error */
	DEV_CLR_BUSY( dibp->mask ) ;			/* clear device BUSY/DONE */
	DEV_CLR_DONE( dibp->mask ) ;
	DEV_UPDATE_INTR ;				/* update interrupts */
	sim_cancel (unitp) ;				/* deactivate unit */
	return ( r ) ;
	}


	/*==============================================================*/
	/*			     char_attach			*/
	/*==============================================================*/

t_stat char_attach (UNIT * unitp, CONST char * cptr)
	{
	t_stat	r ;
	
	if (unitp->flags & UNIT_DIS)			/* disabled? */
		{ return ( SCPE_UDIS ) ; }		/* yes - tell the caller */
	r = attach_unit(unitp, cptr) ;			/* attach */
	if (SCPE_OK == r)				/* error */
		{
		if (char_ring_init(unitp) < 0)
			{ r = SCPE_MEM ; }		/* return 'no memory' error */
		if (d200_init(unitp) < 0)
			{ r = SCPE_MEM ; }
		}
	return ( r ) ;
	}



	/*==============================================================*/
	/*			    char_set_par			*/
	/*==============================================================*/

t_stat char_set_par (UNIT * unitp, int32 val, CONST char * cptr, void * desc)
	{
	unitp->flags = (unitp->flags & ~UNIT_M_PAR) | val ;
	return (SCPE_OK);
	}


extern	UNIT	tti_unit ;
extern	UNIT	tto_unit ;
extern	UNIT	tti1_unit ;
extern	UNIT	tto1_unit ;


	/*==============================================================*/
	/*			   char_set_d200			*/
	/*==============================================================*/

t_stat char_set_d200 (UNIT * unitp, int32 val, CONST char * cptr, void * desc)
	{
	UNIT *	p1 ;
	UNIT *	p2 ;

	p1 = unitp ;
	p2 = unitp ;

	if ((unitp == &tti_unit) || (unitp == &tto_unit))
		{
		p1 = &tti_unit ;		// TTY
		p2 = &tto_unit ;
		}
	else if ((unitp == &tti1_unit) || (unitp == &tto1_unit))
		{
		p1 = &tti1_unit ;		// TTY1
		p2 = &tto1_unit ;
		}
	// else test for MUX units?
	else
		{
		// now support MUX lines
		// return ( SCPE_ARG ) ;
		}
	p1->flags = (p1->flags & ~UNIT_D200) | val ;
	p2->flags = (p2->flags & ~UNIT_D200) | val ;
	return ( SCPE_OK ) ;
	}

	/*==============================================================*/
	/*			       pio_reset			*/
	/*==============================================================*/

t_stat pio_reset (DEVICE * devp)
	{
	DIB *	dibp	= devp->ctxt ;

	//### update... if device is busy then cancel queued event
	sim_cancel (devp->units) ;			/* cancel any activity */
	DEV_CLR_BUSY( dibp->mask ) ;			/* clear BUSY */
	DEV_CLR_DONE( dibp->mask ) ;			/* clear DONE */
	DEV_UPDATE_INTR ;				/* update interrupts */
	return ( SCPE_OK ) ;
	}


	/*==============================================================*/
	/*			      pio_attach			*/
	/*==============================================================*/

t_stat pio_attach (UNIT * unitp, CONST char * cptr)
	{
	t_stat	r ;
	
	if (PIO_UNIT_FLAGS & UNIT_DIS)			/* disabled? */
		{ return ( SCPE_UDIS ) ; }		/* yes - tell the caller */

	/* if PTP paper tape special output,
	** print header to device/file
	*/
	//### if already attached... error or detach current file and attach new file?
	// if bufferable, get file size, set unitp->capac, dev inc = 1
	r = attach_unit(unitp, cptr) ;			/* common attach */
	if (SCPE_OK == r)				/* set any initial file offset for svc to handle */
		{ PIO_UNIT_LAST_POS = PIO_UNIT_OFFSET ; } /* ('attach_unit()' clears PIO_POS) */
	return ( r ) ;
	}


	/*==============================================================*/
	/*			      pio_detach			*/
	/*==============================================================*/

t_stat pio_detach (UNIT * unitp)
	{
	/* if PTP paper tape special output,
	** print trailer to device/file
	*/
	CLR_BITS( PIO_UNIT_FLAGS, (UNIT_MUSTBUF) ) ;	/* clear 'must buffer' flag, retain 'may buffer' UNIT_BUFABLE flag */
	return ( detach_unit(unitp) ) ;			/* common detach code */
	}


		/*----------------------------------------------*/
		/*		  pio_gen_parity		*/
		/*----------------------------------------------*/

	static int32 pio_gen_parity (int32 flags, int32 kar)
		{
		static int32	nibble_even_parity = 0x699600 ;   /* bit array indicating the even parity for each index (offset by 8) */

		kar = kar & 0177 ;			/* insure we are 7 bits */
		if ((flags & UNIT_M_PAR) == UNIT_EVEN)
			{ kar |= ((  (nibble_even_parity >> ((kar & 0xF) + 1)) ^ (nibble_even_parity >> (((kar >> 4) & 0xF) + 1))) & 0x80) ; }
		else if ((flags & UNIT_M_PAR) == UNIT_ODD)
			{ kar |= ((~((nibble_even_parity >> ((kar & 0xF) + 1)) ^ (nibble_even_parity >> (((kar >> 4) & 0xF) + 1)))) & 0x80) ; }
		else if ((flags & UNIT_M_PAR) == UNIT_MARK)
			{ kar = kar | 0200 ; }
		return ( kar ) ;
		}


		/*----------------------------------------------*/
		/*		  char_xlate_7bit		*/
		/*----------------------------------------------*/

	static int32 pio_xlate_7bit (UNIT * unitp, int32 kar)
		{
		int32	flags ;

		/* return:	  -1	ignore this character
		**		>= 0	translated character, parity as required,
		**			NOT stuffed into buffer
		**
		** ?Add flags mask in future rev?:
		**
		**	UNIT_UC | UNIT_BS | UNIT_SWAP | UNIT_NONULL | UNIT_NOLF | UNIT_NOCR | UNIT_NORUB | UNIT_CRBLF | UNIT_M_PAR | UNIT_LFACR | UNIT_LFCR | UNIT_CRLF
		**
		**	UNIT_DASHER not checked in here
		**
		**	(code left unoptimized for clarity)
		**
		**	1) test ignore <NUL>, <LF>, <CR>, <RUB>
		**	2) convert LC-->UC, <LF> --> <CR>, <CR> --> <LF>, <BS> --> <RUB> next priority
		**	3) generate any requested parity bit value
		*/

		flags = PIO_UNIT_FLAGS ;
		kar   = kar & 0177 ;					//---  ignored characters:
		if (	   (( 000 == kar) && (flags & UNIT_NONULL))	//    <NUL>
			|| (( 012 == kar) && (flags & UNIT_NOLF))	//    <LF>
			|| (( 015 == kar) && (flags & UNIT_NOCR))	//    <CR>
			|| ((0177 == kar) && (flags & UNIT_NORUB))	//    <RUB>
		   )
			{ kar = -1 ; }					// ignore this character (!)

		if ((flags & UNIT_UC) && islower(kar))
			{ kar = toupper(kar) ; }		// lower ---> upper case
		else if ((012 == kar) && (flags & UNIT_LFCR /* | UNIT_SWAP */))
			{ kar = 015 ; }				// <LF> ---> <CR>
		else if ((015 == kar) && (flags & UNIT_CRLF))
			{ kar = 012 ; }				// <CR> ---> <LF>
		else if ((010 == kar) && (flags & UNIT_BS))
			{ kar = 0177 ; }			// <BS> ---> <RUB> 

		//### the following code should have been caught above...
		//### but the external user interface may have to be "adjusted"...

		if (flags & UNIT_SWAP)				//--- swapped characters
		    if (015 == kar)
			{ kar = 012 ; }				// swap <CR> <---> <LF>
		    else if (012 == kar)
			{ kar = 015 ; }				// swap <LF> <---> <CR>

		if ((flags & UNIT_M_PAR) != UNIT_PAR_SPACE)
			{ kar = pio_gen_parity( flags, kar ) ; } // generate desired parity bit value

		return ( kar ) ;
		}


	/*==============================================================*/
	/*			      pio_svc_in			*/
	/*==============================================================*/

t_stat pio_svc_in (UNIT * unitp)
	{
	DEVICE *devp	= unitp->dptr ;
	DIB *	dibp	= devp->ctxt ;
	int32   kar ;

	if (! (PIO_UNIT_FLAGS & UNIT_ATT))		/* attached? */
		{ return ( IORETURN(PIO_UNIT_STOPIOE, SCPE_UNATT) ) ; }
	if (PIO_UNIT_LAST_POS != PIO_UNIT_POS)
		{
		// change file position to match [new?] PIO_UNIT_POS
		// (may be from initial file offset or from user [re]setting)
		//
		// Note PIO_UNIT_POS will show next file position to be read in this case,
		// not the number of bytes read.

		if (fseek(PIO_UNIT_FILE_REF, 0, SEEK_SET))
			{
			sim_messagef (SCPE_IERR, "%s: pio_svc_in() seek(%ld) error: %s \n", devp->name, (long)PIO_UNIT_POS, strerror (errno)) ;
			sim_messagef (SCPE_IERR, "File: %s,  Line: %d. \n", __FILE__, __LINE__ ) ;
			return (SCPE_IERR) ;
			}
		PIO_UNIT_LAST_POS = PIO_UNIT_POS ;
		}
	for ( ; ; )
		{
		if ((kar = getc(PIO_UNIT_FILE_REF)) == EOF)
			{	/* end of file? */
			if (feof(PIO_UNIT_FILE_REF))
				{
				if (PIO_UNIT_STOPIOE)
					{ sim_printf("%s end of file\n",devp->name) ; }
				else
					{ return ( PIO_UNIT_BREAK ) ; }
				}
			else
				{ /* sim_perror */ sim_printf ("%s I/O error",devp->name) ; }
			clearerr (PIO_UNIT_FILE_REF) ;
			return ( SCPE_IOERR ) ;
			}
		kar = kar & 0377 ;				// assume 8 bit data
		if (PIO_UNIT_FLAGS & UNIT_8B)
				{ PIO_UNIT_BUFFR = kar ; break ; } // yup - we've got our guy
		if ((kar=pio_xlate_7bit(unitp,kar)) >= 0)
				{ PIO_UNIT_BUFFR = kar ; break ; } // any 7-bit translation ok
		PIO_UNIT_LAST_POS = ++(PIO_UNIT_POS) ;	// indicate updated file position
							// (not necessarily actual # bytes read)
		}
	DEV_CLR_BUSY( dibp->mask ) ;			/* clear BUSY */
	DEV_SET_DONE( dibp->mask ) ;			/* set   DONE */
	DEV_UPDATE_INTR ;				/* update interrupts */
	PIO_UNIT_LAST_POS = ++(PIO_UNIT_POS) ;	// indicate updated file position
	// test for instruction break (PIO_BREAK) here
	return ( PIO_UNIT_BREAK ) ;
	}


/*
** (may need to expand if/when special DG I/O ports supported
**  which use DIB for status bits)
*/

	/*==============================================================*/
	/*			     pio_instr_in			*/
	/*==============================================================*/

int32 pio_instr_in (DEVICE * devp, int32 pulse, int32 code, int32 AC )
	{
	UNIT *	unitp	= devp->units ;
	DIB  *	dibp	= devp->ctxt ;
	uint32	iodata	= IObus ;			/* default returned data is I/O bus noise(!) */
	uint32	result	= PIO_UNIT_BREAK ;		/* return SimH status: instruction break or SCPE_OK */

	IO_TRACE_INST( TRC_PIO_INST, TRC_PIO_FP )
	if (code == ioDIA)
		{					/* get input buffer data */
		iodata = PIO_UNIT_BUFFR & 0377 ;
		if ((TRC_PIO_INPUT) && (! TRC_PIO_INST))
			{				/* do any input tracing wanted */
			IO_TRACE_INST( 1, TRC_PIO_FP )
			IO_TRACE_RESULT( 1, TRC_PIO_FP, iodata )
			}
		}
	IO_TRACE_RETURN_AC( TRC_PIO_INST, TRC_PIO_FP )
	switch (pulse)
		{					/* decode IR<8:9> */
	  case iopS:					/* start */
		DEV_SET_BUSY( dibp->mask ) ;
		DEV_CLR_DONE( dibp->mask ) ;
		DEV_UPDATE_INTR ;
		if (! (PIO_UNIT_FLAGS & UNIT_ATT))	/* if not attached - return user-defined status [may be STOPIOE] */
			{ result = PIO_UNIT_STOPIOE ; break ; }
		sim_activate (unitp, PIO_UNIT_DELAY) ;
		/* activate unit in all cases */
		/* (delay ignored if already queued) */
		/* (optimize by testing for 0 wait time?) */
		//## if (PIO_UNIT_DELAY)
		//## 	{ sim_activate (unitp, PIO_UNIT_DELAY) ; } /* activate unit */
		//## else
		//## 	{ (*unitp->action)(unitp) ; }	/* output now - no delay! */
		//## <result should be returned though>
		break;

	  case iopC: 					/* clear */
		if (DEV_IS_BUSY(dibp->mask))		/* if device busy... */
			{ sim_cancel (unitp) ; }	/* deactivate unit */
		DEV_CLR_BUSY( dibp->mask ) ;		/* clear BUSY */
		DEV_CLR_DONE( dibp->mask ) ;		/* clear DONE */
		DEV_UPDATE_INTR ;			/* update interrupts */
		break;
		}
	result = IO_RETURN(result, iodata) ;		/* return SimH result and possible device data */
	IO_TRACE_RESULT( TRC_PIO_INST, TRC_PIO_FP, result )
	return ( result ) ;
	}


	/*==============================================================*/
	/*			      pio_svc_out			*/
	/*==============================================================*/

t_stat pio_svc_out (UNIT * unitp)
	{
	DEVICE *devp	= unitp->dptr ;
	DIB *	dibp	= devp->ctxt ;
	uint32	result	= PIO_UNIT_BREAK ;	/* return SimH status: instruction break or SCPE_OK */

	if ((PIO_UNIT_FLAGS & UNIT_ATT) == 0)		/* attached? */
		{ return ( IORETURN(PIO_UNIT_STOPIOE, SCPE_UNATT) ) ; }
	if (PIO_UNIT_LAST_POS != PIO_UNIT_POS)
		{
		// change file position to match [new?] PIO_UNIT_POS
		// (may be from initial file offset or from user [re]setting)
		//
		// Note PIO_UNIT_POS will show next file position to be read in this case,
		// not the number of bytes read.

		if (fseek(PIO_UNIT_FILE_REF, 0, SEEK_SET))
			{
			sim_messagef (SCPE_IERR, "%s: pio_svc_in() seek(%ld) error: %s \n", devp->name, (long)PIO_UNIT_POS, strerror (errno)) ;
			sim_messagef (SCPE_IERR, "File: %s,  Line: %d. \n", __FILE__, __LINE__ ) ;
			return (SCPE_IERR) ;
			}
		PIO_UNIT_LAST_POS = PIO_UNIT_POS ;
		}
	if (PIO_UNIT_BUFFR >= 0)
		{

//$$$ paper tape emulation option: visual paper tape output
//$$$
//$$$			   | O O O O O . O O O |
//$$$			   | O O O O O . O O O |
//$$$			   | O O O O O . O O O |
//$$$
//$$$		if (fprintf( PIO_UNIT_FILE_REF,
//$$$			"   | %c %c %c %c %c . %c %c %c | \r\n",
//$$$			(PIO_UNIT_BUFFR & 0x80) ? 'O' : ' ',
//$$$			(PIO_UNIT_BUFFR & 0x40) ? 'O' : ' ',
//$$$			(PIO_UNIT_BUFFR & 0x20) ? 'O' : ' ',
//$$$			(PIO_UNIT_BUFFR & 0x10) ? 'O' : ' ',
//$$$			(PIO_UNIT_BUFFR & 0x08) ? 'O' : ' ',
//$$$			(PIO_UNIT_BUFFR & 0x04) ? 'O' : ' ',
//$$$			(PIO_UNIT_BUFFR & 0x02) ? 'O' : ' ',
//$$$			(PIO_UNIT_BUFFR & 0x01) ? 'O' : ' '
//$$$		    ) == EOF)
//$$$			{
//$$$			}

//$$$ paper tape emulation option: hex value output
//$$$
//$$$		if (fprintf(PIO_UNIT_FILE_REF,"  0x02X \r\n", (PIO_UNIT_BUFFR & 0xFF)) == EOF)
//$$$			{
//$$$			}

//$$$ PTR can have complementary input options:
//$$$
//$$$ if binary input
//$$$	perform standard binary input
//$$$ else
//$$$	perform text input
//$$$		read line
//$$$		if first char is '|'
//$$$			assume visual paper tape output [input] format
//$$$		else
//$$$			assume number [0x, 0b, decimal]
//$$$		let comments exist after visual/number text

		if (putc(PIO_UNIT_BUFFR, PIO_UNIT_FILE_REF) == EOF)
			{
			sim_messagef (SCPE_IERR, "%s: I/O error: %s \n", devp->name, strerror(errno)) ;
		//###	sim_messagef (SCPE_IERR, "File: %s,  Line: %d. \n", __FILE__, __LINE__ ) ;
			clearerr (PIO_UNIT_FILE_REF) ;
			return ( SCPE_IOERR ) ;
			}
		PIO_UNIT_LAST_POS = ++(PIO_UNIT_POS) ;
		}
	DEV_CLR_BUSY( dibp->mask ) ;			/* clear BUSY */
	DEV_SET_DONE( dibp->mask ) ;			/* set   DONE */
	DEV_UPDATE_INTR ;				/* update interrupts */
	return ( PIO_UNIT_BREAK ) ;
	}

/*
	character in/out device common handler ["parallel" I/O device?]

		PTP  PLT  TTO2/3/...
		PTR       TTI2/3/...

		?DPI/DPO? [16-bit parallel?] Really needed?
		?Finnegan 16-bit parallel comm board?


	Device driver levels

	Controller [hardware level]
		BZ
		DN
		DATA [DATUM?] (8-bit parallel [,12/16-bit parallel too?])
		Mask bit(s)
		Masked
		[INTR]

	device [device level]
		time/delay

	options/emulation control
		7-bit translations
		parity test/generation
		memory-buffered I/O
		specialized I/O (visualized I/O, etc.?)
		debug/trace options
		exceptional condition break options

	device must be enabled in order to ATTACH/DETACH
	if disabled, do we get notified so we can DETACH any existing file?
	should ATTACH DETACH any existing ATTACHED file before ATTACHING new file?
	how to handle instructions to enabled but non-attached device?

*/

	/*==============================================================*/
	/*			     pio_instr_out			*/
	/*==============================================================*/

int32 pio_instr_out (DEVICE * devp, int32 pulse, int32 code, int32 AC )
	{
	UNIT *	unitp	= devp->units ;
	DIB  *	dibp	= devp->ctxt ;
	uint32	result	= PIO_UNIT_BREAK ;	/* return SimH status: instruction break or SCPE_OK */

	IO_TRACE_INST( TRC_PIO_INST, TRC_PIO_FP )
	if (code == ioDOA)
		{ PIO_UNIT_BUFFR = AC & 0377 ; }	/* set output buffer data */
	IO_TRACE_RETURN_AC( TRC_PIO_INST, TRC_PIO_FP )
	switch (pulse)
		{					/* decode IR<8:9> */
	  case iopS:					/* start */
		DEV_SET_BUSY( dibp->mask ) ;
		DEV_CLR_DONE( dibp->mask ) ;
		DEV_UPDATE_INTR ;
		if (! (PIO_UNIT_FLAGS & UNIT_ATT))	/* if not attached - return user-defined status [may be STOPIOE] */
			{ result = PIO_UNIT_STOPIOE ; break ; }
		if (! (PIO_UNIT_FLAGS & UNIT_8B))	/* possible 7-bit translation? */
			{ PIO_UNIT_BUFFR = pio_xlate_7bit(unitp,PIO_UNIT_BUFFR) ; }
			/* (char may be -1 indicating it should be ignored by svc output code) */
			//### if -1, then this code may need to be modified, eh?
		if ((TRC_PIO_OUTPUT) && (! TRC_PIO_INST))
			{ IO_TRACE_INST( 1, TRC_PIO_FP ) }

	//%%%	if (PIO_UNIT_DELAY == 0)
	//%%%		{ (*unitp->action)(unitp) ; }	/* output now - no delay! */
	//%%%	else
	//%%%		{ sim_activate (unitp, PIO_UNIT_DELAY) ; } /* activate unit */

		sim_activate (unitp, PIO_UNIT_DELAY) ;
		/* activate unit in all cases */
		/* (delay ignored if already queued) */
		/* (optimize by testing for 0 wait time?) */
		break;

	  case iopC: 					/* clear */
		if (DEV_IS_BUSY(dibp->mask))		/* if device busy... */
			{ sim_cancel (unitp) ; }	/* deactivate unit */
		DEV_CLR_BUSY( dibp->mask ) ;		/* clear BUSY */
		DEV_CLR_DONE( dibp->mask ) ;		/* clear DONE */
		DEV_UPDATE_INTR ;			/* update interrupts */
		break;
		}
	result = IO_RETURN(result, IObus) ;		/* return SimH result and undriven I/O bus "noise" value */
	IO_TRACE_RESULT( TRC_PIO_INST, TRC_PIO_FP, result )
	return ( result ) ;
	}


/************************************************************************/
/*			end of NOVA_CHAR.C				*/
/************************************************************************/
