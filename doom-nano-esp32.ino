/*
 * doom-nano-esp32.ino
 *
 * Doom-Nano adaptado para ESP32-WROOM-32 + OLED SSD1306 128x64 I2C
 * Display: SDA=GPIO21, SCL=GPIO19, endereço I2C 0x3C
 * Sem botões físicos — roda em modo demo automático infinito (~40s por ciclo)
 *
 * Bibliotecas necessárias (Arduino IDE Library Manager):
 *   - Adafruit SSD1306
 *   - Adafruit GFX Library
 *
 * Placa: ESP32 Dev Module, CPU 240 MHz, Partição: Default
 *
 * Organização do sketch:
 *   config.h    — pinos e constantes do jogo
 *   types.h     — UID, Coords, Player, Entity e helpers
 *   assets.h    — sprites e mapa em PROGMEM
 *   display.*   — init OLED + primitivas de desenho/fade/fps
 *   sound.*     — stubs (sem áudio nesta build)
 *   input.*     — máquina de estados da demo AI
 *   game.*      — raycasting, entidades, render e cenas
 */

#include <Arduino.h>
#include "config.h"
#include "display.h"
#include "input.h"
#include "sound.h"
#include "game.h"

void setup() {
  Serial.begin(115200);
  setupDisplay();
  input_setup();
  sound_init();
}

void loop() {
  switch (scene) {
    case INTRO:     loopIntro();    break;
    case GAME_PLAY: loopGamePlay(); break;
  }

  // Fade out entre cenas
  for (uint8_t i = 0; i < GRADIENT_COUNT; i++) {
    fadeScreen(i, 0);
    display.display();
    delay(40);
  }
  exit_scene = false;
}
