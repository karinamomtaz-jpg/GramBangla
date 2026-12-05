#include <GL/glut.h>
#include <math.h>
#include <stdlib.h>

// --- Global Variables ---
float cameraX = 0.0f, cameraY = 5.5f, cameraZ = 32.0f;
float yaw = -90.0f, pitch = -12.0f;
int lastMouseX = -1, lastMouseY = -1;
float timeVal = 0.0f;
float dayNightCycle = 0.25f;   // Time of day: morning 0.05, day 0.25, evening 0.65, night 0.85
bool isRaining = false;
int season = 1;                // 1 Summer, 2 Monsoon, 3 Autumn (Sharat), 4 Late autumn (Hemanta), 5 Winter, 6 Spring
int timeOfDay = 1;             // 0 morning, 1 day, 2 evening, 3 night
bool showFruit = true;         // Fruits are drawn only in their own season
float leafMul[3] = {1, 1, 1};  // Tree leaf color = original color * leafMul + leafAdd
float leafAdd[3] = {0, 0, 0};
bool topView = false;
float rainPositions[1000][3];
float starPositions[30][3];
float dewShine = 0.0f;
// --- Flower bush settings ---
#define BUSH_PI 3.14159265f
#define BUSH_VARIANTS 4          // Number of different bush shapes
#define LEAVES_PER_BUSH 60       // Leaves in each bush
#define BLOOMS_PER_BUSH 9        // Flowers in each bush (3 clusters x 3)
#define BUSHES_PER_SIDE 400      // Bushes on each side of the road (reduce if it lags)

struct Leaf {
    float bx, by, bz;   // Leaf base position
    float dx, dy, dz;   // Direction the leaf points to
    float sx, sy, sz;   // Width direction of the leaf
    float len, shade;   // Leaf length and random shade
};

struct Bloom {
    float x, y, z;      // Flower position on the bush surface
    float size, rot;    // Flower radius and spin angle
};

Leaf leafData[BUSH_VARIANTS][LEAVES_PER_BUSH];
Bloom bloomData[BUSH_VARIANTS][BLOOMS_PER_BUSH];
GLuint foliageList[BUSH_VARIANTS];        // Display list: leaves of one bush shape
GLuint flowerList[3][BUSH_VARIANTS];      // Display list: flowers [color type][shape]

float bushPositions[BUSHES_PER_SIDE * 2][5];  // x, z, variant, color type, scale
int totalBushes = BUSHES_PER_SIDE * 2;
float windSpeed = 1.2f;                       // Sway speed: higher = faster

// --- Function Declarations ---
void drawBird(float x, float y, float z, float wingAngle);

// --- Initialization Functions ---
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

// Random float between 0 and 1
float rand01() { return (rand() % 10000) / 10000.0f; }

// Flower colors for each of the six seasons (3 kinds of flower per season)
void getFlowerColor(int type, float &r, float &g, float &b) {
    static const float colors[7][3][3] = {
        {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}},                                          // index 0 (unused)
        {{0.95f, 0.15f, 0.10f}, {1.00f, 0.75f, 0.10f}, {0.70f, 0.25f, 0.80f}},      // 1 Summer: krishnachura red, radhachura yellow, jarul purple
        {{1.00f, 1.00f, 0.92f}, {1.00f, 0.96f, 0.78f}, {0.95f, 0.98f, 1.00f}},      // 2 Monsoon: kadam, kewa, hasnahena (white shades)
        {{0.97f, 0.97f, 0.95f}, {1.00f, 0.82f, 0.15f}, {0.88f, 0.68f, 0.42f}},      // 3 Autumn: white, shiuli yellow, kash brown
        {{1.00f, 0.35f, 0.60f}, {1.00f, 0.70f, 0.10f}, {0.90f, 0.15f, 0.20f}},      // 4 Late autumn: pink rose, chandramallika gold, red rose
        {{1.00f, 0.72f, 0.05f}, {1.00f, 0.88f, 0.12f}, {0.90f, 0.10f, 0.15f}},      // 5 Winter: marigold, mustard yellow, dahlia red
        {{1.00f, 0.30f, 0.10f}, {0.85f, 0.10f, 0.10f}, {1.00f, 0.50f, 0.10f}}       // 6 Spring: palash, shimul red, orange
    };
    r = colors[season][type][0];
    g = colors[season][type][1];
    b = colors[season][type][2];
}

// Generate the random shapes of the bushes (done once)
void initBushShapes() {
    for (int v = 0; v < BUSH_VARIANTS; v++) {

        // --- Leaves: long thin leaves pointing outward and upward ---
        for (int l = 0; l < LEAVES_PER_BUSH; l++) {
            Leaf &L = leafData[v][l];
            float th = rand01() * 2.0f * BUSH_PI;      // Angle around the bush
            float el = -0.25f + rand01() * 1.2f;       // Upward tilt (radians)
            L.dx = cos(el) * cos(th);
            L.dy = sin(el);
            L.dz = cos(el) * sin(th);

            float h   = 0.2f + rand01() * 1.5f;        // Start height on the bush
            float rad = 0.05f + rand01() * 0.25f;      // Start distance from the center
            L.bx = cos(th) * rad;
            L.by = h;
            L.bz = sin(th) * rad;
            L.len = 0.6f + rand01() * 0.4f;
            L.shade = rand01();

            // Width direction = direction x random vector (so leaves face different ways)
            float rx = rand01() - 0.5f, ry = rand01() - 0.5f, rz = rand01() - 0.5f;
            float sx = L.dy * rz - L.dz * ry;
            float sy = L.dz * rx - L.dx * rz;
            float sz = L.dx * ry - L.dy * rx;
            float sl = sqrt(sx*sx + sy*sy + sz*sz);
            if (sl < 0.01f) { sx = 0; sy = 1; sz = 0; sl = 1; }
            L.sx = sx / sl; L.sy = sy / sl; L.sz = sz / sl;
        }

        // --- Flowers: placed in small clusters near the outside of the bush ---
        for (int c = 0; c < BLOOMS_PER_BUSH / 3; c++) {
            float th = rand01() * 2.0f * BUSH_PI;
            float hc = 1.0f + rand01() * 1.1f;
            float rc = 0.9f + rand01() * 0.35f;
            float cx = cos(th) * rc, cy = hc, cz = sin(th) * rc;
            for (int k = 0; k < 3; k++) {
                Bloom &B = bloomData[v][c * 3 + k];
                B.x = cx + (rand01() - 0.5f) * 0.6f;
                B.y = cy + (rand01() - 0.5f) * 0.6f;
                B.z = cz + (rand01() - 0.5f) * 0.6f;
                B.size = 0.28f + rand01() * 0.14f;
                B.rot = rand01() * 72.0f;
            }
        }
    }
}

