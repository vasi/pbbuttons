#ifndef INCLUDE_MODULE_APM_H
#define INCLUDE_MODULE_APM_H
/* ----------------------------------------------------------------------------
 * module_apm.h
 * prototypes and definitions for the power management module apm.
 *
 * Copyright 2004 Matthias Grimm
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <pbbtaglist.h>
#include <linux/apm_bios.h>

#define DEFAULT_APM		"/dev/apm_bios"
#define DEFAULT_BATLOG		"/var/lib/pbbuttons/%03d_battery.log"
#define DEFAULT_BATCYCLE	"/var/lib/pbbuttons/battery.cycle"

#ifndef APM_32_BIT_SUPPORT
#define APM_32_BIT_SUPPORT      0x0002
#endif

/* Encodings for apm_info  */
#define AC_LINE_STATUS_OFF      (0)
#define AC_LINE_STATUS_ON       (1)
#define AC_LINE_STATUS_BACKUP   (2)
#define AC_LINE_STATUS_UNKNOWN  (0xff)

#define BATTERY_STATUS_HIGH     (0)
#define BATTERY_STATUS_LOW      (1)
#define BATTERY_STATUS_CRITICAL (2)
#define BATTERY_STATUS_CHARGING (3)
#define BATTERY_STATUS_ABSENT   (4)
#define BATTERY_STATUS_UNKNOWN  (0xff)

#define BATTERY_FLAGS_HIGH      (0x1)
#define BATTERY_FLAGS_LOW       (0x2)
#define BATTERY_FLAGS_CRITICAL  (0x4)
#define BATTERY_FLAGS_CHARGING  (0x8)
#define BATTERY_FLAGS_ABSENT    (0x80)

#define BATTERY_PERCENTAGE_UNKNOWN  (-1)
#define BATTERY_TIME_UNKNOWN        (-1)

#define BATLOG_NONE_NAME	"none"
#define BATLOG_CYCLE_NAME	"cycle"
#define BATLOG_LOG_NAME		"log"
enum {BATLOG_NONE, BATLOG_CYCLE, BATLOG_LOG, BATLOG_LAST=BATLOG_LOG};

enum {MODE_SUSPEND, MODE_STANDBY};

struct modflags_apm {
	unsigned int ac_power:1;       /* set by /proc/apm */
	unsigned int bat_present:1;    /*         "        */
	unsigned int sleepsupported:1;
	unsigned int goto_sleep:1;     /* delayed function triggered */
	unsigned int :0;
};

/* public prototypes */
int apm_init (struct tagitem *taglist);
int apm_exit ();

/* private prototypes */
void apm_secure (struct tagitem *taglist);
void apm_query (struct tagitem *taglist);
void apm_configure (struct tagitem *taglist);
int apm_handle_tags (int cfgure, struct tagitem *taglist);
void apm_event_handler (int fd);
void apm_timer (struct tagitem *taglist);

void apm_update_batteryinfo (int cf);
void activate_sleepmode ();

int batlog_setup();
void batlog_save();
void batlog_write(long timerem);

#endif    /* INCLUDE_MODULE_APM_H */
