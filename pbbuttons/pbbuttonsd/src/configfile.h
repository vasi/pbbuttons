#ifndef INCLUDE_CONFIGFILE_H
#define INCLUDE_CONFIGFILE_H
/* ----------------------------------------------------------------------------
 * configfile.h
 * prototypes and definitions for configfile.c.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include "init.h"

/* prototypes */
int read_configfile(struct init *md);
int write_configfile(struct init *md);
void cleanup_buffer(char *buffer);
void get_key_and_modifier(char *arg, unsigned short *key, unsigned short *mod);
char *code_modifier (int mod);

#endif    /* INCLUDE_CONFIGFILE_H */
