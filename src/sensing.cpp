#include "sensing.h"
#include "drop_logic.h"
#include "types.h"

#include <Arduino.h>
#include <HDC2080.h>
#include <MS56XX.h>
#include <Wire.h>

#define HDC2080_ADDR 0x40

static constexpr uint32_t BARO_TIMEOUT_MS = 50;

MS56XX ms5607(MS56XX_ADDR_LOW, MS5607);
HDC2080 hdc2080(HDC2080_ADDR);
static bool baroReady = false;

uint8_t HDC2080_OFFSET_LSB = 90; // offset / 0.16 = 14 / 0.16 = 90

static void hdc2080Init() {

    hdc2080.begin();
    hdc2080.reset();

    hdc2080.setRate(ONE_HZ);
    hdc2080.setMeasurementMode(TEMP_AND_HUMID);
    hdc2080.setTempRes(FOURTEEN_BIT);
    hdc2080.setHumidRes(FOURTEEN_BIT);

    // This will have measurements trigger periodically
    hdc2080.triggerMeasurement();
}

void sensingInit() {
    Wire.begin();
    Serial.println("=============");
    Serial.println("   Sensors   ");
    Serial.println("=============");
    baroReady = ms5607.begin();
    Serial.println(baroReady ? "\tMS5607 initialized" : "\tWARNING: MS5607 not found, check wiring");
    hdc2080Init();
    Serial.println("\tHDC2080 initialized");
}

static bool baroResponds() {
    Wire.beginTransmission(ms5607.device_address);
    return Wire.endTransmission() == 0;
}

// Returns true once a fresh reading is ready. A missing barometer otherwise
// reads as 0 pressure, which the library turns into 44330 m
static bool readBaro() {
    if (!baroResponds()) {
        baroReady = false;
        return false;
    }

    if (!baroReady) {
        baroReady = ms5607.begin();
        if (!baroReady) return false;
    }

    // doBaro is a state machine and needs a few calls to finish a conversion
    uint32_t start = millis();
    while (!ms5607.doBaro(true)) {
        if (millis() - start > BARO_TIMEOUT_MS) return false;
    }
    return true;
}

void sensingExecute(SensingData& data) {
    bool freshBaro = readBaro();
    // HDC2080 doesn't need a call if setup properly

    data.humidity = hdc2080.readHumidity();
    data.hdcTemperature = hdc2080.readTemp();

    data.pressure = ms5607.pressure / 100.0f;  // Pa to mbar
    data.temperature = ms5607.temperature;
    data.baroAltitude = ms5607.altitude;
    data.baroValid = freshBaro && isPlausibleBaro(data.pressure, data.baroAltitude);
}
