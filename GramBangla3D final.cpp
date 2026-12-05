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
bool isNight() { return timeOfDay == 3; }
float leafMul[3] = {1, 1, 1};  // Tree leaf color = original color * leafMul + leafAdd
float leafAdd[3] = {0, 0, 0};
bool topView = false;
float orbitAngle = 0.0f;       // Bird's-eye view: rotation angle (degrees)
float orbitDist = 115.0f;      // Bird's-eye view: distance (zoom)
bool orbitPaused = false;      // P stops the rotation
int windowW = 1000, windowH = 700;
float rainPositions[1000][3];
float starPositions[30][3];
float dewShine = 0.0f;
GLuint mangoTreeList = 0;      // Display list of one mango tree (trunk, branches and leaves)
GLuint shadeTreeList[3] = {0, 0, 0};   // Three shapes of shade trees
GLuint mustardList[4] = {0, 0, 0, 0};  // Four shapes of mustard plants
GLuint mountainList = 0;       // Display list of the mountain range

// Winter field (mustard, dry grass, dew) sits between the mountain foot and the village trees
#define FIELD_X_MIN (-56.0f)
#define FIELD_X_MAX (-50.5f)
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
float windSpeed = 1.0f;                       // Sway speed: higher = faster
float nightStart = 0.0f;                      // Time when night began (people then walk home)
int heldBagHand = -1;                         // Which hand carries a shopping bag (-1 = none)
GLuint headList[40] = {0};                    // Display lists of the faces
GLuint sheafList = 0;                         // Display list of one tied paddy bundle

// --- Function Declarations ---
void drawBird(float x, float y, float z, float wingAngle);
void buildBushLists();
void buildTreeLists();
void buildMountainList();
void buildMustardLists();
float scatter(int i, int k);
extern float cameraX, cameraY, cameraZ;
#define POSE_WALK 0
#define POSE_STAND 1
#define POSE_SIT 2
#define POSE_HARVEST 3
#define POSE_ARMS 4
#define POSE_REST 5
#define POSE_RUN 6
float nightDim();
bool umbrellaTime();
extern bool noUmbrella;
void drawLimb(float ax, float ay, float az, float bx, float by, float bz, float r1, float r2);
void ball(float x, float y, float z, float r);
void blob(float x, float y, float z, float sx, float sy, float sz);
void limbR(float ax, float ay, float az, float bx, float by, float bz, float r1, float r2);
void block(float x, float y, float z, float sx, float sy, float sz, float r, float g, float b);
#define DEG (3.14159265f / 180.0f)
void drawUmbrella(float hx, float hy, float topY, float hz, int color);
void drawHuman(int type, int color, int pose, float phase, const float *armAngles);
void drawFruit(float x, float y, float z, float sx, float sy, float sz, float red, float green, float blue);
void drawLimb(float ax, float ay, float az, float bx, float by, float bz, float r1, float r2);
// Functions of the realism upgrade (defined further below)
struct Walk;
void buildTreeListsNew();
void buildFaceNew(bool woman, int tone, int style);
void drawBananaTreeNew(float x, float z, float scale);
void drawAnimalMarkings(int kind, int coat, const Walk &w, bool lying);
void drawFowlMarkings(int kind, int coat, const Walk &w, bool sitting);
void drawBirdsNew();
void drawFireflies();
void drawKidsPlay();
void drawPalmTrees();
void drawShopSigns();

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

// Foot paths from the houses to the road: {house x, house z}
#define HOUSE_PATHS 13
const float pathPos[HOUSE_PATHS][2] = {
    {-22, 10}, {-28, -28}, {-20, -14}, {-20, 64}, {-35, 48}, {-20, -60}, {-40, 76},
    { 20, -35}, { 22, -18}, { 18, 62}, { 22, 48}, { 22, -76}, {-42, -58}
};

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

        // Leave an opening where a house path reaches the road
        for (int p = 0; p < HOUSE_PATHS; p++)
            if (x * pathPos[p][0] > 0 && fabs(z - pathPos[p][1]) < 2.2f)
                bushPositions[i][4] = 0.0f;
        if (x > 0 && (fabs(z + 55.0f) < 5.0f || fabs(z - 3.0f) < 2.0f))   // Bazar gate, paddy field
            bushPositions[i][4] = 0.0f;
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

// Mangoes hang on the trees only in summer (Grishmo)
bool mangoInSeason() {
    return season == 1;
}

// Brightness factor for flat-colored (unlit) objects, so they also get dark in the evening and at night
float nightDim() {
    if (dayNightCycle > 0.7f) return 0.30f;
    if (dayNightCycle > 0.5f) return 0.75f;
    return 1.0f;
}

// Choose the time of day: 0 morning, 1 day, 2 evening, 3 night
void setTimeOfDay(int t) {
    static const float cycles[4] = {0.05f, 0.25f, 0.65f, 0.85f};
    if (t == 3 && timeOfDay != 3) nightStart = timeVal;
    timeOfDay = t;
    dayNightCycle = cycles[t];
    buildBushLists();   // Flower and leaf colors are darker in the evening and at night
    buildTreeLists();
    buildMountainList();
    buildMustardLists();
}

// Choose the season: 1 Summer, 2 Monsoon, 3 Autumn, 4 Late autumn, 5 Winter, 6 Spring
void setSeason(int s) {
    season = s;
    isRaining = (season == 2);   // It rains in the monsoon (Space still toggles rain)
    updateSeasonPalette();
    buildBushLists();            // Rebuild flower and leaf colors for the new season
    buildTreeLists();            // Mango leaves get the seasonal leaf color
    buildMountainList();         // Mountain gets the seasonal tint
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

    // Street lamps become real light sources at night (GL_LIGHT1 to GL_LIGHT4)
    GLfloat streetLightPositions[4][4] = {
        {-8.0f, 5.0f, -40.0f, 1.0f}, {8.0f, 5.0f, -5.0f, 1.0f},
        {-8.0f, 5.0f, 35.0f, 1.0f},  {8.0f, 5.0f, 75.0f, 1.0f}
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

// Makes the house windows visibly glow at night.
void setWindowGlow(bool on) {
    GLfloat glowOn[] = {1.0f, 0.72f, 0.12f, 1.0f};
    GLfloat glowOff[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, on ? glowOn : glowOff);
}

// Fog: thick in winter, a light mist on late autumn mornings
void setupFog() {
    float density = 0.0f;
    if (season == 5) density = (timeOfDay == 0) ? 0.0060f : 0.0035f;
    else if (season == 4 && timeOfDay == 0) density = 0.004f;

    if (density > 0.0f && !topView) {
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
    float k = nightDim();
    glColor3f(0.66f * k + 0.04f, 0.52f * k + 0.03f, 0.34f * k + 0.02f);
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    glVertex3f(x-5.5f, 0.06f, z-5.5f); glVertex3f(x+5.5f, 0.06f, z-5.5f);
    glVertex3f(x+5.5f, 0.06f, z+5.5f); glVertex3f(x-5.5f, 0.06f, z+5.5f);
    glEnd();
}

// Dirt path from a house to the road
void drawPath(float hx, float hz) {
    float k = nightDim();
    float roadX = (hx < 0) ? -5.0f : 5.0f;
    glColor3f(0.55f * k, 0.41f * k, 0.25f * k);
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    glVertex3f(hx, 0.08f, hz - 1.0f); glVertex3f(roadX, 0.08f, hz - 1.0f);
    glVertex3f(roadX, 0.08f, hz + 1.0f); glVertex3f(hx, 0.08f, hz + 1.0f);
    glEnd();
}

// Rectangle on the front (zf < 0) wall of a house
void houseRect(float x1, float y1, float x2, float y2, float zf) {
    glNormal3f(0, 0, -1);
    glBegin(GL_QUADS);
    glVertex3f(x1, y1, zf); glVertex3f(x2, y1, zf); glVertex3f(x2, y2, zf); glVertex3f(x1, y2, zf);
    glEnd();
}

// Four walls + the two gable triangles
void houseWalls(float h, float ridge) {
    glBegin(GL_QUADS);
    glNormal3f(0, 0, -1); glVertex3f(-3, 0, -2.6f); glVertex3f(3, 0, -2.6f); glVertex3f(3, h, -2.6f); glVertex3f(-3, h, -2.6f);
    glNormal3f(0, 0,  1); glVertex3f(-3, 0,  2.6f); glVertex3f(3, 0,  2.6f); glVertex3f(3, h,  2.6f); glVertex3f(-3, h,  2.6f);
    glNormal3f(-1, 0, 0); glVertex3f(-3, 0, -2.6f); glVertex3f(-3, 0, 2.6f); glVertex3f(-3, h, 2.6f); glVertex3f(-3, h, -2.6f);
    glNormal3f( 1, 0, 0); glVertex3f( 3, 0, -2.6f); glVertex3f( 3, 0, 2.6f); glVertex3f( 3, h, 2.6f); glVertex3f( 3, h, -2.6f);
    glEnd();
    glBegin(GL_TRIANGLES);
    glNormal3f(-1, 0, 0); glVertex3f(-3, h, -2.6f); glVertex3f(-3, h, 2.6f); glVertex3f(-3, ridge, 0);
    glNormal3f( 1, 0, 0); glVertex3f( 3, h, -2.6f); glVertex3f( 3, h, 2.6f); glVertex3f( 3, ridge, 0);
    glEnd();
}

// Two sloping roof sides with lines (tin ridges or straw)
void houseRoof(float h, float ridge, float r, float g, float b, int lines) {
    float ex = 3.6f, ez = 3.3f, ey = h - 0.15f;
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
    glNormal3f(0, 0.8f, -0.6f);
    glVertex3f(-ex, ey, -ez); glVertex3f(ex, ey, -ez); glVertex3f(ex, ridge + 0.1f, 0); glVertex3f(-ex, ridge + 0.1f, 0);
    glNormal3f(0, 0.8f, 0.6f);
    glVertex3f(-ex, ey, ez); glVertex3f(ex, ey, ez); glVertex3f(ex, ridge + 0.1f, 0); glVertex3f(-ex, ridge + 0.1f, 0);
    glEnd();

    glDisable(GL_LIGHTING);
    float k = nightDim() * 0.72f;
    glColor3f(r * k, g * k, b * k);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    for (int i = 0; i <= lines; i++) {
        float x = -ex + 2.0f * ex * i / lines;
        glVertex3f(x, ey + 0.04f, -ez); glVertex3f(x, ridge + 0.14f, 0);
        glVertex3f(x, ey + 0.04f,  ez); glVertex3f(x, ridge + 0.14f, 0);
    }
    glEnd();
    glLineWidth(4.0f);
    glBegin(GL_LINES);
    glVertex3f(-ex, ridge + 0.16f, 0); glVertex3f(ex, ridge + 0.16f, 0);
    glEnd();
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

// Door and two windows (windows glow at night)
void houseDoorWindows() {
    glColor3f(0.24f, 0.13f, 0.05f);
    houseRect(-0.8f, 0.0f, 0.8f, 2.35f, -2.68f);
    bool night = dayNightCycle > 0.7f;
    if (night) glColor3f(1.0f, 0.78f, 0.18f);
    else glColor3f(0.14f, 0.10f, 0.07f);
    setWindowGlow(night);
    houseRect(-2.45f, 1.35f, -1.45f, 2.35f, -2.68f);
    houseRect( 1.45f, 1.35f,  2.45f, 2.35f, -2.68f);
    setWindowGlow(false);
}

// angle: -90 = door faces +X, 90 = door faces -X
void drawMudHouse(float x, float z, float angle) {
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(angle, 0, 1, 0);
    glColor3f(0.66f, 0.43f, 0.22f);
    houseWalls(3.3f, 5.3f);
    glColor3f(0.50f, 0.31f, 0.16f);            // Raised mud base
    glPushMatrix(); glTranslatef(0, 0.18f, 0); glScalef(6.5f, 0.36f, 5.7f); glutSolidCube(1.0f); glPopMatrix();
    houseDoorWindows();
    houseRoof(3.3f, 5.3f, 0.72f, 0.55f, 0.22f, 40);   // Straw roof
    glPopMatrix();
}

void drawTinHouse(float x, float z, float angle) {
    // Roof colour varies from house to house: red, blue, silver
    static const float roof[3][3] = {{0.66f, 0.20f, 0.14f}, {0.22f, 0.45f, 0.68f}, {0.66f, 0.70f, 0.73f}};
    int c = (int)(fabs(x) + fabs(z)) % 3;
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(angle, 0, 1, 0);
    glColor3f(0.62f, 0.74f, 0.76f);
    houseWalls(3.6f, 5.4f);
    glDisable(GL_LIGHTING);                    // Corrugated tin lines on the walls
    glColor3f(0.46f * nightDim(), 0.57f * nightDim(), 0.60f * nightDim());
    glBegin(GL_LINES);
    for (float px = -2.85f; px < 3.0f; px += 0.3f) {
        glVertex3f(px, 0, -2.63f); glVertex3f(px, 3.6f, -2.63f);
        glVertex3f(px, 0,  2.63f); glVertex3f(px, 3.6f,  2.63f);
    }
    glEnd();
    glEnable(GL_LIGHTING);
    houseDoorWindows();
    houseRoof(3.6f, 5.4f, roof[c][0], roof[c][1], roof[c][2], 26);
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

// ===== Natural trees: real branches and thousands of small leaves =====
// Everything is compiled into display lists, so drawing stays fast.

// Tapered round limb from point A to point B
void drawLimb(float ax, float ay, float az, float bx, float by, float bz, float r1, float r2) {
    float dx = bx - ax, dy = by - ay, dz = bz - az;
    float len = sqrtf(dx*dx + dy*dy + dz*dz);
    if (len < 0.001f) return;
    dx /= len; dy /= len; dz /= len;
    // Two directions at right angles to the limb
    float ux = -dz, uy = 0.0f, uz = dx;
    float ul = sqrtf(ux*ux + uz*uz);
    if (ul < 0.01f) { ux = 1; uz = 0; ul = 1; }
    ux /= ul; uz /= ul;
    float vx = dy*uz - dz*uy, vy = dz*ux - dx*uz, vz = dx*uy - dy*ux;
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 10; i++) {
        float a = i * 2.0f * BUSH_PI / 10.0f;
        float nx = ux*cosf(a) + vx*sinf(a);
        float ny = uy*cosf(a) + vy*sinf(a);
        float nz = uz*cosf(a) + vz*sinf(a);
        glNormal3f(nx, ny, nz);
        glVertex3f(ax + nx*r1, ay + ny*r1, az + nz*r1);
        glVertex3f(bx + nx*r2, by + ny*r2, bz + nz*r2);
    }
    glEnd();
}

// A bunch of small pointed leaves. Upper and outer leaves are brighter.
void drawLeafBunch(float cx, float cy, float cz, float radius, int count, float leafLen) {
    float k = nightDim();
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < count; i++) {
        float th = rand01() * 2.0f * BUSH_PI;
        float v  = rand01() * 2.0f - 1.0f;
        float rr = radius * (0.45f + 0.55f * sqrtf(rand01()));
        float h  = sqrtf(1.0f - v*v);
        float px = cx + cosf(th) * h * rr;
        float py = cy + v * rr * 0.75f;
        float pz = cz + sinf(th) * h * rr;

        // Leaf direction (mostly outward and hanging a little)
        float a = th + (rand01() - 0.5f) * 2.2f;
        float lx = cosf(a) * leafLen, ly = (rand01() - 0.65f) * leafLen, lz = sinf(a) * leafLen;
        float wide = (leafLen > 0.4f) ? 0.19f : 0.30f;   // Mango leaves are long and narrow
        float wx = -sinf(a) * leafLen * wide, wz = cosf(a) * leafLen * wide;
        float wy = (rand01() - 0.5f) * leafLen * 0.3f;

        float light = 0.55f + 0.45f * (v + 1.0f) * 0.5f + rand01() * 0.18f;
        float r = (0.13f + 0.08f * rand01()) * light * leafMul[0] + leafAdd[0];
        float g = (0.44f + 0.14f * rand01()) * light * leafMul[1] + leafAdd[1];
        float b = 0.09f * light * leafMul[2] + leafAdd[2];
        glColor3f(fminf(1.0f, r) * k, fminf(1.0f, g) * k, fminf(1.0f, b) * k);

        glVertex3f(px, py, pz);
        glVertex3f(px + lx*0.5f + wx, py + ly*0.5f + wy, pz + lz*0.5f + wz);
        glVertex3f(px + lx, py + ly, pz + lz);
        glVertex3f(px, py, pz);
        glVertex3f(px + lx, py + ly, pz + lz);
        glVertex3f(px + lx*0.5f - wx, py + ly*0.5f - wy, pz + lz*0.5f - wz);
    }
    glEnd();
}

// One whole tree: trunk, roots, branches and a full round crown
void buildOneTree(GLuint list, int seed, float trunkH, float spread, float crownH, float leafLen) {
    srand(seed);
    glNewList(list, GL_COMPILE);

    // Trunk with a wide base and small roots
    glColor3f(0.36f, 0.23f, 0.12f);
    drawLimb(0, 0, 0, 0.05f, trunkH * 0.35f, 0, 0.50f, 0.34f);
    drawLimb(0.05f, trunkH * 0.35f, 0, 0, trunkH, 0, 0.34f, 0.25f);
    for (int i = 0; i < 5; i++) {
        float a = i * 2.0f * BUSH_PI / 5.0f;
        drawLimb(0, 0.40f, 0, cosf(a) * 0.62f, -0.04f, sinf(a) * 0.62f, 0.22f, 0.07f);
    }

    // Branches: each one splits into two twigs, with leaves at the ends
    float ends[24][3];
    int n = 0;
    for (int i = 0; i < 8; i++) {
        float a = i * 2.0f * BUSH_PI / 8.0f + rand01() * 0.5f;
        float reach = spread * (i < 6 ? 0.55f + rand01() * 0.2f : 0.2f);
        float mx = cosf(a) * reach, mz = sinf(a) * reach;
        float my = trunkH + crownH * (i < 6 ? 0.20f + rand01() * 0.2f : 0.60f);
        glColor3f(0.38f, 0.25f, 0.13f);
        drawLimb(0, trunkH - 0.5f + rand01() * 0.5f, 0, mx, my, mz, 0.20f, 0.11f);
        for (int t = 0; t < 2; t++) {
            float a2 = a + (t == 0 ? -0.5f : 0.5f);
            float ex = mx + cosf(a2) * spread * 0.30f;
            float ez = mz + sinf(a2) * spread * 0.30f;
            float ey = my + crownH * (0.08f + rand01() * 0.22f);
            glColor3f(0.40f, 0.27f, 0.14f);
            drawLimb(mx, my, mz, ex, ey, ez, 0.11f, 0.04f);
            ends[n][0] = ex; ends[n][1] = ey; ends[n][2] = ez; n++;
        }
    }

    glDisable(GL_LIGHTING);   // Leaf shading is baked into the colors
    for (int i = 0; i < n; i++)
        drawLeafBunch(ends[i][0], ends[i][1], ends[i][2], spread * 0.40f, leafLen > 0.4f ? 230 : 170, leafLen);
    // Fill the middle and top of the crown
    for (int i = 0; i < 18; i++) {
        float a = i * 2.39996f;
        float d = spread * 0.65f * sqrtf((i + 0.5f) / 18.0f);
        float y = trunkH + crownH * (0.90f - 0.40f * d / spread) + (rand01() - 0.5f) * 0.5f;
        drawLeafBunch(cosf(a) * d, y, sinf(a) * d, spread * 0.38f, 150, leafLen);
    }
    glEnable(GL_LIGHTING);
    glEndList();
}

// Builds all tree shapes (rebuilt when season or time changes)
void buildTreeLists() {
    buildTreeListsNew(); return;
    if (mangoTreeList == 0) mangoTreeList = glGenLists(1);
    for (int i = 0; i < 3; i++)
        if (shadeTreeList[i] == 0) shadeTreeList[i] = glGenLists(1);

    buildOneTree(shadeTreeList[0], 11, 3.2f, 3.0f, 3.4f, 0.34f);   // Round tree
    buildOneTree(shadeTreeList[1], 23, 3.6f, 2.5f, 4.2f, 0.32f);   // Tall tree
    buildOneTree(shadeTreeList[2], 37, 2.9f, 3.5f, 2.8f, 0.34f);   // Wide tree
    buildOneTree(mangoTreeList,    53, 2.8f, 3.1f, 3.3f, 0.58f);   // Mango tree (long leaves)
}

void drawTree(float x, float z, float scale, int type) {
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(x * 17.0f + z * 7.0f, 0, 1, 0);   // So that no two trees look identical
    glScalef(scale, scale, scale);
    glCallList(shadeTreeList[(type - 1) % 3]);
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
        if (scale <= 0.0f) continue;

        // Wind phase depends on position, so a wave travels across the bushes
        float phase = x * 0.4f + z * 0.25f;
        float swayF = sin(timeVal * windSpeed * 2.0f + phase);   // Forward/backward
        float swayS = cos(timeVal * windSpeed * 1.6f + phase);   // Side to side

        glPushMatrix();
        glTranslatef(x, 0, z);
        glScalef(scale, scale, scale);

        // The whole bush sways around its base
        glRotatef(swayF * 1.2f, 1, 0, 0);
        glRotatef(swayS * 0.9f, 0, 0, 1);
        glCallList(foliageList[variant]);   // Draw the leaves

        // Flowers get an extra, faster sway on top of the bush movement
        glTranslatef(0, 1.2f, 0);
        glRotatef(sin(timeVal * windSpeed * 3.0f + phase) * 0.8f, 1, 0, 0);
        glRotatef(cos(timeVal * windSpeed * 2.6f + phase) * 0.6f, 0, 0, 1);
        glTranslatef(0, -1.2f, 0);
        glCallList(flowerList[type][variant]);   // Draw the flowers

        glPopMatrix();
    }
    glEnable(GL_LIGHTING);   // Restore lighting for the rest of the scene
}
// ===== Winter mustard (shorisha) field: dense, uneven, swaying =====
#define PLOTS 4
const float plot[PLOTS][4] = {          // x1, x2, z1, z2
    {-40.0f, -20.0f,  22.0f,  35.0f},
    {-40.0f, -22.0f, -48.0f, -40.0f},
    {-56.0f, -51.0f, -68.0f, -52.0f},
    {-56.0f, -51.0f,  24.0f,  42.0f}
};

// One little flower with four petals, lying almost flat
void mustardFlower(float x, float y, float z, float s, float k) {
    glColor3f((0.93f + rand01() * 0.07f) * k, (0.76f + rand01() * 0.18f) * k, 0.03f * k);
    glBegin(GL_QUADS);
    glVertex3f(x - s, y, z); glVertex3f(x, y + s*0.35f, z - s*0.45f);
    glVertex3f(x + s, y, z); glVertex3f(x, y + s*0.35f, z + s*0.45f);
    glVertex3f(x, y, z - s); glVertex3f(x - s*0.45f, y + s*0.55f, z);
    glVertex3f(x, y, z + s); glVertex3f(x + s*0.45f, y + s*0.55f, z);
    glEnd();
}

void buildMustardLists() {
    float k = nightDim();
    srand(91);
    for (int v = 0; v < 4; v++) {
        if (mustardList[v] == 0) mustardList[v] = glGenLists(1);
        glNewList(mustardList[v], GL_COMPILE);
        float h = 0.85f + 0.12f * v;
        glLineWidth(1.0f);
        for (int b = 0; b < 6; b++) {           // Branching stems
            float a = rand01() * 2.0f * BUSH_PI;
            float out = (b == 0) ? 0.03f : 0.12f + rand01() * 0.28f;
            float ex = cosf(a) * out, ez = sinf(a) * out;
            float ey = (b == 0) ? h : h * (0.65f + rand01() * 0.32f);
            glColor3f(0.30f * k, 0.52f * k, 0.12f * k);
            glBegin(GL_LINES);
            glVertex3f(0, (b == 0) ? 0.0f : h * 0.25f, 0); glVertex3f(ex, ey, ez);
            glEnd();
            for (int f = 0; f < 5; f++)          // Flower cluster at each tip
                mustardFlower(ex + (rand01() - 0.5f) * 0.22f, ey + (rand01() - 0.3f) * 0.16f,
                              ez + (rand01() - 0.5f) * 0.22f, 0.065f, k);
        }
        glBegin(GL_TRIANGLES);                   // Leaves near the bottom
        for (int l = 0; l < 7; l++) {
            float a = rand01() * 2.0f * BUSH_PI, y = 0.05f + rand01() * h * 0.5f;
            glColor3f(0.20f * k, (0.45f + rand01() * 0.15f) * k, 0.10f * k);
            glVertex3f(0, y, 0);
            glVertex3f(cosf(a - 0.45f) * 0.22f, y + 0.12f, sinf(a - 0.45f) * 0.22f);
            glVertex3f(cosf(a) * 0.42f, y + 0.06f, sinf(a) * 0.42f);
        }
        glEnd();
        glEndList();
    }
}

void drawMustardField() {
    glDisable(GL_LIGHTING);
    float k = nightDim();
    for (int p = 0; p < PLOTS; p++) {
        float x1 = plot[p][0], x2 = plot[p][1], z1 = plot[p][2], z2 = plot[p][3];

        // Green soil under the plants and a raised earth border (ail)
        glColor3f(0.27f * k, 0.40f * k, 0.10f * k);
        glBegin(GL_QUADS);
        glVertex3f(x1, 0.07f, z1); glVertex3f(x2, 0.07f, z1); glVertex3f(x2, 0.07f, z2); glVertex3f(x1, 0.07f, z2);
        glEnd();
        glColor3f(0.50f * k, 0.36f * k, 0.20f * k);
        glLineWidth(5.0f);
        glBegin(GL_LINE_LOOP);
        glVertex3f(x1 - 0.4f, 0.14f, z1 - 0.4f); glVertex3f(x2 + 0.4f, 0.14f, z1 - 0.4f);
        glVertex3f(x2 + 0.4f, 0.14f, z2 + 0.4f); glVertex3f(x1 - 0.4f, 0.14f, z2 + 0.4f);
        glEnd();
        glLineWidth(1.0f);

        // Plants stand close together at uneven places, with different heights
        int cols = (int)((x2 - x1) / 0.55f), rows = (int)((z2 - z1) / 0.55f);
        for (int i = 0; i < cols; i++) {
            for (int j = 0; j < rows; j++) {
                int id = p * 10000 + i * 137 + j;
                float x = x1 + (i + scatter(id, 6) * 1.3f - 0.15f) * 0.55f;
                float z = z1 + (j + scatter(id, 7) * 1.3f - 0.15f) * 0.55f;
                float size = 0.78f + 0.42f * scatter(id, 8);
                float sway = sinf(timeVal * 2.0f + x * 0.35f + z * 0.25f) * 4.0f;
                glPushMatrix();
                glTranslatef(x, 0.05f, z);
                glRotatef(sway, 0, 0, 1);
                glRotatef(scatter(id, 9) * 360.0f, 0, 1, 0);
                glScalef(size, size, size);
                glCallList(mustardList[(int)(scatter(id, 10) * 3.99f)]);
                glPopMatrix();
            }
        }
    }
    glEnable(GL_LIGHTING);
}

// Random-looking but fixed number between 0 and 1
float scatter(int i, int k) {
    float h = sinf(i * 12.9898f + k * 78.233f) * 43758.5453f;
    return h - floorf(h);
}

bool insideMustard(float x, float z) {
    for (int p = 0; p < PLOTS; p++)
        if (x > plot[p][0] - 0.8f && x < plot[p][1] + 0.8f && z > plot[p][2] - 0.8f && z < plot[p][3] + 0.8f) return true;
    return false;
}

// Small tufts of winter grass, scattered unevenly (not in rows)
void drawWinterGrass() {
    float k = nightDim();
    glDisable(GL_LIGHTING);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < 650; i++) {
        float x = FIELD_X_MIN + scatter(i, 1) * (FIELD_X_MAX - FIELD_X_MIN);
        float z = -70.0f + scatter(i, 2) * 114.0f;
        if (insideMustard(x, z)) continue;
        for (int b = 0; b < 5; b++) {
            float a = b * 1.3f + i;
            float h = 0.14f + 0.18f * scatter(i * 7 + b, 3);
            glColor3f(0.30f * k, 0.40f * k, 0.12f * k);
            glVertex3f(x - 0.035f, 0.03f, z); glVertex3f(x + 0.035f, 0.03f, z);
            glColor3f(0.58f * k, 0.62f * k, 0.26f * k);
            glVertex3f(x + cosf(a) * 0.17f, h, z + sinf(a) * 0.17f);
        }
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

// A few shining dew drops on the grass, only in the winter morning
void drawMorningDew() {
    if (timeOfDay != 0) return;
    float shine = (sinf(timeVal * 2.0f) + 1.0f) / 2.0f;
    glDisable(GL_LIGHTING);
    glPointSize(1.0f + shine * 1.2f);
    glColor3f(0.85f, 0.94f, 1.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 220; i++) {
        float x = FIELD_X_MIN + scatter(i, 4) * (FIELD_X_MAX - FIELD_X_MIN);
        float z = -70.0f + scatter(i, 5) * 114.0f;
        if (!insideMustard(x, z)) glVertex3f(x, 0.16f, z);
    }
    glEnd();
    glPointSize(1.0f);
    glEnable(GL_LIGHTING);
}
// --- Fruit trees, banana trees, berar houses and mountains ---
void drawFruit(float x,float y,float z,float sx,float sy,float sz,float red,float green,float blue) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glColor3f(red, green, blue);
    glutSolidSphere(1, 14, 12);
    glPopMatrix();
}

// All fruit trees are mango trees (the type argument is not used)
void drawFruitTree(float x, float z, float scale, int type) {
    (void)type;
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glScalef(scale, scale, scale);

    glCallList(mangoTreeList);   // Trunk, branches, crown and leaves

    // Mangoes hang on the tree only in their season (summer)
    if (mangoInSeason()) {
        // Plump oval mangoes hang beneath the foliage on short fine stems.
        // {x, y, z, ripeness} - hanging just under and around the crown
        const float mangoes[][4] = {
            {-2.86f,3.75f,0.99f,0.10f}, {-2.09f,3.50f,2.09f,0.25f},
            {-0.99f,3.85f,2.97f,0.18f}, {0.22f,3.45f,2.86f,0.35f},
            {1.43f,3.75f,2.64f,0.28f}, {2.42f,3.55f,1.76f,0.20f},
            {3.08f,3.90f,0.55f,0.12f}, {-3.08f,4.00f,-0.55f,0.18f},
            {-1.98f,3.60f,-2.09f,0.32f}, {-0.44f,3.80f,-2.97f,0.22f},
            {1.10f,3.50f,-2.53f,0.30f}, {2.53f,3.75f,-1.43f,0.25f},
            {1.76f,3.35f,0.88f,0.15f}, {-1.32f,3.35f,-0.88f,0.28f}
        };
        for (int i = 0; i < 14; ++i) {
            float ripe = mangoes[i][3];
            float mx = mangoes[i][0] * 0.96f, my = mangoes[i][1], mz = mangoes[i][2] * 0.96f;
            int count = 2 + i % 3;                          // Mangoes grow 2 to 4 together
            for (int j = 0; j < count; j++) {
                float a = j * 2.2f + i;
                float x = mx + cosf(a) * 0.14f, z = mz + sinf(a) * 0.14f;
                float y = my - 0.10f * j - 0.15f + 0.015f * sinf(timeVal * 3.0f + i + j);
                glDisable(GL_LIGHTING);
                glColor3f(0.22f * nightDim(), 0.30f * nightDim(), 0.07f * nightDim());
                glBegin(GL_LINES);
                glVertex3f(mx, my + 0.50f, mz); glVertex3f(x, y + 0.14f, z);
                glEnd();
                glEnable(GL_LIGHTING);
                float red = 0.42f + 0.50f * ripe * (j % 2 + 1);
                float green = 0.62f - 0.10f * ripe;
                glPushMatrix();
                glTranslatef(x, y, z);
                glRotatef(a * 57.0f, 0, 1, 0);
                glRotatef(12.0f, 0, 0, 1);
                drawFruit(0.0f, 0.02f, 0.0f, 0.095f, 0.130f, 0.080f, red, green, 0.09f);
                drawFruit(0.025f, -0.07f, 0.0f, 0.065f, 0.080f, 0.058f, red, green, 0.09f);   // Curved tip
                glPopMatrix();
            }
        }
    }
    glPopMatrix();
}

// Banana leaf: a long broad blade that rises and then droops, with a thin midrib
void drawBananaLeaf(float angleDeg, float length, float halfWidth, float lift, float droop, int shade) {
    float a = angleDeg * BUSH_PI / 180.0f;
    float dx = cosf(a), dz = sinf(a);
    float px = -dz, pz = dx;
    float k = nightDim();
    float g = 0.46f + 0.06f * shade;
    glDisable(GL_LIGHTING);

    // Two halves of the blade (one a bit darker) folded along the midrib
    for (int side = -1; side <= 1; side += 2) {
        float lit = (side < 0) ? 0.82f : 1.0f;
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 24; ++i) {
            float t = i / 24.0f;
            float profile = powf(fabsf(sinf(BUSH_PI * t)), 0.55f);
            float cy = 5.0f + lift * 2.2f * t - (droop + lift) * 2.0f * t * t;
            float w = halfWidth * 1.35f * profile * (i % 4 == 0 ? 0.88f : 1.0f);   // Torn edge
            float x = dx * length * t, z = dz * length * t;
            glColor3f(0.20f * lit * k, g * lit * k, 0.07f * k);
            glVertex3f(x, cy, z);
            glColor3f(0.12f * lit * k, (g - 0.10f) * lit * k, 0.05f * k);
            glVertex3f(x + px * w * side, cy - 0.30f * profile, z + pz * w * side);
        }
        glEnd();
    }

    glColor3f(0.48f * k, 0.66f * k, 0.18f * k);
    glLineWidth(2.0f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 20; ++i) {
        float t = i / 20.0f * 0.92f;
        float cy = 5.0f + lift * 2.2f * t - (droop + lift) * 2.0f * t * t;
        glVertex3f(dx * length * t, cy + 0.02f, dz * length * t);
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
    drawBananaTreeNew(x, z, scale); return;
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
    glColor3f(0.30f * nightDim(), 0.47f * nightDim(), 0.10f * nightDim());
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
    glPopMatrix();
}

// Traditional berar house: woven bamboo walls and a thatched roof
void drawBerarHouse(float x, float z, float angle) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotatef(angle, 0.0f, 1.0f, 0.0f);
    glColor3f(0.62f, 0.47f, 0.25f);
    houseWalls(3.3f, 5.5f);

    // Woven bamboo strips on all four walls
    glDisable(GL_LIGHTING);
    float k = nightDim();
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glColor3f(0.80f * k, 0.65f * k, 0.36f * k);
    for (float px = -2.9f; px < 3.0f; px += 0.28f) {
        glVertex3f(px, 0, -2.63f); glVertex3f(px, 3.3f, -2.63f);
        glVertex3f(px, 0,  2.63f); glVertex3f(px, 3.3f,  2.63f);
    }
    for (float pz = -2.5f; pz < 2.6f; pz += 0.28f) {
        glVertex3f(-3.03f, 0, pz); glVertex3f(-3.03f, 3.3f, pz);
        glVertex3f( 3.03f, 0, pz); glVertex3f( 3.03f, 3.3f, pz);
    }
    glColor3f(0.36f * k, 0.23f * k, 0.10f * k);
    for (float py = 0.35f; py < 3.3f; py += 0.7f) {
        glVertex3f(-3, py, -2.65f); glVertex3f(3, py, -2.65f);
        glVertex3f(-3, py,  2.65f); glVertex3f(3, py,  2.65f);
        glVertex3f(-3.05f, py, -2.6f); glVertex3f(-3.05f, py, 2.6f);
        glVertex3f( 3.05f, py, -2.6f); glVertex3f( 3.05f, py, 2.6f);
    }
    glEnd();
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);

    houseDoorWindows();
    houseRoof(3.3f, 5.5f, 0.50f, 0.32f, 0.13f, 34);
    glPopMatrix();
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

// Build the mountain range once into a display list.
// Color depends on the season (tint) and on the time of day (darker at evening and night).
void buildMountainList() {
    static const float tint[7][3] = {
        {1.00f, 1.00f, 1.00f},   // index 0 (unused)
        {1.15f, 1.05f, 0.85f},   // 1 Summer: a little dry
        {0.85f, 1.15f, 0.90f},   // 2 Monsoon: lush green
        {1.00f, 1.10f, 0.95f},   // 3 Autumn: fresh green
        {1.90f, 1.15f, 0.70f},   // 4 Late autumn: golden olive
        {1.60f, 1.00f, 1.10f},   // 5 Winter: dull and dry
        {1.00f, 1.30f, 0.90f}    // 6 Spring: light new green
    };
    float k = nightDim();
    float tr = tint[season][0] * k, tg = tint[season][1] * k, tb = tint[season][2] * k;

    if (mountainList == 0) mountainList = glGenLists(1);
    glNewList(mountainList, GL_COMPILE);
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
            float slopeShade = 0.88f + 0.12f * (x - xStart) / (xEnd - xStart);
            float c1 = shade1 * slopeShade, c2 = shade2 * slopeShade;
            glColor3f(fminf(1.0f, 0.10f * c1 * tr), fminf(1.0f, 0.31f * c1 * tg), fminf(1.0f, 0.10f * c1 * tb));
            glVertex3f(x, h1, z1);
            glColor3f(fminf(1.0f, 0.12f * c2 * tr), fminf(1.0f, 0.35f * c2 * tg), fminf(1.0f, 0.11f * c2 * tb));
            glVertex3f(x, h2, z2);
        }
        glEnd();
    }
    // Flat base under the mountain
    glColor3f(fminf(1.0f, 0.10f * tr), fminf(1.0f, 0.27f * tg), fminf(1.0f, 0.08f * tb));
    glBegin(GL_QUADS);
    glVertex3f(-105.0f, 0.48f, -110.0f); glVertex3f(-57.0f, 0.48f, -110.0f);
    glVertex3f(-57.0f, 0.48f, 110.0f);   glVertex3f(-105.0f, 0.48f, 110.0f);
    glEnd();
    glEnable(GL_LIGHTING);
    glEndList();
}

