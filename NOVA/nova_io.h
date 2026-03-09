/************************************************************************/
/*                                                                      */
/*                            N O V A _ I O . H                         */
/*                                                                      */
/************************************************************************/
/*                                                                      */
/* Copyright (c) 2022-2025, Wild Hare Computer Systems, Inc.,           */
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

/* nova_io.h: NOVA/Eclipse I/O subsystem definitions 

Release:
	- added DEV_IS_MASKED(int_dev) macro.
	- added DEV_SET_BZDN(dev,busy,done) macro.
	- HawkDOS bit defined [INT_V_DOS/INT_DOS].
	- NEW_xxxx macros started to simplify device tables.
	- SimH device bit now displayed with new register macro.

2024-May-21	007

int	new module


Macros:
	TARGET_NOVA
	TARGET_ECLIPSE
	TARGET_MV

*/


#ifndef _NOVA_IO_H_

#define _NOVA_IO_H_

/*
to add device [#defines]:

	DEV_<devname>
	INT_V_<devname>
	INT_<devname>
	DG_MSK_BIT_<devname>

	extern	DEVICE	cpu_dev ;	nova_sys.c dev_tab[] entry

*/

	/*--------------------------------------------------------------*/
	/*		       I/O subsystem definitions		*/
	/*--------------------------------------------------------------*/

		/*--------------------------------------*/
		/*	Data General Device Codes	*/
		/*--------------------------------------*/

#define DEV_LOW         006                             /* lowest intr dev (note that MAPs do not have INTA codes) */
#define DEV_HIGH        076                             /* highest intr dev (Nova FPU) */
							/* (load and high can be removed when INTA system optimized like reNOVAte) */

#define DEV_MDV         001                             /* multiply/divide */
#define DEV_ECC         002                             /* ECC memory control (Eclipse) */
#define DEV_MAP         002                             /* Nova 4 MAP, Nova 840 MMPU */
#define DEV_MAP1        003                             /* Nova 4 MAP1, Eclipse MMPU */
#define DEV_TTI         010                             /* console input */
#define DEV_TTO         011                             /* console output */
#define DEV_PTR         012                             /* paper tape reader */
#define DEV_PTP         013                             /* paper tape punch */
#define DEV_CLK         014                             /* clock */
#define DEV_PLT         015                             /* plotter */
#define	DEV_DOS		015				/* [secret Hawk DOS device] */
#define DEV_CDR         016                             /* card reader */
#define DEV_LPT         017                             /* line printer */
#define DEV_DSK         020                             /* fixed head disk */
#define	DEV_DJP		020				/* Desktop Generation, DG/500 5.25" floppy */
#define DEV_MTA         022                             /* magtape */
#define DEV_DCM         024                             /* data comm mux */
#define	DEV_DEP		026				/* Desktop Generation and DG/500 disks */
#define	DEV_DZP		027				/* "Zebra"-type disk drives */
#define DEV_ADCV        030                             /* A/D converter */
#define DEV_QTY         030                             /* 4060 multiplexor */
#define DEV_DKP         033                             /* disk pack */
#define DEV_CAS         034                             /* cassette */
#define	DEV_DRT		034				/* MV: DRT [dual UARTs] */
#define DEV_ALM         034                             /* ALM/ULM multiplexor */
#define DEV_PIT         043                             /* programmable interval timer */
#define	DEV_SCP		045				/* MV: SCP */
#define DEV_TTI1        050                             /* second console input */
#define DEV_TTO1        051                             /* second console output */
#define	DEV_IPT		071				/* [secret IPT security device] */
#define	DEV_FPU1	074				/* Nova FPU unit secondary device code */
#define	DEV_FPU2	075				/* Nova FPU unit tertiary  device code */
#define	DEV_FPU3	076				/* Nova FPU unit main      device code */
#define DEV_CPU         077                             /* CPU control */


/*
** SimH internal Device flags (internal SimH simulator representation, not DG related)
**
** Priority (for INTA) runs from low numbers to high
*/

//%%% consolidate this

/* INT_V_xxx needed by SimH SCP display routines <ugh> */

#define INT_V_PIT	 0		//  0x00000001
#define INT_V_DSK	 1		//

#define INT_V_DKP	 2		//
#define INT_V_DZP	 3		//
#define INT_V_DEP	 4		//  0x00000010
#define	INT_V_DJP	 5		//

