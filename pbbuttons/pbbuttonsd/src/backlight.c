/* ----------------------------------------------------------------------------
 * backlight.c
 * code to control the PowerBook backlight device.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/pmu.h>
#include <linux/types.h>

#include "backlight.h"

/* This function switches the kernel backlight control off. This is part
    of the PPC kernel branch since versoin 2.4.18-rc2-benh. It does
    nothing with older kernels. For those kernels a separate kernel
    patch is nessecary to get backlight control in user space. */
void init_backlight(struct backlight_data *bd, int fd)
{
	bd->fd = fd;
	bd->dimtime = 0;
	bd->dimmed = 0;
	ioctl(fd, PMU_IOC_GRAB_BACKLIGHT, 0);
	ioctl(fd, PMU_IOC_GET_BACKLIGHT, &bd->level);
}

int set_backlight_level(struct backlight_data *bd, int op)
{
	int level = 0;

	if (ioctl(bd->fd, PMU_IOC_GET_BACKLIGHT, &level) >= 0) {
		if ((level > 1) && (bd->dimmed))          /* someone else increased brightness? */
			bd->dimmed = 0;                       /* so we can't stay dimmed. */
		if (bd->dimmed == 0)
			if (bd->level != level)             /* someone else changed brightness */
				bd->level = level;         /* so we must sychonize our brightness level */
		level = bd->level;

		switch (op) {
		case OP_BRIGHTNESS_UP:
			if (level < BACKLIGHT_MAX)
				level++;
			break;
		case OP_BRIGHTNESS_DOWN:
			if (level > BACKLIGHT_OFF)
				level--;
			break;
		case OP_BRIGHTNESS_MIN:
			level = BACKLIGHT_MIN;
			break;
		case OP_BRIGHTNESS_MAX:
			level = BACKLIGHT_MAX;
			break;
		case OP_DIM_LIGHT:
			level = BACKLIGHT_MIN;
			break;
		case OP_DIM_TOTAL:
			level = BACKLIGHT_OFF;
			break;
		case OP_DIM_RECOVER:
			break;
		}

		switch (op) {
		case OP_BRIGHTNESS_UP:
		case OP_BRIGHTNESS_DOWN:
		case OP_BRIGHTNESS_MIN:
		case OP_BRIGHTNESS_MAX:
		case OP_DIM_RECOVER:
			bd->level = level;
			bd->dimmed = 0;
			break;
		case OP_DIM_LIGHT:
			bd->dimmed = 1;
			break;
		case OP_DIM_TOTAL:
			bd->dimmed = 2;
			break;
		}

		if (ioctl(bd->fd, PMU_IOC_SET_BACKLIGHT, &level) >= 0)
			return level;
	}
	return -1;
}

int dim_backlight(struct backlight_data *bd, int op)
{
	switch (op) {
	case OP_DIM:
		if (bd->dimtime > DIMTIME_TOTAL) {                /* time to switch backlight completely off? */
			if (bd->dimmed != 2)                                             /* backlight already switched off? */
				set_backlight_level(bd, OP_DIM_TOTAL);    /* no, then lets do it */
		} else if (bd->dimtime > DIMTIME_LIGHT) {    /* time to switch backlight to minimum level? */
			if (bd->dimmed != 1)                                              /* backlight already dimed? */
				set_backlight_level(bd, OP_DIM_LIGHT);     /* no, then lets do it */
		}
		if (bd->dimmed != 2)
			bd->dimtime++;                                   /* increment timer */
		break;
	case OP_DIM_RECOVER:
		if (bd->dimmed)                                                           /* is backlight dimmed? */
			set_backlight_level(bd, OP_DIM_RECOVER);    /* yes, then recover level */
		bd->dimtime = 0;							   /* reset timer */
		break;
	}
	return ((DIMTIME_TOTAL - bd->dimtime) / 100);       /* time left in seconds */
}
