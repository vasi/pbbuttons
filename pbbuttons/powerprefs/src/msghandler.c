/* ----------------------------------------------------------------------------
 * msghandler.c
 * code to receive messages from the server.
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
#include <stdarg.h>
#include <string.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <linux/input.h>

#include <gdk/gdkkeysyms.h>
#include <gtk/gtk.h>
#include <pbbipc.h>

#include "init.h"
#include "msghandler.h"
#include "support.h"
#include "errorcodes.h"

extern int prgexit;

gint timeout_callback(gpointer data)
{
	struct init *md = (struct init *) data;
	struct pbb_message msg;

	if (prgexit == 1) {
		gtk_main_quit();
		return FALSE;		/* fini */
	}

	if ((get_message(md->msgport_client, 0, &msg)) == 0)
		switch (msg.code) {
		case REGFAILED:
			md->err = ERR_REGISTER;
			gtk_main_quit();
			break;
		case CLIENTEXIT:
			md->err = 0;
			gtk_main_quit();
			break;
		case USETPADCONFIG:
		case DISPLAYTPMODE:
			update_interface(md, UPDATE_TPMODE, msg.value & 3);
			break;
		case USEKBDCONFIG:
			update_interface(md, UPDATE_KBDMODE, msg.value);
			break;
		case USEPBBCONFIG:
			update_interface(md, UPDATE_PBBCNF, msg.value);
			break;
		case DISPLAYBRIGHTNESS:
		case USEBRIGHTNESS:
			update_interface(md, UPDATE_BRIGHTNESS, msg.value);
			break;
		case DISPLAYVOLUME:
		case USEVOLUME:
			update_interface(md, UPDATE_VOLUME, msg.value);
			break;
		case DISPLAYMUTE:
			msg.value = 1;    /* mute would be always on when this message arrived */
		case USEMUTE:
			update_interface(md, UPDATE_MUTE, msg.value);
			break;
		}
	return TRUE;    /* keep timeout always running */
}

void update_interface(struct init *md, int cmd, int value)
{
	GtkWidget *target;
	GtkWidget *tpradio[] = {lookup_widget(md->window, "radio_notap"),
		lookup_widget(md->window, "radio_tap"),
		lookup_widget(md->window, "radio_drag"),
		lookup_widget(md->window, "radio_lock")};
	GtkObject *adj;
	gint val;

	switch (cmd) {
	case UPDATE_TPMODE:
		md->tpmode = value;
		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (tpradio[value]), TRUE);
		break;
	case UPDATE_KBDMODE:
		md->kbdmode = value;
		val = (value & 1) ? FALSE : TRUE;
		if ((target = lookup_widget(md->window, "check_fnset")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);
		break;
	case UPDATE_PBBCNF:
		md->pbbcnf.nosleep = (value & PBBFLG_NOSLEEP) ? 1 : 0;
		val = md->pbbcnf.nosleep ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "check_nosleep")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);

		md->pbbcnf.nodim = (value & PBBFLG_NODIM) ? 1 : 0;
		val = md->pbbcnf.nodim ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "check_nosleep")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);

		md->pbbcnf.blankscreen = (value & PBBFLG_BLANKSCREEN) ? 1 : 0;
		val = md->pbbcnf.blankscreen ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "check_scrblank")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);
		if ((target = lookup_widget(md->window, "button_sleep")))
			gtk_widget_set_sensitive(target, !val);

		md->pbbcnf.ejectdelay = (value & PBBFLG_EJECTDELAY) ? 1 : 0;
		val = md->pbbcnf.ejectdelay ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "check_ejectdelay")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);

		md->pbbcnf.snoozedelay = (value & PBBFLG_SNOOZEDELAY) ? 1 : 0;
		val = md->pbbcnf.snoozedelay ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "check_snoozedelay")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);

		md->pbbcnf.mixerdelay = (value & PBBFLG_MIXERDELAY) ? 1 : 0;
		val = md->pbbcnf.mixerdelay ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "check_mixerdelay")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);
		break;
	case UPDATE_BRIGHTNESS:
		md->brightness_level = value;
		if ((target = lookup_widget(md->window, "scale_brightness")))
			if ((adj = gtk_range_get_adjustment (GTK_RANGE (target) )))
				gtk_adjustment_set_value (GTK_ADJUSTMENT (adj), value);
		break;
	case UPDATE_VOLUME:
		md->volume_level = value;
		if ((target = lookup_widget(md->window, "scale_volume")))
			if ((adj = gtk_range_get_adjustment (GTK_RANGE (target) )))
				gtk_adjustment_set_value (GTK_ADJUSTMENT (adj), value);
		value = 0;
	case UPDATE_MUTE:
		md->mute = value;
		val = (value & 1) ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "tbutton_mute")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);
		break;
	}
}

