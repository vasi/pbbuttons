/* ----------------------------------------------------------------------------
 * pbbuttons.c
 * Daemon to put the Apple Powerbook special keys into action.
 * This version works as deamon without any interface.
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
#include <unistd.h>
#include <malloc.h>
#include <sys/types.h>

#include <pbb.h>

#include "init.h"
#include "input_manager.h"
#include "configfile.h"
#include "gettext_macros.h"

volatile int prgexit = 0;
volatile int reloadcfg = 0;
volatile int saveconfig = 0;

int main(int argc, char *argv[])
{
	struct serverdata sdata, *sd = &sdata;
	struct tagitem taglist[3];          /* taglist big enough for two tags */
	int val, maxfd, rc = 1;
	fd_set inset, watchset;
	struct timeval tv;

#ifdef ENABLE_NLS
	setlocale(LC_ALL, "");
	bindtextdomain(PACKAGE, PACKAGE_LOCALE_DIR);
	textdomain(PACKAGE);
#endif
	init_libpbb();              /* initialising pbblib */
	init_serverdata (sd);        /* fill serverdata structure with default values */
	if ((rc = evaluate_args(sd, argc, argv)) == 0) {  /* evaluate command line */
		if ((rc = init_modules (sd)) == 0) {      /* call known modules for initialisation */
			if (! install_sighandler ()) {
				taglist_init (taglist);                   /* print identity string */
				taglist_add (taglist, TAG_IDENTITY, 0);
				taglist_add (taglist, TAG_POWERSOURCE, 0);
				process_queue (QUERYQUEUE, taglist);
				if (taglist[0].data != 0)
					print_error ("INFO: %s\n", (char*) taglist[0].data);
				tagskip (taglist, TAG_IDENTITY);  /* remove TAG_IDENTITY from taglist */
				process_queue (CONFIGQUEUE, taglist); /* start profile changed script */

				maxfd = create_fdset(&watchset);    /* prepare filehandles for select */
				while (prgexit == 0) {
					tv.tv_sec = 0; tv.tv_usec = 10000;  /* 10ms polling timeout */
					inset = watchset;
					if ((val = select (maxfd+1, &inset, NULL, NULL, &tv)) >= 0) {
						if (val == 0)
							call_timertick();        /* call timer handler */
						else
							call_inputhandler(&inset); /* call input handler */
					}
					if (reloadcfg == 1) {       /* SIGHUP empfangen ? */
						reconfig_modules (sd);
						reloadcfg = 0;
					}
					if (saveconfig == 1 && sd->configwritefile != NULL) {
						write_configfile(sd->configwritefile);
						saveconfig = 0;
					}
				}
				exit_modules (sd);  /* let modules cleanup their stuff */
				rc = 0;
			}
		}
	}
	if (rc == E_INFO) rc = 0; /* E_INFO isn't a real error */
	exit (rc);
}
