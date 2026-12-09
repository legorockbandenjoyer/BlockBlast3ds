
#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>

#define BOARD_SIZE 8
#define PIECE_COUNT 3
#define CELL_SIZE 17
#define CELL_GAP 2
#define BOARD_X 85
#define BOARD_Y 40

typedef struct {
    int count;
    int x[5];
    int y[5];
    int color;
} Piece;

typedef struct {
    int count;
    int x[5];
    int y[5];
} Shape;

static int board[BOARD_SIZE][BOARD_SIZE];
static Piece pieces[PIECE_COUNT];

static int cursorX = 0;
static int cursorY = 0;
static int selectedPiece = 0;
static int score = 0;
static int bestScore = 0;
static bool gameOver = false;
static bool dragging = false;
static bool dragOverBoard = false;

static int dragAnchorX = 0;
static int dragAnchorY = 0;

static int dragBoardX = 0;
static int dragBoardY = 0;

static int dragTouchX = 0;
static int dragTouchY = 0;
static C2D_TextBuf textBuffer;
static int placeAnim[BOARD_SIZE][BOARD_SIZE] = {0};
static int clearAnim[BOARD_SIZE][BOARD_SIZE] = {0};
static int scoreAnim = 0;
typedef enum {
    MENU_MAIN,
    MENU_HOW_TO,
    MENU_SETTINGS,
    MENU_GAME
} Screen;

static Screen currentScreen = MENU_MAIN;
static int menuSelection = 0;
#define COLOR_BG       C2D_Color32(17, 23, 38, 255)
#define COLOR_GRID     C2D_Color32(42, 53, 73, 255)
#define COLOR_BLOCK    C2D_Color32(65, 185, 220, 255)
#define COLOR_CURSOR   C2D_Color32(255, 220, 95, 255)
#define COLOR_TEXT     C2D_Color32(245, 247, 255, 255)
#define COLOR_MUTED    C2D_Color32(150, 165, 190, 255)
#define COLOR_SELECTED C2D_Color32(48, 75, 105, 255)
#define COLOR_FLASH C2D_Color32(255, 245, 160, 255)
static u32 getPieceColor(int color)
{
    switch (color) {
        case 0: return C2D_Color32(65, 185, 220, 255);  // Blue
        case 1: return C2D_Color32(235, 85, 100, 255);  // Red
        case 2: return C2D_Color32(100, 210, 125, 255); // Green
        case 3: return C2D_Color32(180, 115, 235, 255);// Purple
        case 4: return C2D_Color32(255, 185, 75, 255); // Orange
        default: return COLOR_BLOCK;
    }
}
static const Shape shapes[] = {
    {1, {0}, {0}},
    {2, {0, 1}, {0, 0}},
    {2, {0, 0}, {0, 1}},
    {3, {0, 1, 2}, {0, 0, 0}},
    {3, {0, 0, 0}, {0, 1, 2}},
    {3, {0, 0, 1}, {0, 1, 1}},
    {3, {0, 1, 1}, {0, 0, 1}},
    {3, {0, 1, 2}, {0, 0, 1}},
    {3, {0, 1, 2}, {1, 1, 0}},
    {4, {0, 1, 0, 1}, {0, 0, 1, 1}},
    {4, {0, 0, 0, 1}, {0, 1, 2, 2}},
    {4, {0, 1, 2, 1}, {0, 0, 0, 1}},
    {4, {0, 1, 2, 3}, {0, 0, 0, 0}},
    {4, {0, 0, 0, 0}, {0, 1, 2, 3}},
    {5, {0, 1, 2, 3, 4}, {0, 0, 0, 0, 0}},
    {5, {0, 0, 0, 0, 0}, {0, 1, 2, 3, 4}}
};

#define SHAPE_COUNT (sizeof(shapes) / sizeof(shapes[0]))

static void drawText(const char *str, float x, float y,
                     float scale, u32 color)
{
    C2D_Text text;
    C2D_TextParse(&text, textBuffer, str);
    C2D_DrawText(&text, C2D_WithColor,
                 x, y, 0.5f, scale, scale, color);
}


static void drawRect(float x, float y, float w, float h, u32 color)
{
    C2D_DrawRectangle(
        x, y, 0.4f, w, h,
        color, color, color, color
    );
}

