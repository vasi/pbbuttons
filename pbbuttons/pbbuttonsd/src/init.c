/* ----------------------------------------------------------------------------
 * init.c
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
#include "systems.h"

#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <string.h>
#include <syslog.h>
#include <getopt.h>
#include <errno.h>
#include <malloc.h>
#include <pwd.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include "pbbinput.h"

#include <pbb.h>

#include "init.h"
#include "gettext_macros.h"

#include "input_manager.h"
#include "configfile.h"

#ifdef WITH_MODULE_PMAC
#  include "module_pmac.h"
#endif

#include "module_powersave.h"
#include "module_display.h"
#include "module_cdrom.h"
#include "module_ossmixer.h"
#ifdef DEBUG
#  include "module_peep.h"
#endif

extern volatile int prgexit;
extern volatile int reloadcfg;

void
init_serverdata (struct serverdata *sd)
{
  int n = 0;

  sd->prgname		   	= NULL;
  sd->configreadfile	= DEFAULT_CONFIG;
  sd->configwritefile	= NULL;

  sd->module[n].initfunc = inputmanager_init; sd->module[n++].exitfunc = inputmanager_exit; /* pri 0 */
  sd->module[n].initfunc = ipc_init_stub;     sd->module[n++].exitfunc = ipc_exit;         /* pri 0 */
#ifdef WITH_MODULE_PMAC
  sd->module[n].initfunc = pmac_init;         sd->module[n++].exitfunc = pmac_exit;       /* pri 1 */
#endif
  sd->module[n].initfunc = power_init;        sd->module[n++].exitfunc = power_exit;     /* pri 2 */
  sd->module[n].initfunc = display_init;      sd->module[n++].exitfunc = display_exit;  /* pri 2 */
  sd->module[n].initfunc = cdrom_init;        sd->module[n++].exitfunc = cdrom_exit;    /* pri 2 */
  sd->module[n].initfunc = ossmixer_init;     sd->module[n++].exitfunc = ossmixer_exit; /* pri 2 */
#ifdef DEBUG
  sd->module[n].initfunc = peep_init;         sd->module[n++].exitfunc = peep_exit;     /* pri 3 */
#endif
  for (; n < MODULECOUNT; n++) {
    sd->module[n].initfunc = NULL;
    sd->module[n].exitfunc = NULL;
  }
}

/* This function calls every known module so that they initialize themselves
    and prepare for configuration. If the initialization of a module failed,
    all already loaded modules would be cleaned up. */

int
init_modules(struct serverdata *sd)
{
	static char filebuffer_config[STDBUFFERLEN];
	struct tagitem *taglist, *tl1, tl2 = { TAG_END, 0 };
	int n, rc = 0;

    setup_writable_config (sd, filebuffer_config);

	taglist = tl1 = read_configfile(sd->configreadfile);
	if (tl1 == NULL)
		taglist = &tl2;

	for (n=0; n < MODULECOUNT; n++)
		if (sd->module[n].initfunc != NULL)
			if ((rc = sd->module[n].initfunc (taglist))) {
				for (--n; n >= 0; n--)   /* cleanup already initialized modules */
					if (sd->module[n].exitfunc != NULL)
						sd->module[n].exitfunc ();
				break;      /* critical error - program abortion */
			}

	if (tl1 != NULL)
		free (tl1);
	return rc;
}

/* This funcion calls the exit funcion of every know modules. The sequence
   is from last to first, that means the module that was initialized first will be cleaned
   up last. */

void
exit_modules(struct serverdata *sd)
{
	int n;

	for (n=MODULECOUNT-1; n >= 0; n--)
		if (sd->module[n].exitfunc != NULL)
			sd->module[n].exitfunc ();
}

/* This function rereads the configuration file and sends the resulting taglist to all
    modules. */

void
reconfig_modules(struct serverdata *sd)
{
	struct tagitem *taglist;
	struct passwd *pwddata;
	long username;

	taglist = read_configfile(sd->configreadfile);
	if (taglist != NULL) {
		ipc_filterclear();
		process_queue (CONFIGQUEUE, taglist);
		if ((username = tagfind (taglist, TAG_USERALLOWED, -1)) != -1) {
			if ((pwddata = getpwnam((char *) username)) != NULL)
				ipc_filteruser(pwddata->pw_uid);
			else
				ipc_filterall();      /* switch off IPC-receive */
		}
		free (taglist);
	}
}

