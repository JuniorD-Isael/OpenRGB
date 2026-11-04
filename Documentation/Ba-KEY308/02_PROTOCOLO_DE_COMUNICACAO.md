# 02 — Protocolo de Comunicação e Estrutura de Pacotes

Este documento define a especificação binária completa do protocolo de comunicação utilizado pelo microcontrolador **TK51G** no teclado **Ba-KEY308**, operando via HID Feature Reports.

---

## 1. Estrutura Canônica do Feature Report (65 Bytes)

Todas as requisições e respostas trocadas pela Interface 3 (`MI_03`) possuem o tamanho rígido e fixo de **65 bytes**. O primeiro byte é o Report ID (`0x00`), seguido por 64 bytes de controle e carga útil (*payload*).

```text
Offset  00   01   02   03   04   05   06   07 ................................ 64
      +----+----+----+----+----+----+----+----+--------------------------------+
Campo | RID| TGT| LEN| CLS| CMD| PRF| SUB| PAYLOAD (Dados específicos)        |
      +----+----+----+----+----+----+----+----+--------------------------------+
```

### Detalhamento dos Campos do Cabeçalho (Bytes 0 a 6)

| Byte | Nome do Campo | Direção | Descrição e Valores Aceitos |
|:---:|---|:---:|---|
| **0** | **Report ID** | Envio / Recepção | Sempre `0x00`. Exigência da especificação HID USB para Feature Reports. |
| **1** | **Target Dev / Status** | **Envio** | Identificador do destinatário:<br>• `0x00`: Cabo USB ou Registradores locais do Dongle.<br>• `0x10`: Teclado sem fio via rádio 2.4GHz. |
| | | **Recepção** | Código de status da resposta do dispositivo:<br>• `0x02` (`CMD_S_READY`): Sucesso / Comando processado.<br>• `0x01` (`CMD_S_BUSY`): Dispositivo ocupado.<br>• `0x00` (`CMD_S_ERR`): Erro de sintaxe ou comando inválido.<br>• `0x16` (`STATUS_SLEEP_RETRY`): Teclado dormindo / sem resposta RF. |
| **2** | **Payload Length** | Envio / Recepção | Comprimento em bytes dos dados úteis contidos no payload (iniciando no Byte 7). Exemplo: `51` (`0x33`) para linhas de iluminação. |
| **3** | **Class ID** | Envio / Recepção | Classe funcional do comando (ver tabela de Classes abaixo). |
| **4** | **Command ID** | Envio / Recepção | Operação específica dentro da classe (ver tabela de Comandos). |
| **5** | **Profile ID** | Envio / Recepção | Índice do perfil de hardware ativo. Padrão: `0x01` (`DEFAULT_PROFILE_ID`). |
| **6** | **Sub-Command / Reserved** | Envio / Recepção | Sub-opção ou campo reservado. Sempre `0x00` na maioria dos comandos. |
| **7..64** | **Payload** | Envio / Recepção | Até 58 bytes contendo parâmetros, cores RGB ou dados de telemetria. |

---

## 2. Mapa de Classes Funcionais (`Class ID` — Byte 3)

| Class ID | Nome | Descrição |
|:---:|---|---|
| `0x00` | **System / Telemetry** | Comandos de diagnóstico de baixo nível e status RF do rádio. |
| `0x01` | **Base / Hardware** | Informações gerais de versão de firmware e inicialização. |
| `0x03` | **Lighting** | Controle de matriz RGB, faixas laterais, brilho e animações. |
| `0x05` | **Profile** | Seleção e consulta do perfil de usuário ativo na memória do teclado. |
| `0x07` | **Power** | Consulta de nível de bateria, status de carga e timeout de sleep. |
| `0x0C` | **Memory Access** | Leitura e escrita direta em blocos de memória interna/EEPROM. |

---

## 3. Comandos Mais Utilizados (`Command ID` — Byte 4)

### A. Classe de Iluminação (`Class ID = 0x03`)

| CMD ID | Nome | Descrição | Payload (Bytes 7..) |
|:---:|---|---|---|
| `0x04` | **StreamFrame** | **Streaming direto por software (sem gravação na Flash)**. | Linha RGB: Região (`0x01`), Latch (`0x01`/`0x81`), Linha (`0..5`), Colunas (`0..14`), 45 bytes RGB. |
| `0x02` | **SetEffect** | Seleciona um modo de efeito de firmware integrado. | Região (`0x01`), Modo de Efeito (`0..13`), Velocidade, Brilho, Cor. |
| `0x03` | **SetBrightness** | Ajusta o nível de brilho da região indicada. | Região (`0x01`), Nível (`0..100`). |
| `0x08` | **SaveToFlash** | **Grava o perfil ativo permanentemente na memória Flash**. | Região (`0x01`), Sub-bloco (`0x00`). |
| `0x82` | **GetEffect** | Lê as configurações do efeito de iluminação ativo. | Resposta contém modo, brilho, velocidade e paleta. |

