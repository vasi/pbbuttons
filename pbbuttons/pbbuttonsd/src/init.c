/* ----------------------------------------------------------------------------
 * pbbinit.c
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
#include <linux/input.h>
#include <linux/soundcard.h>

#include "init.h"
#include "event.h"
#include "errorcodes.h"
#include "backlight.h"
#include "adbpmu.h"

/* This function does the first initialization of the init-structure. Some values
   are used very early to decide if some cleanup is nessecary or not. */
void init_init(struct init *md)
{
	md->prgname		= NULL;
	md->pmudev		= DEFAULT_PMU;
	md->adbdev		= DEFAULT_ADB;
	md->mixerdev		= DEFAULT_MIXER;
	md->cdromdev		= DEFAULT_CDROM;
	md->fd_keybev	= -1;
	md->fd_buttonev	= -1;
	md->fd_pmu		= -1;
	md->fd_mouse		= -1;
	md->sleeptime		= 0;
	md->keybrightup	= KEY_BRIGHTNESSUP;
	md->keybrightdn	= KEY_BRIGHTNESSDOWN;
	md->keyvolup		= KEY_VOLUMEUP;
	md->keyvoldn		= KEY_VOLUMEDOWN;
	md->keymute		= KEY_MUTE;
	md->keyejectcd	= KEY_EJECTCD;
	md->trackpad_mode	= 0;
	md->errsource		= NULL;
	md->lasterrno		= 0;

	md->flags.mixer_delayed		= 0;
	md->flags.eject_delayed		= 0;
	md->flags.dosleep			= 1;
	md->flags.child				= 0;
	md->flags.shift				= 0;
	md->flags.ctrl				= 0;
	md->flags.alt				= 0;

	md->mp_data.server = -1;		/* server msgport doesn't exist */
	md->pmu_data.fd	= -1;			/* ADB filehandle */
}

int prg_init(struct init *md)
{
	int fd_tmp, err;

	if ((err = init_msgport_data(&md->mp_data)) < 0) {      /* create message port */
		md->lasterrno = errno;
		return err;
	}

	 /* init mixer subsystem */
	if ((err = init_sound_data(&md->sd_data, md->mixerdev, md->flags.mixer_delayed)) != 0) {
		md->lasterrno = errno;
		return err;
	}

	if ((md->fd_pmu = open(md->pmudev, O_RDWR)) < 0) {     /* open PMU device */
		md->lasterrno = errno;
		return ERR_NOPMU;
	} else
		init_backlight(&md->b_data, md->fd_pmu);

	if (md->flags.dosleep == 1)
		if ((md->fd_mouse = open("/dev/input/mice", O_RDONLY)) < 0) {    /* open mouse event device */
			md->flags.dosleep = 0;
			print_error(md->flags.child, _("WARNING: Couldn't open /dev/input/mice, sleepmode disabled."), NULL, NULL);
		}

	if ((fd_tmp = open(md->adbdev, O_RDWR)) <= 0) {     /* open adb device */
		md->lasterrno = errno;
		return ERR_NOADB;
	} else {
		init_pmu_data(&md->pmu_data, fd_tmp);
		md->trackpad_mode = trackpad_get_config(fd_tmp);
	}

	if ((md->fd_keybev = open_eventdev(0x0200, 0x0f00)) == -1)
		return ERR_NOKEYBEVENT;

	if ((md->fd_buttonev = open_eventdev(0x071f, 0x0fff)) == -1)
		return ERR_NOBUTTONEVENT;

	return ERR_OK;
}