// Compile leaves and flowers into display lists (colors depend on season and time)
void buildBushLists() {
    // Darker colors in the evening and at night
    float bright = 1.0f;
    if (dayNightCycle > 0.7f) bright = 0.4f;
    else if (dayNightCycle > 0.5f) bright = 0.75f;

    // Leaf tint of the bushes for each season (red shift, green shift)
    static const float tint[7][2] = {
        {0.00f, 0.00f},     // index 0 (unused)
        {0.04f, 0.00f},     // 1 Summer: slightly dry
        {-0.02f, -0.03f},   // 2 Monsoon: deep dark green
        {0.00f, 0.02f},     // 3 Autumn: fresh
        {0.14f, -0.05f},    // 4 Late autumn: golden
        {0.10f, -0.07f},    // 5 Winter: dull and dry
        {0.00f, 0.08f}      // 6 Spring: tender light green
    };
    float tr = tint[season][0], tg = tint[season][1];

    for (int v = 0; v < BUSH_VARIANTS; v++) {

        // ---- Foliage list ----
        if (foliageList[v] == 0) foliageList[v] = glGenLists(1);
        glNewList(foliageList[v], GL_COMPILE);
        glBegin(GL_TRIANGLES);
        for (int l = 0; l < LEAVES_PER_BUSH; l++) {
            Leaf &L = leafData[v][l];
            float gl = 0.30f + 0.20f * L.shade + tg;     // Main green of this leaf

            // Leaf points: base, middle (left/right) and tip
            float tipX = L.bx + L.dx * L.len, tipY = L.by + L.dy * L.len, tipZ = L.bz + L.dz * L.len;
            float midX = L.bx + L.dx * L.len * 0.4f;
            float midY = L.by + L.dy * L.len * 0.4f;
            float midZ = L.bz + L.dz * L.len * 0.4f;
            float w = 0.10f * L.len;                      // Half width of the leaf
            float lx = midX + L.sx * w, ly = midY + L.sy * w, lz = midZ + L.sz * w;
            float rx = midX - L.sx * w, ry = midY - L.sy * w, rz = midZ - L.sz * w;

            // Dark at the base, lighter at the tip (gives depth)
            glColor3f((0.04f + tr * 0.5f) * bright, gl * 0.55f * bright, 0.05f * bright);
            glVertex3f(L.bx, L.by, L.bz);
            glColor3f((0.08f + 0.06f * L.shade + tr) * bright, gl * bright, 0.07f * bright);
            glVertex3f(lx, ly, lz);
            glVertex3f(tipX, tipY, tipZ);

            glColor3f((0.04f + tr * 0.5f) * bright, gl * 0.55f * bright, 0.05f * bright);
            glVertex3f(L.bx, L.by, L.bz);
            glColor3f((0.08f + 0.06f * L.shade + tr) * bright, gl * bright, 0.07f * bright);
            glVertex3f(tipX, tipY, tipZ);
            glVertex3f(rx, ry, rz);
        }
        glEnd();
        glEndList();

        // ---- Flower lists (one per color type) ----
        for (int t = 0; t < 3; t++) {
            if (flowerList[t][v] == 0) flowerList[t][v] = glGenLists(1);
            float r, g, b;
            getFlowerColor(t, r, g, b);
            // Lighter color at the flower center, so petals look softly shaded
            float cr = r + (1.0f - r) * 0.55f;
            float cg = g + (1.0f - g) * 0.55f;
            float cb = b + (1.0f - b) * 0.55f;

            glNewList(flowerList[t][v], GL_COMPILE);
            for (int k = 0; k < BLOOMS_PER_BUSH; k++) {
                Bloom &B = bloomData[v][k];

                // Keep every flower upright and facing the viewer (+Z), with only
                // a small random turn so the bush does not look too uniform
                float yaw   = 0.0f;   // Flowers face straight ahead
                float pitch = 0.0f;                     // No tilt: flowers stand straight

                glPushMatrix();
                glTranslatef(B.x, B.y, B.z);
                glRotatef(yaw, 0, 1, 0);
                glRotatef(pitch, 1, 0, 0);
               glRotatef(B.rot * 0.3f, 0, 0, 1);

                // 5-petal flower: a fan whose radius changes with cos(5 * angle)
                glBegin(GL_TRIANGLE_FAN);
                glColor3f(cr * bright, cg * bright, cb * bright);
                glVertex3f(0, 0, 0);
                glColor3f(r * bright, g * bright, b * bright);
                for (int s = 0; s <= 20; s++) {
                    float a = s * 18.0f * BUSH_PI / 180.0f;
                    float rad = B.size * (0.65f + 0.35f * cos(5.0f * a));
                    glVertex3f(cos(a) * rad, sin(a) * rad, 0);
                }
                glEnd();

                // Small yellow center
                glBegin(GL_TRIANGLE_FAN);
                glColor3f(1.0f * bright, 0.85f * bright, 0.25f * bright);
                glVertex3f(0, 0, 0.01f);
                for (int s = 0; s <= 6; s++) {
                    float a = s * 60.0f * BUSH_PI / 180.0f;
                    glVertex3f(cos(a) * B.size * 0.18f, sin(a) * B.size * 0.18f, 0.01f);
                }
                glEnd();

                glPopMatrix();
            }
            glEndList();
        }
    }
}

// Place bushes along both sides of the road
void initFlowers() {
    initBushShapes();   // Generate the random leaf and flower shapes once

    for (int i = 0; i < totalBushes; i++) {
        // Index inside the current side (0 to BUSHES_PER_SIDE - 1)
        int j = (i < BUSHES_PER_SIDE) ? i : i - BUSHES_PER_SIDE;

        // Evenly spread along the road with a little randomness (no big gaps)
        float z = -100.0f + (j + rand01()) / BUSHES_PER_SIDE * 200.0f;

        // Distance from the road center
        float offset = 5.9f + rand01() * 1.6f;

        // First half on the left side, second half on the right side
        float x = (i < BUSHES_PER_SIDE) ? -offset : offset;

        bushPositions[i][0] = x;
        bushPositions[i][1] = z;
        bushPositions[i][2] = rand() % BUSH_VARIANTS;   // Bush shape
        bushPositions[i][3] = rand() % 3;               // Flower color type
        bushPositions[i][4] = 0.8f + rand01() * 0.5f;   // Bush size
    }
}



// --- Environment Drawing Functions ---
void buildBushLists();

// Sky color = season sky color blended with the time-of-day color
void getSkyColor(float &r, float &g, float &b) {
    switch (season) {
        case 1:  r = 0.30f; g = 0.66f; b = 1.00f; break;    // Summer: bright blue
        case 2:  if (isRaining) { r = 0.28f; g = 0.36f; b = 0.45f; }   // Monsoon: dark grey when raining
                 else           { r = 0.42f; g = 0.48f; b = 0.56f; }   // Monsoon: grey clouds
                 break;
        case 3:  r = 0.55f; g = 0.80f; b = 0.98f; break;    // Autumn: clear light blue
        case 4:  r = 0.68f; g = 0.78f; b = 0.86f; break;    // Late autumn: pale
        case 5:  r = 0.72f; g = 0.82f; b = 0.88f; break;    // Winter: foggy pale
        default: r = 0.35f; g = 0.72f; b = 1.00f; break;    // Spring: vivid blue
    }
    float tr = 0.0f, tg = 0.0f, tb = 0.0f, amount = 0.0f;
    if (timeOfDay == 0)      { tr = 1.00f; tg = 0.82f; tb = 0.65f; amount = 0.25f; }   // Morning: warm
    else if (timeOfDay == 2) { tr = 0.85f; tg = 0.36f; tb = 0.14f; amount = 0.90f; }   // Evening: orange
    else if (timeOfDay == 3) { tr = 0.02f; tg = 0.02f; tb = 0.10f; amount = 1.00f; }   // Night: dark blue
    r += (tr - r) * amount;
    g += (tg - g) * amount;
    b += (tb - b) * amount;
}

// Grass color of each season (darker at night)
void getGroundColor(float &r, float &g, float &b) {
    switch (season) {
        case 1:  r = 0.46f; g = 0.68f; b = 0.18f; break;    // Summer: yellowish green
        case 2:  r = 0.12f; g = 0.50f; b = 0.14f; break;    // Monsoon: deep green
        case 3:  r = 0.30f; g = 0.72f; b = 0.22f; break;    // Autumn: fresh green
        case 4:  r = 0.50f; g = 0.62f; b = 0.20f; break;    // Late autumn: golden green
        case 5:  r = 0.52f; g = 0.58f; b = 0.30f; break;    // Winter: dry olive
        default: r = 0.34f; g = 0.78f; b = 0.26f; break;    // Spring: bright light green
    }
    if (timeOfDay == 3) { r *= 0.25f; g *= 0.25f; b *= 0.25f; }
}

// Tree leaf colors change with the season (see leafMul / leafAdd)
void updateSeasonPalette() {
    static const float mul[7][3] = {
        {1, 1, 1},
        {1.05f, 1.00f, 0.90f},   // 1 Summer
        {0.80f, 0.95f, 0.85f},   // 2 Monsoon: darker
        {1.00f, 1.10f, 1.00f},   // 3 Autumn: fresher
        {2.40f, 1.00f, 0.50f},   // 4 Late autumn: golden yellow
        {1.50f, 0.85f, 0.90f},   // 5 Winter: dull
        {1.00f, 1.25f, 1.00f}    // 6 Spring: light new leaves
    };
    static const float add[7][3] = {
        {0, 0, 0},
        {0.02f, 0.02f, 0.00f},
        {0.00f, 0.00f, 0.00f},
        {0.02f, 0.03f, 0.02f},
        {0.18f, 0.05f, 0.00f},
        {0.08f, 0.03f, 0.00f},
        {0.04f, 0.06f, 0.02f}
    };
    for (int c = 0; c < 3; c++) {
        leafMul[c] = mul[season][c];
        leafAdd[c] = add[season][c];
    }
}

