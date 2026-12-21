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
 *	CODA Editor file to graph, graph to file converter routines
 *	
 * Author:  Jie Chen, CEBAF Data Acquisition Group
 *
 * Revision History:
 *   $Log: Editor_converter.c,v $
 *   Revision 1.13  1998/07/22 19:31:02  rwm
 *   Increased string length to 64, clean up.
 *
 *   Revision 1.12  1998/06/18 12:28:25  heyes
 *   tidy up a lot of thingscd ../cedit
 *
 *   Revision 1.11  1997/12/03 16:56:07  heyes
 *   increase array bounds to pervent core dumps in graph etc
 *
 *   Revision 1.10  1997/09/08 15:19:12  heyes
 *   fix dd icon etc
 *
 *   Revision 1.9  1997/08/01 18:37:38  heyes
 *   fixed moving bug
 *
 *   Revision 1.8  1997/07/30 15:16:51  heyes
 *   add more xpm support
 *
 *   Revision 1.7  1997/07/22 12:16:27  heyes
 *   need to debug on solaris
 *
 *   Revision 1.6  1997/07/09 13:03:31  heyes
 *   back to normal
 *
 *   Revision 1.5  1997/07/08 15:30:29  heyes
 *   add stuff
 *
 *   Revision 1.4  1997/06/20 16:59:49  heyes
 *   clean up GUI!
 *
 *   Revision 1.3  1996/11/27 15:05:06  chen
 *   change configuration and remove RCS from icon list
 *
 *   Revision 1.2  1996/11/13 14:55:41  chen
 *   allow different readout list in different configuration
 *
 *   Revision 1.1.1.2  1996/11/05 17:45:05  chen
 *   coda source
 *
 *	  
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <time.h>
#include <sys/time.h>
#include <sys/timeb.h>

#include <X11/Intrinsic.h>
#include <X11/StringDefs.h>
#include <Xm/Xm.h>

#include "Editor.h"
#include "Editor_database.h"
#include "Editor_graph.h"
#include "Editor_misc.h"
#include "Editor_xmisc.h"
#include "Editor_menu.h"


#define DEBUG

int main_is_codaedit = 0;

/* global file and debugger number */
int outputFileNum = 0;
int codaFileNum = 0;
int debuggerNum = 0;
int ddNum = 0;

/*********************************************************************************
 *      static ipPort *findInputFromPort(graph, input, error)                    *
 * Description:                                                                  *
 *     Find from port coresponding to this input id                              *
 *     This routine must be called after draw components has been constructed    *
 *     error code 0 means success                                                *
 ********************************************************************************/
static ipPort *
findInputFromPort(XcodaEditorGraph* graph, 
				  IoId* input, 
				  int*  error)
{
  compList *p;
  drawComp *tdc;
  int      i;
  ipPort   *from_port;
  
  for(p = graph->comp_list_head->next; p != graph->comp_list_tail; p = p->next)
  {
    tdc = p->draw_comp;
    if(strcmp(tdc->comp.comp_name, input->comp_name) == 0) break;
  }
      
  if(p == graph->comp_list_tail)
  {
    printf("findInputFromPort error 1\n");
    *error = 1;
    return (ipPort *)NULL;
  }

  for(i=0; i<tdc->num_ports; i++)
  {
    if(strcmp(input->port_name, tdc->ip_port[i].ip_addr)==0) break;
  }

  if(i >= tdc->num_ports)
  {
    printf("findInputFromPort error 2 (i=%d tdc->num_ports=%d)\n",i,tdc->num_ports);
    *error = 1;
    return (ipPort *)NULL;
  }

  from_port = &(tdc->ip_port[i]);
  *error = 0;

  return from_port;
}

/*********************************************************************************
 *   static ipPort *findInputToPort(graph, from_port, to_comp cinfo, num_cinfos) *
 * Description:                                                                  *
 *    Find out To port corresponding to this from port and to 'comp'             *
 *    This tourine must be called after findInputFromPort()                      *
 *    which constructs from_port                                                 *
 ********************************************************************************/
static ipPort *
findInputToPort(XcodaEditorGraph* graph, 
				IoId*             output,
				int *error)
{
  compList *p;
  drawComp *tdc;
  int      i;
  ipPort   *to_port;
  
  for(p = graph->comp_list_head->next; p != graph->comp_list_tail; p = p->next){
    tdc = p->draw_comp;
    if(strcmp(tdc->comp.comp_name, output->comp_name) == 0)
      break;
  }      
  if(p == graph->comp_list_tail){
    *error = 1;
    return (ipPort *)NULL;
  }
  for(i=0;i<tdc->num_ports;i++){
    if(strcmp(output->port_name, tdc->ip_port[i].ip_addr)==0)
      break;
  }
  if(i >= tdc->num_ports){
    *error = 1;
    return (ipPort *)NULL;
  }
  to_port = &(tdc->ip_port[i]);
  *error = 0;
  return to_port;
}

/*********************************************************************************
 *      static  void *createArcsFromCinfos(graph, cinfo, num_cinfos)             *
 * Description:                                                                  *
 *      Create Arc Objects from configuration components                         *
 *********************************************************************************/
static void
createArcsFromCinfos(XcodaEditorGraph* graph, 
				 ConfigInfo** cinfo, 
				 int num_cinfos, 
				 int* error)
{
  Arc      *arc, *ret_arc;
  ipPort   *to_port,*from_port;
  drawComp *dc, *tdc;
  compList *p;
  int      i, j, k, m;
  IoId     *io;

  *error = 0;

  if(graph->comp_list_head->next == graph->comp_list_tail) return;

  for(i = 0;i < num_cinfos; i++)
  {
    for(p = graph->comp_list_head->next; p != graph->comp_list_tail; p = p->next)
    {
      dc = p->draw_comp;
      if(strcmp(dc->comp.comp_name, cinfo[i]->comp_name) == 0) break;
    }
    if( p == graph->comp_list_tail)
    {
      printf("createArcsFromCinfos error 1\n");
      *error = 1;
      return;
    }
    for(j = 0;j < cinfo[i]->num_inputs;j++) /* for each inputs */
	{
      from_port = findInputFromPort (graph, cinfo[i]->inputs[j], error);
      if(*error != 0)
	  {
        printf("createArcsFromCinfos error 2\n");
        return;
	  }

      /* find right config info corresponding to the from port */
      for(k = 0; k < num_cinfos; k++)
      {
	    if(strcmp(from_port->comp_ptr->comp_name,cinfo[k]->comp_name) == 0) break;
      }
      if(k >= num_cinfos)
      {
        printf("createArcsFromCinfos error 3\n");
	    *error = 1;
	    return;
      }

      for (m = 0; m < cinfo[k]->num_outputs; m++)
      {
	    to_port   = findInputToPort(graph, cinfo[k]->outputs[m], error);
	    if(*error != 0)
		{
          printf("createArcsFromCinfos error 4\n");
          return;
		}
	    if((ret_arc = XcodaEditorGetArcBetweenPorts(graph, to_port, from_port)) == NULL)
        {
	  arc = (Arc *)calloc(1,sizeof(Arc));
	      if(arc == NULL)
          {
            fprintf(stderr, "Cannot allocate memory for new Arc.\n");
	        exit(1);
	      }

	      arc->type = IP_CONNECTION;
	      arc->selected = 0;
	      arc->from_row = from_port->row;
	      arc->from_col = from_port->col;
	      arc->to_row = to_port->row;
	      arc->to_col = to_port->col;
	      arc->from = from_port;
	      arc->to = to_port;
	      setup_arc_func(arc);
	      update_arc_geometry(arc, from_port, to_port);
	      insertArcToWholeArcList(graph, arc);
	    }
      }
    }
  }
}


