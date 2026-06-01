/*
 * Sistema de Monitoramento da Qualidade do Ar Interno - IoT
 * Autora: Gabriela Refosco
 * Universidade Presbiteriana Mackenzie - FCI
 *
 * Hardware: ESP32
 * Sensores: DHT22 (GPIO4), MQ-135 (GPIO34), PMS5003 (UART2: RX=16, TX=17)
 * Atuador:  Relay/cooler (GPIO26)
 * Protocolo: MQTT via Wi-Fi (TCP/IP)
 * Broker:   test.mosquitto.org:1883
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <HardwareSerial.h>

// ─── Configuração Wi-Fi ───────────────────────────────────────────────────────
const char* ssid     = "SEU_WIFI";
const char* password = "SUA_SENHA";

// ─── Configuração MQTT ────────────────────────────────────────────────────────
const char* mqtt_broker   = "test.mosquitto.org";
const int   mqtt_port     = 1883;
const char* mqtt_client   = "ESP32_AirQuality";

// Tópicos de publicação
const char* TOPIC_TEMP    = "casa/qualidade_ar/temperatura";
const char* TOPIC_HUM     = "casa/qualidade_ar/umidade";
const char* TOPIC_CO2     = "casa/qualidade_ar/co2";
const char* TOPIC_PM25    = "casa/qualidade_ar/pm25";
const char* TOPIC_PM10    = "casa/qualidade_ar/pm10";
const char* TOPIC_RELAY   = "casa/qualidade_ar/relay";

// ─── Pinos ────────────────────────────────────────────────────────────────────
#define DHT_PIN       4
#define DHT_TYPE      DHT22
#define MQ135_PIN     34
#define RELAY_PIN     26
#define PMS_SET_PIN   18

// ─── Limites de segurança ─────────────────────────────────────────────────────
#define CO2_LIMIT_PPM   1000
#define PM25_LIMIT      35.0f

// ─── Intervalo de leitura ─────────────────────────────────────────────────────
#define READ_INTERVAL_MS  10000

// ─── Inicialização de objetos ─────────────────────────────────────────────────
DHT dht(DHT_PIN, DHT_TYPE);
HardwareSerial pmsSerial(2);  // UART2: RX=16, TX=17
WiFiClient   wifiClient;
PubSubClient mqttClient(wifiClient);

// ─── Estrutura de dados PMS5003 ───────────────────────────────────────────────
struct PmsData {
  uint16_t pm10_std;
  uint16_t pm25_std;
  uint16_t pm100_std;
  uint16_t pm10_env;
  uint16_t pm25_env;
  uint16_t pm100_env;
};

// ─── Variáveis globais ────────────────────────────────────────────────────────
unsigned long lastReadMs      = 0;
bool          pmsReady        = false;
unsigned long pmsStartMs      = 0;

// ─────────────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN,   OUTPUT);
  pinMode(PMS_SET_PIN, OUTPUT);
  digitalWrite(RELAY_PIN,   LOW);
  digitalWrite(PMS_SET_PIN, HIGH);  // PMS5003 em modo ativo

  dht.begin();
  pmsSerial.begin(9600, SERIAL_8N1, 16, 17);
  pmsStartMs = millis();

  connectWiFi();

  mqttClient.setServer(mqtt_broker, mqtt_port);
  mqttClient.setKeepAlive(60);
  connectMQTT();

  Serial.println("Sistema iniciado. Aguardando estabilização do PMS5003 (30s)...");
}

// ─────────────────────────────────────────────────────────────────────────────
void loop() {
  if (!mqttClient.connected()) {
    connectMQTT();
  }
  mqttClient.loop();

  // Aguarda 30 segundos para estabilização do PMS5003
  if (!pmsReady && (millis() - pmsStartMs >= 30000)) {
    pmsReady = true;
    Serial.println("PMS5003 pronto.");
  }

  if (millis() - lastReadMs >= READ_INTERVAL_MS) {
    lastReadMs = millis();
    readAndPublish();
  }
}

// ─── Leitura de sensores e publicação MQTT ────────────────────────────────────
void readAndPublish() {
  float temperature = dht.readTemperature();
  float humidity    = dht.readHumidity();

  int   co2Raw = analogRead(MQ135_PIN);
  float co2Ppm = convertToPpm(co2Raw);

  PmsData pms = {};
  bool    pmsOk = pmsReady && readPMS5003(pms);

  bool alert = (co2Ppm > CO2_LIMIT_PPM) || (pmsOk && pms.pm25_env > PM25_LIMIT);
  controlRelay(alert);

  char buf[16];

  if (!isnan(temperature)) {
    dtostrf(temperature, 4, 1, buf);
    mqttClient.publish(TOPIC_TEMP, buf);
    Serial.printf("Temperatura: %s °C\n", buf);
  }

  if (!isnan(humidity)) {
    dtostrf(humidity, 4, 1, buf);
    mqttClient.publish(TOPIC_HUM, buf);
    Serial.printf("Umidade: %s %%\n", buf);
  }

  snprintf(buf, sizeof(buf), "%d", (int)co2Ppm);
  mqttClient.publish(TOPIC_CO2, buf);
  Serial.printf("CO2: %s ppm\n", buf);

  if (pmsOk) {
    dtostrf(pms.pm25_env, 4, 1, buf);
    mqttClient.publish(TOPIC_PM25, buf);
    Serial.printf("PM2.5: %s µg/m³\n", buf);

    dtostrf(pms.pm100_env, 4, 1, buf);
    mqttClient.publish(TOPIC_PM10, buf);
    Serial.printf("PM10: %s µg/m³\n", buf);
  }

  mqttClient.publish(TOPIC_RELAY, alert ? "ON" : "OFF");
  Serial.printf("Relay: %s\n", alert ? "ON" : "OFF");
}

// ─── Leitura do PMS5003 via UART ─────────────────────────────────────────────
bool readPMS5003(PmsData& data) {
  uint8_t buf[32];
  uint32_t timeout = millis() + 1500;

  // Aguarda cabeçalho 0x42 0x4D
  while (millis() < timeout) {
    if (pmsSerial.available() >= 32) {
      if (pmsSerial.read() == 0x42 && pmsSerial.peek() == 0x4D) {
        pmsSerial.read();  // consome 0x4D
        pmsSerial.readBytes(buf + 2, 30);
        buf[0] = 0x42; buf[1] = 0x4D;

        // Verifica checksum
        uint16_t checksum = 0;
        for (int i = 0; i < 30; i++) checksum += buf[i];
        uint16_t received = (buf[30] << 8) | buf[31];
        if (checksum != received) return false;

        data.pm10_std  = (buf[4]  << 8) | buf[5];
        data.pm25_std  = (buf[6]  << 8) | buf[7];
        data.pm100_std = (buf[8]  << 8) | buf[9];
        data.pm10_env  = (buf[10] << 8) | buf[11];
        data.pm25_env  = (buf[12] << 8) | buf[13];
        data.pm100_env = (buf[14] << 8) | buf[15];
        return true;
      }
      pmsSerial.read();
    }
  }
  return false;
}

// ─── Conversão MQ-135 ADC → ppm ──────────────────────────────────────────────
float convertToPpm(int adcValue) {
  // Conversão linear simplificada baseada em Holstius et al. (2014)
  // Calibrar com sensor de referência para maior precisão
  float voltage = adcValue * (3.3f / 4095.0f);
  float rs      = (3.3f - voltage) / voltage * 10.0f;  // resistência em kΩ (R_load=10kΩ)
  float ratio   = rs / 76.63f;                          // Rs/R0 (R0 calibrado em ar limpo)
  float ppm     = 116.6020682f * pow(ratio, -2.769034857f);
  return constrain(ppm, 0, 5000);
}

// ─── Controle do relay ────────────────────────────────────────────────────────
void controlRelay(bool activate) {
  digitalWrite(RELAY_PIN, activate ? HIGH : LOW);
}

// ─── Conexão Wi-Fi ────────────────────────────────────────────────────────────
void connectWiFi() {
  Serial.printf("Conectando ao Wi-Fi: %s", ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\nWi-Fi conectado. IP: %s\n", WiFi.localIP().toString().c_str());
}

// ─── Conexão MQTT com reconexão automática ────────────────────────────────────
void connectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Conectando ao broker MQTT...");
    if (mqttClient.connect(mqtt_client)) {
      Serial.println(" conectado.");
    } else {
      Serial.printf(" falhou (estado=%d). Tentando em 5s.\n", mqttClient.state());
      delay(5000);
    }
  }
}
