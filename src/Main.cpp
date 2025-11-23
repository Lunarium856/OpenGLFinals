#include <GL/glew.h>
#include <GL/glut.h>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <string>
#include <chrono> // removable
#include <thread> // removable
#include <vector>
#include <deque>
#include <algorithm>
#include <unistd.h>

// =========== GLOBALS =========== //
// Constants
const int WINDOW_X = 1200;
const int WINDOW_Y = 900;
const int ROWS = 25;
const int COLS = 10;

// Vertex Buffer Objects
GLuint gridVBO;
int gridVertexCount = 0;

// Frontend stuff
float bgr = 0.15f;
float bgg = 0.15f;
float bgb = 0.15f;
float targetBGR = 0.15f;
float targetBGB = 0.15f;

// Game stats
int level = 0;
int score = 0;
int linesCleared = 0;
int totalLinesCleared = 0;
int clearedIncrement = 2; // Additional line clears needed per level
int baseLinesCleared = 8; // Starting requirement for line clears to level up
int fallSpeed = 1500;     // Interval in ms for piece gravity
int fallSpeedLimit = 150; // Max falling speed for pieces

// Game Control
const int SWAPS_PER_TURN = 1;       // Number of piece holds you can perform before current piece is locked
const float LOCK_DELAY = 0.5f;      // 500ms lock delay (Standard)
const float DAS_DELAY = 0.15f;      // Delay before auto-shift (latency)
const float ARR_SPEED = 0.025f;     // Auto Repeat Rate (speed of slide)
const int SPAWN_HEIGHT = 4;         // Rows above visible grid where pieces spawn
const int MAX_HANG_TIME_RESETS = 8; // How many valid moves can be performed to stall piece locking
bool keyLeftHeld = false;
bool keyRightHeld = false;
bool keyDownHeld = false;
bool inHangTime = false;
int hangTimeResets = 0;
int swapsAvailable = SWAPS_PER_TURN;
float lockStartTime = 0.0f;
float nextMoveTime = 0.0f;

bool paused = false;
bool gameOver = false;

int board[ROWS][COLS];
const float CELL_SIZE = 0.08f;             // single square cells's width and height
const float GRID_WIDTH = COLS * CELL_SIZE; // Calculating grid dimensions from cell size
const float GRID_HEIGHT = ROWS * CELL_SIZE;
const float GRID_LEFT = -GRID_WIDTH / 2.0f; // Centering the grid sa screen
const float GRID_BOTTOM = (-GRID_HEIGHT / 2.0f) + 0.05f;
const float CELL_PADDING = 0.002f; // make padding smaller

struct TetrisPiece
{                 // TetrisPiece struct for the diff pieces -nads
    int type;     // 1-7 for the diff shapes
    int rotation; // for future rotation of piece; left, right, 180
    int x, y;     // position on grid (column, row)
};

TetrisPiece currentPiece;                     // Active Piece
TetrisPiece heldPiece;                        // Stored Piece
std::deque<TetrisPiece> nextPieces;           // Queue of next pieces
std::vector<int> bag = {1, 2, 3, 4, 5, 6, 7}; // Pieces that can be spawned. Used for smart random.

// TetrisPiece shapes [type, rotation, 4 blocks/piece, xy offset]
int SHAPES[7][4][4][2] = {
    {                                   // Square piece (yellow)
     {{0, 0}, {1, 0}, {0, 1}, {1, 1}},  // rotation 0
     {{0, 0}, {1, 0}, {0, 1}, {1, 1}},  // rotation 1
     {{0, 0}, {1, 0}, {0, 1}, {1, 1}},  // rotation 2
     {{0, 0}, {1, 0}, {0, 1}, {1, 1}}}, // rotation 3
    {                                   // I piece (cyan)
     {{0, 0}, {1, 0}, {2, 0}, {3, 0}},
     {{2, 0}, {2, 1}, {2, 2}, {2, 3}},
     {{0, 2}, {1, 2}, {2, 2}, {3, 2}},
     {{1, 0}, {1, 1}, {1, 2}, {1, 3}}},
    {// S piece (green)
     {{1, 0}, {2, 0}, {0, 1}, {1, 1}},
     {{1, 0}, {1, 1}, {2, 1}, {2, 2}},
     {{1, 1}, {2, 1}, {0, 2}, {1, 2}},
     {{0, 0}, {0, 1}, {1, 1}, {1, 2}}},
    {// Z piece (red)
     {{0, 0}, {1, 0}, {1, 1}, {2, 1}},
     {{2, 0}, {1, 1}, {2, 1}, {1, 2}},
     {{0, 1}, {1, 1}, {1, 2}, {2, 2}},
     {{1, 0}, {0, 1}, {1, 1}, {0, 2}}},
    {// T piece (magenta)
     {{1, 0}, {0, 1}, {1, 1}, {2, 1}},
     {{1, 0}, {1, 1}, {2, 1}, {1, 2}},
     {{0, 1}, {1, 1}, {2, 1}, {1, 2}},
     {{1, 0}, {0, 1}, {1, 1}, {1, 2}}},
    {// J piece (blue)
     {{0, 0}, {0, 1}, {1, 1}, {2, 1}},
     {{1, 0}, {2, 0}, {1, 1}, {1, 2}},
     {{0, 1}, {1, 1}, {2, 1}, {2, 2}},
     {{1, 0}, {1, 1}, {0, 2}, {1, 2}}},
    {// L piece (orange)
     {{2, 0}, {0, 1}, {1, 1}, {2, 1}},
     {{1, 0}, {1, 1}, {1, 2}, {2, 2}},
     {{0, 1}, {1, 1}, {2, 1}, {0, 2}},
     {{0, 0}, {1, 0}, {1, 1}, {1, 2}}}};

