#pragma once

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"

extern Adafruit_SSD1306 display;
extern uint8_t *display_buf;
extern uint8_t  zbuffer[ZBUFFER_SIZE];
extern double   delta;
extern uint32_t lastFrameTime;

#define read_bit(b,n)  (b & pgm_read_byte(bit_mask_tbl + n) ? 1 : 0)
#define F_char(ifsh,ch) pgm_read_byte(reinterpret_cast<PGM_P>(ifsh) + ch)

void   setupDisplay();
void   fps();
double getActualFps();

void   drawByte(uint8_t x, uint8_t y, uint8_t b);
bool   getGradientPixel(uint8_t x, uint8_t y, uint8_t i);
void   drawPixel(int8_t x, int8_t y, bool color, bool raycasterViewport = false);
void   fadeScreen(uint8_t intensity, bool color = 0);
void   drawVLine(uint8_t x, int8_t start_y, int8_t end_y, uint8_t intensity);
void   drawSprite(int8_t x, int8_t y, const uint8_t bitmap[], const uint8_t mask[],
                  int16_t w, int16_t h, uint8_t sprite, double distance);
void   drawChar(int8_t x, int8_t y, char ch);
void   drawText(int8_t x, int8_t y, char *txt, uint8_t space = 1);
void   drawText(int8_t x, int8_t y, const __FlashStringHelper *txt_p, uint8_t space = 1);
void   drawText(uint8_t x, uint8_t y, uint8_t num);

inline void clearRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
  display.fillRect(x, y, w, h, SSD1306_BLACK);
}
