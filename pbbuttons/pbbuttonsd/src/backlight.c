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
void init_backlight(int fd)
{
	ioctl(fd, PMU_IOC_GRAB_BACKLIGHT, 0);
}

int set_backlight_level(int fd, int op)
{
	int level = 0;

	if (ioctl(fd, PMU_IOC_GET_BACKLIGHT, &level) >= 0) {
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
		}
		if (ioctl(fd, PMU_IOC_SET_BACKLIGHT, &level) >= 0)
			return level;
	}
	return -1;
}
