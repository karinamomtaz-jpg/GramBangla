#include <GL/glut.h>
#include <math.h>
#include <stdlib.h>

float cameraX = 0.0f, cameraY = 4.5f, cameraZ = 20.0f; 
float yaw = -90.0f, pitch = -10.0f;
int lastMouseX = -1, lastMouseY = -1;
float timeVal = 0.0f;
float dayNightCycle = 0.2f; 
bool isRaining = false;
float rainPositions[1000][3]; 
float starPositions[30][3];
float flowerPositions[60][3]; 
float grassPositions[300][3];
int totalFlowers = 60; 
int totalGrass = 250;

void initRain() {
    for(int i=0; i<1000; i++) {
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

void initFlowers() {
    for (int i = 0; i < totalFlowers; i++) {
        float x, z;
        if (i % 4 == 0) {
            x = -8.0f - (rand() % 4); 
            z = (rand() % 160) - 80;
        } else if (i % 4 == 1) {
            x = 8.0f + (rand() % 4);  
            z = (rand() % 160) - 80;
        } else if (i % 4 == 2) {
            x = -20.0f - (rand() % 10);   
            z = (rand() % 60) - 30;
        } else {
            x = 20.0f + (rand() % 10);   
            z = (rand() % 60) - 30;
        }
        flowerPositions[i][0] = x;
        flowerPositions[i][1] = z;
        flowerPositions[i][2] = (rand() % 3); 
    }
}

void initGrass() {
    for (int i = 0; i < totalGrass; i++) {
        float x = (rand() % 160) - 80;
        float z = (rand() % 160) - 80;
        if (x < -30) x += 50; 
        if (x > -8 && x < 8) x += 15; 
        grassPositions[i][0] = x;
        grassPositions[i][1] = z;
    }
}

void setupLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    GLfloat lightPos[] = { 30.0f, 50.0f, 30.0f, 1.0f };
    GLfloat lightDiffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat lightAmbient[] = { 0.6f, 0.6f, 0.6f, 1.0f };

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
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
}

void drawHouse(float x, float z, float r, float g, float b) {
    glPushMatrix();
    glTranslatef(x, 0, z);
    glColor3f(0.4f, 0.3f, 0.2f); 
    glBegin(GL_QUADS);
    glVertex3f(-3.5f, 0, -4.5f); glVertex3f(3.5f, 0, -4.5f); glVertex3f(3.5f, 0.5f, -4.5f); glVertex3f(-3.5f, 0.5f, -4.5f);
    glEnd();
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
    glVertex3f(-3, 0, -3); glVertex3f(3, 0, -3); glVertex3f(3, 4, -3); glVertex3f(-3, 4, -3);
    glVertex3f(-3, 0, 3);  glVertex3f(3, 0, 3);  glVertex3f(3, 4, 3);  glVertex3f(-3, 4, 3);
    glVertex3f(-3, 0, 3);  glVertex3f(-3, 0, -3); glVertex3f(-3, 4, -3); glVertex3f(-3, 4, 3);
    glVertex3f(3, 0, 3);   glVertex3f(3, 0, -3);  glVertex3f(3, 4, -3);  glVertex3f(3, 4, 3);
    glEnd();
    glColor3f(0.3f, 0.15f, 0.05f);
    glBegin(GL_QUADS);
    glVertex3f(-1, 0, -3.05); glVertex3f(1, 0, -3.05); glVertex3f(1, 2.5, -3.05); glVertex3f(-1, 2.5, -3.05);
    glEnd();
    if (dayNightCycle > 0.7f) glColor3f(1.0f, 0.9f, 0.3f); 
    else glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_QUADS);
    glVertex3f(-2.5, 1.5, -3.05); glVertex3f(-1.5, 1.5, -3.05); glVertex3f(-1.5, 2.5, -3.05); glVertex3f(-2.5, 2.5, -3.05);
    glVertex3f(1.5, 1.5, -3.05); glVertex3f(2.5, 1.5, -3.05); glVertex3f(2.5, 2.5, -3.05); glVertex3f(1.5, 2.5, -3.05);
    glEnd();
    glColor3f(0.6f, 0.3f, 0.2f);
    glBegin(GL_TRIANGLES);
    glVertex3f(-3.2, 4, -3.2); glVertex3f(3.2, 4, -3.2); glVertex3f(0, 5.5, 0);
    glVertex3f(-3.2, 4, 3.2);  glVertex3f(3.2, 4, 3.2);  glVertex3f(0, 5.5, 0);
    glVertex3f(-3.2, 4, -3.2); glVertex3f(-3.2, 4, 3.2); glVertex3f(0, 5.5, 0);
    glVertex3f(3.2, 4, -3.2);  glVertex3f(3.2, 4, 3.2);  glVertex3f(0, 5.5, 0);
    glEnd();
    glPopMatrix();
}

