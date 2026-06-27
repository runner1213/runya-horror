#include "game.h"
#include "game_state.h"
#include "hud.h"
#include "level/level.h"

#include <math.h>
#include <raylib.h>

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720

#define PLAYER_RADIUS 0.25f
#define PLAYER_HEIGHT 1.75f
#define PLAYER_SPEED 3.0f
#define PLAYER_RUN_MULTIPLIER 1.8f
#define MOUSE_SENSITIVITY 0.003f

#define KEY_PICKUP_DISTANCE 1.2f
#define DOOR_INTERACT_DISTANCE 1.5f
#define LEVEL_EXIT_DISTANCE 0.7f
#define MONSTER_DAMAGE_DISTANCE 0.65f
#define MONSTER_DAMAGE_PER_SECOND 18.0f

typedef struct PlayerLook {
    float yaw;
    float pitch;
} PlayerLook;

static float DistanceSq2D(Vector3 a, Vector3 b) {
    float dx = a.x - b.x;
    float dz = a.z - b.z;
    return dx * dx + dz * dz;
}

static Texture2D CreateMonsterTexture(void) {
    Image img = GenImageColor(96, 128, BLANK);

    ImageDrawRectangle(&img, 30, 15, 36, 80, DARKGRAY);
    ImageDrawCircle(&img, 48, 25, 18, GRAY);
    ImageDrawCircle(&img, 40, 25, 3, WHITE);
    ImageDrawCircle(&img, 56, 25, 3, WHITE);

    for (int y = 0; y < 128; y += 8) {
        ImageDrawLine(&img, 20, y, 76, y + 20, BLACK);
    }

    Texture2D texture = LoadTextureFromImage(img);
    UnloadImage(img);

    return texture;
}

static Texture2D CreateItemTexture(void) {
    Image img = GenImageColor(64, 64, BLANK);

    ImageDrawRectangle(&img, 24, 12, 16, 40, LIGHTGRAY);
    ImageDrawRectangle(&img, 20, 44, 24, 8, GRAY);
    ImageDrawCircle(&img, 32, 12, 8, WHITE);

    Texture2D texture = LoadTextureFromImage(img);
    UnloadImage(img);

    return texture;
}

static void DrawPrompt(const char *text) {
    int fontSize = 24;
    int padding = 12;
    int textWidth = MeasureText(text, fontSize);
    int x = GetScreenWidth() / 2 - textWidth / 2;
    int y = GetScreenHeight() - 120;

    DrawRectangle(x - padding, y - padding / 2, textWidth + padding * 2, fontSize + padding,
                  (Color){ 0, 0, 0, 160 });
    DrawText(text, x, y, fontSize, RAYWHITE);
}

static void ResetCameraToLevel(Camera3D *camera, const Level *level, PlayerLook *look) {
    camera->position = level->playerStartPos;
    camera->target = (Vector3){ camera->position.x, PLAYER_HEIGHT, camera->position.z - 1.0f };
    look->yaw = PI;
    look->pitch = 0.0f;
}

static Vector3 UpdateLookAndGetForward(PlayerLook *look) {
    Vector2 mouse = GetMouseDelta();
    look->yaw -= mouse.x * MOUSE_SENSITIVITY;
    look->pitch -= mouse.y * MOUSE_SENSITIVITY;

    if (look->pitch > 1.2f) look->pitch = 1.2f;
    if (look->pitch < -1.2f) look->pitch = -1.2f;

    return (Vector3){
        sinf(look->yaw) * cosf(look->pitch),
        sinf(look->pitch),
        cosf(look->yaw) * cosf(look->pitch)
    };
}

static Vector3 GetLookForward(PlayerLook look) {
    return (Vector3){
        sinf(look.yaw) * cosf(look.pitch),
        sinf(look.pitch),
        cosf(look.yaw) * cosf(look.pitch)
    };
}

static Vector3 ReadMovement(PlayerLook look) {
    Vector3 forwardFlat = { sinf(look.yaw), 0.0f, cosf(look.yaw) };
    Vector3 rightFlat = { cosf(look.yaw), 0.0f, -sinf(look.yaw) };
    Vector3 move = { 0 };

    if (IsKeyDown(KEY_W)) {
        move.x += forwardFlat.x;
        move.z += forwardFlat.z;
    }
    if (IsKeyDown(KEY_S)) {
        move.x -= forwardFlat.x;
        move.z -= forwardFlat.z;
    }
    if (IsKeyDown(KEY_D)) {
        move.x -= rightFlat.x;
        move.z -= rightFlat.z;
    }
    if (IsKeyDown(KEY_A)) {
        move.x += rightFlat.x;
        move.z += rightFlat.z;
    }

    float len = sqrtf(move.x * move.x + move.z * move.z);
    if (len > 0.0f) {
        move.x /= len;
        move.z /= len;
    }

    return move;
}

static void MovePlayer(Camera3D *camera, const Level *level, Vector3 move, float speed, float dt) {
    Vector3 nextPos = camera->position;

    nextPos.x += move.x * speed * dt;
    if (!LevelCollidesWithWorld(level, nextPos, PLAYER_RADIUS)) {
        camera->position.x = nextPos.x;
    }

    nextPos = camera->position;
    nextPos.z += move.z * speed * dt;
    if (!LevelCollidesWithWorld(level, nextPos, PLAYER_RADIUS)) {
        camera->position.z = nextPos.z;
    }
}

