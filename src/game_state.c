#include "game_state.h"

#define PLAYER_MAX_HEALTH 100.0f
#define PLAYER_MAX_STAMINA 100.0f
#define STAMINA_DRAIN_PER_SECOND 35.0f
#define STAMINA_RECOVER_PER_SECOND 24.0f

static float ClampFloat(float value, float min, float max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

void GameStateInit(GameState *state) {
    state->health = PLAYER_MAX_HEALTH;
    state->maxHealth = PLAYER_MAX_HEALTH;
    state->stamina = PLAYER_MAX_STAMINA;
    state->maxStamina = PLAYER_MAX_STAMINA;
    state->elapsedTime = 0.0f;
    state->roomNumber = 1;
    state->hasKey = false;
}

void GameStateUpdate(GameState *state, float dt, bool isRunning) {
    state->elapsedTime += dt;

    if (isRunning) {
        state->stamina -= STAMINA_DRAIN_PER_SECOND * dt;
    } else {
        state->stamina += STAMINA_RECOVER_PER_SECOND * dt;
    }

    state->health = ClampFloat(state->health, 0.0f, state->maxHealth);
    state->stamina = ClampFloat(state->stamina, 0.0f, state->maxStamina);
}
