#ifndef HORROR_LEVEL_H
#define HORROR_LEVEL_H

#include <raylib.h>

#define LEVEL_MAX_WALLS 1024

typedef struct Wall {
    Vector3 position;
    Vector3 size;
} Wall;

typedef struct Level {
    Wall walls[LEVEL_MAX_WALLS];
    int wallCount;

    Wall door;
    bool doorOpen;
    bool keyActive;

    Vector3 playerStartPos;
    Vector3 keyPos;
    Vector3 exitPos;
    Vector3 monsterStartPos;
    float monsterSpeed;
    float floorSize;
} Level;

void LevelGenerate(Level *level, int roomNumber, float playerHeight, float playerRunSpeed);
bool LevelCollidesWithWorld(const Level *level, Vector3 pos, float radius);
void LevelDraw(const Level *level);

#endif
