#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "secrets.h"

// Configuracoes de Wi-Fi e API do Bicicletario Inteligente.
const unsigned long HTTP_TIMEOUT_MS = 5000;

// RFID-RC522 (MFRC522) via SPI.
#define SS_PIN   5
#define RST_PIN  22
// MOSI=23, MISO=19, SCK=18 no SPI padrao do ESP32.

// Atuadores e indicadores.
#define SERVO_PIN      4
#define LED_GREEN_PIN 33
#define LED_RED_PIN   26
#define BUZZER_PIN    25

// Posicoes do servo.
const int SERVO_FECHADO = 60;
const int SERVO_ABERTO = 0;

// Tempo em que a fechadura permanece aberta sem nova leitura da mesma tag.
const unsigned long TEMPO_ABERTO_MS = 10000;

// Configure como false se o seu modulo for buzzer ativo.
// Buzzer passivo precisa de frequencia; por isso usamos PWM do ESP32, sem tone().
const bool BUZZER_PASSIVO = true;
const bool BUZZER_ATIVO_EM_NIVEL_BAIXO = false;
const int BUZZER_CANAL_PWM = 7;
const int BUZZER_FREQ_HZ = 2000;
const int BUZZER_RESOLUCAO_BITS = 8;
const int BUZZER_DUTY = 128;

// Alarme acionado apos duas tentativas negadas consecutivas.
const int LIMITE_ACESSOS_NEGADOS = 2;
const unsigned long DURACAO_ALARME_MS = 5000;
const unsigned long INTERVALO_ALARME_MS = 180;

const char* API_KEY = "dev-key-bikot-2026";

MFRC522 rfid(SS_PIN, RST_PIN);
Servo servoFechadura;

bool sistemaAberto = false;
String uidQueAbriu = "";
unsigned long instanteAbertura = 0;
int acessosNegadosSeguidos = 0;

bool alarmeAtivo = false;
bool estadoBuzzerAlarme = false;
unsigned long inicioAlarme = 0;
unsigned long ultimaAlternanciaAlarme = 0;

// Controle nao bloqueante da sinalizacao de atualizacao de dados.
bool atualizacaoAtiva = false;
unsigned long inicioAtualizacao = 0;
String uidAtualizacao = "";
const unsigned long DURACAO_ATUALIZACAO_MS = 2000;

// Controle nao bloqueante do pisca do LED vermelho em caso de acesso negado.
bool alertaVermelhoAtivo = false;
bool estadoPiscaVermelho = false;
int alternanciasPiscaVermelho = 0;
unsigned long ultimaAlternanciaPisca = 0;
const unsigned long INTERVALO_PISCA_MS = 80;
const int TOTAL_ALTERNANCIAS_PISCA = 6; // 3 piscadas: liga/desliga x 3.

struct RespostaAcesso {
  bool apiDisponivel;
  int codigo;
};

// Retorna o UID formatado em hexadecimal, separado por espacos.
String getUID() {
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
  return uid;
}

// Liga o buzzer. Em modo passivo, gera uma onda quadrada audivel via PWM.
void ligarBuzzer(int frequenciaHz = BUZZER_FREQ_HZ) {
  if (BUZZER_PASSIVO) {
    ledcWriteTone(BUZZER_CANAL_PWM, frequenciaHz);
    ledcWrite(BUZZER_CANAL_PWM, BUZZER_DUTY);
  } else {
    digitalWrite(BUZZER_PIN, BUZZER_ATIVO_EM_NIVEL_BAIXO ? LOW : HIGH);
  }
}

// Desliga o buzzer conforme o modo configurado.
void desligarBuzzer() {
  if (BUZZER_PASSIVO) {
    ledcWriteTone(BUZZER_CANAL_PWM, 0);
    ledcWrite(BUZZER_CANAL_PWM, 0);
  } else {
    digitalWrite(BUZZER_PIN, BUZZER_ATIVO_EM_NIVEL_BAIXO ? HIGH : LOW);
  }
}

// Inicia um alarme sonoro por tempo limitado.
void iniciarAlarme() {
  alarmeAtivo = true;
  estadoBuzzerAlarme = true;
  inicioAlarme = millis();
  ultimaAlternanciaAlarme = millis();
  ligarBuzzer();

  Serial.println("Alarme acionado por 5 segundos");
}

// Para o alarme e garante que o buzzer fique desligado.
void pararAlarme() {
  alarmeAtivo = false;
  estadoBuzzerAlarme = false;
  desligarBuzzer();
}

// Atualiza o padrao do alarme sem bloquear o loop principal.
void atualizarAlarme() {
  if (!alarmeAtivo) {
    return;
  }

  if (millis() - inicioAlarme >= DURACAO_ALARME_MS) {
    pararAlarme();
    Serial.println("Alarme finalizado");
    return;
  }

  if (millis() - ultimaAlternanciaAlarme < INTERVALO_ALARME_MS) {
    return;
  }

  ultimaAlternanciaAlarme = millis();
  estadoBuzzerAlarme = !estadoBuzzerAlarme;

  if (estadoBuzzerAlarme) {
    ligarBuzzer();
  } else {
    desligarBuzzer();
  }
}

