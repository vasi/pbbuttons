#ifndef INCLUDE_DRIVER_BACKLIGHT_PMU_H
#define INCLUDE_DRIVER_BACKLIGHT_PMU_H
/* ----------------------------------------------------------------------------
 * driver_backlight_pmu.h
 * prototypes and definitions for a low level backlight driver.
 *
 * Copyright 2002-2006 Matthias Grimm
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <pbbtaglist.h>

#define PMUBRIGHTNESSMAX		15      /* from asm/backlight.h */

#ifndef PMU_IOC_GRAB_BACKLIGHT
#define PMU_IOC_GRAB_BACKLIGHT	_IOR('B', 6, 0)
#endif

/* public prototypes driver PMU backlight */	
struct driver_backlight *driver_backlight_pmu_init (struct tagitem *taglist);

#endif    /* INCLUDE_DRIVER_BACKLIGHT_PMU_H */
