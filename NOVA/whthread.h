/************************************************************************/
/*									*/
/*			     W H T H R E A D . H			*/
/*									*/
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2005-2024, Wild Hare Computer Systems, Inc.,           */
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
/*									*/
/************************************************************************/

#ifndef	_WHTHREAD_H_

#define	_WHTHREAD_H_


	/*--------------------------------------*/
	/*	         WH_OPTIONS		*/
	/*--------------------------------------*/

/*
**  This structure is used to pass option information to service routines.
**
**  It is defined this way so the service routines can be extended without
**  disrupting existing code.
**
**  Each option is a triplet (called an item) consisting of a code, an integer
**  value, and a pointer to some other data.
**
**  The code must be greater than zero.  A zero code terminates the list.
**  a negative code is reserved.
**
**  The value or ptr may or may not be defined for any specific code.  If
**  not used, the value must be zero and the ptr must be NULL.
**
**  An option list is an array of WH_OPTIONS structures.  The list is
**  terminated by a WH_OPTIONS_END item.
*/

typedef struct
	{
	int	code ;
	int	value ;
	void *	ptr ;
	}   WH_OPTIONS ;

#define WH_OPTIONS_END { 0, 0, NULL }

/*
**  To handle the options, the option argument to the routine must be
**  declared as:
**
**      WH_OPTIONS *options
**
**  WH_OPTIONS_DISPATCH macro iterates through the option list.
**
**  WH_OPTIONS_HANDLER(x) defines the handler for the item code (x).
**
**  WH_OPTIONS_DISPATCH_END(x) defines the end of option list handling.
**  (x) is executed for any undefined item code.
*/


#define WH_OPTIONS_DISPATCH			\
	if (options)				\
	    for (; options->code ; options++)	\
		switch (options->code) {

#define WH_OPTIONS_HANDLER(x)			\
	break; case x:

#define WH_OPTIONS_DISPATCH_END(x)		\
	break; default: x }

#define WH_OPTIONS_RETURN_STRING(x)			\
	{ const int whoptMaxLen = options->value - 1;	\
	  char *whoptBuffer = (char *) options->ptr;	\
	  strncpy (whoptBuffer, (x), whoptMaxLen);	\
	  whoptBuffer[whoptMaxLen] = 0; }



	/*--------------------------------------*/
	/*	         WH_OPAQUE		*/
	/*--------------------------------------*/

/*
**  WH_OPAQUE is used wherever an opaque value is passed between
**  subsystems.  This is a value that is to be used by various
**  callbacks that are not meaningful to the calling subsystem.
**
**  To use a WH_OPAQUE value, it must be cast to the correct type.
**  WH_OPAQUE may be cast to integer and pointer types.
*/

typedef const void * WH_OPAQUE;



	/*--------------------------------------*/
	/*	         WH_STATUS		*/
	/*--------------------------------------*/

/*
**  WH_STATUS defines a list of status codes that may be returned by
**  any WH subsystem.
**
**  This type is intended to be used globally so that each subsystem
**  does not need to define its own return codes.
**
**  Each subsystem is free to pick and choose which codes it returns.
*/

typedef enum
	{
	/*
	**	WH_OK indicates that the routine completed successfully.
	**	This code is intentionally defined as zero (0) so that an
	**	"if (routine())" test may be done.
	**
	**	Note that a non-zero return status is not necessarilly an
	**	error.  A subsystem may define status codes that indicate
	**	an alternative success status.
	*/
	WH_OK	= 0

	/*
	**	WH_FAILURE indicates that the call failed for some reason
	**	beyond the control of the routine.  Most likely, this indicates
	**	an error status returned by the underlying OS or RTL.
	*/
	, WH_FAILURE

	/*
	**	WH_BADPARAM indicates that an argument to the called routine
	**	was invalid.
	*/
	, WH_BADPARAM

	/*
	**  WH_TIMEOUT indicates that a timeout occurred.
	*/
	, WH_TIMEOUT

	}   WH_STATUS;


typedef struct _WHT_SECTION *	WHT_SECTION ;
typedef struct _WHT_THREAD *	WHT_THREAD ;


		/*--------------------------------------*/
		/*	  thread priority options	*/
		/*--------------------------------------*/

enum WHT_THREAD_OPTIONS
	{
	  WHT_THREAD_ID		 = 1
	, WHT_THREAD_PRIORITY
	, WHT_THREAD_AFFINITY
	};

#define WHT_THREAD_PRIORITY_NORMAL	0
#define WHT_THREAD_PRIORITY_LOW		1
#define WHT_THREAD_PRIORITY_HIGH	2



	/*--------------------------------------------------------------*/
	/*		      <define the global glue>			*/
	/*--------------------------------------------------------------*/

#ifndef	C_NAME_BEGIN
							/* namespace  */
#ifdef	__cplusplus
#define	C_NAME_BEGIN	extern "C" {    		/* inhibit C++ name mangling  */
#define	C_NAME_END		   }
#else
#define	C_NAME_BEGIN
#define	C_NAME_END
#endif	/*  __cplusplus  */

#endif	/*  C_NAME_BEGIN  */


#undef	GBL_DEF
#undef	GBL_INIT

#ifdef	_WHTHREAD_C_

#define	GBL_DEF				/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _WHTHREAD_C_  */


C_NAME_BEGIN

	/*==============================================================*/
	/*			   global variables			*/
	/*==============================================================*/

				/*  <none>  */

	/*==============================================================*/
	/*			   global prototypes			*/
	/*==============================================================*/

GBL_DEF	WH_STATUS WHT_SectionCreate	( WHT_SECTION * section		) ;
GBL_DEF	WH_STATUS WHT_SectionDestroy	( WHT_SECTION section		) ;
GBL_DEF	void	  WHT_SectionEnter	( WHT_SECTION section		) ;
GBL_DEF	void	  WHT_SectionLeave	( WHT_SECTION section		) ;

GBL_DEF	WH_STATUS WHT_ThreadCreate	( WHT_THREAD * thread, void (*entry)(WH_OPAQUE param),
					  WH_OPAQUE param, const WH_OPTIONS * options ) ;

C_NAME_END

#endif	/*  _WHTHREAD_H_  */


/************************************************************************/
/*				end of WHTHREAD.H			*/
/************************************************************************/
