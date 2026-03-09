/************************************************************************/
/*                                                                      */
/*                           N O V A _ D E P . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2019-2025, Wild Hare Computer Systems, Inc.,           */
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

/* nova_dep.c: DEP moving head disk simulator for Desktop Generation, DG/500 


   dep          Desktop Generation and DG/500 moving head disks


int	- common SWAP/RDZRO/DTYPE definitions for DKP/DZP/DEP.
int	- removed all UNIT_AUTO references (no AUTO size support exists due to possible ambiguities);
	  corresponding MTAB cleanup.
chg	- device initially disabled.
int	- new common 'cpu_boot_dch()' used for booting.

Mod:
	- added floppy numbers for completeness + documentation
	- added 80 MB disk, corrected two minor disk numbers
	- removed some detritus (i.e. no function in unit, removed unused #defines)


----
chg	- struct drvtyp changed to struct deptyp to fix MS Dev Studio problem.
chg	- dep_boot() now takes device code from table.
chg	- DEV_DG_REG_DEF used for common DG register def.
chg	- DEV_DIB_DEF used for DIB def.

   ??-???-??    BKR     next phase
   24-Mar-19    BKR     initial release

To Do:
	. add read-zeros option [as default]
	. allow device code change, interrupt mask bit change, for floppy support (with DZP master)


		Desktop Generation disk drives

	Model	 MB		Hd	Sect	Cyls
	-----	 --		--	----	----
	6267/68	  0.7		 1	  8	  77
	6271	 15		 6	 17	 305
 	6301	 38		 7	 17	 634
 	6336	 71		 8	 17	1023


			DG/500 disks drives
	
	Model	 MB		Hd	Sect	Cyls
	-----	 --		--	----	----
?	6267/68	  0.7		 1	  8	  77
	6506	 20		 4	 17	 614
	6507	 40		 5	 17	1923
	6508	 70		 8	 17	1023
     *	6510	  0.37		 1/2	 8/9/10	  35
	6540	 80		 7	 17	1313
	DV12	120		15	 17	 914
	6509	160		15	 17	1223



	NOTE:	Floppy drive (DJP) uses similar programming model and could be
		adapted to use this code in future (or vise versa).

		6267/6268 = diskette drive, device code <020>


   References:	DG manual(014-000000-xx xxxxxxx)



device code:	026
mask bit:	  7


DOA	specify command
DIA	read status (without previous "get sector count" command)
DIA	read status (with    previous "get sector count" command)
DOB	specify memory address
DIB	read memory address
DOC	specify word count


Commands:

 000	read
 001	<unknown>
 010	write
 011	format track
 100	diagnostic operation
 101	get sector count
 110	seek cylinder
 111	recalibrate


S	set BZ
	clear DN
	initiate command in command register
P	clear DN
C	clear BZ
	clear DN
	"initialize controller"
	current head position is lost(!)

IORST	"C" function, plus
	clear memory address


	   0   1   2   3   4   5   6   7   8   9  10  11  12  13  14  15
            :           :           :           :           :           :
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0 | 0 | drive |  command  | 0 |   head    |       sector      |	DOA:  read, write or format track commands
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0 | 0 | 0 | 0 | 1 | 0 | 0 |    argument   |     function      |	      diagnostic operation
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0 | 0 | 0 | 0 | 1 | 1 | 0 |            cylinder               |	      seek track (cylinder)
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0 |T00|  Disk ID  |  Type |NOK| 0 | NR| SE| WF| AE| CE| OT| BS|	DIA:  read status, Status format 1
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0 |T00|  Disk ID  |  Type |NOK| 0 | 0 | 0 | number of sectors |	                   Status format 2 (after "get sector count" command)
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0 |                        memory address			|	DOB:  specify memory address
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 0 |                        memory address			|	DIB:  read memory address register
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        | 1 | 1 | 1 | 1 |              -word count			|	DOC:  specify word count
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
        |                              ???                              |	DIC:  read internal register (undefined)
        +---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :
	   0   1   2   3   4   5   6   7   8   9  10  11  12  13  14  15

	Flag		Description

	T00		Track (cylinder) zero
	Disk ID		disk ID number
	Type		disk type
	NOK		not OK
	NR		not ready
	SE		seek error
	WF		write fault
	AE		address error
	CE		checkword error
	TO		timeout error
	BS		bad sector

	command		000	read disk
			001	reserved (read header for diskette drives)
			010	write disk
			011	format track
			100	diagnostic operation
			101	get sector count
			110	seek cylinder
			111	recalibrate


	Are bits 0 and 1 in DOA word used for higher-order head bits?
	We assume so in this rev!

	DIA	read status (without previous "get sector count" command)
	DIA	read status (with    previous "get sector count" command)

	Disk type codes (non-DG/500)

	6267/6268	00	DS, 48 TPI floppy diskette
	6270		??	  5 MB (never released by DG)
	6271		01	 15 MB
	6301		10	 38 MB
	6336		11	 70 MB
	9998		??	120 MB (secret disk)

	Disk ID codes:

			0	?
			1	?
	6267/6268	2	diskette
	6271		3	15 MB
			4	?
			5	?
			6	?

	- removed autosize option due to ambiguities in disk sizes.


2007-Jul-25
	- substantially rewritten and enhanced driver to new driver template
	- DG/500 support for 6508, 6509 drives
	- support for Strobe Data container files and user-defined geometry
	- preliminary model number table
	- diagnostic command summary added

notes:
	- auto model number setup currently done only on init/term (enable/disable);
	  maybe defer until attach, or allow override option for attach
	- option exists to test for device busy when command output

to do:
	- integrate DPJ (floppy) controller into the DEP controller code
	- check proper word count transfer
	- complete model number handling on per-unit basis
	- determine Type and ID numbers for each model
	- model determination on per-unit basis on attach(?)
	- add text description to model table
	- table-based controller and unit handling
	- double/triple check DKINIT-type information
	- integrate with DKP driver(?)
	- make device code independent
	- 'dep_iorst' handling - set only on DOA/B/C or 
	  also on DIA/B/C?
 */

