/************************************************************************/
/*                                                                      */
/*                          N O V A _ D 2 0 0 . C                       */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2023, Wild Hare Computer Systems, Inc.,           */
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

#define	_NOVA_D200_C_

#include "nova_defs.h"

#include "nova_char.h"
#include "nova_cpu.h"
#include "nova_d200.h"

/*

To Do:
	- copyright
	- Win 10 test
	- Linux Pi test
	- Linux x86 test
	- ALM/QTY integration
	- remote/TELNET test
	- color support
	- configuration options
	- graphics characters (for Maze?)
	- self test
	- F12-F15
	- other F-key alternatives/options
	- read cursor address
	- ?push/pop cursor address?
	- d200_pchar remove D200_INFO_PTR init, return -1 if not set up
	- 

Notes:
	. Double <ESC> needed to return single <ESC> to caller
	  (no input character timing done by this module)
*/


/*
			D200 Display Character Codes
			----------------------------

	Display Commands	Roll Enable		<022>
				Roll Disable		<023>
				Erase End-Of-Line	<013>		<ESC>[K
				Erase Page		<014>		<ESC>[1;1H<ESC>[2J
				Enable Blink		<003>		<ESC>[5m
				Disable Blink		<004>

	Cursor Position		Carriage Return 	<015>
				New Line		<012>
				Cursor Up		<027>
				Cursor Right		<030>
				Cursor Left		<031>
				Cursor Down		<032>
				Home			<010>		<ESC>[1;1H
				Write Cursor Address	<020> <x> <y>	x = 0..79, y = 0..23,
				Read Cursor Address	<005>		response is <037><x><y>

	Character Attributes	Start Blink		<016>
				End   Blink		<017>
				Start Dim		<034>
				End   Dim		<035>
				Start Underscore	<024>		<ESC>[4m
				End   Underscore	<025>
				Start Reverse Video	<036> <104>	<ESC>[7m
							<026>  (D210 and later?)
				End   Reverse Video	<036> <105>
							<022>  (D210 and later?)

	Terminal ID/Diag's	Model Report Request	<036> <103>	response is <037><157><043><041><XXX><YYY>
				Enter Remote Test	<036> <101>
				Exit  Remote Test	<036> <102>

	Miscellaneous		Bell			<007>
				Print			<021>
				Print Form		<001>



			D200 Keyboard Character Codes
			------------------------------

	Cursor			Cursor Up		<027>
				Cursor Right		<030>
				Cursor Left		<031>
				Cursor Down		<032>
				Home			<010>

	function keys		Whoa, lotsa codes!


	retain video color (for reverse video)
*/


		/*  Windows 10 ANSI keycode definitions */

	/*--------------------------------------------------------------*/
	/*			 ansi_2_dg_kbd				*/
	/*--------------------------------------------------------------*/