// Forward declarations
float getTime();
void restartGame();
void spawnPiece();

/*** @brief Applies piece colours
 *   @param id piece id
 *   @param r red value
 *   @param g green value
 *   @param b blue value
 *   @note remove / comment out THAT line if the group decides to -tino
 */
void idToColor(int id, float &r, float &g, float &b)
{
    if (level > 10)
        id = rand() % 7 + 1; // hehehehehehehehehe
    switch (id)
    {
    case 1: // yellow
        r = 1.0f;
        g = 1.0f;
        b = 0.0f;
        break;
    case 2: // cyan
        r = 0.0f;
        g = 1.0f;
        b = 1.0f;
        break;
    case 3: // green
        r = 1.0f;
        g = 0.0f;
        b = 0.0f;
        break;
    case 4: // red
        r = 0.0f;
        g = 1.0f;
        b = 0.0f;
        break;
    case 5: // magenta
        r = 1.0f;
        g = 0.0f;
        b = 1.0f;
        break;
    case 6: // blue
        r = 1.0f;
        g = 0.5f;
        b = 0.0f;
        break;
    case 7: // orange
        r = 0.3216f;
        g = 0.2549f;
        b = 0.6431f;
        break;
    case 8: // light gray, for held piece
        r = 0.6f;
        g = 0.6f;
        b = 0.6f;
        break;
    default: // gray (empty)
        r = g = b = 0.2f;
        break;
    }
}

// =========== GAME GRID =========== //

/*** @brief Initializes VBO for game grid */
void initGridVBO() {
    std::vector<float> vertices;

    const int VISIBLE_ROWS = ROWS - 5; 
    const float GRID_TOP_VISIBLE = GRID_BOTTOM + (VISIBLE_ROWS * CELL_SIZE); 

    for (int c = 0; c <= COLS; c++) { // Vertical Lines
        float x = GRID_LEFT + (c * CELL_SIZE);
        vertices.push_back(x);
        vertices.push_back(GRID_BOTTOM);
        vertices.push_back(x);
        vertices.push_back(GRID_TOP_VISIBLE);
    }

    for (int r = 0; r <= VISIBLE_ROWS; r++) { // Horizontal Lines
        float y = GRID_BOTTOM + (r * CELL_SIZE);
        vertices.push_back(GRID_LEFT);
        vertices.push_back(y);
        vertices.push_back(GRID_LEFT + GRID_WIDTH);
        vertices.push_back(y);
    }
    gridVertexCount = vertices.size() / 2; // 2 coordinates per vert

    // Upload to GPU
    glGenBuffers(1, &gridVBO);
    glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0); // Unbind
}

/*** @brief Draws the game grid */
void drawGrid()
{
    // Grid BG
    glColor3f(0.1961f, 0.1961f, 0.1961f);
    glBegin(GL_QUADS);
    glVertex2f(GRID_LEFT, GRID_BOTTOM);
    glVertex2f(GRID_LEFT, -GRID_BOTTOM);
    glVertex2f(-GRID_LEFT, -GRID_BOTTOM);
    glVertex2f(-GRID_LEFT, GRID_BOTTOM);
    glEnd();

    // Grid lines
    glLineWidth(1.0f);
    glColor3f(0.0f, 0.0f, 0.0f);
    glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, 0, 0);
    glDrawArrays(GL_LINES, 0, gridVertexCount);
    glDisableClientState(GL_VERTEX_ARRAY);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

/*** @brief Creates the coordinates system as cells for the pieces */
void drawCells()
{
    float cellW = GRID_WIDTH / COLS;
    float cellH = GRID_HEIGHT / ROWS;

    const int VISIBLE_ROWS = ROWS - 2;
    // allowance at top for spawning pieces
    for (int r = 0; r < VISIBLE_ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            int id = board[r][c];
            if (id == 0)
                continue;

            float cr, cg, cb;
            if (gameOver) {
                idToColor(8, cr, cg, cb);
            } else {
                idToColor(id, cr, cg, cb);
            }
            glColor3f(0.2510, 0.2510, 0.2510);
            // compute bottom-left
            float x = GRID_LEFT + c * cellW;
            float y = GRID_BOTTOM + r * cellH;
            // inset
            float x0 = x + CELL_PADDING;
            float y0 = y + CELL_PADDING;
            float x1 = x + cellW - CELL_PADDING;
            float y1 = y + cellH - CELL_PADDING;

            glColor3f(cr, cg, cb);
            glBegin(GL_QUADS);
            glVertex2f(x0, y0);
            glVertex2f(x1, y0);
            glVertex2f(x1, y1);
            glVertex2f(x0, y1);
            glEnd();
        }
    }
}

