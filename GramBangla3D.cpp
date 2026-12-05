#include <GL/glut.h>
#include <math.h>
#include <stdlib.h>

bool isRaining = false;

// --- Global Variables ---
float cameraX = 0.0f, cameraY = 5.5f, cameraZ = 32.0f;
float yaw = -90.0f, pitch = -12.0f;
int lastMouseX = -1, lastMouseY = -1;
float timeVal = 0.0f;
float dayNightCycle = 0.05f;
int sceneMode = 1;
bool topView = false;
float rainPositions[1000][3];
float starPositions[30][3];

void drawBird(float x, float y, float z, float wingAngle);

void initRain() {
    for (int i = 0; i < 1000; i++) {
        rainPositions[i][0] = (rand() % 200) - 100;
        rainPositions[i][1] = (rand() % 40) + 10;
        rainPositions[i][2] = (rand() % 200) - 100;
    }
}

void initStars() {
    for (int i = 0; i < 30; i++) {
        starPositions[i][0] = (rand() % 200) - 100;
        starPositions[i][1] = (rand() % 50) + 30;
        starPositions[i][2] = (rand() % 200) - 100;
    }
}

void setScene(int mode) {
    sceneMode = mode;
    isRaining = (sceneMode == 4);
    switch (sceneMode) {
        case 1: dayNightCycle = 0.05f; break;
        case 2: dayNightCycle = 0.25f; break;
        case 3: dayNightCycle = 0.25f; break;
        case 4: dayNightCycle = 0.25f; break;
        case 5: dayNightCycle = 0.65f; break;
        case 6: dayNightCycle = 0.85f; break;
    }
}

void setupLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    GLfloat lightPos[] = {30.0f, 50.0f, 30.0f, 1.0f};
    GLfloat lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat lightAmbient[] = {0.6f, 0.6f, 0.6f, 1.0f};
    if (dayNightCycle < 0.15f) {
        lightDiffuse[0] = 0.9f; lightDiffuse[1] = 0.9f; lightDiffuse[2] = 0.7f;
        lightAmbient[0] = 0.5f; lightAmbient[1] = 0.5f; lightAmbient[2] = 0.4f;
    } else if (dayNightCycle < 0.4f) {
        lightDiffuse[0] = 1.0f; lightDiffuse[1] = 1.0f; lightDiffuse[2] = 1.0f;
        lightAmbient[0] = 0.7f; lightAmbient[1] = 0.7f; lightAmbient[2] = 0.7f;
    } else if (dayNightCycle < 0.6f) {
        lightDiffuse[0] = 1.0f; lightDiffuse[1] = 0.7f; lightDiffuse[2] = 0.4f;
        lightAmbient[0] = 0.6f; lightAmbient[1] = 0.4f; lightAmbient[2] = 0.3f;
    } else if (dayNightCycle < 0.75f) {
        lightDiffuse[0] = 0.8f; lightDiffuse[1] = 0.3f; lightDiffuse[2] = 0.2f;
        lightAmbient[0] = 0.3f; lightAmbient[1] = 0.15f; lightAmbient[2] = 0.1f;
    } else {
        lightDiffuse[0] = 0.2f; lightDiffuse[1] = 0.2f; lightDiffuse[2] = 0.4f;
        lightAmbient[0] = 0.1f; lightAmbient[1] = 0.1f; lightAmbient[2] = 0.2f;
    }
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);

    GLfloat streetLightPositions[4][4] = {
        {-8.0f, 5.0f, -40.0f, 1.0f}, {8.0f, 5.0f, -5.0f},
        {-8.0f, 5.0f, 35.0f, 1.0f}, {8.0f, 5.0f, 75.0f, 1.0f}
    };
    GLfloat streetLightDiffuse[] = {1.0f, 0.78f, 0.28f, 1.0f};
    GLfloat streetLightAmbient[] = {0.22f, 0.15f, 0.04f, 1.0f};
    GLfloat noLight[] = {0.0f, 0.0f, 0.0f, 1.0f};
    for (int i = 0; i < 4; i++) {
        GLenum lightId = GL_LIGHT1 + i;
        if (dayNightCycle > 0.7f) {
            glEnable(lightId);
            glLightfv(lightId, GL_POSITION, streetLightPositions[i]);
            glLightfv(lightId, GL_DIFFUSE, streetLightDiffuse);
            glLightfv(lightId, GL_SPECULAR, streetLightDiffuse);
            glLightfv(lightId, GL_AMBIENT, streetLightAmbient);
            glLightf(lightId, GL_CONSTANT_ATTENUATION, 1.0f);
            glLightf(lightId, GL_LINEAR_ATTENUATION, 0.035f);
            glLightf(lightId, GL_QUADRATIC_ATTENUATION, 0.008f);
        } else {
            glDisable(lightId);
            glLightfv(lightId, GL_DIFFUSE, noLight);
            glLightfv(lightId, GL_SPECULAR, noLight);
            glLightfv(lightId, GL_AMBIENT, noLight);
        }
    }
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
}

void setWindowGlow(bool on) {
    GLfloat glowOn[] = {1.0f, 0.72f, 0.12f, 1.0f};
    GLfloat glowOff[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, on ? glowOn : glowOff);
}

void setupMorningFog() {
    if (sceneMode == 1) {
        GLfloat fogColor[] = {0.72f, 0.82f, 0.88f, 1.0f};
        glEnable(GL_FOG);
        glFogi(GL_FOG_MODE, GL_EXP2);
        glFogfv(GL_FOG_COLOR, fogColor);
        glFogf(GL_FOG_DENSITY, 0.012f);
    } else glDisable(GL_FOG);
}

void drawYard(float x, float z) {
    glColor3f(0.6f, 0.5f, 0.4f);
    glBegin(GL_QUADS);
    glVertex3f(x-6, 0.06, z-6); glVertex3f(x+6, 0.06, z-6);
    glVertex3f(x+6, 0.06, z+6); glVertex3f(x-6, 0.06, z+6);
    glEnd();
}

void drawMarket(float x, float z) {
    glPushMatrix(); glTranslatef(x, 0, z);
    glColor3f(0.6f, 0.4f, 0.2f);
    glBegin(GL_QUADS);
    glVertex3f(-3, 0.5, -1); glVertex3f(3, 0.5, -1);
    glVertex3f(3, 0.5, 1); glVertex3f(-3, 0.5, 1);
    glEnd();
    glColor3f(0.7f, 0.7f, 0.7f);
    glBegin(GL_QUADS);
    glVertex3f(-3.5, 3, -1.5); glVertex3f(3.5, 3, -1.5);
    glVertex3f(3.5, 3, 1.5); glVertex3f(-3.5, 3, 1.5);
    glEnd();
    glColor3f(0.3f, 0.3f, 0.3f);
    glBegin(GL_LINES);
    glVertex3f(-3, 0, 1); glVertex3f(-3, 3, 1);
    glVertex3f(3, 0, 1); glVertex3f(3, 3, 1);
    glEnd();
    glColor3f(1, 0, 0);
    glPushMatrix(); glTranslatef(-1.5f, 0.8f, 0); glutSolidSphere(0.3f, 10, 10); glPopMatrix();
    glColor3f(1, 1, 0);
    glPushMatrix(); glTranslatef(0, 0.8f, 0.2f); glutSolidSphere(0.25f, 10, 10); glPopMatrix();
    glColor3f(0, 0.8f, 0);
    glPushMatrix(); glTranslatef(1.5f, 0.8f, -0.2f); glutSolidSphere(0.3f, 10, 10); glPopMatrix();
    glPopMatrix();
}

