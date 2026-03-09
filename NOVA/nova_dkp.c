/************************************************************************/
/*                                                                      */
/*                           N O V A _ D K P . C                        */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2025, Wild Hare Computer Systems, Inc.,           */
/*                          Bruce K. Ray                                */
/*                                                                      */
/* Copyright (c) 1993-2008, Robert M. Supnik                            */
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

/* nova_dkp.c: NOVA moving head disk simulator

   dkp          moving head disk

chg	internal disk type names changed as gradual transition to common code;
	all DKP disk types added back into mod table.
chg	DKP mod table changed to display disk types (similar to DZP table).
fix	clear seek/recal done when new seek command issued without clearing previous one (DOS 4 bootstrap).
fix	clear read/write done when issuing new command (DOS 4 bootstrap).
fix     get status routine clears unit ready if queued operation pending  (DOS 4 bootstrap).
chg	attach no longer mungs UNIT_MUSTBUF flags;
	no longer updates all units based on attached unit.
enh	'strict' Band-Aid(R) added for old disk drive compatibility.
chg	STRT and IOPLS can initiate operation (MP/OS "new disks" support this)
	(need to add option during module rewrite)
chg	removed UNIT_AUTO from unit table
chg	device initially disabled.
int	dkp_dib ---> dkp_ctx
int	new common 'cpu_boot_dch()' used for booting.

To Do:
	. add read-zeros option [as default] (like DZP)
	. remove autosize


!!! needs major table-driven rewrite to handle all of the various DG quirks
    and undocumented "features"
!!@
	- 4046 controller sets seek bit when unattached unit accessed, never
	  cleared or done changed; DG diag's use timeout to determine unavailable unit.
chg	- 'dkp_boot()' now returns SCPE_AFAIL if no DIB pointer (context pointer).
chg	- 'dkp_boot()' now returns cpu_boot() status rather than unconditionally SCPE_OK.
fix	- unit cylinder number was getting set to previous SEEK value
	  (this was changed in alpha release, who didn't update it here?  Hmmmm?)
chg	- struct drvtyp changed to struct dkptyp to fix MS Dev Studio problem.
chg	- new surface mask now 5 bits rather than 4 bits (was changed since alpha release)
chg	- trace control bits now behave as expected
chg	- dkp_boot() now takes device code from table.
chg	- DEV_DG_REG_DEF used for common DG register def.
chg	- DEV_DIB_DEF used for DIB def.

	- fix: only 4047/4048/4057 have 'seeking' flags
	- fix: 4231 support (added type testing in macros, needs refactoring).
	- fix: DIB now correctly returns MA value depnding upon drive type.
	- fix: STRT can also start recal and seeks on some DG disks(!)
	only boot unit 0 (SCPE_NOATT - non-existant unit is error message)
	DCH access macros
	added 6234 "Daisy" drive support (50 MB, new format, it is called a 6280 if attached to BMC)
	fix me: AMASK usage, should be controller register controlled
	fix me: use standard DG boot function, reset unit 0 cylinder to 0
	fix me: map indicator (dkp_map) use
	future: optimizations?
	seek/recal cylinder update fixed
	updated disk macros
	disk type names now listed in ascending model number order.

	DG uses MA B0 as MAP B indicator, MA overflow is possible and can 
	affect MAP (i.e. B0 not sampled at beginning of I/O operation)
	(DG compatible with most controllers)

	FIXME: trace printout harmonization



   27-Apr-12    RMS     Changed ??? string digraphs to ?, per C rules
   04-Jul-04    BKR     device name changed to DG's DKP from DEC's DP,
                        DEV_SET/CLR/INTR macro use started,
                        fixed 'P' pulse code and secret quirks,
                        added 6097 diag and size support,
                        fixed losing unit drive type during unit change,
                        tightened sector size determination calculations,
                        controller DONE flag handling fixed,
                        fixed cylinder overflow test error,
                        seek error code fixed,
                        restructured dkp_go() and dkp_svc() routines
                        (for known future fixes needed),
                        fixed DIA status calculation,
                        fixed DKP read/write loop to properly emulate DG cylinder and sector overflows,
                        added trace facility,
                        changed 'stime' calculation to force delay time if no cylinders are crossed
                        (this fixes some DG code that assumes disk seek takes some time),
                        fixed boot code to match DG hardware standard
   04-Jan-04    RMS     Changed attach routine to use sim_fsize
   28-Nov-03    CEO     Boot from DP now puts device address in SR
   24-Nov-03    CEO     Added support for disk sizing on 6099/6103
   19-Nov-03    CEO     Corrected major DMA Mapping bug
   25-Apr-03    RMS     Revised autosizing
   08-Oct-02    RMS     Added DIB
   06-Jan-02    RMS     Revised enable/disable support
   30-Nov-01    RMS     Added read only unit, extended SET/SHOW support
   24-Nov-01    RMS     Changed FLG, CAPAC to arrays
   26-Apr-01    RMS     Added device enable/disable support
   12-Dec-00    RMS     Added Eclipse support from Charles Owen
   15-Oct-00    RMS     Editorial changes
   14-Apr-99    RMS     Changed t_addr to unsigned
   15-Sep-97    RMS     Fixed bug in DIB/DOB for new disks
   15-Sep-97    RMS     Fixed bug in cylinder extraction (found by Charles Owen)
   10-Sep-97    RMS     Fixed bug in error reporting (found by Charles Owen)
   25-Nov-96    RMS     Defaulted to autosize
   29-Jun-96    RMS     Added unit disable support
*/

#define	_NOVA_DKP_C_

#include "nova_defs.h"
#include "nova_cpu.h"


#define DKP_NUMDR       4                               /* #drives */
#define DKP_NUMWD       256                             /* words/sector */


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


#define FUNC            u3                              /* function */
#define CYL             u4                              /* cylinder in unit */


/* Unit, surface, sector, count register

   Original format: 2b, 6b, 4b, 4b
   Revised format:  2b, 5b, 5b, 4b
*/

/*$$$
#define GET_SECT(x,dt)  ( (drv_tab[dt].newf) \
				? (((x) >> USSC_V_NSECTOR) & USSC_M_NSECTOR) \
					| ((dt != TYPE_6234) ? 0 : (((x) >> 8) & 040)) \
				: (((x) >> USSC_V_OSECTOR) & USSC_M_OSECTOR) )
  $$$*/
#define GET_SECT(x,dt)  ( \
			  (dt == TYPE_4231) ?   ((x) >> 4) & 0037 \
			: (dt == TYPE_6234) ? ((((x) >> 4) & 0037) | (((x) >> 8) & 0040)) \
			: (drv_tab[dt].newf) \
				? (((x) >> USSC_V_NSECTOR) & USSC_M_NSECTOR) \
				: (((x) >> USSC_V_OSECTOR) & USSC_M_OSECTOR) \
			)

#ifdef _NO_MORE_
#define DKP_UPDATE_USSC( type, count, surf, sect )                                      \
                dkp_ussc = (dkp_ussc & USSC_UNIT)                                       \
                        | ((dkp_ussc + count) & USSC_M_COUNT)                           \
                        | ((drv_tab[dtype].newf) \
				? ((surf << USSC_V_NSURFACE) | ((sect & USSC_M_NSECTOR) << USSC_V_NSECTOR) /*### | ((sect & 040) << 8) */ ) \
				: ((surf << USSC_V_OSURFACE) | (sect << USSC_V_OSECTOR))  \
                          );
#endif

#define DKP_UPDATE_USSC( type, count, surf, sect )                                      \
                dkp_ussc = (dkp_ussc & USSC_UNIT)                                       \
                        | ((dkp_ussc + count) & USSC_M_COUNT)                           \
                        | ( (dtype == TYPE_4231) ? ((surf << 9) |  ((sect & USSC_M_NSECTOR) << USSC_V_NSECTOR))  \
			  : (dtype == TYPE_6234) ? ((surf << 9) | (((sect & 0037) << 4) | ((sect & 040) << 8))) \
			  : ((drv_tab[dtype].newf) \
				? ((surf << USSC_V_NSURFACE) | ((sect  & USSC_M_NSECTOR) << USSC_V_NSECTOR)) \
				: ((surf << USSC_V_OSURFACE) |  (sect << USSC_V_OSECTOR))  \
			   ) \
                          ) ;
/*$$$
#define GET_SURF(x,dt)  ((drv_tab[dt].newf) \
                                ? (((x) >> USSC_V_NSURFACE) & USSC_M_NSURFACE) & ((dt != TYPE_6234) ? 007 : USSC_M_NSURFACE) \
                                : (((x) >> USSC_V_OSURFACE) & USSC_M_OSURFACE) )
  $$$*/
#define GET_SURF(x,dt)  ( (dt == TYPE_4231) ? (((x) >> 9) & 037) \
			 : (drv_tab[dt].newf) \
                                ? (((x) >> USSC_V_NSURFACE) & USSC_M_NSURFACE) & ((dt != TYPE_6234) ? 007 : USSC_M_NSURFACE) \
                                : (((x) >> USSC_V_OSURFACE) & USSC_M_OSURFACE) \
			)


/*$$$
#define GET_CYL(x,dt)   ((drv_tab[dt].newf) \
                                ? (((x) >> FCCY_V_NCYL) & ((dt != TYPE_6234) ? FCCY_M_NCYL : 0377)) \
                                : ((((x) >> FCCY_V_OCYL) & FCCY_M_OCYL) \
                                  | ((dt != TYPE_D44) \
                                        ? 0 \
                                        : (((x) & FCCY_OCEX) >> (FCCY_V_OCEX - FCCY_V_OCMD)))) )
  $$$*/

