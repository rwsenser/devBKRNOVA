/************************************************************************/
/*									*/
/*			      W H T Y P E S . H				*/
/*									*/
/************************************************************************/
/*									*/
/* Copyright (c) 2009-2025, Wild Hare Computer Systems, Inc.,           */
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

#ifndef	_WHTYPES_H_

#define	_WHTYPES_H_

#include "whdefs.h"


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
	}   WH_OPTIONS;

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



#define WH_OPTIONS_DISPATCH		\
    if (options) for (; options->code ; options++) switch (options->code) {

#define WH_OPTIONS_HANDLER(x)		\
    break; case x:

#define WH_OPTIONS_DISPATCH_END(x)	\
    break; default: x }

#define WH_OPTIONS_RETURN_STRING(x)	\
    { const int whoptMaxLen = options->value - 1; char *whoptBuffer = (char *) options->ptr; \
      strncpy (whoptBuffer, (x), whoptMaxLen); whoptBuffer[whoptMaxLen] = 0; }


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

	}   WH_STATUS ;



	/*--------------------------------------*/
	/*		WH_QUEUE		*/
	/*--------------------------------------*/

/*
**  These definitions provide support for a doubly linked queue.
**
**  The advantage of a doubly linked queue is that entries may
**  be added/removed from the tail of the queue as well as the
**  head.
**
**  In addition, a doubly linked queue may be checked for validity
**  as it should provide the same items in both a forward and
**  backward traversal.
**
**  Note that these definitions are NOT thread safe.  Any access
**  to a WH_QUEUE that may be done in a threaded context should
**  protect access to the queue appropriately.
*/

typedef struct _WH_QUEUE
	{
	volatile struct _WH_QUEUE   *flink ;
	volatile struct _WH_QUEUE   *blink ;
	}   WH_QUEUE ;

#define WH_QUEUE_DECLARE(x)	WH_QUEUE x = { &x, &x }

#define WH_QUEUE_EMPTY(x)	(((WH_QUEUE *)(x))->flink == (WH_QUEUE *)(x))
#define WH_QUEUE_HEAD(x)	(WH_QUEUE_EMPTY(x) ? NULL : ((WH_QUEUE *) (x))->flink)
#define WH_QUEUE_INSERT(i,q)	((i)->blink = (q)->blink, (i)->flink = (q), (i)->blink->flink = (i), (q)->blink = (i))
#define WH_QUEUE_NEXT(i,q)	((((WH_QUEUE *)(i))->flink == (q)) ? NULL : (((WH_QUEUE *)(i))->flink))
#define WH_QUEUE_REMOVE(x)	((x)->blink->flink = (x)->flink, (x)->flink->blink = (x)->blink, (x)->blink = (x)->flink = NULL)
#define WH_QUEUE_TAIL(x)	(WH_QUEUE_EMPTY(x) ? NULL : ((WH_QUEUE *) (x))->blink)


#endif	/* _WHTYPES_H_ */


/************************************************************************/
/*			    end of WHTYPES.H				*/
/************************************************************************/
