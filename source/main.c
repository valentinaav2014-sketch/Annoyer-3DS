
#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <math.h>

#define GREEN C2D_Color32(80, 255, 60, 255)
#define BLACK C2D_Color32(0, 0, 0, 255)

#define MESSAGE_COUNT 5
#define MESSAGE_TIME 3000
#define TALK_TIME 2400

static const char* messages[MESSAGE_COUNT] = {
    "HELLO, HOST.",
    "I AM ANNOYER.",
    "YOUR CONSOLE IS MINE.",
    "...",
    "WHY ARE YOU STARING?"
};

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

    // Idle mouth
    if (!talking)
    {
        drawLine(65, baseline, 335, baseline);
        return;
    }

    // Moving waveform while speaking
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

int main(int argc, char* argv[])
{
    PrintConsole bottomScreen;

    gfxInitDefault();

    // Bottom screen message console
    consoleInit(GFX_BOTTOM, &bottomScreen);
    consoleSelect(&bottomScreen);

    // Graphics initialization
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top =
        C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);

    // Top screen text
    C2D_TextBuf textBuffer = C2D_TextBufNew(256);

    C2D_Text title;
    C2D_Text status;
    C2D_Text host;

    C2D_TextParse(&title, textBuffer, "ANNOYER.EXE");
    C2D_TextParse(&status, textBuffer, "[ HOST DETECTED ]");
    C2D_TextParse(&host, textBuffer, "STATUS: INFILTRATING");

    C2D_TextOptimize(&title);
    C2D_TextOptimize(&status);
    C2D_TextOptimize(&host);

    // Message sequence tracking
    u64 startTime = osGetTime();

    int lastSlot = -1;
    bool lastTalking = false;

    while (aptMainLoop())
    {
        hidScanInput();

        u32 kDown = hidKeysDown();

        if (kDown & KEY_START)
            break;

        u64 now = osGetTime();
        u64 elapsed = now - startTime;

        // Messages appear one at a time
        int slot = (elapsed / MESSAGE_TIME) % MESSAGE_COUNT;

        // Annoyer talks for part of each message interval
        bool talking =
            (elapsed % MESSAGE_TIME) < TALK_TIME;

        // Update bottom screen only when necessary
        if (slot != lastSlot || talking != lastTalking)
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

            printf("------------------------------\n");
            printf(" PRESS START TO EXIT");

            lastSlot = slot;
            lastTalking = talking;
        }

        // Occasional blinking
        bool blink = (now % 5000) < 140;

        // Waveform only animates while talking
        int phase = talking ?
            (int)((elapsed / 110) % 16) : 0;

        // Draw upper screen
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        C2D_TargetClear(top, BLACK);
        C2D_SceneBegin(top);

        // Header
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

        // Larger eyes
        drawEye(140, 112, blink);
        drawEye(260, 112, blink);

        // Larger mouth
        drawWaveform(talking, phase);

        // Status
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
