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

int prgexit = 0;

void cleanup_handler(int signum)
{
	prgexit = 1;
}

int main(int argc, char *argv[])
{
	struct init masterdata, *md = &masterdata;
	int ret, err, maxfd, cnt = 10;
	fd_set inset, watchset;
	struct timeval tv;

#ifdef ENABLE_NLS
	setlocale(LC_ALL, "");
	bindtextdomain(PACKAGE, PACKAGE_LOCALE_DIR);
	textdomain(PACKAGE);
#endif

	init_init(md);                                                          /* fill init structure with default values */
	if((err = evaluate_args(md, argc, argv)) == 0) {		/* evaluate command line */
		if ((err = prg_init(&masterdata)) == 0)
			if ((err = install_sighandler(cleanup_handler)) == 0) {
				FD_ZERO(&watchset);
				FD_SET(md->fd_keybev, &watchset);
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
						handle_messages(&md->mp_data);
						ret = poll_pmu(&md->pmu_data);
						handle_pmu_events(&md->pmu_data, &md->mp_data);
						if (md->flags.dim_display) {
							if (md->pmu_data.flags.ac_power == 0) {
								ret = dim_backlight(&md->b_data, OP_DIM);
								if (ret <= 5)
									if (--cnt == 0) {
										distribute_to_clients(&md->mp_data, DIMWARNING, ret);
										cnt = 10;
									}
							}
							else if (ret && PMUCH_POWER)
								dim_backlight(&md->b_data, OP_DIM_RECOVER);
						}
					} else {
						if (FD_ISSET(md->fd_keybev, &inset))
							handle_keyb_event(md, md->fd_keybev);
						if (FD_ISSET(md->fd_buttonev, &inset))
							handle_button_event(md, md->fd_buttonev);
						if (md->fd_mouse != -1)
							if (FD_ISSET(md->fd_mouse, &inset))
								handle_mouse_event(md, md->fd_mouse);
						if ((md->flags.dim_display) && (md->pmu_data.flags.ac_power == 0))
							dim_backlight(&md->b_data, OP_DIM_RECOVER);
					}
				}
				distribute_to_clients(&md->mp_data, CLIENTEXIT, 0);
			}
	}

	err = prg_cleanup(md, err);
	return err;
}
