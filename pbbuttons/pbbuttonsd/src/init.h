#ifndef INCLUDE_INIT_H
#define INCLUDE_INIT_H
/* ----------------------------------------------------------------------------
 * init.h
 * prototypes and definitions for init.c.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

/* short options for optarg */
#define ARG_ALL			"hvdc:"
#define ARG_HELP		'h'
#define ARG_VERSION		'v'
#define ARG_DETACH		'd'
#define ARG_CONFIG		'c'

#define DEFAULT_CONFIG	SYS_CONF_DIR "/pbbuttonsd.conf"
#define MODULECOUNT   10

struct serverflags {
	unsigned int child:1;                   /* =1, if this is a child process */
	unsigned int:0;
};

struct serverdata {
	char *prgname;
	char *configreadfile;   /* configfile to read: eg. /etc/pbbuttonsd.conf */
	char *configwritefile; /* configfile to write: eg. /var/lib/pbbuttonsd/pbbuttonsd.conf */
	struct serverflags flags;
	struct {
		int (*initfunc)(struct tagitem *);
		int (*exitfunc)();
	} module[MODULECOUNT];
};

/* prototypes */
void init_serverdata (struct serverdata *sd);
int init_modules(struct serverdata *sd);
void exit_modules(struct serverdata *sd);
void reconfig_modules(struct serverdata *sd);
void setup_writable_config (struct serverdata *sd, char *writebuffer);
int evaluate_args(struct serverdata *sd, int argc, char *argv[]);
int open_eventdev(short id, short mask);
void sighandler_cleanup (int signum);
int install_sighandler ();
int ipc_init_stub ();

#endif    /* INCLUDE_INIT_H */