// =========== GAMEPLAY =========== //

/*** @brief draw the current falling piece */
void drawCurrentPiece()
{
    float cellW = GRID_WIDTH / COLS;
    float cellH = GRID_HEIGHT / ROWS;

    float cr, cg, cb;
    idToColor(currentPiece.type, cr, cg, cb);

    glColor3f(cr, cg, cb);

    for (int i = 0; i < 4; i++)
    {
        int blockX = currentPiece.x + SHAPES[currentPiece.type - 1][currentPiece.rotation][i][0];
        int blockY = currentPiece.y + SHAPES[currentPiece.type - 1][currentPiece.rotation][i][1];

        float x = GRID_LEFT + blockX * cellW;
        float y = GRID_BOTTOM + blockY * cellH;

        float x0 = x + CELL_PADDING;
        float y0 = y + CELL_PADDING;
        float x1 = x + cellW - CELL_PADDING;
        float y1 = y + cellH - CELL_PADDING;

        glBegin(GL_QUADS);
        glVertex2f(x0, y0);
        glVertex2f(x1, y0);
        glVertex2f(x1, y1);
        glVertex2f(x0, y1);
        glEnd();
    }
}

/*** @brief checks if current piece position is valid */
bool isValidPosition(const TetrisPiece &piece)
{
    for (int i = 0; i < 4; i++)
    {
        int blockX = piece.x + SHAPES[piece.type - 1][piece.rotation][i][0];
        int blockY = piece.y + SHAPES[piece.type - 1][piece.rotation][i][1];

        if (blockX < 0 || blockX >= COLS || blockY < 0 || blockY >= ROWS) // checks boundaries
            return false;

        if (board[blockY][blockX] != 0) // checks collision with existing blocks
            return false;
    }
    return true;
}

/*** @brief for wall kick for rotating at the edge of grid */
bool attemptRotation(TetrisPiece &piece, int targetRotation)
{

    int origX = piece.x;
    int origRotation = piece.rotation;

    piece.rotation = targetRotation % 4;
    if (piece.rotation < 0)
        piece.rotation += 4;

    // kick offsets to try (0 = no shift, then right, left, farther right, farther left)
    const int kicks[] = {0, 1, -1, 2, -2};
    const int kickCount = sizeof(kicks) / sizeof(kicks[0]);

    for (int k = 0; k < kickCount; ++k)
    {
        piece.x = origX + kicks[k];
        if (isValidPosition(piece))
        {
            return true;
        }
    }

    // none of the kicks worked — restore original and fail
    piece.x = origX;
    piece.rotation = origRotation;
    return false;
}

/*** @brief Smoothly fades background color back to the target level color */
void flashBG(int value){
    if (bgr > targetBGR) bgr -= 0.01f; 
    if (bgb > targetBGB) bgb -= 0.01f;

    if (bgr < targetBGR) bgr = targetBGR;
    if (bgb < targetBGB) bgb = targetBGB;

    glClearColor(bgr, bgg, bgb, 1.0f);
    glutPostRedisplay();

    if (bgr > targetBGR || bgb > targetBGB) {
        glutTimerFunc(32, flashBG, 0);
    }
}

/*** @brief Handles Level ups & associated game aspects */
void updateLevel() 
{
    if (linesCleared >= baseLinesCleared + (level * clearedIncrement))
    {
        linesCleared -= (baseLinesCleared + (level * clearedIncrement));
        if (fallSpeed > fallSpeedLimit)
            fallSpeed -= 150;
        level++;
        targetBGR = 0.15f + (level * 0.02f); 
        targetBGB = 0.15f + (level * 0.02f);
        
        bgr = targetBGR + 0.1f;
        bgb = targetBGB + 0.1f;

        glClearColor(bgr, bgg, bgb, 1.0f);
        glutPostRedisplay();

        glutTimerFunc(32, flashBG, 0);
        std::cout << "Level Up! Speed: " << fallSpeed << "\n";
    }
}

/*** @brief handles adding player score
 *   @param eventType What action triggered the score update (1: Line clear | 2: Soft drop | 3: hard drop)
 *   @param pieceHeight Used only for score calculation on hard drops
 */
void updateScore(int eventType, int pieceHeight = 0)
{
    switch (eventType)
    {
    case 1: // Line clear
        score += (100 * (level + 1));
        updateLevel();
        break;
    case 2: // Soft drop
        score++;
        std::cout << "Soft drop\n"; // Debug message - tino
        break;
    case 3:                                  // Hard drop
        std::cout << pieceHeight << "\n";    // Debug message - tino
        std::cout << currentPiece.y << "\n"; // Debug message - tino
        score += (pieceHeight - currentPiece.y) * 2;
        break;
    default: // Auto falling
        break;
    }
}

