#include <GL/freeglut.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <cstdio>
#include <cmath>
#include <cstdlib>

int windowWidth = 1024;
int windowHeight = 768;

float camAngleX = 30.0f;
float camAngleY = -50.0f;
float camDistance = 22.0f;

float light1Pos[4] = { -6.0f, 4.0f, 6.0f, 1.0f };
float light1Amb[4] = { 0.15f, 0.15f, 0.15f, 1.0f };
float light1Diff[4] = { 1.0f, 0.85f, 0.6f, 1.0f };
float light1Spec[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
bool light1On = true;

float light2Pos[4] = { 6.0f, 3.0f, 5.0f, 1.0f };
float light2Amb[4] = { 0.1f, 0.1f, 0.15f, 1.0f };
float light2Diff[4] = { 0.5f, 0.7f, 1.0f, 1.0f };
float light2Spec[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
bool light2On = true;

float carPosX = -14.0f;
float carMaxSpeed = 0.05f;
bool carMoving = true;

int lightPhase = 0;
int lightTimer = 0;
int phaseDuration[4] = { 300, 40, 200, 40 };

bool showWireframe = false;
bool showAxes = true;

GLuint texAsphalt = 0, texCarBody = 0, texGrass = 0, texSidewalk = 0, texZebra = 0;

GLuint generateTexture(int width, int height, int type) {
    unsigned char* data = new unsigned char[width * height * 3];
    srand(12345 + type);
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++) {
            int idx = (y * width + x) * 3;
            float u = (float)x / width, v = (float)y / height;
            int noise;
            switch (type) {
            case 0:
                noise = (rand() % 30) - 15;
                data[idx] = (unsigned char)(70 + noise); data[idx + 1] = (unsigned char)(70 + noise); data[idx + 2] = (unsigned char)(75 + noise);
                break;
            case 1: {
                float r = 180 + (int)(50 * sinf(u * 25.0f) * cosf(v * 20.0f));
                if (r > 255) r = 255;
                data[idx] = (unsigned char)r; data[idx + 1] = (unsigned char)(20 + 20 * sinf(u * 8.0f)); data[idx + 2] = (unsigned char)(25 + 20 * cosf(v * 8.0f));
                float dx = (u < 0.1f) ? (0.1f - u) / 0.1f : (u > 0.9f) ? (u - 0.9f) / 0.1f : 0.0f;
                float dy = (v < 0.1f) ? (0.1f - v) / 0.1f : (v > 0.9f) ? (v - 0.9f) / 0.1f : 0.0f;
                float edge = (dx > dy) ? dx : dy;
                if (edge > 0.0f) { data[idx] = (unsigned char)(data[idx] * (1.0f - edge * 0.4f)); data[idx + 1] = (unsigned char)(data[idx + 1] * (1.0f - edge * 0.4f)); data[idx + 2] = (unsigned char)(data[idx + 2] * (1.0f - edge * 0.4f)); }
                break;
            }
            case 3:
                noise = (rand() % 50) - 25;
                data[idx] = (unsigned char)(60 + noise); data[idx + 1] = (unsigned char)(130 + noise); data[idx + 2] = (unsigned char)(30 + noise / 2);
                break;
            case 4:
                noise = (rand() % 20) - 10;
                data[idx] = (unsigned char)(160 + noise); data[idx + 1] = (unsigned char)(155 + noise); data[idx + 2] = (unsigned char)(145 + noise);
                break;
            case 5: {
                float stripeV = v * 12.0f;
                int si = (int)stripeV;
                bool isWhite = (si % 2 == 0);
                if (isWhite && (stripeV - si) < 0.45f) { data[idx] = 200; data[idx + 1] = 200; data[idx + 2] = 200; }
                else { data[idx] = 70; data[idx + 1] = 70; data[idx + 2] = 75; }
                break;
            }
            default: data[idx] = 128; data[idx + 1] = 128; data[idx + 2] = 128; break;
            }
        }
    GLuint texId;
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    delete[] data;
    return texId;
}

void initOpenGL() {
    glClearColor(0.3f, 0.4f, 0.6f, 1.0f);
    glEnable(GL_DEPTH_TEST); glEnable(GL_NORMALIZE); glEnable(GL_TEXTURE_2D); glShadeModel(GL_SMOOTH);
    texAsphalt = generateTexture(256, 256, 0);
    texCarBody = generateTexture(256, 256, 1);
    texGrass = generateTexture(256, 256, 3);
    texSidewalk = generateTexture(256, 256, 4);
    texZebra = generateTexture(256, 256, 5);
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_LIGHT1);
    GLfloat matAmb[] = { 0.2f, 0.2f, 0.2f, 1.0f }, matDiff[] = { 0.8f, 0.8f, 0.8f, 1.0f }, matSpec[] = { 1.0f, 1.0f, 1.0f, 1.0f }, matShin[] = { 32.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT, matAmb); glMaterialfv(GL_FRONT, GL_DIFFUSE, matDiff);
    glMaterialfv(GL_FRONT, GL_SPECULAR, matSpec); glMaterialfv(GL_FRONT, GL_SHININESS, matShin);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE); glEnable(GL_COLOR_MATERIAL);
}

