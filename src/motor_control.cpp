#include "motor_control.h"

namespace {

constexpr uint8_t PWM_PINS[4] = {
    PIN_M1_PWM,
    PIN_M2_PWM,
    PIN_M3_PWM,
    PIN_M4_PWM
};

constexpr uint8_t LEDC_CHANNELS[4] = {
    LEDC_CH_M1,
    LEDC_CH_M2,
    LEDC_CH_M3,
    LEDC_CH_M4
};

} // namespace

void MotorController::init() {
    // Safety first: keep STBY LOW before configuring anything else.
    pinMode(PIN_STBY, OUTPUT);
    digitalWrite(PIN_STBY, LOW);

    // Direction pins start LOW (coast/off).
    pinMode(PIN_L_IN1, OUTPUT);
    pinMode(PIN_L_IN2, OUTPUT);
    pinMode(PIN_R_IN1, OUTPUT);
    pinMode(PIN_R_IN2, OUTPUT);
    digitalWrite(PIN_L_IN1, LOW);
    digitalWrite(PIN_L_IN2, LOW);
    digitalWrite(PIN_R_IN1, LOW);
    digitalWrite(PIN_R_IN2, LOW);

    // Configure independent 8-bit 20 kHz LEDC PWM for M1..M4.
    for (uint8_t i = 0; i < 4; ++i) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
        ledcAttach(PWM_PINS[i], PWM_FREQ_HZ, PWM_RES_BITS);
#else
        ledcSetup(LEDC_CHANNELS[i], PWM_FREQ_HZ, PWM_RES_BITS);
        ledcAttachPin(PWM_PINS[i], LEDC_CHANNELS[i]);
#endif
        motors_[i] = {DIR_STOP, 0};
        writePwm(i, 0);
    }

    driversEnabled_  = false;
    watchdogTripped_ = false;
    lastHeartbeatMs_ = millis();
}

void MotorController::enableDrivers(bool enable) {
    if (!enable) {
        stopAll(false);
        return;
    }

    watchdogTripped_ = false;
    lastHeartbeatMs_ = millis();
    driversEnabled_  = true;
    digitalWrite(PIN_STBY, HIGH);
}

void MotorController::stopAll(bool watchdogTripped) {
    for (uint8_t i = 0; i < 4; ++i) {
        motors_[i].dir = DIR_STOP;
        motors_[i].pwm = 0;
        writePwm(i, 0);
    }

    writeSideDirection(false, DIR_STOP);
    writeSideDirection(true, DIR_STOP);

    digitalWrite(PIN_STBY, LOW);
    driversEnabled_ = false;
    if (watchdogTripped) {
        watchdogTripped_ = true;
    }
}

bool MotorController::setMotor(uint8_t id, MotorDir dir, uint8_t pwm) {
    if (id >= 4 || !driversEnabled_) {
        return false;
    }

    lastHeartbeatMs_ = millis();

    const bool rightSide = (id >= 2);
    const uint8_t sibling = id ^ 1; // M1<->M2 (0<->1), M3<->M4 (2<->3)

    if (dir == DIR_STOP || pwm == 0) {
        motors_[id].dir = DIR_STOP;
        motors_[id].pwm = 0;
        writePwm(id, 0);

        // If sibling is also stopped, de-energize shared IN1/IN2 pins.
        if (motors_[sibling].dir == DIR_STOP) {
            writeSideDirection(rightSide, DIR_STOP);
        }
        return true;
    }

    // Shared IN1/IN2 per side: if the sibling motor is running in the opposite
    // direction, stop it safely before flipping the shared direction pins.
    if (motors_[sibling].dir != DIR_STOP && motors_[sibling].dir != dir) {
        motors_[sibling].dir = DIR_STOP;
        motors_[sibling].pwm = 0;
        writePwm(sibling, 0);
    }

    writeSideDirection(rightSide, dir);
    motors_[id].dir = dir;
    motors_[id].pwm = pwm;
    writePwm(id, pwm);
    return true;
}

void MotorController::feedWatchdog() {
    lastHeartbeatMs_ = millis();
}

bool MotorController::tickWatchdog() {
    if (driversEnabled_ && (millis() - lastHeartbeatMs_ >= WATCHDOG_TIMEOUT_MS)) {
        stopAll(true);
        return true;
    }
    return false;
}

MotorDir MotorController::getSideDir(bool rightSide) const {
    const uint8_t base = rightSide ? 2 : 0;
    if (motors_[base].dir != DIR_STOP) {
        return motors_[base].dir;
    }
    if (motors_[base + 1].dir != DIR_STOP) {
        return motors_[base + 1].dir;
    }
    return DIR_STOP;
}

MotorState MotorController::getMotorState(uint8_t id) const {
    if (id >= 4) {
        return {DIR_STOP, 0};
    }
    return motors_[id];
}

void MotorController::writePwm(uint8_t id, uint8_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcWrite(PWM_PINS[id], duty);
#else
    ledcWrite(LEDC_CHANNELS[id], duty);
#endif
}

void MotorController::writeSideDirection(bool rightSide, MotorDir dir) {
    const uint8_t in1 = rightSide ? PIN_R_IN1 : PIN_L_IN1;
    const uint8_t in2 = rightSide ? PIN_R_IN2 : PIN_L_IN2;

    if (dir == DIR_FWD) {
        digitalWrite(in1, HIGH);
        digitalWrite(in2, LOW);
    } else if (dir == DIR_REV) {
        digitalWrite(in1, LOW);
        digitalWrite(in2, HIGH);
    } else {
        digitalWrite(in1, LOW);
        digitalWrite(in2, LOW);
    }
}

String MotorController::getStateJson() const {
    String json;
    json.reserve(128);
    json += F("{\"en\":");
    json += driversEnabled_ ? '1' : '0';
    json += F(",\"wd\":");
    json += watchdogTripped_ ? '1' : '0';
    json += F(",\"lDir\":");
    json += String(static_cast<uint8_t>(getSideDir(false)));
    json += F(",\"rDir\":");
    json += String(static_cast<uint8_t>(getSideDir(true)));
    json += F(",\"m\":[");
    for (uint8_t i = 0; i < 4; ++i) {
        if (i > 0) json += ',';
        json += F("{\"d\":");
        json += String(static_cast<uint8_t>(motors_[i].dir));
        json += F(",\"p\":");
        json += String(motors_[i].pwm);
        json += '}';
    }
    json += F("]}");
    return json;
}
