#include <GL/glut.h>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <string>
#include <thread>
#include <chrono>

// --- Global variables ---
GLfloat g_vertex_data[36];
GLubyte g_color_data[54];

const int WINDOW_X = 800;
const int WINDOW_Y = 800;
const int ROWS = 20;
const int COLS = 10;
bool gameOver = false;

int board[ROWS][COLS];
const float CELL_SIZE = 0.08f;
const float GRID_WIDTH = COLS * CELL_SIZE;
const float GRID_HEIGHT = ROWS * CELL_SIZE;
const float GRID_LEFT = -GRID_WIDTH / 2.0f;
const float GRID_BOTTOM = -GRID_HEIGHT / 2.0f;
const float CELL_PADDING = 0.001f;

int score = 0;

// Tetris piece structure
struct TetrisPiece {
    int type;
    int rotation;
    int x, y;
};

TetrisPiece currentPiece;
TetrisPiece nextPiece;

// Shapes [type][rotation][4 blocks][x,y]
int SHAPES[7][4][4][2] = {
    {{{0,0},{1,0},{0,1},{1,1}},{{0,0},{1,0},{0,1},{1,1}},{{0,0},{1,0},{0,1},{1,1}},{{0,0},{1,0},{0,1},{1,1}}},
    {{{0,0},{1,0},{2,0},{3,0}},{{2,0},{2,1},{2,2},{2,3}},{{0,2},{1,2},{2,2},{3,2}},{{1,0},{1,1},{1,2},{1,3}}},
    {{{1,0},{2,0},{0,1},{1,1}},{{1,0},{1,1},{2,1},{2,2}},{{1,1},{2,1},{0,2},{1,2}},{{0,0},{0,1},{1,1},{1,2}}},
    {{{0,0},{1,0},{1,1},{2,1}},{{2,0},{1,1},{2,1},{1,2}},{{0,1},{1,1},{1,2},{2,2}},{{1,0},{0,1},{1,1},{0,2}}},
    {{{1,0},{0,1},{1,1},{2,1}},{{1,0},{1,1},{2,1},{1,2}},{{0,1},{1,1},{2,1},{1,2}},{{1,0},{0,1},{1,1},{1,2}}},
    {{{0,0},{0,1},{1,1},{2,1}},{{1,0},{2,0},{1,1},{1,2}},{{0,1},{1,1},{2,1},{2,2}},{{1,0},{1,1},{0,2},{1,2}}},
    {{{2,0},{0,1},{1,1},{2,1}},{{1,0},{1,1},{1,2},{2,2}},{{0,1},{1,1},{2,1},{0,2}},{{0,0},{1,0},{1,1},{1,2}}}
};

// Convert type to color
void idToColor(int id, float &r, float &g, float &b) {
    switch (id) {
        case 1: r=1; g=1; b=0; break; // yellow
        case 2: r=0; g=1; b=1; break; // cyan
        case 3: r=0; g=1; b=0; break; // green
        case 4: r=1; g=0; b=0; break; // red
        case 5: r=1; g=0; b=1; break; // magenta
        case 6: r=0; b=1; g=0; break; // blue (fixed)
        case 7: r=1; g=0.5f; b=0; break; // orange
        case 8: r=1; g=0; b=0; break; // game over glow
        default: r=g=b=0.6f; break; // empty gray
    }
}

// Draw grid
void drawGrid() {
    glColor3f(0,0,0);
    glBegin(GL_LINES);
    for(int c=0;c<=COLS;c++){
        float x = GRID_LEFT + c*CELL_SIZE;
        glVertex2f(x, GRID_BOTTOM);
        glVertex2f(x, GRID_BOTTOM+GRID_HEIGHT);
    }
    for(int r=0;r<=ROWS;r++){
        float y = GRID_BOTTOM + r*CELL_SIZE;
        glVertex2f(GRID_LEFT, y);
        glVertex2f(GRID_LEFT+GRID_WIDTH, y);
    }
    glEnd();
}

