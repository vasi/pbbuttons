#ifndef INCLUDE_PBBCMD_H
#define INCLUDE_PBBCMD_H
/* ----------------------------------------------------------------------------
 * pbbcmd.h
 * prototypes and definitions for pbbcmd
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <pbbtaglist.h>

/* short options for optarg */
#define ARG_ALL			"hv"
#define ARG_HELP			'h'
#define ARG_VERSION		'v'

#define CMD_FLAGS		1
#define CMD_QUERY		2
#define CMD_CONFIG		3

struct tagtable {
	char *tagname;
	long tag;
};

/* public prototypes */

/* private prototypes */
void print_usage (char *prgname);
void print_tags ();
int evaluate_args(int argc, char *argv[], struct tagitem *taglist);
int read_message (char *buffer, int bufferlen);
long identifytag (char *name);
char *identifytagname (long tag, char *defname);
char *identifyerror (long error, char *deferror);
int strcmp_nocase (char *str1, char *str2);

#endif    /* INCLUDE_PBBCMD_H */