XLT_ENTRY ansi_2_dg_kbd [] =
	{
	//    ANSI		    DG			   Description
	//  ----------		  ------		   ------------
	  { "\033\033"		, "\033"	}	// ESCape
	, { "\033[A"		, "\027"	}	// Up Arrow 
	, { "\033[B"		, "\032"	}	// Down Arrow 
 	, { "\033[C"		, "\030"	}	// Right Arrow
	, { "\033[D"		, "\031"	}	// Left Arrow 
	, { "\033[H"		, NULL		}	// home
	, { "\033[F"		, NULL		}	// end

//$$$	print?
//$$$	C1 - C4?

	, { "\033OP"		, "\036\161"	}	// F1
	, { "\033OQ"		, "\036\162"	}	// F2
	, { "\033OR"		, "\036\163"	}	// F3
	, { "\033OS"		, "\036\164"	}	// F4
	, { "\033[15~"		, "\036\165"	}	// F5
	, { "\033[17~"		, "\036\166"	}	// F6
	, { "\033[18~"		, "\036\167"	}	// F7
	, { "\033[19~"		, "\036\170"	}	// F8
	, { "\033[20~"		, "\036\171"	}	// F9
	, { "\033[21~"		, "\036\172"	}	// F10
	, { "\033[23~"		, "\036\173"	}	// F11
	, { "\033[24~"		, "\036\174"	}	// F12

	, { "\033[1;2P"		, "\036\141"	}	// Shift + F1 
	, { "\033[1;2Q"		, "\036\142"	}	// Shift + F2 
	, { "\033[1;2R"		, "\036\143"	}	// Shift + F3 
	, { "\033[1;2S"		, "\036\144"	}	// Shift + F4 
	, { "\033[15;2~"	, "\036\145"	}	// Shift + F5 
	, { "\033[17;2~"	, "\036\146"	}	// Shift + F6 
	, { "\033[18;2~"	, "\036\147"	}	// Shift + F7 
	, { "\033[19;2~"	, "\036\150"	}	// Shift + F8 
	, { "\033[20;2~"	, "\036\151"	}	// Shift + F9 
	, { "\033[21;2~"	, "\036\152"	}	// Shift + F10 
	, { "\033[23;2~"	, "\036\153"	}	// Shift + F11 
	, { "\033[24;2~"	, "\036\154"	}	// Shift + F12 

	, { "\033[1;5P"		, "\036\061"	}	// Ctrl + F1 
	, { "\033[1;5Q"		, "\036\062"	}	// Ctrl + F2 
	, { "\033[1;5R"		, "\036\063"	}	// Ctrl + F3 
	, { "\033[1;5S"		, "\036\064"	}	// Ctrl + F4 
	, { "\033[15;5~"	, "\036\065"	}	// Ctrl + F5 
	, { "\033[17;5~"	, "\036\066"	}	// Ctrl + F6 
	, { "\033[18;5~"	, "\036\067"	}	// Ctrl + F7 
	, { "\033[19;5~"	, "\036\070"	}	// Ctrl + F8 
	, { "\033[20;5~"	, "\036\071"	}	// Ctrl + F9 
	, { "\033[21;5~"	, "\036\072"	}	// Ctrl + F10 
	, { "\033[23;5~"	, "\036\073"	}	// Ctrl + F11 
	, { "\033[24;5~"	, "\036\074"	}	// Ctrl + F12 

	, { "\033[1;6P"		, "\036\041"	}	// Ctrl + Shift + F1 
	, { "\033[1;6Q"		, "\036\041"	}	// Ctrl + Shift + F2 
	, { "\033[1;6R"		, "\036\041"	}	// Ctrl + Shift + F3 
	, { "\033[1;6S"		, "\036\041"	}	// Ctrl + Shift + F4 
	, { "\033[15;6~"	, "\036\041"	}	// Ctrl + Shift + F5 
	, { "\033[17;6~"	, "\036\041"	}	// Ctrl + Shift + F6 
	, { "\033[18;6~"	, "\036\041"	}	// Ctrl + Shift + F7 
	, { "\033[19;6~"	, "\036\041"	}	// Ctrl + Shift + F8 
	, { "\033[20;6~"	, "\036\041"	}	// Ctrl + Shift + F9 
	, { "\033[21;6~"	, "\036\041"	}	// Ctrl + Shift + F10 
	, { "\033[23;6~"	, "\036\041"	}	// Ctrl + Shift + F11 
	, { "\033[24;6~"	, "\036\041"	}	// Ctrl + Shift + F12 

	, {  NULL		, NULL		}	// <end of table>
	} ;


/*
**	delta entry >= 1000 = absolute address + 1000
*/

	/*--------------------------------------------------------------*/
	/*			 dg_2_ansi_dsp				*/
	/*--------------------------------------------------------------*/