// Emite bips padronizados no buzzer.
void bip(int vezes, int durMs, int frequenciaHz = BUZZER_FREQ_HZ, int pausaMs = -1) {
  if (alarmeAtivo) {
    return;
  }

  int pausaEntreBips = pausaMs >= 0 ? pausaMs : durMs;

  for (int i = 0; i < vezes; i++) {
    ligarBuzzer(frequenciaHz);
    delay(durMs);
    desligarBuzzer();

    if (i < vezes - 1) {
      delay(pausaEntreBips);
    }
  }
}

// Emite o padrao de acesso autorizado: 1 bip curto em 1000 Hz.
void beepAuthorized() {
  bip(1, 100, 1000, 0);
}

// Emite o padrao de atualizacao: 2 bips medios em 800 Hz.
void beepAtualizacao() {
  bip(2, 150, 800, 100);
}

// Emite o padrao de erro usado quando o acesso e negado ou a API falha.
void beepError() {
  bip(3, 100, 500, 100);
}

// Bloqueia no setup ate o ESP32 conectar ao Wi-Fi.
void conectarWifi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  bool ledsAcesos = false;

  Serial.print("Conectando ao Wi-Fi: ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    ledsAcesos = !ledsAcesos;
    digitalWrite(LED_GREEN_PIN, ledsAcesos ? HIGH : LOW);
    digitalWrite(LED_RED_PIN, ledsAcesos ? HIGH : LOW);
    delay(500);
    Serial.print(".");
  }

  digitalWrite(LED_GREEN_PIN, sistemaAberto ? HIGH : LOW);
  digitalWrite(LED_RED_PIN, sistemaAberto ? LOW : HIGH);

  Serial.println();
  Serial.println("Wi-Fi conectado");
  Serial.print("IP local: ");
  Serial.println(WiFi.localIP());
}

// Monta o corpo JSON padrao enviado para a API.
String montarPayloadAcesso(const String &uid) {
  StaticJsonDocument<128> doc;
  doc["uid"] = uid;
  String payload;
  serializeJson(doc, payload);
  return payload;
}

// Envia o POST /api/acesso e interpreta a resposta JSON da API.
RespostaAcesso consultarAcessoNaApi(const String &uid) {
  RespostaAcesso resposta = {false, 3};

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("API indisponivel");
    return resposta;
  }

  HTTPClient http;
  String url = String(API_BASE_URL) + "/api/rfid/scan";

  http.setTimeout(HTTP_TIMEOUT_MS);
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-API-Key", API_KEY);

  int codigoHttp = http.POST(montarPayloadAcesso(uid));

  // if (codigoHttp <= 0) {
  //   Serial.print("Erro HTTP em /api/acesso: ");
  //   Serial.println(http.errorToString(codigoHttp));
  //   http.end();
  //   Serial.println("API indisponivel");
  //   return resposta;
  // }

  String corpo = http.getString();
  http.end();

  if (codigoHttp >= 500) {
    Serial.print("HTTP ");
    Serial.print(codigoHttp);
    Serial.print(" em /api/acesso: ");
    Serial.println(corpo);
    Serial.println("API indisponivel");
    return resposta;
  }

  StaticJsonDocument<256> doc;
  DeserializationError erroJson = deserializeJson(doc, corpo);

  if (erroJson) {
    Serial.print("JSON invalido em /api/acesso: ");
    Serial.println(erroJson.c_str());
    Serial.println("API indisponivel");
    return resposta;
  }

  resposta.apiDisponivel = true;
  if (!doc["codigo"].is<int>()) {
    Serial.println("Codigo de resposta ausente ou invalido");
    resposta.codigo = 3;
  } else {
    resposta.codigo = doc["codigo"].as<int>();
  }

  return resposta;
}

// Inicia a sinalizacao visual/sonora de atualizacao sem abrir a fechadura.
void iniciarAtualizacao(const String &uid) {
  atualizacaoAtiva = true;
  uidAtualizacao = uid;

  digitalWrite(LED_GREEN_PIN, HIGH);
  digitalWrite(LED_RED_PIN, HIGH);
  beepAtualizacao();
  inicioAtualizacao = millis();
}

// Restaura os LEDs apos a sinalizacao de atualizacao.
void atualizarEstadoAtualizacao() {
  if (!atualizacaoAtiva) {
    return;
  }

  if (millis() - inicioAtualizacao < DURACAO_ATUALIZACAO_MS) {
    return;
  }

  atualizacaoAtiva = false;
  digitalWrite(LED_GREEN_PIN, sistemaAberto ? HIGH : LOW);
  digitalWrite(LED_RED_PIN, sistemaAberto ? LOW : HIGH);
  uidAtualizacao = "";
}

// Coloca o sistema no estado fechado.
void fecharSistema() {
  sistemaAberto = false;
  uidQueAbriu = "";
  servoFechadura.write(SERVO_FECHADO);
  digitalWrite(LED_GREEN_PIN, LOW);
  digitalWrite(LED_RED_PIN, HIGH);

  Serial.println("Sistema fechado");
}

