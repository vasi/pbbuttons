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
#include <stdarg.h>

#include "pbbipc.h"

/* --- private module data structure of module ipc messages --- */
struct moddata_ipc {
	int	mode;
	long serverport;
	long myport;
} modbase_ipc;

/* --- interface functions of module ipc messages --- */

/* Init function called by the program init procedure. Function is known by
   the prginitab. It does module data initialisation and registers the module
   at the needed input queues. */
int ipc_init (int mode)
{
	struct moddata_ipc *base = &modbase_ipc;

	base->mode = -1;           /* IPC interface not initialized */
	base->serverport = 0;
	base->myport = 0;

	if ((base->serverport = ipc_findport(SERVERPORTKEY)) < 0) {
		if (mode == IPC_CLIENT)
			return ERR_NOSERVERPORT;
		else if ((base->serverport = ipc_createport(SERVERPORTKEY)) < 0)
			return ERR_CREATEPORT;
		else
			myport = base->serverport;    /* I am the server so myport = serverport */
	} else {
		if (mode == IPC_SERVER)
			return ERR_SERVERRUNNING;
		else if ((base->myport = ipc_createport( getpid() )) < 0)
			return ERR_CREATEPORT;
		else {
			ipc_sendmessage (REGISTERCLIENT, 0, 0);
		}
	}
	base->mode = mode;   /* IPC_CLIENT or IPC_SERVER */
	return ERR_OK;
}

/* Exit function called by the program exit procedure. Function is known by
   the prginitab. It does module data cleanup. */

void ipc_exit (void)
{
	struct moddata_ipc *base = &modbase_ipc;

	if (base->myport >= 0)
		ipc_removeport(base->myport);
}

/* Function to send a ipc message. if this function was called as a client, the message
   would automatically be directed to the server (in this case the given messageport
   wouldn't be used) otherwise the message will be sent to the given messageport. */

int ipc_send (short action, int mp, int count, ...)
{
	va_list list;
	char msgbuffer[MSGMAX], *strptr, *strarg;
	struct moddata_ipc *base = &modbase_ipc;
	struct pbbmessage *pbbmsg = (struct pbbmessage) msgbuffer;
	long tag, arg;
	int n, len;

	strptr = msgbuffer + sizeof(struct pbbmessage) + (count - 1) * sizeof(struct Tag);
	pbbmsg->ReturnPort = base->myport;
	pbbmsg->Action = action;
	pbbmsg->AnzTags = count;

	va_start (list, count);
	for (n=0; n < count; n++) {
		tag = va_arg (list, long);
		if ((tag && TAG_STRING)) {
			strarg = va_arg (list, *char);
			if (strptr + strlen (strarg) >= msgbuffer + sizeof (msgbuffer))
				return ERR_MSGOVERFLOW;
			arg = (long) (strptr - msgbuffer);
			strcpy (strarg, strptr);
			strptr += strlen (strarg);
		} else
			arg = va_arg (list, long);
		pbbmsg->Args[n].id = tag;
		pbbmsg->Args[n].arg = arg;
	}
	va_end (list);

	if (ipc_putmessage (base->mode == IPC_SERVER ? mp : base->serverport ,pbbmsg, strptr - msgbuffer) < 0)
		return ERR_SENDMESSAGE;
	return ERR:OK;
}

int ipc_receive (struct pbbmessage *pbbmsg, int len)
{
	struct moddata_ipc *base = &modbase_ipc;
	int n;

	if (ipc_getmessage (base->myport, 0, pbbmsg, int len) < 0)
		if (errno == -E2BIG)
			return ERR_BUFFEROVERFLOW;
		else
			return ERR_NONEWMESSAGE;

	for (n=0; n < pbbmsg->AnzTags; n++) {
		if (Args[n].id & TAG_STRING)
			Args[n].arg += pbbmsg;       /* pointer reloziieren */
	}
	return ERR_OK;
}

/* ---------------------- LOW LEVEL MESSAGE FUNCTIONS ----------------------- */

/* This function create an new message port with world read/write permissions.
   The result is an errorcode or an IPC identifier for the messageport */
int ipc_createport (key_t keyval)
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
int ipc_findport (key_t keyval)
{
	int mp;

	if ((mp = msgget(keyval, 0)) == -1)
		return -errno;
	return mp;
}

/* This function removed a messageport from the kernel list. */
int ipc_removeport (int mp)
{
        if( msgctl( mp, IPC_RMID, 0) == -1)
                return -errno;
        return 0;
}

/* This function puts a message to a given IPC messagequeue */
int ipc_putmessage (int mp, struct pbbmessage *msg, int len)
{
	msg->MessageType = MESSAGETYPE;
        if (msgsnd (mp, msg, len - sizeof(long), 0) == -1)
		return -errno;
	return 0;
}

/* This function polls the next message from the given IPC message queue.
   if there is no new message pending it returns immediately with a
   corresponding return code. */
int ipc_getmessage (int mp, long type, struct pbbmessage *msg, int len)
{
        if (msgrcv (mp, msg, len, type, IPC_NOWAIT) == -1)
		return -errno;
	return 0;
}

