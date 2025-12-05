#include <GL/glew.h>
#include <GL/glut.h>
#include <SOIL/SOIL.h>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <string>
#include <map>
#include <fstream>
#include <filesystem>
#include <vector>
#include <deque>
#include <algorithm>
#include <cmath>
#include <array>
#include <tuple>
#include <unistd.h>
namespace fs = std::filesystem;

// =========== GLOBALS =========== //
// Constants
const int WINDOW_X = 1200;
const int WINDOW_Y = 900;
const int ROWS = 25;
const int COLS = 10;

// Game State Enum
enum GameState {
    MENU_STATE,
    TRANSITION_STATE,
    GAME_STATE,
    GAMEOVER_STATE
};

GameState currentState = MENU_STATE;

// Menu Globals
GLuint bgTexture;                  // Menu texture
int selectedIndex = 0;
const char* buttons[] = {"START GAME", "OPTIONS", "EXIT"};

// Animation variables for Transition
float transitionProgress = 0.0f; // 0.0 = Menu, 1.0 = Game
bool isTransitioningToGame = true; // Direction of transition

// Vertex Buffer Objects
GLuint gridVBO;
int gridVertexCount = 0;
GLuint cubeVBO, cubeIBO;
const int cubeIndexCount = 24;

// Frontend stuff
float bgr = 0.15f;                          // Background colour (red)
float bgg = 0.15f;                          // Background colour (green)
float bgb = 0.15f;                          // Background colour (blue)
float targetBGR = 0.15f;                    // Fade to this colour
float targetBGB = 0.15f;                    // Fade to this colour
float baseGridGlowR = 0.0f;
float baseGridGlowG = 0.5f;
float baseGridGlowB = 0.5f;
float dimmerAlpha = 0.25f;
float heldBoxR = 0.0f;
float heldTextGB = 1.0f;

const float GLOW_FLASH_AMOUNT = 0.6f;       // Brightness increase on line clear
float currentGlowR = baseGridGlowR;         // Dynamic Red channel
float currentGlowG = baseGridGlowG;         // Dynamic Green channel
float currentGlowB = baseGridGlowB;         // Dynamic Blue channel
float currentDimmerA = dimmerAlpha;

const float PI = 3.1415926f;   
const float SUB_CUBE_SIZE = 0.5f;           // Cube size for 3D BG pieces
const int BG_PIECES = 6;                    // Amount of 3D BG Pieces
const int BG_TICKSPEED = 16;                // 60 FPS update rate for background
const float Z_RESET_POSITION = -25.0f;

// Game stats
int level = 0;
int score = 0;
int linesCleared = 0;
int totalLinesCleared = 0;
int clearedIncrement = 2;                   // Additional line clears needed per level
int baseLinesCleared = 8;                   // Starting requirement for line clears to level up
int fallSpeed = 1500;                       // Interval in ms for piece gravity
int fallSpeedLimit = 75;                    // Max falling speed for pieces

// Game Control
const int SWAPS_PER_TURN = 1;               // Number of piece holds you can perform before current piece is locked
const float LOCK_DELAY = 0.5f;              // 500ms lock delay (Standard)
const float DAS_DELAY = 0.15f;              // Delay before auto-shift (latency)
const float ARR_SPEED = 0.025f;             // Auto Repeat Rate (speed of slide)
const int SPAWN_HEIGHT = 4;                 // Rows above visible grid where pieces spawn
const int MAX_HANG_TIME_RESETS = 8;         // How many valid moves can be performed to stall piece locking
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

struct TetrisPiece { // TetrisPiece struct for the diff pieces -nads
    int type;        // 1-7 for the diff shapes
    int rotation;    // for future rotation of piece; left, right, 180
    int x, y;        // position on grid (column, row)
};

struct TetrisPieceStateBG {
    float x, y, z;               
    float rotationAngleX, rotationAngleY, rotationAngleZ; 
    float scalePhase;            
    float colorPhase;            
    float rotationSpeedX, rotationSpeedY, rotationSpeedZ; 
    float scaleSpeed;            
    float colorSpeed;            
    float xSpeed, ySpeed, zSpeed; 
    int type; // Use int for piece type (1-7) to match SHAPES array indexing
};

TetrisPiece currentPiece;                       // Active Piece
TetrisPiece heldPiece;                          // Stored Piece
std::deque<TetrisPiece> nextPieces;             // Queue of next pieces
std::vector<int> bag = {1, 2, 3, 4, 5, 6, 7};   // Pieces that can be spawned. Used for smart random.
std::vector<TetrisPieceStateBG> g_tetrisPieces; // 3D BG Pieces

