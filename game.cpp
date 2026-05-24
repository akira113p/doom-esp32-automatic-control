#include "game.h"
#include "display.h"
#include "input.h"
#include "sound.h"
#include "assets.h"
#include <Arduino.h>
#include <string.h>

// ─── Estado global ───────────────────────────────────────────────────────────
uint8_t scene         = INTRO;
bool    exit_scene    = false;
bool    invert_screen = false;
uint8_t flash_screen  = 0;

Player        player;
Entity        entity[MAX_ENTITIES];
StaticEntity  static_entity[MAX_STATIC_ENTITIES];
uint8_t       num_entities        = 0;
uint8_t       num_static_entities = 0;

// ─── Lógica do jogo ──────────────────────────────────────────────────────────

// Raio em ângulo relativo à direção do player; distância até a parede
double wallDistanceAt(double angle_rad) {
  double  c = cos(angle_rad), s = sin(angle_rad);
  double  ray_x   = player.dir.x * c - player.dir.y * s;
  double  ray_y   = player.dir.x * s + player.dir.y * c;
  uint8_t map_x   = (uint8_t)player.pos.x;
  uint8_t map_y   = (uint8_t)player.pos.y;
  double  delta_x = (ray_x == 0.0) ? 1e30 : abs(1.0 / ray_x);
  double  delta_y = (ray_y == 0.0) ? 1e30 : abs(1.0 / ray_y);
  int8_t  step_x, step_y;
  double  side_x, side_y;
  if (ray_x < 0) { step_x = -1; side_x = (player.pos.x - map_x) * delta_x; }
  else           { step_x =  1; side_x = (map_x + 1.0 - player.pos.x) * delta_x; }
  if (ray_y < 0) { step_y = -1; side_y = (player.pos.y - map_y) * delta_y; }
  else           { step_y =  1; side_y = (map_y + 1.0 - player.pos.y) * delta_y; }

  uint8_t depth = 0;
  bool hit = false, side = false;
  while (!hit && depth < MAX_RENDER_DEPTH) {
    if (side_x < side_y) { side_x += delta_x; map_x += step_x; side = false; }
    else                 { side_y += delta_y; map_y += step_y; side = true;  }
    if (getBlockAt(sto_level_1, map_x, map_y) == E_WALL) hit = true;
    depth++;
  }
  if (!hit) return (double)MAX_RENDER_DEPTH;
  if (!side) return max(1.0, (map_x - player.pos.x + (1 - step_x) / 2.0) / ray_x);
  else       return max(1.0, (map_y - player.pos.y + (1 - step_y) / 2.0) / ray_y);
}

double wallDistanceAhead() { return wallDistanceAt(0.0); }

void jumpTo(uint8_t target_scene) {
  scene = target_scene;
  exit_scene = true;
}

uint8_t getBlockAt(const uint8_t level[], uint8_t x, uint8_t y) {
  if (x >= LEVEL_WIDTH || y >= LEVEL_HEIGHT) return E_FLOOR;
  return pgm_read_byte(level + (((LEVEL_HEIGHT - 1 - y) * LEVEL_WIDTH + x) / 2))
         >> (!(x % 2) * 4) & 0b1111;
}

void initializeLevel(const uint8_t level[]) {
  for (uint8_t y = LEVEL_HEIGHT - 1; y < 255; y--) {
    for (uint8_t x = 0; x < LEVEL_WIDTH; x++) {
      if (getBlockAt(level, x, y) == E_PLAYER) {
        player = create_player(x, y);
        return;
      }
    }
  }
}

bool isSpawned(UID uid) {
  for (uint8_t i = 0; i < num_entities; i++)
    if (entity[i].uid == uid) return true;
  return false;
}

void spawnEntity(uint8_t type, uint8_t x, uint8_t y) {
  if (num_entities >= MAX_ENTITIES) return;
  switch (type) {
    case E_ENEMY:   entity[num_entities++] = create_enemy(x,y);   break;
    case E_KEY:     entity[num_entities++] = create_key(x,y);     break;
    case E_MEDIKIT: entity[num_entities++] = create_medikit(x,y); break;
  }
}