static void drawBlock(float x, float y,
                      float w, float h, u32 color)
{
    // Shadow
    drawRect(x + 1, y + 2, w, h,
             C2D_Color32(5, 9, 20, 180));

    // Main block
    drawRect(x, y, w, h, color);

    // Top highlight
    drawRect(x + 1, y + 1, w - 2, 2,
             C2D_Color32(255, 255, 255, 100));

    // Left highlight
    drawRect(x + 1, y + 1, 2, h - 2,
             C2D_Color32(255, 255, 255, 65));

    // Bottom shadow
    drawRect(x + 1, y + h - 3, w - 2, 2,
             C2D_Color32(0, 0, 0, 65));
}


static void generatePieces(void)
{
    for (int i = 0; i < PIECE_COUNT; i++) {
        int index = rand() % SHAPE_COUNT;

        pieces[i].count = shapes[index].count;
pieces[i].color = rand() % 5;
        for (int j = 0; j < pieces[i].count; j++) {
            pieces[i].x[j] = shapes[index].x[j];
            pieces[i].y[j] = shapes[index].y[j];
        }
    }

    selectedPiece = 0;
}

static bool canPlace(int pieceIndex, int bx, int by)
{
    if (pieceIndex < 0 || pieceIndex >= PIECE_COUNT)
        return false;

    Piece *p = &pieces[pieceIndex];

    if (p->count == 0)
        return false;

    for (int i = 0; i < p->count; i++) {
        int x = bx + p->x[i];
        int y = by + p->y[i];

        if (x < 0 || x >= BOARD_SIZE ||
            y < 0 || y >= BOARD_SIZE)
            return false;

        if (board[y][x])
            return false;
    }

    return true;
}

static bool hasMoves(void)
{
    for (int p = 0; p < PIECE_COUNT; p++) {
        if (pieces[p].count == 0)
            continue;

        for (int y = 0; y < BOARD_SIZE; y++) {
            for (int x = 0; x < BOARD_SIZE; x++) {
                if (canPlace(p, x, y))
                    return true;
            }
        }
    }

    return false;
}

static int clearLines(void)
{
    bool fullRows[BOARD_SIZE] = {false};
    bool fullCols[BOARD_SIZE] = {false};
    int cleared = 0;

    for (int y = 0; y < BOARD_SIZE; y++) {
        fullRows[y] = true;

        for (int x = 0; x < BOARD_SIZE; x++) {
            if (!board[y][x])
                fullRows[y] = false;
        }

        if (fullRows[y])
            cleared++;
    }

    for (int x = 0; x < BOARD_SIZE; x++) {
        fullCols[x] = true;

        for (int y = 0; y < BOARD_SIZE; y++) {
            if (!board[y][x])
                fullCols[x] = false;
        }

        if (fullCols[x])
            cleared++;
    }

    for (int y = 0; y < BOARD_SIZE; y++) {
        for (int x = 0; x < BOARD_SIZE; x++) {
            if (fullRows[y] || fullCols[x]) {
    board[y][x] = 0;
    placeAnim[y][x] = 0;
clearAnim[y][x] = 30;
}
        }
    }

    return cleared;
}

static void placePiece(void)
{
    if (gameOver || selectedPiece < 0 ||
        selectedPiece >= PIECE_COUNT)
        return;

    if (!canPlace(selectedPiece, cursorX, cursorY))
        return;

    Piece *p = &pieces[selectedPiece];

    for (int i = 0; i < p->count; i++) {
        int x = cursorX + p->x[i];
        int y = cursorY + p->y[i];

  board[y][x] = p->color + 1;
placeAnim[y][x] = 20;
    }

    score += p->count;
    scoreAnim = 12;
    p->count = 0;

    int lines = clearLines();
    score += lines * 10;

    if (score > bestScore)
        bestScore = score;

    bool allUsed = true;

    for (int i = 0; i < PIECE_COUNT; i++) {
        if (pieces[i].count > 0)
            allUsed = false;
    }

    if (allUsed)
        generatePieces();

    if (!hasMoves())
        gameOver = true;
}

static void restartGame(void)
{
    for (int y = 0; y < BOARD_SIZE; y++) {
        for (int x = 0; x < BOARD_SIZE; x++) {
         board[y][x] = 0;
        }
    }
scoreAnim = 0;
    score = 0;
    cursorX = 0;
    cursorY = 0;
    gameOver = false;

    generatePieces();
}

