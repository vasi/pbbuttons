#ifndef INCLUDE_MODULE_SIPC_H
#define INCLUDE_MODULE_SIPC_H
/* ----------------------------------------------------------------------------
 * module_ipc.h
 * definitions for client/server inter process communication.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <sys/ipc.h>
#include <sys/msg.h>
#include "taglist.h"
#include "pbbipc.h"

/* public prototypes */
int ipc_init (void *handle, struct tagitem *taglist);
int ipc_exit ();
int ipc_send (int action, int mp, struct tagitem *taglist);
int ipc_receive (void *buffer, int bufferlen);
int ipc_protect_tag (long tag);
void singletag_to_clients (int action, long tag, long data);
void distribute_to_clients(int action, struct tagitem *taglist);

/* private prototypes */
int register_client (int cmsgport);
int unregister_client (int cmsgport);
int ipc_createport (key_t keyval);
int ipc_findport (key_t keyval);
int ipc_removeport (int mp);
int ipc_putmessage (int mp, struct pbbmessage *msg, int len);
int ipc_getmessage (int mp, long type, struct pbbmessage *msg, int len);
int ipc_getmessagepart (int mp, long type, struct pbbmessage *msg, int len);
int ipc_getportowner (int mp);

#endif    /* INCLUDE_MODULE_SIPC_H */