// Natural mountain range on the left side
void drawMountainRange() {
    glCallList(mountainList);
}

// --- Animated Characters & Objects ---
// ===== Wooden boats =====
// Curved hull along the Z axis: pointed, raised ends like a village boat
void drawHull(float len, float wid) {
    float k = nightDim();
    const int N = 24;
    float px[N + 1][3], py[N + 1][3], pz[N + 1];
    for (int i = 0; i <= N; i++) {
        float t = -1.0f + 2.0f * i / N;
        float w = wid * (1.0f - powf(fabsf(t), 2.4f)) + 0.04f;
        float rise = 0.9f * powf(fabsf(t), 3.0f);
        pz[i] = t * len * 0.5f;
        px[i][0] = -w;          py[i][0] = 0.75f + rise;      // Left edge
        px[i][1] = -w * 0.62f;  py[i][1] = 0.10f + rise;      // Left bottom
        px[i][2] = 0.0f;        py[i][2] = -0.08f + rise;     // Keel
    }
    glDisable(GL_LIGHTING);
    for (int side = -1; side <= 1; side += 2) {
        for (int band = 0; band < 2; band++) {
            float shade = (band == 0 ? 1.0f : 0.68f) * (side < 0 ? 0.85f : 1.0f) * k;
            glColor3f(0.50f * shade, 0.28f * shade, 0.11f * shade);
            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= N; i++) {
                glVertex3f(px[i][band] * -side, py[i][band], pz[i]);
                glVertex3f(px[i][band + 1] * -side, py[i][band + 1], pz[i]);
            }
            glEnd();
        }
        glColor3f(0.22f * k, 0.11f * k, 0.04f * k);           // Dark top rim and plank line
        glLineWidth(4.0f);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= N; i++) glVertex3f(px[i][0] * -side, py[i][0], pz[i]);
        glEnd();
        glLineWidth(1.5f);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= N; i++) glVertex3f(px[i][1] * -side * 1.02f, py[i][1] + 0.02f, pz[i]);
        glEnd();
    }
    glColor3f(0.62f * k, 0.42f * k, 0.20f * k);               // Wooden deck
    glBegin(GL_QUAD_STRIP);
    for (int i = 2; i <= N - 2; i++) {
        glVertex3f(px[i][0] * 0.86f, py[i][0] - 0.30f, pz[i]);
        glVertex3f(-px[i][0] * 0.86f, py[i][0] - 0.30f, pz[i]);
    }
    glEnd();
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

// Pal tola nouka: sail boat with a bamboo hood (chhoi) and a boatman
void drawBoat(float x, float z) {
    float k = nightDim();
    glPushMatrix();
    glTranslatef(x, 0.15f + sin(timeVal * 1.0f) * 0.08f, z);
    glScalef(1.15f, 1.15f, 1.15f);
    drawHull(10.0f, 1.5f);

    glDisable(GL_LIGHTING);
    // Chhoi (rounded hood)
    for (int i = 0; i < 8; i++) {
        float z1 = -3.0f + i * 0.28f, z2 = z1 + 0.28f;
        float shade = ((i % 2) ? 0.78f : 1.0f) * k;
        glColor3f(0.70f * shade, 0.52f * shade, 0.24f * shade);
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 12; j++) {
            float a = j * BUSH_PI / 12.0f;
            glVertex3f(cosf(a) * 1.20f, 0.60f + sinf(a) * 1.15f, z1);
            glVertex3f(cosf(a) * 1.20f, 0.60f + sinf(a) * 1.15f, z2);
        }
        glEnd();
    }

    // Mast and the yard poles
    glColor3f(0.34f * k, 0.20f * k, 0.08f * k);
    glLineWidth(5.0f);
    glBegin(GL_LINES);
    glVertex3f(0, 0.4f, 0.4f); glVertex3f(0, 7.4f, 0.4f);
    glVertex3f(-2.1f, 6.8f, 0.5f); glVertex3f(2.1f, 6.8f, 0.5f);
    glVertex3f(-2.4f, 2.4f, 0.5f); glVertex3f(2.4f, 2.4f, 0.5f);
    glEnd();

    // Square sail swollen by the wind, with red patches
    float belly = 1.3f + 0.15f * sinf(timeVal * 2.5f);
    for (int row = 0; row < 8; row++) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 12; i++) {
            float u = i / 12.0f;
            for (int e = 0; e < 2; e++) {
                float v = (row + e) / 8.0f;
                float half = 2.4f - 0.3f * v;
                float bz = 0.5f + belly * sinf(u * BUSH_PI) * sinf(v * 2.6f + 0.25f);
                float light = (0.72f + 0.28f * u) * k;
                if ((row / 2) % 2 == 0) glColor3f(0.86f * light, 0.16f * light, 0.12f * light);
                else glColor3f(0.93f * light, 0.84f * light, 0.64f * light);
                glVertex3f(-half + 2.0f * half * u, 2.4f + 4.4f * v, bz);
            }
        }
        glEnd();
    }

    // Ropes
    glLineWidth(1.0f);
    glColor3f(0.75f * k, 0.68f * k, 0.50f * k);
    glBegin(GL_LINES);
    glVertex3f(0, 7.4f, 0.4f); glVertex3f(0, 1.6f, 4.8f);
    glVertex3f(0, 7.4f, 0.4f); glVertex3f(0, 1.6f, -4.8f);
    glEnd();
    glEnable(GL_LIGHTING);

    // Boatman (majhi) at the back, rowing
    float stroke = sinf(timeVal * 2.5f);
    float arms[4] = {55.0f + 15.0f * stroke, 80.0f + 15.0f * stroke, 55.0f + 15.0f * stroke, 80.0f + 15.0f * stroke};
    glPushMatrix();
    glTranslatef(0, 0.65f, -3.9f);
    glRotatef(20.0f, 0, 1, 0);
    drawHuman(5, 0, POSE_ARMS, 0, arms);
    glColor3f(0.35f, 0.20f, 0.08f);
    drawLimb(0.05f, 1.9f, 0.5f, 1.5f + 0.4f * stroke, -0.7f, -1.2f + 0.5f * stroke, 0.05f, 0.05f);
    glColor3f(0.45f, 0.28f, 0.12f);
    glPushMatrix(); glTranslatef(1.5f + 0.4f * stroke, -0.7f, -1.2f + 0.5f * stroke); glScalef(0.12f, 0.6f, 0.4f); glutSolidCube(1.0f); glPopMatrix();
    glPopMatrix();
    glPopMatrix();
}

// Hurricane lantern (hariken): fishermen use it for fishing at night
void drawLantern(float x, float y, float z) {
    glColor3f(0.16f, 0.17f, 0.18f);
    drawLimb(x, y, z, x, y + 0.12f, z, 0.17f, 0.15f);
    drawLimb(x, y + 0.48f, z, x, y + 0.60f, z, 0.14f, 0.06f);
    drawLimb(x - 0.15f, y + 0.1f, z, x - 0.12f, y + 0.55f, z, 0.015f, 0.015f);
    drawLimb(x + 0.15f, y + 0.1f, z, x + 0.12f, y + 0.55f, z, 0.015f, 0.015f);
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 0.82f, 0.30f);
    drawFruit(x, y + 0.30f, z, 0.11f, 0.19f, 0.11f, 1.0f, 0.82f, 0.30f);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glColor4f(1.0f, 0.68f, 0.15f, 0.22f);
    glPushMatrix(); glTranslatef(x, y + 0.30f, z); glutSolidSphere(0.55f, 16, 12); glPopMatrix();
    glBegin(GL_TRIANGLE_FAN);                      // Warm light on the water around the boat
    glColor4f(1.0f, 0.65f, 0.20f, 0.30f); glVertex3f(x, 0.12f, z);
    glColor4f(1.0f, 0.65f, 0.20f, 0.0f);
    for (int i = 0; i <= 28; i++) {
        float a = i * 2.0f * BUSH_PI / 28.0f;
        glVertex3f(x + cosf(a) * 4.5f, 0.12f, z + sinf(a) * 4.5f);
    }
    glEnd();
    glDepthMask(GL_TRUE);
    glEnable(GL_LIGHTING);
}

// Point on the cast net. f: 0 = top (rope), 1 = weighted rim.  a = angle around
void netPoint(float cx, float cy, float cz, float radius, float height, float f, float a, float *p) {
    float uneven = 1.0f + (0.10f * sinf(3.0f * a + 0.7f) + 0.06f * sinf(5.0f * a + timeVal * 3.0f)) * f;
    float fold = 0.07f * sinf(11.0f * a + 2.0f * f) * sinf(f * BUSH_PI);
    p[0] = cx + cosf(a) * radius * f * uneven;
    p[1] = cy + height * (1.0f - powf(f, 1.7f)) + fold;
    p[2] = cz + sinf(a) * radius * f * uneven;
}

// Jhaki jal: thin diamond mesh, uneven edge, folds and small iron weights on the rim
void drawNet(float cx, float cy, float cz, float radius, float height) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    float k = nightDim() < 0.55f ? 0.55f : nightDim();
    float p[3], q[3];

    // Very faint film so the net looks like fine thread cloth
    glDepthMask(GL_FALSE);
    glColor4f(0.70f * k, 0.74f * k, 0.68f * k, 0.13f);
    for (int s = 0; s < 6; s++) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 48; i++) {
            float a = i * 2.0f * BUSH_PI / 48.0f;
            netPoint(cx, cy, cz, radius, height, s / 6.0f, a, p);       glVertex3fv(p);
            netPoint(cx, cy, cz, radius, height, (s + 1) / 6.0f, a, q); glVertex3fv(q);
        }
        glEnd();
    }
    glDepthMask(GL_TRUE);

    // Two sets of slanting threads crossing each other = diamond holes
    glLineWidth(1.0f);
    glColor4f(0.84f * k, 0.84f * k, 0.76f * k, 0.62f);
    for (int dir = -1; dir <= 1; dir += 2)
        for (int i = 0; i < 44; i++) {
            float a0 = i * 2.0f * BUSH_PI / 44.0f;
            glBegin(GL_LINE_STRIP);
            for (int s = 0; s <= 18; s++) {
                float f = s / 18.0f;
                netPoint(cx, cy, cz, radius, height, f, a0 + dir * f * 0.95f, p);
                glVertex3fv(p);
            }
            glEnd();
        }

    // Thick rim rope and lead weights
    glColor4f(0.55f * k, 0.50f * k, 0.38f * k, 1.0f);
    glLineWidth(2.5f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 88; i++) { netPoint(cx, cy, cz, radius, height, 1.0f, i * 2.0f * BUSH_PI / 88.0f, p); glVertex3fv(p); }
    glEnd();
    glPointSize(4.0f);
    glColor3f(0.30f * k, 0.31f * k, 0.33f * k);
    glBegin(GL_POINTS);
    for (int i = 0; i < 44; i++) { netPoint(cx, cy, cz, radius, height, 1.0f, i * 2.0f * BUSH_PI / 44.0f, p); glVertex3fv(p); }
    glEnd();
    glPointSize(1.0f);
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

// Water rings spreading where the net falls
void drawSplash(float cx, float cz, float radius, float age) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    float k = nightDim();
    glLineWidth(2.0f);
    for (int r = 0; r < 3; r++) {
        float a2 = age - r * 0.18f;
        if (a2 < 0.0f || a2 > 1.0f) continue;
        glColor4f(0.85f * k, 0.94f * k, 1.0f * k, 0.8f * (1.0f - a2));
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 48; i++) {
            float a = i * 2.0f * BUSH_PI / 48.0f;
            float rr = radius * (1.0f + 0.5f * a2) + 0.08f * sinf(a * 9.0f);
            glVertex3f(cx + cosf(a) * rr, 0.18f, cz + sinf(a) * rr);
        }
        glEnd();
    }
    if (age < 0.4f) {                              // Flying drops
        glPointSize(3.0f);
        glBegin(GL_POINTS);
        for (int i = 0; i < 70; i++) {
            float a = i * 2.39996f;
            float rr = radius * (1.0f + 0.35f * age + 0.1f * sinf(i * 3.1f));
            glVertex3f(cx + cosf(a) * rr, 0.2f + sinf(age / 0.4f * BUSH_PI) * (0.3f + 0.05f * (i % 9)), cz + sinf(a) * rr);
        }
        glEnd();
        glPointSize(1.0f);
    }
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

