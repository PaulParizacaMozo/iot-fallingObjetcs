#include <Arduino_LSM6DS3.h>    // Librería IMU del Carrier
#include <Arduino_MKRIoTCarrier.h>
#include <WiFiNINA.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <PubSubClient.h>

// ---------------- CONFIG WIFI ----------------
const char *WIFI_SSID = "POCOF4GT";
const char *WIFI_PASS = "123456p#";

// ---------------- CONFIG MQTT ----------------
const char *MQTT_BROKER = "35.188.56.3";  // nuevo broker
const int MQTT_PORT = 1883;
const char *MQTT_TOPIC = "dispositivo/telemetria"; // tópico

// ---------------- CONFIG NTP -----------------
const char *ntpServer = "pool.ntp.org";
const long gmtOffset_sec = -5 * 3600; // UTC-5

// ---------------- HARDWARE -------------------
MKRIoTCarrier carrier;

// ---------------- NETWORK / MQTT --------------------
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, ntpServer, gmtOffset_sec, 60000);

// ---------------- FUNCIONES --------------------
void connectWiFi() {
  Serial.print("Conectando a WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.print("\nWiFi conectado, IP: ");
  Serial.println(WiFi.localIP());
}

void connectMQTT() {
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  Serial.print("Conectando a MQTT");
  while (!mqtt.connected()) {
    String clientId = "MKR-" + String(millis());
    if (mqtt.connect(clientId.c_str())) {
      Serial.println("\nMQTT conectado");
    } else {
      Serial.print(".");
      delay(1000);
    }
  }
}

void initTime() {
  timeClient.begin();
  timeClient.update();
}

// ---------------- SETUP ----------------------
void setup() {
  Serial.begin(115200);

  if (!IMU.begin()) {
    Serial.println("IMU no detectado!");
    while (1);
  }
  Serial.println("IMU listo");

  CARRIER_CASE = true;
  carrier.begin();

  // Apagar LEDs al inicio
  for (int i = 0; i < 5; i++) carrier.leds.setPixelColor(i, 0, 0, 0);
  carrier.leds.show();

  connectWiFi();
  initTime();
  connectMQTT();
}

// ---------------- LOOP -----------------------
void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqtt.connected()) connectMQTT();
  mqtt.loop();
  timeClient.update();

  float ax, ay, az;
  float gx, gy, gz;
  int cayo = 0; // 0 = no, 1 = sí

  if (IMU.accelerationAvailable() && IMU.gyroscopeAvailable()) {
    IMU.readAcceleration(ax, ay, az);
    IMU.readGyroscope(gx, gy, gz);

    float aTotal = sqrt(ax*ax + ay*ay + az*az); // m/s^2
    float gTotal = sqrt(gx*gx + gy*gy + gz*gz); // °/s

    // ---- DETECCIÓN DE CAÍDA ----
    // Umbrales ajustados: caída = baja aceleración + giros bruscos
    if (aTotal < 2.0 && gTotal > 200.0) {
      cayo = 1;
      // Encender LEDs en rojo
      for (int i = 0; i < 5; i++) carrier.leds.setPixelColor(i, 255, 0, 0);
      carrier.leds.show();
    } else {
      // Apagar LEDs
      for (int i = 0; i < 5; i++) carrier.leds.setPixelColor(i, 0, 0, 0);
      carrier.leds.show();
    }

    // Timestamp en milisegundos desde NTP si disponible, sino millis()
    unsigned long ts = (timeClient.isTimeSet()) ? (timeClient.getEpochTime() * 1000UL) : millis();

    // Construir JSON
    char payload[180];
    snprintf(payload, sizeof(payload),
             "{\"velocidad\": %.2f, \"aceleracion\": %.2f, \"estado\": %d, \"timestamp\": %lu}",
             gTotal, aTotal, cayo, ts);

    // Publicar en MQTT
    if (mqtt.publish(MQTT_TOPIC, payload)) {
      Serial.print("Publicado: ");
      Serial.println(payload);
    } else {
      Serial.println("Error publicando en MQTT");
    }
  }

  delay(200);
}