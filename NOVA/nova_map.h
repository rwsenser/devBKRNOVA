/************************************************************************/
/*                                                                      */
/*                           N O V A _ M A P . H                        */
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

#ifndef	_NOVA_MAP_H_

#define	_NOVA_MAP_H_

	/*==============================================================*/
	/*		     Abstract memory MAP subsystem		*/
	/*==============================================================*/

		/*----------------------------------------------*/
		/*		 MAP page attributes		*/
		/*----------------------------------------------*/

#define	MAP_A_RP		0x40000000		/*  read     protected		*/
#define	MAP_A_WP		0x20000000		/*  write    protected		*/
#define	MAP_A_EP		0x10000000		/*  execute  protected		*/
#define	MAP_A_VP		0x08000000		/*  validity protected		*/
#define	MAP_A_PMASK		0x0000003F		/*  physical page number mask	*/
							/* [32 KW or 64 KW]		*/

		/*----------------------------------------------*/
		/*		     MAP status			*/
		/*----------------------------------------------*/

							/*-----------   flags   --------*/
#define	MAP_S_PME		0x80000000		/*  program map enable		*/
#define	MAP_S_DME		0x40000080		/*  Data Channel map enable	*/
#define	MAP_S_PMI		0x20000000		/*  program map inhibit		*/
#define	MAP_S_SC		0x10000000		/*  in Single Cycle mode	*/
#define	MAP_S_SMAP_B		0x08000000		/*  SC MAP B			*/
#define	MAP_S_SMAP_C		0x04000000		/*  SC MAP C			*/
#define	MAP_S_SC_WP		0x02000000		/*  Single Cycle Write Protect	*/
#define	MAP_S_PMAP_B		0x01000000		/*  program MAP B		*/
#define	MAP_S_PMAP_C		0x00800000		/*  program MAP C		*/
#define	MAP_S_LEF		0x00400000		/*  LEF mode (Eclipse only)	*/
#define	MAP_S_INT_IN_USER	0x00200000		/*  interrupt was in user mode	*/
#define	MAP_S_LPMAP		0x00100000		/*  load map was program map(???)	*/
#define	MAP_S_LAST_SC		0x00080000		/*  last map ref was in SC mode (ecl)	*/
							/*--------  protection  --------*/
#define	MAP_S_WRITE		0x00000002		/*  write protect		*/
#define	MAP_S_VALIDITY		0x00000004		/*  validity protect		*/
#define	MAP_S_INDIRECT		0x00000010		/*  indirect protect		*/
#define	MAP_S_AUTOINDEX		0x00000020		/*  autoindex protect		*/
#define	MAP_S_IO		0x00000040		/*  I/O access protect		*/
#define	MAP_V_SVC		0x00000100		/*  SVC (Nova 840 NIOC <MAP>)	*/
							/*--------  violations	--------*/
#define	MAP_V_WRITE		0x00001000		/*  write      violation	*/
#define	MAP_V_DCH		0x00002000		/*  DCH read/write violation	*/
#define	MAP_V_VALIDITY		0x00004000		/*  validity   violation	*/
#define	MAP_V_INDIRECT		0x00008000		/*  indirect   violation	*/
#define	MAP_V_AUTOINDEX		0x00010000		/*  autoindex  violation	*/
#define	MAP_V_IO		0x00020000		/*  I/O access violation	*/
#define	MAP_V_FPU		0x00040000		/*  FPU access violation	*/


#define	MAP_V_MASK	(MAP_V_READ | MAP_V_WRITE | MAP_V_DREAD | MAP_V_DWRITE | MAP_V_VALIDITY | MAP_V_INDIRECT | MAP_V_AUTOINDEX | MAP_V_IO)

#define	MAP_PHYS_MASK	1023				/*  intra-page mask		*/
#define	MAP_PHYS_SHIFT	  10				/*  # bits for page shifts	*/

#define	MAP_DCH_OFFSET	   5				/*  first DCH map offset in map table	*/



	/*==============================================================*/
	/*			 Nova 840 MMPU flags			*/
	/*==============================================================*/

		/*--------------------------------------*/
		/*	 MMPU load protection bits	*/
		/*--------------------------------------*/

#define	MMPU_I_MPN	0x8000		/*  internal user map enabled	*/
#define	MMPU_I_SC	0x4000		/*  internal "in SC" mode	*/
#define	MMPU_S_DEFER	0x2000		/*  set defer protection	*/
#define	MMPU_S_WP	0x1000		/*  set write protection	*/
#define	MMPU_S_IO	0x0800		/*  set I/O protection		*/
#define	MMPU_S_DCH	0x0400		/*  enable DCH mapping		*/


		/*--------------------------------------*/
		/*	  MMPU Violation Data bits	*/
		/*--------------------------------------*/

