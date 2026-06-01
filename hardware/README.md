# Hardware – Documentação

## Plataforma de Prototipagem: ESP32

| Especificação | Valor |
|--------------|-------|
| Processador | Dual-core Xtensa LX6 32-bit, até 240 MHz |
| Memória RAM | 520 KB SRAM |
| Flash | 4 MB (típico) |
| Conectividade | Wi-Fi 802.11 b/g/n + Bluetooth 4.2 |
| GPIOs | 34 pinos programáveis |
| ADC | 12-bit, até 18 canais |
| Interfaces | SPI, I2C, UART, PWM, DAC |
| Tensão de operação | 3.3 V |
| Alimentação | 5 V via USB ou pino VIN |

---

## Sensores

### DHT22 – Temperatura e Umidade

| Especificação | Valor |
|--------------|-------|
| Faixa de temperatura | -40 a +80 °C (±0,5 °C) |
| Faixa de umidade | 0 a 100% RH (±2-5%) |
| Interface | Digital (1-wire) |
| Tensão de operação | 3.3 – 5.5 V |
| Tempo de amostragem | 2 segundos (mínimo) |

**Conexão ao ESP32:**

| Pino DHT22 | Pino ESP32 |
|-----------|-----------|
| VCC | 3.3 V |
| DATA | GPIO 4 |
| GND | GND |

> Resistor de pull-up de **10 kΩ** entre DATA e VCC obrigatório.

---

### MQ-135 – Gases Poluentes / CO₂

| Especificação | Valor |
|--------------|-------|
| Gases detectados | CO₂, NH₃, NOx, álcool, benzeno |
| Faixa de detecção | 10 – 1000 ppm |
| Interface | Analógica (saída de tensão) |
| Tensão de operação | 5 V |
| Tempo de aquecimento | 24 horas (primeira calibração) |

**Conexão ao ESP32:**

| Pino MQ-135 | Pino ESP32 |
|------------|-----------|
| VCC | 5 V (VIN/VBUS) |
| AOUT | GPIO 34 (ADC) |
| GND | GND |

> GPIO 34 é entrada analógica somente leitura no ESP32.  
> O sensor requer **24 horas de aquecimento** para leituras estáveis.

---

### PMS5003 – Partículas em Suspensão

| Especificação | Valor |
|--------------|-------|
| Partículas medidas | PM1.0, PM2.5, PM10 |
| Faixa de medição | 0 – 500 µg/m³ |
| Interface | UART (9600 baud) |
| Tensão de operação | 5 V |
| Método de medição | Espalhamento de luz a laser |
| Tempo de resposta | < 1 segundo |

**Conexão ao ESP32:**

| Pino PMS5003 | Pino ESP32 |
|-------------|-----------|
| VCC | 5 V |
| GND | GND |
| TX | GPIO 16 (RX do ESP32) |
| RX | GPIO 17 (TX do ESP32) |
| SET | GPIO 18 (controle de modo sleep) |

---

## Atuador: Cooler + Módulo Relay

| Especificação | Valor |
|--------------|-------|
| Modelo de referência | Power Relay FeatherWing (Adafruit) |
| Capacidade | 10 A / 120 VAC ou 5 A / 240 VAC |
| Tensão de controle | 3.3 – 5 V (compatível ESP32) |
| Isolação elétrica | Sim (opto-isolador) |

**Conexão ao ESP32:**

| Pino Relay | Pino ESP32 |
|-----------|-----------|
| VCC | 3.3 V ou 5 V |
| IN (controle) | GPIO 26 |
| GND | GND |

> Sinal **HIGH** no GPIO 26 = relay fechado = cooler **LIGADO**  
> Sinal **LOW** no GPIO 26 = relay aberto = cooler **DESLIGADO**

---

## Mapa de GPIOs do Projeto

| GPIO | Função | Sensor/Atuador |
|------|--------|----------------|
| 4 | Digital I/O | DHT22 (DATA) |
| 34 | ADC entrada | MQ-135 (AOUT) |
| 16 | UART2 RX | PMS5003 (TX) |
| 17 | UART2 TX | PMS5003 (RX) |
| 18 | Digital OUT | PMS5003 (SET/Sleep) |
| 26 | Digital OUT | Relay (controle cooler) |

---

## Diagrama de Montagem

O diagrama de montagem foi elaborado no software **Fritzing** e está disponível no artigo do projeto (Figura 7).

Resumo das conexões principais:
- Todos os GNDs conectados em barramento comum
- Alimentação 3.3 V do ESP32 para DHT22 e relay
- Alimentação 5 V (USB/VIN) para MQ-135 e PMS5003
- Comunicação serial dedicada (UART2) para PMS5003
