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
int ipc_init ();
int ipc_exit ();
int ipc_send (int action, struct tagitem *taglist);
int ipc_send_single (int action, long tag, long data);
int ipc_receive (void *buffer, int bufferlen);

/* private prototypes */
int ipc_createport (key_t keyval);
int ipc_findport (key_t keyval);
int ipc_removeport (int mp);
int ipc_putmessage (int mp, struct pbbmessage *msg, int len);
int ipc_getmessage (int mp, long type, struct pbbmessage *msg, int len);
int ipc_getmessagepart (int mp, long type, struct pbbmessage *msg, int len);

#endif    /* INCLUDE_MODULE_SIPC_H */