#define GET_CYL(x,dt)   (  (dt == TYPE_4231) ? (x) & 0777 \
			: ((drv_tab[dt].newf) \
                                ? (((x) >> FCCY_V_NCYL) & ((dt != TYPE_6234) ? FCCY_M_NCYL : 0377)) \
                                : ((((x) >> FCCY_V_OCYL) & FCCY_M_OCYL) \
                                  | ((dt != TYPE_D44) \
                                        ? 0 \
                                        : (((x) & FCCY_OCEX) >> (FCCY_V_OCEX - FCCY_V_OCMD)))) \
			  ) \
			 )


#define USSC_V_COUNT    0                               /* count */
#define USSC_M_COUNT    017
#define USSC_V_OSECTOR  4                               /* old: sector */
#define USSC_M_OSECTOR  017
#define USSC_V_OSURFACE 8                               /* old: surface */
#define USSC_M_OSURFACE 077
#define USSC_V_NSECTOR  4                               /* new: sector */
#define USSC_M_NSECTOR  037
#define USSC_V_NSURFACE 9                               /* new: surface */
#define USSC_M_NSURFACE 037
#define USSC_V_UNIT     14                              /* unit */
#define USSC_M_UNIT     03
#define USSC_UNIT       (USSC_M_UNIT << USSC_V_UNIT)
#define GET_COUNT(x)    (((x) >> USSC_V_COUNT) & USSC_M_COUNT)

#define GET_UNIT(x)     (((x) >> USSC_V_UNIT) & USSC_M_UNIT)

/* Flags, command, cylinder register

   Original format: 5b, 2b, 1b + 8b (surrounding command)
   Revised format:  5b, 2b, 9b
*/

#define FCCY_V_OCYL     0                               /* old: cylinder */
#define FCCY_M_OCYL     0377
#define FCCY_V_OCMD     8                               /* old: command */
#define FCCY_M_OCMD     3
#define FCCY_V_OCEX     10                              /* old: cyl extend */
#define FCCY_OCEX       (1 << FCCY_V_OCEX)
#define FCCY_V_NCYL     0                               /* new: cylinder */
#define FCCY_M_NCYL     0777
#define FCCY_V_NCMD     9                               /* new: command */
#define FCCY_M_NCMD     3
#define   FCCY_READ	  0
#define   FCCY_WRITE      1
#define   FCCY_SEEK       2
#define   FCCY_RECAL      3
#define FCCY_FLAGS      0174000                         /* flags */

#define GET_CMD(x,dt)   ((drv_tab[dt].newf)? \
                        (((x) >> FCCY_V_NCMD) & FCCY_M_NCMD): \
                        (((x) >> FCCY_V_OCMD) & FCCY_M_OCMD) )

#define SET_CMD(x,dt)   dkp_fccy = (dkp_fccy & ((drv_tab[dt].newf)? \
                            (FCCY_M_NCMD << FCCY_V_NCMD) : (FCCY_M_OCMD << FCCY_V_OCMD))) | \
                        ((drv_tab[dt].newf)? \
                        (((x) & FCCY_M_NCMD) << FCCY_V_NCMD): \
                        (((x) & FCCY_M_OCMD) << FCCY_V_OCMD) )


/* Status */
		/* controller */

#define STA_ERR         0000001                         /* error */
#define STA_DLT         0000002                         /* data late */
#define STA_CRC         0000004                         /* crc error */
#define STA_UNS         0000010                         /* unsafe */
#define STA_XCY         0000020                         /* cross cylinder */
#define STA_CYL         0000040                         /* nx cylinder */
#define STA_DRDY        0000100                         /* drive ready */
#define STA_SEEK3       0000200                         /* seeking unit 3 */
#define STA_SEEK2       0000400                         /* seeking unit 2 */
#define STA_SEEK1       0001000                         /* seeking unit 1 */
#define STA_SEEK0       0002000                         /* seeking unit 0 */
#define STA_SKDN3       0004000                         /* seek done unit 3 */
#define STA_SKDN2       0010000                         /* seek done unit 2 */
#define STA_SKDN1       0020000                         /* seek done unit 1 */
#define STA_SKDN0       0040000                         /* seek done unit 0 */
#define STA_DONE        0100000                         /* operation done */

#define STA_DYN         (STA_DRDY | STA_CYL)            /* set from unit */
#define STA_EFLGS       (STA_ERR | STA_DLT | STA_CRC | STA_UNS | \
                         STA_XCY | STA_CYL)             /* error flags */
#define STA_DFLGS       (STA_DONE | STA_SKDN0 | STA_SKDN1 | \
                         STA_SKDN2 | STA_SKDN3)         /* done flags */

#define GET_SA(cy,sf,sc,t) (((((cy)*drv_tab[t].surf)+(sf))* \
    drv_tab[t].sect)+(sc))

/*	 This module supports DG "DKP" disk drive
**
**
**   type         #sectors/       #surfaces/      #cylinders/     new format?
**                 surface         cylinder        drive
**
**							NEW	 B
**	Model	Capacity	HDS	SECT	CYLS	FMT	MAP
**	-----	--------	---	----	----	---	---
**
**	4047	  2.5 MB	 2	12	 203	no	no
**	4048	  6.2 MB	10	 6	 203	no	no
**	4057	 25   MB	20	12	 203	no	no
**	4231	 93   MB	19	23	 411	yes	no
**                                
**	4234	 10   MB	 4	12	 408	no	no
**	6030	  0.3 MB	 2	 8	  77	yes	no
**	6045	 10   MB	 4	12	 408	no	no
**	6070	 20   MB	 4	24	 408	no	yes
**                                
**	6097	  1.2 MB	 2	16	  77	yes	yes
**	6099	 12.5 MB	 4	32	 192	yes	yes
**	6103	 25   MB	 8	32	 192	yes	yes
**                                
**	6225	  5   MB	20	 2	 245	yes	yes
**	6227	 15   MB	20	 6	 245	yes	yes
**	6234	 50   MB	12	43	 192	yes	yes
**
**
**	4047 = Diablo 31 (Diablo 30 series)
**	4234 = Diablo 44 (Diablo 40 series)
**	4048 = Century Data 111 disc drive
**	4057 = Century Data 114 disc drive
**	6045 = DG "Phoenix"
**	6070 = DG "Gemini"
**	single-density floppy, 8"
**	"quad" floppy, 8"
**
**
**   In theory, each drive can be a different type.  The size field in
**   each unit selects the drive capacity for each drive and thus the
**   drive type.


	comments for next Table driven version
	(should be unit-specific for best compatibility)

DOA Parameters:

	RWD is assumed 0B0 (0x8000)
	Clear bits (clear seek done: # units 4 or 2 bits?  Always use 4 for devices?)
*	cyl_mask
*	cyl_msb (shift is assumed to be 2)
*	cmd_mask
*	cmd_shft
*	DM bit
*	illegal bits	option sanity check: illegal if bit(s) set

	cyl = (AC & cyl_mask) | ((cyl_msb & AC) >> 2) ;
	cmd = (AC & cmd_mask) >> cmd_shft ;
	dmd = (AC & dm_mask) ;
	ill = (AC & ill_mask) ;

	cylinder overflows into next cylinder?
	last cylinder overflows into invalid cylinder?

DOB Parameters:

	mem_msk		15 or 16 bits
	mem_ovfl	15-bit overflow into 16 bits?
	fmt		1B0 = format?
	mapb		1B0 = MAP B?

DOC Parameters:

	drive		2 or 4 units possible?
	fmt
	count		always 4 bits for this controller
	sec_mask	value mask (then >> 4)
	sec_msb		MSB
	sec_shft	MSB >> sec_sft
	fmt_mask	
	dgm_mask
	hd_mask
	hd_shft

	last sector overflows into sector 0?
	last sector overflows into next head?
	last head overflows into head 0?
	last head overflows into next head? (illegal?)


				Instruction Summary
				===================


    DOA:  specify command and cylinder
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           :	--- "old format" ---
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|RWD|     clear     | - |command|          cylinder             |	Model 4047/4048/4057
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|RWD|     clear     |MSB|command|          cylinder             |	Model 4234/6045/6030
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	    :           :           :           :           :           :	--- "new format" ---
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|RWD|     clear     |command|              cylinder             |	Model 4231
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|RWD|     clear     |command| 0 |          cylinder             |	Model 6070/6097/6099/6103
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|RWD|     clear     |command|DM |          cylinder             |	Model 6225/6227/6234/6280
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :	
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DIA:  read status
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           :	--- "old format" ---
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|RWD|   seek done   |    seeking    |RDY| SE|EOC| US| CE| DL| ER|	Model 4047/4048/4057
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|RWD|   seek done   | DP|SCE|HDE|ADE|RDY| SE|EOC| US| CE| DL| ER|	Model 4231
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|RWD|   seek done   |DKT| VS| - | US|RDY| SE|EOC|ADR| CE| DL| ER|	Model 4234/6045/6030
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	    :           :           :           :           :           :	--- "new format" ---
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|RWD|   seek done   |DKT| VL| BS| US|RDY| SE|EOC| AE| CE| DL| ER|	Model 6070
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|RWD|   seek done   |DKT| WP| BS| US|RDY| SE|EOC| AE| CE| DL| ER|	Model 6097/6099/6103
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|RWD|   seek done   |N/A| WP| BS| US|RDY| SE|EOC| AE| CE| DL| ER|	Model 6225/6227/6234/6280
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :	
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DOB:  specify memory address
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           :	--- "old format" ---
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| - |                        memory address			|	Model 4047/4048/4057
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|FMT|                        memory address			|	Model 4231
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| - |                        memory address			|	Model 4234/6045/6030
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	    :           :           :           :           :           :	--- "new format" ---
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|MAP|                        memory address			|	Model 6070/6097/6099/6103 (same as 6225..?)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|MAP|                        memory address			|	Model 6225/6227/6234/6280
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :	
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DIB:  read memory address register
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           :	--- "old format" ---
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 |                        memory address			|	Model 4047/4048/4057
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|BAD|                        memory address			|	Model 4231
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| 0 |                        memory address			|	Model 4234/6045/6030
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	    :           :           :           :           :           :	--- "new format" ---
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|MAP|                        memory address			|	Model 6070/6097/6099/6103 (same as 6225..?)
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	|MAP|                        memory address			|	Model 6225/6227/6234/6280
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :	
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


    DOC:  specify disc address and sector count
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           :	--- "old format" ---
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| drive |FMT| - |     head      |starting sector| -sector count |	Model 4047/4048/4057
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| drive |       head        |  starting sector  | -sector count |	Model 4231
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| drive |FMT| -   -   - |  head |starting sector| -sector count |	Model 4234/6045/6030
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	    :           :           :           :           :           :	--- "new format" ---
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| drive |FMT| DM|    head   |  starting sector  | -sector count |	Model 6070/6097/6099/6103/6225/6227
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| drive |SMB|      head     |  starting sector  | -sector count |	Model 6234/6280
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :	
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15

    DIC:  read disc address and sector count
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15
	    :           :           :           :           :           :	--- "old format" ---
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| drive |FMT| - |     head      | current sector| -sector count |	Model 4047/4048/4057
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| drive |       head        |   current sector  | -sector count |	Model 4231
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| drive |FMT| -   -   - |   HD  | current sector| -sector count |	Model 4234/6045/6030
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	    :           :           :           :           :           :	--- "new format" ---
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| drive |FMT| DM|currnt head|   current sector  | -sector count |	Model 6070/6099/6103/6225/6227
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	| drive |SMB| current head  |  current sector   | -sector count |	Model 6234[/6280?]
	+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+---+
	:               :               :               :               :	
	  0   1   2   3   4   5   6   7   8   9   10  11  12  13  14  15


	AE	address field mismatch error
	ADE	address error
	ADR	sector/head/cylinder address error
	BAD	bad sector
	BS	bad sector on rigid drive
	CE	checkword error
	cmd	command: 00 = read, 01 = write, 10 = seek, 11 = recal
	DKT	1 = diskette, 0 = hard drive
	DL	data late error
	DM	Diagnostic Mode
	DP	dual processor
	EOC	end of cylinder error
	ER	any error flag set: bits 7, 8, 10-15
	FMT	Format Mode
	HD	head (also called "surface")
	HDE	head error
	MAP	Map Select; 0 = DCH map A, 1 = DCH map B (if DCH map enabled)
	MSB	most-significant bit of cylinder
	RDY	selected drive is ready to accept commands
	RWD	Read/Write done (clear this flag)
	SCE	sector error
	SE	seek or recalibrate operating timeout
	SMB	Sector Most Significant bit
	US	selected drive is in unsafe condition
	WP *	drive is write protected

	
possible refactoring:

DOA
	cyl	cyl_mask
		DGM mask
		MSB mask >> 2
		xcyl = (doa | (doa & DGM) | ((doa & MSB) >> 2)) & cyl_mask

	cmd	shift
		xcmd = (doa >> shift) & 03

DOB
	DCH	dch_mask
		((dob >> 15) & 1) & dch_mask
	FMT	dob_fmt_mask
		((dob >> 15) & 1) & dob_fmt_mask

DOC	FMT
	CNT	(doc & 017) | (-1 - 017)

	SECT	sect_mask
		smb_mask
		((doc >> 4) & sect_mask) | ((doc >> 8) & (smb_mask))
	SURF	surf_shift
		surf_mask
		(doc >> surf_shift) & surf_mask
	DRIVE	(doc >> 14) & 03


remove autosize

Disks do not have write protect switch option, remove UNIT_WPRT and test?
diagnostic mode support?
format mode support?
use table to drive data

options for next rev

	controller
		64KW support
		separate file for top loader disks (or better DKP0/DKP4 handling)
		DCH write word adjust value
		trace/debug options, and/or use SimH facilities

	unit
		file offset (can support DISC Util functions)
		read zeroes
		delays
		geometry (cyls/surfs-hds/sects)
		trace/debug options, and/or use SimH facilities

	
Make extensions associated with DIB rather than UNIT for 3.7/3.8/4.0/OpenSimH compatibility.

STRT and IOPLS may initiate operation on "new" disks

write adjustment (+2 words) on old controllers

*/


