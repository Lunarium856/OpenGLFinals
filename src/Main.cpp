#include <GL/glut.h>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <string>
#include <chrono>
#include <thread>
#include <vector>
#include <algorithm>

// =========== GLOBALS =========== //
// Constants
const int WINDOW_X = 1090;
const int WINDOW_Y = 750;
const int ROWS = 24;
const int COLS = 10;

// Game stats
int level = 0;
int score = 0;
int linesCleared = 0;
int clearedIncrement = 2;
int linesClearedLevel1 = 5;
int swapsPerTurn = 1;
int swapsAvailable = 1;
int fallSpeed = 1500;
int fallSpeedLimit = 150;

// Game Control
bool keyLeftHeld = false;
bool keyRightHeld = false;
float nextMoveTime = 0.0f;
float dasDelay = 0.2f;                           // Delay before auto-shift (latency)
float arrSpeed = 0.05f;                          // Auto Repeat Rate (speed of slide)

bool gameOver = false;

int board[ROWS][COLS];
const float CELL_SIZE = 0.08f;                   // single square cells's width and height 
const float GRID_WIDTH = COLS * CELL_SIZE;       // Calculating grid dimensions from cell size
const float GRID_HEIGHT = ROWS * CELL_SIZE;
const float GRID_LEFT = -GRID_WIDTH / 2.0f;      // Centering the grid sa screen
const float GRID_BOTTOM = -GRID_HEIGHT / 2.0f;
const float CELL_PADDING = 0.001f;               // make padding smaller

struct TetrisPiece {                             // TetrisPiece struct for the diff pieces -nads
    int type;                                    // 1-7 for the diff shapes
    int rotation;                                // for future rotation of piece; left, right, 180
    int x, y;                                    // position on grid (column, row)
};

TetrisPiece currentPiece;                        // Active Piece
TetrisPiece heldPiece;                           // Stored Piece
TetrisPiece nextPiece;                           // Next Piece to spawn
std::vector<int> bag = {1,2,3,4,5,6,7};          // Pieces that can be spawned. Used for smart random.

// TetrisPiece shapes [type, rotation, 4 blocks/piece, xy offset]
int SHAPES[7][4][4][2] = {
    { // Square piece (yellow)
        {{0, 0}, {1, 0}, {0, 1}, {1, 1}},        // rotation 0
        {{0, 0}, {1, 0}, {0, 1}, {1, 1}},        // rotation 1
        {{0, 0}, {1, 0}, {0, 1}, {1, 1}},        // rotation 2
        {{0, 0}, {1, 0}, {0, 1}, {1, 1}}},       // rotation 3
    { // I piece (cyan)
        {{0, 0}, {1, 0}, {2, 0}, {3, 0}}, 
        {{2, 0}, {2, 1}, {2, 2}, {2, 3}},
        {{0, 2}, {1, 2}, {2, 2}, {3, 2}},
        {{1, 0}, {1, 1}, {1, 2}, {1, 3}}},
    { // S piece (green)
        {{1, 0}, {2, 0}, {0, 1}, {1, 1}},
        {{1, 0}, {1, 1}, {2, 1}, {2, 2}},
        {{1, 1}, {2, 1}, {0, 2}, {1, 2}},
        {{0, 0}, {0, 1}, {1, 1}, {1, 2}}},
    { // Z piece (red)
        {{0, 0}, {1, 0}, {1, 1}, {2, 1}},
        {{2, 0}, {1, 1}, {2, 1}, {1, 2}},
        {{0, 1}, {1, 1}, {1, 2}, {2, 2}},
        {{1, 0}, {0, 1}, {1, 1}, {0, 2}}},
    { // T piece (magenta)
        {{1, 0}, {0, 1}, {1, 1}, {2, 1}},
        {{1, 0}, {1, 1}, {2, 1}, {1, 2}},
        {{0, 1}, {1, 1}, {2, 1}, {1, 2}},
        {{1, 0}, {0, 1}, {1, 1}, {1, 2}}},
    { // J piece (blue)
        {{0, 0}, {0, 1}, {1, 1}, {2, 1}},
        {{1, 0}, {2, 0}, {1, 1}, {1, 2}},
        {{0, 1}, {1, 1}, {2, 1}, {2, 2}},
        {{1, 0}, {1, 1}, {0, 2}, {1, 2}}},
    { // L piece (orange)
        {{2, 0}, {0, 1}, {1, 1}, {2, 1}},
        {{1, 0}, {1, 1}, {1, 2}, {2, 2}},
        {{0, 1}, {1, 1}, {2, 1}, {0, 2}},
        {{0, 0}, {1, 0}, {1, 1}, {1, 2}}}};

