# Manual de Engenharia e Protocolo de Comunicação — Ba-KEY308 (ABNT2 75%)

Este documento e os manuais complementares nesta pasta constituem a referência técnica definitiva e cirúrgica sobre a engenharia reversa, protocolo HID, mapeamento físico de matriz e máquina de estados de sincronização do teclado mecânico **Ba-KEY308**.

Tudo o que foi descoberto, testado empiricamente no hardware e validado ao longo do desenvolvimento dos projetos associados (**OpenBa-KEY308** em Rust, **Ba-KEY308 Configurator** e o driver nativo do **OpenRGB**) está compilado de forma modular, permitindo que qualquer desenvolvedor crie novos softwares do zero ou faça manutenção em ferramentas existentes.

---

## 📑 Índice da Documentação Técnica

| Arquivo | Assunto Central | Descrição Resumida |
|---|---|---|
| [**01_HARDWARE_E_CONECTIVIDADE.md**](./01_HARDWARE_E_CONECTIVIDADE.md) | Hardware & Identificação | VID/PID, Interfaces HID, Modo Cabo vs Dongle 2.4GHz vs Bluetooth, comportamento de energia. |
| [**02_PROTOCOLO_DE_COMUNICACAO.md**](./02_PROTOCOLO_DE_COMUNICACAO.md) | Protocolo de Pacotes | Estrutura exata do Feature Report de 65 bytes, classes de comando, roteamento `Target Device`, códigos de status. |
| [**03_MATRIZ_RGB_E_LAYOUT_ABNT2.md**](./03_MATRIZ_RGB_E_LAYOUT_ABNT2.md) | Matriz Física & ABNT2 | Mapeamento cirúrgico de todas as 82 teclas físicas, coordenadas `[Linha, Coluna]`, offsets de bytes e peculiaridades do layout brasileiro. |
| [**04_STREAMING_DIRETO_E_TIMINGS.md**](./04_STREAMING_DIRETO_E_TIMINGS.md) | Streaming Per-Key & Timings | Envio do CMD `0x04`, inter-row delay (2ms), latch `0x81`, throttle de 30ms (~33 FPS) e regras de proteção de memória Flash. |
| [**05_MAQUINA_DE_ESTADOS_RF_E_DESPERTAR.md**](./05_MAQUINA_DE_ESTADOS_RF_E_DESPERTAR.md) | RF, Sleep & Restauração de Cor | Decodificação da telemetria `0xA0`, sleep em 3 min, armadilha da animação de boot de ~1,5s e algoritmo de rajada (*burst* de 6s). |
| [**06_TELEMETRIA_BATERIA_E_RECURSOS_EXTRAS.md**](./06_TELEMETRIA_BATERIA_E_RECURSOS_EXTRAS.md) | Bateria & Faixas Laterais | Leitura de nível de bateria (CMD `0x80`), faixas luminosas laterais (Região `0x04`), knob de volume e timeouts. |
| [**07_GUIA_DE_DESENVOLVIMENTO_DO_ZERO.md**](./07_GUIA_DE_DESENVOLVIMENTO_DO_ZERO.md) | Guia Prático para Novos Projetos | Arquitetura de driver ideal (concorrência, threads, mutex), templates de código em C++ e Rust, e armadilhas comuns. |

---

## ⚙️ Ficha Técnica Rápida (Cheat Sheet)

```yaml
Fabricante / OEM: Dareu / TK51G Platform (TK51G_0130)
Modelo Comercial: Ba-KEY308
Layout Físico: 75% Compacto — 82 Teclas Físicas — Padrão ABNT2 (Enter ISO, Ç, AltGr, Teclas de acentuação dedicadas)
Controle Adicional: Knob rotativo infinito com clique (Volume / Mute)
Iluminação: RGB Individual por tecla (82 LEDs endereçáveis) + 2 Faixas Laterais difusas (Região 0x04)
Conexões:
  - USB Cabeado: VID 0x260D | PID 0x0130 | Interface 3 | Target 0x00 | Sleep: NUNCA
  - Dongle 2.4GHz: VID 0x260D | PID 0x0042 | Interface 3 | Target 0x10 | Sleep: ~3 min
  - Bluetooth 5.0: Padrão HID sobre GATT do SO
Tamanho do Pacote HID: 65 bytes (Report ID 0x00 + 64 bytes de payload)
Comando de Streaming RGB: CMD 0x04 (Classe 0x03)
Comando de Telemetria Dongle: CMD 0xA0 (Sondagem do Link RF sem acordar o teclado)
Comando de Bateria: CMD 0x80 (Classe 0x07)
Aviso Crítico de Segurança: NUNCA disparar CMD 0x08 (SaveToFlash) em loops de iluminação contínua.
```

---

## 🔍 Visão Geral da Arquitetura

O Ba-KEY308 utiliza um microcontrolador da família **TK51G** que atua como ponte entre a matriz de chaves, os drivers PWM de LED e o barramento USB ou rádio 2.4GHz proprietário.

```mermaid
flowchart TD
    subgraph Host["Host PC (Software / Driver)"]
        App["Aplicação (OpenRGB / OpenBa-KEY308)"]
        Stream["Thread de Streaming (30ms throttle)"]
        Probe["Thread de Sondagem RF (250ms CMD 0xA0)"]
    end

    subgraph USB["Barramento USB (Interface 3 - Feature Reports)"]
        Dongle["Dongle USB 2.4GHz (PID 0x0042)"]
        Cable["Cabo USB Type-C (PID 0x0130)"]
    end

    subgraph Device["Teclado Ba-KEY308"]
        MCU["Microcontrolador TK51G"]
        PWM["Driver PWM (82 LEDs Chaves + Faixas Laterais)"]
        Flash["Memória Flash SPI (Perfis Onboard)"]
        Batt["Circuito de Carga & Bateria Li-Ion"]
    end

    App --> Stream
    App --> Probe
    Stream -->|Target 0x10| Dongle
    Stream -->|Target 0x00| Cable
    Probe -->|Target 0x00 CMD 0xA0| Dongle

    Cable -->|USB Direto| MCU
    Dongle -->|Link RF 2.4G| MCU

    MCU --> PWM
    MCU <--> Flash
    MCU <--> Batt
```

Consulte cada documento nos links acima para especificações detalhadas de cada camada.
