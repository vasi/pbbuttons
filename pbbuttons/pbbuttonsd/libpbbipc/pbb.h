#ifndef INCLUDE_PBB_H
#define INCLUDE_PBB_H
/* ----------------------------------------------------------------------------
 * pbb.h
 * prototypes and definitions for pbbuttons library.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#define STDBUFFERLEN	80

/* testtypes for check_devorfile() */
#define TYPE_FILE			0
#define TYPE_BLKDEV		1
#define TYPE_CHARDEV	2

/* prototypes */
void init_libpbbuttons ();

int check_devorfile(char *file, int type);
int copy_path (void *handle, char *source, char *dest, int type);
void print_error(void *handle, char *msg, ...);
int keydelay (int *var, int value, int count);
void cleanup_buffer(char *buffer);
int strcmp_nocase (char *str1, char *str2);
void detach_process (char *name);

#endif    /* INCLUDE_PBB_H */
