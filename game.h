#pragma once

#include <stdint.h>
#include "config.h"
#include "types.h"

#define swap(a,b) do { __typeof__(a) _t = a; a = b; b = _t; } while(0)
#define sign(a,b) (double)((a)>(b) ? 1 : ((b)>(a) ? -1 : 0))

// ─── Estado global do jogo ───────────────────────────────────────────────────
extern uint8_t scene;
extern bool    exit_scene;
extern bool    invert_screen;
extern uint8_t flash_screen;

extern Player        player;
extern Entity        entity[MAX_ENTITIES];
extern StaticEntity  static_entity[MAX_STATIC_ENTITIES];
extern uint8_t       num_entities;
extern uint8_t       num_static_entities;

// ─── Lógica do jogo ──────────────────────────────────────────────────────────
double  wallDistanceAt(double angle_rad);
double  wallDistanceAhead();
void    jumpTo(uint8_t target_scene);
uint8_t getBlockAt(const uint8_t level[], uint8_t x, uint8_t y);
void    initializeLevel(const uint8_t level[]);
bool    isSpawned(UID uid);
void    spawnEntity(uint8_t type, uint8_t x, uint8_t y);
void    spawnFireball(double x, double y);
void    removeEntity(UID uid);
UID     detectCollision(const uint8_t level[], Coords *pos, double rel_x, double rel_y, bool only_walls = false);
UID     updatePosition(const uint8_t level[], Coords *pos, double rel_x, double rel_y, bool only_walls = false);
Coords  translateIntoView(Coords *pos);
bool    detectEnemyAhead();
void    fire();
void    updateEntities(const uint8_t level[]);

// ─── Renderização e cenas ────────────────────────────────────────────────────
void    renderMap(const uint8_t level[], double view_height);
uint8_t sortEntities();
void    renderEntities(double view_height);
void    renderGun(uint8_t gun_pos, double amount_jogging);
void    renderHud();
void    updateHud();
void    renderStats();

void    loopIntro();
void    loopGamePlay();