/* 'TYPE_FLP' determines 'drv_tab[]' row that contains disk drive configuration */
/*  WARNING:  DISKS MUST BE DECLARED IN ASCENDING SIZE. */

#define TYPE_FLP        0
#define SECT_FLP        8
#define SURF_FLP        1
#define CYL_FLP         77
#define SIZE_FLP        (SECT_FLP * SURF_FLP * CYL_FLP * DKP_NUMWD)
#define NFMT_FLP        FALSE

#define TYPE_DSDD       1
#define TYPE_6097       TYPE_DSDD
#define SECT_DSDD       16
#define SURF_DSDD       2
#define CYL_DSDD        77
#define SIZE_DSDD       (SECT_DSDD * SURF_DSDD * CYL_DSDD * DKP_NUMWD)
#define NFMT_DSDD       TRUE

#define TYPE_4047        2
#define SECT_D31        12
#define SURF_D31        2
#define CYL_D31         203
#define SIZE_D31        (SECT_D31 * SURF_D31 * CYL_D31 * DKP_NUMWD)
#define NFMT_D31        FALSE

#define TYPE_6225       3
#define SECT_6225       20
#define SURF_6225       2
#define CYL_6225        245
#define SIZE_6225       (SECT_6225 * SURF_6225 * CYL_6225 * DKP_NUMWD)
#define NFMT_6225       TRUE

#define TYPE_4048       4
#define SECT_C111       6
#define SURF_C111       10
#define CYL_C111        203
#define SIZE_C111       (SECT_C111 * SURF_C111 * CYL_C111 * DKP_NUMWD)
#define NFMT_C111       FALSE

#define TYPE_D44        5
#define SECT_D44        12
#define SURF_D44        4
#define CYL_D44         408
#define SIZE_D44        (SECT_D44 * SURF_D44 * CYL_D44 * DKP_NUMWD)
#define NFMT_D44        FALSE

#define TYPE_6099       6
#define SECT_6099       32
#define SURF_6099       4
#define CYL_6099        192
#define SIZE_6099       (SECT_6099 * SURF_6099 * CYL_6099 * DKP_NUMWD)
#define NFMT_6099       TRUE    

#define TYPE_6227       7
#define SECT_6227       20
#define SURF_6227       6
#define CYL_6227        245
#define SIZE_6227       (SECT_6227 * SURF_6227 * CYL_6227 * DKP_NUMWD)
#define NFMT_6227       TRUE

#define TYPE_6070       8
#define SECT_6070       24
#define SURF_6070       4
#define CYL_6070        408
#define SIZE_6070       (SECT_6070 * SURF_6070 * CYL_6070 * DKP_NUMWD)
#define NFMT_6070       TRUE

#define TYPE_4057       9
#define SECT_C114       12
#define SURF_C114       20
#define CYL_C114        203
#define SIZE_C114       (SECT_C114 * SURF_C114 * CYL_C114 * DKP_NUMWD)
#define NFMT_C114       FALSE

#define TYPE_6103       10
#define SECT_6103       32
#define SURF_6103       8
#define CYL_6103        192
#define SIZE_6103       (SECT_6103 * SURF_6103 * CYL_6103 * DKP_NUMWD)
#define NFMT_6103       TRUE

#define TYPE_6234       11
#define SECT_6234        43
#define SURF_6234        12
#define CYL_6234        192
#define SIZE_6234       (SECT_6234 * SURF_6234 * CYL_6234 * DKP_NUMWD)
#define NFMT_6234       TRUE

#define TYPE_4231       12
#define SECT_4231       23
#define SURF_4231       19
#define CYL_4231        411
#define SIZE_4231       (SECT_4231 * SURF_4231 * CYL_4231 * DKP_NUMWD)
#define NFMT_4231       TRUE

#ifdef	_FROM_NOVA_JS_

/*
	6030 and 6098 (Skywalker) floppy bit: 1B5

	6097		001
	6099		002
	6103		003
	6225		024
	6227		026
	6234		023
						Controller/Disk Characteristics
						-------------------------------
											DOA	DOC	 wrt	any_
Model	Description		Capacity	CYL	SFC	SEC	fpy_B5	map_B0	dm_AB7	dm_CB3	adjs	IO
-----	-------------------	-------		---	---     ---	------	------	------	-----	 ---	---
4047	Diablo 31		 2.5  MB	203	  2	 12	0	0	0	0	  2	 0
4048	Century Data 111	 6    MB	203	 10	  6	0	0	0	0	  2	 0
4057	Century Data 114	25    MB	203	 20	 12	0	0	0	0	  2	 0
4231	CDC "Winchester"	90    MB	411	 19	 23	0	0	0	0	  2	 0
4234	Diablo 44 (top loader)	5+5   MB	408	  4	 12	0	0	0	0	  2	 0
6030	DG 8" diskette		0.3   MB	 77	  1	  8	1	0	0	0	  ?	 ?
6045	DG Phoenix (top loader)	5+5   MB	408	  4	 12	0	0	0	0	  ?	 ?
6070	DG Gemini  (top loader)	10+10 MB	408	  4	 24	0	1	0	0	  ?	 ?
6097	DG Skywalker quad flpy	 1.2  MB	 77	  2	 16	1	1	0	1	  0	 1
6099	DG Echo Winchester 	 12.5 MB	192	  2	 32	0	1	1	1	  0	 1
6103	DG Echo II Winchester	 25   MB	192	  4	 32	0	1	1	1	  0	 1
6225	Cactus			  5   MB	245	  2	 20	0	1	1	0	  0	 1
6227	Cactus II		 15   MB	245	  6	 20	0	1	1	0	  0	 1
6234	Daisy			 50   MB	192	  6	 43	0	1	1	0	  0	 1

 8) Diagnostic Mode (DM) size bits (DOC, DOA instructions)
   (6097/6099/6103  DOC  B3 sets DM)
   (6225/6227/6234  DOA  B7 sets DM):

		11  12    13  14  15
		--  --    --  --  --
		 -   -     -   0   0	 ?
		 0   0     0   0   1?	 1.2 MB (6097) (quad) floppy Skywalker
		 0   0     0   1   0	12.5 MB (6099) Echo I
		 0   0     0   1   1	25.0 MB (6103) Echo II
			  
		 ?             0   0	 ?
		 1   0	   1   0   0	 5.0 MB (6225)
		 1   0	   1   1   0	15.0 MB (6227)
		 1   0     0   x   1	50.0 MB (6234)
*/
	/*	disk definition table		*/

