#include "provisioning.hpp"
#include <NimBLEDevice.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#define SERVICE_UUID           "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHAR_UUID_SSID         "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define CHAR_UUID_PASS         "beb5483f-36e1-4688-b7f5-ea07361b26a8"
#define CHAR_UUID_TOKEN        "beb54840-36e1-4688-b7f5-ea07361b26a8"

Preferences ProvisioningManager::preferences;
String ProvisioningManager::tempSSID = "";
String ProvisioningManager::tempPassword = "";
String ProvisioningManager::tempToken = "";
bool ProvisioningManager::dataReceivedReady = false;

bool ProvisioningManager::provisionedState = false;
bool ProvisioningManager::stateChecked = false;

volatile bool ProvisioningManager::wifiConnected = false;
bool ProvisioningManager::awaitingWifiForRegistration = false;
uint32_t ProvisioningManager::wifiConnectAttemptStart = 0;

NimBLEServer* pServer = nullptr;

class MyCallbacks : public NimBLECharacteristicCallbacks {
public:
    void onWrite(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& connInfo) override {
        std::string rawVal = pCharacteristic->getValue();
        String value = String(rawVal.c_str());

        if (value.length() > 0) {
            String uuid = String(pCharacteristic->getUUID().toString().c_str());

            if (uuid == CHAR_UUID_SSID) ProvisioningManager::tempSSID = value;
            if (uuid == CHAR_UUID_PASS) ProvisioningManager::tempPassword = value;
            if (uuid == CHAR_UUID_TOKEN) ProvisioningManager::tempToken = value;

            Serial.println("BLE Received Data for UUID: " + uuid);

            if (ProvisioningManager::tempSSID != "" &&
                ProvisioningManager::tempPassword != "" &&
                ProvisioningManager::tempToken != "") {
                ProvisioningManager::setReceivedData(ProvisioningManager::tempSSID, ProvisioningManager::tempPassword, ProvisioningManager::tempToken);
            }
        }
    }
};

static MyCallbacks charCallbacks;

void ProvisioningManager::setReceivedData(String ssid, String pass, String token) {
    dataReceivedReady = true;
    Serial.println("All provisioning data received via BLE!");
}

bool ProvisioningManager::isProvisioned() {
    if (stateChecked) return provisionedState;

    preferences.begin("kyndora", false);
    String jwt = preferences.getString("device_jwt", "");
    preferences.end();

    provisionedState = (jwt != "");
    stateChecked = true;

    return provisionedState;
}

String ProvisioningManager::getSavedSSID() {
    preferences.begin("kyndora", true);
    String val = preferences.getString("wifi_ssid", "");
    preferences.end();
    return val;
}

String ProvisioningManager::getSavedPassword() {
    preferences.begin("kyndora", true);
    String val = preferences.getString("wifi_pass", "");
    preferences.end();
    return val;
}

String ProvisioningManager::getSavedJWT() {
    preferences.begin("kyndora", true);
    String val = preferences.getString("device_jwt", "");
    preferences.end();
    return val;
}

void ProvisioningManager::reset() {
    preferences.begin("kyndora", false);
    preferences.clear();
    preferences.end();
    Serial.println("NVS cleared. Rebooting...");
    delay(1000);
    ESP.restart();
}

void ProvisioningManager::onWiFiEvent(WiFiEvent_t event) {
    switch (event) {
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            Serial.println("WiFi event: got IP.");
            wifiConnected = true;
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            if (wifiConnected) {
                Serial.println("WiFi event: disconnected.");
            }
            wifiConnected = false;
            break;
        default:
            break;
    }
}

void ProvisioningManager::begin() {
    WiFi.onEvent(onWiFiEvent);

    if (!isProvisioned()) {
        Serial.println("Device not provisioned. Starting BLE Setup Mode...");
        startBLEServer();
    } else {
        Serial.println("Device already provisioned. Connecting to WiFi (async)...");
        connectToWiFi();
    }
}

