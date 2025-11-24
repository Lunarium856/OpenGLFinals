#include <GL/glew.h>
#include <GL/glut.h>     
#include <SOIL/SOIL.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <ctime>
#include <tuple>
#include <cstdlib> // for system()

// ------------------- GLOBALS ------------------- //
GLuint bgTexture;                  // background texture
float timeVal = 0.0f;              // for animations
const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;
const float BLOCK_SIZE = 0.05f;

// Menu settings
int selectedIndex = 0;
const char* buttons[] = {"START GAME", "OPTIONS", "EXIT"};
const float BUTTON_WIDTH_NORMALIZED = 0.5f;
const float BUTTON_HEIGHT_NORMALIZED = 0.15f;
const float BUTTON_TEXT_OFFSET_Y = -0.04f;
const float BUTTON_SPACING_Y = 0.25f;
const float BUTTON_START_Y = -0.2f; // moved buttons lower

// Tetromino shapes and colors (for background effect)
const std::vector<std::vector<std::pair<float,float>>> TETROMINOS = {
    {{-1.5f,0.5f},{-0.5f,0.5f},{0.5f,0.5f},{1.5f,0.5f}},
    {{-0.5f,0.5f},{0.5f,0.5f},{-0.5f,-0.5f},{0.5f,-0.5f}},
    {{-0.5f,0.5f},{0.5f,0.5f},{1.5f,0.5f},{0.5f,-0.5f}},
    {{-1.5f,0.5f},{-0.5f,0.5f},{0.5f,0.5f},{0.5f,-0.5f}},
    {{-1.5f,0.5f},{-0.5f,0.5f},{0.5f,0.5f},{-0.5f,-0.5f}},
    {{0.5f,0.5f},{1.5f,0.5f},{-0.5f,-0.5f},{0.5f,-0.5f}},
    {{-0.5f,0.5f},{0.5f,0.5f},{0.5f,-0.5f},{1.5f,-0.5f}}
};

const std::vector<std::tuple<float,float,float>> TETROMINO_COLORS = {
    {0.0f,0.8f,1.0f}, {1.0f,1.0f,0.0f}, {0.8f,0.0f,1.0f},
    {0.0f,0.0f,1.0f}, {1.0f,0.5f,0.0f}, {0.0f,1.0f,0.0f}, {1.0f,0.0f,0.0f}
};

struct Tetromino {
    float x, y;
    float speed;
    float rot;
    int shapeIndex;
    float r, g, b;
};
std::vector<Tetromino> blocks;

// ------------------- HELPER FUNCTIONS ------------------- //
float ScreenToNormalizedX(int x) { return (2.0f * x / WINDOW_WIDTH) - 1.0f; }
float ScreenToNormalizedY(int y) { return 1.0f - (2.0f * y / WINDOW_HEIGHT); }

// Check if mouse click is inside a button
bool IsInButton(float px, float py, float btnCenterY) {
    float halfWidth = BUTTON_WIDTH_NORMALIZED / 2.0f;
    float halfHeight = BUTTON_HEIGHT_NORMALIZED / 2.0f;
    return px >= -halfWidth && px <= halfWidth && py >= btnCenterY - halfHeight && py <= btnCenterY + halfHeight;
}

// Randomize tetromino properties
void ResetTetromino(Tetromino& t) {
    t.shapeIndex = rand() % TETROMINOS.size();
    t.x = -0.8f + static_cast<float>(rand()) / RAND_MAX * 1.6f;
    t.y = 1.2f;
    t.speed = 0.0005f + static_cast<float>(rand()) / RAND_MAX * 0.0015f;
    t.rot = static_cast<float>(rand()) / RAND_MAX * 360.0f;
    t.r = std::get<0>(TETROMINO_COLORS[t.shapeIndex]);
    t.g = std::get<1>(TETROMINO_COLORS[t.shapeIndex]);
    t.b = std::get<2>(TETROMINO_COLORS[t.shapeIndex]);
}