DG_2_ANSI_XLT	dg_dsp_xlt[] =
	{
	  { NULL		, D200_M_NORM	,      0,      0	}	// <000> <NUL>
	, { NULL		, D200_M_NORM	,      0,      0	}	// <001> print form
	, { "\033[27m"		, D200_M_NORM	,      0,      0	}	// <002> reverse video off (D210 and later?)
	, { NULL		, D200_M_NORM	,      0,      0	}	// <003> blink enable
	, { NULL		, D200_M_NORM	,      0,      0	}	// <004> blink disable
	, { NULL		, D200_M_NORM	,      0,      0	}	// <005> read cursor address
	, { NULL		, D200_M_NORM	,      0,      0	}	// <006> <006>
	, { "\007"		, D200_M_NORM	,      0,      0	}	// <007> bell
	, { "\033[1;1H"		, D200_M_NORM	,   1000,   1000	}	// <010> cursor home		: col = row = 0 ;
	, { NULL		, D200_M_NORM	,      0,      0	}	// <011> <011>
	, { "\015\012"		, D200_M_NORM	,      0,      1	}	// <012> line feed (new line)	: col = 1 ; if ( ++row > 24 ) row = 1 ; ?
	, { "\033[K"		, D200_M_NORM	,      0,      0	}	// <013> erase to end-of-line
	, { "\033[1;25;24;27m\033[1;1H\033[2J"					// <014> erase screen 		: col = row = 0 ;
				, D200_M_NORM	,   1000,   1000	}	//	(turns off dim, blink, underscore, reverse video)
	, { "\015"		, D200_M_NORM	,   1000,      0	}	// <015> carriage return	: col = 1
	, { "\033[5m"		, D200_M_NORM	,      0,      0	}	// <016> blink start
	, { "\033[25m"		, D200_M_NORM	,      0,      0	}	// <017> blink end
	, { NULL		, D200_M_CURS1	,      0,      0	}	// <020> write cursor address	: col = 1st char ; row = 2nd char ;
	, { NULL		, D200_M_NORM	,      0,      0	}	// <021> print
	, { NULL		, D200_M_NORM	,      0,      0	}	// <022> roll enable
	, { NULL		, D200_M_NORM	,      0,      0	}	// <023> roll disable
	, { "\033[4m"		, D200_M_NORM	,      0,      0	}	// <024> underscore on
	, { "\033[24m"		, D200_M_NORM	,      0,      0	}	// <025> underscore off
	, { "\033[7m"		, D200_M_NORM	,      0,      0	}	// <026> reverse video on (D210 and later?)
	, { "\033[A"		, D200_M_NORM	,      0,     -1	}	// <027> cursor up		: if ( --row <  1 ) { row = 24 ; }
	, { "\033[C"		, D200_M_NORM	,      1,      0	}	// <030> cursor right		: if ( ++col > 80 ) { col =  1 ; if ( ++row > 24 ) row =  1 ; }
	, { "\033[D"		, D200_M_NORM	,     -1,      0	}	// <031> cursor left		: if ( --col <  1 ) { col = 80 ; if ( --row <  1 ) row = 24 ; }
	, { "\033[B"		, D200_M_NORM	,      0,      1	}	// <032> cursor down		: if ( ++row > 24 ) { row =  1 ; }
	, { NULL		, D200_M_NORM	,      0,      0	}	// <033> <033>
	, { "\033[22m"		, D200_M_NORM	,      0,      0	}	// <034> dim on
	, { "\033[1m"		, D200_M_NORM	,      0,      0	}	// <035> dim off
	, { NULL		, D200_M_SPCL	,      0,      0	}	// <036> special function lead-in
	, { NULL		, D200_M_NORM	,      0,      0	}	// <037>

	/* additional capabilities accessed by specific code (rather than by 'kar's value) */

	, { "\033[7m"		, D200_M_NORM	,      0,      0	}	// <040> reverse video on
	, { "\033[27m"		, D200_M_NORM	,      0,      0	}	// <041> reverse video off
	} ;



		/*--------------------------------------*/
		/*	     d200_stuff_string		*/
		/*--------------------------------------*/

	static int32 d200_stuff_string (UNIT * unitp, char * p)
		{
		/* return:	 1 = success
		**		-1 = input buffer is full(!)
		**
		**  		parity is generate as defined by UNIT_PAR option
		*/
		for ( ; *p != '\0' ; ++p )			// stuff input codes or translation codes into ring buffer
		    if ( char_ring_putc(unitp,char_gen_parity(unitp->flags,*p)) < 0 )
			{ return ( -1 ) ; }
		return ( 1 ) ;
		}


	/*==============================================================*/
	/*			     d200_putc				*/
	/*==============================================================*/