var 	dkp_definitions =
	{
// index:                                   0     1    2    3    4        5        6      7    8      9    10   11   12   13    14   15    16      17   18
//
//                                                                     addr      map   seek  cmd    cyl   cyl  sfc  sfc  sec   sec size   doa     doc  cvt
// Description		   Capacity     model  cyls  sfc  sec  dkt     mask      bit   mask shft    MSB  mask shft mask  MSB  mask  num    dm      dm seek
// -------------------	   --------     -----  ----  ---  ---  ---  -------  -------  -----  ---  -----  ----  ---  ---  ---  ----  ---  ----  ------, ---
/* Diablo 31                2.5  MB */ { 4047,  203,   2,  12,   0, 0077777, 0000000, 02000,   8, 0x000, 0377,   8, 017, 000, 0017,   0, 0000, 000000,   0  },
/* Century Data 111         6    MB */ { 4048,  203,  10,   6,   0, 0077777, 0000000, 02000,   8, 0x000, 0377,   8, 017, 000, 0017,   0, 0000, 000000,   0  },
/* Century Data 114        25    MB */ { 4057,  203,  20,  12,   0, 0077777, 0000000, 02000,   8, 0x000, 0377,   8, 037, 000, 0017,   0, 0000, 000000,   0  },
/* CDC Winchester          90    MB */ { 4231,  411,  19,  23,   0, 0077777, 0000000, 00000,   9, 0x000, 0777,   9, 037, 000, 0037,   0, 0000, 000000,   0  },
/* Diablo 44 (top loader)  5+5   MB */ { 4234,  408,   4,  12,   0, 0077777, 0000000, 00000,   8, 0x400, 0377,   8, 003, 000, 0017,   0, 0000, 000000,   0  },
/* DG 8'' diskette         0.3   MB */ { 6030,   77,   1,   8,   1, 0077777, 0000000, 00000,   8, 0x400, 0377,   8, 003, 000, 0017,   0, 0000, 000000,   0  },
/* DG Phoenix (top loader) 5+5   MB */ { 6045,  408,   4,  12,   0, 0077777, 0100000, 00000,   8, 0x400, 0377,   8, 003, 000, 0017,   0, 0000, 000000,   0  },
/* DG Gemini  (top loader) 10+10 MB */ { 6070,  408,   4,  12,   0, 0177777, 0100000, 00000,   9, 0x000, 0777,   9, 003, 000, 0037,   0, 0000, 010000,   0  },
/* DG Skywalker quad flpy   1.2  MB */ { 6097,   77,   2,  16,   1, 0177777, 0100000, 00000,   9, 0x000, 0377,   9, 007, 000, 0037, 001, 0000, 010000,   1  },
/* DG Echo Winchester       12.5 MB */ { 6099,  192,   4,  32,   0, 0177777, 0100000, 00000,   9, 0x000, 0377,   9, 007, 000, 0037, 002, 0000, 010000,   1  },
/* DG Echo II Winchester    25   MB */ { 6103,  192,   8,  32,   0, 0177777, 0100000, 00000,   9, 0x000, 0377,   9, 007, 000, 0037, 003, 0000, 010000,   1  },
/* Cactus                    5   MB */ { 6225,  245,   2,  20,   0, 0177777, 0100000, 00000,   9, 0x000, 0377,   9, 007, 000, 0037, 024, 0400, 000000,   1  },
/* Cactus II                15   MB */ { 6227,  245,   6,  20,   0, 0177777, 0100000, 00000,   9, 0x000, 0377,   9, 007, 000, 0037, 026, 0400, 000000,   1  },
/* Daisy                    50   MB */ { 6234,  192,  12,  43,   0, 0177777, 0100000, 00000,   9, 0x000, 0377,   9, 017, 040, 0037, 021, 0400, 000000,   1  },
																	      
                                       { 4048,  203,  10,   6,   0, 0077777, 0000000, 02000,   8, 0x000, 0377,   8, 017, 000, 0017,   0, 0000, 000000,   0  } // DEFAULT(?)
	} ;


add: mem address write adjustment (old controller +2 words)?
add: STRT or IOPLS initiate operation (old = no, new = yes)?

#endif	// _FROM_NOVA_JS_


struct dkptyp
	{
	int32		sect ;				/* sectors */
	int32		surf ;				/* surfaces */
	int32		cyl ;				/* cylinders */
	int32		size ;				/* #blocks */
	int32		newf ;				/* new format flag */
	int32		fpy_bit ;			/* is this a floppy? (B5 set?) */
	int32		dm_doaB7 ;			/* diag mode set with DOA B7 */ /* 6225/6227/6234(?)/6280 */
	int32		dm_docB3 ;			/* diag mode set with DOC B3 */ /* 6070/6097/6099/6103 */
	int32		dm_bits ;
	};

struct dkptyp drv_tab[] =
	{
	{ SECT_FLP , SURF_FLP , CYL_FLP , SIZE_FLP , NFMT_FLP  , 02000, 0, 0, 000 },	/* 6030 */
	{ SECT_DSDD, SURF_DSDD, CYL_DSDD, SIZE_DSDD, NFMT_DSDD , 02000, 0, 0, 001 },	/* 6097 */
	{ SECT_D31 , SURF_D31 , CYL_D31 , SIZE_D31 , NFMT_D31  ,     0, 0, 0, 000 },	/* 4047 */
	{ SECT_6225, SURF_6225, CYL_6225, SIZE_6225, NFMT_6225 ,     0, 0, 0, 024 },	/* 6225 */
	{ SECT_C111, SURF_C111, CYL_C111, SIZE_C111, NFMT_C111 ,     0, 0, 0, 000 },	/* 4048 */
	{ SECT_D44 , SURF_D44 , CYL_D44 , SIZE_D44 , NFMT_D44  ,     0, 0, 0, 000 },	/* 4234 */
	{ SECT_6099, SURF_6099, CYL_6099, SIZE_6099, NFMT_6099 ,     0, 0, 0, 002 },	/* 6099 */
	{ SECT_6227, SURF_6227, CYL_6227, SIZE_6227, NFMT_6227 ,     0, 0, 0, 026 },	/* 6227 */
	{ SECT_6070, SURF_6070, CYL_6070, SIZE_6070, NFMT_6070 ,     0, 0, 0, 000 },	/* 6070 */
	{ SECT_C114, SURF_C114, CYL_C114, SIZE_C114, NFMT_C114 ,     0, 0, 0, 000 },	/* 4057 */
	{ SECT_6103, SURF_6103, CYL_6103, SIZE_6103, NFMT_6103 ,     0, 0, 0, 003 },	/* 6103 */
	{ SECT_6234, SURF_6234, CYL_6234, SIZE_6234, NFMT_6234 ,     0, 0, 0, 023 },	/* 6234 */
	{ SECT_4231, SURF_4231, CYL_4231, SIZE_4231, NFMT_4231 ,     0, 0, 0, 000 },	/* 4231 */
	{ 0 }
	} ;

/*
 */


#define DKP_TRACE(x)    (dkp_trace & (1<<(x)))
#define DKP_TRACE_FP    stderr

	/*  current trace bit use (bit 0 = LSB) */

#define	TRC_DKP_INST	DKP_TRACE(0)			/* I/O instructions	*/
#define	TRC_DKP_FUNC	DKP_TRACE(1)			/* pre-seek/read/write event setup */
#define	TRC_DKP_SEEK	DKP_TRACE(2)			/* seek events */
#define	TRC_DKP_SECT	DKP_TRACE(3)			/* read/write events */
#define	TRC_DKP_POST	DKP_TRACE(4)			/* post read/write events */


int32	dkp_ma		=   0 ;				/* memory address */
int32	dkp_map		=   0 ;				/* DCH map 0=A 3=B */
int32	dkp_ussc	=   0 ;				/* unit/sf/sc/cnt */
int32	dkp_fccy	=   0 ;				/* flags/cylinder */
int32	dkp_sta		=   0 ;				/* status register */
int32	dkp_swait	= 100 ;				/* seek latency */
int32	dkp_rwait	= 100 ;				/* rotate latency */
int32	dkp_diagmode	=   0 ;				/* diagnostic mode */
int32	dkp_diagcmd	=   0 ;				/* diagnostic command (0-037) */
int32	dkp_trace	=   0 ;				/* I/O trace options */

int32	dkp_strict	=   0 ;				/*    0 = STRT or IOPLS can start reads/writes/seeks/recals
							** <> 0 = only STRT can start reads/writes,
							**        only IOPLS can start seeks/recals
							*/