void drawGrass() {
    glDisable(GL_LIGHTING); 
    glColor3f(0.1f, 0.6f, 0.1f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    for(int i = 0; i < totalGrass; i++) {
        float x = grassPositions[i][0];
        float z = grassPositions[i][1];
        float sway = sin(timeVal * 0.5f + i) * 0.1f; 
        // ঘাসের উচ্চতা কমিয়ে 0.5f করা হয়েছে
        glVertex3f(x, 0, z);
        glVertex3f(x + sway, 0.5f, z); 
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

// ফুল আঁকার নতুন ফাংশন (সিলিন্ডার ডাঁটা ও গোল পাপড়ি)
void drawFlowers() {
    glDisable(GL_LIGHTING); 
    for(int i = 0; i < totalFlowers; i++) {
        float x = flowerPositions[i][0];
        float z = flowerPositions[i][1];
        int type = flowerPositions[i][2];
        float r, g, b;
        if(type == 0) { r = 1.0f; g = 0.2f; b = 0.5f; } 
        else if(type == 1) { r = 1.0f; g = 0.8f; b = 0.0f; } 
        else { r = 0.8f; g = 0.0f; b = 0.8f; } 

        glPushMatrix();
        glTranslatef(x, 0, z);
        float sway = sin(timeVal * 0.2f + i) * 3.0f; 
        glRotatef(sway, 1, 0, 0);
        
        // ফুলের ডাঁটা (সরু সিলিন্ডার)
        glColor3f(0.1f, 0.5f, 0.1f);
        glPushMatrix();
        glTranslatef(0, 0.4f, 0); 
        glScalef(0.05f, 0.8f, 0.05f); 
        glutSolidCube(1.0f);
        glPopMatrix();
        
        // ফুলের পাপড়ি (গোলাকার)
        glTranslatef(0, 0.8f, 0);
        glColor3f(r, g, b);
        glutSolidSphere(0.25f, 12, 12);
        
        // ছোট হলুদ মাঝখান
        glColor3f(1.0f, 1.0f, 0.0f);
        glutSolidSphere(0.08f, 8, 8);
        
        glPopMatrix();
    }
    glEnable(GL_LIGHTING);
}

void drawTree(float x, float z, float scale, int type) {
    glPushMatrix();
    glTranslatef(x, 0, z);
    glScalef(scale, scale, scale);
    glColor3f(0.35f, 0.2f, 0.1f); 
    glBegin(GL_QUADS);
    glVertex3f(-0.4f, 0, -0.4f); glVertex3f(0.4f, 0, -0.4f); glVertex3f(0.4f, 4, -0.4f); glVertex3f(-0.4f, 4, -0.4f);
    glVertex3f(-0.4f, 0, 0.4f);  glVertex3f(0.4f, 0, 0.4f);  glVertex3f(0.4f, 4, 0.4f);  glVertex3f(-0.4f, 4, 0.4f);
    glVertex3f(-0.4f, 0, 0.4f);  glVertex3f(-0.4f, 0, -0.4f); glVertex3f(-0.4f, 4, -0.4f); glVertex3f(-0.4f, 4, 0.4f);
    glVertex3f(0.4f, 0, 0.4f);   glVertex3f(0.4f, 0, -0.4f);  glVertex3f(0.4f, 4, -0.4f);  glVertex3f(0.4f, 4, 0.4f);
    glEnd();
    if (type == 1) {
        glTranslatef(0, 4.0f, 0);
        glColor3f(0.1f, 0.5f, 0.1f); glutSolidSphere(2.0, 16, 16);
        glTranslatef(0, 1.2f, 0); glColor3f(0.15f, 0.6f, 0.15f); glutSolidSphere(1.5, 16, 16);
        glTranslatef(0, 1.0f, 0); glColor3f(0.2f, 0.7f, 0.2f); glutSolidSphere(1.0, 16, 16);
    } else if (type == 2) {
        glTranslatef(0, 4.5f, 0); glColor3f(0.1f, 0.4f, 0.1f); glScalef(1.0f, 0.6f, 1.0f); glutSolidSphere(1.8, 12, 12);
        glTranslatef(0, 1.5f, 0); glScalef(0.8f, 0.8f, 0.8f); glutSolidSphere(1.5, 12, 12);
    } else {
        glTranslatef(0, 3.5f, 0); glColor3f(0.0f, 0.6f, 0.0f); glScalef(2.5f, 1.2f, 2.5f); glutSolidSphere(1.5, 16, 16);
    }
    glPopMatrix();
}

void drawBoat(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0.4f + sin(timeVal*1.0f)*0.1f, z); 
    glRotatef(90.0f, 0, 1, 0);
    glColor3f(0.45f, 0.25f, 0.1f);
    glBegin(GL_QUADS);
    glVertex3f(-3.5f, 0.0f, 1.0f); glVertex3f(3.5f, 0.0f, 1.0f); glVertex3f(3.5f, 0.0f, -1.0f); glVertex3f(-3.5f, 0.0f, -1.0f);
    glEnd();
    glBegin(GL_QUADS);
    glVertex3f(3.5f, 0.0f, 1.0f); glVertex3f(3.5f, 0.0f, -1.0f); glVertex3f(5.0f, 0.8f, -0.5f); glVertex3f(5.0f, 0.8f, 0.5f);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex3f(3.5f, 0.0f, 1.0f); glVertex3f(5.0f, 0.8f, 0.5f); glVertex3f(4.0f, 1.2f, 0.8f);
    glVertex3f(3.5f, 0.0f, -1.0f); glVertex3f(5.0f, 0.8f, -0.5f); glVertex3f(4.0f, 1.2f, -0.8f);
    glEnd();
    glBegin(GL_QUADS);
    glVertex3f(-3.5f, 0.0f, 1.0f); glVertex3f(-3.5f, 0.0f, -1.0f); glVertex3f(-5.0f, 0.8f, -0.5f); glVertex3f(-5.0f, 0.8f, 0.5f);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex3f(-3.5f, 0.0f, 1.0f); glVertex3f(-5.0f, 0.8f, 0.5f); glVertex3f(-4.0f, 1.2f, 0.8f);
    glVertex3f(-3.5f, 0.0f, -1.0f); glVertex3f(-5.0f, 0.8f, -0.5f); glVertex3f(-4.0f, 1.2f, -0.8f);
    glEnd();
    glBegin(GL_QUADS);
    glVertex3f(-3.5f, 0.0f, 1.0f); glVertex3f(3.5f, 0.0f, 1.0f); glVertex3f(4.0f, 1.2f, 0.8f); glVertex3f(-4.0f, 1.2f, 0.8f);
    glVertex3f(-3.5f, 0.0f, -1.0f); glVertex3f(3.5f, 0.0f, -1.0f); glVertex3f(4.0f, 1.2f, -0.8f); glVertex3f(-4.0f, 1.2f, -0.8f);
    glEnd();
    glColor3f(0.8f, 0.7f, 0.5f); 
    glBegin(GL_QUADS);
    glVertex3f(-1.5f, 2.8f, 0.8f); glVertex3f(1.5f, 2.8f, 0.8f); glVertex3f(1.5f, 2.8f, -0.8f); glVertex3f(-1.5f, 2.8f, -0.8f);
    glEnd();
    glBegin(GL_TRIANGLES);
    glVertex3f(-1.5f, 2.8f, 0.8f); glVertex3f(1.5f, 2.8f, 0.8f); glVertex3f(0.0f, 3.3f, 0.0f);
    glVertex3f(-1.5f, 2.8f, -0.8f); glVertex3f(1.5f, 2.8f, -0.8f); glVertex3f(0.0f, 3.3f, 0.0f);
    glVertex3f(-1.5f, 2.8f, 0.8f); glVertex3f(-1.5f, 2.8f, -0.8f); glVertex3f(0.0f, 3.3f, 0.0f);
    glVertex3f(1.5f, 2.8f, 0.8f);  glVertex3f(1.5f, 2.8f, -0.8f); glVertex3f(0.0f, 3.3f, 0.0f);
    glEnd();
    
    glPushMatrix();
    glTranslatef(0.5f, 1.0f, 0.0f); 
    glColor3f(0.8f, 0.6f, 0.4f); 
    glutSolidSphere(0.4f, 10, 10);
    glTranslatef(0, -1.0f, 0);
    glColor3f(0.9f, 0.9f, 0.9f); 
    glScalef(0.8f, 1.0f, 0.6f);
    glutSolidCube(1.0f);
    glPopMatrix();

    glColor3f(0.3f, 0.2f, 0.1f);
    glPushMatrix();
    glTranslatef(0, 1.0f, 1.5f);
    glRotatef(sin(timeVal*2.5f)*30.0f, 1, 0, 0); 
    glBegin(GL_LINES);
    glVertex3f(0, 0, 0); glVertex3f(0, -2.0f, 1.0f);
    glEnd();
    glPopMatrix();

    glPopMatrix();
}

void drawPerson(float x, float z, float speedFactor) {
    glPushMatrix();
    glTranslatef(x, 0, z);
    float legAngle = sin(timeVal * 5.0f * speedFactor) * 30.0f;
    float armAngle = sin(timeVal * 5.0f * speedFactor) * 25.0f;
    glPushMatrix(); glTranslatef(0, 2.3f, 0); glColor3f(0.8f, 0.6f, 0.4f); glutSolidSphere(0.3, 10, 10); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 1.5f, 0); glColor3f(0.2f, 0.4f, 0.8f); glScalef(0.7f, 0.9f, 0.4f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(0.45f, 1.8f, 0); glRotatef(armAngle, 1, 0, 0); glTranslatef(0, -0.4f, 0); glColor3f(0.8f, 0.6f, 0.4f); glScalef(0.2f, 0.8f, 0.2f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.45f, 1.8f, 0); glRotatef(-armAngle, 1, 0, 0); glTranslatef(0, -0.4f, 0); glColor3f(0.8f, 0.6f, 0.4f); glScalef(0.2f, 0.8f, 0.2f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(0.2f, 1.0f, 0); glRotatef(-legAngle, 1, 0, 0); glTranslatef(0, -0.5f, 0); glColor3f(0.9f, 0.9f, 0.9f); glScalef(0.25f, 1.0f, 0.25f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.2f, 1.0f, 0); glRotatef(legAngle, 1, 0, 0); glTranslatef(0, -0.5f, 0); glColor3f(0.9f, 0.9f, 0.9f); glScalef(0.25f, 1.0f, 0.25f); glutSolidCube(1.0); glPopMatrix();
    glPopMatrix();
}

void drawBird(float x, float y, float z, float wingAngle) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glColor3f(0.1f, 0.1f, 0.1f); 
    glScalef(0.3f, 0.3f, 0.3f); 
    glutSolidSphere(1.0, 8, 8);
    glPushMatrix(); glRotatef(wingAngle, 0, 0, 1); glTranslatef(-1.5f, 0, 0); glScalef(2.0f, 0.1f, 0.5f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glRotatef(-wingAngle, 0, 0, 1); glTranslatef(1.5f, 0, 0); glScalef(2.0f, 0.1f, 0.5f); glutSolidCube(1.0); glPopMatrix();
    glPopMatrix();
}

void drawCloud(float x, float y, float z) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glColor3f(1.0f, 1.0f, 1.0f);
    glScalef(1.5f, 0.6f, 1.0f);
    glutSolidSphere(2.0, 10, 10);
    glTranslatef(1.5f, 0.3f, 0.5f);
    glutSolidSphere(1.5, 10, 10);
    glTranslatef(-3.0f, 0.0f, -1.0f);
    glutSolidSphere(1.2, 10, 10);
    glPopMatrix();
}

void drawSunAndMoon() {
    glPushMatrix();
    float angle = dayNightCycle * 3.14159f;
    float x = cos(angle) * 80.0f;
    float y = sin(angle) * 60.0f;
    glTranslatef(x, y, -50.0f);
    if (dayNightCycle < 0.6f) {
        if (dayNightCycle < 0.15f) glColor3f(1.0f, 0.8f, 0.5f); 
        else if (dayNightCycle < 0.4f) glColor3f(1.0f, 1.0f, 0.0f); 
        else glColor3f(1.0f, 0.5f, 0.2f); 
    } else {
        glColor3f(0.9f, 0.9f, 1.0f);
    }
    glutSolidSphere(3.0, 20, 20);
    glPopMatrix();
}

void drawStreetLight(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0, z);
    glColor3f(0.2f, 0.2f, 0.2f);
    glBegin(GL_QUADS);
    glVertex3f(-0.1, 0, -0.1); glVertex3f(0.1, 0, -0.1); glVertex3f(0.1, 5, -0.1); glVertex3f(-0.1, 5, -0.1);
    glVertex3f(-0.1, 0, 0.1);  glVertex3f(0.1, 0, 0.1);  glVertex3f(0.1, 5, 0.1);  glVertex3f(-0.1, 5, 0.1);
    glEnd();
    if (dayNightCycle > 0.7f) glColor3f(1.0f, 1.0f, 0.0f); 
    else glColor3f(0.3f, 0.3f, 0.3f);
    glTranslatef(0, 5.0f, 0);
    glutSolidSphere(0.3, 10, 10);
    glPopMatrix();
}

void drawRain() {
    if (!isRaining) return;
    glDisable(GL_LIGHTING);
    glColor3f(0.6f, 0.7f, 0.9f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    for (int i = 0; i < 1000; i++) {
        glVertex3f(rainPositions[i][0], rainPositions[i][1], rainPositions[i][2]);
        glVertex3f(rainPositions[i][0], rainPositions[i][1] - 1.5f, rainPositions[i][2]);
        rainPositions[i][1] -= 0.5f; 
        if (rainPositions[i][1] < 0) rainPositions[i][1] = 40.0f;
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    float radYaw = yaw * 3.14159265f / 180.0f;
    float radPitch = pitch * 3.14159265f / 180.0f;
    float lookX = cameraX + cos(radYaw) * cos(radPitch);
    float lookY = cameraY + sin(radPitch);
    float lookZ = cameraZ + sin(radYaw) * cos(radPitch);
    gluLookAt(cameraX, cameraY, cameraZ, lookX, lookY, lookZ, 0.0f, 1.0f, 0.0f);

    // আকাশের রঙ ঠিক করা হয়েছে (বাদামী দূর করা হয়েছে)
    if (dayNightCycle < 0.15f) glClearColor(0.6f, 0.8f, 1.0f, 1.0f); 
    else if (dayNightCycle < 0.4f) glClearColor(0.4f, 0.7f, 1.0f, 1.0f); 
    else if (dayNightCycle < 0.6f) glClearColor(0.8f, 0.6f, 0.4f, 1.0f); // কমলা (সন্ধ্যা)
    else if (dayNightCycle < 0.7f) glClearColor(0.3f, 0.1f, 0.3f, 1.0f); // বেগুনি (সূর্যাস্ত)
    else glClearColor(0.02f, 0.02f, 0.1f, 1.0f); 
    
    setupLighting(); 

    if (dayNightCycle > 0.7f) glColor3f(0.05f, 0.2f, 0.05f); 
    else glColor3f(0.3f, 0.7f, 0.2f); 
    glBegin(GL_QUADS);
    glVertex3f(-100, 0, -100); glVertex3f(100, 0, -100);
    glVertex3f(100, 0, 100);   glVertex3f(-100, 0, 100);
    glEnd();

    glColor3f(0.1f, 0.3f, 0.7f);
    glBegin(GL_QUADS);
    glVertex3f(-100, 0.05, -100); glVertex3f(-30, 0.05, -100);
    glVertex3f(-30, 0.05, 100);  glVertex3f(-100, 0.05, 100);
    glEnd();

    glColor3f(0.4f, 0.3f, 0.2f);
    glBegin(GL_QUADS);
    glVertex3f(-5, 0.1, -100); glVertex3f(5, 0.1, -100);
    glVertex3f(5, 0.1, 100);   glVertex3f(-5, 0.1, 100);
    glEnd();

    drawHouse(-20, -30, 0.8f, 0.6f, 0.4f); 
    drawHouse(20, -50, 0.7f, 0.7f, 0.8f);  
    drawHouse(30, 20, 0.8f, 0.5f, 0.5f); 
    drawHouse(-25, 40, 0.6f, 0.8f, 0.6f);
    drawHouse(15, 60, 0.9f, 0.7f, 0.5f);

    drawTree(15, 10, 1.2f, 1); 
    drawTree(-15, 20, 1.0f, 2);
    drawTree(25, -20, 1.5f, 3);
    drawTree(-20, -60, 1.3f, 1);
    drawTree(40, 40, 1.4f, 2);
    drawTree(-30, 70, 1.1f, 3);

    drawGrass(); 
    drawFlowers(); 

    drawStreetLight(10, -40);
    drawStreetLight(-10, 0);
    drawStreetLight(10, 40);
    drawStreetLight(-10, 80);

    drawSunAndMoon();

    if (dayNightCycle > 0.7f) {
        glDisable(GL_LIGHTING);
        glColor3f(1.0f, 1.0f, 1.0f);
        glPointSize(3.0f); 
        glBegin(GL_POINTS);
        for (int i = 0; i < 30; i++) {
            glVertex3f(starPositions[i][0], starPositions[i][1], starPositions[i][2]);
        }
        glEnd();
        glEnable(GL_LIGHTING);
    }

    if (dayNightCycle < 0.7f) {
        glDisable(GL_LIGHTING);
        drawCloud(10, 20, -70);
        drawCloud(-40, 25, -50);
        drawCloud(50, 22, 30);
        glEnable(GL_LIGHTING);
    }

    float boatZ = -80 + fmod(timeVal * 1.5f, 160.0f); 
    drawBoat(-50, boatZ);

    float personZ = -80 + fmod(timeVal * 5.0f, 160.0f); 
    drawPerson(2, personZ, 0.8f); 

    glDisable(GL_LIGHTING);
    float wingFlap = sin(timeVal * 3.0f) * 40.0f;
    for (int i=0; i<5; i++) {
        drawBird(5 + sin(timeVal * 0.4f + i*0.5f) * 30, 15 + sin(timeVal * 0.8f + i) * 2, -30 + cos(timeVal * 0.4f + i*0.5f) * 30, wingFlap);
    }
    glEnable(GL_LIGHTING);

    drawRain();

    glutSwapBuffers();
}

void update(int value) {
    timeVal += 0.008f; 
    dayNightCycle += 0.0001f; 
    if (dayNightCycle > 1.0f) dayNightCycle = 0.0f;

    glutPostRedisplay();
    glutTimerFunc(16, update, 0); 
}

void keyboard(unsigned char key, int x, int y) {
    float speed = 0.4f; 
    float radYaw = yaw * 3.14159265f / 180.0f;
    
    if (key == 'w' || key == 'W') { cameraX += cos(radYaw) * speed; cameraZ += sin(radYaw) * speed; }
    if (key == 's' || key == 'S') { cameraX -= cos(radYaw) * speed; cameraZ -= sin(radYaw) * speed; }
    if (key == 'a' || key == 'A') { cameraX += sin(radYaw) * speed; cameraZ -= cos(radYaw) * speed; }
    if (key == 'd' || key == 'D') { cameraX -= sin(radYaw) * speed; cameraZ += cos(radYaw) * speed; }

    if (key == ' ') { isRaining = !isRaining; }
    
    glutPostRedisplay();
}

void mouse(int x, int y) {
    if (lastMouseX == -1) { lastMouseX = x; lastMouseY = y; return; }
    float sensitivity = 0.3f; 
    
    yaw += (x - lastMouseX) * sensitivity;
    pitch -= (y - lastMouseY) * sensitivity;
    
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
    
    lastMouseX = x; lastMouseY = y;
    glutPostRedisplay();
}

void init() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    
    initRain();
    initStars();
    initFlowers();
    initGrass();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1000, 700);
    glutCreateWindow("GramBangla - Beautiful Village");
    init();
    glMatrixMode(GL_PROJECTION);
    gluPerspective(70.0, 1.4, 0.1, 200.0); 
    glMatrixMode(GL_MODELVIEW);
    
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutPassiveMotionFunc(mouse); 
    glutMotionFunc(mouse); 
    
    glutSetCursor(GLUT_CURSOR_INHERIT); 
    glutTimerFunc(16, update, 0); 
    
    glutMainLoop();
    return 0;
}