void drawTQ(float x1, float y1, float x2, float y2, float tx1, float ty1, float tx2, float ty2, float z, float nx, float ny, float nz) {
    glNormal3f(nx, ny, nz);
    glTexCoord2f(tx1, ty1); glVertex3f(x1, y1, z);
    glTexCoord2f(tx2, ty1); glVertex3f(x2, y1, z);
    glTexCoord2f(tx2, ty2); glVertex3f(x2, y2, z);
    glTexCoord2f(tx1, ty2); glVertex3f(x1, y2, z);
}

void drawRoad() {
    float WS = 16.0f, HW = 2.5f, SW = 0.8f, Z = 0.0f;
    float cl = -2.0f, cr = -0.3f; // crossing left/right

    glBindTexture(GL_TEXTURE_2D, texGrass);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glColor3f(1, 1, 1);
    glBegin(GL_QUADS); drawTQ(-WS, -WS, WS, WS, 0, 0, 6, 6, Z - 0.15f, 0, 0, 1); glEnd();

    // Asfalt: lewy odcinek (od -WS do cl), prawy (od cr do WS)
    glBindTexture(GL_TEXTURE_2D, texAsphalt);
    glBegin(GL_QUADS);
    drawTQ(-WS, -HW, cl, HW, 0, 0, 3, 1, Z, 0, 0, 1);
    drawTQ(cr, -HW, WS, HW, 0, 0, 4, 1, Z, 0, 0, 1);
    glEnd();

    // Zebra na odcinku [cl, cr]
    glBindTexture(GL_TEXTURE_2D, texZebra);
    glBegin(GL_QUADS);
    drawTQ(cl, -HW, cr, HW, 0, 0, 1, 3, Z + 0.01f, 0, 0, 1);
    glEnd();

    glDisable(GL_TEXTURE_2D);
    glColor3f(0.95f, 0.95f, 0.95f);
    for (float x = -WS + 0.5f; x < WS; x += 1.5f) {
        if (x > cl - 0.3f && x < cr + 0.3f) continue;
        glBegin(GL_QUADS);
        glNormal3f(0, 0, 1);
        glVertex3f(x, -0.08f, Z + 0.02f); glVertex3f(x + 0.8f, -0.08f, Z + 0.02f);
        glVertex3f(x + 0.8f, 0.08f, Z + 0.02f); glVertex3f(x, 0.08f, Z + 0.02f);
        glEnd();
    }
    // Linia zatrzymania (czerwona dla oznaczenia na mapie, biala wizualnie) - przy x=-2.5
    glColor3f(1.0f, 1.0f, 1.0f);
    float sX = -2.5f;
    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);
    glVertex3f(sX, -HW + 0.2f, Z + 0.02f); glVertex3f(sX + 0.1f, -HW + 0.2f, Z + 0.02f);
    glVertex3f(sX + 0.1f, HW - 0.2f, Z + 0.02f); glVertex3f(sX, HW - 0.2f, Z + 0.02f);
    glEnd();

    glBindTexture(GL_TEXTURE_2D, texSidewalk);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glColor3f(1, 1, 1);
    glBegin(GL_QUADS);
    drawTQ(-WS, HW, WS, HW + SW, 0, 0, 8, 0.3f, Z, 0, 0, 1);
    drawTQ(-WS, -HW - SW, WS, -HW, 0, 0, 8, 0.3f, Z, 0, 0, 1);
    glEnd();
    glEnable(GL_TEXTURE_2D);
}