// NOTE: CREATE SETTING TO ENABLE / DISABLE. THIS SETTING MAY CAUSE PERFORMANCE HITCHES.
void flashLine(int r)
{
    for (int i = 0; i < 3; i++)
    {
        for (int c = 0; c < COLS; c++)
            board[r][c] = 8; // flash red
        glutPostRedisplay();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        for (int c = 0; c < COLS; c++)
            board[r][c] = 0;
        glutPostRedisplay();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

/*** @brief Checks for full lines & clears them */
void checkFullLines()
{
    for (int r = 0; r < ROWS; r++)
    {
        bool fullLine = true;
        for (int c = 0; c < COLS; c++)
        {
            if (board[r][c] == 0)
            {
                fullLine = false;
                break;
            }
        }
        if (fullLine)
        {
            // flashLine(r);
            for (int row = r; row < ROWS - 1; row++)
            {
                for (int col = 0; col < COLS; col++)
                    board[row][col] = board[row + 1][col];
            }
            for (int col = 0; col < COLS; col++)
            {
                board[ROWS - 1][col] = 0;
            }
            linesCleared++;
            totalLinesCleared++;
            std::cout << "Lines cleared:" << linesCleared << "\n";
            r--;
            updateScore(1);
        }
    }
}

/*** @brief locks piece on the grid */
void lockPiece()
{
    for (int i = 0; i < 4; i++)
    {
        int blockX = currentPiece.x + SHAPES[currentPiece.type - 1][currentPiece.rotation][i][0];
        int blockY = currentPiece.y + SHAPES[currentPiece.type - 1][currentPiece.rotation][i][1];

        if (blockY >= 0 && blockY < ROWS && blockX >= 0 && blockX < COLS)
            board[blockY][blockX] = currentPiece.type;
    }
    swapsAvailable = SWAPS_PER_TURN;
    checkFullLines();
}

/*** @brief Extracted: Picks a piece ID uisng the 7-bag system */
int getNextPieceTypeFromBag()
{
    int c = 0;
    for (int i = 0; i < 7; i++)
    { // check if bag is empty
        if (bag[i] == 0)
        {
            c++;
        }
    }

    if (c == 7)
    { // refill if bag is empty
        for (int i = 0; i < 7; i++)
        {
            bag[i] = i + 1;
        }
        // std::cout << "bag is refilled\n";
    }

    int pieceId = 0;
    int index = 0;
    do
    {
        index = rand() % 7;
        pieceId = bag[index];
    } while (pieceId == 0);

    bag[index] = 0;
    return pieceId;
}

/*** @brief Creates a new piece based on given type */
void spawnPiece()
{
    if (!nextPieces.empty())
    { // take the next piece from the front of the queue
        currentPiece = nextPieces.front();
        nextPieces.pop_front();
    }
    else
    {
        currentPiece.type = getNextPieceTypeFromBag(); // fallback safety if queue is somehow empty
    }
    hangTimeResets = 0;
    inHangTime = false;

    TetrisPiece newNext; // generating a new piece and push to back queue
    newNext.type = getNextPieceTypeFromBag();
    newNext.rotation = 0;
    newNext.x = 0;
    newNext.y = 0;
    nextPieces.push_back(newNext);

    currentPiece.x = COLS / 2 - 1; // set position for the current active piece
    currentPiece.y = ROWS - SPAWN_HEIGHT;
    currentPiece.rotation = 0;

    if (!isValidPosition(currentPiece))
    {
        gameOver = true;

        bgr = 1.0f;
        bgg = 0.0f;
        bgb = 0.0f;
        targetBGR = 0.0f;
        targetBGB = 0.0f;

        glClearColor(bgr, bgg, bgb, 1.0f);
        glutTimerFunc(16, flashBG, 0);

        std::cout << "GAME OVER!\n";
    }
}

/*** @brief Draws a semi-transparent indicator of where the current piece will land */
void drawGhostPiece()
{
    TetrisPiece g = currentPiece;
    while (true)
    { // renders piece at lowest valid y
        g.y -= 1;
        if (!isValidPosition(g))
        {
            g.y += 1;
            break;
        }
    }

    float cr, cg, cb;
    idToColor(g.type, cr, cg, cb); // Dimmer version of piece colour

    // enable blending and draw each block at (g.x + offset, g.y + offset)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(cr, cg, cb, 0.22f); // low alpha for ghost

    float cellW = GRID_WIDTH / COLS;
    float cellH = GRID_HEIGHT / ROWS;

    for (int i = 0; i < 4; ++i)
    {
        int blockX = g.x + SHAPES[g.type - 1][g.rotation][i][0];
        int blockY = g.y + SHAPES[g.type - 1][g.rotation][i][1];

        // Compute bottom-left corner of the cell
        float x = GRID_LEFT + blockX * cellW;
        float y = GRID_BOTTOM + blockY * cellH;

        // Apply padding (inset) for drawing the square
        float x0 = x + CELL_PADDING;
        float y0 = y + CELL_PADDING;
        float x1 = x + cellW - CELL_PADDING;
        float y1 = y + cellH - CELL_PADDING;

        // Draw the transparent square
        glBegin(GL_QUADS);
        glVertex2f(x0, y0);
        glVertex2f(x1, y0);
        glVertex2f(x1, y1);
        glVertex2f(x0, y1);
        glEnd();
    }

    glDisable(GL_BLEND);
}

// =========== INPUT FUNCTIONALITY =========== //

/*** @brief Handles the delay betweem when a piece hits the ground & when it gets locked */
void hangTime(int value)
{
    int hangChecks = 3;
    if (inHangTime && hangChecks > 0)
    {
        glutTimerFunc(300, hangTime, 0);
        hangChecks--;
    }
    else
    {
        lockPiece();
        spawnPiece();
    }
}

/*** @brief Resets the lock timer if the player hasn't exceeded the move limit */
void resetHangTime()
{
    if (inHangTime)
    {
        if (hangTimeResets < MAX_HANG_TIME_RESETS)
        {
            lockStartTime = getTime();
            hangTimeResets++;
            std::cout << "Hangtime extended (" << hangTimeResets << "/" << MAX_HANG_TIME_RESETS << ")\n";
        }
        else
        {
            std::cout << "Hangtime ended\n";
        }
    }
}

/*** @brief Shifts current piece to the left */
void movePieceLeft()
{
    currentPiece.x--;
    if (!isValidPosition(currentPiece))
    {
        currentPiece.x++; // undo move
    }
    else
    {
        resetHangTime();
    }
    std::cout << "Move Piece Left\n";
}

/*** @brief Shifts current piece to the right */
void movePieceRight()
{
    currentPiece.x++;
    if (!isValidPosition(currentPiece))
    {
        currentPiece.x--; // undo move
    }
    else
    {
        resetHangTime();
    }
    std::cout << "Move Piece Right\n";
}

/*** @brief Handles downward piece movement, or "drops" */
bool movePieceDown()
{
    currentPiece.y--;
    if (!isValidPosition(currentPiece))
    {
        currentPiece.y++; // undo move
        if (!inHangTime)
        {
            inHangTime = true;
            lockStartTime = getTime();
        }
        return false; // Hit bottom
    }
    inHangTime = false;
    return true;
}

/*** @brief Teleports active piece to the earliest valid Y position */
void hardDrop()
{
    int pieceHeight = currentPiece.y;
    while (movePieceDown())
        ;
    updateScore(3, pieceHeight);
    inHangTime = false;
    lockPiece();
    spawnPiece();
    std::cout << "Hard drop\n";
}

/*** @brief Rotates current piece clockwise */
void rotatePieceRight()
{
    int target = (currentPiece.rotation + 1) % 4;
    if (attemptRotation(currentPiece, target))
    {
        std::cout << "Rotate Piece Right (with kick if needed)\n";
        resetHangTime();
    }
    else
    {
        std::cout << "Rotate Piece Right failed\n";
    }
}

/*** @brief Rotates current piece anti-clockwise */
void rotatePieceLeft()
{
    int target = (currentPiece.rotation - 1 + 4) % 4;
    if (attemptRotation(currentPiece, target))
    {
        std::cout << "Rotate Piece Left (with kick if needed)\n";
        resetHangTime();
    }
    else
    {
        std::cout << "Rotate Piece Left failed\n";
    }
}

/*** @brief Rotates current piece 180 degrees */
void rotatePiece180()
{
    int target = (currentPiece.rotation + 2) % 4;
    if (attemptRotation(currentPiece, target))
    {
        std::cout << "Rotate Piece 180 (with kick if needed)\n";
    }
    else
    {
        std::cout << "Rotate Piece 180 failed\n";
    }
}

/*** @brief Swaps the current piece with the held piece, or holds a piece if none is held yet */
void holdPiece()
{
    int temp;
    if (swapsAvailable <= 0)
    { // has already swapped this turn
        return;
    }

    if (heldPiece.type == 0)
    { // No held piece yet
        heldPiece.type = currentPiece.type;
        spawnPiece();
    }
    else
    {
        temp = heldPiece.type;
        heldPiece.type = currentPiece.type;
        currentPiece.type = temp;
        currentPiece.x = COLS / 2 - 1;
        currentPiece.y = ROWS - SPAWN_HEIGHT;
        currentPiece.rotation = 0;
    }
    swapsAvailable--;
    std::cout << "\n\nHeld Piece: " << heldPiece.type << "\n"; // Debug message - tino
}

// =========== GAME UI =========== //

/*** @brief Helper func to draw text that's centered horizontally
 *   @param text String to draw
 *   @param y draw at y coordinate
 *   @param font glut font
 *   @param r,g,b colour value
 */
void drawCenteredText(std::string text, float y, void* font, float r, float g, float b) {
    int textWidth = glutBitmapLength(font, (const unsigned char*)text.c_str());
    int windowWidth = glutGet(GLUT_WINDOW_WIDTH);
    int windowHeight = glutGet(GLUT_WINDOW_HEIGHT);
    float aspect = (float)windowWidth / windowHeight;

    float worldWidthTotal;
    if (windowWidth >= windowHeight) {
        worldWidthTotal = 2.0f * aspect;
    } else {
        worldWidthTotal = 2.0f;
    }
    float textWidthWorld = ((float)textWidth / windowWidth) * worldWidthTotal;

    glColor3f(r, g, b);
    glRasterPos2f(-textWidthWorld / 2.0f, y); // Start at negative half-width to center on 0
    for (char c : text) glutBitmapCharacter(font, c);
}

/*** @brief Helper func that draws a piece centered within a specific bounding box
 *   @param pieceType ID of piece to draw
 *   @param boxLeft,boxBottom box edge in coordinate
 *   @param w,h box dimension
 */
void drawPieceInBox(int pieceType, float boxLeft, float boxBottom, float w, float h)
{
    if (pieceType == 0)
        return; // Don't draw if empty

    // Find min/max bounds of the piece shape
    int minX = 10, maxX = -1, minY = 10, maxY = -1;
    for (int i = 0; i < 4; i++)
    {
        int x = SHAPES[pieceType - 1][0][i][0];
        int y = SHAPES[pieceType - 1][0][i][1];
        if (x < minX)
            minX = x;
        if (x > maxX)
            maxX = x;
        if (y < minY)
            minY = y;
        if (y > maxY)
            maxY = y;
    }

    // Calculate Scale to fit box
    float scaleX = w / (maxX - minX + 1);
    float scaleY = h / (maxY - minY + 1);
    float scale = (scaleX < scaleY) ? scaleX : scaleY;
    if (pieceType == 1)
    {
        scale *= 0.75f;
    } // Scale down yellow piece a bit

    // Calculate point to center piece
    float offsetX = boxLeft + (w - scale * (maxX - minX + 1)) / 2.0f;
    float offsetY = boxBottom + (h - scale * (maxY - minY + 1)) / 2.0f;

    // Draw piece components
    float cr, cg, cb;
    idToColor(pieceType, cr, cg, cb);
    glColor3f(cr, cg, cb);

    for (int i = 0; i < 4; i++)
    {
        int bx = SHAPES[pieceType - 1][0][i][0];
        int by = SHAPES[pieceType - 1][0][i][1];

        float x = offsetX + (bx - minX) * scale;
        float y = offsetY + (by - minY) * scale;

        glBegin(GL_QUADS);
        glVertex2f(x + 0.002f, y + 0.002f);
        glVertex2f(x + scale - 0.002f, y + 0.002f);
        glVertex2f(x + scale - 0.002f, y + scale - 0.002f);
        glVertex2f(x + 0.002f, y + scale - 0.002f);
        glEnd();
    }
}

/*** @brief Draws critical game information */
void drawHUD()
{
    // Text strings
    std::string scoreText = "Score: " + std::to_string(score);
    std::string levelText = "Level: " + std::to_string(level);
    std::string linesText = "Lines Cleared: " + std::to_string(totalLinesCleared);
    std::string nextPieceLabel = "NEXT";
    std::string heldPieceLabel = "HOLD";
    std::string holdPrompt = "[C]";

    // Draw text
    glColor3f(1, 1, 1);
    glRasterPos2f(-0.95f, 0.85f);
    for (char c : scoreText)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);

    glRasterPos2f(-0.95f, 0.75f);
    for (char c : levelText)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);

    glRasterPos2f(-0.95f, 0.65f);
    for (char c : linesText)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);

    glRasterPos2f(0.45f, 0.53f);
    for (char c : nextPieceLabel)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, c);

    if (swapsAvailable == 0)
    {
        glColor3f(1, 0, 0);
    } // Red text to indicate unavailable swap moves
    glRasterPos2f(-0.65f, 0.53f);
    for (char c : heldPieceLabel)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, c);

    glRasterPos2f(-0.53f, 0.53f);
    for (char c : holdPrompt)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, c);

    // Next piece box background (dark gray)
    float gap = 0.225f; // gap between pieces
    glColor3f(0.2f, 0.2f, 0.2f);
    glBegin(GL_QUADS);
    for (int i = 0; i < 3; i++)
    {
        glVertex2f(0.66f, 0.51f - (i * gap));
        glVertex2f(0.44f, 0.51f - (i * gap));
        glVertex2f(0.44f, 0.29f - (i * gap));
        glVertex2f(0.66f, 0.29f - (i * gap));
    }

    // Held Piece box
    glVertex2f(-0.66f, 0.51f);
    glVertex2f(-0.44f, 0.51f);
    glVertex2f(-0.44f, 0.29f);
    glVertex2f(-0.66f, 0.29f);
    glEnd();

    // Draw Pieces
    float startY = 0.3f; // loop through the first 3 items in the deque
    for (size_t i = 0; i < nextPieces.size() && i < 3; i++)
        drawPieceInBox(nextPieces[i].type, 0.45f, startY - (i * gap), 0.2f, 0.2f);
    drawPieceInBox(heldPiece.type, -0.65f, 0.3f, 0.2f, 0.2f);
}

