# 04 — Streaming Direto de Cores (CMD 0x04), Timings e Proteção de Memória

Este documento aborda a implementação cirúrgica do streaming de cores em tempo real (*Direct Per-Key RGB Streaming*) no teclado **Ba-KEY308**, seus requisitos rígidos de temporização (*timings*), o mecanismo de exibição por *latch* e as salvaguardas essenciais de integridade do hardware.

---

## 1. Funcionamento do Comando StreamFrame (`CMD 0x04`)

O protocolo do Ba-KEY308 permite o controle dinâmico da cor de cada uma das 82 teclas por software via `CMD 0x04` da Classe `0x03` (Lighting). Em vez de tentar enviar toda a matriz de 270 bytes em um único pacote (o que violaria o limite do endpoint HID de 64 bytes de payload), o protocolo fatia a transmissão em **6 pacotes sequenciais de linha (Linhas 0 a 5)**.

### Estrutura do Pacote de Linha (65 Bytes)

```c
report[0]  = 0x00;        /* Report ID obrigatório */
report[1]  = target_dev;  /* 0x00 (Cabo) ou 0x10 (Dongle 2.4GHz) */
report[2]  = 51;          /* Tamanho do payload: 6 bytes controle + 45 bytes RGB */
report[3]  = 0x03;        /* Class ID: Lighting */
report[4]  = 0x04;        /* Command ID: StreamFrame */
report[5]  = 0x01;        /* Profile ID: 1 */
report[6]  = 0x00;        /* Sub-command */
report[7]  = 0x01;        /* Region ID: 0x01 = Matriz do Teclado */
report[8]  = flag;        /* Flag de Latch: 0x01 (Linhas 0..4) ou 0x81 (Linha 5) */
report[9]  = row_index;   /* Índice da linha (0 a 5) */
report[10] = 0x00;        /* Coluna inicial (0) */
report[11] = 14;          /* Coluna final (14 = 15 colunas no total) */
/* report[12..56]: 45 bytes de dados brutos RGB (15 colunas * 3 bytes) */
```

---

## 2. O Mecanismo de Latch (`report[8]`)

Para evitar efeito de distorção visual (*tearing*) onde partes do teclado são atualizadas em momentos diferentes, o microcontrolador **TK51G** utiliza uma arquitetura de buffer duplo (*shadow buffer* e *active display buffer*):

1. **Linhas 0 a 4 (`flag = 0x01`)**:
   - O microcontrolador recebe os dados RGB da linha e os grava em uma área de rascunho (*shadow buffer*) na RAM.
   - Os LEDs no teclado **não mudam de cor** imediatamente.
2. **Linha 5 (`flag = 0x81`)**:
   - O bit mais significativo (`0x80`) funciona como sinal de **Latch (Disparo de Exibição)**.
   - Ao receber o pacote da linha 5 com `0x81`, o microcontrolador copia atomicamente todo o *shadow buffer* acumulado para os registradores ativos do controlador PWM.
   - Todas as teclas atualizam sua iluminação simultaneamente em um único instante.

```mermaid
sequenceDiagram
    autonumber
    actor Host as Host PC (Driver)
    participant Shadow as MCU Shadow Buffer (RAM)
    participant PWM as MCU Active PWM (LEDs)

    Host->>Shadow: Row 0 (flag=0x01) - 45 bytes RGB
    Host->>Shadow: Row 1 (flag=0x01) - 45 bytes RGB
    Host->>Shadow: Row 2 (flag=0x01) - 45 bytes RGB
    Host->>Shadow: Row 3 (flag=0x01) - 45 bytes RGB
    Host->>Shadow: Row 4 (flag=0x01) - 45 bytes RGB
    Host->>Shadow: Row 5 (flag=0x81) - 45 bytes RGB + LATCH
    Shadow-->>PWM: Swap Atômico de Buffers (Exibe Quadro Completo)
```

---

## 3. Requisitos Críticos de Temporização (*Timings*)