#define INT_V_MTA	 6		//
#define INT_V_LPT	 7		//
#define INT_V_CLK	 8		//  0x00000100
#define INT_V_PTR	 9		//

#define INT_V_PTP	10		//
#define INT_V_PLT	11		//
#define INT_V_TTI	12		//  0x00001000
#define INT_V_TTO	13		//

#define INT_V_TTI1	14		//
#define INT_V_TTO1	15		//
#define INT_V_QTY	16		//  0x00010000
#define INT_V_ALM	17		//
#define	INT_V_DRT	17		// MV: DRT [Dual UARTs] - share internal bit with ALM

#define	INT_V_FPU	18		//
#define	INT_V_IPT	19		//
#define	INT_V_DIO	20		//  0x00100000 (secret reGenerate subsystem)
#define	INT_V_DOS	21		// (secret Hawk DOS   subsystem)

					//  0x01000000
#define	INT_V_SCP	22		//%%% temporary: MV SCP system %%%	<=== these 0xxxx are now wrong!
#define INT_V_STK	23
					// ^^^  above here are devices     ^^^
					// |||  that interrupt (ION)       |||

#define INT_V_NO_ION_PENDING 24		//  0x010000000
#define	INT_V_ION_MAP	     25		//
					//
#define INT_V_ION_IOC_ENABLE 26		//%%%  MV's IOC enable bit
#define INT_V_ION	     27
					/* vvv below are not subject to ION interrupt testing vvv */
#define INT_V_TRAP	28		//  0x10000000
#define	INT_V_MAP	29		//  Nova 840 NIOC call, Nova 3/D and 4/X MAP violation */
		//	30		// <unused>

/*### (IPT could be deleted since it does not interrupt?) */
/*### PARITY, ECC, PWR CTL */
						//
#define INT_PIT		(1u << INT_V_PIT )	//
#define INT_DSK		(1u << INT_V_DSK )	//

#define INT_DKP		(1u << INT_V_DKP )	//
#define INT_DZP		(1u << INT_V_DZP )	//
#define INT_DEP		(1u << INT_V_DEP )	//
#define	INT_DJP		(1u << INT_V_DJP )	//

#define INT_MTA		(1u << INT_V_MTA )	//
#define INT_LPT		(1u << INT_V_LPT )	//
#define INT_CLK		(1u << INT_V_CLK )	//
#define INT_PTR		(1u << INT_V_PTR )	//

#define INT_PTP		(1u << INT_V_PTP )	//
#define INT_PLT		(1u << INT_V_PLT )	//
#define INT_TTI		(1u << INT_V_TTI )	//
#define INT_TTO		(1u << INT_V_TTO1)	//

#define INT_TTI1	(1u << INT_V_TTI1)	//
#define INT_TTO1	(1u << INT_V_TTO )	//
#define INT_QTY		(1u << INT_V_QTY )	//
#define INT_ALM		(1u << INT_V_ALM )	//
#define	INT_DRT		(1u << INT_V_DRT )	//

#define	INT_FPU		(1u << INT_V_FPU )	//
#define	INT_IPT		(1u << INT_V_IPT )	//
#define	INT_DIO		(1u << INT_V_DIO )	//
#define	INT_DOS		(1u << INT_V_DOS )	//
#define	INT_SCP		(1u << INT_V_SCP )	//
#define INT_STK		(1u << INT_V_STK )	// 
						// ^^^ subject to interrupts (ION) ^^^
						// ||| above here are devices      |||

#define INT_NO_ION_PENDING (1u << INT_V_NO_ION_PENDING) //  0x01000000

#ifdef	TARGET_MV

#define	INT_ION_MAP	   (0u << INT_V_ION_MAP)	//%%%  (not for MVs)
#define INT_ION_IOC_ENABLE (0u << INT_V_ION_IOC_ENABLE)	//%%%  IOC enable bit (not for MV/8000?)
							//%%%  (may need this for future eMV rev)
#else	// ! TARGET_MV

#define	INT_ION_MAP	   (1u << INT_V_ION_MAP)	//%%%  (for Novas/Eclipses)
#define INT_ION_IOC_ENABLE (0u << INT_V_ION_IOC_ENABLE)	//%%%  (not for Novas/Eclipses)

#endif	// ! TARGET_MV
#define INT_ION		   (1u << INT_V_ION)
						// ||| conditions below are not subject to ION interrupt testing |||
						// VVV                                                           VVV

