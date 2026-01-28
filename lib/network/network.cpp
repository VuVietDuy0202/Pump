#include <Arduino.h>
#include "secrets.h"
#include "network.h"

// MQTT Topics
#define TOPIC_WATER "pump/water"
#define TOPIC_CHEMICAL "pump/chemical"
#define TOPIC_MIX "pump/mix"
#define TOPIC_STATUS "pump/status"

WiFiClientSecure wifiClient;
PubSubClient mqttClient(wifiClient);
unsigned long lastReconnectAttempt = 0;

void networkMqttCallback(char *topic, byte *payload, unsigned int length)
{
    // Callback cho MQTT - bạn sẽ code xử lý lệnh ở đây
}

void setupWiFi()
{
    Serial.printf("WiFi connecting to %s ", WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    int timeout = 20;
    while (WiFi.status() != WL_CONNECTED && timeout > 0)
    {
        delay(500);
        Serial.print(".");
        timeout--;
    }
    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("OK!");
        Serial.printf("IP: %s\n", WiFi.localIP().toString().c_str());
    }
    else
    {
        Serial.println("FAILED!");
    }
}

void networkInit()
{
    setupWiFi();

#ifdef ROOT_CA_CERT
    wifiClient.setCACert(ROOT_CA_CERT);
    Serial.println("[TLS] Using certificate");
#else
    wifiClient.setInsecure();
    Serial.println("[TLS] Insecure mode");
#endif

    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    mqttClient.setKeepAlive(60);
    mqttClient.setCallback(networkMqttCallback);

    Serial.println("[NETWORK] Init OK");
}

void networkReconnect()
{
    if (!mqttClient.connected() && WiFi.status() == WL_CONNECTED)
    {
        if (millis() - lastReconnectAttempt > 5000)
        {
            lastReconnectAttempt = millis();
            Serial.print("[MQTT] Connecting...");

            if (mqttClient.connect(MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD,
                                   TOPIC_STATUS, 1, true, "OFFLINE"))
            {
                Serial.println(" OK");
                mqttClient.publish(TOPIC_STATUS, "ONLINE", true);
            }
            else
            {
                Serial.printf(" FAILED (rc=%d)\n", mqttClient.state());
            }
        }
    }
}

void networkMaintain()
{
    networkReconnect();
    if (mqttClient.connected())
    {
        mqttClient.loop();
    }
}

void networkPublish(float waterPercent, float chemPercent, float mixPercent)
{
    if (!mqttClient.connected())
        return;

    mqttClient.publish(TOPIC_WATER, String(waterPercent, 1).c_str());
    mqttClient.publish(TOPIC_CHEMICAL, String(chemPercent, 1).c_str());
    mqttClient.publish(TOPIC_MIX, String(mixPercent, 1).c_str());

    Serial.println("[MQTT] Published");
}

bool networkIsConnected()
{
    return mqttClient.connected();
}