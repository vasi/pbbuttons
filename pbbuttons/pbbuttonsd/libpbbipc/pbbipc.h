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

#include <sys/ipc.h>
#include <sys/msg.h>

#define CHUNK(a,b,c,d)		(a)<<24 | (b)<<16 | (c)<<8 | (d)

#define SERVERPORTKEY	CHUNK('P', 'B', 'B', 'S')
#define MESSAGETYPE		CHUNK('P', 'B', 'B', 'M')

/* The following list shows the commands which are used between
    client and server to exchange information.

    The first part shows the commands a client sends to the server
    to register/deregister itself.The argument will always be the
    client's messport (or message queue) identifier, that would be
    returned by create_messageport(). If this id is invalid or the
    registration process fail due to other problems the server returned
    a message containing REGFAILED as command. If it was
    successful the client receives REGCONFIRMED.

    The messages the server sends to all registrated clients are
    straight forward. The command tells the client what an event
    occur and the argument gives additional information.

    The argument of the BATWARNING command is a little bit
    different, because it combines two values in one argument. The
    warnlevel uses the lowest 3 bits (warnlevel & 7) and the time
    remaining ist therefore shifted by 3.
*/

/* message command codes for server */
#define REGISTERCLIENT		1		/* arg = msgport */
#define UNREGISTERCLIENT		2		/* arg = msgport */
#define SAVECONFIG			3		/* no arg */
#define GOTOSLEEP			4		/* no arg */

#define RETURNTPADCONFIG	60		/* arg = msgport */
#define RETURNKBDCONFIG		61		/* arg = msgport */
#define RETURNPBBCONFIG		62		/* arg = msgport */
#define RETURNBRIGHTNESS	63		/* arg = msgport */
#define RETURNVOLUME		64		/* arg = msgport */
#define RETURNMUTE			65		/* arg = msgport */

/* message command codes for both */
#define USETPADCONFIG		80		/* arg = trackpad mode */
#define USEKBDCONFIG			81		/* arg = keyboard config */
#define USEPBBCONFIG			82		/* arg = pbbuttonsd config */
#define USEBRIGHTNESS		83		/* arg = brightness level */
#define USEVOLUME			84		/* arg = main volume level */
#define USEMUTE				85		/* arg = mute status */

/* message command codes for clients */
#define REGCONFIRMED		10		/* no arg       */
#define REGFAILED			11		/* no arg       */
#define CLIENTEXIT			12		/* no arg       */
#define DISPLAYVOLUME		20		/* arg = level */
#define DISPLAYBRIGHTNESS	21		/* arg = level */
#define DISPLAYMUTE			22		/* no arg       */
#define BATWARNING			23		/* arg = time remaining & warnlevel*/
#define SLEEPWARNING			24		/* arg = time left until sleep in seconds */
#define DISPLAYTPMODE		25		/* arg = mode (0=notab, 1=tab, 2=drag, 3=lock) */

struct pbb_message {
	long	mtype;	/* message type */
	int	code;	/* command */
	int	value;	/* argument */
};

#define PBBBIT_NOSLEEP		0
#define PBBBIT_EJECTDELAY	1
#define PBBBIT_SNOOZEDELAY	2
#define PBBBIT_MIXERDELAY	3
#define PBBBIT_BLANKSCREEN	4
#define PBBBIT_NODIM			5

#define PBBFLG_NOSLEEP		1 << PBBBIT_NOSLEEP
#define PBBFLG_EJECTDELAY	1 << PBBBIT_EJECTDELAY
#define PBBFLG_SNOOZEDELAY	1 << PBBBIT_SNOOZEDELAY
#define PBBFLG_MIXERDELAY	1 << PBBBIT_MIXERDELAY
#define PBBFLG_BLANKSCREEN	1 << PBBBIT_BLANKSCREEN
#define PBBFLG_NODIM			1 << PBBBIT_NODIM

struct pbbflags {
	unsigned int nosleep:1;
	unsigned int ejectdelay:1;
	unsigned int snoozedelay:1;
	unsigned int mixerdelay:1;
	unsigned int blankscreen:1;
	unsigned int nodim:1;
	unsigned int :0;
};

/* prototypes */
int create_msgport (key_t keyval);
int find_msgport (key_t keyval);
int remove_msgport (int mp);
int put_message (int mp, struct pbb_message *msg);
int get_message (int mp, long type, struct pbb_message *msg);

#endif    /* INCLUDE_PBBIPC_H */
