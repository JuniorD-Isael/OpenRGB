# 05 — Máquina de Estados RF, Modo Sleep e Algoritmo de Despertar

Este documento descreve uma das descobertas mais importantes de engenharia reversa do **Ba-KEY308**: a máquina de estados do link rádio 2.4GHz, a armadilha da animação de boot com restauração de perfil padrão e o **algoritmo de rajada (*restoration burst*)** desenvolvido para manter as cores sincronizadas de forma 100% autônoma.

---

## 1. O Problema da Perda de Cor no Modo Sem Fio

Ao operar via Dongle 2.4GHz, o teclado apresenta um comportamento intrínseco de hardware:

1. **Sleep Nativo**: Após **~3 minutos (180 segundos)** de inatividade, o teclado desliga todos os LEDs e entra em modo de economia de energia.
2. **Dongle Permanece Conectado**: O Dongle USB continua fisicamente plugado na porta USB do computador. Para o sistema operacional Windows/Linux, **não ocorre evento de remoção USB (`WM_DEVICECHANGE`)**. O software não tem como saber nativamente que o teclado dormiu.
3. **Animação de Boot e Reset para Perfil Verde**:
   - Ao pressionar qualquer tecla para acordar o teclado (ou ligar a chave física OFF &rarr; ON), o microcontrolador interno reinicia e executa uma **animação de inicialização fixa de hardware** com duração de aproximadamente **1,5 segundo**.
   - Imediatamente ao término da animação, o firmware restaura o perfil padrão gravado na sua memória interna (uma iluminação verde estática de fábrica).
   - Qualquer cor que o software do PC havia enviado anteriormente é sumariamente apagada e substituída pelo verde padrão.

---

## 2. A Telemetria do Dongle (Comando `0xA0`)

Para descobrir o estado real do rádio sem depender do sistema operacional, descobriu-se o comando de telemetria `CMD 0xA0` (Classe `0x00`).

### Formato da Consulta
O software envia um Feature Report ao Dongle (Target `0x00`):
```text
00 00 06 00 A0 00 00 00 ...
```

### Decodificação da Resposta (11 Bytes)
Ao ler o relatório de resposta com `hid_get_feature_report`, o Dongle devolve:

```text
Offset: 00 01 02 03 04 05 06 07 08 09 10
Valor:  00 02 04 00 A0 00 00 01 01 01 30
```

| Byte | Significado | Análise Cirúrgica |
|:---:|---|---|
| **`resp[1]`** | Código de Status | `0x02` (`CMD_S_READY`). Indica que o Dongle está operacional. |
| **`resp[7]`** | Dispositivos Emparelhados | `0x01` (>= 1). Há um teclado pareado na memória não-volátil do Dongle. |
| **`resp[8]`** | **Status do Link RF** | • **`0x01`**: Teclado **LIGADO / ACORDADO / LINK ATIVO**.<br>• **`0x00`**: Teclado **DORMINDO / DESLIGADO NA CHAVE / FORA DE ALCANCE**. |
| **`resp[9..10]`** | **PID Emparelhado** | `(resp[9] << 8) \| resp[10] = 0x0130` (PID cabeado do Ba-KEY308 em formato big-endian). |

### Descoberta Empírica Fundamental: Sondagem não afeta o Sleep
> [!NOTE]
> O comando `0xA0` consulta **apenas a memória RAM local do Dongle**. O Dongle mantém o registro do último handshake de rádio. Portanto, sondar o Dongle a cada **250 ms** **NÃO consome bateria do teclado e NÃO impede o teclado de dormir** aos 3 minutos.

---

## 3. A Armadilha da Janela de Boot (*The Boot Trap*)

Durante os testes empíricos, tentou-se inicialmente enviar um único quadro de cor logo após a animação de boot (em 1.800 ms):
- **Resultado com envio único em 1.800 ms**: **FALHOU**. O teclado ignorou o quadro ou a rotina de boot sobrescreveu a cor com o verde padrão da flash.
- **Resultado com segundo envio em 2.300 ms (+500 ms)**: **FUNCIONOU**. A cor (ex: Magenta) foi aceita pelo microcontrolador e travou com sucesso.

Isso provou que o microcontrolador do teclado passa por uma fase transitória de transição onde o driver PWM está bloqueado enquanto a animação finaliza.

---

## 4. O Algoritmo Cirúrgico de Rajada (*Restoration Burst*)

Para garantir que a cor seja restabelecida tanto em acordares rápidos por tecla quanto em reinicializações a frio pela chave, foi implementada a seguinte máquina de estados:

