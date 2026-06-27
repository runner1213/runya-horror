#include "hud.h"

#include <raylib.h>
#include <stdio.h>

#define HUD_MARGIN 20
#define HUD_BAR_WIDTH 260
#define HUD_BAR_HEIGHT 18

static float SafeRatio(float value, float max) {
    if (max <= 0.0f) return 0.0f;

    float ratio = value / max;
    if (ratio < 0.0f) return 0.0f;
    if (ratio > 1.0f) return 1.0f;

    return ratio;
}

static void DrawHudBar(int x, int y, int width, int height, float value, float max, Color fill, const char *label) {
    const float ratio = SafeRatio(value, max);
    const int fillWidth = (int)((float)width * ratio);

    DrawRectangle(x - 2, y - 2, width + 4, height + 4, (Color){ 8, 8, 10, 220 });
    DrawRectangle(x, y, width, height, (Color){ 35, 35, 38, 230 });
    DrawRectangle(x, y, fillWidth, height, fill);
    DrawRectangleLines(x, y, width, height, (Color){ 190, 190, 190, 150 });

    DrawText(label, x, y - 18, 16, LIGHTGRAY);

    char valueText[32];
    snprintf(valueText, sizeof(valueText), "%d/%d", (int)value, (int)max);
    DrawText(valueText, x + width + 10, y - 1, 16, LIGHTGRAY);
}

static void FormatTime(float seconds, char *buffer, int bufferSize) {
    int totalSeconds = (int)seconds;
    int minutes = totalSeconds / 60;
    int secs = totalSeconds % 60;

    snprintf(buffer, bufferSize, "%02d:%02d", minutes, secs);
}

void HudDraw(const GameState *state) {
    DrawHudBar(HUD_MARGIN, HUD_MARGIN + 18, HUD_BAR_WIDTH, HUD_BAR_HEIGHT,
               state->health, state->maxHealth, (Color){ 210, 45, 55, 255 }, "HP");

    DrawHudBar(HUD_MARGIN, HUD_MARGIN + 62, HUD_BAR_WIDTH, HUD_BAR_HEIGHT,
               state->stamina, state->maxStamina, (Color){ 70, 180, 255, 255 }, "STAMINA");

    char timeText[32];
    char roomText[32];
    FormatTime(state->elapsedTime, timeText, sizeof(timeText));
    snprintf(roomText, sizeof(roomText), "ROOM %d", state->roomNumber);

    int timeWidth = MeasureText(timeText, 24);
    int roomWidth = MeasureText(roomText, 24);
    int right = GetScreenWidth() - HUD_MARGIN;

    DrawText(timeText, right - timeWidth, HUD_MARGIN, 24, RAYWHITE);
    DrawText(roomText, right - roomWidth, HUD_MARGIN + 30, 24, LIGHTGRAY);
}
