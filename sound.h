#pragma once

#include <stdint.h>

// Stubs — não há hardware de áudio nesta build
extern bool sound;
void sound_init();
void playSound(const uint8_t*, uint8_t);