static void UpdateMonster(Vector3 *monsterPos, const Camera3D *camera, const Level *level, float dt) {
    Vector3 toPlayer = {
        camera->position.x - monsterPos->x,
        0.0f,
        camera->position.z - monsterPos->z
    };
    float len = sqrtf(toPlayer.x * toPlayer.x + toPlayer.z * toPlayer.z);

    if (len <= 0.001f) {
        return;
    }

    toPlayer.x /= len;
    toPlayer.z /= len;

    Vector3 nextPos = *monsterPos;
    nextPos.x += toPlayer.x * level->monsterSpeed * dt;
    if (!LevelCollidesWithWorld(level, nextPos, PLAYER_RADIUS)) {
        monsterPos->x = nextPos.x;
    }

    nextPos = *monsterPos;
    nextPos.z += toPlayer.z * level->monsterSpeed * dt;
    if (!LevelCollidesWithWorld(level, nextPos, PLAYER_RADIUS)) {
        monsterPos->z = nextPos.z;
    }
}

static void GenerateCurrentRoom(Level *level, GameState *state, Camera3D *camera, Vector3 *monsterPos, PlayerLook *look) {
    LevelGenerate(level, state->roomNumber, PLAYER_HEIGHT, PLAYER_SPEED * PLAYER_RUN_MULTIPLIER);
    state->hasKey = false;
    *monsterPos = level->monsterStartPos;
    ResetCameraToLevel(camera, level, look);
}

void GameStart(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "rynner horror");
    SetTargetFPS(60);
    DisableCursor();
    SetRandomSeed((unsigned int)(GetTime() * 1000.0));

    Camera3D camera = { 0 };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 70.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    GameState state;
    GameStateInit(&state);

    Level level;
    Vector3 monsterPos = { 0 };
    PlayerLook look = { 0 };

    GenerateCurrentRoom(&level, &state, &camera, &monsterPos, &look);

    Texture2D monsterTexture = CreateMonsterTexture();
    Texture2D itemTexture = CreateItemTexture();

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        Vector3 forward = UpdateLookAndGetForward(&look);
        Vector3 move = ReadMovement(look);
        bool isMoving = move.x != 0.0f || move.z != 0.0f;
        bool isRunning = isMoving && IsKeyDown(KEY_LEFT_SHIFT) && state.stamina > 0.0f;
        float currentSpeed = isRunning ? PLAYER_SPEED * PLAYER_RUN_MULTIPLIER : PLAYER_SPEED;

        GameStateUpdate(&state, dt, isRunning);
        MovePlayer(&camera, &level, move, currentSpeed, dt);
        UpdateMonster(&monsterPos, &camera, &level, dt);

        float keyDistSq = DistanceSq2D(camera.position, level.keyPos);
        float doorDistSq = DistanceSq2D(camera.position, level.door.position);
        float exitDistSq = DistanceSq2D(camera.position, level.exitPos);
        bool nearKey = level.keyActive && keyDistSq < KEY_PICKUP_DISTANCE * KEY_PICKUP_DISTANCE;
        bool nearDoor = doorDistSq < DOOR_INTERACT_DISTANCE * DOOR_INTERACT_DISTANCE;

        if (nearKey && IsKeyPressed(KEY_E)) {
            level.keyActive = false;
            state.hasKey = true;
            nearKey = false;
        }

        if (!level.doorOpen && state.hasKey && nearDoor && IsKeyPressed(KEY_E)) {
            level.doorOpen = true;
            state.hasKey = false;
            nearDoor = false;
        }

        if (level.doorOpen && exitDistSq < LEVEL_EXIT_DISTANCE * LEVEL_EXIT_DISTANCE) {
            state.roomNumber++;
            GenerateCurrentRoom(&level, &state, &camera, &monsterPos, &look);
            forward = GetLookForward(look);
        }

        if (DistanceSq2D(camera.position, monsterPos) < MONSTER_DAMAGE_DISTANCE * MONSTER_DAMAGE_DISTANCE) {
            state.health -= MONSTER_DAMAGE_PER_SECOND * dt;
        }

        if (state.health <= 0.0f) {
            GameStateInit(&state);
            GenerateCurrentRoom(&level, &state, &camera, &monsterPos, &look);
        }

        camera.target = (Vector3){
            camera.position.x + forward.x,
            camera.position.y + forward.y,
            camera.position.z + forward.z
        };

        BeginDrawing();
        ClearBackground(BLACK);

        BeginMode3D(camera);
        LevelDraw(&level);
        DrawBillboard(camera, monsterTexture, monsterPos, 2.0f, WHITE);
        if (level.keyActive) {
            DrawBillboard(camera, itemTexture, level.keyPos, 0.7f, WHITE);
        }
        EndMode3D();

        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){ 0, 0, 0, 35 });
        HudDraw(&state);

        if (nearKey) {
            DrawPrompt("Press E to pick up key");
        } else if (!level.doorOpen && nearDoor && state.hasKey) {
            DrawPrompt("Press E to open door");
        } else if (!level.doorOpen && nearDoor) {
            DrawPrompt("Find the key");
        }

        int x = GetScreenWidth() / 2;
        int y = GetScreenHeight() / 2;

        DrawCircle(x, y, 4.0f, (Color){ 0, 0, 0, 180 });
        DrawCircle(x, y, 2.0f, WHITE);
        EndDrawing();
    }

    UnloadTexture(monsterTexture);
    UnloadTexture(itemTexture);
    CloseWindow();
}
