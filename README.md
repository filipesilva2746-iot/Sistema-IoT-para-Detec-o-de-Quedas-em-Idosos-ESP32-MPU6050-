# Sistema IoT para Detecção de Quedas em Idosos (ESP32 + MPU6050)

Protótipo de detecção de quedas desenvolvido no simulador Wokwi utilizando ESP32, sensor MPU6050 e comunicação MQTT.

## Descrição do Funcionamento

O sistema monitora continuamente a aceleração do usuário por meio do sensor MPU6050. Quando detecta um impacto (SMV ≥ 2,0 g), verifica se a pessoa ficou em posição horizontal (ângulo < 40°) e imóvel por 1,5 segundo. Confirmada a queda, aciona um buzzer por 3 segundos e publica uma mensagem JSON no broker MQTT.

## Como Reproduzir

1. Acesse o projeto no Wokwi: https://wokwi.com/projects/479296552882735105
2. Ou copie o código do arquivo `fall_detection.ino` para a Arduino IDE / Wokwi.
3. Bibliotecas necessárias:
   - WiFi (nativa)
   - PubSubClient
   - Adafruit MPU6050
   - Adafruit Unified Sensor
   - Wire
4. O código já está configurado para a rede `Wokwi-GUEST` e broker `broker.hivemq.com`.

## Hardware Utilizado (Simulação Wokwi)

- Placa: ESP32 DevKit V1
- Sensor: MPU6050 (GY-521) via I²C
  - SDA → GPIO 21
  - SCL → GPIO 22
  - VCC → 3.3 V
  - GND → GND
- Atuador: Buzzer ativo
  - Sinal → GPIO 15
  - GND → GND

Não foi realizada montagem física. Todo o desenvolvimento e testes ocorreram no simulador Wokwi.

## Comunicação

- Protocolo: MQTT
- Broker: broker.hivemq.com (porta 1883)
- Tópico: `fall/detection/mackenzie`
- Formato da mensagem:
```json
{
  "event": "FALL",
  "smv": 2.45,
  "angle": 12.3,
  "device": "ESP32-MPU6050"
}
