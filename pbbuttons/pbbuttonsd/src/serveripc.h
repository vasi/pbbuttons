#ifndef INCLUDE_SERVERIPC_H
#define INCLUDE_SERVERIPC_H
/* ----------------------------------------------------------------------------
 * serveripc.h
 * definitions for client/server inter process communication.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#define MAXCLIENTS	10

struct msgport_data {
	int	server;		/* IPC id of server message port */
	int	count;				/* number of entries in the array */
	int	client[MAXCLIENTS];	/* IPC ids of registrated cilent message ports */
};

/* prototypes */
int init_msgport_data(struct msgport_data *mpd);
int register_client (struct msgport_data *mpd, int cmsgport);
int unregister_client (struct msgport_data *mpd, int cmsgport);
void handle_messages (struct msgport_data *mpd);
void distribute_to_clients(struct msgport_data *mpd, int code, int value);

#endif    /* INCLUDE_SERVERIPC_H */
