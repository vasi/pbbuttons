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

#define ADB_BUFSIZE		32      /* Size of the ADB buffer, constant,
                                                               must not be changed !! */

#define PMU_TYPE_OHARE			9	/* 2400, 3400, 3500 (old G3 powerbook) */
#define PMU_TYPE_HEATHROW		10	/* PowerBook G3 series Wallstreet*/
#define PMU_TYPE_PADDINGTON		11	/* 1999 PowerBook G3 Lombard*/
#define PMU_TYPE_KEYLARGO		12	/* Core99 motherboard, Pismo, Titanium */

#define MAX_BATTERIES	2

/* Battery levels to check battery and signal warnings to the clients */
#define BAT_WARNLEVEL1	20		/* time remaining until shutdown*/
#define BAT_WARNLEVEL2	10		/* in minutes */
#define BAT_WARNLEVEL3	2
/* This value defined a hysteresis for the warnlevels. That means if for eg. the
    remaining time falls below BAT_WARNLEVEL2 the daemon switchs to
    warnlevel 2 and the time has to be raised above BAT_WARNLEVEL2 + this
    value to return to warnlevel 1. This reduces frequent battery warning popup
    windows around the BAT_WARNLEVELs due to power fluctuation.
    The hysteresis must not be greater than the lowest difference between two
    BAT_WARNLEVELs. */
#define BAT_HYSTERESIS	5

struct pmuflags {
	char ac_power;		/* AC power connected */
	char coveropen;					/* Cover is open */
	char bat_present[MAX_BATTERIES];	/* Battery present */
	char bat_charging[MAX_BATTERIES];	/* Battery is charging */
	char volbutton;
	char brightbutton;
	char interrupts;
};

struct adbpmu_data {
	int version;		/* PMU version */
	int fd;				/* filehandle of ADB device */
	struct pmuflags flags;		/* misc PMU status information */
	int batwarnlevel;				/* current battery warnlevel */
	int charge[MAX_BATTERIES];		/* current battery charge in percent*/
	int current[MAX_BATTERIES];		/* electrical currrent out of the batteries */
	int voltage[MAX_BATTERIES];		/* current battery voltage */
	int timeleft[MAX_BATTERIES];		/* time until battery runs out of fuel. This value is
	                                                           low pass filtered to reduce fast signal fluctuation
	                                                           This filter doesn't reduce accuracy. */
};

/* prototypes */
void init_pmu_data(struct adbpmu_data *pd, int fd);
void poll_pmu(struct adbpmu_data *pd);
void handle_pmu_events(struct adbpmu_data *pd, struct msgport_data *mpd);
char get_button(struct adbpmu_data *pd, int button);
char get_cover_position(struct adbpmu_data *pd);
int get_pmu_version(struct adbpmu_data *pd);
void get_battery_status(struct adbpmu_data *pd, int battery);

int send_pmu_request(int fd, unsigned char *buffer, int params, ...);

#endif    /* INCLUDE_ADBPMU_H */