int32 d200_putc (UNIT * unitp, int32 kar)
	{
	XLT_ENTRY *	p ;
	char *		d ;
	XLT_INFO *	xltp ;

	/*  return:	 1	character added to ring buffer, no match
	**		 0	partial match so far, need more characters to match
	**		-1	ring buffer full while saving character
	**
	** Note: code is unoptimized - testing logic performance could be substatially improved
	**	with in-line code and sorted match table entries
	*/

	xltp = D200_INFO_PTR ;				// grab the D200 table pointer
	if ( (XLT_STRNG_SZ - 1) <= xltp->in_cnt)	// input code sequence too long?
		{ return ( -1 ) ; }			// yup - return error to caller
	xltp->in_strng[(xltp->in_cnt)++] = kar & 0177 ;	// use 7=bit testing against match strings
	xltp->in_strng[xltp->in_cnt    ] = '\0' ;	// terminate new string
	d = &xltp->in_strng[0] ;			// point to first character of input sequence
	for (p=xltp->in_match ; p->mtch != NULL ; ++p)	// search table for match
	    if (strncmp(p->mtch,d,xltp->in_cnt) == 0)	// compare input string and match string
		{
		if ( p->mtch[xltp->in_cnt] != 0 )	// strings match so far - more characters to match?
			{ return ( 0 ) ; }		// yes - tell caller we want more, more, more! 
		xltp->in_cnt = 0 ;			// no  - we have complete match
		if ( (d=p->trans) == NULL )		// translation defined for us?
			{
			xltp->in_cnt = 0 ;		// reset input count
			return ( 0 ) ;			// ignore (eat) the match
			}
		break ;					// let common code below stuff the ring buffer
		}
	// no match found - put all characters seen so far into the input ring buffer
	xltp->in_cnt = 0 ;				// reset input count
	return ( d200_stuff_string(unitp,d) ) ;		// stuff codes into ring buffer and return
	}


	/*==============================================================*/
	/*			     d200_getc				*/
	/*==============================================================*/

int32 d200_getc (UNIT * unitp)
	{
	/*	    -1	no character(s) in buffer
	**	0..255	[next] character from buffer
	*/
	return ( char_ring_getc(unitp) ) ;
	}


	/*==============================================================*/
	/*			  d200_kbd_normal			*/
	/*==============================================================*/

int32 d200_kbd_normal (UNIT * unitp)
	{
	XLT_INFO *	xltp ;

	if ( (xltp=D200_INFO_PTR) == NULL )
		{ return ( 1 ) ; }
	return ( (xltp->in_cnt) ? 0 : 1 ) ;
	}


	/*==============================================================*/
	/*			  d200_dsp_normal			*/
	/*==============================================================*/

int32 d200_dsp_normal (UNIT * unitp)
	{
	XLT_INFO *	xltp ;

	if ( (xltp=D200_INFO_PTR) == NULL )
		{ return ( 1 ) ; }
	return ( (D200_OUT_MODE == D200_M_NORM) ? 1 : 0 ) ;
	}


	/*==============================================================*/
	/*			     d200_pchar				*/
	/*==============================================================*/

