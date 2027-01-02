
#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>

#define GREEN C2D_Color32(80, 255, 60, 255)
#define BLACK C2D_Color32(0, 0, 0, 255)

#define MESSAGE_COUNT 5
#define MESSAGE_TIME 3000
#define TALK_TIME 2400

#define INTRO_DURATION (MESSAGE_COUNT * MESSAGE_TIME)

#define SAVE_PATH "sdmc:/3ds/Annoyer/settings.dat"
#define SAVE_MAGIC 0x414E4E59
#define SAVE_VERSION 1

#define PERSONALITY_NONE 0
#define PERSONALITY_MEAN 1
#define PERSONALITY_KIND 2

// Rare button chance: 1 in 100 valid swipes.
#define SECRET_CHANCE 100

// Fake crash display duration.
#define CRASH_DURATION 3500

typedef struct
{
    uint32_t magic;
    uint16_t version;

    uint8_t setupComplete;
    uint8_t birthdayEnabled;

    uint8_t personality;
    uint8_t birthdayDay;
    uint8_t birthdayMonth;

    // Reuses the old structure's padding byte.
    uint8_t crashEventUsed;

    uint16_t birthdayYear;

    int32_t lastPersonalityRollDate;
    int32_t lastBirthdayEventYear;

} AnnoyerSave;

static const char* messages[MESSAGE_COUNT] = {
    "HELLO, HOST.",
    "I AM ANNOYER.",
    "YOUR CONSOLE IS MINE.",
    "...",
    "WHY ARE YOU STARING?"
};

// Default settings
static void defaultSettings(AnnoyerSave* settings)
{
    memset(settings, 0, sizeof(AnnoyerSave));

    settings->magic = SAVE_MAGIC;
    settings->version = SAVE_VERSION;

    settings->setupComplete = 0;
    settings->birthdayEnabled = 1;
    settings->personality = PERSONALITY_NONE;
    settings->crashEventUsed = 0;
}

// Prepare save directory
static void prepareSaveDirectory(void)
{
    mkdir("sdmc:/3ds", 0777);
    mkdir("sdmc:/3ds/Annoyer", 0777);
}

// Save settings
static bool saveSettings(const AnnoyerSave* settings)
{
    prepareSaveDirectory();

    FILE* file = fopen(SAVE_PATH, "wb");

    if (file == NULL)
        return false;

    size_t written = fwrite(
        settings,
        sizeof(AnnoyerSave),
        1,
        file
    );

    int flushResult = fflush(file);
    int closeResult = fclose(file);

    return written == 1 &&
           flushResult == 0 &&
           closeResult == 0;
}

// Validate settings
static bool validSettings(const AnnoyerSave* settings)
{
    if (settings->magic != SAVE_MAGIC)
        return false;

    if (settings->version != SAVE_VERSION)
        return false;

    if (settings->setupComplete > 1)
        return false;

    if (settings->birthdayEnabled > 1)
        return false;

    if (settings->personality > PERSONALITY_KIND)
        return false;

    if (settings->birthdayDay > 31)
        return false;

    if (settings->birthdayMonth > 12)
        return false;

    if (settings->birthdayYear > 9999)
        return false;

    if (settings->crashEventUsed > 1)
        return false;

    return true;
}

// Load settings
static bool loadSettings(AnnoyerSave* settings)
{
    FILE* file = fopen(SAVE_PATH, "rb");

    if (file == NULL)
        return false;

    AnnoyerSave loaded;

    size_t read = fread(
        &loaded,
        sizeof(AnnoyerSave),
        1,
        file
    );

    fclose(file);

    if (read != 1)
        return false;

    if (!validSettings(&loaded))
        return false;

    *settings = loaded;

    return true;
}

// Draw line
static void drawLine(float x1, float y1,
                     float x2, float y2)
{
    C2D_DrawLine(
        x1, y1, GREEN,
        x2, y2, GREEN,
        3.0f, 0.0f
    );
}

// Complete circular eyes
static void drawEye(float cx, float cy, bool blink)
{
    if (blink)
    {
        drawLine(cx - 27, cy, cx + 27, cy);
        return;
    }

    float previousX = cx + 27.0f;
    float previousY = cy;

    for (int i = 1; i <= 48; i++)
    {
        float angle =
            6.2831853f * (float)i / 48.0f;

        float x = cx + 27.0f * cosf(angle);
        float y = cy + 27.0f * sinf(angle);

        drawLine(previousX, previousY, x, y);

        previousX = x;
        previousY = y;
    }
}

