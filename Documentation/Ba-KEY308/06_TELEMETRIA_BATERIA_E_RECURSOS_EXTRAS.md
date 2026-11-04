# 06 — Telemetria de Bateria, Faixas Laterais e Recursos Extras

Este documento descreve os recursos complementares do hardware do **Ba-KEY308**, incluindo a telemetria de bateria, controle das faixas de LED laterais, timeout de sleep e modos integrados de firmware.

---

## 1. Telemetria de Nível de Bateria (CMD `0x80`)

O microcontrolador possui um canal ADC para medição da tensão da bateria de Íons de Lítio (3,7V) e circuito de monitoramento de carga.

### Formato da Requisição
Enviado pela Classe de Energia (`Class ID = 0x07`):

```c
report[0] = 0x00;        /* Report ID */
report[1] = target_dev;  /* 0x00 (Cabo) ou 0x10 (Dongle) */
report[2] = 0x02;        /* Comprimento do payload */
report[3] = 0x07;        /* Class ID: Power */
report[4] = 0x80;        /* Command ID: GetBattery */
report[5] = 0x01;        /* Profile ID */
report[6] = 0x00;        /* Sub-command */
```

### Decodificação da Resposta (65 Bytes)
Ao ler a resposta com `hid_get_feature_report`:

| Byte | Campo | Valores / Interpretação |
|:---:|---|---|
| **`resp[1]`** | Status | `0x02` (`CMD_S_READY` — leitura válida). |
| **`resp[3]`** | Class ID | `0x07` (Power). |
| **`resp[4]`** | Command ID | `0x80` (GetBattery). |
| **`resp[7]`** | **Status do Carregador** | • **`0x01`**: Cabo conectado, carregando bateria.<br>• **`0x00`**: Operando na bateria (descarregando). |
| **`resp[8]`** | **Percentual de Carga** | Inteiro de **`0` a `100`** representando a porcentagem de carga da bateria. |

---

## 2. Faixas Luminosas Laterais (Região `0x04`)

Além dos 82 LEDs sob as teclas, o gabinete do Ba-KEY308 possui duas barras difusoras de acrílico translúcido nas laterais esquerda e direita. No protocolo **TK51G**, essa área é tratada como **Região `0x04`** (`REGION_LIGHT_STRIP`), independente da matriz principal (Região `0x01`).

### Modos Suportados pelas Faixas Laterais
- `0x00`: Desligado (*Off*)
- `0x01`: Cor Estática (*Static*)
- `0x02`: Respiração (*Breathing*)

### Construção do Pacote de Controle Lateral (CMD `0x02`)
Enviado via Classe de Iluminação (`Class ID = 0x03`):

```c
unsigned char payload[8];
payload[0] = 0x04;       /* Region ID: 0x04 = Faixas Laterais */
payload[1] = mode;       /* 0x00 (Off), 0x01 (Static), 0x02 (Breathing) */
payload[2] = 0x00;       /* Reservado */
payload[3] = speed;      /* Velocidade do efeito (1 a 5) */
payload[4] = (mode == 0x00) ? 0x00 : 0x01; /* Quantidade de cores (1 ou 0) */
payload[5] = red;        /* Componente R (0..255) */
payload[6] = green;      /* Componente G (0..255) */
payload[7] = blue;       /* Componente B (0..255) */

report[0] = 0x00;
report[1] = target_dev;  /* 0x00 (Cabo) ou 0x10 (Dongle) */
report[2] = (mode == 0x00) ? 5 : 8; /* Comprimento do payload */
report[3] = 0x03;        /* Class ID: Lighting */
report[4] = 0x02;        /* Command ID: SetEffect */
report[5] = 0x01;        /* Profile ID */
report[6] = 0x00;
std::memcpy(&report[7], payload, report[2]);
```

---

## 3. Configuração do Tempo de Inatividade (*Sleep Timeout*)

O tempo padrão para o teclado entrar em modo de economia de energia no modo sem fio é de **3 minutos**. Esse valor pode ser alterado através da Classe `0x07` (Power).

- **Comando de Escrita (`CMD 0x02`)**:
  - `report[3] = 0x07;`
  - `report[4] = 0x02;`
  - `report[7] = timeout_minutos;` (Valores aceitos pelo firmware: `1` a `30` minutos).
- **Comando de Leitura (`CMD 0x82`)**:
  - `report[3] = 0x07;`
  - `report[4] = 0x82;`
  - Resposta devolve o tempo configurado em minutos no byte `resp[7]`.

---

## 4. Efeitos de Firmware Integrados vs Streaming Direto

O microcontrolador possui rotinas internas para animações independentes de computador:

| Código do Modo | Nome Oficial | Descrição |
|:---:|---|---|
| `0x00` | Off | Todos os LEDs desligados. |
| `0x01` | Static | Iluminação sólida de uma cor. |
| `0x02` | Breathing | Efeito pulsar suave. |
| `0x05` | Wave | Onda arco-íris percorrendo o teclado. |
| `0x0D` | CustomFrame1 | Perfil estático personalizado salvo na memória Flash onboard. |

### Por que optar pelo Streaming Direto (Direct Mode)?
1. **Sincronização com o Ecossistema do PC**: Os efeitos internos do firmware rodam descompassados com a placa-mãe, memória RAM e placa de vídeo. Usando o streaming (`CMD 0x04`), ferramentas como o OpenRGB podem criar efeitos sincronizados (onda, áudio visualizer, ambilight) em todos os dispositivos da máquina.
2. **Sem Desgaste de Memória**: O streaming direto grava apenas no buffer volátil de PWM (RAM). Trocar modos internos pode acionar rotinas internas de persistência que degradam a Flash.
3. **Liberdade Total de Cor**: O modo direto permite escolher 16,8 milhões de cores para qualquer uma das 82 teclas de forma independente.
