#include "display.h"
#include "assets.h"
#include <Wire.h>
#include <string.h>

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

double   delta         = 1;
uint32_t lastFrameTime = 0;
uint8_t *display_buf;
uint8_t  zbuffer[ZBUFFER_SIZE];

void setupDisplay() {
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    while (1) { delay(1000); }
  }
  display.clearDisplay();
  display_buf = display.getBuffer();
  memset(zbuffer, 0xFF, ZBUFFER_SIZE);
}

void fps() {
  while (millis() - lastFrameTime < FRAME_TIME);
  delta = (double)(millis() - lastFrameTime) / FRAME_TIME;
  lastFrameTime = millis();
}

double getActualFps() { return 1000.0 / (FRAME_TIME * delta); }

void drawByte(uint8_t x, uint8_t y, uint8_t b) {
  display_buf[(y / 8) * SCREEN_WIDTH + x] = b;
}

bool getGradientPixel(uint8_t x, uint8_t y, uint8_t i) {
  if (i == 0) return 0;
  if (i >= GRADIENT_COUNT - 1) return 1;
  uint8_t index = (uint8_t)max(0, min(GRADIENT_COUNT-1, (int)i)) * GRADIENT_WIDTH * GRADIENT_HEIGHT
                  + y * GRADIENT_WIDTH % (GRADIENT_WIDTH * GRADIENT_HEIGHT)
                  + x / GRADIENT_HEIGHT % GRADIENT_WIDTH;
  return read_bit(pgm_read_byte(gradient + index), x % 8);
}

void drawPixel(int8_t x, int8_t y, bool color, bool raycasterViewport) {
  if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= (raycasterViewport ? RENDER_HEIGHT : SCREEN_HEIGHT))
    return;
  if (color)
    display_buf[x + (y/8)*SCREEN_WIDTH] |=  (1 << (y & 7));
  else
    display_buf[x + (y/8)*SCREEN_WIDTH] &= ~(1 << (y & 7));
}

void fadeScreen(uint8_t intensity, bool color) {
  for (uint8_t x = 0; x < SCREEN_WIDTH; x++)
    for (uint8_t y = 0; y < SCREEN_HEIGHT; y++)
      if (getGradientPixel(x, y, intensity))
        drawPixel(x, y, color, false);
}

void drawVLine(uint8_t x, int8_t start_y, int8_t end_y, uint8_t intensity) {
  int8_t lower_y  = max(min(start_y, end_y), (int8_t)0);
  int8_t higher_y = min(max(start_y, end_y), (int8_t)(RENDER_HEIGHT - 1));
  uint8_t bp, b, c;
  for (c = 0; c < RES_DIVIDER; c++) {
    int8_t y = lower_y;
    b = 0;
    while (y <= higher_y) {
      bp = y % 8;
      b = b | getGradientPixel(x+c, y, intensity) << bp;
      if (bp == 7) { drawByte(x+c, y, b); b = 0; }
      y++;
    }
    if (bp != 7) drawByte(x+c, y-1, b);
  }
}

void drawSprite(int8_t x, int8_t y, const uint8_t bitmap[], const uint8_t mask[],
                int16_t w, int16_t h, uint8_t sprite, double distance) {
  uint8_t tw = (double)w / distance;
  uint8_t th = (double)h / distance;
  uint8_t byte_width = w / 8;
  uint8_t pixel_size = max(1, (int)(1.0 / distance));
  uint16_t sprite_offset = byte_width * h * sprite;

  if (zbuffer[min(max((int)x,0), ZBUFFER_SIZE-1) / Z_RES_DIVIDER] < distance * DISTANCE_MULTIPLIER)
    return;

  for (uint8_t ty = 0; ty < th; ty += pixel_size) {
    if (y+ty < 0 || y+ty >= RENDER_HEIGHT) continue;
    uint8_t sy = ty * distance;
    for (uint8_t tx = 0; tx < tw; tx += pixel_size) {
      uint8_t sx = tx * distance;
      uint16_t byte_offset = sprite_offset + sy * byte_width + sx / 8;
      if (x+tx < 0 || x+tx >= SCREEN_WIDTH) continue;
      bool maskPixel = read_bit(pgm_read_byte(mask + byte_offset), sx % 8);
      if (maskPixel) {
        bool pixel = read_bit(pgm_read_byte(bitmap + byte_offset), sx % 8);
        for (uint8_t ox = 0; ox < pixel_size; ox++)
          for (uint8_t oy = 0; oy < pixel_size; oy++)
            drawPixel(x+tx+ox, y+ty+oy, pixel, true);
      }
    }
  }
}

void drawChar(int8_t x, int8_t y, char ch) {
  uint8_t c = 0;
  while (CHAR_MAP[c] != ch && CHAR_MAP[c] != '\0') c++;
  uint8_t bOffset = c / 2;
  for (uint8_t line = 0; line < CHAR_HEIGHT; line++) {
    uint8_t b = pgm_read_byte(bmp_font + (line * bmp_font_width + bOffset));
    for (uint8_t n = 0; n < CHAR_WIDTH; n++)
      if (read_bit(b, (c%2==0 ? 0 : 4) + n))
        drawPixel(x+n, y+line, 1, false);
  }
}

void drawText(int8_t x, int8_t y, char *txt, uint8_t space) {
  uint8_t pos = x;
  for (uint8_t i = 0; txt[i] != '\0' && pos < SCREEN_WIDTH; i++) {
    drawChar(pos, y, txt[i]);
    pos += CHAR_WIDTH + space;
  }
}

void drawText(int8_t x, int8_t y, const __FlashStringHelper *txt_p, uint8_t space) {
  uint8_t pos = x;
  for (uint8_t i = 0; pos < SCREEN_WIDTH; i++) {
    char ch = F_char(txt_p, i);
    if (ch == '\0') break;
    drawChar(pos, y, ch);
    pos += CHAR_WIDTH + space;
  }
}

void drawText(uint8_t x, uint8_t y, uint8_t num) {
  char buf[4];
  itoa(num, buf, 10);
  drawText(x, y, buf);
}
