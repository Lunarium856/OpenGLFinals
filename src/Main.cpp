#include <GL/glut.h>
#include <iostream>
#include <cstdlib>
#include <ctime>

// --- Global variables for vertex and color data ---
GLfloat g_vertex_data[36];
GLubyte g_color_data[54];

// --- Global variables for object translation ---
GLfloat g_translate_x = 0.0f;
GLfloat g_translate_y = 0.0f;

const int WINDOW_X = 1090;
const int WINDOW_Y = 750;
const int ROWS = 20;
const int COLS = 10;
bool gameOver = false;

int board[ROWS][COLS];
const float CELL_SIZE = 0.08f; // single square cells's width and height 
const float GRID_WIDTH = COLS * CELL_SIZE; // Calculating grid dimensions from cell size
const float GRID_HEIGHT = ROWS * CELL_SIZE;
const float GRID_LEFT = -GRID_WIDTH / 2.0f; // Centering the grid sa screen
const float GRID_BOTTOM = -GRID_HEIGHT / 2.0f;
const float CELL_PADDING = 0.001f; // make padding smaller


// TetrisPiece struct for the diff pieces -nads
struct TetrisPiece
{
    int type;     // 1-7 for the diff shapes
    int rotation; // for future rotation of piece; left, right, 180
    int x, y;     // position on grid (column, row)
};

TetrisPiece currentPiece; // active piece

