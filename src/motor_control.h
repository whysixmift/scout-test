#pragma once

#include <Arduino.h>
#include "config.h"

enum MotorDir : uint8_t {
    DIR_STOP = 0,
    DIR_FWD  = 1,
    DIR_REV  = 2
};

struct MotorState {
    MotorDir dir = DIR_STOP;
    uint8_t pwm  = 0;
};

class MotorController {
public:
    void init();

    // Enable or disable TB6612FNG STBY (GPIO 14).
    // Disabling immediately stops all motors and pulls STBY LOW.
    void enableDrivers(bool enable);

    // Immediately stop all motors (PWM=0, IN1/IN2=LOW) and pull STBY LOW.
    void stopAll(bool watchdogTripped = false);

    // Command a single motor (id: 0=M1, 1=M2, 2=M3, 3=M4).
    // Returns false if drivers are disabled or id is invalid.
    bool setMotor(uint8_t id, MotorDir dir, uint8_t pwm);

    // Refresh communication watchdog timestamp.
    void feedWatchdog();

    // Check watchdog timeout; returns true if it just tripped.
    bool tickWatchdog();

    bool isDriversEnabled() const { return driversEnabled_; }
    bool isWatchdogTripped() const { return watchdogTripped_; }
    MotorDir getSideDir(bool rightSide) const;
    MotorState getMotorState(uint8_t id) const;

    // Compact JSON state snapshot for WebSocket clients.
    String getStateJson() const;

private:
    void writePwm(uint8_t id, uint8_t duty);
    void writeSideDirection(bool rightSide, MotorDir dir);

    MotorState motors_[4];
    bool driversEnabled_  = false;
    bool watchdogTripped_ = false;
    uint32_t lastHeartbeatMs_ = 0;
};