#define INT_TRAP	(1u << INT_V_TRAP)	// 0x10000000
#define	INT_MAP		(1u << INT_V_MAP)	/* Nova 840 NIOC call, Nova 3/D and 4/X MAP violation */
#define INT_DEV		(INT_STK - 1)       	/* device interrupt mask */


#define INT_PENDING	(INT_ION | INT_ION_IOC_ENABLE | INT_ION_MAP | INT_NO_ION_PENDING)


#ifdef	TARGET_MV

		/*  the following are position-dependent!		*/
		/*  - above devices are maskable, ones below are not -	*/
#define	INT_mNOVA_RTC		0
#define	INT_STACK_FAULT		0
#define	INT_SINGLE_CYCLE	0
#define	INT_ECC			0
#define	INT_NO_ION_MAP_DEFER	0		/*  no map intrp inhibit*/

/* Busy/Done/Mask/Interrupt Definition bits "removed" from eMV:
**
**	INT_mNOVA_RTC
**	INT_STACK_FAULT
**	INT_SINGLE_CYCLE
**	INT_MAP
**	INT_NO_ION_MAP_DEFER
**	INT_ECC			(was same as 'INT_mNOVA_RTC')
**
** We could also use high-order bit of 'L_word' assuming unsigned bit testing
** is properly done on 32-bit values.
**
** All of these would free up an additional six (6) bits(!).
**
** The corresponding non-MV sections of CPU could also be removed.
*/

#endif	// TARGET_MV

extern	void	io_set_user_dmap	( int32 new_map ) ;
extern	void	io_reset_user_dmap	( void );


				/*  (x B0 == 0 for DCH map A, B0 == 1 for DCH map B)  */

#define	IO_SET_USER_DMAP( x )	io_set_user_dmap( x ) ;

	//%%%			MMPU_GET_DMAP( io_orig_dmap )		/*  save current DCH map	*/ \
	//%%%			MMPU_SET_DMAP( (MMPU_DMAP_ENABLED? ((x & 0x8000)? 2 : 1) : 0) )	/*  0 = unmapped, 1 = A, 2 = B	*/

#define	IO_RESET_USER_DMAP	io_reset_user_dmap() ;

	//%%%			MMPU_SET_DMAP( io_orig_dmap )	/*  restore original DCH map  */



/* default DG device interrupt mask bits [masked via MSKO instruction] */
/* Note that DG "bit 0" is most-significant bit of word */

#define	DG_MSK_BIT_DOS		DG_BIT0			/* B00  */
#define	DG_MSK_BIT_FPU		DG_BIT5			/* B05	*/
#define DG_MSK_BIT_PIT		DG_BIT6			/* B06	*/ /* (different PITs use different bits?) */
#define DG_MSK_BIT_DKP		DG_BIT7			/* B07	*/
#define DG_MSK_BIT_DZP		DG_BIT7			/*   -	*/
#define	DG_MSK_BIT_DEP		DG_BIT7			/*   -  */
#define	DG_MSK_BIT_DJP		DG_BIT7			/*   -  */
#define DG_MSK_BIT_DSK		DG_BIT9			/* B09	*/
#define DG_MSK_BIT_MTA		DG_BIT10		/* B10	*/
#define DG_MSK_BIT_PTR		DG_BIT11		/* B11	*/
//### #DG_MSK_BIT_PIT	DG_BIT11			/*   -	*/
#define DG_MSK_BIT_LPT		DG_BIT12		/* B12	*/
#define DG_MSK_BIT_PLT		DG_BIT12		/*   -	*/
#define DG_MSK_BIT_CLK		DG_BIT13		/* B13	*/
#define DG_MSK_BIT_PTP		DG_BIT13		/*   -	*/
#define DG_MSK_BIT_QTY		DG_BIT14		/* B14	*/
#define DG_MSK_BIT_ALM		DG_BIT14		/*   -	*/
#define	DG_MSK_BIT_DRT		DG_BIT14		/*   -  */
#define DG_MSK_BIT_TTI		DG_BIT14		/*   -	*/
#define DG_MSK_BIT_TTI1		DG_BIT14		/*   -	*/
#define DG_MSK_BIT_TTO		DG_BIT15		/* B15	*/
#define DG_MSK_BIT_TTO1		DG_BIT15		/*   -	*/
#define	DG_MSK_BIT_SCP		DG_BIT15		/*   -  */

#define	DG_MSK_BIT_IPT		0			/* none */