#define	MMPU_V_UM	0x8000		/*  last interrupt in user mode	*/
#define	MMPU_V_WP	0x4000		/*  write protect violation	*/
#define	MMPU_V_IO	0x2000		/*  I/O access violation	*/
#define	MMPU_V_VP	0x1000		/*  validity protect violation	*/
#define	MMPU_V_SC	0x0800		/*  violation in single-cycle	*/
#define	MMPU_V_DEFER	0x0200		/*  defer violation		*/
#define	MMPU_V_FPU	0x0100		/*  FPU write or validity error	*/
#define	MMPU_V_WPA	0x0080		/*  page is write-protected	*/


		/*--------------------------------------*/
		/*      MMPU Load Map bits and stuff	*/
		/*--------------------------------------*/

#define	MMPU_L_DMAP	0x2000		/*  data channel or program map	*/
#define	MMPU_L_LPAGE	0x1F00		/*  logical page number area	*/
#define	MMPU_L_WP	0x0080		/*  write protect		*/

#define	MMPU_L_LSHIFT	8		/*  left shift for logical page	*/
#define	MMPU_L_PPAGE	0x007F		/*  physical page number area	*/


		/*--------------------------------------*/
		/*     MMPU Initiate Page Check bits	*/
		/*--------------------------------------*/

#define	MMPU_P_DMAP	0x8000		/*  program map or dch map	*/
#define	MMPU_P_LPAGE	0x7C00		/*  logical page number area	*/
#define	MMPU_P_MAP_B	0x0200		/*  use map B			*/
#define	MMPU_P_WP	0x0100		/*  page check write protect	*/
#define	MMPU_P_VP	0x0080		/*  page check violation protect*/



	/*==============================================================*/
	/*		  Nova 3 and Nova 4 N4MAP flags			*/
	/*==============================================================*/

		/*--------------------------------------*/
		/*	    N4MAP map status bits	*/
		/*--------------------------------------*/

#define	N4MAP_S_PENABLE	0x8000		/*  program mapping enabled	*/
#define	N4MAP_S_DENABLE	0x4000		/*  DCH mapping enabled		*/
#define	N4MAP_S_PINHIB	0x2000		/*  program mapping inhibited	*/
#define	N4MAP_S_SC_WP	0x0040		/*  single cycle write protect	*/
#define	N4MAP_S_SC_B	0x0020		/*  single cycle using map B	*/
#define	N4MAP_S_AI	0x0010		/*  autoindex protect enabled	*/
#define	N4MAP_S_INDIRECT 0x0008		/*  defer protect enabled	*/
#define	N4MAP_S_IO	0x0004		/*  I/O access protect enabled	*/
#define	N4MAP_S_WP	0x0002		/*  write protect enabled	*/
#define	N4MAP_S_MAP_B	0x0001		/*  program map with map B	*/


		/*--------------------------------------*/
		/*	  N4MAP Violation Data bits	*/
		/*--------------------------------------*/

#define	N4MAP_V_ERROR	0x8000		/*  violation exists		*/
#define	N4MAP_V_SC	0x0040		/*  violation in single-cycle	*/
#define	N4MAP_V_VP	0x0020		/*  validity protect violation	*/
#define	N4MAP_V_AUTOINDEX 0x0010	/*  auto index violation	*/
#define	N4MAP_V_INDIRECT  0x0008	/*  defer violation		*/
#define	N4MAP_V_IO	0x0004		/*  I/O access violation	*/
#define	N4MAP_V_WP	0x0002		/*  write protect violation	*/
#define	N4MAP_V_MAP_B	0x0001		/*  violation in map B		*/


		/*--------------------------------------*/
		/*      N4MAP Load Map bits and stuff	*/
		/*--------------------------------------*/

#define	N4MAP_L_DMAP	0x8000		/*  data channel or program map	*/
#define	N4MAP_L_LPAGE	0x7C00		/*  logical page number area	*/
#define	N4MAP_L_MAP_B	0x0200		/*  use map B?			*/
#define	N4MAP_L_WP	0x0100		/*  write protect		*/
#define	N4MAP_L_VP	0x0080		/*  validity protect		*/

#define	N4MAP_L_LSHIFT	10		/*  left shift for logical page	*/
#define	N4MAP_L_PPAGE	0x007F		/*  physical page number area	*/


		/*--------------------------------------*/
		/*     MMPU Initiate Page Check bits	*/
		/*--------------------------------------*/