// Load PNG texture
GLuint LoadTexture(const char* path) {
    GLuint texID = SOIL_load_OGL_texture(
        path, SOIL_LOAD_AUTO, SOIL_CREATE_NEW_ID,
        SOIL_FLAG_MIPMAPS | SOIL_FLAG_INVERT_Y
    );
    if (!texID) std::cout << "Failed to load texture: " << path << std::endl;
    return texID;
}

// ------------------- DRAWING FUNCTIONS ------------------- //
void RenderText(float x, float y, const char* text, float r, float g, float b) {
    glColor3f(r,g,b);
    glRasterPos2f(x,y);
    for (const char* c = text; *c != '\0'; ++c) glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_24, *c);
}

// Draw full-screen background
void DrawBackground() {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, bgTexture);
    glColor3f(1,1,1);
    glBegin(GL_QUADS);
        glTexCoord2f(0,0); glVertex2f(-1,-1);
        glTexCoord2f(1,0); glVertex2f(1,-1);
        glTexCoord2f(1,1); glVertex2f(1,1);
        glTexCoord2f(0,1); glVertex2f(-1,1);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

// Draw falling tetrominos in background
void DrawTetrominos() {
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (auto& block: blocks) {
        glPushMatrix();
        glTranslatef(block.x, block.y, 0);
        glRotatef(block.rot,0,0,1);
        const auto& shape = TETROMINOS[block.shapeIndex];
        for (auto& offset: shape) {
            float ox = offset.first*BLOCK_SIZE;
            float oy = offset.second*BLOCK_SIZE;
            glColor4f(block.r,block.g,block.b,0.4f);
            glBegin(GL_QUADS);
                glVertex2f(ox-BLOCK_SIZE/2, oy-BLOCK_SIZE/2);
                glVertex2f(ox+BLOCK_SIZE/2, oy-BLOCK_SIZE/2);
                glVertex2f(ox+BLOCK_SIZE/2, oy+BLOCK_SIZE/2);
                glVertex2f(ox-BLOCK_SIZE/2, oy+BLOCK_SIZE/2);
            glEnd();
            // outline
            glColor4f(block.r,block.g,block.b,1.0f);
            glLineWidth(2.0f);
            glBegin(GL_LINE_LOOP);
                glVertex2f(ox-BLOCK_SIZE/2, oy-BLOCK_SIZE/2);
                glVertex2f(ox+BLOCK_SIZE/2, oy-BLOCK_SIZE/2);
                glVertex2f(ox+BLOCK_SIZE/2, oy+BLOCK_SIZE/2);
                glVertex2f(ox-BLOCK_SIZE/2, oy+BLOCK_SIZE/2);
            glEnd();
        }
        glPopMatrix();
    }
    glDisable(GL_BLEND);
}

// Draw main menu with buttons
void DrawMenu() {
    float startY = BUTTON_START_Y;
    float pulse = (sin(timeVal*5.0f)+1.0f)*0.5f;
    float scaleFactor = 1.0f + pulse*0.05f;

    for(int i=0;i<3;i++) {
        float btnY = startY - i*BUTTON_SPACING_Y;
        glPushMatrix();
        glTranslatef(0,btnY,0);
        if(i==selectedIndex) glScalef(scaleFactor,scaleFactor,1.0f);

        // button background
        glColor4f(0,0,0,0.4f);
        glBegin(GL_QUADS);
            glVertex2f(-BUTTON_WIDTH_NORMALIZED/2, -BUTTON_HEIGHT_NORMALIZED/2);
            glVertex2f(BUTTON_WIDTH_NORMALIZED/2, -BUTTON_HEIGHT_NORMALIZED/2);
            glVertex2f(BUTTON_WIDTH_NORMALIZED/2, BUTTON_HEIGHT_NORMALIZED/2);
            glVertex2f(-BUTTON_WIDTH_NORMALIZED/2, BUTTON_HEIGHT_NORMALIZED/2);
        glEnd();

        // selected glow
        if(i==selectedIndex){
            float glowR = 1.0f*(1.0f-pulse*0.5f);
            float glowG = pulse*0.5f;
            float glowB = 0.8f;
            glColor3f(glowR,glowG,glowB);
            glLineWidth(4.0f);
            glBegin(GL_LINE_LOOP);
                glVertex2f(-BUTTON_WIDTH_NORMALIZED/2,-BUTTON_HEIGHT_NORMALIZED/2);
                glVertex2f(BUTTON_WIDTH_NORMALIZED/2,-BUTTON_HEIGHT_NORMALIZED/2);
                glVertex2f(BUTTON_WIDTH_NORMALIZED/2,BUTTON_HEIGHT_NORMALIZED/2);
                glVertex2f(-BUTTON_WIDTH_NORMALIZED/2,BUTTON_HEIGHT_NORMALIZED/2);
            glEnd();
        }

        glPopMatrix();
        RenderText(-0.15f, btnY+BUTTON_TEXT_OFFSET_Y, buttons[i],
            i==selectedIndex?1.0f:0.3f,
            i==selectedIndex?1.0f:0.8f,
            i==selectedIndex?0.0f:1.0f);
    }
}

