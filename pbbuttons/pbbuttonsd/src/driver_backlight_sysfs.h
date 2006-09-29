#ifndef INCLUDE_DRIVER_BACKLIGHT_SYSFS_H
#define INCLUDE_DRIVER_BACKLIGHT_SYSFS_H
/* ----------------------------------------------------------------------------
 * driver_backlight_sysfs.h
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

/* public prototypes driver SysFS backlight */	
struct driver_backlight *driver_backlight_sysfs_init (struct tagitem *taglist);


#endif    /* INCLUDE_DRIVER_BACKLIGHT_SYSFS_H */