#define	_NOVA_DEP_C_

#include "nova_defs.h"
#include "nova_cpu.h"


		/*--------------------------------------*/
		/*	  controller status flags	*/
		/*--------------------------------------*/

						/*  <B0 = "always 0" (future?)>	*/
#define	DEP_S_T00	DG_BIT( 1)		/*  heads on track (cyl) zero	*/
						/*  B2-4 identifies disk system,*/
						/*  (DG says always 011)	*/
						/*  B5-6 disk type + capacity	*/
						/*	000 = DS, 48TPI floppy?	*/
						/*	001 = 15 MB		*/
						/*	010 = 38 MB		*/
						/*	011 = 70 MB		*/
#define	DEP_S_NOT_OK	DG_BIT( 7)		/*  controller failed self-test	*/
						/*  upon power-up(!).		*/
						/*  <B8 = "always 0" (future?)>	*/
#define	DEP_S_NOT_RDY	DG_BIT( 9)		/*  drive not ready for commands*/
#define	DEP_S_SERROR	DG_BIT(10)		/*  seek error			*/
#define	DEP_S_WERROR	DG_BIT(11)		/*  write fault			*/
#define	DEP_S_AERROR	DG_BIT(12)		/*  address error		*/
#define	DEP_S_CERROR	DG_BIT(13)		/*  checkword error		*/
#define	DEP_S_TERROR	DG_BIT(14)		/*  timeout error		*/
#define	DEP_S_BERROR	DG_BIT(15)		/*  bad sector error		*/


#define	DEP_S_ERRORS	(DEP_S_NOT_OK | DEP_S_SERROR | DEP_S_WERROR | DEP_S_AERROR | DEP_S_CERROR | DEP_S_TERROR | DEP_S_BERROR)


		/*--------------------------------------*/
		/*	       disk functions		*/
		/*--------------------------------------*/
								
#define	DEP_F_READ	0			/*  read			*/
#define	DEP_F_RDHEADER	1			/*  read header			*/
						/*  <unused by hard drive>	*/
#define	DEP_F_WRITE	2			/*  write			*/
#define	DEP_F_FORMAT	3			/*  format track		*/
#define	DEP_F_DIAGS	4			/*  diagnostic operation	*/
#define	DEP_F_GETSECT	5			/*  get sector count		*/
#define	DEP_F_SEEK	6			/*  seek cylinder		*/
#define	DEP_F_RECAL	7			/*  recalibrate			*/



#define DEP_GET_UNIT(x)	(((x) >> 12) & 03)		/*  unit number from cmd word	*/
#define	DEP_GET_FUNC(x)	((x >> 9) & 0x0007)		/*  function from command word  */
#define	DEP_GET_CYL(x)	((x & 0777) | ((x & 0140000) >> 10)) /* cylinder from command word */
#define	DEP_GET_SURF(x)	(((x >> 5) & 00017) | ((x & 0140000) >> 5))	/* get head (surface) */
#define	DEP_GET_SECT(x)	(x & 037)			/*  B11-B15: 32 sector max	*/
#define	DEP_GET_DIAG(x)	(x & 037)			/*  B11-B15: diag operation	*/


#define	DEP_USTAT	u4				/* unit status */
#define	DEP_UFUNC	u5				/* unit function */
#define	DEP_UCYL	u6				/* unit cylinder */


#define	MAX_SURF	drvp->surf	
#define	MAX_SECT	drvp->sect
#define	MAX_CYLS	drvp->cyls


#define DEP_NUMDR       4                               /* #drives */
#define DEP_NUMWD       256                             /* words/sector */

	/* disk unit [drive] flags */

#define	UNIT_V_SWAP	(UNIT_V_UF + 0)			/* swap bytes */
#define	UNIT_V_RDZRO	(UNIT_V_UF + 1)			/* read '0's if valid disk block read but file not that large */
#define UNIT_V_DTYPE    (UNIT_V_UF + 2)                 /* disk type */
#define UNIT_M_DTYPE    017				/* drive type mask (up to 16. different types) */

#define	UNIT_SWAP	(1u           << UNIT_V_SWAP )
#define	UNIT_RDZRO	(1u           << UNIT_V_RDZRO)
#define UNIT_DTYPE	(UNIT_M_DTYPE << UNIT_V_DTYPE)

#define GET_DTYPE(x)    (((x) >> UNIT_V_DTYPE) & UNIT_M_DTYPE)

/* UNIT_BUFABLE is SimH global definition */


#define	DRIVE_FLAGS	(uptr->flags)

#define	DEP_MEMSK	077777				/* controller memory address register mask */


