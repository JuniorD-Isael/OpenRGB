# 03 — Matriz RGB, Coordenadas e Mapeamento Cirúrgico ABNT2 (82 Teclas)

Este documento apresenta o mapeamento exato da matriz de iluminação e chaves do **Ba-KEY308**, com todas as suas 82 teclas físicas, coordenadas lógicas, posições no buffer de cores e compatibilidade com o padrão brasileiro **ABNT2**.

---

## 1. Topologia da Matriz de LEDs

- **Linhas Lógicas**: 6 linhas (índices `0` a `5`).
- **Colunas Lógicas por Linha**: 15 colunas (índices `0` a `14`).
- **Tamanho do Buffer de Cores Completo**: `6 linhas * 15 colunas * 3 bytes (RGB) = 270 bytes`.
- **Cálculo do Offset do LED no Buffer**:
  $$\text{Offset} = (\text{Linha} \times 15 + \text{Coluna}) \times 3$$
  - Byte `Offset + 0`: Componente Vermelho (R)
  - Byte `Offset + 1`: Componente Verde (G)
  - Byte `Offset + 2`: Componente Azul (B)

---

## 2. Diagrama Visual do Layout 75% ABNT2

```text
Row 0: [Esc]   [F1][F2][F3][F4] [F5][F6][F7][F8] [F9][F10][F11][F12]         ( KNOB )
Row 1: [' "] [1][2][3][4][5][6][7][8][9][0][-][=][ Backspace ] [PgUp]
Row 2: [Tab ] [Q][W][E][R][T][Y][U][I][O][P][´ `][[ {][Enter ISO] [Del ]
Row 3: [Caps ] [A][S][D][F][G][H][J][K][L][Ç][~ ^]    [ ]  ]   [PgDn]
Row 4: [ShiftL][\ \|][Z][X][C][V][B][N][M][,][.][;][/?][Shift R][ Up ]
Row 5: [CtrlL][Win][AltL]         [    Espaço    ]  [AltGr][Fn][CtrlR][Left][Down][Right]
```

---

## 3. Tabela Cirúrgica das 82 Teclas Físicas

Abaixo está o mapeamento completo, tecla a tecla, validado diretamente no hardware do teclado:

### Linha 0 (13 Teclas Físicas)
*Nota: As colunas 13, 14 e 15 são `NA` (área física do Knob rotativo).*

| Índice LED | Rótulo da Tecla | Constante OpenRGB | Linha | Coluna | Offset no Buffer |
|:---:|---|---|:---:|:---:|:---:|
| **0** | `Esc` | `KEY_EN_ESCAPE` | 0 | 0 | 0 |
| **1** | `F1` | `KEY_EN_F1` | 0 | 1 | 3 |
| **2** | `F2` | `KEY_EN_F2` | 0 | 2 | 6 |
| **3** | `F3` | `KEY_EN_F3` | 0 | 3 | 9 |
| **4** | `F4` | `KEY_EN_F4` | 0 | 4 | 12 |
| **5** | `F5` | `KEY_EN_F5` | 0 | 5 | 15 |
| **6** | `F6` | `KEY_EN_F6` | 0 | 6 | 18 |
| **7** | `F7` | `KEY_EN_F7` | 0 | 7 | 21 |
| **8** | `F8` | `KEY_EN_F8` | 0 | 8 | 24 |
| **9** | `F9` | `KEY_EN_F9` | 0 | 9 | 27 |
| **10** | `F10` | `KEY_EN_F10` | 0 | 10 | 30 |
| **11** | `F11` | `KEY_EN_F11` | 0 | 11 | 33 |
| **12** | `F12` | `KEY_EN_F12` | 0 | 12 | 36 |

---

### Linha 1 (15 Teclas Físicas)

| Índice LED | Rótulo da Tecla | Constante OpenRGB | Linha | Coluna | Offset no Buffer |
|:---:|---|---|:---:|:---:|:---:|
| **13** | `' "` (Aspas / Apóstrofo) | `KEY_EN_QUOTE` | 1 | 0 | 45 |
| **14** | `1 !` | `KEY_EN_1` | 1 | 1 | 48 |
| **15** | `2 @` | `KEY_EN_2` | 1 | 2 | 51 |
| **16** | `3 #` | `KEY_EN_3` | 1 | 3 | 54 |
| **17** | `4 $` | `KEY_EN_4` | 1 | 4 | 57 |
| **18** | `5 %` | `KEY_EN_5` | 1 | 5 | 60 |
| **19** | `6 ¨` | `KEY_EN_6` | 1 | 6 | 63 |
| **20** | `7 &` | `KEY_EN_7` | 1 | 7 | 66 |
| **21** | `8 *` | `KEY_EN_8` | 1 | 8 | 69 |
| **22** | `9 (` | `KEY_EN_9` | 1 | 9 | 72 |
| **23** | `0 )` | `KEY_EN_0` | 1 | 10 | 75 |
| **24** | `- _` | `KEY_EN_MINUS` | 1 | 11 | 78 |
| **25** | `= +` | `KEY_EN_EQUALS` | 1 | 12 | 81 |
| **26** | `Backspace` | `KEY_EN_BACKSPACE` | 1 | 13 | 84 |
| **27** | `Page Up` | `KEY_EN_PAGE_UP` | 1 | 14 | 87 |

---

### Linha 2 (15 Teclas Físicas)

| Índice LED | Rótulo da Tecla | Constante OpenRGB | Linha | Coluna | Offset no Buffer |
|:---:|---|---|:---:|:---:|:---:|
| **28** | `Tab` | `KEY_EN_TAB` | 2 | 0 | 90 |
| **29** | `Q` | `KEY_EN_Q` | 2 | 1 | 93 |
| **30** | `W` | `KEY_EN_W` | 2 | 2 | 96 |
| **31** | `E` | `KEY_EN_E` | 2 | 3 | 99 |
| **32** | `R` | `KEY_EN_R` | 2 | 4 | 102 |
| **33** | `T` | `KEY_EN_T` | 2 | 5 | 105 |
| **34** | `Y` | `KEY_EN_Y` | 2 | 6 | 108 |
| **35** | `U` | `KEY_EN_U` | 2 | 7 | 111 |
| **36** | `I` | `KEY_EN_I` | 2 | 8 | 114 |
| **37** | `O` | `KEY_EN_O` | 2 | 9 | 117 |
| **38** | `P` | `KEY_EN_P` | 2 | 10 | 120 |
| **39** | `´ \`` (Agudo / Crase) | `KEY_NORD_ACUTE_GRAVE` | 2 | 11 | 123 |
| **40** | `[ {` | `KEY_EN_LEFT_BRACKET` | 2 | 12 | 126 |
| **41** | **`Enter ISO`** | `KEY_EN_ISO_ENTER` | 2 | 13 | 129 |
| **42** | `Delete` | `KEY_EN_DELETE` | 2 | 14 | 132 |

---

### Linha 3 (14 Teclas Físicas)

| Índice LED | Rótulo da Tecla | Constante OpenRGB | Linha | Coluna | Offset no Buffer |
|:---:|---|---|:---:|:---:|:---:|
| **43** | `Caps Lock` | `KEY_EN_CAPS_LOCK` | 3 | 0 | 135 |
| **44** | `A` | `KEY_EN_A` | 3 | 1 | 138 |
| **45** | `S` | `KEY_EN_S` | 3 | 2 | 141 |
| **46** | `D` | `KEY_EN_D` | 3 | 3 | 144 |
| **47** | `F` | `KEY_EN_F` | 3 | 4 | 147 |
| **48** | `G` | `KEY_EN_G` | 3 | 5 | 150 |
| **49** | `H` | `KEY_EN_H` | 3 | 6 | 153 |
| **50** | `J` | `KEY_EN_J` | 3 | 7 | 156 |
| **51** | `K` | `KEY_EN_K` | 3 | 8 | 159 |
| **52** | `L` | `KEY_EN_L` | 3 | 162 |
| **53** | **`Ç`** (Cedilha) | `KEY_FR_CEDILLA_C` | 3 | 10 | 165 |
| **54** | **`~ ^`** (Til / Circunflexo) | `KEY_BR_TILDE` | 3 | 11 | 168 |
| **55** | `] }` | `KEY_EN_RIGHT_BRACKET` | 3 | 13 | 174 |
| **56** | `Page Down` | `KEY_EN_PAGE_DOWN` | 3 | 14 | 177 |

*Nota da Linha 3: A coluna 12 é vazia (`NA`), pois a tecla física `Enter ISO` (da Linha 2 Coluna 13) ocupa visualmente esse espaço mecânico.*

---

### Linha 4 (15 Teclas Físicas)

| Índice LED | Rótulo da Tecla | Constante OpenRGB | Linha | Coluna | Offset no Buffer |
|:---:|---|---|:---:|:---:|:---:|
| **57** | `Left Shift` | `KEY_EN_LEFT_SHIFT` | 4 | 0 | 180 |
| **58** | **`\ \|`** (Barra Invertida ISO) | `KEY_EN_ISO_BACK_SLASH` | 4 | 1 | 183 |
| **59** | `Z` | `KEY_EN_Z` | 4 | 2 | 186 |
| **60** | `X` | `KEY_EN_X` | 4 | 3 | 189 |
| **61** | `C` | `KEY_EN_C` | 4 | 4 | 192 |
| **62** | `V` | `KEY_EN_V` | 4 | 5 | 195 |
| **63** | `B` | `KEY_EN_B` | 4 | 6 | 198 |
| **64** | `N` | `KEY_EN_N` | 4 | 7 | 201 |
| **65** | `M` | `KEY_EN_M` | 4 | 8 | 204 |
| **66** | `, <` | `KEY_EN_COMMA` | 4 | 9 | 207 |
| **67** | `. >` | `KEY_EN_PERIOD` | 4 | 10 | 210 |
| **68** | `; :` | `KEY_EN_SEMICOLON` | 4 | 11 | 213 |
| **69** | `/ ?` (Barra / Interrogação) | `KEY_EN_FORWARD_SLASH` | 4 | 12 | 216 |
| **70** | `Right Shift` | `KEY_EN_RIGHT_SHIFT` | 4 | 13 | 219 |
| **71** | `Up Arrow` (Seta Cima) | `KEY_EN_UP_ARROW` | 4 | 14 | 222 |

---

### Linha 5 (10 Teclas Físicas)

| Índice LED | Rótulo da Tecla | Constante OpenRGB | Linha | Coluna | Offset no Buffer |
|:---:|---|---|:---:|:---:|:---:|
| **72** | `Left Control` | `KEY_EN_LEFT_CONTROL` | 5 | 0 | 225 |
| **73** | `Left Windows` | `KEY_EN_LEFT_WINDOWS` | 5 | 1 | 228 |
| **74** | `Left Alt` | `KEY_EN_LEFT_ALT` | 5 | 2 | 231 |
| **75** | `Space` (Espaço) | `KEY_EN_SPACE` | 5 | 5 | 240 |
| **76** | `Right Alt (AltGr)` | `KEY_EN_RIGHT_ALT` | 5 | 9 | 252 |
| **77** | `Fn` (Função) | `KEY_EN_RIGHT_FUNCTION` | 5 | 10 | 255 |
| **78** | `Right Control` | `KEY_EN_RIGHT_CONTROL` | 5 | 11 | 258 |
| **79** | `Left Arrow` (Seta Esquerda) | `KEY_EN_LEFT_ARROW` | 5 | 12 | 261 |
| **80** | `Down Arrow` (Seta Baixo) | `KEY_EN_DOWN_ARROW` | 5 | 13 | 264 |
| **81** | `Right Arrow` (Seta Direita) | `KEY_EN_RIGHT_ARROW` | 5 | 14 | 267 |

*Nota da Linha 5: As colunas 3, 4, 6, 7 e 8 são `NA` devido à largura física da barra de espaço.*

---

## 4. Particularidades Críticas do Padrão ABNT2

1. **Enter ISO de Célula Única**:
   - Fisicamente, o Enter tem o formato de "L invertido", ocupando verticalmente espaço nas linhas 2 e 3.
   - **No circuito lógico do Ba-KEY308, o LED do Enter reside unicamente na Linha 2, Coluna 13 (LED 41)**.
   - Não existe um LED secundário para o Enter na Linha 3. Portanto, a posição Linha 3, Coluna 12 deve ser marcada como `NA`.

2. **A Tecla de Aspas / Apóstrofo (`' "`)**:
   - No teclado físico, situa-se à esquerda do número `1` (Linha 1, Coluna 0).
   - Nos teclados ANSI americanos convencionais, essa posição é ocupada por `~ \``. No ABNT2, ela envia o caractere de aspas e apóstrofo (`' "`). No ecossistema OpenRGB, seu identificador padrão é `KEY_EN_QUOTE`.

3. **Cedilha (`Ç`) e Til (`~ ^`)**:
   - `Ç`: Linha 3, Coluna 10 (`KEY_FR_CEDILLA_C`).
   - `~ ^`: Linha 3, Coluna 11 (`KEY_BR_TILDE`).
   - Estão posicionadas logo após a tecla `L`.

4. **Barra Invertida ISO (`\ |`)**:
   - Situada entre o `Left Shift` e a tecla `Z` (Linha 4, Coluna 1 — `KEY_EN_ISO_BACK_SLASH`).
   - O `Left Shift` é encurtado para acomodar essa tecla.