// TetrisPiece shapes [type, rotation, 4 blocks/piece, xy offset]
int SHAPES[7][4][4][2] = {
    { // Square piece (yellow)
        {{0, 0}, {1, 0}, {0, 1}, {1, 1}},  // rotation 0
        {{0, 0}, {1, 0}, {0, 1}, {1, 1}},  // rotation 1
        {{0, 0}, {1, 0}, {0, 1}, {1, 1}},  // rotation 2
        {{0, 0}, {1, 0}, {0, 1}, {1, 1}}}, // rotation 3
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

/*** @brief Helper func to apply the correct piece colour
 *   @param id = piece id | r, g, b = RGB values of piece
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
            r = g = b = 0.6f;
            break;
    }
}

/*** @brief Draws the game grid */
void drawGrid() {
    glColor3f(0, 0, 0);
    glBegin(GL_LINES);

    for (int c = 0; c <= COLS; c++) { // vertical lines
        // new calculated constants
        float x = GRID_LEFT + (c * CELL_SIZE);
        glVertex2f(x, GRID_BOTTOM);
        glVertex2f(x, GRID_BOTTOM + GRID_HEIGHT); // draw to top of grid
        
    }
    
    for (int r = 0; r <= ROWS; r++) { // Horizontal Lines
        // new calculated constants
        float y = GRID_BOTTOM + (r * CELL_SIZE);
        glVertex2f(GRID_LEFT, y);
        glVertex2f(GRID_LEFT + GRID_WIDTH, y); // draw to right of grid
    }
    glEnd();
}

/*** @brief KINDLY ADD A DOCSTRING TO THIS BC IM NOT ENTIRELY SURE WHAT THIS DOES -tino */
void drawCells() {
    float cellW = GRID_WIDTH / COLS;
    float cellH = GRID_HEIGHT / ROWS;

    for (int r = 0; r < ROWS; r++) {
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

/*** @brief checks if current piece position is valid */
bool isValidPosition(const TetrisPiece &piece)
{
    for (int i = 0; i < 4; i++)
    {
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

/*** @brief draw current falling */
void drawCurrentPiece() {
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

/*** @brief locks piece on the grid */
void lockPiece() {
    for (int i = 0; i < 4; i++) {
        int blockX = currentPiece.x + SHAPES[currentPiece.type - 1][currentPiece.rotation][i][0];
        int blockY = currentPiece.y + SHAPES[currentPiece.type - 1][currentPiece.rotation][i][1];

        if (blockY >= 0 && blockY < ROWS && blockX >= 0 && blockX < COLS)
            board[blockY][blockX] = currentPiece.type;
    }
}

void spawnPiece(int type) { // create new falling piece
    currentPiece.type = type;
    currentPiece.rotation = 0;
    currentPiece.x = COLS / 2 - 1;
    currentPiece.y = ROWS - 2;

    if (!isValidPosition(currentPiece)) {
        gameOver = true;
        std::cout << "GAME OVER!\n";
        // to do: handle game over ??
    }
}

void movePieceLeft() { // move piece to left
    currentPiece.x--;
    if (!isValidPosition(currentPiece))
        currentPiece.x++; // undo move
}

void movePieceRight() { // move piece to right
    currentPiece.x++;
    if (!isValidPosition(currentPiece))
        currentPiece.x--; // undo move
}

bool movePieceDown() { // soft drop down
    currentPiece.y--;
    if (!isValidPosition(currentPiece)) {
        currentPiece.y++; // undo move
        return false;     // can't move down
    }
    return true; // moved successfully
}

void hardDrop() { // space drop
    while (movePieceDown())
        ;
    lockPiece();
    spawnPiece(rand() % 7 + 1); // spawn random piece
}

// PACHECK PO NG ROTATION T___T
// TODO: Adjust rotation logic, remove rotation collision detection for the top of the grid
void rotatePieceRight() { // rotate piece cw
    int oldRotation = currentPiece.rotation;
    currentPiece.rotation = (currentPiece.rotation + 1) % 4;

    if (!isValidPosition(currentPiece))
        currentPiece.rotation = oldRotation; // undo rotation
}

void rotatePieceLeft() { // rotate piece countercw
    int oldRotation = currentPiece.rotation;
    currentPiece.rotation = (currentPiece.rotation - 1 + 4) % 4;

    if (!isValidPosition(currentPiece))
        currentPiece.rotation = oldRotation; // undo rotation
}

void rotatePiece180() { // rotate piece 180
    int oldRotation = currentPiece.rotation;
    currentPiece.rotation = (currentPiece.rotation + 2) % 4;

    if (!isValidPosition(currentPiece))
        currentPiece.rotation = oldRotation; // undo rotation
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glLineWidth(3.0);

    glPushMatrix();
    glTranslatef(g_translate_x, g_translate_y, 0.0f);

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(2, GL_FLOAT, 0, g_vertex_data);
    glColorPointer(3, GL_UNSIGNED_BYTE, 0, g_color_data);
    glDrawArrays(GL_TRIANGLES, 0, 18);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);

    glPopMatrix();
    drawCells();
    drawCurrentPiece();
    drawGrid();
    glFlush();
}

void init() {
    glClearColor(0.8, 0.8, 0.8, 1.0);
    srand(time(NULL));
    spawnPiece(rand() % 7 + 1); // random piece spawn
}

// INPUTS ARE BASED OFF OF THE DEFAULT SETTINGS ON TETR.IO
// CURRENTLY ONLY SENDS PRINT STATEMENTS FOR DEBUGGING
// pacheck po how yung rotation + may logic error ata me dun, kindly revise nalang if ever -nads

/*** @brief Handles keyboard inputs for normal keys */
void normalKeys(unsigned char key, int x, int y) {
    if (gameOver == false) {
        switch (key) {
        case 'z': // ROTATE PIECE LEFT
            std::cout << "Rotate piece left\n";
            rotatePieceLeft();
            break;
        case 'x': // ROTATE PIECE RIGHT
            std::cout << "Rotate piece right\n";
            rotatePieceRight();
            break;
        case 'a': // ROTATE PIECE 180
            std::cout << "Rotate piece 180\n";
            rotatePiece180();
            break;
        case 'v':                               // SWAP STORED PIECE
            std::cout << "Swap stored piece\n"; // ewan ko pa rito xd - nads
            break;
        case ' ': // ROTATE PIECE RIGHT
            std::cout << "Hard drop\n";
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
    if (gameOver == false) {
        switch (key) {
        case GLUT_KEY_DOWN: // SOFT DROP
            std::cout << "Soft drop\n";
            if (!movePieceDown()) {
                lockPiece();
                spawnPiece(rand() % 7 + 1);
            }
            break;
        case GLUT_KEY_LEFT: // MOVE PIECE LEFT
            std::cout << "Move piece left\n";
            movePieceLeft();
            break;
        case GLUT_KEY_RIGHT: // MOVE PIECE RIGHT
            std::cout << "Move piece right\n";
            movePieceRight();
            break;
        }
    } glutPostRedisplay();
}

/*** @brief Handles window resizing and sets up the coordinate system. */
void reshape(int w, int h) {
    if (w != WINDOW_X || h != WINDOW_Y) {
        glutReshapeWindow(WINDOW_X, WINDOW_Y);
        return; // get called again with the correct dimensions
    }
    glViewport(0, 0, w, h);
    float aspect = (float)w / (float)h;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-aspect, aspect, -1.0, 1.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_X, WINDOW_Y);
    glutInitWindowPosition((glutGet(GLUT_SCREEN_WIDTH) - WINDOW_X) / 2, 100);
    glutCreateWindow("GLetris");

    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(normalKeys);
    glutSpecialFunc(specialKeys);
    glutReshapeFunc(reshape);
    glutMainLoop();

    return 0;
}