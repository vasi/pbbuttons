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
#include "gettext_macros.h"

volatile int prgexit = 0;
volatile int reloadcfg = 0;

int main(int argc, char *argv[])
{
	struct serverdata sdata, *sd = &sdata;
	int val, n, maxfd, rc = 1;
	fd_set inset, watchset;
	struct timeval tv;

#ifdef ENABLE_NLS
	setlocale(LC_ALL, "");
	bindtextdomain(PACKAGE, PACKAGE_LOCALE_DIR);
	textdomain(PACKAGE);
#endif
	init_libpbb();                          /* initialising pbblib */
	init_serverdata (sd);                /* fill serverdata structure with default values */
	if ((rc = evaluate_args(sd, argc, argv)) == 0) {  /* evaluate command line */
		if ((rc = init_modules (sd)) == 0) {              /* call known modules for initialisation */
			if (! install_sighandler ()) {
				setup_input (sd);
				FD_ZERO(&watchset);
				for (maxfd=n=0; n < MAXINPUTS; n++) {
					if (sd->input[n].fd == -1) break;
					FD_SET(sd->input[n].fd, &watchset);
					if (sd->input[n].fd > maxfd)
						maxfd = sd->input[n].fd;
				}
				while (prgexit == 0) {
					tv.tv_sec = 0; tv.tv_usec = 10000;  /* 10ms polling timeout */
					inset = watchset;
					if ((val = select (maxfd+1, &inset, NULL, NULL, &tv)) >= 0) {
						if (val == 0) {  /* call timer handler */
							for (n=0; n < TIMERCOUNT; n++) {
								if ((--(sd->timer[n].timer)) <= 0) {
									sd->timer[n].timer = sd->timer[n].start;
									sd->timer[n].handler();
								}
							}
						} else {  /* call input handler */
							for (n=0; n < MAXINPUTS; n++) {
								if (sd->input[n].fd == -1) break;
								if (FD_ISSET(sd->input[n].fd, &inset))
									sd->input[n].handler (sd->input[n].fd);
							}
						}
					}
					if (reloadcfg == 1) {       /* SIGHUP empfangen ? */
						reconfig_modules (sd);
						reloadcfg = 0;
					}
				}
				exit_modules (sd);    /* let modules cleanup their stuff */
				rc = 0;
			}
		}
	}
	server_cleanup(sd);
	if (rc == E_INFO) rc = 0;         /* E_INFO isn't a real error */
	exit (rc);
}