void spawnFireball(double x, double y) {
  if (num_entities >= MAX_ENTITIES) return;
  UID uid = create_uid(E_FIREBALL, (uint8_t)x, (uint8_t)y);
  if (isSpawned(uid)) return;
  int16_t dir = FIREBALL_ANGLES + atan2(y - player.pos.y, x - player.pos.x) / PI * FIREBALL_ANGLES;
  if (dir < 0) dir += FIREBALL_ANGLES * 2;
  entity[num_entities++] = create_fireball(x, y, dir);
}

void removeEntity(UID uid) {
  uint8_t i = 0;
  bool found = false;
  while (i < num_entities) {
    if (!found && entity[i].uid == uid) { found = true; num_entities--; }
    if (found) entity[i] = entity[i+1];
    i++;
  }
}

UID detectCollision(const uint8_t level[], Coords *pos, double rel_x, double rel_y, bool only_walls) {
  uint8_t rx = (uint8_t)(pos->x + rel_x);
  uint8_t ry = (uint8_t)(pos->y + rel_y);
  uint8_t block = getBlockAt(level, rx, ry);
  if (block == E_WALL) {
    playSound(nullptr, 0);
    return create_uid(block, rx, ry);
  }
  if (only_walls) return UID_null;
  for (uint8_t i = 0; i < num_entities; i++) {
    if (&(entity[i].pos) == pos) continue;
    uint8_t type = uid_get_type(entity[i].uid);
    if (type != E_ENEMY || entity[i].state == S_DEAD || entity[i].state == S_HIDDEN) continue;
    Coords nc = { entity[i].pos.x - rel_x, entity[i].pos.y - rel_y };
    uint8_t dist = coords_distance(pos, &nc);
    if (dist < ENEMY_COLLIDER_DIST && dist < entity[i].distance)
      return entity[i].uid;
  }
  return UID_null;
}

UID updatePosition(const uint8_t level[], Coords *pos, double rel_x, double rel_y, bool only_walls) {
  UID cx = detectCollision(level, pos, rel_x, 0, only_walls);
  UID cy = detectCollision(level, pos, 0, rel_y, only_walls);
  if (!cx) pos->x += rel_x;
  if (!cy) pos->y += rel_y;
  return cx || cy || UID_null;
}

Coords translateIntoView(Coords *pos) {
  double sx = pos->x - player.pos.x;
  double sy = pos->y - player.pos.y;
  double inv_det = 1.0 / (player.plane.x * player.dir.y - player.dir.x * player.plane.y);
  return {
    inv_det * (player.dir.y  * sx - player.dir.x  * sy),
    inv_det * (-player.plane.y * sx + player.plane.x * sy)
  };
}

bool detectEnemyAhead() {
  for (uint8_t i = 0; i < num_entities; i++) {
    if (uid_get_type(entity[i].uid) != E_ENEMY) continue;
    if (entity[i].state == S_DEAD || entity[i].state == S_HIDDEN) continue;
    Coords t = translateIntoView(&(entity[i].pos));
    if (t.y > 0 && abs(t.x) < 0.4 && t.y < 6.0) return true;
  }
  return false;
}

void fire() {
  playSound(nullptr, 0);
  for (uint8_t i = 0; i < num_entities; i++) {
    if (uid_get_type(entity[i].uid) != E_ENEMY || entity[i].state == S_DEAD || entity[i].state == S_HIDDEN)
      continue;
    Coords t = translateIntoView(&(entity[i].pos));
    if (abs(t.x) < 20 && t.y > 0) {
      uint8_t damage = (uint8_t)min((double)GUN_MAX_DAMAGE, (double)GUN_MAX_DAMAGE / (abs(t.x) * entity[i].distance) / 5.0);
      if (damage > 0) { entity[i].health = max(0, entity[i].health - damage); entity[i].state = S_HIT; entity[i].timer = 4; }
    }
  }
}