// Same as glColor3f but with the seasonal leaf color change
void leafColor3f(float r, float g, float b) {
    float rr = r * leafMul[0] + leafAdd[0];
    float gg = g * leafMul[1] + leafAdd[1];
    float bb = b * leafMul[2] + leafAdd[2];
    if (rr > 1.0f) rr = 1.0f;
    if (gg > 1.0f) gg = 1.0f;
    if (bb > 1.0f) bb = 1.0f;
    glColor3f(rr, gg, bb);
}

// Which fruit trees carry fruit in the current season
bool fruitInSeason(int type) {
    switch (type) {
        case 1:  return season == 1;                               // Mango: summer
        case 2:  return season == 1 || season == 2;                // Jackfruit: summer and monsoon
        case 5:  return season == 2 || season == 3 || season == 5; // Guava
        default: return true;                                      // Coconut, banana, betel nut
    }
}

// Choose the time of day: 0 morning, 1 day, 2 evening, 3 night
void setTimeOfDay(int t) {
    static const float cycles[4] = {0.05f, 0.25f, 0.65f, 0.85f};
    timeOfDay = t;
    dayNightCycle = cycles[t];
    buildBushLists();   // Flower and leaf colors are darker in the evening and at night
}

// Choose the season: 1 Summer, 2 Monsoon, 3 Autumn, 4 Late autumn, 5 Winter, 6 Spring
void setSeason(int s) {
    season = s;
    isRaining = (season == 2);   // It rains in the monsoon (Space still toggles rain)
    updateSeasonPalette();
    buildBushLists();            // Rebuild flower and leaf colors for the new season
}

// --- Environment Drawing Functions ---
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
    // Seasonal light strength: dull in the monsoon, a little soft in winter
    float seasonLight = (season == 2) ? 0.85f : ((season == 5) ? 0.92f : 1.0f);
    for (int c = 0; c < 3; c++) { lightDiffuse[c] *= seasonLight; lightAmbient[c] *= seasonLight; }
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
}

// Makes the house windows visibly glow at night.
void setWindowGlow(bool on) {
    GLfloat glowOn[] = {1.0f, 0.72f, 0.12f, 1.0f};
    GLfloat glowOff[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, on ? glowOn : glowOff);
}

// Fog: thick in winter, a light mist on late autumn mornings
void setupFog() {
    float density = 0.0f;
    if (season == 5) density = (timeOfDay == 0) ? 0.016f : 0.010f;
    else if (season == 4 && timeOfDay == 0) density = 0.006f;

    if (density > 0.0f) {
        float r, g, b;
        getSkyColor(r, g, b);   // Fog has the same color as the sky
        GLfloat fogColor[] = {r, g, b, 1.0f};
        glEnable(GL_FOG);
        glFogi(GL_FOG_MODE, GL_EXP2);
        glFogfv(GL_FOG_COLOR, fogColor);
        glFogf(GL_FOG_DENSITY, density);
    } else {
        glDisable(GL_FOG);
    }
}

void drawYard(float x, float z) {
    glColor3f(0.6f, 0.5f, 0.4f);
    glBegin(GL_QUADS);
    glVertex3f(x-6, 0.06, z-6); glVertex3f(x+6, 0.06, z-6);
    glVertex3f(x+6, 0.06, z+6); glVertex3f(x-6, 0.06, z+6);
    glEnd();
}

void drawMarket(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0, z);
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
    glColor3f(1.0f, 0.0f, 0.0f);
    glPushMatrix(); glTranslatef(-1.5f, 0.8f, 0); glutSolidSphere(0.3f, 10, 10); glPopMatrix();
    glColor3f(1.0f, 1.0f, 0.0f);
    glPushMatrix(); glTranslatef(0.0f, 0.8f, 0.2f); glutSolidSphere(0.25f, 10, 10); glPopMatrix();
    glColor3f(0.0f, 0.8f, 0.0f);
    glPushMatrix(); glTranslatef(1.5f, 0.8f, -0.2f); glutSolidSphere(0.3f, 10, 10); glPopMatrix();
    glPopMatrix();
}

void drawMudHouse(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.5f, 0.3f, 0.1f);
    glBegin(GL_QUADS);
    glVertex3f(-3, 0, -3); glVertex3f(3, 0, -3); glVertex3f(3, 4, -3); glVertex3f(-3, 4, -3);
    glVertex3f(-3, 0, 3); glVertex3f(3, 0, 3); glVertex3f(3, 4, 3); glVertex3f(-3, 4, 3);
    glVertex3f(-3, 0, 3); glVertex3f(-3, 0, -3); glVertex3f(-3, 4, -3); glVertex3f(-3, 4, 3);
    glVertex3f(3, 0, 3); glVertex3f(3, 0, -3); glVertex3f(3, 4, -3); glVertex3f(3, 4, 3);
    glEnd();
    glColor3f(0.2f, 0.1f, 0.0f);
    glBegin(GL_QUADS);
    glVertex3f(-1, 0, -3.05); glVertex3f(1, 0, -3.05); glVertex3f(1, 2.5, -3.05); glVertex3f(-1, 2.5, -3.05);
    glEnd();

    bool night = dayNightCycle > 0.7f;
    if (night) glColor3f(1.0f, 0.78f, 0.18f);
    else glColor3f(0.1f, 0.1f, 0.1f);
    setWindowGlow(night);
    glBegin(GL_QUADS);
    glVertex3f(-2.5, 1.5, -3.05); glVertex3f(-1.5, 1.5, -3.05); glVertex3f(-1.5, 2.5, -3.05); glVertex3f(-2.5, 2.5, -3.05);
    glVertex3f(1.5, 1.5, -3.05); glVertex3f(2.5, 1.5, -3.05); glVertex3f(2.5, 2.5, -3.05); glVertex3f(1.5, 2.5, -3.05);
    glEnd();
    setWindowGlow(false);

    glColor3f(0.3f, 0.15f, 0.05f);
    glBegin(GL_TRIANGLES);
    glVertex3f(-3.2, 4, -3.2); glVertex3f(3.2, 4, -3.2); glVertex3f(0, 5.5, 0);
    glVertex3f(-3.2, 4, 3.2); glVertex3f(3.2, 4, 3.2); glVertex3f(0, 5.5, 0);
    glVertex3f(-3.2, 4, -3.2); glVertex3f(-3.2, 4, 3.2); glVertex3f(0, 5.5, 0);
    glVertex3f(3.2, 4, -3.2); glVertex3f(3.2, 4, 3.2); glVertex3f(0, 5.5, 0);
    glEnd();
    glPopMatrix();
}

void drawTinHouse(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.6f, 0.8f, 0.9f);
    glBegin(GL_QUADS);
    glVertex3f(-3, 0, -3); glVertex3f(3, 0, -3); glVertex3f(3, 4, -3); glVertex3f(-3, 4, -3);
    glVertex3f(-3, 0, 3); glVertex3f(3, 0, 3); glVertex3f(3, 4, 3); glVertex3f(-3, 4, 3);
    glVertex3f(-3, 0, 3); glVertex3f(-3, 0, -3); glVertex3f(-3, 4, -3); glVertex3f(-3, 4, 3);
    glVertex3f(3, 0, 3); glVertex3f(3, 0, -3); glVertex3f(3, 4, -3); glVertex3f(3, 4, 3);
    glEnd();
    glColor3f(0.3f, 0.15f, 0.05f);
    glBegin(GL_QUADS);
    glVertex3f(-1, 0, -3.05); glVertex3f(1, 0, -3.05); glVertex3f(1, 2.5, -3.05); glVertex3f(-1, 2.5, -3.05);
    glEnd();

    bool night = dayNightCycle > 0.7f;
    if (night) glColor3f(1.0f, 0.78f, 0.18f);
    else glColor3f(0.1f, 0.1f, 0.1f);
    setWindowGlow(night);
    glBegin(GL_QUADS);
    glVertex3f(-2.5, 1.5, -3.05); glVertex3f(-1.5, 1.5, -3.05); glVertex3f(-1.5, 2.5, -3.05); glVertex3f(-2.5, 2.5, -3.05);
    glVertex3f(1.5, 1.5, -3.05); glVertex3f(2.5, 1.5, -3.05); glVertex3f(2.5, 2.5, -3.05); glVertex3f(1.5, 2.5, -3.05);
    glEnd();
    setWindowGlow(false);

    glColor3f(0.4f, 0.6f, 0.8f);
    glBegin(GL_TRIANGLES);
    glVertex3f(-3.2, 4, -3.2); glVertex3f(3.2, 4, -3.2); glVertex3f(0, 5.5, 0);
    glVertex3f(-3.2, 4, 3.2); glVertex3f(3.2, 4, 3.2); glVertex3f(0, 5.5, 0);
    glVertex3f(-3.2, 4, -3.2); glVertex3f(-3.2, 4, 3.2); glVertex3f(0, 5.5, 0);
    glVertex3f(3.2, 4, -3.2); glVertex3f(3.2, 4, 3.2); glVertex3f(0, 5.5, 0);
    glEnd();
    glPopMatrix();
}

