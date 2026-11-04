# 07 — Guia Cirúrgico de Desenvolvimento do Zero e Melhores Práticas

Este guia reúne as lições de arquitetura, padrões de concorrência recomendados e armadilhas reais enfrentadas durante o desenvolvimento dos projetos para o **Ba-KEY308** (OpenRGB, OpenBa-KEY308 em Rust e ferramentas de diagnóstico). Qualquer desenvolvedor que precise implementar um novo cliente do zero em **C++, Rust, Python ou C#** deve seguir este roteiro.

---

## 1. Ciclo de Vida e Detecção de Dispositivo

Ao inicializar seu aplicativo ou driver, execute os seguintes passos de detecção:

```mermaid
flowchart TD
    Scan["Enumerar Dispositivos HID (hid_enumerate)"] --> CheckVID{"VID == 0x260D?"}
    CheckVID -- Não --> Ignore["Ignorar Dispositivo"]
    CheckVID -- Sim --> CheckIF{"Interface == MI_03\n(Usage Page 0x000C)?"}
    CheckIF -- Não --> Ignore
    CheckIF -- Sim --> CheckPID{"Qual é o PID?"}

    CheckPID -- "PID 0x0130 (Wired)" --> AcceptWired["Aceitar como Teclado Cabo (Target 0x00)\nNÃO iniciar thread de rádio"]
    
    CheckPID -- "PID 0x0042 (Dongle)" --> QueryDongle["Enviar CMD 0xA0 (Target 0x00)"]
    QueryDongle --> ReadResp["Ler Resposta (11 bytes)"]
    ReadResp --> CheckResp{"resp[1] == 0x02 E\nresp[7] >= 1 E\nPID == 0x0130?"}
    
    CheckResp -- Não --> Reject["Rejeitar Dongle (Outro periférico)"]
    CheckResp -- Sim --> AcceptDongle["Aceitar Dongle (Target 0x10)\nIniciar Thread de Sondagem RF"]
```

### Regra de Ouro da Detecção:
> [!IMPORTANT]
> **NÃO rejeite o Dongle se `resp[8] == 0x00` durante a inicialização!**
> Se o computador for ligado com o teclado desligado ou dormindo, o Dongle USB ainda estará na porta USB com `resp[7] >= 1` e `paired_pid == 0x0130`. Aceite o dispositivo imediatamente com estado inicial `INACTIVE`. Assim que o usuário clicar em uma tecla, sua thread de monitoramento detectará a transição `0 -> 1` e acenderá o teclado no momento exato em que ele acordar.

---

## 2. Arquitetura de Concorrência e Threading

A comunicação com o teclado envolve duas tarefas concorrentes no modo sem fio:
1. **Envio de Quadros de Cores (Streaming)**: Chamado pela interface gráfica ou plugins (podendo rodar a 30 FPS).
2. **Sondagem de Estado do Rádio**: Executado em segundo plano a cada ~250 ms via `CMD 0xA0`.

### Requisitos Invioláveis de Multithreading:
1. **Um único `std::mutex` protegendo o handle `hid_device*`**:
   - Todas as chamadas para `hid_send_feature_report` e `hid_get_feature_report` devem estar protegidas pelo mesmo mutex.
2. **NUNCA segure o mutex durante pausas (*sleeps*)**:
   - O mutex deve ser adquirido estritamente durante a transferência USB (que leva ~12 ms para as 6 linhas ou <1 ms para o comando 0xA0) e liberado **imediatamente antes** de qualquer chamada `sleep_for`.
3. **Pausas Fatiadas com Flag Atômica (`thread_running`)**:
   - NUNCA faça pausas cegas de 250 ms ou 500 ms (`sleep_for(500ms)`).
   - Divida as pausas em fatias curtas de **50 ms** ou **100 ms**, checando `thread_running` a cada iteração.
   - Isso garante que, se o usuário fechar a aplicação, o programa saia em milissegundos sem congelar a tela.

---

## 3. Sequência Rígida de Desligamento no Destrutor

Ao fechar a aplicação ou desconectar o cabo/dongle, siga **rigorosamente esta ordem**:

```cpp
BaKEY308Controller::~BaKEY308Controller()
{
    /* PASSO 1: Sinalizar para a thread em segundo plano que ela deve parar */
    if(probe_thread)
    {
        thread_running = false;

        /* PASSO 2: Aguardar o término seguro da thread */
        if(probe_thread->joinable())
        {
            probe_thread->join();
        }

        /* PASSO 3: Deletar o ponteiro da thread */
        delete probe_thread;
        probe_thread = nullptr;
    }

    /* PASSO 4: Somente APÓS a thread ter finalizado completamente, fechar o handle USB */
    std::lock_guard<std::mutex> lock(hid_mutex);
    if(dev)
    {
        hid_close(dev);
        dev = nullptr;
    }
}
```