void drawPedLight(float cx, float cy, bool fY) {
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.3f, 0.3f, 0.3f);
    float pw = 0.1f, ph = 2.8f;
    glBegin(GL_QUADS);
    glNormal3f(0, -1, 0); glVertex3f(cx - pw, cy - pw, 0); glVertex3f(cx + pw, cy - pw, 0); glVertex3f(cx + pw, cy - pw, ph); glVertex3f(cx - pw, cy - pw, ph);
    glNormal3f(0, 1, 0); glVertex3f(cx - pw, cy + pw, 0); glVertex3f(cx + pw, cy + pw, 0); glVertex3f(cx + pw, cy + pw, ph); glVertex3f(cx - pw, cy + pw, ph);
    glNormal3f(-1, 0, 0); glVertex3f(cx - pw, cy - pw, 0); glVertex3f(cx - pw, cy + pw, 0); glVertex3f(cx - pw, cy + pw, ph); glVertex3f(cx - pw, cy - pw, ph);
    glNormal3f(1, 0, 0); glVertex3f(cx + pw, cy - pw, 0); glVertex3f(cx + pw, cy + pw, 0); glVertex3f(cx + pw, cy + pw, ph); glVertex3f(cx + pw, cy - pw, ph);
    glEnd();

    float bw = 0.35f, bh = 0.9f, bz = ph;
    glColor3f(0.18f, 0.18f, 0.18f);
    glBegin(GL_QUADS);
    glNormal3f(-1, 0, 0); glVertex3f(cx - bw, cy - bw, bz); glVertex3f(cx - bw, cy + bw, bz); glVertex3f(cx - bw, cy + bw, bz + bh); glVertex3f(cx - bw, cy - bw, bz + bh);
    glNormal3f(1, 0, 0); glVertex3f(cx + bw, cy - bw, bz); glVertex3f(cx + bw, cy + bw, bz); glVertex3f(cx + bw, cy + bw, bz + bh); glVertex3f(cx + bw, cy - bw, bz + bh);
    glNormal3f(0, 0, 1); glVertex3f(cx - bw, cy - bw, bz + bh); glVertex3f(cx + bw, cy - bw, bz + bh); glVertex3f(cx + bw, cy + bw, bz + bh); glVertex3f(cx - bw, cy + bw, bz + bh);
    glNormal3f(0, 0, -1); glVertex3f(cx - bw, cy - bw, bz); glVertex3f(cx + bw, cy - bw, bz); glVertex3f(cx + bw, cy + bw, bz); glVertex3f(cx - bw, cy + bw, bz);
    glNormal3f(0, fY ? 1 : -1, 0); glVertex3f(cx - bw, cy + (fY ? bw : -bw), bz); glVertex3f(cx + bw, cy + (fY ? bw : -bw), bz); glVertex3f(cx + bw, cy + (fY ? bw : -bw), bz + bh); glVertex3f(cx - bw, cy + (fY ? bw : -bw), bz + bh);
    glEnd();

    float sn = fY ? 1.0f : -1.0f, lfy = cy + sn * bw;
    glColor3f(0.18f, 0.18f, 0.18f);
    glBegin(GL_QUADS);
    glNormal3f(0, sn, 0); glVertex3f(cx - bw, lfy, bz); glVertex3f(cx + bw, lfy, bz); glVertex3f(cx + bw, lfy, bz + bh); glVertex3f(cx - bw, lfy, bz + bh);
    glEnd();

    bool pcg = (lightPhase == 2 || lightPhase == 3);
    float lz[2] = { bz + bh * 0.7f, bz + bh * 0.3f };
    bool lo[2] = { !pcg, pcg };
    float clr[2][3] = { {1,0,0}, {0,1,0} };
    float rad = 0.18f;
    for (int i = 0; i < 2; i++) {
        glColor3f(lo[i] ? clr[i][0] : 0.12f, lo[i] ? clr[i][1] : 0.12f, lo[i] ? clr[i][2] : 0.12f);
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0, sn, 0); glVertex3f(cx, lfy, lz[i]);
        for (int j = 0; j <= 20; j++) { float a = 2.0f * 3.14159f * j / 20; glVertex3f(cx + rad * cosf(a), lfy, lz[i] + rad * sinf(a)); }
        glEnd();
    }
    glEnable(GL_TEXTURE_2D);
}