// Draw all cells
void drawCells() {
    float cellW = GRID_WIDTH/COLS;
    float cellH = GRID_HEIGHT/ROWS;

    for(int r=0;r<ROWS;r++){
        for(int c=0;c<COLS;c++){
            int id = board[r][c];
            if(id==0) continue;

            float cr,cg,cb;
            idToColor(id, cr,cg,cb);
            glColor3f(cr,cg,cb);

            float x = GRID_LEFT + c*cellW;
            float y = GRID_BOTTOM + r*cellH;

            glBegin(GL_QUADS);
            glVertex2f(x+CELL_PADDING, y+CELL_PADDING);
            glVertex2f(x+cellW-CELL_PADDING, y+CELL_PADDING);
            glVertex2f(x+cellW-CELL_PADDING, y+cellH-CELL_PADDING);
            glVertex2f(x+CELL_PADDING, y+cellH-CELL_PADDING);
            glEnd();
        }
    }
}

// Draw current falling piece
void drawCurrentPiece() {
    float cellW = GRID_WIDTH/COLS;
    float cellH = GRID_HEIGHT/ROWS;

    float cr,cg,cb;
    idToColor(currentPiece.type, cr,cg,cb);
    glColor3f(cr,cg,cb);

    for(int i=0;i<4;i++){
        int blockX = currentPiece.x + SHAPES[currentPiece.type-1][currentPiece.rotation][i][0];
        int blockY = currentPiece.y + SHAPES[currentPiece.type-1][currentPiece.rotation][i][1];

        float x = GRID_LEFT + blockX*cellW;
        float y = GRID_BOTTOM + blockY*cellH;

        glBegin(GL_QUADS);
        glVertex2f(x+CELL_PADDING, y+CELL_PADDING);
        glVertex2f(x+cellW-CELL_PADDING, y+CELL_PADDING);
        glVertex2f(x+cellW-CELL_PADDING, y+cellH-CELL_PADDING);
        glVertex2f(x+CELL_PADDING, y+cellH-CELL_PADDING);
        glEnd();
    }
}

// Check valid position
bool isValidPosition(const TetrisPiece &piece){
    for(int i=0;i<4;i++){
        int blockX = piece.x + SHAPES[piece.type-1][piece.rotation][i][0];
        int blockY = piece.y + SHAPES[piece.type-1][piece.rotation][i][1];
        if(blockX<0 || blockX>=COLS || blockY<0 || blockY>=ROWS) return false;
        if(board[blockY][blockX]!=0) return false;
    }
    return true;
}

