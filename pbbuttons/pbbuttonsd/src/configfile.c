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
#include <malloc.h>
#include <sys/stat.h>

#include <pbb.h>

#include "input_manager.h"
#include "gettext_macros.h"
#include "configfile.h"

struct tagitem *
read_configfile (char *configfile)
{
  struct stat stat_buf;
  struct tagitem *taglist;
  char *buffer, *strptr, linebuffer[100], *token, *arg;
  int n, bufferlen;
  FILE *fd;

/* The itemnames in this table must be lower case because all non-quoted characters
   in the config file will be converted to lower case. Because of that the options in the
   config file are not case sensitive. */

  static struct cftitem cft[] = {
    /* module ipc */
    { "userallowed",       TAG_USERALLOWED,        0,                     cft_read_string },
    /* module powersave */
    { "onAC_sleep",        TAG_ONACSLEEP,          0,                     cft_read_bool },
    { "onAC_dim",          TAG_ONACDIM,            0,                     cft_read_bool },
    { "onAC_blank",        TAG_ONACBLANK,          0,                     cft_read_bool },
    { "onAC_Tsleep",       TAG_ONACTIMESLEEP,      0,                     cft_read_int },
    { "onAC_Tdim",         TAG_ONACTIMEDIM,        0,                     cft_read_int },
    { "onAC_Thdoff",       TAG_ONACTIMEHDOFF,      0,                     cft_read_int },
    { "onBattery_sleep",   TAG_ONBATTERYSLEEP,     0,                     cft_read_bool },
    { "onBattery_dim",     TAG_ONBATTERYDIM,       0,                     cft_read_bool },
    { "onBattery_blank",   TAG_ONBATTERYBLANK,     0,                     cft_read_bool },
    { "onBattery_Tsleep",  TAG_ONBATTERYTIMESLEEP, 0,                     cft_read_int },
    { "onBattery_Tdim",    TAG_ONBATTERYTIMEDIM,   0,                     cft_read_int },
    { "onBattery_Thdoff",  TAG_ONBATTERYTIMEHDOFF, 0,                     cft_read_int },
    { "SleepKey",          TAG_SLEEPKEY,           TAG_SLEEPMOD,          cft_read_key },
    { "SleepKeyDelay",     TAG_SLEEPKEYDELAY,      0,                     cft_read_int },
    { "BWL_first",         TAG_BWLFIRST,           0,                     cft_read_int },
    { "BWL_second",        TAG_BWLSECOND,          0,                     cft_read_int },
    { "BWL_last",          TAG_BWLLAST,            0,                     cft_read_int },
    { "Script_BatCritical",TAG_SCRIPTBATCRITICAL,  0,                     cft_read_string },
    { "Script_ProfChanged",TAG_SCRIPTPROFCHANGED,  0,                     cft_read_string },
    { "Script_HDSetup",    TAG_SCRIPTHDSETUP,      0,                     cft_read_string },
    { "EmergencyAction",   TAG_EMERGENCYACTION,    0,                     cft_read_ema },
    /* sleeplocks */
    { "CPULoad_sleeplock", TAG_CPULOADSLEEPLOCK,   0,                     cft_read_bool },
    { "CPULoad_min",       TAG_CPULOADMIN,         0,                     cft_read_int },
    { "CPULoad_period",    TAG_CPULOADPERIOD,      0,                     cft_read_int },
    { "NETLoad_sleeplock", TAG_NETLOADSLEEPLOCK,   0,                     cft_read_bool },
    { "NETLoad_min",       TAG_NETLOADMIN,         0,                     cft_read_int },
    { "NETLoad_period",    TAG_NETLOADPERIOD,      0,                     cft_read_int },
    { "NETLoad_device",    TAG_NETLOADDEV,         0,                     cft_read_string },
    /* module display */
    { "Brightness",        TAG_BRIGHTNESS,         0,                     cft_read_int },
    { "BrightnessUpKey",   TAG_BRIGHTNESSUPKEY,    TAG_BRIGHTNESSUPMOD,   cft_read_key },
    { "BrightnessDownKey", TAG_BRIGHTNESSDOWNKEY,  TAG_BRIGHTNESSDOWNMOD, cft_read_key },
    { "dev_FrameBuffer",   TAG_FRAMEBUFFERDEVICE,  0,                     cft_read_string },
    { "UseFBBlank",        TAG_BLANKFRAMEBUFFER,   0,                     cft_read_bool },
    /* module ossmixer */
    { "Volume",            TAG_VOLUME,             0,                     cft_read_int },
    { "Speakers_muted",    TAG_MUTE,               0,                     cft_read_bool },
    { "VolumeUpKey",       TAG_VOLUMEUPKEY,        TAG_VOLUMEUPMOD,       cft_read_key },
    { "VolumeDownKey",     TAG_VOLUMEDOWNKEY,      TAG_VOLUMEDOWNMOD,     cft_read_key },
    { "MuteKey",           TAG_MUTEKEY,            TAG_MUTEMOD,           cft_read_key },
    { "dev_Mixer",         TAG_MIXERDEVICE,        0,                     cft_read_string },
    { "MixerInitDelay",    TAG_MIXERINITDELAY,     0,                     cft_read_bool },
    { "MixerChannels",     TAG_MIXERCHANNELS,      0,                     cft_read_string },
    /* module cdrom */
    { "dev_CDROM",         TAG_CDROMDEVICE,        0,                     cft_read_string },
    { "EjectCDKey",        TAG_EJECTCDKEY,         TAG_EJECTCDMOD,        cft_read_key },
    { "EjectCDKeyDelay",   TAG_EJECTCDKEYDELAY,    0,                     cft_read_int },
    /* module pmac */
    { "dev_PMU",           TAG_PMUDEVICE,          0,                     cft_read_string },
    { "dev_ADB",           TAG_ADBDEVICE,          0,                     cft_read_string },
    { "replace_pmud",      TAG_REPLACEPMUD,        0,                     cft_read_bool },
    { "TPModeUpKey",       TAG_TPMODEUPKEY,        TAG_TPMODEUPMOD,       cft_read_key },
    { "TPModeDownKey",     TAG_TPMODEDOWNKEY,      TAG_TPMODEDOWNMOD,     cft_read_key },
    { "TPMode",            TAG_TPMODE,             0,                     cft_read_tpmode },
    { "KBDMode",           TAG_KBDMODE,            0,                     cft_read_kbdmode }};

  if ((stat(configfile, &stat_buf)) == -1) {
    print_error (_("WARNING: Couldn't read configfile [%s, %s], using defaults.\n"), configfile, strerror(errno));
    return NULL;
  }
  bufferlen = stat_buf.st_size;

  if ((buffer = (char *) malloc (bufferlen)) == 0) {
    print_error (_("WARNING: Couldn't read configfile [%s, out of memory], using defaults.\n"), configfile);
    return NULL;
  }

	taglist = (struct tagitem *) buffer;    /* moving pointer */
	strptr = buffer + bufferlen;         /* moving pointer */

	if ((fd = fopen(configfile, "r"))) {
		while (fgets(linebuffer,100, fd)) {
			if (linebuffer[0] != '#') {
				cleanup_buffer(linebuffer);
				if ((token = strtok(linebuffer, "=\n"))) {
					arg = strtok(0, "#;=\n");
					for (n=(sizeof(cft) / sizeof(struct cftitem) - 1); n >= 0; n--)
						if (!strcmp_nocase (cft[n].configtag, token)) {
							cft[n].read (&cft[n], &taglist, &strptr, arg);
							break;
						}
					if (n == -1)
						strtok(0,"=\n");
				}
			}
		}
		taglist->tag = TAG_END;
		fclose(fd);
	}
	return (struct tagitem *) buffer;
}

