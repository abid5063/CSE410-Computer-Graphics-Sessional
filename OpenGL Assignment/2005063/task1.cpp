#include <GL/glut.h>
#include <cmath>
#include <cstdlib>
#include <ctime>

float ballX = 0.0f, ballY = 0.9f, ballZ = 0.0f;
float velX = 0.02f, velY = 0.05f, velZ = 0.03f;
float gravity = -0.0098f;
bool simulationRunning = false;
float restitution = 0.75f;
bool showVelocityArrow = false;

float ballRotX = 0.0f, ballRotY = 0.0f, ballRotZ = 0.0f;
float rotVelX = 0.0f, rotVelY = 0.0f, rotVelZ = 0.0f;

float camX = 3.0f, camY = 3.0f, camZ = 3.0f;
float lookX = 0.0f, lookY = 0.0f, lookZ = 0.0f;
float upX = 0.0f, upY = 1.0f, upZ = 0.0f;
float yaw = -45.0f, pitch = -30.0f;
float roll = 0.0f;
float moveSpeed = 0.1f;
float rotationSpeed = 2.0f;

void resetBall() {
    ballX = 0.0f; ballY = 0.9f; ballZ = 0.0f;
    velX = ((rand() % 200) / 10000.0f) - 0.01f;
    velY = 0.05f + ((rand() % 100) / 1000.0f);
    velZ = ((rand() % 200) / 10000.0f) - 0.01f;
    ballRotX = 0.0f; ballRotY = 0.0f; ballRotZ = 0.0f;
    rotVelX = 0.0f; rotVelY = 0.0f; rotVelZ = 0.0f;
}

void drawArrow() {
    glColor3f(0, 1, 0);
    glLineWidth(2);
    glBegin(GL_LINES);
    glVertex3f(ballX, ballY, ballZ);
    glVertex3f(ballX + velX * 3, ballY + velY * 3, ballZ + velZ * 3);
    glEnd();
}

void drawCube() {
    glBegin(GL_QUADS);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex3f(-1.0f, -1.0f, 1.0f);
    glVertex3f(1.0f, -1.0f, 1.0f);
    glVertex3f(1.0f, 1.0f, 1.0f);
    glVertex3f(-1.0f, 1.0f, 1.0f);
    glColor3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-1.0f, -1.0f, -1.0f);
    glVertex3f(1.0f, -1.0f, -1.0f);
    glVertex3f(1.0f, 1.0f, -1.0f);
    glVertex3f(-1.0f, 1.0f, -1.0f);
    glColor3f(0.0f, 0.0f, 1.0f);
    glVertex3f(-1.0f, -1.0f, -1.0f);
    glVertex3f(-1.0f, -1.0f, 1.0f);
    glVertex3f(-1.0f, 1.0f, 1.0f);
    glVertex3f(-1.0f, 1.0f, -1.0f);
    glColor3f(1.0f, 1.0f, 0.0f);
    glVertex3f(1.0f, -1.0f, -1.0f);
    glVertex3f(1.0f, -1.0f, 1.0f);
    glVertex3f(1.0f, 1.0f, 1.0f);
    glVertex3f(1.0f, 1.0f, -1.0f);
    glColor3f(1.0f, 0.0f, 1.0f);
    glVertex3f(-1.0f, 1.0f, -1.0f);
    glVertex3f(1.0f, 1.0f, -1.0f);
    glVertex3f(1.0f, 1.0f, 1.0f);
    glVertex3f(-1.0f, 1.0f, 1.0f);
    glEnd();
}

void drawFloor() {
    glBegin(GL_QUADS);
    for (int i = -5; i < 5; ++i) {
        for (int j = -5; j < 5; ++j) {
            if ((i + j) % 2 == 0) glColor3f(1, 1, 1);
            else glColor3f(0, 0, 0);
            glVertex3f(i * 0.2f, -1.0f, j * 0.2f);
            glVertex3f((i + 1) * 0.2f, -1.0f, j * 0.2f);
            glVertex3f((i + 1) * 0.2f, -1.0f, (j + 1) * 0.2f);
            glVertex3f(i * 0.2f, -1.0f, (j + 1) * 0.2f);
        }
    }
    glEnd();
}