void drawMudHouse(float x, float z) {
    glPushMatrix(); glTranslatef(x, 0, z); glRotatef(180, 0, 1, 0);
    glColor3f(0.5f, 0.3f, 0.1f);
    glBegin(GL_QUADS);
    glVertex3f(-3,0,-3); glVertex3f(3,0,-3); glVertex3f(3,4,-3); glVertex3f(-3,4,-3);
    glVertex3f(-3,0,3); glVertex3f(3,0,3); glVertex3f(3,4,3); glVertex3f(-3,4,3);
    glVertex3f(-3,0,3); glVertex3f(-3,0,-3); glVertex3f(-3,4,-3); glVertex3f(-3,4,3);
    glVertex3f(3,0,3); glVertex3f(3,0,-3); glVertex3f(3,4,-3); glVertex3f(3,4,3);
    glEnd();
    glColor3f(0.2f,0.1f,0);
    glBegin(GL_QUADS);
    glVertex3f(-1,0,-3.05); glVertex3f(1,0,-3.05); glVertex3f(1,2.5,-3.05); glVertex3f(-1,2.5,-3.05);
    glEnd();
    bool night = dayNightCycle > 0.7f;
    glColor3f(night ? 1.0f : 0.1f, night ? 0.78f : 0.1f, night ? 0.18f : 0.1f);
    setWindowGlow(night);
    glBegin(GL_QUADS);
    glVertex3f(-2.5,1.5,-3.05); glVertex3f(-1.5,1.5,-3.05); glVertex3f(-1.5,2.5,-3.05); glVertex3f(-2.5,2.5,-3.05);
    glVertex3f(1.5,1.5,-3.05); glVertex3f(2.5,1.5,-3.05); glVertex3f(2.5,2.5,-3.05); glVertex3f(1.5,2.5,-3.05);
    glEnd(); setWindowGlow(false);
    glColor3f(0.3f,0.15f,0.05f);
    glBegin(GL_TRIANGLES);
    glVertex3f(-3.2,4,-3.2); glVertex3f(3.2,4,-3.2); glVertex3f(0,5.5,0);
    glVertex3f(-3.2,4,3.2); glVertex3f(3.2,4,3.2); glVertex3f(0,5.5,0);
    glVertex3f(-3.2,4,-3.2); glVertex3f(-3.2,4,3.2); glVertex3f(0,5.5,0);
    glVertex3f(3.2,4,-3.2); glVertex3f(3.2,4,3.2); glVertex3f(0,5.5,0);
    glEnd(); glPopMatrix();
}

void drawTinHouse(float x, float z) {
    glPushMatrix(); glTranslatef(x,0,z); glRotatef(180,0,1,0);
    glColor3f(0.6f,0.8f,0.9f);
    glBegin(GL_QUADS);
    glVertex3f(-3,0,-3); glVertex3f(3,0,-3); glVertex3f(3,4,-3); glVertex3f(-3,4,-3);
    glVertex3f(-3,0,3); glVertex3f(3,0,3); glVertex3f(3,4,3); glVertex3f(-3,4,3);
    glVertex3f(-3,0,3); glVertex3f(-3,0,-3); glVertex3f(-3,4,-3); glVertex3f(-3,4,3);
    glVertex3f(3,0,3); glVertex3f(3,0,-3); glVertex3f(3,4,-3); glVertex3f(3,4,3);
    glEnd();
    glColor3f(0.3f,0.15f,0.05f);
    glBegin(GL_QUADS);
    glVertex3f(-1,0,-3.05); glVertex3f(1,0,-3.05); glVertex3f(1,2.5,-3.05); glVertex3f(-1,2.5,-3.05);
    glEnd();
    bool night = dayNightCycle > 0.7f;
    glColor3f(night ? 1.0f : 0.1f, night ? 0.78f : 0.1f, night ? 0.18f : 0.1f);
    setWindowGlow(night);
    glBegin(GL_QUADS);
    glVertex3f(-2.5,1.5,-3.05); glVertex3f(-1.5,1.5,-3.05); glVertex3f(-1.5,2.5,-3.05); glVertex3f(-2.5,2.5,-3.05);
    glVertex3f(1.5,1.5,-3.05); glVertex3f(2.5,1.5,-3.05); glVertex3f(2.5,2.5,-3.05); glVertex3f(1.5,2.5,-3.05);
    glEnd(); setWindowGlow(false);
    glColor3f(0.4f,0.6f,0.8f);
    glBegin(GL_TRIANGLES);
    glVertex3f(-3.2,4,-3.2); glVertex3f(3.2,4,-3.2); glVertex3f(0,5.5,0);
    glVertex3f(-3.2,4,3.2); glVertex3f(3.2,4,3.2); glVertex3f(0,5.5,0);
    glVertex3f(-3.2,4,-3.2); glVertex3f(-3.2,4,3.2); glVertex3f(0,5.5,0);
    glVertex3f(3.2,4,-3.2); glVertex3f(3.2,4,3.2); glVertex3f(0,5.5,0);
    glEnd(); glPopMatrix();
}

// Traditional Bangladeshi bamboo-walled house (berar ghor).
// The woven wall is built from a mud-plastered lower frame and visible bamboo slats.
void drawBerarHouse(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);

    // Timber frame and woven bamboo wall panels.
    glColor3f(0.48f, 0.31f, 0.16f);
    glBegin(GL_QUADS);
    // Front and back walls.
    glVertex3f(-3.0f,0.0f,-3.0f); glVertex3f(3.0f,0.0f,-3.0f); glVertex3f(3.0f,3.5f,-3.0f); glVertex3f(-3.0f,3.5f,-3.0f);
    glVertex3f(-3.0f,0.0f, 3.0f); glVertex3f(3.0f,0.0f, 3.0f); glVertex3f(3.0f,3.5f, 3.0f); glVertex3f(-3.0f,3.5f, 3.0f);
    // Side walls.
    glVertex3f(-3.0f,0.0f,-3.0f); glVertex3f(-3.0f,0.0f,3.0f); glVertex3f(-3.0f,3.5f,3.0f); glVertex3f(-3.0f,3.5f,-3.0f);
    glVertex3f( 3.0f,0.0f,-3.0f); glVertex3f( 3.0f,0.0f,3.0f); glVertex3f( 3.0f,3.5f,3.0f); glVertex3f( 3.0f,3.5f,-3.0f);
    glEnd();

    // Fine vertical bamboo strips across the visible front wall.
    glDisable(GL_LIGHTING);
    glLineWidth(2.0f);
    glColor3f(0.78f,0.61f,0.32f);
    glBegin(GL_LINES);
    for (int i=0; i<=24; ++i) {
        float bx=-2.92f + i*0.245f;
        glVertex3f(bx,0.12f,-3.035f); glVertex3f(bx,3.42f,-3.035f);
    }
    // Horizontal bamboo bindings.
    glColor3f(0.35f,0.22f,0.10f);
    for (int j=0; j<5; ++j) {
        float by=0.35f+j*0.72f;
        glVertex3f(-3.0f,by,-3.06f); glVertex3f(3.0f,by,-3.06f);
    }
    glEnd();
    glLineWidth(1.0f);

    // Dark wooden door and two small shaded windows.
    glColor3f(0.20f,0.12f,0.06f);
    glBegin(GL_QUADS);
    glVertex3f(-0.85f,0.0f,-3.075f); glVertex3f(0.85f,0.0f,-3.075f); glVertex3f(0.85f,2.35f,-3.075f); glVertex3f(-0.85f,2.35f,-3.075f);
    glVertex3f(-2.65f,1.45f,-3.08f); glVertex3f(-1.75f,1.45f,-3.08f); glVertex3f(-1.75f,2.35f,-3.08f); glVertex3f(-2.65f,2.35f,-3.08f);
    glVertex3f(1.75f,1.45f,-3.08f); glVertex3f(2.65f,1.45f,-3.08f); glVertex3f(2.65f,2.35f,-3.08f); glVertex3f(1.75f,2.35f,-3.08f);
    glEnd();

    // Sloping thatched roof with a pronounced ridge.
    glColor3f(0.43f,0.25f,0.10f);
    glBegin(GL_TRIANGLES);
    glVertex3f(-3.6f,3.5f,-3.5f); glVertex3f(3.6f,3.5f,-3.5f); glVertex3f(0.0f,5.7f,-3.5f);
    glVertex3f(-3.6f,3.5f, 3.5f); glVertex3f(3.6f,3.5f, 3.5f); glVertex3f(0.0f,5.7f, 3.5f);
    glEnd();
    glColor3f(0.52f,0.32f,0.13f);
    glBegin(GL_QUADS);
    glVertex3f(-3.6f,3.5f,-3.5f); glVertex3f(0.0f,5.7f,-3.5f); glVertex3f(0.0f,5.7f,3.5f); glVertex3f(-3.6f,3.5f,3.5f);
    glVertex3f(0.0f,5.7f,-3.5f); glVertex3f(3.6f,3.5f,-3.5f); glVertex3f(3.6f,3.5f,3.5f); glVertex3f(0.0f,5.7f,3.5f);
    glEnd();

    // Thatch texture lines running down both roof slopes.
    glColor3f(0.72f,0.49f,0.22f);
    glBegin(GL_LINES);
    for (int i=0; i<=18; ++i) {
        float rz=-3.35f+i*0.37f;
        glVertex3f(-3.45f,3.58f,rz); glVertex3f(-0.05f,5.62f,rz);
        glVertex3f( 3.45f,3.58f,rz); glVertex3f( 0.05f,5.62f,rz);
    }
    glEnd();
    glEnable(GL_LIGHTING);
    glPopMatrix();
}