void drawCarLight(float cx, float cy) {
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.3f, 0.3f, 0.3f);
    float pw = 0.12f, ph = 3.8f;
    glBegin(GL_QUADS);
    glNormal3f(0, -1, 0); glVertex3f(cx - pw, cy - pw, 0); glVertex3f(cx + pw, cy - pw, 0); glVertex3f(cx + pw, cy - pw, ph); glVertex3f(cx - pw, cy - pw, ph);
    glNormal3f(0, 1, 0); glVertex3f(cx - pw, cy + pw, 0); glVertex3f(cx + pw, cy + pw, 0); glVertex3f(cx + pw, cy + pw, ph); glVertex3f(cx - pw, cy + pw, ph);
    glNormal3f(-1, 0, 0); glVertex3f(cx - pw, cy - pw, 0); glVertex3f(cx - pw, cy + pw, 0); glVertex3f(cx - pw, cy + pw, ph); glVertex3f(cx - pw, cy - pw, ph);
    glNormal3f(1, 0, 0); glVertex3f(cx + pw, cy - pw, 0); glVertex3f(cx + pw, cy + pw, 0); glVertex3f(cx + pw, cy + pw, ph); glVertex3f(cx + pw, cy - pw, ph);
    glEnd();

    float bw = 0.5f, bh = 1.6f, bz = ph;
    glColor3f(0.18f, 0.18f, 0.18f);
    glBegin(GL_QUADS);
    glNormal3f(0, -1, 0); glVertex3f(cx - bw, cy - bw, bz); glVertex3f(cx + bw, cy - bw, bz); glVertex3f(cx + bw, cy - bw, bz + bh); glVertex3f(cx - bw, cy - bw, bz + bh);
    glNormal3f(0, 1, 0); glVertex3f(cx - bw, cy + bw, bz); glVertex3f(cx + bw, cy + bw, bz); glVertex3f(cx + bw, cy + bw, bz + bh); glVertex3f(cx - bw, cy + bw, bz + bh);
    glNormal3f(0, 0, 1); glVertex3f(cx - bw, cy - bw, bz + bh); glVertex3f(cx + bw, cy - bw, bz + bh); glVertex3f(cx + bw, cy + bw, bz + bh); glVertex3f(cx - bw, cy + bw, bz + bh);
    glNormal3f(0, 0, -1); glVertex3f(cx - bw, cy - bw, bz); glVertex3f(cx + bw, cy - bw, bz); glVertex3f(cx + bw, cy + bw, bz); glVertex3f(cx - bw, cy + bw, bz);
    glNormal3f(1, 0, 0); glVertex3f(cx + bw, cy - bw, bz); glVertex3f(cx + bw, cy + bw, bz); glVertex3f(cx + bw, cy + bw, bz + bh); glVertex3f(cx + bw, cy - bw, bz + bh);
    glEnd();

    float lfx = cx - bw;
    glColor3f(0.18f, 0.18f, 0.18f);
    glBegin(GL_QUADS);
    glNormal3f(-1, 0, 0); glVertex3f(lfx, cy - bw, bz); glVertex3f(lfx, cy + bw, bz); glVertex3f(lfx, cy + bw, bz + bh); glVertex3f(lfx, cy - bw, bz + bh);
    glEnd();

    float lz[3] = { bz + bh * 0.78f, bz + bh * 0.5f, bz + bh * 0.22f };
    bool lo[3] = { false, false, false };
    if (lightPhase == 0) lo[2] = true;
    else if (lightPhase == 1) lo[1] = true;
    else if (lightPhase == 2) lo[0] = true;
    else if (lightPhase == 3) { lo[0] = true; lo[1] = true; }

    float clr[3][3] = { {1,0,0}, {1,1,0}, {0,1,0} };
    float rad = 0.25f;
    float protrude = 0.06f; // wysuniecie swiatel do przodu
    float borderSize = 0.04f;
    for (int i = 0; i < 3; i++) {
        float px = lfx - protrude; // przesuniete w kierunku normalnej (-X)
        // Czarna obwodka (rysowana pierwsza - pod spodem)
        glColor3f(0.1f, 0.1f, 0.1f);
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(-1, 0, 0); glVertex3f(px, cy, lz[i]);
        for (int j = 0; j <= 20; j++) { float a = 2.0f * 3.14159f * j / 20; glVertex3f(px, cy + (rad + borderSize) * cosf(a), lz[i] + (rad + borderSize) * sinf(a)); }
        glEnd();
        // Swiatlo wlasciwe (kolorowe, mniejsze - rysowane na wierzchu)
        glColor3f(lo[i] ? clr[i][0] : 0.12f, lo[i] ? clr[i][1] : 0.12f, lo[i] ? clr[i][2] : 0.12f);
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(-1, 0, 0); glVertex3f(px, cy, lz[i]);
        for (int j = 0; j <= 20; j++) { float a = 2.0f * 3.14159f * j / 20; glVertex3f(px, cy + rad * cosf(a), lz[i] + rad * sinf(a)); }
        glEnd();
    }
    glEnable(GL_TEXTURE_2D);
}

