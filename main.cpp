/**
 * Author: Pengcheng Wang
 * Assignment: Simple 2D Scene
 * Date due: 2025-09-27, 11:59pm
 * I pledge that I have completed this assignment without
 * collaborating with anyone else, in conformance with the
 * NYU School of Engineering Policies and Procedures on
 * Academic Misconduct.
 */

#include "CS3113/cs3113.h"
#include <math.h>

enum Member { Knight, Mouse, Turtle, Hugging };

// Global Constants
constexpr int   SCREEN_WIDTH  = 1600 / 2,
                SCREEN_HEIGHT = 900 / 2,
                FPS           = 60,
                SIZE          = 100,
                FRAME_LIMIT   = 100;
constexpr float MAX_AMP       = 10.0f;
constexpr float MIN_DECT      = 0.2f;

constexpr const char   *BG_COLOUR[] = { "#d100ff", "#ff00aa", "#ff0000", "#ff3200", "#ff6300" };
constexpr Vector2       SCREEN      = { SCREEN_WIDTH, SCREEN_HEIGHT };
constexpr Vector2       ORIGIN      = { SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 };
constexpr Vector2       BASE_SIZE   = { (float) SIZE, (float) SIZE };
constexpr size_t        NUM_MEMBERS = 4;

constexpr const char   *ALBUM_COVER_FP[] = { "assets/walking.png", "assets/evil_mouse.png",
                                             "assets/cat_turtle.png", "assets/need_hugging.png" };

// Global Variables
AppStatus gAppStatus                   = RUNNING;
float     gScaleFactor                 = SIZE;
float     gPulseTime                   = 0.0f;
float     gPulseFactor[NUM_MEMBERS]    = {0.0f, 0.0f, 0.0f, 2.0f};
float     gAngle[NUM_MEMBERS]          = {0.0f, 0.0f, 0.0f, 0.0f};
float     gRotateSpeed[NUM_MEMBERS]    = {0.0f, 0.0f, 0.0f, 1.0f};
Vector2   gPosition[NUM_MEMBERS]       = {ORIGIN, ORIGIN, ORIGIN, ORIGIN};
Vector2   gScale[NUM_MEMBERS]          = {BASE_SIZE, BASE_SIZE, BASE_SIZE, BASE_SIZE};

Texture2D gTexture[NUM_MEMBERS];
Rectangle gTextureArea[NUM_MEMBERS];
Vector2   gUVMapping[NUM_MEMBERS]      = {{-1.0f, -1.0f}, {+1.0f, -1.0f},
                                          {-1.0f, +1.0f}, {+1.0f, +1.0f}};
Vector2   gSpeed[NUM_MEMBERS]          = {{-3.0000f, -3.0000f}, {+5.0000f, +0.0000f},
                                          {-0.0000f, +0.0000f}, {+0.0000f, +0.0000f}};
Vector2   gAcceleration[NUM_MEMBERS]   = {{+0.0000f, +0.0000f}, {+0.0000f, +9.8000f},
                                          {+5.0000f, +0.0000f}, {+0.0000f, +0.0000f}};

int     gFrameCount                                 = 0;
int     gCurrentBackground                          = 0;
float   gPreviousTime                               = 0.0f;
float   gCollisionTime[NUM_MEMBERS][NUM_MEMBERS]    = { 0.0f };

// for Knight object
enum        Direction { UP, DOWN, LEFT, RIGHT };
int         KnightTexture[4]    = { 0, 2, 1, 3 };
float       TextureSubW         = 0.0f;
float       TextureSubH         = 0.0f;
Direction   TextureDirection    = DOWN;
int         TextureMovement     = 5;

// Function Declarations
void initialise();
void processInput();
void update();
void render();
void shutdown();

// Function Definitions

// vector operations
static inline Vector2 operator+(const Vector2 &lhs, const Vector2 &rhs) { return { lhs.x + rhs.x, lhs.y + rhs.y }; }
static inline Vector2 operator-(const Vector2 &lhs, const Vector2 &rhs) { return { lhs.x - rhs.x, lhs.y - rhs.y }; }
static inline Vector2 operator*(const Vector2 &lhs, const Vector2 &rhs) { return { lhs.x * rhs.x, lhs.y * rhs.y }; }
static inline Vector2 operator+(const Vector2 &lhs, float f) { return { lhs.x + f, lhs.y + f }; }
static inline Vector2 operator*(const Vector2 &lhs, float f) { return { lhs.x * f, lhs.y * f }; }
static inline float length(const Vector2 &lhs) { return sqrt(lhs.x * lhs.x + lhs.y * lhs.y); }
static inline float distance(const Vector2 &lhs, const Vector2 &rhs) { return length(lhs - rhs); }
static inline void swap(Vector2 &lhs, Vector2 &rhs) { Vector2 tmp = lhs; lhs = rhs; rhs = tmp; }

