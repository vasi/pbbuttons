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

/* The options in the config file are not case sensitive. */

  static struct cftitem cft[] = {
    /* system */
    { 0, "userallowed",       TAG_USERALLOWED,        0,
	      cft_read_string, cft_write_nnstring, N_("; user who is allowed to use IPC") },
    /* module powersave */
    { 1, "onAC_sleep",        TAG_ONACSLEEP,          0,
	      cft_read_bool,   cft_write_bool, "" },
    { 1, "onAC_dim",          TAG_ONACDIM,            0,
	      cft_read_bool,   cft_write_bool, "" },
    { 1, "onAC_blank",        TAG_ONACBLANK,          0,
	      cft_read_bool,   cft_write_bool, "" },
    { 1, "onAC_Tsleep",       TAG_ONACTIMESLEEP,      0,
	      cft_read_int,    cft_write_int, "" },
    { 1, "onAC_Tdim",         TAG_ONACTIMEDIM,        0,
	      cft_read_int,    cft_write_int, "" },
    { 1, "onAC_Thdoff",       TAG_ONACTIMEHDOFF,      0,
	      cft_read_int,    cft_write_int, "" },
    { 1, "onBattery_sleep",   TAG_ONBATTERYSLEEP,     0,
	      cft_read_bool,   cft_write_bool, "" },
    { 1, "onBattery_dim",     TAG_ONBATTERYDIM,       0,
	      cft_read_bool,   cft_write_bool, "" },
    { 1, "onBattery_blank",   TAG_ONBATTERYBLANK,     0,
	      cft_read_bool,   cft_write_bool, "" },
    { 1, "onBattery_Tsleep",  TAG_ONBATTERYTIMESLEEP, 0,
	      cft_read_int,    cft_write_int, N_("; time in 1/10s") },
    { 1, "onBattery_Tdim",    TAG_ONBATTERYTIMEDIM,   0,
	      cft_read_int,    cft_write_int, N_("; time in 1/10s") },
    { 1, "onBattery_Thdoff",  TAG_ONBATTERYTIMEHDOFF, 0,
	      cft_read_int,    cft_write_int, N_("; time in multiple of 5 second intervals") },
    { 1, "SleepKey",          TAG_SLEEPKEY,           TAG_SLEEPMOD,
	      cft_read_key,    cft_write_key, "" },
    { 1, "SleepKeyDelay",     TAG_SLEEPKEYDELAY,      0,
	      cft_read_int,    cft_write_int, N_("; values > 0 may be dangerous, if the power key is used to trigger sleep") },
    { 1, "BWL_first",         TAG_BWLFIRST,           0,
	      cft_read_int,    cft_write_int, N_("; first battery warnlevel, time in minutes") },
    { 1, "BWL_second",        TAG_BWLSECOND,          0,
	      cft_read_int,    cft_write_int, N_("; second battery warnlevel, time in minutes") },
    { 1, "BWL_last",          TAG_BWLLAST,            0,
	      cft_read_int,    cft_write_int, N_("; last battery warnlevel, time in minutes") },
    { 1, "Script_BatCritical",TAG_SCRIPTBATCRITICAL,  0,
	      cft_read_string, cft_write_string, "" },
    { 1, "Script_ProfChanged",TAG_SCRIPTPROFCHANGED,  0,
	      cft_read_string, cft_write_string, "" },
    { 1, "Script_HDSetup",    TAG_SCRIPTHDSETUP,      0,
	      cft_read_string, cft_write_string, "" },
    { 1, "EmergencyAction",   TAG_EMERGENCYACTION,    0,
	      cft_read_ema,    cft_write_ema, N_("; action, if battery is critically low") },
    /* sleeplocks */
    { 1, "CPULoad_sleeplock", TAG_CPULOADSLEEPLOCK,   0,
	      cft_read_bool,   cft_write_bool, "" },
    { 1, "CPULoad_min",       TAG_CPULOADMIN,         0,
	      cft_read_int,    cft_write_int, N_("; value in percent") },
    { 1, "CPULoad_period",    TAG_CPULOADPERIOD,      0,
	      cft_read_int,    cft_write_int, N_("; time in seconds") },
    { 1, "NETLoad_sleeplock", TAG_NETLOADSLEEPLOCK,   0,
	      cft_read_bool,   cft_write_bool, "" },
    { 1, "NETLoad_min",       TAG_NETLOADMIN,         0,
	      cft_read_int,    cft_write_int, N_("; trafic in Bytes/s") },
    { 1, "NETLoad_period",    TAG_NETLOADPERIOD,      0,
	      cft_read_int,    cft_write_int, N_("; time in seconds") },
    { 1, "NETLoad_device",    TAG_NETLOADDEV,         0,
	      cft_read_string, cft_write_string, "" },
    /* module display */
    { 2, "Brightness",        TAG_BRIGHTNESS,         0,
	      cft_read_int,    cft_write_int, N_("; initial brightness level") },
    { 2, "BrightnessUpKey",   TAG_BRIGHTNESSUPKEY,    TAG_BRIGHTNESSUPMOD,
	      cft_read_key,    cft_write_key, "" },
    { 2, "BrightnessDownKey", TAG_BRIGHTNESSDOWNKEY,  TAG_BRIGHTNESSDOWNMOD,
	      cft_read_key,    cft_write_key, "" },
    { 2, "dev_FrameBuffer",   TAG_FRAMEBUFFERDEVICE,  0,
	      cft_read_string, cft_write_string, "" },
    { 2, "UseFBBlank",        TAG_BLANKFRAMEBUFFER,   0,
	      cft_read_bool,   cft_write_bool, "" },
    /* module ossmixer */
    { 3, "Volume",            TAG_VOLUME,             0,
	      cft_read_int,    cft_write_int, N_("; initial volume level") },
    { 3, "Speakers_muted",    TAG_MUTE,               0,
	      cft_read_bool,   cft_write_bool, N_("; mute after startup?") },
    { 3, "VolumeUpKey",       TAG_VOLUMEUPKEY,        TAG_VOLUMEUPMOD,
	      cft_read_key,    cft_write_key, "" },
    { 3, "VolumeDownKey",     TAG_VOLUMEDOWNKEY,      TAG_VOLUMEDOWNMOD,
	      cft_read_key,    cft_write_key, "" },
    { 3, "MuteKey",           TAG_MUTEKEY,            TAG_MUTEMOD,
	      cft_read_key,    cft_write_key, "" },
    { 3, "dev_Mixer",         TAG_MIXERDEVICE,        0,
	      cft_read_string, cft_write_string, ""},
    { 3, "MixerInitDelay",    TAG_MIXERINITDELAY,     0,
	      cft_read_bool,   cft_write_bool, "" },
    { 3, "MixerChannels",     TAG_MIXERCHANNELS,      0,
	      cft_read_string, cft_write_string, "" },
    /* module cdrom */
    { 4, "dev_CDROM",         TAG_CDROMDEVICE,        0,
	      cft_read_string, cft_write_string, "" },
    { 4, "EjectCDKey",        TAG_EJECTCDKEY,         TAG_EJECTCDMOD,
	      cft_read_key,    cft_write_key, "" },
    { 4, "EjectCDKeyDelay",   TAG_EJECTCDKEYDELAY,    0,
	      cft_read_int,    cft_write_int, "" },
    /* module pmac */
    { 5, "dev_PMU",           TAG_PMUDEVICE,          0,
	      cft_read_string, cft_write_string, "" },
    { 5, "dev_ADB",           TAG_ADBDEVICE,          0,
	      cft_read_string, cft_write_string, "" },
    { 5, "replace_pmud",      TAG_REPLACEPMUD,        0,
	      cft_read_bool,   cft_write_bool, "" },
    { 5, "TPModeUpKey",       TAG_TPMODEUPKEY,        TAG_TPMODEUPMOD,
	      cft_read_key,    cft_write_key, "" },
    { 5, "TPModeDownKey",     TAG_TPMODEDOWNKEY,      TAG_TPMODEDOWNMOD,
	      cft_read_key,    cft_write_key, "" },
    { 5, "TPMode",            TAG_TPMODE,             0,
	      cft_read_tpmode, cft_write_tpmode, "" },
    { 5, "KBDMode",           TAG_KBDMODE,            0,
	      cft_read_kbdmode,cft_write_kbdmode, "" }};

