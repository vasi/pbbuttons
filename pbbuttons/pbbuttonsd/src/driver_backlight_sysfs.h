#ifndef INCLUDE_DRIVER_BACKLIGHT_SYSFS_H
#define INCLUDE_DRIVER_BACKLIGHT_SYSFS_H
/**
 * @brief Low level backlight driver for SysFS backlight controller.
 *
 * This file contains some definitions and the prototypes for the
 * SysFs kernel backlight driver.
 
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation
 * (http://www.gnu.org/licenses/gpl.html)
 *
 * @file    src/driver_backlight_sysfs.h
 * @author  Matthias Grimm <matthias.grimm@users.sourceforge.net>
 */

#include <pbbtaglist.h>

/* public prototypes driver SysFS backlight */	
struct driver_backlight *driver_backlight_sysfs_init ();


#endif    /* INCLUDE_DRIVER_BACKLIGHT_SYSFS_H */