#define DEP_DEBUG(x)    (dep_debug & (1<<(x)))

#define	TRC_DEP_INST	DEP_DEBUG(0)
#define	TRC_DEP_FUNC	DEP_DEBUG(1)
#define	TRC_DEP_SECT	DEP_DEBUG(2)
#define	TRC_DEP_POST	DEP_DEBUG(3)

#define	TRC_DEP_FP	stderr


static	int32	dep_instr	(DEVICE * dptr, int32 pulse, int32 code, int32 AC);
static 	t_stat	dep_svc		(UNIT *uptr);
static 	t_stat	dep_reset	(DEVICE *dptr);
static 	t_stat	dep_boot	(int32 unitno, DEVICE *dptr);
static 	t_stat	dep_attach	(UNIT *uptr, CONST char *cptr);
static	t_stat	dep_detach	(UNIT * uptr) ;
static 	t_stat	dep_go		(int32 pulse);
static 	t_stat	dep_set_size	(UNIT *uptr, int32 val, CONST char *cptr, void *desc);


static	int32	dep_cmd		=   0 ;		/* command word */
static	int32	dep_ma		=   0 ;		/* memory address */
static	int32	dep_wc		=   0 ;		/* word count */

static	int32	dep_status	=   0 ;		/* status register */
static	int32	dep_getsect	=   0 ;		/* last instruction a DOC? */
static	int32	dep_swait	= 100 ;		/* seek latency */
static	int32	dep_rwait	= 100 ;		/* rotate latency */
static	int32	dep_diagmode	=   0 ;		/* diagnostic mode */
static	int32	dep_map		=   0 ;		/* DCH map 0=A 1=B */
static	int32	dep_debug	=   0 ;		/* debug/trace flags */
static	int32	dep_admask	= 077777 ;	/* memory address (DOB/DIB) mask */

static	int	dep_id		= 03 ;		/*  disk ID:		*/
						/*	2   = diskette	*/
						/*	0-1 = ?		*/
						/*	  3 = 15 MB	*/
						/*      4-7 = ?		*/
static	int	dep_type	= 01 ;		/*  disk type:		*/
						/*	00 = DS, 48TPI	*/
						/*	01 = 15 MB	*/
						/*	10 = 38 MB	*/
						/*	11 = 70 MB	*/
static	int32	dep_func	= 0 ;		/* function (note no 	*/
						/*  overlapped seek	*/
						/*  supported by this	*/
						/*  controller)		*/


		//### conforms to 'drv_tab' device table entry numbers below...

					// Desktop Generation [T-box] disks
#define	TYPE_6268	 0
#define	TYPE_6270	 1
#define TYPE_6271	 2
#define TYPE_6301	 3
#define TYPE_6336	 4

#define TYPE_6506	 5		// DG/500 [Deja Vu] disks
#define TYPE_6507	 6
#define TYPE_6508	 7
#define	TYPE_6510	 8
#define	TYPE_6540	 9
#define TYPE_DV12	10		// (given number '9999' for specifying)
#define TYPE_6509	11


#define	TYPE_DFLT	TYPE_6336
#define	SIZE_DFLT	(8 * 17 * 1023 * DEP_NUMWD)


struct deptyp
	{
	int32	model ;				/* DG model */
	int32	surf ;				/* surfaces ("heads") */
	int32	sect ;				/* sectors */
	int32	cyls ;				/* cylinders */
	int32	size ;				/* total # blocks */
	int32	id ;				/* internal disk ID */
	int32	tipe ;				/* internal disk type */
	};

static struct deptyp drv_tab[] =
	{
/*	  Model	 Surfs  Sects	Cyls	Size                     ID  Type      Description
  TYPE	  -----	 -----  -----	----	-----------------------  --  ----      -------------------- */
			    					  	   //---  Desktop Generation [T-box] disks
/* 0 */	{  6268,     2,     8,	  77,  (( 2 *  8 *   77) * 512),  2,	1  },  //   0.37 MB floppy
/* 1 */	{  6270,     2,    17,	 305,  (( 2 * 17 *  305) * 512),  3,	1  },  //   5 MB Harem/Nomad (never release by DG)
/* 2 */	{  6271,     6,    17,	 305,  (( 6 * 17 *  305) * 512),  3,	1  },  //  15 MB Harem/Nomad
/* 3 */	{  6301,     7,    17,	 634,  (( 7 * 17 *  634) * 512),  0,	2  },  //  36 MB Harem/Nomad
/* 4 */	{  6336,     8,    17,	1023,  (( 8 * 17 * 1023) * 512),  0,	3  },  //  72 MB Harem/Nomad

		    	    		  			  	   //--- DG/500 [Deja Vu] disks
/* 5 */	{  6506,     4,    17,	 614,  (( 4 * 17 *  614) * 512),  0,	0  },  //  20 MB Harem/Nomad
/* 6 */	{  6507,     5,    17,	1023,  (( 5 * 17 * 1023) * 512),  0,	0  },  //  40 MB Harem/Nomad
/* 7 */	{  6508,     8,    17,	1023,  (( 8 * 17 * 1023) * 512),  0,	0  },  //  72 MB Harem/Nomad
/* 8 */	{  6510,     2,     8,	  77,  (( 2 *  8 *   77) * 512),  2,	1  },  //   0.37 MB floppy
/* 9 */	{  6540,     7,    17,	1313,  (( 7 * 17 * 1313) * 512),  0,	0  },  //  80 MB Harem/Nomad
/*10 */	{  9999,    15,    17,	 914,  ((15 * 17 *  914) * 512),  0,	0  },  // 120 MB Harem/Nomad - secret DV12 */
/*11 */	{  6509,    15,    17,	1223,  ((15 * 17 * 1223) * 512),  0,	0  },  // 160 MB Harem/Nomad
/*EOT*/	{     0,     0,     0,	   0,  (0)                     ,  0,	0  }
	} ;


