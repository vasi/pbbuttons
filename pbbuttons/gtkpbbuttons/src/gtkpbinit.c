/* ----------------------------------------------------------------------------
 * gtkpbinit.c
 * funtions that prepare program workflow and initialization
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <syslog.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <getopt.h>
#include <sys/stat.h>

#include <pbb.h>

#include "gtkpbinit.h"
#include "gtkinterface.h"
#include "audio.h"

extern volatile int prgexit;

/* This function does the first initialization of the init-structure. Some values
   are used very early to decide if some cleanup is nessecary or not. */
void init_init(struct init *md)
{
	int n;

	md->prgname = NULL;
	md->sample = NULL;
	md->open_popup = -1;
	md->timeout = 0;
	md->flags.onlywarnbeep = 0;
	md->flags.showbrightness = 1;
	md->flags.showvolume = 1;
	md->flags.showbatwarning = 1;
	md->flags.showsleepwarning = 1;
	md->flags.showtpmode = 1;

	for (n=0; n < POPUP_COUNT; n++)
		md->popups[n] = NULL;

	md->dsp.audiodata = NULL;       /* disable audio subsystem by default */
	md->dsp.audiodev = DEFAULT_AUDIO;
}

int prg_init(struct init *md)
{
	int rc;

	md->popups[POPUP_SPEAKER] = create_popup_window (_("Volume"), "speaker_small.xpm", "speaker_big.xpm", VOLUME_MAX);
	md->popups[POPUP_BRIGHTNESS] = create_popup_window (_("Brightness"), "lamp_small.xpm", "lamp_big.xpm", BACKLIGHT_MAX);
	md->popups[POPUP_MUTE] = create_popup_window (_("Mute"), "speaker_muted.xpm", "speaker_muted.xpm", VOLUME_MAX);
	md->popups[POPUP_BATLOW] = create_warning_window (_("WARNING"), "dummy", "energy.xpm");
	md->popups[POPUP_NOAUDIO] = create_warning_window (_("NOTICE"), _("Sorry, but the audio system is\nnot installed or disabled."), "speaker_muted.xpm");
	md->popups[POPUP_SLEEP] = create_warning_window (_("WARNING"), "dummy", "sleep.xpm");
	md->popups[POPUP_TPMODE] = create_warning_window (_("Trackpad"), "dummy", "mouse.xpm");

	if ((rc = ipc_init (LIBMODE_CLIENT, 1)) != 0) {        /* setup IPC subsystem for clients */
		if (rc == E_NOSERVER)
			print_error (_("ERROR: Server message port not found. Server isn't running.\n"));
		else if (rc == E_REGISTER)
			print_error (_("ERROR: Client list full. Server doesn't accept more clients.\n"));
		else if (rc == E_MSGPORT)
			print_error (_("ERROR: Can't create message port for client.\n"));
		return rc;
	}

#ifdef HAVE_SOUND
	if (md->sample) {
		if ((rc = load_sample(&md->dsp, md->sample)) == 0)
			if ((rc = init_sound_thread(&md->dsp)) == -1)
				print_error(_("WARNING: Problems initializing sound subsystem. Beep disabled.\n"));
	}
#endif
	return 0;
}

/* --- Signal Handler --- */

void
signalhandler (int signum)
{
	prgexit = 1;            /* cleanup and exit the program */
}

int
install_sighandler ()
{
	struct sigaction sa = { {signalhandler}, {{0}}, SA_RESTART, 0 };

	/* install the signal handlers */
	if (sigaction (SIGINT, &sa, NULL)) {
		print_error(_("ERROR: Can't install SIGINT handler\n"));
		return -1;
	}
	if (sigaction (SIGTERM, &sa, NULL)) {
		print_error(_("ERROR: Can't install SIGTERM handler\n"));
		return -1;
	}
	return 0;
}

