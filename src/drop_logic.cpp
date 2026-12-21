#include "drop_logic.h"

#include <math.h>

static constexpr double EARTH_RADIUS_METERS = 6371009.0;
static constexpr double DEG_TO_RADIANS = 3.14159265358979323846 / 180.0;

// MS5607 range is 10 to 1200 mbar. Leave some room at the bottom for high flights
static constexpr float MIN_PRESSURE_MBAR = 1;
static constexpr float MAX_PRESSURE_MBAR = 1200;

double distanceMeters(double lat1, double lon1, double lat2, double lon2) {
    double sinLat = sin((lat2 - lat1) * DEG_TO_RADIANS / 2);
    double sinLon = sin((lon2 - lon1) * DEG_TO_RADIANS / 2);
    double a = sinLat * sinLat + cos(lat1 * DEG_TO_RADIANS) *
                                     cos(lat2 * DEG_TO_RADIANS) * sinLon * sinLon;
    return 2 * EARTH_RADIUS_METERS * atan2(sqrt(a), sqrt(1 - a));
}

bool isPlausibleBaro(float pressureMbar, float altitudeMeters) {
    return isfinite(altitudeMeters) && pressureMbar >= MIN_PRESSURE_MBAR &&
           pressureMbar <= MAX_PRESSURE_MBAR;
}

bool isValidGeofence(const Geofence& fence) {
    // Written so that NaN fails every check
    return fence.latitude >= -90 && fence.latitude <= 90 &&
           fence.longitude >= -180 && fence.longitude <= 180 &&
           fence.radiusMeters > 0 && isfinite(fence.radiusMeters) &&
           isfinite(fence.minAltitudeMeters) && isfinite(fence.maxAltitudeMeters) &&
           fence.maxAltitudeMeters > fence.minAltitudeMeters;
}

static bool withinAltitude(const Geofence& fence, double altitude) {
    return altitude >= fence.minAltitudeMeters && altitude <= fence.maxAltitudeMeters;
}

DropReason evaluateDrop(const GnssData& gnss, const SensingData& sensing,
                        const Geofence* fences, size_t fenceCount,
                        const DropConfig& config) {
    if (gnss.locationValid) {
        for (size_t i = 0; i < fenceCount; ++i) {
            // Altitude first since it is much cheaper than the distance
            bool altitudeOk =
                (sensing.baroValid && withinAltitude(fences[i], sensing.baroAltitude)) ||
                (gnss.altitudeValid && withinAltitude(fences[i], gnss.altitude));

            if (altitudeOk &&
                distanceMeters(gnss.latitude, gnss.longitude, fences[i].latitude,
                               fences[i].longitude) <= fences[i].radiusMeters) {
                return DropReason::Geofence;
            }
        }
    }

    if (config.globalDropEnabled &&
        ((sensing.baroValid && sensing.baroAltitude >= config.globalDropAltitudeMeters) ||
         (gnss.altitudeValid && gnss.altitude >= config.globalDropAltitudeMeters))) {
        return DropReason::GlobalAltitude;
    }

    return DropReason::None;
}

bool DropConfirmer::update(bool shouldDrop, uint8_t samplesNeeded) {
    if (!shouldDrop) {
        count = 0;
        return false;
    }
    if (count < UINT8_MAX) ++count;
    return count >= samplesNeeded;
}
