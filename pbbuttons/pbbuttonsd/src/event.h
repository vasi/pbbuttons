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

#define MOD_NONE			0     /* 000 */
#define MOD_SHIFT			1     /* 001 */
#define MOD_ALT				2     /* 010 */
#define MOD_SHIFTALT			3     /* 011 */
#define MOD_CTRL			4     /* 100 */
#define MOD_SHIFTCTRL		5     /* 101 */
#define MOD_ALT_CTRL		6     /* 110 */
#define MOD_SHIFTALTCTRL	7     /* 111 */

/* definitions for sleepy nights */
#define OP_SLEEP		0
#define OP_AWAKE	1

#ifndef DEBUG
#  define TIME_DOZY	    6000                /* 6000=1 minutes, in 100th of a second */
#  define TIME_SLEEP	  30000              /* 30000=5 minutes, in 100th of a second */
#else
#  define TIME_DOZY	  1000
#  define TIME_SLEEP	  2000
#endif

/* prototypes */
void handle_keyb_event(struct init *md, int fd);
void handle_button_event(struct init *md, int fd);
void handle_mouse_event(struct init *md, int fd);
int open_eventdev(short id, short mask);
int setup_modifier(struct init *md, unsigned short code, unsigned int value);
void evaluatekeys(struct init *md, unsigned short code, unsigned int value);
void do_delayed_jobs(struct init *md);
void is_sleepy(struct init *md, int op);
void activate_sleepmode(struct init *md);
int keydelay (int *var, int value, int count);

#endif    /* INCLUDE_EVENT_H */
