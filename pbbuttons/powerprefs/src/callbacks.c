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

#include <string.h>
#include <gtk/gtk.h>

#include <pbb.h>

#include "init.h"
#include "callbacks.h"
#include "taghandler.h"
#include "msghandler.h"
#include "gettext_macros.h"

extern struct powerprofile ac, battery, *profile;

void
cb_apply_clicked (GtkWidget *window, gpointer user_data)
{
	set_server_config((struct basedata *) user_data);
}

void
cb_save_clicked (GtkWidget *window, gpointer user_data)
{
	set_server_config((struct basedata *) user_data);
	singletag_to_server (CHANGEVALUE, TAG_SAVECONFIG, 0);
}

void
cb_reset_clicked (GtkButton *button, gpointer user_data)
{
	get_server_config((struct basedata *) user_data);
}

void
cb_hidewidget (GtkWidget *widget, gpointer user_data)
{
	gboolean state;

	state = gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON(user_data));
	gtk_widget_set_sensitive (widget, state);
}

void
cb_profile_changed (GtkWidget *window, gpointer user_data)
{
	if (strcasecmp(gtk_entry_get_text (GTK_ENTRY (user_data)), _("AC")) == 0)
		profile = &ac;
	else
		profile = &battery;
	update_profile_gui(window);
}

void
cb_update_profile (GtkWidget *widget, gpointer user_data)
{
    /* Attention: uses GLOBVAR profile */
	int val, action = (int) user_data;

	if (action < 3)
		val = gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (widget));
	else
		val = (int) gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON(widget));

	switch (action) {
		case 0:	profile->flags.sleep = val;	break;
		case 1:	profile->flags.dim = val;	break;
		case 2:	profile->flags.blank = val;	break;
		case 3: profile->Tsleep = val;		break;
		case 4: profile->Tdim = val;		break;
		case 5: profile->Thdoff = val;		break;
	}
}