/* DEP data structures
**	  
**	dep_dev		DEP device descriptor
**	dep_ctx		DEP "context" block (device information block)
**	dep_unit	DEP unit list
**	dep_reg		DEP register list
**	dep_mod		DEP modifier list
*/


DEV_DIB_DEF( dep_ctx, DEV_DEP, DG_MSK_BIT_DEP, INT_DEP, dep_instr )


static UNIT dep_unit[] =
	{
	{ UDATA (&dep_svc, (UNIT_FIX | UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE | (TYPE_DFLT << UNIT_V_DTYPE)), SIZE_DFLT) },
	{ UDATA (&dep_svc, (UNIT_FIX | UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE | (TYPE_DFLT << UNIT_V_DTYPE)), SIZE_DFLT) },
	{ UDATA (&dep_svc, (UNIT_FIX | UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE | (TYPE_DFLT << UNIT_V_DTYPE)), SIZE_DFLT) },
	{ UDATA (&dep_svc, (UNIT_FIX | UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE | (TYPE_DFLT << UNIT_V_DTYPE)), SIZE_DFLT) }
	} ;


static REG dep_reg[] =
	{
	DEV_DG_REG_DEF( dep_ctx, INT_V_DEP )

	{ ORDATA ( STATUS , dep_status	, 16	) },
	{ ORDATA ( MA	  , dep_ma	, 16	) },
	{ ORDATA ( MAMASK , dep_admask	, 16	) },

	{ DRDATA ( TRACE  , dep_debug	, 32	) },
	{ FLDATA ( DIAG	  , dep_diagmode, 0	) },
	{ URDATA ( CAPAC  , dep_unit[0].capac, 10, T_ADDR_W, 0, DEP_NUMDR, PV_LEFT | REG_HRO) },
	{ DRDATA ( STIME  , dep_swait	, 24	), (REG_NZ | PV_LEFT) },
	{ DRDATA ( RTIME  , dep_rwait	, 24	), (REG_NZ | PV_LEFT) },
//###	{ FLDATA ( STOP_IOE, dsk_stopioe,  0 ) },

	{ NULL }
	} ;


/*
**	6270		??	  5 MB (never released by DG)
**	6271		01	 15 MB
**	6301		10	 38 MB
**	6336		11	 70 MB
**	9998		??	120 MB (secret disk)
*/

static MTAB dep_mod[] =
	{
//###	   mask	                    match			          pstring mstring valid   disp

	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6270 << UNIT_V_DTYPE) | UNIT_ATT, "6270", NULL  , NULL }, // (never released by DG)
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6271 << UNIT_V_DTYPE) | UNIT_ATT, "6271", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6301 << UNIT_V_DTYPE) | UNIT_ATT, "6301", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6336 << UNIT_V_DTYPE) | UNIT_ATT, "6336", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6506 << UNIT_V_DTYPE) | UNIT_ATT, "6506", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6507 << UNIT_V_DTYPE) | UNIT_ATT, "6507", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6508 << UNIT_V_DTYPE) | UNIT_ATT, "6508", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6540 << UNIT_V_DTYPE) | UNIT_ATT, "6540", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_DV12 << UNIT_V_DTYPE) | UNIT_ATT, "DV12", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6509 << UNIT_V_DTYPE) | UNIT_ATT, "6509", NULL  , NULL },

//### 
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6270 << UNIT_V_DTYPE)           , "6270", NULL  , NULL }, // (never released by DG)
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6271 << UNIT_V_DTYPE)           , "6271", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6301 << UNIT_V_DTYPE)           , "6301", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6336 << UNIT_V_DTYPE)           , "6336", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6506 << UNIT_V_DTYPE)           , "6506", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6507 << UNIT_V_DTYPE)           , "6507", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6508 << UNIT_V_DTYPE)           , "6508", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6540 << UNIT_V_DTYPE)           , "6540", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_DV12 << UNIT_V_DTYPE)           , "DV12", NULL  , NULL },
	{ (UNIT_DTYPE | UNIT_ATT), (TYPE_6509 << UNIT_V_DTYPE)           , "6509", NULL  , NULL },