/*** @brief Applies piece colours
 * @param id = piece id | r, g, b = RGB values of piece
 */
void idToColor(int id, float &r, float &g, float &b) {
    switch (id) {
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
    default: // gray (empty)
        r = g = b = 0.2f;
        break;
    }
}

// =========== GAME GRID =========== // 

/*** @brief Draws the game grid */
void drawGrid() {
    glColor3f(0, 0, 0);
    glBegin(GL_LINES);

      const int VISIBLE_ROWS = ROWS - 4; // allowance at top for spawning pieces
      const float GRID_TOP_VISIBLE = GRID_BOTTOM + (VISIBLE_ROWS * CELL_SIZE); // top of visible grid

    for (int c = 0; c <= COLS; c++) { // Vertical lines
        // new calculated constants
        float x = GRID_LEFT + (c * CELL_SIZE);

        glVertex2f(x, GRID_BOTTOM);
        glVertex2f(x, GRID_TOP_VISIBLE); // draw to top of grid
        
    }

    for (int r = 0; r <= VISIBLE_ROWS; r++) { // Horizontal Lines
        // new calculated constants
        float y = GRID_BOTTOM + (r * CELL_SIZE);
        glVertex2f(GRID_LEFT, y);
        glVertex2f(GRID_LEFT + GRID_WIDTH, y); // draw to right of grid
    }
    glEnd();
}