```mermaid
stateDiagram-v2
    [*] --> Inactive : Dongle Plugado (link_state = 0)
    [*] --> Active : Dongle Plugado (link_state = 1)

    Active --> Inactive : resp[8] muda 1 -> 0\n(Sleep / Chave OFF)\nLog INFO: ACTIVE -> INACTIVE
    
    Inactive --> RestorationBurst : resp[8] muda 0 -> 1\n(Tecla clicada / Chave ON)\nLog INFO: INACTIVE -> ACTIVE
    
    state RestorationBurst {
        [*] --> SendFrame
        SendFrame --> Wait500ms : Envia último quadro (latched)
        Wait500ms --> CheckCycle : Fatias de 100ms
        CheckCycle --> SendFrame : Ciclo < 12 (até 6s)
        CheckCycle --> [*] : Ciclo == 12 (Fim da Rajada)
    }

    RestorationBurst --> Active : Fim dos 6 segundos\nLog INFO: Burst completed
```

### Especificação da Rajada (Burst):
1. **Duração**: 6,0 segundos (12 ciclos de 500 ms).
2. **Intervalo entre Envios**: 500 ms.
3. **Verificação de Desligamento Ágil**: A espera de 500 ms é dividida em **5 fatias de 100 ms**, checando a flag atômica `thread_running` a cada fatia. Se o usuário fechar o programa ou desplugar o dongle, a thread encerra em no máximo 100 ms sem travar a interface.
4. **Comportamento do `SendColors` durante a Janela**:
   - Se o link estiver inativo (`link_state == 0`) ou se a rajada estiver ativa (`restoring_burst == true`):
   - A função `SendColors` **apenas guarda o quadro no cache** (`last_color_matrix`) e retorna imediatamente.
   - Isso impede que efeitos dinâmicos inundem a fila de rádio do teclado durante a inicialização do microcontrolador.
   - No próximo ciclo de 500 ms da rajada, o quadro mais recente da animação é automaticamente transmitido!

---

## 5. Implementação de Referência da Thread de Sondagem

```cpp
void BaKEY308Controller::ProbeThreadFunction()
{
    int current_link = -1;

    while(thread_running)
    {
        int new_link = -1;

        /* Consulta rápida ao Dongle sob mutex (sem segurar o mutex na espera) */
        {
            std::lock_guard<std::mutex> lock(hid_mutex);
            if(!dev) break;

            unsigned char req[65] = {0};
            req[2] = 0x06;
            req[4] = 0xA0;

            unsigned char resp[65] = {0};
            int send_res = hid_send_feature_report(dev, req, 65);
            int get_res  = hid_get_feature_report(dev, resp, 65);

            if((send_res >= 0) && (get_res >= 11))
            {
                new_link = (resp[8] == 0x01) ? 1 : 0;
            }
        }

        /* 1. Estado inicial lido na primeira sondagem */
        if((current_link == -1) && (new_link != -1))
        {
            current_link = new_link;
            link_state   = new_link;
            LOG_INFO("[Ba-KEY308] Initial RF link state: %s", (new_link == 1) ? "ACTIVE" : "INACTIVE");
        }
        /* 2. Transição 1 -> 0 (Dormindo ou Chave OFF) */
        else if((current_link == 1) && (new_link == 0))
        {
            current_link = 0;
            link_state   = 0;
            LOG_INFO("[Ba-KEY308] RF link state changed: ACTIVE -> INACTIVE (sleep/off)");
        }
        /* 3. Transição 0 -> 1 (Acordando ou Chave ON) */
        else if((current_link == 0) && (new_link == 1))
        {
            current_link = 1;
            link_state   = 1;
            LOG_INFO("[Ba-KEY308] RF link state changed: INACTIVE -> ACTIVE (waking up)");

            /* Inicia a rajada de 6 segundos (12 ciclos a cada 500ms) */
            restoring_burst = true;
            for(int cycle = 0; (cycle < 12) && thread_running; cycle++)
            {
                {
                    std::lock_guard<std::mutex> lock(hid_mutex);
                    if(has_frame_applied && dev)
                    {
                        SendFrameInternal(last_color_matrix);
                    }
                }

                /* Fatias de 100ms checando thread_running */
                for(int slice = 0; (slice < 5) && thread_running; slice++)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }
            }
            restoring_burst = false;
            LOG_INFO("[Ba-KEY308] RF wake restoration burst completed");
        }

        /* Intervalo normal de sondagem: ~250ms (em 5 fatias de 50ms) */
        for(int slice = 0; (slice < 5) && thread_running; slice++)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }
}
```