void drawFishingBoat(float x, float z) {
    float k = nightDim();
    float t = fmodf(timeVal + z, 9.0f) / 9.0f;     // 0 to 1 = one full throw
    float bob = sin(timeVal * 2.0f + z) * 0.08f;
    glPushMatrix();
    glTranslatef(x, 0.15f + bob, z);
    drawHull(8.0f, 1.3f);

    // Fisherman (jele) standing at the front, facing the open river (+X)
    float a = (t < 0.2f) ? 40.0f + 30.0f * sinf(t / 0.2f * BUSH_PI * 3.0f) : (t < 0.7f ? 92.0f : 55.0f + 20.0f * sinf(timeVal * 9.0f));
    float arms[4] = {a, a + 18.0f, a + 6.0f, a + 24.0f};
    glPushMatrix();
    glTranslatef(0.3f, 0.65f, 2.2f);
    glRotatef(90.0f, 0, 1, 0);
    drawHuman(5, 3, POSE_ARMS, 0, arms);
    glPopMatrix();

    // Second man sitting with the basket of fish
    glPushMatrix(); glTranslatef(0, 0.60f, -1.2f); drawHuman(0, 2, POSE_SIT, timeVal * 4.0f, 0); glPopMatrix();
    glColor3f(0.62f, 0.45f, 0.20f);
    drawLimb(0, 0.55f, 0.2f, 0, 0.90f, 0.2f, 0.40f, 0.60f);
    for (int i = 0; i < 7; i++)
        drawFruit(-0.28f + (i % 4) * 0.18f, 0.93f + 0.05f * (i / 4), 0.05f + 0.09f * (i % 3), 0.08f, 0.06f, 0.30f, 0.74f, 0.80f, 0.86f);
    if (isNight()) {
        glColor3f(0.40f, 0.28f, 0.12f);
        drawLimb(0.0f, 0.60f, -2.8f, 0.0f, 2.15f, -2.8f, 0.06f, 0.05f);
        drawLantern(0.0f, 2.15f, -2.8f);
    }
    glPopMatrix();

    // Where the two hands are (same angles as drawHuman)
    float neckZ = 0.88f * sinf(4.0f * DEG), neckY = 1.18f + 0.88f * cosf(4.0f * DEG);
    float hz0 = neckZ + 0.45f * sinf(a * DEG) + 0.42f * sinf((a + 18.0f) * DEG);
    float hy0 = neckY - 0.05f - 0.45f * cosf(a * DEG) - 0.42f * cosf((a + 18.0f) * DEG);
    float hx = x + 0.3f + hz0, hy = 0.80f + bob + hy0, hz = z + 2.2f;
    float wx = x + 6.4f;                           // Where the net lands

    if (t < 0.2f) {                                // Net gathered in the hands, hanging in folds
        float swing = 0.25f * sinf(t / 0.2f * BUSH_PI * 3.0f);
        drawNet(hx + 0.15f + swing, hy - 1.55f, hz, 0.38f, 1.55f);
    } else if (t < 0.38f) {                        // Flying and opening like an umbrella
        float u = (t - 0.2f) / 0.18f;
        float cx = hx + (wx - hx) * u;
        float cy = (hy - 1.55f) * (1 - u) + 0.2f * u + 2.6f * sinf(u * BUSH_PI);
        float radius = 0.4f + 3.0f * sinf(u * BUSH_PI * 0.5f);
        float height = 1.55f * (1 - u) + 0.35f;
        drawNet(cx, cy, hz, radius, height);
    } else if (t < 0.62f) {                        // Lies on the water and slowly sinks
        float u = (t - 0.38f) / 0.24f;
        drawNet(wx, 0.17f - 0.08f * u, hz, 3.4f - 0.3f * u, 0.35f * (1.0f - u) + 0.04f);
        drawSplash(wx, hz, 3.4f, u * 1.8f);
    } else {                                       // Pulled back, closing into a cone with fish
        float u = (t - 0.62f) / 0.38f;
        float cx = wx + (hx + 0.5f - wx) * u, cy = 0.1f + 0.25f * u;
        float radius = 3.1f * (1 - u) * (1 - u) + 0.45f, height = 0.15f + 1.5f * u;
        drawNet(cx, cy, hz, radius, height);
        if (u > 0.2f)
            for (int i = 0; i < 7; i++) {
                float j = fabsf(sinf(timeVal * 9.0f + i * 1.7f));
                drawFruit(cx + cosf(i * 0.9f) * radius * 0.45f, cy + 0.12f + j * 0.35f,
                          hz + sinf(i * 0.9f) * radius * 0.45f, 0.22f, 0.07f, 0.06f, 0.82f * k, 0.86f * k, 0.92f * k);
            }
    }

    // Rope from the hands to the top of the net
    float ex = hx, ey = hy;
    if (t < 0.2f) { ex = hx + 0.15f + 0.25f * sinf(t / 0.2f * BUSH_PI * 3.0f); ey = hy; }
    else if (t < 0.38f) { float u = (t - 0.2f) / 0.18f; ex = hx + (wx - hx) * u; ey = (hy - 1.55f) * (1 - u) + 0.2f * u + 2.6f * sinf(u * BUSH_PI) + 1.55f * (1 - u) + 0.35f; }
    else if (t < 0.62f) { ex = wx; ey = 0.2f; }
    else { float u = (t - 0.62f) / 0.38f; ex = wx + (hx + 0.5f - wx) * u; ey = 0.25f + 1.75f * u; }
    glDisable(GL_LIGHTING);
    glColor3f(0.80f * k, 0.72f * k, 0.50f * k);
    glLineWidth(2.0f);
    glBegin(GL_LINES); glVertex3f(hx, hy, hz); glVertex3f(ex, ey, hz); glEnd();
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

// ===== Walking along points with short rests (animals and villagers) =====
struct Walk {
    float x, z, heading;   // Position and facing (degrees, 0 = +Z)
    float step;            // Leg animation phase
    float rest;            // 0 = walking, rises to 1 in the middle of a rest
    bool moving;
};

Walk wander(const float pts[][2], int n, float speed, float pause, float offset, float stepRate) {
    float total = 0;
    for (int i = 0; i < n; i++) {
        float dx = pts[(i + 1) % n][0] - pts[i][0], dz = pts[(i + 1) % n][1] - pts[i][1];
        total += sqrtf(dx*dx + dz*dz) / speed + pause;
    }
    float t = fmodf(timeVal + offset, total);
    if (t < 0) t += total;
    Walk w = {pts[0][0], pts[0][1], 0, 0, 0, false};
    float walked = 0;
    for (int i = 0; i < n; i++) {
        const float *a = pts[i], *b = pts[(i + 1) % n], *p = pts[(i + n - 1) % n];
        float dx = b[0] - a[0], dz = b[1] - a[1];
        float len = sqrtf(dx*dx + dz*dz), dur = len / speed;
        float now = atan2f(dx, dz) / DEG, before = atan2f(a[0] - p[0], a[1] - p[1]) / DEG;
        if (t < dur) {                                   // Walking from a to b
            float turn = t / 0.7f; if (turn > 1) turn = 1;
            float diff = fmodf(now - before + 540.0f, 360.0f) - 180.0f;
            w.x = a[0] + dx * t / dur; w.z = a[1] + dz * t / dur;
            w.heading = before + diff * turn;
            w.step = (walked + len * t / dur) * stepRate;
            w.moving = true;
            return w;
        }
        t -= dur; walked += len;
        if (t < pause) {                                 // Resting at b
            w.x = b[0]; w.z = b[1]; w.heading = now; w.step = walked * stepRate;
            w.rest = sinf(t / pause * BUSH_PI) * 2.0f; if (w.rest > 1) w.rest = 1;
            return w;
        }
        t -= pause;
    }
    return w;
}

// Ellipsoid in the current color
void blob(float x, float y, float z, float sx, float sy, float sz) {
    glPushMatrix(); glTranslatef(x, y, z); glScalef(sx, sy, sz); glutSolidSphere(1.0f, 14, 10); glPopMatrix();
}

// Tapered limb with rounded ends
void limbR(float ax, float ay, float az, float bx, float by, float bz, float r1, float r2) {
    drawLimb(ax, ay, az, bx, by, bz, r1, r2);
    blob(ax, ay, az, r1, r1, r1);
    blob(bx, by, bz, r2, r2, r2);
}

// Cow or goat, built facing +X. kind 0 = cow (deshi, with hump), 1 = goat
void drawQuadruped(int kind, int coat, const Walk &w, bool lying) {
    static const float cowCoat[3][3]  = {{0.55f, 0.27f, 0.12f}, {0.82f, 0.78f, 0.70f}, {0.26f, 0.16f, 0.11f}};
    static const float goatCoat[3][3] = {{0.10f, 0.09f, 0.09f}, {0.50f, 0.30f, 0.16f}, {0.86f, 0.82f, 0.74f}};
    bool goat = (kind == 1);
    const float *c = goat ? goatCoat[coat % 3] : cowCoat[coat % 3];
    float r = c[0], g = c[1], b = c[2];
    float graze = lying ? 0.0f : w.rest;                 // Head goes down to eat grass while resting
    float chew = sinf(timeVal * 11.0f + coat);
    float drop = lying ? -0.72f : (w.moving ? 0.035f * fabsf(sinf(w.step)) : 0.0f);

    glPushMatrix();
    glTranslatef(0, drop, 0);

    // Body: belly, chest and hips
    glColor3f(r, g, b);
    blob(0.0f, 1.20f, 0, 0.92f, 0.52f, goat ? 0.40f : 0.46f);
    blob(0.52f, 1.28f, 0, 0.50f, 0.53f, 0.40f);
    blob(-0.58f, 1.30f, 0, 0.46f, 0.48f, 0.42f);
    if (!goat) blob(0.46f, 1.76f, 0, 0.33f, 0.25f, 0.20f);   // Hump
    glColor3f(r * 0.5f + 0.42f * !goat, g * 0.5f + 0.34f * !goat, b * 0.5f + 0.27f * !goat);
    blob(-0.05f, 0.92f, 0, 0.62f, 0.24f, 0.34f);             // Lighter belly
    if (!goat) { glColor3f(0.86f, 0.58f, 0.55f); blob(-0.45f, 0.76f, 0, 0.22f, 0.14f, 0.20f); }  // Udder

    // Neck and head
    float hx = 1.38f + 0.30f * graze, hy = 1.92f - 1.30f * graze + (graze > 0.8f ? 0.04f * chew : 0.0f);
    float turn = lying ? 0.12f * sinf(timeVal * 1.4f + coat) : 0.06f * sinf(timeVal * 2.0f + coat);
    glColor3f(r, g, b);
    limbR(0.72f, 1.40f, 0, hx, hy, turn, goat ? 0.27f : 0.33f, goat ? 0.17f : 0.22f);
    if (!goat) blob((0.8f + hx) * 0.5f + 0.1f, (1.25f + hy) * 0.5f - 0.18f, turn * 0.5f, 0.22f, 0.26f, 0.07f);  // Dewlap
    float mx = hx + 0.45f - 0.22f * graze, my = hy - 0.24f - 0.14f * graze;
    limbR(hx, hy + 0.04f, turn, mx, my, turn * 1.4f, goat ? 0.20f : 0.25f, goat ? 0.10f : 0.15f);
    if (goat) glColor3f(r * 0.6f + 0.12f, g * 0.6f + 0.09f, b * 0.6f + 0.08f);
    else glColor3f(0.30f, 0.20f, 0.18f);
    blob(mx + 0.03f, my - 0.01f + 0.012f * chew, turn * 1.4f, goat ? 0.10f : 0.15f, goat ? 0.085f : 0.12f, goat ? 0.10f : 0.16f);
    for (int s = -1; s <= 1; s += 2) {
        glColor3f(0.03f, 0.02f, 0.02f);                      // Eyes and nostrils
        blob(hx + 0.18f, hy + 0.06f, turn + s * (goat ? 0.165f : 0.205f), 0.045f, 0.04f, 0.03f);
        blob(mx + (goat ? 0.11f : 0.16f), my + 0.03f, turn * 1.4f + s * 0.06f, 0.02f, 0.025f, 0.025f);
        glColor3f(r * 0.85f, g * 0.85f, b * 0.85f);          // Ears
        float flap = 0.05f * sinf(timeVal * 6.0f + s + coat);
        if (goat) limbR(hx - 0.02f, hy + 0.10f, turn + s * 0.16f, hx + 0.02f, hy - 0.22f + flap, turn + s * 0.30f, 0.07f, 0.045f);
        else      limbR(hx - 0.05f, hy + 0.10f, turn + s * 0.20f, hx - 0.12f, hy + 0.08f + flap, turn + s * 0.50f, 0.09f, 0.04f);
        if (goat) {                                          // Short horns bent back
            glColor3f(0.45f, 0.38f, 0.28f);
            drawLimb(hx, hy + 0.18f, turn + s * 0.09f, hx - 0.14f, hy + 0.40f, turn + s * 0.13f, 0.05f, 0.012f);
        } else {                                             // Curved horns
            glColor3f(0.88f, 0.83f, 0.68f);
            drawLimb(hx, hy + 0.19f, turn + s * 0.13f, hx - 0.02f, hy + 0.36f, turn + s * 0.32f, 0.065f, 0.045f);
            drawLimb(hx - 0.02f, hy + 0.36f, turn + s * 0.32f, hx + 0.08f, hy + 0.54f, turn + s * 0.30f, 0.045f, 0.008f);
        }
    }
    if (goat) { glColor3f(r * 0.7f, g * 0.7f, b * 0.7f); drawLimb(mx - 0.08f, my - 0.08f, turn, mx - 0.10f, my - 0.32f, turn, 0.055f, 0.008f); }  // Beard

    // Tail
    float swish = 0.28f * sinf(timeVal * 5.0f + coat * 2.0f);
    glColor3f(r, g, b);
    if (goat) limbR(-0.95f, 1.52f, 0, -1.14f, 1.78f, swish * 0.4f, 0.07f, 0.035f);
    else {
        limbR(-0.96f, 1.55f, 0, -1.14f, 1.15f, swish * 0.4f, 0.075f, 0.045f);
        limbR(-1.14f, 1.15f, swish * 0.4f, -1.16f, 0.62f, swish, 0.045f, 0.03f);
        glColor3f(0.10f, 0.07f, 0.05f);
        blob(-1.16f, 0.50f, swish, 0.08f, 0.18f, 0.08f);
    }

    // Legs with knees and hooves
    for (int i = 0; i < 4; i++) {
        float lx = (i < 2) ? 0.58f : -0.62f, lz = (i % 2) ? 0.26f : -0.26f;
        glColor3f(r * 0.92f, g * 0.92f, b * 0.92f);
        if (lying) {                                         // Legs folded under the body
            limbR(lx, 1.00f, lz, lx + 0.42f, 0.86f, lz * 1.7f, 0.17f, 0.11f);
            limbR(lx + 0.42f, 0.86f, lz * 1.7f, lx + 0.02f, 0.80f, lz * 1.9f, 0.10f, 0.07f);
            continue;
        }
        float p = w.step + ((i == 0 || i == 3) ? 0.0f : BUSH_PI);
        float swing = w.moving ? 0.26f * sinf(p) : 0.0f;
        float up = (w.moving && cosf(p) > 0) ? 0.18f * cosf(p) : 0.0f;
        float kx = lx + swing * 0.45f + ((i < 2) ? up * 0.7f : -0.10f), ky = 0.60f + up * 0.3f - drop;
        float fx = lx + swing, fy = 0.10f + up - drop;
        limbR(lx, 1.10f, lz, kx, ky, lz, goat ? 0.14f : 0.19f, goat ? 0.07f : 0.10f);
        limbR(kx, ky, lz, fx, fy, lz, goat ? 0.065f : 0.095f, goat ? 0.05f : 0.075f);
        glColor3f(0.09f, 0.07f, 0.06f);
        drawLimb(fx, fy + 0.02f, lz, fx + 0.03f, fy - 0.09f, lz, goat ? 0.065f : 0.095f, goat ? 0.08f : 0.115f);
    }
    glPopMatrix();
}

void placeAnimal(int kind, int coat, const Walk &w, float scale, bool lying) {
    glPushMatrix();
    glTranslatef(w.x, 0.04f, w.z);
    glRotatef(w.heading - 90.0f, 0, 1, 0);
    glScalef(scale, scale, scale);
    drawQuadruped(kind, coat, w, lying);
    drawAnimalMarkings(kind, coat, w, lying);
    glPopMatrix();
}

// kind 0 = hen, 1 = rooster, 2 = chick. Built facing +Z
void drawFowl(int kind, int coat, const Walk &w, bool sitting) {
    static const float feather[4][3] = {{0.62f, 0.34f, 0.14f}, {0.74f, 0.30f, 0.06f}, {0.98f, 0.82f, 0.25f}, {0.88f, 0.84f, 0.76f}};
    const float *c = feather[(kind == 0 && coat) ? 3 : kind];
    float peck = 0.0f;
    if (!sitting && !w.moving) { float s = sinf(timeVal * 9.0f + coat * 2.0f + kind); peck = w.rest * (s > 0 ? s : 0); }
    float bobz = w.moving ? 0.06f * sinf(w.step * 2.0f) : 0.0f;   // Head moves with each step
    float drop = sitting ? -0.24f : 0.0f;

    glPushMatrix();
    glTranslatef(0, drop, 0);
    glColor3f(c[0], c[1], c[2]);
    glPushMatrix(); glTranslatef(0, 0.50f, 0); glRotatef(-12.0f + 28.0f * peck, 1, 0, 0); blob(0, 0, 0, 0.24f, 0.23f, 0.34f); glPopMatrix();
    float hy = 0.90f - 0.72f * peck, hz = 0.34f + 0.20f * peck + bobz;
    if (sitting) { hy = 0.76f; hz = 0.24f; }
    if (kind == 1) glColor3f(0.92f, 0.52f, 0.08f);
    limbR(0, 0.56f, 0.20f, 0, hy, hz, 0.15f, 0.09f);
    blob(0, hy + 0.02f, hz + 0.02f, 0.11f, 0.11f, 0.12f);
    glColor3f(0.96f, 0.66f, 0.10f);                           // Beak
    drawLimb(0, hy, hz + 0.11f, 0, hy - 0.04f, hz + 0.24f, 0.045f, 0.004f);
    glColor3f(0.03f, 0.02f, 0.02f);
    blob(-0.095f, hy + 0.05f, hz + 0.07f, 0.022f, 0.022f, 0.022f);
    blob( 0.095f, hy + 0.05f, hz + 0.07f, 0.022f, 0.022f, 0.022f);
    if (kind != 2) {
        float big = (kind == 1) ? 1.5f : 1.0f;
        glColor3f(0.86f, 0.06f, 0.05f);                       // Comb and wattle
        for (int i = 0; i < 3; i++) blob(0, hy + 0.13f + (i == 1 ? 0.025f : 0.0f), hz + 0.08f - i * 0.06f, 0.025f * big, 0.045f * big, 0.035f * big);
        blob(0, hy - 0.10f, hz + 0.10f, 0.025f * big, 0.055f * big, 0.025f * big);
        for (int i = 0; i < 7; i++) {                         // Tail feathers
            float s = (i - 3) * 0.045f;
            if (kind == 1) {
                glColor3f(0.03f, 0.22f + 0.02f * i, 0.16f);
                drawLimb(s * 0.4f, 0.58f, -0.25f, s, 1.02f - fabsf(s), -0.46f, 0.07f, 0.05f);
                drawLimb(s, 1.02f - fabsf(s), -0.46f, s * 1.6f, 0.60f + 0.03f * i, -0.78f, 0.05f, 0.006f);
            } else {
                glColor3f(c[0] * 0.65f, c[1] * 0.65f, c[2] * 0.65f);
                drawLimb(s * 0.4f, 0.55f, -0.22f, s, 0.84f - fabsf(s), -0.50f, 0.07f, 0.012f);
            }
        }
    }
    glColor3f(c[0] * 0.78f, c[1] * 0.78f, c[2] * 0.78f);     // Wings flutter now and then
    float flap = (w.moving && sinf(timeVal * 1.7f + coat * 3 + kind) > 0.85f) ? 35.0f * fabsf(sinf(timeVal * 22.0f)) : 0.0f;
    for (int s = -1; s <= 1; s += 2) {
        glPushMatrix(); glTranslatef(s * 0.20f, 0.58f, 0.02f); glRotatef(s * flap, 0, 0, 1);
        blob(s * 0.04f, -0.07f, -0.04f, 0.07f, 0.15f, 0.27f);
        glPopMatrix();
    }
    if (!sitting)
        for (int s = -1; s <= 1; s += 2) {                    // Legs and toes
            float p = w.step * 2.0f + (s > 0 ? BUSH_PI : 0);
            float fz = w.moving ? 0.14f * sinf(p) : 0.0f;
            float fy = 0.04f + ((w.moving && cosf(p) > 0) ? 0.09f * cosf(p) : 0.0f);
            glColor3f(0.92f, 0.66f, 0.12f);
            drawLimb(s * 0.10f, 0.36f, -0.02f, s * 0.11f, fy, fz, 0.034f, 0.024f);
            for (int t = -1; t <= 1; t++) drawLimb(s * 0.11f, fy, fz, s * 0.11f + t * 0.07f, fy - 0.02f, fz + 0.14f, 0.018f, 0.006f);
        }
    glPopMatrix();
}

void placeFowl(int kind, int coat, const Walk &w, float scale, bool sitting) {
    glPushMatrix();
    glTranslatef(w.x, 0.04f, w.z);
    glRotatef(w.heading, 0, 1, 0);
    glScalef(scale, scale, scale);
    drawFowl(kind, coat, w, sitting);
    drawFowlMarkings(kind, coat, w, sitting);
    glPopMatrix();
}

// All cows, goats, hens, a rooster and chicks. At night they sit down and sleep.
void drawFarmAnimals() {
    static const float cow1[4][2]  = {{15.5f, 20.0f}, {21.0f, 20.5f}, {20.0f, 23.5f}, {15.0f, 23.0f}};
    static const float cow2[4][2]  = {{26.5f, 28.0f}, {22.0f, 31.5f}, {20.0f, 28.5f}, {25.0f, 25.0f}};
    static const float goat1[4][2] = {{11.0f, 17.0f}, {14.0f, 18.0f}, {13.0f, 21.5f}, {10.5f, 20.0f}};
    static const float goat2[4][2] = {{24.0f, 17.0f}, {27.0f, 22.0f}, {24.5f, 21.5f}, {22.5f, 18.0f}};
    static const float goat3[3][2] = {{13.5f, 31.0f}, {18.0f, 33.0f}, {12.0f, 35.0f}};
    static const float hen1[4][2]  = {{10.0f, 24.0f}, {12.5f, 26.0f}, {11.0f, 28.5f}, {9.5f, 26.5f}};
    static const float hen2[4][2]  = {{14.0f, 27.0f}, {17.0f, 28.0f}, {15.5f, 30.0f}, {12.5f, 29.0f}};
    static const float cock[4][2]  = {{16.0f, 25.0f}, {18.5f, 26.0f}, {17.0f, 27.0f}, {14.0f, 24.5f}};
    bool night = isNight();
    if (night) {
        Walk a = {18.0f, 22.0f, 100.0f, 0, 0, false}, b = {24.0f, 29.0f, -60.0f, 0, 0, false};
        Walk d = {13.0f, 18.5f, 40.0f, 0, 0, false}, e = {25.0f, 19.5f, 150.0f, 0, 0, false};
        placeAnimal(0, 0, a, 1.15f, true);  placeAnimal(0, 1, b, 1.10f, true);
        placeAnimal(1, 0, d, 0.68f, true);  placeAnimal(1, 1, e, 0.65f, true);
        for (int i = 0; i < 3; i++) {                         // Hens sleeping close together
            Walk h = {11.0f + i * 0.75f, 27.0f + 0.2f * (i % 2), 20.0f * i, 0, 0, false};
            placeFowl(i == 2 ? 1 : 0, i, h, 0.95f, true);
        }
        return;
    }
    placeAnimal(0, 0, wander(cow1, 4, 1.7f, 3.0f, 0.0f, 3.6f), 1.15f, false);
    placeAnimal(0, 1, wander(cow2, 4, 1.5f, 3.5f, 7.0f, 3.6f), 1.10f, false);
    placeAnimal(1, 0, wander(goat1, 4, 2.2f, 2.0f, 2.0f, 5.0f), 0.68f, false);
    placeAnimal(1, 1, wander(goat2, 4, 2.4f, 2.2f, 5.0f, 5.0f), 0.65f, false);
    placeAnimal(1, 2, wander(goat3, 3, 2.0f, 2.5f, 9.0f, 5.0f), 0.60f, false);
    placeFowl(0, 0, wander(hen1, 4, 2.2f, 1.8f, 0.0f, 6.0f), 0.95f, false);
    for (int i = 0; i < 3; i++)                               // Chicks following the mother hen
        placeFowl(2, i, wander(hen1, 4, 2.2f, 1.8f, -0.45f - 0.30f * i, 8.0f), 0.38f, false);
    placeFowl(0, 1, wander(hen2, 4, 2.5f, 1.5f, 3.0f, 6.0f), 0.90f, false);
    placeFowl(1, 0, wander(cock, 4, 2.7f, 1.4f, 6.0f, 6.0f), 1.10f, false);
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

// Round disc that always faces the camera. alphaOut gives a soft edge
void skyDisc(float x, float y, float z, float radius, float r, float g, float b, float alphaIn, float alphaOut) {
    float dx = cameraX - x, dy = cameraY - y, dz = cameraZ - z;
    float d = sqrtf(dx*dx + dy*dy + dz*dz);
    dx /= d; dy /= d; dz /= d;
    float ux = -dz, uz = dx, ul = sqrtf(ux*ux + uz*uz) + 0.0001f;
    ux /= ul; uz /= ul;
    float vx = dy*uz, vy = dz*ux - dx*uz, vz = -dy*ux;
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(r, g, b, alphaIn);
    glVertex3f(x, y, z);
    glColor4f(r, g, b, alphaOut);
    for (int i = 0; i <= 48; i++) {
        float a = i * 2.0f * 3.14159265f / 48.0f;
        float c = cosf(a) * radius, s = sinf(a) * radius;
        glVertex3f(x + ux*c + vx*s, y + vy*s, z + uz*c + vz*s);
    }
    glEnd();
}

void drawSunAndMoon() {
    if (season == 2 && isRaining && timeOfDay != 3) return;   // Rain clouds hide the sun
    // {direction east(+x)/west(-x), height angle, north(-z)} for morning, day, evening, night
    static const float place[4][3] = {
        { 60.0f, 20.0f, -80.0f},    // Morning: rising in the east, over the river
        { 40.0f, 42.0f, -80.0f},    // Day: high in the sky
        {-55.0f, 21.0f, -80.0f},    // Evening: going down in the west, over the mountain
        { 25.0f, 33.0f, -80.0f}     // Night: moon
    };
    float flat = sqrtf(place[timeOfDay][0] * place[timeOfDay][0] + place[timeOfDay][2] * place[timeOfDay][2]);
    float dist = 420.0f;
    float el = place[timeOfDay][1] * 3.14159265f / 180.0f;
    float x = cameraX + place[timeOfDay][0] / flat * cosf(el) * dist;
    float z = cameraZ + place[timeOfDay][2] / flat * cosf(el) * dist;
    float y = cameraY + sinf(el) * dist;

    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    if (timeOfDay != 3) {
        float r = 1.0f, g = 0.96f, b = 0.72f;                     // Day
        if (timeOfDay == 0) { g = 0.78f; b = 0.42f; }             // Morning: golden
        if (timeOfDay == 2) { g = 0.48f; b = 0.16f; }             // Evening: red-orange
        skyDisc(x, y, z, 34.0f, r, g, b, 0.40f, 0.0f);            // Glow
        skyDisc(x, y, z, 11.0f, r, g, b, 1.0f, 1.0f);             // Sun
        skyDisc(x, y, z, 12.5f, r, g, b, 0.60f, 0.0f);
    } else {
        skyDisc(x, y, z, 22.0f, 0.75f, 0.80f, 1.0f, 0.22f, 0.0f);
        skyDisc(x, y, z, 9.0f, 0.92f, 0.93f, 0.88f, 1.0f, 1.0f);   // Full moon with grey marks
        skyDisc(x - 2.5f, y + 2.0f, z, 2.4f, 0.70f, 0.72f, 0.72f, 0.7f, 0.2f);
        skyDisc(x + 3.0f, y - 1.5f, z, 1.8f, 0.70f, 0.72f, 0.72f, 0.7f, 0.2f);
        skyDisc(x - 0.5f, y - 3.5f, z, 1.4f, 0.70f, 0.72f, 0.72f, 0.7f, 0.2f);
    }
    glDepthMask(GL_TRUE);
    if (season == 5 || (season == 4 && timeOfDay == 0)) { if (!topView) glEnable(GL_FOG); }
    glEnable(GL_LIGHTING);
}

// Street lamp: the bulb glows with a soft halo at night
void drawStreetLight(float x, float z) {
    glPushMatrix();
    glTranslatef(x, 0, z);
    bool night = dayNightCycle > 0.7f;

    // Pole
    glColor3f(0.2f, 0.2f, 0.2f);
    glBegin(GL_QUADS);
    glVertex3f(-0.1f, 0, -0.1f); glVertex3f(0.1f, 0, -0.1f); glVertex3f(0.1f, 5, -0.1f); glVertex3f(-0.1f, 5, -0.1f);
    glVertex3f(-0.1f, 0, 0.1f);  glVertex3f(0.1f, 0, 0.1f);  glVertex3f(0.1f, 5, 0.1f);  glVertex3f(-0.1f, 5, 0.1f);
    glEnd();

    // Bulb
    glPushMatrix();
    glTranslatef(0, 5, 0);
    if (night) {
        // Glowing bulb
        glEnable(GL_LIGHTING);
        setWindowGlow(true);
        glColor3f(1, 0.78f, 0.18f);
        glutSolidSphere(0.38f, 20, 20);
        setWindowGlow(false);

        // Transparent halo around the bulb
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glColor4f(1, 0.72f, 0.12f, 0.22f);
        glutSolidSphere(0.72f, 20, 20);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    } else {
        setWindowGlow(false);
        glColor3f(0.3f, 0.3f, 0.3f);
        glutSolidSphere(0.3f, 10, 10);
    }
    glPopMatrix();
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


// ===== Umbrella: carried in rain and in winter (against fog and dew) =====
bool noUmbrella = false;                    // true for people who are playing
bool umbrellaTime() {
    return isRaining;                       // Umbrellas only when it rains
}

// (hx, hy, hz) = the hand holding it, topY = height where the umbrella opens
void drawUmbrella(float hx, float hy, float topY, float hz, int color) {
    static const float col[6][3] = {
        {0.10f, 0.10f, 0.12f}, {0.85f, 0.10f, 0.12f}, {0.10f, 0.30f, 0.80f},
        {0.95f, 0.70f, 0.05f}, {0.55f, 0.15f, 0.60f}, {0.05f, 0.55f, 0.35f}
    };
    float k = nightDim();
    glDisable(GL_LIGHTING);

    // Handle
    glColor3f(0.30f * k, 0.18f * k, 0.08f * k);
    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex3f(hx, hy - 0.12f, hz); glVertex3f(0.0f, topY + 0.15f, 0.0f);
    glEnd();
    glLineWidth(1.0f);

    // Round canopy in 8 panels
    const float size = 1.0f;
    float r = 1.05f * size;
    for (int i = 0; i < 8; i++) {
        float a1 = i * BUSH_PI / 4.0f, a2 = (i + 1) * BUSH_PI / 4.0f;
        float am = (a1 + a2) * 0.5f;
        float lit = ((i % 2) ? 0.75f : 1.0f) * k;
        glColor3f(col[color % 6][0] * lit, col[color % 6][1] * lit, col[color % 6][2] * lit);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0, topY + 0.50f * size, 0);
        glVertex3f(cosf(a1) * r * 0.65f, topY + 0.34f * size, sinf(a1) * r * 0.65f);
        glVertex3f(cosf(a1) * r, topY, sinf(a1) * r);
        glVertex3f(cosf(am) * r * 0.92f, topY + 0.08f * size, sinf(am) * r * 0.92f);
        glVertex3f(cosf(a2) * r, topY, sinf(a2) * r);
        glVertex3f(cosf(a2) * r * 0.65f, topY + 0.34f * size, sinf(a2) * r * 0.65f);
        glEnd();
    }
    glEnable(GL_LIGHTING);
}

// ===== Villagers with bending knees and elbows =====
// type: 0 man (shirt + lungi), 1 woman (saree), 2 farmer, 3 boy, 4 girl
// pose: 0 walk, 1 stand, 2 sit on the ground, 3 cut paddy, 4 custom arms (fisherman)

void ball(float x, float y, float z, float r) {
    glPushMatrix(); glTranslatef(x, y, z); glutSolidSphere(r, 10, 8); glPopMatrix();
}

// Rounded body part from one joint to the next
void bone(const float *a, const float *b, float r1, float r2) {
    drawLimb(a[0], a[1], a[2], b[0], b[1], b[2], r1, r2);
    ball(b[0], b[1], b[2], r2);
}

// New point: start from p and go "len" at an angle (0 = straight down, + = forward)
void joint(const float *p, float len, float angle, float *out) {
    out[0] = p[0];
    out[1] = p[1] - len * cosf(angle * DEG);
    out[2] = p[2] + len * sinf(angle * DEG);
}

// Kachi (sickle) gripped in the fist: wooden handle through the hand, curved iron blade
void drawSickle(const float *hand) {
    float k = nightDim();
    float x = hand[0], y = hand[1], z = hand[2];
    glColor3f(0.45f, 0.26f, 0.10f);                         // Handle
    drawLimb(x, y, z - 0.13f, x, y, z + 0.17f, 0.042f, 0.036f);
    ball(x, y, z - 0.13f, 0.048f);
    glColor3f(0.20f, 0.20f, 0.22f);                         // Iron ring
    drawLimb(x, y, z + 0.15f, x, y, z + 0.20f, 0.045f, 0.045f);
    glDisable(GL_LIGHTING);
    glBegin(GL_QUAD_STRIP);                                 // Crescent blade, thinner at the tip
    for (int i = 0; i <= 18; i++) {
        float u = i / 18.0f, a = (-15.0f + 205.0f * u) * DEG;
        float outer = 0.24f, inner = 0.24f - 0.075f * (1.0f - u * u) - 0.004f;
        float cx = x - 0.23f, cz = z + 0.27f;
        glColor3f(0.50f * k, 0.53f * k, 0.57f * k); glVertex3f(cx + outer * cosf(a), y, cz + outer * sinf(a));
        glColor3f(0.92f * k, 0.94f * k, 0.97f * k); glVertex3f(cx + inner * cosf(a), y + 0.012f, cz + inner * sinf(a));
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

// A handful of cut paddy held in the left fist
void drawPaddyBunch(const float *hand) {
    float k = nightDim();
    glDisable(GL_LIGHTING);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    for (int i = 0; i < 22; i++) {
        float a = i * 2.39996f, d = 0.02f + 0.004f * i;
        glColor3f(0.70f * k, 0.62f * k, 0.14f * k);
        glVertex3f(hand[0] + cosf(a) * d, hand[1] - 0.35f, hand[2] + sinf(a) * d + 0.08f);
        glVertex3f(hand[0] + cosf(a) * 0.03f, hand[1], hand[2] + sinf(a) * 0.03f);
        glVertex3f(hand[0] + cosf(a) * 0.03f, hand[1], hand[2] + sinf(a) * 0.03f);
        glColor3f(0.96f * k, 0.78f * k, 0.22f * k);
        glVertex3f(hand[0] + cosf(a) * d * 3.2f, hand[1] + 0.34f + 0.01f * (i % 6), hand[2] + sinf(a) * d * 3.2f);
    }
    glEnd();
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

// Jute shopping bag hanging from the fist by two handles
void drawHandBag(const float *hand, int color) {
    static const float col[3][3] = {{0.70f, 0.55f, 0.30f}, {0.20f, 0.42f, 0.30f}, {0.55f, 0.22f, 0.18f}};
    const float *c = col[color % 3];
    float x = hand[0], y = hand[1], z = hand[2];
    glColor3f(c[0] * 0.65f, c[1] * 0.65f, c[2] * 0.65f);
    for (int s = -1; s <= 1; s += 2) {                      // Handles run through the closed fingers
        drawLimb(x + s * 0.025f, y - 0.01f, z, x + s * 0.045f, y - 0.10f, z - 0.15f, 0.018f, 0.018f);
        drawLimb(x + s * 0.025f, y - 0.01f, z, x + s * 0.045f, y - 0.10f, z + 0.15f, 0.018f, 0.018f);
        drawLimb(x + s * 0.045f, y - 0.10f, z - 0.15f, x + s * 0.09f, y - 0.22f, z - 0.17f, 0.018f, 0.018f);
        drawLimb(x + s * 0.045f, y - 0.10f, z + 0.15f, x + s * 0.09f, y - 0.22f, z + 0.17f, 0.018f, 0.018f);
    }
    glColor3f(c[0], c[1], c[2]);
    glPushMatrix(); glTranslatef(x, y, z); glScalef(0.62f, 1.0f, 1.0f);
    drawLimb(0, -0.22f, 0, 0, -0.42f, 0, 0.20f, 0.25f);
    drawLimb(0, -0.42f, 0, 0, -0.64f, 0, 0.25f, 0.19f);
    blob(0, -0.64f, 0, 0.19f, 0.045f, 0.19f);
    glPopMatrix();
    glColor3f(0.22f, 0.55f, 0.14f);                         // Greens peeking out
    blob(x, y - 0.20f, z - 0.07f, 0.07f, 0.07f, 0.09f);
    drawLimb(x, y - 0.26f, z + 0.06f, x + 0.04f, y - 0.07f, z + 0.17f, 0.035f, 0.05f);
    glColor3f(0.85f, 0.14f, 0.08f);
    blob(x - 0.02f, y - 0.20f, z + 0.06f, 0.065f, 0.065f, 0.065f);
}

// ===== Faces =====
// Part of an ellipsoid shell above a hair line (smooth hair and saree veil)
void hairShell(float rx, float ry, float rz, float front, float side, float back, float parting) {
    for (int i = 0; i < 36; i++) {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 8; j++)
            for (int e = 0; e < 2; e++) {
                float a = (i + e) * 2.0f * BUSH_PI / 36.0f;
                float ca = cosf(a);
                float line = (ca >= 0) ? side + (front - side) * powf(ca, 1.5f) : side + (back - side) * powf(-ca, 0.7f);
                float wrap = atan2f(sinf(a), ca);
                line += parting * expf(-wrap * wrap * 14.0f);
                if (line > 0.98f) line = 0.98f;
                float low = asinf(line);
                float el = low + (BUSH_PI * 0.5f - low) * j / 8.0f;
                float nx = cosf(el) * sinf(a), ny = sinf(el), nz = cosf(el) * ca;
                glNormal3f(nx / rx, ny / ry, nz / rz);
                glVertex3f(nx * rx, ny * ry, nz * rz);
            }
        glEnd();
    }
}

// One head with a soft natural face. Center = (0,0,0), looking toward +Z
void buildFace(bool woman, int tone, int style) {
    buildFaceNew(woman, tone, style); return;
    static const float skinTone[3][3] = {{0.76f, 0.53f, 0.37f}, {0.65f, 0.43f, 0.28f}, {0.83f, 0.61f, 0.44f}};
    const float *s = skinTone[tone];
    bool old = (!woman && style == 3);
    float hr = old ? 0.72f : 0.07f, hg = old ? 0.71f : 0.045f, hb = old ? 0.69f : 0.03f;

    glColor3f(s[0], s[1], s[2]);
    blob(0, 0.012f, -0.005f, 0.205f, 0.245f, 0.215f);                 // Skull
    blob(0, -0.085f, 0.045f, woman ? 0.140f : 0.160f, 0.130f, 0.160f);   // Jaw and chin
    for (int e = -1; e <= 1; e += 2) {
        blob(e * 0.203f, -0.005f, -0.01f, 0.025f, 0.058f, 0.038f);      // Ears
        glColor3f(0.93f, 0.91f, 0.87f);
        blob(e * 0.078f, 0.022f, 0.194f, 0.036f, 0.017f, 0.014f);       // White of the eye
        glColor3f(0.13f, 0.07f, 0.04f);
        blob(e * 0.075f, 0.021f, 0.205f, 0.016f, 0.016f, 0.007f);       // Iris
        drawLimb(e * 0.040f, 0.034f, 0.207f, e * 0.078f, 0.043f, 0.209f, 0.006f, 0.007f);   // Upper lid
        drawLimb(e * 0.078f, 0.043f, 0.209f, e * 0.118f, 0.031f, 0.191f, 0.007f, 0.004f);
        glColor3f(old ? 0.55f : 0.12f, old ? 0.53f : 0.07f, old ? 0.50f : 0.05f);
        drawLimb(e * 0.033f, 0.072f, 0.208f, e * 0.082f, 0.087f, 0.205f, 0.009f, 0.008f);   // Eyebrow
        drawLimb(e * 0.082f, 0.087f, 0.205f, e * 0.128f, 0.070f, 0.178f, 0.008f, 0.003f);
        glColor3f(s[0], s[1], s[2]);
    }
    glColor3f(s[0] * 0.97f, s[1] * 0.95f, s[2] * 0.94f);                  // Nose
    drawLimb(0, 0.030f, 0.204f, 0, -0.045f, 0.236f, 0.012f, 0.021f);
    blob(0, -0.047f, 0.231f, 0.026f, 0.018f, 0.018f);
    blob(-0.020f, -0.050f, 0.217f, 0.015f, 0.013f, 0.014f);
    blob( 0.020f, -0.050f, 0.217f, 0.015f, 0.013f, 0.014f);
    // Lips with a gentle smile
    if (woman) glColor3f(0.70f, 0.28f, 0.27f); else glColor3f(s[0] * 0.80f, s[1] * 0.62f, s[2] * 0.62f);
    for (int e = -1; e <= 1; e += 2) {
        drawLimb(0, -0.097f, 0.209f, e * 0.056f, -0.088f, 0.188f, 0.010f, 0.003f);
        drawLimb(0, -0.113f, 0.205f, e * 0.052f, -0.092f, 0.187f, 0.011f, 0.003f);
    }
    if (!woman && (style == 1 || old)) {                              // Moustache
        glColor3f(hr, hg, hb);
        for (int e = -1; e <= 1; e += 2) drawLimb(0, -0.076f, 0.219f, e * 0.075f, -0.092f, 0.192f, 0.015f, 0.005f);
    }
    if (old) {                                                        // White beard
        glColor3f(0.76f, 0.75f, 0.72f);
        blob(0, -0.175f, 0.115f, 0.100f, 0.068f, 0.085f);
        for (int e = -1; e <= 1; e += 2) drawLimb(e * 0.085f, -0.165f, 0.11f, e * 0.175f, -0.045f, 0.035f, 0.040f, 0.018f);
    }

    // Hair
    glColor3f(hr, hg, hb);
    glPushMatrix(); glTranslatef(0, 0.018f, -0.008f);
    if (woman) hairShell(0.222f, 0.264f, 0.234f, 0.56f, -0.42f, -0.72f, 0.13f);
    else       hairShell(0.218f, 0.262f, 0.230f, 0.66f, 0.08f, -0.52f, style == 2 ? 0.08f : 0.0f);
    glPopMatrix();
    if (woman) {
        if (style == 4) {                                             // Girl with two braids
            for (int e = -1; e <= 1; e += 2) {
                for (int i = 0; i < 5; i++) blob(e * (0.18f + 0.008f * i), -0.12f - 0.075f * i, -0.07f + 0.012f * i, 0.052f, 0.055f, 0.050f);
                glColor3f(0.88f, 0.10f, 0.12f); blob(e * 0.22f, -0.48f, -0.015f, 0.06f, 0.025f, 0.05f);
                glColor3f(hr, hg, hb);
            }
        } else {
            blob(0, -0.085f, -0.230f, 0.130f, 0.105f, 0.095f);           // Bun (khopa)
            glColor3f(0.80f, 0.04f, 0.04f);
            blob(0, 0.112f, 0.196f, 0.014f, 0.014f, 0.007f);             // Tip
            glColor3f(0.95f, 0.75f, 0.18f);                              // Earrings
            blob(-0.215f, -0.075f, 0.0f, 0.018f, 0.024f, 0.018f);
            blob( 0.215f, -0.075f, 0.0f, 0.018f, 0.024f, 0.018f);
        }
    }
}

void drawFace(const float *head, bool woman, bool child, int tone, int color, float turn) {
    int style = woman ? (child ? 4 : 0) : (child ? 0 : color % 4);
    int id = (woman ? 20 : 0) + tone * 5 + style;
    if (headList[id] == 0) {                       // Each kind of face is built only once
        headList[id] = glGenLists(1);
        glNewList(headList[id], GL_COMPILE);
        buildFace(woman, tone, style);
        glEndList();
    }
    glPushMatrix();
    glTranslatef(head[0], head[1], head[2]);
    glRotatef(turn, 0, 1, 0);
    glCallList(headList[id]);
    glPopMatrix();
}

// Flat cloth strip through a list of points (saree aanchol)
void clothStrip(const float pts[][3], int n, float half) {
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i < n; i++) {
        glNormal3f(0, 0.35f, pts[i][2] > 0 ? 0.94f : -0.94f);
        glVertex3f(pts[i][0] - half, pts[i][1] - half * 0.4f, pts[i][2]);
        glVertex3f(pts[i][0] + half, pts[i][1] + half * 0.4f, pts[i][2]);
    }
    glEnd();
}

void drawHuman(int type, int color, int pose, float phase, const float *armAngles) {
    static const float cloth[6][3] = {
        {0.15f, 0.35f, 0.75f}, {0.80f, 0.10f, 0.15f}, {0.10f, 0.50f, 0.28f},
        {0.92f, 0.48f, 0.08f}, {0.55f, 0.15f, 0.55f}, {0.92f, 0.90f, 0.82f}
    };
    static const float skinTone[3][3] = {{0.78f, 0.56f, 0.38f}, {0.66f, 0.45f, 0.29f}, {0.86f, 0.64f, 0.46f}};
    const float *c = cloth[color % 6];
    const float *skin = skinTone[(color + type) % 3];
    bool woman = (type == 1 || type == 4);
    bool girl = (type == 4), boy = (type == 3), saree = (type == 1);   // Girl: frock, boy: half pant
    bool farmerCloth = (type == 2 || type == 5);                  // 2 = farmer, 5 = fisherman
    bool rainy = umbrellaTime() && !noUmbrella && pose <= POSE_STAND && type != 2;   // Farmers use only the mathal
    int bagHand = (pose == POSE_WALK) ? heldBagHand : -1;
    if (bagHand >= 0 && rainy) bagHand = 0;

    // ---- Work out the angles of legs, arms and back ----
    float thigh[2], knee[2], shoulder[2], elbow[2];
    float lean = 4.0f, hipY = 1.18f;
    for (int i = 0; i < 2; i++) {
        float p = phase + i * 3.14159265f;
        if (pose == POSE_WALK || pose == POSE_RUN) {
            float A = (pose == POSE_RUN) ? 1.7f : 1.0f;       // Running swings the limbs wider
            thigh[i] = 27.0f * A * sinf(p);
            float lift = cosf(p) > 0 ? cosf(p) : 0;
            knee[i] = thigh[i] - 50.0f * A * lift;
            shoulder[i] = -24.0f * A * sinf(p);
            elbow[i] = shoulder[i] + 18.0f + 14.0f * (shoulder[i] > 0 ? shoulder[i] / 24.0f : 0) + (pose == POSE_RUN ? 40.0f : 0.0f);
        } else {
            thigh[i] = 0; knee[i] = 0; shoulder[i] = (i ? -4.0f : 4.0f); elbow[i] = shoulder[i] + 15.0f;
        }
    }
    if (pose == POSE_WALK) hipY += 0.06f * fabsf(cosf(phase));   // Body goes up and down a little
    if (pose == POSE_RUN) { hipY += 0.12f * fabsf(cosf(phase)); lean = 16.0f; }   // Running: bigger bounce, body leans forward
    if (pose == POSE_STAND && phase != 0.0f) {                    // Standing people talk with their hands
        float talk = sinf(phase * 0.45f); if (talk < 0) talk = 0;
        shoulder[1] = -4.0f + 36.0f * talk; elbow[1] = 11.0f + talk * (70.0f + 22.0f * sinf(phase * 1.8f));
        shoulder[0] = 4.0f + 5.0f * sinf(phase * 0.7f); elbow[0] = shoulder[0] + 15.0f;
        lean = 4.0f + 3.0f * sinf(phase * 0.6f);
    }
    if (bagHand >= 0) { shoulder[bagHand] *= 0.25f; elbow[bagHand] = shoulder[bagHand] + 5.0f; }
    if (pose == POSE_REST) {                                      // Tired farmer sitting and resting
        hipY = 0.30f; lean = -7.0f + 1.5f * sinf(timeVal * 4.0f);   // Heavy breathing
        thigh[0] = 112.0f; knee[0] = 8.0f; thigh[1] = 100.0f; knee[1] = 38.0f;
        shoulder[0] = 38.0f; elbow[0] = 82.0f; shoulder[1] = 25.0f; elbow[1] = 68.0f;
    }
    if (pose == POSE_SIT) {
        hipY = 0.30f; lean = 6.0f;
        thigh[0] = thigh[1] = 88.0f; knee[0] = knee[1] = -86.0f;
        shoulder[0] = 25.0f; elbow[0] = 80.0f;
        shoulder[1] = 30.0f + 22.0f * sinf(phase); elbow[1] = 85.0f + 25.0f * sinf(phase);   // Hand talks / sells
    }
    if (pose == POSE_HARVEST) {
        hipY = 0.78f; lean = 52.0f + 6.0f * sinf(phase);
        thigh[0] = 62.0f; knee[0] = -30.0f; thigh[1] = 35.0f; knee[1] = -48.0f;
        shoulder[0] = 48.0f; elbow[0] = 62.0f;                                   // Left hand holds the paddy
        shoulder[1] = 35.0f + 22.0f * sinf(phase); elbow[1] = 45.0f + 55.0f * sinf(phase);   // Right hand cuts
    }
    if (pose == POSE_ARMS && armAngles) {
        shoulder[0] = armAngles[0]; elbow[0] = armAngles[1];
        shoulder[1] = armAngles[2]; elbow[1] = armAngles[3];
        thigh[0] = 12.0f; thigh[1] = -12.0f; knee[0] = 4.0f; knee[1] = -16.0f;
    }
    if (rainy) { shoulder[1] = 38.0f; elbow[1] = 150.0f; }       // Right hand holds the umbrella

    float hip[3] = {0, hipY, 0};
    float neck[3] = {0, hipY + 0.88f * cosf(lean * DEG), 0.88f * sinf(lean * DEG)};
    float head[3] = {0, neck[1] + 0.34f, neck[2] + 0.05f};

    // ---- Legs and feet ----
    float kneeP[2][3], foot[2][3];
    for (int i = 0; i < 2; i++) {
        float x = (i == 0) ? -0.15f : 0.15f;
        float top[3] = {x, hipY, 0};
        joint(top, 0.56f, thigh[i], kneeP[i]);
        joint(kneeP[i], 0.56f, knee[i], foot[i]);
        if (girl) glColor3f(skin[0], skin[1], skin[2]);
        else if (boy) { if (color % 2) glColor3f(0.55f, 0.45f, 0.28f); else glColor3f(0.22f, 0.28f, 0.50f); }   // Half pant
        else if (saree) glColor3f(c[0] * 0.8f, c[1] * 0.8f, c[2] * 0.8f);
        else glColor3f(0.20f, 0.22f, 0.32f);
        bone(top, kneeP[i], 0.14f, 0.11f);
        if (farmerCloth || boy || girl) glColor3f(skin[0], skin[1], skin[2]);   // Bare legs below the half pant / frock
        bone(kneeP[i], foot[i], 0.10f, 0.07f);
        glColor3f(0.25f, 0.14f, 0.08f);
        glPushMatrix(); glTranslatef(x, foot[i][1] - 0.03f, foot[i][2] + 0.08f); glScalef(0.17f, 0.10f, 0.32f); glutSolidCube(1.0f); glPopMatrix();
    }

    // ---- Lungi / saree skirt ----
    if (pose != POSE_SIT && pose != POSE_REST && (woman || type == 0 || farmerCloth)) {
        float bottom = farmerCloth ? 0.55f : (girl ? 0.64f : (saree ? 0.12f : 0.20f));
        float drop = (hipY - 0.10f > bottom) ? hipY - bottom : 0.3f;
        if (type == 0) glColor3f(0.18f + 0.1f * (color % 3), 0.35f, 0.48f);
        else if (type == 2) glColor3f(0.20f, 0.45f, 0.40f);
        else if (type == 5) glColor3f(0.34f, 0.18f, 0.20f);
        else glColor3f(c[0], c[1], c[2]);
        float low[3] = {0, hipY - drop, (kneeP[0][2] + kneeP[1][2]) * 0.4f};
        drawLimb(hip[0], hip[1] + 0.05f, hip[2], low[0], low[1], low[2], 0.30f, girl ? 0.50f : (woman ? 0.42f : 0.34f));
        if (saree) {                                              // Saree border (par)
            glColor3f(0.95f, 0.75f, 0.15f);
            drawLimb(low[0], low[1] + 0.09f, low[2], low[0], low[1], low[2], 0.425f, 0.43f);
        }
    }
    if (pose == POSE_SIT) {                                       // Cloth over the folded legs
        if (woman) glColor3f(c[0], c[1], c[2]); else glColor3f(0.22f, 0.35f, 0.48f);
        glPushMatrix(); glTranslatef(0, 0.26f, 0.28f); glScalef(0.48f, 0.20f, 0.45f); glutSolidSphere(1.0f, 14, 10); glPopMatrix();
    }

    if (pose == POSE_REST) {                                      // Lungi over the raised knees
        glColor3f(0.20f, 0.45f, 0.40f);
        for (int i = 0; i < 2; i++) bone(hip, kneeP[i], 0.20f, 0.14f);
    }

    // ---- Body ----
    if (farmerCloth) glColor3f(0.88f, 0.86f, 0.78f); else glColor3f(c[0], c[1], c[2]);
    bone(hip, neck, 0.25f, 0.29f);
    ball(hip[0], hip[1], hip[2], 0.25f);
    if (saree) {                                                  // Aanchol: flat cloth over the shoulder
        float mid = (hipY + neck[1]) * 0.5f;
        const float cloth3[6][3] = {
            {0.17f, hipY + 0.06f, 0.285f}, {0.03f, mid, neck[2] * 0.5f + 0.315f}, {-0.15f, neck[1] + 0.07f, neck[2] + 0.255f},
            {-0.20f, neck[1] + 0.22f, neck[2]}, {-0.17f, neck[1] - 0.12f, neck[2] - 0.31f}, {-0.13f, hipY - 0.10f, -0.39f}
        };
        glColor3f(c[0] * 0.6f + 0.35f, c[1] * 0.6f + 0.25f, c[2] * 0.5f);
        clothStrip(cloth3, 6, 0.11f);
    }
    if (type == 2) {                                              // Gamcha on the shoulder
        glColor3f(0.82f, 0.12f, 0.10f);
        drawLimb(-0.22f, neck[1] + 0.10f, neck[2] + 0.20f, -0.22f, neck[1] - 0.45f, neck[2] + 0.12f, 0.09f, 0.08f);
    }

    // ---- Arms and hands ----
    float hand[2][3];
    float wipe = 0.0f;
    if (pose == POSE_REST) { wipe = sinf(timeVal * 1.8f) * 2.5f; if (wipe < 0) wipe = 0; if (wipe > 1) wipe = 1; }
    for (int i = 0; i < 2; i++) {
        float x = (i == 0) ? -0.35f : 0.35f;
        float side = (i == 0) ? -1.0f : 1.0f;
        float top[3] = {x, neck[1] - 0.05f, neck[2]};
        float el[3];
        joint(top, 0.45f, shoulder[i], el);
        joint(el, 0.42f, elbow[i], hand[i]);
        if (i == bagHand) { el[0] += side * 0.10f; hand[i][0] += side * 0.20f; }   // Bag stays clear of the body
        if (i == 0 && wipe > 0) {                                 // Wiping sweat from the forehead
            float eT[3] = {-0.52f, neck[1] - 0.14f, neck[2] + 0.28f};
            float hT[3] = {-0.15f + 0.13f * sinf(timeVal * 8.0f), head[1] + 0.13f, head[2] + 0.27f};
            for (int a = 0; a < 3; a++) { el[a] += (eT[a] - el[a]) * wipe; hand[i][a] += (hT[a] - hand[i][a]) * wipe; }
        }
        if (farmerCloth) glColor3f(0.88f, 0.86f, 0.78f); else glColor3f(c[0], c[1], c[2]);
        if (type == 5) glColor3f(skin[0], skin[1], skin[2]);      // Fisherman wears a sleeveless vest
        ball(top[0], top[1], top[2], 0.115f);
        bone(top, el, 0.105f, 0.080f);
        glColor3f(skin[0], skin[1], skin[2]);
        bone(el, hand[i], 0.075f, 0.050f);
        blob(hand[i][0], hand[i][1] - 0.015f, hand[i][2] + 0.01f, 0.062f, 0.078f, 0.070f);                     // Palm
        drawLimb(hand[i][0] - side * 0.04f, hand[i][1], hand[i][2], hand[i][0] - side * 0.075f, hand[i][1] - 0.04f, hand[i][2] + 0.075f, 0.025f, 0.020f);   // Thumb
    }

    // ---- Neck, head, face and hair ----
    glColor3f(skin[0], skin[1], skin[2]);
    drawLimb(neck[0], neck[1], neck[2], head[0], head[1] - 0.13f, head[2], 0.095f, 0.080f);
    float turn = 0.0f;
    if (pose == POSE_STAND && phase != 0.0f) turn = 28.0f * sinf(phase * 0.28f);   // Looking around
    if (pose == POSE_REST) turn = 14.0f * sinf(timeVal * 0.9f);
    drawFace(head, woman, type == 3 || type == 4, (color + type) % 3, color, turn);

    if (type == 2 && pose != POSE_REST) {                         // Straw hat (mathal)
        glColor3f(0.86f, 0.70f, 0.28f);
        glPushMatrix(); glTranslatef(head[0], head[1] + 0.16f, head[2] - 0.02f); glRotatef(-97, 1, 0, 0); glutSolidCone(0.50f, 0.27f, 22, 3); glPopMatrix();
    }
    if (type == 5) {                                              // Fisherman: gamcha tied on the head
        glColor3f(0.80f, 0.13f, 0.10f);
        for (int i = 0; i < 16; i++) {
            float a = i * BUSH_PI / 8.0f, b = (i + 1) * BUSH_PI / 8.0f;
            drawLimb(cosf(a) * 0.215f, head[1] + 0.15f, head[2] + sinf(a) * 0.225f,
                     cosf(b) * 0.215f, head[1] + 0.15f, head[2] + sinf(b) * 0.225f, 0.045f, 0.045f);
        }
        drawLimb(0, head[1] + 0.15f, head[2] - 0.23f, 0.08f, head[1] - 0.18f, head[2] - 0.34f, 0.05f, 0.025f);
    }
    if (type == 2 && pose == POSE_HARVEST) {                      // Kachi in the right fist, paddy in the left
        drawSickle(hand[1]);
        drawPaddyBunch(hand[0]);
    }
    if (type == 2 && pose == POSE_REST) {
        drawSickle(hand[1]);
        glColor3f(0.82f, 0.12f, 0.10f);                           // Gamcha in the wiping hand
        blob(hand[0][0], hand[0][1], hand[0][2], 0.085f, 0.07f, 0.08f);
        drawLimb(hand[0][0], hand[0][1], hand[0][2], hand[0][0] - 0.10f, hand[0][1] - 0.30f, hand[0][2] + 0.03f, 0.06f, 0.035f);
    }
    if (bagHand >= 0) drawHandBag(hand[bagHand], color);
    if (rainy) {
        drawUmbrella(hand[1][0], hand[1][1], head[1] + 0.50f, hand[1][2], color + type);
    }
}

// Places a villager in the world. facing: 0 = +Z, 90 = +X, 180 = -Z, -90 = -X
void drawPersonAt(float x, float z, float facing, int type, int color, int pose = POSE_STAND, float phase = 0.0f) {
    float scale = (type == 3 || type == 4) ? 0.55f : 1.0f;   // Children are small
    glPushMatrix();
    glTranslatef(x, 0.12f, z);
    if (pose == POSE_STAND) {                  // Even standing people keep moving a little
        phase = timeVal * 5.0f + x * 1.7f + z + 0.01f;
        facing += 14.0f * sinf(phase * 0.19f);
    }
    glRotatef(facing, 0, 1, 0);
    glScalef(scale, scale, scale);
    drawHuman(type, color, pose, phase, 0);
    glPopMatrix();
}

// All walkers stay on the road (x between -5 and 5).
// Each lane has one direction and speed, so people never walk through each other.
void drawRoadPeople() {
    static const float laneX[4]     = {-3.5f, -1.3f, 1.3f, 3.5f};
    static const float laneSpeed[4] = { 4.6f,  5.5f, 5.1f, 4.2f};
    static const float laneDir[4]   = { 1.0f,  1.0f, -1.0f, -1.0f};   // +Z or -Z
    int perLane = isNight() ? 2 : (timeOfDay == 2 ? 5 : 8);           // Fewer people at night
    for (int l = 0; l < 4; l++) {
        for (int i = 0; i < perLane; i++) {
            float travelled = fmodf(timeVal * laneSpeed[l] + i * (190.0f / perLane) + l * 7.0f, 190.0f);
            float z = (-95.0f + travelled) * laneDir[l];
            int type = (i + l * 2) % 5;
            float stride = (type == 3 || type == 4) ? 0.68f : 1.0f;
            // Step speed matches walking speed, so the feet do not slide
            float phase = travelled * 3.0f / stride + i;
            heldBagHand = ((i + l) % 3 == 0) ? (i % 2) : -1;
            drawPersonAt(laneX[l], z, (laneDir[l] > 0) ? 0.0f : 180.0f, type, i + l, POSE_WALK, phase);
            heldBagHand = -1;
        }
    }
}

// People around the houses: in the day they walk and chat, at night they go inside
void drawYardPeople() {
    static const float route[5][4][2] = {
        {{-17.0f,  12.0f}, {-12.0f,  13.5f}, {-14.5f,   7.0f}, {-18.0f,  11.0f}},
        {{-16.0f,   8.0f}, {-10.0f,   7.0f}, {-11.0f,  14.5f}, {-15.5f,  15.0f}},
        {{-15.0f, -58.0f}, {-11.0f, -55.5f}, {-11.5f, -63.0f}, {-15.5f, -63.0f}},
        {{ 17.0f, -20.0f}, { 11.0f, -21.0f}, { 12.5f, -15.0f}, { 16.5f, -15.5f}},
        {{ 17.0f,  49.0f}, { 11.5f,  52.0f}, { 10.5f,  45.0f}, { 16.0f,  44.0f}}
    };
    static const float door[5][2] = {{-19.3f, 10.0f}, {-19.3f, 10.0f}, {-17.2f, -60.0f}, {19.3f, -18.0f}, {19.3f, 48.0f}};
    static const int kind[5][2] = {{1, 1}, {3, 3}, {0, 5}, {1, 4}, {4, 0}};      // {type, color}
    for (int i = 0; i < 5; i++) {
        int type = kind[i][0], color = kind[i][1];
        bool child = (type == 3 || type == 4);
        float stepRate = child ? 4.4f : 3.0f;
        if (isNight()) {                                  // Walk to the door once, then disappear inside
            const float *from = route[i][1];
            float dx = door[i][0] - from[0], dz = door[i][1] - from[1];
            float len = sqrtf(dx*dx + dz*dz);
            float gone = (timeVal - nightStart - i * 0.4f) * 1.9f;
            if (gone >= len) continue;                    // Already inside the house
            if (gone < 0) gone = 0;
            drawPersonAt(from[0] + dx * gone / len, from[1] + dz * gone / len, atan2f(dx, dz) / DEG,
                         type, color, POSE_WALK, gone * stepRate);
            continue;
        }
        Walk w = wander(route[i], 4, child ? 4.2f : 2.8f, child ? 1.0f : 2.6f, i * 5.0f, stepRate);
        if (w.moving) drawPersonAt(w.x, w.z, w.heading, type, color, POSE_WALK, w.step);
        else drawPersonAt(w.x, w.z, w.heading + ((i % 2) ? 70.0f : -70.0f) * w.rest, type, color, POSE_STAND);
    }
}

void drawRiverWaves() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    float k = nightDim();
    glLineWidth(1.8f);
    for (int row = 0; row < 32; row++) {          // Long rolling waves flowing down the river
        float baseZ = -160.0f + fmodf(row * 10.0f + timeVal * 5.0f, 320.0f);
        float phase = row * 0.55f;
        if (row % 2 == 0) glColor4f(0.65f * k, 0.85f * k, 1.0f * k, 0.72f);
        else glColor4f(0.25f * k, 0.55f * k, 0.9f * k, 0.65f);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= 64; i++) {
            float x = 35.0f + i;
            float wave = sin(x * 0.22f + timeVal * 6.0f + phase) * 0.07f
                       + sin(x * 0.10f - timeVal * 4.0f + phase) * 0.04f;
            float z = baseZ + sin(x * 0.30f + timeVal * 4.5f + phase) * 0.85f
                            + sin(x * 0.11f - timeVal * 2.5f + phase) * 0.60f;
            glVertex3f(x, 0.20f + wave, z);
        }
        glEnd();
    }
    glLineWidth(2.2f);
    for (int i = 0; i < 150; i++) {               // Short glittering ripples moving with the current
        float x = 36.0f + (i * 37) % 61 + sinf(timeVal * 2.0f + i) * 0.6f;
        float z = -140.0f + fmodf(i * 53.7f + timeVal * (7.0f + i % 4), 280.0f);
        float len = 0.8f + 0.25f * (i % 5);
        float glow = 0.35f + 0.45f * fabsf(sinf(timeVal * 3.0f + i * 1.3f));
        glColor4f(0.85f * k, 0.95f * k, 1.0f * k, glow);
        glBegin(GL_LINE_STRIP);
        for (int j = 0; j <= 6; j++) {
            float f = j / 6.0f - 0.5f;
            glVertex3f(x + f * len * 2.0f, 0.22f, z + 0.28f * cosf(f * BUSH_PI) );
        }
        glEnd();
    }
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

// ===== Natural village pond with a ghat, water lilies (shapla) and ducks =====
float pondEdge(float a) {   // Uneven shore line
    return 1.0f + 0.10f * sinf(3.0f * a + 1.0f) + 0.06f * sinf(5.0f * a) + 0.03f * sinf(11.0f * a);
}

void pondRing(float x, float z, float rx, float rz, float s1, float y1, float s2, float y2,
              float r1, float g1, float b1, float r2, float g2, float b2) {
    float k = nightDim();
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 72; i++) {
        float a = i * 2.0f * BUSH_PI / 72.0f, e = pondEdge(a);
        glColor3f(r1 * k, g1 * k, b1 * k);
        glVertex3f(x + cosf(a) * rx * e * s1, y1, z + sinf(a) * rz * e * s1);
        glColor3f(r2 * k, g2 * k, b2 * k);
        glVertex3f(x + cosf(a) * rx * e * s2, y2, z + sinf(a) * rz * e * s2);
    }
    glEnd();
}

// White or pink shapla flower: two layers of pointed petals
void drawShapla(float x, float y, float z, int pink) {
    float k = nightDim();
    for (int layer = 0; layer < 2; layer++) {
        float len = 0.55f - layer * 0.17f, up = 0.14f + layer * 0.24f;
        for (int i = 0; i < 10; i++) {
            float a = (i + layer * 0.5f) * 2.0f * BUSH_PI / 10.0f;
            float dx = cosf(a), dz = sinf(a);
            glBegin(GL_TRIANGLE_FAN);
            glColor3f(1.0f * k, 0.95f * k, 0.80f * k);
            glVertex3f(x, y, z);
            if (pink) glColor3f(0.92f * k, (0.20f + 0.2f * layer) * k, 0.55f * k);
            else glColor3f(1.0f * k, 1.0f * k, (0.94f + 0.05f * layer) * k);
            glVertex3f(x + dx * len * 0.55f - dz * 0.10f, y + up * 0.6f, z + dz * len * 0.55f + dx * 0.10f);
            glVertex3f(x + dx * len, y + up, z + dz * len);
            glVertex3f(x + dx * len * 0.55f + dz * 0.10f, y + up * 0.6f, z + dz * len * 0.55f - dx * 0.10f);
            glEnd();
        }
    }
    glColor3f(1.0f * k, 0.80f * k, 0.05f * k);
    glPointSize(5.0f);
    glBegin(GL_POINTS); glVertex3f(x, y + 0.28f, z); glEnd();
    glPointSize(1.0f);
}

void drawDuck(float x, float z, float angle) {
    glPushMatrix();
    glTranslatef(x, 0.30f + 0.03f * sinf(timeVal * 3.0f + x), z);
    glRotatef(angle, 0, 1, 0);
    drawFruit(0, 0, 0, 0.30f, 0.22f, 0.50f, 0.95f, 0.95f, 0.90f);
    drawFruit(0, 0.35f, 0.38f, 0.16f, 0.16f, 0.17f, 0.95f, 0.95f, 0.90f);
    drawFruit(0, 0.32f, 0.57f, 0.07f, 0.04f, 0.12f, 0.95f, 0.55f, 0.05f);
    drawFruit(0, 0.10f, -0.48f, 0.10f, 0.07f, 0.18f, 0.80f, 0.78f, 0.70f);
    glPopMatrix();
}

void drawPond(float x, float z, float rx, float rz) {
    float k = nightDim();
    glDisable(GL_LIGHTING);
    // Grassy raised bank, wet mud slope, shallow water, deep water
    pondRing(x, z, rx, rz, 1.30f, 0.03f, 1.14f, 0.35f, 0.30f, 0.52f, 0.12f, 0.36f, 0.55f, 0.14f);
    pondRing(x, z, rx, rz, 1.14f, 0.35f, 0.98f, 0.16f, 0.46f, 0.34f, 0.17f, 0.26f, 0.19f, 0.09f);
    pondRing(x, z, rx, rz, 0.99f, 0.17f, 0.65f, 0.18f, 0.24f, 0.34f, 0.20f, 0.12f, 0.36f, 0.34f);
    pondRing(x, z, rx, rz, 0.65f, 0.18f, 0.00f, 0.18f, 0.12f, 0.36f, 0.34f, 0.07f, 0.26f, 0.32f);

    // Waves moving across the pond, like on the river
    glEnable(GL_BLEND);
    glLineWidth(1.6f);
    for (int row = 0; row < 15; row++) {
        float v = -0.88f + fmodf(row * (1.76f / 15.0f) + timeVal * 0.14f, 1.76f);
        float half = sqrtf(1.0f - v * v) * 0.84f;
        float fade = 1.0f - fabsf(v) * 0.7f;
        if (row % 2 == 0) glColor4f(0.66f * k, 0.87f * k, 0.90f * k, 0.70f * fade);
        else glColor4f(0.30f * k, 0.60f * k, 0.66f * k, 0.75f * fade);
        glBegin(GL_LINE_STRIP);
        for (int s2 = 0; s2 <= 40; s2++) {
            float u = -half + 2.0f * half * s2 / 40.0f;
            float px = x + u * rx;
            float pz = z + v * rz + 0.22f * sinf(px * 1.5f + timeVal * 6.0f + row) + 0.10f * sinf(px * 3.1f - timeVal * 4.0f);
            glVertex3f(px, 0.205f + 0.015f * sinf(px * 2.0f + timeVal * 7.0f), pz);
        }
        glEnd();
    }
    glLineWidth(1.2f);
    for (int i = 0; i < 6; i++) {                  // Rings spreading from fish and ducks
        float p = fmodf(timeVal * 0.55f + i * 0.29f, 1.0f);
        float cx = x + cosf(i * 2.3f) * rx * 0.42f, cz = z + sinf(i * 2.3f) * rz * 0.42f;
        glColor4f(0.75f * k, 0.92f * k, 0.94f * k, 0.8f * (1.0f - p));
        glBegin(GL_LINE_LOOP);
        for (int s2 = 0; s2 < 24; s2++) {
            float a = s2 * 2.0f * BUSH_PI / 24.0f;
            glVertex3f(cx + cosf(a) * p * 1.5f, 0.215f, cz + sinf(a) * p * 1.5f);
        }
        glEnd();
    }
    glLineWidth(1.0f);

    // Round lily leaves with a notch, and shapla flowers on stalks
    for (int i = 0; i < 38; i++) {
        float a = i * 2.39996f;
        float d = 0.30f + 0.55f * ((i * 13) % 19) / 19.0f;
        float lx = x + cosf(a) * rx * d, lz = z + sinf(a) * rz * d;
        float r = 0.35f + 0.04f * (i % 5);
        lx += 0.07f * sinf(timeVal * 2.2f + i); lz += 0.07f * cosf(timeVal * 1.8f + i * 1.7f);   // Leaves float
        glColor3f((0.10f + 0.02f * (i % 4)) * k, (0.40f + 0.04f * (i % 3)) * k, 0.10f * k);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(lx, 0.22f + 0.002f * (i % 6), lz);
        for (int s = 0; s <= 18; s++) {
            float b = i + 0.35f + s * (2.0f * BUSH_PI - 0.7f) / 18.0f;
            glVertex3f(lx + cosf(b) * r, 0.22f + 0.002f * (i % 6), lz + sinf(b) * r);
        }
        glEnd();
        if (i % 3 == 0) drawShapla(lx + 0.25f, 0.34f, lz + 0.15f, (i % 9) == 0);
    }

    // Reeds and grass around the shore (the ghat side stays open)
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < 700; i++) {
        float a = i * 2.39996f;
        if (cosf(a) < -0.80f) continue;
        float d = pondEdge(a) * (1.06f + 0.18f * ((i * 7) % 11) / 11.0f);
        float gx = x + cosf(a) * rx * d, gz = z + sinf(a) * rz * d;
        float h = 0.40f + 0.06f * ((i * 5) % 9);
        glColor3f(0.18f * k, 0.36f * k, 0.08f * k);
        glVertex3f(gx - 0.07f, 0.15f, gz); glVertex3f(gx + 0.07f, 0.15f, gz);
        glColor3f(0.45f * k, 0.68f * k, 0.18f * k);
        glVertex3f(gx + 0.18f * sinf(i * 1.3f), 0.15f + h, gz + 0.18f * cosf(i * 2.1f));
    }
    glEnd();
    glEnable(GL_LIGHTING);

    // Soft grass tufts and tiny wild flowers all over the bank, moving in the wind
    glDisable(GL_LIGHTING);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < 1500; i++) {
        float a = i * 2.39996f;
        float f = ((i * 29) % 97) / 97.0f;
        float s2 = 1.04f + 0.34f * f;
        if (cosf(a) < -0.86f) continue;            // Keep the ghat clear
        float d = pondEdge(a) * s2;
        float base = (s2 < 1.14f) ? 0.19f + (s2 - 0.98f) * 1.0f : 0.35f - (s2 - 1.14f) * 2.0f;
        if (base < 0.03f) base = 0.03f;
        float gx = x + cosf(a) * rx * d, gz = z + sinf(a) * rz * d;
        float sway = 0.07f * sinf(timeVal * 4.0f + i * 0.37f);
        for (int b2 = -1; b2 <= 1; b2++) {
            glColor3f(0.16f * k, 0.40f * k, 0.07f * k);
            glVertex3f(gx + b2 * 0.07f - 0.035f, base, gz); glVertex3f(gx + b2 * 0.07f + 0.035f, base, gz);
            glColor3f((0.42f + 0.02f * (i % 6)) * k, 0.72f * k, 0.18f * k);
            glVertex3f(gx + b2 * 0.16f + sway, base + 0.20f + 0.025f * ((i + b2 + 5) % 5), gz + 0.08f * sinf(i * 1.9f + b2));
        }
    }
    glEnd();
    glPointSize(3.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 90; i++) {
        float a = i * 2.39996f + 0.4f;
        if (cosf(a) < -0.86f) continue;
        float s2 = 1.14f + 0.18f * ((i * 7) % 13) / 13.0f, d = pondEdge(a) * s2;
        if (i % 2) glColor3f(1.0f * k, 0.95f * k, 0.55f * k); else glColor3f(0.96f * k, 0.96f * k, 1.0f * k);
        glVertex3f(x + cosf(a) * rx * d, 0.52f - (s2 - 1.14f) * 1.8f, z + sinf(a) * rz * d);
    }
    glEnd();
    glPointSize(1.0f);
    glEnable(GL_LIGHTING);

    // Village ghat: earthen steps held by bamboo logs and pegs, with a small bamboo platform
    float edge = x - rx * pondEdge(BUSH_PI);       // Bank position on the road side
    static const float stepX[6] = {-2.05f, -1.45f, -0.85f, -0.25f, 0.35f, 0.95f};
    static const float stepY[6] = { 0.20f,  0.38f,  0.54f,  0.46f, 0.37f, 0.28f};
    for (int i = 0; i < 6; i++) {
        float sx = edge + stepX[i], top = stepY[i];
        block(sx, top * 0.5f, z, 0.62f, top, 3.0f - 0.04f * (i % 2), 0.50f - 0.012f * i, 0.35f - 0.010f * i, 0.19f);
        float lx = (i < 3) ? sx - 0.30f : sx + 0.30f;
        glColor3f(0.62f, 0.50f, 0.24f);                                  // Bamboo log on the step edge
        limbR(lx, top, z - 1.65f, lx, top, z + 1.65f, 0.085f, 0.085f);
        glColor3f(0.36f, 0.26f, 0.11f);
        for (int n2 = -3; n2 <= 3; n2 += 2) drawLimb(lx, top - 0.01f, z + n2 * 0.52f, lx, top + 0.01f, z + n2 * 0.52f + 0.08f, 0.098f, 0.098f);   // Knots
        for (int e = -1; e <= 1; e += 2) limbR(lx, 0.02f, z + e * 1.58f, lx, top + 0.20f, z + e * 1.58f, 0.075f, 0.065f);
    }
    for (int i = 0; i < 9; i++) {                                      // Bamboo platform over the water
        glColor3f(0.66f - 0.03f * (i % 3), 0.52f - 0.02f * (i % 3), 0.25f);
        limbR(edge + 1.38f + i * 0.17f, 0.31f, z - 1.2f, edge + 1.38f + i * 0.17f, 0.31f, z + 1.2f, 0.075f, 0.075f);
    }
    glColor3f(0.36f, 0.25f, 0.11f);
    for (int e = -1; e <= 1; e += 2) limbR(edge + 2.80f, 0.05f, z + e * 1.15f, edge + 2.80f, 0.95f, z + e * 1.15f, 0.085f, 0.07f);
    glColor3f(0.70f, 0.30f, 0.13f);                                    // Clay water pot (kolshi) on the ghat
    blob(edge - 0.90f, 0.83f, z + 1.05f, 0.30f, 0.27f, 0.30f);
    limbR(edge - 0.90f, 1.04f, z + 1.05f, edge - 0.90f, 1.18f, z + 1.05f, 0.09f, 0.15f);

    drawDuck(x + 2.5f * sinf(timeVal * 0.3f), z - 2.0f + 1.5f * cosf(timeVal * 0.3f), timeVal * 17.0f + 90.0f);
    drawDuck(x + 2.0f + 1.5f * sinf(timeVal * 0.25f), z + 2.0f + 1.0f * cosf(timeVal * 0.25f), timeVal * 14.0f + 90.0f);
}

