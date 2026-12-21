#pragma once

// Decides when to release the payload. No Arduino code in here so that it can
// be unit tested on a computer with `pio test -e native`

#include <stddef.h>
#include <stdint.h>

#include "types.h"

struct DropConfig {
    bool globalDropEnabled;
    float globalDropAltitudeMeters;
    uint8_t confirmSamples;  // Consecutive loops that must agree before dropping
};

enum class DropReason { None, Geofence, GlobalAltitude };

double distanceMeters(double lat1, double lon1, double lat2, double lon2);

bool isPlausibleBaro(float pressureMbar, float altitudeMeters);

bool isValidGeofence(const Geofence& fence);

// Checks one set of readings. Sensors that are not valid are ignored
DropReason evaluateDrop(const GnssData& gnss, const SensingData& sensing,
                        const Geofence* fences, size_t fenceCount,
                        const DropConfig& config);

// Filters out one off bad readings, since a drop can't be undone
class DropConfirmer {
   public:
    bool update(bool shouldDrop, uint8_t samplesNeeded);

   private:
    uint8_t count = 0;
};