// ------------------- DISPLAY & UPDATE ------------------- //
void Display() {
    glClearColor(0.0f,0.0f,0.0f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluOrtho2D(-1,1,-1,1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();

    DrawBackground();
    DrawTetrominos();
    DrawMenu();

    glutSwapBuffers();
}

void Update(int value){
    timeVal += 0.02f;
    for(auto& b: blocks){
        b.y -= b.speed;
        if(b.y<-1.3f) ResetTetromino(b);
    }
    glutPostRedisplay();
    glutTimerFunc(16, Update, 0);
}

// ------------------- INPUT ------------------- //
void Keyboard(int key,int x,int y){
    if(key==GLUT_KEY_UP) selectedIndex=(selectedIndex+2)%3;
    if(key==GLUT_KEY_DOWN) selectedIndex=(selectedIndex+1)%3;
    glutPostRedisplay();
}

// Launch game and close menu
void LaunchGame() {
    glutDestroyWindow(glutGetWindow());
    system("start main.exe"); // run main.exe separately
}

void KeyboardEnter(unsigned char key,int x,int y){
    if(key==13){ // ENTER
        if(selectedIndex==0) LaunchGame();
        else if(selectedIndex==2) exit(0);
        else std::cout<<"Options clicked"<<std::endl;
    }
}

// ------------------- MOUSE ------------------- //
void MouseClick(int button,int state,int x,int y){
    if(button!=GLUT_LEFT_BUTTON||state!=GLUT_DOWN) return;
    float nx=ScreenToNormalizedX(x);
    float ny=ScreenToNormalizedY(y);
    float startY=BUTTON_START_Y;
    for(int i=0;i<3;i++){
        float btnY=startY-i*BUTTON_SPACING_Y;
        if(IsInButton(nx,ny,btnY)){
            if(i==0) LaunchGame();
            else if(i==1) std::cout<<"Options clicked"<<std::endl;
            else exit(0);
        }
    }
}

// ------------------- MAIN ------------------- //
int main(int argc,char** argv){
    srand(time(NULL));
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGBA);
    glutInitWindowSize(WINDOW_WIDTH,WINDOW_HEIGHT);
    glutCreateWindow("Main Menu");

    GLenum err=glewInit();
    if(err!=GLEW_OK){ std::cerr<<"GLEW Error: "<<glewGetErrorString(err)<<std::endl; return 1; }

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    bgTexture=LoadTexture("bg.png");

    // initialize tetromino blocks
    for(int i=0;i<25;i++){
        Tetromino t; t.y=-1.0f+static_cast<float>(rand())/RAND_MAX*3.0f; 
        ResetTetromino(t); 
        blocks.push_back(t);
    }

    glutDisplayFunc(Display);
    glutSpecialFunc(Keyboard);
    glutKeyboardFunc(KeyboardEnter);
    glutMouseFunc(MouseClick);
    glutTimerFunc(16,Update,0);

    glutMainLoop();
    return 0;
}
