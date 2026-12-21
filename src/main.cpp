#include <Arduino.h>
#include "datalogging.h"
#include "drop_logic.h"
#include "filesystem.h"
#include "gnss.h"
#include "sensing.h"
#include "servo.h"
#include "settings.h"
#include "types.h"

bool DEBUG = true;

static constexpr uint32_t LOOP_PERIOD_MS = 1000;

// Jonathan - Make this a config eventually
static DropConfig dropConfig{true, 10000, 3};

static SensingData sensorData{0};
static GnssData gnssData{0};
static Settings settings{0};

#ifndef PULL_BRIDGE_OUTPUT_PIN
#define PULL_BRIDGE_OUTPUT_PIN 6
#endif
#ifndef PULL_BRIDGE_READ_PIN
#define PULL_BRIDGE_READ_PIN 7
#endif

#ifndef SERVO_CONTROL_PIN
#define SERVO_CONTROL_PIN 9
#endif

static void printSensingData() {
    Serial.print("MS5607 Altitude: ");
    Serial.print(sensorData.baroAltitude);
    Serial.print(" m, ");
    Serial.print("Pressure: ");
    Serial.print(sensorData.pressure);
    Serial.print(" mbar, ");
    Serial.print("Temp: ");
    Serial.print(sensorData.temperature);
    Serial.println(" C");

    Serial.print("HDC2080 Temp: ");
    Serial.print(sensorData.hdcTemperature);
    Serial.print(" C, ");
    Serial.print("Humidity: ");
    Serial.print(sensorData.humidity);
    Serial.println(" %");
}

static void printGnssData() {
    Serial.print("GNSS Time: ");
    Serial.print(gnssData.time);
    Serial.print(", Lat: ");
    Serial.print(gnssData.latitude, 6);
    Serial.print(", Lon: ");
    Serial.print(gnssData.longitude, 6);
    Serial.print(", Alt: ");
    Serial.print(gnssData.altitude);
    Serial.println(" m");

    if (!sensorData.baroValid) Serial.println("WARNING: No valid barometer reading");
    if (!gnssData.locationValid) Serial.println("WARNING: No GPS fix");
}

void setup() {
    Serial.begin(115200);
    delay(3000);

    filesystemInit();

    sensingInit();
    dataloggingInit();
    gnssInit();

    // loadSettings(settings);

    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(PULL_BRIDGE_OUTPUT_PIN, OUTPUT);
    digitalWrite(PULL_BRIDGE_OUTPUT_PIN, LOW);
    pinMode(PULL_BRIDGE_READ_PIN, INPUT_PULLUP);

    servoInit(SERVO_CONTROL_PIN);
    servoClose(SERVO_CONTROL_PIN);

    if (DEBUG) {
        Serial.println("Debug logs active");
    }
}

static void handleTelemetryGet() {
    sensingExecute(sensorData);
    gnssExecute(gnssData);
}

static void handleDatalogging() {
    bool writePinHigh = (digitalRead(PULL_BRIDGE_READ_PIN) == LOW);
    static bool loggerOpen = false;

    if (writePinHigh) {
        if (DEBUG && !loggerOpen) {
            Serial.println("BRIDGED (logging enabled)");
        }

        loggerOpen = true;
        dataloggingExecute(gnssData, sensorData);
    } else if (loggerOpen) {
        if (DEBUG) {
            Serial.println("OPEN (logging disabled)");
        }

        loggerOpen = false;
        closeDatalogger();
    }
}


static void handleDrop() {
    static DropConfirmer confirmer;
    static bool dropped = false;
    static bool ledState = false;

    if (!dropped) {
        DropReason reason = evaluateDrop(gnssData, sensorData, getGeofences(),
                                         getGeofenceCount(), dropConfig);
        if (!confirmer.update(reason != DropReason::None, dropConfig.confirmSamples)) {
            return;
        }

        dropped = true;
        dataloggingSetDropped(true);
        Serial.println(reason == DropReason::Geofence ? "DROP: inside geofence"
                                                      : "DROP: global altitude reached");
    }

    servoOpen(SERVO_CONTROL_PIN);
    ledState = !ledState;
    digitalWrite(LED_BUILTIN, ledState ? HIGH : LOW);
}

// Keep reading GPS while waiting so its serial buffer never overflows
static void waitForNextLoop() {
    static uint32_t lastLoop = 0;
    while (millis() - lastLoop < LOOP_PERIOD_MS) {
        gnssPoll();
    }
    lastLoop = millis();
}

void loop() {
    handleTelemetryGet();
    handleDrop();
    handleDatalogging();

    if (DEBUG) {
        printSensingData();
        printGnssData();
    }
    waitForNextLoop();
}