struct tagitem *
read_configfile (char *configfile)
{
  struct stat stat_buf;
  struct tagitem *taglist;
  char *buffer, *strptr, linebuffer[100], *token, *arg;
  int n, bufferlen;
  FILE *fd;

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
write_configfile (char *configfile)
{
	struct tagitem *taglist;
	int n, count, section;
	FILE *fd;
	char *sectionhead[] = {
			"\n# [SYSTEM]\n",
			"\n# [MODULE POWERSAVE]\n",
			"\n# [MODULE DISPLAY]\n",
			"\n# [MODULE OSSMIXER]\n",
			"\n# [MODULE CDROM]\n",
			"\n# [MODULE PMAC]\n" };

	count = sizeof(cft) / sizeof(struct cftitem);
	if ((taglist = (struct tagitem*) malloc (2*sizeof(struct tagitem)*count)) == 0) {
	    print_error (_("WARNING: Couldn't write configfile [%s, out of memory].\n"), configfile);
		return;
	}

	taglist_init (taglist);  /* create taglist containing all possible config settings */
	for (n=0; n < count; n++) {
		taglist_add (taglist, cft[n].tag1, -1);
		if (cft[n].tag2 != 0)
			taglist_add (taglist, cft[n].tag2, -1);
	}
	process_queue (QUERYQUEUE, taglist);   /* ask modules for config settings */

	section = -1;
	if ((fd = fopen(configfile, "w"))) {
		fputs ("# configfile for pbbuttonsd >= version 0.5\n# for options see man pbbuttonsd.conf\n", fd);
		for (n=0; n < count; n++) {
			if (cft[n].section != section) {
				section = cft[n].section;
				fputs(sectionhead[section], fd);
			}
			cft[n].write (fd, &cft[n], taglist);
		}
		fclose(fd);
	}
	free(taglist);  /* free memory for taglist */
}

void
cft_read_string (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg)
{
	if (arg != NULL) {  /* prevent segfault with empty arg -> fallback to default*/
		*strptr = *strptr - strlen (arg) - 1;
		strcpy (*strptr, arg);    /* copy argument before end of current stringbuffer */
		(*taglist)->tag = citem->tag1;
		(*taglist)->data = (long) *strptr;
		(*taglist)++;
	}
}

void
cft_write_string (FILE *fd, struct cftitem *citem, struct tagitem *taglist)
{
    char *string = (char*) tagfind (taglist, citem->tag1, (long) "");
	fprintf (fd, "%-20s= \"%s\"\t%s\n", citem->configtag, string, citem->comment);
}

/* this function only writes the string to the file, if it is not empty,
   otherwise the line will written as comment */
void
cft_write_nnstring (FILE *fd, struct cftitem *citem, struct tagitem *taglist)
{
	char *pre;
    char *string = (char*) tagfind (taglist, citem->tag1, (long) "");
	pre = strlen(string) ? "" : "# ";
	fprintf (fd, "%s%-20s= \"%s\"\t%s\n", pre, citem->configtag, string, citem->comment);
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
cft_write_key (FILE *fd, struct cftitem *citem, struct tagitem *taglist)
{
	int key, mod;

    key = tagfind (taglist, citem->tag1, 0);
    mod = tagfind (taglist, citem->tag2, 0);
	fprintf (fd, "%-20s= %d%s\t%s\n", citem->configtag, key, code_modifier(mod), citem->comment);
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
cft_write_bool (FILE *fd, struct cftitem *citem, struct tagitem *taglist)
{
    int val = tagfind (taglist, citem->tag1, 0);
	fprintf (fd, "%-20s= %s\t%s\n", citem->configtag, val ? "yes" : "no", citem->comment);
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
cft_write_invbool (FILE *fd, struct cftitem *citem, struct tagitem *taglist)
{
    int val = tagfind (taglist, citem->tag1, 0);
	fprintf (fd, "%-20s= %s\t%s\n", citem->configtag, val ? "no" : "yes", citem->comment);
}

void
cft_read_int (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg)
{
	(*taglist)->tag = citem->tag1;
	(*taglist)->data = atoi (arg);
	(*taglist)++;
}

void
cft_write_int (FILE *fd, struct cftitem *citem, struct tagitem *taglist)
{
    int val = tagfind (taglist, citem->tag1, 0);
	fprintf (fd, "%-20s= %d\t%s\n", citem->configtag, val, citem->comment);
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
cft_write_tpmode (FILE *fd, struct cftitem *citem, struct tagitem *taglist)
{
	char *tpmodes[] = {"notap", "tap", "drag", "lock"};
    int tpmode = tagfind (taglist, citem->tag1, 0);
	fprintf (fd, "%-20s= %s\t%s\n", citem->configtag, tpmodes[tpmode], citem->comment);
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
cft_write_kbdmode (FILE *fd, struct cftitem *citem, struct tagitem *taglist)
{
    int kbdmode = tagfind (taglist, citem->tag1, 0);
	fprintf (fd, "%-20s= %s\t%s\n", citem->configtag, kbdmode ? "fkeysfirst" : "fkeyslast", citem->comment);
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

void
cft_write_ema (FILE *fd, struct cftitem *citem, struct tagitem *taglist)
{
	char *ema_names[] = {"sleep", "signal", "command"};
    int ema = tagfind (taglist, citem->tag1, 0);
	fprintf (fd, "%-20s= %s\t%s\n", citem->configtag, ema_names[ema], citem->comment);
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

char*
code_modifier (int mod)
{
	static char buffer[50];
	char *bufptr = buffer;

	buffer[0] = 0;
	if (mod & MOD_SHIFT) {
		strcpy (bufptr, " + shift");
		bufptr += 8;                          /* length of " + shift" */
	}
	if (mod & MOD_ALT) {
		strcpy (bufptr, " + alt");
		bufptr += 6;                          /* length of " + alt" */
	}
	if (mod & MOD_CTRL) {
		strcpy (bufptr, " + ctrl");
		bufptr += 7;                          /* length of " + ctrl" */
	}
	return buffer;
}