void drawCar(float cx) {
    glPushMatrix();
    glTranslatef(cx, 0.0f, 0.2f);
    glRotatef(-90.0f, 0.0f, 0.0f, 1.0f);
    float cW = 1.4f, cL = 2.8f, cH = 0.5f, cbH = 0.7f;

    glBindTexture(GL_TEXTURE_2D, texCarBody);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glColor3f(1, 1, 1);
    glBegin(GL_QUADS);
    glNormal3f(0, 0, -1); glTexCoord2f(0, 0); glVertex3f(-cW / 2, -cL / 2, 0); glTexCoord2f(1, 0); glVertex3f(cW / 2, -cL / 2, 0); glTexCoord2f(1, 1); glVertex3f(cW / 2, cL / 2, 0); glTexCoord2f(0, 1); glVertex3f(-cW / 2, cL / 2, 0);
    glNormal3f(0, 0, 1); glTexCoord2f(0, 0); glVertex3f(-cW / 2, -cL / 2, cH); glTexCoord2f(1, 0); glVertex3f(cW / 2, -cL / 2, cH); glTexCoord2f(1, 1); glVertex3f(cW / 2, cL / 2, cH); glTexCoord2f(0, 1); glVertex3f(-cW / 2, cL / 2, cH);
    glNormal3f(0, 1, 0); glTexCoord2f(0, 0); glVertex3f(-cW / 2, cL / 2, 0); glTexCoord2f(1, 0); glVertex3f(cW / 2, cL / 2, 0); glTexCoord2f(1, 1); glVertex3f(cW / 2, cL / 2, cH); glTexCoord2f(0, 1); glVertex3f(-cW / 2, cL / 2, cH);
    glNormal3f(0, -1, 0); glTexCoord2f(0, 0); glVertex3f(-cW / 2, -cL / 2, 0); glTexCoord2f(1, 0); glVertex3f(cW / 2, -cL / 2, 0); glTexCoord2f(1, 1); glVertex3f(cW / 2, -cL / 2, cH); glTexCoord2f(0, 1); glVertex3f(-cW / 2, -cL / 2, cH);
    glNormal3f(-1, 0, 0); glTexCoord2f(0, 0); glVertex3f(-cW / 2, -cL / 2, 0); glTexCoord2f(1, 0); glVertex3f(-cW / 2, cL / 2, 0); glTexCoord2f(1, 1); glVertex3f(-cW / 2, cL / 2, cH); glTexCoord2f(0, 1); glVertex3f(-cW / 2, -cL / 2, cH);
    glNormal3f(1, 0, 0); glTexCoord2f(0, 0); glVertex3f(cW / 2, -cL / 2, 0); glTexCoord2f(1, 0); glVertex3f(cW / 2, cL / 2, 0); glTexCoord2f(1, 1); glVertex3f(cW / 2, cL / 2, cH); glTexCoord2f(0, 1); glVertex3f(cW / 2, -cL / 2, cH);
    glEnd();

    float cw = cW * 0.75f, cl = cL * 0.45f;
    glDisable(GL_TEXTURE_2D);
    glColor4f(0.3f, 0.5f, 0.9f, 0.65f);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE);
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0); glVertex3f(-cw / 2, cl / 2, cH); glVertex3f(cw / 2, cl / 2, cH); glVertex3f(cw / 2, cl / 2, cH + cbH); glVertex3f(-cw / 2, cl / 2, cH + cbH);
    glNormal3f(0, -1, 0); glVertex3f(-cw / 2, -cl / 2, cH); glVertex3f(cw / 2, -cl / 2, cH); glVertex3f(cw / 2, -cl / 2, cH + cbH); glVertex3f(-cw / 2, -cl / 2, cH + cbH);
    glNormal3f(-1, 0, 0); glVertex3f(-cw / 2, -cl / 2, cH); glVertex3f(-cw / 2, cl / 2, cH); glVertex3f(-cw / 2, cl / 2, cH + cbH); glVertex3f(-cw / 2, -cl / 2, cH + cbH);
    glNormal3f(1, 0, 0); glVertex3f(cw / 2, -cl / 2, cH); glVertex3f(cw / 2, cl / 2, cH); glVertex3f(cw / 2, cl / 2, cH + cbH); glVertex3f(cw / 2, -cl / 2, cH + cbH);
    glNormal3f(0, 0, 1); glVertex3f(-cw / 2, -cl / 2, cH + cbH); glVertex3f(cw / 2, -cl / 2, cH + cbH); glVertex3f(cw / 2, cl / 2, cH + cbH); glVertex3f(-cw / 2, cl / 2, cH + cbH);
    glEnd();
    glDepthMask(GL_TRUE); glDisable(GL_BLEND); glEnable(GL_TEXTURE_2D);

    glDisable(GL_TEXTURE_2D);
    float wr = 0.25f, ww = 0.12f;
    float wy[2] = { -cL / 2 + 0.35f, cL / 2 - 0.35f };
    for (int side = 0; side < 2; side++) {
        float sx = (side == 0) ? (-cW / 2 - ww) : (cW / 2 + ww);
        for (int w = 0; w < 2; w++) {
            float wy2 = wy[w];
            glColor3f(0.08f, 0.08f, 0.08f);
            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= 16; i++) { float a = 2.0f * 3.14159f * i / 16; float c = cosf(a), s = sinf(a); glVertex3f(sx, wy2 + wr * c, wr * s); glVertex3f(sx + ww * 0.4f, wy2 + wr * c, wr * s); }
            glEnd();
            glColor3f(0.45f, 0.45f, 0.45f);
            glBegin(GL_TRIANGLE_FAN); glVertex3f(sx + ww * 0.4f, wy2, 0);
            for (int i = 0; i <= 16; i++) { float a = 2.0f * 3.14159f * i / 16; glVertex3f(sx + ww * 0.4f, wy2 + wr * 0.5f * cosf(a), wr * 0.5f * sinf(a)); }
            glEnd();
            glBegin(GL_TRIANGLE_FAN); glVertex3f(sx, wy2, 0);
            for (int i = 0; i <= 16; i++) { float a = 2.0f * 3.14159f * i / 16; glVertex3f(sx, wy2 + wr * 0.5f * cosf(a), wr * 0.5f * sinf(a)); }
            glEnd();
        }
    }
    glEnable(GL_TEXTURE_2D);
    glPopMatrix();
}

