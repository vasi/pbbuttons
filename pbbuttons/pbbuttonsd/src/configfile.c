/* ----------------------------------------------------------------------------
 * configfile.c
 * functions to read or write the configfile.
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
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>

#include "configfile.h"
#include "event.h"
#include "errorcodes.h"

int read_configfile(struct init *md)
{
	FILE *fd;
	char buffer[100], *tag, *arg, *dest;
	struct adbpmu_data *pd = &md->pmu_data;
	char *tpmodes[] = {"notap", "tap", "drag", "lock"};
	char *kbdmodes[] = {"fkeyslast","fkeysfirst"};
	int n, err = ERR_OK;                                       /* the configfile is nice to have */

	if ((fd = fopen(md->configfile, "r"))) {
		while ((err == 0) && (fgets(buffer,100, fd))) {
			if (buffer[0] != '#') {
				cleanup_buffer(buffer);
				if ((tag = strtok(buffer, "=\n"))) {
					arg = strtok(0, "#;=\n");
					if (!strcmp("pmu", tag)) {
						md->errsource = dest = strncpy(md->pmudev, arg, DEVBUFFERLEN);
						err = (dest[DEVBUFFERLEN-1]) ? ERR_PATHTOLONG : check_devorfile(dest, TYPE_CHARDEV);
					} else if (!strcmp("adb", tag)) {
						md->errsource = dest = strncpy(md->adbdev, arg, DEVBUFFERLEN);
						err = (dest[DEVBUFFERLEN-1]) ? ERR_PATHTOLONG : check_devorfile(dest, TYPE_CHARDEV);
					} else if (!strcmp("mixer", tag)) {
						md->errsource = dest = strncpy(md->mixerdev, arg, DEVBUFFERLEN);
						err = (dest[DEVBUFFERLEN-1]) ? ERR_PATHTOLONG : check_devorfile(dest, TYPE_CHARDEV);
					} else if (!strcmp("cdrom", tag)) {
						md->errsource = dest = strncpy(md->cdromdev, arg, DEVBUFFERLEN);
						err = (dest[DEVBUFFERLEN-1]) ? ERR_PATHTOLONG : check_devorfile(dest, TYPE_BLKDEV);
					} else if (!strcmp("brightnessup", tag)) {
						get_key_and_modifier(arg, &md->keybrightup, &md->modbrightup);
						md->modbrightup &= ~MOD_SHIFT;    /* no shift modifier allowed */
					} else if (!strcmp("brightnessdown", tag)) {
						get_key_and_modifier(arg, &md->keybrightdn, &md->modbrightdn);
						md->modbrightdn &= ~MOD_SHIFT;    /* no shift modifier allowed */
					} else if (!strcmp("volumeup", tag)) {
						get_key_and_modifier(arg, &md->keyvolup, &md->modvolup);
						md->modvolup &= ~MOD_SHIFT;    /* no shift modifier allowed */
					} else if (!strcmp("volumedown", tag)) {
						get_key_and_modifier(arg, &md->keyvoldn, &md->modvoldn);
						md->modvoldn &= ~MOD_SHIFT;    /* no shift modifier allowed */
					} else if (!strcmp("mute", tag)) {
						get_key_and_modifier(arg, &md->keymute, &md->modmute);
					} else if (!strcmp("ejectcd", tag)) {
						get_key_and_modifier(arg, &md->keyejectcd, &md->modejectcd);
					} else if (!strcmp("snooze", tag)) {
						get_key_and_modifier(arg, &md->keysnooze, &md->modsnooze);
					} else if (!strcmp("tpmodeup", tag)) {
						get_key_and_modifier(arg, &md->keytpmodeup, &md->modtpmodeup);
					} else if (!strcmp("tpmodedown", tag)) {
						get_key_and_modifier(arg, &md->keytpmodedn, &md->modtpmodedn);
					} else if (!strcmp("ejectdelay", tag)) {
						if (!strncmp("yes", arg, 3))
							md->flags.eject_delayed = 1;
					} else if (!strcmp("mixerdelay", tag)) {
						if (!strcmp("yes", arg))
							md->flags.mixer_delayed = 1;
					} else if (!strcmp("snoozedelay", tag)) {
						if (!strcmp("yes", arg))
							md->flags.snooze_delayed = 1;
					} else if (!strcmp("nosleep", tag)) {
						if (!strcmp("yes", arg))
							md->flags.dosleep = 0;
					} else if (!strcmp("batwarnlevel1", tag)) {
						pd->batwarnlevel1 = atoi (arg);
					} else if (!strcmp("batwarnlevel2", tag)) {
						pd->batwarnlevel2 = atoi (arg);
					} else if (!strcmp("batwarnlevel3", tag)) {
						pd->batwarnlevel3 = atoi (arg);
					} else if (!strcmp("tpmode", tag)) {
						for (n=3; n >= 0; n--)
							if (!strcmp(tpmodes[n], arg))
								md->trackpad_mode = n;
					} else if (!strcmp("kbdmode", tag)) {
						for (n=1; n >= 0; n--)
							if (!strcmp(kbdmodes[n], arg))
								md->keyboard_mode = n;
					} else
						strtok(0,"=\n");
				}
			}
		}
		md->lasterrno = errno;
		fclose(fd);

		if (err == 0) {         /* plausibility check of battery warnlevels */
			if ((pd->batwarnlevel1 == 0) ||
			    (pd->batwarnlevel2 == 0) ||
			    (pd->batwarnlevel3 == 0) ||
			    (pd->batwarnlevel3 >= pd->batwarnlevel2) ||
			    (pd->batwarnlevel2 >= pd->batwarnlevel1) ||
			    (pd->batwarnlevel2 - pd->batwarnlevel3 <= BAT_HYSTERESIS) ||
			    (pd->batwarnlevel1 - pd->batwarnlevel2 <= BAT_HYSTERESIS))
				err = ERR_WEIRDWARNLEVEL;
		}
	}
	return err;
}

/* This function removes all whitespaces from the buffer and convert the non-quoted
   letters to lower case. */
void cleanup_buffer(char *buffer)
{
	char *buf2 = buffer;
	int quoting = 0;

	while (*buffer != 0) {
		*buf2 = quoting ? *buffer++ : tolower(*buffer++);
		if ((*buf2 == '"') || (*buf2 == '\''))
			quoting = quoting ? 0 : 1;
		if ((*buf2 != ' ') && (*buf2 != '\t') && (*buf2 != '"') && (*buf2 != '\''))
			buf2++;
	}

}

void get_key_and_modifier(char *arg, unsigned short *key, unsigned short *mod)
{
	char *tag;
	int k;

	*mod = 0;
	tag = strtok(arg, "+\n");
	while (tag) {
		k = atoi (tag);
		if (k == 0) {
			if (!strncmp("shift", tag, 5))
				*mod |= MOD_SHIFT;
			else if (!strncmp("alt", tag, 3))
				*mod |= MOD_ALT;
			else if (!strncmp("ctrl", tag, 4))
				*mod |= MOD_CTRL;
		} else
			*key = k;
		tag = strtok(0, "+\n");
	}
}