> [!CAUTION]
> Se você chamar `hid_close(dev)` enquanto a thread de sondagem ainda estiver viva, ela inevitavelmente tentará usar o handle nulo/fechado na próxima iteração, disparando uma falha de segmentação (*Access Violation / Segmentation Fault*) ou deixando o processo pendurado no Gerenciador de Tarefas.

---

## 4. Checklist de Armadilhas Comuns e Como Evitá-las

| # | Armadilha Encontrada | Causa Raiz | Como Evitar / Solução Adotada |
|---|---|---|---|
| **1** | Linhas RGB invertidas ou cores distorcidas | Enviar os 6 relatórios sem intervalo de tempo entre eles | Inserir delay fixo de **2 ms** após cada linha enviada. |
| **2** | Teclado desconecta ou para de responder aos cliques | Streaming excessivo (ex: 60 FPS) sobrecarregando o canal 2.4GHz | Estrangular o envio no Dongle para no máximo **~33 FPS (30 ms)**. |
| **3** | Teclado volta a ficar verde após acordar do sleep | Microcontrolador roda animação de boot de ~1,5s e recarrega perfil de fábrica | Implementar a **rajada de restauração**: reenviar o último quadro a cada **500 ms por 6 segundos** após a transição `0 -> 1`. |
| **4** | Um único reenvio em 1.800 ms falha | Em 1.800 ms a rotina de boot ainda não liberou os registradores PWM | Não confiar em envio único; a rajada repetida de 6s cobre com segurança qualquer tolerância de clock. |
| **5** | O teclado não dorme | Fazer polling de iluminação contínuo enquanto o teclado estiver ocioso | Quando `link_state == 0`, o método `SendColors` deve apenas guardar a cor na RAM e **não transmitir nada**. |
| **6** | Desgaste e queima da memória Flash | Usar `CMD 0x08` (`SaveToFlash`) em tempo real | **NUNCA** chamar `0x08` em streaming. Use apenas `CMD 0x04` (gravação em RAM volátil). |
| **7** | No PowerShell: `$resp[9] -shl 8` vira `0x0000` | Operador `-shl` em `System.Byte` sofre *overflow* de 8 bits no PowerShell | Fazer cast explícito: `([int]$resp[9]) -shl 8 -bor $resp[10]`. |
| **8** | Caracteres não-ASCII quebrando builds em compiladores internacionais | Caracteres como `´ \`` soltos no código-fonte | Manter todos os arquivos de código estritamente em **ASCII de 7 bits** (0 bytes > 127). |
| **9** | Enter ISO com LED fantasma na Linha 3 | Tratar o Enter ISO como duas células de LED | O Enter ISO possui LED **única e exclusivamente na Linha 2, Coluna 13**. A Linha 3 Coluna 12 é `NA`. |
| **10** | Tecla `' "` mapeada incorretamente | Confundir o layout ABNT2 com ANSI americano | A tecla `' "` no ABNT2 fica na Linha 1 Coluna 0 e deve usar `KEY_EN_QUOTE`. |

---

## 5. Template Mínimo em Rust (Conceito `hidapi`)

Para desenvolvedores utilizando a linguagem Rust, o fluxo mínimo de envio seguro é estruturado assim:

```rust
use std::thread::sleep;
use std::time::Duration;
use hidapi::HidDevice;

pub fn send_row(device: &HidDevice, target_dev: u8, row: u8, rgb_data: &[u8; 45]) -> Result<(), hidapi::HidError> {
    let mut pkt = [0u8; 65];
    pkt[0] = 0x00;        // Report ID
    pkt[1] = target_dev;  // 0x00 (Wired) ou 0x10 (Dongle)
    pkt[2] = 51;          // Payload length
    pkt[3] = 0x03;        // Lighting Class
    pkt[4] = 0x04;        // StreamFrame
    pkt[5] = 0x01;        // Profile 1
    pkt[6] = 0x00;
    pkt[7] = 0x01;        // Keyboard Region
    pkt[8] = if row == 5 { 0x81 } else { 0x01 }; // Latch on row 5
    pkt[9] = row;
    pkt[10] = 0x00;       // Col start
    pkt[11] = 14;         // Col end
    pkt[12..57].copy_from_slice(rgb_data);

    device.send_feature_report(&pkt)?;
    sleep(Duration::from_millis(2)); // Inter-row delay essencial
    Ok(())
}
```

Com estas diretrizes, qualquer implementação alcançará a mesma estabilidade e precisão de hardware obtida nos drivers oficiais.
