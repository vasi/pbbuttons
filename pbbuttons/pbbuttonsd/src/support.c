/* ----------------------------------------------------------------------------
 * support.c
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
#include <stdarg.h>
#include <syslog.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include "init.h"
#include "support.h"
#include "gettext_macros.h"
#include "errorcodes.h"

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
copy_path (void *handle, char *source, char *dest, int type)
{
	char *whitespace;
	int rc = 0;

	if (strlen (source) < STDBUFFERLEN) {
		if ((whitespace = strchr (source, ' ')) != NULL)
			*whitespace = 0;

		rc = check_devorfile (source, type);
		switch (rc) {
		case E_NOEXIST:
			print_error(handle, _("ERROR: %s doesn't exist.\n"), source);
			break;
		case E_NOFILE:
			print_error(handle, _("ERROR: %s is not a file.\n"), source);
			break;
		case E_NOCHAR:
			print_error(handle, _("ERROR: %s is not a character device.\n"), source);
			break;
		case E_NOBLK:
			print_error(handle, _("ERROR: %s is not a block device.\n"), source);
			break;
		default:
			if (whitespace != NULL) *whitespace = ' ';
			strncpy(dest, source, STDBUFFERLEN);
			break;
		}
	} else {
		print_error(handle, _("ERROR: Path of %s is to long.\n"), source);
		rc = E_BUFOVL;
	}

	if (whitespace != NULL) *whitespace = ' ';
	return rc;
}

void
print_error(void *handle, char *msg, ...)
{
	struct serverdata *sd = (struct serverdata *) handle;
	char logerror[200];
	va_list list;

	va_start (list, msg);
	if (sd->flags.child == 1) {
		vsnprintf (logerror, sizeof(logerror), msg, list);
		syslog(LOG_ERR, logerror);
	} else
		vfprintf(stderr, msg, list);
	va_end (list);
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