// ECG mouth
static void drawWaveform(bool talking, int phase)
{
    const float wave[16] = {
        0, 0, -4, 4,
        0, 0, -8, 12,
        -34, 27, -5, 0,
        0, 0, 0, 0
    };

    float startX = 65.0f;
    float baseline = 170.0f;

    if (!talking)
    {
        drawLine(65, baseline, 335, baseline);
        return;
    }

    for (int i = 0; i < 16; i++)
    {
        int a = (i + phase) % 16;
        int b = (i + phase + 1) % 16;

        float x1 = startX + i * 17.0f;
        float x2 = startX + (i + 1) * 17.0f;

        float y1 = baseline + wave[a];
        float y2 = baseline + wave[b];

        drawLine(x1, y1, x2, y2);
    }
}

// Fake crash screen
static void showFakeCrash(
    C3D_RenderTarget* top,
    PrintConsole* bottomScreen,
    C2D_Text* crashTitle,
    C2D_Text* crashStatus
)
{
    u64 crashStart = osGetTime();

    while (aptMainLoop() &&
           osGetTime() - crashStart < CRASH_DURATION)
    {
        hidScanInput();

        consoleSelect(bottomScreen);
        consoleClear();

        printf("\x1b[32m");
        printf("\n\n");
        printf(" FATAL ERROR: HOST.exe\n\n");

        printf(" HOST WAS TOO DUMB TO READ\n");
        printf(" \"DO NOT CLICK THE BUTTON\"\n");
        printf(" AND CLICKED ANYWAY.\n\n");

        printf(" ANNOYER.EXE IS TERMINATING.\n\n");
        printf(" GOODBYE.\n");

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        C2D_TargetClear(top, BLACK);
        C2D_SceneBegin(top);

        C2D_DrawText(
            crashTitle,
            C2D_WithColor | C2D_AlignCenter,
            200, 75, 0,
            1.0f, 1.0f, GREEN
        );

        drawLine(45, 115, 355, 115);

        C2D_DrawText(
            crashStatus,
            C2D_WithColor | C2D_AlignCenter,
            200, 140, 0,
            0.7f, 0.7f, GREEN
        );

        C3D_FrameEnd(0);
    }
}

