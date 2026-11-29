#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <WebSocketsServer.h>

#include "config.h"
#include "motor_control.h"
#include "web_ui.h"

namespace {

DNSServer dnsServer;
WebServer httpServer(HTTP_PORT);
WebSocketsServer webSocket(WS_PORT);
MotorController motors;

void broadcastState() {
    String state = motors.getStateJson();
    webSocket.broadcastTXT(state);
}

void handleRoot() {
    httpServer.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    httpServer.send_P(200, "text/html", INDEX_HTML);
}

void handleCaptiveRedirect() {
    httpServer.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    httpServer.sendHeader("Location", "http://192.168.4.1/", true);
    httpServer.send(302, "text/plain", "");
}

// Lightweight integer field extractor for flat JSON payloads like {"cmd":"motor","id":0,"dir":1,"pwm":128}
int extractIntField(const String& json, const char* key, int fallback) {
    String pattern = String('"') + key + '"';
    int idx = json.indexOf(pattern);
    if (idx < 0) return fallback;
    idx = json.indexOf(':', idx + pattern.length());
    if (idx < 0) return fallback;
    ++idx;
    while (idx < static_cast<int>(json.length()) && (json[idx] == ' ' || json[idx] == '\t')) {
        ++idx;
    }
    if (idx >= static_cast<int>(json.length())) return fallback;
    return json.substring(idx).toInt();
}

void handleWsCommand(uint8_t clientNum, const String& payload) {
    if (payload.indexOf("\"hb\"") >= 0) {
        motors.feedWatchdog();
        return;
    }

    if (payload.indexOf("\"stop_all\"") >= 0) {
        motors.stopAll(false);
        broadcastState();
        return;
    }

    if (payload.indexOf("\"enable\"") >= 0) {
        int val = extractIntField(payload, "val", 0);
        motors.enableDrivers(val == 1);
        broadcastState();
        return;
    }

    if (payload.indexOf("\"motor\"") >= 0) {
        int id  = extractIntField(payload, "id", -1);
        int dir = extractIntField(payload, "dir", 0);
        int pwm = extractIntField(payload, "pwm", 0);

        if (id >= 0 && id < 4 && dir >= 0 && dir <= 2) {
            if (pwm < 0) pwm = 0;
            if (pwm > 255) pwm = 255;
            motors.setMotor(static_cast<uint8_t>(id), static_cast<MotorDir>(dir), static_cast<uint8_t>(pwm));
            broadcastState();
        } else {
            String state = motors.getStateJson();
            webSocket.sendTXT(clientNum, state);
        }
    }
}

void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
    switch (type) {
        case WStype_CONNECTED: {
            motors.feedWatchdog();
            String state = motors.getStateJson();
            webSocket.sendTXT(num, state);
            break;
        }
        case WStype_DISCONNECTED: {
            if (webSocket.connectedClients() == 0) {
                motors.stopAll(false);
            }
            break;
        }
        case WStype_TEXT: {
            String msg;
            msg.reserve(length + 1);
            for (size_t i = 0; i < length; ++i) {
                msg += static_cast<char>(payload[i]);
            }
            handleWsCommand(num, msg);
            break;
        }
        default:
            break;
    }
}

} // namespace

void setup() {
    // Initialize motor GPIOs and keep STBY (GPIO 14) LOW before anything else.
    motors.init();

    Serial.begin(115200);
    delay(50);
    Serial.println();
    Serial.println(F("[BOOT] SENTINEL-MOTOR-TEST starting (STBY=LOW)"));

    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET);
    WiFi.softAP(AP_SSID);

    Serial.print(F("[WIFI] AP SSID: "));
    Serial.print(AP_SSID);
    Serial.print(F(" | IP: "));
    Serial.println(WiFi.softAPIP());

    // Wildcard DNS resolves all hostnames to 192.168.4.1 for captive portal.
    dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    dnsServer.start(DNS_PORT, "*", AP_IP);

    // Dashboard & captive portal detection endpoints.
    httpServer.on("/", HTTP_GET, handleRoot);
    httpServer.on("/generate_204", HTTP_GET, handleCaptiveRedirect);
    httpServer.on("/gen_204", HTTP_GET, handleCaptiveRedirect);
    httpServer.on("/hotspot-detect.html", HTTP_GET, handleCaptiveRedirect);
    httpServer.on("/library/test/success.html", HTTP_GET, handleCaptiveRedirect);
    httpServer.on("/connecttest.txt", HTTP_GET, handleCaptiveRedirect);
    httpServer.on("/ncsi.txt", HTTP_GET, handleCaptiveRedirect);
    httpServer.on("/redirect", HTTP_GET, handleCaptiveRedirect);
    httpServer.onNotFound(handleCaptiveRedirect);
    httpServer.begin();

    webSocket.begin();
    webSocket.onEvent(onWebSocketEvent);

    Serial.println(F("[READY] HTTP :80 | WS :81 | Watchdog 500ms"));
}

void loop() {
    dnsServer.processNextRequest();
    httpServer.handleClient();
    webSocket.loop();

    if (motors.tickWatchdog()) {
        Serial.println(F("[SAFETY] Watchdog tripped: motors stopped, STBY=LOW"));
        broadcastState();
    }
}
