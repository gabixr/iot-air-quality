# Software – Documentação do Código

## Ambiente de Desenvolvimento

| Item | Versão |
|------|--------|
| Arduino IDE | 2.x |
| Linguagem | C/C++ |
| Plataforma | ESP32 (Espressif Systems) |
| Board package | `esp32` by Espressif (via Boards Manager) |

## Bibliotecas Necessárias

Instale via **Sketch → Include Library → Manage Libraries**:

| Biblioteca | Autor | Função |
|-----------|-------|--------|
| `DHT sensor library` | Adafruit | Leitura do DHT22 |
| `Adafruit Unified Sensor` | Adafruit | Dependência do DHT |
| `PubSubClient` | Nick O'Leary | Cliente MQTT |
| `ArduinoJson` | Benoit Blanchon | Serialização JSON (opcional) |

O suporte a **Wi-Fi** (`WiFi.h`) e **UART** (`HardwareSerial.h`) já vem incluso no pacote ESP32.

---

## Estrutura do Firmware (`main.ino`)

### Configuração Inicial (`setup`)
1. Inicializa Serial (115200 baud) para debug
2. Configura GPIOs de relay e PMS5003
3. Inicializa DHT22 e UART2 (PMS5003)
4. Conecta ao Wi-Fi
5. Configura e conecta ao broker MQTT

### Loop Principal (`loop`)
- Verifica conexão MQTT e reconecta se necessário
- Aguarda 30 segundos de estabilização do PMS5003
- A cada 10 segundos: lê sensores, avalia limites, aciona relay, publica via MQTT

---

## Funções

### `readAndPublish()`
Orquestra a leitura de todos os sensores e publica os dados nos tópicos MQTT.

### `readPMS5003(PmsData& data)`
Lê e decodifica o pacote de 32 bytes do PMS5003 via UART2.  
Retorna `true` se o pacote foi recebido e o checksum é válido.

**Formato do pacote PMS5003:**

| Bytes | Conteúdo |
|-------|----------|
| 0–1 | Cabeçalho `0x42 0x4D` |
| 4–5 | PM1.0 (padrão fábrica) |
| 6–7 | PM2.5 (padrão fábrica) |
| 8–9 | PM10 (padrão fábrica) |
| 10–11 | PM1.0 (ambiente) |
| 12–13 | PM2.5 (ambiente) |
| 14–15 | PM10 (ambiente) |
| 30–31 | Checksum |

### `convertToPpm(int adcValue)`
Converte o valor ADC do MQ-135 em concentração de gás (ppm).  
Usa curva de calibração baseada em Holstius et al. (2014).

> **Nota:** Para maior precisão, calibre o valor `R0` (resistência em ar limpo) medindo `rs` após 24h de aquecimento em ambiente com CO₂ conhecido (~400 ppm externo).

### `controlRelay(bool activate)`
Liga (`HIGH`) ou desliga (`LOW`) o relay no GPIO 26.

### `connectWiFi()`
Conecta ao Wi-Fi configurado e aguarda conexão em loop com polling de 500ms.

### `connectMQTT()`
Conecta ao broker MQTT. Em caso de falha, retenta automaticamente a cada 5 segundos — implementando a reconexão automática descrita na seção 3.4 do artigo.

---

## Constantes Configuráveis

| Constante | Padrão | Descrição |
|-----------|--------|-----------|
| `CO2_LIMIT_PPM` | 1000 | Limite de CO₂ para acionar relay (ppm) |
| `PM25_LIMIT` | 35.0 | Limite de PM2.5 para acionar relay (µg/m³) |
| `READ_INTERVAL_MS` | 10000 | Intervalo entre leituras (ms) |

---

## Saída Serial (debug)

Com o Serial Monitor aberto a **115200 baud**, o firmware exibe:

```
Conectando ao Wi-Fi: SeuWifi.........
Wi-Fi conectado. IP: 192.168.1.42
Conectando ao broker MQTT... conectado.
Sistema iniciado. Aguardando estabilização do PMS5003 (30s)...
PMS5003 pronto.
Temperatura: 23.4 °C
Umidade: 58.0 %
CO2: 712 ppm
PM2.5: 14.2 µg/m³
PM10: 22.1 µg/m³
Relay: OFF
```

---

## Fluxo de Controle Automático

```
Ler sensores
     │
     ├─ CO₂ > 1000 ppm?  ─┐
     └─ PM2.5 > 35 µg/m³? ─┤
                            ▼
                       Relay → ON (cooler liga)
                            │
                    Condições normalizadas?
                            │ sim
                            ▼
                       Relay → OFF (cooler desliga)
```