/*********************************************************************************
 *      static void findDefaultDrawCompPosition(graph, dc, row, col)             *
 * Description:                                                                  *
 *    Find out default draw component position on the panel                      *
 *    Simple Algorithm: TRIG Will be in the first column                         *
 *                      ROC will be in 3rd column                                *
 *                      EB  will be in 5th column                                *
 *                      ANA will be in 7th column                                *
 *    Each class objects will be separated by 2 rows                             *
 *********************************************************************************/
#if defined (__STDC__)
static void findDefaultDrawCompPosition(XcodaEditorGraph* graph, 
					drawComp* dc, 
					int* row, 
					int* col)
#else
static void findDefaultDrawCompPosition(graph, dc, row, col)
     XcodaEditorGraph *graph;
     drawComp         *dc;
     int              *row, *col;
#endif
{
  compList *p;
  drawComp *draw_comp;
  int      max_row = 1;

  if(graph->comp_list_head->next == graph->comp_list_tail)
  {
    if(dc->comp.type == CODA_TRIG)
    {
      *row = 3;
      *col = 1;
    }
    else if(dc->comp.type == CODA_ROC)
    {
      *row = 3;
      *col = 3;
    }
    else if(dc->comp.type == CODA_EB)
    {
      *row = 3;
      *col = 5;
    }
    else
    {
      *row = 3;
      *col = 10;
    }
  }
  else
  {
    for(p = graph->comp_list_head->next; p != graph->comp_list_tail; p = p->next)
    {
      if(p->draw_comp->comp.type == dc->comp.type)
      {
	    if(p->draw_comp->row > max_row)
	      max_row = p->draw_comp->row + p->draw_comp->num_row;
      }
    }
    *row = max_row + 2;
    if(dc->comp.type == CODA_TRIG)
      *col = 1;
    else if(dc->comp.type == CODA_ROC)
      *col = 3;
    else if(dc->comp.type == CODA_EB)
      *col = 5;
    else
      *col = 10;
  }
}

/**********************************************************************************
 *      static drawComp *createDrawCompFromRcnetComp(graph, rc)                   *
 * Description:                                                                   *
 *      Create graph draw component from rcNetwork component                      *
 *********************************************************************************/
static drawComp *
createDrawCompFromRcnetComp(XcodaEditorGraph* graph, rcNetComp* rc, ConfigInfo* cinfo)
{
  drawComp *p;
  daqComp  *daq;
  int      i;
  int      xx, yy;
  int      wd, ht;
  int      row, col, abs_col, abs_row;
  ipPort   *port;

#ifdef DEBUG
  printf("createDrawCompFromRcnetComp reached\n");
#endif

  p = (drawComp *)calloc(1, sizeof(drawComp));
  if(p == NULL)
  {
    fprintf(stderr,"Cannot allocate memory for drawComp object!!!\n");
    exit(1);
  }

  setup_drawcomp_func(p); /* setup functions for this draw comp */

  daq = &(rc->daq);
  daq->status = 0;
  p->comp.comp_name = strsave(daq->comp_name);
  p->comp.type = daq->type;  //sergey !!!
  if ( p->comp.type == CODA_NONE)
  {
    p->comp.node_name = strsave("none");
  }
  else
  {
    p->comp.node_name = strsave(daq->node_name);
  }

  p->comp.id_num = daq->id_num; 
  if (daq->cmd != 0)                                 //CMD
    p->comp.cmd = strsave(daq->cmd);                 //CMD   //CMD
  else
    p->comp.cmd = (char *)0;                         //CMD

#ifdef DEBUG
  printf("createDrawCompFromRcnetComp: p->comp.cmd=%s\n",p->comp.cmd);
#endif
  
  p->comp.type = daq->type;
  p->selected = 0;
  /* if cinfo->scrips == 0, the following return 0 */
  p->scripts = duplicateCodaScriptList (cinfo->scripts);

  if(daq->code[0] != NULL)
    p->comp.code[0] = strsave(daq->code[0]);
  else
    p->comp.code[0] = (char *)NULL;

  if(daq->code[1] != NULL)
    p->comp.code[1] = strsave(daq->code[1]);
  else
    p->comp.code[1] = (char *)NULL;

  if(daq->code[2] != NULL)
    p->comp.code[2] = strsave(daq->code[2]);
  else
    p->comp.code[2] = (char *)NULL;

  if(daq->code[3] != NULL)
    p->comp.code[3] = strsave(daq->code[3]);
  else
    p->comp.code[3] = (char *)NULL;
  
  p->editable = 0;

  if (cinfo->row == -1 && cinfo->col == -1)
  {
    findDefaultDrawCompPosition(graph, p, &row, &col);
  }
  else
  {
    row = cinfo->row;
    col = cinfo->col;
  }
  p->row = row;
  p->col = col;
  abs_row = row - sw_geometry.zoomyoff;
  abs_col = col - sw_geometry.zoomxoff;
  p->x = (abs_col-1)*(sw_geometry.cell_wd*sw_geometry.zoomscale);
  p->y = (abs_row-1)*(sw_geometry.cell_ht*sw_geometry.zoomscale);
  p->width = sw_geometry.cell_wd*sw_geometry.zoomscale;
  p->height = sw_geometry.cell_ht*sw_geometry.zoomscale;
  p->num_row = rc->num_ports;
  p->num_col = 1;
  
  p->num_ports = rc->num_ports;
  for(i=0;i<MAX_NUM_PORTS;i++)
  {
    port = &(p->ip_port[i]);
    port->index = i;
    port->left_selected = 0;
    port->right_selected = 0;
    port->comp_ptr = &(p->comp);

    if(i < p->num_ports)
      port->ip_addr = strsave(rc->port_name[i]);
    else
      port->ip_addr = (char *)NULL;

    port->left_x = p->x;
    port->left_y = p->y + i*p->height + 3*p->height/8.0;
    port->right_x = p->x + p->width*7/8.0;
    port->right_y = port->left_y;
    port->row = p->row + i;
    port->col = p->col;
    port->width = p->width/8.0;
    port->height = p->height/4.0;

    setup_ipport_func(port);
  }
  return p;
}

/**********************************************************************************
 *      static drawComp *createExtraDrawCompFromCinfo(graph, cinfo, type)         *
 * Description:                                                                   *
 *      Create extra graph draw component (debug file) from config info           *
 *********************************************************************************/
