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

#include "callbacks.h"
#include "taghandler.h"
#include "pbb.h"
#include "msghandler.h"

void
cb_apply_clicked (GtkWidget *window, gpointer user_data)
{
	set_configuration(window); /* arg = mainwindow */
	get_configuration();
}


void
cb_save_clicked (GtkWidget *window, gpointer user_data)
{
	set_configuration(window); /* arg = mainwindow */
	singletag_to_server (CHANGEVALUE, TAG_SAVECONFIG, 0);
	get_configuration();
}


void
cb_discard_clicked (GtkButton *button, gpointer user_data)
{
	get_configuration();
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
	update_profile_gui(window, GTK_WIDGET (user_data));
}

