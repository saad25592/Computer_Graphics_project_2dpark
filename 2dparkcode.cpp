#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/glut.h>
#include <cmath>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef PI
#define PI 3.14159265358979323846
#endif

using namespace std;

// --- Global Constants and Variables ---
int winW = 1920, winH = 980;
int currentSeason = 0;

float timeOfDay = 0.0f;
float timeSpeed = 0.001f;
bool isRaining = false;
bool isSnowing = false;
bool showLabels = true;

// NEW GLOBAL FLAG for controlling all dynamic humans/children/swinging objects
bool humansActive = true;

// --- Logical World Coordinates (16:9 Aspect Ratio) ---
const float LOGICAL_WIDTH = 1066.666f;
const float LOGICAL_HALF_WIDTH = 533.333f;
const float LOGICAL_HALF_HEIGHT = 300.0f;

// --- MAPPED CONSTANTS ---
const float PARK_BASE_Y = -150.0f; // Base Y for objects inside the park (e.g., trees, benches, original lampposts)
const float GROUND_Y_LOGICAL = -200.0f; // Rain splashes when Y < -200

// Road Constants
const float ROAD_Y_CENTER_LOGICAL = -225.0f;
const float ROAD_WIDTH = 30.0f;
const float ROAD_WAVE_AMPLITUDE = 20.0f;
const float CURB_HEIGHT = 5.0f; // New constant for the curb size

// Particle Constants
// Rain drop count is 2000
const int RAIN_COUNT = 2000;
const int MAX_HUMANS = 4;
const int MAX_BIRDS = 15;

// --- Structures for Dynamic Elements ---

// Particle structure for rain and snow
struct Particle {
    float x, y;
    float speed;
    float size;
    bool active;
};

struct Splash {
    float x, y;
    float radius;
    float maxRadius;
    float life; // 0.0 to 1.0
};

struct Droplet {
    float x, y;
    float vx, vy; // Velocity components
    float life; // 0.0 to 1.0
};

// Initializing vectors with the new RAIN_COUNT
vector<Particle> raindrops(RAIN_COUNT);
vector<Splash> splashes;
vector<Droplet> droplets;
vector<Particle> snowflakes;

// Cloud structure
struct Cloud {
    float x, y;
    float size;
    float speed;
};

vector<Cloud> clouds;

// Human structure (walks with movement animation)
struct Human {
    float x, y;
    float direction;
    char gender;
};

Human humans[MAX_HUMANS];

// Bird structure (flies with wing flapping)
struct Bird {
    float x, y;
    float speed;
    float phase;
};

Bird birds[MAX_BIRDS];

// --- FERRIS WHEEL STRUCTURE ---
struct FerrisWheel {
    float centerX, centerY;
    float radius;
    float rotationAngle;
    float rotationSpeed;
    int numCabins;
};

FerrisWheel ferrisWheel;
// --- END FERRIS WHEEL STRUCTURE ---


// ====================================================================
// FUNCTION PROTOTYPES
// ====================================================================
void drawRect(float x, float y, float w, float h);
void drawTriangle(float x1, float y1, float x2, float y2, float x3, float y3);
void drawCircle(float cx, float cy, float r, int segments);
void drawWavyRect(float centerY, float width);
void initClouds();
void initRain();
void initParticles();
void initBirds();
void initHumans();
void initFerrisWheel();
void drawSun();
void drawMoon();
void drawStars();
void drawPineTree(float x, float y, float scale);
void drawSmallTree(float x, float y, float scale);
void drawBush(float x, float y, float scale);
void drawSlide(float x, float y, float scale);
void drawSwingingChild(float center_x, float phase_offset, float height, float base_y, float seatSize, float barThickness, char gender);
void drawSwingset(float x, float y, float scale);
void drawBench(float x, float y);
void drawTrashCan(float x, float y, bool embedded);
void drawLamppost(float x, float y);
void drawCloud(Cloud &c, bool isDark);
void drawSplashes();
void drawDroplets();
void drawRainAndSplashes();
void drawRain();
void drawSnow();
void drawFlower(float x, float y, float scale, float r, float g, float b);
void drawFlowerBed(float x_start, float y_base, int count);
void drawHuman(Human& h);
void drawSittingHuman(float x, float y, char gender);
void drawBird(Bird& b);
void drawSimpleBuilding(float x, float y, float w, float h, float r, float g, float b);
void drawTallBuilding(float x, float y, float w, float h, float r, float g, float b);
void drawFerrisWheel(const FerrisWheel& fw);
void drawFence();
void drawGround();
void drawRoadBase();
void drawRoadMarkings();
void drawRoadsideCurb();
void drawGroundAndRoad();
void drawSky();
void drawLabels();
void updateRainAndSplashes();
void updateParticles();
void updateClouds();
void updateHumans();
void updateBirds();
void updateFerrisWheel();
void display();
void reshape(int w, int h);
void initGL();
void mouse(int button, int state, int x, int y);
void keyboard(unsigned char key, int x, int y);
void update(int value);
// ====================================================================

// --- NEW DRAWING FUNCTIONS ---

void drawBicycle(float x, float y, float scale = 0.80f) {
    float frameColor[] = {0.0f, 0.0f, 0.0f}; // Black frame
    float tireColor[] = {0.1f, 0.1f, 0.1f};  // Dark tire
    float wheelRadius = 15.0f * scale;
    float frameHeight = 25.0f * scale;
    float frameLength = 50.0f * scale;
    float tireWidth = 4.0f * scale;

    // Center points
    float rearAxleX = x - frameLength / 2;
    float rearAxleY = y + wheelRadius;
    float frontAxleX = x + frameLength / 2;
    float frontAxleY = y + wheelRadius;

    glLineWidth(2.0f * scale);

    // 1. Draw Wheels (Tires and Rims)
    glColor3f(tireColor[0], tireColor[1], tireColor[2]);
    drawCircle(rearAxleX, rearAxleY, wheelRadius, 30); // Rear Tire
    drawCircle(frontAxleX, frontAxleY, wheelRadius, 30); // Front Tire

    glColor3f(0.8f, 0.8f, 0.8f); // Rim color
    drawCircle(rearAxleX, rearAxleY, wheelRadius - tireWidth, 30); // Rear Rim
    drawCircle(frontAxleX, frontAxleY, wheelRadius - tireWidth, 30); // Front Rim

    // 2. Draw Frame
    glColor3f(frameColor[0], frameColor[1], frameColor[2]);
    glBegin(GL_LINES);
        // Main bottom bar (Rear axle to crank)
        glVertex2f(rearAxleX, rearAxleY);
        glVertex2f(x, rearAxleY);

        // Seat tube (Crank to seat)
        glVertex2f(x, rearAxleY);
        glVertex2f(x - frameLength * 0.1f, rearAxleY + frameHeight);

        // Top tube (Seat to headset)
        glVertex2f(x - frameLength * 0.1f, rearAxleY + frameHeight);
        glVertex2f(frontAxleX - 5 * scale, frontAxleY + frameHeight * 0.8f);

        // Down tube (Crank to headset)
        glVertex2f(x, rearAxleY);
        glVertex2f(frontAxleX - 5 * scale, frontAxleY + frameHeight * 0.8f);

        // Chainstay (Crank to rear axle - simplified)
        glVertex2f(rearAxleX, rearAxleY);
        glVertex2f(x, rearAxleY);

        // Fork (Headset to front axle)
        glVertex2f(frontAxleX - 5 * scale, frontAxleY + frameHeight * 0.8f);
        glVertex2f(frontAxleX, frontAxleY);

    glEnd();

    // 3. Handlebar and Seat (Simple blocks)
    glColor3f(frameColor[0], frameColor[1], frameColor[2]);
    drawRect(frontAxleX + 5 * scale, frontAxleY + frameHeight * 0.8f, 15 * scale, 3 * scale); // Handlebar
    drawRect(x - frameLength * 0.1f - 5 * scale, rearAxleY + frameHeight, 10 * scale, 3 * scale); // Seat

    glLineWidth(1.0f);
}

void drawBikeRack(float x, float y) {
    float rackHeight = 25.0f;
    float rackWidth = 50.0f;
    float tubeDia = 3.0f;

    // Base support color (Dark grey)
    glColor3f(0.3f, 0.3f, 0.3f);

    // Draw the main U-shaped rack
    drawRect(x - rackWidth/2, y, tubeDia, rackHeight); // Left Vertical
    drawRect(x + rackWidth/2 - tubeDia, y, tubeDia, rackHeight); // Right Vertical
    drawRect(x - rackWidth/2, y + rackHeight - tubeDia, rackWidth, tubeDia); // Top Horizontal

    // Middle wave bar
    glLineWidth(tubeDia);
    glColor3f(0.4f, 0.4f, 0.4f);
    glBegin(GL_LINE_STRIP);
        glVertex2f(x - rackWidth * 0.4f, y + rackHeight * 0.2f);
        glVertex2f(x, y + rackHeight * 0.6f);
        glVertex2f(x + rackWidth * 0.4f, y + rackHeight * 0.2f);
    glEnd();
    glLineWidth(1.0f);
}