> [!CAUTION]
> **PERIGO DE DESGASTE DE FLASH**: O comando `0x08` (`SaveToFlash`) escreve na memória flash SPI onboard do microcontrolador (cuja vida útil típica é de 10.000 a 100.000 ciclos de escrita). **JAMAIS** execute o comando `0x08` dentro de loops de animação ou após cada envio de quadro RGB! O modo de streaming por software (`CMD 0x04`) altera apenas os buffers voláteis de PWM na RAM e não degrada a vida útil do hardware.

### B. Classe de Energia (`Class ID = 0x07`)

| CMD ID | Nome | Descrição | Payload de Resposta (Bytes 7..) |
|:---:|---|---|---|
| `0x80` | **GetBattery** | Consulta a telemetria de bateria e carga. | Byte 7: Status de Carga (`0x01` carregando, `0x00` bateria).<br>Byte 8: Nível percentual da bateria (`0` a `100%`). |
| `0x02` | **SetSleepTimeout** | Configura o tempo de inatividade para dormir. | Byte 7: Timeout em minutos (`1` a `30`). |
| `0x82` | **GetSleepTimeout** | Lê o tempo de inatividade configurado. | Byte 7: Timeout configurado em minutos. |

### C. Classe de Perfil (`Class ID = 0x05`)

| CMD ID | Nome | Descrição | Parâmetros |
|:---:|---|---|---|
| `0x03` | **SetActive** | Alterna o perfil de hardware ativo. | `report[5]` recebe o ID do perfil (`0x01`, `0x02`, `0x03`). |
| `0x83` | **GetActive** | Consulta qual perfil está ativo. | Retorna o ID ativo no byte 5 da resposta. |

### D. Classe de Sistema e Rádio (`Class ID = 0x00`)

| CMD ID | Nome | Descrição | Parâmetros |
|:---:|---|---|---|
| `0xA0` | **GetWirelessStatus** | Consulta o status RF do Dongle USB. | Requisição enviada com Target `0x00`. Resposta decodifica estado do link e PID emparelhado. |

---

## 4. Dumps Hexadecimais de Pacotes Reais

### 1. Pacote de Consulta de Status RF ao Dongle (`CMD 0xA0`)
Enviado periodicamente ao Dongle (Target `0x00`) para verificar se o teclado está acordado ou dormindo:

**Requisição (Host &rarr; Dongle)**:
```hex
00 00 06 00 A0 00 00 00 00 00 00 00 00 00 00 00 ... (total 65 bytes zerados)
```
- `[0]`: `00` (Report ID)
- `[1]`: `00` (Target: Dongle local)
- `[2]`: `06` (Length)
- `[3]`: `00` (Class: System)
- `[4]`: `A0` (Command: GetWirelessStatus)

**Resposta (Dongle &rarr; Host)**:
```hex
00 02 04 00 A0 00 00 01 01 01 30 00 00 00 00 00 ...
```
- `[1] = 02`: Pronto (`CMD_S_READY`)
- `[7] = 01`: Dispositivos emparelhados presentes (>= 1)
- `[8] = 01`: Link RF **ATIVO / ACORDADO** (`00` = dormindo ou desligado)
- `[9..10] = 01 30`: PID cabeado emparelhado (`0x0130` big-endian)

---

### 2. Pacote de Linha de Iluminação (`StreamFrame` — CMD `0x04`)
Exemplo enviando a Linha 5 (com a flag `0x81` de latch) para o teclado sem fio (Target `0x10`):

```hex
00 10 33 03 04 01 00 01 81 05 00 0E [45 bytes de dados RGB: R1 G1 B1 R2 G2 B2 ...] 00 00 00 ...
```
- `[0] = 00`: Report ID
- `[1] = 10`: Target: Teclado sem fio via rádio 2.4GHz
- `[2] = 33`: Comprimento do payload (51 bytes decimais: 6 de controle + 45 de cor)
- `[3] = 03`: Classe Lighting
- `[4] = 04`: Comando StreamFrame
- `[5] = 01`: Profile ID 1
- `[6] = 00`: Sub-command
- `[7] = 01`: Região 1 (Matriz principal do teclado)
- `[8] = 81`: **Flag de Latch** (`0x81` dispara a exibição na linha 5; `0x01` acumula nas linhas 0..4)
- `[9] = 05`: Linha 5
- `[10] = 00`: Coluna inicial (0)
- `[11] = 0E`: Coluna final (14, total de 15 colunas)
- `[12..56]`: 15 tripletos RGB (15 * 3 = 45 bytes)
