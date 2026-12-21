#include "drop_logic.h"
#include "gnss.h"
#include "types.h"

#include <Adafruit_SPIFlash.h>
#include <Arduino.h>
#include <TinyGPS++.h>
#include <cstdio>

static constexpr size_t MAX_GEOFENCES = 32;
static Geofence geofences[MAX_GEOFENCES]{0};
static size_t geofenceCount = 0;
static const uint32_t GPSBaud = 9600;
static constexpr uint32_t MAX_FIX_AGE_MS = 5000;

extern SdFs sd;
TinyGPSPlus gps;

const Geofence* getGeofences() { return geofences; }

size_t getGeofenceCount() { return geofenceCount; }

static void loadGeofences() {
    geofenceCount = 0;

    FsFile file = sd.open("/geofences", FILE_READ);
    if (!file) {
        Serial.println("\tWARNING: No geofences file on SD card");
        return;
    }

    if (file.size() % sizeof(Geofence) != 0) {
        Serial.println("\tWARNING: Geofences file is corrupt, ignoring it");
        file.close();
        return;
    }

    if (file.size() / sizeof(Geofence) > MAX_GEOFENCES) {
        Serial.print("\tWARNING: Too many geofences, only using the first ");
        Serial.println(MAX_GEOFENCES);
    }

    Geofence fence;
    for (size_t i = 0; i < MAX_GEOFENCES; ++i) {
        if (file.read(&fence, sizeof(fence)) != (int)sizeof(fence)) break;

        if (!isValidGeofence(fence)) {
            Serial.print("\tWARNING: Skipping invalid geofence ");
            Serial.println(i);
            continue;
        }
        geofences[geofenceCount++] = fence;
    }
    file.close();
}

void gnssInit() {
    Serial.println("=============");
    Serial.println("    GNSS    ");
    Serial.println("=============");

    loadGeofences();
    Serial.print("\tLoaded ");
    Serial.print(geofenceCount);
    Serial.println(" geofences");
    for (size_t i = 0; i < geofenceCount; ++i) {
        Serial.print("\tGeofence ");
        Serial.print(i);
        Serial.print(": Lat ");
        Serial.print(geofences[i].latitude, 6);
        Serial.print(", Lon ");
        Serial.print(geofences[i].longitude, 6);
        Serial.print(", Radius ");
        Serial.print(geofences[i].radiusMeters);
        Serial.print(" m, Alt ");
        Serial.print(geofences[i].minAltitudeMeters);
        Serial.print("-");
        Serial.print(geofences[i].maxAltitudeMeters);
        Serial.println(" m");
    }


    Serial1.begin(GPSBaud);
    Serial.println("GNSS initialized");
}

void gnssPoll() {
    while (Serial1.available()) {
        gps.encode(Serial1.read());
    }
}

void gnssExecute(GnssData& data) {
    gnssPoll();

    if (gps.time.isValid()) {
        snprintf(data.time, sizeof(data.time), "%02d:%02d:%02d",
                 gps.time.hour(), gps.time.minute(), gps.time.second());
    } else {
        data.time[0] = '\0';
    }

    // TinyGPS++ keeps isValid() true forever after the first fix, so check age too
    data.locationValid = gps.location.isValid() && gps.location.age() < MAX_FIX_AGE_MS;
    data.altitudeValid = gps.altitude.isValid() && gps.altitude.age() < MAX_FIX_AGE_MS;

    data.latitude  = data.locationValid ? gps.location.lat()    : 0.0;
    data.longitude = data.locationValid ? gps.location.lng()    : 0.0;
    data.altitude  = data.altitudeValid ? gps.altitude.meters() : 0.0;
}
