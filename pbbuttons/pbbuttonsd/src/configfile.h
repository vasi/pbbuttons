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

#include <pbbtaglist.h>

struct cftitem {
  char *configtag;
  long tag1;
  long tag2;
  void (*read)();
};

/* public prototypes */
struct tagitem * read_configfile (char *configfile);

/* private prototypes */
void cft_read_string (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg);
void cft_read_key (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg);
void cft_read_bool (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg);
void cft_read_invbool (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg);
void cft_read_int (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg);
void cft_read_tpmode (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg);
void cft_read_kbdmode (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg);
void cft_read_ema (struct cftitem *citem, struct tagitem **taglist, char **strptr, char *arg);
void get_key_and_modifier(char *arg, int *key, int *mod);

/* char *code_modifier (int mod); */

#endif    /* INCLUDE_CONFIGFILE_H */