void updateEntities(const uint8_t level[]) {
  uint8_t i = 0;
  while (i < num_entities) {
    entity[i].distance = coords_distance(&(player.pos), &(entity[i].pos));
    if (entity[i].timer > 0) entity[i].timer--;
    if (entity[i].distance > MAX_ENTITY_DISTANCE) { removeEntity(entity[i].uid); continue; }
    if (entity[i].state == S_HIDDEN) { i++; continue; }

    uint8_t type = uid_get_type(entity[i].uid);
    switch (type) {
      case E_ENEMY: {
        if (entity[i].health == 0) {
          if (entity[i].state != S_DEAD) { entity[i].state = S_DEAD; entity[i].timer = 6; }
        } else if (entity[i].state == S_HIT) {
          if (entity[i].timer == 0) { entity[i].state = S_ALERT; entity[i].timer = 40; }
        } else if (entity[i].state == S_FIRING) {
          if (entity[i].timer == 0) { entity[i].state = S_ALERT; entity[i].timer = 40; }
        } else {
          if (entity[i].distance > ENEMY_MELEE_DIST && entity[i].distance < MAX_ENEMY_VIEW) {
            if (entity[i].state != S_ALERT) { entity[i].state = S_ALERT; entity[i].timer = 20; }
            else if (entity[i].timer == 0) {
              spawnFireball(entity[i].pos.x, entity[i].pos.y);
              entity[i].state = S_FIRING; entity[i].timer = 6;
            } else {
              updatePosition(level, &(entity[i].pos),
                sign(player.pos.x, entity[i].pos.x) * ENEMY_SPEED * delta,
                sign(player.pos.y, entity[i].pos.y) * ENEMY_SPEED * delta, true);
            }
          } else if (entity[i].distance <= ENEMY_MELEE_DIST) {
            if (entity[i].state != S_MELEE) { entity[i].state = S_MELEE; entity[i].timer = 10; }
            else if (entity[i].timer == 0) {
              player.health = max(0, player.health - ENEMY_MELEE_DAMAGE);
              entity[i].timer = 14; flash_screen = 1; updateHud();
            }
          } else { entity[i].state = S_STAND; }
        }
        break;
      }
      case E_FIREBALL: {
        if (entity[i].distance < FIREBALL_COLLIDER_DIST) {
          player.health = max(0, player.health - ENEMY_FIREBALL_DAMAGE);
          flash_screen = 1; updateHud(); removeEntity(entity[i].uid); continue;
        } else {
          UID col = updatePosition(level, &(entity[i].pos),
            cos((double)entity[i].health / FIREBALL_ANGLES * PI) * FIREBALL_SPEED,
            sin((double)entity[i].health / FIREBALL_ANGLES * PI) * FIREBALL_SPEED, true);
          if (col) { removeEntity(entity[i].uid); continue; }
        }
        break;
      }
      case E_MEDIKIT: {
        if (entity[i].distance < ITEM_COLLIDER_DIST) {
          entity[i].state = S_HIDDEN;
          player.health = min(100, player.health + 50);
          updateHud(); flash_screen = 1;
        }
        break;
      }
      case E_KEY: {
        if (entity[i].distance < ITEM_COLLIDER_DIST) {
          entity[i].state = S_HIDDEN;
          player.keys++; updateHud(); flash_screen = 1;
        }
        break;
      }
    }
    i++;
  }
}

