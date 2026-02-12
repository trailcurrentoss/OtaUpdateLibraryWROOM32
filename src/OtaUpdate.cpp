#include <OtaUpdate.h>

OtaUpdate::OtaUpdate(unsigned long waitForUploadTimeMs,
                     const char* ssid,
                     const char* password)
    : _waitForUploadTime(waitForUploadTimeMs),
      _ssid(ssid),
      _password(password) {
  // Constructor - nothing to do here
}

void OtaUpdate::waitForOta() {
  unsigned long startMillis = 0;

  _printStatus("=== OTA Update Mode ===");

  // Connect to WiFi
  _connectToWiFi();

  // Initialize ArduinoOTA
  _initializeOTA();

  // Wait for OTA upload or timeout
  _printStatus("Waiting for firmware upload...");
  _printStatus("OTA update window: " + String(_waitForUploadTime / 1000) + " seconds");

  startMillis = millis();
  while (millis() - startMillis <= _waitForUploadTime) {
    ArduinoOTA.handle();  // Process OTA requests
    yield();              // Yield to WiFi task
    delay(10);            // Prevent watchdog timeout
  }

  _printStatus("OTA update window closed");

  // Disconnect from WiFi
  WiFi.disconnect(true);  // Disconnect and turn off WiFi radio
  WiFi.mode(WIFI_OFF);

  _printStatus("WiFi disconnected");
  _printStatus("Resuming normal operation");
  _printStatus("========================");
}

String OtaUpdate::getHostName() {
  // Get WiFi hostname
  String hostname = WiFi.getHostname();

  // If hostname is empty or doesn't match expected format, generate one
  if (hostname.isEmpty() || !hostname.startsWith("esp32")) {
    uint8_t mac[6];
    WiFi.macAddress(mac);
    // Format: esp32-AABBCC (last 3 bytes of MAC)
    char hostnameBuffer[16];
    snprintf(hostnameBuffer, sizeof(hostnameBuffer), "esp32-%02X%02X%02X",
             mac[3], mac[4], mac[5]);
    hostname = String(hostnameBuffer);
  }

  return hostname;
}

void OtaUpdate::_connectToWiFi() {
  _printStatus("Connecting to WiFi network: " + _ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(_ssid.c_str(), _password.c_str());

  // Wait for connection with timeout
  int connectionAttempts = 0;
  const int maxAttempts = 20;  // 20 * 500ms = 10 seconds

  while (WiFi.status() != WL_CONNECTED && connectionAttempts < maxAttempts) {
    delay(500);
    Serial.print(".");
    connectionAttempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();  // New line after dots
    _printStatus("WiFi connected!");
    _printStatus("IP address: " + WiFi.localIP().toString());
    _printStatus("Hostname: " + getHostName());
  } else {
    Serial.println();  // New line after dots
    _printStatus("ERROR: WiFi connection failed!");
    _printStatus("Retrying...");

    // Retry connection indefinitely (or until OTA timeout)
    while (WiFi.status() != WL_CONNECTED) {
      delay(1000);
      if (WiFi.reconnect() == WL_CONNECTED) {
        _printStatus("WiFi reconnected!");
        _printStatus("IP address: " + WiFi.localIP().toString());
        break;
      }
    }
  }
}

void OtaUpdate::_initializeOTA() {
  String hostname = getHostName();

  // Set hostname for OTA
  ArduinoOTA.setHostname(hostname.c_str());

  // Set up ArduinoOTA callbacks
  ArduinoOTA.onStart([]() {
    String type;
    if (ArduinoOTA.getCommand() == U_FLASH)
      type = "sketch";
    else  // U_SPIFFS
      type = "filesystem";

    Serial.println("OTA Start updating " + type);
  });

  ArduinoOTA.onEnd([]() {
    Serial.println("\nOTA End");
  });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("OTA Progress: %u%%\r", (progress / (total / 100)));
  });

  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("OTA Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR)
      Serial.println("Auth Failed");
    else if (error == OTA_BEGIN_ERROR)
      Serial.println("Begin Failed");
    else if (error == OTA_CONNECT_ERROR)
      Serial.println("Connect Failed");
    else if (error == OTA_RECEIVE_ERROR)
      Serial.println("Receive Failed");
    else if (error == OTA_END_ERROR)
      Serial.println("End Failed");
  });

  // Start ArduinoOTA
  ArduinoOTA.begin();

  _printStatus("ArduinoOTA initialized and listening for uploads");
  _printStatus("Ready to receive firmware on: " + hostname);
}

void OtaUpdate::_printStatus(const String& message) {
  Serial.println("[OTA] " + message);
}
