#ifndef INCLUDE_CALLBACKS_H
#define INCLUDE_CALLBACKS_H
/* ----------------------------------------------------------------------------
 * callbacks.h
 * prototypes and definitions for callbacks.c.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <gtk/gtk.h>

void cb_apply_clicked (GtkWidget *window, gpointer user_data);
void cb_save_clicked (GtkWidget *window, gpointer user_data);
void cb_discard_clicked (GtkButton *button, gpointer user_data);
void cb_hidewidget (GtkWidget *widget, gpointer user_data);
void cb_profile_changed (GtkWidget *window, gpointer user_data);
void cb_update_profile (GtkWidget *widget, gpointer user_data);

#endif    /* INCLUDE_CALLBACKS_H */

