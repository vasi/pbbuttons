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

#include <pbbipc.h>

#include "gtkpbinit.h"
#include "gtkinterface.h"
#include "errorcodes.h"
#include "audio.h"


/* This function does the first initialization of the init-structure. Some values
   are used very early to decide if some cleanup is nessecary or not. */
void init_init(struct init *md)
{
	int n;

	md->prgname = NULL;
	md->sample = NULL;
	md->msgport_client = -1;
	md->msgport_server = -1;
	md->open_popup = -1;
	md->timeout = 0;
	md->errsource = NULL;
	md->lasterrno = 0;
	md->err = 0;
	md->flags.child = 0;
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
	int result;
	struct pbb_message msg;

	md->popups[POPUP_SPEAKER] = create_popup_window (_("Volume"), "speaker_small.xpm", "speaker_big.xpm", VOLUME_MAX);
	md->popups[POPUP_BRIGHTNESS] = create_popup_window (_("Brightness"), "lamp_small.xpm", "lamp_big.xpm", BACKLIGHT_MAX);
	md->popups[POPUP_MUTE] = create_popup_window (_("Mute"), "speaker_muted.xpm", "speaker_muted.xpm", VOLUME_MAX);
	md->popups[POPUP_BATLOW] = create_warning_window (_("WARNING"), "dummy", "energy.xpm");
	md->popups[POPUP_NOAUDIO] = create_warning_window (_("NOTICE"), _("Sorry, but the audio system is\nnot installed or disabled."), "speaker_muted.xpm");
	md->popups[POPUP_SLEEP] = create_warning_window (_("WARNING"), "dummy", "sleep.xpm");
	md->popups[POPUP_TPMODE] = create_warning_window (_("Trackpad"), "dummy", "mouse.xpm");

	if ((md->msgport_server = find_msgport(SERVERPORTKEY)) < 0)
		return ERR_MSGNOPORT;

	if ((result = create_msgport( getpid() )) < 0) {      /* create message port */
		md->lasterrno = errno;
		return result;
	} else
		md->msgport_client = result;

	msg.code = REGISTERCLIENT;
	msg.value = md->msgport_client;
	if ((md->lasterrno = put_message(md->msgport_server, &msg)) < 0)
		return ERR_REGISTER;

#ifdef HAVE_SOUND
	if (md->sample) {
		if ((result = load_sample(&md->dsp, md->sample)) == 0)
			if ((result = init_sound_thread(&md->dsp)) == -1)
				print_error(md->flags.child, _("WARNING: Problems initializing sound subsystem. Beep disabled.\n"), NULL, NULL);
	}
#endif
	return ERR_OK;
}

int prg_cleanup(struct init *md, int err)
{
	struct pbb_message msg;

	if (err != 0)
		print_error_message(md, err);

	if (md->msgport_client >= 0) {
		if (md->msgport_server >= 0) {
			msg.code = UNREGISTERCLIENT;
			msg.value = md->msgport_client;
			put_message(md->msgport_server, &msg);
		}
		remove_msgport(md->msgport_client);
	}

#ifdef HAVE_SOUND
	cleanup_audio(&md->dsp);  /* does validity check inside */
#endif

	err = -err;                       /* return positive error values */
	if (err >= 100)              /* filter out pseudo errors */
		err = 0;
	return err;
}

int install_sighandler(void (*sighandler) (int signum))
{
	/* the sigaction handler for SIGTERM */
	struct sigaction sigterm = { {sighandler}, {{0}}, SA_RESTART, 0 };

	/* install the signal handlers */
	if (sigaction (SIGINT, &sigterm, NULL))
		return ERR_NOSIGINT;
	if (sigaction (SIGTERM, &sigterm, NULL))
		return ERR_NOSIGTERM;
	return ERR_OK;
}

