#ifndef INCLUDE_GTKINTERFACE_H
#define INCLUDE_GTKINTERFACE_H
/* ----------------------------------------------------------------------------
 * gtkinterface.h
 * prototypes and definitions for gtkinterface.c.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include "gtkpbinit.h"

/* Display types for update_interface. */
#define TYPE_LEVER		0
#define TYPE_WARNING		1
#define TYPE_NOTICE		2

#define POLLTIME			10	/* in miliseconds */
#define TIMEOUT_LEVER	7	/* in 10th of a second */
#define TIMEOUT_NOTICE	15
#define TIMEOUT_WARNING	30

#define POPTO(to)		((to) * 100 / POLLTIME)

/* prototypes */
gint timeout_callback(gpointer data);
void update_interface(struct init *md, int popnext, int type, ...);
GtkWidget* create_popup_window (char *title, char *pixmapleft, char* pixmapright, gfloat maxvalue);
GtkWidget* create_warning_window (char *title, char *warning, char *pixmap);

#endif    /* INCLUDE_GTKINTERFACE_H */