/*** @brief Draws the pause menu overlay */
void drawPauseMenu()
{
    // Semi-transparent dark overlay
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0, 0.0, 0.0, 0.7);
    glBegin(GL_QUADS);
    glVertex2f(-2, -2);
    glVertex2f(2, -2);
    glVertex2f(2, 2);
    glVertex2f(-2, 2);
    glEnd();
    glDisable(GL_BLEND);

    // Pause menu box
    glColor3f(0.3f, 0.3f, 0.3f);
    glBegin(GL_QUADS);
    glVertex2f(-0.4f, -0.3f);
    glVertex2f(0.4f, -0.3f);
    glVertex2f(0.4f, 0.3f);
    glVertex2f(-0.4f, 0.3f);
    glEnd();

    // Border
    glColor3f(1.0f, 1.0f, 1.0f);
    glLineWidth(3.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(-0.4f, -0.3f);
    glVertex2f(0.4f, -0.3f);
    glVertex2f(0.4f, 0.3f);
    glVertex2f(-0.4f, 0.3f);
    glEnd();

    // Text
    drawCenteredText("PAUSED", 0.15f, GLUT_BITMAP_HELVETICA_18, 1, 1, 1);
    drawCenteredText("Press ESC to Resume", 0.0f, GLUT_BITMAP_HELVETICA_12, 1, 1, 1);
    drawCenteredText("Press R to Restart", -0.1f, GLUT_BITMAP_HELVETICA_12, 1, 1, 1);
    drawCenteredText("Press Q to Quit", -0.2f, GLUT_BITMAP_HELVETICA_12, 1, 1, 1);
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    if (gameOver)
    {
        drawGrid();
        drawCells();

        // darker semi-transparent overlay
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.0, 0.0, 0.0, 0.8);
        glBegin(GL_QUADS);
        glVertex2f(-2, -2);
        glVertex2f(2, -2);
        glVertex2f(2, 2);
        glVertex2f(-2, 2);
        glEnd();
        glDisable(GL_BLEND);

        drawCenteredText("GAME OVER!", 0.2f, GLUT_BITMAP_HELVETICA_18, 1, 0, 0); // Red Color

        std::string scoreText = "Final Score: " + std::to_string(score);
        std::string levelText = "Final Level: " + std::to_string(level);
        std::string linesText = "Lines Cleared: " + std::to_string(totalLinesCleared);

        drawCenteredText(scoreText, 0.1f, GLUT_BITMAP_HELVETICA_18, 1, 1, 1);
        drawCenteredText(levelText, 0.0f, GLUT_BITMAP_HELVETICA_18, 1, 1, 1);
        drawCenteredText(linesText, -0.1f, GLUT_BITMAP_HELVETICA_18, 1, 1, 1);
        drawCenteredText("Press R to Restart", -0.25f, GLUT_BITMAP_HELVETICA_12, 1, 1, 1);
    }
    else if (paused)
    {
        // Draw game in background
        drawGrid();
        drawCells();
        drawCurrentPiece();
        drawGhostPiece();
        drawHUD();
        // Draw pause menu on top
        drawPauseMenu();
    }
    else
    {
        drawGrid();
        drawCells();
        drawCurrentPiece();
        drawGhostPiece();
        drawHUD();
    }

    glFlush();
}

