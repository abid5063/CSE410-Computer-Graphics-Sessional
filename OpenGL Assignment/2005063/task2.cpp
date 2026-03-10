#include <GL/glut.h>
#include <cmath>
#include <chrono>

const float PI = 3.14159265358979323846;

void drawCircle(float radius) {
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 360; ++i) {
        float theta = i * PI / 180;
        glVertex2f(radius * cos(theta), radius * sin(theta));
    }
    glEnd();
}

void drawHand(float angle, float length, float width, float r, float g, float b) {
    glLineWidth(width);
    glColor3f(r, g, b);
    glBegin(GL_LINES);
    glVertex2f(0, 0);
    glVertex2f(length * cos(angle), length * sin(angle));
    glEnd();
}

void drawMarkers() {
    for (int i = 0; i < 60; ++i) {
        float angle = i * PI / 30;
        float x1 = 0.9f * cos(angle);
        float y1 = 0.9f * sin(angle);
        float x2 = (i % 5 == 0) ? 0.8f * cos(angle) : 0.85f * cos(angle);
        float y2 = (i % 5 == 0) ? 0.8f * sin(angle) : 0.85f * sin(angle);
        glLineWidth((i % 5 == 0) ? 3 : 1);
        glBegin(GL_LINES);
        glVertex2f(x1, y1);
        glVertex2f(x2, y2);
        glEnd();
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    drawCircle(1.0f);
    drawMarkers();

    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();

    time_t raw_time = ms / 1000;
    tm *t = localtime(&raw_time);
    float fractional_sec = (ms % 1000) / 1000.0f;

    float seconds = t->tm_sec + fractional_sec;
    float minutes = t->tm_min + seconds / 60.0f;
    float hours = t->tm_hour % 12 + minutes / 60.0f;

    float secAngle = (PI / 2) - (2 * PI * seconds / 60);
    float minAngle = (PI / 2) - (2 * PI * minutes / 60);
    float hourAngle = (PI / 2) - (2 * PI * hours / 12);

    drawHand(hourAngle, 0.5f, 6, 1.0f, 1.0f, 1.0f);  
    drawHand(minAngle, 0.7f, 4, 1.0f, 1.0f, 1.0f);   
    drawHand(secAngle, 0.9f, 2, 1.0f, 0.0f, 0.0f);  

    glutSwapBuffers();
}

void timer(int) {
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0); 
}

void init() {
    glClearColor(0, 0, 0, 1);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-1.2, 1.2, -1.2, 1.2);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(600, 600);
    glutCreateWindow("Smooth Real-Time Analog Clock");
    init();
    glutDisplayFunc(display);
    glutTimerFunc(0, timer, 0);
    glutMainLoop();
    return 0;
}