// ===== Gramyo bazar (village market) =====
// The words "gramyo bazar" in Bangla, stored as small horizontal strips {x, y, length}
// (OpenGL/GLUT has no Bangla font, so the letters are drawn as rectangles)
#define SIGN_W 122
#define SIGN_H 28
#define SIGN_RUNS 258
const short signRuns[SIGN_RUNS][3] = {
    {12,1,1},{19,1,1},{75,1,1},{102,1,1},{12,2,1},{19,2,2},{75,2,2},{102,2,2},
    {12,3,2},{19,3,2},{75,3,2},{102,3,2},{3,4,5},{12,4,5},{19,4,29},{56,4,17},
    {75,4,25},{102,4,20},{2,5,8},{12,5,6},{19,5,29},{56,5,18},{75,5,26},{102,5,20},
    {1,6,10},{12,6,2},{17,6,3},{24,6,4},{35,6,2},{44,6,2},{68,6,2},{73,6,3},
    {85,6,5},{100,6,3},{117,6,2},{1,7,3},{9,7,5},{18,7,2},{25,7,4},{35,7,2},
    {44,7,1},{68,7,2},{74,7,2},{80,7,1},{84,7,3},{88,7,2},{95,7,1},{101,7,2},
    {117,7,2},{0,8,7},{10,8,4},{18,8,2},{27,8,3},{35,8,2},{43,8,2},{66,8,4},
    {74,8,2},{80,8,1},{83,8,3},{89,8,8},{101,8,2},{115,8,4},{1,9,7},{11,9,3},
    {19,9,1},{29,9,2},{35,9,2},{42,9,3},{64,9,6},{75,9,1},{80,9,2},{83,9,2},
    {91,9,7},{102,9,1},{113,9,6},{1,10,3},{6,10,2},{12,10,2},{19,10,1},{30,10,2},
    {35,10,2},{42,10,3},{62,10,5},{68,10,2},{75,10,1},{80,10,2},{83,10,2},{95,10,3},
    {102,10,1},{111,10,5},{117,10,2},{6,11,2},{12,11,2},{19,11,1},{30,11,2},{35,11,2},
    {42,11,3},{60,11,5},{68,11,2},{75,11,1},{80,11,2},{84,11,1},{88,11,3},{94,11,3},
    {102,11,1},{109,11,5},{117,11,2},{5,12,3},{12,12,2},{19,12,1},{27,12,6},{35,12,2},
    {42,12,3},{59,12,4},{68,12,2},{75,12,1},{81,12,2},{84,12,8},{94,12,3},{102,12,1},
    {108,12,4},{117,12,2},{4,13,4},{12,13,2},{19,13,1},{26,13,7},{35,13,2},{42,13,3},
    {58,13,4},{68,13,2},{75,13,1},{81,13,2},{85,13,5},{91,13,1},{94,13,2},{102,13,1},
    {107,13,4},{117,13,2},{3,14,4},{12,14,2},{19,14,1},{26,14,7},{35,14,2},{43,14,2},
    {59,14,5},{68,14,2},{75,14,1},{81,14,3},{91,14,1},{94,14,2},{102,14,1},{108,14,5},
    {117,14,2},{4,15,2},{12,15,2},{19,15,1},{26,15,8},{35,15,2},{43,15,2},{59,15,6},
    {68,15,2},{75,15,1},{82,15,2},{91,15,1},{94,15,2},{102,15,1},{108,15,6},{117,15,2},
    {4,16,2},{12,16,2},{19,16,1},{26,16,11},{43,16,3},{60,16,6},{68,16,2},{75,16,1},
    {82,16,4},{89,16,3},{94,16,2},{102,16,1},{109,16,6},{117,16,2},{12,17,2},{19,17,1},
    {27,17,4},{33,17,4},{43,17,3},{64,17,3},{68,17,2},{75,17,1},{83,17,9},{94,17,2},
    {102,17,1},{113,17,3},{117,17,2},{12,18,2},{19,18,1},{34,18,3},{43,18,3},{65,18,5},
    {75,18,1},{84,18,7},{94,18,2},{102,18,1},{111,18,2},{114,18,5},{2,19,2},{12,19,2},
    {19,19,1},{35,19,2},{43,19,3},{66,19,4},{75,19,1},{85,19,5},{95,19,1},{102,19,1},
    {110,19,4},{115,19,4},{2,20,1},{12,20,2},{19,20,1},{36,20,1},{43,20,2},{67,20,3},
    {75,20,1},{95,20,1},{102,20,1},{110,20,4},{116,20,3},{2,21,2},{12,21,2},{19,21,1},
    {36,21,1},{42,21,3},{68,21,2},{75,21,1},{95,21,2},{102,21,1},{111,21,2},{117,21,2},
    {2,22,3},{12,22,2},{19,22,1},{36,22,1},{41,22,2},{68,22,2},{75,22,1},{96,22,1},
    {102,22,1},{117,22,2},{3,23,8},{12,23,2},{40,23,2},{69,23,1},{118,23,1},{4,24,10},
    {12,25,2},{13,26,1},
};

