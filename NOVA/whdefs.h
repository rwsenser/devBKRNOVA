/************************************************************************/
/*                                                                      */
/*                             W H D E F S . H                          */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2024, Wild Hare Computer Systems, Inc.,           */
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

// Definitions to assist integrating commercial Wild Hare Computer Systems,
// Inc., product code into SimH open-source framework.

#ifndef	_WH_DEFS_H_

#define	_WH_DEFS_H_


		/* SimH defines [u]int[8|16|32] types, but not [u]int64... */

#ifdef	_WIN32
		/*------------------------------------------------------*/
		/*			   Windows			*/
		/*------------------------------------------------------*/

//$$$ typedef unsigned char		uint8 ;			/*  8-bit unsighed character */
//$$$ typedef	unsigned short		uint16 ;		/* 16-bit unsigned integer   */
//$$$ typedef	unsigned int		uint32 ;		/* 32-bit unsigned integer   */
typedef	unsigned __int64	uint64 ;		/* 64-bit unsigned integer   */

//$$$ typedef		char		int8 ;			/*  8-bit character */
//$$$ typedef		short		int16 ;			/* 16-bit integer   */
//$$$ typedef		int		int32 ;			/* 32-bit integer   */
typedef		__int64		int64 ;			/* 64-bit integer   */

#else
		/*------------------------------------------------------*/
		/*			   Linux			*/
		/*------------------------------------------------------*/

//$$$ typedef unsigned char		uint8 ;			/*  8-bit unsighed character */
//$$$ typedef	unsigned short		uint16 ;		/* 16-bit unsigned integer   */
//$$$ typedef	unsigned int		uint32 ;		/* 32-bit unsigned integer   */
typedef	unsigned long long	uint64 ;		/* 64-bit unsigned integer   */

//$$$ typedef		char		int8 ;			/*  8-bit character */
//$$$ typedef		short		int16 ;			/* 16-bit integer   */
//$$$ typedef		int		int32 ;			/* 32-bit integer   */
typedef		long long	int64 ;			/* 64-bit integer   */

#endif	// ! _WIN32


	/*--------------------------------------------------------------*/
	/*		    C++ namespace control			*/
	/*--------------------------------------------------------------*/

#ifndef	C_NAME_BEGIN
							/*  namespace  */
#ifdef	__cplusplus
#define	C_NAME_BEGIN	extern "C" {    		/*  inhibit C++ name mangling  */
#define	C_NAME_END		   }
#else
#define	C_NAME_BEGIN
#define	C_NAME_END
#endif	/*  __cplusplus  */

#endif	/*  C_NAME_BEGIN  */



#define	S_word			uint16
#define	L_word			uint32
#define	Q_word			uint64
#define	L_int			 int32
#define	S_int			 int16
#define	Q_int			 int64
#define	Byte			uint8
#define	Boolean			int


#ifndef	PUBLIC
#define	PUBLIC			/* global item */
#endif

#ifndef	PRIVATE
#define	PRIVATE			static
#endif

#ifndef	CONST
#define	CONST			const
#endif

#ifndef	VOID
#define	VOID			void
#endif

#ifndef	VOID_PROTO
#define	VOID_PROTO		void
#endif

#ifndef	_WH_UNUSED_
#define	_WH_UNUSED_( x )	/* <nothing> */
#endif



#ifndef	SET_BITS
#define	SET_BITS( w, b )	w |=  (b)
#endif

#ifndef	CLR_BITS
#define	CLR_BITS( w, b )	w &= ~(b)
#endif


#endif	// _WH_DEFS_H_


/************************************************************************/
/*                            end of WH_DEFS.H                          */
/************************************************************************/
