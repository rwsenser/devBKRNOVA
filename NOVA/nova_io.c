/************************************************************************/
/*                                                                      */
/*                            N O V A _ I O . C                         */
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
/* Except as contained in this notice, the name of the authors shall    */
/* not be used in advertising or otherwise to promote the sale, use or  */
/* other dealings in this Software without prior written authorization  */
/* from	the authors.                                                    */
/*                                                                      */
/************************************************************************/

/* nova_io.c: NOVA/Eclipse I/O subsystem common code 


	- 
Release:
int	new module

*/

#define _NOVA_IO_C_

#include "nova_defs.h"
#include "nova_io.h"
#include "nova_cpu.h"

/*
PMEM_READ
AMASK

IOT_V_REASON

	- added pmap_char() call for map indication

*/

	/*==============================================================*/
	/*			     trc_io_pre				*/
	/*==============================================================*/

void trc_io_pre( FILE * fp, L_word pulse, L_word code, L_word AC )
	{
	static char *	inst[8] = { "NIO", "DIA", "DOA", "DIB", "DOB", "DIC", "DOC", "SKP" } ;
	static char *	iop [4] = { " " , "S" , "C" , "P"  } ;
	static char *	skp [4] = { "BN", "BZ", "DN", "DZ" } ;
	char ** 	sp ;
	int32		datum ;

	code  = code  & 0x07 ;
	pulse = pulse & 0x03 ;
	sp    = iop ;
	if (code == 7)
		{ sp = skp ; }
	datum = PMEM_READ( ((PC - 1) & AMASK) ) ;
	fprintf( fp
		, "\r\n     %c%06o / %06o  %s%s  = %06o, <%03o>  "
		, pmap_char()
		, ((PC - 1) & AMASK)
		, datum
		, inst[code]
		, sp[pulse]
		, AC
		, (datum & 077)
		) ;
	fflush(fp) ;
	}


	/*==============================================================*/
	/*			    trc_io_post				*/
	/*==============================================================*/

void trc_io_post( FILE * fp, L_word result )
	{
	fprintf( fp
		, "  [%5d | %06o]  "
		, ((result >> IOT_V_REASON) & 0x0FFFF)
		, (result & 0xFFFF)
		) ;
	fflush( fp ) ;
	}


/************************************************************************/
/*                           end of NOVA_IO.C                           */
/************************************************************************/