static inline void keepInScreen(Vector2 &pos, Vector2 &speed, const Vector2 &floors, const Vector2 &ceils) {
    auto keep = [](float &x, float &mov, float min, float max) {
        mov = (x < min or x > max) ? -mov : mov;
        x = x < min ? min : x > max ? max : x;
    };
    keep(pos.x, speed.x, floors.x, ceils.x);
    keep(pos.y, speed.y, floors.y, ceils.y);
}

void initialise()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Textures");

    for (size_t i = 0; i < NUM_MEMBERS; ++i) {
        gTexture[i] = LoadTexture(ALBUM_COVER_FP[i]);
        gTextureArea[i] = { 0.0f, 0.0f, float(gTexture[i].width), float(gTexture[i].height) };
        gPosition[i] = gPosition[i] + BASE_SIZE * gUVMapping[i];

        // initialize timers for collision detection
        // avoid shaking
        for (size_t j = 0; j < NUM_MEMBERS; ++j) {
            gCollisionTime[i][j] = -MIN_DECT;
        }
    }

    // set the default status of knight object
    TextureSubW = gTexture[Knight].width / 9.0f;
    TextureSubH = gTexture[Knight].height / 4.0f;
    gTextureArea[Knight] = {
        .x = TextureSubW * TextureMovement,
        .y = TextureSubH * TextureDirection + 1.0f,
        .width = TextureSubW,
        .height = TextureSubH,
    };

    SetTargetFPS(FPS);
}

void processInput() 
{
    if (WindowShouldClose()) gAppStatus = TERMINATED;
}

void update()
{
    float CurrentTime = GetTime();
    float DeltaTime = CurrentTime - gPreviousTime;
    gPreviousTime = CurrentTime;

    // collision detection
    for (size_t i = 0; i < NUM_MEMBERS; ++i) {
        for (size_t j = i + 1; j < NUM_MEMBERS; ++j) {
            if (distance(gPosition[i], gPosition[j]) < SIZE) {
                if (CurrentTime - gCollisionTime[i][j] < MIN_DECT) continue;

                gCollisionTime[i][j] = CurrentTime;
                swap(gSpeed[i], gSpeed[j]);
            }
        }
    }

    // time-dependent logical
    gPulseTime += 1.0 * DeltaTime;

    for (size_t i = 0; i < NUM_MEMBERS; ++i) {
        // scaling
        gScale[i] = BASE_SIZE + MAX_AMP * cos(gPulseTime) * gPulseFactor[i];
        Vector2 ObjectCeil = SCREEN - gScale[i] * 0.5f;
        Vector2 ObjectFloor = gScale[i] * 0.5f;

        // rotation
        gAngle[i] = 360 * sin(gPulseTime) * gRotateSpeed[i];

        // movement
        Vector2 &pos = gPosition[i];
        Vector2 &speed = gSpeed[i];
        Vector2 &accel = gAcceleration[i];
        speed = speed + accel * DeltaTime;
        pos = pos + speed * DeltaTime * 20;

        keepInScreen(pos, speed, ObjectFloor, ObjectCeil);
    }

    // frame-dependent logical
    gFrameCount++;
    if (gFrameCount >= FRAME_LIMIT) {
        gFrameCount = 0;  // reset counter

        // advance to next background
        gCurrentBackground = (gCurrentBackground + 1) % (sizeof(BG_COLOUR) / sizeof(*BG_COLOUR));
    }

    // change texture based on the status of movement
    TextureMovement = (TextureMovement + (gFrameCount % 7 == 0)) % 9;
    TextureDirection =  gSpeed[Knight].x < 0 ? LEFT :
                        gSpeed[Knight].x > 0 ? RIGHT :
                        gSpeed[Knight].y < 0 ? UP : DOWN;
    gTextureArea[Knight] = {
        .x = TextureSubW * TextureMovement,
        .y = TextureSubH * KnightTexture[TextureDirection] + 1.0f,
        .width = TextureSubW,
        .height = TextureSubH,
    };
}

void render()
{
    BeginDrawing();
    ClearBackground(ColorFromHex(BG_COLOUR[gCurrentBackground]));

    for (size_t i = 0; i < NUM_MEMBERS; ++i) {
        // Destination rectangle – centred on gPosition
        Rectangle destinationArea = {
            gPosition[i].x,
            gPosition[i].y,
            gScale[i].x,
            gScale[i].y
        };
    
        // Origin inside the destination rectangle (centre of sprite)
        Vector2 objectOrigin = {
            gScale[i].x / 2.0f,
            gScale[i].y / 2.0f
        };
    
        // Render the texture on screen
        DrawTexturePro(
            gTexture[i], 
            gTextureArea[i], 
            destinationArea, 
            objectOrigin, 
            gAngle[i], 
            WHITE
        );
    }

    EndDrawing();
}


void shutdown() { CloseWindow(); }

int main(void)
{
    initialise();

    while (gAppStatus == RUNNING)
    {
        processInput();
        update();
        render();
    }

    shutdown();

    return 0;
}