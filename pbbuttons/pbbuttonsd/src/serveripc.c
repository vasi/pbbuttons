/* ----------------------------------------------------------------------------
 * serveripc.c
 * high level functions used from the server to handle the
 * client/server inter process communication.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#include <errno.h>
#include <pbbipc.h>

#include "serveripc.h"
#include "errorcodes.h"


/* ------------------------ SERVER MESSAGE FUNCIONS ---------------------------- */
int init_msgport_data (struct msgport_data *mpd)
{
	int result, i;

	mpd->server = -1;
	mpd->count = 0;
	for (i=0; i < MAXCLIENTS; i++)
		mpd->client[i] = 0;

	if ((result = create_msgport(SERVERPORTKEY)) < 0) {
		if (result == -EEXIST)
			return ERR_ALREADYRUNNING;
		else {
			return ERR_MSGCREATEPORT;
		}
	} else {
		mpd->server = result;
		return ERR_OK;
	}
}

/* This function adds a client message port to the list. This client will get event messages
   from the server in the future. If the client was successfull added, the return value
   would be 0, otherwise -1 */
int register_client (struct msgport_data *mpd, int cmsgport)
{
	int idx = mpd->count;

	if (idx < (MAXCLIENTS -1)) {
		mpd->client[idx++] = cmsgport;
		mpd->count = idx;
		return 0;
	} else
		return -1;
}

/* This function removes a client message port from the list and reorganizes the
   list so that gaps would be eliminated. This client won't get further messages from
   the server. If the client was successfull removed, the return value would be 0,
   otherwise -1 */
int unregister_client (struct msgport_data *mpd, int cmsgport)
{
	int idx = mpd->count;
	int i;

	for (i=0; i < idx; i++)
		if (mpd->client[i] == cmsgport) {
			for (idx--; i < idx; i++)
				mpd->client[i] = mpd->client[i+1];
			mpd->client[idx] = 0;
			mpd->count = idx;
			return 0;
		}
	return -1;
}

/* This function handles incomming messages for the server */
void handle_messages (struct msgport_data *mpd)
{
	struct pbb_message msg;
	int cport;

	if ((get_message(mpd->server, 0, &msg)) == 0)
		switch (msg.code) {
		case REGISTERCLIENT:
			cport = msg.value;
			if ((register_client (mpd, cport)) == -1)      /* put client port into list */
				msg.code = REGFAILED;
			else
				msg.code = REGCONFIRMED;
			msg.value = 0;
			if ((put_message(cport, &msg)) != 0)     /* send confirmation or error */
				unregister_client(mpd, cport);        /* if not successful -> unregister */
			break;
		case UNREGISTERCLIENT:
			unregister_client (mpd, msg.value);     /* delete client port from list */
			break;
		}
}

/* This function sends a message with given code and value to every registered
    client. If an error with a client occured, that client would be unregistered */
void distribute_to_clients(struct msgport_data *mpd, int code, int value)
{
	struct pbb_message msg;
	int i;

	msg.code = code;
	msg.value = value;
	for (i=0; i < mpd->count; i++) {
		if ((put_message(mpd->client[i], &msg)) != 0)
			unregister_client (mpd, mpd->client[i--]);
	}
}

