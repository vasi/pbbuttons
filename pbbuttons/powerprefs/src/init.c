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

#include <stdio.h>
#include <stdlib.h>
#include <syslog.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <getopt.h>

#include <pbbipc.h>

#include "init.h"
#include "interface.h"
#include "errorcodes.h"

/* This function does the first initialization of the init-structure. Some values
   are used very early to decide if some cleanup is nessecary or not. */
void init_init(struct init *md)
{
	md->prgname = NULL;
	md->msgport_client = -1;
	md->msgport_server = -1;
	md->errsource = NULL;
	md->lasterrno = 0;
	md->err = 0;
	md->window = NULL;
	md->tpmode = 0;
	md->kbdmode = 0;
	md->brightness_level = 0;
	md->volume_level = 0;
	md->mute = 0;
}

int prg_init(struct init *md)
{
	int result;
	struct pbb_message msg;

	md->window = create_pprefswindow(md);
	gtk_widget_show (md->window);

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

	msg.code = RETURNTPADCONFIG;
	if ((md->lasterrno = put_message(md->msgport_server, &msg)) < 0)
		return ERR_COMLINK;

	msg.code = RETURNKBDCONFIG;
	if ((md->lasterrno = put_message(md->msgport_server, &msg)) < 0)
		return ERR_COMLINK;

	msg.code = RETURNPBBCONFIG;
	if ((md->lasterrno = put_message(md->msgport_server, &msg)) < 0)
		return ERR_COMLINK;

	msg.code = RETURNBRIGHTNESS;
	if ((md->lasterrno = put_message(md->msgport_server, &msg)) < 0)
		return ERR_COMLINK;

	msg.code = RETURNVOLUME;
	if ((md->lasterrno = put_message(md->msgport_server, &msg)) < 0)
		return ERR_COMLINK;

	msg.code = RETURNMUTE;
	if ((md->lasterrno = put_message(md->msgport_server, &msg)) < 0)
		return ERR_COMLINK;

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
		fprintf (stderr, _("ERROR: Can't install SIGINT handler\n"));
		break;
	case ERR_NOSIGTERM:
		fprintf (stderr, _("ERROR: Can't install SIGTERM handler\n"));
		break;
	case ERR_PRINTUSAGE:
		printf(_("%s - Preferences client for pbbuttonsd, make some options easy accessable.\n"), md->prgname);
		printf(_("Usage: %s [OPTION]... \n"), md->prgname);
		printf (_("Options:\n"
			"   -%c, --help           display this help and exit\n"
			"   -%c, --version        display version information and exit\n"),
			ARG_HELP, ARG_VERSION);
		break;
	case ERR_PRINTVERSION:
		printf(_("%s, version %s"), PACKAGE, VERSION);
		printf(", (c) 2002 Matthias Grimm\n");
		break;
	case ERR_MSGCREATEPORT:
		fprintf (stderr, _("ERROR: Can't create message port for client: %s.\n"), strerror(md->lasterrno));
		break;
	case ERR_MSGNOPORT:
		fprintf (stderr, _("ERROR: Server message port not found. Server isn't running.\n"));
		break;
	case ERR_REGISTER:
		fprintf (stderr, _("ERROR: Client list full. Server doesn't accept more clients.\n"));
		break;
	}
}

int evaluate_args(struct init *md, int argc, char *argv[])
{
	struct option const long_options[] = {
		  {"help", no_argument, 0, ARG_HELP},
		  {"version", no_argument, 0, ARG_VERSION},
		  {NULL, 0, NULL, 0}
	};
	int c;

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
			default:
				return ERR_PRINTUSAGE;
		}
	}
	return ERR_OK;
}
