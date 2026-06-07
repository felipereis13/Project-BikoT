# BikoT — Firmware ESP32 · Controle de Acesso RFID para Bicicletário

![ESP32](https://img.shields.io/badge/ESP32-Lolin32--Lite-E7352C?style=flat-square&logo=espressif&logoColor=white)
![PlatformIO](https://img.shields.io/badge/PlatformIO-Arduino-FF7F00?style=flat-square)
![C++](https://img.shields.io/badge/C++-Firmware-00599C?style=flat-square&logo=c%2B%2B&logoColor=white)
![License](https://img.shields.io/badge/License-MIT-green?style=flat-square)

> **Projeto Integrador — Foco em IoT**  
> CST em Análise e Desenvolvimento de Sistemas — 4º Período | Faculdade Senac PE | Prof. Arnott  
> Este repositório contém o **firmware do ESP32**. Para o backend Django, acesse → [github.com/ThiagoMarianols/Bikot](https://github.com/ThiagoMarianols/Bikot)

---

## 🔗 Links de Acesso

| Recurso | Link |
|---|---|
| 📦 Este repositório (Firmware) | [github.com/felipereis13/Project-BikoT](https://github.com/felipereis13/Project-BikoT) |
| 📦 Repositório Backend (Django) | [github.com/ThiagoMarianols/Bikot](https://github.com/ThiagoMarianols/Bikot) |
| 🌐 Aplicação no ar (Dashboard) | IP fornecido ao vivo na apresentação — instância AWS com IP dinâmico |
| 🎞️ Apresentação (Slides) | [canva.link/95tnmyahvu62uhs](https://canva.link/95tnmyahvu62uhs) |
| 🎥 Demonstração | Ao vivo no auditório (conforme opção prevista nas diretrizes) |
| 🔬 Simulação Wokwi | [wokwi.com/projects/462387775512093697](https://wokwi.com/projects/462387775512093697) |

---

## 📋 Identificação

| Campo | Informação |
|---|---|
| **Projeto** | BikoT — Bicicletário Inteligente com RFID |
| **Repositório** | Firmware ESP32 (este) |
| **Equipe** | Claudio Eduardo · Daniela Lopes · Felipe Reis · João Brayner · José Tacyto · Thiago Mariano |
| **Turma / Período** | 4º Período — CST ADS — Faculdade Senac PE |
| **UCs evidenciadas** | IoT & Artefato · Engenharia de Software & APIs · Segurança da Informação & LGPD · Inglês |

---

## Abstract (English)

This repository contains the firmware for the BikoT smart bicycle parking system, developed for Faculdade Senac PE as part of an IoT-focused integrative project. The firmware runs on an ESP32 Lolin32-Lite microcontroller using the Arduino Framework via PlatformIO.

The hardware layer consists of an MFRC522 RFID reader (ISO/IEC 14443-A, 13.56 MHz) connected via SPI, a servo motor acting as a physical lock mechanism, two indicator LEDs, and a passive buzzer for audio feedback. When a student presents their RFID card, the ESP32 reads the UID and sends an authenticated HTTP POST request — with a JSON payload and an `X-API-Key` header — to the Django REST backend. The backend responds with a numeric code (1 = access granted, 2 = card registered, 3 = access denied), and the firmware reacts accordingly: opening the servo lock, lighting the appropriate LED, and playing a buzzer pattern.

Security is enforced through a fail-safe design (the lock stays closed on any failure), a pre-build Python script that generates a `secrets.h` header from a local `.env` file (excluded from version control), and an API key that authenticates every request to the backend.

---

## 1. Sobre Este Repositório

Este repositório é a **camada de percepção e rede** do ecossistema BikoT. Contém exclusivamente o firmware C++ do ESP32 responsável por:

- Ler cartões RFID com o sensor MFRC522
- Enviar o UID para o backend via HTTP REST com autenticação
- Acionar o servo motor (trava) conforme a resposta recebida
- Fornecer feedback visual (LED verde/vermelho) e sonoro (buzzer)
- Garantir comportamento fail-safe em qualquer situação de erro

O backend Django (gerenciamento, dashboards, API, banco de dados) está no repositório [ThiagoMarianols/Bikot](https://github.com/ThiagoMarianols/Bikot).

---

## 2. Requisitos do MVP — Firmware

### Requisitos Funcionais

| ID | Requisito |
|---|---|
| RF01 | O firmware deve ler cartões RFID via MFRC522 e extrair o UID em formato hexadecimal |
| RF02 | O firmware deve enviar o UID ao backend via HTTP POST com header `X-API-Key` e payload JSON |
| RF03 | O firmware deve abrir o servo (0°) ao receber código `1` do backend |
| RF04 | O firmware deve manter o servo fechado (60°) ao receber código `3` ou em qualquer falha |
| RF05 | O firmware deve emitir padrões distintos de LED e buzzer para cada código de resposta |
| RF06 | A trava deve fechar automaticamente após 10 segundos ou ao reler o mesmo cartão |
| RF07 | O firmware deve acionar alarme sonoro após 2 acessos negados consecutivos |

### Requisitos Não Funcionais

| ID | Requisito | Métrica |
|---|---|---|
| RNF01 | Tempo de resposta da API | Timeout de 5.000 ms |
| RNF02 | Leitura RFID | Contínua no loop principal (sem delay fixo) |
| RNF03 | Comportamento fail-safe | Servo permanece fechado em qualquer erro |
| RNF04 | Credenciais | Nunca hardcoded — geradas via script pre-build |
| RNF05 | Tempo de abertura automática | 10 segundos |
| RNF06 | Limiar de alarme | 2 negações consecutivas → alarme por 5 segundos |
| RNF07 | Conectividade | Wi-Fi 802.11 b/g/n obrigatório para operação |

---

## 3. Mapeamento de UCs — Firmware

| Conceito Mobilizado | UC | Onde está evidenciado |
|---|---|---|
| Firmware ESP32 Arduino, leitura periódica MFRC522 (ISO/IEC 14443-A), acionamento controlado de servo motor, lógica fail-safe | **IoT & Artefato** | `src/main.cpp`, `platformio.ini`, seções 5 e 6 |
| Consumo de endpoint RESTful HTTP (POST), payload JSON estruturado, header `X-API-Key`, contratos request/response, tratamento de erros de conexão | **Engenharia de Software & APIs** | `src/main.cpp` — função `consultarAcessoNaApi()`, seção 6 |
| Credenciais em `.env` nunca versionadas, `secrets.h` gerado por pre-build script no `.gitignore`, build falha sem variáveis, fail-safe em erros | **Segurança da Informação & LGPD** | `scripts/generate_secrets_header.py`, `.env.example`, seção 7 |
| Abstract em inglês, variáveis e funções nomeadas em inglês no firmware (`sistemaAberto`, `uidQueAbriu`, `consultarAcessoNaApi`), comentários de código | **Inglês** | Abstract deste README, `src/main.cpp` |

---

## 4. Arquitetura — Camadas de Percepção e Rede

```
┌──────────────────────────────────────────────────────┐
│                 CAMADA DE PERCEPÇÃO                   │
│                                                       │
│   [Cartão RFID do estudante]                          │
│           │ aproxima                                  │
│           ▼                                           │
│   [MFRC522 — 13.56 MHz, ISO/IEC 14443-A]             │
│           │ SPI (GPIO 5/18/19/22/23)                  │
│           ▼                                           │
│   [ESP32 Lolin32-Lite — processamento central]        │
│   ├── Servo Motor (GPIO 4) — trava física             │
│   ├── LED Verde  (GPIO 33) — acesso liberado          │
│   ├── LED Vermelho (GPIO 26) — acesso negado          │
│   └── Buzzer Passivo (GPIO 25) — feedback sonoro      │
└──────────────────────┬───────────────────────────────┘
                       │
                       │ HTTP POST /api/rfid/scan/
                       │ {"uid": "XX XX XX XX"}
                       │ Header: X-API-Key
                       │ Wi-Fi 802.11 b/g/n
                       │
                       ▼
            [Backend Django — Bikot]
            github.com/ThiagoMarianols/Bikot
```

---

## 5. Hardware

### Componentes Utilizados

| Componente | Modelo / Tipo | Função |
|---|---|---|
| Microcontrolador | ESP32 Lolin32-Lite | Processamento, Wi-Fi, SPI, PWM |
| Leitor RFID | MFRC522 | Leitura de cartões ISO/IEC 14443-A (13.56 MHz) |
| Cartões RFID | ISO/IEC 14443-A | Identificação individual de estudantes |
| Trava | Servo Motor SG90 | Abertura (0°) e fechamento (60°) mecânico |
| LED Verde | 5 mm | Indica acesso liberado |
| LED Vermelho | 5 mm | Indica acesso negado / sistema fechado |
| Buzzer | Piezoelétrico passivo | Feedback sonoro por padrões de bip |
| Fonte | 5V — corrente adequada ao servo | Alimentação da ESP32 e atuadores |

### Pinout — MFRC522 ↔ ESP32

| Pino MFRC522 | GPIO ESP32 | Função |
|---|---|---|
| SDA / SS | GPIO 5 | Chip Select (SPI) |
| SCK | GPIO 18 | Serial Clock (SPI) |
| MOSI | GPIO 23 | Master Out Slave In (SPI) |
| MISO | GPIO 19 | Master In Slave Out (SPI) |
| RST | GPIO 22 | Reset |
| GND | GND | Terra |
| 3.3V | 3.3V | Alimentação (**NUNCA conectar em 5V**) |

### Pinout — Atuadores e Indicadores ↔ ESP32

| Componente | GPIO | Tipo | Configuração |
|---|---|---|---|
| Servo Motor | GPIO 4 | PWM 50 Hz | 0° = aberto · 60° = fechado |
| LED Verde | GPIO 33 | Digital OUT | Acesso liberado |
| LED Vermelho | GPIO 26 | Digital OUT | Acesso negado / fechado |
| Buzzer Passivo | GPIO 25 | PWM — Canal 7, 2 kHz, 8-bit, duty 128 | Feedback sonoro |

---

## 6. Firmware

### Configuração do Projeto (`platformio.ini`)

```ini
[env:lolin32_lite]
platform = espressif32
board = lolin32_lite
framework = arduino
monitor_speed = 115200
extra_scripts = pre:scripts/generate_secrets_header.py
lib_deps =
    miguelbalboa/MFRC522@^1.4.11
    madhephaestus/ESP32Servo@^3.0.5
    bblanchon/ArduinoJson@^6.21.5
```

### Parâmetros Principais

| Parâmetro | Valor |
|---|---|
| Servo fechado | 60° |
| Servo aberto | 0° |
| Tempo de abertura automática | 10 segundos |
| Timeout HTTP | 5.000 ms |
| Limiar de alarme | 2 acessos negados consecutivos |
| Duração do alarme | 5 segundos |
| Frequência do buzzer | 2.000 Hz |
| Baud rate serial | 115.200 |

### Comportamento por Código de Resposta

| Código | Significado | LED Verde | LED Vermelho | Buzzer | Servo |
|---|---|---|---|---|---|
| `1` | Acesso liberado | ON | OFF | 1 bip curto (1000 Hz, 100 ms) | Abre (0°) |
| `2` | Cartão cadastrado | ON | ON | 2 bips médios (800 Hz, 150 ms) | Permanece fechado |
| `3` | Acesso negado | OFF | Pisca 3x | 3 bips curtos (500 Hz, 100 ms) | Permanece fechado |
| Erro | API indisponível | OFF | OFF | 1 bip de erro | Permanece fechado |

Estados adicionais:

| Estado | LED Verde | LED Vermelho | Buzzer |
|---|---|---|---|
| Sistema fechado (inicial) | OFF | ON | OFF |
| Conectando Wi-Fi | Piscando | Piscando | OFF |
| Alarme ativo | — | — | Alternado 180 ms por 5 s |

### Fluxo de Decisão do Firmware

```
setup():
  Inicializa SPI, MFRC522, Servo, LEDs, Buzzer
  conectarWifi() → bloqueia até conexão
  Estado inicial: servo 60°, LED vermelho ON

loop():
  │
  ├── RFID presente? NÃO → aguarda
  └── SIM → lê UID (hex com espaços, ex.: "01 02 03 04")
       │
       ├── Sistema aberto E mesmo UID?
       │    └── SIM → fecha imediatamente (servo 60°, LED verde OFF)
       │
       └── NÃO → consultarAcessoNaApi(uid)
                │   POST /api/rfid/scan/
                │   {"uid": "01 02 03 04"}
                │
                ├── API indisponível → bip erro, trava fechada
                │
                ├── código 1 → servo 0°, LED verde, 1 bip, reset negações
                ├── código 2 → ambos LEDs, 2 bips, servo fechado
                └── código 3 → pisca vermelho, 3 bips, ++negações
                              └── negações >= 2 → ALARME 5 s
```

### Protocolo de Comunicação com o Backend

**Request (ESP32 → Backend):**
```http
POST /api/rfid/scan/ HTTP/1.1
Content-Type: application/json
X-API-Key: <API_KEY>

{"uid": "01 02 03 04"}
```

**Response (Backend → ESP32):**
```json
{"codigo": 1}
```

---

## 7. Gestão de Segredos

O firmware **nunca expõe credenciais no código-fonte**. O fluxo é:

```
.env (não versionado, criado pelo desenvolvedor)
        │
        ▼
scripts/generate_secrets_header.py
  ← executado automaticamente como hook pre-build pelo PlatformIO
  ← lê WIFI_SSID, WIFI_PASSWORD, API_BASE_URL, API_KEY
  ← escapa caracteres especiais C++
  ← falha o build se qualquer variável estiver ausente
        │
        ▼
include/secrets.h (não versionado, no .gitignore)
  ← incluído pelo firmware em compilação
  ← nunca entra no repositório
```

**Arquivo `.env.example`** (versionado com valores fictícios):
```env
WIFI_SSID=nome_da_rede_wifi
WIFI_PASSWORD=senha_da_rede_wifi
API_BASE_URL=http://ip_do_servidor:8000
API_KEY=troque_por_uma_chave_forte
```

**Cabeçalho gerado (`include/secrets.h`):**
```cpp
#pragma once
// Gerado automaticamente por scripts/generate_secrets_header.py
// Não versionar este arquivo.
const char* WIFI_SSID     = "minha_rede";
const char* WIFI_PASSWORD = "minha_senha";
const char* API_BASE_URL  = "http://192.168.1.100:8000";
const char* API_KEY       = "minha_chave_api";
```

---

## 8. Segurança e LGPD

### Fail-Safe

> A trava permanece **fechada** em qualquer situação de falha:  
> timeout HTTP · API indisponível · JSON inválido · resposta inesperada · queda de Wi-Fi  
> O sistema **nunca abre por padrão em caso de erro**.

### Proteção de Credenciais

- Nenhuma senha, SSID ou chave de API está no código-fonte versionado
- O `.gitignore` exclui `.env` e `include/secrets.h`
- O `.env.example` documenta as variáveis com valores fictícios
- O script de build valida a presença de todas as variáveis antes de compilar

### Conformidade LGPD

O firmware coleta e transmite apenas o UID do cartão RFID — um identificador que, por si só, não é um dado pessoal direto. A vinculação UID → estudante é feita exclusivamente no backend, que aplica as políticas de minimização e retenção de dados. Nenhum dado é armazenado localmente no ESP32.

---

## 9. Dossiê de Evidências

> Adicione abaixo as mídias de evidência do projeto.

### Circuito Físico

| Evidência | Arquivo/Link |
|---|---|
| Foto do circuito montado (frente) | [INSERIR FOTO] |
| Foto do circuito montado (lateral/detalhes) | [INSERIR FOTO] |
| Esquema elétrico (Wokwi ou Fritzing) | [Simulação Wokwi](https://wokwi.com/projects/462387775512093697) |

### Serial Monitor

| Evidência | Arquivo/Link |
|---|---|
| Print — conexão Wi-Fi estabelecida | [INSERIR PRINT] |
| Print — scan RFID autorizado (código 1) | [INSERIR PRINT] |
| Print — scan RFID negado (código 3) | [INSERIR PRINT] |
| Print — payload JSON enviado e resposta recebida | [INSERIR PRINT] |

---

## 10. Instruções de Execução

**Pré-requisitos:** VS Code + extensão PlatformIO IDE, Python 3.x

```bash
# 1. Clonar o repositório
git clone https://github.com/felipereis13/Project-BikoT.git
cd Project-BikoT

# 2. Configurar credenciais
cp .env.example .env
# Editar .env com os valores reais:
#   WIFI_SSID       — nome da rede Wi-Fi
#   WIFI_PASSWORD   — senha da rede
#   API_BASE_URL    — http://<ip-do-servidor>:8000
#   API_KEY         — chave configurada no backend

# 3. Compilar e gravar no ESP32
# O PlatformIO executa generate_secrets_header.py automaticamente antes de compilar
pio run --target upload

# 4. Monitorar saída serial
pio device monitor
# Baud rate: 115200
```

**Simulação (sem hardware físico):**  
Acesse [wokwi.com/projects/462387775512093697](https://wokwi.com/projects/462387775512093697) — o projeto está configurado para simular o ESP32 com MFRC522 e servo.

---

## 11. Marcas Formativas Senac

| Marca | Evidência neste repositório |
|---|---|
| **Domínio técnico-científico** | Firmware robusto com tratamento de exceções; protocolo SPI configurado corretamente; modelagem do payload JSON; pinout documentado; configuração precisa do PWM para servo e buzzer |
| **Resolução de problemas com autonomia digital** | Integração de API REST direto do ESP32; tratamento de timeout e falha de conexão; script Python de build para geração de segredos; depuração via Serial Monitor |
| **Visão crítica, ética e segurança** | Fail-safe implementado (nunca abre por padrão); credenciais protegidas por pipeline de build; UID transmitido sem dados pessoais adicionais (conformidade LGPD) |
| **Comunicação e colaboração** | Repositório organizado e público; `.env.example` documentado; código com nomes de funções descritivos; README bilíngue |
| **Atitude empreendedora e inovadora** | Hardware acessível (ESP32 + MFRC522 + servo) aplicado a um problema real da faculdade; integração completa com backend em nuvem |

---

## 12. Uso de Inteligência Artificial Generativa

Este projeto utilizou IA generativa (Claude da Anthropic) como **ferramenta de apoio** no desenvolvimento do firmware e da documentação. Todo o código foi revisado, compreendido e validado pelos membros da equipe. A banca pode questionar qualquer trecho — todos os integrantes estão aptos a explicar as decisões técnicas tomadas.

---

*Faculdade Senac PE · CST Análise e Desenvolvimento de Sistemas · 4º Período · 2026*