static drawComp *
createExtraDrawCompFromCinfo(XcodaEditorGraph* graph, ConfigInfo* cinfo, int type)
{
  drawComp *p;
  daqComp  *daq;
  int      i;
  int      xx, yy;
  int      wd, ht;
  int      row, col, abs_col, abs_row;
  ipPort   *port;
  char     hname[80];
#ifdef DEBUG
  printf("Editor_converter::createExtraDrawCompFromCinfo reached\n");
#endif
  if (gethostname (hname, sizeof (hname)) != 0) strcpy (hname, "unknown");
  
  p = (drawComp *)calloc(1,sizeof(drawComp));
  if(p == NULL)
  {
    fprintf(stderr,"Cannot allocate memory for drawComp object!!!\n");
    exit(1);
  }
  setup_drawcomp_func(p); /* setup functions for this draw comp */

  p->comp.comp_name = strsave(cinfo->comp_name);
  if ( p->comp.type == CODA_NONE)
  {
    p->comp.node_name = strsave("none");
  }
  else
  {
    p->comp.node_name = strsave(hname);
  }
  p->comp.id_num = 0;
  p->comp.cmd = strsave("N/A");                                  //CMD
  p->comp.type = type;
  p->comp.status = 0;
  p->selected = 0;

  /* if cinfo->scrips == 0, the following return 0 */
  p->scripts = duplicateCodaScriptList (cinfo->scripts);

  /* code[] contains 'code' field from config table, for file it is '{filename} {CODA}' */
  if(cinfo->code[0])
  {
    char *config = currentConfigTable();
    if (config)
	{
      /* sergey: now it is done already when config was saved (see XcodaEditorWriteToConfig), will not harm through ... */
#ifdef DEBUG
      printf("Editor_converter:insertValToOptionTable(%s,%s,%s)\n",config,"dataFile",cinfo->code[0]);
#endif
      insertValToOptionTable (config,"dataFile",cinfo->code[0]);
	}
    p->comp.code[0] = strsave(cinfo->code[0]);
  }
  else
  {
    p->comp.code[0] = (char *)NULL;
  }

  if (cinfo->code[1])
    p->comp.code[1] = strsave(cinfo->code[1]);
  else
    p->comp.code[1] = (char *)NULL;

  if (cinfo->code[2])
    p->comp.code[2] = strsave(cinfo->code[2]);
  else
    p->comp.code[2] = (char *)NULL;

  if (cinfo->code[3])
    p->comp.code[3] = strsave(cinfo->code[3]);
  else
    p->comp.code[3] = (char *)NULL;
  
#ifdef DEBUG
  printf("Editor_converter::createExtraDrawCompFromCinfo: code >%s< >%s< >%s< >%s<\n",p->comp.code[0],p->comp.code[1],p->comp.code[2],p->comp.code[3]);
#endif

  p->editable = 0;
  if (cinfo->row == -1 && cinfo->col == -1)
  {
    findDefaultDrawCompPosition(graph, p, &row, &col);
  }
  else
  {
    row = cinfo->row;
    col = cinfo->col;
  }

  p->row = row;
  p->col = col;
  abs_row = row - sw_geometry.zoomyoff;
  abs_col = col - sw_geometry.zoomxoff;
  p->x = (abs_col-1)*(sw_geometry.cell_wd*sw_geometry.zoomscale);
  p->y = (abs_row-1)*(sw_geometry.cell_ht*sw_geometry.zoomscale);
  p->width = sw_geometry.cell_wd*sw_geometry.zoomscale;
  p->height = sw_geometry.cell_ht*sw_geometry.zoomscale;
  p->num_row = 1;
  p->num_col = 1;
  
  p->num_ports = 1;
  for(i=0; i<MAX_NUM_PORTS; i++)
  {
    port = &(p->ip_port[i]);
    port->index = i;
    port->left_selected = 0;
    port->right_selected = 0;
    port->comp_ptr = &(p->comp);
    if(i < p->num_ports)
      port->ip_addr = strsave(hname);
    else
      port->ip_addr = (char *)NULL;
    port->left_x = p->x;
    port->left_y = p->y + i*p->height + 3*p->height/8.0;
    port->right_x = p->x + 7*p->width/8.0;
    port->right_y = port->left_y;
    port->row = p->row + i;
    port->col = p->col;
    port->width = p->width/8.0;
    port->height = p->height/4.0;
    setup_ipport_func(port);
  }

  return(p);
}

/*******************ConfigInfo related routines******************/

/*********************************************************************
 *          IoId *newIoId (void)                                     *
 * Description:                                                      *
 *      Create new IoId structure                                    *
 ********************************************************************/
#if defined (__STDC__)
IoId *newIoId (void)
#else
IoId *newIoId ()
#endif
{
  IoId *newId = (IoId *)calloc (1,sizeof (IoId));
  if (newId == NULL){
    fprintf (stderr, "Cannot allocated IoId structure \n");
    exit (1);
  }
  newId->comp_name = 0;
  newId->port_name = 0;
  return newId;
}

#if defined (__STDC__)
void freeIoId (IoId* id)
#else
void freeIoId (id)
     IoId* id;
#endif
{
  if (id->comp_name)
    free (id->comp_name);
  if (id->port_name)
    free (id->port_name);
}

#if defined (__STDC__)
static void updateIoIdInfo (IoId* id, char* buffer)
#else
static void updateIoIdInfo (id, buffer)
     IoId* id;
     char* buffer;  /* buffer in the form name:host */
#endif
{
  char *p, *q;
  char name[64], node[64];
  char hname[80];
  int  num = 0;

  if (gethostname (hname, sizeof (hname)) != 0)
    strcpy (hname, "unknown");

  p = buffer;
  q = name;
  if (strchr (buffer, ':') != 0) {
    while (*p != ':') {
      *q = *p;
      q++; p++;
    }
    *q = '\0';
    p++;
  
    strncpy (node, p, sizeof (node));
    
    id->comp_name = strsave (name);
    id->port_name = strsave (node);
  }
  else {  /* FILE and DEBUG cases */
    id->comp_name = strsave (buffer);
    id->port_name = strsave (hname);
    if (strstr (buffer, "coda") != 0) { /* coda file */
      p = buffer;
      /* buffer must be in the form coda_file_3 */
      p += (strlen ("coda") + 1); 
      num = atoi (p);
      if (num > codaFileNum)
	codaFileNum = num + 1;
    }
    else {
      if (strstr (buffer, "file") != 0) {  /* binary file situation */
	p = buffer;
	p += (strlen ("file") + 1);    /* buffer must be in the form file_3 */
	num = atoi (p);
	if (num > outputFileNum)
	  outputFileNum = num + 1;
      }
      if (strstr (buffer, "debugger") != 0) { /* coda debug case */
	p = buffer;
	p += (strlen ("debugger") + 1);
	num = atoi (p);
	if (num > debuggerNum)
	  debuggerNum = num + 1;
      }
    }
  }
}

/*******************************************************************
 *          ConfigInfo *newConfigInfo (void)                       *
 * Description:                                                    *
 *      Create a new ConfigInfo structure                          *
 ******************************************************************/
#if defined (__STDC__)
ConfigInfo *newConfigInfo (void)
#else
ConfigInfo *newConfigInfo ()
#endif
{
  ConfigInfo *cinfo = (ConfigInfo *)calloc (1,sizeof (ConfigInfo));
  if (cinfo == NULL) {
    fprintf (stderr, "Cannot allocate memory for ConfigInfo \n");
    exit (1);
  }
  cinfo->comp_name = 0;
  cinfo->inputs = 0;
  cinfo->num_inputs = 0;
  cinfo->outputs = 0;
  cinfo->num_outputs = 0;
  cinfo->code[0] = 0;
  cinfo->code[1] = 0;
  cinfo->code[2] = 0;
  cinfo->code[3] = 0;
  cinfo->scripts = 0;
  cinfo->row = 0;
  cinfo->col = 0;

  return cinfo;
}


