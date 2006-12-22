#ifndef INCLUDE_DRIVER_BACKLIGHT_X1600_H
#define INCLUDE_DRIVER_BACKLIGHT_X1600_H
/**
 * @brief Low level backlight driver for ATI X1600 graphics card.
 *
 * This file contains some definitions and the prototypes for the
 * X1600 backlight driver.
 
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation
 * (http://www.gnu.org/licenses/gpl.html)
 *
 * @file    src/driver_backlight_x1600.h
 * @author  Stefan Bruda <bruda@cs.ubishops.ca> 
 * @author  Matthias Grimm <matthias.grimm@users.sourceforge.net>
 */

#define INREG(addr)	      readl(memory+addr)
#define OUTREG(addr,val)  writel(val, memory+addr)

#define X1600BRIGHTNESSMAX  255

static inline unsigned int readl(const volatile void *addr) {
	return *(volatile unsigned int*) addr;
}

static inline void writel(unsigned int b, volatile void *addr) {
	*(volatile unsigned int*) addr = b;
}

struct driver_backlight *driver_backlight_x1600_init ();

#endif    /* INCLUDE_DRIVER_BACKLIGHT_X1600_H */
