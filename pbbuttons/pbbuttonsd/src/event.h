#ifndef INCLUDE_EVENT_H
#define INCLUDE_EVENT_H
/* ----------------------------------------------------------------------------
 * event.h
 * prototypes and definitions for event.c.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <linux/input.h>
#include "init.h"

#ifndef KEY_BRIGHTNESSUP
#define KEY_BRIGHTNESSUP 225
#endif

#ifndef KEY_BRIGHTNESSDOWN
#define KEY_BRIGHTNESSDOWN 224
#endif

#define MODIFIER		0
#define NO_MODIFIER	1

#define MOD_SHIFT	0
#define MOD_CTRL	1
#define MOD_ALT		2

/* prototypes */
void handle_keyb_event(struct init *md, int fd);
void handle_button_event(struct init *md, int fd);
int open_eventdev(short id, short mask);
int setup_modifier(struct init *md, unsigned short code, unsigned int value);
void evaluatekeys(struct init *md, unsigned short code, unsigned int value);

#endif    /* INCLUDE_EVENT_H */