int evaluate_args(struct init *md, int argc, char *argv[])
{
	struct option const long_options[] = {
		  {"help", no_argument, 0, ARG_HELP},
		  {"version", no_argument, 0, ARG_VERSION},
		  {"audio", required_argument, 0, ARG_AUDIODEV},
		  {"beep", optional_argument, 0, ARG_BEEP},
		  {"warnbeep", no_argument, 0, ARG_WARNBEEP},
		  {"popups", required_argument, 0, ARG_POPUPS},
		  {"detach", no_argument, 0, ARG_DETACH},
		  {NULL, 0, NULL, 0}
	};
	int c, err, n, detach = 0;
	char *optarg2;

	if((md->prgname = strrchr(argv[0],'/')) == NULL)
		md->prgname = argv[0];
	else md->prgname++;		/* ignore first slash*/
	argv[0] = md->prgname;

	while ((c = getopt_long (argc, argv, ARG_ALL, long_options, (int *) 0)) != EOF) {
		switch (c) {
			case ARG_VERSION:
				printf(_("%s, version %s"), PACKAGE, VERSION);
				printf(", (c) 2002 Matthias Grimm\n");
				return E_INFO;
			case ARG_DETACH:
				detach = 1;
				break;
			case ARG_AUDIODEV:
				if((err = check_path (md->dsp.audiodev = optarg, TYPE_CHARDEV))) {
					return err;
				}
				break;
			case ARG_BEEP:
				optarg2 = (optarg) ? optarg : argv[optind];
				if (optarg2 == NULL)
					md->sample = DEFAULT_SAMPLE;
				else if (optarg2[0] == '-')
					md->sample = DEFAULT_SAMPLE;
				else if((err = check_path (md->sample = optarg2, TYPE_FILE))) {
					return err;
				}
				break;
			case ARG_WARNBEEP:
				md->flags.onlywarnbeep = 1;
				break;
			case ARG_POPUPS:
				md->flags.showbrightness = 0;
				md->flags.showvolume = 0;
				md->flags.showbatwarning = 0;
				md->flags.showsleepwarning = 0;
				md->flags.showtpmode = 0;
				for (n=0; n < strlen(optarg); n++)
					switch (optarg[n]) {
					case 'b':
						md->flags.showbrightness = 1;
						break;
					case 'v':
						md->flags.showvolume = 1;
						break;
					case 'p':
						md->flags.showbatwarning = 1;
						break;
					case 's':
						md->flags.showsleepwarning = 1;
						break;
					case 't':
						md->flags.showtpmode = 1;
						break;
					}
				break;
			case ARG_HELP:
			default:
				printf(_("%s - visualization client for pbbuttonsd, controls functions for iBooks/Powerbooks/TiBooks hotkeys.\n"), md->prgname);
				printf(_("Usage: %s [OPTION]... \n"), md->prgname);
				printf (_("Options:\n"
					"   -%c, --help           display this help and exit\n"
					"   -%c, --version        display version information and exit\n"
					"   -%c, --detach         start %s as background process\n"
					"   -%c, --audio=DSP      use alternative audio device      [%s]\n"
					"   -%c, --beep[=BEEP]    switch beep on and set beep sound [%s]\n"
					"   -%c, --warnbeep       enables only beeps for warning messages\n"
					"   -%c, --popups=POPUPS  select popups that should be shown.\n"),
					ARG_HELP, ARG_VERSION, ARG_DETACH, md->prgname,
					ARG_AUDIODEV, md->dsp.audiodev, ARG_BEEP, DEFAULT_SAMPLE,
					ARG_WARNBEEP, ARG_POPUPS);
				return E_INFO;
		}
	}
	if (detach == 1)
		detach_process (md->prgname);
	return 0;
}

int
check_path (char *source, int type)
{
	int rc = 0;

	rc = check_devorfile (source, type);
	switch (rc) {
	case E_NOEXIST:
		print_error(_("ERROR: Can't access %s: %s.\n"), source, strerror(errno));
		break;
	case E_NOFILE:
		print_error(_("ERROR: %s is not a file.\n"), source);
		break;
	case E_NOCHAR:
		print_error(_("ERROR: %s is not a character device.\n"), source);
		break;
	case E_NOBLK:
		print_error(_("ERROR: %s is not a block device.\n"), source);
		break;
	}
	return rc;
}