// --- Drawing Utilities ---
void drawRect(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void drawTriangle(float x1, float y1, float x2, float y2, float x3, float y3) {
    glBegin(GL_TRIANGLES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glVertex2f(x3, y3);
    glEnd();
}

void drawCircle(float cx, float cy, float r, int segments = 30) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segments; ++i) {
        float angle = 2.0f * M_PI * i / segments;
        glVertex2f(cx + cosf(angle) * r, cy + sinf(angle) * r);
    }
    glEnd();
}

// UTILITY: Draws a rectangle with a wavy top and bottom edge
void drawWavyRect(float centerY, float width) {
    glBegin(GL_TRIANGLE_STRIP);
    for (float x = -LOGICAL_HALF_WIDTH; x <= LOGICAL_HALF_WIDTH; x += 1.0f) {
        float wave_y = ROAD_WAVE_AMPLITUDE * sinf(x * 0.02f);
        // Top edge of the road
        glVertex2f(x, centerY + width / 2 + wave_y);
        // Bottom edge of the road
        glVertex2f(x, centerY - width / 2 + wave_y);
    }
    glEnd();
}

// --- Initialization Functions (REVISED) ---

void initClouds() {
    clouds.clear();
    for (int i = 0; i < 5; ++i) {
        Cloud c;
        c.x = rand() % (int)(LOGICAL_WIDTH + 100) - LOGICAL_HALF_WIDTH - 50;
        c.y = rand() % 100 + 150;
        c.size = 30 + rand() % 40;
        c.speed = 0.1f + (rand() % 20) / 100.0f;
        clouds.push_back(c);
    }
}

void initRain() {
    // Rain starts covering the entire screen vertically for instant full-screen effect.
    const float RAIN_INITIAL_RANGE = LOGICAL_HALF_HEIGHT * 2 + 100.0f;

    // Ensure all 2000 drops are initialized
    for (int i = 0; i < RAIN_COUNT; ++i) {
        raindrops[i].x = -LOGICAL_HALF_WIDTH + (rand() / (float)RAND_MAX) * LOGICAL_WIDTH;
        // Start anywhere within the visible height + buffer above
        raindrops[i].y = -LOGICAL_HALF_HEIGHT + (rand() / (float)RAND_MAX) * RAIN_INITIAL_RANGE;

        // Reduced speed for a much slower, gentle fall (New range: 0.8 to 2.5)
        raindrops[i].speed = 0.8f + (rand() / (float)RAND_MAX) * 1.7f;
        raindrops[i].size = 5.0f + (rand() % 50) / 10.0f;
    }
}

void initParticles() {
    // Resize raindrops to the new count before initialization
    raindrops.resize(RAIN_COUNT);
    initRain();

    // Snowflakes
    snowflakes.clear();
    const float SNOW_START_RANGE = LOGICAL_HALF_HEIGHT * 2 + 100.0f;

    for (int i = 0; i < 1000; ++i) { // Keeping snow count reasonable for performance
        Particle p;
        p.x = rand() % (int)LOGICAL_WIDTH - LOGICAL_HALF_WIDTH;
        // Start anywhere within the full vertical range
        p.y = -LOGICAL_HALF_HEIGHT + (rand() / (float)RAND_MAX) * SNOW_START_RANGE;

        // Slower speed
        p.speed = 0.5f + (rand() % 5) / 20.0f;
        p.size = 1.0f + (rand() % 3);
        p.active = true;
        snowflakes.push_back(p);
    }
}

void initBirds() {
    for (int i = 0; i < MAX_BIRDS; ++i) {
        birds[i].x = rand() % 800 - 400;
        birds[i].y = 100 + rand() % 50;
        birds[i].phase = (rand() % 100) / 10.0f;
        birds[i].speed = 1.0f + (rand() % 100) / 100.0f;
    }
}

void initHumans() {
    // Humans base Y is set here, but the walking logic will adjust it dynamically in updateHumans()
    const float curb_top_y_approx = ROAD_Y_CENTER_LOGICAL + ROAD_WIDTH / 2.0f + CURB_HEIGHT / 2.0f;
    humans[0].x = -300.0f; humans[0].y = curb_top_y_approx + 10.0f; humans[0].direction = 1.0f; humans[0].gender = 'M';
    humans[1].x = -200.0f; humans[1].y = curb_top_y_approx + 10.0f; humans[1].direction = 1.0f; humans[1].gender = 'F';
    humans[2].x = 100.0f; humans[2].y = curb_top_y_approx + 10.0f; humans[2].direction = -1.0f; humans[2].gender = 'M';
    humans[3].x = 300.0f; humans[3].y = curb_top_y_approx + 10.0f; humans[3].direction = -1.0f; humans[3].gender = 'F';
}

void initFerrisWheel() {
    ferrisWheel.centerX = 250.0f;
    ferrisWheel.radius = 80.0f;
    ferrisWheel.centerY = PARK_BASE_Y + 90.0f;
    ferrisWheel.rotationAngle = 0.0f;
    ferrisWheel.rotationSpeed = -0.5f;
    ferrisWheel.numCabins = 8;
}

// --- Drawing Functions for Splashes and Weather (Unchanged) ---

void drawSplashes() {
    for (size_t k = 0; k < splashes.size(); ++k) {
        const Splash& s = splashes[k];
        float alpha = s.life * 0.8f;
        float r = 0.8f, g = 0.9f, b = 1.0f;
        glColor4f(r, g, b, alpha);

        glLineWidth(2.5f * s.life);

        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 20; ++i) {
            float angle = 2.0f * M_PI * i / 20;
            glVertex2f(s.x + cosf(angle) * s.radius, s.y + sinf(angle) * s.radius * 0.5f);
        }
        glEnd();
    }
    glLineWidth(1.0f);
}

void drawDroplets() {
    glEnable(GL_POINT_SMOOTH);
    glPointSize(3.0f);
    glBegin(GL_POINTS);
    for (size_t k = 0; k < droplets.size(); ++k) {
        const Droplet& d = droplets[k];
        glColor4f(0.8f, 0.9f, 1.0f, d.life);
        glVertex2f(d.x, d.y);
    }
    glEnd();
    glPointSize(1.0f);
    glDisable(GL_POINT_SMOOTH);
}

void drawRainAndSplashes() {
    if (!isRaining) return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // --- Draw Raindrops ---
    glLineWidth(2.0f);
    glColor4f(0.8f, 0.9f, 1.0f, 0.8f);
    glBegin(GL_LINES);
    for (int i = 0; i < RAIN_COUNT; ++i) {
        float dropLength = raindrops[i].size * 1.5f;
        float windDrift = 1.0f;
        glVertex2f(raindrops[i].x, raindrops[i].y);
        glVertex2f(raindrops[i].x - windDrift, raindrops[i].y - dropLength);
    }
    glEnd();
    glLineWidth(1.0f);

    // --- Draw Splashes and Droplets ---
    drawSplashes();
    drawDroplets();

    glDisable(GL_BLEND);
}

void drawRain() {
    drawRainAndSplashes();
}

