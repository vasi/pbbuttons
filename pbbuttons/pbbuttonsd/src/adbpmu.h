#ifndef INCLUDE_ADBPMU_H
#define INCLUDE_ADBPMU_H
/* ----------------------------------------------------------------------------
 * adbpmu.h
 * prototypes and definitions for adbpmu.c.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <pbbipc.h>
#include "serveripc.h"

#define OHARE_PMU	  9

#define ADB_BUFSIZE		32      /* Size of the ADB buffer, constant,
                                                               must not be changed !! */

#ifndef PMU_GET_BRIGHTNESS_BUTTON
#   define PMU_GET_BRIGHTNESS_BUTTON    0x49
#endif

#define TPMODE_NEXT		1
#define TPMODE_PREV		-1

/* definitions for input device config */
#define TRACKPAD_NOTAP	0
#define TRACKPAD_TAP	1
#define TRACKPAD_DRAG	2
#define TRACKPAD_LOCK	3

#define KEYBOARD_FNTOP	(1 << 0)

#define MAX_BATTERIES	2

/* Battery levels to check battery and signal warnings to the clients */
#define BAT_WARNLEVEL1	21	/* time remaining until shutdown*/
#define BAT_WARNLEVEL2	11	/* in minutes */
#define BAT_WARNLEVEL3	4

/* This value defined a hysteresis for the warnlevels. That means if for eg. the
    remaining time falls below BAT_WARNLEVEL2 the daemon switchs to
    warnlevel 2 and the time has to be raised above BAT_WARNLEVEL2 + this
    value to return to warnlevel 1. This reduces frequent battery warning popup
    windows around the BAT_WARNLEVELs due to power fluctuation.
    The hysteresis must not be greater than the lowest difference between two
    BAT_WARNLEVELs. */
#define BAT_HYSTERESIS	5

/* changeflags and masks for poll_pmu() */
#define PMUCH_POWER			0x01   /* power supply has changed from AC -> DC or vica versa */
#define PMUCH_LID			0x02   /* the lid has been opened or closed */
#define PMUCH_VOLUME		0x04   /* volume level on an OHARE-based Powerbook */
#define PMUCH_BRIGHTNESS	0x08   /* brightness level on an OHARE-based Powerbook */

struct pmuflags {
	char ac_power;		/* AC power connected */
	char coveropen;					/* Cover is open */
	char bat_present[MAX_BATTERIES];	/* Battery present */
	char bat_charging[MAX_BATTERIES];	/* Battery is charging */
};

struct adbpmu_data {
	int version;		/* PMU version */
	int fd;				/* filehandle of ADB device */
	struct pmuflags flags;	    /* misc PMU status information */
	int batwarnlevel;			/* current battery warnlevel */
	int batwarnlevel1;			/* battery warnlevels */
	int batwarnlevel2;
	int batwarnlevel3;
	int charge[MAX_BATTERIES];		/* current battery charge */
	int chargemax[MAX_BATTERIES];	/* max battery charge */
	int current[MAX_BATTERIES];		/* electrical currrent out of the batteries */
	int voltage[MAX_BATTERIES];		/* current battery voltage */
	int batteries;					/* how much batteries the computer have */
	int timeleft;					/* time until battery runs out of fuel. This value is
	                                                           low pass filtered to reduce fast signal fluctuation
	                                                           This filter doesn't reduce accuracy. */
	int volbutton;					/* PMU=9: level of volume button 0..64
								    justified to 0..100 */
	int brightbutton;				/* PMU=9: level of brightness button 0..64
								    justified to 0..15 */
};

/* prototypes */
void init_pmu_data(struct adbpmu_data *pd, int fd);
int poll_pmu(struct adbpmu_data *pd);
void handle_pmu_events(struct adbpmu_data *pd, struct msgport_data *mpd);
char get_button(struct adbpmu_data *pd, int button);
char get_cover_position(struct adbpmu_data *pd);
int get_pmu_version(struct adbpmu_data *pd);
void get_battery_status(struct adbpmu_data *pd);

int keyboard_get_config(int fd);
void keyboard_set_config(int fd, int config);
int keyboard_get_dev(int fd);
int trackpad_get_config(int fd);
void trackpad_set_config(int fd, int config);
int trackpad_get_dev(int fd);
void trackpad_set_prgmode(int fd, int dev, int mode);

int send_pmu_request(int fd, unsigned char *buffer, int params, ...);
int adb_read_reg(int fd, unsigned char *ADBBuffer, int dev, int reg);
int adb_write_reg(int fd, unsigned char *ADBBuffer, int len, int dev, int reg);

#endif    /* INCLUDE_ADBPMU_H */
