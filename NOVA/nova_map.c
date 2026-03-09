/************************************************************************/
/*                                                                      */
/*                           N O V A _ M A P . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 1996-2025, Wild Hare Computer Systems, Inc.,           */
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

#define	_NOVA_MAP_C_


#include "nova_defs.h"

#include "nova_cpu.h"
#include "nova_char.h"
#include "nova_cis.h"
#include "nova_d200.h"
#include "nova_fpu.h"
#include "nova_map.h"

/*
	- uint32, uint16, PRIVATE, PUBLIC macros "SimH'ified"
	- static init of map and device protection
	- removed 'map_init_protect()'

*/


/*
		Map Array Notes


		Program Maps
	 map
pnum	index	map		description
----	-----	---		-----------
  0	  0	unmapped	all CPUs
  1	  1	PMAP A		Nova 3, Nova 4, Nova 840, 
  2	  2	PMAP B		Nova 3, Nova 4
  3	  3	PMAP C		S/280, C/380, S/120, S/20 (uEclipse)
  4	  4	PMAP D		S/280, C/380, S/120, S/20 (uEclipse)


		Data Channel Maps
	 map
dnum	index	map		description
----	-----	---		-----------
  0	  5	unmapped	all CPUs
  1	  6	DMAP A 		Nova 3, Nova 4, Nova 840,
  2	  7	DMAP B 		Nova 3, Nova 4, Eclipse
  3	  8	DMAP C		S/280, C/380, uEclipses: S/120, S/20 , Desktop Generation
  4	  9	DMAP D		S/280, C/380, uEclipses: S/120, S/20 , Desktop Generation



CPU			map_pmax	map_dmax
-------			--------	--------
unmapped		    0		    0
Nova 840		    1		    1
Nova 3/D, Nova 4/X	    2		    2
Eclipse 		    2		    2
Eclipse			    2		    4
Eclipse			    4		    4
	

Notes
	- set up for 32K logical address space,
	  64K could be supported in future (i.e. for Keronix or Fairchild map).


Logical page attributes

	which map		program map or DCH map
	map num			A or B map of 'which map' [Nova], possible A/B/C/D for Eclipse         
	logical page		0..31  [standard 32 KW address space, 63 for 64 KW space]
	physical page		unmapped: 0..31 or 0..63 with 64KW support
				Nova 840: 0..127
				Nova 3/D: 0..127 officially, 0..255 unofficially
				Nova 4/X: 0..255
				Eclipses: 0..127 old, 0..255 newer, 0..1023 newest
	validity protect
	write protect

*/

/*
** Device access protection
**
** Nova 840: each of the possible 64 [10] devices can be individually protected;
** Nova 3/D and 4/X: only enable or disable "all" device access, with
** access to device codes <001>, <074>, <075>, and <076> always allowed.
**
** Early Eclipses enabled devices individually,
** mainstream [later] Eclipses were also "all or nothing".
** External code is responsible for setting up initial and reset conditions.
*/

static	int	map_io_protect[64]	= { 0 } ;	/* I/O device protection state     */
							/* (init to all devices 'enabled') */

	/*==============================================================*/
	/*			   map_set_protect			*/
	/*==============================================================*/

int map_set_protect( int device, int value ) 
	{
	return ( (map_io_protect[ (device & 077) ] = (value != 0)? 1 : 0) ) ;
	}


	/*==============================================================*/
	/*			   map_get_protect			*/
	/*==============================================================*/

int map_get_protect( int device ) 
	{
	return ( map_io_protect[ (device & 077) ] ) ;
	}



static	uint32	map_maps[10][64] =	/*  map info						*/
					/*   0-4 = program maps: U,A,B,C,D			*/
					/*   5-9 = DCH maps:     U,A,B,C,D)			*/
					/*							*/
					/* (init'ed for standard 32K logical address space)	*/
	{
	/* Program maps */
/* U */	{  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
	   0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 },
/* A */	{  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
	   0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 },
/* B */	{  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
	   0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 },
/* C */	{  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
	   0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 },
/* D */	{  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
	   0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 },
	/* DCH [data channel] maps */
/* U */	{  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
	   0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 },
/* A */	{  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
	   0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 },
/* B */	{  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
	   0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 },
/* C */	{  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
	   0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 },
/* D */	{  0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
	   0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 }
	} ;



	/*==============================================================*/
	/*			   map_initialize			*/
	/*==============================================================*/

void map_initialize( void )
	{
	int	d ;

	map_pnum = 0 ;			
	map_dnum = 0 ;
	
	map_status	=  0 ;			/*  current map meta-status		*/
	map_pending	=  0 ;
	map_ecl_sc	=  0 ;
	map_new_status	= -1 ;

	map_v_pc	=  0 ;			/*  last violation PC			*/
	map_v_addr	=  0 ;			/*  last violation address		*/
	map_v_code	=  0 ;			/*  last violation code			*/
	map_check 	=  0 ;			/*  initiate page check results		*/
//###
//$$$	map_check 	= 0xFFFF ;		/*  $$ Nova 4/X quirk			*/
//###
	map_set_page( 0, 31, 31 ) ;		/* reset magic unmapped page 31.	*/
	for ( d = 0 ; d < 64 ; ++d )
		{ MAP_SET_DEV( d, 0 ) ; }
	/* (what about device access?) */
	}


	/*==============================================================*/
	/*			    map_get_page			*/
	/*==============================================================*/

	/* inline these routines?  Optimize for P/DMAP_READ/WRITE? remove parameter validity checking? */

int map_get_page( int map_num, int log_page )
	{
	if (  ((map_num  >= 0) && (map_num  <= 9))
	   && ((log_page >= 0) && (log_page < 64)) //### 32 /* 64, 32 or map_log_pages */))
	   )
		{
		return ( map_maps[ map_num ][ log_page ] ) ;	/*  attributes + physical page #  */
		}
	printf( "\r\n    ERROR: map_get_page( %d, %2d ) !!! \r\n", map_num, log_page ) ; fflush( stdout ) ;
	return ( -1 ) ;
	}


	/*==============================================================*/
	/*			    map_set_page			*/
	/*==============================================================*/

int map_set_page( int map_num, int log_page, int phys_page )
	{
	if (  ((map_num  >= 0) && (map_num  <= 9))
	   && ((log_page >= 0) && (log_page < 64)) // 32 /* 64, 32 or map_log_pages */))
	   && ((phys_page & ~(MAP_A_VP | MAP_A_WP | MAP_PHYS_MASK)) == 0 )
	   )
		{
if ( 0 )
    if (map_num >= MAP_DCH_OFFSET)
	printf( "\r\n     map_set_page( %2d, %3d, %c%c %4d ) %s  ",
		map_num,
		log_page,
		(phys_page & MAP_A_VP) ? 'V' : ' ',
		(phys_page & MAP_A_WP) ? 'W' : ' ',
		(phys_page & MAP_PHYS_MASK),
		(map_num >= MAP_DCH_OFFSET) ? "DCH" : "USER"
		) ;

		map_maps[ map_num ][ log_page ] = phys_page ;  /*  attributes + physical page #  */
		return ( phys_page ) ;
		}

	printf( "\r\n     ERROR: map_set_page( %2d, %3d, %c%c %4d ) %s  \r\n",
		map_num,
		log_page,
		(phys_page & MAP_A_VP) ? 'V' : ' ',
		(phys_page & MAP_A_WP) ? 'W' : ' ',
		(phys_page & MAP_PHYS_MASK),
		(map_num >= MAP_DCH_OFFSET) ? "DCH" : "USER"
		) ;
	return ( -1 ) ;
	}


	/*==============================================================*/
	/*			      map_change			*/
	/*==============================================================*/

