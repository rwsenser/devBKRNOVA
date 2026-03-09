/************************************************************************/
/*                                                                      */
/*                             M V _ S C P . H                          */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2001-2024, Wild Hare Computer Systems, Inc.            */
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

#ifndef	_MV_SCP_H_

#define	_MV_SCP_H_


	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/

#undef	GBL_DEF
#undef	GBL_INIT


#ifdef	_MV_SCP_C_

#define	GBL_DEF		PUBLIC		/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _MV_SCP_C_  */



C_NAME_BEGIN

	/*==============================================================*/
	/*			 SCP global variables			*/
	/*==============================================================*/

extern	DEVICE scp_dev  ;


	/*==============================================================*/
	/*			 SCP global prototypes			*/
	/*==============================================================*/

			/*  <none in this version>  */

C_NAME_END


#endif	/*  _MV_SCP_H_  */


/************************************************************************/
/*				end of MV_SCP.H				*/
/************************************************************************/
