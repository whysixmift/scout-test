#pragma once

#include <Arduino.h>

// ============================================================================
// Wi-Fi AP & Captive Portal Configuration
// ============================================================================
constexpr const char* AP_SSID = "SENTINEL-MOTOR-TEST";
const IPAddress AP_IP(192, 168, 4, 1);
const IPAddress AP_GATEWAY(192, 168, 4, 1);
const IPAddress AP_SUBNET(255, 255, 255, 0);

constexpr uint16_t HTTP_PORT = 80;
constexpr uint16_t WS_PORT = 81;
constexpr uint16_t DNS_PORT = 53;

// ============================================================================
// Safety & Watchdog Configuration
// ============================================================================
constexpr uint32_t WATCHDOG_TIMEOUT_MS = 500;

// ============================================================================
// TB6612FNG GPIO Mapping
// ============================================================================
// Shared Standby (both Driver #1 Left and Driver #2 Right)
// Note: GPIO 14 is an ESP32 MTMS strapping/boot-log pin. Use an external
// 10 kOhm pull-down resistor on STBY so drivers remain disabled during reset.
constexpr uint8_t PIN_STBY = 14;

// Driver #1 (Left): M1 (Front Left) & M2 (Rear Left)
// Note: IN1/IN2 are shared between M1 and M2.
constexpr uint8_t PIN_M1_PWM = 25;  // PWMA
constexpr uint8_t PIN_M2_PWM = 13;  // PWMB (GPIO 13 is MTCK; safe as output after boot)
constexpr uint8_t PIN_L_IN1  = 27;  // AIN1 / BIN1
constexpr uint8_t PIN_L_IN2  = 26;  // AIN2 / BIN2

// Driver #2 (Right): M3 (Front Right) & M4 (Rear Right)
// Note: IN1/IN2 are shared between M3 and M4.
constexpr uint8_t PIN_M3_PWM = 21;  // PWMA
constexpr uint8_t PIN_M4_PWM = 5;   // PWMB (GPIO 5 is a strapping pin; keep high-Z/pull-down)
constexpr uint8_t PIN_R_IN1  = 18;  // AIN1 / BIN1
constexpr uint8_t PIN_R_IN2  = 19;  // AIN2 / BIN2

// ============================================================================
// LEDC PWM Configuration (8-bit 0-255, 20 kHz)
// ============================================================================
constexpr uint32_t PWM_FREQ_HZ = 20000;
constexpr uint8_t  PWM_RES_BITS = 8;

// LEDC channels (used by ESP32 Arduino Core 2.x; Core 3.x uses pin-based API)
constexpr uint8_t LEDC_CH_M1 = 0;
constexpr uint8_t LEDC_CH_M2 = 1;
constexpr uint8_t LEDC_CH_M3 = 2;
constexpr uint8_t LEDC_CH_M4 = 3;
