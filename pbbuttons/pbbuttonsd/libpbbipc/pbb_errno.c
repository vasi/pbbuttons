/* ----------------------------------------------------------------------------
 * pbb_errno.c
 * libpbb funtions to handle error messages
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <stdio.h>
#include <unistd.h>
#include <syslog.h>
#include <stdarg.h>

#include "pbb.h"

extern struct libbase libdata;

void
detach_process (char *name)
{
	struct libbase *base = &libdata;

	if (fork() != 0)
		exit (0);      /* exit parent process */
	base->child = 1;
/*	(void) chdir("/"); */
	(void) setsid();
/*	(void) close(0);
	(void) close(1);
	(void) close(2); */
	openlog (name, 0, LOG_DAEMON);
}

void
print_error(char *msg, ...)
{
	struct libbase *base = &libdata;
	char logerror[200];
	va_list list;

	va_start (list, msg);
	if (base->child == 1) {
		vsnprintf (logerror, sizeof(logerror), msg, list);
		syslog(LOG_ERR, logerror);
	} else
		vfprintf(stderr, msg, list);
	va_end (list);
}
