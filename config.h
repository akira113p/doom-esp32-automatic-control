#pragma once

#include <stdint.h>

// ─────────────────────────────────────────────────────────────────────────────
// HARDWARE CONFIG
// ─────────────────────────────────────────────────────────────────────────────
#define SDA_PIN        21
#define SCL_PIN        19
#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C

constexpr uint8_t SCREEN_WIDTH   = 128;
constexpr uint8_t SCREEN_HEIGHT  = 64;
constexpr uint8_t HALF_WIDTH     = SCREEN_WIDTH / 2;
constexpr uint8_t RENDER_HEIGHT  = 56;
constexpr uint8_t HALF_HEIGHT    = SCREEN_HEIGHT / 2;

// ─────────────────────────────────────────────────────────────────────────────
// GAME CONSTANTS
// ─────────────────────────────────────────────────────────────────────────────
#define FRAME_TIME           66.666666   // ~15 FPS
#define RES_DIVIDER          2
#define Z_RES_DIVIDER        2
#define DISTANCE_MULTIPLIER  20
#define MAX_RENDER_DEPTH     12
#define MAX_SPRITE_DEPTH     8

#define LEVEL_WIDTH_BASE     6
#define LEVEL_WIDTH          (1 << LEVEL_WIDTH_BASE)
#define LEVEL_HEIGHT         57
#define LEVEL_SIZE           (LEVEL_WIDTH / 2 * LEVEL_HEIGHT)
#define ZBUFFER_SIZE         (SCREEN_WIDTH / Z_RES_DIVIDER)

#define INTRO                0
#define GAME_PLAY            1

#define GUN_TARGET_POS       18
#define GUN_SHOT_POS         (GUN_TARGET_POS + 4)
#define ROT_SPEED            .12
#define MOV_SPEED            .2
#define MOV_SPEED_INV        5
#define JOGGING_SPEED        .005
#define ENEMY_SPEED          .02
#define FIREBALL_SPEED       .2
#define FIREBALL_ANGLES      45

#define MAX_ENTITIES         10
#define MAX_STATIC_ENTITIES  28
#define MAX_ENTITY_DISTANCE  200
#define MAX_ENEMY_VIEW       80
#define ITEM_COLLIDER_DIST   6
#define ENEMY_COLLIDER_DIST  4
#define FIREBALL_COLLIDER_DIST 2
#define ENEMY_MELEE_DIST     6

#define ENEMY_MELEE_DAMAGE   8
#define ENEMY_FIREBALL_DAMAGE 20
#define GUN_MAX_DAMAGE       15

// ─────────────────────────────────────────────────────────────────────────────
// ENTITY / STATE IDS
// ─────────────────────────────────────────────────────────────────────────────
#define UID_null       0
#define E_FLOOR        0x0
#define E_WALL         0xF
#define E_PLAYER       0x1
#define E_ENEMY        0x2
#define E_DOOR         0x4
#define E_LOCKEDDOOR   0x5
#define E_EXIT         0x7
#define E_MEDIKIT      0x8
#define E_KEY          0x9
#define E_FIREBALL     0xA

#define S_STAND  0
#define S_ALERT  1
#define S_FIRING 2
#define S_MELEE  3
#define S_HIT    4
#define S_DEAD   5
#define S_HIDDEN 6
#define S_OPEN   7
#define S_CLOSE  8