void ProvisioningManager::startBLEServer() {
    NimBLEDevice::init("Kyndora-Setup");
    pServer = NimBLEDevice::createServer();

    NimBLEService* pService = pServer->createService(SERVICE_UUID);

    NimBLECharacteristic* pCharSSID = pService->createCharacteristic(CHAR_UUID_SSID, NIMBLE_PROPERTY::WRITE);
    pCharSSID->setCallbacks(&charCallbacks);

    NimBLECharacteristic* pCharPass = pService->createCharacteristic(CHAR_UUID_PASS, NIMBLE_PROPERTY::WRITE);
    pCharPass->setCallbacks(&charCallbacks);

    NimBLECharacteristic* pCharToken = pService->createCharacteristic(CHAR_UUID_TOKEN, NIMBLE_PROPERTY::WRITE);
    pCharToken->setCallbacks(&charCallbacks);

    pService->start();

    NimBLEAdvertising* pAdvertising = NimBLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->setName("Kyndora-Setup");
    pAdvertising->enableScanResponse(true);

    pAdvertising->start();

    Serial.println("NimBLE Server started. Waiting for Flutter App...");
}

void ProvisioningManager::stopBLEServer() {
    NimBLEDevice::deinit(true);
    pServer = nullptr;
    Serial.println("BLE stopped.");
}

void ProvisioningManager::handle() {
    if (dataReceivedReady) {
        dataReceivedReady = false;

        stopBLEServer();
        delay(200);

        wifiConnected = false;
        WiFi.begin(tempSSID.c_str(), tempPassword.c_str());
        Serial.println("Connecting to new Wi-Fi (async)...");

        awaitingWifiForRegistration = true;
        wifiConnectAttemptStart = millis();
        return;
    }

    if (awaitingWifiForRegistration) {
        if (wifiConnected) {
            awaitingWifiForRegistration = false;
            Serial.println("Wi-Fi connected, exchanging ticket...");
            exchangeTicketForCredentials();
        } else if (millis() - wifiConnectAttemptStart > WIFI_CONNECT_TIMEOUT_MS) {
            awaitingWifiForRegistration = false;
            Serial.println("Wi-Fi connect timed out during provisioning. Restarting BLE setup...");
            WiFi.disconnect(true);
            startBLEServer();
        }
    }
}

void ProvisioningManager::connectToWiFi() {
    String ssid = getSavedSSID();
    String pass = getSavedPassword();

    wifiConnected = false;
    WiFi.begin(ssid.c_str(), pass.c_str());
    Serial.println("Connecting to saved Wi-Fi (async)...");
}

void ProvisioningManager::exchangeTicketForCredentials() {
    HTTPClient http;
    String apiUrl = "https://api.bogatzhome.com/api/device/register";

    if (http.begin(apiUrl)) {
        http.addHeader("Content-Type", "application/json");

        String mac = WiFi.macAddress();
        String requestBody = "{\"mac_address\":\"" + mac + "\",\"ticket_token\":\"" + tempToken + "\"}";

        int httpCode = http.POST(requestBody);

        if (httpCode == 200) {
            String payload = http.getString();

            JsonDocument doc;
            deserializeJson(doc, payload);

            const char* deviceJwt = doc["device_jwt"];
            const char* mqttUser = doc["mqtt_username"];
            const char* mqttPass = doc["mqtt_password"];

            preferences.begin("kyndora", false);
            preferences.putString("wifi_ssid", tempSSID);
            preferences.putString("wifi_pass", tempPassword);
            preferences.putString("device_jwt", deviceJwt);
            preferences.putString("mqtt_user", mqttUser);
            preferences.putString("mqtt_pass", mqttPass);
            preferences.end();

            Serial.println("Provisioning successful! Restarting to apply settings...");
            delay(1000);
            ESP.restart();
        } else {
            Serial.printf("Provisioning failed. HTTP Code: %d\n", httpCode);
            Serial.println(http.getString());
            WiFi.disconnect(true);
            startBLEServer();
        }
        http.end();
    }
}