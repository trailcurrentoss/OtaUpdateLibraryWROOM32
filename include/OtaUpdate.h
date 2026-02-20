#ifndef OTA_UPDATE_WROOM32_HEADER_H
#define OTA_UPDATE_WROOM32_HEADER_H

#pragma once
#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>

/**
 * @class OtaUpdate
 * @brief Over-The-Air (OTA) firmware update handler for ESP32-WROOM-32
 *
 * This library provides OTA update capability via WiFi using ArduinoOTA.
 * It connects to WiFi, enables OTA mode for a configurable duration, then
 * disconnects to allow other systems (like CAN) to resume.
 *
 * Serial-only status feedback (no RGB LED required).
 *
 * Usage:
 *   OtaUpdate otaUpdate(180000, "SSID", "password");  // 3-minute timeout
 *   // Later, when OTA is triggered:
 *   otaUpdate.waitForOta();  // Blocks until upload completes or timeout
 */
class OtaUpdate {
public:
  /**
   * Constructor - Initialize OTA update handler
   * @param waitForUploadTimeMs Duration in milliseconds to wait for OTA upload
   *                             (default: 30000 = 30 seconds)
   * @param ssid WiFi network name (SSID)
   * @param password WiFi network password
   */
  explicit OtaUpdate(unsigned long waitForUploadTimeMs = 30000,
                     const char* ssid = "",
                     const char* password = "");

  /**
   * Enter OTA update mode
   * This method blocks until:
   *  - A firmware upload is completed and device reboots, OR
   *  - waitForUploadTimeMs has elapsed without receiving an upload
   *
   * During OTA mode:
   *  1. Connects to configured WiFi network
   *  2. Enables ArduinoOTA to listen for firmware uploads
   *  3. Waits for upload or timeout
   *  4. Disconnects WiFi and returns
   */
  void waitForOta();

  /**
   * Get the WiFi hostname of this device
   * Format: "esp32-XXXXXX" where X is the MAC address in hex
   * @return String containing the device hostname
   */
  String getHostName();

private:
  unsigned long _waitForUploadTime;
  const char* _ssid;
  const char* _password;

  // Private helper methods
  void _connectToWiFi();
  void _initializeOTA();
  void _printStatus(const String& message);
};

#endif  // OTA_UPDATE_WROOM32_HEADER_H
