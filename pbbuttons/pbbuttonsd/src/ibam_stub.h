#ifndef INCLUDE_IBAM_H
#define INCLUDE_IBAM_H
/* ----------------------------------------------------------------------------
 * ibam_stub.h
 * prototypes and definitions for ibam integration.
 *
 * Copyright 2005 Matthias Grimm
 * IBAM is Copyright by Sebastion Ritterbusch <sebastian@ritterbusch.de>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version
 * 2 of the License, or (at your option) any later version.
 * ----------------------------------------------------------------------------*/


/* prototypes */
int ibam_init(const char *data_path);
void ibam_exit();
void ibam_recordProfile();
int ibam_getBatteryTimeAdaptive();
int ibam_getChargeTimeAdaptive();

#endif    /* INCLUDE_IBAM_H */
