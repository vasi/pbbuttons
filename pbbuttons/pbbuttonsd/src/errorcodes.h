#ifndef INCLUDE_ERRORCODES_H
#define INCLUDE_ERRORCODES_H
/* ----------------------------------------------------------------------------
 * errorcodes.h
 * definitions of errorcodes
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

/* errorcodes */
#define ERR_OK				0
#define ERR_NOPMU			-1
#define ERR_NOMIXER			-2
#define ERR_NOKEYBEVENT		-3
#define ERR_NOBUTTONEVENT	-4
#define ERR_NOSIGINT			-5
#define ERR_NOSIGTERM		-6
#define ERR_ALREADYRUNNING	-7
#define ERR_INTERNALSELECT	-8
#define ERR_BADDEVORFILE	-9
#define ERR_NOTACHARDEVICE	-10
#define ERR_NOTABLKDEVICE	-11
#define ERR_BADMIXER			-12
#define ERR_MSGCREATEPORT	-13
#define ERR_NOADB			-14
#define ERR_PATHTOLONG		-15
#define ERR_WEIRDWARNLEVEL	-16

/* the following errors arn't real errors. They should be converted to zero
   before leaving the program. */
#define ERR_PRINTUSAGE		-100
#define ERR_PRINTVERSION		-101
#define ERR_FORKED			-102

#endif    /* INCLUDE_ERRORCODES_H */
