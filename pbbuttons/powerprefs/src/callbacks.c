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

#include <pbb.h>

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

void set_trackpad_mode (struct init *md, GtkToggleButton *togglebutton, int mode)
{
	if ((get_togglebutton_status(togglebutton)) && (md->tpmode != mode)) {
		md->tpmode = mode;
		singletag_to_server (CHANGEVALUE, TAG_TPMODE, md->tpmode);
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
		singletag_to_server (CHANGEVALUE, TAG_KBDMODE, md->kbdmode);
	}
}

void pprefs_nosleep_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	int st = get_togglebutton_status(togglebutton);

	if (st != md->pbbcnf.nosleep) {
		md->pbbcnf.nosleep = st;
		singletag_to_server (CHANGEVALUE, TAG_ONBATTERYSLEEP, md->pbbcnf.nosleep ? 1 : 0);
	}
}

void pprefs_nodim_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	int st = get_togglebutton_status(togglebutton);

	if (st != md->pbbcnf.nodim) {
		md->pbbcnf.nodim = st;
		singletag_to_server (CHANGEVALUE, TAG_ONBATTERYDIM, md->pbbcnf.nodim ? 1 : 0);
	}
}

void pprefs_scrblank_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	GtkWidget *button_sleep;

	int st = get_togglebutton_status(togglebutton);

	if (st != md->pbbcnf.blankscreen) {
		md->pbbcnf.blankscreen = st;
		singletag_to_server (CHANGEVALUE, TAG_ONBATTERYBLANK, md->pbbcnf.blankscreen ? 1 : 0);
	}
	if ((button_sleep = lookup_widget(md->window, "button_sleep")))
		gtk_widget_set_sensitive(button_sleep, st == 0 ? TRUE : FALSE);
}

void pprefs_ejectdelay_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	int st = get_togglebutton_status(togglebutton);

	if (st != md->pbbcnf.ejectdelay) {
		md->pbbcnf.ejectdelay = st;
		singletag_to_server (CHANGEVALUE, TAG_EJECTCDKEYDELAY, md->pbbcnf.ejectdelay ? 1 : 0);
	}
}

void pprefs_snoozedelay_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	int st = get_togglebutton_status(togglebutton);

	if (st != md->pbbcnf.snoozedelay) {
		md->pbbcnf.snoozedelay = st;
		singletag_to_server (CHANGEVALUE, TAG_SLEEPKEYDELAY, md->pbbcnf.snoozedelay ? 1 : 0);
	}
}

void pprefs_mixerdelay_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	int st = get_togglebutton_status(togglebutton);

	if (st != md->pbbcnf.mixerdelay) {
		md->pbbcnf.mixerdelay = st;
		singletag_to_server (CHANGEVALUE, TAG_MIXERINITDELAY, md->pbbcnf.mixerdelay ? 1 : 0);
	}
}

void pprefs_save_config (GtkButton *button, gpointer user_data)
{
}

void pprefs_gosleep (GtkButton *button, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	singletag_to_server (CHANGEVALUE, TAG_GOTOSLEEP, 0);
}

void pprefs_brightness_changed (GtkAdjustment *adj, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	int level = (int) adj->value;

	if (md->brightness_level != level) {
		md->brightness_level = level;
		singletag_to_server (CHANGEVALUE, TAG_BRIGHTNESS, md->brightness_level);
	}
}

void pprefs_volume_changed (GtkAdjustment *adj, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	int level = (int) adj->value;

	if (md->volume_level != level) {
		md->volume_level = level;
		singletag_to_server (CHANGEVALUE, TAG_VOLUME, md->volume_level);
	}
}

void pprefs_mute_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
	struct init *md = (struct init *) user_data;
	int st = get_togglebutton_status(togglebutton);

	if (st != md->mute) {
		md->mute = st;
		singletag_to_server (CHANGEVALUE, TAG_MUTE, md->mute);
	}
}



