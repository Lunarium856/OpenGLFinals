#include <GL/glut.h>
#include <iostream>

// --- Global variables for vertex and color data ---
GLfloat g_vertex_data[36];
GLubyte g_color_data[54]; 

// --- Global variables for object translation ---
GLfloat g_translate_x = 0.0f;
GLfloat g_translate_y = 0.0f;

const int ROWS = 20;
const int COLS = 10;

int board [ROWS][COLS];
const float GRID_LEFT = -0.9f;
const float GRID_BOTTOM = -0.9f;
const float GRID_WIDTH = 1.8f;
const float GRID_HEIGHT = 1.8f;
const float CELL_PADDING = 0.005f;

void setupVertexData() {
    float verts_x[6] = {0, -0.75, -0.75, 0, 0.75, 0.75};
    float verts_y[6] = {-0.866, -0.433, 0.433, 0.866, 0.433, -0.433};
    float origin_x = 0.0f;
    float origin_y = 0.0f;
    int vertex_idx = 0; // for g_vertex_data
    int color_idx = 0;  // for g_color_data

    GLubyte current_r, current_g, current_b;

    for (int i = 0; i < 6; i++) {
        if ((i) % 2 == 0) {
            current_r = 0;
            current_g = 255 - (i * 40);
            current_b = 218 - (i * 30);
        }

        // Handle the wrap-around for the last triangle
        int next_i = (i == 5) ? 0 : i + 1;

        // --- Add vertices for one triangle ---
        // Vert 1: (verts_x[i], verts_y[i])
        g_vertex_data[vertex_idx++] = verts_x[i];
        g_vertex_data[vertex_idx++] = verts_y[i];
        g_color_data[color_idx++] = current_r;
        g_color_data[color_idx++] = current_g;
        g_color_data[color_idx++] = current_b;

        // Vert 2: (verts_x[next_i], verts_y[next_i])
        g_vertex_data[vertex_idx++] = verts_x[next_i];
        g_vertex_data[vertex_idx++] = verts_y[next_i];
        g_color_data[color_idx++] = current_r;
        g_color_data[color_idx++] = current_g;
        g_color_data[color_idx++] = current_b;

        // Vert 3: (origin_x, origin_y)
        g_vertex_data[vertex_idx++] = origin_x;
        g_vertex_data[vertex_idx++] = origin_y;
        g_color_data[color_idx++] = current_r;
        g_color_data[color_idx++] = current_g;
        g_color_data[color_idx++] = current_b;
    }
}
//grid area of tetris//
void drawGrid(){ 
    glColor3f(0,0,0);
    glBegin(GL_LINES);

    //vertical lines
    for(int c = 0; c <= COLS; c++){
        float x = -0.9f + (c * 0.18f);
        glVertex2f(x, -0.9f);
        glVertex2f(x, 0.9f);
    }
    for(int r = 0; r <= ROWS; r++){
        float y = -0.9f + (r * 0.09f);
        glVertex2f(-0.9f, y);
        glVertex2f(0.9f, y);
    }
    glEnd();
}

void idToColor(int id, float &r, float &g, float &b) {
    switch (id) {
        case 1: r = 0.0f; g = 1.0f; b = 1.0f; break;   // cyan
        case 2: r = 0.0f; g = 0.0f; b = 1.0f; break;   // blue
        case 3: r = 1.0f; g = 0.5f; b = 0.0f; break;   // orange
        case 4: r = 1.0f; g = 1.0f; b = 0.0f; break;   // yellow
        case 5: r = 0.0f; g = 1.0f; b = 0.0f; break;   // green
        case 6: r = 1.0f; g = 0.0f; b = 1.0f; break;   // magenta
        case 7: r = 1.0f; g = 0.0f; b = 0.0f; break;   // red
        default: r = g = b = 0.6f; break;              // gray (empty)
    }
}


void drawCells(){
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

void fillTestPattern() {
    // clear
    for (int r = 0; r < ROWS; ++r)
        for (int c = 0; c < COLS; ++c)
            board[r][c] = 0;

    // test: full bottom row with id=1
    for (int c = 0; c < COLS; ++c) board[0][c] = 1;

    // test: a 2x2 square at row 8, col 4 with id=2
    int pr = 8, pc = 4;
    board[pr][pc] = 2;
    board[pr][pc+1] = 2;
    board[pr+1][pc] = 2;
    board[pr+1][pc+1] = 2;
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
    drawGrid();
    glFlush();
}

void init() {
    glClearColor(0.8, 0.8, 0.8, 1.0);
    setupVertexData();
    fillTestPattern();
}

// INPUTS ARE BASED OFF OF THE DEFAULT SETTINGS ON TETR.IO
// CURRENTLY ONLY SENDS PRINT STATEMENTS FOR DEBUGGING
void normalKeys(unsigned char key, int x, int y) {
    switch (key) {
        case 'z': // ROTATE PIECE LEFT
            std::cout << "Rotate piece left\n";
            break;
        case 'x': // ROTATE PIECE RIGHT
            std::cout << "Rotate piece right\n";
            break;
        case 'a': // ROTATE PIECE 180
            std::cout << "Rotate piece 180\n";
            break;
        case 'v': // SWAP STORED PIECE
            std::cout << "Swap stored piece\n";
            break;
        case ' ': // ROTATE PIECE RIGHT
            std::cout << "Hard drop\n";
            break;
        case 27: // PAUSE GAME
            std::cout << "Pause Game\n";
            break;
    } glutPostRedisplay();
}

void specialKeys(int key, int x, int y) {
    switch (key) {
        case GLUT_KEY_DOWN: // SOFT DROP
            std::cout << "Soft drop\n";
            break;
        case GLUT_KEY_LEFT: // MOVE PIECE LEFT
            std::cout << "Move piece left\n";
            break;
        case GLUT_KEY_RIGHT: // MOVE PIECE RIGHT
            std::cout << "Move piece right\n";
            break;
    } glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(750, 750);
    glutCreateWindow("Ito nalang tempshits");
    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(normalKeys);
    glutSpecialFunc(specialKeys);

    glutMainLoop();
    return 0;
}
