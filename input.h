#pragma once

// Demo AI sem botões físicos — máquina de estados WANDERING / TURNING / AVOIDING
// updateDemoAI() consulta o estado do jogo (wallDistanceAhead, detectEnemyAhead)
// e atualiza variáveis internas que as funções input_*() leem a cada frame.

void input_setup();
void updateDemoAI();

bool input_up();
bool input_down();
bool input_left();
bool input_right();
bool input_fire();
