/* ----------------------------------------------------------------------------
 * callbacks.c
 * funtions that are called by the GTK GUI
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
#include <stdio.h>
#include <pbbipc.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"
#include "init.h"

int get_togglebutton_status (GtkToggleButton *togglebutton)
{
	if (GTK_TOGGLE_BUTTON (togglebutton)->active)
		return 1;     /* button is down */
	else
		return 0;     /* button is up */
}

void cmd_to_pbbuttonsd (struct init *md, int cmd)
{
	struct pbb_message msg;

	msg.mtype = MESSAGETYPE;
	switch (cmd) {
	case CMD_TRACKPAD:
		msg.code = USETPADCONFIG;
		msg.value = md->tpmode;
		break;
	case CMD_KEYBOARD:
		msg.code = USEKBDCONFIG	;
		msg.value = md->kbdmode;
		break;
	case CMD_PBBCONFIG:
		msg.code = USEPBBCONFIG;
		msg.value = (md->pbbcnf.nosleep << PBBBIT_NOSLEEP) |
		                    (md->pbbcnf.ejectdelay << PBBBIT_EJECTDELAY) |
		                    (md->pbbcnf.snoozedelay << PBBBIT_SNOOZEDELAY) |
		                    (md->pbbcnf.mixerdelay << PBBBIT_MIXERDELAY);
		break;
	default:
		return;
	}
	put_message (md->msgport_server, &msg);
#ifdef DEBUG
	printf("Message: code = %d, value = %d\n", msg.code, msg.value);
#endif
}

void set_trackpad_mode (struct init *md, GtkToggleButton *togglebutton, int mode)
{
	if ((get_togglebutton_status(togglebutton)) && (md->tpmode != mode)) {
		md->tpmode = mode;
		cmd_to_pbbuttonsd (md, CMD_TRACKPAD);
#ifdef DEBUG
		printf("trackpad: notap %d, %d\n", get_togglebutton_status(togglebutton), md->tpmode);
#endif
	}
}

void pprefs_tpmode_notap (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	set_trackpad_mode (md, togglebutton, TPMODE_NOTAP);
}

void pprefs_tpmode_tap (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	set_trackpad_mode (md, togglebutton, TPMODE_TAP);
}

void pprefs_tpmode_drag (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	set_trackpad_mode (md, togglebutton, TPMODE_DRAG);
}

void pprefs_tpmode_lock (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	set_trackpad_mode (md, togglebutton, TPMODE_LOCK);
}

void pprefs_kbdmode_toogled (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	int st = get_togglebutton_status(togglebutton);

	if (st != (~md->kbdmode & 1)) {
		md->kbdmode = (~st & 1);
		cmd_to_pbbuttonsd (md, CMD_KEYBOARD);
#ifdef DEBUG
		printf("keyboard: toggled %d %d\n", st, md->kbdmode);
#endif
	}
}

void pprefs_nosleep_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	int st = get_togglebutton_status(togglebutton);

	if (st != md->pbbcnf.nosleep) {
		md->pbbcnf.nosleep = st;
		cmd_to_pbbuttonsd (md, CMD_PBBCONFIG);
#ifdef DEBUG
		printf("pbbuttonsd: nosleep %d\n", st);
#endif
	}
}

void pprefs_ejectdelay_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	int st = get_togglebutton_status(togglebutton);

	if (st != md->pbbcnf.ejectdelay) {
		md->pbbcnf.ejectdelay = st;
		cmd_to_pbbuttonsd (md, CMD_PBBCONFIG);
#ifdef DEBUG
		printf("pbbuttonsd: ejectdelay %d\n", st);
#endif
	}
}

void pprefs_snoozedelay_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	int st = get_togglebutton_status(togglebutton);

	if (st != md->pbbcnf.snoozedelay) {
		md->pbbcnf.snoozedelay = st;
		cmd_to_pbbuttonsd (md, CMD_PBBCONFIG);
#ifdef DEBUG
		printf("pbbuttonsd: snoozedelay %d\n", st);
#endif
	}
}

void pprefs_mixerdelay_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	int st = get_togglebutton_status(togglebutton);

	if (st != md->pbbcnf.mixerdelay) {
		md->pbbcnf.mixerdelay = st;
		cmd_to_pbbuttonsd (md, CMD_PBBCONFIG);
#ifdef DEBUG
		printf("pbbuttonsd: mixerdelay %d\n", st);
#endif
	}
}