/* #define DDG_MSK_BIt_CDR       DG_BIT10 */
/* #define DDG_MSK_BIt_DCM       DG_BIT0  */
/* #define DDG_MSK_BIt_CAS       DG_BIT10 */
/* #define DDG_MSK_BIt_ADCV      DG_BIT14 */


      /*  Macros to clear/set BUSY/DONE/NOINT/INTR bits  */

#define DEV_SET_BUSY( x )	dev_busy  = dev_busy  |   (x)
#define DEV_CLR_BUSY( x )	dev_busy  = dev_busy  & (~(x))
#define DEV_IS_BUSY( x )	(dev_busy & (x))

#define DEV_SET_DONE( x )	dev_done  = dev_done  |   (x)
#define DEV_CLR_DONE( x )	dev_done  = dev_done  & (~(x))
#define DEV_IS_DONE( x )	(dev_done & (x))

#define DEV_SET_NOINT( x )	dev_noint = dev_noint |   (x)
#define DEV_CLR_NOINT( x )	dev_noint = dev_noint & (~(x))

#define	DEV_IS_MASKED( x )	(dev_masked & (x))

#define DEV_SET_INTR( x )	dev_intr  = dev_intr   |   (x)
#define DEV_CLR_INTR( x )	dev_intr  = dev_intr   & (~(x))

#define DEV_UPDATE_INTR 	dev_intr  = (dev_intr & (~INT_DEV)) | (dev_done & (~dev_noint) & (~dev_masked) & INT_DEV)


#define	DEV_SET_BZDN( dev, busy, done )	{ dev_busy &= ~(dev) ; if (busy) dev_busy |= dev ; \
					  dev_done &= ~(dev) ; if (done) dev_done |= dev ; \
					  DEV_UPDATE_INTR ; }

/*
**  future I/O subsystem enhancement notes?
**
**   The NOVA I/O structure is tied together by dev_table, indexed by
**   the device number.  Each NDEV entry in dev_table consists of
**
**	mask            SimH device mask for busy, done (SimH representation)
**	pi              DG interrupt disable mask bit   (DG hardware representation)
**	routine         IOT action routine (I/O instruction routine)
**
**   dev_table is populated at run time from the device information
**   blocks (DIB) in each device.
*/

/*
	combine NDEV and DIB structures?
	should be
		name
		device code
		device interrupt mask [bit]
		SimH device bit
		SimH device busy
		SimH device done
		SimH device no interrupt on done
		I/O instruction handler
		device unit tables
			unit flags
			unit attach
			unit detach
			unit reset (?)
		device flags
		unit reset


	new I/O subsystm might contain

		. table of all possible devices [DEVICE *] + CPU matrix
		. table of all active devices [DEVICE *] (i.e. enabled)
		  table of all interrupt supporting devices [DEVICE *?]
		  (for faster interrupt response - INTA, MSKO)
		. current 64-entry device table for I/O instruction handling

*/

		/*------------------------------*/
		/*	        NDEV		*/
		/*------------------------------*/

typedef struct
	{
	int32		mask ;				/* SimH done/busy mask */
	int32		pi ;				/* SimH assigned pi bit */
	int32		(*routine)(DEVICE *, int32, int32, int32) ; /* dispatch routine */
	DEVICE *	devptr ;			/* device table pointer */
	}  NDEV ;


		/*------------------------------*/
		/*	        DIB		*/
		/*------------------------------*/

typedef struct
	{
	int32		dnum ;				/* DG device code */
	int32		mask ;				/* SimH device bit mask */
	int32		pi ;				/* DG device interrupt priority mask */
	int32		(*routine)(DEVICE *, int32, int32, int32) ; /* dispatch routine */
	}  DIB ;



/*
**  DG generic device logic elements per device:
**
**      (implied device code [0..63])
**	dev_busy	device is "busy"
**	dev_done	device is "done"
**	dev_noint	device does not request interrupt when DONE is set
**	dev_masked	device interrupt requests are masked out
**	dev_intr	global device interrupt request
**
**  INT_DEV    contains SimH bits of all devices that can interrupt
**  'dev_xxxx' contains SimH bits of corresponding device flags
*/

 
	/* DEV_DIB_DEF - device DIB macro	*/