// ─── Renderização ────────────────────────────────────────────────────────────
void renderMap(const uint8_t level[], double view_height) {
  UID last_uid = UID_null;
  for (uint8_t x = 0; x < SCREEN_WIDTH; x += RES_DIVIDER) {
    double camera_x = 2.0 * x / SCREEN_WIDTH - 1;
    double ray_x = player.dir.x + player.plane.x * camera_x;
    double ray_y = player.dir.y + player.plane.y * camera_x;
    uint8_t map_x = (uint8_t)player.pos.x;
    uint8_t map_y = (uint8_t)player.pos.y;
    Coords map_coords = { player.pos.x, player.pos.y };
    double delta_x = abs(1.0 / ray_x);
    double delta_y = abs(1.0 / ray_y);
    int8_t step_x, step_y;
    double side_x, side_y;
    if (ray_x < 0) { step_x = -1; side_x = (player.pos.x - map_x) * delta_x; }
    else           { step_x =  1; side_x = (map_x + 1.0 - player.pos.x) * delta_x; }
    if (ray_y < 0) { step_y = -1; side_y = (player.pos.y - map_y) * delta_y; }
    else           { step_y =  1; side_y = (map_y + 1.0 - player.pos.y) * delta_y; }

    uint8_t depth = 0; bool hit = false, side = false;
    while (!hit && depth < MAX_RENDER_DEPTH) {
      if (side_x < side_y) { side_x += delta_x; map_x += step_x; side = false; }
      else                 { side_y += delta_y; map_y += step_y; side = true;  }
      uint8_t block = getBlockAt(level, map_x, map_y);
      if (block == E_WALL) {
        hit = true;
      } else if (block == E_ENEMY || (block & 0b00001000)) {
        if (coords_distance(&(player.pos), &map_coords) < MAX_ENTITY_DISTANCE) {
          UID uid = create_uid(block, map_x, map_y);
          if (last_uid != uid && !isSpawned(uid)) { spawnEntity(block, map_x, map_y); last_uid = uid; }
        }
      }
      depth++;
    }

    if (hit) {
      double distance;
      if (!side) distance = max(1.0, (map_x - player.pos.x + (1 - step_x) / 2.0) / ray_x);
      else       distance = max(1.0, (map_y - player.pos.y + (1 - step_y) / 2.0) / ray_y);
      zbuffer[x / Z_RES_DIVIDER] = (uint8_t)min(distance * DISTANCE_MULTIPLIER, 255.0);
      uint8_t line_height = RENDER_HEIGHT / distance;
      drawVLine(x,
        (int8_t)(view_height / distance - line_height / 2 + RENDER_HEIGHT / 2),
        (int8_t)(view_height / distance + line_height / 2 + RENDER_HEIGHT / 2),
        GRADIENT_COUNT - (int)(distance / MAX_RENDER_DEPTH * GRADIENT_COUNT) - side * 2);
    }
  }
}

uint8_t sortEntities() {
  uint8_t gap = num_entities;
  bool swapped = false;
  while (gap > 1 || swapped) {
    gap = (gap * 10) / 13;
    if (gap == 9 || gap == 10) gap = 11;
    if (gap < 1) gap = 1;
    swapped = false;
    for (uint8_t i = 0; i < num_entities - gap; i++) {
      uint8_t j = i + gap;
      if (entity[i].distance < entity[j].distance) { swap(entity[i], entity[j]); swapped = true; }
    }
  }
  return 0;
}

void renderEntities(double view_height) {
  sortEntities();
  for (uint8_t i = 0; i < num_entities; i++) {
    if (entity[i].state == S_HIDDEN) continue;
    Coords t = translateIntoView(&(entity[i].pos));
    if (t.y <= 0.1 || t.y > MAX_SPRITE_DEPTH) continue;
    int16_t sx = (int16_t)(HALF_WIDTH * (1.0 + t.x / t.y));
    int8_t  sy = (int8_t)(RENDER_HEIGHT / 2 + view_height / t.y);
    uint8_t type = uid_get_type(entity[i].uid);
    if (sx < -HALF_WIDTH || sx > SCREEN_WIDTH + HALF_WIDTH) continue;

    switch (type) {
      case E_ENEMY: {
        uint8_t sprite;
        if      (entity[i].state == S_ALERT)  sprite = (int)(millis()/500) % 2;
        else if (entity[i].state == S_FIRING) sprite = 2;
        else if (entity[i].state == S_HIT)    sprite = 3;
        else if (entity[i].state == S_MELEE)  sprite = entity[i].timer > 10 ? 2 : 1;
        else if (entity[i].state == S_DEAD)   sprite = entity[i].timer > 0 ? 3 : 4;
        else                                  sprite = 0;
        drawSprite((int8_t)(sx - BMP_IMP_WIDTH*.5/t.y), (int8_t)(sy - 8/t.y),
                   bmp_imp_bits, bmp_imp_mask, BMP_IMP_WIDTH, BMP_IMP_HEIGHT, sprite, t.y);
        break;
      }
      case E_FIREBALL:
        drawSprite((int8_t)(sx - BMP_FIREBALL_WIDTH/2/t.y), (int8_t)(sy - BMP_FIREBALL_HEIGHT/2/t.y),
                   bmp_fireball_bits, bmp_fireball_mask, BMP_FIREBALL_WIDTH, BMP_FIREBALL_HEIGHT, 0, t.y);
        break;
      case E_MEDIKIT:
        drawSprite((int8_t)(sx - BMP_ITEMS_WIDTH/2/t.y), (int8_t)(sy + 5/t.y),
                   bmp_items_bits, bmp_items_mask, BMP_ITEMS_WIDTH, BMP_ITEMS_HEIGHT, 0, t.y);
        break;
      case E_KEY:
        drawSprite((int8_t)(sx - BMP_ITEMS_WIDTH/2/t.y), (int8_t)(sy + 5/t.y),
                   bmp_items_bits, bmp_items_mask, BMP_ITEMS_WIDTH, BMP_ITEMS_HEIGHT, 1, t.y);
        break;
    }
  }
}