//###	Desktop Generation 6268 0.37 MB 5 1/4" floppy
	{ (UNIT_DTYPE)           , (TYPE_6270 << UNIT_V_DTYPE)           , NULL  , "6270", &dep_set_size, NULL, NULL, "Model 6270 Desktop Harem/Nomad    5 MB" }, // (never released by DG)
	{ (UNIT_DTYPE)           , (TYPE_6271 << UNIT_V_DTYPE)           , NULL  , "6271", &dep_set_size, NULL, NULL, "Model 6271 Desktop Harem/Nomad   15 MB" },
	{ (UNIT_DTYPE)           , (TYPE_6301 << UNIT_V_DTYPE)           , NULL  , "6301", &dep_set_size, NULL, NULL, "Model 6301 Desktop Harem/Nomad   38 MB" },
	{ (UNIT_DTYPE)           , (TYPE_6336 << UNIT_V_DTYPE)           , NULL  , "6336", &dep_set_size, NULL, NULL, "Model 6336 Desktop Harem/Nomad   72 MB" },
	{ (UNIT_DTYPE)           , (TYPE_6506 << UNIT_V_DTYPE)           , NULL  , "6506", &dep_set_size, NULL, NULL, "Model 6506 DG/500  Harem/Nomad   20 MB" },
	{ (UNIT_DTYPE)           , (TYPE_6507 << UNIT_V_DTYPE)           , NULL  , "6507", &dep_set_size, NULL, NULL, "Model 6507 DG/500  Harem/Nomad   40 MB" },
	{ (UNIT_DTYPE)           , (TYPE_6508 << UNIT_V_DTYPE)           , NULL  , "6508", &dep_set_size, NULL, NULL, "Model 6508 DG/500  Harem/Nomad   70 MB" },

//###	DG/500 6510 0.37 MB 5 1/4" floppy
	{ (UNIT_DTYPE)           , (TYPE_6540 << UNIT_V_DTYPE)           , NULL  , "6540", &dep_set_size, NULL, NULL, "Model 6540 DG/500  Harem/Nomad   80 MB" },
	{ (UNIT_DTYPE)           , (TYPE_DV12 << UNIT_V_DTYPE)           , NULL  , "DV12", &dep_set_size, NULL, NULL, "Model DV12 DG/500  Harem/Nomad  120 MB" },
	{ (UNIT_DTYPE)           , (TYPE_6509 << UNIT_V_DTYPE)           , NULL  , "6509", &dep_set_size, NULL, NULL, "Model 6509 DG/500  Harem/Nomad  160 MB" },

	{ UNIT_SWAP              , UNIT_SWAP                             , "swap"  ,       "swap", NULL, NULL, NULL, ". . .  swap data bytes" },
	{ UNIT_SWAP              , 0                                     , NULL    ,     "noswap", NULL, NULL, NULL, "do not swap data bytes [DEFAULT]" },
	{ UNIT_BUFABLE           , UNIT_BUFABLE                          , "buffer",     "buffer", NULL, NULL, NULL, ". . .  buffer file in memory"   },
	{ UNIT_BUFABLE           , 0                                     , NULL    ,   "nobuffer", NULL, NULL, NULL, "do not buffer file in memory [DEFAULT]" },

	{ 0 }
	};


DEVICE dep_dev =
	{
	"DEP",			/* device name */
	dep_unit,		/* device unit table pointer */
	dep_reg,		/* device registers */
	dep_mod,		/* device modifiers */
	DEP_NUMDR,		/* number of units */
	 8,			/* address radix */
	30,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	16,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	dep_reset,		/* reset   routine */
	cpu_boot_dch,		/* boot    routine */
	dep_attach,		/* attach  routine */
	dep_detach,		/* detach  routine */
	&dep_ctx,		/* 'context' pointer */
	(DEV_DISABLE | DEV_DIS)	/* flags - device initially disabled */
	} ;



	/*--------------------------------------------------------------*/
	/*			     dep_reset				*/
	/*--------------------------------------------------------------*/

static t_stat dep_reset (DEVICE * dptr)
	{
	int32	u ;
	UNIT *	uptr ;

	dep_cmd		=  0 ;			/* command word */
	dep_ma		=  0 ;			/* memory address */
	dep_wc		=  0 ;			/* word count */
	dep_status	=  0 ;			/* status register */
	dep_getsect	=  0 ;			/* last instruction a DOC? */
	dep_diagmode	=  0 ;			/* diagnostic mode */
	dep_map		=  0 ;			/* DCH map 0=A 1=B */

	DEV_CLR_BUSY( INT_DEP ) ;		/*  clear busy    */
	DEV_CLR_DONE( INT_DEP ) ;		/*  clear done    */
	DEV_UPDATE_INTR ;        		/*  update ints    */

	for (u = 0; u < DEP_NUMDR; u++)
		{				 /* loop thru units */
		uptr = dep_dev.units + u ;
		sim_cancel (uptr) ;		/* cancel activity */
		uptr->DEP_UCYL = 0 ;
		}
	return ( SCPE_OK ) ;
	}


#define	SWAP_BYTES( d )	if (uptr->flags & UNIT_SWAP) { d = ((d & 0xFF00) >> 8) | (d & 0x00FF) << 8 ; }

	/*--------------------------------------------------------------*/
	/*			     dep_svc				*/
	/*--------------------------------------------------------------*/