void drawBambooFence(float x1,float z1,float x2,float z2) {
    glDisable(GL_LIGHTING); glLineWidth(4); glColor3f(0.34f,0.18f,0.07f);
    glBegin(GL_LINES);
    glVertex3f(x1,0.65f,z1); glVertex3f(x2,0.65f,z2);
    glVertex3f(x1,1.25f,z1); glVertex3f(x2,1.25f,z2);
    glEnd(); glLineWidth(1);
    float dx=x2-x1,dz=z2-z1,length=sqrt(dx*dx+dz*dz);
    int count=(int)(length/2.5f); if(count<1) count=1;
    for(int i=0;i<=count;i++){
        float t=(float)i/count,px=x1+dx*t,pz=z1+dz*t;
        glBegin(GL_LINES); glVertex3f(px,0.05f,pz); glVertex3f(px,1.55f,pz); glEnd();
    }
    glEnable(GL_LIGHTING);
}

// Natural tree helper: tapered trunk, visible branches and layered foliage.
void drawBranch(float x, float y, float z, float angle, float length, float thickness) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(angle, 0, 0, 1);
    glColor3f(0.34f, 0.18f, 0.07f);
    glPushMatrix();
    glTranslatef(0, length * 0.5f, 0);
    glScalef(thickness, length, thickness);
    glutSolidCube(1);
    glPopMatrix();
    glPopMatrix();
}

void drawLeafCluster(float x, float y, float z, float sx, float sy, float sz, int shade) {
    if (shade == 0) glColor3f(0.07f, 0.30f, 0.07f);
    else if (shade == 1) glColor3f(0.10f, 0.40f, 0.08f);
    else if (shade == 2) glColor3f(0.16f, 0.48f, 0.10f);
    else glColor3f(0.22f, 0.53f, 0.13f);
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glutSolidSphere(1, 16, 14);
    glPopMatrix();
}

void drawTree(float x,float z,float scale,int type) {
    glPushMatrix();
    glTranslatef(x, 0, z);
    glScalef(scale, scale, scale);

    // Upright tapered trunk with a natural base (cone axis corrected to +Y).
    glColor3f(0.30f, 0.16f, 0.07f);
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    glutSolidCone(0.42f, 4.15f, 18, 8);
    glPopMatrix();
    glColor3f(0.25f, 0.13f, 0.055f);
    for (int root = 0; root < 4; ++root) {
        glPushMatrix();
        glRotatef(root * 90.0f, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.0f, 0.16f, 0.28f);
        glRotatef(-16.0f, 1.0f, 0.0f, 0.0f);
        glScalef(0.14f, 0.42f, 0.14f);
        glutSolidCube(1.0f);
        glPopMatrix();
    }

    // Main branches.
    drawBranch(-0.12f, 2.8f, 0, -32, 2.3f, 0.28f);
    drawBranch(0.12f, 3.0f, 0, 32, 2.5f, 0.28f);
    drawBranch(-0.08f, 3.5f, 0, -12, 1.8f, 0.20f);

    if (type == 1) {
        // Broad mango/jackfruit-like canopy.
        drawLeafCluster(0, 5.6f, 0, 2.35f, 1.35f, 2.15f, 0);
        drawLeafCluster(-1.35f, 5.15f, 0.35f, 1.35f, 1.05f, 1.30f, 1);
        drawLeafCluster(1.35f, 5.25f, -0.25f, 1.45f, 1.10f, 1.30f, 2);
        drawLeafCluster(0, 6.65f, 0.10f, 1.55f, 1.05f, 1.50f, 3);
        drawLeafCluster(-0.55f, 5.95f, 1.35f, 1.10f, 0.85f, 0.90f, 2);
        drawLeafCluster(0.65f, 5.85f, -1.25f, 1.15f, 0.85f, 0.95f, 1);
    } else if (type == 2) {
        // Taller, compact tree.
        drawLeafCluster(0, 5.9f, 0, 1.85f, 1.50f, 1.75f, 0);
        drawLeafCluster(-0.95f, 5.55f, 0.35f, 1.15f, 1.05f, 1.10f, 1);
        drawLeafCluster(0.95f, 5.55f, -0.25f, 1.20f, 1.05f, 1.10f, 2);
        drawLeafCluster(0, 7.05f, 0, 1.25f, 1.10f, 1.25f, 3);
    } else {
        // Wide umbrella-shaped foliage.
        drawLeafCluster(0, 4.9f, 0, 2.65f, 1.10f, 2.50f, 0);
        drawLeafCluster(-1.55f, 4.75f, 0.15f, 1.25f, 0.90f, 1.30f, 1);
        drawLeafCluster(1.55f, 4.75f, -0.15f, 1.30f, 0.95f, 1.25f, 2);
        drawLeafCluster(0, 5.85f, 0, 1.55f, 0.95f, 1.55f, 3);
        drawLeafCluster(0, 4.65f, 1.55f, 1.15f, 0.85f, 0.90f, 2);
    }

    // Small outer leaf puffs break up the smooth sphere-like silhouette.
    for (int i = 0; i < 10; i++) {
        float angle = i * 36.0f * 3.14159265f / 180.0f;
        float radius = (type == 3) ? 2.0f : 1.65f;
        float yy = 5.0f + 0.35f * sinf(angle * 2.0f);
        drawLeafCluster(cosf(angle) * radius, yy, sinf(angle) * radius,
                        0.62f, 0.52f, 0.62f, i % 4);
    }
    glPopMatrix();
}

void drawFruit(float x,float y,float z,float sx,float sy,float sz,float red,float green,float blue) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glColor3f(red, green, blue);
    glutSolidSphere(1, 14, 12);
    glPopMatrix();
}

// One broad, natural mango leaf. The blade has a rounded middle and a
// tapered tip; it is a mesh (not a stretched sphere or a needle-like spike).
void drawMangoLeaf(float x, float y, float z, float heading,
                   float length, float halfWidth, float droop, int shade) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(heading, 0.0f, 1.0f, 0.0f);
    if (shade == 0) glColor3f(0.045f, 0.22f, 0.035f);
    else if (shade == 1) glColor3f(0.075f, 0.31f, 0.045f);
    else if (shade == 2) glColor3f(0.12f, 0.39f, 0.055f);
    else if (shade == 3) glColor3f(0.18f, 0.46f, 0.075f);
    else glColor3f(0.23f, 0.50f, 0.10f);

    // Leaf blade lies in the local X/Z plane and gently hangs at the tip.
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= 16; ++i) {
        float t = (float)i / 16.0f;
        float profile = powf(sinf(3.14159265f * t), 0.82f);
        float cx = length * t;
        float cy = -droop * t * t + 0.10f * sinf(3.14159265f * t);
        float w = halfWidth * profile;
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(cx, cy, -w);
        glVertex3f(cx, cy + 0.025f * profile, w);
    }
    glEnd();

    // Fine central vein, subtle enough not to look like a bright thorn.
    glDisable(GL_LIGHTING);
    glColor3f(0.43f, 0.56f, 0.20f);
    glLineWidth(1.0f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 12; ++i) {
        float t = (float)i / 12.0f;
        glVertex3f(length * t,
                   -droop * t * t + 0.11f * sinf(3.14159265f * t) + 0.012f,
                   0.0f);
    }
    glEnd();
    glEnable(GL_LIGHTING);
    glPopMatrix();
}