int SHAPES[7][4][4][2] = { // TetrisPiece shapes [type, rotation, 4 blocks/piece, xy offset]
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

GLfloat unit_cube_vertices[] = { // 8 vertices for a unit cube (from -0.5 to 0.5 on all axes)
    // x      y      z
    -0.5f, -0.5f,  0.5f,  // 0: Front-Bottom-Left
     0.5f, -0.5f,  0.5f,  // 1: Front-Bottom-Right
     0.5f,  0.5f,  0.5f,  // 2: Front-Top-Right
    -0.5f,  0.5f,  0.5f,  // 3: Front-Top-Left
    -0.5f, -0.5f, -0.5f,  // 4: Back-Bottom-Left
     0.5f, -0.5f, -0.5f,  // 5: Back-Bottom-Right
     0.5f,  0.5f, -0.5f,  // 6: Back-Top-Right
    -0.5f,  0.5f, -0.5f   // 7: Back-Top-Left
};

GLubyte unit_cube_indices[] = { // Indices for 3D BG Piece Sub Cube Faces
    0, 1, 2, 3, // Front face
    5, 4, 7, 6, // Back face
    3, 2, 6, 7, // Top face
    4, 5, 1, 0, // Bottom face
    1, 5, 6, 2, // Right face
    4, 0, 3, 7  // Left face
};

enum TetrisPieceTypeBG { // FOR 3D BG ONLY
    O_PIECE = 1, // YELLOW
    I_PIECE = 2, // CYAN
    S_PIECE = 3, // GREEN
    Z_PIECE = 4, // RED
    T_PIECE = 5, // MAGENTA
    J_PIECE = 6, // BLUE
    L_PIECE = 7, // ORANGE
    NUM_PIECE_TYPES_BG = 7
};

// Forward declarations
void restartGame();
void resetGame();
void spawnPiece(int value = 0);
void gameTick(int value);
void inputTick(int value);

// Load PNG texture (From main_menu.cpp)
GLuint LoadTexture(const char* path) {
    GLuint texID = SOIL_load_OGL_texture(
        path, SOIL_LOAD_AUTO, SOIL_CREATE_NEW_ID,
        SOIL_FLAG_MIPMAPS | SOIL_FLAG_INVERT_Y
    );
    if (!texID) std::cout << "Failed to load texture: " << path << std::endl;
    return texID;
}

/*** @brief Applies piece colours
 * @param id piece id
 * @param r,g,b red/green/blue colour channels
 */
void idToColor(int id, float &r, float &g, float &b) {
    if (level > 14 && !gameOver) {id = rand() % 7 + 1;} // hehehehehehehehehe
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

// =========== HELPER FUNCTIONS =========== //

/*** @brief Helper function to get the current time */
float getTime() { return glutGet(GLUT_ELAPSED_TIME) / 1000.0f; }

/*** @brief flashes or fades the colour of a specified object 
 * @param type colour event (0: BG Flash | 1: Held Piece Box Border | 2: Game Grid Border)
 * @note type implementation MUST be an int due to how glutTimerFunc works
*/
void smoothColour(int type) {
    switch (type) {
        case 0: // BG flash
            if (bgr > targetBGR) bgr -= 0.01f; 
            if (bgb > targetBGB) bgb -= 0.01f;

            if (bgr < targetBGR) bgr = targetBGR;
            if (bgb < targetBGB) bgb = targetBGB;

            glClearColor(bgr, bgg, bgb, 1.0f);
            glutPostRedisplay();

            if (bgr > targetBGR || bgb > targetBGB) {
                glutTimerFunc(50, smoothColour, type);
            }
            break;
        case 1: // Held Piece Box Border
            if (swapsAvailable == 0) {
                if (heldBoxR < 1.0f) {
                    heldBoxR += 0.05f;
                    heldTextGB -= 0.05f;
                    glutPostRedisplay();
                    glutTimerFunc(24, smoothColour, type);
                }
            } else {
                if (heldBoxR > 0.0f) {
                    heldBoxR -= 0.01f;
                    heldTextGB += 0.01f;
                    glutPostRedisplay();
                    glutTimerFunc(24, smoothColour, type);
                }
            }
    }
}

void flashGridBorder(int value) {
    if (gameOver) { // Oscillates between red & black in game over screen
        static bool fadingUp = true;
        float pulseRate = 0.0075f;
        currentGlowG = 0.0f; 
        currentGlowB = 0.0f;
        
        if (fadingUp) {
            currentGlowR += pulseRate;
            if (currentGlowR >= 1.0f) { currentGlowR = 1.0f; fadingUp = false; }
        } else {
            currentGlowR -= pulseRate;
            if (currentGlowR <= 0.0f) { currentGlowR = 0.0f; fadingUp = true; }
        }
        glutPostRedisplay();
        glutTimerFunc(32, flashGridBorder, 0); 
        return;
    }

    float fadeRate = 0.1f;
    bool isAnimating = false;

    // Helper Lambda to move 'current' towards 'target'
    auto smoothStep = [&](float &current, float target) {
        float diff = target - current;
        if (std::abs(diff) < fadeRate) {
            current = target; // Snap to target if close enough
        } else {
            current += (diff > 0) ? fadeRate : -fadeRate; // Move up or down
            isAnimating = true;
        }
    };

    smoothStep(currentGlowR, baseGridGlowR);
    smoothStep(currentGlowG, baseGridGlowG);
    smoothStep(currentGlowB, baseGridGlowB);

    if (currentDimmerA < dimmerAlpha && (isAnimating || !isAnimating)) {
        currentDimmerA += 0.01;
    }
    
    if (isAnimating) {
        glutPostRedisplay();
        glutTimerFunc(16, flashGridBorder, 0);
    }
}

/*** @brief Helper func to draw text that's centered horizontally
 * @param text String to draw
 * @param y draw at this y coord
 * @param font glut font
 * @param r,g,b red/gree/blue colour channels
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
 * @param pieceType ID of piece to draw
 * @param boxLeft,boxBottom x/y coord of box edge
 * @param w,h box dimensions
 */
void drawPieceInBox(int pieceType, float boxLeft, float boxBottom, float w, float h) {
    if (pieceType == 0)
        return; // Don't draw if empty

    // Find min/max bounds of the piece shape
    int minX = 10, maxX = -1, minY = 10, maxY = -1;
    for (int i = 0; i < 4; i++) {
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
    if (pieceType == 1) scale *= 0.75f; // Scale down yellow piece a bit

    // Calculate point to center piece
    float offsetX = boxLeft + (w - scale * (maxX - minX + 1)) / 2.0f;
    float offsetY = boxBottom + (h - scale * (maxY - minY + 1)) / 2.0f;

    // Draw piece components
    float cr, cg, cb;
    idToColor(pieceType, cr, cg, cb);
    glColor3f(cr, cg, cb);

    for (int i = 0; i < 4; i++) {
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

/*** @brief Helper func to smoothly change 3D BG piece colours */
void calcBGPieceColour(float phase, GLfloat* r, GLfloat* g, GLfloat* b) {
    // Map phase (0 to 2*PI) to RGB colors using sine waves shifted by 120 degrees (2*PI/3)
    *r = 0.5f * (1.0f + std::sin(phase));
    *g = 0.5f * (1.0f + std::sin(phase + (2.0f * PI / 3.0f)));
    *b = 0.5f * (1.0f + std::sin(phase + (4.0f * PI / 3.0f)));
}

/*** @brief Math helper for easing animations (SmoothStep) */
float smoothStep(float t) {
    return t * t * (3.0f - 2.0f * t);
}

// =========== 3D BACKGROUND =========== //

/*** @brief Create VBO for a single cube in a 3D BG piece */
void initCubeVBO() {
    glGenBuffers(1, &cubeVBO);
    glGenBuffers(1, &cubeIBO);

    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(unit_cube_vertices), unit_cube_vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cubeIBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unit_cube_indices), unit_cube_indices, GL_STATIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

/*** @brief Initialize properties of 3D BG pieces */
void initBGPieces() {
    std::srand(static_cast<unsigned int>(std::time(0))); 
    g_tetrisPieces.clear();

    for (int i = 0; i < BG_PIECES; ++i) {
        TetrisPieceStateBG piece;

        piece.type = (std::rand() % 7) + 1;

        // Position: Distribute the pieces in a volume
        piece.x = 4.0f * (static_cast<float>(std::rand()) / RAND_MAX - 0.3f); // Between -5.0 and 5.0
        piece.y = 8.0f * (static_cast<float>(std::rand()) / RAND_MAX - 0.5f); // Between -5.0 and 5.0
        piece.z = 15.0f * (static_cast<float>(std::rand()) / RAND_MAX - 0.5f) + Z_RESET_POSITION; 

        // Animation properties
        piece.rotationAngleX = static_cast<float>(std::rand()) / RAND_MAX * 360.0f;
        piece.rotationAngleY = static_cast<float>(std::rand()) / RAND_MAX * 360.0f;
        piece.rotationAngleZ = static_cast<float>(std::rand()) / RAND_MAX * 360.0f;

        piece.rotationSpeedX = (0.05f + 0.15f * (static_cast<float>(std::rand()) / RAND_MAX)) * (std::rand() % 2 == 0 ? 1 : -1); 
        piece.rotationSpeedY = (0.05f + 0.15f * (static_cast<float>(std::rand()) / RAND_MAX)) * (std::rand() % 2 == 0 ? 1 : -1);
        piece.rotationSpeedZ = (0.05f + 0.15f * (static_cast<float>(std::rand()) / RAND_MAX)) * (std::rand() % 2 == 0 ? 1 : -1);

        piece.scalePhase = static_cast<float>(std::rand()) / RAND_MAX * (2.0f * PI);
        piece.scaleSpeed = 0.5f + 0.5f * (static_cast<float>(std::rand()) / RAND_MAX); 

        piece.colorPhase = static_cast<float>(std::rand()) / RAND_MAX * (2.0f * PI);
        piece.colorSpeed = 0.005f + 0.015f * (static_cast<float>(std::rand()) / RAND_MAX); 
        
        // Slow translational movement
        float r_val;
        do {
            r_val = static_cast<float>(std::rand()) / RAND_MAX - 0.5f;
        } while (std::abs(r_val) < 0.4f); // Exclude [-0.4f, 0.4f] (80% dead zone around 0)
        piece.xSpeed = 0.002f * r_val; 

        do {
            r_val = static_cast<float>(std::rand()) / RAND_MAX - 0.5f;
        } while (std::abs(r_val) < 0.4f); // Exclude [-0.4f, 0.4f] (80% dead zone around 0)
        piece.ySpeed = 0.002f * r_val;
        piece.zSpeed = 0.025f + 0.025f * (static_cast<float>(std::rand()) / RAND_MAX); // Slow float towards camera

        g_tetrisPieces.push_back(piece);
    }
}

/*** @brief Draws a 3D Background piece */
void drawBGPiece(const TetrisPieceStateBG& piece) {
    glPushMatrix();
    glTranslatef(piece.x, piece.y, piece.z);
    float scaleChange = 1.0f + 0.2f * std::sin(piece.scalePhase);
    glScalef(scaleChange, scaleChange, scaleChange);

    glRotatef(piece.rotationAngleX, 1.0f, 0.0f, 0.0f);
    glRotatef(piece.rotationAngleY, 0.0f, 1.0f, 0.0f);
    glRotatef(piece.rotationAngleZ, 0.0f, 0.0f, 1.0f);

    GLfloat r, g, b;
    calcBGPieceColour(piece.colorPhase, &r, &g, &b);

    float alpha = 1.0f;
    const float FADE_START_Z = 0.0f;
    const float FADE_END_Z = 8.0f;

    if (piece.z > FADE_START_Z) {
        float fade_factor = (piece.z - FADE_START_Z) / (FADE_END_Z - FADE_START_Z);
        fade_factor = std::min(1.0f, std::max(0.0f, fade_factor));
        alpha = 1.0f - fade_factor;
    }

    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glVertexPointer(3, GL_FLOAT, 0, 0);
    glEnableClientState(GL_VERTEX_ARRAY);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cubeIBO);

    glEnable(GL_POLYGON_OFFSET_FILL); // to handle z-fighting
    glPolygonOffset(1.0f, 1.0f);

    for (int i = 0; i < 4; ++i) {
        int cx = SHAPES[piece.type - 1][0][i][0];
        int cy = SHAPES[piece.type - 1][0][i][1];

        // Check for neighbors
        bool hasRight = false; bool hasLeft = false;
        bool hasTop = false;   bool hasBottom = false;

        for (int j = 0; j < 4; ++j) {
            if (i == j) continue;
            int nx = SHAPES[piece.type - 1][0][j][0];
            int ny = SHAPES[piece.type - 1][0][j][1];

            if (nx == cx + 1 && ny == cy) hasRight = true;
            if (nx == cx - 1 && ny == cy) hasLeft = true;
            if (nx == cx && ny == cy + 1) hasTop = true;
            if (nx == cx && ny == cy - 1) hasBottom = true;
        }

        glPushMatrix();
        float offsetX = cx - 1.5f;
        float offsetY = cy - 1.5f;

        glTranslatef(offsetX, offsetY, 0.0f);
        glScalef(SUB_CUBE_SIZE * 2, SUB_CUBE_SIZE * 2, SUB_CUBE_SIZE * 2);

        // Front, Back, Top, Bottom, Right, Left
        void* faceOffsets[6] = { (void*)(0 * 4), (void*)(1 * 4), (void*)(2 * 4), (void*)(3 * 4), (void*)(4 * 4), (void*)(5 * 4) };
        bool drawFace[6] = { true, true, !hasTop, !hasBottom, !hasRight, !hasLeft };

        // Draw Solid Faces (With Lighting)
        glEnable(GL_LIGHTING);
        GLfloat mat_emission[] = { r, g, b, alpha };
        glMaterialfv(GL_FRONT, GL_EMISSION, mat_emission);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        for (int f = 0; f < 6; f++) {
            if (drawFace[f]) {
                glDrawElements(GL_QUADS, 4, GL_UNSIGNED_BYTE, faceOffsets[f]);
            }
        }

        // Draw Wireframe Lines (No lighting)
        glDisable(GL_LIGHTING);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glColor4f(bgr, bgg, bgb, alpha);

        for (int f = 0; f < 6; f++) {
            if (drawFace[f]) {
                glDrawElements(GL_QUADS, 4, GL_UNSIGNED_BYTE, faceOffsets[f]);
            }
        }

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); 
        glEnable(GL_DEPTH_TEST);
        glPopMatrix();
    }

    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisableClientState(GL_VERTEX_ARRAY);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glPopMatrix();
}

/*** @brief Uses glPerspective to draw the 3D BG elements */
void draw3DBG() {
    if (gameOver) { return; }

    // Sort Pieces for Correct Transparency Blending ---
    std::sort(g_tetrisPieces.begin(), g_tetrisPieces.end(),
        [](const TetrisPieceStateBG& a, const TetrisPieceStateBG& b) {
            return a.z < b.z; 
        });

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();

    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);
    float aspect = (float)w / (float)h;
    gluPerspective(45.0f, aspect, 0.1f, 100.0f);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    gluLookAt(0.0f, 0.0f, 5.0f, // Cam setup
              0.0f, 0.0f, 0.0f,
              0.0f, 1.0f, 0.0f);

    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(2.0f);

    for (const auto& piece : g_tetrisPieces) { 
        drawBGPiece(piece);
    }

    // Restore state
    glDisable(GL_CULL_FACE);
    glDisable(GL_LINE_SMOOTH);
    glDisable(GL_BLEND);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW); 
}

/*** @brief Loop to animate the 3D BG */
void updateBGScene(int value) {
    if (gameOver) {return;}

    if (!paused) {
        glutTimerFunc(8, smoothColour, 1); // Starts for fancy held piece box fading
        for (auto& piece : g_tetrisPieces) {
            // Repulsion Cylinder, prevents pieces from drifting into the center of the screen
            float distSq = piece.x * piece.x + piece.y * piece.y;
            float repulsionRadius = 2.5f;

            if (distSq < repulsionRadius * repulsionRadius) {
                float dist = std::sqrt(distSq);
                
                // Avoid divide by zero if piece is exactly at (0,0)
                if (dist < 0.01f) { 
                    piece.xSpeed += 0.002f; // Arbitrary kick
                } else {
                    // Normalize vector away from center
                    float dirX = piece.x / dist;
                    float dirY = piece.y / dist;
                    float pushStrength = 0.0015f * (1.0f - (dist / repulsionRadius));
                    
                    piece.xSpeed += dirX * pushStrength;
                    piece.ySpeed += dirY * pushStrength;
                }
            }

            // Rotation updates
            piece.rotationAngleX += piece.rotationSpeedX;
            piece.rotationAngleY += piece.rotationSpeedY;
            piece.rotationAngleZ += piece.rotationSpeedZ;
            if (piece.rotationAngleX > 360.0f) piece.rotationAngleX -= 360.0f; else if (piece.rotationAngleX < 0.0f) piece.rotationAngleX += 360.0f;
            if (piece.rotationAngleY > 360.0f) piece.rotationAngleY -= 360.0f; else if (piece.rotationAngleY < 0.0f) piece.rotationAngleY += 360.0f;
            if (piece.rotationAngleZ > 360.0f) piece.rotationAngleZ -= 360.0f; else if (piece.rotationAngleZ < 0.0f) piece.rotationAngleZ += 360.0f;

            // Scale updates
            piece.scalePhase += piece.scaleSpeed * 0.01;
            if (piece.scalePhase > 2.0f * PI) piece.scalePhase -= 2.0f * PI;

            // Colour updates
            piece.colorPhase += piece.colorSpeed;
            if (piece.colorPhase > 2.0f * PI) piece.colorPhase -= 2.0f * PI;

            // Movement updates
            piece.x += piece.xSpeed;
            piece.y += piece.ySpeed;
            piece.z += piece.zSpeed; // Move towards the camera

            if (piece.z > 5.0f) { // Reset piece if it moves too far forward
                piece.type = (std::rand() % 7) + 1;
                piece.x = 4.0f * (static_cast<float>(std::rand()) / RAND_MAX - 0.5f);
                piece.y = 8.0f * (static_cast<float>(std::rand()) / RAND_MAX - 0.5f);
                piece.z = Z_RESET_POSITION; 
                piece.rotationAngleX = static_cast<float>(std::rand()) / RAND_MAX * 360.0f;
                piece.rotationAngleY = static_cast<float>(std::rand()) / RAND_MAX * 360.0f;
                piece.rotationAngleZ = static_cast<float>(std::rand()) / RAND_MAX * 360.0f;
                piece.scalePhase = static_cast<float>(std::rand()) / RAND_MAX * (2.0f * PI);
                piece.colorPhase = static_cast<float>(std::rand()) / RAND_MAX * (2.0f * PI);
                // Regenerate random movement speeds
                piece.xSpeed = 0.002f * (static_cast<float>(std::rand()) / RAND_MAX - 0.5f);
                piece.ySpeed = 0.002f * (static_cast<float>(std::rand()) / RAND_MAX - 0.5f);
                piece.zSpeed = 0.05f + 0.05f * (static_cast<float>(std::rand()) / RAND_MAX);
            }
        }

        // Piece Collision Checking
        float minDistance = 3.5f; // Min distance between centers

        for (int i = 0; i < g_tetrisPieces.size(); i++) {
            for (int j = i + 1; j < g_tetrisPieces.size(); j++) {
                
                float dx = g_tetrisPieces[i].x - g_tetrisPieces[j].x;
                float dy = g_tetrisPieces[i].y - g_tetrisPieces[j].y;
                float dz = g_tetrisPieces[i].z - g_tetrisPieces[j].z;

                // Calculate squared distance
                float distSq = dx*dx + dy*dy + dz*dz;

                if (distSq < (minDistance * minDistance)) { // Pieces are too close
                    // Nudge them apart
                    g_tetrisPieces[j].x += 0.01f; 
                    g_tetrisPieces[j].y += 0.01f;
                }
            }
        }
    }
    glutPostRedisplay();
    glutTimerFunc(BG_TICKSPEED, updateBGScene, 0);
}

// =========== MENU LOGIC & DRAWING =========== //

/*** @brief Draws the 3D box for the menu */
void drawMenuBox(float alpha) {
    float width = 3.0f;   // Width (X)
    float height = 1.5f;  // Shorter Height (Y)
    float depth = 0.5f;   // Thin Depth (Z)
    float yOffset = 0.5f; // Move the entire box up

    // Enable Blending for transparency
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, bgTexture);
    
    // Front Face (Textured) - Uses passed alpha
    glColor4f(1.0f, 1.0f, 1.0f, alpha); 

    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    // Apply yOffset to all Y coordinates, use width, height, and depth
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-width/2, -height/2 + yOffset, depth/2);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( width/2, -height/2 + yOffset, depth/2);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( width/2,  height/2 + yOffset, depth/2);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-width/2,  height/2 + yOffset, depth/2);
    glEnd();
    glDisable(GL_TEXTURE_2D);

    // Other faces - Match BG color and use passed alpha
    glColor4f(bgr, bgg, bgb, 0.0f); 

    glBegin(GL_QUADS);
    // Back Face
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(-width/2, -height/2 + yOffset, -depth/2);
    glVertex3f(-width/2,  height/2 + yOffset, -depth/2);
    glVertex3f( width/2,  height/2 + yOffset, -depth/2);
    glVertex3f( width/2, -height/2 + yOffset, -depth/2);
    
    // Top Face
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-width/2,  height/2 + yOffset, -depth/2);
    glVertex3f(-width/2,  height/2 + yOffset,  depth/2);
    glVertex3f( width/2,  height/2 + yOffset,  depth/2);
    glVertex3f( width/2,  height/2 + yOffset, -depth/2);
    
    // Bottom Face
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(-width/2, -height/2 + yOffset, -depth/2);
    glVertex3f( width/2, -height/2 + yOffset, -depth/2);
    glVertex3f( width/2, -height/2 + yOffset,  depth/2);
    glVertex3f(-width/2, -height/2 + yOffset,  depth/2);
    
    // Right face
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f( width/2, -height/2 + yOffset, -depth/2);
    glVertex3f( width/2,  height/2 + yOffset, -depth/2);
    glVertex3f( width/2,  height/2 + yOffset,  depth/2);
    glVertex3f( width/2, -height/2 + yOffset,  depth/2);
    
    // Left Face
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(-width/2, -height/2 + yOffset, -depth/2);
    glVertex3f(-width/2, -height/2 + yOffset,  depth/2);
    glVertex3f(-width/2,  height/2 + yOffset,  depth/2);
    glVertex3f(-width/2,  height/2 + yOffset, -depth/2);
    glEnd();

    glDisable(GL_BLEND);
}

