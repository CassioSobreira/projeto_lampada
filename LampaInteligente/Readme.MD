# Sistema de Lâmpada Inteligente IoT - SENAI CIMATEC

## 📋 Sobre o Projeto
Este projeto foi desenvolvido como parte da avaliação da disciplina "Práticas Integradas: Camada de Aplicação". O sistema consiste em uma lâmpada inteligente simulada por um LED RGB, controlada localmente por sensores e remotamente via **Arduino IoT Cloud**.

O objetivo é integrar hardware (ESP32), sensores e atuadores com uma aplicação em nuvem, permitindo monitoramento em tempo real e controle via dashboard.

## 🛠️ Hardware e Materiais Utilizados
* **Microcontrolador:** ESP32 DevKit V1
* **Sensores:**
    * DHT11 (Temperatura e Umidade)
    * LDR (Fotorresistor - Luminosidade)
    * Potenciômetro (Controle manual de cor)
* **Atuadores:**
    * LED RGB (Simulando a lâmpada)
    * Buzzer (Alarme sonoro)
* **Interface:** Botão (Push button)

## 🔌 Esquema de Ligação (Pinagem)
| Componente | Pino ESP32 | Tipo |
| :--- | :--- | :--- |
| **LED Vermelho** | GPIO 18 | Saída PWM |
| **LED Verde** | GPIO 19 | Saída PWM |
| **LED Azul** | GPIO 21 | Saída PWM |
| **Buzzer** | GPIO 22 | Saída Digital |
| **Botão** | GPIO 23 | Entrada (Pull-up) |
| **Potenciômetro**| GPIO 34 | Entrada Analógica |
| **LDR** | GPIO 35 | Entrada Analógica |
| **DHT11** | GPIO 15 | Entrada Digital |

## ⚙️ Configuração do Ambiente (Software)

### Pré-requisitos
1.  **Arduino IDE** instalado.
2.  Pacote de placas **ESP32 by Espressif** instalado.
3.  Bibliotecas obrigatórias instaladas:
    * `ArduinoIoTCloud`
    * `Arduino_ConnectionHandler`
    * `DHT sensor library` (Adafruit)
    * `Adafruit Unified Sensor`

### Instalação e Execução
1.  Clone este repositório.
2.  Abra o arquivo `.ino` localizado na pasta `src/` com a Arduino IDE.
3.  Conecte o ESP32 ao computador via USB.
4.  Selecione a placa **DOIT ESP32 DEVKIT V1** e a porta correta.
5.  Faça o upload do código.
6.  **Importante:** Abra o **Monitor Serial (115200 baud)** logo após o upload. O sistema solicitará que você selecione a rede Wi-Fi e digite a senha manualmente.

## ☁️ Arduino IoT Cloud (Dashboard)
O projeto se conecta à nuvem para exibir dados e receber comandos.
* **Variáveis configuradas:**
    * `temperatura` (Float, Read Only): Gráfico de temperatura.
    * `luminosidade` (Int, Read Only): Medidor de luz.
    * `luzInteligente` (ColoredLight, Read/Write): Controle de cor e ON/OFF.
    * `consoleComando` (String, Read/Write): Terminal para comandos de texto.
    * `statusSistema` (String, Read Only): Exibe mensagens como "NORMAL" ou "PERIGO".

## 🎮 Comandos Disponíveis
Através do widget de texto (Messenger) no Dashboard, é possível enviar os seguintes comandos:

| Comando | Ação |
| :--- | :--- |
| `Ligar` / `Desligar` | Liga ou desliga o LED remotamente. |
| `Vermelho` | Altera a cor para vermelho por 1 segundo. |
| `Amarelo` | Altera a cor para amarelo por 1 segundo. |
| `Azul` | Altera a cor para azul por 1 segundo. |
| `Desativar Temperatura` | Desliga a proteção automática de temperatura. |
| `Ativar Buzzer` | Habilita o som do alarme. |

## ⚠️ Regras de Segurança
1.  **Temperatura:** Se a temperatura ultrapassar **25°C** (configurável), o sistema entra em modo de PERIGO, desligando a luz e acionando o Buzzer.
2.  **Botão Físico:** Pressionar o botão físico tem prioridade total e desliga todo o sistema imediatamente.

## ✒️ Autores
* [Seu Nome Aqui] - Desenvolvimento e Documentação