static void drawBoard(void)
{
    for (int y = 0; y < BOARD_SIZE; y++) {
        for (int x = 0; x < BOARD_SIZE; x++) {
            float px = BOARD_X + x * (CELL_SIZE + CELL_GAP);
            float py = BOARD_Y + y * (CELL_SIZE + CELL_GAP);

            drawRect(px, py, CELL_SIZE, CELL_SIZE, COLOR_GRID);

            if (board[y][x] > 0) {
    float scale = 1.0f;

    if (placeAnim[y][x] > 0) {
        scale = 0.35f +
    0.65f * (20 - placeAnim[y][x]) / 20.0f;
    }

    float size = (CELL_SIZE - 2) * scale;
    float offset = (CELL_SIZE - size) / 2.0f;

    drawBlock(px + offset, py + offset,
          size, size,
          getPieceColor(board[y][x] - 1));
}

if (clearAnim[y][x] > 0) {
    float size = CELL_SIZE - 2;

    drawRect(px + 1, py + 1,
             size, size, COLOR_FLASH);
}

            if (x == cursorX && y == cursorY) {
                drawRect(px, py, CELL_SIZE, 2, COLOR_CURSOR);
                drawRect(px, py + CELL_SIZE - 2,
                         CELL_SIZE, 2, COLOR_CURSOR);
                drawRect(px, py, 2, CELL_SIZE, COLOR_CURSOR);
                drawRect(px + CELL_SIZE - 2, py,
                         2, CELL_SIZE, COLOR_CURSOR);
            }
        }
    }

  // Preview the selected piece or dragged piece.
int previewX = dragging ? dragBoardX : cursorX;
int previewY = dragging ? dragBoardY : cursorY;

bool showPreview = !gameOver &&
    (!dragging || dragOverBoard) &&
    selectedPiece >= 0 &&
    selectedPiece < PIECE_COUNT &&
    canPlace(selectedPiece, previewX, previewY);

if (showPreview) {
    Piece *p = &pieces[selectedPiece];

    for (int i = 0; i < p->count; i++) {
        int x = previewX + p->x[i];
        int y = previewY + p->y[i];

        float px = BOARD_X + x * (CELL_SIZE + CELL_GAP);
        float py = BOARD_Y + y * (CELL_SIZE + CELL_GAP);

        drawBlock(px + 2, py + 2,
          CELL_SIZE - 4, CELL_SIZE - 4,
          getPieceColor(p->color));
    }
}
}

static void drawPieces(void)
{
    for (int i = 0; i < PIECE_COUNT; i++) {
        float slotX = 13 + i * 103;

        if (i == selectedPiece)
            drawRect(slotX - 5, 194, 94, 43, COLOR_SELECTED);

        if (pieces[i].count == 0 ||
            (dragging && i == selectedPiece))
            continue;

        Piece *p = &pieces[i];

        for (int j = 0; j < p->count; j++) {
            float px = slotX + p->x[j] * 13;
            float py = 199 + p->y[j] * 13;

            drawBlock(px, py, 11, 11, getPieceColor(p->color));
        }
    }
}

