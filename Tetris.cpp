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
        // YUR
        // Ilmaw
        // BoiPlays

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
    drawGrid();
    glFlush();
}

void init() {
    glClearColor(0.8, 0.8, 0.8, 1.0);
    setupVertexData();
}

void specialKeys(int key, int x, int y) {
    float step = 0.05f;

    switch (key) {
        case GLUT_KEY_UP:
            g_translate_y += step;
            std::cout << "Key UP\n";
            break;
        case GLUT_KEY_DOWN:
            g_translate_y -= step;
            std::cout << "Key DOWN\n";
            break;
        case GLUT_KEY_LEFT:
            g_translate_x -= step;
            std::cout << "Key LEFT\n";
            break;
        case GLUT_KEY_RIGHT:
            g_translate_x += step;
            std::cout << "Key RIGHT\n";
            break;
    }
    glutPostRedisplay();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(750, 750);
    glutCreateWindow("Ito nalang tempshits");
    init();
    glutDisplayFunc(display);
    glutSpecialFunc(specialKeys);

    glutMainLoop();
    return 0;
}
