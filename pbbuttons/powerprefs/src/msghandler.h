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

#include "init.h"

#define POLLTIME				10	/* in miliseconds */

#define UPDATE_TPMODE		1
#define UPDATE_KBDMODE		2
#define UPDATE_PBBCNF		3
#define UPDATE_BRIGHTNESS	4
#define UPDATE_VOLUME		5
#define UPDATE_MUTE			6

/* prototypes */
gint timeout_callback(gpointer data);
void update_interface(struct init *md, int cmd, int value);

#endif    /* INCLUDE_MSGHANDLER_H */