#define	N4MAP_P_DMAP	0x8000		/*  program map or dch map	*/
#define	N4MAP_P_LPAGE	0x7C00		/*  logical page number area	*/
#define	N4MAP_P_MAP_B	0x0200		/*  use map B			*/
#define	N4MAP_P_WP	0x0100		/*  page check write protect	*/
#define	N4MAP_P_VP	0x0080		/*  page check violation protect*/



	/*======================================================*/
	/*		       Generic Eclipse			*/
	/*======================================================*/

		/*--------------------------------------*/
		/*	    MMPU map status bits	*/
		/*--------------------------------------*/

					/*--------------------------------------*/
					/*		 S/120-only 		*/
					/*--------------------------------------*/
#define	EMAP_S_NME	0x8000		/*  last map enabled (1B0 + 1B13(MAP_B))*/
#define	EMAP_S_MPN	0x4000		/*  map enabled				*/

					/*--------------------------------------*/
					/*	  S/120/130/150/140/280/380	*/
					/*--------------------------------------*/
#define	EMAP_V_IO	0x2000		/*  last fault was I/O protect		*/
#define	EMAP_V_WP	0x1000		/*  last fault was write protect	*/
#define	EMAP_V_INDIRECT	0x0800		/*  last fault was defer protect	*/
#define	EMAP_S_SC	0x0400		/*  last reference was in single cycle	*/
#define	EMAP_S_MAP_NUM	0x0380		/*  map for next LMP instruction	*/
#define	EMAP_S_MAP_DCH	0x0200		/*  map is for DCH			*/
#define	EMAP_S_LEF	0x0040		/*  LEF mode is enabled			*/
#define	EMAP_S_IO	0x0020		/*  I/O protect is enabled		*/
#define	EMAP_S_WP	0x0010		/*  write protect is enabled		*/
#define	EMAP_S_INDIRECT	0x0008		/*  indirect protec is enabled		*/
#define	EMAP_S_MAP_B	0x0004		/*  last map enabled map B		*/
					/*  (low-order 'pmap' bit on S/120)	*/
#define	EMAP_S_DCH	0x0002		/*  DCH mode is enabled			*/
#define	EMAP_S_UM	0x0001		/*  last interrupt was in user mode	*/



#undef	GBL_DEF
#undef	GBL_INIT

#ifdef	_NOVA_MAP_C_

#define	GBL_DEF				/*  globals are real variables,	*/
#define	GBL_INIT( x )	= x		/*  and initialization is done	*/

#else

#define	GBL_DEF		extern		/* globals are extern variables	*/
#define	GBL_INIT( x )			/* and no initialization exists	*/

#endif	/*  _NOVA_MAP_C_  */



C_NAME_BEGIN

	/*==============================================================*/
	/*			MAP global variables			*/
	/*==============================================================*/

GBL_DEF	uint32	map_pmax	GBL_INIT( 0 ) ;		/*  # prog maps (0 = none, else 1-4)	*/
GBL_DEF	uint32	map_pnum	GBL_INIT( 0 ) ;		/*  current active program map # 	*/
GBL_DEF	uint32	map_dmax	GBL_INIT( 0 ) ;		/*  # DCH maps (0 = none, else 1-4)	*/
GBL_DEF	uint32	map_dnum	GBL_INIT( 0 ) ;		/*  DCH map active flag	(0 == no)	*/
GBL_DEF	uint32	map_v_pc	GBL_INIT( 0 ) ;		/*  last violation PC			*/
GBL_DEF	uint32	map_v_addr	GBL_INIT( 0 ) ;		/*  last violation address		*/
GBL_DEF	uint32	map_v_code	GBL_INIT( 0 ) ;		/*  last violation code			*/
GBL_DEF	uint32	map_check	GBL_INIT( 0 ) ;		/*  initiate page check results		*/
GBL_DEF	uint32	map_status	GBL_INIT( 0 ) ;		/*  current map meta-status		*/
GBL_DEF	uint32	map_new_status	GBL_INIT( 0 ) ;		/*  new map state (Nova 3 & Nova 4 only)*/
GBL_DEF	uint32	map_pending	GBL_INIT( 0 ) ;		/*  memory ref's until map change (840)	*/
GBL_DEF	uint32	map_ecl_sc	GBL_INIT( 0 ) ;		/*  Eclipse single-cycle active	flag	*/
							/*  (wart used for Bird-specific tests)	*/

GBL_DEF	uint32	map_debug	GBL_INIT( 0 ) ;		/*  global debug flag			*/
GBL_DEF	uint32	map_v_data	GBL_INIT( 0 ) ;		///### temporary - for Nova 3/D and 4/X - should be either _addr or _pc in next rev??????