void
cft_read_string (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg)
{
	*strptr = *strptr - strlen (arg) - 1;
	strcpy (*strptr, arg);    /* copy argument before end of current stringbuffer */
	(*taglist)->tag = citem->tag1;
	(*taglist)->data = (long) *strptr;
	(*taglist)++;
}

void
cft_read_key (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg)
{
	int key, mod;

	get_key_and_modifier(arg, &key, &mod);
	(*taglist)->tag = citem->tag1;
	(*taglist)->data = (long) key;
	(*taglist)++;
	(*taglist)->tag = citem->tag2;
	(*taglist)->data = (long) mod;
	(*taglist)++;
}

void
cft_read_bool (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg)
{
	(*taglist)->tag = citem->tag1;
	if (!strncmp("yes", arg, 3))
		(*taglist)->data = 1;
	else
		(*taglist)->data = 0;
	(*taglist)++;
}

void
cft_read_invbool (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg)
{
	(*taglist)->tag = citem->tag1;
	if (!strncmp("yes", arg, 3))
		(*taglist)->data = 0;
	else
		(*taglist)->data = 1;
	(*taglist)++;
}

void
cft_read_int (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg)
{
	(*taglist)->tag = citem->tag1;
	(*taglist)->data = atoi (arg);
	(*taglist)++;
}

void
cft_read_tpmode (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg)
{
	char *tpmodes[] = {"notap", "tap", "drag", "lock"};
	int n;

	(*taglist)->tag = citem->tag1;
	for (n=3; n >= 0; n--)
		if (!strcmp(tpmodes[n], arg))
			(*taglist)->data = n;
	(*taglist)++;
}

void
cft_read_kbdmode (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg)
{
	char *kbdmodes[] = {"fkeyslast","fkeysfirst"};
	int n;

	(*taglist)->tag = citem->tag1;
	for (n=1; n >= 0; n--)
		if (!strcmp(kbdmodes[n], arg))
			(*taglist)->data = n;
	(*taglist)++;
}

void
get_key_and_modifier(char *arg, int *key, int *mod)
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

void
cft_read_ema (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg)
{
	char *ema_names[] = {"sleep", "signal", "command"};
  int  ema_values[] = {EMA_SLEEP, EMA_SIGNAL, EMA_COMMAND};
	int n;

	(*taglist)->tag = citem->tag1;
	for (n=2; n >= 0; n--)
		if (!strcmp(ema_names[n], arg))
			(*taglist)->data = ema_values[n];
	(*taglist)++;
}

/*
char *code_modifier (int mod)
{
	static char buffer[50];
	char *bufptr = buffer;

	buffer[0] = 0;
	if (mod & MOD_SHIFT) {
		strcpy (bufptr, " + shift");
		bufptr += 8;                          / length of " + shift" /
	}
	if (mod & MOD_ALT) {
		strcpy (bufptr, " + alt");
		bufptr += 6;                          / length of " + alt" /
	}
	if (mod & MOD_CTRL) {
		strcpy (bufptr, " + ctrl");
		bufptr += 7;                          / length of " + ctrl" /
	}
	return buffer;
}
*/
