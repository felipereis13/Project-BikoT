/*
 * =====================================================
 *   BICICLETARIO INTELIGENTE - MVP COM RFID
 *   Faculdade SENAC Pernambuco | ADS - Abril/2026
 * =====================================================
 *
 * REGRAS DO SISTEMA:
 *
 * 1. Apenas cartoes cadastrados na lista de UIDs autorizados
 *    podem abrir a garra para entrada.
 *
 * 2. O cartao vermelho NAO possui regra especial.
 *    Ele simplesmente nao deve ser colocado na lista de autorizados.
 *    Por isso, sera tratado como qualquer outro cartao nao cadastrado.
 *
 * 3. Para retirar a bike, o cartao precisa ser o mesmo usado na entrada.
 *
 * 4. Se o cartao de saida for diferente do usado na entrada,
 *    a garra nao abre.
 *
 * SIMULACAO WOKWI:
 *   RFID = aproximar cartao/tag no modulo MFRC522
 *   PIR  = clicar em "Simulate motion" para simular a bike
 *
 * PINAGEM:
 *   RFID SDA  → GPIO 21
 *   RFID SCK  → GPIO 18
 *   RFID MOSI → GPIO 23
 *   RFID MISO → GPIO 19
 *   RFID RST  → GPIO 22
 *
 *   PIR       → GPIO 27
 *   SERVO     → GPIO 13
 *   LED VERDE → GPIO 2
 *   LED VERM  → GPIO 15
 *   BUZZER    → GPIO 14
 *   LCD SDA   → GPIO 16
 *   LCD SCL   → GPIO 17
 * =====================================================
 */

#include <Wire.h>
#include <SPI.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>

// ── Pinos gerais ──────────────────────────────────────
#define PIR_PIN     27
#define SERVO_PIN   13
#define LED_GREEN    2
#define LED_RED     15
#define BUZZER_PIN  14

// ── LCD I2C ───────────────────────────────────────────
#define LCD_SDA     16
#define LCD_SCL     17

// ── RFID MFRC522 ──────────────────────────────────────
#define RFID_SS     21
#define RFID_RST    22
#define RFID_SCK    18
#define RFID_MISO   19
#define RFID_MOSI   23

// ── Servo, simulando a garra ──────────────────────────
#define GARRA_ABERTA    90
#define GARRA_FECHADA    0

// ── Tempo mínimo entre leituras RFID ──────────────────
#define RFID_COOLDOWN_MS 1500

// ── Objetos ───────────────────────────────────────────
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo garra;
MFRC522 rfid(RFID_SS, RFID_RST);

// ── Estados do sistema ────────────────────────────────
enum Estado {
  IDLE,
  AGUARDANDO_BIKE,
  BIKE_TRANCADA,
  AGUARDANDO_SAIDA
};

Estado estadoAtual = IDLE;

// Guarda o UID do cartao usado para colocar a bike
String uidCartaoEntrada = "";

// Controla intervalo entre leituras RFID
unsigned long ultimaLeituraRFID = 0;

// =====================================================
// CARTOES AUTORIZADOS
// =====================================================
//
// Coloque aqui APENAS os UIDs dos cartoes validos.
//
// IMPORTANTE:
// O cartao vermelho NAO deve ser colocado nesta lista.
// Ele nao precisa de regra propria. Como nao esta cadastrado,
// sera automaticamente recusado como "NAO CADASTRADO".
//
// Para descobrir o UID de cada cartao:
// 1. Rode o projeto.
// 2. Abra o Serial Monitor.
// 3. Aproxime o cartao.
// 4. Copie o UID que aparecer.
// 5. Cole na lista abaixo.
//
// Exemplo de UID:
// "93 F3 28 10"
// =====================================================

String cartoesAutorizados[] = {
  "01 02 03 04",          // Blue Card
  "11 22 33 44",          // Green Card
  "55 66 77 88",          // Yellow Card
  "04 11 22 33 44 55 66", // NFC Tag
  "C0 FF EE 99"           // Key Fob
};

