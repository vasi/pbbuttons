/* ----------------------------------------------------------------------------
 * pbbipc.c
 * functions for client/server inter process communication
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <errno.h>
#include "pbbipc.h"

/* ---------------------- LOW LEVEL MESSAGE FUNCTIONS ----------------------- */

/* This function create an new message port with world read/write permissions.
   The result is an errorcode or an IPC identifier for the messageport */
int create_msgport (key_t keyval)
{
	int mp;
	int perm = 0622;  /* permissions for the messageport */

	if ((mp = msgget(keyval, IPC_CREAT | IPC_EXCL | perm)) == -1) {
		return -errno;
	}
	return mp;
}

/* This function look up a message port. It is was found the IPC identifier would
    be returned. Otherwise an errorcode will be returned. */
int find_msgport (key_t keyval)
{
	int mp;

	if ((mp = msgget(keyval, 0)) == -1)
		return -errno;
	return mp;
}

/* This function removed a messageport from the kernel list. */
int remove_msgport (int mp)
{
        if( msgctl( mp, IPC_RMID, 0) == -1)
                return -errno;
        return 0;
}


int put_message (int mp, struct pbb_message *msg)
{
	int len = sizeof(struct pbb_message) - sizeof(long);
	msg->mtype = MESSAGETYPE;
        if (msgsnd (mp, msg, len, 0) == -1)
		return -errno;
	return 0;
}

int get_message (int mp, long type, struct pbb_message *msg)
{
	int len = sizeof(struct pbb_message) - sizeof(long);
        if (msgrcv (mp, msg, len, type, IPC_NOWAIT) == -1)
		return -errno;
	return 0;
}