// =========== INPUT DETECTION =========== //

void gameTick(int value);
void inputTick(int value);

float getTime()
{ // Helper function to get the current time. Used for smooth lateral piece movement
    return glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
}

/*** @brief Handles keyboard inputs for normal keys. Inputs are based off of Tetr.io default settings. */
void normalKeys(unsigned char key, int x, int y)
{
    if (paused && key != 27 && key != 'r' && key != 'R' && key != 'q' && key != 'Q')
        return; // Block all inputs except pause controls when paused
    if (gameOver && key != 'r' && key != 'R' && key != 'q' && key != 'Q')
        return; // Only allow restart key during game over
    switch (key)
    {
    case 'z': // ROTATE PIECE LEFT
        rotatePieceLeft();
        break;
    case 'x': // ROTATE PIECE RIGHT
        rotatePieceRight();
        break;
    case 'a': // ROTATE PIECE 180
        rotatePiece180();
        break;
    case 'c': // SWAP STORED PIECE
        holdPiece();
        break;
    case ' ': // HARD DROP
        hardDrop();
        break;
    case 27: // ESC - PAUSE/UNPAUSE GAME
        paused = !paused;
        std::cout << (paused ? "Game Paused\n" : "Game Resumed\n");
        break;
    case 'r': // RESTART GAME
    case 'R':
        if (paused || gameOver)
        {
            bool gameEnded = gameOver;
            restartGame();
            if (gameEnded) {
                glutTimerFunc(fallSpeed, gameTick, 0);
                glutTimerFunc(16, inputTick, 0);      
            }
            glutPostRedisplay();
        }
        break;
    case 'q': // QUIT GAME
    case 'Q':
        if (paused)
        {
            std::cout << "Quitting game...\n";
            exit(0);
        }
        break;
    }
    glutPostRedisplay();
}