// Flash line effect
void flashLine(int r) {
    for(int i=0;i<3;i++){
        for(int c=0;c<COLS;c++) board[r][c]=8; // flash red
        glutPostRedisplay(); std::this_thread::sleep_for(std::chrono::milliseconds(100));
        for(int c=0;c<COLS;c++) board[r][c]=0;
        glutPostRedisplay(); std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

// Check and clear full lines
void checkFullLines() {
    for(int r=0;r<ROWS;r++){
        bool fullLine = true;
        for(int c=0;c<COLS;c++){
            if(board[r][c]==0){ fullLine=false; break; }
        }
        if(fullLine){
            flashLine(r);
            for(int row=r;row<ROWS-1;row++){
                for(int col=0;col<COLS;col++)
                    board[row][col] = board[row+1][col];
            }
            for(int col=0;col<COLS;col++) board[ROWS-1][col]=0;
            score += 100;
            r--;
        }
    }
}

// Lock piece
void lockPiece() {
    for(int i=0;i<4;i++){
        int blockX = currentPiece.x + SHAPES[currentPiece.type-1][currentPiece.rotation][i][0];
        int blockY = currentPiece.y + SHAPES[currentPiece.type-1][currentPiece.rotation][i][1];
        if(blockY>=0 && blockY<ROWS && blockX>=0 && blockX<COLS)
            board[blockY][blockX] = currentPiece.type;
    }
    checkFullLines();
}

// Spawn new piece
void spawnPiece(int type){
    currentPiece = nextPiece;
    nextPiece.type = rand()%7 + 1;
    nextPiece.rotation = 0;
    nextPiece.x = 0; // reset for preview calculation
    nextPiece.y = 0;

    currentPiece.x = COLS/2 - 1;
    currentPiece.y = ROWS - 2;
    currentPiece.rotation = 0;

    if(!isValidPosition(currentPiece)){
        gameOver=true;
        std::cout<<"GAME OVER!\n";
    }
}

// Movement and rotation
void movePieceLeft(){ currentPiece.x--; if(!isValidPosition(currentPiece)) currentPiece.x++; }
void movePieceRight(){ currentPiece.x++; if(!isValidPosition(currentPiece)) currentPiece.x--; }
bool movePieceDown(){ currentPiece.y--; if(!isValidPosition(currentPiece)) { currentPiece.y++; return false;} return true;}
void hardDrop(){ while(movePieceDown()); lockPiece(); spawnPiece(0); }
void rotatePieceRight(){ int old=currentPiece.rotation; currentPiece.rotation=(currentPiece.rotation+1)%4; if(!isValidPosition(currentPiece)) currentPiece.rotation=old; }
void rotatePieceLeft(){ int old=currentPiece.rotation; currentPiece.rotation=(currentPiece.rotation-1+4)%4; if(!isValidPosition(currentPiece)) currentPiece.rotation=old; }
void rotatePiece180(){ int old=currentPiece.rotation; currentPiece.rotation=(currentPiece.rotation+2)%4; if(!isValidPosition(currentPiece)) currentPiece.rotation=old; }

// Draw score and next piece in top-left corner
void drawScore(){
    // Score text
    std::string scoreText="Score: "+std::to_string(score);
    glColor3f(1,1,1);
    glRasterPos2f(-0.95f,0.85f);
    for(char c: scoreText) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);

    // Next piece box background (dark gray)
    glColor3f(0.2f,0.2f,0.2f);
    glBegin(GL_QUADS);
    glVertex2f(-0.95f,0.7f);
    glVertex2f(-0.75f,0.7f);
    glVertex2f(-0.75f,0.5f);
    glVertex2f(-0.95f,0.5f);
    glEnd();

    // Draw next piece centered in the box
    float boxLeft = -0.95f, boxBottom = 0.5f;
    float boxWidth = 0.2f, boxHeight = 0.2f;

    // find min/max x,y of piece
    int minX=10,maxX=-1,minY=10,maxY=-1;
    for(int i=0;i<4;i++){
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

    for(int i=0;i<4;i++){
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

// Display function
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
        drawCurrentPiece();
        drawGrid();
        drawScore();
    }

    glFlush();
}

// Timer for automatic falling
void timer(int value){
    if(!gameOver){
        if(!movePieceDown()){
            lockPiece();
            spawnPiece(0);
        }
        glutPostRedisplay();
        glutTimerFunc(800, timer, 0);
    }
}

// Keyboard
void normalKeys(unsigned char key,int x,int y){
    if(!gameOver){
        switch(key){
            case 'z': rotatePieceLeft(); break;
            case 'x': rotatePieceRight(); break;
            case 'a': rotatePiece180(); break;
            case ' ': hardDrop(); break;
        }
    }
    glutPostRedisplay();
}

void specialKeys(int key,int x,int y){
    if(!gameOver){
        switch(key){
            case GLUT_KEY_DOWN: if(!movePieceDown()){ lockPiece(); spawnPiece(0);} break;
            case GLUT_KEY_LEFT: movePieceLeft(); break;
            case GLUT_KEY_RIGHT: movePieceRight(); break;
        }
    }
    glutPostRedisplay();
}

// Reshape
void reshape(int w,int h){
    if(w!=WINDOW_X || h!=WINDOW_Y){ glutReshapeWindow(WINDOW_X,WINDOW_Y); return; }
    glViewport(0,0,w,h);
    float aspect=(float)w/(float)h;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-aspect,aspect,-1.0,1.0,-1.0,1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// Init
void init(){
    glClearColor(0.15f,0.15f,0.15f,1.0f); // dark background
    srand(time(NULL));
    nextPiece.type = rand()%7 + 1;
    spawnPiece(rand()%7 + 1);
}

// Main
int main(int argc,char **argv){
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_X,WINDOW_Y);
    glutInitWindowPosition((glutGet(GLUT_SCREEN_WIDTH)-WINDOW_X)/2,100);
    glutCreateWindow("GLetris");

    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(normalKeys);
    glutSpecialFunc(specialKeys);
    glutReshapeFunc(reshape);
    glutTimerFunc(800, timer, 0);

    glutMainLoop();
    return 0;
}
