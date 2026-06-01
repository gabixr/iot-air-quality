# Comunicação – Documentação

## Visão Geral

O sistema utiliza comunicação via **TCP/IP sobre Wi-Fi** com o protocolo de mensagens **MQTT**, garantindo transmissão leve e eficiente dos dados dos sensores para plataformas de visualização online.

---

## TCP/IP – Conectividade Wi-Fi

| Parâmetro | Valor |
|-----------|-------|
| Padrão Wi-Fi | 802.11 b/g/n (2.4 GHz) |
| Protocolo de rede | TCP/IP (IPv4) |
| Configuração de IP | DHCP automático |
| Tempo de conexão | ~2,3 segundos |
| Reconexão automática | Sim (a cada 5 segundos em caso de falha) |

O ESP32 gerencia a pilha TCP/IP internamente via biblioteca `WiFi.h` da Arduino IDE, sem necessidade de módulo externo.

---

## Protocolo MQTT

**MQTT (Message Queuing Telemetry Transport)** é um protocolo de mensagens leve baseado no modelo **publish/subscribe**, projetado para dispositivos com recursos limitados e redes com largura de banda reduzida.

### Configuração do Broker

| Parâmetro | Valor |
|-----------|-------|
| Broker | `test.mosquitto.org` (público) |
| Porta | `1883` (sem TLS) |
| Versão do protocolo | MQTT 3.1.1 |
| QoS utilizado | 0 (at most once) |
| Retain | false |
| Keep-alive | 60 segundos |
| Client ID | `ESP32_AirQuality_<MAC>` |

> Para produção, recomenda-se uso de broker privado (ex.: Mosquitto local, HiveMQ Cloud) com autenticação e TLS na porta 8883.

---

## Tópicos MQTT

O ESP32 publica nos seguintes tópicos a cada **10 segundos**:

| Tópico | Tipo de Dado | Unidade | Exemplo |
|--------|-------------|---------|---------|
| `casa/qualidade_ar/temperatura` | float | °C | `23.4` |
| `casa/qualidade_ar/umidade` | float | % RH | `58.0` |
| `casa/qualidade_ar/co2` | int | ppm | `712` |
| `casa/qualidade_ar/pm25` | float | µg/m³ | `14.2` |
| `casa/qualidade_ar/pm10` | float | µg/m³ | `22.1` |
| `casa/qualidade_ar/relay` | string | — | `ON` / `OFF` |

---

## Modelo Publish/Subscribe

```
[ESP32 Publisher]
       |
       | publica tópicos MQTT via TCP/IP (Wi-Fi)
       v
[Broker MQTT: test.mosquitto.org:1883]
       |
       |---> [MQTT Explorer / Cliente de teste]
       |---> [ThingSpeak]
       |---> [Node-RED Dashboard]
```

---

## Interface UART – PMS5003

Comunicação interna entre ESP32 e sensor PMS5003:

| Parâmetro | Valor |
|-----------|-------|
| Protocolo | UART assíncrono |
| Baud rate | 9600 bps |
| Bits de dados | 8 |
| Paridade | Nenhuma |
| Bits de parada | 1 |
| GPIOs | RX=16, TX=17 |
| Instância | Serial2 (UART2 do ESP32) |

O sensor envia pacotes de 32 bytes a cada 1 segundo com cabeçalho fixo `0x42 0x4D`.

---

## Interface Digital – DHT22

| Parâmetro | Valor |
|-----------|-------|
| Protocolo | 1-Wire (proprietário DHT) |
| GPIO | 4 |
| Formato | 40 bits seriais (16 umidade + 16 temperatura + 8 checksum) |
| Pull-up | 10 kΩ externo |

---

## Interface ADC – MQ-135

| Parâmetro | Valor |
|-----------|-------|
| Tipo | Analógico |
| GPIO | 34 (ADC1_CH6) |
| Resolução | 12 bits (0–4095) |
| Tensão de referência | 3.3 V (interno ESP32) |
| Conversão | Valor ADC → ppm via fórmula de calibração |

---

## Visualização dos Dados

### ThingSpeak
- Plataforma IoT da MathWorks para armazenamento e visualização
- Canal público configurável com gráficos em tempo real
- Integração via MQTT ou HTTP REST API

### Node-RED
- Plataforma de programação visual para IoT
- Flow de integração: MQTT In → JSON Parse → Dashboard UI
- Suporta alertas, gráficos históricos e notificações

### MQTT Explorer
- Cliente desktop para teste e depuração dos tópicos MQTT
- Permite monitorar todas as mensagens publicadas pelo ESP32 em tempo real