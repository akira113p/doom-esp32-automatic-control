# Doom-Nano ESP32

Port do [Doom-Nano](https://github.com/daveruiz/doom-nano) para **ESP32-WROOM-32** com display **OLED SSD1306 128×64 I²C**, rodando em modo *demo automático* (sem botões físicos).

A cada ciclo (~40 s) o jogador morre/reinicia, voltando ao intro e gerando um novo conjunto de inimigos.

## Hardware

| Componente              | Pino ESP32 |
|-------------------------|------------|
| OLED SDA                | GPIO 21    |
| OLED SCL                | GPIO 19    |
| OLED VCC                | 3V3        |
| OLED GND                | GND        |

Endereço I²C do display: `0x3C`.

## Dependências (Arduino IDE)

Instale via **Library Manager**:

- Adafruit SSD1306
- Adafruit GFX Library

Placa: **ESP32 Dev Module**, CPU 240 MHz, partição *Default*.

## Como compilar

1. Abra `doom-nano-esp32.ino` na Arduino IDE.
2. Selecione a placa **ESP32 Dev Module** e a porta serial correta.
3. Clique em **Upload**.

O Arduino IDE compila automaticamente todos os `.h`/`.cpp` que estão na mesma pasta do `.ino`.

## Estrutura do projeto

```
doom-nano-esp32/
├── doom-nano-esp32.ino   # setup() e loop()
├── config.h              # pinos e constantes (jogo, render, hardware)
├── types.h               # UID, Coords, Player, Entity + helpers inline
├── assets.h              # sprites, fontes, mapa (PROGMEM)
├── display.h / .cpp      # init OLED + primitivas (drawPixel, drawSprite, fade, fps, texto)
├── sound.h / .cpp        # stubs de áudio
├── input.h / .cpp        # máquina de estados da demo AI
├── game.h / .cpp         # raycasting, entidades, render de mapa/sprites, cenas
└── README.md
```

### Como os módulos se conectam

```
doom-nano-esp32.ino
    └── game.h ──┬── display.h ── (Adafruit_SSD1306, Wire)
                 ├── input.h ───── (chama wallDistanceAhead/detectEnemyAhead de game)
                 ├── sound.h
                 ├── assets.h ──── (PROGMEM)
                 └── types.h ───── config.h
```

## Demo AI — visão geral

`input.cpp` implementa uma máquina de estados de 3 estados em vez dos botões físicos:

- **DS_WANDERING** — anda reto. Em intervalos aleatórios (2–5 s) entra em TURNING.
- **DS_TURNING** — vira para um lado por 300–800 ms, andando se a frente estiver livre.
- **DS_AVOIDING** — entrou quando a distância frontal à parede caiu abaixo de 3.5. Vira até liberar; se ficar preso por 2.5 s, inverte de lado; após 3 inversões, força 500 ms de marcha reta como escape.

A mira/tiro é independente da máquina de movimento: `detectEnemyAhead()` é consultado todo frame e dispara automaticamente quando há inimigo no centro do campo de visão.

## Notas de portabilidade

Original era para AVR (Arduino Nano). Mudanças principais:

- `Adafruit_SSD1306` no lugar do driver `SSD1306.cpp/TWI_Master.cpp` do projeto original.
- `esp_random()` no lugar de `random()` para a IA.
- `PROGMEM` continua disponível no ESP32 (mapeia para flash sem efeito real, mas mantém o mesmo código).
- Sem botões físicos → demo AI assume o controle.
- Sem áudio (stubs em `sound.cpp`).

## Licença

Mesmo modelo do projeto original Doom-Nano.
