#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// ===================== CONFIGURAÇÕES =====================
const char* ssid = "Wokwi-GUEST";
const char* password = "";

const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* topic_fall = "fall/detection/mackenzie";

const int BUZZER_PIN = 15;

// Limiares de detecção
const float IMPACT_THRESHOLD = 2.0;          // g
const float TOLERANCE = 0.05;
const float REST_THRESHOLD = 2.5;   // g (aceita ficar em 2g)
const float ANGLE_THRESHOLD = 40.0;          // graus (deitado = 0° a 40°)
const unsigned long IMMOBILITY_TIME = 1500; // ms parado e deitado, contínuo
const unsigned long IMPACT_WINDOW = 10000;  // ms para ficar parado e deitado
const unsigned long COOLDOWN_TIME = 5000;   // ms

// ===================== OBJETOS =====================
Adafruit_MPU6050 mpu;
WiFiClient espClient;
PubSubClient client(espClient);

enum State { IDLE, IMPACT, COOLDOWN };
State state = IDLE;
unsigned long stateStart = 0;
unsigned long lyingStart = 0;
unsigned long lastMqttAttempt = 0;

// ===================== FUNÇÕES AUXILIARES =====================
void setup_wifi() {
  Serial.print("Conectando ao WiFi ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado!");
}

void reconnect() {
  if (client.connected()) return;
  if (millis() - lastMqttAttempt < 5000) return;
  lastMqttAttempt = millis();

  Serial.print("Conectando ao MQTT...");
  String clientId = "ESP32Fall-" + String(random(0xffff), HEX);
  if (client.connect(clientId.c_str())) {
    Serial.println("conectado!");
  } else {
    Serial.print("falhou, rc=");
    Serial.println(client.state());
  }
}

void publishFall(float smv, float angle) {
  String payload = "{";
  payload += "\"event\":\"FALL\",";
  payload += "\"smv\":" + String(smv, 2) + ",";
  payload += "\"angle\":" + String(angle, 1) + ",";
  payload += "\"device\":\"ESP32-MPU6050\"";
  payload += "}";

  if (client.connected()) {
    client.publish(topic_fall, payload.c_str());
    Serial.println("MQTT publicado: " + payload);
  } else {
    Serial.println("MQTT offline, queda não enviada: " + payload);
  }
}

// ===================== SETUP =====================
void setup() {
  Serial.begin(115200);

  if (!mpu.begin()) {
    Serial.println("MPU6050 não encontrado!");
    while (1) delay(10);
  }
  Serial.println("MPU6050 OK");

  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);

  tone(BUZZER_PIN, 2000, 300);  // teste do buzzer
  delay(400);
}

// ===================== LOOP =====================
void loop() {
  reconnect();
  client.loop();

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float ax = a.acceleration.x / 9.81;
  float ay = a.acceleration.y / 9.81;
  float az = a.acceleration.z / 9.81;
  float smv = sqrt(ax*ax + ay*ay + az*az);
  if (smv < 0.01) smv = 0.01;

  // Ângulo em relação à horizontal: em pé = 90°, deitado = 0°
  float angle = fabs(asin(constrain(az / smv, -1.0, 1.0)) * 180.0 / PI);

  Serial.printf("SMV: %.2fg | Ângulo: %.1f°\n", smv, angle);

  switch (state) {

    case IDLE:
      if (smv >= (IMPACT_THRESHOLD - TOLERANCE)) {
        state = IMPACT;
        stateStart = millis();
        lyingStart = 0;
        Serial.printf(">>> Impacto detectado! SMV=%.2fg\n", smv);
      }
      break;

    case IMPACT: {
      bool parado = smv < REST_THRESHOLD;
      bool deitado = angle < ANGLE_THRESHOLD;

      if (parado && deitado) {
        if (lyingStart == 0) lyingStart = millis();

        if (millis() - lyingStart > IMMOBILITY_TIME) {
          Serial.printf("!!! QUEDA CONFIRMADA !!! SMV=%.2fg Ângulo=%.1f°\n", smv, angle);
          tone(BUZZER_PIN, 2000, 3000);   // não bloqueia
          publishFall(smv, angle);
          state = COOLDOWN;
          stateStart = millis();
        }
      } else {
        lyingStart = 0;  // mexeu: reinicia a contagem
      }

      if (state == IMPACT && millis() - stateStart > IMPACT_WINDOW) {
        Serial.println("Impacto descartado: não ficou parado e deitado a tempo");
        state = IDLE;
      }
      break;
    }

    case COOLDOWN:
      if (millis() - stateStart > COOLDOWN_TIME) {
        state = IDLE;
        Serial.println("Monitorando novamente.");
      }
      break;
  }

  delay(100);
}