// The sign board with the Bangla name. dir = +1 faces -X (road side), -1 faces +X
void drawSignText(float px, float cy, float cz, float width, float dir) {
    float k = nightDim();
    float u = width / SIGN_W;
    glColor3f(1.0f * k, 0.95f * k, 0.55f * k);
    glBegin(GL_QUADS);
    for (int i = 0; i < SIGN_RUNS; i++) {
        float z1 = cz + dir * (signRuns[i][0] * u - width * 0.5f);
        float z2 = z1 + dir * signRuns[i][2] * u;
        float y1 = cy + (SIGN_H * 0.5f - signRuns[i][1]) * u;
        glVertex3f(px, y1, z1); glVertex3f(px, y1, z2);
        glVertex3f(px, y1 - u, z2); glVertex3f(px, y1 - u, z1);
    }
    glEnd();
}

void drawBazarGate(float x, float z) {
    float k = nightDim();
    glColor3f(0.48f, 0.32f, 0.12f);                       // Bamboo posts
    drawLimb(x, 0, z - 5.0f, x, 6.4f, z - 5.0f, 0.18f, 0.15f);
    drawLimb(x, 0, z + 5.0f, x, 6.4f, z + 5.0f, 0.18f, 0.15f);
    glColor3f(0.10f, 0.36f, 0.18f);                       // Green board
    glPushMatrix(); glTranslatef(x, 5.2f, z); glScalef(0.20f, 2.5f, 9.8f); glutSolidCube(1.0f); glPopMatrix();
    glDisable(GL_LIGHTING);
    drawSignText(x - 0.14f, 5.2f, z, 8.8f, 1.0f);
    drawSignText(x + 0.14f, 5.2f, z, 8.8f, -1.0f);
    glColor3f(0.85f * k, 0.15f * k, 0.10f * k);           // Red border
    glLineWidth(3.0f);
    for (int side = -1; side <= 1; side += 2) {
        glBegin(GL_LINE_LOOP);
        glVertex3f(x + side * 0.15f, 6.40f, z - 4.8f); glVertex3f(x + side * 0.15f, 6.40f, z + 4.8f);
        glVertex3f(x + side * 0.15f, 4.00f, z + 4.8f); glVertex3f(x + side * 0.15f, 4.00f, z - 4.8f);
        glEnd();
    }
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

void block(float x, float y, float z, float sx, float sy, float sz, float r, float g, float b) {
    glColor3f(r, g, b);
    glPushMatrix(); glTranslatef(x, y, z); glScalef(sx, sy, sz); glutSolidCube(1.0f); glPopMatrix();
}

// A basket full of one thing. item: 0 tomato, 1 potato, 2 eggplant, 3 pumpkin,
// 4 cabbage, 5 chili, 6 mango, 7 banana, 8 rice
void drawBasket(float x, float z, int item) {
    glColor3f(0.58f, 0.40f, 0.16f);
    drawLimb(x, 0.10f, z, x, 0.50f, z, 0.38f, 0.55f);
    static const float col[9][3] = {
        {0.90f, 0.12f, 0.08f}, {0.78f, 0.60f, 0.32f}, {0.36f, 0.08f, 0.42f},
        {0.90f, 0.50f, 0.08f}, {0.55f, 0.80f, 0.35f}, {0.12f, 0.55f, 0.10f},
        {0.98f, 0.70f, 0.08f}, {0.98f, 0.86f, 0.15f}, {0.96f, 0.93f, 0.84f}
    };
    const float *c = col[item];
    if (item == 8) { drawFruit(x, 0.50f, z, 0.52f, 0.30f, 0.52f, c[0], c[1], c[2]); return; }
    float sx = 0.14f, sy = 0.13f, sz = 0.14f;
    if (item == 1) { sx = 0.16f; sy = 0.12f; }
    if (item == 2) { sx = 0.09f; sy = 0.09f; sz = 0.26f; }
    if (item == 3 || item == 4) { sx = 0.24f; sy = 0.19f; sz = 0.24f; }
    if (item == 5) { sx = 0.04f; sy = 0.04f; sz = 0.18f; }
    if (item == 7) { sx = 0.08f; sy = 0.08f; sz = 0.25f; }
    for (int i = 0; i < 14; i++) {
        float a = i * 2.39996f;
        float d = 0.40f * sqrtf((i + 0.3f) / 14.0f);
        drawFruit(x + cosf(a) * d, 0.55f + 0.20f * (1.0f - d * 2.2f), z + sinf(a) * d, sx, sy, sz,
                  c[0], c[1] * (0.9f + 0.03f * (i % 4)), c[2]);
    }
}

void drawFishMat(float x, float z) {
    block(x, 0.14f, z, 1.6f, 0.06f, 3.0f, 0.20f, 0.45f, 0.20f);   // Banana leaf mat
    for (int i = 0; i < 10; i++) {
        float fx = x - 0.45f + (i % 2) * 0.9f, fz = z - 1.1f + (i / 2) * 0.55f;
        drawFruit(fx, 0.26f, fz, 0.36f, 0.08f, 0.13f, 0.72f, 0.78f, 0.84f);
        drawFruit(fx + 0.42f, 0.26f, fz, 0.10f, 0.04f, 0.16f, 0.55f, 0.60f, 0.68f);
    }
}

// Tin roof on four bamboo posts
void drawStallRoof(float x, float z, int color) {
    static const float roof[4][3] = {{0.62f, 0.66f, 0.70f}, {0.65f, 0.22f, 0.14f}, {0.22f, 0.42f, 0.65f}, {0.70f, 0.55f, 0.22f}};
    glColor3f(0.48f, 0.32f, 0.12f);
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2) {
            float h = (i < 0) ? 3.15f : 3.9f;
            drawLimb(x + i * 2.0f, 0, z + j * 2.1f, x + i * 2.0f, h, z + j * 2.1f, 0.10f, 0.09f);
        }
    float k = nightDim();
    glDisable(GL_LIGHTING);
    for (int i = 0; i < 14; i++) {                          // Corrugated sheets
        float z1 = z - 2.6f + i * 5.2f / 14.0f, z2 = z1 + 5.2f / 14.0f;
        float shade = ((i % 2) ? 0.78f : 1.0f) * k;
        glColor3f(roof[color][0] * shade, roof[color][1] * shade, roof[color][2] * shade);
        glBegin(GL_QUADS);
        glVertex3f(x - 2.5f, 3.05f, z1); glVertex3f(x + 2.5f, 4.00f, z1);
        glVertex3f(x + 2.5f, 4.00f, z2); glVertex3f(x - 2.5f, 3.05f, z2);
        glEnd();
    }
    glEnable(GL_LIGHTING);
}

// A shop: roof, goods in front (-X side) and a shopkeeper sitting behind them
void drawShop(float x, float z, int kind) {
    drawStallRoof(x, z, kind % 4);
    block(x + 0.3f, 0.09f, z, 3.8f, 0.10f, 4.2f, 0.55f, 0.40f, 0.22f);   // Floor

    if (kind == 0) {                       // Vegetables
        for (int i = 0; i < 3; i++) drawBasket(x - 1.2f, z - 1.3f + i * 1.3f, i);
        drawBasket(x - 0.1f, z - 1.5f, 3); drawBasket(x - 0.1f, z + 1.5f, 4);
    } else if (kind == 1) {                // Fish
        drawFishMat(x - 1.0f, z);
        drawBasket(x + 0.2f, z + 1.6f, 5);
    } else if (kind == 2) {                // Fruit
        drawBasket(x - 1.2f, z - 1.3f, 6); drawBasket(x - 1.2f, z, 7); drawBasket(x - 1.2f, z + 1.3f, 6);
        glColor3f(0.12f, 0.35f, 0.10f);
        for (int i = 0; i < 3; i++) drawFruit(x - 0.1f, 0.45f, z - 1.6f + i * 0.35f, 0.34f, 0.32f, 0.40f, 0.10f, 0.36f + 0.05f * i, 0.10f);   // Watermelon
        for (int i = 0; i < 9; i++)         // Bananas hanging from the roof
            drawFruit(x - 1.8f, 2.35f - 0.18f * (i / 3), z + 1.2f + 0.16f * (i % 3), 0.07f, 0.24f, 0.08f, 0.96f, 0.82f, 0.10f);
    } else if (kind == 3) {                // Rice and spices
        for (int i = 0; i < 3; i++) drawBasket(x - 1.2f, z - 1.3f + i * 1.3f, i == 1 ? 5 : 8);
        for (int i = 0; i < 3; i++) {       // Sacks
            drawFruit(x + 1.4f, 0.60f, z - 1.2f + i * 1.2f, 0.45f, 0.60f, 0.45f, 0.72f, 0.60f, 0.38f);
        }
    } else if (kind == 4) {                // Clay pots
        for (int i = 0; i < 8; i++) {
            float px = x - 1.4f + (i % 2) * 0.9f, pz = z - 1.5f + (i / 2) * 1.0f;
            drawFruit(px, 0.45f, pz, 0.38f, 0.34f, 0.38f, 0.66f, 0.28f, 0.13f);
            glColor3f(0.52f, 0.20f, 0.09f);
            drawLimb(px, 0.70f, pz, px, 0.92f, pz, 0.15f, 0.23f);
        }
    } else {                               // Tea stall with kettle, jars and a bench
        block(x - 0.7f, 0.65f, z, 0.9f, 1.1f, 3.0f, 0.45f, 0.28f, 0.12f);
        drawFruit(x - 0.7f, 1.50f, z - 0.8f, 0.30f, 0.30f, 0.30f, 0.55f, 0.58f, 0.62f);
        glColor3f(0.55f, 0.58f, 0.62f);
        drawLimb(x - 0.7f, 1.50f, z - 0.55f, x - 0.7f, 1.80f, z - 0.25f, 0.06f, 0.04f);
        for (int i = 0; i < 3; i++) block(x - 0.7f, 1.45f, z + 0.2f + i * 0.5f, 0.35f, 0.50f, 0.35f, 0.85f, 0.65f - 0.1f * i, 0.25f);
        block(x - 3.2f, 0.65f, z, 0.6f, 0.15f, 3.2f, 0.42f, 0.26f, 0.10f);
        block(x - 3.2f, 0.32f, z - 1.4f, 0.5f, 0.6f, 0.15f, 0.30f, 0.18f, 0.08f);
        block(x - 3.2f, 0.32f, z + 1.4f, 0.5f, 0.6f, 0.15f, 0.30f, 0.18f, 0.08f);
        glPushMatrix(); glTranslatef(x - 3.15f, 0.52f, z - 0.7f); glRotatef(90, 0, 1, 0); drawHuman(0, 5, POSE_SIT, timeVal * 5.0f, 0); glPopMatrix();
        glPushMatrix(); glTranslatef(x - 3.15f, 0.52f, z + 0.7f); glRotatef(90, 0, 1, 0); drawHuman(0, 2, POSE_SIT, timeVal * 6.0f + 2, 0); glPopMatrix();
    }
    // Shopkeeper sitting, facing the customers (some shops are closed at night)
    if (isNight() && kind != 1 && kind != 3 && kind != 5) return;
    drawPersonAt(x + 0.7f, z, -90, (kind == 4) ? 1 : 0, kind + 1, POSE_SIT, timeVal * 6.0f + kind);
}

// Shoppers walking up and down, with a shopping bag
void drawShopper(float x, float z1, float z2, float offset, int type, int color) {
    float len = z2 - z1;
    float d = fmodf(timeVal * 3.6f + offset, 2.0f * len);
    bool forward = d < len;
    float z = forward ? z1 + d : z2 - (d - len);
    heldBagHand = color % 2;                       // Bag held in the hand
    drawPersonAt(x, z, forward ? 0.0f : 180.0f, type, color, POSE_WALK, d * 3.0f);
    heldBagHand = -1;

}

// Two rows of shops with a walking aisle between them
void drawBazar() {
    float k = nightDim();
    glColor3f(0.60f * k, 0.45f * k, 0.27f * k);             // Trodden earth
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    glVertex3f(5.0f, 0.07f, -68.0f); glVertex3f(33.0f, 0.07f, -68.0f);
    glVertex3f(33.0f, 0.07f, -42.0f); glVertex3f(5.0f, 0.07f, -42.0f);
    glEnd();

    drawBazarGate(8.5f, -55.0f);

    // Front row (low sellers) and back row
    drawShop(17.0f, -64.5f, 0);
    drawShop(17.0f, -45.5f, 2);
    drawShop(28.0f, -63.0f, 1);
    drawShop(28.0f, -55.0f, 3);
    drawShop(28.0f, -47.0f, 4);
    drawShop(17.5f, -55.0f, 5);
    drawShopSigns();

    if (isNight()) {                                // Night: only a few people are still in the bazaar
        drawPersonAt(25.0f, -54.0f, 90, 0, 3);
        drawPersonAt(13.9f, -54.2f, 90, 0, 0);
        drawShopper(11.6f, -67.0f, -53.0f, 31.0f, 0, 5);
        return;
    }

    // Customers standing and buying (facing the sellers)
    drawPersonAt(13.9f, -64.0f, 90, 1, 1);
    drawPersonAt(13.9f, -45.0f, 90, 0, 2);
    drawPersonAt(13.8f, -46.7f, 90, 4, 4);
    drawPersonAt(25.0f, -62.5f, 90, 0, 0);
    drawPersonAt(25.0f, -54.0f, 90, 1, 3);
    drawPersonAt(25.0f, -56.2f, 90, 3, 1);
    drawPersonAt(25.0f, -47.5f, 90, 1, 4);

    // People coming and going
    drawShopper(21.4f, -66.0f, -43.0f, 0.0f, 0, 3);
    drawShopper(23.0f, -66.0f, -43.0f, 19.0f, 1, 2);
    drawShopper(11.6f, -67.0f, -53.0f, 31.0f, 0, 5);
    drawShopper(10.2f, -66.0f, -53.0f, 8.0f, 1, 0);

    // Open-air vegetable seller sitting on the ground
    drawBasket(10.8f, -49.8f, 0); drawBasket(11.4f, -48.8f, 4);
    drawPersonAt(12.2f, -49.5f, -90, 1, 5, POSE_SIT, timeVal * 6.0f);
}

// ===== Golden paddy field with farmers cutting the crop =====
#define PADDY_X1 10.0f
#define PADDY_X2 31.0f
#define PADDY_Z1 (-10.0f)
#define PADDY_Z2 13.0f

void paddyClump(float x, float z, float h, float k) {
    for (int i = 0; i < 7; i++) {
        float a = i * 0.9f + x * 3.0f + z;
        float tx = x + cosf(a) * 0.22f + 0.08f * sinf(timeVal * 2.0f + x * 0.4f + z * 0.3f);
        float tz = z + sinf(a) * 0.22f;
        float th = h * (0.82f + 0.03f * i);
        glColor3f(0.45f * k, 0.50f * k, 0.10f * k);
        glVertex3f(x - 0.04f, 0.1f, z); glVertex3f(x + 0.04f, 0.1f, z);
        glColor3f(0.90f * k, 0.72f * k, 0.18f * k);
        glVertex3f(tx, th, tz);
    }
}

// A tied bundle of cut paddy (aati): many separate straws, rope in the middle,
// flat cut stubble at one end and drooping grain heads at the other
float strawRand(unsigned &seed) { seed = seed * 1103515245u + 12345u; return ((seed >> 16) & 1023) / 1023.0f; }

void buildSheafList() {
    unsigned seed = 7u;
    sheafList = glGenLists(1);
    glNewList(sheafList, GL_COMPILE);
    glColor3f(0.66f, 0.52f, 0.16f);                              // Solid core inside the bundle
    drawLimb(-0.80f, 0, 0, 0.0f, 0, 0, 0.17f, 0.10f);
    drawLimb(0.0f, 0, 0, 0.50f, 0, 0, 0.10f, 0.17f);
    for (int i = 0; i < 120; i++) {
        float a = strawRand(seed) * 2.0f * BUSH_PI, d = sqrtf(strawRand(seed));
        float tone = 0.80f + 0.30f * strawRand(seed);
        float p[4][3] = {
            {-0.92f - 0.08f * strawRand(seed), sinf(a) * d * 0.25f, cosf(a) * d * 0.27f},   // Cut end
            { 0.00f, sinf(a) * d * 0.12f, cosf(a) * d * 0.12f},                             // Tied waist
            { 0.58f + 0.20f * strawRand(seed), sinf(a) * d * 0.27f, cosf(a) * d * 0.36f},   // Opening
            { 0.88f + 0.30f * strawRand(seed), 0, 0}                                        // Drooping tip
        };
        p[3][1] = p[2][1] - 0.05f - 0.14f * strawRand(seed);
        p[3][2] = p[2][2] * 1.30f;
        for (int n = 0; n < 4; n++) if (p[n][1] < -0.20f) p[n][1] = -0.20f + 0.03f * strawRand(seed);
        glColor3f(0.80f * tone, 0.66f * tone, 0.24f * tone);
        drawLimb(p[0][0], p[0][1], p[0][2], p[1][0], p[1][1], p[1][2], 0.016f, 0.014f);
        drawLimb(p[1][0], p[1][1], p[1][2], p[2][0], p[2][1], p[2][2], 0.014f, 0.011f);
        glColor3f(0.93f * tone, 0.70f * tone, 0.16f * tone);
        drawLimb(p[2][0], p[2][1], p[2][2], p[3][0], p[3][1], p[3][2], 0.009f, 0.006f);
        for (int g2 = 1; g2 <= 4; g2++) {                        // Rice grains
            float f = g2 / 4.0f;
            glPushMatrix();
            glTranslatef(p[2][0] + (p[3][0] - p[2][0]) * f, p[2][1] + (p[3][1] - p[2][1]) * f + ((g2 % 2) ? 0.014f : -0.014f),
                         p[2][2] + (p[3][2] - p[2][2]) * f);
            glScalef(0.045f, 0.019f, 0.019f);
            glutSolidSphere(1.0f, 5, 4);
            glPopMatrix();
        }
        glColor3f(0.93f, 0.82f, 0.48f);                          // Pale cut surface
        glPushMatrix(); glTranslatef(p[0][0], p[0][1], p[0][2]); glutSolidSphere(0.019f, 5, 4); glPopMatrix();
    }
    for (int turn = -1; turn <= 1; turn++)                       // Straw rope wound around the middle
        for (int i = 0; i < 18; i++) {
            float a = i * BUSH_PI / 9.0f, b = (i + 1) * BUSH_PI / 9.0f, ox = turn * 0.065f;
            glColor3f(0.48f, 0.34f, 0.12f);
            drawLimb(ox, sinf(a) * 0.142f, cosf(a) * 0.145f, ox + 0.012f, sinf(b) * 0.142f, cosf(b) * 0.145f, 0.027f, 0.027f);
        }
    glColor3f(0.55f, 0.40f, 0.15f);                              // Knot ends
    drawLimb(0, 0.15f, 0, 0.16f, 0.27f, 0.07f, 0.028f, 0.012f);
    drawLimb(0, 0.15f, 0, -0.10f, 0.27f, -0.08f, 0.028f, 0.012f);
    glEndList();
}

void drawSheafAt(float x, float y, float z, float angle) {
    if (sheafList == 0) buildSheafList();
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(angle, 0, 1, 0);
    glScalef(1.15f, 1.15f, 1.15f);
    glCallList(sheafList);
    glPopMatrix();
}

void drawSheaf(float x, float z, float angle) { drawSheafAt(x, 0.33f, z, angle); }