const int TOTAL_CARTOES_AUTORIZADOS =
  sizeof(cartoesAutorizados) / sizeof(cartoesAutorizados[0]);

// =====================================================
void setup() {
  Serial.begin(115200);
  Serial.println("\n[BOOT] Bicicletario Inteligente com RFID - SENAC PE");

  // Inicializa LCD I2C em pinos personalizados
  Wire.begin(LCD_SDA, LCD_SCL);
  lcd.init();
  lcd.backlight();

  // Inicializa SPI do RFID em pinos do ESP32
  SPI.begin(RFID_SCK, RFID_MISO, RFID_MOSI, RFID_SS);
  rfid.PCD_Init();

  Serial.println("[RFID] MFRC522 iniciado.");

  // Inicializa servo
  garra.attach(SERVO_PIN);

  // Configura pinos
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(PIR_PIN, INPUT);

  // Estado inicial
  aplicarEstado(IDLE);
}

// =====================================================
void loop() {
  String uidLido = lerRFID();

  bool tagDetectada = uidLido != "";
  bool bikePresente = digitalRead(PIR_PIN) == HIGH;

  switch (estadoAtual) {

    case IDLE:
      if (tagDetectada) {

        if (!cartaoEhAutorizado(uidLido)) {
          Serial.println("[ACESSO NEGADO] Cartao nao cadastrado.");
          Serial.print("[RFID] UID nao cadastrado: ");
          Serial.println(uidLido);

          acessoNegado("NAO CADASTRADO", "ACESSO NEGADO");
        }

        else {
          uidCartaoEntrada = uidLido;

          Serial.println("[ACESSO] Cartao autorizado -> garra abre");
          Serial.print("[ENTRADA] UID vinculado a bike: ");
          Serial.println(uidCartaoEntrada);

          bipSucesso();
          mudarEstado(AGUARDANDO_BIKE);
        }
      }
      break;

    case AGUARDANDO_BIKE:
      if (bikePresente) {
        Serial.println("[PIR] Bike detectada -> garra fecha");

        bipSucesso();
        mudarEstado(BIKE_TRANCADA);
      }
      break;

    case BIKE_TRANCADA:
      if (tagDetectada) {

        if (!cartaoEhAutorizado(uidLido)) {
          Serial.println("[SAIDA NEGADA] Cartao nao cadastrado.");
          Serial.print("[RFID] UID nao cadastrado: ");
          Serial.println(uidLido);

          acessoNegado("NAO CADASTRADO", "ACESSO NEGADO");
        }

        else if (uidLido == uidCartaoEntrada) {
          Serial.println("[SAIDA] Mesmo cartao detectado -> garra abre para retirada");

          bipSucesso();
          mudarEstado(AGUARDANDO_SAIDA);
        }

        else {
          Serial.println("[SAIDA] Cartao autorizado, mas diferente do usado na entrada.");
          Serial.print("[SAIDA] Cartao esperado: ");
          Serial.println(uidCartaoEntrada);
          Serial.print("[SAIDA] Cartao lido: ");
          Serial.println(uidLido);

          acessoNegado("CARTAO ERRADO", "USE O DA ENTR.");
        }
      }
      break;

    case AGUARDANDO_SAIDA:
      if (!bikePresente) {
        Serial.println("[PIR] Bike retirada -> garra fecha");

        // Limpa o cartao vinculado, pois a vaga voltou a ficar livre
        uidCartaoEntrada = "";

        bipSucesso();
        mudarEstado(IDLE);
      }
      break;
  }

  delay(50);
}

