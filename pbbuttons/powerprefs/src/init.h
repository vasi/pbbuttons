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

#include <signal.h>
#include <gtk/gtk.h>

/* Standard gettext macros */
#ifdef ENABLE_NLS
#  include <libintl.h>
#  undef _
#  define _(String) dgettext (PACKAGE, String)
#  ifdef gettext_noop
#    define N_(String) gettext_noop (String)
#  else
#    define N_(String) (String)
#  endif
#else
#  define textdomain(String) (String)
#  define gettext(String) (String)
#  define dgettext(Domain,Message) (Message)
#  define dcgettext(Domain,Message,Type) (Message)
#  define bindtextdomain(Domain,Directory) (Domain)
#  define _(String) (String)
#  define N_(String) (String)
#endif

/* short options for optarg */
#define ARG_ALL			"hv"
#define ARG_HELP			'h'		/* no arg */
#define ARG_VERSION		'v'		/* no arg */

struct pbbflags {
	unsigned int nosleep:1;
	unsigned int ejectdelay:1;
	unsigned int snoozedelay:1;
	unsigned int mixerdelay:1;
	unsigned int blankscreen:1;
	unsigned int nodim:1;
	unsigned int :0;
};

struct init {
	char *prgname;		/* programname without any leading path */
	int msgport_client;		/* message port of the client */
	int msgport_server;		/* message port of the server */
	GtkWidget *window;		/* GtkWidget of main window */
	int tpmode;			/* trackpad mode */
	int kbdmode;			/* keyboard mode */
	int brightness_level;
	int volume_level;
	int mute;
	struct pbbflags pbbcnf;	/* pbbuttonsd configuration */
	char *errsource;		/* last  error source */
	int lasterrno;			/* last errno of file operations */
	int err;
};

/* prototypes */
int prg_init(struct init *md);
void signalhandler (int signum);
int install_sighandler();
int evaluate_args(struct init *md, int argc, char *argv[]);
void init_init(struct init *md);

#endif    /* INCLUDE_INIT_H */