/*** @brief Handles arrow key inputs */
void specialKeys(int key, int x, int y)
{
    if (gameOver)
        return;
    if (paused)
        return; // Block all arrow key inputs when paused

    float currentTime = getTime();
    switch (key)
    {
    case GLUT_KEY_DOWN: // Soft Drop
        if (!movePieceDown())
        {
            lockPiece();
            spawnPiece();
        }
        else
        {
            if (!keyDownHeld)
            {
                updateScore(2);
                movePieceDown;
                keyDownHeld = true;
                nextMoveTime = currentTime + DAS_DELAY;
            }
        }
        break;
    case GLUT_KEY_LEFT:
        if (!keyLeftHeld)
        { // MOVE PIECE LEFT (instant move on first press)
            movePieceLeft();
            keyLeftHeld = true;
            nextMoveTime = currentTime + DAS_DELAY; // Set delay for DAS (Delayed Auto Shift) (look it up)
        }
        break;
    case GLUT_KEY_RIGHT:
        if (!keyRightHeld)
        { // MOVE PIECE LEFT (instant move on first press)
            movePieceRight();
            keyRightHeld = true;
            nextMoveTime = currentTime + DAS_DELAY; // Set delay for DAS
        }
        break;
    }
    glutPostRedisplay();
}

/*** @brief Handles arrow key releases */
void specialKeysUp(int key, int x, int y)
{
    switch (key)
    {
    case GLUT_KEY_DOWN:
        keyDownHeld = false;
        break;
    case GLUT_KEY_LEFT:
        keyLeftHeld = false;
        break;
    case GLUT_KEY_RIGHT:
        keyRightHeld = false;
        break;
    }
}

