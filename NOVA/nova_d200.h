/************************************************************************/
/*                                                                      */
/*                          N O V A _ D 2 0 0 . H                       */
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

#ifndef	_NOVA_D200_H_

#define	_NOVA_D200_H_


	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/

#undef	GBL_DEF
#undef	GBL_INIT

#ifdef	_NOVA_D200_C_

#define	GBL_DEF				/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _NOVA_D200_C_  */



#define	D200_INFO_PTR	unitp->up8			// pointer to D200 table in device UNIT
							// (do not conflict with 'nova_char.<c,h>' subsystem)
#define	XLT_STRNG_SZ	100				// translation match string max size


#define	D200_PTR	xltp				// assumed variable name of pointer to D200 table

#define	D200_OUT_MODE	D200_PTR->mode			// output translation mode
   #define D200_M_NORM		0			//    no special character seen
   #define D200_M_CURS1		1			//    <020> <y> seen
   #define D200_M_CURS2		2			//    <020> <y> <x> seen
   #define D200_M_SPCL		3			//    <036> seen
#define	D200_ROW	D200_PTR->row			// current output row
#define	D200_COL	D200_PTR->col			// current output column
#define	D200_ROW_MAX	D200_PTR->row_max		// max output row
#define	D200_COL_MAX	D200_PTR->col_max		// max output column


#define	D200_MODEL_ID	"\036\0157\043\0132\003" 	/* sorry, fixed CRT model ID in this rev */
			// <036><157>#!<132><003>	// D100/D200, stuff, firmware rev
			// 0132 = 'z' - 0b01011010 see p.2-7 of D100/D200 User Manual
			//
			//     0 1 2 3 4 5 6 7
			//     0 1 - - - - - -		D200 keyboard present
			//         0 - - - - -		American character font present
			//           1 - - - -		printer is ready
			//             1 - - -		split baud and printer option not present
			//		 0 - -		0 = 60 hz, 1 = 50 hz
			//                 1 -		always 1
			//                   0 		<undefined>
			//				per D100/D200 users manual, page 2-7


	/* DG ---> ANSI keyboard character translation table entry */

typedef struct
	{
	char *	mtch ;
	char *	trans ;
	}    XLT_ENTRY ;


	/*  ANSI ---> DG keyboard translation structure  */

typedef struct
	{
	XLT_ENTRY *	in_match ;			/* ptr to ANSI keycode table */
	int32		in_cnt ;			/* current input characters */
	char		in_strng[ XLT_STRNG_SZ ] ;	/* input string area */
	//
	int32		col ;				/* current display column */
	int32		row ;				/* current display row */
	int32		col_max ;			/* display column max */
	int32		row_max ;			/* display row max */
	int32		mode ;				/* output special mode */
	}    XLT_INFO ;


	/*  DG ---> ANSI output translation table entry definition  */

typedef struct
	{
	char *	target ;				/* translation string    */
	int	next ;					/* next mode/state value */
	int	inc_col ;				/* column amount to add  */
	int	inc_row ;				/* row    amount to add  */
	}     DG_2_ANSI_XLT ;


	/*==============================================================*/
	/*                    NOVA_CHAR global variables                */
	/*==============================================================*/

#ifndef	_NOVA_D200_C_

GBL_DEF	XLT_ENTRY	ansi_2_dg_kbd[] ;
GBL_DEF	DG_2_ANSI_XLT	dg_dsp_xlt[] ;

#endif	// _NOVA_D200_C_

	/*==============================================================*/
	/*                    NOVA_D200 global prototypes               */
	/*==============================================================*/

GBL_DEF	int32 	d200_putc	(UNIT * unitp, int32 kar) ;
GBL_DEF	int32	d200_getc	(UNIT * unitp) ;
GBL_DEF	int32	d200_kbd_normal	(UNIT * unitp) ;
GBL_DEF	int32	d200_dsp_normal	(UNIT * unitp) ;
GBL_DEF	int32	d200_pchar	(UNIT * unitp, int32 kar) ;
GBL_DEF	int32	d200_init	(UNIT * unitp) ;


#endif		/*  _NOVA_D200_H_  */


/************************************************************************/
/*                           end of NOVA_D200.H                         */
/************************************************************************/
