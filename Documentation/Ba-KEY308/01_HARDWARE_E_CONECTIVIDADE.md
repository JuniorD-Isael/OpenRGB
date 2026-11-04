# 01 — Hardware, Identificação USB e Conectividade

Este documento detalha o hardware, identificadores USB, interfaces do dispositivo e diferenças fundamentais entre os modos de operação com fio e sem fio do **Ba-KEY308**.

---

## 1. Identificadores de Hardware (USB VID/PID)

O dispositivo se apresenta ao sistema operacional sob dois identificadores principais de produto (PID), mantendo o mesmo Vendor ID (VID):

| Parâmetro | Modo Cabeado (Cabo USB-C) | Modo Sem Fio (Dongle USB 2.4GHz) |
|---|---|---|
| **Vendor ID (VID)** | `0x260D` | `0x260D` |
| **Product ID (PID)** | `0x0130` | `0x0042` |
| **Nome USB (iProduct)** | `Ba-KEY308` | `2.4G Wireless Device` |
| **Plataforma OEM** | Dareu / TK51G (`TK51G_0130`) | Receptor USB TK51G Dongle |
| **Alvo no Pacote (`Target Dev`)** | `0x00` | `0x10` (teclado) / `0x00` (dongle RAM) |

> [!IMPORTANT]
> Quando o teclado está conectado via rádio 2.4GHz, o computador comunica-se diretamente com o **Dongle (PID `0x0042`)**. Para que o microcontrolador interno do teclado processe os comandos de iluminação e configuração via rádio, o campo de roteamento `Target Device` no byte 1 do pacote HID deve ser **obrigatoriamente `0x10`**. No modo cabo, esse campo deve ser **`0x00`**.

---

## 2. Estrutura de Interfaces HID do Dispositivo

Tanto no modo cabo quanto no dongle, o hardware expõe uma configuração USB Composta (*Composite Device*) com 4 interfaces distintas (`MI_00` a `MI_03`):

| Interface | Tipo HID | Finalidade | Endpoint / Uso |
|:---:|---|---|---|
| **`MI_00`** | Teclado Padrão | Digitação normal (Boot Protocol / 6KRO) | IN Interrupt (Endpoint 1) |
| **`MI_01`** | Mouse / Sistema | Teclas de sistema e controle de ponteiro | IN Interrupt (Endpoint 2) |
| **`MI_02`** | Consumer Control | Teclas multimídia e o **Knob de Volume** | IN Interrupt (Endpoint 3) |
| **`MI_03`** | **Vendor-Defined** | **Canal de Controle, Iluminação e Telemetria** | **Feature Reports / Endpoint 4** |

### Endpoint de Controle de Engenharia (`MI_03`)
- Toda comunicação de software customizado (OpenRGB, configuradores, scripts de diagnóstico) opera **exclusivamente na Interface 3 (`MI_03`)**.
- As trocas de dados ocorrem via **HID Feature Reports** de 65 bytes (Report ID `0x00` + 64 bytes de payload).
- As chamadas nativas utilizadas no Windows/Linux são:
  - `hid_send_feature_report(dev, buffer, 65)`
  - `hid_get_feature_report(dev, buffer, 65)`

---

## 3. Modos de Conectividade e Comportamento de Energia

### A. Modo USB Cabeado (Type-C) — PID `0x0130`
- **Alimentação**: Barramento USB (VBUS 5V).
- **Roteamento de Pacote**: `report[1] = 0x00`.
- **Comportamento de Sleep**: **O teclado NUNCA dorme quando conectado via cabo USB**. Os LEDs e o processador permanecem permanentemente ligados e responsivos. Não há necessidade de monitoramento de link RF nem de threads de despertar neste modo.
- **Taxa de Atualização de Iluminação**: O barramento USB direto aceita taxas elevadas (acima de 60 FPS), com latência mínima.

### B. Modo Sem Fio 2.4GHz (Dongle USB) — PID `0x0042`
- **Alimentação**: Bateria interna de Íons de Lítio (3,7V).
- **Roteamento de Pacote**: 
  - Comandos para o teclado (RGB, efeitos, brilho): `report[1] = 0x10`.
  - Comandos de status do próprio dongle (CMD `0xA0`): `report[1] = 0x00`.
- **Comportamento Nativo de Sleep**:
  - Após **exatos ~3 minutos (180 segundos)** sem pressionamento de teclas, o teclado desliga todos os LEDs e entra em modo de sono profundo (*Deep Sleep*).
  - O rádio do teclado para de responder a transmissões contínuas para preservar a bateria.
  - A sondagem periódica da RAM do dongle através do comando `0xA0` **NÃO impede que o teclado durma** (pois a leitura ocorre apenas entre o Host PC e o microcontrolador do dongle, sem gerar tráfego de rádio desnecessário).
- **Taxa de Atualização Recomendada**: Limite de segurança de **~33 FPS** (intervalo de no mínimo **30 ms** entre quadros completos) para evitar perda de pacotes por congestionamento do rádio 2.4GHz.

### C. Modo Bluetooth 5.0 (BLE)
- Selecionado através da chave física no painel inferior do teclado (`BT`).
- Utiliza a pilha HID padrão do sistema operacional sobre GATT.
- Devido à alta latência e largura de banda restrita do Bluetooth Low Energy, o streaming contínuo de quadros RGB por software (Direct Streaming) não é recomendado neste modo, devendo-se utilizar os perfis internos do teclado.

---

## 4. O Knob Rotativo e Controles Físicos

O teclado possui um codificador rotativo infinito (*Rotary Encoder*) localizado no canto superior direito do gabinete, acompanhado de um botão de clique (*Push Button*):
- **Giro Horário**: Envia evento HID Consumer Control `Volume Increment` (`0x00E9`) na Interface 2 (`MI_02`).
- **Giro Anti-horário**: Envia evento HID Consumer Control `Volume Decrement` (`0x00EA`) na Interface 2 (`MI_02`).
- **Clique Central**: Envia evento HID Consumer Control `Mute` (`0x00E2`) na Interface 2 (`MI_02`).
- **Iluminação do Knob**: O knob é puramente mecânico e **não possui LED RGB sob ele**. Na matriz lógica de LEDs (Row 0, Col 13 a 15), essas posições são marcadas como `NA` (não aplicável).
