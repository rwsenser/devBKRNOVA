/************************************************************************/
/*									*/
/*			    N O V A _ R D O S . H			*/
/*									*/
/************************************************************************/
/*                                                                      */
/* Copyright (c) 1981-2025, Wild Hare Computer Systems, Inc.,           */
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
/* Except as contained in this notice, the name of the author shall     */
/* not be used in advertising or otherwise to promote the sale, use or  */
/* other dealings in this Software without prior written authorization  */
/* from	the author.                                                     */
/*                                                                      */
/************************************************************************/


#ifndef	_NOVA_RDOS_H_

#define	_NOVA_RDOS_H_


#undef	GBL_DEF
#undef	GBL_INIT

#ifdef	_NOVA_RDOS_C_

#define	GBL_DEF				/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _NOVA_RDOS_C_  */


#ifndef	TARGET_RDOS

#define	RDOS_MODE_INIT	/* <nothing to do> */
#define	RDOS_MODE_CHECK	/* <nothing to do> */

#else

//###			

#define	RDOS_MODE_INIT	if (rdos_init() != SCPE_OK)	\
				{ return ( SCPE_IERR ) ; }

#define	RDOS_MODE_CHECK	if (rdos_mode == PC)		\
				{			\
				reason = rdos_svc() ;	\
				continue ;		\
				}

			/* should we DEV_CLR_INTR( INT_NO_ION_PENDING ) ;, */
			/* set ION delay - no hardware interrupt handler in RDOS mode! */

#endif	// TARGET_RDOS


C_NAME_BEGIN


	/*==============================================================*/
	/*			RDOS global variables			*/
	/*==============================================================*/

GBL_DEF	DEVICE	rdos_dev ;				/* device table */
GBL_DEF	int32	rdos_mode	GBL_INIT( -1 ) ;	/* RDOS mode indicator */
							/* [fake 'address' of system call handler or (32-bit) -1] */

	/*==============================================================*/
	/*			RDOS global prototypes			*/
	/*==============================================================*/

GBL_DEF	int	rdos_svc	( void ) ;
GBL_DEF	t_stat	rdos_init	( void ) ;

C_NAME_END

#endif	/*  _NOVA_RDOS_H_  */


/************************************************************************/
/*				end of NOVA_RDOS.H			*/
/************************************************************************/
