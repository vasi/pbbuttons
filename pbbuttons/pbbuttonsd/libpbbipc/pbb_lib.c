/* ----------------------------------------------------------------------------
 * pbb_misc.c
 * funtions usefull for everybody
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>

#include "pbb.h"
#include "pbblib.h"
#include "pbberrno.h"

struct libbase libdata;     /* library basic data */

/*---------------------------------------------------------------------
 * void init_libpbbuttons ()
 *
 * This function initialises the basic library structure and
 * have to be called before any library funcion is used.
 *---------------------------------------------------------------------*/

void
init_libpbbuttons ()
{
	struct libbase *base = &libdata;
	int n;

	base->serverport = 0;
	base->msgport = 0;
	base->ptagcount = 0;
	base->count = 0;
	base->client = 0;
	taglist_init (base->ptags);

	for (n=0; n < MAXCLIENTS; n++)
		base->client[n] = 0;
}

/* This function checks the existance and the filetype of a given
    file and returns the result.
     0 = the given file exists and matches the desired filetype
    -1 = the file doesn't exist or mismatch the file type */

int
check_devorfile (char *file, int type)
{
	struct stat stat_buf;

	if(stat(file, &stat_buf)) {
		return E_NOEXIST;
	} else
		switch (type) {
			case TYPE_CHARDEV:
				if(!S_ISCHR(stat_buf.st_mode))
					return E_NOCHAR;
				break;
			case TYPE_BLKDEV:
				if(!S_ISBLK(stat_buf.st_mode))
					return E_NOBLK;
				break;
			case TYPE_FILE:
				if (!S_ISREG(stat_buf.st_mode))
					return E_NOFILE;
				break;
		}
	return 0;
}

int
keydelay (int *var, int value, int count)
{
	if (value == 2) {
		if (*var >= 0) {
			(*var)++;
			if (*var > count)
				return 1;
		}
	} else
		*var = 0;
	return 0;
}

/* This function removes all whitespaces from the buffer except quoted ones. */

void
cleanup_buffer(char *buffer)
{
	char *buf2 = buffer;
	int quoting = 0;

	while (*buffer != 0) {
		*buf2 = *buffer++;
		if ((*buf2 == '"') || (*buf2 == '\''))
			quoting = quoting ? 0 : 1;
		if ((*buf2 == ' ') && (quoting))
			buf2++;
		else if ((*buf2 != ' ') && (*buf2 != '\t') && (*buf2 != '"') && (*buf2 != '\''))
			buf2++;
	}
}

/* This function compares two strings case insensitive. The returncodes
   are compatible to the standard c function strcmp() */

int
strcmp_nocase (char *str1, char *str2)
{
	int n, c;

	for (n=0; n <= strlen (str1); n++) {
		c = tolower (str1[n]) - tolower (str2[n]);
		if (c) return c;
	}
	return 0;
}

void
detach_process (char *name)
{
	struct libbase *base = &libdata;

	if (fork() != 0)
		exit (0);      /* exit parent process */
	base->child = 1;
	setsid();
	openlog(name, 0, LOG_DAEMON);
}
