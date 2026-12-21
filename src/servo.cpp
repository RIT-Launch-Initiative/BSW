#include "servo.h"

#include <Arduino.h>
#include <Servo.h>

static constexpr int SERVO_CLOSED = 0;
static constexpr int SERVO_OPEN = 40;

static Servo servo;

void servoInit(uint8_t pin) {
    // Set the position first, otherwise attach starts at the 90 degree default
    servo.write(SERVO_CLOSED);
    servo.attach(pin);
}

void servoClose(uint8_t pin) {
    servo.write(SERVO_CLOSED);
}

void servoOpen(uint8_t pin) { servo.write(SERVO_OPEN); }