/*** @brief Draws the Main Menu Buttons over the 3D scene (2D Overlay) */ 
void drawMenuUI() {
    float startY = -0.30f; // Adjusted for 2D coord system
    float spacing = 0.22f;
    float timeVal = getTime();
    float pulse = (sin(timeVal*5.0f)+1.0f)*0.5f;

    // Transition Math for UI (0.0 to 1.0 range)
    // As transitionProgress goes 0 -> 1, uiT goes 0 -> 1
    float uiT = std::min(1.0f, std::max(0.0f, transitionProgress)); 
    float easeUI = smoothStep(uiT);

    // Fade out and move down
    float alpha = 1.0f - easeUI; 
    float dropOffset = -0.5f * easeUI; // Drop down by 0.5 units

    if (alpha <= 0.01f) return; // Don't draw if invisible

    // Use 2D Projection
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(-1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glTranslatef(0.0f, dropOffset, 0.0f);

    // Enable Blending for the text/buttons fade
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for(int i=0; i<3; i++) {
        float btnY = startY - i*spacing;
        
        float width = 0.5f;
        float height = 0.15f;
        float scaleFactor = 1.0f;

        if (i == selectedIndex && alpha > 0.9f) { // Only pulse if fully visible
           scaleFactor = 1.0f + pulse * 0.05f;
        }

        glPushMatrix();
        glTranslatef(0, btnY, 0);
        glScalef(scaleFactor, scaleFactor, 1.0f);

        // Button Background
        glColor4f(0, 0, 0, 0.4f * alpha);
        glBegin(GL_QUADS);
        glVertex2f(-width/2, -height/2);
        glVertex2f(width/2, -height/2);
        glVertex2f(width/2, height/2);
        glVertex2f(-width/2, height/2);
        glEnd();

        // Glow Border
        float glowR = 0.6f;
        float glowG = 0.0f;
        float glowB = 1.0f;

        if(i == selectedIndex) {
            glowR = 1.0f * (1.0f - pulse * 0.3f);
            glowG = pulse * 0.4f;
            glowB = 1.0f;
        }

        glColor4f(glowR, glowG, glowB, alpha);
        glLineWidth(3.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(-width/2, -height/2);
        glVertex2f(width/2, -height/2);
        glVertex2f(width/2, height/2);
        glVertex2f(-width/2, height/2);
        glEnd();
        glLineWidth(1.0f);

        glPopMatrix();

        // Text
        float textWidth = strlen(buttons[i]) * 0.018f;
        float textX = -textWidth / 2.0f;
        
        float r = (i == selectedIndex) ? 1.0f : 0.3f;
        float g = (i == selectedIndex) ? 1.0f : 0.8f;
        float b = (i == selectedIndex) ? 0.0f : 1.0f;

        glColor4f(r, g, b, alpha);
        glRasterPos2f(textX, btnY - 0.01f);
        for (const char* c = buttons[i]; *c != '\0'; ++c) 
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

/*** @brief Transition logic to handle element transitions between main menu & main game */
void updateTransition(int value) {
    if (currentState == TRANSITION_STATE) {
        float transitionSpeed = 0.025f;
        float maxTransition = 3.0f;     // 0-1: MenuOut, 1-2: Gap, 2-3: GameIn

        if (isTransitioningToGame) {
            transitionProgress += transitionSpeed;
            if (transitionProgress >= maxTransition) {
                transitionProgress = maxTransition;
                currentState = GAME_STATE;
                restartGame(); 
            }
        } else {
            transitionProgress -= transitionSpeed;
            if (transitionProgress <= 0.0f) {
                transitionProgress = 0.0f;
                currentState = MENU_STATE;
                paused = false;

                bgr = 0.15f;
                bgg = 0.15f;
                bgb = 0.15f;
                targetBGR = 0.15f;
                targetBGB = 0.15f;
                glClearColor(bgr, bgg, bgb, 1.0f);

                // Restart 3D BG Loop
                if (gameOver) {
                    gameOver = false;
                    glutTimerFunc(BG_TICKSPEED, updateBGScene, 0);
                } else {
                    gameOver = false;
                }
            }
        }

        glutPostRedisplay();
        if (currentState == TRANSITION_STATE) {
            glutTimerFunc(16, updateTransition, 0);
        }
    }
}

void drawOptionsMenu() {
    fs::path filename = "BBSettings.txt";
    std::ofstream saveFile(filename);

    std::map<std::string, std::string> settingsMap;
    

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
void drawGrid() {
    // Grid Border
    glEnable(GL_LIGHTING);
    GLfloat borderGlow[] = { currentGlowR, currentGlowG, currentGlowB, 1.0f };
    glMaterialfv(GL_FRONT, GL_EMISSION, borderGlow);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f); 
    glVertex2f(GRID_LEFT-0.01f, GRID_BOTTOM-0.01f);
    glVertex2f(GRID_LEFT-0.01f, -GRID_BOTTOM+0.01f);
    glVertex2f(-GRID_LEFT+0.01f, -GRID_BOTTOM+0.01f);
    glVertex2f(-GRID_LEFT+0.01f, GRID_BOTTOM-0.01f);
    glEnd();
    glDisable(GL_LIGHTING);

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
void drawCells() {
    float cellW = GRID_WIDTH / COLS;
    float cellH = GRID_HEIGHT / ROWS;

    const int VISIBLE_ROWS = ROWS - 2;
    // allowance at top for spawning pieces
    for (int r = 0; r < VISIBLE_ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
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

        if (blockX < 0 || blockX >= COLS || blockY < 0 || blockY >= ROWS) // checks boundaries
            return false;

        if (board[blockY][blockX] != 0) // checks collision with existing blocks
            return false;
    }
    return true;
}

/*** @brief for wall kick for rotating at the edge of grid */
bool attemptRotation(TetrisPiece &piece, int targetRotation) {
    int origX = piece.x;
    int origRotation = piece.rotation;

    piece.rotation = targetRotation % 4;
    if (piece.rotation < 0) {piece.rotation += 4;}

    // kick offsets to try (0 = no shift, then right, left, farther right, farther left)
    const int kicks[] = {0, 1, -1, 2, -2};
    const int kickCount = sizeof(kicks) / sizeof(kicks[0]);

    for (int k = 0; k < kickCount; ++k) {
        piece.x = origX + kicks[k];
        if (isValidPosition(piece)) {return true;}
    }

    // none of the kicks worked — restore original and fail
    piece.x = origX;
    piece.rotation = origRotation;
    return false;
}

/*** @brief Handles Level ups & associated game aspects */
void updateLevel() {
    if (linesCleared >= baseLinesCleared + (level * clearedIncrement)) {
        linesCleared -= (baseLinesCleared + (level * clearedIncrement));
        for (int i = 0; i < 5; i++) { // Max time subtraction per level: 125ms
            if (fallSpeed > fallSpeedLimit)
                fallSpeed -= 25;
        }
        
        level++;
        targetBGR = 0.15f + (level * 0.02f); 
        targetBGB = 0.15f + (level * 0.02f);
        
        bgr = targetBGR + 0.1f;
        bgb = targetBGB + 0.1f;

        glClearColor(bgr, bgg, bgb, 1.0f);
        glutPostRedisplay();

        glutTimerFunc(30, smoothColour, 0);
        std::cout << "Level Up! Speed: " << fallSpeed << "\n";
    }
}

/*** @brief handles adding player score
 * @param eventType What action triggered the score update (1: Line clear | 2: Soft drop | 3: hard drop)
 * @param pieceHeight Used only for score calculation on hard drops
 */
void updateScore(int eventType, int pieceHeight = 0) {
    switch (eventType) {
    case 1: // Line clear
        score += (100 * (level + 1));
        updateLevel();
        break;
    case 2: // Soft drop
        score++;
        break;
    case 3: // Hard drop
        score += (pieceHeight - currentPiece.y) * 2;
        break;
    default: // Auto falling
        break;
    }
}

/*** @brief Checks for full lines & clears them */
void checkFullLines() {
    for (int r = 0; r < ROWS; r++) {
        bool fullLine = true;
        for (int c = 0; c < COLS; c++) {
            if (board[r][c] == 0) {
                fullLine = false;
                break;
            }
        }
        if (fullLine) {
            // Grid flash
            currentGlowR = 1.0f;
            currentGlowG = 1.0f;
            currentGlowB = 1.0f;
            currentDimmerA = 0.0f;
            glutTimerFunc(500, flashGridBorder, 0);

            for (int row = r; row < ROWS - 1; row++) {
                for (int col = 0; col < COLS; col++)
                    board[row][col] = board[row + 1][col];
            }
            for (int col = 0; col < COLS; col++) {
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
void lockPiece() {
    for (int i = 0; i < 4; i++) {
        int blockX = currentPiece.x + SHAPES[currentPiece.type - 1][currentPiece.rotation][i][0];
        int blockY = currentPiece.y + SHAPES[currentPiece.type - 1][currentPiece.rotation][i][1];

        if (blockY >= 0 && blockY < ROWS && blockX >= 0 && blockX < COLS)
            board[blockY][blockX] = currentPiece.type;
    }
    swapsAvailable = SWAPS_PER_TURN;
    checkFullLines();
}

/*** @brief Picks a piece ID uisng the 7-bag system */
int getNextPieceTypeFromBag() {
    int c = 0;
    for (int i = 0; i < 7; i++) { // check if bag is empty
        if (bag[i] == 0) {c++;}
    }

    if (c == 7) { // refill if bag is empty
        for (int i = 0; i < 7; i++){
            bag[i] = i + 1;
        }
    }

    int pieceId = 0;
    int index = 0;
    do {
        index = rand() % 7;
        pieceId = bag[index];
    } while (pieceId == 0);

    bag[index] = 0;
    return pieceId;
}

/*** @brief Creates a new piece based on given type 
 *   @param value = for use when calling this function with delay via glutTimerFunc
*/
void spawnPiece(int value) {
    if (!nextPieces.empty()) { // take the next piece from the front of the queue
        currentPiece = nextPieces.front();
        nextPieces.pop_front();
    } else {
        currentPiece.type = getNextPieceTypeFromBag(); // fallback safety if queue is somehow empty
    }
    idToColor(currentPiece.type, baseGridGlowR, baseGridGlowG, baseGridGlowB);
    flashGridBorder(0);
    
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

    if (!isValidPosition(currentPiece)) {
        gameOver = true;
        currentState = GAMEOVER_STATE;
        flashGridBorder(0);

        bgr = 1.0f;
        bgg = 0.0f;
        bgb = 0.0f;
        targetBGR = 0.0f;
        targetBGB = 0.0f;

        glClearColor(bgr, bgg, bgb, 1.0f);
        glutTimerFunc(300, smoothColour, 0);

        std::cout << "GAME OVER!\n";
    }
}

/*** @brief Draws a semi-transparent indicator of where the current piece will land */
void drawGhostPiece() {
    TetrisPiece g = currentPiece;
    while (true) { // renders piece at lowest valid y
        g.y -= 1;
        if (!isValidPosition(g)) {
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

/*** @brief Handles the delay betweem when a piece hits the ground & when it gets locked */
void hangTime(int value) {
    int hangChecks = 3;
    if (inHangTime && hangChecks > 0) {
        glutTimerFunc(300, hangTime, 0);
        hangChecks--;
    } else {
        lockPiece();
        glutTimerFunc(5, spawnPiece, 0);
    }
}

/*** @brief Resets the lock timer if the player hasn't exceeded the move limit */
void resetHangTime() {
    if (inHangTime) {
        if (hangTimeResets < MAX_HANG_TIME_RESETS) {
            lockStartTime = getTime();
            hangTimeResets++;
            std::cout << "Hangtime extended (" << hangTimeResets << "/" << MAX_HANG_TIME_RESETS << ")\n";
        } else {
            std::cout << "Hangtime ended\n";
        }
    }
}

/*** @brief Shifts current piece to the left */
void movePieceLeft() {
    currentPiece.x--;
    if (!isValidPosition(currentPiece)) {
        currentPiece.x++; // undo move
    } else {
        resetHangTime();
    }
    std::cout << "Move Piece Left\n";
}

/*** @brief Shifts current piece to the right */
void movePieceRight() {
    currentPiece.x++;
    if (!isValidPosition(currentPiece)) {
        currentPiece.x--; // undo move
    } else {
        resetHangTime();
    }
    std::cout << "Move Piece Right\n";
}

/*** @brief Handles downward piece movement, or "drops" */
bool movePieceDown() {
    currentPiece.y--;
    if (!isValidPosition(currentPiece)) {
        currentPiece.y++; // undo move
        if (!inHangTime) {
            inHangTime = true;
            lockStartTime = getTime();
        }
        return false; // Hit bottom
    }
    inHangTime = false;
    return true;
}

/*** @brief Teleports active piece to the earliest valid Y position */
void hardDrop() {
    int pieceHeight = currentPiece.y;
    while (movePieceDown())
        ;
    updateScore(3, pieceHeight);
    inHangTime = false;
    lockPiece();
    glutTimerFunc(5, spawnPiece, 0);
    std::cout << "Hard drop\n";
}

/*** @brief Rotates current piece clockwise */
void rotatePieceRight() {
    int target = (currentPiece.rotation + 1) % 4;
    if (attemptRotation(currentPiece, target)) {
        std::cout << "Rotate Piece Right (with kick if needed)\n";
        resetHangTime();
    } else {
        std::cout << "Rotate Piece Right failed\n";
    }
}

/*** @brief Rotates current piece anti-clockwise */
void rotatePieceLeft() {
    int target = (currentPiece.rotation - 1 + 4) % 4;
    if (attemptRotation(currentPiece, target)) {
        std::cout << "Rotate Piece Left (with kick if needed)\n";
        resetHangTime();
    } else {
        std::cout << "Rotate Piece Left failed\n";
    }
}

/*** @brief Rotates current piece 180 degrees */
void rotatePiece180() {
    int target = (currentPiece.rotation + 2) % 4;
    if (attemptRotation(currentPiece, target)) {
        std::cout << "Rotate Piece 180 (with kick if needed)\n";
    } else {
        std::cout << "Rotate Piece 180 failed\n";
    }
}

/*** @brief Swaps the current piece with the held piece, or holds a piece if none is held yet */
void holdPiece() {
    if (swapsAvailable <= 0) return; // has already swapped this turn
    
    int temp;
    if (heldPiece.type == 0) { // No held piece yet
        heldPiece.type = currentPiece.type;
        glutTimerFunc(5, spawnPiece, 0);
    } else {
        temp = heldPiece.type;
        heldPiece.type = currentPiece.type;
        currentPiece.type = temp;
        currentPiece.x = COLS / 2 - 1;
        currentPiece.y = ROWS - SPAWN_HEIGHT;
        currentPiece.rotation = 0;
    }

    idToColor(currentPiece.type, baseGridGlowR, baseGridGlowG, baseGridGlowB);
    flashGridBorder(0);

    swapsAvailable--;
    std::cout << "\n\nHeld Piece: " << heldPiece.type << "\n"; // Debug message - tino
}

// =========== GAME UI =========== //

/*** @brief Draws critical game information */
void drawHUD() {
    // Text strings
    std::string scoreText = "Score: " + std::to_string(score);
    std::string levelText = "Level: " + std::to_string(level);
    std::string linesText = "Lines Cleared: " + std::to_string(totalLinesCleared);
    std::string nextPieceLabel = "NEXT";
    std::string heldPieceLabel = "HOLD   [C]";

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

    glRasterPos2f(0.45f, 0.535f);
    for (char c : nextPieceLabel)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, c);

    glColor3f(1, heldTextGB, heldTextGB);
    glRasterPos2f(-0.65f, 0.535f);
    for (char c : heldPieceLabel)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, c);

    // Next piece box background (dark gray)
    float gap = 0.227f; // gap between pieces
    glBegin(GL_QUADS);
    for (int i = 0; i < 3; i++) {
        glColor3f(0.0f, 0.0f, 0.0f);
        glVertex2f(0.665f, 0.515f - (i * (gap-0.0005f)));
        glVertex2f(0.435f, 0.515f - (i * (gap-0.0005f)));
        glVertex2f(0.435f, 0.285f - (i * (gap-0.0005f)));
        glVertex2f(0.665f, 0.285f - (i * (gap-0.0005f)));

        glColor3f(0.2f, 0.2f, 0.2f);
        glVertex2f(0.66f, 0.51f - (i * gap));
        glVertex2f(0.44f, 0.51f - (i * gap));
        glVertex2f(0.44f, 0.29f - (i * gap));
        glVertex2f(0.66f, 0.29f - (i * gap));
    }

    // Held Piece box
    glColor3f(heldBoxR, 0.0f, 0.0f);
    glVertex2f(-0.665f, 0.515f);
    glVertex2f(-0.435f, 0.515f);
    glVertex2f(-0.435f, 0.285f);
    glVertex2f(-0.665f, 0.285f);

    glColor3f(0.2f, 0.2f, 0.2f);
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
void drawPauseMenu() {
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

    // Border
    glBegin(GL_QUADS);
    glColor3f(1.0f, 1.0f, 1.0f);
    glVertex2f(-0.405f, -0.355f);
    glVertex2f(0.405f, -0.355f);
    glVertex2f(0.405f, 0.355f);
    glVertex2f(-0.405f, 0.355f);

    // Pause menu box
    glColor3f(0.3f, 0.3f, 0.3f);
    glVertex2f(-0.4f, -0.35f);
    glVertex2f(0.4f, -0.35f);
    glVertex2f(0.4f, 0.35f);
    glVertex2f(-0.4f, 0.35f);
    glEnd();

    // Text
    drawCenteredText("PAUSED", 0.2f, GLUT_BITMAP_HELVETICA_18, 0.1, 1, 0.1);
    drawCenteredText("[ESC] Resume", 0.10f, GLUT_BITMAP_HELVETICA_12, 1, 1, 1);
    drawCenteredText("[R] Restart", 0.0f, GLUT_BITMAP_HELVETICA_12, 1, 1, 1);
    drawCenteredText("[E] Exit to Main Menu", -0.1f, GLUT_BITMAP_HELVETICA_12, 1, 1, 1);
    drawCenteredText("[Q] Quit Game", -0.2f, GLUT_BITMAP_HELVETICA_12, 1, 1, 1);
}

/*** @brief Main Display callback */
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    draw3DBG(); 

    float menuPhase = std::min(1.0f, std::max(0.0f, transitionProgress));
    float menuT = smoothStep(menuPhase);
    float menuAlpha = 1.0f - menuT; // 1.0 at start, 0.0 at end (used for fading)

    if (menuAlpha > 0.01f) {
        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();
        gluOrtho2D(-1, 1, -1, 1);
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();
        glDisable(GL_DEPTH_TEST);

        // BG Dimmer (Fixed 0.4 opacity * fade alpha)
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.0, 0.0, 0.0, 0.4f * menuAlpha); 
        glBegin(GL_QUADS);
        glVertex2f(-2, -2);
        glVertex2f(2, -2);
        glVertex2f(2, 2);
        glVertex2f(-2, 2);
        glEnd();
        glDisable(GL_BLEND);

        glEnable(GL_DEPTH_TEST);
        glMatrixMode(GL_MODELVIEW);
        glPopMatrix();
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();
    }

    glClear(GL_DEPTH_BUFFER_BIT);

    // Draw the Title Cube
    if (transitionProgress < 3.0f && menuAlpha > 0.01f) { 
        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();
        int w = glutGet(GLUT_WINDOW_WIDTH);
        int h = glutGet(GLUT_WINDOW_HEIGHT);
        float aspect = (float)w / (float)h;
        gluPerspective(45.0f, aspect, 0.1f, 100.0f);
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();
        gluLookAt(0.0f, 0.0f, 5.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
        
        // Rotate box based on menu phase (0 to 90 degrees)
        glRotatef(menuT * 90.0f, 1.0f, 0.0f, 0.0f); 
        
        glEnable(GL_DEPTH_TEST);
        drawMenuBox(menuAlpha);

        glMatrixMode(GL_MODELVIEW);
        glPopMatrix();
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();

        drawMenuUI();
    }
    if (transitionProgress > 2.0f) {
        // Normalize 2.0-3.0 range to 0.0-1.0
        float gamePhase = std::min(1.0f, std::max(0.0f, transitionProgress - 2.0f));
        float gameT = smoothStep(gamePhase);

        glMatrixMode(GL_PROJECTION); 
        glPushMatrix();
        glLoadIdentity();
        
        // 2D Projection
        int w = glutGet(GLUT_WINDOW_WIDTH);
        int h = glutGet(GLUT_WINDOW_HEIGHT);
        float aspect = (float)w / (float)h;
        if (w >= h) {
            glOrtho(-1.0 * aspect, 1.0 * aspect, -1.0, 1.0, -1.0, 1.0);
        } else {
            glOrtho(-1.0, 1.0, -1.0 / aspect, 1.0 / aspect, -1.0, 1.0);
        }
        
        // Scale Game In/Out based on gameT
        glScalef(gameT, gameT, 1.0f);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        
        glDisable(GL_DEPTH_TEST); 

        // Draw Game Elements
        if (gameOver) {
            drawGrid();
            drawCells();

            // Overlay
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glColor4f(0.0, 0.0, 0.0, 0.6);
            glBegin(GL_QUADS);
            glVertex2f(-2, -2);
            glVertex2f(2, -2);
            glVertex2f(2, 2);
            glVertex2f(-2, 2);
            glEnd();
            glDisable(GL_BLEND);

            drawCenteredText("GAME OVER!", 0.2f, GLUT_BITMAP_HELVETICA_18, 1, 0, 0); 
            std::string scoreText = "Final Score: " + std::to_string(score);
            std::string levelText = "Final Level: " + std::to_string(level);
            std::string linesText = "Lines Cleared: " + std::to_string(totalLinesCleared);

            drawCenteredText(scoreText, 0.1f, GLUT_BITMAP_HELVETICA_18, 1, 1, 1);
            drawCenteredText(levelText, 0.0f, GLUT_BITMAP_HELVETICA_18, 1, 1, 1);
            drawCenteredText(linesText, -0.1f, GLUT_BITMAP_HELVETICA_18, 1, 1, 1);
            drawCenteredText("Press R to Restart", -0.35f, GLUT_BITMAP_HELVETICA_12, 1, 1, 1);
            drawCenteredText("Press E to Exit to Menu", -0.45f, GLUT_BITMAP_HELVETICA_12, 1, 1, 1);
        } else if (paused) {
            drawGrid();
            drawCells();
            drawCurrentPiece();
            drawGhostPiece();
            drawHUD();
            drawPauseMenu();
        } else {
            // BG dimmer
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glColor4f(0.0f, 0.0f, 0.0f, currentDimmerA);
            glBegin(GL_QUADS);
            glVertex2f(-2.0f, -2.0f);
            glVertex2f(2.0f, -2.0f);
            glVertex2f(2.0f, 2.0f);
            glVertex2f(-2.0f, 2.0f);
            glEnd();
            glDisable(GL_BLEND);

            drawGrid();
            drawCells();
            drawCurrentPiece();
            drawGhostPiece();
            drawHUD();
        }

        // FADE EFFECT OVERLAY (Fade from Black)
        if (gameT < 1.0f) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glColor4f(0.0f, 0.0f, 0.0f, 1.0f - gameT); 
            glBegin(GL_QUADS);
            glVertex2f(-5.0f, -5.0f);
            glVertex2f(5.0f, -5.0f);
            glVertex2f(5.0f, 5.0f);
            glVertex2f(-5.0f, 5.0f);
            glEnd();
            glDisable(GL_BLEND);
        }

        glEnable(GL_DEPTH_TEST); 
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();
        glMatrixMode(GL_MODELVIEW); 
    }

    glutSwapBuffers(); 
}

// =========== INPUT DETECTION =========== //

void startTransition(bool toGame) {
    currentState = TRANSITION_STATE;
    isTransitioningToGame = toGame;
    glutTimerFunc(16, updateTransition, 0);
    resetGame();

    if (!toGame) {
        glutTimerFunc(BG_TICKSPEED, updateBGScene, 0);
    }
}

/*** @brief Handles keyboard inputs for normal keys. Inputs are based off of Tetr.io default settings. */
void normalKeys(unsigned char key, int x, int y) {
    // MENU CONTROLS
    if (currentState == MENU_STATE) {
        if (key == 13) { // ENTER
            if (selectedIndex == 0) startTransition(true);   // Start Game
            else if (selectedIndex == 2) exit(0);            // Exit
            else std::cout << "Options clicked" << std::endl;
        }
        return;
    }

    // GAME CONTROLS
    if (currentState == GAME_STATE || currentState == GAMEOVER_STATE) {
        if (paused && key != 27 && key != 'r' && key != 'R' && key != 'q' && key != 'Q' && key != 'e' && key != 'E')
            return; // Block all inputs except pause controls when paused
        if (gameOver && key != 'r' && key != 'R' && key != 'q' && key != 'Q' && key != 'e' && key != 'E')
            return; // Only allow restart key during game over
        switch (key) {
        case 'z': // ROTATE PIECE LEFT
        case 'Z':
            rotatePieceLeft();
            break;
        case 'x': // ROTATE PIECE RIGHT
        case 'X':
            rotatePieceRight();
            break;
        case 'a': // ROTATE PIECE 180
        case 'A':
            rotatePiece180();
            break;
        case 'c': // SWAP STORED PIECE
        case 'C':
            holdPiece();
            break;
        case ' ': // HARD DROP
            hardDrop();
            break;
        case 27: // ESC - PAUSE/UNPAUSE GAME
            if (!gameOver) {
                paused = !paused;
                std::cout << (paused ? "Game Paused\n" : "Game Resumed\n");
            }
            break;
        case 'r': // RESTART GAME
        case 'R':
            if (paused || gameOver) {
                bool gameEnded = gameOver;
                restartGame();
                if (gameEnded) {
                    glutTimerFunc(fallSpeed, gameTick, 0);
                    glutTimerFunc(BG_TICKSPEED, updateBGScene, 0);
                }
                glutPostRedisplay();
            }
            break;
        case 'q': // QUIT GAME
        case 'Q':
            if (paused || gameOver) {
                std::cout << "Quitting game...\n";
                exit(0);
            }
            break;
        case 'e': // EXIT TO MENU
        case 'E':
            if (paused || gameOver) {
                std::cout << "Returning to Menu...\n";
                startTransition(false); // Reverse transition
            }
            break;
        }
        glutPostRedisplay();
    }
}

/*** @brief Handles arrow key inputs */
void specialKeys(int key, int x, int y) {
    // MENU CONTROLS
    if (currentState == MENU_STATE) {
        if (key == GLUT_KEY_UP) {
            selectedIndex = (selectedIndex + 2) % 3;
            glutPostRedisplay();
        }
        if (key == GLUT_KEY_DOWN) {
            selectedIndex = (selectedIndex + 1) % 3;
            glutPostRedisplay();
        }
        return;
    }

    // GAME CONTROLS
    if (currentState != GAME_STATE) return;
    if (gameOver || paused) return;

    float currentTime = getTime();
    switch (key) {
    case GLUT_KEY_DOWN: // Soft Drop
        if (!movePieceDown()) {
            lockPiece();
            glutTimerFunc(5, spawnPiece, 0);
        } else {
            if (!keyDownHeld) {
                updateScore(2);
                movePieceDown;
                keyDownHeld = true;
                nextMoveTime = currentTime + DAS_DELAY;
            }
        }
        break;
    case GLUT_KEY_LEFT:
        if (!keyLeftHeld) { // MOVE PIECE LEFT (instant move on first press)
            movePieceLeft();
            keyLeftHeld = true;
            nextMoveTime = currentTime + DAS_DELAY; // Set delay for DAS (Delayed Auto Shift) (look it up)
        }
        break;
    case GLUT_KEY_RIGHT:
        if (!keyRightHeld) { // MOVE PIECE LEFT (instant move on first press)
            movePieceRight();
            keyRightHeld = true;
            nextMoveTime = currentTime + DAS_DELAY; // Set delay for DAS
        }
        break;
    }
    glutPostRedisplay();
}

/*** @brief Handles arrow key releases */
void specialKeysUp(int key, int x, int y) {
    switch (key) {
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

float ScreenToNormalizedX(int x) { return (2.0f * x / WINDOW_X) - 1.0f; } // Helper for Mouse 
float ScreenToNormalizedY(int y) { return 1.0f - (2.0f * y / WINDOW_Y); } // Helper for Mouse 
bool IsInButton(float px, float py, float btnCenterY) {
    float halfWidth = 0.25f; // 0.5 / 2
    float halfHeight = 0.075f; // 0.15 / 2
    return px >= -halfWidth && px <= halfWidth && py >= btnCenterY - halfHeight && py <= btnCenterY + halfHeight;
}

/*** @brief Handles mouse click inputs for main menu screen */
void mouseClick(int button, int state, int x, int y) {
    if (currentState == MENU_STATE) {
        if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
        float nx = ScreenToNormalizedX(x);
        float ny = ScreenToNormalizedY(y);
        float startY = -0.30f;
        float spacing = 0.22f;
        
        for (int i = 0; i < 3; i++) {
            float btnY = startY - i * spacing;
            if (IsInButton(nx, ny, btnY)) {
                if (i == 0) startTransition(true);
                else if (i == 1) std::cout << "Options clicked" << std::endl;
                else exit(0);
            }
        }
    }
}

// =========== GAME LOOP CONTROL =========== //

/*** @brief Handles window resizing */
void reshape(int w, int h) {
    if (h == 0)h = 1; // Prevent divide by zero
    glViewport(0, 0, w, h);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

/*** @brief Main Initialization Func */
void init() {
    // Init BG & Title
    glEnable(GL_DEPTH_TEST); 
    glEnable(GL_COLOR_MATERIAL);
    glShadeModel(GL_SMOOTH); 
    initCubeVBO();
    initBGPieces();
    bgTexture = LoadTexture("new_bg.png");

    // Init Game
    glClearColor(0.15f, 0.15f, 0.15f, 1.0f); // dark background
    srand(time(NULL));
    initGridVBO();

    for (int i = 0; i < 3; i++) { // fill the queue with 3 initial pieces
        TetrisPiece p;
        p.type = getNextPieceTypeFromBag();
        p.rotation = 0;
        p.x = 0;
        p.y = 0;
        nextPieces.push_back(p);
    }
}

/*** @brief Main game tick callback
 * @param value glut timer function standard, do not remove
 */
void gameTick(int value) {
    if (currentState == GAME_STATE && !gameOver) {
        if (!paused) {
            movePieceDown();
            glutPostRedisplay();
        } glutTimerFunc(fallSpeed, gameTick, 0);
    } else if (currentState != GAMEOVER_STATE) {
         glutTimerFunc(fallSpeed, gameTick, 0);
    }
}

/*** @brief Allows for smooth piece movements
 * @param value glut timer function standard, do not remove
*/
void inputTick(int value) {
    float currentTime = getTime();

    if (currentState == GAME_STATE && !gameOver) {
        if (!paused) {
            if (inHangTime) {
                if (currentTime - lockStartTime > LOCK_DELAY) {
                    lockPiece();
                    glutTimerFunc(5, spawnPiece, 0);
                    inHangTime = false;
                }
            }

            if (keyDownHeld && currentTime >= nextMoveTime) { // Handle Down Hold
                movePieceDown();
                updateScore(2);
                nextMoveTime = currentTime + ARR_SPEED; // Once sliding, move at ARR speed (fast repeat)
                glutPostRedisplay();
            }
            if (keyLeftHeld && currentTime >= nextMoveTime) { // Handle Left Hold
                movePieceLeft();
                nextMoveTime = currentTime + ARR_SPEED;
                glutPostRedisplay();
            }
            if (keyRightHeld && currentTime >= nextMoveTime) { // Handle Right Hold
                movePieceRight();
                nextMoveTime = currentTime + ARR_SPEED;
                glutPostRedisplay();
            }
        } 
    }
    glutTimerFunc(16, inputTick, 0);
}

/*** @brief Clears the game grid, HUD, & stats */
void resetGame() {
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

    heldPiece.type = 0;
    nextPieces.clear();

    // Clear board
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            board[r][c] = 0;
}

/*** @brief Resets the game to initial state */
void restartGame() {
    gameOver = false;
    resetGame();
    currentState = GAME_STATE;

    // Reset BG & Game Grid Border
    bgr = 0.15f;
    bgg = 0.15f;
    bgb = 0.15f;
    targetBGR = 0.15f;
    targetBGB = 0.15f;

    currentGlowR = 0.0f;
    currentGlowG = 0.5f;
    currentGlowB = 0.5f;

    // Clear and refill next pieces queue
    for (int i = 0; i < 3; i++)
    {
        TetrisPiece p;
        p.type = getNextPieceTypeFromBag();
        p.rotation = 0;
        p.x = 0;
        p.y = 0;
        nextPieces.push_back(p);
    }

    glutTimerFunc(5, spawnPiece, 0);
    glClearColor(bgr, bgg, bgb, 1.0f);
    glutTimerFunc(BG_TICKSPEED, updateBGScene, 0); 
    std::cout << "Game Started!\n";
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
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
    glutMouseFunc(mouseClick);
    glutReshapeFunc(reshape);
    glutTimerFunc(fallSpeed, gameTick, 0);             // Gravity Loop
    glutTimerFunc(16, inputTick, 0);                   // Input Loop
    glutTimerFunc(BG_TICKSPEED, updateBGScene, 0);     // 3D BG Update Loop
    glutMainLoop();

    return 0;
}