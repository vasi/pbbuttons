#ifndef INCLUDE_BACKLIGHT_H
#define INCLUDE_BACKLIGHT_H
/* ----------------------------------------------------------------------------
 * backlight.h
 * prototypes and definitions for bachlight.c.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

/* copied from asm/backlight.h */
#define BACKLIGHT_OFF	0
#define BACKLIGHT_MIN		1
#define BACKLIGHT_MAX	0xf

/* operation codes (OP) for set_backlight_level() */
#define OP_BRIGHTNESS_MIN		0
#define OP_BRIGHTNESS_DOWN		1
#define OP_BRIGHTNESS_UP		2
#define OP_BRIGHTNESS_MAX		3
#define OP_DIM					4
#define OP_DIM_LIGHT				5
#define OP_DIM_TOTAL				6
#define OP_DIM_RECOVER			7

#define DIMTIME_LIGHT		  6000                /* 6000=1 minutes, in 100th of a second */
#define DIMTIME_TOTAL	30000              /* 30000=5 minutes, in 100th of a second */

#ifndef PMU_IOC_GRAB_BACKLIGHT
#define PMU_IOC_GRAB_BACKLIGHT	_IOR('B', 6, 0)
#endif

struct backlight_data {
	int fd;		/* pmu filehandle, redundantly stored for comfortable access */
	int level;
	int dimtime;
	int dimmed;	/* =1, when backlight is dimmed */
};

/* prototypes */
void init_backlight(struct backlight_data *bd, int fd);    /* switch backlight control to user space */
int set_backlight_level(struct backlight_data *bd, int op);   /* set backlight level according OP */
int dim_backlight(struct backlight_data *bd, int op);

#endif    /* INCLUDE_BACKLIGHT_H */