void drawBambooFence(float x1, float z1, float x2, float z2) {
    glDisable(GL_LIGHTING);
    glLineWidth(4.0f);
    glColor3f(0.34f, 0.18f, 0.07f);
    glBegin(GL_LINES);
    glVertex3f(x1, 0.65f, z1); glVertex3f(x2, 0.65f, z2);
    glVertex3f(x1, 1.25f, z1); glVertex3f(x2, 1.25f, z2);
    glEnd();
    glLineWidth(1.0f);
    float dx = x2 - x1, dz = z2 - z1;
    float length = sqrt(dx*dx + dz*dz);
    int count = (int)(length / 2.5f);
    if (count < 1) count = 1;
    for (int i = 0; i <= count; i++) {
        float t = (float)i / count;
        float px = x1 + dx*t, pz = z1 + dz*t;
        glBegin(GL_LINES);
        glVertex3f(px, 0.05f, pz); glVertex3f(px, 1.55f, pz);
        glEnd();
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
    glVertex3f(-0.4f, 0, 0.4f); glVertex3f(0.4f, 0, 0.4f); glVertex3f(0.4f, 4, 0.4f); glVertex3f(-0.4f, 4, 0.4f);
    glVertex3f(-0.4f, 0, 0.4f); glVertex3f(-0.4f, 0, -0.4f); glVertex3f(-0.4f, 4, -0.4f); glVertex3f(-0.4f, 4, 0.4f);
    glVertex3f(0.4f, 0, 0.4f); glVertex3f(0.4f, 0, -0.4f); glVertex3f(0.4f, 4, -0.4f); glVertex3f(0.4f, 4, 0.4f);
    glEnd();
    if (type == 1) {
        glTranslatef(0, 4.0f, 0);
        leafColor3f(0.1f, 0.5f, 0.1f); glutSolidSphere(2.0, 16, 16);
        glTranslatef(0, 1.2f, 0); leafColor3f(0.15f, 0.6f, 0.15f); glutSolidSphere(1.5, 16, 16);
        glTranslatef(0, 1.0f, 0); leafColor3f(0.2f, 0.7f, 0.2f); glutSolidSphere(1.0, 16, 16);
    } else if (type == 2) {
        glTranslatef(0, 4.5f, 0); leafColor3f(0.1f, 0.4f, 0.1f); glScalef(1.0f, 0.6f, 1.0f); glutSolidSphere(1.8, 12, 12);
        glTranslatef(0, 1.5f, 0); glScalef(0.8f, 0.8f, 0.8f); glutSolidSphere(1.5, 12, 12);
    } else {
        glTranslatef(0, 3.5f, 0); leafColor3f(0.0f, 0.6f, 0.0f); glScalef(2.5f, 1.2f, 2.5f); glutSolidSphere(1.5, 16, 16);
    }
    glPopMatrix();
}
  
// Draw all bushes with wind movement
void drawFlowers() {
    glDisable(GL_LIGHTING);   // Bush colors are baked into the display lists
    for (int i = 0; i < totalBushes; i++) {
        float x = bushPositions[i][0];
        float z = bushPositions[i][1];
        int variant = (int)bushPositions[i][2];
        int type = (int)bushPositions[i][3];
        float scale = bushPositions[i][4];

        // Wind phase depends on position, so a wave travels across the bushes
        float phase = x * 0.4f + z * 0.25f;
        float swayF = sin(timeVal * windSpeed * 2.0f + phase);   // Forward/backward
        float swayS = cos(timeVal * windSpeed * 1.6f + phase);   // Side to side

        glPushMatrix();
        glTranslatef(x, 0, z);
        glScalef(scale, scale, scale);

        // The whole bush sways around its base
        glRotatef(swayF * 3.0f, 1, 0, 0);
        glRotatef(swayS * 2.0f, 0, 0, 1);
        glCallList(foliageList[variant]);   // Draw the leaves

        // Flowers get an extra, faster sway on top of the bush movement
        glTranslatef(0, 1.2f, 0);
        glRotatef(sin(timeVal * windSpeed * 3.5f + phase) * 1.5f, 1, 0, 0);
        glRotatef(cos(timeVal * windSpeed * 3.0f + phase) * 1.0f, 0, 0, 1);
        glTranslatef(0, -1.2f, 0);
        glCallList(flowerList[type][variant]);   // Draw the flowers

        glPopMatrix();
    }
    glEnable(GL_LIGHTING);   // Restore lighting for the rest of the scene
}
// Winter Mustard Field
void drawMustardField()
{
    // Field is placed on the far left side of the village
    // x = -78 to -52, z = -88 to 88

    glLineWidth(1.5f);

    for (float x = -78.0f; x <= -52.0f; x += 2.2f)
    {
        for (float z = -88.0f; z <= 88.0f; z += 3.2f)
        {
            // Small variation in plant positions
            float offsetX = sin(x * 2.1f + z) * 0.35f;
            float offsetZ = cos(z * 1.7f + x) * 0.35f;

            float px = x + offsetX;
            float pz = z + offsetZ;

            // Mustard stem
            glColor3f(0.18f, 0.42f, 0.10f);

            glBegin(GL_LINES);
                glVertex3f(px, 0.05f, pz);
                glVertex3f(px, 0.75f, pz);
            glEnd();

            // Small leaves
            glColor3f(0.25f, 0.55f, 0.12f);

            glBegin(GL_TRIANGLES);
                glVertex3f(px, 0.25f, pz);
                glVertex3f(px - 0.22f, 0.42f, pz);
                glVertex3f(px, 0.35f, pz + 0.12f);

                glVertex3f(px, 0.40f, pz);
                glVertex3f(px + 0.22f, 0.55f, pz);
                glVertex3f(px, 0.48f, pz - 0.12f);
            glEnd();

            // Yellow mustard flowers
            glPointSize(5.0f);
            glColor3f(1.0f, 0.82f, 0.05f);

            glBegin(GL_POINTS);
                glVertex3f(px, 0.82f, pz);
                glVertex3f(px - 0.08f, 0.78f, pz);
                glVertex3f(px + 0.08f, 0.78f, pz);
                glVertex3f(px, 0.78f, pz - 0.08f);
                glVertex3f(px, 0.78f, pz + 0.08f);
            glEnd();
        }
    }

    glPointSize(1.0f);
}
void drawWinterGrass()
{
    glLineWidth(1.0f);

    glBegin(GL_LINES);

    for (float x = -80.0f; x <= -50.0f; x += 0.7f)
    {
        for (float z = -90.0f; z <= 90.0f; z += 1.5f)
        {
            float variation = sin(x * 3.0f + z * 2.0f);

            float height = 0.12f + fabs(variation) * 0.12f;

            glColor3f(0.38f, 0.48f, 0.16f);

            glVertex3f(x, 0.03f, z);
            glVertex3f(x + variation * 0.04f,
                       height,
                       z + 0.04f);
        }
    }

    glEnd();
}
void drawMorningDew()
{
    // Dew drops shine slowly
    float shine = (sin(timeVal * 2.0f) + 1.0f) / 2.0f;

    glPointSize(3.0f + shine * 2.0f);

    glColor4f(0.75f, 0.90f, 1.0f, 0.85f);

    glBegin(GL_POINTS);

    for (float x = -80.0f; x <= -50.0f; x += 1.3f)
    {
        for (float z = -90.0f; z <= 90.0f; z += 2.7f)
        {
            float variation = sin(x * 2.0f + z * 1.5f);

            float y = 0.10f + fabs(variation) * 0.08f;

            glVertex3f(x, y, z);
        }
    }

    glEnd();

    glPointSize(1.0f);
}
// --- Bangladeshi Fruit Trees ---
void drawFruit(float x, float y, float z, float sx, float sy, float sz,
               float red, float green, float blue) {
    if (!showFruit) return;   // This fruit is not in season
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glColor3f(red, green, blue);
    glutSolidSphere(1.0f, 12, 12);
    glPopMatrix();
}

void drawFruitTree(float x, float z, float scale, int type) {
    showFruit = fruitInSeason(type);
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glScalef(scale, scale, scale);

    if (type == 1) {
        glColor3f(0.34f, 0.17f, 0.06f);
        glPushMatrix(); glTranslatef(0, 2.7f, 0); glScalef(0.65f, 2.8f, 0.65f); glutSolidCube(1); glPopMatrix();
        glPushMatrix(); glTranslatef(-0.8f, 4.0f, 0); glRotatef(-35, 0, 0, 1); glScalef(0.22f, 2.4f, 0.22f); glutSolidCube(1); glPopMatrix();
        glPushMatrix(); glTranslatef(0.8f, 4.1f, 0); glRotatef(35, 0, 0, 1); glScalef(0.22f, 2.5f, 0.22f); glutSolidCube(1); glPopMatrix();
        leafColor3f(0.10f, 0.36f, 0.08f);
        glPushMatrix(); glTranslatef(0, 5.5f, 0); glScalef(2.8f, 1.25f, 2.5f); glutSolidSphere(1, 18, 16); glPopMatrix();
        leafColor3f(0.15f, 0.45f, 0.10f);
        glPushMatrix(); glTranslatef(-1.45f, 5.1f, 0.25f); glScalef(1.45f, 1.0f, 1.35f); glutSolidSphere(1, 14, 12); glPopMatrix();
        glPushMatrix(); glTranslatef(1.35f, 5.15f, -0.3f); glScalef(1.5f, 1.05f, 1.35f); glutSolidSphere(1, 14, 12); glPopMatrix();
        leafColor3f(0.18f, 0.50f, 0.12f);
        for (int i=0;i<5;i++) { glPushMatrix(); glTranslatef(-1.4f+i*0.7f, 6.0f+(i%2)*0.25f, 0.55f); glScalef(0.55f,0.35f,0.5f); glutSolidSphere(1,10,10); glPopMatrix(); }
        drawFruit(-1.0f,4.25f,0.95f,0.22f,0.36f,0.22f,0.96f,0.66f,0.04f);
        drawFruit(0.45f,4.1f,1.0f,0.22f,0.36f,0.22f,0.95f,0.75f,0.05f);
        drawFruit(1.45f,4.55f,0.25f,0.22f,0.36f,0.22f,0.88f,0.48f,0.04f);
        drawFruit(-0.25f,4.55f,-1.0f,0.22f,0.36f,0.22f,0.96f,0.68f,0.04f);
    } else if (type == 2) {
        glColor3f(0.32f,0.16f,0.06f);
        glPushMatrix(); glTranslatef(0,3.1f,0); glScalef(0.72f,3.4f,0.72f); glutSolidCube(1); glPopMatrix();
        leafColor3f(0.09f,0.32f,0.07f);
        glPushMatrix(); glTranslatef(0,6.1f,0); glScalef(2.15f,1.45f,2.0f); glutSolidSphere(1,18,16); glPopMatrix();
        leafColor3f(0.13f,0.42f,0.09f);
        glPushMatrix(); glTranslatef(-1.0f,5.8f,0.2f); glScalef(1.2f,1.0f,1.25f); glutSolidSphere(1,14,12); glPopMatrix();
        glPushMatrix(); glTranslatef(1.0f,5.8f,-0.25f); glScalef(1.2f,1.0f,1.25f); glutSolidSphere(1,14,12); glPopMatrix();
        drawFruit(-0.65f,2.3f,0.72f,0.38f,0.68f,0.38f,0.38f,0.55f,0.07f);
        drawFruit(0.62f,3.0f,0.62f,0.36f,0.70f,0.36f,0.42f,0.61f,0.08f);
        drawFruit(0.48f,1.8f,-0.62f,0.34f,0.62f,0.34f,0.34f,0.50f,0.05f);
    } else if (type == 3) {
        glColor3f(0.43f,0.24f,0.09f);
        glPushMatrix(); glTranslatef(0,4.0f,0); glRotatef(-8,0,0,1); glScalef(0.42f,4.25f,0.42f); glutSolidCube(1); glPopMatrix();
        for (int i=0;i<9;i++) {
            glPushMatrix(); glTranslatef(0,8.0f,0); glRotatef(i*40.0f,0,1,0);
            glRotatef(-32.0f,0,0,1); glTranslatef(0,0,1.35f);
            leafColor3f(0.08f+(i%2)*0.03f,0.38f+(i%2)*0.08f,0.08f);
            glScalef(0.28f,0.10f,2.65f); glutSolidSphere(1,12,10); glPopMatrix();
        }
        drawFruit(0.25f,7.65f,0.25f,0.30f,0.34f,0.30f,0.42f,0.25f,0.08f);
        drawFruit(-0.28f,7.75f,0.20f,0.30f,0.34f,0.30f,0.48f,0.30f,0.09f);
        drawFruit(0.0f,7.35f,-0.28f,0.30f,0.34f,0.30f,0.38f,0.22f,0.06f);
    } else if (type == 4) {
        leafColor3f(0.28f,0.48f,0.13f);
        glPushMatrix(); glTranslatef(0,2.0f,0); glScalef(0.58f,2.25f,0.58f); glutSolidCube(1); glPopMatrix();
        for (int i=0;i<8;i++) {
            glPushMatrix(); glTranslatef(0,4.0f,0); glRotatef(i*45.0f,0,1,0);
            glRotatef(-28.0f,0,0,1); glTranslatef(0,0,1.35f);
            leafColor3f(0.08f+(i%2)*0.05f,0.42f+(i%2)*0.08f,0.07f);
            glScalef(0.48f,0.09f,1.9f); glutSolidSphere(1,12,10); glPopMatrix();
        }
        leafColor3f(0.25f,0.55f,0.12f);
        glPushMatrix(); glTranslatef(0,3.0f,0.35f); glRotatef(-20,0,0,1); glScalef(0.08f,1.0f,0.08f); glutSolidCube(1); glPopMatrix();
        for (int i=0;i<5;i++) drawFruit(-0.42f+i*0.21f,2.75f-(i%2)*0.16f,0.62f,0.14f,0.40f,0.14f,0.96f,0.82f,0.06f);
    } else if (type == 5) {
        glColor3f(0.36f,0.21f,0.09f);
        glPushMatrix(); glTranslatef(0,2.3f,0); glScalef(0.48f,2.45f,0.48f); glutSolidCube(1); glPopMatrix();
        glPushMatrix(); glTranslatef(-0.65f,3.4f,0); glRotatef(-35,0,0,1); glScalef(0.18f,1.8f,0.18f); glutSolidCube(1); glPopMatrix();
        glPushMatrix(); glTranslatef(0.65f,3.4f,0); glRotatef(35,0,0,1); glScalef(0.18f,1.8f,0.18f); glutSolidCube(1); glPopMatrix();
        leafColor3f(0.12f,0.38f,0.10f);
        glPushMatrix(); glTranslatef(0,4.5f,0); glScalef(1.75f,1.2f,1.65f); glutSolidSphere(1,16,14); glPopMatrix();
        leafColor3f(0.17f,0.46f,0.13f);
        glPushMatrix(); glTranslatef(-0.95f,4.25f,0.25f); glScalef(0.9f,0.8f,0.9f); glutSolidSphere(1,12,12); glPopMatrix();
        glPushMatrix(); glTranslatef(0.95f,4.3f,-0.2f); glScalef(0.9f,0.8f,0.9f); glutSolidSphere(1,12,12); glPopMatrix();
        drawFruit(-0.9f,3.9f,0.62f,0.23f,0.23f,0.23f,0.48f,0.73f,0.18f);
        drawFruit(0.72f,4.0f,0.65f,0.23f,0.23f,0.23f,0.52f,0.78f,0.20f);
        drawFruit(0.15f,3.55f,-0.8f,0.23f,0.23f,0.23f,0.45f,0.68f,0.15f);
        drawFruit(-0.25f,4.85f,0.8f,0.21f,0.21f,0.21f,0.50f,0.75f,0.18f);
    } else if (type == 6) {
        glColor3f(0.42f,0.29f,0.15f);
        glPushMatrix(); glTranslatef(0,3.4f,0); glScalef(0.34f,3.55f,0.34f); glutSolidCube(1); glPopMatrix();
        for (int i=0;i<9;i++) {
            glPushMatrix(); glTranslatef(0,6.5f,0); glRotatef(i*40.0f,0,1,0);
            glRotatef(-38,0,0,1); glTranslatef(0,0,0.95f);
            leafColor3f(0.08f,0.40f+(i%2)*0.07f,0.08f);
            glScalef(0.28f,0.10f,1.55f); glutSolidSphere(1,10,10); glPopMatrix();
        }
        drawFruit(0.40f,4.15f,0.22f,0.23f,0.55f,0.23f,0.94f,0.66f,0.07f);
        drawFruit(-0.40f,4.75f,0.24f,0.23f,0.55f,0.23f,0.96f,0.72f,0.09f);
        drawFruit(0.34f,5.05f,-0.25f,0.21f,0.50f,0.21f,0.88f,0.58f,0.05f);
    }
    glPopMatrix();
}

// --- Animated Characters & Objects ---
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
    glColor3f(0.3f, 0.2f, 0.1f);
    glPushMatrix(); glTranslatef(0, 3.0f, 0); glScalef(0.1f, 6.0f, 0.1f); glutSolidCube(1.0f); glPopMatrix();
    glPushMatrix();
    glTranslatef(0, 1.5f, 0.1f);
    glRotatef(sin(timeVal * 3.0f) * 20.0f, 0, 0, 1);
    glColor3f(0.9f, 0.2f, 0.2f);
    glBegin(GL_TRIANGLES);
    glVertex3f(0.05f, 0, 0); glVertex3f(0.05f, 3.5f, 0); glVertex3f(2.0f, 1.0f, 0);
    glColor3f(0.7f, 0.1f, 0.1f);
    glVertex3f(0.05f, 0, 0); glVertex3f(0.05f, 3.5f, 0); glVertex3f(-0.5f, 1.0f, 0);
    glEnd();
    glPopMatrix();
    glColor3f(0.8f, 0.7f, 0.6f);
    glLineWidth(1.5f);
    glBegin(GL_LINES); glVertex3f(0, 4.5f, 0); glVertex3f(2.0f, 3.0f, 0); glEnd();
    glPushMatrix();
    glTranslatef(0.5f, 1.0f, 0.0f);
    glColor3f(0.8f, 0.6f, 0.4f); glutSolidSphere(0.4f, 10, 10);
    glTranslatef(0, -1.0f, 0);
    glColor3f(0.9f, 0.9f, 0.9f); glScalef(0.8f, 1.0f, 0.6f); glutSolidCube(1.0f);
    glPopMatrix();
    glColor3f(0.3f, 0.2f, 0.1f);
    glPushMatrix(); glTranslatef(0, 1.0f, 1.5f); glRotatef(sin(timeVal*2.5f)*30.0f, 1, 0, 0);
    glBegin(GL_LINES); glVertex3f(0, 0, 0); glVertex3f(0, -2.0f, 1.0f); glEnd(); glPopMatrix();
    glPopMatrix();
}