void drawPatternedBall() {
    const int slices = 20;
    const int stacks = 20;
    const float radius = 0.1f;
    
    glPushMatrix();
    glTranslatef(ballX, ballY, ballZ);
    glRotatef(ballRotX, 1, 0, 0);
    glRotatef(ballRotY, 0, 1, 0);
    glRotatef(ballRotZ, 0, 0, 1);
    
    for (int i = 0; i < stacks; ++i) {
        float phi1 = (float)i / stacks * M_PI;
        float phi2 = (float)(i + 1) / stacks * M_PI;
        
        glBegin(GL_TRIANGLE_STRIP);
        for (int j = 0; j <= slices; ++j) {
            float theta = (float)j / slices * 2.0f * M_PI;
            
            float x1 = radius * sin(phi1) * cos(theta);
            float y1 = radius * cos(phi1);
            float z1 = radius * sin(phi1) * sin(theta);
            
            float x2 = radius * sin(phi2) * cos(theta);
            float y2 = radius * cos(phi2);
            float z2 = radius * sin(phi2) * sin(theta);
            
            if (j % 4 < 2) glColor3f(0.8f, 0.2f, 0.2f);
            else glColor3f(0.9f, 0.9f, 0.9f);
            
            glVertex3f(x1, y1, z1);
            glVertex3f(x2, y2, z2);
        }
        glEnd();
    }
    glPopMatrix();
}