void setConfigInfoName (ConfigInfo* cinfo, char* name) 
{
  cinfo->comp_name = strsave (name);
}

/*sergey: new function*/
void
setConfigInfoCmd (ConfigInfo* cinfo, char* cmd) 
{
  cinfo->comp_cmd = strsave (cmd);
#ifdef DEBUG
  printf("setConfigInfoCmd: cinfo->comp_cmd=%s\n",cinfo->comp_cmd);
#endif
}

/*sergey: new function*/
void
setConfigInfoType (ConfigInfo* cinfo, char* type) 
{
  cinfo->comp_type = strsave (type);
}



/*sergey: new function, it fills char[MAX_NUM_ROLS] instead of ConfigInfo, so we can use parsing in other places;
  it does allocates memory for rols[] */
void
codeParser(char *rols[MAX_NUM_ROLS], char *code)
{
  char c[MAX_NUM_ROLS][1024];
  char *p = code;
  char *pc;
  int i, len;

  for (i = 0; i < MAX_NUM_ROLS; i++)
    rols[i] = 0;

  if (p == 0)
    return;

  len = strlen(code);
  if(len>1024)
  {
    printf("codeParser: array overflow is possible - exit\n");
    exit(0); 
  }
#ifdef DEBUG
  printf("codeParser: code >%s<, len=%d\n",code,len);
#endif

  for (i = 0; i < MAX_NUM_ROLS; i++)
  {
    while (*p != '{' && *p != '\0')
      p++;
    if (*p == '\0')
      break;

    p++;
    pc = c[i];
    while (*p != '}' && *p != '\0')
    {
      *pc = *p;
      pc++; p++;
    }
    *pc = '\0';
    if (!isEmptyLine (c[i]))
      rols[i] = strsave (c[i]);

    if (*p == '\0')
      break;
    p++;
  }

#ifdef DEBUG
  printf("codeParser: >%s< >%s< >%s< >%s<\n",rols[0],rols[1],rols[2],rols[3]);
#endif
}


void
setConfigInfoCode (ConfigInfo *cinfo, char *code)
{
  cinfo->code[0] = 0;
  cinfo->code[1] = 0;
  cinfo->code[2] = 0;
  cinfo->code[3] = 0;
  codeParser((char **)&cinfo->code[0], code);
}


void
setConfigInfoInputs (ConfigInfo *cinfo, char *buffer)
{

#define MAX_LEN_TOKEN 256

  char *p_buf, *p_token;
  char token[MAX_NUM_IOS][MAX_LEN_TOKEN];  
  int  max_len_token = MAX_LEN_TOKEN;
  int  token_count;

  int  num, i;

  if (!isEmptyLine (buffer) ) {
    p_buf = buffer;
    i = 0;
    token_count = 0;
    /* skip white spaces first */
    while (isspace (*p_buf)) {
      p_buf++;
    }

    while (*p_buf != '\0') {
      p_token = token[i];
      while ( !isspace (*p_buf) && 
	      *p_buf != '\0' ) {
	if (token_count < max_len_token) {
	  /* Copy a good character. */
	  *p_token = *p_buf;
	  p_buf++;
	  p_token++;
	  token_count++;
	} else {
	  /* This should never happen. */
	  fprintf(stderr, "String too long in cedit: line %d, file %s\n",
		  __LINE__, __FILE__);
	  fprintf(stderr, "Recompile cedit with MAX_LEN_TOKEN doubled.\n");
	}
      }

      *p_token = '\0';
      token_count = 0;
      i++;
      if (i >= MAX_NUM_IOS) {
	  fprintf(stderr, "Too many components in cedit: line %d, file %s\n",
		  __LINE__, __FILE__);
	  fprintf(stderr, "Recompile cedit with MAX_NUM_IOS increased.\n");
      }

      /* skip white space more */
      if (*p_buf != '\0')
	while (isspace (*p_buf))
	  p_buf++;
    }
    cinfo->num_inputs = i;

    if (i > 0) {
      cinfo->inputs = (IoId **)calloc (i,sizeof (IoId *));
    }
    for (i = 0; i < cinfo->num_inputs; i++) {
      cinfo->inputs[i] = newIoId ();
      updateIoIdInfo (cinfo->inputs[i], token[i]);
    }
  }
}

#if defined (__STDC__)
void setConfigInfoOutputs (ConfigInfo* cinfo, char* buffer)
#else
void setConfigInfoOutputs (cinfo, buffer)
     ConfigInfo* cinfo;
     char* buffer;
#endif
{
  char *p, *q;
  char token[MAX_NUM_IOS][MAX_LEN_TOKEN];  
  int  num, i;
  int  max_len_token = MAX_LEN_TOKEN;
  int  token_count;

  if (!isEmptyLine (buffer) ) {
    p = buffer;

    /* skip white spaces first */
    while (isspace (*p))
      p++;

    i = 0;
    token_count = 0;

    while (*p != '\0') {
      q = token[i];
      while (!isspace (*p) && *p != '\0') {
	if (token_count < max_len_token) {
	  *q = *p;
	  q++;
	  p++;
	  token_count++;
	} else {
	  /* This should never happen. */
	  fprintf(stderr, "String too long in cedit: line %d, file %s\n",
		  __LINE__, __FILE__);
	  fprintf(stderr, "Recompile cedit with MAX_LEN_TOKEN doubled.\n");
	}
      }
      *q = '\0';
      i++;
      token_count = 0;
      /* skip white space more */
      if (*p != '\0')
	while (isspace (*p))
	  p++;
    }
    cinfo->num_outputs = i;
    if (i > 0) 
      cinfo->outputs = (IoId **)calloc (i,sizeof (IoId *));
    for (i = 0; i < cinfo->num_outputs; i++) {
      cinfo->outputs[i] = newIoId ();
      updateIoIdInfo (cinfo->outputs[i], token[i]);
    }
  }
}

#if defined (__STDC__)
void setConfigInfoPosition (ConfigInfo* cinfo, int row, int col)
#else
void setConfigInfoPosition (cinfo, row, col)
     ConfigInfo* cinfo;
     int row, col;
#endif
{
  cinfo->row = row;
  cinfo->col = col;
}

#if defined (__STDC__)
void addScriptToConfigInfo (ConfigInfo* cinfo, char* state, char* script)
#else
void addScriptToConfigInfo (cinfo, state, script)
     ConfigInfo* cinfo;
     char*       state;
     char*       script;
#endif
{
  codaScript* p;

  if (cinfo->scripts == 0) 
    cinfo->scripts = newCodaScript (state, script);
  else 
    addScriptToList (cinfo->scripts, state, script);
}

#if defined (__STDC__)
int matchConfigInfo (ConfigInfo* cinfo, char* name)
#else
int matchConfigInfo (cinfo, name)
     ConfigInfo* cinfo;
     char* name;
#endif
{
  if (strcmp (cinfo->comp_name, name) == 0)
    return 1;
  return 0;
}
  