void renderGun(uint8_t gun_pos, double amount_jogging) {
  char gx = 48 + (char)(sin((double)millis() * JOGGING_SPEED) * 10 * amount_jogging);
  char gy = RENDER_HEIGHT - gun_pos + (char)(abs(cos((double)millis() * JOGGING_SPEED)) * 8 * amount_jogging);
  if (gun_pos > GUN_SHOT_POS - 2)
    display.drawBitmap(gx+6, gy-11, bmp_fire_bits, BMP_FIRE_WIDTH, BMP_FIRE_HEIGHT, 1);
  uint8_t clip_height = max(0, min((int)gy + BMP_GUN_HEIGHT, (int)RENDER_HEIGHT) - (int)gy);
  display.drawBitmap(gx, gy, bmp_gun_mask, BMP_GUN_WIDTH, clip_height, 0);
  display.drawBitmap(gx, gy, bmp_gun_bits, BMP_GUN_WIDTH, clip_height, 1);
}

void renderHud() {
  drawText(2,  58, F("{}"), 0);
  drawText(40, 58, F("[]"), 0);
  updateHud();
}

void updateHud() {
  clearRect(12, 58, 15, 6);
  clearRect(50, 58, 5,  6);
  drawText(12, 58, player.health);
  drawText(50, 58, player.keys);
}

void renderStats() {
  clearRect(58, 58, 70, 6);
  drawText(114, 58, (uint8_t)getActualFps());
  drawText(82,  58, num_entities);
}

// ─── Cenas ───────────────────────────────────────────────────────────────────
void loopIntro() {
  display.clearDisplay();
  display.drawBitmap(
    (SCREEN_WIDTH  - BMP_LOGO_WIDTH)  / 2,
    (SCREEN_HEIGHT - BMP_LOGO_HEIGHT) / 3,
    bmp_logo_bits, BMP_LOGO_WIDTH, BMP_LOGO_HEIGHT, 1);
  drawText(SCREEN_WIDTH/2 - 25, (int8_t)(SCREEN_HEIGHT * .8), F("AUTO DEMO"));
  display.display();

  uint32_t t0 = millis();
  while (millis() - t0 < 2000 && !exit_scene);
  jumpTo(GAME_PLAY);
}