void drawPaddyField() {
    float k = nightDim();
    glDisable(GL_LIGHTING);
    glColor3f(0.48f * k, 0.38f * k, 0.18f * k);
    glBegin(GL_QUADS);
    glVertex3f(PADDY_X1, 0.07f, PADDY_Z1); glVertex3f(PADDY_X2, 0.07f, PADDY_Z1);
    glVertex3f(PADDY_X2, 0.07f, PADDY_Z2); glVertex3f(PADDY_X1, 0.07f, PADDY_Z2);
    glEnd();
    glBegin(GL_TRIANGLES);
    for (float x = PADDY_X1 + 0.4f; x < PADDY_X2; x += 0.6f)
        for (float z = PADDY_Z1 + 0.4f; z < PADDY_Z2; z += 0.6f) {
            float j = sinf(x * 12.9898f + z * 78.233f);
            bool cut = (z > 3.0f && x < 24.0f);          // This part is already harvested
            paddyClump(x + j * 0.15f, z + j * 0.1f, cut ? 0.28f : 1.05f + j * 0.12f, k);
        }
    glEnd();
    glEnable(GL_LIGHTING);

    drawSheaf(13.5f, 6.5f, 20); drawSheaf(17.0f, 8.0f, 75); drawSheaf(20.5f, 6.8f, -30); drawSheaf(15.5f, 10.5f, 50);
    // A small stack of bundles
    drawSheafAt(26.5f, 0.33f, 7.0f, 4); drawSheafAt(26.5f, 0.33f, 7.7f, -5); drawSheafAt(26.5f, 0.33f, 8.4f, 3);
    drawSheafAt(26.4f, 0.80f, 7.35f, -8); drawSheafAt(26.6f, 0.80f, 8.05f, 7); drawSheafAt(26.5f, 1.24f, 7.7f, 0);

    if (isNight()) return;                         // At night the farmers have gone home

    // Farmers bending at the edge of the standing paddy, cutting with a sickle (kachi)
    for (int i = 0; i < 4; i++)
        drawPersonAt(12.5f + i * 3.2f, 4.1f, 180, 2, i, POSE_HARVEST, timeVal * 8.0f + i * 1.4f);

    // One tired farmer sitting on a bundle of straw, resting, with a water pot beside him
    drawSheafAt(22.68f, 0.12f, 9.40f, -62);
    glPushMatrix(); glTranslatef(22.5f, 0.22f, 9.5f); glRotatef(-62.0f, 0, 1, 0);
    drawHuman(2, 4, POSE_REST, 0, 0);
    glColor3f(0.86f, 0.70f, 0.28f);                // His mathal lies on the ground
    glPushMatrix(); glTranslatef(-0.95f, -0.12f, 0.25f); glRotatef(-82, 1, 0, 0); glutSolidCone(0.50f, 0.27f, 22, 3); glPopMatrix();
    glColor3f(0.70f, 0.30f, 0.13f);                // Kolshi of water and a glass
    blob(0.92f, 0.10f, 0.20f, 0.30f, 0.28f, 0.30f);
    limbR(0.92f, 0.32f, 0.20f, 0.92f, 0.46f, 0.20f, 0.09f, 0.15f);
    glColor3f(0.75f, 0.78f, 0.82f);
    drawLimb(0.85f, -0.12f, 0.72f, 0.85f, 0.12f, 0.72f, 0.07f, 0.09f);
    glPopMatrix();
}

// Soft, bluish hills far behind the mountain, so the land does not end empty
void drawBackHills() {
    float sr, sg, sb;
    getSkyColor(sr, sg, sb);
    float k = nightDim();
    glDisable(GL_LIGHTING);
    for (int layer = 0; layer < 2; layer++) {
        float x = -135.0f - layer * 45.0f, mix = 0.30f + 0.30f * layer;
        glColor3f(0.10f * k * (1 - mix) + sr * mix, 0.32f * k * (1 - mix) + sg * mix, 0.16f * k * (1 - mix) + sb * mix);
        glBegin(GL_QUAD_STRIP);
        for (float z = -320.0f; z <= 320.0f; z += 8.0f) {
            float h = 11.0f + layer * 8.0f + 6.0f * sinf(z * 0.045f + layer * 2.0f) + 3.0f * sinf(z * 0.11f);
            glVertex3f(x, 0.0f, z);
            glVertex3f(x - 8.0f, h, z);
        }
        glEnd();
    }
    glEnable(GL_LIGHTING);
}

// ===== Realism upgrade: trees, palms, banana, faces, animals, birds, fireflies, kids' play, shop signs =====


// small repeatable random number (same result every frame for the same i, k)
static float hrand(int i, int k) {
    float h = sinf(i * 12.9898f + k * 78.233f) * 43758.5453f;
    return h - floorf(h);
}
static void colk(float r, float g, float b, float k) {
    glColor3f(fminf(1.0f, r * k), fminf(1.0f, g * k), fminf(1.0f, b * k));
}

// ============================================================================
//  1. REAL TREES: dark leafy core + many small shaded leaves (no big flat quads)
// ============================================================================
static void leafClump(float cx, float cy, float cz, float radius, int count, float leafLen) {
    float k = nightDim();
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < count; i++) {
        float th = rand01() * 2.0f * BUSH_PI;
        float v = rand01() * 2.0f - 1.0f;
        float h = sqrtf(1.0f - v * v);
        float rr = radius * (0.60f + 0.40f * rand01());
        float dx = cosf(th) * h, dy = v, dz = sinf(th) * h;
        float px = cx + dx * rr, py = cy + dy * rr * 0.80f, pz = cz + dz * rr;
        // leaf points outward, droops a little, random twist
        float ox = dx + (rand01() - 0.5f) * 0.9f;
        float oy = dy * 0.6f - 0.25f + (rand01() - 0.5f) * 0.6f;
        float oz = dz + (rand01() - 0.5f) * 0.9f;
        float ol = sqrtf(ox * ox + oy * oy + oz * oz) + 0.0001f;
        float len = leafLen * (0.90f + 0.5f * rand01());
        float lx = ox / ol * len, ly = oy / ol * len, lz = oz / ol * len;
        float sx = -lz, sz = lx, sy = (rand01() - 0.5f) * len * 0.5f;
        float sl = sqrtf(sx * sx + sy * sy + sz * sz) + 0.0001f;
        float w = len * ((leafLen > 0.4f) ? 0.13f : 0.21f);   // Narrow, pointed leaf
        sx = sx / sl * w; sy = sy / sl * w; sz = sz / sl * w;

        float light = 0.50f + 0.50f * (v + 1.0f) * 0.5f + (rand01() - 0.5f) * 0.20f;
        float r = (0.13f + 0.09f * rand01()) * light * leafMul[0] + leafAdd[0];
        float g = (0.44f + 0.16f * rand01()) * light * leafMul[1] + leafAdd[1];
        float b = 0.09f * light * leafMul[2] + leafAdd[2];

        colk(r * 0.65f, g * 0.65f, b * 0.65f, k); glVertex3f(px, py, pz);
        colk(r, g, b, k);                         glVertex3f(px + lx * 0.4f + sx, py + ly * 0.4f + sy + len * 0.06f, pz + lz * 0.4f + sz);
        colk(r * 1.1f, g * 1.1f, b, k);           glVertex3f(px + lx, py + ly, pz + lz);

        colk(r * 0.65f, g * 0.65f, b * 0.65f, k); glVertex3f(px, py, pz);
        colk(r * 1.1f, g * 1.1f, b, k);           glVertex3f(px + lx, py + ly, pz + lz);
        colk(r, g, b, k);                         glVertex3f(px + lx * 0.4f - sx, py + ly * 0.4f - sy + len * 0.06f, pz + lz * 0.4f - sz);
    }
    glEnd();
}

static void leafyCore(float cx, float cy, float cz, float radius) {
    float k = nightDim();
    colk(0.10f * leafMul[0] + leafAdd[0] * 0.5f, 0.30f * leafMul[1] + leafAdd[1] * 0.5f, 0.06f, k);
    glPushMatrix(); glTranslatef(cx, cy, cz); glScalef(1.0f, 0.82f, 1.0f);
    glutSolidSphere(radius, 10, 8);
    glPopMatrix();
}

static void buildOneTreeNew(GLuint list, int seed, float trunkH, float spread, float crownH, float leafLen) {
    srand(seed);
    glNewList(list, GL_COMPILE);

    // trunk, flared base, roots and bark ridges
    glColor3f(0.30f, 0.20f, 0.11f);
    drawLimb(0, 0, 0, 0.05f, trunkH * 0.35f, 0, 0.55f, 0.36f);
    glColor3f(0.34f, 0.23f, 0.12f);
    drawLimb(0.05f, trunkH * 0.35f, 0, 0, trunkH, 0, 0.36f, 0.26f);
    glColor3f(0.30f, 0.20f, 0.11f);
    for (int i = 0; i < 6; i++) {
        float a = i * 2.0f * BUSH_PI / 6.0f + 0.3f;
        drawLimb(0, 0.45f, 0, cosf(a) * 0.75f, -0.04f, sinf(a) * 0.75f, 0.24f, 0.07f);
    }

    // branches (each splits in two)
    float ends[24][3];
    int n = 0;
    for (int i = 0; i < 8; i++) {
        float a = i * 2.0f * BUSH_PI / 8.0f + rand01() * 0.5f;
        float reach = spread * (i < 6 ? 0.55f + rand01() * 0.2f : 0.2f);
        float mx = cosf(a) * reach, mz = sinf(a) * reach;
        float my = trunkH + crownH * (i < 6 ? 0.20f + rand01() * 0.2f : 0.60f);
        glColor3f(0.33f, 0.22f, 0.11f);
        drawLimb(0, trunkH - 0.5f + rand01() * 0.5f, 0, mx, my, mz, 0.20f, 0.11f);
        for (int t = 0; t < 2; t++) {
            float a2 = a + (t == 0 ? -0.5f : 0.5f);
            float ex = mx + cosf(a2) * spread * 0.30f;
            float ez = mz + sinf(a2) * spread * 0.30f;
            float ey = my + crownH * (0.08f + rand01() * 0.22f);
            glColor3f(0.36f, 0.24f, 0.12f);
            drawLimb(mx, my, mz, ex, ey, ez, 0.11f, 0.04f);
            ends[n][0] = ex; ends[n][1] = ey; ends[n][2] = ez; n++;
        }
    }

    glDisable(GL_LIGHTING);
    int cnt = (leafLen > 0.4f) ? 270 : 300;
    for (int i = 0; i < n; i++) {
        float cr = spread * 0.42f;
        leafyCore(ends[i][0], ends[i][1], ends[i][2], cr * 0.58f);
        leafClump(ends[i][0], ends[i][1], ends[i][2], cr, cnt, leafLen);
    }
    for (int i = 0; i < 18; i++) {                         // fill the middle and top
        float a = i * 2.39996f;
        float d = spread * 0.65f * sqrtf((i + 0.5f) / 18.0f);
        float y = trunkH + crownH * (0.90f - 0.40f * d / spread) + (rand01() - 0.5f) * 0.5f;
        leafyCore(cosf(a) * d, y, sinf(a) * d, spread * 0.24f);
        leafClump(cosf(a) * d, y, sinf(a) * d, spread * 0.40f, cnt, leafLen);
    }
    glEnable(GL_LIGHTING);
    glEndList();
}

// ============================================================================
//  2. COCONUT PALMS and TAL (palmyra) PALMS
// ============================================================================
static GLuint coconutList[2] = {0, 0};
static GLuint talList = 0;

static void palmFrond(float cx, float cy, float cz, float ang, float L, float droop, float k) {
    const int N = 10;
    float rx[N + 1], ry[N + 1], rz[N + 1];
    float dx = cosf(ang), dz = sinf(ang), px = -dz, pz = dx;
    for (int j = 0; j <= N; j++) {
        float t = (float)j / N;
        rx[j] = cx + dx * L * t;
        rz[j] = cz + dz * L * t;
        ry[j] = cy + L * (0.50f * t - droop * t * t);
    }
    glBegin(GL_TRIANGLES);
    for (int j = 1; j < N; j++) {
        float t = (float)j / N;
        float ll = L * 0.27f * (0.30f + 0.70f * sinf(BUSH_PI * t));
        for (int s = -1; s <= 1; s += 2) {
            float tipx = rx[j] + px * s * ll * 0.80f + dx * ll * 0.60f;
            float tipy = ry[j] - ll * 0.55f;
            float tipz = rz[j] + pz * s * ll * 0.80f + dz * ll * 0.60f;
            glColor3f(0.10f * k, 0.30f * k, 0.06f * k);
            glVertex3f(rx[j], ry[j], rz[j]);
            glVertex3f(rx[j + 1], ry[j + 1], rz[j + 1]);
            glColor3f((0.26f + 0.04f * s) * k, 0.55f * k, 0.12f * k);
            glVertex3f(tipx, tipy, tipz);
        }
    }
    glEnd();
    glLineWidth(2.5f);
    glColor3f(0.42f * k, 0.50f * k, 0.18f * k);
    glBegin(GL_LINE_STRIP);
    for (int j = 0; j <= N; j++) glVertex3f(rx[j], ry[j], rz[j]);
    glEnd();
    glLineWidth(1.0f);
}

static void buildCoconut(GLuint list, int seed, float H, float lean, float lean2) {
    srand(seed);
    float k = nightDim();
    glNewList(list, GL_COMPILE);
    const int N = 12;
    float tx[N + 1], ty[N + 1], tz[N + 1];
    for (int i = 0; i <= N; i++) { float t = (float)i / N; tx[i] = lean * t * t; ty[i] = H * t; tz[i] = lean2 * t * t; }
    glColor3f(0.36f, 0.30f, 0.21f);
    drawLimb(0, 0, 0, 0, 0.5f, 0, 0.44f, 0.33f);
    for (int i = 0; i < N; i++) {            // ringed trunk
        float r0 = 0.32f - 0.12f * i / N, r1 = 0.32f - 0.12f * (i + 1) / N;
        if (i % 2) glColor3f(0.46f, 0.39f, 0.29f); else glColor3f(0.38f, 0.31f, 0.22f);
        drawLimb(tx[i], ty[i], tz[i], tx[i + 1], ty[i + 1], tz[i + 1], r0 * (i % 2 ? 1.0f : 1.07f), r1 * (i % 2 ? 1.07f : 1.0f));
    }
    float cx = tx[N], cy = ty[N], cz = tz[N];
    glColor3f(0.36f, 0.42f, 0.12f);          // coconuts
    for (int i = 0; i < 6; i++) {
        float a = i * 1.05f;
        glPushMatrix();
        glTranslatef(cx + cosf(a) * 0.28f, cy - 0.25f - 0.10f * (i % 2), cz + sinf(a) * 0.28f);
        glutSolidSphere(0.19f, 8, 6);
        glPopMatrix();
    }
    glDisable(GL_LIGHTING);
    for (int i = 0; i < 11; i++) {
        float ang = i * 2.0f * BUSH_PI / 11.0f + rand01() * 0.25f;
        float L = 3.6f + rand01() * 0.9f;
        palmFrond(cx, cy + 0.05f, cz, ang, L, 0.75f + rand01() * 0.45f, k);
    }
    glEnable(GL_LIGHTING);
    glEndList();
}

static void buildTal(GLuint list, int seed) {
    srand(seed);
    float k = nightDim();
    glNewList(list, GL_COMPILE);
    const float H = 8.6f;
    const int N = 14;
    for (int i = 0; i < N; i++) {
        float y0 = H * i / N, y1 = H * (i + 1) / N;
        float r0 = 0.30f + 0.05f * sinf(BUSH_PI * i / N) + (i == 0 ? 0.12f : 0.0f);
        float r1 = 0.30f + 0.05f * sinf(BUSH_PI * (i + 1) / N) - 0.04f * (i + 1) / N;
        if (i % 2) glColor3f(0.36f, 0.31f, 0.26f); else glColor3f(0.29f, 0.25f, 0.20f);
        drawLimb(0, y0, 0, 0, y1, 0, r0, r1);
    }
    glColor3f(0.17f, 0.13f, 0.09f);          // fruit cluster
    for (int i = 0; i < 6; i++) {
        float a = i * 1.1f;
        glPushMatrix(); glTranslatef(cosf(a) * 0.32f, H - 0.3f - 0.1f * (i % 2), sinf(a) * 0.32f);
        glutSolidSphere(0.20f, 8, 6); glPopMatrix();
    }
    glDisable(GL_LIGHTING);
    for (int i = 0; i < 20; i++) {           // stiff fan shaped leaves
        float ang = i * 2.0f * BUSH_PI / 20.0f + rand01() * 0.15f;
        float px = cosf(ang) * 0.9f, pz = sinf(ang) * 0.9f, py = H + 0.30f + 0.25f * (i % 3);
        glColor3f(0.40f * k, 0.36f * k, 0.15f * k);
        glLineWidth(2.0f);
        glBegin(GL_LINES); glVertex3f(0, H + 0.1f, 0); glVertex3f(px, py, pz); glEnd();
        glLineWidth(1.0f);
        glBegin(GL_TRIANGLES);                 // Separate drooping blades, so the fan looks like a real palm leaf
        for (int j = 0; j <= 8; j++) {
            float d = (j - 4) / 4.0f * 0.62f;
            float fl = 1.9f * (1.0f - 0.18f * fabsf(d));
            for (int sd = -1; sd <= 1; sd += 2) {
                float a2 = ang + d + sd * 0.045f;
                glColor3f(0.12f * k, 0.30f * k, 0.07f * k);
                glVertex3f(px, py, pz);
                glColor3f((0.30f + 0.06f * (j % 2)) * k, 0.56f * k, 0.14f * k);
                glVertex3f(px + cosf(a2 + sd * 0.0f) * fl, py + 0.10f - 0.95f * fabsf(d) - 0.55f, pz + sinf(a2) * fl);
                glColor3f((0.22f + 0.06f * (j % 2)) * k, 0.46f * k, 0.12f * k);
                glVertex3f(px + cosf(ang + d) * fl * 0.55f, py + 0.22f - 0.45f * fabsf(d) - 0.20f, pz + sinf(ang + d) * fl * 0.55f);
            }
        }
        glEnd();
    }
    glEnable(GL_LIGHTING);
    glEndList();
}

void buildTreeListsNew() {
    if (mangoTreeList == 0) mangoTreeList = glGenLists(1);
    for (int i = 0; i < 3; i++) if (shadeTreeList[i] == 0) shadeTreeList[i] = glGenLists(1);
    if (coconutList[0] == 0) coconutList[0] = glGenLists(1);
    if (coconutList[1] == 0) coconutList[1] = glGenLists(1);
    if (talList == 0) talList = glGenLists(1);

    buildOneTreeNew(shadeTreeList[0], 11, 3.2f, 3.0f, 3.4f, 0.34f);   // round tree
    buildOneTreeNew(shadeTreeList[1], 23, 3.6f, 2.5f, 4.2f, 0.33f);   // tall tree
    buildOneTreeNew(shadeTreeList[2], 37, 2.9f, 3.5f, 2.8f, 0.34f);   // wide tree
    buildOneTreeNew(mangoTreeList,    53, 2.8f, 3.1f, 3.3f, 0.45f);   // mango tree
    buildCoconut(coconutList[0], 71, 9.0f, 1.3f, 0.3f);
    buildCoconut(coconutList[1], 83, 10.5f, -1.6f, 0.6f);
    buildTal(talList, 97);
}

static void drawPalmAt(GLuint list, float x, float z, float scale, float rot) {
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(rot, 0, 1, 0);
    glScalef(scale, scale, scale);
    glCallList(list);
    glPopMatrix();
}

void drawPalmTrees() {
    static const float coco[7][4] = {{-34, -16, 1.0f, 20}, {-13, -33, 1.1f, 140}, {-12, 50, 0.95f, 260},
                                     {-38, 10, 1.05f, 80}, {31, -16, 1.0f, 200}, {13, 24, 1.1f, 10}, {32, 28, 0.95f, 300}};
    static const float tal[5][4]  = {{-48, -8, 1.0f, 0}, {-31, -54, 1.1f, 60}, {31, -82, 1.0f, 120},
                                     {31, 95, 1.05f, 200}, {-12, 78, 1.0f, 30}};
    for (int i = 0; i < 7; i++) drawPalmAt(coconutList[i % 2], coco[i][0], coco[i][1], coco[i][2], coco[i][3]);
    for (int i = 0; i < 5; i++) drawPalmAt(talList, tal[i][0], tal[i][1], tal[i][2], tal[i][3]);
}

// ============================================================================
//  3. BANANA TREE: layered green/brown pseudostem, big leaves, flower bud
// ============================================================================
void drawBananaTreeNew(float x, float z, float scale) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glScalef(scale, scale, scale);

    for (int i = 0; i < 9; i++) {
        float y0 = i * 0.56f, y1 = y0 + 0.60f;
        float r0 = 0.50f - 0.025f * i, r1 = r0 - 0.025f;
        if (i < 2) glColor3f(0.46f, 0.34f, 0.17f);              // dry brown sheaths at the base
        else if (i % 2) glColor3f(0.50f, 0.62f, 0.27f);
        else glColor3f(0.42f, 0.55f, 0.22f);
        drawLimb(0.0f, y0, 0.0f, 0.0f, y1, 0.0f, r0, r1);
        glColor3f(0.28f, 0.36f, 0.12f);                         // dark line between sheaths
        drawLimb(0.0f, y1 - 0.04f, 0.0f, 0.0f, y1 + 0.02f, 0.0f, r1 * 1.06f, r1 * 1.06f);
    }

    const float leafAngles[9] = {-165.0f, -130.0f, -95.0f, -58.0f, -20.0f, 18.0f, 55.0f, 95.0f, 145.0f};
    const float leafLengths[9] = {3.6f, 4.0f, 4.5f, 4.6f, 4.1f, 4.5f, 4.2f, 3.9f, 3.7f};
    for (int i = 0; i < 9; ++i) {
        float lift = (i == 2 || i == 7) ? 1.0f : 0.30f;
        float droop = (i == 2 || i == 7) ? 0.25f : 1.15f + 0.12f * (i % 3);
        drawBananaLeaf(leafAngles[i], leafLengths[i], 0.48f, lift, droop, i % 4);
    }

    glDisable(GL_LIGHTING);
    glColor3f(0.30f * nightDim(), 0.47f * nightDim(), 0.10f * nightDim());
    glLineWidth(4.0f);
    glBegin(GL_LINE_STRIP);
    glVertex3f(0.0f, 5.05f, 0.05f); glVertex3f(0.18f, 4.65f, 0.35f); glVertex3f(0.28f, 4.15f, 0.60f);
    glEnd();
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);

    for (int row = 0; row < 2; ++row) {
        float yy = 3.75f - row * 0.48f;
        int count = (row == 0) ? 6 : 5;
        for (int i = 0; i < count; ++i) {
            float xx = (i - (count - 1) * 0.5f) * 0.19f;
            float zz = 0.62f + 0.08f * (1.0f - fabsf(i - (count - 1) * 0.5f));
            drawBanana(xx, yy, zz, 1.0f, (i - (count - 1) * 0.5f) * 10.0f);
        }
    }
    glColor3f(0.45f, 0.10f, 0.30f);                              // purple flower bud
    blob(0.30f, 3.10f, 0.62f, 0.16f, 0.30f, 0.14f);
    glPopMatrix();
}

// ============================================================================
//  4. NATURAL FACES (longer head, jaw, chin, real eyes, brows, nose, lips)
// ============================================================================
void buildFaceNew(bool woman, int tone, int style) {
    static const float skinTone[3][3] = {{0.76f, 0.53f, 0.37f}, {0.65f, 0.43f, 0.28f}, {0.83f, 0.61f, 0.44f}};
    const float *s = skinTone[tone];
    bool old = (!woman && style == 3);
    float hr = old ? 0.72f : 0.06f, hg = old ? 0.71f : 0.04f, hb = old ? 0.69f : 0.028f;

    glColor3f(s[0], s[1], s[2]);
    blob(0, 0.020f, -0.010f, 0.200f, 0.252f, 0.214f);                          // skull
    blob(0, -0.070f, 0.050f, woman ? 0.150f : 0.168f, 0.150f, 0.160f);         // cheeks and jaw
    blob(0, -0.150f, 0.105f, woman ? 0.075f : 0.092f, 0.062f, 0.075f);         // chin
    glColor3f(s[0] * 1.04f, s[1] * 1.04f, s[2] * 1.04f);
    blob(0, 0.115f, 0.115f, 0.135f, 0.075f, 0.090f);                            // forehead

    for (int e = -1; e <= 1; e += 2) {
        glColor3f(s[0] * 0.86f, s[1] * 0.84f, s[2] * 0.84f);
        blob(e * 0.082f, 0.030f, 0.178f, 0.056f, 0.034f, 0.022f);               // eye socket shade
        glColor3f(0.95f, 0.93f, 0.89f);
        blob(e * 0.080f, 0.022f, 0.190f, 0.043f, 0.022f, 0.017f);               // white of the eye
        glColor3f(0.20f, 0.11f, 0.06f);
        blob(e * 0.078f, 0.021f, 0.203f, 0.022f, 0.022f, 0.009f);               // iris
        glColor3f(0.02f, 0.01f, 0.01f);
        blob(e * 0.078f, 0.021f, 0.210f, 0.011f, 0.011f, 0.005f);               // pupil
        glColor3f(1.0f, 1.0f, 1.0f);
        blob(e * 0.071f, 0.028f, 0.213f, 0.004f, 0.004f, 0.003f);               // eye sparkle
        glColor3f(woman ? 0.04f : 0.10f, woman ? 0.02f : 0.06f, 0.03f);        // upper lid and lashes
        drawLimb(e * 0.038f, 0.036f, 0.206f, e * 0.080f, 0.048f, 0.210f, 0.0075f, 0.0095f);
        drawLimb(e * 0.080f, 0.048f, 0.210f, e * 0.124f, 0.034f, 0.190f, 0.0095f, 0.005f);
        glColor3f(old ? 0.58f : 0.07f, old ? 0.56f : 0.045f, old ? 0.53f : 0.03f);   // eyebrows
        drawLimb(e * 0.030f, 0.076f, 0.206f, e * 0.082f, 0.092f, 0.203f, woman ? 0.0085f : 0.013f, woman ? 0.0085f : 0.014f);
        drawLimb(e * 0.082f, 0.092f, 0.203f, e * 0.134f, 0.070f, 0.175f, woman ? 0.0085f : 0.012f, 0.004f);
        glColor3f(s[0] * 0.95f, s[1] * 0.93f, s[2] * 0.93f);
        blob(e * 0.200f, 0.000f, -0.010f, 0.026f, 0.060f, 0.040f);              // ears
        glColor3f(s[0] * 0.80f, s[1] * 0.74f, s[2] * 0.72f);
        blob(e * 0.205f, 0.000f, -0.002f, 0.012f, 0.040f, 0.022f);
        glColor3f(fminf(1.0f, s[0] + 0.06f), s[1] * 0.92f, s[2] * 0.90f);       // soft cheeks
        blob(e * 0.115f, -0.050f, 0.150f, 0.050f, 0.040f, 0.030f);
    }

    glColor3f(s[0] * 0.98f, s[1] * 0.95f, s[2] * 0.93f);                         // nose
    drawLimb(0, 0.040f, 0.200f, 0, -0.042f, 0.240f, 0.014f, 0.024f);
    blob(0, -0.050f, 0.240f, 0.031f, 0.023f, 0.022f);
    blob(-0.027f, -0.052f, 0.222f, 0.018f, 0.015f, 0.016f);
    blob( 0.027f, -0.052f, 0.222f, 0.018f, 0.015f, 0.016f);
    glColor3f(0.10f, 0.05f, 0.04f);
    blob(-0.012f, -0.060f, 0.253f, 0.007f, 0.005f, 0.004f);
    blob( 0.012f, -0.060f, 0.253f, 0.007f, 0.005f, 0.004f);

    for (int e = -1; e <= 1; e += 2) {                                           // lips with a gentle smile
        if (woman) glColor3f(0.66f, 0.24f, 0.24f); else glColor3f(s[0] * 0.78f, s[1] * 0.58f, s[2] * 0.58f);
        drawLimb(0, -0.102f, 0.213f, e * 0.058f, -0.094f, 0.192f, 0.0115f, 0.004f);
        if (woman) glColor3f(0.72f, 0.28f, 0.27f); else glColor3f(s[0] * 0.84f, s[1] * 0.64f, s[2] * 0.62f);
        drawLimb(0, -0.121f, 0.208f, e * 0.050f, -0.100f, 0.190f, 0.0145f, 0.005f);
    }
    if (!woman && (style == 1 || old)) {                                         // moustache
        glColor3f(hr, hg, hb);
        for (int e = -1; e <= 1; e += 2) drawLimb(0, -0.078f, 0.220f, e * 0.078f, -0.094f, 0.192f, 0.016f, 0.005f);
    }
    if (old) {                                                                   // white beard
        glColor3f(0.76f, 0.75f, 0.72f);
        blob(0, -0.175f, 0.115f, 0.100f, 0.068f, 0.085f);
        for (int e = -1; e <= 1; e += 2) drawLimb(e * 0.085f, -0.165f, 0.11f, e * 0.175f, -0.045f, 0.035f, 0.040f, 0.018f);
    }

    glColor3f(hr, hg, hb);                                                       // hair
    glPushMatrix(); glTranslatef(0, 0.018f, -0.008f);
    if (woman) hairShell(0.224f, 0.268f, 0.236f, 0.56f, -0.42f, -0.72f, 0.13f);
    else       hairShell(0.220f, 0.266f, 0.232f, 0.64f, 0.06f, -0.52f, style == 2 ? 0.08f : 0.0f);
    glPopMatrix();
    if (!woman) {                                                                // sideburns
        for (int e = -1; e <= 1; e += 2) blob(e * 0.190f, -0.020f, 0.050f, 0.020f, 0.070f, 0.040f);
    } else if (style == 4) {                                                     // girl with two braids
        for (int e = -1; e <= 1; e += 2) {
            for (int i = 0; i < 5; i++) blob(e * (0.18f + 0.008f * i), -0.12f - 0.075f * i, -0.07f + 0.012f * i, 0.052f, 0.055f, 0.050f);
            glColor3f(0.88f, 0.10f, 0.12f); blob(e * 0.22f, -0.48f, -0.015f, 0.06f, 0.025f, 0.05f);
            glColor3f(hr, hg, hb);
        }
    } else {
        blob(0, -0.085f, -0.230f, 0.130f, 0.105f, 0.095f);                       // bun
        glColor3f(0.95f, 0.75f, 0.18f);                                          // earrings
        blob(-0.215f, -0.075f, 0.0f, 0.018f, 0.024f, 0.018f);
        blob( 0.215f, -0.075f, 0.0f, 0.018f, 0.024f, 0.018f);
        glColor3f(0.80f, 0.04f, 0.04f);                                          // bindi
        blob(0, 0.112f, 0.200f, 0.014f, 0.014f, 0.007f);
    }
}

