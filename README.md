# Doom-Nano ESP32 — Modo Demo Automático

Port do [Doom-Nano](https://github.com/daveruiz/doom-nano) (versão reduzida de Doom para microcontroladores, originalmente feita para Arduino Nano) para a placa **ESP32-WROOM-32**, renderizando em um display **OLED SSD1306 128×64 via I²C**.

Este projeto **não usa botões físicos**: no lugar do jogador humano, uma pequena IA de estados (`input.cpp`) controla o personagem sozinha, fazendo-o andar, desviar de paredes e atirar em inimigos automaticamente. O jogo roda em loop infinito — a cada ciclo (~40 s) o jogador morre ou termina a partida, a tela reinicia na intro e um novo conjunto de inimigos é gerado. Na prática, é uma **demo autônoma para vitrine**: liga o ESP32 e o jogo se joga sozinho, indefinidamente.

## Sobre o projeto

O [Doom-Nano](https://github.com/daveruiz/doom-nano) é uma implementação simplificada do motor de Doom (raycasting, mapa em grade, sprites, inimigos e itens) escrita para caber na memória de microcontroladores AVR de 8 bits com um display OLED pequeno. Este repositório é um port dessa base para o ESP32-WROOM-32, com duas mudanças centrais em relação ao original:

1. **Hardware**: troca do driver de display feito à mão (`SSD1306.cpp` / `TWI_Master.cpp`, específico para AVR) pela biblioteca `Adafruit_SSD1306`, e uso de `esp_random()` no lugar de `random()` para a geração de números aleatórios da IA.
2. **Controle**: os botões físicos foram removidos. Uma máquina de estados (`input.cpp`) decide sozinha para onde andar, quando virar e quando atirar, usando informações que o próprio motor do jogo já calcula (distância até a parede à frente, presença de inimigo na mira).

Não há áudio: as funções de som existem apenas como stubs vazios (`sound.cpp`), mantidas para preservar a interface original do jogo.

## Hardware necessário

- Placa **ESP32-WROOM-32** (ex.: DevKit / ESP32 Dev Module).
- Display **OLED SSD1306, 128×64 px, interface I²C**.

### Ligações (definidas em `config.h`)

| Sinal do OLED | Pino no ESP32 |
|----------------|---------------|
| SDA            | GPIO 21       |
| SCL            | GPIO 19       |
| VCC            | 3V3           |
| GND            | GND           |

Endereço I²C do display: `0x3C`.

> Repare que o SCL está no GPIO 19, e não no GPIO 22 (padrão do barramento I²C0 do ESP32 em vários DevKits). Ajuste a fiação/os pinos conforme sua placa, ou altere `SDA_PIN`/`SCL_PIN` em `config.h` se preferir usar outros GPIOs.

## Dependências

Projeto no formato de sketch Arduino (`.ino` + `.h`/`.cpp` na mesma pasta). Não há `platformio.ini`; o fluxo suportado é a **Arduino IDE**.

Instale via **Library Manager** da Arduino IDE:

- `Adafruit SSD1306`
- `Adafruit GFX Library`

Configuração da placa:

- Board: **ESP32 Dev Module**
- CPU Frequency: **240 MHz**
- Partition Scheme: **Default**

## Como compilar e gravar

1. Instale o [suporte a placas ESP32](https://github.com/espressif/arduino-esp32) na Arduino IDE, caso ainda não tenha.
2. Instale as bibliotecas `Adafruit SSD1306` e `Adafruit GFX Library` pelo Library Manager.
3. Abra `doom-nano-esp32.ino` na Arduino IDE (os demais arquivos `.h`/`.cpp` da pasta são incluídos automaticamente).
4. Selecione a placa **ESP32 Dev Module** e a porta serial correspondente.
5. Clique em **Upload**.
6. Conecte o display OLED conforme a tabela de pinos acima antes de ligar a placa.

Ao ligar, o ESP32 inicializa o display, entra na cena de intro e começa a jogar sozinho.

## Como funciona a IA da demo

Toda a lógica de "jogador automático" está em `input.cpp`/`input.h`. As funções `input_up()`, `input_down()`, `input_left()`, `input_right()` e `input_fire()` substituem a leitura de botões físicos do Doom-Nano original; internamente elas consultam uma máquina de estados de 3 estados (`updateDemoAI()`, chamada a cada frame):

- **`DS_WANDERING`** (andando reto) — o personagem anda para frente. Em intervalos aleatórios de 2 a 5 segundos, entra em `DS_TURNING`.
- **`DS_TURNING`** (virando) — vira para um lado (esquerda/direita sorteado) por 300–800 ms, continuando a andar se a frente estiver livre.
- **`DS_AVOIDING`** (desviando de parede) — ativado sempre que a distância até a parede à frente (`wallDistanceAhead()`) cai abaixo de 3.5. O personagem vira para o lado sorteado até a frente liberar (distância > 4.5). Se ficar "preso" virando por mais de 2.5 s, inverte o lado do giro; depois de 3 inversões seguidas sem sucesso, força 500 ms de marcha reta para tentar escapar antes de voltar a avaliar o ambiente.

A mira e o disparo são independentes da movimentação: a cada frame, `detectEnemyAhead()` verifica se há um inimigo alinhado com o centro do campo de visão e, se houver, o personagem para de andar por 200 ms e atira automaticamente.

Quando a vida do jogador chega a zero (ou a fase é concluída), o jogo aguarda alguns segundos na tela final e reinicia a cena de intro, recomeçando o ciclo com um novo mapa de inimigos.

## Estrutura do projeto

```
doom-nano-esp32/
├── doom-nano-esp32.ino   # setup() e loop() principais
├── config.h              # pinos do OLED, constantes do jogo e do render
├── types.h                # tipos Coords, Player, Entity, UID + helpers inline
├── assets.h               # sprites, fontes e mapa do nível (em PROGMEM)
├── display.h / .cpp       # inicialização do OLED e primitivas de desenho (pixel, sprite, texto, fade, fps)
├── sound.h / .cpp         # stubs de áudio (sem som nesta build)
├── input.h / .cpp         # máquina de estados da IA que substitui os botões físicos
├── game.h / .cpp          # raycasting, entidades, colisões, render do mapa/HUD e cenas (intro/gameplay)
└── README.md
```

### Como os módulos se conectam

```
doom-nano-esp32.ino
    └── game.h ──┬── display.h ── (Adafruit_SSD1306, Wire)
                 ├── input.h ───── (consulta wallDistanceAhead()/detectEnemyAhead() de game.h)
                 ├── sound.h
                 ├── assets.h ──── (dados em PROGMEM)
                 └── types.h ───── config.h
```

## Notas de portabilidade (em relação ao Doom-Nano original)

- Driver de display próprio (`SSD1306.cpp`/`TWI_Master.cpp`, AVR) substituído pela biblioteca `Adafruit_SSD1306`.
- `esp_random()` no lugar de `random()` para as decisões da IA.
- `PROGMEM` foi mantido no código por compatibilidade, embora no ESP32 ele não tenha o mesmo efeito de economizar RAM que tinha no AVR (o ESP32 já executa a partir de flash mapeada em memória).
- Botões físicos removidos; a demo AI (`input.cpp`) assume totalmente o controle do personagem.
- Áudio desativado (funções de som são stubs vazios em `sound.cpp`).

## Licença

Este repositório não inclui um arquivo `LICENSE`. O projeto é derivado do [Doom-Nano](https://github.com/daveruiz/doom-nano) de daveruiz, que também não publica um arquivo de licença formal. Portanto, os termos de uso/redistribuição não estão explicitamente definidos — se pretende reutilizar este código além de fins pessoais/educacionais, entre em contato com os autores originais antes.