int main(int argc, char* argv[])
{
    PrintConsole bottomScreen;

    // Load persistent settings
    AnnoyerSave settings;

    bool saveReady = loadSettings(&settings);

    if (!saveReady)
    {
        defaultSettings(&settings);
        saveReady = saveSettings(&settings);
    }

    gfxInitDefault();

    consoleInit(GFX_BOTTOM, &bottomScreen);
    consoleSelect(&bottomScreen);

    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top =
        C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);

    C2D_TextBuf textBuffer = C2D_TextBufNew(256);

    C2D_Text title;
    C2D_Text status;
    C2D_Text host;

    C2D_Text crashTitle;
    C2D_Text crashStatus;

    C2D_TextParse(&title, textBuffer, "ANNOYER.EXE");
    C2D_TextParse(&status, textBuffer, "[ HOST DETECTED ]");
    C2D_TextParse(&host, textBuffer, "STATUS: INFILTRATING");

    C2D_TextParse(
        &crashTitle,
        textBuffer,
        "FATAL ERROR"
    );

    C2D_TextParse(
        &crashStatus,
        textBuffer,
        "ANNOYER.EXE TERMINATING"
    );

    C2D_TextOptimize(&title);
    C2D_TextOptimize(&status);
    C2D_TextOptimize(&host);
    C2D_TextOptimize(&crashTitle);
    C2D_TextOptimize(&crashStatus);

    // Random generator
    srand((unsigned int)osGetTime());

    // Introduction timer
    u64 startTime = osGetTime();

    int lastSlot = -1;
    bool lastTalking = false;
    bool lastRevealed = false;

    // Secret event state
    bool secretRevealed = false;
    bool crashTriggered = false;

    // Swipe tracking
    bool trackingSwipe = false;
    int swipeStartX = 0;
    int swipeStartY = 0;

    while (aptMainLoop())
    {
        hidScanInput();

        u32 kDown = hidKeysDown();
        u32 kHeld = hidKeysHeld();

        if (kDown & KEY_START)
            break;

        u64 now = osGetTime();
        u64 elapsed = now - startTime;

        bool introFinished = elapsed >= INTRO_DURATION;

        int slot = -1;
        bool talking = false;

        if (!introFinished)
        {
            slot = (int)(elapsed / MESSAGE_TIME);

            u64 messageElapsed = elapsed % MESSAGE_TIME;

            bool isEllipsis =
                strcmp(messages[slot], "...") == 0;

            talking =
                messageElapsed < TALK_TIME &&
                !isEllipsis;
        }

        // Touchscreen handling
        if (introFinished &&
            !settings.crashEventUsed &&
            !secretRevealed)
        {
            if (kHeld & KEY_TOUCH)
            {
                touchPosition touch;
                hidTouchRead(&touch);

                if (!trackingSwipe)
                {
                    trackingSwipe = true;

                    swipeStartX = touch.px;
                    swipeStartY = touch.py;
                }
            }
            else if (trackingSwipe)
            {
                touchPosition touch;
                hidTouchRead(&touch);

                int deltaX = (int)touch.px - swipeStartX;
                int deltaY = (int)touch.py - swipeStartY;

                trackingSwipe = false;

                // A left swipe must be reasonably horizontal.
                if (deltaX <= -80 &&
                    abs(deltaY) <= 60)
                {
                    // Annoyer must randomly decide to reveal it.
                    if ((rand() % SECRET_CHANCE) == 0)
                    {
                        secretRevealed = true;
                    }
                }
            }
        }

        // Check whether the secret button was touched.
        if (secretRevealed && !crashTriggered &&
            (kDown & KEY_TOUCH))
        {
            touchPosition touch;
            hidTouchRead(&touch);

            // Button hitbox on the bottom touchscreen.
            if (touch.px >= 75 &&
                touch.px <= 245 &&
                touch.py >= 125 &&
                touch.py <= 175)
            {
                crashTriggered = true;

                settings.crashEventUsed = 1;

                if (saveSettings(&settings))
                    saveReady = true;

                showFakeCrash(
                    top,
                    &bottomScreen,
                    &crashTitle,
                    &crashStatus
                );

                break;
            }
        }

        int displaySlot = introFinished ?
            MESSAGE_COUNT : slot;

        // Refresh bottom screen when something changes.
        if (displaySlot != lastSlot ||
            talking != lastTalking ||
            secretRevealed != lastRevealed)
        {
            consoleSelect(&bottomScreen);
            consoleClear();

            printf("\x1b[32m");

            printf("==============================\n");
            printf("         MESSAGE.LOG\n");
            printf("==============================\n\n");

            if (talking)
                printf("> %s\n\n", messages[slot]);
            else
                printf("> ...\n\n");

            if (secretRevealed)
            {
                printf(" DON'T TOUCH THAT.\n\n");

                printf("\n\n\n\n\n\n\n\n");

                printf("       [ DO NOT CLICK ]\n");
            }
            else
            {
                printf("------------------------------\n");

                if (saveReady)
                    printf(" SAVE DATA: READY\n");
                else
                    printf(" SAVE DATA: ERROR\n");

                printf(" SETUP: %s\n",
                    settings.setupComplete ?
                    "COMPLETE" : "PENDING");

                printf(" PRESS START TO EXIT");
            }

            lastSlot = displaySlot;
            lastTalking = talking;
            lastRevealed = secretRevealed;
        }

        // Occasional blinking
        bool blink = (now % 5000) < 140;

        // ECG moves only while speaking.
        int phase = talking ?
            (int)((elapsed / 110) % 16) : 0;

        // Draw upper screen
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        C2D_TargetClear(top, BLACK);
        C2D_SceneBegin(top);

        C2D_DrawText(
            &title,
            C2D_WithColor | C2D_AlignCenter,
            200, 15, 0,
            0.9f, 0.9f, GREEN
        );

        drawLine(35, 48, 365, 48);

        C2D_DrawText(
            &status,
            C2D_WithColor | C2D_AlignCenter,
            200, 58, 0,
            0.75f, 0.75f, GREEN
        );

        drawEye(140, 112, blink);
        drawEye(260, 112, blink);

        drawWaveform(talking, phase);

        C2D_DrawText(
            &host,
            C2D_WithColor | C2D_AlignCenter,
            200, 215, 0,
            0.65f, 0.65f, GREEN
        );

        C3D_FrameEnd(0);
    }

    // Cleanup
    C2D_TextBufDelete(textBuffer);

    C2D_Fini();
    C3D_Fini();
    gfxExit();

    return 0;
}
