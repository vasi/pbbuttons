/* ----------------------------------------------------------------------------
 * adbpmu.c
 * functions to handle PMU events.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <linux/adb.h>
#include <linux/pmu.h>
#include <sys/types.h>

#include "adbpmu.h"

void init_pmu_data(struct adbpmu_data *pd, int fd)
{
	pd->fd = fd;
	pd->version = get_pmu_version(pd);
	pd->batwarnlevel = 0;
	poll_pmu(pd);
}

/* This function polls data from the PMU and returns roughly what has changed
   since the last poll. The return value is a bitfield */
int poll_pmu(struct adbpmu_data *pd)
{
	int pre, rc = 0;

	pre = pd->flags.ac_power;
	get_battery_status(pd);
	if (pd->flags.ac_power != pre)
		rc |= PMUCH_POWER;        /* power supply has changed */

	pd->flags.volbutton = get_button(pd, PMU_GET_VOLBUTTON);
	pd->flags.brightbutton = get_button(pd, PMU_GET_BRIGHTBUTTON);
	pd->flags.coveropen = get_cover_position(pd);
	return rc;
}

void handle_pmu_events(struct adbpmu_data *pd, struct msgport_data *mpd)
{
	int n, wl, time = 0;
	int warnlevel[] = {1200,                         BAT_WARNLEVEL1 + BAT_HYSTERESIS,
	                           BAT_WARNLEVEL1, BAT_WARNLEVEL2 + BAT_HYSTERESIS,
				   BAT_WARNLEVEL2, BAT_WARNLEVEL3 + BAT_HYSTERESIS,
				   BAT_WARNLEVEL3, 0};

	for (n=0; n < MAX_BATTERIES; n++)
		if (pd->flags.bat_present[n] == 1)       /* battery present ? */
			time += pd->timeleft[n];

	time /= 60;
	wl = pd->batwarnlevel;
	if (time > 0) {
		for (n=3; n >= 0; n--)
			if (time < warnlevel[2*n])
				if (time > warnlevel[2*n+1]) {
					wl = n;
					break;
				}
		if (wl > pd->batwarnlevel)
			distribute_to_clients(mpd, BATWARNING, (time<<2) | wl);
	}
	pd->batwarnlevel = wl;
}

char get_button(struct adbpmu_data *pd, int button)
{
	int count;
	unsigned char buffer[ADB_BUFSIZE];

	count = send_pmu_request(pd->fd, buffer, 1, button);
	if (count == 2)
		return buffer[1];  /* !!! not verified !!! Should be 1 for pressed and 0 for released */
	else
		return -1;      /* not available or invalid */
}

char get_cover_position(struct adbpmu_data *pd)
{
	int count;
	unsigned char buffer[ADB_BUFSIZE];

	count = send_pmu_request(pd->fd, buffer, 1, PMU_GET_COVER);
	if (count == 2)
		return (buffer[1] & PMU_ENV_LID_CLOSED);
	else
		return -1;     /* not available or invalid */
}

int get_pmu_version(struct adbpmu_data *pd)
{
	int count;
	unsigned char buffer[ADB_BUFSIZE];

	count = send_pmu_request(pd->fd, buffer, 1, PMU_GET_VERSION);
	if (count == 2)
		return buffer[1];
	else
		return -1;
}

/* This function gets the battery status from the PMU kernel driver via /proc/pmu
   and fill all battery slots of struct adbpmu, also if less batteries are present.The
   following flags were set accordingly: ac_power, bat_present and charging. */
void get_battery_status(struct adbpmu_data *pd)
{
	FILE *fd;
	char buffer[100], *tag;
	int val, n, batcount = 0;
	int charge, chargemax, current, voltage, timeleft;

	if ((fd = fopen("/proc/pmu/info","r"))) {
		while(fgets(buffer, 100, fd)) {
			if ((tag=strtok(buffer,":\n"))) {
				if (!strncmp("AC Power", tag, 8)) {
					pd->flags.ac_power = atoi(strtok(0,":\n"));
				} else if (!strncmp("Battery count", tag, 13)) {
					batcount = atoi(strtok(0,":\n"));
				} else
					strtok(0,":\n");
			}
		}
		fclose(fd);
	}

	for (n=0; n < MAX_BATTERIES; n++) {
		charge = chargemax = current = voltage = timeleft = 0;
		sprintf(buffer, "/proc/pmu/battery_%i", n);
		if ((n < batcount) && (fd = fopen(buffer, "r"))) {
			while (fgets(buffer,100, fd)) {
				if ((tag = strtok(buffer, ":\n"))) {
					if (!strncmp("flags", tag, 5)) {
						val = atoi (strtok(0, ":\n"));
						pd->flags.bat_present[n] = val & 1;      /* battery present ? */
						pd->flags.bat_charging[n] = (val & 2) >> 1;
					} else if (!strncmp("charge", tag, 6)) {
						charge = atoi(strtok(0, ":\n"));
					} else if (!strncmp("max_charge", tag, 9)) {
						chargemax = atoi(strtok(0,":\n"));
					} else if (!strncmp("current", tag, 7)) {
						current = atoi(strtok(0, ":\n"));
					} else if (!strncmp("voltage", tag, 7)) {
						voltage = atoi(strtok(0,":\n"));
					} else if (!strncmp("time rem.", tag, 8)) {
						timeleft = atoi(strtok(0, ":\n"));
					} else
						strtok(0,":\n");
				}
			}
			fclose(fd);
		} else
			pd->flags.bat_present[n] = 0;                   /* battery not present */

		pd->charge[n] = charge * 100 / chargemax;
		pd->current[n] = current;
		pd->voltage[n] = voltage;

           /*  During plug and unplug of the AC connector it could happen that the pmu time
	       remaining temporarely is set to zero. In this case we freeze the timeleft and wait
	       until the pmu time remaining value returns to a valid value */

		if (timeleft)
			pd->timeleft[n] += (timeleft - pd->timeleft[n]) / 8;   /* very simple low pass filter */
	}
}

/* ----------------------------- LOW LEVEL ADB FUNCTIONS ---------------------------- */

/* This function sends a request to the PMU via the ADB bus and reads
    the result. If successful the count of valid data bytes in the buffer will be
     returned, otherwise -1 */
int send_pmu_request(int fd, unsigned char *buffer, int params, ...)
{
	va_list list;
	int n, x;

	if (params < 0 || params > 30)
		return -1;

	buffer[0] = PMU_PACKET;
	va_start(list, params);
	for (x = 0; x < params; ++x)
		buffer[x+1] = va_arg(list, int);
	va_end(list);

	n = write(fd, buffer, x+1);
	if ((n != x+1) || (n == -1))
		return -1;
	if ((n = read(fd, buffer, ADB_BUFSIZE)) < 0)
		return -1;
	return n;
}
