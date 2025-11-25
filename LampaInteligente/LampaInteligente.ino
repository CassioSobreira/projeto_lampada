/*
 * PROJETO: Lâmpada Inteligente IoT - Camada de Aplicação
 * Funcionalidade: Wi-Fi Interativo + Lógica do Edital
 */

#include "thingProperties.h"
#include <DHT.h>
#include <WiFi.h> // Necessário para o scan de redes

// --- PINAGEM (ESP32) ---
#define PINO_LED_R      18
#define PINO_LED_G      19
#define PINO_LED_B      21
#define PINO_POT        34  
#define PINO_LDR        35  
#define PINO_BOTAO      23
#define PINO_BUZZER     22
#define PINO_DHT        15

#define DHTTYPE DHT11
DHT dht(PINO_DHT, DHTTYPE);

// --- VARIÁVEIS DE CONTROLE E CONFIGURAÇÃO ---
bool cfgTempAtivo = true;
bool cfgLuzAtivo = true;
bool cfgBuzzerAtivo = true;

volatile bool sistemaFisicoAtivo = true; 
const int LDR_LIMITE_ESCURO = 2000; // Ajuste este valor se necessário
unsigned long lastTime = 0;

// Controle de Cor via Comando (Prioridade sobre Potenciômetro)
unsigned long tempoCorComando = 0;
bool corComandoAtiva = false;
int r_cmd, g_cmd, b_cmd;

// --- INTERRUPÇÃO DO BOTÃO ---
void IRAM_ATTR isrBotao() {
  static unsigned long lastInterruptTime = 0;
  unsigned long interruptTime = millis();
  if (interruptTime - lastInterruptTime > 200) { 
    sistemaFisicoAtivo = !sistemaFisicoAtivo;
    lastInterruptTime = interruptTime;
  }
}

// --- FUNÇÕES DE HARDWARE ---
void aplicarCor(int r, int g, int b) {
  analogWrite(PINO_LED_R, r);
  analogWrite(PINO_LED_G, g);
  analogWrite(PINO_LED_B, b);
}

void definirCorPeloPotenciometro(int valor) {
  if (valor < 1300) aplicarCor(255, 0, 0);       // Vermelho
  else if (valor < 2600) aplicarCor(255, 200, 0);  // Amarelo
  else aplicarCor(0, 0, 255);                    // Azul
}

// --- FUNÇÃO: SETUP WI-FI INTERATIVO ---
void setup_wifi_interactive() {
    delay(10);
    Serial.println("\n--- INICIANDO CONFIGURAÇÃO WI-FI ---");
    Serial.println("Procurando redes Wi-Fi...");
    
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);

    int n = WiFi.scanNetworks();
    
    if (n == 0) {
        Serial.println("Nenhuma rede encontrada. O ESP32 será reiniciado.");
        delay(2000);
        ESP.restart();
    } else {
        Serial.print(n); Serial.println(" redes encontradas:");
        for (int i = 0; i < n; ++i) {
            Serial.print(i + 1); Serial.print(": ");
            Serial.print(WiFi.SSID(i));
            Serial.print(" (Sinal: "); Serial.print(WiFi.RSSI(i)); Serial.println(")");
            delay(10);
        }
    }

    Serial.println("\nDigite o NÚMERO da rede desejada:");
    while (Serial.available() == 0) {} // Aguarda input
    
    String network_choice_str = Serial.readStringUntil('\n');
    int network_index = network_choice_str.toInt() - 1;

    if (network_index < 0 || network_index >= n) {
        Serial.println("Opção inválida. Reiniciando...");
        delay(1000); ESP.restart();
    }
    
    // Salva na variável global (minhaSSID) definida no thingProperties.h
    minhaSSID = WiFi.SSID(network_index);

    Serial.print("Rede selecionada: "); Serial.println(minhaSSID);
    Serial.println("Digite a SENHA da rede:");
    
    while (Serial.available() == 0) {} // Aguarda input
    
    // Salva na variável global (minhaSenha)
    minhaSenha = Serial.readStringUntil('\n');
    minhaSenha.trim(); // Remove espaços e quebras de linha extras

    Serial.println("Credenciais recebidas! Conectando à Arduino Cloud...");
}

// --- SETUP PRINCIPAL ---
void setup() {
  Serial.begin(115200);
  delay(1500);

  // 1. Executa a escolha do Wi-Fi ANTES de iniciar a nuvem
  setup_wifi_interactive();

  // 2. Inicializa propriedades da nuvem
  initProperties();

  // 3. Cria a conexão da nuvem manualmente com os dados que você digitou
  ArduinoIoTPreferredConnection = new WiFiConnectionHandler(minhaSSID.c_str(), minhaSenha.c_str());

  // 4. Inicia a nuvem
  ArduinoCloud.begin(*ArduinoIoTPreferredConnection);
  
  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();

  // Configuração de Pinos
  pinMode(PINO_LED_R, OUTPUT);
  pinMode(PINO_LED_G, OUTPUT);
  pinMode(PINO_LED_B, OUTPUT);
  pinMode(PINO_BUZZER, OUTPUT);
  pinMode(PINO_BOTAO, INPUT_PULLUP);
  
  attachInterrupt(digitalPinToInterrupt(PINO_BOTAO), isrBotao, FALLING);
  dht.begin();
}