void drawFruitTree(float x, float z, float scale, int type) {
    (void)type;
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glScalef(scale, scale, scale);

    // Tall, gently tapered mango-tree trunk with a warm natural bark colour.
    glColor3f(0.39f, 0.29f, 0.21f);
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    glutSolidCone(0.31f, 4.9f, 20, 12);
    glPopMatrix();

    // Main woody limbs spread into the wide crown.
    drawBranch(-0.05f, 2.75f, 0.0f, -38.0f, 2.75f, 0.25f);
    drawBranch( 0.05f, 2.85f, 0.0f,  38.0f, 2.80f, 0.25f);
    drawBranch(-0.04f, 3.30f, 0.0f, -17.0f, 2.35f, 0.18f);
    drawBranch( 0.04f, 3.40f, 0.0f,  18.0f, 2.35f, 0.18f);
    drawBranch( 0.00f, 3.75f, 0.0f,   0.0f, 1.85f, 0.16f);

    // Broad, uneven canopy foundation. These overlap into one organic crown;
    // the visible leaf meshes break up every smooth edge.
    drawLeafCluster( 0.00f, 6.10f,  0.00f, 2.45f, 1.05f, 2.05f, 0);
    drawLeafCluster(-1.55f,5.75f,  0.15f, 1.35f, 0.82f, 1.35f, 1);
    drawLeafCluster( 1.50f,5.82f, -0.18f, 1.42f, 0.86f, 1.32f, 2);
    drawLeafCluster(-0.65f,6.80f,  0.10f, 1.65f, 0.78f, 1.45f, 2);
    drawLeafCluster( 0.95f,6.62f,  0.75f, 1.35f, 0.76f, 1.10f, 3);
    drawLeafCluster(-1.05f,5.28f, -0.80f, 1.20f, 0.68f, 1.08f, 1);
    drawLeafCluster( 0.85f,5.30f,  0.95f, 1.20f, 0.70f, 1.00f, 2);

    // Hundreds of individually shaped broad lanceolate leaves. Their length
    // and width are balanced (no needle/spike look), with varied directions
    // and several green tones like the supplied mango-tree reference.
    for (int i = 0; i < 260; ++i) {
        float a = (float)i * 2.39996323f;
        float radial = 0.22f + 0.78f * (float)(i % 17) / 16.0f;
        float px = cosf(a) * 2.55f * radial;
        float pz = sinf(a) * 2.08f * radial;
        float py = 5.95f + 0.78f * sinf(a * 1.31f) + 0.28f * cosf(a * 0.63f);
        float heading = (float)((i * 47) % 360);
        float leafLength = 0.58f + 0.18f * (float)(i % 5) / 4.0f;
        float leafWidth = 0.105f + 0.035f * (float)(i % 4) / 3.0f;
        float leafDroop = 0.10f + 0.12f * (float)(i % 6) / 5.0f;
        drawMangoLeaf(px, py, pz, heading, leafLength, leafWidth,
                      leafDroop, i % 5);
    }

    // A second, outer layer creates the loose, natural silhouette seen in
    // mature mango trees instead of a round clipped ball.
    for (int i = 0; i < 92; ++i) {
        float a = (float)i * 2.39996323f + 0.45f;
        float radial = 0.72f + 0.28f * (float)(i % 7) / 6.0f;
        float px = cosf(a) * 2.62f * radial;
        float pz = sinf(a) * 2.12f * radial;
        float py = 5.72f + 0.72f * sinf(a * 1.57f);
        drawMangoLeaf(px, py, pz, (float)((i * 61) % 360),
                      0.68f, 0.15f, 0.18f, (i + 2) % 5);
    }

    // Plump oval mangoes hang beneath the foliage on short fine stems.
    const float mangoes[][4] = {
        {-1.90f,5.18f, 0.92f,0.10f}, {-1.42f,4.98f, 1.52f,0.25f},
        {-0.78f,5.55f, 1.92f,0.18f}, {-0.12f,4.92f, 2.02f,0.35f},
        { 0.62f,5.30f, 1.85f,0.28f}, { 1.38f,5.02f, 1.48f,0.20f},
        { 1.92f,5.48f, 0.70f,0.12f}, {-1.62f,6.02f, 0.48f,0.18f},
        {-0.88f,6.38f, 1.02f,0.32f}, { 0.32f,6.45f, 1.12f,0.22f},
        { 1.22f,6.08f, 0.82f,0.30f}, {-1.98f,4.88f,-0.22f,0.25f},
        { 0.92f,4.78f,-1.28f,0.15f}, {-0.38f,5.02f,-1.70f,0.28f}
    };
    for (int i = 0; i < 14; ++i) {
        float ripe = mangoes[i][3];
        glDisable(GL_LIGHTING);
        glColor3f(0.20f, 0.29f, 0.07f);
        glBegin(GL_LINES);
        glVertex3f(mangoes[i][0], mangoes[i][1] + 0.23f, mangoes[i][2]);
        glVertex3f(mangoes[i][0] + 0.015f, mangoes[i][1] + 0.38f, mangoes[i][2]);
        glEnd();
        glEnable(GL_LIGHTING);
        float red = 0.66f + 0.25f * ripe;
        float green = 0.48f + 0.12f * (1.0f - ripe);
        // Slightly asymmetric oval gives the familiar mango shape.
        drawFruit(mangoes[i][0], mangoes[i][1], mangoes[i][2],
                  0.20f, 0.29f, 0.17f, red, green, 0.075f);
    }
    glPopMatrix();
}

// Banana leaf: a broad, gently folded blade with a visible central rib.
// The leaf is built as a curved mesh rather than a sphere so it reads as a banana leaf.
void drawBananaLeaf(float angleDeg, float length, float halfWidth, float lift, float droop, int shade) {
    const float PI = 3.14159265f;
    float a = angleDeg * PI / 180.0f;
    float dx = cosf(a), dz = sinf(a);
    float px = -dz, pz = dx;
    float baseY = 5.15f;
    if (shade == 0) glColor3f(0.10f, 0.38f, 0.06f);
    else if (shade == 1) glColor3f(0.16f, 0.50f, 0.07f);
    else if (shade == 2) glColor3f(0.24f, 0.58f, 0.09f);
    else glColor3f(0.30f, 0.62f, 0.11f);

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 24; ++i) {
        float t = (float)i / 24.0f;
        float profile = powf(sinf(PI * t), 0.78f);
        float centerY = baseY + lift * t - droop * t * t + 0.18f * sinf(PI * t);
        float w = halfWidth * profile;
        for (int side = -1; side <= 1; side += 2) {
            float across = (float)side;
            float edgeY = centerY - 0.10f * profile * fabsf(across);
            float ridge = 0.075f * profile * (1.0f - fabsf(across));
            float x = dx * length * t + px * w * across;
            float z = dz * length * t + pz * w * across;
            glColor3f((shade == 0 ? 0.09f : 0.13f) + ridge,
                      (shade == 0 ? 0.34f : 0.43f) + ridge * 1.4f,
                      0.045f + ridge * 0.3f);
            glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(x, edgeY + ridge, z);
        }
    }
    glEnd();

    // Yellow-green midrib makes the leaf structure visible from a distance.
    glDisable(GL_LIGHTING);
    glColor3f(0.62f, 0.70f, 0.18f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 20; ++i) {
        float t = (float)i / 20.0f;
        float y = baseY + lift * t - droop * t * t + 0.255f * sinf(PI * t);
        glVertex3f(dx * length * t, y, dz * length * t);
    }
    glEnd();
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

void drawBanana(float x, float y, float z, float scale, float angle) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(angle, 0.0f, 0.0f, 1.0f);
    glColor3f(0.96f, 0.78f, 0.08f);
    glPushMatrix();
    glTranslatef(0.0f, -0.18f * scale, 0.0f);
    glScalef(0.115f * scale, 0.34f * scale, 0.12f * scale);
    glutSolidSphere(1.0f, 14, 12);
    glPopMatrix();
    // Dark tips give each banana a recognizable curved-fruit silhouette.
    glDisable(GL_LIGHTING);
    glColor3f(0.28f, 0.20f, 0.06f);
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.13f * scale, 0.0f);
    glVertex3f(0.0f, 0.22f * scale, 0.0f);
    glVertex3f(0.0f, -0.49f * scale, 0.0f);
    glVertex3f(0.02f * scale, -0.55f * scale, 0.0f);
    glEnd();
    glEnable(GL_LIGHTING);
    glPopMatrix();
}