void map_change( int is_eclipse )
	{
	if ( map_new_status != -1 )
		{
		if (is_eclipse)
			{
			/*		ECLIPSE			*/

			emap_to_map( (emap_status | EMAP_S_UM) ) ;
			}
		else
			{
			/*	Nova 840, Nova 3/D, Nova 4/X	*/

			/* common MAP-enabling code */
			// if MAP_S_SC
			// if map_pending

			map_status = map_new_status ;
			MAP_SET_PNUM( 0 ) ;
			DEV_CLR_DONE( INT_MAP ) ;		/* ignored on 840 */
			if ( (map_status & MAP_S_PME) )
				{
if ( map_debug ) printf( "\n    <<< map_change:  from %d ", map_pnum ) ;


	//###			MAP_SET_PMAP( ecl_chg_num ) ;
				MAP_SET_PNUM( ((map_status & MAP_S_PMAP_B)? 2 /* map B */ : 1 /* map A */ ) ) ;
				if (CPU_IS_NOVA_3_OR_4)
			//###	if ( map_pmax == 2 )
					{ DEV_SET_DONE( INT_MAP ) ; }
if ( map_debug ) printf( "to %d >>>  \r\n", map_pnum ) ;
				}
			MAP_CLR_BITS( MAP_S_PMI ) ;
			}
		DEV_SET_INTR( INT_ION_MAP ) ;	/* clear inhibiting hardware interrupts flag */
		map_new_status = -1 ;
		}
	}


/************************************************************************/
/*			Nova 830 and Nova 840 MMPU			*/
/************************************************************************/

/*
 		Nova 840 MMPU (Model 8021) Instruction Summary
		==============================================

 	MMPU <002>
	==========

            :           :           :           :           :           :
	  0 : 1   2   3 : 4   5   6 : 7   8   9 : 10  11  12: 13  14  15:
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0 |                instruction logical address                |  DIA:  Read Instruction Address
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0   0 |SEL|   Logical Page    | WP|       Physical Page       |  DOA:  Load Map
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0   1 | -   -   - | Dev Class |      Device Protect Bits      |        Load Device Protection
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 1   0 |SEL|   Logical Page    | -   -   -   -   -   -   -   - |        Initiate Page Check
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 1   1 | DP| WP|IOP|DCH| -   -   -   -   -   -   -   -   -   - |        Load Protection Control
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0 |                 invalid logical address                   |  DIB:  Read Invalid Address
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   - |  DOB:  <ignored>
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |USR| WV|IOV|VPV| SI|FCH|DVP|FPV| WP|       Physical Page       |  DIC:  Read Status
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   - |  DOC:  <ignored>
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	  0 : 1   2   3 : 4   5   6 : 7   8   9 : 10  11  12: 13  14  15:
            :           :           :           :           :           :

	DCH	0 = disable data channel map, 1 = enable data channel map
	DP	Defer Protect
	DPV	Defer Protect Violation
	FCH	FETCH (undocumented)
	FPV	Floating Point violation
	IOP	I/O Protect
	IOV	I/O Protect Violation
	SEL	SELect map: 0 = user map, 1 = data channel map
	SI	Single instruction map (error occurred in the Single-Cycle map cycle)
	USR	User Mode (last program interrupt occurred while in user mode)
	VPV	Validity Protect Violation
	WP	Write Protect bit for this page
	WV	Write Protect Violation

	S/C/P functions

	S	Enable User Map

		Three (3) Fetch or Defer cycles are allowed to elapse,
		then all CPU memory requests are translated using the map.

	C	Supervisor Call

		The MMPU disables I/O requests, enters the 'supervisor' mode
		and fetches the next instruction from location 042 of physical
		memory.

	P	Enable Single Cycle

		Two (2) Fetch or Defer cycles are allowed to elapse,
		and the third Fetch or Defer cycle is translated using the map;
		Succeeding Fetch or Defer cycles are mapped until an "Execute"
		cycle occurs.  After the first Execute cycle, the user map is
		disabled and succeeding instructions are done in 'supervisor' mode.
		(in oher words, after 2 Fetch or Defer cycles, execute one instruction
		 with map enabled.)
		No protection features are enabled during this mapping process.
		(This is not true - DG documentation is wrong.)

	IORST	clears DCH and user mapping, sets map page 31 to physical page 31.

	BUSY	<unused>
	DONE	<unused>


	dedicated
	 memory
	locations	description
	---------	-----------
	   040		I/O Protect Violation or Validity Violation
	   041		Runaway Defer Violation or Write Violation
	   042		Supervisor Call


	Nova 840 Un-/Mis-documented Items
	---------------------------------
	. Single cycle [instruction] does indeed honour protection traps (i.e. WP).
	. Violations and Supervisor traps inhibit ("locks") interrupts,
	  "locks" is cleared by an INTEN instruction.
	. JMP/JSR/ALU instructions do not set CPU_EXEC.
	. Undocumented DIC status bit 5 (officially "reserved"), returns "[CPU_]FETCH" status.
	. I/O protection only checked iff USER_MODE and IO_PROT set.
	. Supervisor traps can occur in USER or SUPERVISOR mode, multiple consecutive supervisor
	  traps will result in only one trap (partially controlled by undocumented signal "INH TRAP PEND").

 */


	/*--------------------------------------------------------------*/
	/*			   n840_set_status			*/
	/*--------------------------------------------------------------*/

uint32 n840_set_status( uint16 statum )
	{
	/* (840 quirk: set validity protect if WP set) */
	/* always MAP A (P/D/S map B bits remain cleared from above) */

	//### DEV_CLR_INTR( INT_MAP ) ;		/*  clear any map interrupts	*/
	//### DEV_CLR_INTR( INT_ION_MAP ) ;	/* no interrupts until MAP change */
	MAP_SET_DNUM( 0 ) ;
	MAP_CLR_BITS( MAP_S_DME ) ;
	map_status = ( ((statum & MMPU_S_DEFER) ? MAP_S_INDIRECT : 0)
		     | ((statum & MMPU_S_WP   ) ? MAP_S_WRITE    : 0)
		     | ((statum & MMPU_S_IO   ) ? MAP_S_IO       : 0)
		     | ((statum & MMPU_S_WP   ) ? MAP_S_VALIDITY : 0)
		     ) ;
	if (statum & MMPU_S_DCH)
		{
		MAP_SET_DNUM( 1 ) ;
		MAP_SET_BITS( MAP_S_DME ) ;
		}
	map_new_status = map_status ;
	return ( map_status ) ;
	}


	/*--------------------------------------------------------------*/
	/*			   n840_get_status			*/
	/*--------------------------------------------------------------*/

