#ifndef INCLUDE_PBBIPC_H
#define INCLUDE_PBBIPC_H
/* ----------------------------------------------------------------------------
 * pbbipc.h
 * definitions for client/server inter process communication.
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#define CHUNK(a,b,c,d)		((a)<<24 | (b)<<16 | (c)<<8 | (d))

#define SERVERPORTKEY	CHUNK('P', 'B', 'B', 'S')
#define MESSAGETYPE		CHUNK('P', 'B', 'B', 'M')
#define MAXCLIENTS		10

/* action codes */
#define REGISTERCLIENT		1		/* arg = msgport */
#define UNREGISTERCLIENT		2		/* arg = msgport */
#define REGFAILED			3		/* no arg             */
#define CLIENTEXIT			4		/* no arg             */

#define CHANGEVALUE			10		/* arg = taglist */
#define CHANGEERROR			11		/* arg = taglist */
#define WARNING				12		/* arg = taglist */
#define READVALUE			13		/* arg = taglist */

struct pbbmessage {
	long			messagetype;
	long			returnport;
	long			action;
	struct tagitem	taglist[1];
};

#endif    /* INCLUDE_PBBIPC_H */
