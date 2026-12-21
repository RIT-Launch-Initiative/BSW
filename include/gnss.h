#pragma once

#include <stddef.h>

#include "types.h"

void gnssInit();

// Drain the GPS serial buffer. Call often, the buffer only holds ~350 ms of data
void gnssPoll();

void gnssExecute(GnssData& data);

const Geofence* getGeofences();
size_t getGeofenceCount();