void
freeConfigInfo (ConfigInfo* cinfo)
{
  int i;
  
  if (cinfo->comp_name)
    free (cinfo->comp_name);

  if (cinfo->inputs) {
    for (i = 0; i < cinfo->num_inputs; i++)
      freeIoId (cinfo->inputs[i]);
    
    free (cinfo->inputs);
  }
  if (cinfo->outputs) {
    for (i = 0; i < cinfo->num_outputs; i++)
      freeIoId (cinfo->outputs[i]);
    free (cinfo->outputs);
  }

  if (cinfo->code[0])
    free (cinfo->code[0]);
  if (cinfo->code[1])
    free (cinfo->code[1]);
  if (cinfo->code[2])
    free (cinfo->code[2]);
  if (cinfo->code[3])
    free (cinfo->code[3]);

  if (cinfo->scripts)
    freeCodaScriptList (cinfo->scripts);

  free (cinfo);
}

/************************************************************************
 *        rcNetComp* newRcNetComp (void)                                *
 * Description:                                                         *
 *      Create a new rcNetComp with all initial value set               *
 ***********************************************************************/
rcNetComp*
newRcNetComp (void)
{
  rcNetComp* comp = (rcNetComp *)calloc (1,sizeof(rcNetComp));
  
  comp->daq.type = CODA_UNKNOWN;
  comp->daq.comp_name = 0;
  comp->daq.node_name = 0;
  comp->daq.id_num = -1;
  comp->daq.cmd = (char *)0;           //CMD
  comp->daq.status = 0;
  comp->daq.code[0] = 0;
  comp->daq.code[1] = 0;
  comp->daq.code[2] = 0;
  comp->daq.code[3] = 0;

  comp->port_name = (char **)calloc(MAX_NUM_PORTS,sizeof(char *));
  comp->num_ports  = 0;

  return comp;
}


/************************************************************************
 *        void  freeRcNetComp (rcNetComp* comp)                         *
 * Description:                                                         *
 *      Free a new rcNetComp with all initial value set                 *
 ***********************************************************************/
#if defined (__STDC__)
void freeRcNetComp (rcNetComp* comp)
#else
void freeRcNetComp (comp)
     rcNetComp* comp;
#endif
{
  int i = 0;

  free_daqcomp_res (&(comp->daq));
  if (comp->num_ports > 0) {
    for (i = 0; i < comp->num_ports; i++)
      free (comp->port_name[i]);
  }
  free (comp->port_name);
  comp->num_ports = 0;
  free (comp);
  comp = 0;
}

/*****************************************************************************
 *        void  setRcNetComp (rcNetComp* comp, char* name, int id,           *
                              char* cmd, char* type, char* host, char* code) *
 * Description:                                                              *
 *      setup a rcNetComp with all initial value set                         *
 ****************************************************************************/
/*
 sergey: called from createRcNetCompsFromDbase() for every component in 'process' table, when 'codaedit' started;
         also,  createRcNetCompsFromDbase() called again for for every component in 'process' table when any config selected for the first time;
         it returns 'cmd' from process table's 'cmd' field, which is last used setting
         this is why in config 'Booting String:' field came from 'process/cmd', and not from 'config/cmd'
 */
void
setRcNetComp (rcNetComp* comp, 
	      char* name, 
	      int id, 
	      char* cmd, 
	      char* comp_type, 
	      char* host,
	      char* cmd0, 
	      char* comp_type0
	      )
{
  int res;

#ifdef DEBUG
  //printf("setRcNetComp reached, name=%s\n",name);
#endif
  
  comp->daq.comp_name = strsave (name);

  if (comp->daq.type == CODA_NONE)
  {
    comp->daq.node_name = strsave("none");
  }
  else
  {
    comp->daq.node_name = strsave (host);
  }

  comp->daq.id_num = id;

  if (cmd != 0)
    comp->daq.cmd = strsave (cmd);                             //CMD
  else
    comp->daq.cmd = (char *)0;                                 //CMD
#ifdef DEBUG
  //printf("setRcNetComp: comp->daq.cmd=%s\n",comp->daq.cmd);
#endif

  comp->daq.type = compTypeInt(comp_type); //convert component type from string to int
  
  comp->daq.status = 0;

  /* set initial port name */
  comp->num_ports = 1;
  comp->port_name[0] = strsave (host);

  /*
  if (cmd0 != 0)
    comp->daq.cmd0 = strsave (cmd0);
  else
    comp->daq.cmd0 = (char *)0;
  
  comp->daq.type0 = compTypeInt(comp_type0); //convert default component type from string to int
  */

}

/*******************Dynamic create/destruc a double array********/
#if defined (__STDC__)
static drawComp ***meshCreate(int m, int n)
#else
static drawComp ***meshCreate(m, n)
int m, n;  /* m is row number, n is column number */
#endif
{
  int      i, j;
  drawComp ***mesh = 0;

  mesh = (drawComp ***)calloc (m,sizeof(drawComp **));
  if (mesh == NULL){
    fprintf(stderr,"Cannot allocate memory for mesh\n");
    exit (1);
  }
  for (i = 0; i < m; i++){
    mesh[i] = (drawComp **)calloc(n,sizeof(drawComp *));
    if (mesh[i] == 0){
      fprintf(stderr,"Cannot allocate memory for mesh\n");
      exit (1);
    }
    for (j = 0; j < n; j++)
      mesh[i][j] = 0;
  }
  return mesh;
}

#if defined (__STDC__)
static void meshDestroy (drawComp*** mesh, 
			 int m, int n)
#else
static void meshDestroy (mesh, m, n)
drawComp ***mesh;
int m, n;
#endif
{
  int i, j;

  for (i = 0; i < m; i++)
    free (mesh[i]);
  free (mesh);
}

/***********************************************************
 *    void findNextComp (type, mesh, maxcol, maxrow)       *
 * Description:                                            *
 *    Find out the very next component than has the same   *
 *    type as the 'type'                                   *
 *    return 0: not found:                                 *
 ***********************************************************/
#if defined (__STDC__)
static char* findNextComp (int type, 
			   drawComp*** mesh, 
			   int m, 
			   int n, 
			   int maxcol, 
			   int maxrow)
#else
static char* findNextComp (type, mesh, m, n, maxcol, maxrow)
     int       type;
     drawComp*** mesh;
     int m, n;          /* current col, row number */
     int maxcol, maxrow;
#endif
{
  int i, j;
  drawComp* comp;
  daqComp*  daq;

  /* find the same type of component from the next row */
  for (i = m; i < maxcol; i++)
  {
    for (j = n + 1; j < maxrow; j++)
    {
      if (mesh[j][i] != 0)
      {      
	comp = mesh[j][i];
	daq = &(comp->comp);
	/* component must have outputs to be in the list */
	if (daq->type == type && compHasOutputs (comp))
	  return daq->comp_name;
      }
    }
  }
  return 0;
}


/***********************************************************
 *    int firstComp (type, mesh, maxcol, maxrow)           *
 * Description:                                            *
 *    find out wheather this component is the first one    *
 *    return 1: yes, return 0: no                          *
 ***********************************************************/
#if defined (__STDC__)
static int firstComp (int type, 
		      drawComp*** mesh, 
		      int m, 
		      int n)
#else
static int firstComp (type, mesh, m, n)
     int       type;
     drawComp*** mesh;
     int m, n;          /* current col, row number */
#endif
{
  int i, j;
  drawComp* comp;
  daqComp*  daq;

  /* find the same type of component from the next row */
  for (i = 0; i <= m; i++) {
    for (j = 0; j < n; j++) {
      if (mesh[j][i] != 0){      
	comp = mesh[j][i];
	daq = &(comp->comp);
	if (daq->type == type)
	  return 0;
      }
    }
  }
  return 1;
}

