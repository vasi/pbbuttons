/* ----------------------------------------------------------------------------
 * event.c
 * code to handle events through the event device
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
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <linux/input.h>
#include <pbbipc.h>

#include "init.h"
#include "event.h"
#include "backlight.h"

void handle_keyb_event(struct init *md, int fd)
{
	struct input_event inp;
	if (read(fd, &inp, sizeof(inp)) == sizeof(inp))
		if (setup_modifier(md, inp.code, inp.value) == NO_MODIFIER)
			evaluatekeys(md, inp.code, inp.value);
}

void handle_button_event(struct init *md, int fd)
{
	struct input_event inp;
	if (read(fd, &inp, sizeof(inp)) == sizeof(inp))
		evaluatekeys(md, inp.code, inp.value);
}

int open_eventdev(short id, short mask)
{
	int i;
	int fd_tmp = -1;
	char filename[20];
	short ids[4];

	for (i = 0; i < 32; i++) {
		sprintf(filename, "/dev/input/event%d", i);
		fd_tmp = open(filename, O_RDONLY);
		if (fd_tmp >= 0) {
			ioctl(fd_tmp, EVIOCGID, ids);
			if ((ids[2] & mask) == id)
				break;
			close(fd_tmp);
			fd_tmp = -1;
		}
	}
	return fd_tmp;
}

int setup_modifier(struct init *md, unsigned short code, unsigned int value)
{
	if (value > 1) value = 1;   /* key repeated = pressed */
	switch (code)
	{
		case KEY_RIGHTSHIFT:
		case KEY_LEFTSHIFT:
			md->modifier = (md->modifier & ~(1 << MOD_SHIFT)) | (value << MOD_SHIFT);
			break;
		case KEY_RIGHTCTRL:
		case KEY_LEFTCTRL:
			md->modifier = (md->modifier & ~(1 << MOD_CTRL)) | (value << MOD_CTRL);
			break;
		case KEY_RIGHTALT:
		case KEY_LEFTALT:
			md->modifier = (md->modifier & ~(1 << MOD_ALT)) | (value << MOD_ALT);
			break;
		default:
			return NO_MODIFIER;
	}
	return MODIFIER;
}

void evaluatekeys(struct init *md, unsigned short code, unsigned int value)
{
	int mod = (md->modifier && (1 << MOD_SHIFT));
	int level, volume;
	char command[60];

	if (value) {
		if (code == md->keybrightup) {
			if (mod)
				level = set_backlight_level(md->fd_pmu, OP_BRIGHTNESS_MAX);
			else
				level = set_backlight_level(md->fd_pmu, OP_BRIGHTNESS_UP);
			distribute_to_clients(&md->mp_data, DISPLAYBRIGHTNESS, level);
		} else if (code == md->keybrightdn) {
			if (mod)
				level = set_backlight_level(md->fd_pmu, OP_BRIGHTNESS_MIN);
			else
				level = set_backlight_level(md->fd_pmu, OP_BRIGHTNESS_DOWN);
			distribute_to_clients(&md->mp_data, DISPLAYBRIGHTNESS, level);
		} else if (code == md->keyvolup) {
			volume = increment_master_volume(&md->sd_data, mod ? +10 : +1);
			set_slaves_volume(&md->sd_data);
			distribute_to_clients(&md->mp_data, DISPLAYVOLUME, volume);
		} else if (code == md->keyvoldn) {
			volume = increment_master_volume(&md->sd_data, mod ? -10 : -1);
			set_slaves_volume(&md->sd_data);
			distribute_to_clients(&md->mp_data, DISPLAYVOLUME, volume);
		} else if (code == md->keymute) {
			volume = increment_master_volume(&md->sd_data, 0);
			set_slaves_volume(&md->sd_data);
			distribute_to_clients(&md->mp_data, md->sd_data.mute ? DISPLAYMUTE : DISPLAYVOLUME, volume);
		} else if (code == md->keyejectcd) {
			if (md->flags.eject_delayed == 1) {
				if (value == 2) {
					md->eject_count ++;
					if (md->eject_count > 5) {
						sprintf(command, "eject %.50s", md->cdromdev);
						system(command);
						md->eject_count = 0;
					}
				} else
					md->eject_count = 0;
			} else {
				sprintf(command, "eject %.50s", md->cdromdev);
				system(command);
			}
		}
	}
}