// =====================================================
// Leitura RFID
// Retorna o UID em String.
// Se nenhum cartao for lido, retorna "".
// =====================================================
String lerRFID() {
  if (millis() - ultimaLeituraRFID < RFID_COOLDOWN_MS) {
    return "";
  }

  if (!rfid.PICC_IsNewCardPresent()) {
    return "";
  }

  if (!rfid.PICC_ReadCardSerial()) {
    return "";
  }

  ultimaLeituraRFID = millis();

  String uid = "";

  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) {
      uid += "0";
    }

    uid += String(rfid.uid.uidByte[i], HEX);

    if (i < rfid.uid.size - 1) {
      uid += " ";
    }
  }

  uid.toUpperCase();

  Serial.print("[RFID] UID detectado: ");
  Serial.println(uid);

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  return uid;
}

// =====================================================
// Verifica se o cartao esta na lista de autorizados
// =====================================================
bool cartaoEhAutorizado(String uid) {
  for (int i = 0; i < TOTAL_CARTOES_AUTORIZADOS; i++) {
    if (uid == cartoesAutorizados[i]) {
      return true;
    }
  }

  return false;
}

// =====================================================
// Mensagem de acesso negado
// =====================================================
void acessoNegado(String linha1, String linha2) {
  Serial.println("[ACESSO NEGADO] " + linha1 + " | " + linha2);

  fecharGarra();
  ledVermelho(true);
  ledVerde(false);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(linha1);
  lcd.setCursor(0, 1);
  lcd.print(linha2);

  bipErro();

  delay(1800);

  // Depois da mensagem de erro, volta para a tela correta
  aplicarEstado(estadoAtual);
}

// =====================================================
// Transicao de estados
// =====================================================
void mudarEstado(Estado novo) {
  estadoAtual = novo;
  aplicarEstado(novo);
}

void aplicarEstado(Estado e) {
  switch (e) {

    case IDLE:
      fecharGarra();
      ledVermelho(true);
      ledVerde(false);

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("  VAGA LIVRE    ");
      lcd.setCursor(0, 1);
      lcd.print(" APROX. A TAG   ");

      Serial.println("[ESTADO] IDLE: vaga livre | garra fechada");
      break;

    case AGUARDANDO_BIKE:
      abrirGarra();
      ledVerde(true);
      ledVermelho(false);

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("GARRA ABERTA!   ");
      lcd.setCursor(0, 1);
      lcd.print("COLOQUE A BIKE  ");

      Serial.println("[ESTADO] AGUARDANDO_BIKE: garra aberta");
      break;

    case BIKE_TRANCADA:
      fecharGarra();
      ledVermelho(true);
      ledVerde(false);

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("BIKE SEGURA!    ");
      lcd.setCursor(0, 1);
      lcd.print("TAG P/ RETIRAR  ");

      Serial.println("[ESTADO] BIKE_TRANCADA: bike presa");
      break;

    case AGUARDANDO_SAIDA:
      abrirGarra();
      ledVerde(true);
      ledVermelho(false);

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("GARRA ABERTA!   ");
      lcd.setCursor(0, 1);
      lcd.print("RETIRE A BIKE   ");

      Serial.println("[ESTADO] AGUARDANDO_SAIDA: aguardando retirada");
      break;
  }
}

// =====================================================
// Controle do servo
// =====================================================
void abrirGarra() {
  garra.write(GARRA_ABERTA);
  Serial.println("[SERVO] Aberta (90 graus).");
}

void fecharGarra() {
  garra.write(GARRA_FECHADA);
  Serial.println("[SERVO] Fechada (0 graus).");
}

// =====================================================
// Controle dos LEDs
// =====================================================
void ledVerde(bool on) {
  digitalWrite(LED_GREEN, on ? HIGH : LOW);
}

void ledVermelho(bool on) {
  digitalWrite(LED_RED, on ? HIGH : LOW);
}

// =====================================================
// Sons do buzzer
// =====================================================
void bipSucesso() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(150);
  digitalWrite(BUZZER_PIN, LOW);
  delay(100);
}

void bipErro() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(250);
    digitalWrite(BUZZER_PIN, LOW);
    delay(150);
  }
}