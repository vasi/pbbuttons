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

#include <pbb.h>

#include "init.h"
#include "msghandler.h"
#include "support.h"

extern volatile int prgexit;

gint timeout_callback(gpointer data)
{
	struct init *md = (struct init *) data;
	char *msgbuffer[100];
	struct tagitem *taglist;

	struct pbbmessage *msg = (struct pbbmessage *) msgbuffer;

	if (prgexit == 1) {
		gtk_main_quit();
		return FALSE;		/* fini */
	}

	if ((ipc_receive (msgbuffer, sizeof(msgbuffer))) == 0) {
		switch (msg->action) {
		case REGFAILED:
			print_error (_("ERROR: Can't register client at server.\n"));
			gtk_main_quit();
			break;
		case CLIENTEXIT:
			gtk_main_quit();
			break;
		case CHANGEVALUE:
			taglist = msg->taglist;
			while (taglist->tag != TAG_END) {
				update_interface(md, taglist->tag, taglist->data);
				taglist++;
			}
		}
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
	case TAG_TPMODE:
		md->tpmode = value;
		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (tpradio[value]), TRUE);
		break;
	case TAG_KBDMODE:
		md->kbdmode = value;
		val = (value & 1) ? FALSE : TRUE;
		if ((target = lookup_widget(md->window, "check_fnset")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);
		break;
	case TAG_ONBATTERYSLEEP:
		md->pbbcnf.nosleep = value ? 1 : 0;
		val = md->pbbcnf.nosleep ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "check_nosleep")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);
		break;
	case TAG_ONBATTERYDIM:
		md->pbbcnf.nodim = value ? 1 : 0;
		val = md->pbbcnf.nodim ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "check_nodim")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);
		break;
	case TAG_ONBATTERYBLANK:
		md->pbbcnf.blankscreen = value ? 1 : 0;
		val = md->pbbcnf.blankscreen ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "check_scrblank")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);
		if ((target = lookup_widget(md->window, "button_sleep")))
			gtk_widget_set_sensitive(target, !val);
		break;
	case TAG_EJECTCDKEYDELAY:
		md->pbbcnf.ejectdelay = value ? 1 : 0;
		val = md->pbbcnf.ejectdelay ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "check_ejectdelay")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);
		break;
	case TAG_SLEEPKEYDELAY:
		md->pbbcnf.snoozedelay = value ? 1 : 0;
		val = md->pbbcnf.snoozedelay ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "check_snoozedelay")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);
		break;
	case TAG_MIXERINITDELAY:
		md->pbbcnf.mixerdelay = value ? 1 : 0;
		val = md->pbbcnf.mixerdelay ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "check_mixerdelay")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);
		break;
	case TAG_BRIGHTNESS:
		md->brightness_level = value;
		if ((target = lookup_widget(md->window, "scale_brightness")))
			if ((adj = gtk_range_get_adjustment (GTK_RANGE (target) )))
				gtk_adjustment_set_value (GTK_ADJUSTMENT (adj), value);
		break;
	case TAG_VOLUME:
		md->volume_level = value;
		if ((target = lookup_widget(md->window, "scale_volume")))
			if ((adj = gtk_range_get_adjustment (GTK_RANGE (target) )))
				gtk_adjustment_set_value (GTK_ADJUSTMENT (adj), value);
		value = 0;
	case TAG_MUTE:
		md->mute = value;
		val = (value & 1) ? TRUE : FALSE;
		if ((target = lookup_widget(md->window, "tbutton_mute")))
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (target), val);
		break;
	}
}