void drawSnow() {
    if (!isSnowing) return;

    glEnable(GL_POINT_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(1.0f, 1.0f, 1.0f, 0.9f);
    glPointSize(3.0f);

    glBegin(GL_POINTS);
    for (size_t i = 0; i < snowflakes.size(); ++i) {
        if (snowflakes[i].active) {
            glVertex2f(snowflakes[i].x, snowflakes[i].y);
        }
    }
    glEnd();

    glPointSize(1.0f);
    glDisable(GL_BLEND);
}

// --- Modular Ground and Road Functions (Unchanged) ---

void drawGround() {
    // Determine ground color based on season/snow
    if (isSnowing) { glColor3f(0.95f, 0.95f, 1.0f); }
    else if (currentSeason == 0) { glColor3f(0.4f, 0.9f, 0.4f); } // Spring green
    else if (currentSeason == 1) { glColor3f(0.2f, 0.8f, 0.2f); } // Summer dark green
    else if (currentSeason == 2) { glColor3f(0.8f, 0.5f, 0.2f); } // Autumn brown/orange
    else { glColor3f(0.7f, 0.7f, 0.7f); } // Winter (no snow) grey/dry

    // Draw the main ground area (from -150 down to -300)
    drawRect(-LOGICAL_HALF_WIDTH, -300, LOGICAL_WIDTH, 150);
}

// Draws the main asphalt base of the road
void drawRoadBase() {
    // Determine road color based on snow
    if (isSnowing) { glColor3f(0.95f, 0.95f, 1.0f); }
    else { glColor3f(0.4f, 0.4f, 0.4f); } // Asphalt color

    // Draw the main road shape (wavy)
    drawWavyRect(ROAD_Y_CENTER_LOGICAL, ROAD_WIDTH);
}

// Draws the white road markings
void drawRoadMarkings() {
    // Draw road markings (if not snowing)
    if (!isSnowing) {
        glColor3f(1.0f, 1.0f, 1.0f); // White markings
        glBegin(GL_LINES);
        for (float x = -LOGICAL_HALF_WIDTH + 50; x < LOGICAL_HALF_WIDTH - 50; x += 50) {
            float y = ROAD_Y_CENTER_LOGICAL + ROAD_WAVE_AMPLITUDE * sinf(x * 0.02f);
            glVertex2f(x, y);
            glVertex2f(x + 20, y);
        }
        glEnd();
    }
}

// Draws a light grey curb/pavement alongside the road
void drawRoadsideCurb() {
    if (isSnowing) { glColor3f(0.95f, 0.95f, 1.0f); }
    else { glColor3f(0.6f, 0.6f, 0.6f); } // Curb/Pavement color

    // The curb sits just above the road base
    float curb_center_y = ROAD_Y_CENTER_LOGICAL + ROAD_WIDTH / 2.0f;
    float curb_width = CURB_HEIGHT; // The curb's height/width in the y-dimension

    drawWavyRect(curb_center_y, curb_width);
}


void drawGroundAndRoad() {
    // This function only draws the ground base now. Road is layered in display()
    drawGround();
}

// --- Rest of the Drawing Functions (mostly unchanged) ---

void drawSun() {
    float sunPos = M_PI - (timeOfDay * 2.0f * M_PI);//purata mpi -remove korle surjo ulta//
    float sunX = cosf(sunPos) * 400;
    float sunY = sinf(sunPos) * 430 - 150;

    if (sunY > -150) {
        float intensity = 1.0f - abs(timeOfDay - 0.25f) * 2.0f;
        intensity = fmaxf(0.0f, fminf(1.0f, intensity));

        glColor3f(1.0f, 1.0f, 0.6f * intensity);
        drawCircle(sunX, sunY, 35);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(1.0f, 0.8f, 0.0f, 0.3f * intensity);
        drawCircle(sunX, sunY, 50);
        glDisable(GL_BLEND);
    }
}

void drawMoon() {
    float moonPos = 2.0f * M_PI - (timeOfDay * 2.0f * M_PI);//duitae remove korle at a time duitae ulta ghurbe
    float moonX = cosf(moonPos) * 400;
    float moonY = sinf(moonPos) * 430 - 150;

    if (moonY > -150) {
        float visibility = 1.0f;
        glColor3f(0.9f * visibility, 0.9f * visibility, 0.9f * visibility);
        drawCircle(moonX, moonY, 25);
        glColor3f(0.7f * visibility, 0.7f * visibility, 0.7f * visibility);
        drawCircle(moonX - 5, moonY + 5, 4);
        drawCircle(moonX + 8, moonY - 3, 6);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.9f, 0.9f, 0.9f, 0.2f * visibility);
        drawCircle(moonX, moonY, 35);
        glDisable(GL_BLEND);
    }
}

void drawStars() {
    float nightIntensity = 0.0f;
    if (timeOfDay > 0.45f && timeOfDay < 1.0f) {
        if (timeOfDay > 0.95f) {
             nightIntensity = (1.0f - timeOfDay) * 20.0f;
        } else if (timeOfDay < 0.55f) {
             nightIntensity = (timeOfDay - 0.45f) * 10.0f;
        } else {
             nightIntensity = 1.0f;
        }

        if (nightIntensity > 0) {
            srand(0);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            for (int i = 0; i < 100; ++i) {
                float x = rand() % (int)LOGICAL_WIDTH - LOGICAL_HALF_WIDTH;
                float y = rand() % (int)LOGICAL_HALF_HEIGHT;
                float size = 0.5f + (rand() % 5) / 10.0f;
                float brightness = 0.5f + (sinf(glutGet(GLUT_ELAPSED_TIME) * 0.005f + i) + 1.0f) / 4.0f;
                glColor4f(brightness, brightness, brightness, nightIntensity);
                drawCircle(x, y, size);
            }
            glDisable(GL_BLEND);
        }
    }
}

void drawPineTree(float x, float y, float scale) {
    float trunkW = 10 * scale;
    float trunkH = 50 * scale;
    float canopyH = 100 * scale;
    float canopyW = 80 * scale;
    glColor3f(0.4f, 0.2f, 0.05f);
    drawRect(x - trunkW / 2, y, trunkW, trunkH);
    if (currentSeason == 3 && !isSnowing) return;
    float r, g, b;
    if (currentSeason <= 1) { r=0.0f; g=0.45f; b=0.1f; }
    else if (currentSeason == 2) { r=0.2f; g=0.35f; b=0.1f; }
    else { r=0.8f; g=0.9f; b=1.0f; }
    float base_y = y + trunkH;
    glColor3f(r * 0.8, g * 0.8, b * 0.8);
    drawTriangle(x, base_y + canopyH * 0.4f, x - canopyW / 2, base_y, x + canopyW / 2, base_y);
    glColor3f(r, g, b);
    drawTriangle(x, base_y + canopyH * 0.7f, x - canopyW * 0.8f / 2, base_y + canopyH * 0.3f, x + canopyW * 0.8f / 2, base_y + canopyH * 0.3f);
    glColor3f(r * 1.1, g * 1.1, b * 1.1);
    drawTriangle(x, base_y + canopyH, x - canopyW * 0.5f / 2, base_y + canopyH * 0.6f, x + canopyW * 0.5f / 2, base_y + canopyH * 0.6f);
}

void drawSmallTree(float x, float y, float scale) {
    float trunkW = 6 * scale;
    float trunkH = 30 * scale;
    float canopyH = 60 * scale;
    float canopyW = 50 * scale;

    glColor3f(0.4f, 0.2f, 0.05f);
    drawRect(x - trunkW / 2, y, trunkW, trunkH);

    if (currentSeason == 3 && !isSnowing) return;
    float r, g, b;
    if (currentSeason <= 1) { r=0.3f; g=0.6f; b=0.2f; }
    else if (currentSeason == 2) { r=0.7f; g=0.5f; b=0.1f; }
    else { r=0.8f; g=0.9f; b=1.0f; }

    float base_y = y + trunkH;

    glColor3f(r, g, b);
    drawCircle(x, base_y + canopyH * 0.3f, canopyW * 0.4f);

    glColor3f(r * 1.1, g * 1.1, b * 1.1);
    drawCircle(x, base_y + canopyH * 0.6f, canopyW * 0.3f);
}

void drawBush(float x, float y, float scale) {
    if (currentSeason == 3 && !isSnowing) return;
    float r, g, b;
    if (currentSeason == 0) { r=0.3f; g=0.7f; b=0.3f; }
    else if (currentSeason == 1) { r=0.1f; g=0.5f; b=0.1f; }
    else if (currentSeason == 2) { r=0.6f, 0.4f, 0.1f; }
    else { r=0.8f, 0.9f, 1.0f; }
    float size = 20 * scale;
    float offset = 10 * scale;
    glColor3f(r, g, b);
    drawCircle(x - offset * 0.5f, y - 140, size * 1.0f);
    drawCircle(x + offset * 0.8f, y - 140, size * 0.9f);
    drawCircle(x, y - 140 + offset * 0.5f, size * 0.7f);
}

void drawSlide(float x, float y, float scale) {
    float height = 70 * scale;
    float width = 60 * scale;
    float base_y = y;
    if (currentSeason == 3 && !isSnowing) return;
    glColor3f(0.1f, 0.4f, 0.8f);
    drawRect(x, base_y, 5 * scale, height);
    drawRect(x + width - 5 * scale, base_y, 5 * scale, height);
    drawRect(x, base_y + height, width, 5 * scale);
    glColor3f(0.7f, 0.7f, 0.7f);
    float step_h = height / 5.0f;
    for (int i = 1; i <= 4; ++i) {
        drawRect(x + 5 * scale, base_y + step_h * i, 10 * scale, 3 * scale);
    }
    glColor3f(1.0f, 0.8f, 0.1f);
    float startX = x + width - 5 * scale;
    float startY = base_y + height - 5 * scale;
    float endX = x + width + 50 * scale;
    float endY = base_y + 5 * scale;
    float thickness = 15 * scale;
    glBegin(GL_QUADS);
        glVertex2f(startX, startY);
        glVertex2f(endX, endY);
        glVertex2f(endX + thickness * 0.3f, endY - thickness * 0.3f);
        glVertex2f(startX + thickness * 0.3f, startY - thickness * 0.3f);
    glEnd();
}

/**
 * Renders a simplified human figure sitting on a swinging seat.
 */
