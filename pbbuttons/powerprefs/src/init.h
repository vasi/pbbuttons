#ifndef INCLUDE_INIT_H
#define INCLUDE_INIT_H
/* ----------------------------------------------------------------------------
 * init.h
 * prototypes and definitions for init.c.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>

#define TAGBUFFERLEN	2048
#define TAGBUFFERINCR	512
#define TAGBUFFERMAX	16384

#ifdef HAVE_OLDLIBPBB
#  define E_NOMEM	23     /* support for older libpbb.a */
#endif

/* short options for optarg */
#define ARG_ALL			"hv"
#define ARG_HELP		'h'		/* no arg */
#define ARG_VERSION		'v'		/* no arg */

struct basedata {
	GtkWidget *mainwindow;		/* GtkWidget of main window */
	struct tagitem *taglist;      /* pointer to taglist buffer */
	char *strptr;				     /* pointer to string area in that buffer */
	int	bufferlen;		 		      /* length of tag & stringbuffer */
	struct GUIControlItem *GUIControl; /* tab to easily control the GUI */
	int GUIControlCount;
};

/* flag definitions for  GUIControlItem and GTItem */
#define GCF_RONLY	1<<0
#define GCF_ROOT	1<<1

struct GUIControlItem {
	long tag;
	GtkWidget *widget;
	long (*handler) ();
	int flags;
};

struct GTItem {
  long tag;
  char *widgetname;
  long (*handler)();
  int  flags;
};

/* prototypes */
int init_powerprefs(struct basedata *base);
int exit_powerprefs(struct basedata *base, int rc);
void signalhandler (int signum);
int install_sighandler();
int evaluate_args(int argc, char *argv[]);
int init_guicontrol (struct basedata *base);
void gui_finetuning (struct basedata *base);

#endif    /* INCLUDE_INIT_H */
