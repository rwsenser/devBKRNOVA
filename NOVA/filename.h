/************************************************************************/
/*									*/
/*		             F I L E N A M E . H			*/
/*									*/
/************************************************************************/
/*									*/
/*		     Copyright (C) 1987-2000  SimuLogics		*/
/*			All rights reserved worldwide			*/
/*									*/
/*	These coded instructions,  statements and  computer programs	*/
/*	contain  unpublished proprietary  information of SimuLogics,	*/
/*	and are protected by United States of America Copyright Law.	*/
/*	They may NOT be  disclosed  to  third parties, or copied, or	*/
/*	duplicated in any form, in whole or part,  without the prior	*/
/*	written consent of SimuLogics.					*/
/*									*/
/************************************************************************/

#ifndef	_FILENAME_H_

#define	_FILENAME_H_

#define	FN_PRE_NOPREFIX	-1		/*  no prefix found		*/
#define	FN_PRE_NOMATCH	-2		/*  prefix doesn't match	*/
#define	FN_PRE_DUP	-3		/*  duplicate prefixes found	*/

		/*--------------------------------------*/
		/*	 WHFS filename search defs	*/
		/*--------------------------------------*/

#define	FN_SEARCH_NOPATH	0x00		/*  don't use any path	*/
#define FN_SEARCH_PROGRAM	0x01		/*  use program path	*/
#define FN_SEARCH_DATA		0x02		/*  use data path	*/


		/*--------------------------------------*/
		/*	 filename link feature defs	*/
		/*--------------------------------------*/

#define	FN_LINK_MAX	10		/*  maximum indirection or re-	*/
					/*  cursion count.		*/
#define	FN_LINK_EXT	".lnk"		/*  link file name extension	*/


		/*----------------------------------------------*/
		/*	types of file (names) we know about	*/
		/*----------------------------------------------*/

#define	FT_UNKNOWN	-1		/*  unknown file type		*/
#define	FT_DISK		 0		/*  regular disk file		*/
#define	FT_TTY		 1		/*  user console of some type	*/
#define	FT_PRINTER	 2		/*  printer device		*/
#define	FT_PIPE		 3		/*  special U*IX[-like] pipe	*/


		/*----------------------------------------------*/
		/*	special "don't convert me" indicator	*/
		/*----------------------------------------------*/

#define	FN_CHAR		'#'		/*  user-override feature	*/


		/*----------------------------------------------*/
		/*	    file name support options...	*/
		/*----------------------------------------------*/

#define	FN_DOS		0x000001L	/*  do DOS-type name conversion	*/
					/*  (with special WH chars)	*/
#define	FN_VOWELS	0x000002L	/*  try vowel removal for DOS-	*/
					/*  type systems over 8 chars	*/
#define	FN_TRUNCATE	0x000004L	/*   8-character name truncation*/
#define	FN_RDOS		0x000008L	/*  10-character name truncation*/
					/*  & 2 char extensions (RDOS)	*/
#define	FN_ALL_LOWER	0x000010L	/*  convert all to lower case	*/
#define	FN_ALL_UPPER	0x000020L	/*  convert all to upper case	*/
#define	FN_LOWER	0x000040L	/*  base name to lower case	*/
#define	FN_UPPER	0x000080L	/*  base name to upper case	*/
#define	FN_NO_DOLLAR	0x000100L	/*  all '$'s change to '_'	*/
#define	FN_NO_HYPHEN	0x000200L	/*  all '-'s change to '_'	*/
#define	FN_NO_DOTS	0x000400L	/*  all '.'s change to '_' in	*/
					/*  base name except last one	*/
#define	FN_NO_COLONS	0x000800L	/*  don't allow ':' in filename	*/
					/*  (mainly for VMS)		*/
#define	FN_NO_SPACES	0x001000L	/*  all ' 's change to '_'	*/
#define	FN_QTY		0x002000L	/*  do QTY:xx/@CONxx xlates	*/
#define	FN_NO_DIRS	0x004000L	/*  remove all DG dir specs	*/

