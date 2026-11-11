#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <Client.h>

class UbidotsClient {
public:
    UbidotsClient(Client& client, uint16_t port, const char* token)
        : _client(client), _port(port), _token(token), _valueCount(0), _debug(false) {
    }

    void setDebug(bool enabled) {
        _debug = enabled;
    }

    bool add(const char* name, double value) {
        if (name == nullptr) {
            return false;
        }

        if (_valueCount >= MAX_VALUES) {
            if (_debug) {
                Serial.println("Ubidots: value buffer full");
            }
            return false;
        }

        _values[_valueCount].name = name;
        _values[_valueCount].value = value;
        ++_valueCount;

        return true;
    }

    bool send(const char* deviceLabel) {
        if (deviceLabel == nullptr) {
            return false;
        }

        if (_valueCount == 0) {
            if (_debug) {
                Serial.println("Ubidots: no values to send");
            }
            return false;
        }

        if (_debug) {
            Serial.print("Ubidots: connecting to ");
            Serial.print(HOST);
            Serial.print(":");
            Serial.println(_port);
        }

        if (!_client.connect(HOST, _port)) {
            if (_debug) {
                Serial.println("Ubidots: connection failed");
            }
            return false;
        }

        const String payload = buildPayload();
        const bool success = sendRequest(deviceLabel, payload);

        if (success) {
            _valueCount = 0;
        }

        return success;
    }

private:
    static constexpr size_t MAX_VALUES = 10;
    static constexpr const char* HOST = "industrial.api.ubidots.com";

    struct Value {
        const char* name;
        double value;
    };

    Client& _client;
    uint16_t _port;
    const char* _token;

    Value _values[MAX_VALUES];
    size_t _valueCount;
    bool _debug;

    String buildPayload() const {
        JsonDocument doc;

        for (size_t i = 0; i < _valueCount; ++i) {
            doc[_values[i].name] = _values[i].value;
        }

        String payload;
        serializeJson(doc, payload);
        return payload;
    }

    bool sendRequest(const char* deviceLabel, const String& payload) {
        _client.print("POST /api/v1.6/devices/");
        _client.print(deviceLabel);
        _client.println(" HTTP/1.1");

        _client.print("Host: ");
        _client.println(HOST);

        _client.println("User-Agent: ESP32-UbidotsClient");

        _client.print("X-Auth-Token: ");
        _client.println(_token);

        _client.println("Content-Type: application/json");

        _client.print("Content-Length: ");
        _client.println(payload.length());

        _client.println("Connection: close");
        _client.println();
        _client.print(payload);

        if (_debug) {
            Serial.println("Ubidots: request sent");
            Serial.print("Ubidots: payload: ");
            Serial.println(payload);
        }

        constexpr unsigned long RESPONSE_TIMEOUT_MS = 5000;
        const unsigned long start = millis();

        while (!_client.available()) {
            if (!_client.connected()) {
                if (_debug) {
                    Serial.println("Ubidots: connection closed before response");
                }
                _client.stop();
                return false;
            }

            if (millis() - start > RESPONSE_TIMEOUT_MS) {
                if (_debug) {
                    Serial.println("Ubidots: response timeout");
                }
                _client.stop();
                return false;
            }

            delay(10);
        }

        String statusLine = _client.readStringUntil('\n');
        statusLine.trim();

        if (_debug) {
            Serial.print("Ubidots: response: ");
            Serial.println(statusLine);
        }

        const bool success =
            statusLine.startsWith("HTTP/1.1 200") ||
            statusLine.startsWith("HTTP/1.1 201") ||
            statusLine.startsWith("HTTP/1.0 200") ||
            statusLine.startsWith("HTTP/1.0 201");

        _client.stop();
        return success;
    }
};
