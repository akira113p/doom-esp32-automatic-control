#pragma once

#include <stdint.h>
#include <math.h>
#include "config.h"

typedef uint16_t UID;
typedef uint8_t  EType;

struct Coords { double x; double y; };

struct Player {
  Coords pos, dir, plane;
  double velocity;
  uint8_t health, keys;
};

struct Entity {
  UID uid;
  Coords pos;
  uint8_t state, health, distance, timer;
};

struct StaticEntity { UID uid; uint8_t x, y; bool active; };

#define create_player(x, y) { \
  {(double)(x)+0.5,(double)(y)+0.5},{1,0},{0,-0.66},0,100,0 }

inline UID create_uid(EType type, uint8_t x, uint8_t y) {
  return ((y << LEVEL_WIDTH_BASE) | x) << 4 | type;
}
inline EType uid_get_type(UID uid)         { return uid & 0x0F; }
inline Coords create_coords(double x, double y) { return { x, y }; }
inline uint8_t coords_distance(Coords *a, Coords *b) {
  return (uint8_t)(sqrt((a->x-b->x)*(a->x-b->x)+(a->y-b->y)*(a->y-b->y)) * DISTANCE_MULTIPLIER);
}

inline Entity create_entity(uint8_t type, uint8_t x, uint8_t y, uint8_t st, uint8_t hp) {
  return { create_uid(type,x,y), {(double)x+.5,(double)y+.5}, st, hp, 0, 0 };
}
#define create_enemy(x,y)         create_entity(E_ENEMY,   x,y,S_STAND,100)
#define create_medikit(x,y)       create_entity(E_MEDIKIT, x,y,S_STAND,0)
#define create_key(x,y)           create_entity(E_KEY,     x,y,S_STAND,0)
#define create_fireball(x,y,dir)  create_entity(E_FIREBALL,x,y,S_STAND,dir)