void loopGamePlay() {
  bool    gun_fired       = false;
  bool    walkSoundToggle = false;
  uint8_t gun_pos         = 0;
  double  rot_speed;
  double  old_dir_x, old_plane_x;
  double  view_height  = 0;
  double  jogging      = 0;
  uint8_t fade         = GRADIENT_COUNT - 1;
  uint32_t dead_timer  = 0;

  num_entities        = 0;
  num_static_entities = 0;
  initializeLevel(sto_level_1);

  // Spawna inimigos extras espalhados pelo mapa
  {
    uint8_t target  = 5 + (uint8_t)(millis() % 4); // 5–8 extras
    uint8_t spawned = 0;
    for (uint8_t y = 2; y < LEVEL_HEIGHT - 2 && spawned < target; y += 3) {
      for (uint8_t x = 2; x < LEVEL_WIDTH - 2 && spawned < target; x += 3) {
        if (getBlockAt(sto_level_1, x, y) != E_FLOOR) continue;
        double dx = (double)x + 0.5 - player.pos.x;
        double dy = (double)y + 0.5 - player.pos.y;
        if (dx*dx + dy*dy < 9.0) continue; // menos de 3 unidades do player
        if (num_entities >= MAX_ENTITIES) break;
        spawnEntity(E_ENEMY, x, y);
        spawned++;
      }
    }
  }

  input_setup();

  do {
    fps();
    memset(display_buf, 0, SCREEN_WIDTH * (RENDER_HEIGHT / 8));

    if (player.health > 0) {
      dead_timer = 0;
      updateDemoAI();

      // Movimento
      if (input_up()) {
        player.velocity += (MOV_SPEED  - player.velocity) * .4;
        jogging = abs(player.velocity) * MOV_SPEED_INV;
      } else if (input_down()) {
        player.velocity += (-MOV_SPEED - player.velocity) * .4;
        jogging = abs(player.velocity) * MOV_SPEED_INV;
      } else {
        player.velocity *= .5;
        jogging = abs(player.velocity) * MOV_SPEED_INV;
      }

      // Rotação
      if (input_right()) {
        rot_speed = ROT_SPEED * delta;
        old_dir_x = player.dir.x;
        player.dir.x   = player.dir.x   * cos(-rot_speed) - player.dir.y   * sin(-rot_speed);
        player.dir.y   = old_dir_x       * sin(-rot_speed) + player.dir.y   * cos(-rot_speed);
        old_plane_x = player.plane.x;
        player.plane.x = player.plane.x  * cos(-rot_speed) - player.plane.y * sin(-rot_speed);
        player.plane.y = old_plane_x      * sin(-rot_speed) + player.plane.y * cos(-rot_speed);
      } else if (input_left()) {
        rot_speed = ROT_SPEED * delta;
        old_dir_x = player.dir.x;
        player.dir.x   = player.dir.x   * cos(rot_speed) - player.dir.y   * sin(rot_speed);
        player.dir.y   = old_dir_x       * sin(rot_speed) + player.dir.y   * cos(rot_speed);
        old_plane_x = player.plane.x;
        player.plane.x = player.plane.x  * cos(rot_speed) - player.plane.y * sin(rot_speed);
        player.plane.y = old_plane_x      * sin(rot_speed) + player.plane.y * cos(rot_speed);
      }

      view_height = abs(sin((double)millis() * JOGGING_SPEED)) * 6 * jogging;

      // Atualiza arma
      if (gun_pos > GUN_TARGET_POS) {
        gun_pos -= 1;
      } else if (gun_pos < GUN_TARGET_POS) {
        gun_pos += 2;
      } else if (!gun_fired && input_fire()) {
        gun_pos = GUN_SHOT_POS;
        gun_fired = true;
        fire();
      } else if (gun_fired && !input_fire()) {
        gun_fired = false;
      }
    } else {
      // Jogador morreu — abaixa a câmera
      if (view_height > -10) view_height -= 0.5;
      if (gun_pos > 1) gun_pos -= 2;

      // Após 3 s morto, reinicia voltando ao intro
      if (dead_timer == 0) dead_timer = millis();
      if (millis() - dead_timer > 3000) jumpTo(INTRO);
    }

    // Aplica movimento
    if (abs(player.velocity) > 0.003) {
      updatePosition(sto_level_1, &(player.pos),
        player.dir.x * player.velocity * delta,
        player.dir.y * player.velocity * delta);
    } else {
      player.velocity = 0;
    }

    updateEntities(sto_level_1);
    renderMap(sto_level_1, view_height);
    renderEntities(view_height);
    renderGun(gun_pos, jogging);

    if (fade > 0) {
      fadeScreen(fade);
      fade--;
      if (fade == 0) renderHud();
    } else {
      renderStats();
    }

    if (flash_screen > 0) {
      invert_screen = !invert_screen;
      flash_screen--;
    } else if (invert_screen) {
      invert_screen = false;
    }

    display.invertDisplay(invert_screen);
    display.display();

  } while (!exit_scene);
}