#define	FN_NO_CASE	0x008000L	/*  no case sensitivity wanted	*/
					/*  (FILENAME.<C,H> doesn't use	*/
					/*   this - it is here for user	*/
					/*   code convenience ONLY!)	*/
#define	FN_LINKS	0x010000L	/*  search for '.lnk' files	*/

/*  future stuff... (?)
#define	FN_ENVIRON	0x010000	translate environment vars
					(logtran already does this!)
#define	FN_UP_DIR	0x020000	^ xlates to ../
#define	FN_EQUAL_DIR	0x040000	= xlates to ./
#define	FN_ROOT_DIR	0x080000	first : xlates to /
#define	FN_IN_PIPE	0x080000	|< controls input pipe
#define	FN_OUT_PIPE	0x100000	|> controls output pipe
 */

#ifndef	R_OK

#define	F_OK		0		/*  define UNIX surrogates for	*/
#define	X_OK		1		/*  'access' modes		*/
#define	W_OK		2
#define	R_OK		4

#endif

#ifndef	O_BINARY
#define	O_BINARY	0		/*  DOS binary mode emulation	*/
#endif

#ifndef	O_SYNC
#define	O_SYNC		0		/*  UNIX synchronous mode def	*/
#endif

#define	FN_OPEN_R	(O_RDONLY | O_BINARY)
#define	FN_OPEN_W	(O_WRONLY | O_BINARY)
#define	FN_OPEN_RW	(O_RDWR   | O_BINARY)
#define	FN_OPEN_SYNC	(O_SYNC)
#define	FN_OPEN_APPEND	(O_APPEND | O_BINARY)

#define	FN_ACCESS_EXIST	F_OK
#define	FN_ACCESS_R	R_OK
#define	FN_ACCESS_W	W_OK
#define	FN_ACCESS_RW	(R_OK | W_OK)



		/*--------------------------------------*/
		/*		 FN_entry		*/
		/*--------------------------------------*/

typedef struct
	{
	char *		fn_option ;
	int		fn_value ;
	int		fn_action ;
	}    FN_entry ;


#define	FN_ENTRY_VALUE( s, v )	{ s, v },
#define	FN_ENTRY_TERMINATOR	{ NULL, 0 }


#ifndef	_FILENAME_C_

	/*==============================================================*/
	/*		    FILENAME.C global variables...		*/
	/*==============================================================*/

extern	L_word	fn_control ;		/*  file name control flags	*/
extern	char *	fn_lastname ;		/*  last name converted (debug)	*/

#endif

	/*==============================================================*/
	/*		 function prototype definitions...		*/
	/*==============================================================*/

#ifdef	_FILENAME_C_
			/*------------------------------*/
			/*	     PRIVATE		*/
			/*------------------------------*/

PRIVATE	int	fn_return	_DEF_ARGS_( ( char *, int		) ) ;
PRIVATE	char *	fn_vowel	_DEF_ARGS_( ( char *			) ) ;
PRIVATE	char *	fn_links	_DEF_ARGS_( ( char *			) ) ;
#endif
			/*------------------------------*/
			/*	      PUBLIC		*/
			/*------------------------------*/

PUBLIC	int	fn_prefix	_DEF_ARGS_( ( char *, FN_entry *	) ) ;
PUBLIC	int	fn_convert	_DEF_ARGS_( ( char *, int		) ) ;
PUBLIC	char *	fn_append_ptr	_DEF_ARGS_( ( char *			) ) ;
PUBLIC	Boolean	fn_append	_DEF_ARGS_( ( char *			) ) ;
PUBLIC	char *	fn_find		_DEF_ARGS_( ( char *, char *, char *, int, int * ) ) ;
PUBLIC	char *	fn_map_filename	_DEF_ARGS_( ( char *, int *		) );
PUBLIC	VOID	fn_pathcopy	_DEF_ARGS_( ( String, char *		) );
PUBLIC	VOID	fn_search_init	_DEF_ARGS_( ( char *, int		) );
PUBLIC	char *	fn_search	_DEF_ARGS_( ( int *			) );

#endif	/*  _FILENAME_C_  */


/************************************************************************/
/*				end of FILENAME.H			*/
/************************************************************************/