int prg_cleanup(struct init *md, int err)
{
	if (err != 0)
		print_error_message(md, err);

	if (md->mp_data.server >= 0)
		remove_msgport(md->mp_data.server);

	if (md->fd_pmu > 2)				/* gcc with activated optimization gives me filehandle 1 */
		close(md->fd_pmu);			/* when I open /dev/mixer wich is also used for stdout */
	if (md->fd_keybev > 2)			/* After closing filehandle 1, console output isn't possible */
		close(md->fd_keybev);		/* anymore. I don't know why this happens, so I check */
	if (md->fd_buttonev > 2)			/* if I'm going to close stdout and if so, I wouldn't do it */
		close(md->fd_buttonev);
	if (md->fd_mouse > 2)
		close(md->fd_mouse);
	if (md->pmu_data.fd > 2)
		close(md->pmu_data.fd);		/* close ADB device */

	err = -err;                     /* return positive error codes */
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
	char *src;

	switch (err) {
	case ERR_NOPMU:
		print_error(md->flags.child, _("ERROR: Can't open pmu [%s]: %s\n"), md->pmudev, strerror(md->lasterrno));
		break;
	case ERR_NOMIXER:
		print_error(md->flags.child, _("ERROR: Can't open mixer [%s]: %s\n"), md->mixerdev, strerror(md->lasterrno));
		break;
	case ERR_NOADB:
		print_error(md->flags.child, _("ERROR: Can't open adb device [%s]: %s\n"), md->adbdev, strerror(md->lasterrno));
		break;
	case ERR_NOKEYBEVENT:
		print_error(md->flags.child, _("ERROR: Can't find an input event queue for the keyboard in /dev/input/,  maybe permisson denied.\n"), NULL, NULL);
		break;
	case ERR_NOBUTTONEVENT:
		print_error(md->flags.child, _("ERROR: Can't find an input event queue for the button device in /dev/input/, maybe permission denied.\n"), NULL, NULL);
		break;
	case ERR_NOSIGINT:
		print_error(md->flags.child, _("ERROR: Can't install SIGINT handler\n"), NULL, NULL);
		break;
	case ERR_NOSIGTERM:
		print_error(md->flags.child, _("ERROR: Can't install SIGTERM handler\n"), NULL, NULL);
		break;
	case ERR_ALREADYRUNNING:
		print_error(md->flags.child, _("ERROR: %s is already running. Sorry only one instance allowed.\n"), md->prgname, NULL);
		break;
	case ERR_INTERNALSELECT:
		print_error(md->flags.child, _("ERROR: Select failed\n"), NULL, NULL);
		break;
	case ERR_PRINTUSAGE:
		if (md->flags.child == 0) {
			printf(_("%s - daemon to control the iBooks/Powerbooks/TiBooks hotkeys.\n"), md->prgname);
			printf(_("Usage: %s [OPTION]... \n"), md->prgname);
			printf (_("Options:\n"
				"   -%c, --help          display this help and exit\n"
				"   -%c, --version       display version information and exit\n"
				"   -%c, --detach        start %s as background process\n"
				"   -%c, --save          delay mixer setup to save battery power on some machines\n"
				"   -%c, --ejectdelay    the eject key has to be constantly pressed 3-4 seconds to react.\n"
				"   -%c, --nosleep       disable entering sleep mode if idle.\n"
				"   -%c, --pmu=PMU       use alternative pmu device   [%s]\n"
				"   -%c, --adb=ADB       use alternative adb device   [%s]\n"
				"   -%c, --mixer=MIXER   use alternative mixer device [%s]\n"
				"   -%c, --cdrom=CDROM   use alternative cdrom device [%s]\n"
				"   -%c, --keybup=KEY    use alternative keycode to increase brightness [%i]\n"
				"   -%c, --keybdn=KEY    use alternative keycode to decrease brightness [%i]\n"
				"   -%c, --keyvup=KEY    use alternative keyvode to increase volume     [%i]\n"
				"   -%c, --keyvdn=KEY    use alternative keycode to decrease volume     [%i]\n"
				"   -%c, --keymute=KEY   use alternative keycode to mute/unmute         [%i]\n"
				"   -%c, --keyeject=KEY  use alternative keycode to eject a CDROM       [%i]\n"),
				ARG_HELP, ARG_VERSION, ARG_DETACH, md->prgname, ARG_SAVE,
				ARG_EJECTDELAY,ARG_NOSLEEP,  ARG_PMU, DEFAULT_PMU, ARG_ADB,
				DEFAULT_ADB, ARG_MIXER, DEFAULT_MIXER, ARG_CDROM, DEFAULT_CDROM,
				ARG_KEYBUP, KEY_BRIGHTNESSUP, ARG_KEYBDN, KEY_BRIGHTNESSDOWN,
				ARG_KEYVUP, KEY_VOLUMEUP, ARG_KEYVDN, KEY_VOLUMEDOWN,
				ARG_KEYMUTE, KEY_MUTE, ARG_KEYEJECT, KEY_EJECTCD);
		}
		break;
	case ERR_PRINTVERSION:
		if (md->flags.child == 0) {
			printf(_("%s, version %s"), PACKAGE, VERSION);
			printf(", (c) 2002 Matthias Grimm\n");
		}
		break;
	case ERR_BADDEVORFILE:
		print_error(md->flags.child, _("ERROR: Bad device or file [%s]: %s\n"), md->errsource, strerror(md->lasterrno));
		break;
	case ERR_NOTACHARDEVICE:
		if (md->errsource == md->pmudev)
			src = _("PMU");
		else if (md->errsource == md->mixerdev)
			src = _("Mixer");
		else
			src = _("ADB device");
		print_error(md->flags.child, _("ERROR: The given %s [%s] is not a character device.\n"), src, md->errsource);
		break;
	case ERR_NOTABLKDEVICE:
		print_error(md->flags.child, _("ERROR: The given cdrom [%s] is not a block device.\n"), md->cdromdev, NULL);
		break;
	case ERR_FORKED:
		break;
	case ERR_BADMIXER:
		print_error(md->flags.child, _("ERROR: The mixer device [%s] didn't work as expected.\n"), md->mixerdev, NULL);
		break;
	case ERR_MSGCREATEPORT:
		print_error(md->flags.child, _("ERROR: Can't create message port for server: %s.\n"), strerror(md->lasterrno), NULL);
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
		  {"detach", no_argument, 0, ARG_DETACH},
		  {"save", no_argument, 0, ARG_SAVE},
		  {"pmu", required_argument, 0, ARG_PMU},
		  {"adb", required_argument, 0, ARG_ADB},
		  {"mixer", required_argument, 0, ARG_MIXER},
		  {"cdrom", required_argument, 0, ARG_CDROM},
		  {"ejectdelay", no_argument, 0, ARG_EJECTDELAY},
		  {"nosleep", no_argument, 0, ARG_NOSLEEP},
		  {"keybup", required_argument, 0, ARG_KEYBUP},
		  {"keybdn", required_argument, 0, ARG_KEYBDN},
		  {"keyvup", required_argument, 0, ARG_KEYVUP},
		  {"keyvdn", required_argument, 0, ARG_KEYVDN},
		  {"keymute", required_argument, 0, ARG_KEYMUTE},
		  {"keyeject", required_argument, 0, ARG_KEYEJECT},
		  {NULL, 0, NULL, 0}
	};
	int c, err, pid, detach = 0;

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
			case ARG_SAVE:
				md->flags.mixer_delayed = 1;   /* initialize mixer later, do only minimum setup */
				break;
			case ARG_EJECTDELAY:
				md->flags.eject_delayed = 1;
				break;
			case ARG_NOSLEEP:
				md->flags.dosleep = 0;
				break;
			case ARG_PMU:
				if((err = check_devorfile(md->pmudev = optarg, TYPE_CHARDEV))) {
					md->errsource = md->pmudev;
					md->lasterrno = errno;
					return err;
				}
				break;
			case ARG_ADB:
				if((err = check_devorfile(md->adbdev = optarg, TYPE_CHARDEV))) {
					md->errsource = md->adbdev;
					md->lasterrno = errno;
					return err;
				}
				break;
			case ARG_MIXER:
				if((err = check_devorfile(md->mixerdev = optarg, TYPE_CHARDEV))) {
					md->errsource = md->mixerdev;
					md->lasterrno = errno;
					return err;
				}
				break;
			case ARG_CDROM:
				if((err = check_devorfile(md->cdromdev = optarg, TYPE_BLKDEV))) {
					md->lasterrno = errno;
					return err;
				}
				break;
			case ARG_KEYBUP:
				md->keybrightup = (unsigned short) atoi(optarg);
				break;
			case ARG_KEYBDN:
				md->keybrightdn = (unsigned short) atoi(optarg);
				break;
			case ARG_KEYVUP:
				md->keyvolup = (unsigned short) atoi(optarg);
				break;
			case ARG_KEYVDN:
				md->keyvoldn = (unsigned short) atoi(optarg);
				break;
			case ARG_KEYMUTE:
				md->keymute = (unsigned short) atoi(optarg);
				break;
			case ARG_KEYEJECT:
				md->keyejectcd = (unsigned short) atoi(optarg);
				break;
			case ARG_DETACH:
				detach = 1;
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
		if (type == TYPE_FILE) {
			if (errno != ENOENT)
				return ERR_BADDEVORFILE;
		} else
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
