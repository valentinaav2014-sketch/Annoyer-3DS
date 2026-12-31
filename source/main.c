
#include <3ds.h>
#include <stdio.h>

int main(int argc, char* argv[])
{
    PrintConsole topScreen;
    PrintConsole bottomScreen;

    gfxInitDefault();

    // Initialize both 3DS screens
    consoleInit(GFX_TOP, &topScreen);
    consoleInit(GFX_BOTTOM, &bottomScreen);

    // Upper screen: Annoyer
    consoleSelect(&topScreen);

    printf("\x1b[32m");
    printf("================================\n");
    printf("          ANNOYER.EXE\n");
    printf("================================\n\n");

    printf("       [ HOST DETECTED ]\n\n");
    printf("          .-------.\n");
    printf("          |  ? ?  |\n");
    printf("          |   ^   |\n");
    printf("          '-------'\n\n");

    printf(" STATUS: INFILTRATING\n");
    printf(" HOST: YOU\n");

    // Lower screen: messages
    consoleSelect(&bottomScreen);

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
    printf(" PRESS START TO EXIT\n");

    // Main application loop
    while (aptMainLoop())
    {
        hidScanInput();

        u32 kDown = hidKeysDown();

        if (kDown & KEY_START)
            break;

        gspWaitForVBlank();
        gfxSwapBuffers();
    }

    gfxExit();
    return 0;
}