void updateCameraPosition() {
    float yawRad = yaw * M_PI / 180.0f;
    float pitchRad = pitch * M_PI / 180.0f;
    float rollRad = roll * M_PI / 180.0f;
    
    lookX = camX + cos(yawRad) * cos(pitchRad);
    lookY = camY + sin(pitchRad);
    lookZ = camZ + sin(yawRad) * cos(pitchRad);
    
    float rightX = cos(yawRad - M_PI/2.0f);
    float rightZ = sin(yawRad - M_PI/2.0f);
    
    upX = -cos(pitchRad) * rightZ;
    upY = cos(pitchRad) * cos(yawRad);
    upZ = cos(pitchRad) * rightX;
    
    if (fabs(roll) > 0.001f) {
        float rightLength = sqrt(rightX*rightX + rightZ*rightZ);
        rightX /= rightLength;
        rightZ /= rightLength;
        
        float forwardX = lookX - camX;
        float forwardY = lookY - camY;
        float forwardZ = lookZ - camZ;
        float forwardLength = sqrt(forwardX*forwardX + forwardY*forwardY + forwardZ*forwardZ);
        forwardX /= forwardLength;
        forwardY /= forwardLength;
        forwardZ /= forwardLength;
        
        rightX = forwardY * 0.0f - forwardZ * 1.0f;
        float rightY = forwardZ * 0.0f - forwardX * 0.0f;
        rightZ = forwardX * 1.0f - forwardY * 0.0f;
        rightLength = sqrt(rightX*rightX + rightY*rightY + rightZ*rightZ);
        rightX /= rightLength;
        rightY /= rightLength;
        rightZ /= rightLength;
        
        upX = rightY * forwardZ - rightZ * forwardY;
        upY = rightZ * forwardX - rightX * forwardZ;
        upZ = rightX * forwardY - rightY * forwardX;
        
        float cosRoll = cos(rollRad);
        float sinRoll = sin(rollRad);
        
        float newUpX = upX * cosRoll + rightX * sinRoll;
        float newUpY = upY * cosRoll + rightY * sinRoll;
        float newUpZ = upZ * cosRoll + rightZ * sinRoll;
        
        upX = newUpX;
        upY = newUpY;
        upZ = newUpZ;
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    gluLookAt(camX, camY, camZ,
              lookX, lookY, lookZ,
              upX, upY, upZ);

    drawCube();
    drawFloor();
    drawPatternedBall();

    if (showVelocityArrow) drawArrow();

    glutSwapBuffers();
}

void updateBall(int) {
    if (simulationRunning) {
        velY += gravity;

        ballX += velX;
        ballY += velY;
        ballZ += velZ;
        
        rotVelX += velZ * 15.0f;
        rotVelZ -= velX * 15.0f;
        
        rotVelX *= 0.99f;
        rotVelY *= 0.99f;
        rotVelZ *= 0.99f;
        
        ballRotX += rotVelX;
        ballRotY += rotVelY;
        ballRotZ += rotVelZ;

        if (fabs(ballX) + 0.1f >= 1.0f) {
            ballX = copysign(1.0f - 0.1f, ballX);
            velX *= -restitution;
            velY *= 0.99f;
            velZ *= 0.99f;
            rotVelY = -rotVelY * 0.8f;
            rotVelZ = -rotVelZ * 0.8f;
        }
        if (ballY - 0.1f <= -1.0f) {
            ballY = -1.0f + 0.1f;
            velY *= -restitution;
            if (fabs(velY) < 0.002f) velY = 0;
            velX *= 0.995f;
            velZ *= 0.995f;
            rotVelX = -rotVelX * 0.7f;
            rotVelZ = -rotVelZ * 0.7f;
        }
        else if (ballY + 0.1f >= 1.0f) {
            ballY = 1.0f - 0.1f;
            velY *= -restitution;
            rotVelX = -rotVelX * 0.7f;
            rotVelZ = -rotVelZ * 0.7f;
        }
        if (fabs(ballZ) + 0.1f >= 1.0f) {
            ballZ = copysign(1.0f - 0.1f, ballZ);
            velZ *= -restitution;
            velX *= 0.99f;
            velY *= 0.99f;
            rotVelX = -rotVelX * 0.8f;
            rotVelY = -rotVelY * 0.8f;
        }
    }
    glutPostRedisplay();
    glutTimerFunc(16, updateBall, 0);
}

void keyboard(unsigned char key, int, int) {
    switch (key) {
        case ' ': simulationRunning = !simulationRunning; break;
        case 'r': resetBall(); break;
        case '+': velY += 0.01f; break;
        case '-': velY -= 0.01f; break;
        case 'v': showVelocityArrow = !showVelocityArrow; break;
        case '1': yaw -= rotationSpeed; updateCameraPosition(); break;
        case '2': yaw += rotationSpeed; updateCameraPosition(); break;
        case '3': pitch += rotationSpeed; updateCameraPosition(); break;
        case '4': pitch -= rotationSpeed; updateCameraPosition(); break;
        case '5': roll -= rotationSpeed; updateCameraPosition(); break;
        case '6': roll += rotationSpeed; updateCameraPosition(); break;
        case 'w': camY += moveSpeed; break;
        case 's': camY -= moveSpeed; break;
    }
    glutPostRedisplay();
}

void specialKeys(int key, int, int) {
    float forwardX = lookX - camX;
    float forwardY = lookY - camY;
    float forwardZ = lookZ - camZ;
    
    float length = sqrt(forwardX*forwardX + forwardY*forwardY + forwardZ*forwardZ);
    forwardX /= length;
    forwardY /= length;
    forwardZ /= length;
    
    float rightX = forwardY * upZ - forwardZ * upY;
    float rightY = forwardZ * upX - forwardX * upZ;
    float rightZ = forwardX * upY - forwardY * upX;
    
    length = sqrt(rightX*rightX + rightY*rightY + rightZ*rightZ);
    rightX /= length;
    rightY /= length;
    rightZ /= length;

    switch (key) {
        case GLUT_KEY_UP:
            camX += forwardX * moveSpeed;
            camY += forwardY * moveSpeed;
            camZ += forwardZ * moveSpeed;
            lookX += forwardX * moveSpeed;
            lookY += forwardY * moveSpeed;
            lookZ += forwardZ * moveSpeed;
            break;
        case GLUT_KEY_DOWN:
            camX -= forwardX * moveSpeed;
            camY -= forwardY * moveSpeed;
            camZ -= forwardZ * moveSpeed;
            lookX -= forwardX * moveSpeed;
            lookY -= forwardY * moveSpeed;
            lookZ -= forwardZ * moveSpeed;
            break;
        case GLUT_KEY_LEFT:
            camX -= rightX * moveSpeed;
            camY -= rightY * moveSpeed;
            camZ -= rightZ * moveSpeed;
            lookX -= rightX * moveSpeed;
            lookY -= rightY * moveSpeed;
            lookZ -= rightZ * moveSpeed;
            break;
        case GLUT_KEY_RIGHT:
            camX += rightX * moveSpeed;
            camY += rightY * moveSpeed;
            camZ += rightZ * moveSpeed;
            lookX += rightX * moveSpeed;
            lookY += rightY * moveSpeed;
            lookZ += rightZ * moveSpeed;
            break;
        case GLUT_KEY_PAGE_UP:
            camY += moveSpeed;
            lookY += moveSpeed;
            break;
        case GLUT_KEY_PAGE_DOWN:
            camY -= moveSpeed;
            lookY -= moveSpeed;
            break;
    }
    glutPostRedisplay();
}

void init() {
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.2, 0.2, 0.2, 1.0);
    glMatrixMode(GL_PROJECTION);
    gluPerspective(60.0, 800.0 / 600.0, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
    srand(time(0));
    resetBall();
    updateCameraPosition();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("3D Realistic Ball Physics");
    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutTimerFunc(0, updateBall, 0);
    glutMainLoop();
    return 0;
}