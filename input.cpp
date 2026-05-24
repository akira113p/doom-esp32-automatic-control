#include "input.h"
#include "game.h"
#include <Arduino.h>
#include <esp_random.h>

enum DemoState { DS_WANDERING, DS_TURNING, DS_AVOIDING };

static DemoState demo_state              = DS_WANDERING;
static bool      demo_turning_right      = false;
static bool      demo_avoiding_right     = false;
static uint32_t  demo_state_start        = 0;
static uint32_t  demo_turn_duration      = 0;
static uint32_t  demo_next_turn          = 0;
static uint32_t  demo_last_fire          = 0;
static uint8_t   demo_avoid_inversions   = 0;
static bool      demo_last_avoid_dir     = false;
static uint8_t   demo_same_dir_count     = 0;
static uint32_t  demo_force_wander_until = 0;
static bool      demo_aiming             = false;
static uint32_t  demo_stop_until         = 0;
static double    demo_dist_ahead         = 100;

void input_setup() {
  uint32_t now = millis();
  demo_state              = DS_WANDERING;
  demo_state_start        = now;
  demo_next_turn          = now + 2000 + (esp_random() % 3001);
  demo_turning_right      = false;
  demo_avoiding_right     = false;
  demo_avoid_inversions   = 0;
  demo_last_avoid_dir     = false;
  demo_same_dir_count     = 0;
  demo_force_wander_until = 0;
  demo_aiming             = false;
  demo_stop_until         = 0;
  demo_last_fire          = now;
  demo_dist_ahead         = 100.0;
}

bool input_up() {
  if (demo_force_wander_until > millis()) return true;
  if (demo_aiming)                        return false;
  if (millis() < demo_stop_until)         return false;
  switch (demo_state) {
    case DS_WANDERING: return true;
    case DS_TURNING:   return demo_dist_ahead > 2.5;
    case DS_AVOIDING:  return false;
  }
  return false;
}

bool input_down() { return false; }

bool input_right() {
  if (demo_force_wander_until > millis()) return false;
  switch (demo_state) {
    case DS_WANDERING: return false;
    case DS_TURNING:   return  demo_turning_right;
    case DS_AVOIDING:  return  demo_avoiding_right;
  }
  return false;
}

bool input_left() {
  if (demo_force_wander_until > millis()) return false;
  switch (demo_state) {
    case DS_WANDERING: return false;
    case DS_TURNING:   return !demo_turning_right;
    case DS_AVOIDING:  return !demo_avoiding_right;
  }
  return false;
}

bool input_fire() { return millis() - demo_last_fire < 100; }

void updateDemoAI() {
  uint32_t now = millis();

  // Escape forçado: anda reto sem nenhuma outra lógica
  if (now < demo_force_wander_until) return;

  // Mira/tiro (independente da máquina de estados de movimento)
  demo_aiming = detectEnemyAhead();
  if (demo_aiming) {
    demo_stop_until = now + 200;
    demo_last_fire  = now;
  } else if (now - demo_last_fire >= 1500) {
    demo_last_fire = now;
  }

  // Cache da distância à parede frontal (input_up consulta isto)
  demo_dist_ahead = wallDistanceAhead();

  // Parede detectada — entra em AVOIDING de qualquer estado
  if (demo_dist_ahead < 3.5 && demo_state != DS_AVOIDING) {
    bool dir = (esp_random() & 1u) != 0;
    // Anti-repetição: máximo 2 vezes seguidas na mesma direção
    if (dir == demo_last_avoid_dir && demo_same_dir_count >= 2) {
      dir = !dir;
    }
    if (dir == demo_last_avoid_dir) demo_same_dir_count++;
    else                            demo_same_dir_count = 1;
    demo_last_avoid_dir   = dir;
    demo_avoiding_right   = dir;
    demo_avoid_inversions = 0;
    demo_state            = DS_AVOIDING;
    demo_state_start      = now;
    return;
  }

  switch (demo_state) {
    case DS_WANDERING:
      if (now >= demo_next_turn) {
        demo_turning_right = (esp_random() & 1u) != 0;
        demo_turn_duration = 300 + (esp_random() % 501); // 300–800ms
        demo_state         = DS_TURNING;
        demo_state_start   = now;
      }
      break;

    case DS_TURNING:
      if (now - demo_state_start >= demo_turn_duration) {
        demo_state       = DS_WANDERING;
        demo_state_start = now;
        demo_next_turn   = now + 2000 + (esp_random() % 3001); // 2–5s
      }
      break;

    case DS_AVOIDING:
      if (demo_dist_ahead > 4.5) {
        demo_state       = DS_WANDERING;
        demo_state_start = now;
        demo_next_turn   = now + 2000 + (esp_random() % 3001);
      } else if (now - demo_state_start > 2500) {
        if (demo_avoid_inversions >= 3) {
          // Três inversões e ainda preso — força andar 500ms reto
          demo_force_wander_until = now + 500;
          demo_state              = DS_WANDERING;
          demo_state_start        = now;
          demo_next_turn          = now + 2500 + (esp_random() % 3001);
          demo_avoid_inversions   = 0;
        } else {
          demo_avoiding_right = !demo_avoiding_right;
          demo_avoid_inversions++;
          demo_state_start    = now;
        }
      }
      break;
  }
}
