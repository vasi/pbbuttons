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

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <linux/input.h>

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif
#ifdef ENABLE_NLS
#  include <locale.h>
#endif

#include "init.h"
#include "serveripc.h"
#include "event.h"
#include "configfile.h"

#define OHARE_PMU 9

int prgexit = 0;

void cleanup_handler(int signum)
{
	prgexit = 1;
}

int main(int argc, char *argv[])
{
	struct init masterdata, *md = &masterdata;
	int ret, err, maxfd, val;
	fd_set inset, watchset;
	struct timeval tv;

#ifdef ENABLE_NLS
	setlocale(LC_ALL, "");
	bindtextdomain(PACKAGE, PACKAGE_LOCALE_DIR);
	textdomain(PACKAGE);
#endif

	init_init(md);                                                          /* fill init structure with default values */
	if ((err = evaluate_args(md, argc, argv)) == 0) {		/* evaluate command line */
		if ((err = read_configfile(md)) == 0) {			/* read config file */
			if ((err = prg_init(&masterdata)) == 0)
				if ((err = install_sighandler(cleanup_handler)) == 0) {
					FD_ZERO(&watchset);
					FD_SET(md->fd_keybev, &watchset);
					if (md->pmu_data.version != 9)        /* OHARE */
						FD_SET(md->fd_buttonev, &watchset);
					maxfd = md->fd_keybev > md->fd_buttonev ? md->fd_keybev : md->fd_buttonev;
					if (md->fd_mouse != -1) {
						FD_SET(md->fd_mouse, &watchset);
						maxfd = md->fd_mouse > maxfd ? md->fd_mouse : maxfd;
					}
					while (prgexit == 0) {
						tv.tv_sec = 0; tv.tv_usec = 10000;  /* 10ms polling timeout */
						inset = watchset;
						if ((ret = select(maxfd+1, &inset, NULL, NULL, &tv)) < 0) {
							break;
						} else if (ret == 0) {
							/* This part is executed if the timer times out. No input queue
							   have had data to send for a certain period of time. Regulary
							   jobs and special jobs that need the user to be passive are
							   done here. */
							handle_messages(md);
							ret = poll_pmu(&md->pmu_data);
							handle_pmu_events(&md->pmu_data, &md->mp_data);
							do_delayed_jobs(md);

							if (md->pmu_data.flags.ac_power == 0)
								is_sleepy(md, OP_SLEEP);
							else if (ret && PMUCH_POWER)
								is_sleepy(md, OP_AWAKE);

							/* --- special part for OHARE-based Powerbooks without Button device -- */
							if (ret & PMUCH_VOLUME) {
								val =  md->pmu_data.volbutton - md->sd_data.volume;
								if (val != 0) {
									val = increment_master_volume(&md->sd_data, val);
									set_slaves_volume(&md->sd_data);
									distribute_to_clients(&md->mp_data, DISPLAYVOLUME, val);
								}
							}
							if (ret & PMUCH_BRIGHTNESS) {
								val = md->pmu_data.brightbutton;
								distribute_to_clients(&md->mp_data, DISPLAYBRIGHTNESS, val);
							}
							/* -- OHARE part end --- */
						} else {
							/* This part is executed if one of the input queues like the
							    keyboard, mouse or button device has data to send. */
							if (FD_ISSET(md->fd_keybev, &inset))
								handle_keyb_event(md, md->fd_keybev);
							if (md->pmu_data.version != 9)          /* OHARE */
								if (FD_ISSET(md->fd_buttonev, &inset))
									handle_button_event(md, md->fd_buttonev);
							if (md->fd_mouse != -1)
								if (FD_ISSET(md->fd_mouse, &inset))
									handle_mouse_event(md, md->fd_mouse);
						/*	if ((md->flags.dosleep) && (md->pmu_data.flags.ac_power == 0)) */
								is_sleepy(md, OP_AWAKE);
						}
					}
					distribute_to_clients(&md->mp_data, CLIENTEXIT, 0);
				}
		}
	}
	err = prg_cleanup(md, err);
	return err;
}