int32 d200_pchar (UNIT * unitp, int32 kar)
	{
	XLT_INFO *	xltp ;
	int32		cnt ;
	char *		p ;
	DG_2_ANSI_XLT *	x ;
	int		deltaX ;
	int		deltaY ;
	char		buffp[ 40 ] ; 

	/*	return # characters added to buffer to print
	**		  0 = no characters put into ring buffer
	**		> 0 = count of character(s) put into ring buffer
	*/
	cnt	= 0 ;				// assume no characters output
	p	= NULL ;			// assume no translation string
	kar	= kar & 0177 ;			// make sure we have clean 7-bit value
	xltp	= D200_INFO_PTR ;		// (quicker table access via this pointer and macros)
	switch ( D200_OUT_MODE )
	    {
	case D200_M_NORM:
		{
		if ( kar < 040 )		// if special DG function code...
			{
			x	= &dg_dsp_xlt[ kar ] ;
			p	= x->target ;
			deltaX	= x->inc_col ;
			deltaY	= x->inc_row ;
			D200_OUT_MODE = x->next ;
			}
		else
			{
			cnt	= 1 ;		// output character
			deltaX	= 1 ;		// assume we output character
			deltaY	= 0 ;		// but not move to next row
			}
		if ( deltaX )
			{
			if ( deltaX > 1000 )
				{
				D200_COL = deltaX - 1000 ;
				}
			else
				{
				D200_COL = D200_COL + deltaX ;
				if (D200_COL > D200_COL_MAX)
					{
					D200_COL = 1 ;
					D200_ROW++;
					if (D200_ROW > D200_ROW_MAX)
						D200_ROW = 1;
					}   
				else if (D200_COL < 1)
					{
					D200_COL = D200_COL_MAX ;
					D200_ROW-- ;
					if (D200_ROW < 1)
						D200_ROW = D200_ROW_MAX ;
					}
				}
			}
		if ( deltaY )
			{
			if ( deltaY > 1000 )
				{
				D200_ROW = deltaY - 1000 ;
				}
			else
				{
				D200_ROW = D200_ROW + deltaY ;
				if (D200_ROW > D200_ROW_MAX)
					{
					D200_ROW = 1 ;
					}   
				else if (D200_ROW < 1)
					{
					D200_ROW = D200_ROW_MAX ;
					}
				}
			}
		}
		break ;
        
	case D200_M_CURS1:
		D200_OUT_MODE = D200_M_CURS2 ;
		D200_COL  = kar % D200_COL_MAX ;
		// modulo 80 (or 79) or compressed mode (132/133?)
		break ;
        
	case D200_M_CURS2:
		D200_OUT_MODE = D200_M_NORM ;
		D200_ROW  = kar % D200_ROW_MAX ;
		sprintf(buffp, "\033[%d;%dH", D200_ROW+1, D200_COL+1) ;
		p = buffp ;				// point to ourselves for the count!
		break ;
        
	case D200_M_SPCL:
		D200_OUT_MODE = D200_M_NORM ;
		cnt = 1 ;				// 'kar' has character
		switch (kar)
			{
		case 'A':				// enter remote test
			break ;

		case 'B':				// exit remote test
			break ;

		case 'C':                  		// read model ID
			d200_stuff_string( unitp, D200_MODEL_ID ) ;
			break ;

		case 'E':               		// Reverse video off - use <040>
			p = dg_dsp_xlt[ 041 ].target ;
			break ;

		case 'D':        			// Reverse video on  - use <041>
			p = dg_dsp_xlt[ 040 ].target ;
			break ;

		default:
			break ;
			}
		break ;
        
	default:
		D200_OUT_MODE = D200_M_NORM ;
		break ;
	    }
	/* 'cnt' may be already set if 'p' not set,
	** else 'p' contains pointer to text string that
	** was placed in user buffer so must be counted
	*/
	if ( p == NULL )
		{
		if ( cnt == 1 )
			{ char_ring_putc(unitp,char_gen_parity(unitp->flags,kar)) ; }
		}
	else for ( cnt = 0 ; (kar=*(p++)) ; ++cnt )
		{ char_ring_putc(unitp,char_gen_parity(unitp->flags,kar)) ; } // count and copy
	return ( cnt ) ;
	}


	/*==============================================================*/
	/*			      d200_init				*/
	/*==============================================================*/