void drawBananaTree(float x, float z, float scale) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glScalef(scale, scale, scale);

    // Layered fibrous pseudostem, wider at the base and narrower near the crown.
    glColor3f(0.43f, 0.31f, 0.12f);
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    glutSolidCone(0.48f, 5.25f, 20, 8);
    glPopMatrix();
    glColor3f(0.22f, 0.43f, 0.12f);
    glPushMatrix();
    glTranslatef(0.0f, 2.55f, 0.0f);
    glScalef(0.42f, 2.45f, 0.42f);
    glutSolidSphere(1.0f, 16, 12);
    glPopMatrix();

    // Brown dry leaf sheaths around the lower pseudostem.
    for (int i = 0; i < 5; ++i) {
        float a = i * 72.0f * 3.14159265f / 180.0f;
        glColor3f(0.43f + 0.025f * i, 0.27f, 0.10f);
        glBegin(GL_TRIANGLES);
        glVertex3f(0.30f * cosf(a), 0.45f + i * 0.38f, 0.30f * sinf(a));
        glVertex3f(0.52f * cosf(a + 0.30f), 0.15f + i * 0.38f, 0.52f * sinf(a + 0.30f));
        glVertex3f(0.16f * cosf(a), 1.05f + i * 0.38f, 0.16f * sinf(a));
        glEnd();
    }

    // Broad, individually modeled leaves radiating from the crown.
    const float leafAngles[9] = {-165.0f, -130.0f, -95.0f, -58.0f, -20.0f,
                                  18.0f, 55.0f, 95.0f, 145.0f};
    const float leafLengths[9] = {3.6f, 4.0f, 4.5f, 4.6f, 4.1f, 4.5f, 4.2f, 3.9f, 3.7f};
    for (int i = 0; i < 9; ++i) {
        float lift = (i == 2 || i == 7) ? 1.0f : 0.30f;
        float droop = (i == 2 || i == 7) ? 0.25f : 1.15f + 0.12f * (i % 3);
        drawBananaLeaf(leafAngles[i], leafLengths[i], 0.48f, lift, droop, i % 4);
    }

    // Hanging banana hand at the front of the plant, attached to a curved stalk.
    glDisable(GL_LIGHTING);
    glColor3f(0.30f, 0.47f, 0.10f);
    glLineWidth(4.0f);
    glBegin(GL_LINE_STRIP);
    glVertex3f(0.0f, 5.05f, 0.05f);
    glVertex3f(0.18f, 4.65f, 0.35f);
    glVertex3f(0.28f, 4.15f, 0.60f);
    glEnd();
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);

    // Two visible tiers of bananas, with a small purple flower bud below.
    for (int row = 0; row < 2; ++row) {
        float yy = 3.75f - row * 0.48f;
        int count = (row == 0) ? 6 : 5;
        for (int i = 0; i < count; ++i) {
            float xx = (i - (count - 1) * 0.5f) * 0.19f;
            float zz = 0.62f + 0.08f * (1.0f - fabsf(i - (count - 1) * 0.5f));
            drawBanana(xx, yy, zz, 1.0f, (i - (count - 1) * 0.5f) * 10.0f);
        }
    }
    glColor3f(0.30f, 0.10f, 0.18f);
    glPushMatrix();
    glTranslatef(0.28f, 2.62f, 0.66f);
    glScalef(0.22f, 0.36f, 0.22f);
    glutSolidSphere(1.0f, 14, 12);
    glPopMatrix();

    glPopMatrix();
}

