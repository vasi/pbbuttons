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

#include <stdarg.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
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

void poll_pmu(struct adbpmu_data *pd)
{
	int n;

	for (n=0; n < MAX_BATTERIES; n++)
		get_battery_status (pd, n);

	pd->flags.volbutton = get_button(pd, PMU_GET_VOLBUTTON);
	pd->flags.brightbutton = get_button(pd, PMU_GET_BRIGHTBUTTON);
	pd->flags.coveropen = get_cover_position(pd);

/*	count = send_pmu_request(pd->fd, buffer, 1, PMU_INT_ACK);   */
}

void handle_pmu_events(struct adbpmu_data *pd, struct msgport_data *mpd)
{
#ifdef DEBUG
	static int lasttime = 0;
#endif
	int n, wl, time = 0;
	int warnlevel[] = {1200,                         BAT_WARNLEVEL1 + BAT_HYSTERESIS,
	                           BAT_WARNLEVEL1, BAT_WARNLEVEL2 + BAT_HYSTERESIS,
				   BAT_WARNLEVEL2, BAT_WARNLEVEL3 + BAT_HYSTERESIS,
				   BAT_WARNLEVEL3, 0};

	for (n=0; n < MAX_BATTERIES; n++)
		if (pd->flags.bat_present[n] > 0)        /* we have at least one battery */
			if (pd->flags.ac_power == 0)      /* we are running on battery */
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

#ifdef DEBUG
	if (time != lasttime) {
		printf("warnlevel: %d, time remaining: %d\t%d\n", wl, time, time - lasttime);
		lasttime = time;
	}
#endif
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

/* This function gets the battery status from the PMU and put the calculated data into
   the right battery slot of struct adbpmu.The following flags were set accordingly:
   ac_power, bat_present an dcharging. */
void get_battery_status(struct adbpmu_data *pd, int battery)
{
	int count, i, j;
	int charge, chargemax, current, voltage, timeleft;
	int pcharge, vb;
	unsigned char buffer[ADB_BUFSIZE];
	int lrange[] = { 0, 275, 850, 1680, 2325,
				2765, 3160, 3500, 3830, 4115,
				4360, 4585, 4795, 4990, 5170,
				5340, 5510, 5710, 5930, 6150,
				6370, 6500
				};

	charge = chargemax = current = voltage = timeleft = 0;

	if (pd->version == PMU_TYPE_OHARE) {
		if (battery == 0) {
			count = send_pmu_request(pd->fd, buffer, 1, PMU_BATTERY_STATE);
			if (count > 0) {
				pd->flags.ac_power = buffer[1] & 1;			/* AC power connected ? */
				pd->flags.bat_present[battery] = (buffer[1] && 4);	/* battery present ? */
				pd->flags.bat_charging[battery] = 0;

#ifdef DEBUG
				if (pd->flags.bat_present[battery]) {
					vb = (buffer[2] << 8) | buffer[3];

					voltage = ((vb * 2650) + 726650)/100;
					current = *((signed char *)&buffer[6]);

					if ((!pd->flags.ac_power) && (current > 200))
						vb += (current - 200) * 15;
					else if (buffer[1] & 2)                        /* charging ? */
						vb = (vb - 10) * 100;

					i = (33000 - vb) / 10; j = i - (i % 100);
					if (j <= 0)
						charge = 0;
					else if (j >= 21)
						charge = 650000;
					else
						charge = (lrange[j + 1] - lrange[j]) * (i - j) + (lrange[j] * 100);
					charge = (1000 - charge / 650) / 10;

					if (buffer[1] & 0x40) {
						pcharge = (buffer[7] << 8) + buffer[8];
						if (pcharge > 6500)
							pcharge = 6500;
						pcharge *= 100;
						pcharge = (1000 - pcharge / 650) / 10;
						if (pcharge < charge)
							charge = pcharge;
					}

					chargemax = 100;
					timeleft = (charge * 274) / current;
					current = -current;

					if ((buffer[1] & 2) && (current > 0))
						pd->flags.bat_charging[battery] = 1;
				}
			} else
				pd->flags.bat_present[battery] = -1;    /* battery data invalid */
#else
			}
			pd->flags.bat_present[battery] = -1;    /* disable OHARE battery status, it is untested */
#endif
		} else
			pd->flags.bat_present[battery] = -1;    /* battery data invalid */
	} else {
		count = send_pmu_request(pd->fd, buffer, 2, PMU_SMART_BATTERY_STATE, battery+1);
		if ((count == 7) || (count == 11)) {
			pd->flags.ac_power = buffer[2] & 1;			/* AC power connected ? */
			pd->flags.bat_present[battery] = (buffer[2] && 4);	/* battery present ? */
			pd->flags.bat_charging[battery] = 0;
			if (pd->flags.bat_present[battery]) {
				switch(buffer[1]) {                    /* data format of PMU message */
					case 3:
					case 4:
						charge = buffer[3];
						chargemax = buffer[4];
						current = *((signed char *) &buffer[5]);
						voltage = buffer[6];
						break;
					case 5:
						charge = (buffer[3] << 8) | buffer[4];
						chargemax = (buffer[5] << 8) | buffer[6];
						current = *((signed short *) &buffer[7]);
						voltage = (buffer[9] << 8) | buffer[10];
						break;
				}
				if (current) {
					if (pd->flags.ac_power == 1) {
						if (current > 0)
							pd->flags.bat_charging[battery] = 1;
						timeleft = ((chargemax - charge) * 3600) / current;
					} else
						timeleft = (charge * 3600) / (-current);
				}
			}
		} else
			pd->flags.bat_present[battery] = -1;    /* battery data invalid */
	}
	pd->charge[battery] = charge * 100 / chargemax;
	pd->current[battery] = current;
	pd->voltage[battery] = voltage;
	pd->timeleft[battery] += (timeleft - pd->timeleft[battery]) / 8;   /* very simple low pass filter */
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