int32 d200_init (UNIT * unitp)
	{
	XLT_INFO *	xltp ;

	if ((xltp=D200_INFO_PTR) == NULL)
		{
		/* D200 table does not exist - is this one of our
		** common clients or should we do something special?
		*/
		/* (what about QTY/ALM support?) */
		if (D200_INFO_PTR == NULL)
			{
			D200_INFO_PTR = calloc( 1, sizeof(XLT_INFO) ) ;
			}
		if ((xltp=D200_INFO_PTR) == NULL)
			{
			return ( -1 ) ;
			}
		}
	xltp->in_cnt = 0 ;
	if (xltp->in_match == NULL)
		{ xltp->in_match = ansi_2_dg_kbd ; }
	D200_OUT_MODE	= D200_M_NORM ;
	D200_ROW	=  0 ;
	D200_COL	=  0 ;
	D200_ROW_MAX	= 24 ;
	D200_COL_MAX	= 80 ;
	return ( 0 ) ;
	}


#ifdef	_NOTES_TO_SELF_

	self test: ?

	testLineHRule1 = "123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012245"
	testLineHRule2 = "         1         2         3         4         5         6         7         8         9         10        11        12        13    "
	testLineChars  = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!\"$%^.&"
	testLineN      = "3 Normal : "
	testLineD      = "4 Dim    : "
	testLineB      = "5 Blink  : "
	testLineR      = "6 Reverse: "
	testLineU      = "7 Under  : "

	, { "\036\0101"		, NULL			}	// remote test enter
	, { "\036\0102"		, NULL			}	// remote test exit


Windows 10 ANSI keyboard input sequences
----------------------------------------

	"\033\033"	ESCape

	"\033[A" 	Up Arrow 
	"\033[B" 	Down Arrow 
 	"\033[C" 	Right Arrow
	"\033[D" 	Left Arrow 
	"\033[H"	Home
	"\033[F"	End

	"\033[1;5A"	Ctrl + Up Arrow 
	"\033[1;5B"	Ctrl + Down Arrow 
 	"\033[1;5C"	Ctrl + Right Arrow
	"\033[1;5D"	Ctrl + Left Arrow 

