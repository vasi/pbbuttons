/* ----------------------------------------------------------------------------
 * taghandler.c
 * funtions to get tagdata from and set tagdata to widgets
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
#include <string.h>
#include <gtk/gtk.h>

#include <pbb.h>

#include "taghandler.h"
#include "support.h"

struct powerprofile ac = {{0,0,0}, 0, 0, 0};
struct powerprofile battery = {{0,0,0}, 0, 0, 0};
struct powerprofile *profile = &ac;

long
th_showtext (int mode, long tag, GtkWidget *window, GtkWidget *widget, long data)
{
	if (mode == THMODE_SET)
		gtk_label_set_text(GTK_LABEL(widget), (gchar*) data);
	return data;
}

long
th_showvalue (int mode, long tag, GtkWidget *window, GtkWidget *widget, long data)
{
	char buffer[10];

	if (mode == THMODE_SET) {
		snprintf(buffer, sizeof(buffer)-1, "%ld", data);
		gtk_label_set_text(GTK_LABEL(widget), (gchar*) buffer);
	}
	return data;
}

long
th_textentry (int mode, long tag, GtkWidget *window, GtkWidget *widget, long data)
{
	if (mode == THMODE_SET)
		gtk_entry_set_text(GTK_ENTRY(widget), (gchar*) data);
	else
		data = (long) gtk_entry_get_text(GTK_ENTRY(widget));
	return data;
}

long
th_checkbox (int mode, long tag, GtkWidget *window, GtkWidget *widget, long data)
{
	if (mode == THMODE_SET)
		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (widget), data ? TRUE : FALSE);
	else
		data = gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (widget));
	return data ? 1 : 0;
}

long
th_radiobutton (int mode, long tag, GtkWidget *window, GtkWidget *widget, long data)
{
	GSList *radiolist;
	int n;

	if (mode == THMODE_SET) {
		radiolist = gtk_radio_button_get_group (GTK_RADIO_BUTTON(widget));
		if (g_slist_length(radiolist) > data) {
			for(n=g_slist_length(radiolist)-1; n > data; n--)
				radiolist = g_slist_next(radiolist);
			gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON (radiolist->data), TRUE);
		}
	} else {
		radiolist = gtk_radio_button_get_group (GTK_RADIO_BUTTON(widget));
		for(n=g_slist_length(radiolist)-1; n > 0; n--) {
			if ((gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON(radiolist->data))) == TRUE)
				return n;
			radiolist = g_slist_next(radiolist);
		}
	}
	return data;
}

long
th_keyentry (int mode, long tag, GtkWidget *window, GtkWidget *widget, long data)
{
	int key, mod;
	char arg[25];

	if (mode == THMODE_SET) {
		strncpy (arg, (char*) gtk_entry_get_text(GTK_ENTRY(widget)), sizeof(arg));
		get_key_and_modifier(arg, &key, &mod);
		gtk_entry_set_text(GTK_ENTRY(widget), code_key_and_modifier(data, mod));
	} else {
		strncpy (arg, (char*) gtk_entry_get_text(GTK_ENTRY(widget)), sizeof(arg));
		get_key_and_modifier(arg, &key, &mod);
		data = key;
	}
	return data;
}

long
th_modentry (int mode, long tag, GtkWidget *window, GtkWidget *widget, long data)
{
	int key, mod;
	char arg[25];

	if (mode == THMODE_SET) {
		strncpy (arg, (char*) gtk_entry_get_text(GTK_ENTRY(widget)), sizeof(arg));
		get_key_and_modifier(arg, &key, &mod);
		gtk_entry_set_text(GTK_ENTRY(widget), code_key_and_modifier(key, data));
	} else {
		strncpy (arg, (char*) gtk_entry_get_text(GTK_ENTRY(widget)), sizeof(arg));
		get_key_and_modifier(arg, &key, &mod);
		data = mod;
	}
	return data;
}

long
th_spinbutton (int mode, long tag, GtkWidget *window, GtkWidget *widget, long data)
{
	if (mode == THMODE_SET)
		gtk_spin_button_set_value (GTK_SPIN_BUTTON(widget), (gdouble) data);
	else
		data = (long) gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON(widget));
	return data;
}

long
th_profile (int mode, long tag, GtkWidget *window, GtkWidget *widget, long data)
{
	switch(tag) {
		case TAG_ONACSLEEP:
			if (mode)	ac.flags.sleep = data;
			else		data = ac.flags.sleep;
			break;
		case TAG_ONACDIM:
			if (mode)	ac.flags.dim = data;
			else		data = ac.flags.dim;
			break;
		case TAG_ONACBLANK:
			if (mode)	ac.flags.blank = data;
			else		data = ac.flags.blank;
			break;
		case TAG_ONACTIMESLEEP:
			if (mode)	ac.Tsleep = (long) data / 10;
			else		data = ac.Tsleep * 10;
			break;
		case TAG_ONACTIMEDIM:
			if (mode)	ac.Tdim = (long) data / 10;
			else		data = ac.Tdim * 10;
			break;
		case TAG_ONACTIMEHDOFF:
			if (mode)	ac.Thdoff = data * 5;
			else		data = (long) (ac.Thdoff / 5);
			break;
		case TAG_ONBATTERYSLEEP:
			if (mode)	battery.flags.sleep = data;
			else		data = battery.flags.sleep;
			break;
		case TAG_ONBATTERYDIM:
			if (mode)	battery.flags.dim = data;
			else		data = battery.flags.dim;
			break;
		case TAG_ONBATTERYBLANK:
			if (mode)	battery.flags.blank = data;
			else		data = battery.flags.blank;
			break;
		case TAG_ONBATTERYTIMESLEEP:
			if (mode)	battery.Tsleep = (long) data / 10;
			else		data = battery.Tsleep * 10;
			break;
		case TAG_ONBATTERYTIMEDIM:
			if (mode)	battery.Tdim = (long) data / 10;
			else		data = battery.Tdim * 10;
			break;
		case TAG_ONBATTERYTIMEHDOFF:
			if (mode)	battery.Thdoff = data * 5;
			else		data = (long) (battery.Thdoff / 5);
			break;
	}

	if (mode == THMODE_SET)
		update_profile_gui(window);
	return data;
}

long
th_dummy (int mode, long tag, GtkWidget *window, GtkWidget *widget, long data)
{
	return data;
}

void
update_profile_gui(GtkWidget *window)
{
    /* Attention: uses GLOBVAR profile */
	GtkWidget *widget;

	if ((widget = lookup_widget(window, "pv_check_sleep")))
		(void) th_checkbox (THMODE_SET, 0, window, widget, profile->flags.sleep);
	if ((widget = lookup_widget(window, "pv_check_dim")))
		(void) th_checkbox (THMODE_SET, 0, window, widget, profile->flags.dim);
	if ((widget = lookup_widget(window, "pv_check_blank")))
		(void) th_checkbox (THMODE_SET, 0, window, widget, profile->flags.blank);
	if ((widget = lookup_widget(window, "pv_spin_sleeptime")))
		(void) th_spinbutton (THMODE_SET, 0, window, widget, profile->Tsleep);
	if ((widget = lookup_widget(window, "pv_spin_dimtime")))
		(void) th_spinbutton (THMODE_SET, 0, window, widget, profile->Tdim);
	if ((widget = lookup_widget(window, "pv_spin_hdofftime")))
		(void) th_spinbutton (THMODE_SET, 0, window, widget, profile->Thdoff);
}

void
get_key_and_modifier(char *arg, int *key, int *mod)
{
	char *tag;
	int k;

	*mod = 0; *key = 0;
	tag = strtok(arg, "+\n");
	while (tag) {
		k = atoi (tag) & 255;
		if (k == 0) {
			while (*tag == ' ') tag++;   /* ignore leading spaces */
			if (!strncmp("shift", tag, 5))
				*mod |= MOD_SHIFT;
			else if (!strncmp("alt", tag, 3))
				*mod |= MOD_ALT;
			else if (!strncmp("ctrl", tag, 4))
				*mod |= MOD_CTRL;
		} else
			*key = k;
		tag = strtok(0, "+\n");
	}
}

char*
code_key_and_modifier (int key, int mod)
{
	static char buffer[30];

	snprintf (buffer, sizeof(buffer)-1, "%d", (key & 255));
	if (mod & MOD_SHIFT)
		strcat (buffer, " + shift");
	if (mod & MOD_ALT)
		strcat (buffer, " + alt");
	if (mod & MOD_CTRL)
		strcat (buffer, " + ctrl");
	return buffer;
}