void drawSwingingChild(float center_x, float phase_offset, float height, float base_y, float seatSize, float barThickness, char gender) {
    // If humans are toggled off, skip drawing the child/seat/rope.
    if (!humansActive) return;

    // Determine the swing angle based on time
    float angle = sinf(glutGet(GLUT_ELAPSED_TIME) * 0.005f + phase_offset) * 15.0f;

    // Calculate the seat position
    float seat_pos_x = center_x + sinf(angle * M_PI / 180.0f) * (height);
    float seat_pos_y = base_y + height - cosf(angle * M_PI / 180.0f) * (height);

    // --- Swing Ropes (Draw first) ---
    glColor3f(0.1f, 0.1f, 0.1f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
        // Ropes hang from the top bar (x-5, x+5) to the seat corners
        glVertex2f(center_x - 5, base_y + height);
        glVertex2f(seat_pos_x - seatSize/4, seat_pos_y + 3); // Rope to front

        glVertex2f(center_x + 5, base_y + height);
        glVertex2f(seat_pos_x + seatSize/4, seat_pos_y + 3); // Rope to back
    glEnd();
    glLineWidth(1.0f);

    // --- Draw the Seat ---
    glColor3f(0.55f, 0.35f, 0.1f);
    // Draw seat slightly lower than the attachment point for the child to sit on
    drawRect(seat_pos_x - seatSize/2, seat_pos_y, seatSize, barThickness);

    // --- Draw the Child Figure (Scaled Down) ---
    float childScale = 0.6f; // Smaller scale for a child
    float bodyH = 10 * childScale;
    float bodyW = 8 * childScale;
    float headR = 6 * childScale;
    float legH = 15 * childScale; // Dangling legs

    // Head
    float headY = seat_pos_y + barThickness + bodyH + headR;
    glColor3f(1.0f, 0.8f, 0.6f); // Skin tone
    drawCircle(seat_pos_x, headY, headR);

    // Hair
    glColor3f(0.3f, 0.1f, 0.0f);
    if (gender == 'F') { drawCircle(seat_pos_x, headY, headR + 1.5f); } else { drawRect(seat_pos_x - 5*childScale, headY + 1, 10*childScale, 5*childScale); }

    // Body
    if (gender == 'M') { glColor3f(0.1f, 0.4f, 0.6f); } else { glColor3f(0.9f, 0.4f, 0.6f); }
    drawRect(seat_pos_x - bodyW / 2, seat_pos_y + barThickness, bodyW, bodyH);

    // Legs
    glColor3f(0.2f, 0.2f, 0.2f);
    // Left leg
    drawRect(seat_pos_x - 5 * childScale, seat_pos_y + barThickness - legH, 3 * childScale, legH);
    // Right leg
    drawRect(seat_pos_x + 2 * childScale, seat_pos_y + barThickness - legH, 3 * childScale, legH);

    // Arms (static for simplicity, on the rope/chain)
    glColor3f(1.0f, 0.8f, 0.6f);
    drawRect(seat_pos_x - bodyW / 2 - 5 * childScale, seat_pos_y + barThickness + bodyH * 0.6f, 5 * childScale, 3 * childScale); // Left arm
    drawRect(seat_pos_x + bodyW / 2, seat_pos_y + barThickness + bodyH * 0.6f, 5 * childScale, 3 * childScale); // Right arm
}

void drawSwingset(float x, float y, float scale) {
    float height = 90 * scale;
    float width = 120 * scale;
    float barThickness = 8 * scale;
    float seatSize = 20 * scale;
    float base_y = y;

    // Set color to RED for the entire structure
    glColor3f(1.0f, 0.0f, 0.0f);

    // Draw horizontal bar
    drawRect(x, base_y + height, width, barThickness);

    // Draw angled supports (Now RED)
    glBegin(GL_TRIANGLE_STRIP);
        glVertex2f(x, base_y + height);
        glVertex2f(x - 15 * scale, base_y);
        glVertex2f(x + barThickness, base_y + height);
        glVertex2f(x + barThickness - 15 * scale, base_y);
    glEnd();
    glBegin(GL_TRIANGLE_STRIP);
        glVertex2f(x + width, base_y + height);
        glVertex2f(x + width + 15 * scale, base_y);
        glVertex2f(x + width - barThickness, base_y + height);
        glVertex2f(x + width - barThickness + 15 * scale, base_y);
    glEnd();

    // Draw the swinging children/ropes only if humansActive is true
    drawSwingingChild(x + width * 0.3f, 0.0f, height, base_y, seatSize, barThickness, 'M'); // Male child on first swing
    drawSwingingChild(x + width * 0.7f, M_PI, height, base_y, seatSize, barThickness, 'F'); // Female child on second swing
}

void drawBench(float x, float y) {
    float benchWidth = 80.0f;
    float seatThickness = 10.0f;
    float backThickness = 9.0f;
    float legWidth = 7.0f;
    float base_y = y + 20.0f;
    float seatY = base_y;
    float backY = seatY + seatThickness + 8;
    float depth_offset = 3.0f;

    // Bench Legs (Black)
    glColor3f(0.0f, 0.0f, 0.0f);

    drawRect(x + 5, seatY - 20, legWidth, 20);
    drawRect(x + 70, seatY - 20, legWidth, 20);
    drawRect(x + 5, seatY + seatThickness - depth_offset, legWidth, (backY + backThickness) - (seatY + seatThickness - depth_offset));
    drawRect(x + 70, seatY + seatThickness - depth_offset, legWidth, (backY + backThickness) - (seatY + seatThickness - depth_offset));

    // Seat and Backrest
    glColor3f(1.0f, 0.6f, 0.0f);
    drawRect(x, seatY + depth_offset, benchWidth, seatThickness - depth_offset);
    drawRect(x, backY, benchWidth, backThickness);

    glColor3f(0.8f, 0.5f, 0.0f);
    drawRect(x, seatY, benchWidth, depth_offset);
}

// Trash can base is set by the calling function (park base or curb top)
void drawTrashCan(float x, float y, bool embedded) {
    float height = 35.0f;
    float width = 20.0f;
    float can_height;
    float can_base_y;

    if (embedded) {
        can_height = 10.0f;
        can_base_y = y - height + 10.0f;
    } else {
        can_height = height;
        can_base_y = y;
    }

    // --- Draw Can Body (Navy Blue) ---
    glColor3f(0.0f, 0.0f, 0.5f); // Navy Blue
    drawRect(x - width/2, can_base_y, width, can_height);

    // --- Draw Top Rim/Lip ---
    glColor3f(0.15f, 0.3f, 0.25f);
    drawRect(x - width/2, can_base_y + can_height, width, 5.0f);

    // --- Draw Lid Handle (or recessed area) ---
    glColor3f(0.1f, 0.1f, 0.1f);
    drawRect(x - width * 0.25f, can_base_y + can_height + 5.0f, width * 0.5f, 2.0f);

    // --- Text "USE" and "ME" with line break and simulated bolding ---
    glColor3f(1.0f, 1.0f, 1.0f); // White text

    // Calculate center for alignment
    float text_x_center = x - 7; // Adjusted to center the 9x15 font roughly
    float text_y_center = can_base_y + can_height / 2;

    // FIXED: Declaration moved inside the function scope
    const char* text_use = "USE";
    float text_y_top = text_y_center + 5; // Positioned slightly above center

    // Line 1: "USE"
    glRasterPos2f(text_x_center, text_y_top);
    for (int i = 0; text_use[i] != '\0'; i++) {
        glutBitmapCharacter(GLUT_BITMAP_9_BY_15, text_use[i]);
    }

    // Line 2: "ME"
    const char* text_me = "ME";
    float text_y_bottom = text_y_center - 5; // Positioned slightly below center

    glRasterPos2f(text_x_center, text_y_bottom);
    for (int i = 0; text_me[i] != '\0'; i++) {
        glutBitmapCharacter(GLUT_BITMAP_9_BY_15, text_me[i]);
    }
}


// Lamppost base is set by the calling function (park base or curb top)
void drawLamppost(float x, float y) {
    glColor3f(0.3f, 0.3f, 0.3f);
    drawRect(x, y, 10, 80);
    float lightIntensity = 0.0f;
    if (timeOfDay >= 0.5f && timeOfDay < 0.75f) {
        lightIntensity = (timeOfDay - 0.5f) * 4.0f;
    } else if (timeOfDay >= 0.75f) {
        lightIntensity = 1.0f;
    } else if (timeOfDay < 0.25f) {
        lightIntensity = 1.0f - (timeOfDay * 4.0f);
    }
    lightIntensity = fmaxf(0.0f, fminf(1.0f, lightIntensity));
    if (lightIntensity > 0.01f) {
        glColor3f(1.0f, 1.0f, 0.8f * lightIntensity);
        drawRect(x - 5, y + 80, 20, 15);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(1.0f, 1.0f, 0.5f, 0.3f * lightIntensity);
        drawCircle(x + 5, y + 87.5, 40);
        glDisable(GL_BLEND);
    }
}

void drawCloud(Cloud &c, bool isDark) {
    if (isDark) {
        glColor3f(0.3f, 0.3f, 0.4f);
    } else {
        glColor3f(0.9f, 0.9f, 1.0f);
    }
    drawCircle(c.x, c.y, c.size);
    drawCircle(c.x + c.size * 0.7f, c.y, c.size * 0.8f);
    drawCircle(c.x - c.size * 0.7f, c.y, c.size * 0.8f);
    drawCircle(c.x, c.y + c.size * 0.5f, c.size * 0.7f);
}

void drawFlower(float x, float y, float scale, float r, float g, float b) {
    if (currentSeason == 3 && !isSnowing) return; // Tiny flower beds should disappear in non-snowy winter
    float r_adj, g_adj, b_adj;

    if (currentSeason == 2) {
        r_adj = fmaxf(0.0f, r * 0.7f + 0.1f);
        g_adj = fmaxf(0.0f, g * 0.5f);
        b_adj = fmaxf(0.0f, b * 0.5f);
        glColor3f(r_adj, g_adj, b_adj);
    } else if (isSnowing) {
        glColor3f(0.8f, 0.9f, 1.0f); // Snow color over flower
    } else {
        glColor3f(r, g, b);
    }

    float petalSize = 3.0f * scale;
    drawCircle(x, y + 2.0f * scale, petalSize, 30);
    drawCircle(x + petalSize, y, petalSize, 30);
    drawCircle(x - petalSize, y, petalSize, 30);
    drawCircle(x, y - 2.0f * scale, petalSize, 30);
    drawCircle(x + petalSize * 0.7f, y + petalSize * 0.7f, petalSize * 0.8f, 30);
    float centerSize = 2.0f * scale;

    if (!isSnowing) {
        glColor3f(0.9f, 0.9f, 0.0f);
    } else {
        glColor3f(1.0f, 1.0f, 1.0f); // White center for snow effect
    }
    drawCircle(x, y, centerSize, 30);

    if (currentSeason <= 1) {
        glColor3f(0.1f, 0.5f, 0.1f);
    } else {
        glColor3f(0.4f, 0.2f, 0.0f);
    }
    if (!isSnowing) {
        drawRect(x - 0.5f * scale, y - 10.0f * scale, 1.0f * scale, 10.0f * scale);
    }
}

void drawFlowerBed(float x_start, float y_base, int count) {
    if (currentSeason == 3 && !isSnowing) return;
    const float colors[5][3] = { {1.0f, 0.2f, 0.2f}, {1.0f, 1.0f, 0.4f}, {0.6f, 0.3f, 0.8f}, {0.2f, 0.2f, 0.8f}, {1.0f, 0.6f, 0.0f} };
    const int numColors = 5;
    srand(x_start * 100);
    for (int i = 0; i < count; ++i) {
        float x = x_start + (float)(rand() % 50) - 25.0f;
        float y = y_base + (float)(rand() % 10);
        float scale = 0.5f + (float)(rand() % 50) / 100.0f;
        int colorIndex = rand() % numColors;
        float r = colors[colorIndex][0];
        float g = colors[colorIndex][1];
        float b = colors[colorIndex][2];
        drawFlower(x, y, scale, r, g, b);
    }
}

void drawHuman(Human& h) {
    // Only draw walking humans if the flag is active
    if (!humansActive) return;

    float walkPhase = sinf(glutGet(GLUT_ELAPSED_TIME) * 0.01f);

    // The human's y-position is the ground line where their feet touch
    float base_y = h.y - 25.0f;

    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(h.x, base_y + 40, 8); // Head

    // Hair
    glColor3f(0.3f, 0.1f, 0.0f);
    if (h.gender == 'F') { drawCircle(h.x, base_y + 40, 10); } else { drawRect(h.x - 5, base_y + 40, 10, 5); }

    // Body
    if (isRaining) { glColor3f(0.2f, 0.2f, 0.8f); } else {
        if (h.gender == 'M') { glColor3f(0.8f, 0.2f, 0.2f); } else { glColor3f(0.8f, 0.2f, 0.8f); }
    }
    drawRect(h.x - 5, base_y + 20, 10, 20);

    // Legs
    glColor3f(0.2f, 0.2f, 0.2f);
    drawRect(h.x - 6 + walkPhase * 2.0f, base_y, 4, 20); // Left Leg
    drawRect(h.x + 2 - walkPhase * 2.0f, base_y, 4, 20); // Right Leg

    // Arms
    float armAngle = walkPhase * 0.3f;
    glColor3f(1.0f, 0.8f, 0.6f);

    // Right Arm (Animated)
    glPushMatrix();
    glTranslatef(h.x + 7, base_y + 30, 0); // Center of rotation
    glRotatef(armAngle * 30 * h.direction, 0, 0, 1);
    drawRect(0, -3, 12 * h.direction, 4);
    glPopMatrix();

    // Left Arm (Animated)
    glPushMatrix();
    glTranslatef(h.x - 7, base_y + 30, 0);
    glRotatef(-armAngle * 30 * h.direction, 0, 0, 1);
    drawRect(-12 * h.direction, -3, 12 * h.direction, 4);
    glPopMatrix();

    // Umbrella (Rain)
    if (isRaining) {
        glColor3f(0.8f, 0.1f, 0.1f);
        drawCircle(h.x, base_y + 55, 15); // Umbrella Canopy
        glColor3f(0.6f, 0.6f, 0.6f);
        drawRect(h.x - 1, base_y + 35, 2, 20); // Umbrella Stick
    }
}

/**
 * Renders a simplified human figure sitting down.
 * NOTE: This is for the seated humans who are removed when humansActive is false.
 */
void drawSittingHuman(float x, float y, char gender) {
    if (!humansActive) return;

    float headY = y + 25;
    float bodyH = 15;
    float bodyW = 10;
    float legH = 5; // Thigh part
    float lowerLegH = 8; // Dangling lower leg (Made shorter!)
    float legW = 12;

    // Head (Skin tone)
    glColor3f(1.0f, 0.8f, 0.6f);
    drawCircle(x, headY, 8);

    // Hair
    glColor3f(0.3f, 0.1f, 0.0f);
    if (gender == 'F') {
        drawCircle(x, headY, 10); // Longer/more hair for female
    } else {
        drawRect(x - 5, headY + 3, 10, 5); // Shorter hair for male
    }

    // Body (Torso)
    if (isRaining) { glColor3f(0.2f, 0.2f, 0.8f); } else {
        if (gender == 'M') { glColor3f(0.1f, 0.4f, 0.6f); } else { glColor3f(0.9f, 0.4f, 0.6f); }
    }
    drawRect(x - bodyW / 2, y, bodyW, bodyH);

    // Legs (Sitting position - thighs horizontal, lower legs dangling)
    glColor3f(0.2f, 0.2f, 0.2f);
    // Thighs (extending slightly forward from torso)
    drawRect(x - legW / 2, y - legH, legW, legH);

    // Lower Legs (dangling vertically from thighs)
    // Adjust y to start below the thigh, -5 for a small gap from seat, -lowerLegH for the length
    drawRect(x - legW / 2 + 1, y - 5 - lowerLegH, 4, lowerLegH); // Left lower leg
    drawRect(x + legW / 2 - 5, y - 5 - lowerLegH, 4, lowerLegH); // Right lower leg

    // Arms (Resting on legs/lap)
    glColor3f(1.0f, 0.8f, 0.6f);
    drawRect(x - bodyW / 2 - 5, y + 5, 5, 4);
    drawRect(x + bodyW / 2, y + 5, 5, 4);

    // Umbrella (Rain) - Held lower when sitting
    if (isRaining) {
        glColor3f(0.8f, 0.1f, 0.1f);
        drawCircle(x, headY + 15, 15); // Umbrella Canopy
        glColor3f(0.6f, 0.6f, 0.6f);
        drawRect(x - 1, headY - 10, 2, 25); // Umbrella Stick
    }
}

void drawBird(Bird& b) {
    glColor3f(0.2f, 0.2f, 0.2f);
    glPushMatrix();
    glTranslatef(b.x, b.y, 0);
    glScalef(0.6f, 0.6f, 1.0f);
    float wingFlap = sinf(b.phase) * 15.0f;
    glBegin(GL_TRIANGLES);
      glVertex2f(0, 2);
      glVertex2f(-15, wingFlap);
      glVertex2f(0, -2);
    glEnd();
    glBegin(GL_TRIANGLES);
      glVertex2f(0, 2);
      glVertex2f(15, wingFlap);
      glVertex2f(0, -2);
    glEnd();
    glPopMatrix();
}

void drawSimpleBuilding(float x, float y, float w, float h, float r, float g, float b) {
    float lightIntensity = 0.0f;
    if (timeOfDay >= 0.75f || timeOfDay < 0.25f) {
        if (timeOfDay >= 0.75f) { lightIntensity = (timeOfDay - 0.75f) * 4.0f; }
        else { lightIntensity = 1.0f - (timeOfDay * 4.0f); }
    }
    lightIntensity = fmaxf(0.0f, fminf(1.0f, lightIntensity));
    glColor3f(r, g, b);
    drawRect(x, y, w, h);
    for (float i = y + 5; i < y + h - 5; i += 15) {
        for (float j = x + 5; j < x + w - 5; j += 15) {
            srand((int)(j * 10 + i * 100));
            if (lightIntensity > 0 && rand() % 3 == 0) {
                glColor3f(1.0f, 1.0f, 0.5f * lightIntensity);
            } else {
                glColor3f(0.1f, 0.1f, 0.1f);
            }
            drawRect(j, i, 5, 8);
        }
    }
}

void drawTallBuilding(float x, float y, float w, float h, float r, float g, float b) {
    float lightIntensity = 0.0f;
    if (timeOfDay >= 0.75f || timeOfDay < 0.25f) {
        if (timeOfDay >= 0.75f) { lightIntensity = (timeOfDay - 0.75f) * 4.0f; }
        else { lightIntensity = 1.0f - (timeOfDay * 4.0f); }
    }
    lightIntensity = fmaxf(0.0f, fminf(1.0f, lightIntensity));
    glColor3f(r, g, b);
    drawRect(x, y, w, h);
    glColor3f(r * 0.8f, g * 0.8f, b * 0.8f);
    drawRect(x, y + h, w, 10);
    drawRect(x + w * 0.1f, y + h + 10, w * 0.8f, 5);
    for (float i = y + 5; i < y + h - 5; i += 20) {
        for (float j = x + 5; j < x + w - 5; j += 15) {
            srand((int)(j * 10 + i * 100));
            if (lightIntensity > 0 && rand() % 2 == 0) {
                glColor3f(1.0f, 1.0f, 0.5f * lightIntensity);
            } else {
                glColor3f(0.1f, 0.1f, 0.1f);
            }
            drawRect(j, i, 5, 10);
        }
    }
}

void drawFerrisWheel(const FerrisWheel& fw) {
    float postHeight = fw.centerY - (PARK_BASE_Y);

    glColor3f(0.5f, 0.5f, 0.5f);
    drawRect(fw.centerX - 10, PARK_BASE_Y, 20, postHeight);

    glLineWidth(5.0f);
    glBegin(GL_LINES);
        glVertex2f(fw.centerX - 10, fw.centerY);
        glVertex2f(fw.centerX - 40, PARK_BASE_Y);
        glVertex2f(fw.centerX + 10, fw.centerY);
        glVertex2f(fw.centerX + 40, PARK_BASE_Y);
    glEnd();
    glLineWidth(1.0f);

    glPushMatrix();
    glTranslatef(fw.centerX, fw.centerY, 0);
    glRotatef(fw.rotationAngle, 0, 0, 1);

    glColor3f(0.8f, 0.2f, 0.2f);
    glLineWidth(5.0f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 360; ++i) {
        float angle = i * M_PI / 180.0f;
        glVertex2f(cosf(angle) * fw.radius, sinf(angle) * fw.radius);
    }
    glEnd();

    glColor3f(0.7f, 0.7f, 0.7f);
    glBegin(GL_LINES);
    for (int i = 0; i < fw.numCabins; ++i) {
        float angle = (float)i / fw.numCabins * 2.0f * M_PI;
        glVertex2f(0, 0);
        glVertex2f(cosf(angle) * fw.radius, sinf(angle) * fw.radius);
    }
    glEnd();

    glColor3f(0.1f, 0.6f, 0.9f);
    float cabinSize = fw.radius * 0.2f;
    float cabinWidth = cabinSize;
    float cabinHeight = cabinSize * 0.8f;

    for (int i = 0; i < fw.numCabins; ++i) {
        float angle = (float)i / fw.numCabins * 2.0f * M_PI;
        float cabinX = cosf(angle) * fw.radius;
        float cabinY = sinf(angle) * fw.radius;

        glPushMatrix();
        glTranslatef(cabinX, cabinY, 0);
        glRotatef(-fw.rotationAngle, 0, 0, 1);

        drawRect(-cabinWidth / 2, -cabinHeight / 2, cabinWidth, cabinHeight);

        glColor3f(0.05f, 0.3f, 0.45f);
        drawRect(-cabinWidth / 2 + 2, -cabinHeight / 2 + 2, cabinWidth - 4, cabinHeight - 4);

        glPopMatrix();
    }
    glLineWidth(1.0f);
    glPopMatrix();
}

void drawFence() {
    if (isSnowing) {
        glColor3f(0.95f, 0.95f, 1.0f);
        glBegin(GL_TRIANGLE_STRIP);
        for (float x = -LOGICAL_HALF_WIDTH; x <= LOGICAL_HALF_WIDTH; x += 10.0f) {
            float y_base = PARK_BASE_Y;
            float y_top = y_base + 10.0f + 5.0f * sinf(x * 0.1f);
            glVertex2f(x, y_base);
            glVertex2f(x, y_top);
        }
        glEnd();
        return;
    }
    const float POST_HEIGHT = 60.0f;
    const float POST_WIDTH = 5.0f;
    const float PICKET_SPACING = 20.0f;
    const float RAIL_HEIGHT_OFFSET = 10.0f;
    const float base_y = PARK_BASE_Y;
    glColor3f(0.6f, 0.4f, 0.2f);
    drawRect(-LOGICAL_HALF_WIDTH, base_y + POST_HEIGHT - RAIL_HEIGHT_OFFSET, LOGICAL_WIDTH, POST_WIDTH / 2);
    drawRect(-LOGICAL_HALF_WIDTH, base_y + POST_HEIGHT / 2 - RAIL_HEIGHT_OFFSET, LOGICAL_WIDTH, POST_WIDTH / 2);
    glColor3f(0.9f, 0.9f, 0.9f);
    for (float x = -LOGICAL_HALF_WIDTH; x < LOGICAL_HALF_WIDTH; x += PICKET_SPACING) {
        drawRect(x - POST_WIDTH / 2, base_y, POST_WIDTH, POST_HEIGHT);
        drawTriangle(x - POST_WIDTH / 2, base_y + POST_HEIGHT,
                     x + POST_WIDTH / 2, base_y + POST_HEIGHT,
                     x, base_y + POST_HEIGHT + 5.0f);
    }
}

void drawSky() {
    float r, g, b;
    if (timeOfDay >= 0 && timeOfDay < 0.5f) {
        float t = timeOfDay * 2.0f;
        r = 0.4f + 0.2f * (1.0f - t);
        g = 0.7f + 0.1f * (1.0f - t);
        b = 0.9f + 0.1f * (1.0f - t);
    } else if (timeOfDay >= 0.5f && timeOfDay < 0.75f) {
        float t = (timeOfDay - 0.5f) * 4.0f;

        // Red, Green, Blue মানগুলিকে Grey বা ধূসর রঙের কাছাকাছি নিয়ে আসুন
        r = 0.45f; // স্থির ধূসর (Grey) মান
        g = 0.45f; // স্থির ধূসর (Grey) মান
        b = 0.45f; // স্থির ধূসর (Grey) মান
    }else {
        // Night: Navy Blue (নেভি ব্লু) - এই অংশটি পরিবর্তন করতে হবে
        float t = (timeOfDay - 0.75f) * 4.0f;

        // --- এই লাইনগুলো পরিবর্তন করুন ---
        r = 0.05f + 0.05f * t;
        g = 0.05f + 0.05f * t;
        b = 0.2f + 0.1f * t;
        // ----------------------------------
    }
    if (isRaining || isSnowing) { r *= 0.7; g *= 0.7; b *= 0.7; }
    glBegin(GL_QUADS);
    glColor3f(r, g, b); glVertex2f(-LOGICAL_HALF_WIDTH, PARK_BASE_Y);
    glColor3f(r, g, b); glVertex2f(LOGICAL_HALF_WIDTH, PARK_BASE_Y);
    glColor3f(r * 0.5f, g * 0.5f, b * 0.5f); glVertex2f(LOGICAL_HALF_WIDTH, LOGICAL_HALF_HEIGHT);
    glColor3f(r * 0.5f, g * 0.5f, b * 0.5f); glVertex2f(-LOGICAL_HALF_WIDTH, LOGICAL_HALF_HEIGHT);
    glEnd();
}

void drawLabels() {
    if (!showLabels) return;
    glColor3f(1.0f, 1.0f, 1.0f);
    glRasterPos2f(-LOGICAL_HALF_WIDTH + 10.0f, LOGICAL_HALF_HEIGHT - 20.0f);
    string label = "Time: ";
    if (timeOfDay < 0.25f) label += "Morning";
    else if (timeOfDay < 0.5f) label += "Afternoon";
    else if (timeOfDay < 0.75f) label += "Evening";
    else label += "Night";

    if (isRaining) label += " | Rain w/ Splashes (2000 drops) - SLOW & CONTINUOUS";

    if (isSnowing) label += " | Snow";

    label += " | Season: ";
    if (currentSeason == 0) label += "Spring";
    else if (currentSeason == 1) label += "Summer";
    else if (currentSeason == 2) label += "Autumn";
    else label += "Winter (Swingset visible)";

    // Updated label to reflect the X key's current function
    label += humansActive ? " | Humans Active" : " | Humans Removed";
    label += " | Controls: R=Rain, S=Snow, +=Faster, -=Slower, 0=Reset, X=Remove All Humans/Children, L=Hide Labels";

    for (size_t i = 0; i < label.size(); ++i) {
        glutBitmapCharacter(GLUT_BITMAP_9_BY_15, label[i]);
    }
}

// --- Update Logic Functions (FINAL RAIN FIX) ---

void updateRainAndSplashes() {
    if (!isRaining) {
        splashes.clear();
        droplets.clear();
        return;
    }

    const float LOGICAL_TOP = LOGICAL_HALF_HEIGHT;
    const float LOGICAL_BOTTOM = -LOGICAL_HALF_HEIGHT;

    // Y-RANGE FOR RESET: Use a range equivalent to the full screen height above the top
    const float RESET_Y_RANGE = LOGICAL_HALF_HEIGHT * 2;

    // Update raindrops
    for (int i = 0; i < RAIN_COUNT; ++i) {
        raindrops[i].y -= raindrops[i].speed;

        bool needsReset = false;

        // 1. Check for collision with the lower ground/park level (creates splash)
        if (raindrops[i].y < GROUND_Y_LOGICAL) {

            // --- Splash Logic (Unchanged) ---
            splashes.push_back((Splash){raindrops[i].x, raindrops[i].y, 0.0f, 5.0f, 1.0f});

            for (int j = 0; j < 5; ++j) {
                float angle = (rand() / (float)RAND_MAX) * PI;
                float speed = 0.01f + (rand() / (float)RAND_MAX) * 0.02f;

                droplets.push_back((Droplet){
                    raindrops[i].x,
                    raindrops[i].y,
                    cosf(angle) * speed * 200.0f,
                    sinf(angle) * speed * 200.0f,
                    0.5f + (rand() / (float)RAND_MAX) * 0.5f
                });
            }
            // --- End Splash Logic ---
            needsReset = true;
        }

        // 2. Check if the raindrop has fallen completely off the bottom of the viewport
        else if (raindrops[i].y < LOGICAL_BOTTOM) {
            needsReset = true;
        }

        // Apply reset if needed
        if (needsReset) {
            // FIXED RESET: Reset Y to a random position within the full screen height
            // *starting from the top edge*, ensuring vertical distribution and continuous density.
            raindrops[i].y = LOGICAL_TOP + (rand() / (float)RAND_MAX) * RESET_Y_RANGE;
            raindrops[i].x = -LOGICAL_HALF_WIDTH + (rand() / (float)RAND_MAX) * LOGICAL_WIDTH;
        }
    }

    // Update expanding ring splashes
    for (size_t i = 0; i < splashes.size(); ) {
        splashes[i].life -= 0.05f;
        splashes[i].radius += 1.5f;
        if (splashes[i].life <= 0) {
            splashes.erase(splashes.begin() + i);
        } else {
            i++;
        }
    }

    // Update vertical droplet splashes
    float gravity = 0.08f;
    for (size_t i = 0; i < droplets.size(); ) {
        droplets[i].life -= 0.02f;
        droplets[i].vy -= gravity * 0.016f * 50.0f; // Scale gravity effect per frame
        droplets[i].x += droplets[i].vx;
        droplets[i].y += droplets[i].vy;
        // Check if droplet has expired or fallen far below the screen
        if (droplets[i].life <= 0 || droplets[i].y < LOGICAL_BOTTOM) {
            droplets.erase(droplets.begin() + i);
        } else {
            i++;
        }
    }
}

void updateParticles() {
    updateRainAndSplashes();


    if (isSnowing) {
        const float LOGICAL_BOTTOM = -LOGICAL_HALF_HEIGHT;
        // Use the full height of the screen for reset range
        const float RESET_Y_RANGE = LOGICAL_HALF_HEIGHT * 2;

        for (size_t i = 0; i < snowflakes.size(); ++i) {
            if (snowflakes[i].active) {
                snowflakes[i].y -= snowflakes[i].speed;
                // Add horizontal wind/wobble
                snowflakes[i].x += sinf(glutGet(GLUT_ELAPSED_TIME) * 0.001f + i) * 0.5f;

                // Check if snowflake is below the bottom of the screen
                if (snowflakes[i].y < LOGICAL_BOTTOM) {
                    // Reset to a random position vertically distributed above the top
                    snowflakes[i].y = LOGICAL_HALF_HEIGHT + (rand() / (float)RAND_MAX) * RESET_Y_RANGE;
                    snowflakes[i].x = rand() % (int)LOGICAL_WIDTH - LOGICAL_HALF_WIDTH;
                }
            }
        }
    }
}

void updateClouds() {
    for (size_t i = 0; i < clouds.size(); ++i) {
        clouds[i].x += clouds[i].speed;
        if (clouds[i].x > LOGICAL_HALF_WIDTH + 50) {
            clouds[i].x = -LOGICAL_HALF_WIDTH - 50;
            clouds[i].y = rand() % 100 + 150;
        }
    }
}

void updateHumans() {
    // Only update walking humans if the flag is active
    if (!humansActive) return;

    // Determine the center Y for objects on the curb (where the wavy line is drawn)
    const float curb_top_y_center = ROAD_Y_CENTER_LOGICAL + ROAD_WIDTH / 2.0f + CURB_HEIGHT / 2.0f;

    for (int i = 0; i < MAX_HUMANS; ++i) {
        // Only update if the human is on screen (to allow off-screen reset)
        if (humans[i].x > -LOGICAL_WIDTH && humans[i].x < LOGICAL_WIDTH) {
            humans[i].x += humans[i].direction * 0.5f;

            // Calculate the wavy path for the human (now on the curb's line)
            float current_wave_y = ROAD_WAVE_AMPLITUDE * sinf(humans[i].x * 0.02f);


            humans[i].y = curb_top_y_center + current_wave_y + 10.0f;

            if (humans[i].x > LOGICAL_HALF_WIDTH - 50 || humans[i].x < -LOGICAL_HALF_WIDTH + 50) humans[i].direction *= -1;
        }
    }
}

void updateBirds() {
    for (int i = 0; i < MAX_BIRDS; ++i) {
        birds[i].x += birds[i].speed;
        birds[i].phase += 0.2f;

        if (birds[i].x > LOGICAL_HALF_WIDTH) {
            birds[i].x = -LOGICAL_HALF_WIDTH;
            birds[i].y = 100 + rand() % 50;
            birds[i].speed = 1.0f + (rand() % 100) / 100.0f;
        }
    }
}

void updateFerrisWheel() {
    // Only rotate if humansActive is true (since 'X' stops it)
    if (humansActive) {
        ferrisWheel.rotationAngle += ferrisWheel.rotationSpeed;
        if (ferrisWheel.rotationAngle > 360.0f) {
            ferrisWheel.rotationAngle -= 360.0f;
        }
    }

}


// --- Display Function (Main Scene Draw) ---
void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Get the base Y for objects placed on the curb/pavement
    float curb_base_y = ROAD_Y_CENTER_LOGICAL + ROAD_WIDTH / 2.0f + CURB_HEIGHT / 2.0f - 20.0f; // Adjusted for bench/can height


    drawSky();
    drawStars();
    drawSun();
    drawMoon();

    // City Skyline (Base Y = -150)
    drawSimpleBuilding(-LOGICAL_HALF_WIDTH + 50, PARK_BASE_Y, 80, 100, 0.25f, 0.25f, 0.3f);
    drawTallBuilding(-LOGICAL_HALF_WIDTH + 150, PARK_BASE_Y, 40, 200, 0.0f, 0.0f, 0.0f);
    drawSimpleBuilding(-LOGICAL_HALF_WIDTH + 250, PARK_BASE_Y, 80, 150, 0.96f, 0.96f, 0.86f);
    float darkGreyR = 0.3f; float darkGreyG = 0.3f; float darkGreyB = 0.3f;
    drawTallBuilding(-50, PARK_BASE_Y, 40, 150, darkGreyR, darkGreyG, darkGreyB);
    drawTallBuilding(50, PARK_BASE_Y, 60, 180, darkGreyR, darkGreyG, darkGreyB);
    drawSimpleBuilding(150, PARK_BASE_Y, 60, 120, 0.96f, 0.96f, 0.86f);
    drawTallBuilding(LOGICAL_HALF_WIDTH - 250, PARK_BASE_Y, 40, 250, darkGreyR, darkGreyG, darkGreyB);
    drawSimpleBuilding(LOGICAL_HALF_WIDTH - 180, PARK_BASE_Y, 70, 90, 0.7f, 0.3f, 0.3f);

    drawGroundAndRoad(); // Draws the main grassy area (PARK_BASE_Y to -300)

    drawRoadBase();      // Draws the asphalt road surface below the curb


    // ==========================================================
    // LAYER 3: CURB/PAVEMENT & ROADSIDE OBJECTS (Intermediate Depth)
    // ==========================================================
    drawRoadsideCurb(); // Draws the curb/pavement on top of the road base

    // Roadside Bench 1 (Original, no sitting humans here)
    float bench1_x = -450.0f;
    drawBench(bench1_x, curb_base_y);

    // Roadside Trash Cans placed ON the curb
    drawTrashCan(-350, curb_base_y, false);
    drawTrashCan(350, curb_base_y, false);



    drawRoadMarkings();

    drawFerrisWheel(ferrisWheel);

    // ==========================================================
    // LAYER 5: PARK ITEMS (BACKGROUND)
    // ==========================================================

    drawFence();
    const float BIKE_RACK_X = 400.0f;
    const float BIKE_RACK_Y = PARK_BASE_Y;

    drawBikeRack(BIKE_RACK_X, BIKE_RACK_Y);
    drawBicycle(BIKE_RACK_X - 15.0f, BIKE_RACK_Y, 0.7f); // First Bicycle
    drawBicycle(BIKE_RACK_X + 15.0f, BIKE_RACK_Y, 0.7f); // Second Bicycle

    // Draw Bushes and Flower Beds along the fence line (closer to the curb/road)
    drawBush(-400, PARK_BASE_Y, 0.6f);
    drawBush(-300, PARK_BASE_Y, 0.8f);
    drawBush(400, PARK_BASE_Y, 0.7f);
    drawFlowerBed(-200, PARK_BASE_Y, 10);
    drawFlowerBed(100, PARK_BASE_Y, 10);
    drawFlowerBed(300, PARK_BASE_Y, 10);
    // --- END LANDSCAPING ---

    // Lampposts placed at PARK BASE Y (-150)
    drawLamppost(-150, PARK_BASE_Y);
    drawLamppost(150, PARK_BASE_Y);
    drawLamppost(0, PARK_BASE_Y);

    // Draw trees (Base at Y=-150)
    drawPineTree(-LOGICAL_HALF_WIDTH + 350, PARK_BASE_Y, 0.8f);
    drawPineTree(20, PARK_BASE_Y, 0.6f);
    drawPineTree(-LOGICAL_HALF_WIDTH + 300, PARK_BASE_Y, 1.0f);
    drawPineTree(-LOGICAL_HALF_WIDTH + 200, PARK_BASE_Y, 0.9f);
    drawPineTree(-100, PARK_BASE_Y, 0.7f);
    drawPineTree(350, PARK_BASE_Y, 0.8f);
    drawPineTree(LOGICAL_HALF_WIDTH - 100, PARK_BASE_Y, 1.1f);

    drawSmallTree(-450, PARK_BASE_Y, 0.8f);
    drawSmallTree(-380, PARK_BASE_Y, 0.7f);
    drawSmallTree(-280, PARK_BASE_Y, 0.6f);
    drawSmallTree(-180, PARK_BASE_Y, 0.7f);
    drawSmallTree(-60, PARK_BASE_Y, 0.6f);
    drawSmallTree(10, PARK_BASE_Y, 0.8f);
    drawSmallTree(110, PARK_BASE_Y, 0.9f);
    drawSmallTree(170, PARK_BASE_Y, 0.6f);
    drawSmallTree(280, PARK_BASE_Y, 0.7f);
    drawSmallTree(330, PARK_BASE_Y, 0.9f);
    drawSmallTree(380, PARK_BASE_Y, 0.6f);
    drawSmallTree(480, PARK_BASE_Y, 0.7f);

    // Draw deeper bushes
    drawBush(-450, PARK_BASE_Y - 30, 1.5f);
    drawBush(-280, PARK_BASE_Y - 30, 1.0f);
    drawBush(-10, PARK_BASE_Y - 30, 1.2f);
    drawBush(180, PARK_BASE_Y - 30, 0.9f);
    drawBush(400, PARK_BASE_Y - 30, 1.1f);

    // Draw Swingset structure (always visible, children/ropes toggled inside)
    drawSwingset(-500.0f, PARK_BASE_Y, 1.0f);

    // Draw Park Bench 1 (Always draw structure)
    drawBench(-75.0f, PARK_BASE_Y);

    // Draw Park Bench 2 (Always draw structure)
    float park_bench_2_x = 200.0f;
    drawBench(park_bench_2_x, PARK_BASE_Y);

    drawSlide(-320, PARK_BASE_Y, 1.2f);

    // Deeper flower beds
    drawFlowerBed(-350, PARK_BASE_Y - 20, 15);
    drawFlowerBed(-100, PARK_BASE_Y - 20, 20);
    drawFlowerBed(100, PARK_BASE_Y - 20, 15);
    drawFlowerBed(300, PARK_BASE_Y - 20, 10);


    // Draw clouds and birds
    for (size_t i = 0; i < clouds.size(); ++i) {
        drawCloud(clouds[i], isRaining || isSnowing);
    }

    for (int i = 0; i < MAX_BIRDS; ++i) {
        drawBird(birds[i]);
    }

    // ==========================================================
    // LAYER 6: HUMANS/CHILDREN (RENDERED LAST/ON TOP)
    // ==========================================================

    // Draw sitting humans on bench 2 (only if active)
    drawSittingHuman(park_bench_2_x + 20.0f, PARK_BASE_Y + 20.0f, 'M');
    drawSittingHuman(park_bench_2_x + 60.0f, PARK_BASE_Y + 20.0f, 'F');

    // Draw walking humans (Only if they are on screen and active)
    for (int i = 0; i < MAX_HUMANS; ++i) {
         if (humans[i].x > -LOGICAL_WIDTH && humans[i].x < LOGICAL_WIDTH) {
            drawHuman(humans[i]);
        }
    }

    // ==========================================================
    // LAYER 7: WEATHER EFFECTS (Very Top Layer)
    // ==========================================================
    if (isRaining) drawRain();
    if (isSnowing) drawSnow();

    glDisable(GL_BLEND);

    drawLabels();

    glutSwapBuffers();
}