int32	dkp_instr	(DEVICE * devp, int32 pulse, int32 code, int32 AC);
t_stat	dkp_svc		(UNIT *uptr);
t_stat	dkp_reset	(DEVICE *dptr);
t_stat	dkp_boot	(int32 unitno, DEVICE *dptr);
t_stat	dkp_attach	(UNIT *uptr, CONST char *cptr);
t_stat	dkp_detach	(UNIT *uptr);
t_stat	dkp_go		(int32 pulse);
t_stat	dkp_set_size	(UNIT *uptr, int32 val, CONST char *cptr, void *desc);



/* DKP data structures
**
**	dkp_dev		device descriptor
**     [dev_ctx]	macro/implicitly-defined device "context" block (old SimH device information block)
**	dkp_unit	unit descriptor
**	dkp_reg		register list
**	dkp_deb		debug command table
**	dkp_mod_tab	modifier list
*/

static NEW_DEV_DIB_DEF( DKP, dkp_instr )


static UNIT dkp_unit[] =
	{
	{ UDATA (&dkp_svc, ( /* UNIT_FIX | */ UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE | (TYPE_4047 << UNIT_V_DTYPE)), SIZE_D31) },
	{ UDATA (&dkp_svc, ( /* UNIT_FIX | */ UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE | (TYPE_4047 << UNIT_V_DTYPE)), SIZE_D31) },
	{ UDATA (&dkp_svc, ( /* UNIT_FIX | */ UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE | (TYPE_4047 << UNIT_V_DTYPE)), SIZE_D31) },
	{ UDATA (&dkp_svc, ( /* UNIT_FIX | */ UNIT_ATTABLE | UNIT_DISABLE | UNIT_ROABLE | (TYPE_4047 << UNIT_V_DTYPE)), SIZE_D31) }
	};


static REG dkp_reg[] =
	{
	NEW_DEV_DG_REG_DEF( DKP )

	{ ORDATA ( FCCY    , dkp_fccy    , 16) },
	{ ORDATA ( USSC    , dkp_ussc    , 16) },
	{ ORDATA ( STATU   , dkp_sta     , 16) },
	{ ORDATA ( MA      , dkp_ma      , 16) },
	{ FLDATA ( DIAGMODE, dkp_diagmode, 0 ) },
	{ FLDATA ( DIAGCMD , dkp_diagcmd , 0 ) },
	{ FLDATA ( DIAG    , dkp_diagmode, 0 ) },
	{ DRDATA ( TRACE   , dkp_trace   , 32) },
	{ ORDATA ( MAP     , dkp_map     , 2 ) },
	{ DRDATA ( STIME   , dkp_swait   , 24), (REG_NZ | PV_LEFT) },
	{ DRDATA ( RTIME   , dkp_rwait   , 24), (REG_NZ | PV_LEFT) },

	{ DRDATA ( STRICT  , dkp_strict  , 32),           PV_LEFT  },

	{ NULL }
	};


/*
MTAB supports two different structure interpretations: regular and extended.  A regular MTAB entry modifies flags in the UNIT flags word; the descriptor entry is not used.  The fields are the following:

mask	it mask for testing the unit.flags field
match	value to be stored (SET) or compared (SHOW)
pstring	pointer to character string printed on a match (SHOW), or NULL
mstring	pointer to character string to be matched (SET), or NULL
valid	address of validation routine (SET), or NULL
disp	address of display routine (SHOW), or NULL

For SET, a regular MTAB entry is interpreted as follows:

    1. Test to see if the mstring entry exists.
    2. Test to see if the SET parameter matches the mstring.
    3. Call the validation routine, if any.
	(if no errors, then...)
    4. Apply the mask value to the UNIT flags word and then logically 'or' in the match value. 

For SHOW, a regular MTAB entry is interpreted as follows:

    1. Test to see if the mstring entry exists.
    2. Test to see if the UNIT flags word, masked with the mask value, equals the match value.
    3. If a display routine exists, call it, otherwise
    4. Print the pstring.

*/

static MTAB dkp_mod[] =
	{
/*                                                      Print    Match    Set                            */
/*	   Mask Value               Match Value         String   String   Validation    Dsply  Desc */
/*	   ---------------------    ----------------   -------- --------  ------------  ----  ---- */
	{ (UNIT_DTYPE), ((TYPE_4047 << UNIT_V_DTYPE)), "4047" , "4047" , &dkp_set_size, NULL, NULL, "Diablo 31             2.5 MB" },
	{ (UNIT_DTYPE), ((TYPE_4057 << UNIT_V_DTYPE)), "4057" , "4057" , &dkp_set_size, NULL, NULL, "Century Data 111        6 MB" },
	{ (UNIT_DTYPE), ((TYPE_4048 << UNIT_V_DTYPE)), "4048" , "4048" , &dkp_set_size, NULL, NULL, "Century Data 114       25 MB" },
	{ (UNIT_DTYPE), ((TYPE_4231 << UNIT_V_DTYPE)), "4231" , "4231" , &dkp_set_size, NULL, NULL, "CDC Winchester         92 MB" },
	{ (UNIT_DTYPE), ((TYPE_D44  << UNIT_V_DTYPE)), "4234" , "4234" , &dkp_set_size, NULL, NULL, "Diablo 44             5+5 MB" },
	{ (UNIT_DTYPE), ((TYPE_FLP  << UNIT_V_DTYPE)), "6030" , "6030" , &dkp_set_size, NULL, NULL, "DG floppy             0.3 MB" },
	{ (UNIT_DTYPE), ((TYPE_D44  << UNIT_V_DTYPE)), "6045" , "6045" , &dkp_set_size, NULL, NULL, "DG Phoenix            5+5 MB" },
	{ (UNIT_DTYPE), ((TYPE_6070 << UNIT_V_DTYPE)), "6070" , "6070" , &dkp_set_size, NULL, NULL, "DG Gemini           10+10 MB" },
	{ (UNIT_DTYPE), ((TYPE_DSDD << UNIT_V_DTYPE)), "6097" , "6097" , &dkp_set_size, NULL, NULL, "DG Skywalker floppy   1.2 MB" },
	{ (UNIT_DTYPE), ((TYPE_6103 << UNIT_V_DTYPE)), "6103" , "6103" , &dkp_set_size, NULL, NULL, "DG Echo II             25 MB" },
	{ (UNIT_DTYPE), ((TYPE_6225 << UNIT_V_DTYPE)), "6225" , "6225" , &dkp_set_size, NULL, NULL, "DG Cactus I             5 MB" },
	{ (UNIT_DTYPE), ((TYPE_6227 << UNIT_V_DTYPE)), "6227" , "6227" , &dkp_set_size, NULL, NULL, "DG Cactus II           15 MB" },
	{ (UNIT_DTYPE), ((TYPE_6234 << UNIT_V_DTYPE)), "6234" , "6234" , &dkp_set_size, NULL, NULL, "DG Daisy               50 MB" },

	{ UNIT_SWAP              , UNIT_SWAP        , "swap"  ,        "swap", NULL, NULL, NULL, ". . .  swap data bytes"                 },
	{ UNIT_SWAP              , 0                , NULL    ,      "noswap", NULL, NULL, NULL, "do not swap data bytes [DEFAULT]"       },
	{ UNIT_RDZRO             , UNIT_RDZRO       , "rdzro" ,   "readzeros", NULL, NULL, NULL, ". . .  read zeros"                      },
	{ UNIT_RDZRO             , 0                , NULL    , "noreadzeros", NULL, NULL, NULL, "do not read zeros [DEFAULT]"            },
	{ (UNIT_BUFABLE | UNIT_ATT), (UNIT_BUFABLE) , "buffer",      "buffer", NULL, NULL, NULL, ". . .  buffer file in memory"           },
	{ (UNIT_BUFABLE | UNIT_ATT), 0              , NULL    ,    "nobuffer", NULL, NULL, NULL, "do not buffer file in memory [DEFAULT]" },

	{ 0 }
	} ;


DEVICE dkp_dev =
	{
	"DKP",			/* device name */
	dkp_unit,		/* device unit table pointer */
	dkp_reg,		/* device registers */
	dkp_mod,		/* device modifiers */
	DKP_NUMDR,		/* number of units */
	 8,			/* address radix */
	30,			/* address width */
	 1,			/* address increment */
	 8,			/* data radix */
	16,			/* data width */
	NULL,			/* exam    routine */
	NULL,			/* deposit routine */
	dkp_reset,		/* reset   routine */
	cpu_boot_dch,		/* boot    routine */
	dkp_attach,		/* attach  routine */
	dkp_detach,		/* detach  routine */
	&dev_ctx,		/* 'context' pointer */
	(DEV_DISABLE | DEV_DIS)	/* flags - device initially disabled */
	} ;



	/*--------------------------------------------------------------*/
	/*			      dkp_reset				*/
	/*--------------------------------------------------------------*/