void drawAxes() {
    glDisable(GL_TEXTURE_2D); glDisable(GL_LIGHTING);
    glBegin(GL_LINES);
    glColor3f(1, 0, 0); glVertex3f(0, 0, 0); glVertex3f(15, 0, 0);
    glColor3f(0, 1, 0); glVertex3f(0, 0, 0); glVertex3f(0, 15, 0);
    glColor3f(0, 0, 1); glVertex3f(0, 0, 0); glVertex3f(0, 0, 15);
    glEnd();
    glEnable(GL_LIGHTING); glEnable(GL_TEXTURE_2D);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    float rx = camAngleX * 3.14159f / 180.0f, ry = camAngleY * 3.14159f / 180.0f;
    float cx = camDistance * cosf(rx) * sinf(ry), cy = camDistance * cosf(rx) * cosf(ry), cz = camDistance * sinf(rx);
    gluLookAt(cx, cy, cz, 0, 0, 0, 0, 0, 1);

    if (light1On) glEnable(GL_LIGHT0); else glDisable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_POSITION, light1Pos); glLightfv(GL_LIGHT0, GL_AMBIENT, light1Amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light1Diff); glLightfv(GL_LIGHT0, GL_SPECULAR, light1Spec);
    if (light2On) glEnable(GL_LIGHT1); else glDisable(GL_LIGHT1);
    glLightfv(GL_LIGHT1, GL_POSITION, light2Pos); glLightfv(GL_LIGHT1, GL_AMBIENT, light2Amb);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light2Diff); glLightfv(GL_LIGHT1, GL_SPECULAR, light2Spec);

    if (showAxes) drawAxes();
    drawRoad();
    drawPedLight(-1.2f, 3.0f, false);
    drawPedLight(-1.2f, -3.0f, true);
    drawCarLight(-4.5f, 3.3f);
    drawCar(carPosX);

    glDisable(GL_TEXTURE_2D); glDisable(GL_LIGHTING);
    if (light1On) { glColor3f(1.0f, 0.85f, 0.6f); glPushMatrix(); glTranslatef(light1Pos[0], light1Pos[1], light1Pos[2]); glutSolidSphere(0.3f, 12, 12); glPopMatrix(); }
    if (light2On) { glColor3f(0.5f, 0.7f, 1.0f); glPushMatrix(); glTranslatef(light2Pos[0], light2Pos[1], light2Pos[2]); glutSolidSphere(0.3f, 12, 12); glPopMatrix(); }
    glEnable(GL_LIGHTING); glEnable(GL_TEXTURE_2D);
    glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
    case 'w': case 'W': camAngleX += 3.0f; if (camAngleX > 89.0f) camAngleX = 89.0f; break;
    case 's': case 'S': camAngleX -= 3.0f; if (camAngleX < -89.0f) camAngleX = -89.0f; break;
    case 'a': case 'A': camAngleY -= 3.0f; break;
    case 'd': case 'D': camAngleY += 3.0f; break;
    case '+': case '=': camDistance -= 0.5f; if (camDistance < 3.0f) camDistance = 3.0f; break;
    case '-': case '_': camDistance += 0.5f; if (camDistance > 80.0f) camDistance = 80.0f; break;
    case 'q': case 'Q': light1Pos[0] -= 0.5f; break;
    case 'e': case 'E': light1Pos[0] += 0.5f; break;
    case '1': light1Pos[1] -= 0.5f; break;
    case '2': light1Pos[1] += 0.5f; break;
    case '3': light1Pos[2] -= 0.5f; break;
    case '4': light1Pos[2] += 0.5f; break;
    case '5': light1On = !light1On; break;
    case '6': { static float cl[][3] = { {1,0.85,0.6},{1,0.2,0.2},{0.2,1,0.2},{0.2,0.2,1},{1,1,1} }; static int ci = 0; ci = (ci + 1) % 5; light1Diff[0] = cl[ci][0]; light1Diff[1] = cl[ci][1]; light1Diff[2] = cl[ci][2]; break; }
    case 'r': case 'R': light2Pos[0] -= 0.5f; break;
    case 't': case 'T': light2Pos[0] += 0.5f; break;
    case '7': light2Pos[1] -= 0.5f; break;
    case '8': light2Pos[1] += 0.5f; break;
    case '9': light2Pos[2] -= 0.5f; break;
    case '0': light2Pos[2] += 0.5f; break;
    case 'i': case 'I': light2On = !light2On; break;
    case 'o': case 'O': { static float cl2[][3] = { {0.5,0.7,1.0},{1,0.2,0.2},{0.2,1,0.2},{0.2,0.2,1},{1,1,1} }; static int ci2 = 0; ci2 = (ci2 + 1) % 5; light2Diff[0] = cl2[ci2][0]; light2Diff[1] = cl2[ci2][1]; light2Diff[2] = cl2[ci2][2]; break; }
    case ' ': carMoving = !carMoving; break;
    case 'f': case 'F': carMaxSpeed += 0.01f; if (carMaxSpeed > 0.15f) carMaxSpeed = 0.15f; break;
    case 'g': case 'G': carMaxSpeed -= 0.01f; if (carMaxSpeed < 0.01f) carMaxSpeed = 0.01f; break;
    case 'x': case 'X': showAxes = !showAxes; break;
    case 'z': case 'Z': showWireframe = !showWireframe; glPolygonMode(GL_FRONT_AND_BACK, showWireframe ? GL_LINE : GL_FILL); break;
    case 'h': case 'H':
        printf("\n===== POMOC =====\nKAMERA: W/S A/D +/- (strzalki)\nSWIATLO1: Q/E(X) 1/2(Y) 3/4(Z) 5(on/off) 6(kolor)\nSWIATLO2: R/T(X) 7/8(Y) 9/0(Z) I(on/off) O(kolor)\nANIMACJA: SPACJA F/G\nSYGNALIZACJA: 4 fazy - ZIELONE/ZOLTE/CZERWONE/CZERWONE+ZOLTE\nINNE: X(osie) Z(szkielet)\n");
        break;
    }
    glutPostRedisplay();
}

