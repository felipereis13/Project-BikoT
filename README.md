# Bicicletário Inteligente com Controle de Acesso RFID

Sistema de controle de acesso para bicicletário utilizando ESP32, leitor RFID MFRC522 e integração com Firebase. Projeto acadêmico com foco em IoT, segurança e governança de dados.

---

## Simulação no Wokwi

O protótipo inicial foi desenvolvido e testado no simulador **Wokwi**, permitindo validação completa da lógica do sistema antes da montagem física.

**Projeto no Wokwi:** [https://wokwi.com/projects/462387775512093697](https://wokwi.com/projects/462387775512093697)

### Componentes Simulados

| Componente     | Pino ESP32                                                                  | Função na Simulação                               |
| -------------- | --------------------------------------------------------------------------- | ------------------------------------------------- |
| MFRC522 (RFID) | GPIO 21 (SDA), GPIO 18 (SCK), GPIO 23 (MOSI), GPIO 19 (MISO), GPIO 22 (RST) | Leitura de cartões/tags                           |
| Sensor PIR     | GPIO 27                                                                     | Simulação de presença da bicicleta                |
| Servo          | GPIO 13                                                                     | Garra eletromecânica (0° = fechada, 90° = aberta) |
| LED Verde      | GPIO 2                                                                      | Acesso liberado / Garra aberta                    |
| LED Vermelho   | GPIO 15                                                                     | Acesso negado / Vaga ocupada                      |
| Buzzer         | GPIO 14                                                                     | Sinais sonoros de sucesso/erro                    |
| LCD 16x2 I2C   | GPIO 16 (SDA), GPIO 17 (SCL)                                                | Mensagens ao usuário                              |

### Cartões RFID Simulados

| Cartão      | UID                    | Status             |
| ----------- | ---------------------- | ------------------ |
| Blue Card   | `01 02 03 04`          | Autorizado         |
| Green Card  | `11 22 33 44`          | Autorizado         |
| Yellow Card | `55 66 77 88`          | Autorizado         |
| NFC Tag     | `04 11 22 33 44 55 66` | Autorizado         |
| Key Fob     | `C0 FF EE 99`          | Autorizado         |
| Red Card    | UID não listado        | **Não cadastrado** |

### Como Testar no Wokwi

1. Acesse o link do projeto no Wokwi
2. Clique em **Start Simulation**
3. Aproxime um dos cartões autorizados no módulo MFRC522
4. A garra abre (servo vai para 90°)
5. Clique em **Simulate motion** no sensor PIR para simular a bike
6. A garra fecha (servo volta para 0°)
7. Para retirar, aproxime o **mesmo cartão** usado na entrada
8. Teste com o cartão vermelho ou um cartão diferente do de entrada para validar o bloqueio

### Regras Validadas na Simulação

| Cenário                         | Resultado Esperado            | Status       |
| ------------------------------- | ----------------------------- | ------------ |
| Cartão autorizado na entrada    | Garra abre, LED verde         | Validação OK |
| Sensor PIR ativado após entrada | Garra fecha, LED vermelho     | Validação OK |
| Mesmo cartão na saída           | Garra abre, libera retirada   | Validação OK |
| Cartão não cadastrado           | Acesso negado, buzzer de erro | Validação OK |
| Cartão diferente do de entrada  | Saída negada, buzzer de erro  | Validação OK |
| Debounce entre leituras         | Intervalo mínimo de 1,5s      | Validação OK |

---

## Índice

- [Visão Geral](#visão-geral)
- [Arquitetura da Solução](#arquitetura-da-solução)
- [Hardware](#hardware)
- [Esquema de Ligação](#esquema-de-ligação)
- [Software e Firmware](#software-e-firmware)
- [Banco de Dados](#banco-de-dados)
- [Requisitos](#requisitos)
- [Instalação e Configuração](#instalação-e-configuração)
- [Fluxo de Operação](#fluxo-de-operação)
- [Segurança](#segurança)
- [Governança e LGPD](#governança-e-lgpd)
- [Escalabilidade](#escalabilidade)
- [Licença](#licença)
- [Contato](#contato)

---

## Visão Geral

O Bicicletário Inteligente é um sistema de controle de acesso automatizado que utiliza identificação por radiofrequência (RFID) para gerenciar o uso de vagas de bicicletário. A solução foi desenvolvida inicialmente como protótipo acadêmico e planejada para operação em ambiente físico real.

### Funcionamento Básico

1. O usuário aproxima um **cartão RFID cadastrado** do leitor
2. O sistema valida o cartão no **Firebase**
3. Se autorizado, a **garra/trava eletromecânica** é liberada
4. O **sensor de presença** detecta a bicicleta
5. A garra fecha automaticamente, segurando a bike
6. Para retirar, o usuário deve usar o **mesmo cartão** da entrada

### Principais Características

- Controle de acesso por RFID com validação em nuvem
- Vinculação cartão-entrada-saída (anti-furto)
- Registro de logs em tempo real no Firebase
- Indicação visual (LEDs) e sonora (buzzer)
- Display LCD com mensagens informativas
- Painel web administrativo
- Princípios de **Security by Design**
- Conformidade com **LGPD**

---

## Arquitetura da Solução

```
+-------------------------------+
|        Usuário / Ciclista      |
|   Cartão RFID cadastrado       |
+---------------+---------------+
                |
                v
+-------------------------------+
|        Borda / IoT             |
| ESP32                          |
| Leitor RFID MFRC522            |
| Sensor de presença             |
| Servo/trava eletromecânica     |
| LEDs de status                 |
| Buzzer                         |
| Display LCD                    |
+---------------+---------------+
                |
                | Wi-Fi
                |
                v
+-------------------------------+
|      Comunicação em Rede       |
| HTTP/HTTPS para Firebase       |
| Envio de eventos e consultas   |
+---------------+---------------+
                |
                v
+-------------------------------+
|      Plataforma Firebase       |
| Firebase Authentication        |
| Cloud Firestore                |
| Firebase Realtime Database     |
| Firebase Cloud Functions       |
| Firebase Hosting/App Web       |
+---------------+---------------+
                |
                v
+-------------------------------+
|      Aplicação / Dashboard     |
| Cadastro de cartões            |
| Consulta de ocupação           |
| Histórico de acessos           |
| Alertas e administração        |
+-------------------------------+
```

---

## Hardware

### Componentes Utilizados

| Componente         | Modelo                                 | Função                          |
| ------------------ | -------------------------------------- | ------------------------------- |
| Microcontrolador   | ESP32 DevKit                           | Processamento principal e Wi-Fi |
| Leitor RFID        | MFRC522                                | Leitura de cartões/tags RFID    |
| Cartões RFID       | ISO/IEC 14443-A                        | Identificação dos usuários      |
| Sensor de Presença | Infravermelho/Ultrassônico             | Detecção da bicicleta na vaga   |
| Atuador            | Servo motor / Fechadura eletromecânica | Trava/garra física              |
| LED Verde          | 5mm                                    | Acesso liberado / Garra aberta  |
| LED Vermelho       | 5mm                                    | Acesso negado / Vaga ocupada    |
| Buzzer             | Piezoelétrico                          | Sinais sonoros de sucesso/erro  |
| Display            | LCD 16x2 I2C                           | Mensagens ao usuário            |
| Fonte              | 5V/12V                                 | Alimentação dos componentes     |

### Especificações Técnicas

- **Comunicação ESP32 ↔ MFRC522**: SPI (Serial Peripheral Interface)
- **Pinos SPI**: SDA (SS), SCK, MOSI, MISO, RST
- **Comunicação ESP32 ↔ Firebase**: HTTP/HTTPS via Wi-Fi
- **Protocolo de rede**: IPv4, TLS 1.2+

---

## Esquema de Ligação

### Pinagem ESP32 ↔ MFRC522 (SPI)

| MFRC522  | ESP32   | Descrição           |
| -------- | ------- | ------------------- |
| SDA (SS) | GPIO 5  | Chip Select         |
| SCK      | GPIO 18 | Clock SPI           |
| MOSI     | GPIO 23 | Master Out Slave In |
| MISO     | GPIO 19 | Master In Slave Out |
| RST      | GPIO 21 | Reset               |
| GND      | GND     | Terra               |
| 3.3V     | 3.3V    | Alimentação         |

### Outras Conexões

| Componente      | Pino ESP32                    | Observação         |
| --------------- | ----------------------------- | ------------------ |
| LED Verde       | GPIO 12                       | Com resistor 220Ω  |
| LED Vermelho    | GPIO 14                       | Com resistor 220Ω  |
| Buzzer          | GPIO 4                        | Com transistor NPN |
| Servo/Trava     | GPIO 13                       | PWM                |
| Sensor Presença | GPIO 27                       | Digital            |
| Display LCD I2C | GPIO 21 (SDA) / GPIO 22 (SCL) | I2C padrão         |

> **Atenção**: O MFRC522 opera em 3.3V. Não conecte diretamente aos pinos de 5V do ESP32.

---

## Software e Firmware

### Tecnologias Utilizadas

| Camada             | Tecnologia                             |
| ------------------ | -------------------------------------- |
| Firmware           | C/C++ (Arduino Framework)              |
| Plataforma Cloud   | Firebase (Google)                      |
| Banco de Dados     | Cloud Firestore + Realtime Database    |
| Painel Web         | HTML/CSS/JavaScript (Firebase Hosting) |
| Autenticação       | Firebase Authentication                |
| Backend Serverless | Firebase Cloud Functions               |

### Dependências (Arduino)

```cpp
#include <MFRC522.h>        // Leitor RFID
#include <SPI.h>            // Comunicação SPI
#include <WiFi.h>           // Conectividade Wi-Fi
#include <HTTPClient.h>     // Requisições HTTP/HTTPS
#include <ArduinoJson.h>    // Manipulação de JSON
#include <LiquidCrystal_I2C.h>  // Display LCD
#include <Servo.h>          // Controle do servo
```

### Estrutura do Repositório

```
bicicletario-inteligente/
├── firmware/
│   ├── bicicletario_inteligente.ino    # Sketch principal
│   ├── config.h                        # Configurações (Wi-Fi, Firebase)
│   ├── rfid_manager.h/.cpp             # Gerenciamento RFID
│   ├── firebase_client.h/.cpp          # Cliente HTTP Firebase
│   ├── lock_control.h/.cpp             # Controle da trava
│   └── sensor_handler.h/.cpp           # Leitura do sensor
├── web-dashboard/
│   ├── index.html
│   ├── css/
│   ├── js/
│   └── firebase-config.js
├── docs/
│   ├── arquitetura.md
│   ├── requisitos.md
│   └── seguranca.md
├── hardware/
│   └── esquematico.fzz                 # Fritzing
├── database/
│   └── regras-firestore.rules
├── .gitignore
├── LICENSE
└── README.md
```

---

## Banco de Dados

### Estrutura do Firebase (Cloud Firestore)

#### Coleção: `usuarios`

```json
{
  "id": "usuario_001",
  "nome": "Felipe Reis",
  "email": "felipe@email.com",
  "matricula": "20240001",
  "ativo": true,
  "criadoEm": "2026-04-26T10:00:00"
}
```

#### Coleção: `cartoesRFID`

```json
{
  "uid": "01 02 03 04",
  "usuarioId": "usuario_001",
  "apelido": "Cartao Azul",
  "ativo": true,
  "criadoEm": "2026-04-26T10:00:00"
}
```

#### Coleção: `vagas`

```json
{
  "id": "vaga_001",
  "status": "LIVRE",
  "ocupada": false,
  "uidCartaoEntrada": null,
  "ultimaAtualizacao": "2026-04-26T10:00:00"
}
```

#### Coleção: `logsAcesso`

```json
{
  "id": "log_001",
  "uidCartao": "01 02 03 04",
  "usuarioId": "usuario_001",
  "vagaId": "vaga_001",
  "tipoEvento": "ENTRADA_AUTORIZADA",
  "dataHora": "2026-04-26T10:15:00",
  "resultado": "SUCESSO"
}
```

### Tipos de Evento Registrados

| Evento                          | Descrição                                   |
| ------------------------------- | ------------------------------------------- |
| `ENTRADA_AUTORIZADA`            | Cartão válido, garra aberta, bike detectada |
| `SAIDA_AUTORIZADA`              | Cartão corresponde à entrada, garra aberta  |
| `ACESSO_NEGADO`                 | Cartão não cadastrado                       |
| `SAIDA_NEGADA_CARTAO_DIFERENTE` | Cartão de saída diferente do de entrada     |
| `TENTATIVA_SUSPICIONA`          | Múltiplas leituras em curto intervalo       |

---

## Requisitos

### Requisitos Funcionais

| Código | Requisito                                               |
| ------ | ------------------------------------------------------- |
| RF01   | Leitura de cartões RFID via MFRC522                     |
| RF02   | Validação do UID no Firebase                            |
| RF03   | Liberação da garra apenas para cartões autorizados      |
| RF04   | Bloqueio de cartões não cadastrados                     |
| RF05   | Detecção de presença da bicicleta via sensor            |
| RF06   | Fechamento automático da garra após detecção            |
| RF07   | Salvamento do UID usado na entrada                      |
| RF08   | Liberação da saída apenas com o mesmo cartão da entrada |
| RF09   | Negação de saída com cartão diferente                   |
| RF10   | Exibição de mensagens no display LCD                    |
| RF11   | LED verde para acesso liberado                          |
| RF12   | LED vermelho para acesso negado/vaga ocupada            |
| RF13   | Sinal sonoro para sucesso e erro                        |
| RF14   | Registro de logs de entrada, saída e acesso negado      |
| RF15   | Cadastro de novos cartões via painel administrativo     |
| RF16   | Ativação/desativação de cartões cadastrados             |
| RF17   | Status da vaga em tempo real no painel                  |
| RF18   | Armazenamento de histórico de uso                       |

### Requisitos Não Funcionais

| Código | Requisito                                           |
| ------ | --------------------------------------------------- |
| RNF01  | Resposta à leitura do cartão em até 2 segundos      |
| RNF02  | Atualização do status no Firebase em até 5 segundos |
| RNF03  | Comunicação ESP32 ↔ Firebase via HTTPS              |
| RNF04  | Funcionamento local básico sem internet             |
| RNF05  | Autenticação no painel administrativo               |
| RNF06  | Apenas administradores cadastram/removam cartões    |
| RNF07  | Logs com apenas informações necessárias             |
| RNF08  | Arquitetura modular para expansão de vagas          |
| RNF09  | Manutenção simples dos componentes físicos          |
| RNF10  | Indicação visual e sonora clara                     |
| RNF11  | Trava fechada em caso de erro/falha                 |
| RNF12  | Proteção de credenciais do Firebase                 |
| RNF13  | Regras de segurança no banco de dados               |
| RNF14  | Documentação para manutenção acadêmica              |

---

## Instalação e Configuração

### Pré-requisitos

- [Arduino IDE](https://www.arduino.cc/en/software) ou [PlatformIO](https://platformio.org/)
- ESP32 Board Package instalado
- Conta no [Firebase](https://firebase.google.com/)
- Rede Wi-Fi disponível

### Passo a Passo

#### 1. Clone o Repositório

```bash
git clone https://github.com/seu-usuario/bicicletario-inteligente.git
cd bicicletario-inteligente
```

#### 2. Configure o Firebase

1. Crie um projeto no [Firebase Console](https://console.firebase.google.com/)
2. Ative o **Cloud Firestore** e o **Realtime Database**
3. Configure o **Firebase Authentication** (Email/Senha)
4. Obtenha as credenciais da API Web
5. Configure as **Regras de Segurança** do Firestore:

```
rules_version = '2';
service cloud.firestore {
  match /databases/{database}/documents {
    // Apenas administradores podem gerenciar cartões
    match /cartoesRFID/{document} {
      allow read: if request.auth != null;
      allow write: if request.auth.token.admin == true;
    }

    // ESP32 pode enviar logs
    match /logsAcesso/{document} {
      allow create: if request.auth != null;
      allow read: if request.auth != null;
      allow update, delete: if false;
    }

    // Vagas - ESP32 pode atualizar status
    match /vagas/{document} {
      allow read: if request.auth != null;
      allow write: if request.auth != null;
    }
  }
}
```

#### 3. Configure o Firmware

Edite o arquivo `firmware/config.h`:

```cpp
// Wi-Fi
const char* WIFI_SSID = "SUA_REDE_WIFI";
const char* WIFI_PASSWORD = "SUA_SENHA_WIFI";

// Firebase
const char* FIREBASE_HOST = "seu-projeto.firebaseio.com";
const char* FIREBASE_API_KEY = "SUA_API_KEY";

// Intervalo mínimo entre leituras (ms)
const unsigned long DEBOUNCE_DELAY = 3000;
```

#### 4. Instale as Bibliotecas

No Arduino IDE, instale via **Gerenciador de Bibliotecas**:

- `MFRC522` by GithubCommunity
- `ArduinoJson` by Benoit Blanchon
- `LiquidCrystal I2C` by Frank de Brabander

#### 5. Compile e Faça Upload

1. Selecione a placa: **ESP32 Dev Module**
2. Selecione a porta COM correta
3. Clique em **Upload**

#### 6. Deploy do Painel Web

```bash
cd web-dashboard
firebase login
firebase init hosting
firebase deploy
```

---

## Fluxo de Operação

### Entrada da Bicicleta

```
Usuário aproxima cartão RFID
        |
        v
ESP32 lê UID do cartão
        |
        v
Consulta Firebase: UID cadastrado e ativo?
        |
   +----+----+
   |         |
  SIM       NÃO
   |         |
   v         v
Garra abre  LED vermelho + Buzzer erro
LED verde   LCD: "ACESSO NEGADO"
LCD: "COLOQUE A BIKE"
   |         |
   v         v
Sensor detecta bike    Firebase: log ACESSO_NEGADO
   |
   v
Garra fecha automaticamente
   |
   v
Salva UID da entrada
   |
   v
Firebase: log ENTRADA_AUTORIZADA
Status vaga: OCUPADA
```

### Saída da Bicicleta

```
Usuário aproxima cartão RFID
        |
        v
ESP32 lê UID
        |
        v
UID == UID da entrada?
        |
   +----+----+
   |         |
  SIM       NÃO
   |         |
   v         v
Garra abre  LED vermelho + Buzzer erro
LCD: "RETIRE A BIKE"   LCD: "CARTAO ERRADO"
   |         |
   v         v
Sensor detecta retirada   Firebase: log SAIDA_NEGADA
   |
   v
Garra fecha
   |
   v
Firebase: log SAIDA_AUTORIZADA
Status vaga: LIVRE
```

---

## Segurança

### Princípios Adotados

O sistema foi projetado seguindo os princípios de **Security by Design**:

#### 1. Validação por UID Cadastrado

Apenas cartões previamente cadastrados no Firebase são aceitos. Cartões desconhecidos são rejeitados imediatamente.

#### 2. Vinculação Entrada-Saída

O UID do cartão usado na entrada é armazenado localmente. Para retirar a bicicleta, o mesmo UID deve ser apresentado, impedindo que um usuário retire a bike de outra pessoa.

#### 3. Falha Segura (Fail-Safe)

```
Falhou?
→ Não abre.
```

Em caso de erro, falha de internet, cartão inválido ou tentativa suspeita, a garra permanece **sempre fechada**.

#### 4. Comunicação Criptografada

Toda comunicação entre ESP32 e Firebase utiliza **HTTPS/TLS**, garantindo confidencialidade dos dados em trânsito.

#### 5. Regras de Segurança no Firebase

- Usuários comuns não podem cadastrar cartões
- ESP32 possui permissões restritas (apenas envio de eventos)
- Administradores possuem controle total
- Logs são imutáveis (não podem ser apagados)

#### 6. Proteção contra Repetição

O ESP32 implementa um **intervalo mínimo de debounce** (3 segundos) entre leituras RFID, evitando múltiplos registros acidentais ou ataques de repetição.

#### 7. Proteção Física

- Caixa fechada para o ESP32
- Leitor RFID fixado externamente
- Fios protegidos em canaletas
- Trava/garra instalada de forma resistente
- Fonte de alimentação protegida

---

## Governança e LGPD

Este projeto respeita os princípios da **Lei Geral de Proteção de Dados Pessoais (Lei nº 13.709/2018)**.

### Dados Coletados

| Dado                     | Finalidade                         |
| ------------------------ | ---------------------------------- |
| UID do cartão RFID       | Identificação e controle de acesso |
| Identificação do usuário | Vinculação do cartão ao titular    |
| Data/hora da entrada     | Registro de uso                    |
| Data/hora da saída       | Registro de uso                    |
| Vaga utilizada           | Gestão de ocupação                 |
| Eventos de acesso negado | Segurança e auditoria              |

### Dados NÃO Coletados

Para minimizar riscos de privacidade, o sistema **não coleta**:

- Localização detalhada do usuário
- Dados biométricos
- Imagens ou vídeos
- Documentos pessoais
- Dados sensíveis (saúde, religião, etc.)
- Histórico fora do contexto do bicicletário

### Boas Práticas de Privacidade

- Informar aos usuários sobre o registro de acessos
- Coletar apenas dados estritamente necessários
- Restringir acesso aos logs apenas a administradores
- Evitar exposição de UIDs em telas públicas
- Definir tempo de retenção dos logs
- Não usar dados para finalidades diferentes da gestão do bicicletário
- Permitir correção ou remoção de dados quando aplicável

---

## Escalabilidade

Embora o MVP tenha apenas uma vaga, a arquitetura foi projetada para expansão:

| Evolução                  | Descrição                                                         |
| ------------------------- | ----------------------------------------------------------------- |
| **Múltiplas vagas**       | Cada vaga com identificador próprio (`vaga_001`, `vaga_002`, ...) |
| **Múltiplos ESP32**       | Cada módulo controla uma ou mais vagas                            |
| **Aplicativo mobile**     | Consulta de disponibilidade em tempo real                         |
| **Painel administrativo** | Cadastro de usuários e cartões                                    |
| **Alertas**               | Notificações de tentativas de acesso negado                       |
| **Relatórios**            | Estatísticas de uso por dia, horário e usuário                    |
| **Reserva de vaga**       | Reserva antecipada via aplicativo                                 |
| **Integração com campus** | Vinculação do RFID ao cadastro acadêmico                          |

---

## Tecnologias e Ferramentas

| Tecnologia        | Uso                                    |
| ----------------- | -------------------------------------- |
| C/C++             | Firmware do ESP32                      |
| Arduino Framework | Plataforma de desenvolvimento          |
| ESP32             | Microcontrolador com Wi-Fi             |
| Firebase          | Backend, banco de dados e autenticação |
| JavaScript        | Painel web                             |
| HTML5/CSS3        | Interface do painel                    |

---

## Licença

Este projeto está licenciado sob a licença **MIT**.

```
MIT License

Copyright (c) 2026 [Seu Nome]

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.
```

---

## Contato

- **Autor**: Cláudio Barros, Daniela Lopes, Felipe Reis, João Brayner, José Tacyto, Thiago Mariano Lima da Silva.
- **Instituição**: Faculdade Senac.