/***********************************************************
 *    void XcodaEditorWriteToConfig()                      *
 * Description:                                            *
 *    Write all infomation to configuration file           *
 ***********************************************************/
void
XcodaEditorWriteToConfig(char* config_name, XcodaEditorGraph* graph)
{
  ipPort   *port;
  daqComp  *daq;
  drawComp *comp;
  compList *p;
  char     inputStr[2048], outputStr[2048], code[2048];
  char     c[MAX_NUM_ROLS][500];
  char     **inputs, **outputs;
  char     *nextComp;
  int      i, j, m, n, num_inputs, num_outputs;
  int      fComp;
  int      maxrow, maxcol;
  drawComp ***mesh;
  int      err = 0;
  char     temp[1024];
  short order_num;

#ifdef DEBUG
  printf("Editor_converter::XcodaEditorWriteToConfig reached\n");
#endif

  if (isEmptyGraph (graph)) return;


  /* remove old position and configuration table */

  removeConfigTable(config_name);


  /* create new tables */

  if (createPositionTable(config_name) < 0)
  {
    sprintf (code, "Cannot create position table %s_pos\n", config_name);
    pop_error_message (code, sw_geometry.draw_area);
    return;
  }

  if (createConfigTable(config_name) < 0)
  {
    sprintf (code, "Cannot create config table %s_config\n", config_name);
    pop_error_message (code, sw_geometry.draw_area);
    return;
  }
 
  sprintf (temp, "%s_option", config_name);
  if (!isTableCreated (temp)) createOptionTable (config_name);
  
  createScriptTable (config_name);
  


  /* sort all these components according to their x and y coor  */
  /* Reason: the component sequesnce should go like top->bottom */
  /*         left->right, this way, it is easy to assign        */
  /*         to a perticular component                          */
  maxrow = maxcol = 0;
  for(p = graph->comp_list_head->next; p != graph->comp_list_tail; p=p->next)
  {
    comp = p->draw_comp;
    if (comp->row > maxrow) maxrow = comp->row;
    if (comp->col > maxcol) maxcol = comp->col;
  }
  mesh = meshCreate (maxrow, maxcol);
  
  for(p = graph->comp_list_head->next; p != graph->comp_list_tail; p=p->next)
  {
    comp = p->draw_comp;
    mesh[comp->row - 1][comp->col - 1] = comp;
  }

  /* write the configuration information to the database */
  order_num = 0;
  for (m = 0; m < maxcol; m++)
  {
    for (n = 0; n < maxrow ; n++)
    {
      if (mesh[n][m] != 0)
      {
        comp = mesh[n][m];
        daq = &(comp->comp);
	
#ifdef DEBUG
	printf("\nBBBBBBBBBBBBB XcodaEditorWriteToConfig: daq->type=%d\n\n",daq->type); //sergey: for new comp it is always 0 !!?? must come from createDrawComp ??
#endif
        /* update position table first */
        err = insertValToPosTable (config_name, daq->comp_name, n+1, m+1);

        /* update script table */
        err = insertValToScriptTable (config_name, daq->comp_name, comp->scripts);
	
        /******************************/
	/* update configuration table */
	inputs = XcodaEditorCompGetAllInputs(graph, comp, &num_inputs);
	if(num_inputs != 0)
        {
	  strcpy (inputStr, inputs[0]);
	  for(i = 1; i < num_inputs; i++)
          {
	    strcat (inputStr, " ");
	    strcat (inputStr,inputs[i]);
	  }
	}
	else
	{
	  strcpy (inputStr, "");
	}

	outputs = XcodaEditorCompGetAllOutputs(graph, comp, &num_outputs);
	if(num_outputs != 0)
        {
	  if (outputs[0]) strcpy (outputStr, outputs[0]);
	  for(i = 1; i < num_outputs; i++)
          {
	    strcat (outputStr, " ");
	    if (outputs[i]) strcat (outputStr,outputs[i]);
	  }
	}
	else
	{
	  strcpy (outputStr, "");
	}

	{
	  int last_code = -1;
	  for (i = 0; i < MAX_NUM_ROLS; i++)
	    if (daq->code[i]) last_code = i;

	  code[0] = '\0';
	  for (i = 0; i <= last_code; i++)
	  {
	    if (daq->code[i]) sprintf (c[i], "{%s}", daq->code[i]);
	    else              sprintf (c[i], "{}");
	    if (i > 0) strcat (code, " ");
	    strcat (code, c[i]);
	  }
	}





	
	//sergey: ????? do we need it ?
	
	/* find next the same type of component on the list */
	nextComp = findNextComp (daq->type, mesh, m, n, maxcol, maxrow);

	/* find whether this component is the first one */
	fComp = firstComp (daq->type, mesh, m, n);


	

	
	/* update the configuration table */
#ifdef DEBUG
	printf("###1 Editor_converter::XcodaEditorWriteToConfig:  daq->cmd=%s, daq->cmd0=%s \n",daq->cmd,daq->cmd0);    //CMD
        printf("Editor_converter::XcodaEditorWriteToConfig: insertValToConfigTable(%s,%s,%s,%s,%s)\n",config_name, daq->comp_name, code, inputStr, outputStr);
#endif
	/*sergey: 'order_num' and 'daq->cmd' added */
	err = insertValToConfigTable (config_name, daq->comp_name, code, inputStr, outputStr, nextComp, fComp, order_num, daq->cmd, daq->type);    //CMD
        order_num ++;	



	/* probably do not need it any more, since _option drop problem fixed ? */
	/* sergey: if name starts from "coda_", use daq->code[0] as filename to update _option table (assume coda_0 or coda_1 etc) */
        if(!strncmp(daq->comp_name,"coda_",5))
	{
#ifdef DEBUG
          printf("Editor_converter::XcodaEditorWriteToConfig:insertValToOptionTable(%s,%s,%s)\n",config_name,"dataFile",daq->code[0]);
#endif
          insertValToOptionTable (config_name,"dataFile",daq->code[0]);
	}



	/* free memories */
	if (num_inputs)
        {
	  for (i = 0; i < num_inputs; i++) free (inputs[i]);
	  free (inputs);
	}
	if (num_outputs)
        {
	  for (i = 0; i < num_outputs; i++) free (outputs[i]);
	  free (outputs);
	}
      }
    }
  }
  meshDestroy (mesh, maxrow, maxcol);

#ifdef DEBUG
  printf("XcodaEditorWriteToConfig: calling XcodaEditorSaveConfigOption()\n");
#endif
  /* save option information */
  XcodaEditorSaveConfigOption (config_name);

  if (err == -1) {
    pop_error_message ("Insert new values to database failed", 
		       sw_geometry.draw_area);
    return;
  }
  /* reset graph modified flag */
  graph->modified = 0;

}
    

/********************************************************
 *   void XcodaEditorWriteToRcnet()                     *
 * Description:                                         *
 *    updating rcNetwork file                           *
 *******************************************************/