// ============================================================================
//  5. COW / GOAT / HEN: patches, fur strokes and feather strokes over the body
//     (called right after drawQuadruped / drawFowl, same transform)
// ============================================================================
void drawAnimalMarkings(int kind, int coat, const Walk &w, bool lying) {
    static const float cowCoat[3][3]  = {{0.55f, 0.27f, 0.12f}, {0.82f, 0.78f, 0.70f}, {0.26f, 0.16f, 0.11f}};
    static const float goatCoat[3][3] = {{0.10f, 0.09f, 0.09f}, {0.50f, 0.30f, 0.16f}, {0.86f, 0.82f, 0.74f}};
    bool goat = (kind == 1);
    float k = nightDim();
    const float *c = goat ? goatCoat[coat % 3] : cowCoat[coat % 3];
    float drop = lying ? -0.72f : (w.moving ? 0.035f * fabsf(sinf(w.step)) : 0.0f);
    float rz = goat ? 0.40f : 0.46f;

    glPushMatrix();
    glTranslatef(0, drop, 0);

    // patches (white on dark coats, brown on the pale cow)
    float pr = 0.90f, pg = 0.87f, pb = 0.80f;
    if (coat == 1 && !goat) { pr = 0.50f; pg = 0.28f; pb = 0.14f; }
    if (goat && coat == 2)  { pr = 0.22f; pg = 0.16f; pb = 0.12f; }
    glColor3f(pr, pg, pb);
    int nSpots = goat ? 4 : 6;
    for (int i = 0; i < nSpots; i++)
        for (int side = -1; side <= 1; side += 2) {
            float x = (hrand(i + coat * 7, kind + side * 3) - 0.5f) * 1.5f;
            float y = 1.05f + hrand(i + 3, coat + kind * 5 + side) * 0.42f;
            float t = 1.0f - (x / 0.92f) * (x / 0.92f) - ((y - 1.2f) / 0.52f) * ((y - 1.2f) / 0.52f);
            if (t < 0.12f) continue;
            float zz = side * rz * sqrtf(t);
            blob(x, y, zz * 0.97f, 0.16f + 0.14f * hrand(i, 9 + side), 0.12f + 0.10f * hrand(i, 4 + side), 0.07f);
        }

    // short hair strokes give the skin a natural texture
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    int n = goat ? 220 : 150;
    float len = goat ? 0.16f : 0.09f;
    for (int i = 0; i < n; i++) {
        float th = hrand(i, 21 + coat) * 2.0f * BUSH_PI;
        float v = hrand(i, 22 + coat) * 1.5f - 0.6f;
        float hh = sqrtf(1.0f - v * v);
        float dx = cosf(th) * hh, dz = sinf(th) * hh;
        float px = 0.93f * dx, py = 1.20f + 0.53f * v, pz = (rz + 0.01f) * dz;
        float f = 0.78f + 0.42f * hrand(i, 23);
        colk(c[0] * f, c[1] * f, c[2] * f, k);
        glVertex3f(px, py, pz);
        glVertex3f(px - len, py - len * 0.45f, pz * 1.02f);
    }
    glEnd();
    glEnable(GL_LIGHTING);
    glPopMatrix();
}

void drawFowlMarkings(int kind, int coat, const Walk &w, bool sitting) {
    static const float feather[4][3] = {{0.62f, 0.34f, 0.14f}, {0.74f, 0.30f, 0.06f}, {0.98f, 0.82f, 0.25f}, {0.88f, 0.84f, 0.76f}};
    const float *c = feather[(kind == 0 && coat) ? 3 : kind];
    float k = nightDim();
    float peck = 0.0f;
    if (!sitting && !w.moving) { float s = sinf(timeVal * 9.0f + coat * 2.0f + kind); peck = w.rest * (s > 0 ? s : 0); }
    float bobz = w.moving ? 0.06f * sinf(w.step * 2.0f) : 0.0f;
    float hy = sitting ? 0.76f : 0.90f - 0.72f * peck;
    float hz = sitting ? 0.24f : 0.34f + 0.20f * peck + bobz;

    glPushMatrix();
    glTranslatef(0, sitting ? -0.24f : 0.0f, 0);
    if (kind != 2) {                                       // neck feathers (golden on the rooster)
        if (kind == 1) glColor3f(0.95f, 0.60f, 0.08f); else glColor3f(c[0] * 0.80f, c[1] * 0.80f, c[2] * 0.80f);
        for (int i = 0; i < 3; i++) {
            float f = 0.25f + 0.22f * i;
            blob(0, 0.56f + (hy - 0.56f) * f, 0.20f + (hz - 0.20f) * f - 0.01f, 0.12f - 0.012f * i, 0.07f, 0.11f - 0.010f * i);
        }
    }
    glPushMatrix();
    glTranslatef(0, 0.50f, 0);
    glRotatef(-12.0f + 28.0f * peck, 1, 0, 0);
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    int n = (kind == 2) ? 40 : 90;
    for (int i = 0; i < n; i++) {
        float th = hrand(i, 31 + kind) * 2.0f * BUSH_PI;
        float v = hrand(i, 32 + kind + coat) * 1.7f - 0.7f;
        float hh = sqrtf(1.0f - v * v);
        float px = 0.245f * cosf(th) * hh, py = 0.235f * v, pz = 0.345f * sinf(th) * hh;
        float f = 0.70f + 0.60f * hrand(i, 33);
        if (kind == 1 && (i % 3 == 0)) colk(0.10f, 0.30f, 0.18f, k);
        else if (kind == 1) colk(0.60f * f, 0.17f * f, 0.04f * f, k);
        else colk(c[0] * f, c[1] * f, c[2] * f, k);
        glVertex3f(px, py, pz);
        glVertex3f(px, py - 0.05f, pz - 0.08f);
    }
    glEnd();
    glEnable(GL_LIGHTING);
    glPopMatrix();
    glPopMatrix();
}

// ============================================================================
//  6. REAL BIRDS: shalik (myna), bok (egret), kak (crow) with jointed flapping wings
// ============================================================================
static void birdWing(int side, float L1, float L2, float ch1, float ch2, float th1, float th2,
                     const float *cIn, const float *cOut, const float *cTip, float k) {
    float sx = side * 0.10f, sy = 0.07f, sz = 0.12f;
    float ex = sx + side * cosf(th1) * L1, ey = sy + sinf(th1) * L1, ez = sz - 0.08f * L1;
    float tx = ex + side * cosf(th2) * L2, ty = ey + sinf(th2) * L2, tz = ez - 0.30f * L2;
    glBegin(GL_QUADS);                                           // inner wing
    colk(cIn[0], cIn[1], cIn[2], k);
    glVertex3f(sx, sy, sz); glVertex3f(ex, ey, ez);
    colk(cIn[0] * 0.82f, cIn[1] * 0.82f, cIn[2] * 0.82f, k);
    glVertex3f(ex, ey, ez - ch2); glVertex3f(sx, sy, sz - ch1);
    glEnd();
    glBegin(GL_QUADS);                                           // outer wing
    colk(cOut[0], cOut[1], cOut[2], k);
    glVertex3f(ex, ey, ez); glVertex3f(tx, ty, tz);
    colk(cOut[0] * 0.82f, cOut[1] * 0.82f, cOut[2] * 0.82f, k);
    glVertex3f(tx, ty, tz - ch2 * 0.5f); glVertex3f(ex, ey, ez - ch2);
    glEnd();
    glBegin(GL_TRIANGLES);                                       // feather tips
    colk(cTip[0], cTip[1], cTip[2], k);
    for (int f = 0; f < 4; f++) {
        float a0 = f / 4.0f, a1 = (f + 1) / 4.0f;
        float zA = ez - ch2, zB = tz - ch2 * 0.5f;
        float x0 = ex + (tx - ex) * a0, y0 = ey + (ty - ey) * a0, z0 = zA + (zB - zA) * a0;
        float x1 = ex + (tx - ex) * a1, y1 = ey + (ty - ey) * a1, z1 = zA + (zB - zA) * a1;
        glVertex3f(x0, y0, z0); glVertex3f(x1, y1, z1);
        glVertex3f((x0 + x1) * 0.5f, (y0 + y1) * 0.5f - 0.03f, (z0 + z1) * 0.5f - ch2 * 0.75f);
    }
    glEnd();
}

static void drawBirdNew(int sp, float x, float y, float z, float heading, float roll,
                        float ph, float amp, float scale) {
    float k = nightDim();
    float th1 = amp * sinf(ph), th2 = amp * 1.25f * sinf(ph - 0.9f);
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(heading, 0, 1, 0);
    glRotatef(roll, 0, 0, 1);
    glScalef(scale, scale, scale);

    if (sp == 0) {                                   // shalik (myna): brown, black head, yellow beak, white wing patch
        static const float wi[3] = {0.42f, 0.28f, 0.17f}, wo[3] = {0.30f, 0.20f, 0.13f}, wt[3] = {0.92f, 0.90f, 0.85f};
        colk(0.45f, 0.30f, 0.18f, k); blob(0, 0, 0, 0.20f, 0.19f, 0.38f);
        colk(0.70f, 0.58f, 0.44f, k); blob(0, -0.07f, 0.05f, 0.16f, 0.11f, 0.30f);
        colk(0.10f, 0.08f, 0.07f, k); blob(0, 0.10f, 0.40f, 0.14f, 0.14f, 0.15f);
        colk(0.98f, 0.85f, 0.12f, k); blob(-0.10f, 0.11f, 0.47f, 0.03f, 0.03f, 0.02f); blob(0.10f, 0.11f, 0.47f, 0.03f, 0.03f, 0.02f);
        colk(0.98f, 0.76f, 0.10f, k); drawLimb(0, 0.07f, 0.52f, 0, 0.05f, 0.74f, 0.045f, 0.012f);
        glBegin(GL_TRIANGLES);
        colk(0.22f, 0.15f, 0.10f, k); glVertex3f(-0.12f, 0, -0.30f); glVertex3f(0.12f, 0, -0.30f);
        colk(0.15f, 0.10f, 0.07f, k); glVertex3f(0, -0.02f, -0.85f);
        glEnd();
        colk(0.98f, 0.76f, 0.10f, k);
        drawLimb(-0.06f, -0.15f, 0.0f, -0.07f, -0.22f, -0.20f, 0.018f, 0.012f);
        drawLimb( 0.06f, -0.15f, 0.0f,  0.07f, -0.22f, -0.20f, 0.018f, 0.012f);
        birdWing(-1, 0.55f, 0.65f, 0.40f, 0.30f, th1, th2, wi, wo, wt, k);
        birdWing( 1, 0.55f, 0.65f, 0.40f, 0.30f, th1, th2, wi, wo, wt, k);
    } else if (sp == 1) {                            // bok (egret): white, S-shaped neck, long yellow bill, trailing legs
        static const float wi[3] = {0.97f, 0.97f, 0.95f}, wo[3] = {0.93f, 0.93f, 0.92f}, wt[3] = {0.82f, 0.82f, 0.82f};
        colk(0.97f, 0.97f, 0.95f, k); blob(0, 0, 0, 0.17f, 0.16f, 0.50f);
        colk(0.87f, 0.87f, 0.86f, k); blob(0, -0.06f, 0.0f, 0.14f, 0.09f, 0.42f);
        colk(0.96f, 0.96f, 0.94f, k);
        drawLimb(0, 0.05f, 0.42f, 0, 0.22f, 0.56f, 0.07f, 0.055f);
        drawLimb(0, 0.22f, 0.56f, 0, 0.12f, 0.70f, 0.055f, 0.05f);
        drawLimb(0, 0.12f, 0.70f, 0, 0.19f, 0.86f, 0.05f, 0.045f);
        blob(0, 0.20f, 0.90f, 0.06f, 0.06f, 0.10f);
        colk(1.0f, 0.78f, 0.12f, k); drawLimb(0, 0.19f, 0.96f, 0, 0.17f, 1.34f, 0.032f, 0.008f);
        colk(0.10f, 0.10f, 0.10f, k);
        drawLimb(-0.05f, -0.10f, -0.30f, -0.05f, -0.16f, -1.15f, 0.020f, 0.012f);
        drawLimb( 0.05f, -0.10f, -0.30f,  0.05f, -0.16f, -1.15f, 0.020f, 0.012f);
        birdWing(-1, 0.90f, 1.10f, 0.55f, 0.42f, th1, th2, wi, wo, wt, k);
        birdWing( 1, 0.90f, 1.10f, 0.55f, 0.42f, th1, th2, wi, wo, wt, k);
        glBegin(GL_TRIANGLES);
        colk(0.95f, 0.95f, 0.93f, k); glVertex3f(-0.07f, 0, -0.45f); glVertex3f(0.07f, 0, -0.45f); glVertex3f(0, -0.02f, -0.75f);
        glEnd();
    } else {                                         // kak (crow): dark body, grey neck and belly, thick beak
        static const float wi[3] = {0.16f, 0.16f, 0.20f}, wo[3] = {0.08f, 0.08f, 0.11f}, wt[3] = {0.05f, 0.05f, 0.07f};
        colk(0.10f, 0.10f, 0.12f, k); blob(0, 0, 0, 0.21f, 0.20f, 0.43f);
        colk(0.30f, 0.30f, 0.32f, k); blob(0, -0.07f, 0.05f, 0.17f, 0.11f, 0.32f);
        colk(0.42f, 0.42f, 0.44f, k); blob(0, 0.10f, 0.34f, 0.17f, 0.16f, 0.14f);
        colk(0.11f, 0.11f, 0.13f, k); blob(0, 0.12f, 0.48f, 0.14f, 0.14f, 0.16f);
        colk(0.05f, 0.05f, 0.06f, k); drawLimb(0, 0.09f, 0.60f, 0, 0.06f, 0.84f, 0.065f, 0.015f);
        glBegin(GL_TRIANGLES);
        colk(0.08f, 0.08f, 0.10f, k); glVertex3f(-0.14f, 0, -0.35f); glVertex3f(0.14f, 0, -0.35f);
        colk(0.04f, 0.04f, 0.06f, k); glVertex3f(0, -0.02f, -0.95f);
        glEnd();
        colk(0.08f, 0.08f, 0.08f, k);
        drawLimb(-0.07f, -0.17f, 0.0f, -0.08f, -0.25f, -0.22f, 0.02f, 0.012f);
        drawLimb( 0.07f, -0.17f, 0.0f,  0.08f, -0.25f, -0.22f, 0.02f, 0.012f);
        birdWing(-1, 0.65f, 0.80f, 0.46f, 0.36f, th1, th2, wi, wo, wt, k);
        birdWing( 1, 0.65f, 0.80f, 0.46f, 0.36f, th1, th2, wi, wo, wt, k);
    }
    glPopMatrix();
}

static void birdPos(int i, float tv, float &x, float &y, float &z) {
    int sp = i % 3;
    if (sp == 1) {                                   // egrets glide along the river
        float dir = (i % 2 == 0) ? 1.0f : -1.0f;
        float s = fmodf(tv * 3.2f + i * 41.0f, 240.0f);
        z = dir * (-120.0f + s);
        x = 46.0f + 7.0f * sinf(s * 0.045f + i) + (i % 4) * 4.0f;
        y = 9.0f + 2.5f * sinf(s * 0.07f + i * 2.0f);
    } else {                                         // myna and crows circle over the village
        float spd = (sp == 0) ? 0.50f : 0.38f;
        float t = tv * spd + i * 1.9f;
        float cx = -18.0f + 28.0f * sinf(i * 1.7f), cz = -10.0f + 40.0f * cosf(i * 2.3f);
        float rx = (sp == 0) ? 16.0f : 28.0f, rz = (sp == 0) ? 14.0f : 22.0f;
        x = cx + rx * cosf(t) + 4.0f * sinf(t * 2.7f);
        z = cz + rz * sinf(t);
        y = ((sp == 0) ? 10.0f : 17.0f) + 1.5f * sinf(t * 1.9f + i);
    }
}

void drawBirdsNew() {
    if (isNight()) return;
    glDisable(GL_LIGHTING);
    for (int i = 0; i < 12; i++) {
        int sp = i % 3;
        float x, y, z, x2, y2, z2, x3, y3, z3;
        birdPos(i, timeVal, x, y, z);
        birdPos(i, timeVal + 0.04f, x2, y2, z2);
        birdPos(i, timeVal + 0.12f, x3, y3, z3);
        float h1 = atan2f(x2 - x, z2 - z) / DEG;
        float h2 = atan2f(x3 - x2, z3 - z2) / DEG;
        float dh = fmodf(h2 - h1 + 540.0f, 360.0f) - 180.0f;
        float roll = fmaxf(-28.0f, fminf(28.0f, -dh * 6.0f));
        float hz = (sp == 0) ? 5.0f : ((sp == 1) ? 2.0f : 3.5f);
        float ph = timeVal * 4.0f * BUSH_PI * hz + i * 1.3f;
        float amp = (sp == 0) ? 0.75f : 0.62f;
        if (sp == 1) {                               // egrets glide with wings held out
            float g = sinf(timeVal * 0.8f + i);
            float gl = fmaxf(0.0f, fminf(1.0f, (g - 0.3f) / 0.3f));
            amp = 0.62f * (1.0f - gl) + 0.06f;
        }
        float scale = (sp == 0) ? 0.9f : 1.1f;
        drawBirdNew(sp, x, y, z, h1, roll, ph, amp, scale);
    }
    glEnable(GL_LIGHTING);
}

// ---- Bangla sign letters (generated) ----
#define SIGN_VEG_W 139
#define SIGN_VEG_H 28
#define SIGN_VEG_N 268
static const short SIGN_VEG_RUNS[268][3] = {{34,2,6},{33,3,9},{32,4,3},{39,4,4},{31,5,2},{42,5,3},{31,6,1},{43,6,3},{31,7,1},{45,7,1},{31,8,2},{96,8,2},{119,8,2},{3,9,63},{79,9,16},{96,9,22},{119,9,18},{3,10,63},{78,10,59},{4,11,4},{15,11,2},{26,11,2},{32,11,2},{42,11,3},{62,11,2},{77,11,2},{84,11,1},{95,11,3},{109,11,2},{118,11,3},{133,11,2},{7,12,2},{15,12,2},{23,12,5},{32,12,2},{41,12,2},{44,12,3},{59,12,5},{76,12,2},{84,12,1},{96,12,2},{108,12,5},{119,12,2},{133,12,2},{8,13,2},{11,13,3},{15,13,2},{22,13,4},{27,13,1},{32,13,2},{37,13,2},{40,13,2},{45,13,7},{58,13,4},{63,13,1},{75,13,2},{84,13,1},{96,13,2},{105,13,10},{119,13,2},{127,13,4},{133,13,2},{9,14,5},{15,14,2},{20,14,4},{27,14,1},{32,14,2},{37,14,2},{40,14,2},{46,14,7},{56,14,4},{63,14,1},{75,14,2},{84,14,1},{89,14,5},{96,14,2},{103,14,5},{109,14,2},{113,14,3},{119,14,2},{126,14,6},{133,14,2},{9,15,3},{13,15,4},{19,15,3},{27,15,1},{32,15,2},{37,15,2},{40,15,2},{51,15,1},{55,15,3},{63,15,1},{75,15,1},{84,15,1},{88,15,3},{92,15,2},{96,15,2},{102,15,3},{109,15,2},{114,15,2},{119,15,2},{125,15,3},{130,15,5},{9,16,2},{14,16,3},{19,16,3},{27,16,1},{32,16,2},{37,16,2},{40,16,2},{45,16,2},{50,16,2},{55,16,3},{63,16,1},{74,16,2},{84,16,1},{86,16,3},{92,16,1},{96,16,2},{101,16,3},{109,16,2},{115,16,1},{119,16,2},{125,16,2},{131,16,4},{4,17,2},{9,17,1},{15,17,2},{20,17,4},{27,17,1},{32,17,2},{37,17,2},{41,17,7},{50,17,2},{56,17,4},{63,17,1},{74,17,2},{84,17,4},{91,17,2},{96,17,2},{101,17,4},{109,17,2},{115,17,2},{119,17,2},{124,17,2},{132,17,3},{5,18,2},{8,18,2},{15,18,2},{23,18,2},{27,18,1},{32,18,2},{38,18,2},{42,18,3},{46,18,2},{50,18,2},{59,18,2},{63,18,1},{74,18,2},{84,18,3},{91,18,2},{96,18,2},{104,18,3},{109,18,2},{115,18,1},{119,18,2},{124,18,2},{133,18,2},{5,19,4},{15,19,2},{24,19,2},{27,19,1},{32,19,2},{38,19,2},{47,19,1},{50,19,1},{60,19,2},{63,19,1},{74,19,2},{84,19,2},{91,19,2},{96,19,2},{106,19,2},{109,19,2},{112,19,4},{119,19,2},{124,19,2},{133,19,2},{6,20,3},{15,20,2},{25,20,3},{32,20,2},{39,20,2},{46,20,2},{50,20,1},{61,20,3},{74,20,2},{85,20,1},{91,20,2},{96,20,2},{107,20,4},{113,20,2},{119,20,2},{125,20,2},{133,20,2},{15,21,2},{26,21,2},{32,21,2},{39,21,3},{45,21,3},{50,21,1},{62,21,2},{74,21,2},{91,21,2},{96,21,2},{108,21,3},{119,21,2},{133,21,2},{15,22,2},{27,22,1},{32,22,2},{40,22,7},{50,22,1},{56,22,2},{63,22,1},{75,22,2},{91,22,2},{96,22,2},{108,22,3},{119,22,2},{133,22,2},{15,23,2},{27,23,1},{32,23,2},{42,23,4},{50,23,2},{55,23,4},{63,23,1},{75,23,2},{80,23,1},{91,23,2},{96,23,2},{109,23,2},{119,23,2},{133,23,2},{15,24,2},{27,24,1},{32,24,2},{50,24,2},{56,24,2},{63,24,1},{76,24,5},{92,24,1},{96,24,2},{109,24,2},{119,24,2},{133,24,2},{15,25,2},{27,25,1},{32,25,2},{51,25,1},{63,25,1},{77,25,3},{92,25,1},{96,25,2},{109,25,2},{119,25,2},{133,25,2}};
#define SIGN_FISH_W 132
#define SIGN_FISH_H 25
#define SIGN_FISH_N 242
static const short SIGN_FISH_RUNS[242][3] = {{19,2,2},{90,2,2},{112,2,2},{3,3,15},{19,3,40},{72,3,17},{90,3,21},{112,3,18},{3,4,56},{71,4,59},{4,5,4},{14,5,1},{18,5,3},{28,5,3},{33,5,2},{55,5,2},{70,5,2},{77,5,1},{89,5,3},{102,5,2},{111,5,3},{126,5,2},{6,6,3},{14,6,1},{19,6,2},{27,6,2},{33,6,4},{52,6,5},{69,6,2},{77,6,1},{90,6,2},{101,6,5},{112,6,2},{126,6,2},{8,7,2},{14,7,1},{19,7,2},{26,7,2},{33,7,2},{36,7,6},{51,7,4},{56,7,1},{68,7,2},{77,7,1},{90,7,2},{98,7,10},{112,7,2},{120,7,4},{126,7,2},{9,8,2},{14,8,1},{19,8,2},{25,8,2},{33,8,2},{39,8,5},{49,8,4},{56,8,1},{68,8,2},{77,8,1},{82,8,5},{90,8,2},{96,8,5},{102,8,2},{106,8,3},{112,8,2},{119,8,6},{126,8,2},{7,9,5},{14,9,1},{19,9,2},{25,9,2},{33,9,2},{38,9,2},{42,9,2},{48,9,3},{56,9,1},{68,9,1},{77,9,1},{81,9,3},{85,9,2},{90,9,2},{95,9,3},{102,9,2},{107,9,2},{112,9,2},{118,9,3},{123,9,5},{6,10,2},{11,10,2},{14,10,1},{19,10,2},{24,10,2},{33,10,2},{38,10,2},{43,10,1},{48,10,3},{56,10,1},{67,10,2},{77,10,1},{79,10,3},{85,10,1},{90,10,2},{94,10,3},{102,10,2},{108,10,1},{112,10,2},{118,10,2},{124,10,4},{5,11,2},{12,11,3},{19,11,2},{24,11,2},{33,11,2},{37,11,2},{43,11,1},{49,11,4},{56,11,1},{67,11,2},{77,11,4},{84,11,2},{90,11,2},{94,11,4},{102,11,2},{108,11,2},{112,11,2},{117,11,2},{125,11,3},{5,12,1},{12,12,3},{19,12,2},{24,12,2},{34,12,5},{42,12,2},{52,12,2},{56,12,1},{67,12,2},{77,12,3},{84,12,2},{90,12,2},{97,12,3},{102,12,2},{108,12,1},{112,12,2},{117,12,2},{126,12,2},{5,13,1},{13,13,2},{19,13,2},{24,13,2},{34,13,3},{41,13,2},{53,13,2},{56,13,1},{67,13,2},{77,13,2},{84,13,2},{90,13,2},{99,13,2},{102,13,2},{105,13,4},{112,13,2},{117,13,2},{126,13,2},{5,14,2},{14,14,1},{19,14,2},{24,14,2},{39,14,4},{54,14,3},{67,14,2},{78,14,1},{84,14,2},{90,14,2},{100,14,4},{106,14,2},{112,14,2},{118,14,2},{126,14,2},{5,15,2},{14,15,1},{19,15,2},{24,15,2},{34,15,7},{55,15,2},{67,15,2},{84,15,2},{90,15,2},{101,15,3},{112,15,2},{126,15,2},{6,16,3},{14,16,1},{19,16,2},{25,16,2},{34,16,6},{49,16,2},{56,16,1},{68,16,2},{84,16,2},{90,16,2},{101,16,3},{112,16,2},{126,16,2},{14,17,1},{19,17,2},{25,17,3},{30,17,1},{38,17,4},{48,17,4},{56,17,1},{68,17,2},{73,17,1},{84,17,2},{90,17,2},{102,17,2},{112,17,2},{126,17,2},{14,18,1},{19,18,2},{26,18,5},{40,18,4},{49,18,2},{56,18,1},{69,18,5},{85,18,1},{90,18,2},{102,18,2},{112,18,2},{126,18,2},{14,19,1},{19,19,2},{27,19,3},{42,19,3},{56,19,1},{70,19,3},{85,19,1},{90,19,2},{102,19,2},{112,19,2},{126,19,2},{43,20,3},{45,21,1}};
#define SIGN_FRUIT_W 130
#define SIGN_FRUIT_H 22
#define SIGN_FRUIT_N 228
static const short SIGN_FRUIT_RUNS[228][3] = {{87,2,2},{110,2,2},{3,3,54},{70,3,16},{87,3,22},{110,3,18},{3,4,54},{69,4,59},{5,5,3},{13,5,3},{26,5,3},{42,5,2},{53,5,2},{68,5,2},{75,5,1},{86,5,3},{100,5,2},{109,5,3},{124,5,2},{7,6,2},{13,6,5},{25,6,2},{33,6,3},{39,6,2},{42,6,2},{50,6,5},{67,6,2},{75,6,1},{87,6,2},{99,6,5},{110,6,2},{124,6,2},{8,7,2},{13,7,1},{16,7,3},{24,7,2},{32,7,12},{49,7,4},{54,7,1},{66,7,2},{75,7,1},{87,7,2},{96,7,10},{110,7,2},{118,7,4},{124,7,2},{8,8,2},{13,8,1},{17,8,2},{23,8,2},{31,8,3},{36,8,3},{41,8,3},{47,8,4},{54,8,1},{66,8,2},{75,8,1},{80,8,5},{87,8,2},{94,8,5},{100,8,2},{104,8,3},{110,8,2},{117,8,6},{124,8,2},{7,9,2},{13,9,1},{18,9,2},{23,9,2},{31,9,2},{37,9,2},{41,9,3},{46,9,3},{54,9,1},{66,9,1},{75,9,1},{79,9,3},{83,9,2},{87,9,2},{93,9,3},{100,9,2},{105,9,2},{110,9,2},{116,9,3},{121,9,5},{6,10,2},{13,10,1},{18,10,2},{22,10,2},{31,10,2},{42,10,2},{46,10,3},{54,10,1},{65,10,2},{75,10,1},{77,10,3},{83,10,1},{87,10,2},{92,10,3},{100,10,2},{106,10,1},{110,10,2},{116,10,2},{122,10,4},{5,11,2},{13,11,1},{18,11,2},{22,11,2},{31,11,2},{42,11,2},{47,11,4},{54,11,1},{65,11,2},{75,11,4},{82,11,2},{87,11,2},{92,11,4},{100,11,2},{106,11,2},{110,11,2},{115,11,2},{123,11,3},{5,12,3},{13,12,1},{16,12,3},{22,12,2},{31,12,2},{42,12,2},{50,12,2},{54,12,1},{65,12,2},{75,12,3},{82,12,2},{87,12,2},{95,12,3},{100,12,2},{106,12,1},{110,12,2},{115,12,2},{124,12,2},{6,13,4},{13,13,1},{16,13,3},{22,13,2},{32,13,2},{42,13,2},{51,13,2},{54,13,1},{65,13,2},{75,13,2},{82,13,2},{87,13,2},{97,13,2},{100,13,2},{103,13,4},{110,13,2},{115,13,2},{124,13,2},{8,14,3},{13,14,1},{22,14,2},{33,14,2},{42,14,2},{52,14,3},{65,14,2},{76,14,1},{82,14,2},{87,14,2},{98,14,4},{104,14,2},{110,14,2},{116,14,2},{124,14,2},{10,15,4},{22,15,2},{42,15,2},{53,15,2},{65,15,2},{82,15,2},{87,15,2},{99,15,3},{110,15,2},{124,15,2},{11,16,3},{23,16,2},{42,16,2},{47,16,2},{54,16,1},{66,16,2},{82,16,2},{87,16,2},{99,16,3},{110,16,2},{124,16,2},{12,17,2},{23,17,3},{28,17,1},{42,17,2},{46,17,4},{54,17,1},{66,17,2},{71,17,1},{82,17,2},{87,17,2},{100,17,2},{110,17,2},{124,17,2},{13,18,1},{24,18,5},{42,18,2},{47,18,2},{54,18,1},{67,18,5},{83,18,1},{87,18,2},{100,18,2},{110,18,2},{124,18,2},{13,19,1},{25,19,3},{42,19,2},{54,19,1},{68,19,3},{83,19,1},{87,19,2},{100,19,2},{110,19,2},{124,19,2}};
#define SIGN_RICE_W 99
#define SIGN_RICE_H 23
#define SIGN_RICE_N 174
static const short SIGN_RICE_RUNS[174][3] = {{72,2,2},{17,3,2},{72,3,2},{92,3,2},{3,4,13},{17,4,20},{46,4,18},{68,4,2},{72,4,19},{92,4,4},{3,5,34},{46,5,19},{67,5,4},{72,5,24},{5,6,2},{16,6,3},{33,6,2},{47,6,4},{57,6,1},{63,6,2},{66,6,2},{70,6,4},{87,6,2},{91,6,3},{5,7,2},{17,7,2},{24,7,3},{30,7,2},{33,7,2},{49,7,3},{57,7,1},{64,7,3},{71,7,3},{78,7,3},{84,7,2},{87,7,2},{92,7,2},{5,8,3},{17,8,2},{23,8,12},{51,8,2},{57,8,1},{65,8,2},{71,8,3},{77,8,12},{92,8,2},{5,9,4},{17,9,2},{22,9,3},{27,9,3},{32,9,3},{52,9,2},{57,9,1},{65,9,2},{72,9,2},{76,9,3},{81,9,3},{86,9,3},{92,9,2},{5,10,2},{8,10,5},{17,10,2},{22,10,2},{28,10,2},{32,10,3},{50,10,5},{57,10,1},{64,10,4},{72,10,2},{76,10,2},{82,10,2},{86,10,3},{92,10,2},{5,11,2},{10,11,4},{17,11,2},{22,11,2},{33,11,2},{49,11,2},{54,11,2},{57,11,1},{62,11,8},{72,11,2},{76,11,2},{87,11,2},{92,11,2},{5,12,2},{13,12,1},{17,12,2},{22,12,2},{33,12,2},{37,12,8},{48,12,2},{55,12,3},{62,12,3},{67,12,3},{72,12,2},{76,12,2},{87,12,2},{92,12,2},{5,13,2},{13,13,1},{17,13,2},{22,13,2},{33,13,2},{37,13,8},{48,13,1},{55,13,3},{72,13,2},{76,13,2},{87,13,2},{92,13,2},{5,14,2},{12,14,2},{17,14,2},{23,14,2},{33,14,2},{48,14,1},{56,14,2},{72,14,2},{77,14,2},{87,14,2},{92,14,2},{5,15,2},{11,15,3},{17,15,2},{24,15,2},{33,15,2},{48,15,2},{57,15,1},{72,15,2},{78,15,2},{87,15,2},{92,15,2},{5,16,2},{11,16,2},{17,16,2},{33,16,2},{48,16,2},{57,16,1},{72,16,2},{87,16,2},{92,16,2},{5,17,2},{10,17,2},{17,17,2},{33,17,2},{49,17,3},{57,17,1},{72,17,2},{87,17,2},{92,17,2},{5,18,2},{8,18,3},{17,18,2},{33,18,2},{57,18,1},{72,18,2},{87,18,2},{92,18,2},{5,19,5},{17,19,2},{33,19,2},{57,19,1},{72,19,2},{87,19,2},{92,19,2},{6,20,3},{17,20,2},{33,20,2},{57,20,1},{72,20,2},{87,20,2},{92,20,2}};
#define SIGN_POT_W 115
#define SIGN_POT_H 30
#define SIGN_POT_N 233
static const short SIGN_POT_RUNS[233][3] = {{26,2,6},{79,2,6},{13,3,1},{16,3,2},{19,3,2},{25,3,9},{78,3,9},{13,4,8},{24,4,3},{31,4,4},{77,4,3},{84,4,4},{14,5,6},{23,5,2},{34,5,3},{76,5,2},{87,5,3},{15,6,4},{23,6,1},{35,6,3},{76,6,1},{88,6,3},{23,7,1},{37,7,1},{66,7,1},{76,7,1},{90,7,1},{19,8,2},{23,8,2},{66,8,1},{71,8,2},{76,8,2},{3,9,15},{19,9,26},{58,9,4},{66,9,4},{71,9,42},{3,10,42},{56,10,8},{66,10,47},{8,11,4},{18,11,3},{24,11,2},{35,11,1},{55,11,4},{62,11,3},{66,11,1},{70,11,3},{77,11,2},{89,11,4},{109,11,2},{6,12,7},{19,12,2},{24,12,2},{29,12,2},{35,12,1},{55,12,2},{63,12,4},{71,12,2},{77,12,2},{88,12,6},{100,12,3},{106,12,2},{109,12,2},{6,13,2},{11,13,3},{19,13,2},{24,13,2},{29,13,2},{35,13,1},{55,13,4},{62,13,5},{71,13,2},{77,13,2},{83,13,1},{87,13,2},{92,13,3},{99,13,12},{5,14,2},{12,14,2},{19,14,2},{24,14,2},{30,14,1},{35,14,1},{40,14,1},{58,14,2},{61,14,2},{65,14,2},{71,14,2},{77,14,2},{83,14,1},{87,14,2},{93,14,2},{98,14,3},{103,14,3},{108,14,3},{5,15,2},{13,15,1},{19,15,2},{24,15,2},{30,15,2},{35,15,1},{39,15,3},{58,15,4},{65,15,2},{71,15,2},{77,15,2},{83,15,2},{87,15,2},{94,15,2},{98,15,2},{104,15,2},{108,15,3},{6,16,1},{13,16,1},{19,16,2},{24,16,2},{30,16,2},{35,16,1},{38,16,2},{41,16,2},{58,16,3},{66,16,1},{71,16,2},{77,16,2},{83,16,2},{94,16,2},{98,16,2},{109,16,2},{12,17,2},{19,17,2},{24,17,2},{30,17,2},{35,17,4},{41,17,2},{45,17,8},{58,17,2},{66,17,1},{71,17,2},{77,17,2},{83,17,2},{95,17,1},{98,17,2},{109,17,2},{11,18,3},{19,18,2},{24,18,2},{31,18,2},{35,18,3},{41,18,2},{45,18,8},{58,18,1},{66,18,1},{71,18,2},{77,18,2},{84,18,1},{95,18,1},{98,18,2},{109,18,2},{5,19,7},{19,19,2},{24,19,2},{31,19,2},{41,19,2},{66,19,1},{71,19,2},{77,19,2},{84,19,2},{94,19,2},{99,19,2},{109,19,2},{6,20,5},{19,20,2},{24,20,2},{32,20,2},{40,20,3},{66,20,1},{71,20,2},{77,20,2},{84,20,2},{94,20,2},{100,20,2},{109,20,2},{8,21,3},{19,21,2},{24,21,2},{32,21,3},{39,21,3},{66,21,1},{71,21,2},{77,21,2},{85,21,2},{93,21,2},{109,21,2},{10,22,3},{19,22,2},{24,22,2},{33,22,8},{66,22,1},{71,22,2},{77,22,2},{85,22,3},{92,22,3},{109,22,2},{12,23,2},{19,23,2},{24,23,2},{35,23,5},{66,23,1},{71,23,2},{77,23,2},{86,23,8},{109,23,2},{13,24,2},{19,24,2},{24,24,2},{66,24,1},{71,24,2},{77,24,2},{88,24,5},{109,24,2},{14,25,2},{19,25,2},{24,25,2},{31,25,3},{66,25,1},{71,25,2},{77,25,2},{109,25,2},{15,26,2},{31,26,3},{16,27,1},{31,27,3}};
#define SIGN_TEA_W 128
#define SIGN_TEA_H 22
#define SIGN_TEA_N 239
static const short SIGN_TEA_RUNS[239][3] = {{17,2,2},{85,2,2},{108,2,2},{3,3,13},{17,3,38},{68,3,16},{85,3,22},{108,3,18},{3,4,52},{67,4,59},{5,5,2},{16,5,3},{26,5,3},{33,5,2},{40,5,1},{51,5,2},{66,5,2},{73,5,1},{84,5,3},{98,5,2},{107,5,3},{122,5,2},{5,6,2},{17,6,2},{25,6,2},{34,6,3},{40,6,1},{48,6,5},{65,6,2},{73,6,1},{85,6,2},{97,6,5},{108,6,2},{122,6,2},{5,7,3},{17,7,2},{24,7,2},{35,7,2},{40,7,1},{47,7,4},{52,7,1},{64,7,2},{73,7,1},{85,7,2},{94,7,10},{108,7,2},{116,7,4},{122,7,2},{5,8,4},{17,8,2},{23,8,2},{35,8,2},{40,8,1},{45,8,4},{52,8,1},{64,8,2},{73,8,1},{78,8,5},{85,8,2},{92,8,5},{98,8,2},{102,8,3},{108,8,2},{115,8,6},{122,8,2},{5,9,2},{8,9,5},{17,9,2},{23,9,2},{33,9,3},{40,9,1},{44,9,3},{52,9,1},{64,9,1},{73,9,1},{77,9,3},{81,9,2},{85,9,2},{91,9,3},{98,9,2},{103,9,2},{108,9,2},{114,9,3},{119,9,5},{5,10,2},{10,10,4},{17,10,2},{22,10,2},{32,10,3},{40,10,1},{44,10,3},{52,10,1},{63,10,2},{73,10,1},{75,10,3},{81,10,1},{85,10,2},{90,10,3},{98,10,2},{104,10,1},{108,10,2},{114,10,2},{120,10,4},{5,11,2},{13,11,1},{17,11,2},{22,11,2},{31,11,3},{40,11,1},{45,11,4},{52,11,1},{63,11,2},{73,11,4},{80,11,2},{85,11,2},{90,11,4},{98,11,2},{104,11,2},{108,11,2},{113,11,2},{121,11,3},{5,12,2},{13,12,1},{17,12,2},{22,12,2},{32,12,4},{40,12,1},{48,12,2},{52,12,1},{63,12,2},{73,12,3},{80,12,2},{85,12,2},{93,12,3},{98,12,2},{104,12,1},{108,12,2},{113,12,2},{122,12,2},{5,13,2},{12,13,2},{17,13,2},{22,13,2},{34,13,4},{40,13,1},{49,13,2},{52,13,1},{63,13,2},{73,13,2},{80,13,2},{85,13,2},{95,13,2},{98,13,2},{101,13,4},{108,13,2},{113,13,2},{122,13,2},{5,14,2},{11,14,3},{17,14,2},{22,14,2},{36,14,3},{40,14,1},{50,14,3},{63,14,2},{74,14,1},{80,14,2},{85,14,2},{96,14,4},{102,14,2},{108,14,2},{114,14,2},{122,14,2},{5,15,2},{11,15,2},{17,15,2},{22,15,2},{38,15,3},{51,15,2},{63,15,2},{80,15,2},{85,15,2},{97,15,3},{108,15,2},{122,15,2},{5,16,2},{10,16,2},{17,16,2},{23,16,2},{33,16,3},{39,16,2},{45,16,2},{52,16,1},{64,16,2},{80,16,2},{85,16,2},{97,16,3},{108,16,2},{122,16,2},{5,17,2},{8,17,3},{17,17,2},{23,17,3},{28,17,1},{33,17,3},{40,17,1},{44,17,4},{52,17,1},{64,17,2},{69,17,1},{80,17,2},{85,17,2},{98,17,2},{108,17,2},{122,17,2},{5,18,5},{17,18,2},{24,18,5},{33,18,3},{40,18,1},{45,18,2},{52,18,1},{65,18,5},{81,18,1},{85,18,2},{98,18,2},{108,18,2},{122,18,2},{6,19,3},{17,19,2},{25,19,3},{40,19,1},{52,19,1},{66,19,3},{81,19,1},{85,19,2},{98,19,2},{108,19,2},{122,19,2}};

