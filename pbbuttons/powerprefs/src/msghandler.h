#ifndef INCLUDE_MSGHANDLER_H
#define INCLUDE_MSGHANDLER_H
/* ----------------------------------------------------------------------------
 * msghandler.h
 * prototypes and definitions for msghandler.c.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <gtk/gtk.h>

#define POLLTIME				10	/* in miliseconds */

#define ATABF_RONLY	1<<0
#define ATABF_ROOT	1<<1

struct atabitem {
  long tag;
  char *widgetname;
  long (*handler)();
  int  flags;
};

/* prototypes */
void configure_gui (GtkWidget *window);
void update_gui (GtkWidget *window, long tag, long data);
void get_configuration ();
void set_configuration ();
gint timeout_callback(gpointer data);

#endif    /* INCLUDE_MSGHANDLER_H */
