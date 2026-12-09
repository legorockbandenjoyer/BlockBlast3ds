
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>

#define BOARD_SIZE 8
#define PIECE_COUNT 3
#define MAX_CELLS 5

typedef struct {
    int count;
    int x[MAX_CELLS];
    int y[MAX_CELLS];
    const char *name;
} Piece;

int board[BOARD_SIZE][BOARD_SIZE] = {0};

Piece pieces[PIECE_COUNT];

int cursorX = 0;
int cursorY = 0;
int selectedPiece = 0;

int score = 0;
int bestScore = 0;

bool gameOver = false;

Piece shapes[] = {
    {1, {0}, {0}, "Single"},
    {2, {0, 1}, {0, 0}, "Line 2"},
    {2, {0, 0}, {0, 1}, "Line 2"},
    {3, {0, 1, 2}, {0, 0, 0}, "Line 3"},
    {3, {0, 0, 0}, {0, 1, 2}, "Line 3"},
    {3, {0, 0, 1}, {0, 1, 1}, "Corner"},
    {3, {0, 1, 1}, {0, 0, 1}, "Corner"},
    {4, {0, 1, 0, 1}, {0, 0, 1, 1}, "Square"},
    {4, {0, 0, 1, 2}, {0, 1, 1, 1}, "T Shape"},
    {5, {0, 1, 2, 3, 4}, {0, 0, 0, 0, 0}, "Line 5"},
    {5, {0, 0, 0, 0, 0}, {0, 1, 2, 3, 4}, "Line 5"}
};

#define SHAPE_COUNT (sizeof(shapes) / sizeof(shapes[0]))

void generatePieces(void)
{
    for (int i = 0; i < PIECE_COUNT; i++)
    {
        pieces[i] = shapes[rand() % SHAPE_COUNT];
    }

    selectedPiece = 0;
}

bool canPlace(Piece *piece, int px, int py)
{
    for (int i = 0; i < piece->count; i++)
    {
        int x = px + piece->x[i];
        int y = py + piece->y[i];

        if (x < 0 || x >= BOARD_SIZE ||
            y < 0 || y >= BOARD_SIZE)
            return false;

        if (board[y][x])
            return false;
    }

    return true;
}

bool hasMoves(void)
{
    for (int p = 0; p < PIECE_COUNT; p++)
    {
        for (int y = 0; y < BOARD_SIZE; y++)
        {
            for (int x = 0; x < BOARD_SIZE; x++)
            {
                if (canPlace(&pieces[p], x, y))
                    return true;
            }
        }
    }

    return false;
}

void clearLines(void)
{
    bool clearRows[BOARD_SIZE] = {false};
    bool clearCols[BOARD_SIZE] = {false};

    int cleared = 0;

    for (int y = 0; y < BOARD_SIZE; y++)
    {
        bool full = true;

        for (int x = 0; x < BOARD_SIZE; x++)
        {
            if (!board[y][x])
                full = false;
        }

        clearRows[y] = full;
    }

    for (int x = 0; x < BOARD_SIZE; x++)
    {
        bool full = true;

        for (int y = 0; y < BOARD_SIZE; y++)
        {
            if (!board[y][x])
                full = false;
        }

        clearCols[x] = full;
    }

    for (int y = 0; y < BOARD_SIZE; y++)
    {
        if (clearRows[y])
        {
            cleared++;

            for (int x = 0; x < BOARD_SIZE; x++)
                board[y][x] = 0;
        }
    }

    for (int x = 0; x < BOARD_SIZE; x++)
    {
        if (clearCols[x])
        {
            cleared++;

            for (int y = 0; y < BOARD_SIZE; y++)
                board[y][x] = 0;
        }
    }

    score += cleared * 10;

    if (score > bestScore)
        bestScore = score;
}

void placePiece(void)
{
    Piece *piece = &pieces[selectedPiece];

    if (piece->count == 0)
        return;

    if (!canPlace(piece, cursorX, cursorY))
        return;

    for (int i = 0; i < piece->count; i++)
    {
        int x = cursorX + piece->x[i];
        int y = cursorY + piece->y[i];

        board[y][x] = 1;
    }

    score += piece->count;

    pieces[selectedPiece].count = 0;

    clearLines();

    bool allUsed = true;

    for (int i = 0; i < PIECE_COUNT; i++)
    {
        if (pieces[i].count > 0)
            allUsed = false;
    }

    if (allUsed)
    {
        generatePieces();
    }

    if (!hasMoves())
        gameOver = true;
}

void drawGame(void)
{
    consoleClear();

    printf("          BLOCK BLAST 3DS\n");
    printf("================================\n");

    printf(" SCORE: %-6d BEST: %-6d\n\n", score, bestScore);

    printf("       1 2 3 4 5 6 7 8\n");

    printf("     +-----------------+\n");

    for (int y = 0; y < BOARD_SIZE; y++)
    {
        printf("  %d  |", y + 1);

        for (int x = 0; x < BOARD_SIZE; x++)
        {
            char cell = board[y][x] ? '#' : '.';

            if (x == cursorX && y == cursorY)
            {
                if (board[y][x])
                    printf(" X");
                else
                    printf(" @");
            }
            else
            {
                printf(" %c", cell);
            }
        }

        printf(" |\n");
    }

    printf("     +-----------------+\n\n");

    printf(" PIECES:\n");

    for (int i = 0; i < PIECE_COUNT; i++)
    {
        printf("%c %d: ",
            i == selectedPiece ? '>' : ' ',
            i + 1);

        if (pieces[i].count == 0)
        {
            printf("USED\n");
        }
        else
        {
            printf("%s\n", pieces[i].name);
        }
    }

    printf("\n");
    printf(" D-PAD: Move cursor\n");
    printf(" L/R: Select piece\n");
    printf(" A: Place piece\n");
    printf(" START: Restart\n");

    if (gameOver)
    {
        printf("\n");
        printf("      GAME OVER!\n");
        printf("   Press START to retry.\n");
    }
}

void restartGame(void)
{
    for (int y = 0; y < BOARD_SIZE; y++)
    {
        for (int x = 0; x < BOARD_SIZE; x++)
            board[y][x] = 0;
    }

    score = 0;
    cursorX = 0;
    cursorY = 0;
    gameOver = false;

    generatePieces();
}

int main(void)
{
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, NULL);

    srand((unsigned int)time(NULL));

    generatePieces();

    while (aptMainLoop())
    {
        hidScanInput();

        u32 keys = hidKeysDown();

        if (keys & KEY_START)
        {
            restartGame();
        }
        else if (!gameOver)
        {
            if ((keys & KEY_UP) && cursorY > 0)
                cursorY--;

            if ((keys & KEY_DOWN) && cursorY < BOARD_SIZE - 1)
                cursorY++;

            if ((keys & KEY_LEFT) && cursorX > 0)
                cursorX--;

            if ((keys & KEY_RIGHT) && cursorX < BOARD_SIZE - 1)
                cursorX++;

            if (keys & KEY_L)
                selectedPiece = (selectedPiece + PIECE_COUNT - 1) % PIECE_COUNT;

            if (keys & KEY_R)
                selectedPiece = (selectedPiece + 1) % PIECE_COUNT;

            if (keys & KEY_A)
                placePiece();
        }

        drawGame();

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    gfxExit();
    return 0;
}
