/* ----------------------------------------------------------------------------
 * pbb_lib.c
 * main funtions of pbb library
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <unistd.h>

#include "pbb.h"

struct libbase libdata;     /* library basic data */

/*---------------------------------------------------------------------
 * void init_libpbbuttons ()
 *
 * This function initialises the basic library structure and
 * have to be called before any library funcion is used.
 *---------------------------------------------------------------------*/

void
init_libpbb ()
{
	struct libbase *base = &libdata;
	int n;

	base->serverport = 0;
	base->msgport = 0;
	base->ptagcount = 0;
	base->count = 0;
	base->child = 0;
	base->filtermode = 0;  /* no filtering by default */
	base->uid = geteuid();   /* uid from cruuent process */
	taglist_init (base->ptags);

	for (n=0; n < MAXCLIENTS; n++)
		base->client[n] = 0;
}