static void drawGame(void)
{
   
    // Text buffer is rebuilt each frame.
    C2D_TextBufClear(textBuffer);

    drawText("BLOCK BLAST", 10, 4, 0.48f, COLOR_TEXT);

    char scoreText[40];
    snprintf(scoreText, sizeof(scoreText),
             "SCORE %d", score);
    float scoreScale = 0.34f;

if (scoreAnim > 0)
    scoreScale = 0.34f + 0.10f *
        (scoreAnim / 12.0f);

drawText(scoreText, 10, 22,
         scoreScale, COLOR_MUTED);

    char bestText[40];
    snprintf(bestText, sizeof(bestText),
             "BEST %d", bestScore);
    drawText(bestText, 205, 22, 0.34f, COLOR_MUTED);

    drawBoard();

 drawText("PIECES", 10, 190, 0.32f, COLOR_MUTED);
    drawPieces();

    if (gameOver) {
        drawRect(48, 100, 224, 48, COLOR_SELECTED);
        drawText("GAME OVER", 105, 108, 0.48f, COLOR_TEXT);
        drawText("PRESS START TO RESTART",
                 70, 128, 0.30f, COLOR_TEXT);
    }

    drawText("D-PAD: MOVE   L/R: SELECT   A: PLACE",
             9, 238, 0.25f, COLOR_MUTED);
}
static void drawMenu(C3D_RenderTarget *top,
                     C3D_RenderTarget *bottom)
{
    // TOP SCREEN
    C2D_TextBufClear(textBuffer);
    C2D_TargetClear(top, COLOR_BG);
    C2D_SceneBegin(top);

    // Decorative background blocks
    drawRect(25, 35, 35, 35, getPieceColor(0));
    drawRect(340, 45, 30, 30, getPieceColor(1));
    drawRect(65, 155, 25, 25, getPieceColor(2));
    drawRect(300, 165, 40, 40, getPieceColor(3));
    drawRect(180, 25, 25, 25, getPieceColor(4));

    // Main title
    drawText("BLOCK", 105, 75, 1.0f, COLOR_TEXT);
    drawText("BLAST", 105, 115, 1.0f, COLOR_TEXT);

    drawText("THE BLOCK PUZZLE GAME",
             105, 175, 0.35f, COLOR_MUTED);

    char bestText[40];
    snprintf(bestText, sizeof(bestText),
             "BEST SCORE: %d", bestScore);

    drawText(bestText, 125, 205, 0.35f, COLOR_TEXT);

    // BOTTOM SCREEN
    C2D_TextBufClear(textBuffer);
    C2D_TargetClear(bottom, COLOR_BG);
    C2D_SceneBegin(bottom);

    drawText("MAIN MENU", 105, 15, 0.55f, COLOR_TEXT);

    const char *options[] = {
        "PLAY",
        "HOW TO PLAY",
        "SETTINGS"
    };

    for (int i = 0; i < 3; i++) {
        float y = 65 + i * 52;

        if (i == menuSelection) {
            drawRect(45, y - 5, 230, 38,
                     COLOR_SELECTED);
        }

        drawText(options[i], 90, y + 5,
                 0.45f,
                 i == menuSelection
                 ? COLOR_CURSOR : COLOR_TEXT);
    }

    drawText("D-PAD: SELECT     A: CONFIRM",
             35, 225, 0.28f, COLOR_MUTED);
}
static void updateAnimations(void)
{
    for (int y = 0; y < BOARD_SIZE; y++) {
        for (int x = 0; x < BOARD_SIZE; x++) {
            if (placeAnim[y][x] > 0)
                placeAnim[y][x]--;

            if (clearAnim[y][x] > 0)
                clearAnim[y][x]--;
        }
    }

    if (scoreAnim > 0)
        scoreAnim--;
}

int main(void)
{
    srand((unsigned int)time(NULL));

    gfxInitDefault();

    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget *top =
    C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);

