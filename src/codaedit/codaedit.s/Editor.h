/*-----------------------------------------------------------------------------
 * Copyright (c) 1991,1992 Southeastern Universities Research Association,
 *                         Continuous Electron Beam Accelerator Facility
 *
 * This software was developed under a United States Government license
 * described in the NOTICE file included as part of this distribution.
 *
 * CEBAF Data Acquisition Group, 12000 Jefferson Ave., Newport News, VA 23606
 * Email: coda@cebaf.gov  Tel: (804) 249-7101  Fax: (804) 249-7363
 *-----------------------------------------------------------------------------
 * 
 * Description:
 *	CODA Editor header file
 *	
 * Author:  Jie Chen, CEBAF Data Acquisition Group
 *
 * Revision History:
 *   $Log: Editor.h,v $
 *   Revision 1.6  1998/08/17 22:43:25  rwm
 *   Allow 32 ROCs + TS + EB + ER + FILE + 4 extra components.
 *
 *   Revision 1.5  1997/09/08 17:27:15  heyes
 *   fixed memory free bugs (I think!)
 *
 *   Revision 1.4  1997/09/08 15:19:09  heyes
 *   fix dd icon etc
 *
 *   Revision 1.3  1997/07/08 15:30:28  heyes
 *   add stuff
 *
 *   Revision 1.2  1997/06/20 16:59:45  heyes
 *   clean up GUI!
 *
 *   Revision 1.1.1.2  1996/11/05 17:45:03  chen
 *   coda source
 *
 *	  
 */
#ifndef _CODA_EDITOR_H
#define _CODA_EDITOR_H

/* sergey: to add new conponent type, add new CODA_xxx below
and modify following files (search for CODA_EB, ADD_EB_ACTION, eb_btn
Editor_graph.h
Editor_drawing.c
Editor_database.c
Editor_pixmap.c - assign pixmap file



Editor_converter.c
Editor_graph.c
Editor_xmisc.c
Editor_icon_box.c
Editor_syntax_checker.c
*/

#define CODA_TRIG      0
#define CODA_ROC       1
#define CODA_EB        2
#define CODA_ET        3
#define CODA_ETT       4
#define CODA_L3        5
#define CODA_ER        6
#define CODA_LOG       7
#define CODA_TSROC     8 /*was CODA_SC*/
#define CODA_SPR       9 /*was CODA_UC*/
#define CODA_SRO       10
#define CODA_FILE      11
#define CODA_CODAFILE  12
#define CODA_DEBUG     13
#define CODA_UNKNOWN   14
#define CODA_MON       15
#define CODA_NONE      16

#define CODA_EBANA     17 /* was 4 - temporary to resolve references */
#define CODA_RCS       18 /* was 10 - temporary to resolve references */

#define MAX_NUM_PORTS  5
#define MAX_NUM_IOS    130 /* was 40 */
#define MAX_NUM_COMPS  500

/* it should be 3, but use MAXNUMROLS for now*/
#define MAX_NUM_ROLS   4
#define MAXNUMROLS   3



/*sergey: add default commands*/
#define CMD_TRIG      "coda_roc_gef"
#define CMD_ROC       "coda_roc_gef"
#define CMD_EB        "coda_ebc"
#define CMD_ET        "coda_et"
#define CMD_ETT       "coda_ett"
#define CMD_L3        "coda_l3"
#define CMD_ER        "coda_erc"
#define CMD_LOG       (char *)0
#define CMD_TSROC     "coda_roc_gef"
#define CMD_SPR       "coda_spr"
#define CMD_SRO       "coda_sro"
#define CMD_FILE      (char *)0
#define CMD_CODAFILE  (char *)0
#define CMD_DEBUG     (char *)0
#define CMD_UNKNOWN   (char *)0
#define CMD_MON       (char *)0
#define CMD_NONE      (char *)0



typedef struct _comp
{
  int      type;                 // component type from config table if specified, otherwise same as 'type0'
  char     *comp_name;           /* component unique name           */
  char     *node_name;           /* default address                 */
  int      id_num;               /* unique id number within a class */
  int      status;               /* component status from RC        */
  char     *cmd;                 /* boot string, how to start       */
  char     *code[MAX_NUM_ROLS];  /* readout lists code              */
  int      type0;                // default component type from 'process' table 
  char     *cmd0;                // default cmd0 (boot string) from 'process' table 
} daqComp;

typedef struct _whole_comp
{
  daqComp daq;
  char    **port_name;
  int     num_ports;
} rcNetComp;   /* complete info of a component */

typedef struct _line_
{
  char    *copy;
  int     head;
  int     tail;
  int     length;
  char    *cursor;
  char*   (*next_word)();
  char*   (*remnant)();
  void    (*open)();
  void    (*close)();
  int     (*eol)();
  int     (*isempty)();
} ioLine;

typedef struct _s_script_
{
  char*              state;
  char*              script;
  struct _s_script_* next;
} codaScript;


typedef struct _inputs_comp
{
  char *comp_name;   /* FILE: filename, DEBUG: arbitrary */
  char *port_name;   /* EMPTY for FILE and DEBUG class   */
} IoId;

typedef struct _config__info
{
  char*       comp_name;
  IoId**      inputs;
  int         num_inputs;
  IoId**      outputs;
  int         num_outputs;
  char*       code[MAX_NUM_ROLS];
  codaScript* scripts;

  /*sergey*/
  char*       comp_cmd;
  char*       comp_type;
  /*sergey*/
  
  /* private data */
  int  row, col;
} ConfigInfo;


#endif
