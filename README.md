# Bicicletario Inteligente com Controle de Acesso RFID

Sistema de controle de acesso para bicicletario utilizando ESP32, leitor RFID MFRC522, trava por servo motor, LEDs, buzzer e integracao HTTP com uma aplicacao web em Django MVT. O ambiente de deploy sera executado em containers gerenciados pelo Portainer, hospedados na AWS.

---
## Simulação no Wokwi

O protótipo inicial foi desenvolvido e testado no simulador **Wokwi**, permitindo validação completa da lógica do sistema antes da montagem física.

**Projeto no Wokwi:** [https://wokwi.com/projects/462387775512093697](https://wokwi.com/projects/462387775512093697)

--- 
## Indice

- [Visao Geral](#visao-geral)
- [Arquitetura da Solucao](#arquitetura-da-solucao)
- [ESP32 e Componentes](#esp32-e-componentes)
- [Esquema de Ligacao](#esquema-de-ligacao)
- [Firmware](#firmware)
- [Backend e Frontend](#backend-e-frontend)
- [Banco de Dados](#banco-de-dados)
- [Requisitos](#requisitos)
- [Instalacao e Configuracao](#instalacao-e-configuracao)
- [Fluxo de Operacao](#fluxo-de-operacao)
- [Seguranca](#seguranca)
- [Governanca e LGPD](#governanca-e-lgpd)
- [Escalabilidade](#escalabilidade)
- [Tecnologias e Ferramentas](#tecnologias-e-ferramentas)
- [Licenca](#licenca)
- [Contato](#contato)

---

## Visao Geral

O Bicicletario Inteligente e um sistema de controle de acesso automatizado que utiliza identificacao por RFID para liberar ou bloquear uma trava fisica. A ESP32 le o UID do cartao, envia a leitura para a API Django e executa a resposta recebida.

### Funcionamento Basico

1. O usuario aproxima um cartao RFID do leitor MFRC522.
2. A ESP32 le o UID e envia uma requisicao HTTP para a API.
3. O backend Django valida o UID e retorna um codigo de resposta.
4. A ESP32 libera a trava, registra uma atualizacao ou nega o acesso conforme o codigo.
5. LEDs e buzzer informam o resultado da operacao.
6. A trava fecha automaticamente apos o tempo configurado ou quando a mesma tag for lida novamente.

### Principais Caracteristicas

- Controle de acesso por RFID.
- Validacao do UID em API Django.
- Firmware em C/C++ com Arduino Framework.
- Comunicacao via Wi-Fi e HTTP/HTTPS.
- Indicacao visual com LED verde e LED vermelho.
- Indicacao sonora com buzzer.
- Servo motor para abertura e fechamento da trava.
- Painel web administrativo em Django MVT.
- Deploy em containers com Portainer.
- Infraestrutura hospedada na AWS.
- Principios de Security by Design e conformidade com LGPD.

---

## Arquitetura da Solucao

```text
+-------------------------------+
|        Usuario / Ciclista      |
|        Cartao RFID             |
+---------------+---------------+
                |
                v
+-------------------------------+
|          Borda / IoT           |
| ESP32                          |
| Leitor RFID MFRC522            |
| Servo/trava                    |
| LED verde / LED vermelho       |
| Buzzer                         |
+---------------+---------------+
                |
                | Wi-Fi + HTTP/HTTPS
                |
                v
+-------------------------------+
|        Backend Django          |
| Views, Models, Templates       |
| API de leitura RFID            |
| Regras de acesso               |
| Registro de logs               |
+---------------+---------------+
                |
                v
+-------------------------------+
|        Banco de Dados          |
| Usuarios                       |
| Cartoes RFID                   |
| Vagas / dispositivos           |
| Historico de acessos           |
+---------------+---------------+
                |
                v
+-------------------------------+
|     Infraestrutura AWS         |
| Containers gerenciados         |
| pelo Portainer                 |
+-------------------------------+
```

---

## ESP32 e Componentes

### Componentes Utilizados

| Componente       | Modelo / Tipo             | Funcao                                |
| ---------------- | ------------------------- | ------------------------------------- |
| Microcontrolador | ESP32 DevKit              | Processamento principal e Wi-Fi       |
| Leitor RFID      | MFRC522                   | Leitura de cartoes/tags RFID          |
| Cartoes RFID     | ISO/IEC 14443-A           | Identificacao dos usuarios            |
| Atuador          | Servo motor               | Abertura e fechamento da trava        |
| LED Verde        | 5mm                       | Acesso liberado / sistema aberto      |
| LED Vermelho     | 5mm                       | Acesso negado / sistema fechado       |
| Buzzer           | Piezoeletrico passivo     | Sinais sonoros de sucesso e erro      |
| Fonte            | 5V com corrente adequada  | Alimentacao da ESP32 e dos atuadores  |

### Comportamento dos Indicadores

| Situacao                      | LED Verde | LED Vermelho | Buzzer                         |
| ----------------------------- | --------- | ------------ | ------------------------------ |
| Sistema fechado               | Apagado   | Aceso        | Desligado                      |
| Conectando ao Wi-Fi           | Piscando  | Piscando     | Desligado                      |
| Acesso autorizado             | Aceso     | Apagado      | 1 bip curto                    |
| Cadastro/atualizacao realizada| Aceso     | Aceso        | 2 bips medios                  |
| Acesso negado                 | Apagado   | Piscando     | 3 bips curtos                  |
| Alarme por tentativas negadas | Conforme estado | Conforme estado | Alternando por tempo limitado |

---

## Esquema de Ligacao

### Pinagem ESP32 x MFRC522

| MFRC522  | ESP32   | Descricao           |
| -------- | ------- | ------------------- |
| SDA / SS | GPIO 5  | Chip Select SPI     |
| SCK      | GPIO 18 | Clock SPI           |
| MOSI     | GPIO 23 | Master Out Slave In |
| MISO     | GPIO 19 | Master In Slave Out |
| RST      | GPIO 22 | Reset               |
| GND      | GND     | Terra               |
| 3.3V     | 3.3V    | Alimentacao         |

### Outras Conexoes

| Componente   | Pino ESP32 | Observacao                         |
| ------------ | ---------- | ---------------------------------- |
| Servo/trava  | GPIO 4     | PWM do servo                       |
| LED Verde    | GPIO 33    | Usar resistor adequado             |
| LED Vermelho | GPIO 26    | Usar resistor adequado             |
| Buzzer       | GPIO 25    | PWM no canal configurado no firmware |

> Atencao: o MFRC522 opera em 3.3V. Nao conecte o modulo RFID diretamente em 5V.

---

## Firmware

O firmware da ESP32 esta em `src/main.cpp` e usa Arduino Framework.

### Bibliotecas Utilizadas

```cpp
#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "secrets.h"
```

### Configuracoes Principais

| Item                 | Valor atual |
| -------------------- | ----------- |
| Servo fechado        | 60 graus    |
| Servo aberto         | 0 graus     |
| Tempo aberto         | 10 segundos |
| Endpoint da API      | `/api/rfid/scan` |
| Timeout HTTP         | 5000 ms     |
| Frequencia do buzzer | 2000 Hz     |

### Respostas Esperadas da API

A API deve retornar um JSON com o campo `codigo`:

```json
{
  "codigo": 1
}
```

| Codigo | Significado                         | Acao da ESP32                         |
| ------ | ----------------------------------- | ------------------------------------- |
| `1`    | Acesso liberado                     | Abre a trava e acende o LED verde     |
| `2`    | Cadastro ou atualizacao realizada   | Acende os dois LEDs e emite 2 bips    |
| `3`    | Acesso negado                       | Pisca LED vermelho e emite erro       |

### Segredos do Firmware

As credenciais nao devem ser versionadas. O projeto usa `.env` e o script `scripts/generate_secrets_header.py` para gerar o arquivo `secrets.h` usado pelo firmware.

Variaveis esperadas:

```env
WIFI_SSID=SUA_REDE_WIFI
WIFI_PASSWORD=SUA_SENHA_WIFI
API_BASE_URL=https://sua-api.com
API_KEY=SUA_CHAVE_DE_API
```

---

## Backend e Frontend

Nao sera utilizado Firebase. O backend e o frontend serao desenvolvidos com Django MVT:

- **Model**: usuarios, cartoes RFID, vagas/dispositivos e logs de acesso.
- **View**: regras de negocio, validacao de UID, painel administrativo e endpoint da ESP32.
- **Template**: telas HTML renderizadas pelo Django para administracao e consulta.

### Responsabilidades do Django

| Area               | Responsabilidade                              |
| ------------------ | --------------------------------------------- |
| API RFID           | Receber UID da ESP32 e retornar `codigo`      |
| Administracao      | Cadastro de usuarios e cartoes RFID           |
| Controle de acesso | Validar cartoes ativos e regras do sistema    |
| Logs               | Registrar acessos liberados, negados e erros  |
| Dashboard          | Exibir historico e status do bicicletario     |
| Autenticacao       | Controlar acesso ao painel administrativo     |

### Endpoint da ESP32

```http
POST /api/rfid/scan
Content-Type: application/json
X-API-Key: SUA_CHAVE_DE_API
```

Corpo enviado pela ESP32:

```json
{
  "uid": "01 02 03 04"
}
```

Resposta esperada:

```json
{
  "codigo": 1
}
```

---

## Banco de Dados

A modelagem sera feita no banco utilizado pela aplicacao Django. Em producao na AWS, recomenda-se usar um banco relacional gerenciado ou containerizado conforme a decisao de infraestrutura do projeto.

### Tabelas / Models Sugeridos

#### `Usuario`

```json
{
  "id": 1,
  "nome": "Felipe Reis",
  "email": "felipe@email.com",
  "matricula": "20240001",
  "ativo": true,
  "criado_em": "2026-04-26T10:00:00"
}
```

#### `CartaoRFID`

```json
{
  "id": 1,
  "uid": "01 02 03 04",
  "usuario_id": 1,
  "apelido": "Cartao Azul",
  "ativo": true,
  "criado_em": "2026-04-26T10:00:00"
}
```

#### `Vaga`

```json
{
  "id": 1,
  "codigo": "vaga_001",
  "status": "LIVRE",
  "uid_cartao_atual": null,
  "ultima_atualizacao": "2026-04-26T10:00:00"
}
```

#### `LogAcesso`

```json
{
  "id": 1,
  "uid_cartao": "01 02 03 04",
  "usuario_id": 1,
  "vaga_id": 1,
  "tipo_evento": "ACESSO_LIBERADO",
  "resultado": "SUCESSO",
  "criado_em": "2026-04-26T10:15:00"
}
```

### Eventos Registrados

| Evento                 | Descricao                              |
| ---------------------- | -------------------------------------- |
| `ACESSO_LIBERADO`      | Cartao valido e trava aberta           |
| `CADASTRO_REALIZADO`   | Novo cartao cadastrado/atualizado      |
| `ACESSO_NEGADO`        | Cartao nao autorizado                  |
| `API_INDISPONIVEL`     | Falha ao consultar o backend           |
| `TENTATIVA_SUSPEITA`   | Multiplas negacoes consecutivas        |

---

## Requisitos

### Requisitos Funcionais

| Codigo | Requisito                                           |
| ------ | --------------------------------------------------- |
| RF01   | Ler cartoes RFID via MFRC522                        |
| RF02   | Enviar UID para API Django                          |
| RF03   | Liberar a trava apenas para cartoes autorizados     |
| RF04   | Bloquear cartoes nao cadastrados ou inativos        |
| RF05   | Emitir sinal visual por LED verde e vermelho        |
| RF06   | Emitir sinal sonoro por buzzer                      |
| RF07   | Fechar a trava automaticamente apos timeout         |
| RF08   | Permitir cadastro de cartoes pelo painel Django     |
| RF09   | Registrar logs de acessos e tentativas negadas      |
| RF10   | Proteger o endpoint da ESP32 com chave de API       |
| RF11   | Exibir historico e status no painel administrativo  |

### Requisitos Nao Funcionais

| Codigo | Requisito                                             |
| ------ | ----------------------------------------------------- |
| RNF01  | Responder a leitura do cartao em tempo adequado       |
| RNF02  | Usar HTTPS em producao                                |
| RNF03  | Manter credenciais fora do codigo-fonte               |
| RNF04  | Manter a trava fechada em caso de erro                |
| RNF05  | Restringir painel administrativo a usuarios autenticados |
| RNF06  | Registrar apenas dados necessarios para auditoria     |
| RNF07  | Permitir deploy em containers                         |
| RNF08  | Permitir hospedagem em AWS                            |
| RNF09  | Facilitar manutencao dos componentes fisicos          |

---

## Instalacao e Configuracao

### Pre-requisitos

- Arduino IDE ou PlatformIO.
- ESP32 Board Package instalado.
- Bibliotecas Arduino usadas pelo firmware.
- Python para gerar `secrets.h`.
- Aplicacao Django configurada.
- Ambiente AWS para producao.
- Portainer para gerenciamento dos containers.
- Rede Wi-Fi disponivel para a ESP32.

### Configuracao do Firmware

1. Configure o arquivo `.env` com Wi-Fi, URL da API e chave da API.
2. Execute `scripts/generate_secrets_header.py` para gerar `secrets.h`.
3. Compile o firmware.
4. Faca upload para a ESP32.
5. Abra o monitor serial para acompanhar conexao Wi-Fi, UID lido e respostas da API.

### Configuracao do Django

1. Configure as variaveis de ambiente da aplicacao.
2. Aplique as migrations do banco de dados.
3. Crie um superusuario administrativo.
4. Cadastre usuarios e cartoes RFID.
5. Disponibilize o endpoint `/api/rfid/scan`.
6. Configure a validacao do cabecalho `X-API-Key`.

### Deploy com Portainer e AWS

1. Provisionar a infraestrutura na AWS.
2. Configurar Docker no servidor.
3. Instalar e acessar o Portainer.
4. Criar a stack da aplicacao Django, banco de dados e servicos auxiliares.
5. Configurar variaveis de ambiente, volumes e rede.
6. Publicar a aplicacao com HTTPS.
7. Atualizar `API_BASE_URL` da ESP32 com a URL de producao.

---

## Fluxo de Operacao

### Acesso Liberado

```text
Usuario aproxima cartao RFID
        |
        v
ESP32 le UID
        |
        v
POST /api/rfid/scan
        |
        v
Django retorna codigo 1
        |
        v
Servo abre a trava
LED verde acende
Buzzer emite 1 bip
        |
        v
Trava fecha apos timeout ou releitura da mesma tag
```

### Cadastro ou Atualizacao

```text
Usuario aproxima cartao RFID
        |
        v
ESP32 envia UID para a API
        |
        v
Django retorna codigo 2
        |
        v
LED verde e vermelho acendem
Buzzer emite 2 bips
Trava permanece fechada
```

### Acesso Negado

```text
Usuario aproxima cartao RFID
        |
        v
ESP32 envia UID para a API
        |
        v
Django retorna codigo 3
        |
        v
LED vermelho pisca
Buzzer emite 3 bips
Trava permanece fechada
```

---

## Seguranca

### Principios Adotados

#### 1. Validacao por UID Cadastrado

Apenas cartoes previamente cadastrados e ativos no Django devem receber autorizacao de acesso.

#### 2. Falha Segura

Em caso de erro, falha de internet, resposta invalida da API ou cartao nao autorizado, a trava permanece fechada.

#### 3. Comunicacao Protegida

Em producao, a comunicacao entre ESP32 e backend deve usar HTTPS/TLS.

#### 4. Chave de API da ESP32

A ESP32 envia o cabecalho `X-API-Key` para autenticar chamadas ao endpoint RFID. Essa chave deve ser armazenada como segredo e nunca versionada.

#### 5. Painel Administrativo Protegido

O painel Django deve exigir login e permissao adequada para cadastro, edicao e remocao de cartoes.

#### 6. Protecao Fisica

- Caixa fechada para a ESP32.
- Leitor RFID fixado externamente.
- Fios protegidos.
- Trava instalada de forma resistente.
- Fonte de alimentacao adequada ao consumo do servo.

---

## Governanca e LGPD

Este projeto deve respeitar os principios da Lei Geral de Protecao de Dados Pessoais (Lei no 13.709/2018).

### Dados Coletados

| Dado                     | Finalidade                         |
| ------------------------ | ---------------------------------- |
| UID do cartao RFID       | Identificacao e controle de acesso |
| Identificacao do usuario | Vinculacao do cartao ao titular    |
| Data/hora do evento      | Registro de uso e auditoria        |
| Resultado do acesso      | Seguranca e rastreabilidade        |

### Dados Nao Coletados

- Localizacao detalhada do usuario.
- Dados biometricos.
- Imagens ou videos.
- Documentos pessoais desnecessarios.
- Dados sensiveis fora do contexto do bicicletario.

### Boas Praticas

- Coletar apenas dados necessarios.
- Restringir acesso aos logs.
- Evitar exposicao publica de UIDs.
- Definir tempo de retencao dos registros.
- Permitir correcao ou remocao de dados quando aplicavel.

---

## Escalabilidade

| Evolucao                  | Descricao                                      |
| ------------------------- | ---------------------------------------------- |
| Multiplas vagas           | Cada vaga com identificador proprio            |
| Multiplas ESP32           | Cada modulo controla uma ou mais travas        |
| Dashboard administrativo  | Consulta de historico, usuarios e cartoes      |
| Alertas                   | Notificacoes para tentativas negadas           |
| Relatorios                | Estatisticas de uso por periodo                |
| Deploy em containers      | Atualizacao e manutencao via Portainer         |
| Infraestrutura AWS        | Hospedagem escalavel para aplicacao e banco    |

---

## Tecnologias e Ferramentas

| Tecnologia / Ferramenta | Uso                                  |
| ----------------------- | ------------------------------------ |
| C/C++                   | Firmware da ESP32                    |
| Arduino Framework       | Desenvolvimento do firmware          |
| ESP32                   | Microcontrolador com Wi-Fi           |
| MFRC522                 | Leitor RFID                          |
| Django MVT              | Backend, frontend e painel web       |
| Banco relacional        | Persistencia dos dados do sistema    |
| Docker                  | Containerizacao da aplicacao         |
| Portainer               | Gerenciamento dos containers         |
| AWS                     | Hospedagem da infraestrutura         |

---

## Licenca

Este projeto esta licenciado sob a licenca MIT.

---

## Contato

- **Autores**: Claudio Barros, Daniela Lopes, Felipe Reis, Joao Brayner, Jose Tacyto, Thiago Mariano Lima da Silva.
- **Instituicao**: Faculdade Senac.
ng a copy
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