#define	DEV_DIB_DEF( dib_name, device_code, device_mask, simh_bit, handler ) \
	    DIB dib_name =	/* DIB table */			\
		{						\
		  device_code	/* DG device code [0..63] */	\
		, simh_bit	/* SimH internal device bit */	\
		, device_mask	/* DG device interrupt mask */	\
		, handler	/* instruction handler */	\
		} ;


	/* DEV_DIB - device DIB macro	*/

#define	DEV_DIB( device_code, device_mask, simh_bit, handler ) \
		  device_code	/* DG device code [0..63] */	\
		, simh_bit	/* SimH internal device bit */	\
		, device_mask	/* DG device interrupt mask */	\
		, handler	/* instruction handler */


	/* DEV_DG_REG_DEF - common DG device register information */

#define	DEV_DG_REG_DEF( dev_ctx, simh_bit ) \
		{ ORDATAD ( DEV.CODE  , dev_ctx.dnum,        8, "device code"      ) },				\
		{ ORDATAD ( DEV.MASK  , dev_ctx.pi  ,       16, "device interrupt mask bit" ) },		\
		{ FLDATAD ( DEV.BUSY  , dev_busy    , simh_bit, "device BUSY flag" ) },				\
		{ FLDATAD ( DEV.DONE  , dev_done    , simh_bit, "device DONE flag" ) },				\
		{ FLDATAD ( DEV.NOINT , dev_noint   , simh_bit, "device DONE does not cause interrupt" ) },     \
		{ FLDATAD ( DEV.MASKED, dev_masked  , simh_bit, "device interrupts are masked (inhibited)" ) }, \
		{ FLDATAD ( DEV.INTR  , dev_intr    , simh_bit, "device is requesting an interrupt" ) },





	/* NEW_DEV_DIB_DEF - device DIB macro	*/

#define	NEW_DEV_DIB_DEF( dev, int_handler )				\
	    DIB dev_ctx =		/* [old DIB table] */		\
		{							\
		  DEV_##dev		/* DG device code [0..63] */	\
		, INT_##dev		/* SimH internal device bit */	\
		, DG_MSK_BIT_##dev	/* DG device interrupt mask */	\
		, int_handler		/* instruction handler */	\
		} ;


	/* NEW_DEV_DG_REG_DEF - common DG device register information */

#define	NEW_DEV_DG_REG_DEF( dev )										\
		{ ORDATAD ( DEV.CODE   , dev_ctx.dnum,           8, "device code"      ) },			\
		{ ORDATAD ( DEV.INTMASK, dev_ctx.pi  ,          16, "device interrupt mask bit" ) },		\
		{ FLDATAD ( DEV.BUSY   , dev_busy    , INT_V_##dev, "device BUSY flag" ) },			\
		{ FLDATAD ( DEV.DONE   , dev_done    , INT_V_##dev, "device DONE flag" ) },			\
		{ FLDATAD ( DEV.NOINTRP, dev_noint   , INT_V_##dev, "device DONE does not cause interrupt" ) },	\
		{ FLDATAD ( DEV.MASKED , dev_masked  , INT_V_##dev, "device interrupts are masked (inhibited)" ) }, \
		{ FLDATAD ( DEV.INTRP  , dev_intr    , INT_V_##dev, "device is requesting an interrupt" ) },	\
		{ HRDATAD ( DEV.SIMHBIT, dev_ctx.mask,          32, "device SimH device bit" ) },


	/*--------------------------------------------------------------*/

#define IOT_V_REASON    		16			/* set reason (I/O modules) */
#define IORETURN( f, v )		((f)? (v) : SCPE_OK)	/* stop on error */

	/*--------------------------------------------------------------*/


#define	IO_TRACE_INST( s, fp )		{ if ( (s) ) trc_io_pre( fp, pulse, code, AC ) ; }
#define	IO_TRACE_RETURN_AC( s, fp )	/* <nothing in this release - returned AC value is displayed by IO_TRACE_RESULT> */
#define	IO_TRACE_RESULT( s, fp, r )	{ if ( (s) ) trc_io_post( fp, r ) ; }



	/*----------------------------------------------*/
	/*	Wild Hare code transition defines	*/
	/*----------------------------------------------*/

/*  "glue" definitions for using Wild Hare Computer System's code  */

#define	DEV_RETURN( x, y )		return ( ((x /* returned SimH status code */) << 16 /* IOT_V_REASON */) | (y & 0xFFFF /* returned AC value */) ) ;


#endif	//  _NOVA_IO_H_


/************************************************************************/
/*                           end of NOVA_IO.H                           */
/************************************************************************/