/*** @brief Creates the coordinates system as cells for the pieces */
void drawCells() {
    float cellW = GRID_WIDTH / COLS;
    float cellH = GRID_HEIGHT / ROWS;

    const int VISIBLE_ROWS = ROWS - 2;
     // allowance at top for spawning pieces
    for (int r = 0; r < VISIBLE_ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int id = board[r][c];
            if (id == 0) continue;

            float cr, cg, cb;
            idToColor(id, cr, cg, cb);
            glColor3f(cr, cg, cb);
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
void drawCurrentPiece() {
    float cellW = GRID_WIDTH / COLS;
    float cellH = GRID_HEIGHT / ROWS;

    float cr, cg, cb;
    idToColor(currentPiece.type, cr, cg, cb);
    glColor3f(cr, cg, cb);

    for (int i = 0; i < 4; i++) {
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
bool isValidPosition(const TetrisPiece &piece) {
    for (int i = 0; i < 4; i++) {
        int blockX = piece.x + SHAPES[piece.type - 1][piece.rotation][i][0];
        int blockY = piece.y + SHAPES[piece.type - 1][piece.rotation][i][1];

        // checks boundaries
        if (blockX < 0 || blockX >= COLS || blockY < 0 || blockY >= ROWS)
            return false;

        // checks collision with existing blocks
        if (board[blockY][blockX] != 0)
            return false;
    }
    return true;
}

/*** @brief for wall kick for rotating at the edge of grid */
bool attemptRotation(TetrisPiece &piece, int targetRotation) {

    int origX = piece.x;
    int origRotation = piece.rotation;

        piece.rotation = targetRotation % 4;
    if (piece.rotation < 0) piece.rotation += 4;

    // kick offsets to try (0 = no shift, then right, left, farther right, farther left)
    const int kicks[] = { 0,  1, -1,  2, -2 };
    const int kickCount = sizeof(kicks) / sizeof(kicks[0]);

    for (int k = 0; k < kickCount; ++k) {
        piece.x = origX + kicks[k];
        if (isValidPosition(piece)) {
            // success: piece.rotation already set and piece.x adjusted
            return true;
        }
    }

    // none of the kicks worked — restore original and fail
    piece.x = origX;
    piece.rotation = origRotation;
    return false;
    
}

/*** @brief handles adding player score
 * @param eventType (1 / 2 / 3) What triggered the score update (Line clear / soft drop / hard drop)
 * @param pieceHeight Used only for score calculation on hard drops
 */
void updateScore(int eventType, int pieceHeight = 0) { 
    switch(eventType) {
        case 1: // Line clear
            score += (100 * (level + 1));
            if (linesCleared >= linesClearedLevel1 + (level * clearedIncrement)) {
                linesCleared -= (linesClearedLevel1 + (level * clearedIncrement));
                if (fallSpeed > fallSpeedLimit) {
                    fallSpeed -= 150;
                }
                level++;
                std::cout << "Level: " << level << "\n";
                std::cout << "Lines cleared: " << linesCleared << "\n";
                std::cout << "Fall Speed: " << fallSpeed << "\n";
            }
            break;
        case 2: // Soft drop
            score++;
            std::cout << "Soft drop\n";             // Debug message - tino
            break;
        case 3: // Hard drop
            std::cout << pieceHeight << "\n";       // Debug message - tino
            std::cout << currentPiece.y << "\n";    // Debug message - tino 
            score += (pieceHeight - currentPiece.y)*2;
            break;
        default: // Auto falling
            break;
    }
}

// NOTE: CREATE SETTING TO ENABLE / DISABLE. THIS SETTING MAY CAUSE PERFORMANCE HITCHES.
void flashLine(int r) {
    for(int i=0;i<3;i++){
        for(int c=0;c<COLS;c++) board[r][c]=8; // flash red
        glutPostRedisplay(); std::this_thread::sleep_for(std::chrono::milliseconds(100));
        for(int c=0;c<COLS;c++) board[r][c]=0;
        glutPostRedisplay(); std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

/*** @brief Checks for full lines & clears them */
void checkFullLines() {
    for(int r = 0; r < ROWS; r++){
        bool fullLine = true;
        for(int c = 0; c < COLS; c++){
            if(board[r][c]==0) { 
                fullLine = false; 
                break; }
        }
        if(fullLine){
            // flashLine(r);
            for(int row = r; row < ROWS-1; row++){
                for(int col = 0; col < COLS; col++)
                    board[row][col] = board[row+1][col];
            }
            for(int col = 0; col < COLS; col++) {
                board[ROWS-1][col]=0;
            }
            linesCleared++;
            std::cout << "Lines cleared:" << linesCleared << "\n";
            r--;
            updateScore(1);
        }
    }
}

/*** @brief locks piece on the grid */
void lockPiece() {
    for (int i = 0; i < 4; i++) {
        int blockX = currentPiece.x + SHAPES[currentPiece.type - 1][currentPiece.rotation][i][0];
        int blockY = currentPiece.y + SHAPES[currentPiece.type - 1][currentPiece.rotation][i][1];

        if (blockY >= 0 && blockY < ROWS && blockX >= 0 && blockX < COLS)
            board[blockY][blockX] = currentPiece.type;
    }
    swapsAvailable = swapsPerTurn;
    checkFullLines();
}

/*** @brief Creates a new piece based on given type */
void spawnPiece(){
    currentPiece = nextPiece;
    std::cout << "Piece type: " << currentPiece.type << "\n";

    int c = 0;
    for(int i = 0; i < 7; i++) { // Check if bag is empty (all values are 0)
        if (bag[i] == 0) {c++;}
    }

    if (c == 7) { // refill bag if empty
        for (int i = 0; i < 7; i++) {
            bag[i] = i+1;
        } std::cout << "bag refilled\n";
    }

    // Choose a valid piece
    int pieceId = 0; 
    int index = 0;
    do {
        index = rand() % 7;
        pieceId = bag[index];
    } while (pieceId == 0);

    bag[index] = 0;
    nextPiece.type = pieceId;

    nextPiece.rotation = 0;
    nextPiece.x = 0; // reset for preview calculation
    nextPiece.y = 0;

    currentPiece.x = COLS / 2 - 1;
    currentPiece.y = ROWS - 6;
    currentPiece.rotation = 0;

    if(!isValidPosition(currentPiece)){
        gameOver = true;
        std::cout<<"GAME OVER!\n";
    }
}

/*** @brief Draws a semi-transparent indicator of where the current piece will land */
void drawGhostPiece() {
    TetrisPiece g = currentPiece;
    while (true) { // renders piece at lowest valid y
        g.y -= 1;
        if (!isValidPosition(g)) { g.y += 1; break; }
    }

    float cr, cg, cb;
    idToColor(g.type, cr, cg, cb); // Dimmer version of piece colour

    // enable blending and draw each block at (g.x + offset, g.y + offset)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(cr, cg, cb, 0.22f); // low alpha for ghost

    float cellW = GRID_WIDTH / COLS;
    float cellH = GRID_HEIGHT / ROWS;

    for (int i = 0; i < 4; ++i) {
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

void movePieceLeft() { // move piece to left
    currentPiece.x--;
    if (!isValidPosition(currentPiece))
        currentPiece.x++; // undo move
    std::cout << "Move Piece Left\n";
}

void movePieceRight() { // move piece to right
    currentPiece.x++;
    if (!isValidPosition(currentPiece))
        currentPiece.x--; // undo move
    std::cout << "Move Piece Right\n";
}

/*** @brief Handles downward piece movement, or "drops" */
bool movePieceDown() {
    currentPiece.y--;
    if (!isValidPosition(currentPiece)) {
        currentPiece.y++; // undo move
        return false;     // can't move down
    }
    return true; // moved successfully
}

void hardDrop() { // space drop
    int pieceHeight = currentPiece.y;
    while(movePieceDown());
    updateScore(3, pieceHeight);
    lockPiece();
    spawnPiece();
    std::cout << "Hard drop\n";
}

// PACHECK PO NG ROTATION T___T
// TODO: Adjust rotation logic, remove rotation collision detection for the top of the grid
void rotatePieceRight() { // rotate piece cw with wall-kick attempts
    int target = (currentPiece.rotation + 1) % 4;
    if (attemptRotation(currentPiece, target)) {
        std::cout << "Rotate Piece Right (with kick if needed)\n";
    } else {
        std::cout << "Rotate Piece Right failed\n";
    }
}

void rotatePieceLeft() { // rotate piece ccw with wall-kick attempts
    int target = (currentPiece.rotation - 1 + 4) % 4;
    if (attemptRotation(currentPiece, target)) {
        std::cout << "Rotate Piece Left (with kick if needed)\n";
    } else {
        std::cout << "Rotate Piece Left failed\n";
    }
}

void rotatePiece180() { // rotate piece 180 with wall-kick attempts
    int target = (currentPiece.rotation + 2) % 4;
    if (attemptRotation(currentPiece, target)) {
        std::cout << "Rotate Piece 180 (with kick if needed)\n";
    } else {
        std::cout << "Rotate Piece 180 failed\n";
    }
}


void swapPiece() { // Swap held piece
    int temp;
    if (swapsAvailable <= 0) { // has already swapped this turn
        return;
    }

    if (heldPiece.type == 0) { // No held piece yet
        heldPiece.type = currentPiece.type;
        spawnPiece();
    } else {
        temp = heldPiece.type;
        heldPiece.type = currentPiece.type;
        currentPiece.type = temp;
        currentPiece.x = COLS / 2 - 1;
        currentPiece.y = ROWS - 3;
        currentPiece.rotation = 0;
    }
    swapsAvailable--;
    std::cout << "\n\nHeld Piece: " << heldPiece.type << "\n";  // Debug message - tino
}

// =========== GAME UI =========== //

/*** @brief Draw score and next piece in top-left corner */
void drawScore(){
    std::string scoreText="Score: "+std::to_string(score);      // Score text
    std::string nextPieceLabel = "NEXT";                        // Put this above the next piece box
    std::string heldPieceLabel = "HOLD";                        // Put this above the held piece box
    glColor3f(1,1,1);
    glRasterPos2f(-0.95f,0.85f);
    for(char c: scoreText) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    }

    // Next piece box background (dark gray)
    glColor3f(0.2f,0.2f,0.2f);
    glBegin(GL_QUADS);
    glVertex2f(-0.95f,0.7f);
    glVertex2f(-0.75f,0.7f);
    glVertex2f(-0.75f,0.5f);
    glVertex2f(-0.95f,0.5f);
    glEnd();

    // Held Piece box
    glBegin(GL_QUADS);
    glVertex2f(-0.95f,0.4f);
    glVertex2f(-0.75f,0.4f);
    glVertex2f(-0.75f,0.2f);
    glVertex2f(-0.95f,0.2f);
    glEnd();

    // Draw next piece centered in the box
    float boxLeft = -0.95f, boxBottom = 0.5f;
    float boxWidth = 0.2f, boxHeight = 0.2f;

    // find min/max x,y of piece
    int minX = 10, maxX =- 1, minY = 10, maxY =-1;
    for(int i = 0; i < 4; i++){
        int x = SHAPES[nextPiece.type-1][0][i][0];
        int y = SHAPES[nextPiece.type-1][0][i][1];
        if(x<minX) minX=x;
        if(x>maxX) maxX=x;
        if(y<minY) minY=y;
        if(y>maxY) maxY=y;
    }
    float scaleX = boxWidth/(maxX-minX+1);
    float scaleY = boxHeight/(maxY-minY+1);
    float scale = (scaleX<scaleY)?scaleX:scaleY;

    float offsetX = boxLeft + (boxWidth - scale*(maxX-minX+1))/2.0f;
    float offsetY = boxBottom + (boxHeight - scale*(maxY-minY+1))/2.0f;

    float cr,cg,cb;
    idToColor(nextPiece.type, cr,cg,cb);
    glColor3f(cr,cg,cb);

    for(int i = 0; i < 4; i++){
        int bx = SHAPES[nextPiece.type-1][0][i][0];
        int by = SHAPES[nextPiece.type-1][0][i][1];

        float x = offsetX + (bx - minX) * scale;
        float y = offsetY + (by - minY) * scale;

        glBegin(GL_QUADS);
        glVertex2f(x+0.002f, y+0.002f);
        glVertex2f(x+scale-0.002f, y+0.002f);
        glVertex2f(x+scale-0.002f, y+scale-0.002f);
        glVertex2f(x+0.002f, y+scale-0.002f);
        glEnd();
    }
}

void display(){
    glClear(GL_COLOR_BUFFER_BIT);

    if(gameOver){
        // darker semi-transparent overlay
        glColor4f(0.0,0.0,0.0,0.8);
        glBegin(GL_QUADS);
        glVertex2f(-2,-2); glVertex2f(2,-2);
        glVertex2f(2,2); glVertex2f(-2,2);
        glEnd();

        std::string text="GAME OVER!";
        glColor3f(1,0,0);
        glRasterPos2f(-0.3f,0);
        for(char c:text) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);

        std::string scoreText="Final Score: "+std::to_string(score);
        glColor3f(1,1,1);
        glRasterPos2f(-0.35f,-0.1f);
        for(char c:scoreText) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
    } else {
        drawCells();
        drawGhostPiece();
        drawCurrentPiece();
        drawGrid();
        drawScore();
    }

    glFlush();
}

/*** @brief Main game tick callback */
void gameTick(int value) {
    if (!gameOver) {
        if(!movePieceDown()){
            lockPiece();
            spawnPiece();
        }
        glutPostRedisplay();
        glutTimerFunc(fallSpeed, gameTick, 0);
    }
}

// =========== INPUT DETECTION =========== //

float getTime() { // Helper function to get the current time. Used for smooth lateral piece movement
    return glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
}

/*** @brief Handles keyboard inputs for normal keys. Inputs are based off of Tetr.io default settings. */
void normalKeys(unsigned char key, int x, int y) {
    if (gameOver == false) {
        switch (key) {
        case 'z': // ROTATE PIECE LEFT
            rotatePieceLeft();
            break;
        case 'x': // ROTATE PIECE RIGHT
            rotatePieceRight();
            break;
        case 'a': // ROTATE PIECE 180
            rotatePiece180();
            break;
        case 'c':
        case 'v': // SWAP STORED PIECE
            swapPiece();
            break;
        case ' ': // HARD DROP
            hardDrop();
            break;
        case 27: // PAUSE GAME
            std::cout << "Pause Game\n";
            break;
        }
    } glutPostRedisplay();
}

/*** @brief Handles arrow key inputs */
void specialKeys(int key, int x, int y) {
    if (gameOver) return;

    float currentTime = getTime();

    switch (key) {
    case GLUT_KEY_DOWN: // Soft Drop
        updateScore(2);
        if (!movePieceDown()) {
            lockPiece();
            spawnPiece();
        }
        break;
    case GLUT_KEY_LEFT:
        if (!keyLeftHeld) { // MOVE PIECE LEFT (instant move on first press)
            movePieceLeft();
            keyLeftHeld = true;
            nextMoveTime = currentTime + dasDelay; // Set delay for DAS (Delayed Auto Shift) (look it up)
        }
        break;
    case GLUT_KEY_RIGHT:
        if (!keyRightHeld) { // MOVE PIECE LEFT (instant move on first press)
            movePieceRight();
            keyRightHeld = true;
            nextMoveTime = currentTime + dasDelay; // Set delay for DAS
        }
        break;
    }
    glutPostRedisplay();
}

/*** @brief Handles arrow key releases */
void specialKeysUp(int key, int x, int y) {
    switch (key) {
    case GLUT_KEY_LEFT:
        keyLeftHeld = false;
        break;
    case GLUT_KEY_RIGHT:
        keyRightHeld = false;
        break;
    }
}

/*** @brief Handles window resizing */
void reshape(int w, int h) {
    if (h == 0) h = 1; // Prevent divide by zero
    glViewport(0, 0, w, h);
    float aspect = (float)w / (float)h;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    
    // Adjust orthographic projection to maintain square aspect ratio
    if (w >= h) {
        glOrtho(-1.0 * aspect, 1.0 * aspect, -1.0, 1.0, -1.0, 1.0);
    } else {
        glOrtho(-1.0, 1.0, -1.0 / aspect, 1.0 / aspect, -1.0, 1.0);
    }

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void init() {
    glClearColor(0.15f,0.15f,0.15f,1.0f); // dark background
    srand(time(NULL));
    nextPiece.type = rand()%7 + 1;
    spawnPiece();
}

/*** @brief allows for smooth piece movements */
void inputTick(int value) {
    float currentTime = getTime();

    if (!gameOver) {
        // Handle Left Hold
        if (keyLeftHeld && currentTime >= nextMoveTime) {
            movePieceLeft();
            // Once sliding, move at ARR speed (fast repeat)
            nextMoveTime = currentTime + arrSpeed;
            glutPostRedisplay();
        }
        // Handle Right Hold
        if (keyRightHeld && currentTime >= nextMoveTime) {
            movePieceRight();
            // Once sliding, move at ARR speed (fast repeat)
            nextMoveTime = currentTime + arrSpeed;
            glutPostRedisplay();
        }
    }
    glutTimerFunc(16, inputTick, 0); // Run approx 60 times a second
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_X, WINDOW_Y);
    glutInitWindowPosition((glutGet(GLUT_SCREEN_WIDTH) - WINDOW_X) / 2, 100);
    glutCreateWindow("ByteBlocks");

    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(normalKeys);
    glutSpecialFunc(specialKeys);
    glutSpecialUpFunc(specialKeysUp);
    glutReshapeFunc(reshape);
    glutTimerFunc(fallSpeed, gameTick, 0);  // Gravity Loop
    glutTimerFunc(16, inputTick, 0);        // Input Loop
    glutMainLoop();
    
    return 0;
}