GBL_DEF	uint16	emap_status	GBL_INIT( 0 ) ;		/* (transition: Eclipse status)		*/
GBL_DEF	uint32	emap_pcheck	GBL_INIT( 0 ) ;		/* (Eclipse page check (must be uint32)	*/


	/*==============================================================*/
	/*			MAP global prototypes			*/
	/*==============================================================*/

GBL_DEF	int	map_set_protect	( int device, int value 		) ;
GBL_DEF	int	map_get_protect	( int device				) ;

GBL_DEF	int	map_get_page	( int map_num, int log_page		) ;
GBL_DEF	int	map_set_page	( int map_num, int log_page, int phys_page ) ;

GBL_DEF	void	map_change	( int is_eclipse			) ;
GBL_DEF	int	map_violation	( int code 				) ;
			

GBL_DEF	uint32	n840_set_status	( uint16 statum				) ;	/*  Nova 840  */
GBL_DEF	uint32	n840_get_status	( void					) ;
GBL_DEF	uint32	n840_set_pcheck	( uint16 ac				) ;
GBL_DEF	void	n840_map_init	( void 					) ;
GBL_DEF uint32	n840_instruction( uint32 pulse, uint32 code, uint32 AC	) ;

GBL_DEF	uint32	nmap_set_status	( uint16 statum				) ;	/*  Nova 3, Nova 4  */
GBL_DEF	uint32	nmap_get_status	( void					) ;
GBL_DEF	uint32	nmap_set_pcheck	( uint16 ac				) ;
GBL_DEF	void	nmap_map_init	( void 					) ;
GBL_DEF	uint32	nmap_instruction( uint32 pulse, uint32 code, uint32 AC	) ;
GBL_DEF	uint32	nmap1_instruction(uint32 pulse, uint32 code, uint32 AC	) ;

GBL_DEF	uint32	emap_set_status	( uint16 statum				) ;	/*  Eclipse  */
GBL_DEF	uint16	emap_get_status	( void					) ;
GBL_DEF	uint32	emap_set_pcheck	( uint16 ac				) ;
GBL_DEF	uint32	emap_get_pcheck	( void					) ;
GBL_DEF	uint32	emap_set_sc	( void 					) ;
GBL_DEF	void	emap_lmp	( uint16 datum				) ;
GBL_DEF	void	emap_init	( void 					) ;
GBL_DEF	void	emap_reset	( void 					) ;
GBL_DEF	uint32	emap_instruction( uint32 pulse, uint32 code, uint32 AC	) ;

GBL_DEF	uint16	emap_xmap	( uint16 emap_num			) ;
GBL_DEF	void	emap_to_map	( uint16 estatus 			) ;

C_NAME_END


	/*======================================================*/
	/*	     convenience macros and comments		*/
	/*======================================================*/

#define	MAP_EXISTS		(map_pmax != 0)

#define	MAP_GET_PMAX		(map_pmax)
#define	MAP_GET_DMAX		(map_dmax)

#define	MAP_SET_PMAX( x )	map_pmax = (x)
#define	MAP_SET_DMAX( x )	map_dmax = (x)

#define	MAP_GET_PNUM		(map_pnum)
#define	MAP_GET_DNUM		(map_dnum)

#define	MAP_SET_PNUM( x )	map_pnum = (x)
#define	MAP_SET_DNUM( x )	map_dnum = (x)

#define	MAP_PMAP_ENABLED	(map_pnum != 0)
#define	MAP_DMAP_ENABLED	(map_dnum != 0)

#define MAP_SET_BITS( x )	map_status = map_status |   (x)
#define MAP_CLR_BITS( x )	map_status = map_status & (~(x))

#define	MAP_LEF_ENABLED		(map_status & MAP_S_LEF)	/* (Eclipse/MV only) */
#define	MAP_IO_PROTECTED	(map_status & MAP_S_IO)
#define	MAP_WP_ENABLED		(map_status & MAP_S_WRITE)	//### should we add MAP_S_VALIDITY???

#define	MAP_GET_PAGE( m, a )	map_get_page( m, a )
#define	MAP_SET_PAGE( m, a, p )	map_set_page( m, a, p )

#define	MAP_GET_DEV( d )	map_get_protect( d )
#define	MAP_SET_DEV( d, v )	map_set_protect( d, v )


#endif	/*  _NOVA_MAP_H_  */


/************************************************************************/
/*                           end of NOVA_MAP.H                          */
/************************************************************************/