uint32 n840_get_status( void )
	{
	uint32	statum ;

	/*  retain current SC, FPU and page check info  */

	statum  = map_check & 0x00FF ;
	statum |= ( ((map_status & MAP_S_INT_IN_USER) ? MMPU_V_UM    : 0)
		  | ((map_status & MAP_V_WRITE      ) ? MMPU_V_WP    : 0)
		  | ((map_status & MAP_V_IO         ) ? MMPU_V_IO    : 0)
		  | ((map_status & MAP_V_VALIDITY   ) ? MMPU_V_VP    : 0)
		  | ((map_status & MAP_V_INDIRECT   ) ? MMPU_V_DEFER : 0)
		  ) ;
	return ( statum & 0xFFFF ) ;
	}


	/*--------------------------------------------------------------*/
	/*			   n840_set_pcheck			*/
	/*--------------------------------------------------------------*/

uint32 n840_set_pcheck( uint16 ac )
	{
	int	phys_page ;
	int	map_num ;

	map_num = 1 + ((ac & MMPU_L_DMAP)? MAP_DCH_OFFSET : 0) ;
	phys_page = map_get_page( map_num, ((ac >> 8) & 037) ) ;
	map_check =  (phys_page & 0x007F)
		  | ((phys_page & (MAP_A_WP | MAP_A_VP))? MMPU_L_WP : 0) ;
	return ( map_check ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    n840_map_init			*/
	/*--------------------------------------------------------------*/

void n840_map_init( void )
	{
	map_initialize() ;
	map_pmax = 1 ;
	map_dmax = 1 ;
	}


	/*--------------------------------------------------------------*/
	/*			 Nova 840 MAP instruction		*/
	/*--------------------------------------------------------------*/

uint32 n840_instruction( uint32 pulse, uint32 code, uint32 AC )
	{
	uint32   iodata;

	iodata = 0 ;
	IO_TRACE_INST( map_debug, stderr )
	switch ( code & 0x07 )
		{
	case ioNIO:	/*  NIOx MMPU  */
		break ;

	case ioDIA:	/*  DIA x, MMPU  -  Read Instruction Address  */
		iodata = map_v_pc & DMASK ; /* AMASK? */
		break ;

	case ioDOA:	/*  DOA x, MMPU  -  Multiple Map Functions...  */

		switch ( (AC >> 14) & 0x0003 )
			{
		case 0:	/*  Load Map  */
			if (AC & MMPU_L_DMAP)
				{	/*  DCH map  -  no VP or WP in this rev   */
				map_set_page(	(1 + MAP_DCH_OFFSET),
					 	 ((AC >> 8) & 0x001F),
						  (AC       & 0x007F)
					    ) ;
				}
			else
				{	/*  program map  */
				map_set_page(	                1,
					      ((AC >> 8) & 0x001F),
					       (AC       & 0x007F)
						| ( ((AC & 0x00FF) == 0x00FF)?
						    MAP_A_VP 
						  : ((AC & MMPU_L_WP)? MAP_A_WP : 0))
					    ) ;
				if ( (AC & 0xFF00) == 0x1F00 )
					{
					/*  program map and log page 31  */
					map_set_page( 0, 31, (AC & 0x007F) ) ;
					}
				}
			break ;

		case 1:	/*  Load Device Protection  */
			{
			int	a ;

			for ( a = 0 ; a < 8 ; a++ )
				{
				map_set_protect( (((AC >> 5) & 0070) + a), (((0x0080 >> a) & AC)? 1 : 0) ) ;
				}
			}
			break ;

		case 2:	/*  Initiate Page Check  */
			n840_set_pcheck( AC ) ;
			break ;

		case 3:	/*  Load Protection Control  */
			//### DEV_CLR_INTR( INT_MAP ) ;		/*  clear any map interrupts	*/
			//### DEV_CLR_INTR( INT_ION_MAP ) ;	/* no interrupts until MAP change */
			n840_set_status( AC ) ;
			break ;
			}
		break ;


	case ioDIB:	/*  DIB x, MMPU  -  Read invalid address */
		iodata = map_v_addr & DMASK ;
		break ;

	case ioDOB:	/*  DOB x, MMPU  -  <ignored by DG>  */
		break ;

	case ioDIC:	/*  DIC x, MMPU  -  read status  */
		iodata = n840_get_status()  ;
		break ;

	case ioDOC:	/*  DOC x, MMU  -  <ignored by DG>  */
		break ;

	case ioSKP:	/*  SKPxx  -  should never come here  */
		return ( iodata | (SCPE_IERR << IOT_V_REASON) ) ;
		break ;
		}
	IO_TRACE_RETURN_AC( map_debug, stderr )
	switch ( pulse & 0x03 )
		{
	case iopN:	/*  -  */
		break ;

	case iopS:	/*  S  -  enable user map  */
		/*
		sanity checks:
		if in SC mode
		if map_pending != 0
		if map_new_status != -1
		*/
//###		MAP_CLR_BITS( MAP_S_SC ) ;		/* clear current status SC flag */
		if (map_new_status == -1)
			{
			map_new_status = map_status ;
			}
//###		map_new_status |= (MAP_S_PME /* no! | MAP_S_PMI */ ) ;	/* set flags for next indirect access */
		map_new_status |= MAP_S_PME ;		/* 840 implicit change to mapped mode */
		DEV_CLR_INTR( INT_ION_MAP ) ;		/* inhibit hardware interrupts */
		break ;
			
	case iopC:	/*  C  -  supervisor call  */
		/*  DG does not document this but trap in both mapped and
		 *  unmapped modes does the same thing(!)
		 *  (let Nova 840 INT_TRAP code handle situation)
		 */
		DEV_SET_INTR( INT_TRAP ) ;
		DEV_CLR_INTR( INT_ION_MAP ) ;
		break ;

	case iopP:	/*  P  -  enable single cycle  */
		/* sanity checks: SC already enabled, map_pending != 0, map_new_status == -1, etc. */

		// NOTE:
		// 	this instruction should clear the status register(!);
		// 	3rd memory reference is in mapped mode, and succeeding ones until "EXEC" mode;
		//	 then user map is disabled and succeeding done in supervisor mode.

		DEV_CLR_INTR( INT_ION_MAP ) ;		/* inhibit device interrupts */
		MAP_SET_BITS( MAP_S_SC ) ;		/* set SC flag (MAP mode A is assumed) */
		MAP_CLR_BITS( (MAP_V_WRITE | MAP_V_VALIDITY | MAP_V_INDIRECT | MAP_V_IO | MAP_V_AUTOINDEX /* AI not really on 840 */) ) ;
		map_pending = 3 ;			/* wait 3 memory cycles */
		break ;
		}
	IO_TRACE_RESULT( map_debug, stderr, iodata )
	return ( iodata ) ;
	}


/************************************************************************/
/*			    Nova 3 and Nova 4 MAPS			*/
/************************************************************************/
/*
 				Nova 3 MMPU
				===========

 	MAP <002>
	=========

            :           :           :           :           :           :
	  0 : 1   2   3 : 4   5   6 : 7   8   9 : 10  11  12: 13  14  15:
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | UM|DCH|PMI| -   -   -   -   -   - |SWP|SAB|AIP|DFP|IOP| WP|A/B|  DIA:  Read MAP Status
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | UM|DCH| -   -   -   -   -   -   - |SWP|SAB|AIP|DFP|IOP| WP|A/B|  DOA:  Write MAP Status
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |ANY|   logical page    | 0   0   0 | SC| VV|AIV|DFV|IOV|WPV|A/B|  DIB:  Read Violation Data
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |SEL|   Logical Page    |A/B| WP| VP|       Physical Page       |  DOB:  Load MAP
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0 |  DIC:  <ignored>
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   - |  DOC:  <ignored>
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	  0 : 1   2   3 : 4   5   6 : 7   8   9 : 10  11  12: 13  14  15:
            :           :           :           :           :           :

	S	"reserved for future use"
	C	clear violation status word, clear MAP BUSY flag
	P	second non-DCH memory access after the issuance of this
		command is mapped using the map indicated by the Single
		Cycle Select bit in the map status word.


 	MAP1 <003>
	==========

            :           :           :           :           :           :
	  0 : 1   2   3 : 4   5   6 : 7   8   9 : 10  11  12: 13  14  15:
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |SEL|   Logical Page    |A/B| WP| VP|     Physical Page         |  DIA:  Page Check
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |SEL|   Logical Page    |A/B| -   -   -   -   -   -   -   -   - |  DOA:  Initiate Page Check
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0 |                    logical address                        |  DIB:  Read Violation Address
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   - |  DOB:  <ignored>
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0 |  DIC:  <ignored>
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | -   -   -   -   -   -   -   -   -   -   -   -   -   -   -   - |  DOC:  <ignored>
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	  0 : 1   2   3 : 4   5   6 : 7   8   9 : 10  11  12: 13  14  15:
            :           :           :           :           :           :

	S	"reserved for future use"
	C	disables the user and DCH map portions of the map;
		initialize all internal MAP logic;
		"For diagnostic use only"
	P	"reserved for future use"

	IORST	<ignored> (Not really - DG doc is suspect)
	MSKO	<ignored>
	INTA	<ignored>


	A/B	0 = A map, 1 = B map
	AIP	AutoIndex Protect
	AIV	AutoIndex Protect Violation
	ANY	Set if any of bits 10 - 14 are = 1.
	DCH	Data Channel Map
	DFP	Defer Protect
	DFV	Defer Protect Violation
	IOP	I/O Protect
	IOV	I/O Protect Violation
	PMI	Program Map Inhibit (overrides UM)
	SAB	Single Cycle map: 0 = map A, 1 = map B
	SC	Single Cycle was enabled during violation
	SEL	SELect map: 0 = user map, 1 = data channel map	
	SWP	Single Cycle Write Protect
	UM	User Map active
	VP	Validity Protect (if bits 7 and 9-15 = 1)
	VV	Validity Protect Violation
	WP	Write Protect
	WPV	Write Protect Violation


	(#) write protect/validity protect flag
*/

	/*--------------------------------------------------------------*/
	/*			   nmap_set_status			*/
	/*--------------------------------------------------------------*/

uint32 nmap_set_status( uint16 statum )
	{
	/*
	immediate update:	DCHM DCHE, SC_MAP_B, SC_WP
		DCH enable
		SC MAP select A/B
		SC WP
		(preserve PME, PMI, AIP, DP, WP PMAP-B)

	defer update:		AIP, DP, IOP, WP, PMAP B
		AIP
		IOP
		WP
		PMAP A/B
		PMI <--- 0
		PME
		clear map change flag
		clear PMI
		set PMAP_B select, PME, and map protection enables, and WP enable

	map change:
		clear map change flag
		clear PMI
		set PME, AIP, IND< IO, WP, PMAP-B frpm pending

	 */

	/*  coded for Nova 4/X MAP which always waits for	*/
	/*  defer before changing map state.			*/
	/*  (what about DOA during single cycle?)	*/
	DEV_CLR_BUSY( INT_MAP ) ;
	DEV_CLR_DONE( INT_MAP ) ;

	DEV_CLR_INTR( INT_MAP ) ;	/* clear any map interrupts	*/
	DEV_CLR_INTR( INT_ION_MAP ) ;	/* no interrupts until MAP change */

	MAP_SET_DNUM( 0 ) ;

	map_status &= (MAP_S_PME | MAP_S_PMI | MAP_S_AUTOINDEX | MAP_S_INDIRECT | MAP_S_IO | MAP_S_WRITE | MAP_S_PMAP_B) ;
	MAP_CLR_BITS( MAP_S_DME | MAP_S_SC_WP | MAP_S_SMAP_B ) ;
	if (statum & N4MAP_S_SC_WP)
		{ MAP_SET_BITS( MAP_S_SC_WP ) ; }
	if (statum & N4MAP_S_SC_B)
		{ MAP_SET_BITS( MAP_S_SMAP_B ) ; }
	if (statum & N4MAP_S_DENABLE)
		{
		MAP_SET_DNUM( 1 ) ;
		MAP_SET_BITS( MAP_S_DME ) ;
		}
	map_new_status = ( ((statum & N4MAP_S_PENABLE ) ? MAP_S_PME       : 0)
		         | ((statum & N4MAP_S_DENABLE ) ? MAP_S_DME       : 0)
	    //###        | ((statum & N4MAP_S_PINHIB  ) ? MAP_S_PMI       : 0)
		         | ((statum & N4MAP_S_SC_WP   ) ? MAP_S_SC_WP     : 0)
		         | ((statum & N4MAP_S_SC_B    ) ? MAP_S_SMAP_B    : 0)

		         | ((statum & N4MAP_S_AI      ) ? MAP_S_AUTOINDEX : 0)
		         | ((statum & N4MAP_S_INDIRECT) ? MAP_S_INDIRECT  : 0)
		         | ((statum & N4MAP_S_IO      ) ? MAP_S_IO        : 0)
		         | ((statum & N4MAP_S_WP      ) ? MAP_S_WRITE     : 0)
		         | ((statum & N4MAP_S_MAP_B   ) ? MAP_S_PMAP_B    : 0)
		         ) ;

	/*  update map immediately with new DCH, SC_WP and SC_B;	*/
	/*  retain PM, AIP, DP, IOP, WP, MAP_B				*/
	/*  [Warning: DG doc lies - 1B15 is retained (map A/B select)]	*/
	//	if ( (map_status & (MAP_S_PME | MAP_S_PMI)) == MAP_S_PME )
	//		{
	//####		DEV_SET_DONE( INT_MAP ) ;
	//		}
	//###	ion_defer = INT_NO_ION_PND ;	/*  delay 1 instruction before	*/
	//	if ( (map_status & (MAP_S_PME | MAP_S_PMI | MAP_S_PMAP_B)) != (map_new_status & (MAP_S_PME | MAP_S_PMI | MAP_S_PMAP_B)) )
	//		{
	//	if ( statum & N4MAP_S_PENABLE )
	//	 //###   if ( ! (statum & N4MAP_S_PINHIB) )
	//		{
	//		/* inhibit device interrupts until PMAP is turned on */
	//		map_new_status = map_status ;
	//		DEV_CLR_INTR( INT_ION_MAP ) ;	/* no interrupts until MAP change */
	//		map_new_status |= MAP_S_PME ;
	//		}
	//		}
	//	else
	//		{
	//		map_new_status = -1 ;
	//		}
	/*  Nova 4 unconditionally waits until next defer before updating the
	 *  rest of the map, Nova 3 checks for state change in 3 bits...
	 *  but worry about that in some future release, eh?
	 */
	return ( map_status ) ;
	}


	/*--------------------------------------------------------------*/
	/*			   nmap_get_status			*/
	/*--------------------------------------------------------------*/

uint32 nmap_get_status( void )
	{
	uint32	statum ;

	statum = (
		 ((map_status & MAP_S_PME)	  ? N4MAP_S_PENABLE	: 0)
	       | ((map_status & MAP_S_DME)	  ? N4MAP_S_DENABLE	: 0)
	       | ((map_status & MAP_S_PMI)        ? N4MAP_S_PINHIB	: 0)
	       | ((map_status & MAP_S_SC_WP)	  ? N4MAP_S_SC_WP       : 0)
	       | ((map_status & MAP_S_SMAP_B)     ? N4MAP_S_SC_B	: 0)
	       | ((map_status & MAP_S_AUTOINDEX)  ? N4MAP_S_AI		: 0)
	       | ((map_status & MAP_S_INDIRECT)   ? N4MAP_S_INDIRECT	: 0)
	       | ((map_status & MAP_S_IO)         ? N4MAP_S_IO		: 0)
	       | ((map_status & MAP_S_WRITE)      ? N4MAP_S_WP		: 0)
	       | ((map_status & MAP_S_PMAP_B)     ? N4MAP_S_MAP_B	: 0)
		 ) ;
	if (statum & N4MAP_S_PINHIB)
		{
		statum &= ~(MAP_S_PME) ;  //###
		}
	return ( statum & 0xFFFF ) ;
	}


	/*--------------------------------------------------------------*/
	/*			   nmap_set_pcheck			*/
	/*--------------------------------------------------------------*/

uint32 nmap_set_pcheck( uint16 ac )
	{
	int	phys_page ;
	int	map_num ;

	map_check = ac & 0xFE00 ;
	map_num = ((map_check & N4MAP_P_DMAP)? MAP_DCH_OFFSET : 0)
		+ ((map_check & N4MAP_P_MAP_B)? 2 : 1) ;
	phys_page = map_get_page( map_num, ((map_check >> 10) & 037) ) ;
	map_check = (map_check & 0xFE00)
			|  (phys_page & 0xFF)
			| ((phys_page & MAP_A_WP)?  N4MAP_P_WP : 0)
			| ((phys_page & MAP_A_VP)? (N4MAP_P_VP | N4MAP_P_WP) : 0)
			;
	return( map_check ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    nmap_map_init			*/
	/*--------------------------------------------------------------*/

void nmap_map_init( void )
	{
	map_initialize() ;
	map_check = 0xFFFF ;		/*  $$ Nova 4/X quirk	*/
	map_pmax  = 2 ;
	map_dmax  = 2 ;
	}


	/*--------------------------------------------------------------*/
	/*		  Nova 3 and Nova 4 MAP instruction		*/
	/*--------------------------------------------------------------*/

uint32 nmap_instruction( uint32 pulse, uint32 code, uint32 AC )
	{
	uint32   iodata;

	iodata = 0 ;
	IO_TRACE_INST( map_debug, stderr )
	switch ( code & 0x07 )
		{
	case ioNIO:	/*  NIOx MMPU  -  no operation  */
		break ;

	case ioDIA:	/*  DIA x, MMPU  -  Read Map Status  */
		iodata = nmap_get_status() ;
		break ;

	case ioDOA:	/*  DOA x, MMPU  -  Write Map Status  */
		DEV_CLR_BUSY( INT_MAP ) ;
		DEV_CLR_DONE( INT_MAP ) ;
		DEV_CLR_INTR( INT_MAP ) ;	/*  clear any map interrupts	*/
		DEV_CLR_INTR( INT_ION_MAP ) ;	/* no interrupts until MAP change */
		nmap_set_status( AC ) ;
		break ;

	case ioDIB:	/*  DIB x, MMPU  -  Read Violation Data  */
		iodata = map_v_data ;
		break ;

	case ioDOB:	/*  DOB x, MMU  -  Load Map  */
		map_set_page(	(((AC & N4MAP_L_MAP_B)? 2 : 1) + ((AC & N4MAP_L_DMAP)? MAP_DCH_OFFSET : 0)),
				((AC >> 10) & 0x01F),
				    (AC & 0x00FF)
				| (((AC & 0x01FF) == 0x01FF)
					? MAP_A_VP
					: ((AC & N4MAP_L_WP)? MAP_A_WP : 0))
			   ) ;
		break ;

	case ioDIC:	/*  DIC x, MMPU  -  <unused by DG (what about LTX?)>  */
		AC = 0 /* should be bus invalid data */ ;
		break ;

	case ioDOC:	/*  DOC x, MMPU  -  <unused by DG (what about LTX?)>  */
		break ;

	case ioSKP:	/*  SKPxx  MMU1  -  should never come here  */
		return ( iodata | (SCPE_IERR << IOT_V_REASON) ) ;
		}
	IO_TRACE_RETURN_AC( map_debug, stderr )
	switch ( pulse & 0x03 )
		{	/*  (okay, I know this could be optimized)  */
	case iopN:	/*     -  <ignored by DG>  */
		break ;

	case iopS:	/*  S  -  <ignored by DG>  */
		break ;

	case iopC:	/*  C  -  clear map  */
		map_v_data  = 0 ;			/*  clear validity data word	*/
		DEV_CLR_BUSY( INT_MAP ) ;		/*  clear DCH error indicator	*/
		MAP_CLR_BITS( MAP_V_AUTOINDEX | MAP_V_INDIRECT | MAP_V_IO | MAP_V_WRITE ) ;
		break ;

	case iopP:	/*  P  -  Enable Single Cycle  */
		// set PMI
		// set SC
		// (inhibit interrupts?)
		/* sanity checks: already enabled, pmi set, cycle != 0, new map == -1, SC set, etc.  */
		DEV_CLR_INTR( INT_ION_MAP ) ;
		MAP_SET_BITS( MAP_S_SC ) ;
		map_pending = 2 ;
		break ;
		}

	IO_TRACE_RESULT( map_debug, stderr, iodata )
	return ( iodata ) ;
	}


	/*--------------------------------------------------------------*/
	/*		  Nova 3 and Nova 4 MAP1 instruction		*/
	/*--------------------------------------------------------------*/

uint32 nmap1_instruction( uint32 pulse, uint32 code, uint32 AC )
	{
	int32   iodata;

	iodata = 0 ;
	IO_TRACE_INST( map_debug, stderr )
	switch ( code & 0x07 )
		{
	case ioNIO:	/*  NIOx MMPU1  -  no operation  */
		break ;

	case ioDIA:	/*  DIA x, MMPU1  -  Page Check  */
		iodata = map_check ;
		break ;

	case ioDOA:	/*  DOA x, MMPU1  -  Initiate Page Check  */
		nmap_set_pcheck( AC ) ;
		break ;

	case ioDIB:	/*  DIB x, MMPU1  -  Read Violation Address  */
		iodata = map_v_pc & 0x7FFF ;
		if (CPU_IS_NOVA_3)
		    if ( ! (map_status & (MAP_V_IO | MAP_V_WRITE | MAP_V_AUTOINDEX | MAP_V_VALIDITY | MAP_V_INDIRECT)) )
			{
			/*  no violation condition currently exists -
			 *  DG diagnostic mode returns current PC value...
			 *  (Nova 3 clocks 'pc' into 'mmpu_v_pc' only when error
			 *   occurs, else just reads the current 'pc')
			 */
			iodata = (PC - 1) & AMASK ;  /*  (allow 64KW)  */
			}
		break ;

	case ioDOB:	/*  DOB x, MMPU1  -  <unused by DG>  */
		break ;

	case ioDIC:	/*  DIC x, MMPU1  -  <unused by DG>  */
                iodata = 0 /* should be bus invalid data */ ;
		break ;

	case ioDOC:	/*  DOC x, MMPU1  -  <unused by DG>  */
		break ;

	case ioSKP:	/*  SKPxx  MMU1  -  should never come here  */
		return ( iodata | (SCPE_IERR << IOT_V_REASON) ) ;
		}
	IO_TRACE_RETURN_AC( map_debug, stderr )
	switch ( pulse & 0x03 )
		{	/*  (okay, I know this could be optimized)  */
	case iopN:			break ; /* - - ignored */
	case iopS:			break ; /* S - ignored */
	case iopC: nmap_map_init() ;	break ; /* C - clear map */
	case iopP:			break ; /* P - ignored */
		}
	IO_TRACE_RESULT( map_debug, stderr, iodata )
	return ( iodata ) ;
	}


/************************************************************************/
/*			     Generic Eclipse Map			*/
/************************************************************************/
/*
 				Eclipse MMPU
				============
 	MAP <003>
	=========

            :           :           :           :           :           :
	  0 : 1   2   3 : 4   5   6 : 7   8   9 : 10  11  12: 13  14  15:
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0   0 |IOV|WPV|DFV|SCV|    MAP    |LEF|IOP| WP|DFP| AB|DCH|USR|  DIA:  Read MAP Status
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | -   -   -   -   -   - |    MAP    |LEF|IOP| WP|DFP| AB|DCH|USR|  DOA:  Load MAP Status
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0 |  DIB:  <ignored>
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | -   -   -   -   -   - |          Physical Page                |  DOB:  Map Page 31
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | WP|   Logical Page    |          Physical Page                |  DIC:  Page Check
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | - |   Logical Page    |          Physical Page                |  DOC:  Initiate Page Check
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	  0 : 1   2   3 : 4   5   6 : 7   8   9 : 10  11  12: 13  14  15:
            :           :           :           :           :           :


	  0 : 1   2   3 : 4   5   6 : 7   8   9 : 10  11  12: 13  14  15:
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | WP|   Logical Page    |          Physical Page                |  LMP instruction
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+

			Map Single Cycle, Disable User Mode		   NIOP <ac>, MAP instruction


	A/B	0 = A map, 1 = B map
	DCH	Data Channel Map
	DFP	Defer Protect
	DFV	Defer Protect Violation
	IOP	I/O Protect
	IOV	I/O Protect Violation
	MAP	map select
	SC	Single Cycle was enabled during violation
	USR	User Map active
	VP	Validity Protect (if bits 7 and 9-15 = 1)
	VV	Validity Protect Violation
	WP	Write Protect
	WPV	Write Protect Violation

	IORST		disable map
			clear status register

	Note:	2-user map Eclipse model shown (Eclipse S/140 baseline)
*/

/*$$$

#ifndef	CPU_IS_ECLIPSE_S120

#define CPU_IS_ECLIPSE_S120		0
#define CPU_IS_ECLIPSE_S140_S280_C380	1
#define CPU_IS_ECLIPSE_S280_C380	0

#endif
$$$*/

#define	RET_IO_INSTRUCTION		SCPE_IERR


//### #define	ECL_PAGE_MASK	00377 		/* 256 KW test, 01777 for bigger machines - may be machine dependent */
#define	ECL_PAGE_MASK	01777		/* 256 KW test, 01777 for bigger machines */




		/*----------------------------------------------*/
		/*		    emap_xmap			*/
		/*----------------------------------------------*/

	uint16 emap_xmap( uint16 emap_num )
		{
		uint16	map_num ;

		/* convert from Eclipse status word map number (0-7) to our internal map number (0-9) */
		/* (map number is retained in emap_status[6:8]) */
		/* (mask off/limit to pmax or dnum_max in next rev?) */

		map_num = ( ((emap_num >> 8) & 0x0001)	/* A/B map: B7 value --> B15 (001) */
			  | ((emap_num >> 6) & 0x0002)	/* C/D map: B8 value --> B14 (002) */
			  )
			   + 1 ;			/* + 1 = our mapped table entry  */
		if ( emap_num & EMAP_S_MAP_DCH /* if this is a DCH map (B6) */ )
			{ map_num += MAP_DCH_OFFSET ; }
		return ( map_num ) ;
		}


		/*----------------------------------------------*/
		/*		    emap_to_map			*/
		/*----------------------------------------------*/

	void emap_to_map( uint16 estatus )
		{
		map_dnum = (estatus & EMAP_S_DCH)
				? 1		/*  enable DCH mapping */
				: 0 ;		/* disable DCH mapping */
						/* (correlate with macro 'MAP_DMAP_ENABLED') */

		/* (Note: this also clears all violation flags) */

		map_status   = (  ((estatus & EMAP_S_LEF     ) ? MAP_S_LEF	: 0)
				| ((estatus & EMAP_S_IO      ) ? MAP_S_IO	: 0)
				| ((estatus & EMAP_S_WP      ) ? MAP_S_WRITE	: 0)
				| ((estatus & EMAP_S_INDIRECT) ? MAP_S_INDIRECT	: 0)
				| ((estatus & EMAP_S_DCH     ) ? MAP_S_LPMAP	: 0)
				| ((estatus & EMAP_S_DCH     ) ? MAP_S_DME	: 0)
				| ((estatus & EMAP_S_MAP_B   ) ? MAP_S_SMAP_B	: 0)
				| ((estatus & EMAP_S_NME     ) ? MAP_S_SMAP_C	: 0)
				| /* this is always enabled */   MAP_S_VALIDITY
			       ) ;
		if (estatus & EMAP_S_UM)
			{
			map_pnum = ( ((estatus >>  2) & 0x0001)		/* EMAP_S_MAP_B  B13 value --> B15 */
				   | ((estatus >> 15) & 0x0002)		/* EMAP_S_NME     B0 value --> B14 */
				   )
				   + 1 ;				/* + 1 = our mapped table entry  */
			if (map_debug)
				{ printf( "change to map: %d \n", map_pnum ) ; }
			}
		}


	/*--------------------------------------------------------------*/
	/*			   emap_set_status			*/
	/*--------------------------------------------------------------*/

uint32 emap_set_status( uint16 statum )
	{
	/* set Eclipse Map status - statum is map instruction format */
//###	DEV_CLEAR_INTR( INT_MAP )		/*  clear any map interrupts	*/
//###	DEV_SET_INTR( INT_NO_ION_MAP_DEFER )	/*  allow device interrupts	*/

	DEV_CLR_INTR( INT_MAP ) ;		//###	intr_map( 0 ) ;
	DEV_SET_INTR( INT_ION_MAP ) ;		//###	intr_mdefer( 1 ) ;
	map_new_status = -1 ;			/*  MAP:  assume no deferred startup	*/

	if (map_debug)
		{ printf( "status MAP: %d \n", (statum >> 7) & 007 ) ; }

	/* (retain any status bits in B1 - B5) */
	emap_status	= (statum  &	(EMAP_S_NME | EMAP_S_MAP_NUM | EMAP_S_LEF | EMAP_S_IO | EMAP_S_WP
					| EMAP_S_INDIRECT | EMAP_S_MAP_B | EMAP_S_DCH | EMAP_S_UM)
					) ;
	map_dnum = (emap_status & EMAP_S_DCH)
			? 1		/*  enable DCH mapping */
			: 0 ;		/* disable DCH mapping */
					/* (correlate with macro 'MAP_DMAP_ENABLED') */

	if (statum & EMAP_S_UM)			/*  (really User Enable bit)	*/
		{
		DEV_CLR_INTR( INT_ION_MAP ) ;	/* intr_mdefer( 0 ) ; */
						/* inhibit interrupts (via special MAP flag) */
		map_new_status = 1 ;		/* wait for appropriate indirect mem reference */
		}				/* or special return instruction */
	return ( map_status ) ;
	}



	/*--------------------------------------------------------------*/
	/*			   emap_get_status			*/
	/*--------------------------------------------------------------*/

uint16 emap_get_status( void )
	{
	uint16	statum ;

	/*### S/140 is baseline in this rev  */

//			0	1
// EMAP_S_NME	B0	0	1
// EMAP_S_MAP_B	B13	0	1

	statum  = emap_status & ~(/* EMAP_S_NME | */ EMAP_S_MPN | EMAP_S_SC | EMAP_S_UM /* | EMAP_S_MAP_B */) ;  /* clear bits, then */
	statum |= (((map_status & MAP_S_INT_IN_USER) ?	EMAP_S_UM	: 0)	/* were we in user mode last interrupt */
		 | ((map_status & MAP_V_IO	   ) ?	EMAP_V_IO	: 0)	/* set violation bits */
		 | ((map_status & MAP_V_WRITE	   ) ?	EMAP_V_WP	: 0)
		 | ((map_status & MAP_V_INDIRECT   ) ?	EMAP_V_INDIRECT	: 0)
		 | ((map_status & MAP_S_LAST_SC    ) ?  EMAP_S_SC       : 0)	/* and "last mapped mem ref was in SC mode" flag */
		 | ((map_status & MAP_S_PMAP_B     ) ?  EMAP_S_MAP_B    : 0)
		 | ((map_status & MAP_S_PMAP_C     ) ?  EMAP_S_NME      : 0)
		  ) ;
//	if ( 1 ) /* S/120-type MAP */ 
//		{
//		//### S/140, S/120
//		statum |= () ;
//		//### S/120
//		statum |= () ;
//		}

	/*### what about LEF mode? */
	return( statum & 0xFFFF ) ;
	}


	/*--------------------------------------------------------------*/
	/*			   emap_set_pcheck			*/
	/*--------------------------------------------------------------*/

uint32 emap_set_pcheck( uint16 ac )
	{
	emap_status = (ac & EMAP_S_MAP_NUM) | (emap_status & ~EMAP_S_MAP_NUM) ;
//%%%	map_page_check = (ac >> 10) & 037 ;
	emap_pcheck = ac ;
	return ( 0 ) ;
	}


	/*--------------------------------------------------------------*/
	/*			   emap_get_pcheck			*/
	/*--------------------------------------------------------------*/

uint32 emap_get_pcheck( void )
	{
	uint32	tmp ;

	/* emap_status contains which map, emap_pcheck contains which page */
	tmp = map_get_page( emap_xmap(emap_status), ((emap_pcheck >> 10) & 037) ) ;
	tmp = ((tmp & (MAP_A_WP | MAP_A_VP))? 0x8000 : 0) /* WP bit */
	    | ((emap_status & EMAP_S_MAP_NUM) << 5)  /* map value */
	    |  (tmp & 01777)  ;
	return( tmp ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    emap_set_sc				*/
	/*--------------------------------------------------------------*/

uint32	emap_set_sc( void )
	{
	/*  ION inhibited from here to end of next LDA, ELDA,
	 *  STA or ESTA (S/120) instruction or IORST.
	 *
	 *  if mapped
	 *	turn off map
	 *  else (unmapped)
	 *	execute 'till next LDA/STA[/ELDA/ESTA for MicroBird (and S/280-C/380?)]
	 *	1st memory cycle is mapped
	 *	map again disabled
	 */

	/*  (Note:  single cycle gets cleared by NIOP! <but not on S/140 I don't believe>)  */

	if (MAP_PMAP_ENABLED /* MMPU_PMAP_ENABLED */)
		{
		/*  immediately disable program mapping  */

		MAP_SET_PNUM( 0 ) ;			/* disable map */
		MAP_CLR_BITS( MAP_S_PME ) ;
		}
	else
		{
		emap_status &= (EMAP_S_NME | EMAP_S_MAP_NUM | EMAP_S_LEF | EMAP_S_IO | EMAP_S_WP | EMAP_S_INDIRECT
				| EMAP_S_MAP_B | EMAP_S_DCH | EMAP_S_UM) ;

		MAP_CLR_BITS( (MAP_S_SC /* <--- not on S/140 */ | MAP_V_IO | MAP_V_WRITE | MAP_V_INDIRECT) ) ;
		/*
		** S/140 - last MAP fault was during SC,
		** S/120 - last MAP reference was for SC
		*/
	//bkr	if ( CPU_IS_ECLIPSE_S140 )
		if ( 0 ) //### ! CPU_IS_ECLIPSE_S140_S280_C380 )
			{
			/*   Not S/140, S/280, C/380  */
			MAP_SET_BITS( MAP_S_SC ) ;
			}

		MAP_CLR_BITS( (MAP_V_IO | MAP_S_LEF | MAP_V_WRITE | MAP_V_VALIDITY | MAP_V_INDIRECT) ) ;
//###		MAP_SET_BITS(  MAP_S_SC  ) ;		/* set our SC mode flag */
//###		MAP_S_SC set only when that mem ref is done, use 'map_ecl_sc' as SC mode indicator

//###		DEV_CLEAR_INTR( INT_NO_ION_MAP_DEFER ) ;/*  inhibit device interrupts	*/
//###		DEV_SET_INTR( INT_SINGLE_CYCLE )	/*  set single-cycle mode	*/
		DEV_CLR_INTR( INT_ION_MAP ) ; //### intr_mdefer( 0 ) ;
		map_ecl_sc = 1 ;			/* set Eclipse-specific SC flag */
		}
	return ( 0 ) ;
	}


	/*--------------------------------------------------------------*/
	/*			      emap_lmp				*/
	/*--------------------------------------------------------------*/

void emap_lmp( uint16 datum )
	{
	uint32		dch_crock ;
	int		ecl_map ;

	/*
	**	S/230
	**	C/330
	**
	**	S/130	WP	B0
	**		VP	B0 +
	**
	**	S/120	WP	B0
	**		VP	B0 + B[6-15] = 1    (0101777)
	**
	**	S/140	WP	B0
	**		VP	B0 + B[6-15] = 1    (0101777)
	**
	**	S/280	<same>
	*/
	ecl_map = emap_xmap( emap_status ) ;
	dch_crock = ( 0 ) //### CPU_IS_ECLIPSE_S280_C380 && (ecl_map >= MAP_DCH_OFFSET) /* DCH bit */)
			? 0
			: ((datum & 0x8000)? MAP_A_WP : 0) ;
	map_set_page( ecl_map,					  	/*  which map  */
		 ((datum >> 10) & 037),				  	/*  logical page  */
		 ((datum & ECL_PAGE_MASK)				/*  physical page  */
		  | dch_crock				           	/*  WP  */
		  | (((datum & 0101777) == 0101777)? MAP_A_VP : 0)	/*  VP  */
		 )
		 ) ;
	if (map_debug)
		{
		printf( "map_set_page( %d, %2d, %4d  %s ) \n",
			ecl_map,
			((datum >> 10) & 037),				/*  logical page  */
			 (datum & ECL_PAGE_MASK),			/*  physical page  */
			(((datum & 0101777) == 0101777)
				?  "V  "
				: ((datum & 0x8000)
					? "  W"
					: "   ") )
			)
			;
		}
	}


#define	EMAP_S120	0			/* for debugging */


	/*--------------------------------------------------------------*/
	/*			      emap_init				*/
	/*--------------------------------------------------------------*/

void emap_init( void )
	{
	int	a, b ;

	emap_reset() ;
	for ( a = 0 ; a < 5 ; a++ )
	    for ( b = 0 ; b < 32 ; b++ )
		{
		map_set_page( (0 + a), b, b ) ;
		map_set_page( (5 + a), b, b ) ;
		}
	map_pmax   = 2 ;		/*  FIXME!  */
	map_dmax   = 2 ;		/*  FIXME!  */

if ( EMAP_S120 /* S/120, S/280, C/380  */ )
	{
	map_pmax = 4 ;
	map_dmax = 4 ;
	}
else
	{
	map_pmax = 2 ;
	map_dmax = 4 ;
	}

	map_status = 0 ;		//### !!!!
	}


	/*--------------------------------------------------------------*/
	/*			     emap_reset				*/
	/*--------------------------------------------------------------*/

void emap_reset( void )
	{
	map_initialize() ;

	/* Eclipse-specific items */

	map_pmax =  2 ;			/* indicate map is supported (S/140 default) */
	if ( EMAP_S120 ) /* [not S/20(!),] S/120, DG/10/20/30, S/280, C/380*/
		{
		map_pmax = 4 ;
		map_dmax = 4 ;
		}

/* ^^^  !!!! FIXME !!!!  machine-dependent !  */
emap_status &= (~ EMAP_S_MPN) ;

if ( 1 ) //### EMAP_S120)
	{
	emap_status &= ~(0172) ;	/* clear bits 9, 10, 11, 12, 14 */
	}

if ( 0 )
	{
	emap_status	=  0 ;
/* ^^^  !!!! FIXME !!!!  machine-dependent !  */
	if ( 0 ) 
		emap_pcheck	= -1 ;			/* S/140 quirk */
	}

	}


/************************************************************************/
/*			   Eclipse MMPU emulation			*/
/************************************************************************/


	/*------------------------------------------------------*/
	/*		        emap_instruction		*/
	/*------------------------------------------------------*/

uint32 emap_instruction( uint32 pulse, uint32 code, uint32 AC )
	{
	int32   iodata;

	iodata = AC ;		/* return original AC value in case MAP does not exist */
	IO_TRACE_INST( map_debug, stderr )
	if (map_pmax > 0) /* if MAP defined */
		{
		switch ( code & 0x07 )
			{
		case ioNIO:						break ;	/*  NIOx MMPU  -  no operation (maybe pulse!) */
		case ioDIA: iodata = emap_get_status() ;		break ; /*  DIA x, MMPU  -  Read Map Status  */
		case ioDOA: emap_set_status( AC ) ;			break ;	/*  DOA x, MMPU  -  Load Map Status  */
		case ioDIB: iodata = 0 ;				break ;	/*  DIB x, MMPU  -  <ignored by DG>  */
		case ioDOB: map_set_page(0,31,(AC & ECL_PAGE_MASK)) ;	break ;	/*  DOB x, MMPU  -  Map Page 31  */
										/*  map must be OFF according to DG
										    documentation, BUT it lies!  */
										/*  map unmapped magic page 31 to physical
										    page specified */
		case ioDIC: iodata = emap_get_pcheck() ;		break ; /*  DIC x, MMPU  -  Page Check  */
		case ioDOC: emap_set_pcheck( AC ) ;			break ; /*  DOC x, MMPU  -  Initiate Page Check  */
		case ioSKP: return (iodata | (SCPE_IERR << IOT_V_REASON)); 	/*  SKPxx  MMU  -  should never come here  */
			}
		IO_TRACE_RETURN_AC( map_debug, stderr )
		switch ( pulse & 0x03 )
			{
		case iopN: 			break ;	/*     -  <ignored by DG>  */
		case iopS: 			break ;	/*  S  -  <ignored by DG>  */
		case iopC:			break ;	/*  C  -  <ignored by DG>  */
		case iopP: emap_set_sc() ;	break ;	/*  P  -  Enable Single Cycle  */
			}
		}
	IO_TRACE_RESULT( map_debug, stderr, iodata )
	return ( iodata ) ;
	}


/************************************************************************/
/*                           end of NOVA_MAP.C                          */
/************************************************************************/