// --- GLUT Callback Functions (Unchanged) ---

void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-LOGICAL_HALF_WIDTH, LOGICAL_HALF_WIDTH, -LOGICAL_HALF_HEIGHT, LOGICAL_HALF_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
}

void initGL() {
    glEnable(GL_POINT_SMOOTH);
    glEnable(GL_LINE_SMOOTH);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    srand(time(NULL));
    initClouds();
    initParticles();
    initBirds();
    initHumans();
    initFerrisWheel();
}

void mouse(int button, int state, int x, int y) {
    if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN) {
        currentSeason = (currentSeason + 1) % 4;
        glutPostRedisplay();
    }
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case 'r': case 'R':
            isRaining = !isRaining;
            isSnowing = false;
            break;
        case 's': case 'S':
            isSnowing = !isSnowing;
            isRaining = false;
            break;
        case '+':
            timeSpeed *= 1.5f;
            break;
        case '-':
            timeSpeed /= 1.5f;
            break;
        case '0':
            timeOfDay = 0.0f;
            timeSpeed = 0.001f;
            isRaining = false;
            isSnowing = false;
            ferrisWheel.rotationSpeed = 0.5f; // Re-enable Ferris Wheel rotation
            humansActive = true; // Re-enable humans/children
            initHumans(); // Reset walking humans to start position
            break;
        case 'x': case 'X':
            // NEW FEATURE: Remove all humans and children, stop Ferris Wheel
            for (int i = 0; i < MAX_HUMANS; ++i) {
                humans[i].x = -LOGICAL_WIDTH * 2; // Move walking humans far off screen
            }
            ferrisWheel.rotationSpeed = 0.0f; // Stop Ferris Wheel rotation
            humansActive = false; // Disable drawing of swinging/sitting children
            break;
        case 'l': case 'L':
            showLabels = !showLabels;
            break;
        case 27: // ESC key
            exit(0);
            break;
    }
    glutPostRedisplay();
}

void update(int value) {
    timeOfDay += timeSpeed;
    if (timeOfDay > 1.0f) timeOfDay -= 1.0f;

    updateParticles();
    updateClouds();
    updateHumans();
    updateBirds();
    updateFerrisWheel();

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// --- Main Function (Unchanged) ---

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(winW, winH);
    glutCreateWindow("Enhanced 2D Park with Embedded Dustbin");
    initGL();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(0, update, 0);

    glutMainLoop();
    return 0;
}
