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
	int p, rc = 0;

	p = pd->flags.ac_power;
	get_battery_status(pd);
	if (p != pd->flags.ac_power)
		rc |= PMUCH_POWER;        /* power supply has changed */

	p = pd->flags.coveropen;
	pd->flags.coveropen = get_cover_position(pd);
	if (p != pd->flags.coveropen)
		rc |= PMUCH_LID;               /* lid was opend or closed */

	pd->flags.volbutton = get_button(pd, PMU_GET_VOLBUTTON);
	pd->flags.brightbutton = get_button(pd, PMU_GET_BRIGHTBUTTON);
	return rc;
}

void handle_pmu_events(struct adbpmu_data *pd, struct msgport_data *mpd)
{
	int n, wl, time = 0, batteries = 0;
	int warnlevel[] = {1200,                      pd->batwarnlevel1 + BAT_HYSTERESIS,
	                           pd->batwarnlevel1, pd->batwarnlevel2 + BAT_HYSTERESIS,
				   pd->batwarnlevel2, pd->batwarnlevel3 + BAT_HYSTERESIS,
				   pd->batwarnlevel3, 1,
				   1,                            0};

	for (n=0; n < MAX_BATTERIES; n++)
		if (pd->flags.bat_present[n] == 1) {       /* battery present ? */
			batteries++;
		}
	time = pd->timeleft;

	if (batteries) {
		if (pd->flags.ac_power)      /* if battery is charging */
			wl = 0;                          /* we don't need to calculate warnlevels */
		else {
			time /= 60;
			wl = pd->batwarnlevel;
			if (time >= 0) {
				for (n=4; n >= 0; n--)
					if (time < warnlevel[2*n])
						if (time >= warnlevel[2*n+1]) {
							wl = n;
							break;
						}
				if (wl > pd->batwarnlevel) {
					distribute_to_clients(mpd, BATWARNING, (time<<3) | wl);
					if (wl == 4) {
						system("shutdown -h now");
						sleep(10);
					}
				}
			}
		}
		pd->batwarnlevel = wl;
	}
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
	int charge, chargemax, current, voltage, timeleft[MAX_BATTERIES];
	int time_rem = 0;
#ifdef DEBUG
	static int old = 0;
#endif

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
		charge = chargemax = current = voltage = timeleft[n] = 0;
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
						timeleft[n] = atoi(strtok(0, ":\n"));
					} else
						strtok(0,":\n");
				}
			}
			fclose(fd);
		} else
			pd->flags.bat_present[n] = 0;                   /* battery not present */

		pd->charge[n] = charge;
		pd->chargemax[n] = chargemax;
		pd->current[n] = current;
		pd->voltage[n] = voltage;
	}

           /*  During plug and unplug of the AC connector it could happen that the pmu time
	       remaining temporarely is set to zero. In this case we freeze the timeleft and wait
	       until the pmu time remaining value returns to a valid value */

	current = 0;
	for (n=0; n < batcount; n++)
		current += pd->current[n];      /* current electrical current out of or into the batteries */

	if (current < 0) {                                /* computer runs on battery */
		for (n=0; n < batcount; n++) {
			if ((timeleft[n] > 0) || (pd->charge[n] == 0))           /* is /proc/pmu reliable ? */
				time_rem += timeleft[n];                                  /* then use it */
			else if (pd->version == OHARE_BASED_PMU)     /* otherwise calculate it by yourself */
				time_rem += pd->charge[n] * 274 / (-current);  /* formula for old Notebooks */
			else
				time_rem += pd->charge[n] * 3600 / (-current);  /* formula for modern Notebools */
		}
	} else
		time_rem = -1;

	if (time_rem != -1) {
		if (pd->timeleft >= 0)
			time_rem  = pd->timeleft + (time_rem - pd->timeleft) / 8;   /* very simple low pass filter */
		pd->timeleft = time_rem;
	}

#ifdef DEBUG
	if (old != (time_rem - current)) {
		printf("AC: %d Abs current: %d rem.: %d min, bat. time rem: %d min\n",pd->flags.ac_power, current, time_rem/60, pd->timeleft/60);
		printf("   Left: current %d charge %d  time %d Right: current %d charge %d time %d\n",pd->current[0], pd->charge[0],timeleft[0], pd->current[1], pd->charge[1], timeleft[1]);
		old = time_rem - current;
	}
#endif
}


/* ------------------  POWER MAC SPECIFIC KEYBOARD FUNCTIONS ------------------- */

int keyboard_get_config(int fd)
{
	unsigned char ADBBuffer[ADB_BUFSIZE];
	int n, dev, config = -1;

	if ((dev = keyboard_get_dev(fd)) > 0) {
		n = adb_read_reg(fd, ADBBuffer, dev, 1);
		if (n > 0) {
			config = 0;
			config |= ADBBuffer[3] & 0x01 ? KEYBOARD_FNTOP : 0;
		}
	}
	return config;
}