t_stat dkp_reset (DEVICE *dptr)
	{
	int32	u ;
	UNIT *	uptr ;

	DEV_CLR_BUSY( INT_DKP ) ;				/*  clear busy	*/
	DEV_CLR_DONE( INT_DKP ) ;				/*  clear done	*/
	DEV_UPDATE_INTR ;					/*  update ints	*/
	dkp_fccy     = dkp_ussc = dkp_ma = dkp_sta = 0;		/* clear registers */
	dkp_diagmode = 0 ;					/* clear diagnostic mode */
	dkp_diagcmd  = 0 ;					/* ...and its command */
	dkp_map      = 0 ;					/* unmapped transfers */
	for (u = 0; u < DKP_NUMDR; u++)				/* loop thru units */
		{
		uptr = dkp_dev.units + u ;
		sim_cancel (uptr) ;				/* cancel activity */
		uptr->CYL = uptr->FUNC = 0 ;
		}
	if ( TRC_DKP_FUNC )
		{ fprintf( DKP_TRACE_FP, "  [ DKP IORST ] \r\n" ) ; }
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			     dkp_instr				*/
	/*--------------------------------------------------------------*/

int32 dkp_instr (DEVICE * devp, int32 pulse, int32 code, int32 AC)
	{
	UNIT *	uptr;
	int32	u, rval, dtype;
	
	rval  = 0;
	u     = GET_UNIT(dkp_ussc) ;
	uptr  = dkp_dev.units + u ;			/* select unit */
	dtype = GET_DTYPE (uptr->flags) ;		/* get drive type */
	
	IO_TRACE_INST( TRC_DKP_INST, stderr )
	
	switch (code) {					/* decode IR<5:7> */

	case ioDIA:					/* DIA */
		dkp_sta = dkp_sta & (~STA_DRDY) ;	/* keep error flags  */
		if (uptr->flags & UNIT_ATT)		 /* update ready */
			dkp_sta = dkp_sta | STA_DRDY;
	//###	if (uptr->CYL >= drv_tab[dtype].cyl)	NO!!!
	//###		dkp_sta = dkp_sta | STA_CYL;	/* bad cylinder? */
	//###	if (dkp_sta & STA_EFLGS)
	//###		dkp_sta = dkp_sta | STA_ERR;

	/*
	if RDY bit set
		if unit selected is seeking
			clear RDY bit
		DOS 4 boot code timing issue
	*/
		if (dkp_sta & STA_DRDY)
		    if (sim_is_active(uptr))
			{ dkp_sta &= ~STA_DRDY ; }

		rval = dkp_sta;
		break;

	case ioDOA:					/* DOA */
		if (	   dkp_diagmode
				||
			((AC & 000400) && ((dtype == TYPE_6225) || (dtype == TYPE_6227) || (dtype == TYPE_6234)))
		   )
			{
			dkp_diagmode = 1 ;			/* insure in diagnostic mode */
			dkp_diagcmd  = AC & 0037 ;		/* set diagnostic command (wait for STRT) */
			}
		else
			{
			if (AC & 0100000)			/* clear rw done? */
				{
				dkp_sta = dkp_sta & ~(STA_CYL|STA_XCY|STA_UNS|STA_CRC);
				}
			if ((dev_busy & INT_DKP) == 0)		/* if device not busy (read/write) */
				{
				dkp_fccy = AC;			/* save cmd, cyl */
				dkp_sta = dkp_sta & ~(AC & FCCY_FLAGS);
				}
			DEV_CLR_DONE( INT_DKP ) ;		/* assume done flags 0 */
			if ( dkp_sta & STA_DFLGS )		/* done flags = 0? */
				{
				DEV_SET_DONE( INT_DKP ) ;	/* nope - set done  */
				}
			DEV_UPDATE_INTR ;			/* update intr  */
			}
		break;

	case ioDIB:					/* DIB */
	//###	rval = dkp_ma & 077777 ;		/* return buf addr */
		rval = dkp_ma & (drv_tab[dtype].newf? DMASK: AMASK) ; /* may be 15 or 16 bits */
		/* with B0 clear (no DCH B map support) */
		break;

	case ioDOB:					/* DOB */
		if ((dev_busy & INT_DKP) == 0) {
			dkp_ma = AC & (drv_tab[dtype].newf? DMASK: AMASK);
			dkp_map = (AC >> 15) & 1 ;	// map bit == B0
			if ( dkp_map )
				{
				dkp_map = dkp_map ;	//### for debug breakpoint
				}
			}
		break;

	case ioDIC:					/* DIC */
		rval = dkp_ussc ;			/* return unit, sect */
		break ;					/* (or diagnostic info) */

	case ioDOC:					/* DOC */
		if ((dev_busy & INT_DKP) == 0)		/* if device is not busy */
			dkp_ussc = AC ;			/* save unit, sect */
		if ( (   (dtype == TYPE_6099)
		      || (dtype == TYPE_6097)		/* (BKR: don't forget 6097) */
		      || (dtype == TYPE_6103)		/* for 6099 and 6103 */
		     )        &&			/* if data<3> set, */
		       (AC & 010000)
		   )
			{
			dkp_diagmode = 1;		/* set diagnostic mode */
			}
		else
			{
			u     = GET_UNIT(dkp_ussc);	/* update current unit */
			uptr  = dkp_dev.units + u ;	/* select unit */
			dtype = GET_DTYPE (uptr->flags);/* get drive type */
			IO_TRACE_RETURN_AC( TRC_DKP_INST, stderr )
			}
		}					/* end switch code */

	switch (pulse) {				/* decode IR<8:9> */

	case iopS:					/* start */
		DEV_SET_BUSY( INT_DKP ) ;		/* set busy    */
		DEV_CLR_DONE( INT_DKP ) ;		/* clear done  */
		DEV_UPDATE_INTR ;			/* update ints */
		if (dkp_diagmode)			/* in diagnostic mode? */
			{
			dkp_diagmode = 0;		/* clear diagnostic mode */
			/* (Echo may stay in DM state until explicitly cleared */
			/*  so this may have to change for Echo models)  */
			if ( (dkp_diagcmd & 00037) != 00012 /* get configuration */ )
				{
				/* this may be Echo resetting DM */
				dkp_ussc = dkp_ussc ;	/* (for debug breakpoint) */
				}
			// drv_table[dtype] 
			else if (dtype == TYPE_6097)		/* quad floppy) */
				dkp_ussc = (dkp_ussc & ~000027) | 001 ;
			else if (dtype == TYPE_6099)		/* return size bits */
				dkp_ussc = (dkp_ussc & ~000027) | 002 ;
			else if (dtype == TYPE_6103)		/* for certain types */
				dkp_ussc = (dkp_ussc & ~000027) | 003 ;
			else if (dtype == TYPE_6225)		/* of drives (undocumented) */
				dkp_ussc = (dkp_ussc & ~000027) | 024 ;
			else if (dtype == TYPE_6227)
				dkp_ussc = (dkp_ussc & ~000027) | 026 ;
			else if (dtype == TYPE_6234)
				dkp_ussc = (dkp_ussc & ~000027) | 023 ;
			else
				dtype = dtype ;		/* (for debugging) */
			/*
			**	6070		  0 ?
			**
			**	6097		001
			**	6099		002
			**	6103		003
			**	6225		024
			**	6227		026
			**	6234		023
			*/
			/* update RWD, BUSY and DONE below */
			} 
		else
			{				/* normal mode ... */
			if (dkp_go(pulse))
				{ break ; }		/* no error - do not set done and status  */
			}
		DEV_CLR_BUSY( INT_DKP ) ;		/*  clear busy  */
		DEV_SET_DONE( INT_DKP ) ;		/*  set done    */
		DEV_UPDATE_INTR ;			/*  update ints */
		dkp_sta = dkp_sta | STA_DONE;		/*  set controller done  */
		break;

	case iopC:					/* clear */
		dkp_diagmode = 0 ;			/* clear any diagnostic mode */
		dkp_diagcmd  = 0 ;			/* (and diagnostic command) */
		DEV_CLR_BUSY( INT_DKP ) ;		/* clear busy  */
		DEV_CLR_DONE( INT_DKP ) ;		/* set done    */
		DEV_UPDATE_INTR ;			/* update ints */
		dkp_sta = dkp_sta & ~(STA_DFLGS + STA_EFLGS);   /*  clear controller flags  */
		if (dkp_unit[u].FUNC != FCCY_SEEK)
			{ sim_cancel (&dkp_unit[u]) ; }	/*  cancel any r/w op  */
		break;

	case iopP:					/* pulse */
		if (dkp_diagmode)
			{
			dkp_diagmode = 0 ;		/* clear DG diagnostic mode */
			dkp_diagcmd  = 0 ;		/* (and possible command) */
			}
		else
			{
			DEV_CLR_DONE( INT_DKP ) ;	/*  clear done  */
			DEV_UPDATE_INTR ;
		
			/*  DG "undocumented feature": 'P' pulse can not start a read/write operation!
			*  Diagnostic routines will use this crock to do 'crazy things' to size a disk
			*  and many assume that a recal is done, others assume that they can stop the
			*  read operation before any damage is done.  Must also [re]calculate unit, function
			*  and type because DOx instruction may have updated the controller info after
			*  start of this procedure and before our 'P' handler.   BKR
			*/

			if (dkp_go(pulse))
				{ break ; }		/* no error - do not set done and status  */
			}
		DEV_SET_DONE( INT_DKP ) ;		/* set done */
		DEV_UPDATE_INTR ;			/* update ints */
		dkp_sta = dkp_sta | (STA_SKDN0 >> u);	/* set controller seek done */
		break;
		}	/* end case pulse */

	IO_TRACE_RESULT( TRC_DKP_INST, stderr, rval )
	return ( rval ) ;
	}


	static char * function_name( int func )
		{
		return	(
			  (func == FCCY_READ)	? "read"
			: (func == FCCY_WRITE)	? "write"
			: (func == FCCY_SEEK)	? "seek"
			: (func == FCCY_RECAL)	? "recal"
			: "<unknown>?>"	
			) ;
		}


/* New command, start vs pulse handled externally
** Returns true if command ok, false if error
*/
	/*--------------------------------------------------------------*/
	/*			       dkp_go				*/
	/*--------------------------------------------------------------*/

t_stat dkp_go ( int32 pulse )
	{
	UNIT *		uptr ;
	int32		oldCyl, u, dtype ;

	dkp_sta	= dkp_sta & ~STA_EFLGS ;		/* clear errors */
	u	= GET_UNIT (dkp_ussc) ;			/* get unit number */
	uptr	= dkp_dev.units + u ;			/* get unit */
	dtype	= GET_DTYPE (uptr->flags) ;		/* get drive type */

	if (dkp_diagmode) {					/* diagnostic mode? */
		dkp_sta = (dkp_sta | STA_DONE);			/* Set error bit only */
		DEV_CLR_BUSY( INT_DKP ) ;			/* clear busy  */
		DEV_SET_DONE( INT_DKP ) ;			/* set   done  */
		DEV_UPDATE_INTR ;				/* update interrupts  */
		return ( TRUE ) ;				/* do not do function */
		}
	oldCyl = uptr->CYL ;                                    /* get old cylinder  */
	uptr->FUNC = GET_CMD (dkp_fccy, dtype) ;                /* save command */
//###	uptr->CYL  = GET_CYL (dkp_fccy, dtype) ;
	if (uptr->FUNC == FCCY_RECAL)
		{ uptr->CYL = 0 ; }				/* recal positions to cylinder 0 */

	//### if RECAL, cylinder value will be inaccurate
	/* check for strict mode also */
	if (TRC_DKP_FUNC)
		{
		int32        xSect ;
		int32        xSurf ;
		int32        xCyl ;
		int32        xCnt ;
		
		xSect = GET_SECT(dkp_ussc, dtype) ;
		xSurf = GET_SURF(dkp_ussc, dtype) ;
		xCyl  = uptr->CYL ; //### GET_CYL (dkp_fccy, dtype) ;
		xCnt  = 16 - (GET_COUNT(dkp_ussc)) ;
		fprintf( DKP_TRACE_FP,
			"  [%s:%c  %-5s:  %3d / %2d / %2d   %2d   %06o ] \r\n",
			"DKP",
			(char) (u + '0'),
			function_name( uptr->FUNC ),
			(unsigned) xCyl,
			(unsigned) xSurf,
			(unsigned) xSect,
			(unsigned) xCnt,
			(unsigned) (dkp_ma & 0xFFFF) /* show all 16-bits in case DCH B */
			) ;
		}
	
	switch (uptr->FUNC)
		{                                   /* decode command */
	case FCCY_READ:
	case FCCY_WRITE:

		if ((pulse != iopS) && dkp_strict)		/* if strict mode and not started by STRT */
			{ return ( TRUE ) ; }			/* pulse then ignore the request */

		if ( ((uptr->flags & UNIT_ATT) == 0) ||			/* not attached? */
		     ((uptr->flags & UNIT_WPRT) && (uptr->FUNC == FCCY_WRITE))
		   )
			{
			dkp_sta = dkp_sta | STA_DONE | STA_ERR;		/* error */
			}						//### need proper error flag here: maybe STA_UNS?
		else if (uptr->CYL  >= drv_tab[dtype].cyl)		/* bad cylinder */
			{
			dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_CYL ;
			}
		else if (GET_SURF(dkp_ussc, dtype) >= drv_tab[dtype].surf) /* bad surface */
			{
			dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_UNS;   /* older drives may not even do this... */
			/*    dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_XCY ;  /-  newer disks give this error  */
			}
		else if (GET_SECT(dkp_ussc, dtype) >= drv_tab[dtype].sect) /* or bad sector? */
			{
			/*  dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_UNS;   /- older drives may not even do this... */
			dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_XCY ;  /*  newer disks give this error  */
			}
		if ( /*%%% (pulse != iopS) || %%%*/ (dkp_sta & STA_ERR))
			{
			return ( FALSE ) ;
			}

		//%%% clear read done
		dkp_sta &= ~STA_DONE;                       /* set status */

		sim_activate (uptr, dkp_rwait) ;		/* schedule read or write request */
		break;
	
	case FCCY_RECAL:					/* recalibrate */
		uptr->CYL  = 0 ;				/* fake to cylinder 0 */
	
	case FCCY_SEEK:						/* seek */

		if ((pulse != iopP) && dkp_strict)		/* if strict mode and not initiated by IOPLS */
			{ return ( TRUE ) ; }			/* pulse then ignore the request(!)   */

		if (! (uptr->flags & UNIT_ATT))		/* not attached? */
			{
			if ((dtype == TYPE_4047) || (dtype == TYPE_4048) || (dtype == TYPE_4057))
				{
				dkp_sta = dkp_sta | (STA_SEEK0 >> u) ; /* set seeking */
				return ( TRUE ) ;		/* but don't set done */
				}
			dkp_sta = dkp_sta | STA_DONE | STA_ERR;	/* error */
			}
	//###	if ( uptr->CYL >= drv_tab[dtype].cyl )	/* bad cylinder? */
	//###		{
	//###		dkp_sta = dkp_sta | STA_ERR | STA_CYL;
	//###		}
		if ( /*### (pulse != iopP) || ###*/ (dkp_sta & STA_ERR) )
			{
			return ( FALSE ) ;			 /* only 'P' pulse start seeks!  */
	//###		...except when iopS can also..   ;-)
	//###		(thanks, DG)
			}
		if (uptr->FUNC == FCCY_SEEK)
			{
			uptr->CYL  = GET_CYL (dkp_fccy, dtype) ;
			if ( uptr->CYL >= drv_tab[dtype].cyl )	/* bad cylinder? */
				{
				dkp_sta = dkp_sta | STA_ERR | STA_CYL;
				return ( FALSE ) ;		/* error */
				}
			}
		/*  do the seek or recal */
		if ((dtype == TYPE_4047) || (dtype == TYPE_4048) || (dtype == TYPE_4057))
			{ dkp_sta = dkp_sta | (STA_SEEK0 >> u) ; } /* set seeking */

		dkp_sta &= ~(STA_SKDN0 >> u) ;		/* clear seek done */

		oldCyl = abs(oldCyl - uptr->CYL) ;
		if ((dkp_swait) && (! (oldCyl)))		/* enforce minimum wait if req  */
			oldCyl = 1 ;
		sim_activate ( uptr, dkp_swait ) ; //### make the seek deterministic (dkp_swait * oldCyl) ) ;
		break;
		}						/* end case command */

	return ( TRUE ) ;					/* no error */
	}


/* Unit service
**
**  If seek done, put on cylinder;
**  else, do read or write
**  If controller was busy, clear busy, set done, interrupt
**
**  Memory access: sectors are read into/written from an intermediate
**  buffer to allow word-by-word mapping of memory addresses on the
**  Eclipse.  This allows each word written to memory to be tested
**  for out of range.
*/


#define	SWAP_BYTES( d )	if (uptr->flags & UNIT_SWAP) { d = ((d & 0xFF00) >> 8) | (d & 0x00FF) << 8 ; }

	/*--------------------------------------------------------------*/
	/*			       dkp_svc				*/
	/*--------------------------------------------------------------*/

t_stat dkp_svc (UNIT *uptr)
	{
	int32	sa, bda;
	int32	u;
	int32	dtype, err, newsect, newsurf;
	int32	sec ;					//###
	t_stat	rval;
	static	uint16 tbuf[DKP_NUMWD];                          /* transfer buffer */
	uint32	wc ;
	uint16	tw ;
	
	rval  = SCPE_OK;
	dtype = GET_DTYPE (uptr->flags);			/* get drive type */
	u     = uptr - dkp_dev.units;				/* get unit number */
	
	if ((uptr->FUNC == FCCY_RECAL) || (uptr->FUNC == FCCY_SEEK))  /* seek? */
		{
		if ( TRC_DKP_FUNC )
			{
			fprintf( DKP_TRACE_FP,
			"\n       [%s:%c svc %s : %4d ] \r\n",
			"DKP",
			(char) (u + '0'),
			((uptr->FUNC == FCCY_SEEK) ? "seek " : "recal"), 
			(unsigned) (uptr->CYL)
			) ;
			}
		if (! (uptr->flags & UNIT_ATT))		/* not attached? */
			{
			if ((dtype == TYPE_4047) || (dtype == TYPE_4048) || (dtype == TYPE_4057))
				{
				// 4046 controller does not clear seeking bit if
				// unit does not exist, the program must look for
				// a timeout to find out the unit does not exist
				return ( SCPE_OK ) ;
				}
		//###	dkp_sta &= ~(STA_SEEK0 >> u) ; }	/* clear seeking */
		//###	dkp_sta = dkp_sta | STA_DONE | STA_ERR;	/* error (changed during queue time?) */
			return ( SCPE_OK ) ;
			}
		else if (uptr->CYL >= drv_tab[dtype].cyl)	/* bad cylinder? */
			{
			dkp_sta = dkp_sta | STA_ERR | STA_CYL ;
			}
		DEV_SET_DONE( INT_DKP ) ;
		DEV_UPDATE_INTR ;

		dkp_sta = dkp_sta | (STA_SKDN0 >> u) ;		/* set seek done */
		if ((dtype == TYPE_4047) || (dtype == TYPE_4048) || (dtype == TYPE_4057))
			{ dkp_sta &= ~(STA_SEEK0 >> u) ; }	/* clear seeking */
		return ( SCPE_OK ) ;
		}
	
	/*  read or write  */
	
	if (((uptr->flags & UNIT_ATT) == 0) ||                  /* not attached? */
	((uptr->flags & UNIT_WPRT) && (uptr->FUNC == FCCY_WRITE)))
		{
		dkp_sta = dkp_sta | STA_DONE | STA_ERR;             /* error */
		}
	else if (uptr->CYL >= drv_tab[dtype].cyl)             /* bad cylinder */
		{
		dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_CYL ;
		DEV_SET_DONE( INT_DKP ) ;
		DEV_UPDATE_INTR ;
		return ( SCPE_OK ) ;
		}
	else if (GET_SURF(dkp_ussc, dtype) >= drv_tab[dtype].surf) /* bad surface */
		{
		dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_UNS;   /* older drives may not even do this... */
		/*  dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_XCY ;  /- newer disks give this error  */
		/* set sector to some bad value and wait then exit?  */
		}
	else if (GET_SECT(dkp_ussc, dtype) >= drv_tab[dtype].sect)   /* or bad sector? */
		{
		/*    dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_UNS;   /- older DG drives do not even give error(!), but we do */
		dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_XCY ;  /* newer disks give this error  */
		}
	else
		{
		err = 0 ;
		// must use local surface (head) count for proper overflow
		// detection when sectors/trace is highest number supported
		sec = (unsigned) (GET_SECT(dkp_ussc, dtype)) ;	//### 
		do  	{
			if (TRC_DKP_SECT)
				{
				fprintf( DKP_TRACE_FP,
				"  [%s:%c  %-5s:  %3d / %2d / %2d   %2d   %C %06o ] \r\n",
				"DKP",
				(char) (u + '0'),
				function_name( uptr->FUNC ),
				(unsigned) (uptr->CYL),
				(unsigned) (GET_SURF(dkp_ussc, dtype)),
				(unsigned) sec,
		//###		(unsigned) (GET_SECT(dkp_ussc, dtype)),
				(unsigned) (16 - GET_COUNT(dkp_ussc)),
				(char) DMAP_CHAR,
				(unsigned) (dkp_ma & 0xFFFF) /* show all 16-bits in case DCH B */
				) ;
				}
			if (sec >= drv_tab[dtype].sect)   	//###	/* or bad sector? */
		//###	if ( GET_SECT(dkp_ussc, dtype) >= drv_tab[dtype].sect )   /* or bad sector? */
				{
				/* sector overflows to 0 ("sometimes" - depends upon disk system);
				* surface gets incremented
				*/
				int32		t ;

				sec = 0 ; //###
				t = newsurf = GET_SURF(dkp_ussc, dtype) + 1 ;
				if (t >= drv_tab[dtype].surf)
					{
					/*  dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_UNS;   /- older drives may not even do this... */
					dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_XCY ;  /*  newer disks give this error  */
					/* DG retains overflowed surface number,
					* other vendors have different/expanded options
					*/
					break ;
					}
				newsurf = newsurf & ((drv_tab[dtype].newf) ? USSC_M_NSURFACE : USSC_M_OSURFACE) ;
				DKP_UPDATE_USSC( type, 0, newsurf, 0 )
				t = GET_SURF (dkp_ussc, dtype) ;
		//###		if ( (GET_SURF(dkp_ussc, dtype)) >= drv_tab[dtype].surf )
				if (t >= drv_tab[dtype].surf)
					{
					/*  dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_UNS;   /- older drives may not even do this... */
					dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_XCY ;  /*  newer disks give this error  */
					/* DG retains overflowed surface number,
					* other vendors have different/expanded options
					*/
					break ;
					}
				else
					{
					
					}
#ifdef _OLD_CODE_
				sec = 0 ; //###
				t = newsurf = GET_SURF(dkp_ussc, dtype) + 1 ;
				newsurf = newsurf & ((drv_tab[dtype].newf) ? USSC_M_NSURFACE : USSC_M_OSURFACE) ;
				DKP_UPDATE_USSC( type, 0, newsurf, 0 )
				t = GET_SURF (dkp_ussc, dtype) ;
		//###		if ( (GET_SURF(dkp_ussc, dtype)) >= drv_tab[dtype].surf )
				if (t >= drv_tab[dtype].surf)
					{
					/*  dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_UNS;   /- older drives may not even do this... */
					dkp_sta = dkp_sta | STA_DONE | STA_ERR | STA_XCY ;  /*  newer disks give this error  */
					/* DG retains overflowed surface number,
					* other vendors have different/expanded options
					*/
					break ;
					}
				else
					{
					
					}
#endif // _OLD_CODE_
				}
			sa = GET_SA(
				  uptr->CYL
				, GET_SURF (dkp_ussc, dtype)
				, GET_SECT (dkp_ussc, dtype)
				, dtype
				) ;			/* get disk block */
			bda = sa * DKP_NUMWD * sizeof(uint16) ;             /* to words, bytes */
			err = fseek (uptr->fileref, bda, SEEK_SET);         /* position drive */
			
			if (uptr->FUNC == FCCY_READ)	/* read? */
				{
		//###		wc = fxread (tbuf, sizeof(uint16), DKP_NUMWD, uptr->fileref);
				wc = fread (tbuf, sizeof(uint16), DKP_NUMWD, uptr->fileref);
				for ( ; wc < DKP_NUMWD ; wc++ )
					tbuf[wc] = 0;
				if ( (err = ferror(uptr->fileref)) )
					{
					//### dkp_stopioe?
					//### set status?
					break ;
					}
				//### (test for dkp_ma overflow in here?)
				for ( wc = 0 ; wc < DKP_NUMWD ; wc++ )
					{				 /* loop thru buffer */
					tw = tbuf[wc] ;
					SWAP_BYTES( tw )
					DMEM_WRITE( dkp_map, (dkp_ma & AMASK), tw ) ;
					dkp_ma = (uint16) ((dkp_ma + 1) & AMASK) ;
					}
				}
			else if (uptr->FUNC == FCCY_WRITE)	/* write? */
				{
				for ( wc = 0 ; wc < DKP_NUMWD ; wc++ )
					{        /* loop into buffer */
					tw = (uint16) DMEM_READ( dkp_map, (dkp_ma & AMASK) );
					SWAP_BYTES( tw )
					tbuf[wc] = tw ;
					dkp_ma = (uint16) ((dkp_ma + 1) & AMASK) ;
					}
				//### (test for dkp_ma overflow in here?)
		//###		fxwrite (tbuf, sizeof(int16), DKP_NUMWD, uptr->fileref);
				fwrite (tbuf, sizeof(int16), DKP_NUMWD, uptr->fileref);
				if ( (err = ferror(uptr->fileref)) )
					{
					//### dkp_stopioe?
					//### set status?
					break;
					}
				}
			else
				{
				// internal error!
				//### dkp_stopioe?
				}

			if (err != 0) {
				sim_perror ("DKP I/O error");
				clearerr (uptr->fileref);
				rval = SCPE_IOERR;
				break ;
				}
			++sec ;
			newsect = GET_SECT (dkp_ussc, dtype) + 1 ;              /*  update next sector  */
			newsurf = GET_SURF (dkp_ussc, dtype) ;                  /*  and next head  */
										/*  (count set below)    */
			DKP_UPDATE_USSC( type, 1, newsurf, newsect )
			}  /*  end read/write loop  */
		    while ( (GET_COUNT(dkp_ussc)) ) ;
		dkp_sta = dkp_sta | STA_DONE;                       /* set status */

		// if write and older controller that pre-reads write data...

		if (uptr->FUNC == FCCY_WRITE)	/*$$$ if 4046 contoller: (t_404x || t_4231 || t_4234) */
			{ dkp_ma = (uint16) ((dkp_ma + 2) & AMASK) ; }
		if (TRC_DKP_POST)
			{
			fprintf( DKP_TRACE_FP,
				"  [%s:%c  %-5s:  %3d / %2d / %2d   %06o ] \r\n",
				"DKP",
				(char) (u + '0'),
				"post",
				(unsigned) (uptr->CYL),
				(unsigned) (GET_SURF(dkp_ussc, dtype)),
				(unsigned) (GET_SECT(dkp_ussc, dtype)),
				(unsigned) (dkp_ma & 0xFFFF) /* show all 16-bits in case DCH B */
				) ;
			}
		}
	DEV_CLR_BUSY( INT_DKP ) ;
	DEV_SET_DONE( INT_DKP ) ;
	DEV_UPDATE_INTR ;
	return ( rval ) ;
	}

#define	UNIT_FLAG( x )	(uptr->flags & (x))

	/*--------------------------------------------------------------*/
	/*			      dkp_attach			*/
	/*--------------------------------------------------------------*/

	/* Attach routine (with optional autosizing) */

t_stat dkp_attach (UNIT *uptr, CONST char *cptr)
	{
	int32 i, p;
	t_stat   r;

	uptr->capac = drv_tab[GET_DTYPE (uptr->flags)].size;    /* restore capac */
	r = attach_unit (uptr, cptr);                           /* attach */
	/*  don't autosize in this rev  */
	if ((p = sim_fsize (uptr->fileref)) == 0)               /* get file size */
		{ return ( SCPE_OK ) ; }
//%%% huh?
//%%%
//%%%	for (i = 0; drv_tab[i].sect != 0; i++)
//%%%	    if (p <= (drv_tab[i].size * (int32) sizeof (uint16)))
//%%%		{
//%%%		uptr->flags = (uptr->flags & ~UNIT_DTYPE) | (i << UNIT_V_DTYPE);
//%%%		uptr->capac = drv_tab[i].size;
//%%%		return ( SCPE_OK ) ;
//%%%		}
	return ( SCPE_OK ) ;
	}


	/*--------------------------------------------------------------*/
	/*			      dkp_detach			*/
	/*--------------------------------------------------------------*/

t_stat dkp_detach (UNIT * uptr)
	{
	t_stat   r ;

	uptr->capac = drv_tab[ GET_DTYPE(uptr->flags) ].size; /* restore capac */
	r = detach_unit (uptr);				/* detach */
	CLR_BITS( uptr->flags, (UNIT_MUSTBUF) ) ;	/* clear 'must buffer' flag, retain 'may buffer' flag */
	return ( r ) ;
	}


	/*--------------------------------------------------------------*/
	/*			    dkp_set_size			*/
	/*--------------------------------------------------------------*/

t_stat dkp_set_size (UNIT * uptr, int32 val, CONST char * cptr, void * desc)
	{
//###	if ( UNIT_FLAG(UNIT_ATT) )
	if (uptr->flags & UNIT_ATT)
		{ return ( SCPE_ALATT ) ; }	/* unit already attached */
	uptr->capac = drv_tab[GET_DTYPE (val)].size;
	return ( SCPE_OK ) ;
	}


/************************************************************************/
/*                           end of NOVA_DKP.C                          */
/************************************************************************/
