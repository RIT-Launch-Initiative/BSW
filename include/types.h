#pragma once

struct Settings {
    float logAltitudeThresholdMeters;
    float baroAltitudeTolerance;
    float gpsAltitudeTolerance;
};

struct GnssData {
    char time[16];
    double latitude;
    double longitude;
    double altitude;
    bool locationValid;  // Recent fix. Position is 0,0 when false
    bool altitudeValid;  // Recent fix. Altitude is 0 when false
};

struct SensingData {
    float humidity;
    float temperature;
    float pressure;  // mbar
    float baroAltitude;
    float hdcTemperature;
    bool baroValid;  // Barometer responded with a plausible reading
};

struct Geofence {
    float latitude;
    float longitude;
    float radiusMeters;
    float minAltitudeMeters;
    float maxAltitudeMeters;
};