//$$$	0x1a (SUB)	Pause 	
//$$$	0x1b (ESC)	Escape 	

	"\033[2~"	Insert 	
	"\033[3~"	Delete 	
	"\033[5~"	Page Up 
	"\033[6~"	Page Down 

	"\033OP"	F1 
	"\033OQ"	F2 
	"\033OR"	F3 
	"\033OS"	F4 
	"\033[15~"	F5 
	"\033[17~"	F6 
	"\033[18~"	F7 
	"\033[19~"	F8 
	"\033[20~"	F9 
	"\033[21~"	F10 
	"\033[23~"	F11 
	"\033[24~"	F12 

	"\033[1;2P"	Shift + F1 
	"\033[1;2Q"	Shift + F2 
	"\033[1;2R"	Shift + F3 
	"\033[1;2S"	Shift + F4 
	"\033[15;2~"	Shift + F5 
	"\033[17;2~"	Shift + F6 
	"\033[18;2~"	Shift + F7 
	"\033[19;2~"	Shift + F8 
	"\033[20;2~"	Shift + F9 
	"\033[21;2~"	Shift + F10 
	"\033[23;2~"	Shift + F11 
	"\033[24;2~"	Shift + F12 

	"\033[1;5P"	Ctrl + F1 
	"\033[1;5Q"	Ctrl + F2 
	"\033[1;5R"	Ctrl + F3 
	"\033[1;5S"	Ctrl + F4 
	"\033[15;5~"	Ctrl + F5 
	"\033[17;5~"	Ctrl + F6 
	"\033[18;5~"	Ctrl + F7 
	"\033[19;5~"	Ctrl + F8 
	"\033[20;5~"	Ctrl + F9 
	"\033[21;5~"	Ctrl + F10 
	"\033[23;5~"	Ctrl + F11 
	"\033[24;5~"	Ctrl + F12 

	"\033[1;3P"	Alt + F1 
	"\033[1;3Q"	Alt + F2 
	"\033[1;3R"	Alt + F3 
	"\033[1;3S"	Alt + F4 
	"\033[15;3~"	Alt + F5 
	"\033[17;3~"	Alt + F6 
	"\033[18;3~"	Alt + F7 
	"\033[19;3~"	Alt + F8 
	"\033[20;3~"	Alt + F9 
	"\033[21;3~"	Alt + F10 
	"\033[23;3~"	Alt + F11 
	"\033[24;3~"	Alt + F12 

	"\033[1;6P"	Ctrl + Shift + F1 
	"\033[1;6Q"	Ctrl + Shift + F2 
	"\033[1;6R"	Ctrl + Shift + F3 
	"\033[1;6S"	Ctrl + Shift + F4 
	"\033[15;6~"	Ctrl + Shift + F5 
	"\033[17;6~"	Ctrl + Shift + F6 
	"\033[18;6~"	Ctrl + Shift + F7 
	"\033[19;6~"	Ctrl + Shift + F8 
	"\033[20;6~"	Ctrl + Shift + F9 
	"\033[21;6~"	Ctrl + Shift + F10 
	"\033[23;6~"	Ctrl + Shift + F11 
	"\033[24;6~"	Ctrl + Shift + F12 

	"\033[1;4P"	Alt + Shift + F1 
	"\033[1;4Q"	Alt + Shift + F2 
	"\033[1;4R"	Alt + Shift + F3 
	"\033[1;4S"	Alt + Shift + F4 
	"\033[15;4~"	Alt + Shift + F5 
	"\033[17;4~"	Alt + Shift + F6 
	"\033[18;4~"	Alt + Shift + F7 
	"\033[19;4~"	Alt + Shift + F8 
	"\033[20;4~"	Alt + Shift + F9 
	"\033[21;4~"	Alt + Shift + F10 
	"\033[23;4~"	Alt + Shift + F11 
	"\033[24;4~"	Alt + Shift + F12 

	"\033[1;7P"	Ctrl + Alt + F1  these may perform PC functions, i.e. "hotkeys"
	"\033[1;7Q"	Ctrl + Alt + F2 
	"\033[1;7R"	Ctrl + Alt + F3 
	"\033[1;7S"	Ctrl + Alt + F4 
	"\033[15;7~"	Ctrl + Alt + F5 
	"\033[17;7~"	Ctrl + Alt + F6 
	"\033[18;7~"	Ctrl + Alt + F7 
	"\033[19;7~"	Ctrl + Alt + F8 
	"\033[20;7~"	Ctrl + Alt + F9 
	"\033[21;7~"	Ctrl + Alt + F10 
	"\033[23;7~"	Ctrl + Alt + F11 
	"\033[24;7~"	Ctrl + Alt + F12 

	"\033[1;8P"	Ctrl + Alt + Shift + F1
	"\033[1;8Q"	Ctrl + Alt + Shift + F2 
	"\033[1;8R"	Ctrl + Alt + Shift + F3 
	"\033[1;8S"	Ctrl + Alt + Shift + F4 
	"\033[15;8~"	Ctrl + Alt + Shift + F5 
	"\033[17;8~"	Ctrl + Alt + Shift + F6 
	"\033[18;8~"	Ctrl + Alt + Shift + F7 
	"\033[19;8~"	Ctrl + Alt + Shift + F8 
	"\033[20;8~"	Ctrl + Alt + Shift + F9 
	"\033[21;8~"	Ctrl + Alt + Shift + F10 
	"\033[23;8~"	Ctrl + Alt + Shift + F11 
	"\033[24;8~"	Ctrl + Alt + Shift + F12 


#endif	// _NOTES_TO_SELF_


/************************************************************************/
/*                           end of NOVA_D200.C                         */
/************************************************************************/