static t_stat dep_svc (UNIT * uptr)
	{
	int32	dtype ;
	uint16	tbuf[DEP_NUMWD] ;				/* transfer buffer */
	int32	rval ;
	int	sk, ss, sf, sc, block, ba ;
	int32	err ;
	struct deptyp *	drvp ;
	int	u ;
	uint32	wc ;
	uint16	tw ;

	rval	= SCPE_OK ;
	u 	= uptr - dep_dev.units ;			/* get unit number */
	dtype	= GET_DTYPE(uptr->flags) ;			/* get drive type */
	drvp	= &drv_tab[ dtype ] ;

	if ( (uptr->flags & UNIT_ATT) == 0 )			/* not attached? */
		{
		dep_status = dep_status | DEP_S_NOT_RDY ;	/* error (changed during queue time?) */
		return ( SCPE_OK ) ;
		}

	switch ( dep_func )
		{
	case 0:	/* read */
	case 2:	/* write */
		sk	= ((dep_wc & 0xFF00) >> 8) ;
		sk	= ((-1 - 0x0FFF) | (dep_wc & 0xFFFF)) ;
		ss	= DEP_GET_SECT( dep_cmd ) ;
		sf	= DEP_GET_SURF( dep_cmd ) ;
		sc	= uptr->DEP_UCYL ;
		block	= (((MAX_SURF * MAX_SECT) * sc) + (MAX_SECT * sf) + ss) ;

		if ( TRC_DEP_FUNC )
			{
			fprintf( TRC_DEP_FP,
			    "  [%s:%c  %-5s:  %3d / %2d / %2d   %2d   %08d   %06o ] \r\n",
			    "DEP",
			    (char) (u + '0'),
			    ((dep_func == 0) ?
				  "read"
				: ((dep_func == 2) ?
				      "write"
				    : "<?>")
			    ),
			    (unsigned) (sc),
			    (unsigned) (sf),
			    (unsigned) (ss),
			    (unsigned) ((-sk) >> 8),
			    (unsigned) (block),
			    (unsigned) (dep_ma & 0xFFFF) /* show all 16-bits in case DCH B */
			    ) ;
			}

		if ( (uptr->flags & UNIT_ATT) == 0 )			/* not attached? */
			{
			dep_status = dep_status | DEP_S_NOT_RDY ;
			}
		else if (
			   (uptr->DEP_UCYL        >= MAX_CYLS)	/* bad cylinder */
			|| (DEP_GET_SURF(dep_cmd) >= MAX_SURF)	/* bad surface */
			|| (DEP_GET_SECT(dep_cmd) >= MAX_SECT)	/* or bad sector? */
			)
			{
			SET_BITS( dep_status, DEP_S_AERROR ) ;
			}
		else for ( ; sk < 0 ; sk += 256, ss++, block++ )
			{
			err = MAX_SURF ;
			err = MAX_SECT ;
			err = MAX_CYLS ;

			/* do for each sector to transfer... */
			if ( dep_ma & 0x8000 )
				{
				SET_BITS( dep_status, (DEP_S_NOT_OK | DEP_S_AERROR) ) ;
				}
			if ( ss >= MAX_SECT )
				{
				ss = 0 ;
				if ( (++sf) >= MAX_SURF )
					{
					sf-- ;
					SET_BITS( dep_status, DEP_S_AERROR ) ;
					}
				}
			ba  = block * 512 ;
			err = fseek (uptr->fileref, ba, SEEK_SET);         /* position drive */
			if ( dep_status & DEP_S_ERRORS )
				{
				break ;
				}
			if ( dep_func == 0 )
				{
				/* read from "disk" */
		//###		wc = fxread (tbuf, sizeof(uint16), DSK_NUMWD, uptr->fileref);
				wc = fread (tbuf, sizeof(uint16), DEP_NUMWD, uptr->fileref);
				for ( ; wc < DEP_NUMWD ; wc++ )
					tbuf[wc] = 0;
				if ( (err = ferror(uptr->fileref)) )
					{
					//### dep_stopioe?
					SET_BITS( dep_status, DEP_S_NOT_OK ) ;
					break ;
					}
				//### (test for dep_ma overflow in here?)
				for ( wc = 0 ; wc < DEP_NUMWD ; wc++ )
					{				 /* loop thru buffer */
					tw = tbuf[wc] ;
					SWAP_BYTES( tw )
					DMEM_WRITE( 0 /* no B map */, (dep_ma & DEP_MEMSK), tw ) ;
					dep_ma = (uint16) ((dep_ma + 1) & DEP_MEMSK) ;
					}
				}
			else if ( dep_func == 2 )
				{
				/* write to "disk" */
				for ( wc = 0 ; wc < DEP_NUMWD ; wc++ )
					{        /* loop into buffer */
					tw = (uint16) DMEM_READ( 0 /* no B map */, (dep_ma & DEP_MEMSK) );
					SWAP_BYTES( tw )
					tbuf[wc] = tw ;
					dep_ma = (uint16) ((dep_ma + 1) & DEP_MEMSK) ;
					}
				//### (test for dep_ma overflow in here?)
		//###		fxwrite (tbuf, sizeof(int16), DEP_NUMWD, uptr->fileref);
				fwrite (tbuf, sizeof(int16), DEP_NUMWD, uptr->fileref);
				if ( (err = ferror(uptr->fileref)) )
					{
					//### dep_stopioe?
					SET_BITS( dep_status, DEP_S_NOT_OK ) ;
					break;
					}
				}
			else
				{
				// internal error!
				//### dep_stopioe?
				SET_BITS( dep_status, DEP_S_NOT_OK ) ;
				}
			}
		break ;

	case 6:	/* seek */
	case 7:	/* recal */
		/* <clear BUSY, set DONE, then leave!> */
		break ;
		}
	DEV_CLR_BUSY( INT_DEP ) ;
	DEV_SET_DONE( INT_DEP ) ;
	DEV_UPDATE_INTR ;
	return ( SCPE_OK ) ;
	}


		/*----------------------------------------------*/
		/*		      dep_io			*/
		/*----------------------------------------------*/

	static int32 dep_io(  DEVICE * dptr )
		{
		UNIT *		uptr ;
		int32		dtype ;
		struct deptyp *	drvp ;
		int32		result ;
		S_word		statum ;
		int32		cylnum ;

		result	= SCPE_OK ;					/* assume good result */
		uptr	= dep_dev.units + DEP_GET_UNIT(dep_cmd) ;	/* point to correct disk drive unit */
		dtype	= GET_DTYPE(uptr->flags) ;
		drvp	= &drv_tab[ dtype ] ;
		statum	= (S_word) ((drvp->id << 11) | (drvp->tipe << 9)) ;
		dep_func= DEP_GET_FUNC(dep_cmd) ;

		if ( dep_func == 5 )
			{
			/* diagnostic operation */
			/* ignore these commands since AOS uses them(!) */
			DEV_CLR_BUSY( INT_DEP ) ;
			DEV_SET_DONE( INT_DEP ) ;
			DEV_UPDATE_INTR ;
			return ( result ) ;
			}
		if ( ((uptr->flags & UNIT_ATT) == 0) || sim_is_active(uptr) )
			{
			SET_BITS( statum, DEP_S_NOT_RDY ) ;
			DEV_CLR_BUSY( INT_DEP ) ;
			DEV_SET_DONE( INT_DEP ) ;
			DEV_UPDATE_INTR ;
			return ( SCPE_IOERR ) ;
			}

		switch ( dep_func )
			{
		case 1:	/* reserved (for floppies) */
		case 3:	/* format */
			DEV_CLR_BUSY( INT_DEP ) ;
			DEV_SET_DONE( INT_DEP ) ;
			DEV_UPDATE_INTR ;
			return ( SCPE_IOERR ) ;

		case 0:	/* read */
		case 2:	/* write */
			if ( DEP_GET_SURF(dep_cmd) >= MAX_SURF )		/* bad surface */
				{
				dep_status = dep_status | DEP_S_AERROR ;	/* older drives may not even do this... */
				DEV_CLR_BUSY( INT_DEP ) ;
				DEV_SET_DONE( INT_DEP ) ;
				DEV_UPDATE_INTR ;
				break ;
				}
			if ( DEP_GET_SECT(dep_cmd) >= MAX_SECT )		/* or bad sector? */
				{
				dep_status = dep_status | DEP_S_AERROR ;	/* newer disks give this error  */
				DEV_CLR_BUSY( INT_DEP ) ;
				DEV_SET_DONE( INT_DEP ) ;
				DEV_UPDATE_INTR ;
				break ;
				}
			if ( dep_rwait )
				{
				sim_activate( uptr, dep_rwait ) ;
				}
			else
				{
				dep_svc( uptr ) ;
				}
			break ;

		case 4:	/* diagnostic operation */
			/* ignore these commands since AOS uses them(!) */
			DEV_CLR_BUSY( INT_DEP ) ;
			DEV_SET_DONE( INT_DEP ) ;
			DEV_UPDATE_INTR ;
			break ;

		case 5:	/* get sector count */
			dep_getsect = 1 ;
			DEV_CLR_BUSY( INT_DEP ) ;
			DEV_SET_DONE( INT_DEP ) ;
			DEV_UPDATE_INTR ;
			break ;

		case 7:	/* recalibrate */
		case 6:	/* seek */
			cylnum = (dep_func == 7 /* recal? */)
					? 0
					: DEP_GET_CYL( dep_cmd ) ;
			if ( cylnum >= drv_tab[dtype].cyls )     /* bad cylinder? */
				{
				dep_status = dep_status | DEP_S_SERROR ;
				DEV_CLR_BUSY( INT_DEP ) ;
				DEV_SET_DONE( INT_DEP ) ;
				DEV_UPDATE_INTR ;
				/* update unit status */
				}
			else
				{
				uptr->DEP_UCYL  = cylnum ;
				dep_func	= 6 ;		/* force to 'seek' function */
				uptr->DEP_UFUNC = dep_func ;
				if (dep_swait)
					{
					sim_activate ( uptr, dep_swait ) ;
					}
				else
					{
					dep_svc( uptr ) ;
					}
				}
			}
		//### update unit status from global status?
		return ( result ) ;
		}


		/*----------------------------------------------*/

	static int32 dep_dia( DEVICE * dptr, int32 * ac )
		{
		UNIT *		uptr ;
		int32		dtype ;
		struct deptyp *	drvp ;
		S_word		statum ;
		S_word		tmp ;


		uptr	= dep_dev.units + DEP_GET_UNIT(dep_cmd) ;	/* point to correct disk drive unit */
		dtype	= GET_DTYPE (uptr->flags) ;
		drvp	= &drv_tab[ dtype ] ;
		statum	= (S_word) ((drvp->id << 11) | (drvp->tipe << 9)) ;
		if (! (uptr->flags & UNIT_ATT))			/* update unit ready flag */
			{
			SET_BITS( statum, DEP_S_NOT_RDY ) ;
			}
		else
			{
			if (uptr->DEP_UCYL == 0)
				{
				SET_BITS( statum, DEP_S_T00 ) ;
				}
			tmp = (dep_getsect)
				? (dep_status & 0037)
				: ((uptr->DEP_USTAT >> 16) & DEP_S_ERRORS) ;
			SET_BITS( statum, tmp ) ;
			}
		dep_status = statum ;
		*ac = statum ;
		return ( SCPE_OK ) ;
		}


	static int32 dep_doa( DEVICE * dptr, int32  ac )
		{
		dep_cmd     = (S_word) ac ;
		dep_getsect = (DEP_GET_FUNC(dep_cmd) == 5) ;	/* set 'get sector count' flag */
		return ( SCPE_OK ) ;
		}


	static int32 dep_ddib( DEVICE * dptr, int32 * ac )
		{
		*ac = (dep_ma & dep_admask) ;
		return ( SCPE_OK ) ;
		}


	static int32 dep_dob( DEVICE * dptr, int32  ac )
		{
		dep_ma = (ac & dep_admask) ;
		return ( SCPE_OK ) ;
		}


	static int32 dep_dic( DEVICE * dptr, int32 * ac )
		{
		*ac = (dep_wc & 0177777) ;
		return ( SCPE_OK ) ;
		}


	static int32 dep_doc( DEVICE * dptr, int32  ac )
		{
		dep_wc = (ac & 0177777) ;
		return ( SCPE_OK ) ;
		}


	static int32 dep_start( DEVICE * dptr, int32 result )
		{
		DEV_SET_BUSY( INT_DEP ) ;
		DEV_CLR_DONE( INT_DEP ) ;
		DEV_UPDATE_INTR ;
		result = dep_io(dptr) ;
		return ( result ) ;
		}


	static int32 dep_clear( DEVICE * dptr, int32 result )
		{
		dep_reset( dptr ) ;
		return ( result ) ;
		}


	static int32 dep_iopls( DEVICE * dptr, int32 result )
		{
		DEV_CLR_DONE( INT_DEP ) ;
		DEV_UPDATE_INTR ;
		return ( result ) ;
		}


	/*--------------------------------------------------------------*/
	/*			       dep_instr			*/
	/*--------------------------------------------------------------*/

