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

#define OHARE_PMU 9

/* This function switches the kernel backlight control off. This is part
    of the PPC kernel branch since versoin 2.4.18-rc2-benh. It does
    nothing with older kernels. For those kernels a separate kernel
    patch is nessecary to get backlight control in user space. */
void init_backlight(struct backlight_data *bd, int fd, int pmu)
{
	bd->fd = fd;
	bd->dimmed = 0;
	if (pmu != OHARE_PMU)
		ioctl(fd, PMU_IOC_GRAB_BACKLIGHT, 0);
	ioctl(fd, PMU_IOC_GET_BACKLIGHT, &bd->level);
}

int set_backlight_level(struct backlight_data *bd, int level)
{
	if (level > BACKLIGHT_MAX)
		level = BACKLIGHT_MAX;
	if (level < BACKLIGHT_OFF)
		level = BACKLIGHT_OFF;
	bd->level = level;
	return change_backlight_level(bd, OP_BRIGHTNESS_SET);
}

int change_backlight_level(struct backlight_data *bd, int op)
{
	int level = 0;

	if (((op == OP_DIM_RECOVER) && (bd->dimmed == 0)) ||
	     ((op == OP_DIM_LIGHT) && (bd->dimmed >= 1)) ||
	     ((op == OP_DIM_OFF) && (bd->dimmed == 2)))
		return bd->level;

	if (ioctl(bd->fd, PMU_IOC_GET_BACKLIGHT, &level) >= 0) {
		if ((level > 1) && (bd->dimmed))          /* someone else increased brightness? */
			bd->dimmed = 0;                       /* so we can't stay dimmed. */
		if ((bd->dimmed == 0) && (op != OP_BRIGHTNESS_SET))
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
			if (level > BACKLIGHT_OFF)  /* if level = 0 then let it as it is because it is the user's will */
				level = BACKLIGHT_MIN;  /* otherwise set it to minimum level */
			break;
		case OP_DIM_OFF:
			level = BACKLIGHT_OFF;
			break;
		case OP_DIM_RECOVER:
			if (level == BACKLIGHT_OFF)
				level = BACKLIGHT_MIN;    /* don't recover zero display brightness */
			break;
		}

		switch (op) {
		case OP_BRIGHTNESS_UP:
		case OP_BRIGHTNESS_DOWN:
		case OP_BRIGHTNESS_MIN:
		case OP_BRIGHTNESS_MAX:
		case OP_BRIGHTNESS_SET:
		case OP_DIM_RECOVER:
			bd->level = level;
			bd->dimmed = 0;
			break;
		case OP_DIM_LIGHT:
			bd->dimmed = 1;
			break;
		case OP_DIM_OFF:
			bd->dimmed = 2;
			break;
		}

		if (ioctl(bd->fd, PMU_IOC_SET_BACKLIGHT, &level) >= 0)
			return level;
	}
	return -1;
}