void specialKeys(int key, int x, int y) {
    switch (key) {
    case GLUT_KEY_UP: camAngleX += 3.0f; if (camAngleX > 89.0f) camAngleX = 89.0f; break;
    case GLUT_KEY_DOWN: camAngleX -= 3.0f; if (camAngleX < -89.0f) camAngleX = -89.0f; break;
    case GLUT_KEY_LEFT: camAngleY -= 3.0f; break;
    case GLUT_KEY_RIGHT: camAngleY += 3.0f; break;
    }
    glutPostRedisplay();
}

void reshape(int w, int h) {
    windowWidth = w; windowHeight = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(45.0f, (float)w / (float)h, 1.0f, 100.0f);
    glMatrixMode(GL_MODELVIEW);
}

void timer(int value) {
    lightTimer++;
    if (lightTimer >= phaseDuration[lightPhase]) {
        lightTimer = 0; lightPhase = (lightPhase + 1) % 4;
        printf("Faza %d: ", lightPhase);
        switch (lightPhase) {
        case 0: printf("ZIELONE aut/CZERWONE piesi\n"); break;
        case 1: printf("ZOLTE aut/CZERWONE piesi\n"); break;
        case 2: printf("CZERWONE aut/ZIELONE piesi\n"); break;
        case 3: printf("CZERWONE+ZOLTE aut/ZIELONE piesi\n"); break;
        }
    }

    if (carMoving) {
        float stopLine = -2.5f;
        float crossingEnd = -0.3f;
        float carLen = 2.8f;
        float carFront = carPosX + carLen / 2;

        if (lightPhase == 0 || lightPhase == 1) {
            // ZIELONE lub ZOLTE - auto jedzie
            carPosX += carMaxSpeed;
        }
        else {
            // CZERWONE lub CZERWONE+ZOLTE
            if (carFront < stopLine) {
                // Jeszcze przed linia - jedzie do linii
                carPosX += carMaxSpeed;
                // Jesli dojechal do linii lub ja przekroczyl - zatrzymaj
                if (carFront + carMaxSpeed >= stopLine) {
                    carPosX = stopLine - carLen / 2;
                }
            }
            else if (carFront > stopLine && carFront < crossingEnd) {
                // Auto przejechalo linie - jedzie dalej (nie moze juz bezpiecznie stac)
                carPosX += carMaxSpeed;
            }
            else if (carFront >= crossingEnd) {
                // Auto za przejsciem - jedzie dalej
                carPosX += carMaxSpeed;
            }
            // Dokladnie na linii (carFront == stopLine) - stoi
        }

        // Jesli wyjechalo poza ekran, respawn
        if (carPosX > 16.0f) carPosX = -16.0f;
    }

    glutPostRedisplay();
    glutTimerFunc(30, timer, 0);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_ALPHA);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("Projekt Grafika - Droga z sygnalizacja");
    initOpenGL();
    glutDisplayFunc(display); glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard); glutSpecialFunc(specialKeys);
    glutTimerFunc(30, timer, 0);
    printf("===== DROGA Z SYGNALIZACJA =====\nNacisnij H - pomoc\n");
    glutMainLoop();
    return 0;
}