// --- LOOP PRINCIPAL ---
void loop() {
  ArduinoCloud.update(); 

  // Reset da cor temporária após 1 segundo (conforme edital)
  if (corComandoAtiva && millis() - tempoCorComando > 1000) {
    corComandoAtiva = false;
    if (!luzInteligente.getSwitch()) aplicarCor(0,0,0);
  }

  if (millis() - lastTime > 2000) { 
    lastTime = millis();
    
    float t = dht.readTemperature();
    int l = analogRead(PINO_LDR);
    int p = analogRead(PINO_POT);

    if (!isnan(t)) temperatura = t;
    luminosidade = l;

    // Monitor Serial [cite: 56-57]
    Serial.print("T: "); Serial.print(t); Serial.print("C | L: "); Serial.println(l);

    // --- PRIORIDADE 1: BOTÃO FÍSICO ---
    if (!sistemaFisicoAtivo) {
       statusSistema = "SISTEMA OFF (BTN)";
       aplicarCor(0, 0, 0);
       digitalWrite(PINO_BUZZER, LOW);
       return; 
    }

    // --- PRIORIDADE 2: SEGURANÇA (PERIGO) ---
    bool perigo = (temperatura < 0 || temperatura > 28);
    
    if (perigo && cfgTempAtivo) {
      statusSistema = "PERIGO! TEMP"; 
      Serial.println("Perigo! Desligar!"); //
      aplicarCor(0, 0, 0); 
      
      if (cfgBuzzerAtivo) digitalWrite(PINO_BUZZER, HIGH); 
      if (luzInteligente.getSwitch()) luzInteligente.setSwitch(false); 
    } 
    else {
      // --- PRIORIDADE 3: FUNCIONAMENTO NORMAL ---
      digitalWrite(PINO_BUZZER, LOW);
      statusSistema = "NORMAL";
      
      bool nuvemLigou = luzInteligente.getSwitch();
      bool ambienteEscuro = (luminosidade < LDR_LIMITE_ESCURO);

      // Lógica: Liga se (Nuvem ON) OU (Escuro E Detector Ativo)
      if (nuvemLigou || (ambienteEscuro && cfgLuzAtivo)) {
          
          if (corComandoAtiva) {
            // Cor definida via comando de texto
            aplicarCor(r_cmd, g_cmd, b_cmd);
          } else {
            // Cor definida pelo potenciômetro
            definirCorPeloPotenciometro(p); 
          }
          
          // Sincronia visual
          if (!luzInteligente.getSwitch()) luzInteligente.setSwitch(true);

      } else {
          // Desligado
          aplicarCor(0, 0, 0);
          if (luzInteligente.getSwitch()) luzInteligente.setSwitch(false);
      }
    }
  }
}

// --- CALLBACKS DA NUVEM ---

void onLuzInteligenteChange() {
  if (luzInteligente.getSwitch()) {
    Serial.println("Cloud: Ligar");
  } else {
    Serial.println("Cloud: Desligar");
    aplicarCor(0,0,0);
  }
}

void onConsoleComandoChange() {
  String cmd = consoleComando;
  Serial.println("CMD Recebido: " + cmd);

  // Comandos exigidos pelo Edital [cite: 60-71]
  if (cmd.equalsIgnoreCase("Ligar")) { luzInteligente.setSwitch(true); }
  else if (cmd.equalsIgnoreCase("Desligar")) { luzInteligente.setSwitch(false); }
  
  else if (cmd.equalsIgnoreCase("Desativar Temperatura")) { cfgTempAtivo = false; }
  else if (cmd.equalsIgnoreCase("Ativar Temperatura")) { cfgTempAtivo = true; }
  
  else if (cmd.equalsIgnoreCase("Desativar Detector")) { cfgLuzAtivo = false; }
  else if (cmd.equalsIgnoreCase("Ativar Detector")) { cfgLuzAtivo = true; }
  
  else if (cmd.equalsIgnoreCase("Desativar Buzzer")) { cfgBuzzerAtivo = false; }
  else if (cmd.equalsIgnoreCase("Ativar Buzzer")) { cfgBuzzerAtivo = true; }
  
  // Cores Temporárias (1s)
  else if (cmd.equalsIgnoreCase("Vermelho")) { 
    r_cmd=255; g_cmd=0; b_cmd=0; corComandoAtiva=true; tempoCorComando=millis(); luzInteligente.setSwitch(true);
  }
  else if (cmd.equalsIgnoreCase("Amarelo")) { 
    r_cmd=255; g_cmd=200; b_cmd=0; corComandoAtiva=true; tempoCorComando=millis(); luzInteligente.setSwitch(true);
  }
  else if (cmd.equalsIgnoreCase("Azul")) { 
    r_cmd=0; g_cmd=0; b_cmd=255; corComandoAtiva=true; tempoCorComando=millis(); luzInteligente.setSwitch(true);
  }
}