C3D_RenderTarget *bottom =
    C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textBuffer = C2D_TextBufNew(1024);

    restartGame();

    while (aptMainLoop()) {
        hidScanInput();

        u32 kDown = hidKeysDown();
// MENU MODE
if (currentScreen != MENU_GAME) {

    if (currentScreen == MENU_MAIN) {

        if (kDown & KEY_DUP) {
            menuSelection--;

            if (menuSelection < 0)
                menuSelection = 2;
        }

        if (kDown & KEY_DDOWN) {
            menuSelection++;

            if (menuSelection > 2)
                menuSelection = 0;
        }

        if (kDown & KEY_A) {
            if (menuSelection == 0) {
                restartGame();
                currentScreen = MENU_GAME;
            }
            else if (menuSelection == 1) {
                currentScreen = MENU_HOW_TO;
            }
            else if (menuSelection == 2) {
                currentScreen = MENU_SETTINGS;
            }
        }
    }
    else {
        if (kDown & KEY_B) {
            currentScreen = MENU_MAIN;
        }
    }

    updateAnimations();

    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

    if (currentScreen == MENU_MAIN) {
        drawMenu(top, bottom);
    }
    else {
        C2D_TextBufClear(textBuffer);
        C2D_TargetClear(top, COLOR_BG);
        C2D_SceneBegin(top);

        drawText(
            currentScreen == MENU_HOW_TO
                ? "HOW TO PLAY"
                : "SETTINGS",
            80, 90, 0.65f, COLOR_TEXT
        );

        C2D_TextBufClear(textBuffer);
        C2D_TargetClear(bottom, COLOR_BG);
        C2D_SceneBegin(bottom);

        if (currentScreen == MENU_HOW_TO) {
            drawText("D-PAD: MOVE", 65, 65,
                     0.4f, COLOR_TEXT);
            drawText("L/R: SELECT PIECE", 65, 95,
                     0.4f, COLOR_TEXT);
            drawText("A: PLACE BLOCK", 65, 125,
                     0.4f, COLOR_TEXT);
            drawText("B: BACK", 65, 180,
                     0.4f, COLOR_MUTED);
        }
        else {
            drawText("MORE OPTIONS COMING SOON",
                     35, 110, 0.35f, COLOR_MUTED);
            drawText("B: BACK", 110, 180,
                     0.4f, COLOR_TEXT);
        }
    }

    C3D_FrameEnd(0);
    continue;
}
        // Begin dragging or tap-to-place.
        if (!gameOver && (kDown & KEY_TOUCH)) {
            touchPosition touch;
            hidTouchRead(&touch);

            bool foundPiece = false;

            // Check whether a piece was touched.
            if (touch.py >= 194) {
                for (int i = 0; i < PIECE_COUNT; i++) {
                    if (pieces[i].count == 0)
                        continue;

                    int slotX = 13 + i * 103;

                    for (int j = 0; j < pieces[i].count; j++) {
                        int bx = slotX + pieces[i].x[j] * 13;
                        int by = 199 + pieces[i].y[j] * 13;

                        if (touch.px >= bx && touch.px < bx + 11 &&
                            touch.py >= by && touch.py < by + 11) {

                            selectedPiece = i;
                            dragAnchorX = pieces[i].x[j];
                            dragAnchorY = pieces[i].y[j];

                            dragTouchX = touch.px;
                            dragTouchY = touch.py;

                            dragging = true;
                            dragOverBoard = false;
                            foundPiece = true;
                            break;
                        }
                    }

                    if (foundPiece)
                        break;
                }
            }

            // Tapping the board still places the selected piece.
            if (!foundPiece &&
                touch.px >= BOARD_X &&
                touch.px < BOARD_X + BOARD_SIZE * 19 &&
                touch.py >= BOARD_Y &&
                touch.py < BOARD_Y + BOARD_SIZE * 19) {

                cursorX = (touch.px - BOARD_X) / 19;
                cursorY = (touch.py - BOARD_Y) / 19;

                placePiece();
            }
        }

        // Update the dragged piece while the screen is held.
        u32 kHeld = hidKeysHeld();

        if (dragging && (kHeld & KEY_TOUCH)) {
            touchPosition touch;
            hidTouchRead(&touch);

            dragTouchX = touch.px;
            dragTouchY = touch.py;

            if (touch.px >= BOARD_X &&
                touch.px < BOARD_X + BOARD_SIZE * 19 &&
                touch.py >= BOARD_Y &&
                touch.py < BOARD_Y + BOARD_SIZE * 19) {

                int fingerX = (touch.px - BOARD_X) / 19;
                int fingerY = (touch.py - BOARD_Y) / 19;

                dragBoardX = fingerX - dragAnchorX;
                dragBoardY = fingerY - dragAnchorY;

                dragOverBoard = true;
            } else {
                dragOverBoard = false;
            }
        }

        // Place the piece when the finger is released.
        if (dragging && !(kHeld & KEY_TOUCH)) {
            if (dragOverBoard) {
                cursorX = dragBoardX;
                cursorY = dragBoardY;
                placePiece();
            }

            dragging = false;
            dragOverBoard = false;
        }

        if (kDown & KEY_START) {
            restartGame();
        }

        if (!gameOver) {
            if (kDown & KEY_DUP)
                cursorY--;

            if (kDown & KEY_DDOWN)
                cursorY++;

            if (kDown & KEY_DLEFT)
                cursorX--;

            if (kDown & KEY_DRIGHT)
                cursorX++;

            if (cursorX < 0)
                cursorX = 0;

            if (cursorX >= BOARD_SIZE)
                cursorX = BOARD_SIZE - 1;

            if (cursorY < 0)
                cursorY = 0;

            if (cursorY >= BOARD_SIZE)
                cursorY = BOARD_SIZE - 1;

            if (kDown & KEY_L) {
                selectedPiece--;

                if (selectedPiece < 0)
                    selectedPiece = PIECE_COUNT - 1;
            }

            if (kDown & KEY_R) {
                selectedPiece++;

                if (selectedPiece >= PIECE_COUNT)
                    selectedPiece = 0;
            }

            if (kDown & KEY_A)
                placePiece();
        }
updateAnimations();
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        C2D_TargetClear(bottom, COLOR_BG);
        C2D_SceneBegin(bottom);

        drawGame();

        C3D_FrameEnd(0);
    }

    C2D_TextBufDelete(textBuffer);
    C2D_Fini();
    C3D_Fini();
    gfxExit();

    return 0;
}
