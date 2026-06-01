# Sistema de Monitoramento da Qualidade do Ar Interno Baseado em IoT

**Autora:** Gabriela Refosco  
**Orientador:** Prof. Andre Luis de Oliveira  
**Instituição:** Faculdade de Computação e Informática – Universidade Presbiteriana Mackenzie (UPM), São Paulo, SP, Brasil

---

## Descrição

Sistema IoT de baixo custo para monitoramento contínuo da qualidade do ar em ambientes internos, medindo temperatura, umidade, CO₂ e partículas em suspensão (PM2.5 e PM10). Os dados são publicados via protocolo MQTT e visualizados em dashboards online em tempo real. Um atuador (cooler via relay) é acionado automaticamente quando os limites de segurança são ultrapassados.

## Funcionalidades

- Leitura de temperatura e umidade (DHT22)
- Leitura de gases poluentes / CO₂ (MQ-135)
- Leitura de partículas PM1.0, PM2.5 e PM10 (PMS5003)
- Controle automático de cooler via relay
- Publicação de dados via MQTT (TCP/IP)
- Visualização em tempo real (ThingSpeak / Node-RED)
- Reconexão automática em caso de queda de Wi-Fi ou broker

## Estrutura do Repositório

```
iot-air-quality/
├── README.md                  ← Este arquivo
├── hardware/
│   └── README.md              ← Hardware, conexões e GPIOs
├── software/
│   ├── main.ino               ← Firmware completo para ESP32
│   └── README.md              ← Documentação do código
└── communication/
    └── README.md              ← Protocolos MQTT e TCP/IP
```

## Como Reproduzir

### Pré-requisitos

- Placa ESP32 (qualquer variante com Wi-Fi)
- Sensores: DHT22, MQ-135, PMS5003
- Módulo relay (compatível com ESP32 3.3V)
- Cooler ou ventoinha
- Arduino IDE 2.x instalada
- Acesso a uma rede Wi-Fi

### Passo a Passo

1. **Monte o hardware** conforme o diagrama em [`hardware/README.md`](hardware/README.md)

2. **Instale as bibliotecas** no Arduino IDE (Sketch → Include Library → Manage Libraries):
   - `DHT sensor library` (Adafruit)
   - `Adafruit Unified Sensor`
   - `PubSubClient` (Nick O'Leary)
   - `ArduinoJson` (Benoit Blanchon)

3. **Configure o firmware** em [`software/main.ino`](software/main.ino):
   ```cpp
   const char* ssid     = "SEU_WIFI";
   const char* password = "SUA_SENHA";
   ```

4. **Faça upload** para o ESP32 via Arduino IDE (Ferramentas → Placa → ESP32 Dev Module)

5. **Monitore os dados** no Serial Monitor (115200 baud) ou acesse o broker MQTT:
   - Broker: `test.mosquitto.org`, porta `1883`
   - Tópicos: veja [`communication/README.md`](communication/README.md)

6. **Visualize o dashboard** no [ThingSpeak](https://thingspeak.com) ou Node-RED

## Limites de Segurança

| Parâmetro | Limite de Alerta | Referência |
|-----------|-----------------|------------|
| CO₂ | > 1000 ppm | WHO, 2010 |
| PM2.5 | > 35 µg/m³ | EPA, 2014 |
| PM10 | > 50 µg/m³ | EPA, 2014 |

## Licença

MIT License — uso livre para fins educacionais e de pesquisa.