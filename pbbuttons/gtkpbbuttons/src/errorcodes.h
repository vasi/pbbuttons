#ifndef INCLUDE_ERRORCODES_H
#define INCLUDE_ERRORCODES_H
/* ----------------------------------------------------------------------------
 * errorcodes.h
 * definitions of errorcodes used in pbbuttonsd and its modules
 *
 * Copyright 2002 Matthias Grimm (joker@cymes.de).
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/

#define E_PERM		1
#define E_PRIVATE		2
#define E_NOEXIST		3
#define E_NOCHAR		4
#define E_NOBLK		5
#define E_NOFILE		6
#define E_BUFOVL		7
#define E_OPEN		8
#define E_FORMAT		9
#define E_MSGPORT	10
#define E_TWICE		11
#define E_INFO		12
#define E_NOSERVER	13
#define E_REGISTER	14

/* errorcodes */
#define ERR_OK				0
#define ERR_NOSIGINT			-1
#define ERR_NOSIGTERM		-2
#define ERR_MSGCREATEPORT	-3
#define ERR_MSGNOPORT		-4
#define ERR_REGISTER			-5
#define ERR_BADDEVORFILE	-6
#define ERR_NOTACHARDEVICE	-7
#define ERR_NOTABLKDEVICE	-8

/* The following errors arn't real errors. They should be converted to
   zero before leaving the program. */
#define ERR_PRINTUSAGE		-100
#define ERR_PRINTVERSION		-101
#define ERR_FORKED			-102

 #endif    /* INCLUDE_ERRORCODES_H */