void print_error_message(struct init *md, int err)
{
	switch (err) {
	case ERR_NOSIGINT:
		print_error (md->flags.child, _("ERROR: Can't install SIGINT handler\n"), NULL, NULL);
		break;
	case ERR_NOSIGTERM:
		print_error (md->flags.child, _("ERROR: Can't install SIGTERM handler\n"), NULL, NULL);
		break;
	case ERR_PRINTUSAGE:
		if (md->flags.child == 0) {      /*  the child process don't output anything */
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
		}
		break;
	case ERR_PRINTVERSION:
		if (md->flags.child == 0) {
			printf(_("%s, version %s"), PACKAGE, VERSION);
			printf(", (c) 2002 Matthias Grimm\n");
		}
		break;
	case ERR_FORKED:
		break;
	case ERR_MSGCREATEPORT:
		print_error (md->flags.child, _("ERROR: Can't create message port for client: %s.\n"), strerror(md->lasterrno), NULL);
		break;
	case ERR_MSGNOPORT:
		print_error (md->flags.child, _("ERROR: Server message port not found. Server isn't running.\n"), NULL, NULL);
		break;
	case ERR_BADDEVORFILE:
		print_error (md->flags.child, _("ERROR: Bad device or file [%s]: %s\n"), md->errsource, strerror(md->lasterrno));
		break;
	case ERR_NOTACHARDEVICE:
		print_error (md->flags.child, _("ERROR: The audio device '%s' is not a character device.\n"), md->errsource, NULL);
		break;
	case ERR_REGISTER:
		print_error (md->flags.child, _("ERROR: Client list full. Server doesn't accept more clients.\n"), NULL, NULL);
		break;
	}
}

void print_error(int daemon, char *msg, char *arg0, char *arg1)
{
	if (daemon)
		syslog(LOG_ERR, msg, arg0, arg1);
	else
		fprintf(stderr, msg, arg0, arg1);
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
	int c, pid, err, n, detach = 0;
	char *optarg2;

	if((md->prgname = strrchr(argv[0],'/')) == NULL)
		md->prgname = argv[0];
	else md->prgname++;		/* ignore first slash*/
	argv[0] = md->prgname;

	while ((c = getopt_long (argc, argv, ARG_ALL, long_options, (int *) 0)) != EOF) {
		switch (c) {
			case ARG_HELP:
				return ERR_PRINTUSAGE;
			case ARG_VERSION:
				return ERR_PRINTVERSION;
			case ARG_DETACH:
				detach = 1;
				break;
			case ARG_AUDIODEV:
				if((err = check_devorfile(md->dsp.audiodev = optarg, TYPE_CHARDEV))) {
					md->errsource = md->dsp.audiodev;
					md->lasterrno = errno;
					return err;
				}
				break;
			case ARG_BEEP:
				optarg2 = (optarg) ? optarg : argv[optind];
				if (optarg2 == NULL)
					md->sample = DEFAULT_SAMPLE;
				else if (optarg2[0] == '-')
					md->sample = DEFAULT_SAMPLE;
				else if((err = check_devorfile(md->sample = optarg2, TYPE_FILE))) {
					md->errsource = md->sample;
					md->lasterrno = errno;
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
			default:
				return ERR_PRINTUSAGE;
		}
	}
	if (detach == 1) {
		pid = fork();
		if ( pid != 0)
			return ERR_FORKED;
		md->flags.child = 1;
		chdir("/");
		setsid();
		openlog(md->prgname, 0, LOG_DAEMON);
	}
	return ERR_OK;
}

int check_devorfile(char *file, int type)
{
	struct stat stat_buf;

	if(stat(file, &stat_buf)) {
		return ERR_BADDEVORFILE;
	} else
		switch (type) {
			case TYPE_CHARDEV:
				if(!S_ISCHR(stat_buf.st_mode))
					return ERR_NOTACHARDEVICE;
				break;
			case TYPE_BLKDEV:
				if(!S_ISBLK(stat_buf.st_mode))
					return ERR_NOTABLKDEVICE;
				break;
		}
	return ERR_OK;
}
