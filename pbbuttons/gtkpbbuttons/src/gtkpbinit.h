#ifndef INCLUDE_GTKPBINIT_H
#define INCLUDE_GTKPBINIT_H
/* ----------------------------------------------------------------------------
 * gtkpbinit.h
 * prototypes and definitions for gtkpbinit.c.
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
#include "audio.h"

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
#define ARG_ALL			"hvda:b::wp:"
#define ARG_HELP			'h'		/* no arg */
#define ARG_VERSION		'v'		/* no arg */
#define ARG_DETACH		'd'		/* no arg */
#define ARG_AUDIODEV		'a'		/* arg = audio device */
#define ARG_BEEP			'b'		/* optional arg = soundfile */
#define ARG_WARNBEEP	'w'		/* no arg */
#define ARG_POPUPS		'p'		/* arg = list of desired popup windows */

/* arguments for ARG_POPUPS. Each character stands for a popup window. popup
   windows not mentioned would be disabled. The default is all popup windows enabled */
#define SHOW_BRIGHTNESS		'b'
#define SHOW_VOLUME			'v'
#define SHOW_BATWARNING	'w'

/* testtypes for check_devorfile() */
#define TYPE_FILE			0
#define TYPE_BLKDEV		1
#define TYPE_CHARDEV	2

#define VOLUME_MAX		100
#define BACKLIGHT_MAX	15

#define POPUP_SPEAKER		0
#define POPUP_BRIGHTNESS	1
#define POPUP_MUTE			2
#define POPUP_BATLOW		3
#define POPUP_NOAUDIO		4
#define POPUP_SLEEP			5
#define POPUP_TPMODE		6
#define POPUP_COUNT			7

struct bits {
	unsigned int child:1;
	unsigned int onlywarnbeep:1;
	unsigned int showbrightness:1;
	unsigned int showvolume:1;
	unsigned int showbatwarning:1;
	unsigned int showsleepwarning:1;
	unsigned int showtpmode:1;
	unsigned int :0;
};

struct init {
	char *prgname;		/* programname without any leading path */
	char *sample;			/* Name of beep-sound */
	int msgport_client;			/* message port of the client */
	int msgport_server;				/* message port of the server */
	signed int open_popup;				/* open popup window, -1 = all closed */
	GtkWidget *popups[POPUP_COUNT];	/* array of GtkWidgets for popup windows */
	struct dspdata dsp;					/* data to play sound samples*/
	int timeout;						/* timeout value for closing popup windows */
	struct bits flags;
/*	int child;						 =1, if this is a child process */
/*	int onlywarnbeep;			     = 1, if only warnings should beep */
	char *errsource;			/* last  error source */
	int lasterrno;			/* last errno of file operations */
	int err;
};

/* prototypes */
int prg_init(struct init *md);
int prg_cleanup(struct init *md, int err);
int install_sighandler(void (*sighandler) (int signum));
void print_error_message(struct init *md, int err);
int evaluate_args(struct init *md, int argc, char *argv[]);
int check_devorfile(char *file, int type);
void init_init(struct init *md);
void print_error(int daemon, char *msg, char *arg0, char *arg1);

#endif    /* INCLUDE_GTKPBINIT_H */