void drawBoat(float x,float z) {
    glPushMatrix(); glTranslatef(x,0.4f+sin(timeVal)*0.1f,z); glRotatef(90,0,1,0);
    glColor3f(0.45f,0.25f,0.1f);
    glBegin(GL_QUADS);
    glVertex3f(-3.5f,0,1); glVertex3f(3.5f,0,1); glVertex3f(3.5f,0,-1); glVertex3f(-3.5f,0,-1);
    glEnd();
    glBegin(GL_QUADS);
    glVertex3f(3.5f,0,1); glVertex3f(3.5f,0,-1); glVertex3f(5,0.8f,-0.5f); glVertex3f(5,0.8f,0.5f);
    glVertex3f(-3.5f,0,1); glVertex3f(-3.5f,0,-1); glVertex3f(-5,0.8f,-0.5f); glVertex3f(-5,0.8f,0.5f);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex3f(3.5f,0,1); glVertex3f(5,0.8f,0.5f); glVertex3f(4,1.2f,0.8f);
    glVertex3f(3.5f,0,-1); glVertex3f(5,0.8f,-0.5f); glVertex3f(4,1.2f,-0.8f);
    glVertex3f(-3.5f,0,1); glVertex3f(-5,0.8f,0.5f); glVertex3f(-4,1.2f,0.8f);
    glVertex3f(-3.5f,0,-1); glVertex3f(-5,0.8f,-0.5f); glVertex3f(-4,1.2f,-0.8f);
    glEnd();
    glBegin(GL_QUADS);
    glVertex3f(-3.5f,0,1); glVertex3f(3.5f,0,1); glVertex3f(4,1.2f,0.8f); glVertex3f(-4,1.2f,0.8f);
    glVertex3f(-3.5f,0,-1); glVertex3f(3.5f,0,-1); glVertex3f(4,1.2f,-0.8f); glVertex3f(-4,1.2f,-0.8f);
    glEnd();
    glColor3f(0.3f,0.2f,0.1f);
    glPushMatrix(); glTranslatef(0,3,0); glScalef(0.1f,6,0.1f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(0,1.5f,0.1f); glRotatef(sin(timeVal*3)*20,0,0,1); glColor3f(0.9f,0.2f,0.2f);
    glBegin(GL_TRIANGLES);
    glVertex3f(0.05f,0,0); glVertex3f(0.05f,3.5f,0); glVertex3f(2,1,0);
    glColor3f(0.7f,0.1f,0.1f);
    glVertex3f(0.05f,0,0); glVertex3f(0.05f,3.5f,0); glVertex3f(-0.5f,1,0);
    glEnd(); glPopMatrix();
    glColor3f(0.8f,0.7f,0.6f); glLineWidth(1.5f);
    glBegin(GL_LINES); glVertex3f(0,4.5f,0); glVertex3f(2,3,0); glEnd();
    glPushMatrix(); glTranslatef(0.5f,1,0); glColor3f(0.8f,0.6f,0.4f); glutSolidSphere(0.4f,10,10);
    glTranslatef(0,-1,0); glColor3f(0.9f,0.9f,0.9f); glScalef(0.8f,1,0.6f); glutSolidCube(1); glPopMatrix();
    glColor3f(0.3f,0.2f,0.1f);
    glPushMatrix(); glTranslatef(0,1,1.5f); glRotatef(sin(timeVal*2.5f)*30,1,0,0);
    glBegin(GL_LINES); glVertex3f(0,0,0); glVertex3f(0,-2,1); glEnd(); glPopMatrix();
    glPopMatrix();
}

void drawFarmer(float x,float z) {
    glPushMatrix(); glTranslatef(x,0,z); float a=sin(timeVal*4)*25;
    glColor3f(0.8f,0.6f,0.4f); glPushMatrix(); glTranslatef(0,2,0); glutSolidSphere(0.3,10,10); glPopMatrix();
    glColor3f(0.9f,0.8f,0.2f); glPushMatrix(); glTranslatef(0,2.2f,0); glScalef(1.2f,0.2f,1.2f); glutSolidCube(1); glPopMatrix();
    glColor3f(0.9f,0.9f,0.9f); glPushMatrix(); glTranslatef(0,1.4f,0); glScalef(0.7f,0.8f,0.4f); glutSolidCube(1); glPopMatrix();
    glColor3f(0.2f,0.2f,0.5f); glPushMatrix(); glTranslatef(0,0.6f,0); glScalef(0.6f,0.6f,0.4f); glutSolidCube(1); glPopMatrix();
    glColor3f(0.8f,0.6f,0.4f);
    glPushMatrix(); glTranslatef(0.15f,0.2f,0); glRotatef(-a,1,0,0); glTranslatef(0,-0.1f,0); glScalef(0.2f,0.4f,0.2f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.15f,0.2f,0); glRotatef(a,1,0,0); glTranslatef(0,-0.1f,0); glScalef(0.2f,0.4f,0.2f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(0.4f,1.6f,0); glRotatef(-30,1,0,0); glScalef(0.15f,0.6f,0.15f); glutSolidCube(1); glPopMatrix();
    glColor3f(0.4f,0.2f,0); glPushMatrix(); glTranslatef(0.4f,0.8f,0.4f); glRotatef(-20,1,0,0); glScalef(0.05f,1.8f,0.05f); glutSolidCube(1); glPopMatrix();
    glColor3f(0.7f,0.7f,0.7f); glPushMatrix(); glTranslatef(0.4f,0,0.4f); glRotatef(-20,1,0,0); glScalef(0.2f,0.1f,0.05f); glutSolidCube(1); glPopMatrix();
    glPopMatrix();
}

void drawChild(float x,float z) {
    glPushMatrix(); glTranslatef(x,0,z); float a=sin(timeVal*8)*30;
    glColor3f(0.8f,0.6f,0.4f); glPushMatrix(); glTranslatef(0,1.2f,0); glutSolidSphere(0.25f,10,10); glPopMatrix();
    glColor3f(1,0.5f,0); glPushMatrix(); glTranslatef(0,0.8f,0); glScalef(0.5f,0.6f,0.3f); glutSolidCube(1); glPopMatrix();
    glColor3f(0.8f,0.6f,0.4f);
    glPushMatrix(); glTranslatef(0.1f,0.3f,0); glRotatef(-a,1,0,0); glTranslatef(0,-0.15f,0); glScalef(0.15f,0.3f,0.15f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.1f,0.3f,0); glRotatef(a,1,0,0); glTranslatef(0,-0.15f,0); glScalef(0.15f,0.3f,0.15f); glutSolidCube(1); glPopMatrix();
    glPopMatrix();
}

void drawPerson(float x,float z,float speedFactor) {
    glPushMatrix(); glTranslatef(x,0,z); float leg=sin(timeVal*5*speedFactor)*30,arm=sin(timeVal*5*speedFactor)*25;
    glPushMatrix(); glTranslatef(0,2.3f,0); glColor3f(0.8f,0.6f,0.4f); glutSolidSphere(0.3,10,10); glPopMatrix();
    glPushMatrix(); glTranslatef(0,1.5f,0); glColor3f(0.2f,0.4f,0.8f); glScalef(0.7f,0.9f,0.4f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(0.45f,1.8f,0); glRotatef(arm,1,0,0); glTranslatef(0,-0.4f,0); glColor3f(0.8f,0.6f,0.4f); glScalef(0.2f,0.8f,0.2f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.45f,1.8f,0); glRotatef(-arm,1,0,0); glTranslatef(0,-0.4f,0); glColor3f(0.8f,0.6f,0.4f); glScalef(0.2f,0.8f,0.2f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(0.2f,1,0); glRotatef(-leg,1,0,0); glTranslatef(0,-0.5f,0); glColor3f(0.9f,0.9f,0.9f); glScalef(0.25f,1,0.25f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.2f,1,0); glRotatef(leg,1,0,0); glTranslatef(0,-0.5f,0); glColor3f(0.9f,0.9f,0.9f); glScalef(0.25f,1,0.25f); glutSolidCube(1); glPopMatrix();
    glPopMatrix();
}

void drawCow(float x,float z) {
    glPushMatrix(); glTranslatef(x,0,z); glColor3f(0.4f,0.2f,0.1f);
    glPushMatrix(); glTranslatef(0,1.2f,0); glScalef(1.8f,1,0.8f); glutSolidCube(1); glPopMatrix();
    glColor3f(0.3f,0.15f,0.05f); glPushMatrix(); glTranslatef(1,1.5f,0); glutSolidSphere(0.5f,12,12); glPopMatrix();
    glColor3f(0.9f,0.9f,0.9f);
    glPushMatrix(); glTranslatef(1.2f,1.9f,0.3f); glRotatef(30,0,0,1); glScalef(0.1f,0.4f,0.1f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(1.2f,1.9f,-0.3f); glRotatef(30,0,0,1); glScalef(0.1f,0.4f,0.1f); glutSolidCube(1); glPopMatrix();
    glColor3f(0.3f,0.15f,0.05f);
    for(int i=-1;i<=1;i+=2) for(int j=-1;j<=1;j+=2){ glPushMatrix(); glTranslatef(i*0.6f,0.5f,j*0.3f); glScalef(0.2f,1,0.2f); glutSolidCube(1); glPopMatrix(); }
    glPopMatrix();
}

void drawGoat(float x,float z) {
    glPushMatrix(); glTranslatef(x,0,z); glColor3f(0.9f,0.9f,0.9f);
    glPushMatrix(); glTranslatef(0,0.8f,0); glScalef(1,0.6f,0.5f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(0.7f,1,0); glutSolidSphere(0.3f,10,10); glPopMatrix();
    glColor3f(0.1f,0.1f,0.1f);
    glPushMatrix(); glTranslatef(0.3f,1,0.2f); glutSolidSphere(0.15f,8,8); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.3f,1,0.2f); glutSolidSphere(0.15f,8,8); glPopMatrix();
    for(int i=-1;i<=1;i+=2) for(int j=-1;j<=1;j+=2){ glPushMatrix(); glTranslatef(i*0.3f,0.3f,j*0.2f); glScalef(0.1f,0.6f,0.1f); glutSolidCube(1); glPopMatrix(); }
    glPopMatrix();
}

void drawHen(float x,float z) {
    glPushMatrix(); glTranslatef(x,0,z); glColor3f(1,1,1);
    glPushMatrix(); glTranslatef(0,0.5f,0); glScalef(0.6f,0.6f,0.8f); glutSolidSphere(0.5f,10,10); glPopMatrix();
    glPushMatrix(); glTranslatef(0,0.9f,-0.2f); glutSolidSphere(0.25f,10,10); glPopMatrix();
    glColor3f(1,0,0); glPushMatrix(); glTranslatef(0,1.15f,-0.2f); glutSolidSphere(0.15f,8,8); glPopMatrix();
    glColor3f(1,0.8f,0);
    glPushMatrix(); glTranslatef(-0.15f,0.15f,0); glScalef(0.08f,0.3f,0.08f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(0.15f,0.15f,0); glScalef(0.08f,0.3f,0.08f); glutSolidCube(1); glPopMatrix();
    glPopMatrix();
}

void drawBird(float x,float y,float z,float wingAngle) {
    glPushMatrix(); glTranslatef(x,y,z); glColor3f(0.1f,0.1f,0.1f); glScalef(0.5f,0.5f,0.5f); glutSolidSphere(1,8,8);
    glPushMatrix(); glRotatef(wingAngle,0,0,1); glTranslatef(-1.5f,0,0); glScalef(2,0.1f,0.5f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glRotatef(-wingAngle,0,0,1); glTranslatef(1.5f,0,0); glScalef(2,0.1f,0.5f); glutSolidCube(1); glPopMatrix();
    glPopMatrix();
}

void drawCloud(float x,float y,float z) {
    glPushMatrix(); glTranslatef(x+sin(timeVal*0.1f)*20,y,z); glColor3f(1,1,1); glScalef(1.5f,0.6f,1);
    glutSolidSphere(2,10,10); glTranslatef(1.5f,0.3f,0.5f); glutSolidSphere(1.5,10,10);
    glTranslatef(-3,0,-1); glutSolidSphere(1.2,10,10); glPopMatrix();
}

void drawSunAndMoon() {
    glPushMatrix(); float angle=dayNightCycle*3.14159f;
    glTranslatef(cos(angle)*80,sin(angle)*60,-50);
    if(sceneMode!=6){ if(sceneMode==1) glColor3f(1,0.8f,0.5f); else if(sceneMode==2) glColor3f(1,1,0); else glColor3f(1,0.4f,0.1f); }
    else glColor3f(0.9f,0.9f,1);
    glutSolidSphere(3,20,20); glPopMatrix();
}

void drawStreetLight(float x,float z) {
    glPushMatrix(); glTranslatef(x,0,z); bool night=dayNightCycle>0.7f;
    glColor3f(0.2f,0.2f,0.2f);
    glBegin(GL_QUADS);
    glVertex3f(-0.1f,0,-0.1f); glVertex3f(0.1f,0,-0.1f); glVertex3f(0.1f,5,-0.1f); glVertex3f(-0.1f,5,-0.1f);
    glVertex3f(-0.1f,0,0.1f); glVertex3f(0.1f,0,0.1f); glVertex3f(0.1f,5,0.1f); glVertex3f(-0.1f,5,0.1f);
    glEnd();
    glPushMatrix(); glTranslatef(0,5,0);
    if(night){
        glEnable(GL_LIGHTING); setWindowGlow(true); glColor3f(1,0.78f,0.18f); glutSolidSphere(0.38f,20,20); setWindowGlow(false);
        glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
        glColor4f(1,0.72f,0.12f,0.22f); glutSolidSphere(0.72f,20,20); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glEnable(GL_LIGHTING);
    } else { setWindowGlow(false); glColor3f(0.3f,0.3f,0.3f); glutSolidSphere(0.3f,10,10); }
    glPopMatrix(); glPopMatrix();
}

void drawRain() {
    if(!isRaining) return;
    glDisable(GL_LIGHTING); glColor3f(0.6f,0.7f,0.9f); glLineWidth(1.5f); glBegin(GL_LINES);
    for(int i=0;i<1000;i++){ glVertex3f(rainPositions[i][0],rainPositions[i][1],rainPositions[i][2]); glVertex3f(rainPositions[i][0],rainPositions[i][1]-1.5f,rainPositions[i][2]); rainPositions[i][1]-=0.5f; if(rainPositions[i][1]<0) rainPositions[i][1]=40; }
    glEnd(); glEnable(GL_LIGHTING);
}

void drawWoman(float x,float z) {
    glPushMatrix(); glTranslatef(x,0,z); float a=sin(timeVal*4)*15;
    glColor3f(0.8f,0.1f,0.1f); glPushMatrix(); glTranslatef(0,1.2f,0); glScalef(0.8f,1.2f,0.5f); glutSolidCube(1); glPopMatrix();
    glColor3f(0.8f,0.6f,0.4f); glPushMatrix(); glTranslatef(0,2,0); glutSolidSphere(0.3,10,10); glPopMatrix();
    glColor3f(0.05f,0.05f,0.05f); glPushMatrix(); glTranslatef(0,2,-0.1f); glScalef(0.35f,0.5f,0.35f); glutSolidSphere(1,10,10); glPopMatrix();
    glPushMatrix(); glTranslatef(0,1.5f,-0.2f); glScalef(0.4f,0.6f,0.2f); glutSolidCube(1); glPopMatrix();
    glColor3f(0.8f,0.6f,0.4f);
    glPushMatrix(); glTranslatef(0.15f,0.3f,0); glRotatef(-a,1,0,0); glTranslatef(0,-0.2f,0); glScalef(0.2f,0.6f,0.2f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.15f,0.3f,0); glRotatef(a,1,0,0); glTranslatef(0,-0.2f,0); glScalef(0.2f,0.6f,0.2f); glutSolidCube(1); glPopMatrix();
    glPopMatrix();
}

void drawGirl(float x,float z) {
    glPushMatrix(); glTranslatef(x,0,z); glColor3f(0.2f,0.5f,0.9f);
    glPushMatrix(); glTranslatef(0,0.8f,0); glScalef(0.5f,0.6f,0.3f); glutSolidCube(1); glPopMatrix();
    glColor3f(0.8f,0.6f,0.4f); glPushMatrix(); glTranslatef(0,1.2f,0); glutSolidSphere(0.25f,10,10); glPopMatrix();
    glColor3f(0.05f,0.05f,0.05f);
    glPushMatrix(); glTranslatef(-0.2f,1.1f,-0.1f); glScalef(0.08f,0.4f,0.08f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(0.2f,1.1f,-0.1f); glScalef(0.08f,0.4f,0.08f); glutSolidCube(1); glPopMatrix();
    glPopMatrix();
}

void drawShopkeeper(float x,float z) {
    glPushMatrix(); glTranslatef(x,0,z); glColor3f(0.8f,0.6f,0.4f);
    glPushMatrix(); glTranslatef(0,2.3f,0); glutSolidSphere(0.3,10,10); glPopMatrix();
    glColor3f(1,0.8f,0); glPushMatrix(); glTranslatef(0,1.5f,0); glScalef(0.7f,0.9f,0.4f); glutSolidCube(1); glPopMatrix();
    glColor3f(0.9f,0.9f,0.9f);
    glPushMatrix(); glTranslatef(0.2f,1,0); glScalef(0.25f,1,0.25f); glutSolidCube(1); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.2f,1,0); glScalef(0.25f,1,0.25f); glutSolidCube(1); glPopMatrix();
    glPopMatrix();
}

void drawRiverWaves() {
    glDisable(GL_LIGHTING); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); glLineWidth(1.8f);
    for(int row=0;row<20;row++){
        float baseZ=-96+row*10,phase=row*0.55f;
        if(row%2==0) glColor4f(0.65f,0.85f,1,0.75f); else glColor4f(0.25f,0.55f,0.9f,0.65f);
        glBegin(GL_LINE_STRIP);
        for(int i=0;i<=64;i++){ float x=35+i; float wave=sin(x*0.22f+timeVal*2.2f+phase)*0.10f+sin(x*0.10f-timeVal*1.4f+phase)*0.05f; float z=baseZ+sin(x*0.12f+timeVal*1.3f+phase)*0.45f; glVertex3f(x,0.12f+wave,z); }
        glEnd();
    }
    glLineWidth(1.2f); glColor4f(0.85f,0.95f,1,0.55f);
    for(int row=0;row<14;row++){
        float startX=38+(row%4)*3,z=-88+row*13;
        glBegin(GL_LINE_STRIP);
        for(int i=0;i<12;i++){ float x=startX+i*1.1f,wave=sin(x*0.25f+timeVal*2.5f+row)*0.07f,movedZ=z+sin(timeVal*1.5f+row)*0.5f; glVertex3f(x,0.15f+wave,movedZ); }
        glEnd();
    }
    glLineWidth(1); glEnable(GL_LIGHTING);
}

// --- Natural mountain range on the LEFT side ---
float mountainHeight(float z, float x) {
    float ridge = 0.0f;
    ridge += 17.0f * expf(-powf((z + 68.0f) / 19.0f, 2.0f));
    ridge += 22.0f * expf(-powf((z + 28.0f) / 23.0f, 2.0f));
    ridge += 18.0f * expf(-powf((z - 17.0f) / 20.0f, 2.0f));
    ridge += 24.0f * expf(-powf((z - 59.0f) / 24.0f, 2.0f));
    ridge += 13.0f * expf(-powf((z - 91.0f) / 17.0f, 2.0f));
    float crossSection = expf(-powf((x + 83.0f) / 15.0f, 2.0f));
    float irregular = 1.0f + 0.10f * sinf(z * 0.19f) + 0.06f * sinf(z * 0.43f + 1.2f) + 0.04f * cosf(x * 0.31f + z * 0.12f);
    float foothill = 2.0f * expf(-powf((x + 66.0f) / 10.0f, 2.0f)) * (0.7f + 0.3f * sinf(z * 0.16f));
    return 0.45f + ridge * crossSection * irregular + foothill;
}

void drawMountainRange() {
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    const int zSteps = 100, xSteps = 24;
    const float zStart = -110.0f, zEnd = 110.0f, xStart = -105.0f, xEnd = -57.0f;
    for (int zi = 0; zi < zSteps; zi++) {
        float z1 = zStart + (zEnd - zStart) * zi / zSteps;
        float z2 = zStart + (zEnd - zStart) * (zi + 1) / zSteps;
        glBegin(GL_TRIANGLE_STRIP);
        for (int xi = 0; xi <= xSteps; xi++) {
            float x = xStart + (xEnd - xStart) * xi / xSteps;
            float h1 = mountainHeight(z1, x), h2 = mountainHeight(z2, x);
            float shade1 = 0.82f + 0.12f * sinf(z1 * 0.22f + x * 0.13f);
            float shade2 = 0.82f + 0.12f * sinf(z2 * 0.22f + x * 0.13f);
            float slopeShade1 = 0.88f + 0.12f * (x - xStart) / (xEnd - xStart);
            float slopeShade2 = 0.88f + 0.12f * (x - xStart) / (xEnd - xStart);
            glColor3f(0.10f * shade1 * slopeShade1, 0.31f * shade1 * slopeShade1, 0.10f * shade1 * slopeShade1);
            glVertex3f(x, h1, z1);
            glColor3f(0.12f * shade2 * slopeShade2, 0.35f * shade2 * slopeShade2, 0.11f * shade2 * slopeShade2);
            glVertex3f(x, h2, z2);
        }
        glEnd();
    }
    glColor3f(0.10f, 0.27f, 0.08f);
    glBegin(GL_QUADS);
    glVertex3f(-105.0f, 0.48f, -110.0f); glVertex3f(-57.0f, 0.48f, -110.0f);
    glVertex3f(-57.0f, 0.48f, 110.0f); glVertex3f(-105.0f, 0.48f, 110.0f);
    glEnd();
    glEnable(GL_LIGHTING);
}

void display() {
    if(sceneMode==1) glClearColor(0.72f,0.82f,0.88f,1);
    else if(sceneMode==2) glClearColor(0.35f,0.68f,1,1);
    else if(sceneMode==3) glClearColor(0.42f,0.48f,0.56f,1);
    else if(sceneMode==4) glClearColor(0.28f,0.36f,0.45f,1);
    else if(sceneMode==5) glClearColor(0.8f,0.35f,0.18f,1);
    else glClearColor(0.02f,0.02f,0.1f,1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); glLoadIdentity();
    float ry=yaw*3.14159265f/180, rp=pitch*3.14159265f/180;
    float lookX=cameraX+cos(ry)*cos(rp),lookY=cameraY+sin(rp),lookZ=cameraZ+sin(ry)*cos(rp);
    if(topView) gluLookAt(0,170,0,0,0,0,0,0,-1);
    else gluLookAt(cameraX,cameraY,cameraZ,lookX,lookY,lookZ,0,1,0);
    setupLighting(); setupMorningFog();
    glColor3f(dayNightCycle>0.7f?0.05f:0.3f,dayNightCycle>0.7f?0.2f:0.7f,dayNightCycle>0.7f?0.05f:0.2f);
    glNormal3f(0,1,0); glBegin(GL_QUADS);
    glVertex3f(-100,0,-100); glVertex3f(100,0,-100); glVertex3f(100,0,100); glVertex3f(-100,0,100); glEnd();
    glColor3f(0.1f,0.3f,0.7f); glNormal3f(0,1,0); glBegin(GL_QUADS);
    glVertex3f(34,0.05f,-100); glVertex3f(100,0.05f,-100); glVertex3f(100,0.05f,100); glVertex3f(34,0.05f,100); glEnd();
    drawMountainRange(); drawRiverWaves();
    glColor3f(0.4f,0.3f,0.2f); glNormal3f(0,1,0); glBegin(GL_QUADS);
    glVertex3f(-5,0.1f,-100); glVertex3f(5,0.1f,-100); glVertex3f(5,0.1f,100); glVertex3f(-5,0.1f,100); glEnd();
    drawYard(-22,10); drawYard(-28,-28); drawYard(18,-35);
    drawYard(-42,-58); drawYard(-40,76);
    drawMudHouse(-22,10); drawTinHouse(-28,-28); drawMudHouse(20,-35); drawTinHouse(-35,48); drawMudHouse(18,62);
    // Two traditional berar (woven-bamboo) homes added to separate village yards.
    drawBerarHouse(-42,-58); drawBerarHouse(-40,76);
    drawBambooFence(-15.5f,4,-15.5f,16); drawBambooFence(-21.5f,-34,-21.5f,-22);
    drawBambooFence(14,-41,14,-29); drawBambooFence(-29,42,-29,54); drawBambooFence(12,56,12,68);
    drawBambooFence(-48,-64,-36,-64); drawBambooFence(-48,70,-36,70);
    // Trees are deliberately spread across separate grassy areas, not grouped
    // together. Keep clear of the river (x >= 34), central road (x ~= 0),
    // house yards and market area.
    // Ordinary shade trees: far west, north, south and eastern grass patches.
    drawTree(-46.0f,-86.0f,1.55f,1);
    drawTree(-48.0f,  2.0f,1.25f,2);
    drawTree(-46.0f, 86.0f,1.35f,1);
    drawTree( 27.0f, 88.0f,1.30f,3);
    drawTree(-18.0f,-86.0f,1.35f,3);
    drawTree( 27.0f, -8.0f,1.15f,1);

    // Mango/fruit trees placed in open grass clearings, away from the hill.
    drawFruitTree(-47.0f, 62.0f,1.18f,1);
    drawFruitTree(-45.0f,-22.0f,1.08f,2);
    drawFruitTree(-24.0f,-88.0f,1.00f,3);
    drawFruitTree( 25.0f, 35.0f,1.02f,4);
    drawFruitTree(-18.0f, 88.0f,0.95f,5);
    drawFruitTree(-46.0f,-65.0f,1.00f,6);

    // Larger banana plants, spread through separate grassy clearings.
    // All trunks remain east of the mountain and west of the river bank.
    drawBananaTree(-46.0f,-42.0f,1.18f);
    drawBananaTree(-30.0f, 82.0f,1.15f);
    drawBananaTree( 18.0f,-88.0f,1.18f);
    drawBananaTree(-18.0f,-72.0f,1.12f);
    drawBananaTree( 18.0f, 82.0f,1.12f);
    drawMarket(22,-58); drawMarket(30,-53); drawShopkeeper(22,-60); drawShopkeeper(28,-55);
    drawPerson(25,-48,0.8f); drawPerson(32,-62,0.9f);
    drawCow(18,12); drawCow(24,30); drawGoat(15,20); drawGoat(19,23);
    drawHen(12,8); drawHen(15,6); drawHen(18,8);
    drawStreetLight(-8,-40); drawStreetLight(8,-5); drawStreetLight(-8,35); drawStreetLight(8,75);
    drawSunAndMoon();
    if(dayNightCycle>0.7f){
        glDisable(GL_LIGHTING); glColor3f(1,1,1); glPointSize(3); glBegin(GL_POINTS);
        for(int i=0;i<30;i++) glVertex3f(starPositions[i][0],starPositions[i][1],starPositions[i][2]);
        glEnd(); glEnable(GL_LIGHTING);
    }
    if(sceneMode!=6){
        glDisable(GL_LIGHTING);
        if(sceneMode==3||sceneMode==4){ drawCloud(10,20,-70); drawCloud(-40,25,-50); drawCloud(50,22,30); drawCloud(-65,28,20); drawCloud(65,25,-40); }
        else { drawCloud(10,20,-70); drawCloud(-40,25,-50); }
        glEnable(GL_LIGHTING);
    }
    float boatZ=-80+fmod(timeVal*1.5f,160); drawBoat(58,boatZ);
    float personZ=-80+fmod(timeVal*5,160);
    drawFarmer(-2,personZ-10); drawChild(4,personZ-20); drawWoman(0,personZ+20);
    drawGirl(-5,personZ+15); drawPerson(8,personZ-30,1);
    glDisable(GL_LIGHTING); float wingFlap=sin(timeVal*3)*40;
    for(int i=0;i<5;i++) drawBird(5+sin(timeVal*0.4f+i*0.5f)*30,15+sin(timeVal*0.8f+i)*2,-30+cos(timeVal*0.4f+i*0.5f)*30,wingFlap);
    glEnable(GL_LIGHTING); drawRain(); glutSwapBuffers();
}

void update(int value) { timeVal+=0.008f; glutPostRedisplay(); glutTimerFunc(16,update,0); }

void keyboard(unsigned char key,int x,int y) {
    float speed=0.4f,ry=yaw*3.14159265f/180;
    if(key=='w'||key=='W'){cameraX+=cos(ry)*speed;cameraZ+=sin(ry)*speed;}
    if(key=='s'||key=='S'){cameraX-=cos(ry)*speed;cameraZ-=sin(ry)*speed;}
    if(key=='a'||key=='A'){cameraX+=sin(ry)*speed;cameraZ-=cos(ry)*speed;}
    if(key=='d'||key=='D'){cameraX-=sin(ry)*speed;cameraZ+=cos(ry)*speed;}
    if(key>='1'&&key<='6') setScene(key-'0');
    if(key=='t'||key=='T') topView=!topView;
    if(key==' ') { isRaining=!isRaining; }
    glutPostRedisplay();
}

void mouse(int x,int y) {
    if(lastMouseX==-1){lastMouseX=x;lastMouseY=y;return;}
    float sensitivity=0.3f; yaw+=(x-lastMouseX)*sensitivity; pitch-=(y-lastMouseY)*sensitivity;
    if(pitch>89) pitch=89;
    if(pitch<-89) pitch=-89;
    lastMouseX=x;lastMouseY=y;glutPostRedisplay();
}

void init() {
    glEnable(GL_DEPTH_TEST); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_COLOR_MATERIAL);
    initRain(); initStars(); setScene(1);
}

int main(int argc,char** argv) {
    glutInit(&argc,argv); glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH);
    glutInitWindowSize(1000,700); glutCreateWindow("GramBangla - Beautiful Village");
    init(); glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(70.0,1.4,0.1,500.0); glMatrixMode(GL_MODELVIEW);
    glutDisplayFunc(display); glutKeyboardFunc(keyboard);
    glutPassiveMotionFunc(mouse); glutMotionFunc(mouse);
    glutSetCursor(GLUT_CURSOR_INHERIT); glutTimerFunc(16,update,0);
    glutMainLoop(); return 0;
}
