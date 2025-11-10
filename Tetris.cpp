#include <GL/glut.h>

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    glLineWidth(3.0);
    glColor3ub(155,181,245);
    float verts_x[6] = {0, -0.75, -0.75, 0, 0.75, 0.75};
    float verts_y[6] = {-0.866, -0.433, 0.433, 0.866, 0.433, -0.433};

    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(0,0);
    for (int i = 0; i < 6; i++) {
        glColor3ub(140 - (i * 20), 0, 185);
        glVertex2f(verts_x[i], verts_y[i]);
        if (i == 5) {
            glVertex2f(verts_x[0], verts_y[0]);
        } else {
            glVertex2f(verts_x[i+1], verts_y[i+1]);
        }
        glVertex2f(0,0);
    }
    glEnd();
    glFlush();
}

void init() {
    glClearColor(0.8, 0.8, 0.8, 1.0);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(750, 750);
    glutCreateWindow("Temp Shit lol");
    init();
    glutDisplayFunc(display);
    glutMainLoop();
    return 0;
}