void
setup_writable_config (struct serverdata *sd, char *writebuffer)
{
	int n, perms, owner;

	if ((check_devorfile (sd->configreadfile, TYPE_SYMLINK)) != 0)
		print_error (_("WARNING: config file [%s] is not a symlink, saving of config disabled.\n"), sd->configreadfile);
	else {
		if ((n = readlink(sd->configreadfile, writebuffer, STDBUFFERLEN - 1)) < 0)
			print_error (_("WARNING: Problems with config symlink [%s, %s], saving of config disabled.\n"), sd->configreadfile, strerror(errno));
		else {
			writebuffer[n] = '\0';
			if (strncmp(writebuffer, "/var/", 5))
				print_error (_("WARNING: config file [%s] for writing not in /var tree, saving of config disabled.\n"), writebuffer);
			else {
				owner = get_owner(writebuffer);
				perms = get_permissions(writebuffer);
				if (owner != getuid() || (perms & 022))
					print_error (_("WARNING: config file [%s] is insecure, saving of config disabled.\n"), writebuffer);
				else if (owner == getuid() && !(perms & 0200))
					print_error (_("WARNING: config file [%s] is not writable, saving of config disabled.\n"), writebuffer);
				else {
					sd->configwritefile	= writebuffer;
					print_error (_("INFO: saving of config enabled to %s.\n"), sd->configwritefile);
				}
			}
		}
	}
}

int
evaluate_args(struct serverdata *sd, int argc, char *argv[])
{
	struct option const long_options[] = {
		  {"help", no_argument, 0, ARG_HELP},
		  {"version", no_argument, 0, ARG_VERSION},
		  {"detach", optional_argument, 0, ARG_DETACH},
		  {"configfile", required_argument, 0, ARG_CONFIG},
		  {NULL, 0, NULL, 0}
	};
	int c, err;
	char *optarg2;

	if((sd->prgname = strrchr(argv[0],'/')) == NULL)
		sd->prgname = argv[0];
	else sd->prgname++;		/* ignore first slash*/
	argv[0] = sd->prgname;

	while ((c = getopt_long (argc, argv, ARG_ALL, long_options, (int *) 0)) != EOF) {
		switch (c) {
			case ARG_VERSION:
				printf(_("%s, version %s"), PACKAGE, VERSION);
				printf(", (c) 2002 Matthias Grimm\n");
				return E_INFO;
			case ARG_DETACH:
				optarg2 = (optarg) ? optarg : argv[optind];
				if (optarg2 == NULL || optarg2[0] == '-')
					optarg2 = DEFAULT_PIDFILE;
				prepare_daemon (sd->prgname, optarg2, PBBDF_FORCE);
				break;
			case ARG_CONFIG:
				if ((err = check_devorfile(sd->configreadfile = optarg, TYPE_FILE))) {
					printf (_("ERROR: Have problems reading configuration file [%s]: %s\n"), sd->configreadfile, strerror(errno));
					return err;
				}
				break;
			case ARG_HELP:
			default:
				printf(_("%s - daemon to support special features of laptops and notebooks.\n"), sd->prgname);
				printf(_("Usage: %s [OPTION]... \n"), sd->prgname);
				printf (_("Options:\n"
					"   -%c, --help               display this help text and exit\n"
					"   -%c, --version            display version information and exit\n"
					"   -%c, --detach[=PIDFILE]   start %s as background process and\n"
					"                            optional use an alternative pid-file\n"
					"                            (default: %s)\n"
					"   -%c, --configfile=CONFIG  use alternative configuration file\n"
					"                            (default: %s)\n"
					"see configuration file for more options.\n"),
					ARG_HELP, ARG_VERSION, ARG_DETACH, sd->prgname, DEFAULT_PIDFILE,
					ARG_CONFIG, sd->configreadfile);
				return E_INFO;
		}
	}
	return 0;
}

int
open_eventdev(short id, short mask)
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

/* --- Signal Handler --- */

void
signalhandler (int signum)
{
	if (signum == SIGHUP)
		reloadcfg = 1;         /* reload config file and reconfigure the modules */
	else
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
	if (sigaction (SIGHUP, &sa, NULL)) {
		print_error(_("ERROR: Can't install SIGHUP handler\n"));
		return -1;
	}
	return 0;
}

int
ipc_init_stub (struct tagitem *taglist)
{
	int err;
	long username;
	struct passwd *pwddata;

	err = ipc_init (LIBMODE_SERVER, 0);
	if (err == E_MSGPORT)
		print_error (_("ERROR: Can't create message port for server: %s.\n"), strerror(errno));
	else if (err == E_TWICE)
		print_error (_("ERROR: Server is already running. Sorry, only one instance allowed.\n"));
	else if (err == 0) {
		if ((username = tagfind (taglist, TAG_USERALLOWED, -1)) != -1) {
			if ((pwddata = getpwnam((char *) username)) != NULL)
				ipc_filteruser(pwddata->pw_uid);
			else
				ipc_filterall();      /* switch off IPC-receive */
		}
	}

	register_function (T10QUEUE, ipc_handler);  /* input via IPC messages */
	return err;
}
