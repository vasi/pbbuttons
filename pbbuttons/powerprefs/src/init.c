/* ----------------------------------------------------------------------------
 * init.c
 * funtions that prepare program workflow and initialization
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

#include <stdio.h>
#include <stdlib.h>
#include <syslog.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <getopt.h>

#include <pbb.h>

#include "init.h"
#include "interface.h"

extern volatile int prgexit;

/* This function does the first initialization of the init-structure. Some values
   are used very early to decide if some cleanup is nessecary or not. */
void init_init(struct init *md)
{
	md->prgname = NULL;
	md->window = NULL;
	md->tpmode = 0;
	md->kbdmode = 0;
	md->brightness_level = 0;
	md->volume_level = 0;
	md->mute = 0;
}

int prg_init(struct init *md)
{
	int rc;
	struct tagitem  taglist[12];

	md->window = create_pprefswindow(md);
	gtk_widget_show (md->window);

	if ((rc = ipc_init (LIBMODE_CLIENT, 1)) != 0) {        /* setup IPC subsystem for clients */
		if (rc == E_NOSERVER)
			print_error (_("ERROR: Server message port not found. Server isn't running.\n"));
		else if (rc == E_REGISTER)
			print_error (_("ERROR: Client list full. Server doesn't accept more clients.\n"));
		else if (rc == E_MSGPORT)
			print_error (_("ERROR: Can't create message port for client.\n"));
		return rc;
	}

	taglist_init (taglist);
	taglist_add (taglist, TAG_TPMODE, 0);
	taglist_add (taglist, TAG_KBDMODE, 0);
	taglist_add (taglist, TAG_BRIGHTNESS, 0);
	taglist_add (taglist, TAG_VOLUME, 0);
	taglist_add (taglist, TAG_MUTE, 0);
	taglist_add (taglist, TAG_ONBATTERYSLEEP ,0);
	taglist_add (taglist, TAG_ONBATTERYDIM ,0);
	taglist_add (taglist, TAG_ONBATTERYBLANK ,0);
	taglist_add (taglist, TAG_EJECTCDKEYDELAY ,0);
	taglist_add (taglist, TAG_SLEEPKEYDELAY ,0);
	taglist_add (taglist, TAG_MIXERINITDELAY ,0);
	ipc_send (0, READVALUE, taglist);
	return 0;
}

/* --- Signal Handler --- */

void
signalhandler (int signum)
{
	prgexit = 1;            /* cleanup and exit the program */
}

int
install_sighandler ()
{
	struct sigaction sa = { {signalhandler}, {{0}}, SA_RESTART, 0 };

	/* install the signal handlers */
	if (sigaction (SIGINT, &sa, NULL)) {
		print_error(_("ERROR: Can't install SIGINT handler\n"));
		return -1;
	}
	if (sigaction (SIGTERM, &sa, NULL)) {
		print_error(_("ERROR: Can't install SIGTERM handler\n"));
		return -1;
	}
	return 0;
}

int evaluate_args(struct init *md, int argc, char *argv[])
{
	struct option const long_options[] = {
		  {"help", no_argument, 0, ARG_HELP},
		  {"version", no_argument, 0, ARG_VERSION},
		  {NULL, 0, NULL, 0}
	};
	int c;

	if((md->prgname = strrchr(argv[0],'/')) == NULL)
		md->prgname = argv[0];
	else md->prgname++;		/* ignore first slash*/
	argv[0] = md->prgname;

	while ((c = getopt_long (argc, argv, ARG_ALL, long_options, (int *) 0)) != EOF) {
		switch (c) {
			case ARG_VERSION:
				printf(_("%s, version %s"), PACKAGE, VERSION);
				printf(", (c) 2002 Matthias Grimm\n");
				return E_INFO;;
			case ARG_HELP:
			default:
				printf(_("%s - Preferences client for pbbuttonsd, make some options easy accessable.\n"), md->prgname);
				printf(_("Usage: %s [OPTION]... \n"), md->prgname);
				printf (_("Options:\n"
					"   -%c, --help           display this help and exit\n"
					"   -%c, --version        display version information and exit\n"),
					ARG_HELP, ARG_VERSION);
				return E_INFO;
		}
	}
	return 0;
}