// ============================================================================
//  7. FIREFLIES (jonaki pooka): only at night, blinking and drifting
// ============================================================================
void drawFireflies() {
    if (!isNight() || isRaining || topView) return;
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glEnable(GL_POINT_SMOOTH);
    glDepthMask(GL_FALSE);
    const int N = 170;
    // zones: {xmin, xmax, zmin, zmax}
    static const float zone[5][4] = {{-14, -8, -90, 90}, {8, 14, -90, 90}, {-48, -26, -40, 60}, {14, 34, 60, 92}, {10, 31, -10, 13}};
    for (int pass = 0; pass < 2; pass++) {
        glPointSize(pass == 0 ? 11.0f : 4.0f);
        glBegin(GL_POINTS);
        for (int i = 0; i < N; i++) {
            const float *zn = zone[i % 5];
            float bx = zn[0] + (zn[1] - zn[0]) * hrand(i, 1);
            float bz = zn[2] + (zn[3] - zn[2]) * hrand(i, 2);
            float ph = hrand(i, 3) * 6.28f;
            float x = bx + 1.2f * sinf(timeVal * 1.3f + ph) + 0.6f * sinf(timeVal * 3.1f + ph * 2.0f);
            float z = bz + 1.2f * cosf(timeVal * 1.1f + ph);
            float y = 0.7f + 0.9f * hrand(i, 4) + 0.5f * sinf(timeVal * 1.7f + ph);
            float dx = x - cameraX, dz = z - cameraZ;
            if (dx * dx + dz * dz > 5500.0f) continue;              // too far away
            float b = sinf(timeVal * (7.0f + 4.0f * hrand(i, 5)) + ph);
            b = (b > 0.0f) ? b * b * b : 0.0f;
            if (b < 0.02f) continue;
            if (pass == 0) glColor4f(0.60f, 1.00f, 0.20f, 0.18f * b);
            else           glColor4f(0.92f, 1.00f, 0.45f, b);
            glVertex3f(x, y, z);
        }
        glEnd();
    }
    glPointSize(1.0f);
    glDisable(GL_POINT_SMOOTH);
    glDepthMask(GL_TRUE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LIGHTING);
}

// ============================================================================
//  8. VILLAGE KIDS PLAYING (football, chasing game) on a dusty field,
//     on the LEFT side - opposite the paddy field where the farmers work
// ============================================================================
static void kidBall(float x, float y, float z) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(timeVal * 400.0f, 0.3f, 0.1f, 1.0f);
    glColor3f(0.94f, 0.94f, 0.90f);
    glutSolidSphere(0.2f, 12, 10);
    glColor3f(0.08f, 0.08f, 0.08f);
    static const float pp[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (int i = 0; i < 6; i++) {
        glPushMatrix(); glTranslatef(pp[i][0] * 0.185f, pp[i][1] * 0.185f, pp[i][2] * 0.185f);
        glutSolidSphere(0.075f, 6, 5); glPopMatrix();
    }
    glPopMatrix();
}

static void ballPos(float T, float &bx, float &bz) {
    bx = -17.0f + 4.8f * sinf(T * 0.9f + 0.4f * sinf(T * 0.37f));
    bz = -3.2f + 1.5f * sinf(T * 1.3f + 1.0f);
}

static void chasePos(int i, float T, float &x, float &z) {
    if (i < 2) {                                      // figure-eight: kid 1 chases kid 0
        float a = T * 0.8f - i * 0.55f;
        x = -15.5f + 3.2f * sinf(a);
        z = 1.9f + 1.8f * sinf(2.0f * a);
    } else if (i < 4) {                               // two kids running round in a circle
        float a = T * 1.2f + (i - 2) * BUSH_PI;
        x = -23.0f + 1.8f * cosf(a);
        z = 1.9f + 1.8f * sinf(a);
    } else {                                          // two girls running round another circle
        float a = -T * 1.0f + (i - 4) * BUSH_PI;
        x = -11.5f + 1.5f * cosf(a);
        z = 2.8f + 1.5f * sinf(a);
    }
}

static void goalPost(float x, float z1, float z2) {
    glColor3f(0.60f, 0.50f, 0.25f);
    drawLimb(x, 0.07f, z1, x, 1.5f, z1, 0.06f, 0.05f);
    drawLimb(x, 0.07f, z2, x, 1.5f, z2, 0.06f, 0.05f);
    drawLimb(x, 1.5f, z1, x, 1.5f, z2, 0.05f, 0.05f);
}

void drawKidsPlay() {
    float k = nightDim();
    // dusty playing ground with an uneven edge
    glDisable(GL_LIGHTING);
    glBegin(GL_TRIANGLE_FAN);
    glColor3f(0.64f * k, 0.52f * k, 0.32f * k);
    glVertex3f(-17.5f, 0.075f, -1.2f);
    glColor3f(0.50f * k, 0.43f * k, 0.25f * k);
    for (int i = 0; i <= 48; i++) {
        float a = i * 2.0f * BUSH_PI / 48.0f;
        float e = 1.0f + 0.07f * sinf(3.0f * a) + 0.05f * sinf(7.0f * a + 1.0f);
        glVertex3f(-17.5f + cosf(a) * 9.8f * e, 0.075f, -1.2f + sinf(a) * 6.2f * e);
    }
    glEnd();
    glEnable(GL_LIGHTING);

    goalPost(-24.6f, -4.4f, -2.0f);                  // bamboo goals
    goalPost(-9.8f, -4.4f, -2.0f);

    if (timeOfDay != 1) return;                      // Children play in the daytime

    // football: the boys keep running after the ball
    float T = timeVal * 1.6f;
    float bx, bz;
    ballPos(T, bx, bz);
    kidBall(bx, 0.22f + 0.30f * fabsf(sinf(T * 5.0f)), bz);
    static const float lag[6] = {0.40f, 0.90f, 1.40f, 1.90f, 2.50f, 3.10f};
    static const float off[6][2] = {{1.0f, 0.6f}, {-1.2f, -0.6f}, {1.8f, -1.1f}, {-1.9f, 1.0f}, {0.4f, 1.7f}, {-0.5f, -1.8f}};
    static const int col[6] = {1, 3, 0, 5, 2, 4};
    for (int j = 0; j < 6; j++) {
        float x1, z1, x2, z2;
        ballPos(T - lag[j], x1, z1);
        ballPos(T - lag[j] + 0.05f, x2, z2);
        float head = atan2f(x2 - x1, z2 - z1) / DEG;
        drawPersonAt(x1 + off[j][0], z1 + off[j][1], head, 3, col[j], POSE_RUN, timeVal * 34.0f + j * 1.9f);
    }

    // dhoura-dhouri (chasing game): boys in half pants and girls in frocks
    static const int ctype[6] = {3, 4, 4, 3, 4, 4};
    static const int ccol[6] = {2, 1, 3, 4, 0, 5};
    float C = timeVal * 1.6f;
    for (int i = 0; i < 6; i++) {
        float x1, z1, x2, z2;
        chasePos(i, C, x1, z1);
        chasePos(i, C + 0.05f, x2, z2);
        float head = atan2f(x2 - x1, z2 - z1) / DEG;
        drawPersonAt(x1, z1, head, ctype[i], ccol[i], POSE_RUN, timeVal * 32.0f + i * 1.3f);
    }

    // goalkeepers and children watching from the edge
    noUmbrella = true;                               // The two goalkeepers are playing
    drawPersonAt(-23.7f, -3.2f, 90.0f, 3, 0);
    drawPersonAt(-10.7f, -3.2f, -90.0f, 3, 4);
    noUmbrella = false;
    drawPersonAt(-20.5f, -8.0f, 20.0f, 4, 2);
    drawPersonAt(-26.2f, 3.2f, 114.0f, 4, 3);
    drawPersonAt(-17.5f, 4.6f, 180.0f, 3, 5);
    drawPersonAt(-14.0f, -6.2f, -30.0f, 4, 1);
}

// ============================================================================
//  9. BAZAR SHOP SIGNS written in Bangla (drawn as small rectangles)
// ============================================================================
static void drawRunSign(const short (*runs)[3], int n, int W, int H, float px, float cy, float cz, float u, float dir) {
    float k = nightDim();
    glColor3f(1.0f * k, 0.95f * k, 0.55f * k);
    glBegin(GL_QUADS);
    for (int i = 0; i < n; i++) {
        float z1 = cz + dir * (runs[i][0] * u - W * u * 0.5f);
        float z2 = z1 + dir * runs[i][2] * u;
        float y1 = cy + (H * 0.5f - runs[i][1]) * u;
        glVertex3f(px, y1, z1); glVertex3f(px, y1, z2);
        glVertex3f(px, y1 - u, z2); glVertex3f(px, y1 - u, z1);
    }
    glEnd();
}

static void shopSign(const short (*runs)[3], int n, int W, int H, float x, float z) {
    float k = nightDim();
    float u = fminf(2.9f / W, 0.62f / H);
    block(x - 2.52f, 2.58f, z, 0.10f, 0.86f, 3.5f, 0.09f, 0.32f, 0.16f);
    glDisable(GL_LIGHTING);
    drawRunSign(runs, n, W, H, x - 2.575f, 2.58f, z, u, 1.0f);
    glColor3f(0.85f * k, 0.15f * k, 0.10f * k);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex3f(x - 2.575f, 2.96f, z - 1.70f); glVertex3f(x - 2.575f, 2.96f, z + 1.70f);
    glVertex3f(x - 2.575f, 2.20f, z + 1.70f); glVertex3f(x - 2.575f, 2.20f, z - 1.70f);
    glEnd();
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

void drawShopSigns() {
    shopSign(SIGN_VEG_RUNS,   SIGN_VEG_N,   SIGN_VEG_W,   SIGN_VEG_H,   17.0f, -64.5f);   // vegetables
    shopSign(SIGN_FRUIT_RUNS, SIGN_FRUIT_N, SIGN_FRUIT_W, SIGN_FRUIT_H, 17.0f, -45.5f);   // fruit
    shopSign(SIGN_FISH_RUNS,  SIGN_FISH_N,  SIGN_FISH_W,  SIGN_FISH_H,  28.0f, -63.0f);   // fish
    shopSign(SIGN_RICE_RUNS,  SIGN_RICE_N,  SIGN_RICE_W,  SIGN_RICE_H,  28.0f, -55.0f);   // rice and spices
    shopSign(SIGN_POT_RUNS,   SIGN_POT_N,   SIGN_POT_W,   SIGN_POT_H,   28.0f, -47.0f);   // clay pots
    shopSign(SIGN_TEA_RUNS,   SIGN_TEA_N,   SIGN_TEA_W,   SIGN_TEA_H,   17.5f, -55.0f);   // tea stall
}


// Flat area made of small tiles, so that fog and lamp light look correct
void drawFlat(float x1, float x2, float z1, float z2, float y) {
    int nx = (int)ceilf((x2 - x1) / 8.0f), nz = (int)ceilf((z2 - z1) / 8.0f);
    float dx = (x2 - x1) / nx, dz = (z2 - z1) / nz;
    glNormal3f(0, 1, 0);
    GLfloat black[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glLightfv(GL_LIGHT0, GL_DIFFUSE, black);
    glBegin(GL_QUADS);
    for (int i = 0; i < nx; i++)
        for (int j = 0; j < nz; j++) {
            glVertex3f(x1 + i * dx, y, z1 + j * dz);       glVertex3f(x1 + (i + 1) * dx, y, z1 + j * dz);
            glVertex3f(x1 + (i + 1) * dx, y, z1 + (j + 1) * dz); glVertex3f(x1 + i * dx, y, z1 + (j + 1) * dz);
        }
    glEnd();
    setupLighting();        // Put the sun light back
}

// --- Main Display Function ---
void display() {
    float skyR, skyG, skyB;
    getSkyColor(skyR, skyG, skyB);
    glClearColor(skyR, skyG, skyB, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // Far view needs a larger near distance, otherwise flat layers flicker
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(65.0, (double)windowW / windowH, topView ? 8.0 : 0.5, 700.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    float radYaw = yaw * 3.14159265f / 180.0f;
    float radPitch = pitch * 3.14159265f / 180.0f;
    float lookX = cameraX + cos(radYaw) * cos(radPitch);
    float lookY = cameraY + sin(radPitch);
    float lookZ = cameraZ + sin(radYaw) * cos(radPitch);

    if (topView) {
        // Slowly rotating bird's-eye view of the whole village
        float a = orbitAngle * 3.14159265f / 180.0f;
        gluLookAt(sin(a) * orbitDist, orbitDist * 0.62f, cos(a) * orbitDist,
                  0.0f, -6.0f, 0.0f,  0.0f, 1.0f, 0.0f);
    } else {
        gluLookAt(cameraX, cameraY, cameraZ, lookX, lookY, lookZ, 0.0f, 1.0f, 0.0f);
    }

    setupLighting();
    setupFog();

    float gr, gg, gb;
    getGroundColor(gr, gg, gb);   // Grass color depends on the season
    glColor3f(gr, gg, gb);
    glNormal3f(0, 1, 0);   // Upward normal so the street lamps light the ground at night
    drawFlat(-320, 320, -320, 320, 0.0f);
    // Winter special features: mustard field, dry grass and dew (winter only)
    if (season == 5)
    {
        drawWinterGrass();
        drawMustardField();
        drawMorningDew();
    } 
    glColor3f(0.1f * nightDim(), 0.3f * nightDim(), 0.7f * nightDim());
    glNormal3f(0, 1, 0);
    drawFlat(34, 100, -320, 320, 0.05f);
    drawMountainRange();
    drawRiverWaves();

    float rr = 0.40f, rg = 0.30f, rb = 0.20f;                       // Road color
    if (season == 2) { rr = 0.30f; rg = 0.21f; rb = 0.14f; }        // Wet and muddy in the monsoon
    else if (season == 5) { rr = 0.45f; rg = 0.36f; rb = 0.26f; }   // Dry in winter
    glColor3f(rr, rg, rb);
    glNormal3f(0, 1, 0);
    drawFlat(-5, 5, -100, 100, 0.1f);

    drawPond(23.0f, 75.0f, 6.8f, 5.6f);
    drawBazar();
    drawPaddyField();

    // Yards and foot paths
    for (int i = 0; i < HOUSE_PATHS; i++) {
        if (i < HOUSE_PATHS - 1) drawPath(pathPos[i][0], pathPos[i][1]);
        drawYard(pathPos[i][0], pathPos[i][1]);
    }

    // Mud, tin and berar houses (doors face the road)
    drawMudHouse(-22, 10, -90);
    drawTinHouse(-28, -28, -90);
    drawTinHouse(-20, -14, -90);
    drawMudHouse(-20, 64, -90);
    drawTinHouse(-35, 48, -90);
    drawBerarHouse(-20, -60, -90);
    drawBerarHouse(-40, 76, -90);
    drawBerarHouse(-42, -58, -90);
    drawMudHouse(20, -35, 90);
    drawTinHouse(22, -18, 90);
    drawMudHouse(18, 62, 90);
    drawBerarHouse(22, 48, 90);
    drawMudHouse(22, -76, 90);

    // Bamboo fences behind the houses
    for (int i = 0; i < HOUSE_PATHS; i++) {
        float back = pathPos[i][0] + (pathPos[i][0] < 0 ? -5.0f : 5.0f);
        drawBambooFence(back, pathPos[i][1] - 5.0f, back, pathPos[i][1] + 5.0f);
    }

    // Shade trees
    drawTree(-46.0f, -86.0f, 1.35f, 1);
    drawTree(-46.0f, 2.0f, 1.20f, 2);
    drawTree(-46.0f, 86.0f, 1.25f, 1);
    drawTree(27.0f, 88.0f, 1.20f, 3);
    drawTree(-14.0f, -86.0f, 1.20f, 3);
    drawTree(29.0f, 17.0f, 0.90f, 1);
    drawTree(-32.0f, -4.0f, 1.10f, 3);
    drawTree(-45.0f, 32.0f, 1.00f, 2);
    drawTree(-32.0f, 64.0f, 1.05f, 1);
    drawTree(-32.0f, -74.0f, 1.15f, 2);
    drawTree(13.0f, 94.0f, 0.90f, 2);
    // The other bank of the river: thick trees and a few houses
    for (int i = 0; i < 46; i++)
        drawTree(105.0f + ((i * 7) % 5) * 5.0f, -110.0f + i * 4.9f, 0.9f + 0.1f * (i % 5), 1 + i % 3);
    drawTinHouse(112.0f, -50.0f, 90);
    drawMudHouse(115.0f, 5.0f, 90);
    drawTinHouse(111.0f, 62.0f, 90);
    drawBackHills();

    drawFlowers();

    // Mango trees
    drawFruitTree(-47.0f, 62.0f, 1.10f, 1);
    drawFruitTree(-46.0f, -22.0f, 1.05f, 2);
    drawFruitTree(-26.0f, -90.0f, 1.00f, 3);
    drawFruitTree(25.0f, 35.0f, 1.00f, 4);
    drawFruitTree(-18.0f, 86.0f, 0.95f, 5);
    drawFruitTree(-49.0f, -71.0f, 0.90f, 6);

    // Banana plants
    drawBananaTree(-46.0f, -42.0f, 1.00f);
    drawBananaTree(-30.0f, 90.0f, 1.00f);
    drawBananaTree(18.0f, -88.0f, 1.00f);
    drawBananaTree(-14.0f, -71.0f, 0.90f);
    drawBananaTree(12.0f, 88.0f, 0.90f);
    drawBananaTree(-30.0f, 12.0f, 0.85f);
    drawBananaTree(28.0f, -33.0f, 0.85f);
    drawBananaTree(-28.0f, 57.0f, 0.85f);

    drawYardPeople();

    drawFarmAnimals();
    drawKidsPlay();
    drawPalmTrees();

    drawStreetLight(-8, -40);
    drawStreetLight(8, -5);
    drawStreetLight(-8, 35);
    drawStreetLight(8, 75);

    if (!topView) drawSunAndMoon();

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

    if (timeOfDay != 3 && !topView) {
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
    drawBoat(62, boatZ);
    drawFishingBoat(41.0f, 8.0f);
    drawFishingBoat(43.0f, 50.0f);

    drawRoadPeople();   // Everyone walks on the road

    drawBirdsNew();
    drawFireflies();
    drawRain();
    glutSwapBuffers();
}

// --- Update Loop ---
void update(int value) {
    static int last = 0;
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (last == 0) ? 0.016f : (now - last) / 1000.0f;
    last = now;
    if (dt > 0.1f) dt = 0.1f;
    timeVal += dt * 0.5f;                       // Same speed even if the computer draws slowly
    if (topView && !orbitPaused) orbitAngle += dt * 3.0f;   // Slow turn in bird's-eye view
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// --- Keyboard Controls ---
void keyboard(unsigned char key, int x, int y) {
    float speed = 0.4f;
    float radYaw = yaw * 3.14159265f / 180.0f;
    if (topView) {   // In bird's-eye view: A/D rotate, W/S zoom
        if (key == 'a' || key == 'A') orbitAngle -= 4.0f;
        if (key == 'd' || key == 'D') orbitAngle += 4.0f;
        if ((key == 'w' || key == 'W') && orbitDist > 60.0f)  orbitDist -= 4.0f;
        if ((key == 's' || key == 'S') && orbitDist < 200.0f) orbitDist += 4.0f;
        if (key == 'w' || key == 'W' || key == 'a' || key == 'A' ||
            key == 's' || key == 'S' || key == 'd' || key == 'D') return;
    }
    if (key == 'w' || key == 'W') { cameraX += cos(radYaw) * speed; cameraZ += sin(radYaw) * speed; }
    if (key == 's' || key == 'S') { cameraX -= cos(radYaw) * speed; cameraZ -= sin(radYaw) * speed; }
    if (key == 'a' || key == 'A') { cameraX += sin(radYaw) * speed; cameraZ -= cos(radYaw) * speed; }
    if (key == 'd' || key == 'D') { cameraX -= sin(radYaw) * speed; cameraZ += cos(radYaw) * speed; }
    if (key >= '1' && key <= '6') setSeason(key - '0');                  // 1-6: the six seasons
    if (key == 'n' || key == 'N') setTimeOfDay((timeOfDay + 1) % 4);   // N: morning, day, evening, night
    if (key == 't' || key == 'T') topView = !topView;
    if (key == 'p' || key == 'P') orbitPaused = !orbitPaused;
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

// Keeps the picture correct when the window is resized or maximized
void reshape(int w, int h) {
    if (h == 0) h = 1;
    windowW = w; windowH = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(65.0, (double)w / h, 0.5, 700.0);
    glMatrixMode(GL_MODELVIEW);
}

// --- Initialization ---
void init() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_NORMALIZE);   // Correct lighting on scaled objects
    initRain();
    initStars();
     initFlowers();
    setSeason(1);        // Start in summer
    setTimeOfDay(1);     // Start in the daytime
}

// --- Main Function ---
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    #ifdef GLUT_MULTISAMPLE
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_MULTISAMPLE);   // Smooth edges
#else
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
#endif
    glutInitWindowSize(1000, 700);
    glutCreateWindow("GramBangla - Beautiful Village");
    init();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutPassiveMotionFunc(mouse);
    glutMotionFunc(mouse);
    glutSetCursor(GLUT_CURSOR_INHERIT);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}