// Coloca o sistema no estado aberto.
void abrirSistema(const String &uid) {
  sistemaAberto = true;
  uidQueAbriu = uid;
  instanteAbertura = millis();

  beepAuthorized();
  digitalWrite(LED_RED_PIN, LOW);
  digitalWrite(LED_GREEN_PIN, HIGH);
  servoFechadura.write(SERVO_ABERTO);

  Serial.println("Acesso autorizado: sistema aberto");
}

// Inicia o alerta visual nao bloqueante para uma tag negada.
void iniciarAlertaVermelho() {
  alertaVermelhoAtivo = true;
  estadoPiscaVermelho = true;
  alternanciasPiscaVermelho = 1;
  ultimaAlternanciaPisca = millis();
  digitalWrite(LED_RED_PIN, HIGH);
}

// Atualiza o pisca do LED vermelho sem travar o loop principal.
void atualizarAlertaVermelho() {
  if (!alertaVermelhoAtivo) {
    return;
  }

  if (millis() - ultimaAlternanciaPisca < INTERVALO_PISCA_MS) {
    return;
  }

  ultimaAlternanciaPisca = millis();
  estadoPiscaVermelho = !estadoPiscaVermelho;
  alternanciasPiscaVermelho++;

  digitalWrite(LED_RED_PIN, estadoPiscaVermelho ? HIGH : LOW);

  if (alternanciasPiscaVermelho >= TOTAL_ALTERNANCIAS_PISCA) {
    alertaVermelhoAtivo = false;
    estadoPiscaVermelho = false;
    digitalWrite(LED_RED_PIN, sistemaAberto ? LOW : HIGH);
  }
}

// Centraliza o comportamento da ESP32 para cada codigo retornado pela API.
void processarCodigoAPI(int codigo, String uid) {
  int codigoTratado = codigo;

  if (codigoTratado != 1 && codigoTratado != 2 && codigoTratado != 3) {
    Serial.print("Codigo de resposta desconhecido: ");
    Serial.println(codigoTratado);
    codigoTratado = 3;
  }

  if (codigoTratado == 1) {
    // um bip rapido, luz verde acesa e vermelha apagada, e abertura da fechadura
    Serial.println("ACESSO LIBERADO - codigo 1");

    acessosNegadosSeguidos = 0;
    pararAlarme();
    abrirSistema(uid);
    return;
  }

  if (codigoTratado == 2) {
    // dois bips, as duas leds acesas, mas sem abrir a fechadura
    Serial.println("CADASTRO REALIZADO - codigo 2");

    acessosNegadosSeguidos = 0;
    iniciarAtualizacao(uid);
    return;
  }

  
  Serial.println("ACESSO NEGADO - codigo 3");
  iniciarAlertaVermelho();
  beepError();

  acessosNegadosSeguidos++; 

  if (acessosNegadosSeguidos >= LIMITE_ACESSOS_NEGADOS) {
    acessosNegadosSeguidos = 0;
    iniciarAlarme();
  }
}

// Trata uma tag lida pelo RFID.
void processarTag(const String &uid) {
  Serial.print("UID lido: ");
  Serial.println(uid);

  if (sistemaAberto && uid == uidQueAbriu) {
    Serial.println("Mesma tag relida: fechando");
    fecharSistema();
    return;
  }

  if (!sistemaAberto) {
    RespostaAcesso resposta = consultarAcessoNaApi(uid);

    if (!resposta.apiDisponivel) {
      beepError();
      return;
    }

    processarCodigoAPI(resposta.codigo, uid);
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  if (BUZZER_PASSIVO) {
    ledcSetup(BUZZER_CANAL_PWM, BUZZER_FREQ_HZ, BUZZER_RESOLUCAO_BITS);
    ledcAttachPin(BUZZER_PIN, BUZZER_CANAL_PWM);
  }

  desligarBuzzer();
  digitalWrite(LED_GREEN_PIN, LOW);
  digitalWrite(LED_RED_PIN, HIGH);

  SPI.begin();
  rfid.PCD_Init();

  servoFechadura.setPeriodHertz(50);
  servoFechadura.attach(SERVO_PIN, 500, 2400);
  servoFechadura.write(SERVO_FECHADO);

  conectarWifi();

  Serial.println("Sistema RFID iniciado");
  Serial.println("Estado inicial: fechado");
}

void loop() {
  atualizarAlertaVermelho();
  atualizarAlarme();
  atualizarEstadoAtualizacao();

  // Mantem a conexao Wi-Fi ativa para as chamadas REST.
  if (WiFi.status() != WL_CONNECTED) {
    conectarWifi();
  }

  // Fecha automaticamente apos o timeout, mantendo o loop responsivo.
  if (sistemaAberto && millis() - instanteAbertura >= TEMPO_ABERTO_MS) {
    Serial.println("Timeout de 10 segundos: fechando");
    fecharSistema();
  }

  // Sai cedo se nao houver um novo cartao disponivel.
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    return;
  }

  String uid = getUID();
  processarTag(uid);

  // Finaliza a comunicacao com a tag atual para permitir novas leituras.
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