static int32 dep_instr (DEVICE * dptr, int32 pulse, int32 code, int32 AC)
	{
	int		result ;

	result = SCPE_OK ;
	IO_TRACE_INST( TRC_DEP_INST, TRC_DEP_FP )
	switch ( code )
		{
	case ioNIO:  /*  <nothing to do>  */			break ;
	case ioDIA:  result = dep_dia( dptr, &AC ) ;		break ;
	case ioDOA:  result = dep_doa( dptr, AC ) ;		break ;
	case ioDIB:  result = dep_ddib( dptr, &AC ) ;		break ;
	case ioDOB:  result = dep_dob( dptr, AC ) ;		break ;
	case ioDIC:  result = dep_dic( dptr, &AC ) ;		break ;
	case ioDOC:  result = dep_doc( dptr, AC ) ;		break ;
	case ioSKP:  DEV_RETURN( SCPE_IOERR, AC ) /* (should never come here) */
		}
	IO_TRACE_RETURN_AC( TRC_DEP_INST, TRC_DEP_FP )
	switch ( pulse )
		{
	case iopN:  /* <nothing to do> */			break ;
	case iopS:  result = dep_start( dptr, result ) ;	break ;
	case iopC:  result = dep_clear( dptr, result ) ;	break ;
	case iopP:  result = dep_iopls( dptr, result ) ;	break ;
		}
	result = (result << 16) | (AC & 0177777) ;
	IO_TRACE_RESULT( TRC_DEP_INST, TRC_DEP_FP, result )
	return ( result ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    dep_attach				*/
	/*--------------------------------------------------------------*/

static t_stat dep_attach (UNIT *uptr, CONST char *cptr)
	{
//	int32 i, p;
	t_stat   r;

	uptr->capac = drv_tab[ GET_DTYPE(uptr->flags) ].size;    /* restore capac */

	CLR_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ;
	if (DRIVE_FLAGS & UNIT_BUFABLE)
		{ SET_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ; }
	r = attach_unit (uptr, cptr);                           /* attach */
	if (r != SCPE_OK)
		{ CLR_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ; }
	/*
	** 'attach_unit' sets unit's UNIT_RO status bit if file is read only
	** and unit has UNIT_ROABLE [read-only OK] attribute set
	*/
	return ( r ) ;

	}


	/*--------------------------------------------------------------*/
	/*			    dep_detach				*/
	/*--------------------------------------------------------------*/

static t_stat dep_detach (UNIT * uptr)
	{
	t_stat	r ;

	r = detach_unit( uptr ) ;
	CLR_BITS( DRIVE_FLAGS, (UNIT_MUSTBUF) ) ;	/* clear 'must buffer' flag, retain 'may buffer' flag */
	return ( r ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    dep_set_size			*/
	/*--------------------------------------------------------------*/

static t_stat dep_set_size (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
	{
	if (uptr->flags & UNIT_ATT)
		{ return ( SCPE_ALATT ) ; }	/* unit already attached */
	uptr->capac = drv_tab[GET_DTYPE(val)].size ;
	return ( SCPE_OK ) ;
	}


/************************************************************************/
/*                           end of NOVA_DEP.C                          */
/************************************************************************/