void
XcodaEditorInsertAllComps (XcodaEditorGraph* graph)
{
  daqComp *daq;
  compList *p;

  /* insert all other regular components */
  for(p=graph->comp_list_head->next; p != graph->comp_list_tail; p = p->next)
  {
    daq = &(p->draw_comp->comp); 
    if (daq->type != CODA_DEBUG && daq->type != CODA_FILE && daq->type != CODA_CODAFILE)
    {
#ifdef DEBUG
      printf("calling updateDaqCompToProcTable or insertDaqCompToProcTable 1\n");
#endif
      if (isDaqCompInProcTable (daq->comp_name)) updateDaqCompToProcTable(daq);
      else                                       insertDaqCompToProcTable(daq);
    }
  }
}
  
/*****************************************************************
 *     int getConfigurationInfo(char* config, configInfo** info, *
 *                              int *numCinfos)                  *
 * Description:                                                  *
 *     get configuration information from a config file          *
 *     return 0: success, return -1: failure                     *
 *     callers have full control of memory of info               *
 ****************************************************************/

int getConfigurationInfo (char* config, ConfigInfo** cinfo, int* num)
{
#ifdef DEBUG
  printf("getConfigurationInfo reached\n");
#endif
  
  return retrieveConfigInfoFromDbase (config, cinfo, num);
}

/**********************************************************************
 *      static void updateCompAuxInfo(cinfo, num_cinfo, comp)         *
 * Description:                                                       *
 *     Fill out information about component's code, user_string,      *
 *     port names etc                                                 *
 *********************************************************************/
static void
updateCompAuxInfo(ConfigInfo** cinfo, int num_cinfo, rcNetComp* comp)
{
  int        i, j, k;
  daqComp    *daq = &(comp->daq);
  IoId       *io;
  daq->status = 0;

#ifdef DEBUG
  printf("updateCompAuxInfo reached\n");fflush(stdout);
#endif
  
  /* update code and user_string first */
  for(i=0; i<num_cinfo; i++)
  {
#ifdef DEBUG
    //sergey: prints a lot ... need to check ...
    //printf(">> updateCompAuxInfo[%d] 1>%s<\n",i,daq->comp_name);fflush(stdout);
    //printf(">> updateCompAuxInfo[%d] 2>%s<\n",i,cinfo[i]->comp_name);fflush(stdout);
#endif

    if(strcmp(daq->comp_name, cinfo[i]->comp_name)==0)
    {
      if(daq->code[0] != NULL) free(daq->code[0]);
      if(cinfo[i]->code[0] != NULL)
      {
	daq->code[0] = strsave(cinfo[i]->code[0]);
      }

      if(daq->code[1] != NULL) free(daq->code[1]);
      if(cinfo[i]->code[1] != NULL)
      {
	daq->code[1] = strsave(cinfo[i]->code[1]);
      }

      if(daq->code[2] != NULL) free(daq->code[2]);
      daq->code[2] = NULL;
      if(cinfo[i]->code[2] != NULL)
      {
	daq->code[2] = strsave(cinfo[i]->code[2]);
      }

      if(daq->code[3] != NULL) free(daq->code[3]);
      daq->code[3] = NULL;
      if(cinfo[i]->code[3] != NULL)
      {
	daq->code[3] = strsave(cinfo[i]->code[3]);
      }
      else if( (daq->type == CODA_ROC || daq->type == CODA_TRIG || daq->type == CODA_TSROC) &&
               daq->code[2] != NULL &&
               ( !strcmp(daq->code[2],"TSROC") || !strcmp(daq->code[2],"TS") || !strcmp(daq->code[2],"ROC") ) )
      {
	/* migrate legacy 3-field ROC/TS/TSROC code where Type was stored in code[2] */
	daq->code[3] = daq->code[2];
	daq->code[2] = NULL;
      }

      /* if config table has a non-empty 'type' column, use it for daq->type and daq->code[3] (ROC/TS/TSROC) */
      if(cinfo[i]->comp_type != NULL && !isEmptyLine(cinfo[i]->comp_type))
      {
        int cfg_type = compTypeInt(cinfo[i]->comp_type);
        if(cfg_type == CODA_ROC || cfg_type == CODA_TRIG || cfg_type == CODA_TSROC)
        {
          if(daq->code[3] != NULL) free(daq->code[3]);
          daq->code[3] = strsave(cinfo[i]->comp_type);
          daq->type = cfg_type;
        }
      }
      else if(daq->code[3] != NULL)
      {
	/*sergey: update 'daq->type' in according to config info, if specified*/
#ifdef DEBUG
        printf("updateCompAuxInfo: CURRENT daq->type = %d\n",daq->type);
#endif
        if( !strncmp(daq->code[3],"TSROC",5) )    daq->type = CODA_TSROC;
        else if( !strncmp(daq->code[3],"TS",2) )  daq->type = CODA_TRIG;
        else if( !strncmp(daq->code[3],"ROC",3) ) daq->type = CODA_ROC;
#ifdef DEBUG
        printf("updateCompAuxInfo: SET daq->type = %d\n",daq->type);
#endif
	/*sergey*/
      }

      
      /*sergey*/
      /*here daq->cmd came from process table, cinfo[i]->comp_cmd came from config table, we use the one from config (!?)*/
      if(cinfo[i]->comp_cmd != NULL)
      {
#ifdef DEBUG
        printf("updateCompAuxInfo: cinfo[%d]->comp_name=%s, comp_cmd=%s (daq->cmd=%s)\n",i,cinfo[i]->comp_name,cinfo[i]->comp_cmd,daq->cmd);
#endif
	daq->cmd = strsave(cinfo[i]->comp_cmd);
      }
      /*sergey*/
      
      break;
    }
  }

  /* update port name and num_port here */
  for(i = 0; i < num_cinfo; i++)
  {
    for(j = 0; j < cinfo[i]->num_inputs; j++)
    {
      io = cinfo[i]->inputs[j];
      if(strcmp(daq->comp_name,io->comp_name) == 0)
      {
	for(k=0;k<comp->num_ports;k++)
        {
	  if(strcmp(comp->port_name[k],io->port_name) == 0) break;
	}
	if(k >= comp->num_ports)
        {
	  comp->port_name[k] = strsave(io->port_name);
	  comp->num_ports = comp->num_ports + 1;
	}
      }
    }
    for(j=0; j<cinfo[i]->num_outputs; j++)
    {
      io = cinfo[i]->outputs[j];
      if(strcmp(daq->comp_name,io->comp_name) == 0)
      {
	for(k=0;k<comp->num_ports;k++)
        {
	  if(strcmp(comp->port_name[k],io->port_name) == 0) break;
	}
	if (k >= comp->num_ports)
        {
	  comp->port_name[k] = strsave(io->port_name);
	  comp->num_ports = comp->num_ports + 1;
	}
      }
    }
  }

}    


/************************************************************************
 *           int constructRcnetComps(rcNetComp** comp, int* num)        *
 * Description:                                                         *
 *     construct network component from database                        *
 *     Callers have full control of comp[i] if return success           *
 *     return 0: success. return -1: error                              *
 ***********************************************************************/
