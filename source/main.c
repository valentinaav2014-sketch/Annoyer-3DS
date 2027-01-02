
#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <math.h>

#define GREEN C2D_Color32(80, 255, 60, 255)
#define BLACK C2D_Color32(0, 0, 0, 255)

static void drawLine(float x1, float y1, float x2, float y2)
{
    C2D_DrawLine(x1, y1, GREEN, x2, y2, GREEN, 2.5f, 0.0f);
}

// Draw an incomplete circular eye using curved line segments
static void drawEye(float cx, float cy, bool blink)
{
    if (blink)
    {
        drawLine(cx - 17, cy, cx + 17, cy);
        return;
    }

    float previousX = cx - 17;
    float previousY = cy;

    for (int i = 1; i <= 12; i++)
    {
        float angle = 3.14159f * (float)i / 12.0f;
        float x = cx - 17.0f * cosf(angle);
        float y = cy - 12.0f * sinf(angle);

        drawLine(previousX, previousY, x, y);

        previousX = x;
        previousY = y;
    }
}

// ECG waveform mouth
static void drawWaveform(int phase)
{
    const float wave[] = {
        0, 0, 0, 0, -3, -3, 18, -25,
        5, 0, 0, 0, 0, 0, -3, 3
    };

    const int count = 16;
    float startX = 112.0f;
    float baseline = 155.0f;

    for (int i = 0; i < count; i++)
    {
        int a = (i + phase) % count;
        int b = (i + phase + 1) % count;

        float x1 = startX + i * 11.0f;
        float x2 = startX + (i + 1) * 11.0f;

        float y1 = baseline + wave[a];
        float y2 = baseline + wave[b];

        drawLine(x1, y1, x2, y2);
    }
}

int main(int argc, char* argv[])
{
    PrintConsole bottomScreen;

    gfxInitDefault();

    // Keep the message log on the bottom screen
    consoleInit(GFX_BOTTOM, &bottomScreen);
    consoleSelect(&bottomScreen);

    // Initialize Citro3D and Citro2D
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
C2D_Prepare();

    C3D_RenderTarget* top =
        C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);

    // Top-screen text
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

    // Bottom-screen message log
    printf("\x1b[32m");
    printf("================================\n");
    printf("          MESSAGE.LOG\n");
    printf("================================\n\n");

    printf("> HELLO, HOST.\n\n");
    printf("> I AM ANNOYER.\n\n");
    printf("> YOUR CONSOLE IS MINE.\n\n");
    printf("> ...\n\n");
    printf("> WHY ARE YOU STARING?\n\n");

    printf("--------------------------------\n");
    printf(" PRESS START TO EXIT");

    // Main loop
    while (aptMainLoop())
    {
        hidScanInput();

        u32 kDown = hidKeysDown();

        if (kDown & KEY_START)
            break;

        u64 now = osGetTime();

        // Blink occasionally
        bool blink = (now % 5000) < 140;

        // Animate the ECG waveform
        int phase = (int)(now / 100) % 16;

        // Draw Annoyer on the upper screen
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        C2D_TargetClear(top, BLACK);
        C2D_SceneBegin(top);

        // Header
        C2D_DrawText(&title,
            C2D_WithColor | C2D_AlignCenter,
            200, 25, 0, 0.8f, 0.8f, GREEN);

        drawLine(35, 55, 365, 55);

        C2D_DrawText(&status,
            C2D_WithColor | C2D_AlignCenter,
            200, 72, 0, 0.65f, 0.65f, GREEN);

        // Eyes
        drawEye(160, 112, blink);
        drawEye(240, 112, blink);

        // Mouth
        drawWaveform(phase);

        // Status label
        C2D_DrawText(&host,
            C2D_WithColor | C2D_AlignCenter,
            200, 195, 0, 0.55f, 0.55f, GREEN);

        C3D_FrameEnd(0);
    }

    // Cleanup
    C2D_TextBufDelete(textBuffer);
    C2D_Fini();
    C3D_Fini();
    gfxExit();

    return 0;
}