// =========== GAME LOOP CONTROL =========== //

/*** @brief Handles window resizing */
void reshape(int w, int h)
{
    if (h == 0)
        h = 1; // Prevent divide by zero
    glViewport(0, 0, w, h);
    float aspect = (float)w / (float)h;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    // Adjust orthographic projection to maintain square aspect ratio
    if (w >= h)
    {
        glOrtho(-1.0 * aspect, 1.0 * aspect, -1.0, 1.0, -1.0, 1.0);
    }
    else
    {
        glOrtho(-1.0, 1.0, -1.0 / aspect, 1.0 / aspect, -1.0, 1.0);
    }

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void init()
{
    glClearColor(0.15f, 0.15f, 0.15f, 1.0f); // dark background
    srand(time(NULL));
    initGridVBO();

    for (int i = 0; i < 3; i++)
    { // fill the queue with 3 initial pieces
        TetrisPiece p;
        p.type = getNextPieceTypeFromBag();
        p.rotation = 0;
        p.x = 0;
        p.y = 0;
        nextPieces.push_back(p);
    }
    spawnPiece(); // This moves one from queue to board, adds a 4th to back
}

/*** @brief Main game tick callback
 *   @param value glut timer function standard, do not remove
 */
void gameTick(int value)
{
    if (!gameOver)
    {
        if (!paused)
        {
            movePieceDown();
            glutPostRedisplay();
        }
        glutTimerFunc(fallSpeed, gameTick, 0); // Always schedule next tick
    }
}

/*** @brief Allows for smooth piece movements
 *   @param value glut timer function standard, do not remove
 */
void inputTick(int value)
{
    float currentTime = getTime();

    if (!gameOver)
    {
        if (!paused)
        {
            if (inHangTime)
            {
                if (currentTime - lockStartTime > LOCK_DELAY)
                {
                    lockPiece();
                    spawnPiece();
                    inHangTime = false;
                }
            }

            if (keyDownHeld && currentTime >= nextMoveTime)
            { // Handle Down Hold
                movePieceDown();
                updateScore(2);
                nextMoveTime = currentTime + ARR_SPEED; // Once sliding, move at ARR speed (fast repeat)
                glutPostRedisplay();
            }
            if (keyLeftHeld && currentTime >= nextMoveTime)
            { // Handle Left Hold
                movePieceLeft();
                nextMoveTime = currentTime + ARR_SPEED;
                glutPostRedisplay();
            }
            if (keyRightHeld && currentTime >= nextMoveTime)
            { // Handle Right Hold
                movePieceRight();
                nextMoveTime = currentTime + ARR_SPEED;
                glutPostRedisplay();
            }
        }
        glutTimerFunc(16, inputTick, 0); // Always schedule next tick
    }
}
/*** @brief Resets the game to initial state */
void restartGame()
{
    // Reset game stats
    level = 0;
    score = 0;
    linesCleared = 0;
    totalLinesCleared = 0;
    fallSpeed = 1500;
    gameOver = false;
    paused = false;
    inHangTime = false;
    hangTimeResets = 0;
    swapsAvailable = SWAPS_PER_TURN;

    bgr = 0.15f;
    bgg = 0.15f;
    bgb = 0.15f;
    targetBGR = 0.15f;
    targetBGB = 0.15f;

    // Clear board
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            board[r][c] = 0;

    // Reset held piece
    heldPiece.type = 0;

    // Clear and refill next pieces queue
    nextPieces.clear();
    for (int i = 0; i < 3; i++)
    {
        TetrisPiece p;
        p.type = getNextPieceTypeFromBag();
        p.rotation = 0;
        p.x = 0;
        p.y = 0;
        nextPieces.push_back(p);
    }

    // Spawn new piece
    spawnPiece();

    // Reset background color
    glClearColor(bgr, bgg, bgb, 1.0f);

    std::cout << "Game Restarted!\n";
}

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_X, WINDOW_Y);
    glutInitWindowPosition((glutGet(GLUT_SCREEN_WIDTH) - WINDOW_X) / 2, 80);
    glutCreateWindow("ByteBlocks");

    GLenum err = glewInit();
    if (GLEW_OK != err) {
        std::cerr << "GLEW Error: " << glewGetErrorString(err) << std::endl;
        return 1;
    }

    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(normalKeys);
    glutSpecialFunc(specialKeys);
    glutSpecialUpFunc(specialKeysUp);
    glutReshapeFunc(reshape);
    glutTimerFunc(fallSpeed, gameTick, 0); // Gravity Loop
    glutTimerFunc(16, inputTick, 0);       // Input Loop
    glutMainLoop();

    return 0;
}