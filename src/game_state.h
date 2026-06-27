#ifndef HORROR_GAME_STATE_H
#define HORROR_GAME_STATE_H

#include <stdbool.h>

typedef struct GameState {
    float health;
    float maxHealth;
    float stamina;
    float maxStamina;
    float elapsedTime;
    int roomNumber;
    bool hasKey;
} GameState;

void GameStateInit(GameState *state);
void GameStateUpdate(GameState *state, float dt, bool isRunning);

#endif
