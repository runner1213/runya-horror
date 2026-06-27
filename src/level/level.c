#include "level.h"

#include <math.h>
#include <string.h>

#define LEVEL_GRID_MAX 35
#define LEVEL_CELL_SIZE 2.0f
#define LEVEL_WALL_HEIGHT 2.0f
#define LEVEL_WALL_THICKNESS 0.35f

typedef struct GridCell {
    int x;
    int z;
} GridCell;

static float ClampFloat(float value, float min, float max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

static float DistanceSq2D(Vector3 a, Vector3 b) {
    float dx = a.x - b.x;
    float dz = a.z - b.z;
    return dx * dx + dz * dz;
}

static Vector3 CellToWorld(int x, int z, int width, int height, float y) {
    return (Vector3){
        ((float)x - (float)(width - 1) * 0.5f) * LEVEL_CELL_SIZE,
        y,
        ((float)z - (float)(height - 1) * 0.5f) * LEVEL_CELL_SIZE
    };
}

static void AddWall(Level *level, Vector3 position, Vector3 size) {
    if (level->wallCount >= LEVEL_MAX_WALLS) {
        return;
    }

    level->walls[level->wallCount++] = (Wall){ position, size };
}

static bool CheckCircleAABB(float px, float pz, float radius, Wall wall) {
    float minX = wall.position.x - wall.size.x / 2.0f;
    float maxX = wall.position.x + wall.size.x / 2.0f;
    float minZ = wall.position.z - wall.size.z / 2.0f;
    float maxZ = wall.position.z + wall.size.z / 2.0f;

    float closestX = fmaxf(minX, fminf(px, maxX));
    float closestZ = fmaxf(minZ, fminf(pz, maxZ));
    float dx = px - closestX;
    float dz = pz - closestZ;

    return dx * dx + dz * dz < radius * radius;
}

static void ShuffleDirections(int dirs[4]) {
    for (int i = 3; i > 0; i--) {
        int j = GetRandomValue(0, i);
        int temp = dirs[i];
        dirs[i] = dirs[j];
        dirs[j] = temp;
    }
}

static void CarveMaze(bool open[LEVEL_GRID_MAX][LEVEL_GRID_MAX], int width, int height, GridCell start) {
    GridCell stack[LEVEL_GRID_MAX * LEVEL_GRID_MAX];
    int stackCount = 0;

    open[start.z][start.x] = true;
    stack[stackCount++] = start;

    while (stackCount > 0) {
        GridCell current = stack[stackCount - 1];
        int dirs[4] = { 0, 1, 2, 3 };
        bool carved = false;

        ShuffleDirections(dirs);

        for (int i = 0; i < 4; i++) {
            int dx = 0;
            int dz = 0;

            if (dirs[i] == 0) dz = -2;
            if (dirs[i] == 1) dx = 2;
            if (dirs[i] == 2) dz = 2;
            if (dirs[i] == 3) dx = -2;

            int nx = current.x + dx;
            int nz = current.z + dz;

            if (nx <= 0 || nx >= width - 1 || nz <= 0 || nz >= height - 1 || open[nz][nx]) {
                continue;
            }

            open[current.z + dz / 2][current.x + dx / 2] = true;
            open[nz][nx] = true;
            stack[stackCount++] = (GridCell){ nx, nz };
            carved = true;
            break;
        }

        if (!carved) {
            stackCount--;
        }
    }
}

static GridCell FindFarthestOpenCell(bool open[LEVEL_GRID_MAX][LEVEL_GRID_MAX], int width, int height, GridCell from) {
    GridCell best = from;
    int bestDist = -1;

    for (int z = 1; z < height - 1; z++) {
        for (int x = 1; x < width - 1; x++) {
            if (!open[z][x]) {
                continue;
            }

            int dx = x - from.x;
            int dz = z - from.z;
            int dist = dx * dx + dz * dz;

            if (dist > bestDist) {
                best = (GridCell){ x, z };
                bestDist = dist;
            }
        }
    }

    return best;
}

static GridCell FindExitCell(bool open[LEVEL_GRID_MAX][LEVEL_GRID_MAX], int width, GridCell from) {
    GridCell best = { 1, 1 };
    int bestDist = -1;

    for (int x = 1; x < width - 1; x++) {
        if (!open[1][x]) {
            continue;
        }

        int dx = x - from.x;
        int dz = 1 - from.z;
        int dist = dx * dx + dz * dz;

        if (dist > bestDist) {
            best = (GridCell){ x, 1 };
            bestDist = dist;
        }
    }

    return best;
}

static GridCell FindDistantKeyCell(bool open[LEVEL_GRID_MAX][LEVEL_GRID_MAX], int width, int height, GridCell start, GridCell exit) {
    GridCell best = start;
    int bestScore = -1;

    for (int z = 1; z < height - 1; z++) {
        for (int x = 1; x < width - 1; x++) {
            if (!open[z][x]) {
                continue;
            }
            if (x == exit.x && z == exit.z) {
                continue;
            }

            int startDx = x - start.x;
            int startDz = z - start.z;
            int exitDx = x - exit.x;
            int exitDz = z - exit.z;
            int startDist = startDx * startDx + startDz * startDz;
            int exitDist = exitDx * exitDx + exitDz * exitDz;
            int smallerDist = startDist < exitDist ? startDist : exitDist;
            int score = smallerDist * 4 + startDist;

            if (score > bestScore) {
                best = (GridCell){ x, z };
                bestScore = score;
            }
        }
    }

    return best;
}

void LevelGenerate(Level *level, int roomNumber, float playerHeight, float playerRunSpeed) {
    memset(level, 0, sizeof(*level));

    int gridSize = 9 + (roomNumber - 1) * 2;
    if (gridSize > LEVEL_GRID_MAX) {
        gridSize = LEVEL_GRID_MAX;
    }
    if (gridSize % 2 == 0) {
        gridSize--;
    }

    bool open[LEVEL_GRID_MAX][LEVEL_GRID_MAX] = { false };
    GridCell start = { 1, gridSize - 2 };

    CarveMaze(open, gridSize, gridSize, start);

    GridCell exit = FindExitCell(open, gridSize, start);
    GridCell key = FindDistantKeyCell(open, gridSize, gridSize, start, exit);

    int doorBorderZ = 0;
    open[doorBorderZ][exit.x] = false;

    level->floorSize = (float)gridSize * LEVEL_CELL_SIZE;
    level->playerStartPos = CellToWorld(start.x, start.z, gridSize, gridSize, playerHeight);
    level->keyPos = CellToWorld(key.x, key.z, gridSize, gridSize, 0.5f);
    level->monsterStartPos = CellToWorld(exit.x, exit.z, gridSize, gridSize, 1.0f);

    GridCell monsterCell = FindFarthestOpenCell(open, gridSize, gridSize, start);
    level->monsterStartPos = CellToWorld(monsterCell.x, monsterCell.z, gridSize, gridSize, 1.0f);

    Vector3 doorPos = CellToWorld(exit.x, doorBorderZ, gridSize, gridSize, 1.0f);
    level->door = (Wall){
        doorPos,
        (Vector3){ LEVEL_CELL_SIZE * 0.75f, LEVEL_WALL_HEIGHT, LEVEL_WALL_THICKNESS }
    };
    level->exitPos = (Vector3){ doorPos.x, 0.0f, doorPos.z - LEVEL_CELL_SIZE * 0.85f };

    level->doorOpen = false;
    level->keyActive = true;
    level->monsterSpeed = ClampFloat(1.2f + (float)(roomNumber - 1) * 0.25f, 1.2f, playerRunSpeed);

    for (int z = 0; z < gridSize; z++) {
        for (int x = 0; x < gridSize; x++) {
            if (open[z][x]) {
                continue;
            }

            if (x == exit.x && z == doorBorderZ) {
                continue;
            }

            Vector3 pos = CellToWorld(x, z, gridSize, gridSize, 1.0f);
            AddWall(level, pos, (Vector3){ LEVEL_CELL_SIZE, LEVEL_WALL_HEIGHT, LEVEL_CELL_SIZE });
        }
    }
}

bool LevelCollidesWithWorld(const Level *level, Vector3 pos, float radius) {
    for (int i = 0; i < level->wallCount; i++) {
        if (CheckCircleAABB(pos.x, pos.z, radius, level->walls[i])) {
            return true;
        }
    }

    if (!level->doorOpen && CheckCircleAABB(pos.x, pos.z, radius, level->door)) {
        return true;
    }

    return false;
}

void LevelDraw(const Level *level) {
    DrawPlane((Vector3){ 0, 0, 0 }, (Vector2){ level->floorSize, level->floorSize }, (Color){ 35, 35, 35, 255 });
    DrawCube((Vector3){ level->exitPos.x, -0.03f, level->exitPos.z },
             LEVEL_CELL_SIZE * 0.9f, 0.04f, LEVEL_CELL_SIZE * 1.4f, (Color){ 42, 42, 42, 255 });

    for (int i = 0; i < level->wallCount; i++) {
        DrawCube(level->walls[i].position, level->walls[i].size.x, level->walls[i].size.y, level->walls[i].size.z,
                 (Color){ 88, 88, 88, 255 });
        DrawCubeWires(level->walls[i].position, level->walls[i].size.x, level->walls[i].size.y, level->walls[i].size.z,
                      (Color){ 24, 24, 24, 255 });
    }

    if (!level->doorOpen) {
        DrawCube(level->door.position, level->door.size.x, level->door.size.y, level->door.size.z,
                 (Color){ 40, 40, 40, 255 });
        DrawCubeWires(level->door.position, level->door.size.x, level->door.size.y, level->door.size.z, BLACK);
    }
}