### Regra 1: Intervalo Inter-Linhas (*Inter-row Delay*) &rarr; **2 ms**
- **O Problema**: Se o software enviar os 6 relatórios de linha em rajada consecutiva imediata sem pausa, os buffers de interrupção USB ou a fila de rádio do Dongle sofrem saturação. Isso provoca inversão na ordem dos pacotes ou perda de linhas intermediárias.
- **A Solução**: Inserir uma pausa de **2 milissegundos** após cada chamada de `hid_send_feature_report`:
  ```cpp
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
  ```
- No modo sem fio, 2 ms dá tempo suficiente para o transceiver RF confirmar o recebimento do pacote da linha antes do próximo envio.

### Regra 2: Limite de Taxa de Quadros no Dongle 2.4GHz &rarr; **~33 FPS (30 ms)**
- **O Problema**: A banda útil do rádio 2.4GHz proprietário é compartilhada entre os pacotes de digitação (teclas digitadas no canal de alta prioridade `MI_00`) e os pacotes de iluminação `MI_03`. Taxas excessivas (como 60 FPS ou 120 FPS) causam:
  - Perda de quadros de iluminação;
  - Aumento da latência de digitação (*input lag*);
  - Congestionamento da pilha de rádio e desconexão forçada do link.
- **A Solução**: Implementar um estrangulador de taxa (*throttle*) de no mínimo **30 ms** entre quadros sucessivos no modo sem fio (`usb_pid == 0x0042`):
  ```cpp
  auto now     = std::chrono::steady_clock::now();
  auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_frame_time).count();
  if(elapsed < 30)
  {
      std::this_thread::sleep_for(std::chrono::milliseconds(30 - elapsed));
  }
  ```
- No modo cabo USB direto (`PID 0x0130`), esse throttle pode ser relaxado, pois a largura de banda do USB direto suporta taxas bem maiores.

---

## 4. Proteção de Memória Flash (Salva-Vidas do Hardware)

> [!CAUTION]
> **REGRA FUNDAMENTAL DE PRESERVAÇÃO DE HARDWARE**:
> **NUNCA execute o comando `0x08` (`SaveToFlash`) durante o streaming de cores ou em loops de efeito.**

### Por que isso é perigoso?
1. As memórias Flash SPI e EEPROMs integradas aos microcontroladores possuem um ciclo de vida limitado, geralmente entre **10.000 e 100.000 ciclos de gravação por setor**.
2. O streaming com `CMD 0x04` grava **estritamente na memória RAM volátil**, que possui ciclos de escrita infinitos e opera em velocidade de barramento.
3. Se um software disparar `CMD 0x08` a cada quadro ou a cada mudança de efeito animado (a 30 FPS):
   - 30 gravações por segundo = 1.800 gravações por minuto = 108.000 gravações por hora.
   - **A memória Flash do teclado seria completamente destruída e queimada em menos de 1 hora de uso contínuo**, inutilizando o teclado permanentemente.

O comando `CMD 0x08` só deve ser acionado caso o usuário clique expressamente em um botão como *"Salvar Perfil Padrão no Teclado"*. Para iluminação dinâmica controlada pelo PC, o `CMD 0x04` é o único comando a ser utilizado.

---

## 5. Implementação de Referência em C++

```cpp
void SendFrame(hid_device* dev, unsigned short usb_pid, const unsigned char* color_matrix)
{
    if(!dev)
    {
        return;
    }

    unsigned char target_dev = (usb_pid == 0x0130) ? 0x00 : 0x10;

    for(unsigned char r = 0; r < 6; r++)
    {
        unsigned char report[65];
        std::memset(report, 0x00, sizeof(report));

        report[0]  = 0x00;
        report[1]  = target_dev;
        report[2]  = 51;
        report[3]  = 0x03;
        report[4]  = 0x04;
        report[5]  = 0x01;
        report[6]  = 0x00;
        report[7]  = 0x01;
        report[8]  = (r == 5) ? 0x81 : 0x01;
        report[9]  = r;
        report[10] = 0x00;
        report[11] = 14;

        std::memcpy(&report[12], &color_matrix[r * 45], 45);

        int res = hid_send_feature_report(dev, report, 65);
        if(res < 0)
        {
            return;
        }

        /* Delay de 2ms essencial para ordenação de pacotes */
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}
```
