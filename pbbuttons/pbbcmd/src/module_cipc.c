/* ----------------------------------------------------------------------------
 * module_cipc.c
 * functions for client/server inter process communication
 * version 2002-06-30
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/msg.h>

#include "errorcodes.h"
#include "module_cipc.h"
#include "taglist.h"

#define MSGMAX 8192      /* from <linux/msg.h>  */

/* --- private module data structure of module ipc messages --- */
struct moddata_ipc {
	long msgport;
	long serverport;
} modbase_ipc;

/* --- interface functions of module ipc messages --- */

/* Init function does module data initialisation. If the parameter
   reg  = 0, the client wouldn't be regustered at the server. */

int
ipc_init (int reg)
{
	struct moddata_ipc *base = &modbase_ipc;

	base->msgport = 0;
	base->serverport = 0;

	if ((base->serverport = ipc_findport(SERVERPORTKEY)) < 0) {
		return E_NOSERVER;
	} else if ((base->msgport = ipc_createport( getpid() )) < 0) {
		return E_MSGPORT;
	} else if (reg == 1)
		if ((ipc_send (REGISTERCLIENT, NULL)) < 0) {
			return E_REGISTER;
	}
	return 0;
}

/* Exit function does module data cleanup. */

int
ipc_exit ()
{
	struct moddata_ipc *base = &modbase_ipc;

	ipc_send (UNREGISTERCLIENT, NULL);
	if (base->msgport >= 0)
		ipc_removeport(base->msgport);
	return 0;
}

/* Function to send a ipc message to the server's messageport.
   if the pointer 'taglist' was NULL, an empty taglist would be
   created and sent to the server. */

int
ipc_send (int action, struct tagitem *taglist)
{
	struct moddata_ipc *base = &modbase_ipc;
	char msgbuffer[MSGMAX], *strptr, *strdata, *nullstr = "";
	struct pbbmessage *pbbmsg;
	int n = 0;

	pbbmsg = (struct pbbmessage *) msgbuffer;
	pbbmsg->returnport = base->msgport;
	pbbmsg->action = action;

	if (taglist ==  NULL) {
		pbbmsg->taglist[n].tag = TAG_END;
		pbbmsg->taglist[n].data = 0;
	} else do {
		pbbmsg->taglist[n].tag = taglist[n].tag;
		pbbmsg->taglist[n].data = taglist[n].data;
	} while (taglist[n++].tag != TAG_END);

	strptr = (char *) &pbbmsg->taglist[n];
	n = 0;
	do {      /* copy and reloc stringdata in tags */
		if ((pbbmsg->taglist[n].tag & FLG_STRING)) {
			strdata = (char*)  pbbmsg->taglist[n].data;
			if (strdata == NULL)
				strdata = nullstr;
			if (strptr + strlen (strdata) + 1 >= msgbuffer + sizeof (msgbuffer))
				return -1;
			strcpy (strptr, strdata);
			pbbmsg->taglist[n].data = (long) (strptr - msgbuffer);
			strptr += strlen (strdata) + 1 ;
		}
	} while (pbbmsg->taglist[n++].tag != TAG_END);

	if ((ipc_putmessage (base->serverport, pbbmsg, (int) (strptr - msgbuffer))) == 0)
		return 0;   /* message sent */
	return -1;  /* message not sent */
}

/* This function distributes a single tag to the server. */

int
ipc_send_single (int action, long tag, long data)
{
	struct tagitem taglist[2];

	taglist_init (taglist);
	taglist_add (taglist, tag, data);
	return ipc_send (action, taglist);
}

/* This funcion will check it there are messages pending at the messageport.
    If so the message would be received and returned. In this case all string
    pointers in the buffer are adjusted and zero is returned.
    If it was something wrong with the message or no message was pending,
    -1 would be returned and the contents of the buffer is invalid.
    If REGISTERCLIENT or UNREGISTERCLIENT were received, the
    messages would be processed here directly. the returncode in this case
    is also -1. */

int
ipc_receive (void *buffer, int bufferlen)
{
	struct moddata_ipc *base = &modbase_ipc;
	struct pbbmessage *pbbmsg = (struct pbbmessage *) buffer;
	int n;

	if (ipc_getmessage (base->msgport, 0, pbbmsg, bufferlen) < 0) {
		if (errno == -E2BIG)
			ipc_getmessagepart (base->msgport, 0, pbbmsg, bufferlen);
	} else if (pbbmsg->messagetype == MESSAGETYPE) {
		n = 0;
		do {      /* reloc stringdata in tags */
			if ( !(pbbmsg->taglist[n].tag & FLG_ERROR) &&
			       (pbbmsg->taglist[n].tag & FLG_STRING))
				pbbmsg->taglist[n].data += (long) buffer;
		} while (pbbmsg->taglist[n++].tag != TAG_END);
		return 0;   /* message received */
	}
	return -1;  /* no message pending or ignore it */
}

/* ---------------------- LOW LEVEL MESSAGE FUNCTIONS ----------------------- */

/* This function create an new message port with world read/write permissions.
   The result is an errorcode or an IPC identifier for the messageport */

int
ipc_createport (key_t keyval)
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

int
ipc_findport (key_t keyval)
{
	int mp;

	if ((mp = msgget(keyval, 0)) == -1)
		return -errno;
	return mp;
}

/* This function removed a messageport from the kernel list. */

int
ipc_removeport (int mp)
{
        if( msgctl( mp, IPC_RMID, 0) == -1)
                return -errno;
        return 0;
}

/* This function puts a message to a given IPC messagequeue */

int
ipc_putmessage (int mp, struct pbbmessage *msg, int len)
{
	msg->messagetype = MESSAGETYPE;
        if (msgsnd (mp, msg, len - sizeof(long), 0) == -1)
		return -errno;
	return 0;
}

/* This function polls the next message from the given IPC message queue.
   if there is no new message pending it returns immediately with a
   corresponding return code. */

int
ipc_getmessage (int mp, long type, struct pbbmessage *msg, int len)
{
        if (msgrcv (mp, msg, len, type, IPC_NOWAIT) == -1)
		return -errno;
	return 0;
}

/* This function polls the next message from the given IPC message queue.
   if there is no new message pending it returns immediately with a
   corresponding return code. This function gets also messages that are to
   big for the buffer. In this case the buffer is filled to its end and the rest of
   the message is lost. */

int
ipc_getmessagepart (int mp, long type, struct pbbmessage *msg, int len)
{
        if (msgrcv (mp, msg, len, type, IPC_NOWAIT | MSG_NOERROR) == -1)
		return -errno;
	return 0;
}