void keyboard_set_config(int fd, int config)
{
	unsigned char ADBBuffer[ADB_BUFSIZE];
	int n, dev;

	if ((dev = keyboard_get_dev(fd)) > 0) {
		n = adb_read_reg(fd, ADBBuffer, dev, 1);
		if (n > 0) {
			ADBBuffer[3] &= 0xfe;
			ADBBuffer[3] |= (config & KEYBOARD_FNTOP) ? 0x01 : 0x00;
			adb_write_reg(fd, ADBBuffer, n, dev, 1);
		}
	}
}

int keyboard_get_dev(int fd)
{
	unsigned char ADBBuffer[ADB_BUFSIZE];
	int n;

	for (n=1; n<16; n++) {
		if ((adb_read_reg(fd, ADBBuffer, n, 3)) > 0) {
			if (((ADBBuffer[2] & 0x0f)  == 2) &&            /* device id = keyboard */
			     ((ADBBuffer[3] & 0xc0) == 0xc0)) {        /* keyboard type */
				return n;
			}
		}
	}
	return -1;
}

/* -------------------- POWER MAC SPECIFIC TRACKPAD FUNCTIONS ------------------ */

int trackpad_get_config(int fd)
{
	unsigned char ADBBuffer[ADB_BUFSIZE];
	int n, dev, config = -1;

	if ((dev = trackpad_get_dev(fd)) > 0) {
		trackpad_set_prgmode(fd, dev, 1);
		n = adb_read_reg(fd, ADBBuffer, dev, 2);
		if (n > 0) {
			if (ADBBuffer[5] == 0xff)
				config = TRACKPAD_LOCK;
			else if (ADBBuffer[3] == 0x94)
				config = TRACKPAD_DRAG;
			else if (ADBBuffer[2] == 0x99)
				config = TRACKPAD_TAP;
			else
				config = TRACKPAD_NOTAP;
		}
		trackpad_set_prgmode(fd, dev, 0);
	}
	return config;
}

void trackpad_set_config(int fd, int config)
{
	unsigned char ADBBuffer[ADB_BUFSIZE];
	int n, dev;

	if ((dev = trackpad_get_dev(fd)) > 0) {
		trackpad_set_prgmode(fd, dev, 1);
		n = adb_read_reg(fd, ADBBuffer, dev, 2);
		if (n > 0) {
			ADBBuffer[2] = (config < TRACKPAD_TAP) ? 0x19 : 0x99;
			ADBBuffer[3] = (config < TRACKPAD_DRAG) ? 0x14 : 0x94;
			ADBBuffer[5] = (config < TRACKPAD_LOCK) ? 0xb2 : 0xff;
			adb_write_reg(fd, ADBBuffer, n, dev, 2);
		}
		trackpad_set_prgmode(fd, dev, 0);
	}
}

int trackpad_get_dev(int fd)
{
	unsigned char ADBBuffer[ADB_BUFSIZE];
	int n;

	for (n=1; n<16; n++) {
		if ((adb_read_reg(fd, ADBBuffer, n, 1)) > 4) {
			if ((ADBBuffer[2] == 0x74) &&
			     (ADBBuffer[3] == 0x70) &&		/* 'tpad' */
			     (ADBBuffer[4] == 0x61) &&
			     (ADBBuffer[5] == 0x64)) {
				return n;
			}
		}
	}
	return -1;
}

void trackpad_set_prgmode(int fd, int dev, int mode)
{
	unsigned char ADBBuffer[ADB_BUFSIZE];
	int n;

	n = adb_read_reg(fd, ADBBuffer, dev, 1);
	if (n > 0) {
		ADBBuffer[8] = mode ? 0x0d : 0x03;
		adb_write_reg(fd, ADBBuffer, n, dev, 1);
		adb_read_reg(fd, ADBBuffer, dev, 2);             /* nessecary to activate program mode ! */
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

/* This function reads a register from an ADB device into a Buffer. The data starts
   at byte 1 in buffer. Byte 0 contains the Packettype and could be ignored.
   The funtion returns the count of valid data bytes in the buffer (excluding byte 0) */
int adb_read_reg(int fd, unsigned char *ADBBuffer, int dev, int reg)
{
	int n;

	ADBBuffer[0] = ADB_PACKET;
	ADBBuffer[1] = ADB_READREG(dev, reg);
	if ((write(fd, ADBBuffer, 2)) != 2)
		return -1;
	n = read(fd, ADBBuffer+1, ADB_BUFSIZE-1);
	return n;
}

/* This function writes a register into an ADB device. The first two bytes of the
   buffer are set by this funtion. */
int adb_write_reg(int fd, unsigned char *ADBBuffer, int len, int dev, int reg)
{
	int n;
	len++;     /* take care about the command byte */
	ADBBuffer[0] = ADB_PACKET;
	ADBBuffer[1] = ADB_WRITEREG(dev, reg);
	if ((write(fd, ADBBuffer, len)) != len)
		return -1;
	n = read(fd, ADBBuffer+1, ADB_BUFSIZE-1);
	return 0;
}