void drawFarmer(float x, float z) {
    glPushMatrix(); glTranslatef(x, 0, z);
    float legAngle = sin(timeVal * 4.0f) * 25.0f;
    glColor3f(0.8f, 0.6f, 0.4f);
    glPushMatrix(); glTranslatef(0, 2.0f, 0); glutSolidSphere(0.3, 10, 10); glPopMatrix();
    glColor3f(0.9f, 0.8f, 0.2f);
    glPushMatrix(); glTranslatef(0, 2.2f, 0); glScalef(1.2f, 0.2f, 1.2f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.9f, 0.9f, 0.9f);
    glPushMatrix(); glTranslatef(0, 1.4f, 0); glScalef(0.7f, 0.8f, 0.4f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.2f, 0.2f, 0.5f);
    glPushMatrix(); glTranslatef(0, 0.6f, 0); glScalef(0.6f, 0.6f, 0.4f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.8f, 0.6f, 0.4f);
    glPushMatrix(); glTranslatef(0.15f, 0.2f, 0); glRotatef(-legAngle, 1, 0, 0); glTranslatef(0, -0.1f, 0); glScalef(0.2f, 0.4f, 0.2f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.15f, 0.2f, 0); glRotatef(legAngle, 1, 0, 0); glTranslatef(0, -0.1f, 0); glScalef(0.2f, 0.4f, 0.2f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(0.4f, 1.6f, 0); glRotatef(-30, 1, 0, 0); glScalef(0.15f, 0.6f, 0.15f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.4f, 0.2f, 0.0f);
    glPushMatrix(); glTranslatef(0.4f, 0.8f, 0.4f); glRotatef(-20, 1, 0, 0); glScalef(0.05f, 1.8f, 0.05f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.7f, 0.7f, 0.7f);
    glPushMatrix(); glTranslatef(0.4f, 0.0f, 0.4f); glRotatef(-20, 1, 0, 0); glScalef(0.2f, 0.1f, 0.05f); glutSolidCube(1.0); glPopMatrix();
    glPopMatrix();
}

void drawChild(float x, float z) {
    glPushMatrix(); glTranslatef(x, 0, z);
    float legAngle = sin(timeVal * 8.0f) * 30.0f;
    glColor3f(0.8f, 0.6f, 0.4f);
    glPushMatrix(); glTranslatef(0, 1.2f, 0); glutSolidSphere(0.25, 10, 10); glPopMatrix();
    glColor3f(1.0f, 0.5f, 0.0f);
    glPushMatrix(); glTranslatef(0, 0.8f, 0); glScalef(0.5f, 0.6f, 0.3f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.8f, 0.6f, 0.4f);
    glPushMatrix(); glTranslatef(0.1f, 0.3f, 0); glRotatef(-legAngle, 1, 0, 0); glTranslatef(0, -0.15f, 0); glScalef(0.15f, 0.3f, 0.15f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.1f, 0.3f, 0); glRotatef(legAngle, 1, 0, 0); glTranslatef(0, -0.15f, 0); glScalef(0.15f, 0.3f, 0.15f); glutSolidCube(1.0); glPopMatrix();
    glPopMatrix();
}

void drawPerson(float x, float z, float speedFactor) {
    glPushMatrix(); glTranslatef(x, 0, z);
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

void drawCow(float x, float z) {
    glPushMatrix(); glTranslatef(x, 0, z);
    glColor3f(0.4f, 0.2f, 0.1f);
    glPushMatrix(); glTranslatef(0, 1.2f, 0); glScalef(1.8f, 1.0f, 0.8f); glutSolidCube(1.0f); glPopMatrix();
    glColor3f(0.3f, 0.15f, 0.05f);
    glPushMatrix(); glTranslatef(1.0f, 1.5f, 0); glutSolidSphere(0.5f, 12, 12); glPopMatrix();
    glColor3f(0.9f, 0.9f, 0.9f);
    glPushMatrix(); glTranslatef(1.2f, 1.9f, 0.3f); glRotatef(30, 0, 0, 1); glScalef(0.1f, 0.4f, 0.1f); glutSolidCube(1.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(1.2f, 1.9f, -0.3f); glRotatef(30, 0, 0, 1); glScalef(0.1f, 0.4f, 0.1f); glutSolidCube(1.0f); glPopMatrix();
    glColor3f(0.3f, 0.15f, 0.05f);
    for (int i = -1; i <= 1; i += 2) for (int j = -1; j <= 1; j += 2) {
        glPushMatrix(); glTranslatef(i*0.6f, 0.5f, j*0.3f); glScalef(0.2f, 1.0f, 0.2f); glutSolidCube(1.0f); glPopMatrix();
    }
    glPopMatrix();
}

void drawGoat(float x, float z) {
    glPushMatrix(); glTranslatef(x, 0, z);
    glColor3f(0.9f, 0.9f, 0.9f);
    glPushMatrix(); glTranslatef(0, 0.8f, 0); glScalef(1.0f, 0.6f, 0.5f); glutSolidCube(1.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(0.7f, 1.0f, 0); glutSolidSphere(0.3f, 10, 10); glPopMatrix();
    glColor3f(0.1f, 0.1f, 0.1f);
    glPushMatrix(); glTranslatef(0.3f, 1.0f, 0.2f); glutSolidSphere(0.15f, 8, 8); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.3f, 1.0f, 0.2f); glutSolidSphere(0.15f, 8, 8); glPopMatrix();
    for (int i = -1; i <= 1; i += 2) for (int j = -1; j <= 1; j += 2) {
        glPushMatrix(); glTranslatef(i*0.3f, 0.3f, j*0.2f); glScalef(0.1f, 0.6f, 0.1f); glutSolidCube(1.0f); glPopMatrix();
    }
    glPopMatrix();
}

void drawHen(float x, float z) {
    glPushMatrix(); glTranslatef(x, 0, z);
    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix(); glTranslatef(0, 0.5f, 0); glScalef(0.6f, 0.6f, 0.8f); glutSolidSphere(0.5f, 10, 10); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 0.9f, -0.2f); glutSolidSphere(0.25f, 10, 10); glPopMatrix();
    glColor3f(1.0f, 0.0f, 0.0f);
    glPushMatrix(); glTranslatef(0, 1.15f, -0.2f); glutSolidSphere(0.15f, 8, 8); glPopMatrix();
    glColor3f(1.0f, 0.8f, 0.0f);
    glPushMatrix(); glTranslatef(-0.15f, 0.15f, 0); glScalef(0.08f, 0.3f, 0.08f); glutSolidCube(1.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(0.15f, 0.15f, 0); glScalef(0.08f, 0.3f, 0.08f); glutSolidCube(1.0f); glPopMatrix();
    glPopMatrix();
}

void drawBird(float x, float y, float z, float wingAngle) {
    glPushMatrix(); glTranslatef(x, y, z);
    glColor3f(0.1f, 0.1f, 0.1f); glScalef(0.5f, 0.5f, 0.5f); glutSolidSphere(1.0, 8, 8);
    glPushMatrix(); glRotatef(wingAngle, 0, 0, 1); glTranslatef(-1.5f, 0, 0); glScalef(2.0f, 0.1f, 0.5f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glRotatef(-wingAngle, 0, 0, 1); glTranslatef(1.5f, 0, 0); glScalef(2.0f, 0.1f, 0.5f); glutSolidCube(1.0); glPopMatrix();
    glPopMatrix();
}

void drawCloud(float x, float y, float z) {
    glPushMatrix(); glTranslatef(x + sin(timeVal * 0.1f) * 20.0f, y, z);
    glColor3f(1.0f, 1.0f, 1.0f); glScalef(1.5f, 0.6f, 1.0f);
    glutSolidSphere(2.0, 10, 10); glTranslatef(1.5f, 0.3f, 0.5f);
    glutSolidSphere(1.5, 10, 10); glTranslatef(-3.0f, 0.0f, -1.0f);
    glutSolidSphere(1.2, 10, 10); glPopMatrix();
}

void drawSunAndMoon() {
    if (season == 2 && isRaining && timeOfDay != 3) return;   // Rain clouds hide the sun
    glPushMatrix();
    float angle = dayNightCycle * 3.14159f;
    float x = cos(angle) * 80.0f, y = sin(angle) * 60.0f;
    glTranslatef(x, y, -50.0f);
    if (timeOfDay != 3) {
        if (timeOfDay == 0) glColor3f(1.0f, 0.8f, 0.5f);        // Morning sun
        else if (timeOfDay == 1) glColor3f(1.0f, 1.0f, 0.0f);   // Day sun
        else glColor3f(1.0f, 0.4f, 0.1f);                       // Evening sun
    } else glColor3f(0.9f, 0.9f, 1.0f);                         // Moon
    glutSolidSphere(3.0, 20, 20);
    glPopMatrix();
}

void drawStreetLight(float x, float z) {
    glPushMatrix(); glTranslatef(x, 0, z);
    glColor3f(0.2f, 0.2f, 0.2f);
    glBegin(GL_QUADS);
    glVertex3f(-0.1, 0, -0.1); glVertex3f(0.1, 0, -0.1); glVertex3f(0.1, 5, -0.1); glVertex3f(-0.1, 5, -0.1);
    glVertex3f(-0.1, 0, 0.1); glVertex3f(0.1, 0, 0.1); glVertex3f(0.1, 5, 0.1); glVertex3f(-0.1, 5, 0.1);
    glEnd();
    if (dayNightCycle > 0.7f) glColor3f(1.0f, 1.0f, 0.0f);
    else glColor3f(0.3f, 0.3f, 0.3f);
    glTranslatef(0, 5.0f, 0); glutSolidSphere(0.3, 10, 10);
    glPopMatrix();
}

void drawRain() {
    if (!isRaining) return;
    glDisable(GL_LIGHTING); glColor3f(0.6f, 0.7f, 0.9f); glLineWidth(1.5f);
    glBegin(GL_LINES);
    for (int i = 0; i < 1000; i++) {
        glVertex3f(rainPositions[i][0], rainPositions[i][1], rainPositions[i][2]);
        glVertex3f(rainPositions[i][0], rainPositions[i][1] - 1.5f, rainPositions[i][2]);
        rainPositions[i][1] -= 0.5f;
        if (rainPositions[i][1] < 0) rainPositions[i][1] = 40.0f;
    }
    glEnd(); glEnable(GL_LIGHTING);
}

void drawWoman(float x, float z) {
    glPushMatrix(); glTranslatef(x, 0, z);
    float legAngle = sin(timeVal * 4.0f) * 15.0f;
    glColor3f(0.8f, 0.1f, 0.1f);
    glPushMatrix(); glTranslatef(0, 1.2f, 0); glScalef(0.8f, 1.2f, 0.5f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.8f, 0.6f, 0.4f);
    glPushMatrix(); glTranslatef(0, 2.0f, 0); glutSolidSphere(0.3, 10, 10); glPopMatrix();
    glColor3f(0.05f, 0.05f, 0.05f);
    glPushMatrix(); glTranslatef(0, 2.0f, -0.1f); glScalef(0.35f, 0.5f, 0.35f); glutSolidSphere(1.0, 10, 10); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 1.5f, -0.2f); glScalef(0.4f, 0.6f, 0.2f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.8f, 0.6f, 0.4f);
    glPushMatrix(); glTranslatef(0.15f, 0.3f, 0); glRotatef(-legAngle, 1, 0, 0); glTranslatef(0, -0.2f, 0); glScalef(0.2f, 0.6f, 0.2f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.15f, 0.3f, 0); glRotatef(legAngle, 1, 0, 0); glTranslatef(0, -0.2f, 0); glScalef(0.2f, 0.6f, 0.2f); glutSolidCube(1.0); glPopMatrix();
    glPopMatrix();
}

void drawGirl(float x, float z) {
    glPushMatrix(); glTranslatef(x, 0, z);
    glColor3f(0.2f, 0.5f, 0.9f);
    glPushMatrix(); glTranslatef(0, 0.8f, 0); glScalef(0.5f, 0.6f, 0.3f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.8f, 0.6f, 0.4f);
    glPushMatrix(); glTranslatef(0, 1.2f, 0); glutSolidSphere(0.25f, 10, 10); glPopMatrix();
    glColor3f(0.05f, 0.05f, 0.05f);
    glPushMatrix(); glTranslatef(-0.2f, 1.1f, -0.1f); glScalef(0.08f, 0.4f, 0.08f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(0.2f, 1.1f, -0.1f); glScalef(0.08f, 0.4f, 0.08f); glutSolidCube(1.0); glPopMatrix();
    glPopMatrix();
}

void drawShopkeeper(float x, float z) {
    glPushMatrix(); glTranslatef(x, 0, z);
    glColor3f(0.8f, 0.6f, 0.4f);
    glPushMatrix(); glTranslatef(0, 2.3f, 0); glutSolidSphere(0.3, 10, 10); glPopMatrix();
    glColor3f(1.0f, 0.8f, 0.0f);
    glPushMatrix(); glTranslatef(0, 1.5f, 0); glScalef(0.7f, 0.9f, 0.4f); glutSolidCube(1.0); glPopMatrix();
    glColor3f(0.9f, 0.9f, 0.9f);
    glPushMatrix(); glTranslatef(0.2f, 1.0f, 0); glScalef(0.25f, 1.0f, 0.25f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(-0.2f, 1.0f, 0); glScalef(0.25f, 1.0f, 0.25f); glutSolidCube(1.0); glPopMatrix();
    glPopMatrix();
}

void drawRiverWaves() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(1.8f);
    for (int row = 0; row < 20; row++) {
        float baseZ = -96.0f + row * 10.0f;
        float phase = row * 0.55f;
        if (row % 2 == 0) glColor4f(0.65f, 0.85f, 1.0f, 0.75f);
        else glColor4f(0.25f, 0.55f, 0.9f, 0.65f);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= 64; i++) {
            float x = 35.0f + i;
            float wave = sin(x * 0.22f + timeVal * 2.2f + phase) * 0.10f
                       + sin(x * 0.10f - timeVal * 1.4f + phase) * 0.05f;
            float z = baseZ + sin(x * 0.12f + timeVal * 1.3f + phase) * 0.45f;
            glVertex3f(x, 0.12f + wave, z);
        }
        glEnd();
    }
    glLineWidth(1.2f);
    glColor4f(0.85f, 0.95f, 1.0f, 0.55f);
    for (int row = 0; row < 14; row++) {
        float startX = 38.0f + (row % 4) * 3.0f;
        float z = -88.0f + row * 13.0f;
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i < 12; i++) {
            float x = startX + i * 1.1f;
            float wave = sin(x * 0.25f + timeVal * 2.5f + row) * 0.07f;
            float movedZ = z + sin(timeVal * 1.5f + row) * 0.5f;
            glVertex3f(x, 0.15f + wave, movedZ);
        }
        glEnd();
    }
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

// --- Main Display Function ---
void display() {
    float skyR, skyG, skyB;
    getSkyColor(skyR, skyG, skyB);
    glClearColor(skyR, skyG, skyB, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    float radYaw = yaw * 3.14159265f / 180.0f;
    float radPitch = pitch * 3.14159265f / 180.0f;
    float lookX = cameraX + cos(radYaw) * cos(radPitch);
    float lookY = cameraY + sin(radPitch);
    float lookZ = cameraZ + sin(radYaw) * cos(radPitch);

    if (topView) {
        gluLookAt(0.0f, 170.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f);
    } else {
        gluLookAt(cameraX, cameraY, cameraZ, lookX, lookY, lookZ, 0.0f, 1.0f, 0.0f);
    }

    setupLighting();
    setupFog();

    float gr, gg, gb;
    getGroundColor(gr, gg, gb);   // Grass color depends on the season
    glColor3f(gr, gg, gb);
    glBegin(GL_QUADS);
    glVertex3f(-100, 0, -100); glVertex3f(100, 0, -100);
    glVertex3f(100, 0, 100); glVertex3f(-100, 0, 100);
    glEnd();
    // Winter special features: mustard field, dry grass and dew (winter only)
    if (season == 5)
    {
        drawWinterGrass();
        drawMustardField();
        drawMorningDew();
    } 
    glColor3f(0.1f, 0.3f, 0.7f);
    glBegin(GL_QUADS);
    glVertex3f(34, 0.05, -100); glVertex3f(100, 0.05, -100);
    glVertex3f(100, 0.05, 100); glVertex3f(34, 0.05, 100);
    glEnd();
    drawRiverWaves();

    float rr = 0.40f, rg = 0.30f, rb = 0.20f;                       // Road color
    if (season == 2) { rr = 0.30f; rg = 0.21f; rb = 0.14f; }        // Wet and muddy in the monsoon
    else if (season == 5) { rr = 0.45f; rg = 0.36f; rb = 0.26f; }   // Dry in winter
    glColor3f(rr, rg, rb);
    glBegin(GL_QUADS);
    glVertex3f(-5, 0.1, -100); glVertex3f(5, 0.1, -100);
    glVertex3f(5, 0.1, 100); glVertex3f(-5, 0.1, 100);
    glEnd();

    drawYard(-22, 10);
    drawYard(-28, -28);
    drawYard(18, -35);

    drawMudHouse(-22, 10);
    drawTinHouse(-28, -28);
    drawMudHouse(20, -35);
    drawTinHouse(-35, 48);
    drawMudHouse(18, 62);

    drawBambooFence(-15.5f, 4.0f, -15.5f, 16.0f);
    drawBambooFence(-21.5f, -34.0f, -21.5f, -22.0f);
    drawBambooFence(14.0f, -41.0f, 14.0f, -29.0f);
    drawBambooFence(-29.0f, 42.0f, -29.0f, 54.0f);
    drawBambooFence(12.0f, 56.0f, 12.0f, 68.0f);

    // Existing trees retained.
    drawTree(-38, 5, 1.8f, 1);
    drawTree(-18, -12, 1.25f, 2);
    drawTree(18, 8, 1.5f, 1);
    drawTree(28, -25, 1.4f, 3);
    drawTree(-42, -55, 1.4f, 3);
    drawTree(5, -65, 1.2f, 1);

    drawFlowers();

    // Bangladeshi fruit trees.
    drawFruitTree(-45.0f, 25.0f, 1.25f, 1);
    drawFruitTree(-45.0f, -15.0f, 1.10f, 2);
    drawFruitTree(15.0f, 18.0f, 1.10f, 3);
    drawFruitTree(-48.0f, -38.0f, 1.00f, 4);
    drawFruitTree(7.0f, -82.0f, 0.95f, 5);
    drawFruitTree(18.0f, 48.0f, 0.95f, 6);

    drawMarket(22, -58);
    drawMarket(30, -53);
    drawShopkeeper(22, -60);
    drawShopkeeper(28, -55);
    drawPerson(25, -48, 0.8f);
    drawPerson(32, -62, 0.9f);

    drawCow(18, 12);
    drawCow(24, 30);
    drawGoat(15, 20);
    drawGoat(19, 23);
    drawHen(12, 8);
    drawHen(15, 6);
    drawHen(18, 8);

    drawStreetLight(-8, -40);
    drawStreetLight(8, -5);
    drawStreetLight(-8, 35);
    drawStreetLight(8, 75);

    drawSunAndMoon();

    if (dayNightCycle > 0.7f) {
        glDisable(GL_LIGHTING);
        glColor3f(1.0f, 1.0f, 1.0f);
        glPointSize(3.0f);
        glBegin(GL_POINTS);
        for (int i = 0; i < 30; i++)
            glVertex3f(starPositions[i][0], starPositions[i][1], starPositions[i][2]);
        glEnd();
        glEnable(GL_LIGHTING);
    }

    if (timeOfDay != 3) {
        glDisable(GL_LIGHTING);
        if (season == 2 || season == 3) {   // Many clouds in the monsoon and autumn
            drawCloud(10, 20, -70);
            drawCloud(-40, 25, -50);
            drawCloud(50, 22, 30);
            drawCloud(-65, 28, 20);
            drawCloud(65, 25, -40);
        } else {
            drawCloud(10, 20, -70);
            drawCloud(-40, 25, -50);
        }
        glEnable(GL_LIGHTING);
    }

    float boatZ = -80 + fmod(timeVal * 1.5f, 160.0f);
    drawBoat(58, boatZ);

    float personZ = -80 + fmod(timeVal * 5.0f, 160.0f);
    drawFarmer(-2, personZ - 10);
    drawChild(4, personZ - 20);
    drawWoman(0, personZ + 20);
    drawGirl(-5, personZ + 15);
    drawPerson(8, personZ - 30, 1.0f);

    glDisable(GL_LIGHTING);
    float wingFlap = sin(timeVal * 3.0f) * 40.0f;
    for (int i = 0; i < 5; i++) {
        drawBird(5 + sin(timeVal * 0.4f + i*0.5f) * 30,
                 15 + sin(timeVal * 0.8f + i) * 2,
                 -30 + cos(timeVal * 0.4f + i*0.5f) * 30, wingFlap);
    }
    glEnable(GL_LIGHTING);
    drawRain();
    glutSwapBuffers();
}

// --- Update Loop ---
void update(int value) {
    timeVal += 0.008f;
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// --- Keyboard Controls ---
void keyboard(unsigned char key, int x, int y) {
    float speed = 0.4f;
    float radYaw = yaw * 3.14159265f / 180.0f;
    if (key == 'w' || key == 'W') { cameraX += cos(radYaw) * speed; cameraZ += sin(radYaw) * speed; }
    if (key == 's' || key == 'S') { cameraX -= cos(radYaw) * speed; cameraZ -= sin(radYaw) * speed; }
    if (key == 'a' || key == 'A') { cameraX += sin(radYaw) * speed; cameraZ -= cos(radYaw) * speed; }
    if (key == 'd' || key == 'D') { cameraX -= sin(radYaw) * speed; cameraZ += cos(radYaw) * speed; }
    if (key >= '1' && key <= '6') setSeason(key - '0');                  // 1-6: the six seasons
    if (key == 'n' || key == 'N') setTimeOfDay((timeOfDay + 1) % 4);   // N: morning, day, evening, night
    if (key == 't' || key == 'T') topView = !topView;
    if (key == ' ') isRaining = !isRaining;
    glutPostRedisplay();
}

// --- Mouse Controls ---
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

// --- Initialization ---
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
    setSeason(1);        // Start in summer
    setTimeOfDay(1);     // Start in the daytime
}

// --- Main Function ---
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