int
constructRcnetComps(rcNetComp** comps, int* num)
{
  char* configs[EDITOR_MAX_CONFIGS];
  int  numConfigFiles = 0;
  int  i, j;
  ConfigInfo* cinfo[MAX_NUM_COMPS];
  int  num_cinfo;

#ifdef DEBUG
  printf("constructRcnetComps reached\n");
#endif
  
#ifdef DEBUG
  printf("constructRcnetComps: calling createRcNetCompsFromDbase() to get all components from 'process' table\n");
#endif
  if (createRcNetCompsFromDbase (comps, num) < 0)
  {
    printf("Editor_converter::constructRcnetComps error 1\n");
    return -1;
  }

#ifdef DEBUG
  printf("constructRcnetComps: createRcNetCompsFromDbase() executed\n");
#endif

  /*  if (listAllConfigs (configs, &numConfigFiles) < 0)
    return -1;

  for (i = 0; i < numConfigFiles; i++) {
    if (getConfigurationInfo(configs[i], cinfo, &num_cinfo) == -1) {
      for(j = 0;j < *num; j++)
	free(comps[j]);
      comps = (rcNetComp **)NULL;
      *num = 0;
      return -1;
    }
    for(j = 0; j< *num; j++)
      updateCompAuxInfo(cinfo, num_cinfo, comps[j]);

    for(j=0;j<num_cinfo;j++)
      freeConfigInfo(cinfo[j]);
  }*/
  return 0;
}




/*!!! BASIC CALL FROM runcontrol !!!*/

/************************************************************************
 *           int constructRcnetCompsWithConfig (char* configname,       *
 *                                   rcNetComp** comp, int* num)        *
 * Description:                                                         *
 *     construct network component from database with configname        *
 *     Callers have full control of comp[i] if return success           *
 *     return 0: success. return -1: error                              *
 ***********************************************************************/
int
constructRcnetCompsWithConfig (char* config, rcNetComp** comps, int* num, ConfigInfo** cinfos, int* num_cinfo)
{
  int  i, j;

#ifdef DEBUG
  printf("constructRcnetCompsWithConfig reached\n");
#endif

  
  /* sergey: get all components information from 'process' table */
  if (createRcNetCompsFromDbase (comps, num) < 0)
  {
    printf("Editor_converter::constructRcnetCompsWithConfig error 1\n");
    return(-1);
  }

  
  /* sergey: get component information from 'config' table */
  if (getConfigurationInfo(config, cinfos, num_cinfo) == -1)
  {
    for(j = 0; j < *num; j++) free(comps[j]);
    comps = (rcNetComp **)NULL;
    *num = 0;
    cinfos = (ConfigInfo **)NULL;
    *num_cinfo = 0;
    return(-1);
  }


#ifdef DEBUG
  printf("constructRcnetCompsWithConfig ----- config table: first name >%s<\n",cinfos[0]->comp_name);
#endif

  
  /* NOTE: if called from runcontrol, 'setCompInuseField(daq->comp_name, 0)' sets 'inuse' field in 'process' table to 0,
      after that 'netComponent::configure' will try to connect until connection works, it allows
      to make sure component has been started;
     WE DO NOT DO IT IF RUNNING standalone codaedit program, otherwise it will interfere with daq who rely on  'inuse' field !!!
  */
  
  if(main_is_codaedit!=1)
  {
    for(i = 0; i < *num_cinfo; i++) /* loop over all components from 'config' table */
    {
      for(j = 0; j < *num; j++) /* loop over all components retrieved from 'process' table */
      {
        daqComp *daq = &(comps[j]->daq);

#ifdef DEBUG
	printf("constructRcnetCompsWithConfig: cinfos[i]->comp_name=%s, cinfos[i]->comp_cmd=%s\n",cinfos[i]->comp_name,cinfos[i]->comp_cmd);
#endif
	
        if(!strcmp(daq->comp_name, cinfos[i]->comp_name))
        {
          setCompInuseField(daq->comp_name, 0);
        }
        else
        {
	  ;
        }
      }
    }
  }


  /*sergey: IMPORTANT CHANGE: updateCompAuxInfo() replaces info obtained in 'createRcNetCompsFromDbase' from 'process' table,
                              by the info from 'config' (like type, etc), and update 'process' table */

  for(j = 0; j< *num; j++)
  {
    daqComp *daq = &(comps[j]->daq); //from 'process' table, it has both 'type' and 'type0', 'cmd' and 'cmd0'
    
    updateCompAuxInfo(cinfos, *num_cinfo, comps[j]);

    /*update 'process' table with components info from currently used 'config'*/
    for(i=0; i<*num_cinfo; i++)
    {
      if(strcmp(daq->comp_name, cinfos[i]->comp_name)==0)
      {
        if (daq->type != CODA_DEBUG && daq->type != CODA_FILE && daq->type != CODA_CODAFILE)
        {
          //printf("calling updateDaqCompToProcTable or insertDaqCompToProcTable 2 (daq->type=%d, daq->type0=%d)\n",daq->type,daq->type0);some not defined
          if (isDaqCompInProcTable (daq->comp_name)) updateDaqCompToProcTable(daq);
          else                                       insertDaqCompToProcTable(daq);
        }
      }
    }

  }


#if 0 //seems do not need it
  /* sergey: get component information from 'process' table SECOND time, since we just updated it*/
  if (createRcNetCompsFromDbase (comps, num) < 0)
  {
    printf("Editor_converter::constructRcnetCompsWithConfig error 1\n");
    return(-1);
  }
#endif

  
  return(0);
}

  
/****************************************************************************
 *     void XcodaEditorConstructGraphFromConfig()                           *
 * Description:                                                             *
 *     Construct coda graph object from configuration file                  *
 *     This routine must be called after constructRcnetComps()              *
 *     and getConfigurationInfo()                                           *
 ***************************************************************************/
void
XcodaEditorConstructGraphFromConfig(XcodaEditorGraph* graph, 
				    rcNetComp** daq_list, 
				    int num_daqs, 
				    ConfigInfo** cinfo, 
				    int num_cinfos)
{
  rcNetComp *rc;
  drawComp  *dc;
  daqComp   *daq;
  ipPort    *port;
  Arc       *arc;
  int       i, j;
  int error = 0;
  
#ifdef DEBUG
  printf("Editor_converter::XcodaEditorConstructGraphFromConfig reached\n");
#endif

  for(i=0; i<num_cinfos; i++)
  {
    for(j=0; j<num_daqs; j++)
    {
      if(strcmp(cinfo[i]->comp_name, daq_list[j]->daq.comp_name) == 0) break;
    }

    if(j < num_daqs)
    {
      rc = daq_list[j];
      dc = createDrawCompFromRcnetComp(graph,rc, cinfo[i]);
    }
    else
    {
      /* draw data file component */
      if (strstr (cinfo[i]->comp_name, "coda") != 0)
      {
	dc = createExtraDrawCompFromCinfo (graph, cinfo[i], CODA_CODAFILE);
      }
      else
      {
	dc = createExtraDrawCompFromCinfo (graph, cinfo[i], CODA_FILE);
      }
    }

    insertNodeToCompList(graph, dc);
  }
  
  createArcsFromCinfos(graph,cinfo,num_cinfos, &error);
  if(error != 0)
    pop_error_message("Can't create graph, maybe no any connection lines are defined", 
		      sw_geometry.draw_area);

  /* reset modified flag */
  graph->modified = 0;
}


/*************************************************************************
 *              int compNotUsed(comp_name)                               *
 * Description:                                                          *
 *     Check whether a component with name 'comp_name' used in the       *
 *     rcDatabase or not                                                 *
 *     return 1: yes, 0: used                                            *
 ************************************************************************/
int
compNotUsed (char *comp_name)
{
  int i;

  if (compInConfigTables (comp_name))
    return 0;

  removeDaqCompFromProcTable (comp_name);
  return 1;
}

