#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#include <cmath>
#include <iostream>

struct HSV {
    float h; // 0–360
    float s; // 0–1
    float v; // 0–1
};

struct RGB {
    float r, g, b; // 0–1
};

int winW = 800;
int winH = 600;

// ----- Color conversion & interpolation -----

RGB hsvToRgb(const HSV &c) {
    float h = c.h;
    float s = c.s;
    float v = c.v;

    float r, g, b;

    if (s == 0.0f) {
        // Gray
        r = g = b = v;
    } else {
        h = fmodf(h, 360.0f);
        if (h < 0) h += 360.0f;

        float hf = h / 60.0f;
        int i = (int)std::floor(hf);
        float f = hf - i;
        float p = v * (1.0f - s);
        float q = v * (1.0f - s * f);
        float t = v * (1.0f - s * (1.0f - f));

        switch (i) {
            case 0: r = v; g = t; b = p; break;
            case 1: r = q; g = v; b = p; break;
            case 2: r = p; g = v; b = t; break;
            case 3: r = p; g = q; b = v; break;
            case 4: r = t; g = p; b = v; break;
            default: r = v; g = p; b = q; break; // case 5
        }
    }

    return { r, g, b };
}

// Linear interpolation in HSV (with shortest hue direction)
HSV lerpHSV(const HSV &a, const HSV &b, float t) {
    HSV c;
    // interpolate hue on the circle
    float dh = b.h - a.h;
    if (dh > 180.0f)  dh -= 360.0f;
    if (dh < -180.0f) dh += 360.0f;

    c.h = a.h + t * dh;
    if (c.h < 0)      c.h += 360.0f;
    if (c.h >= 360.0f) c.h -= 360.0f;

    c.s = a.s + t * (b.s - a.s);
    c.v = a.v + t * (b.v - a.v);
    return c;
}

// ----- Palette setup -----

const int numPalette = 6;
HSV palette[numPalette] = {
    {   0.0f, 1.0f, 1.0f }, // red
    {  60.0f, 1.0f, 1.0f }, // yellow
    { 120.0f, 1.0f, 1.0f }, // green
    { 180.0f, 1.0f, 1.0f }, // cyan
    { 240.0f, 1.0f, 1.0f }, // blue
    { 300.0f, 1.0f, 1.0f }  // magenta
};

HSV colorLeft  = palette[0]; // initial left color
HSV colorRight = palette[4]; // initial right color
bool selectingLeft = true;   // first click sets left, second sets right, then toggles

// Layout for gradient rectangle and palette squares
int gradLeft   = 100;
int gradRight  = 700;
int gradBottom = 250;
int gradTop    = 350;

int paletteSquareSize = 50;
int paletteGap        = 10;
int paletteStartX     = 100;
int paletteBottomY    = 80;

// ----- Drawing helpers -----

void drawFilledRect(int x1, int y1, int x2, int y2) {
    glBegin(GL_QUADS);
    glVertex2i(x1, y1);
    glVertex2i(x2, y1);
    glVertex2i(x2, y2);
    glVertex2i(x1, y2);
    glEnd();
}

// ----- Callbacks -----

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    // Draw gradient rectangle using HSV interpolation
    for (int x = gradLeft; x < gradRight; ++x) {
        float t = (float)(x - gradLeft) / (float)(gradRight - gradLeft - 1);
        HSV h = lerpHSV(colorLeft, colorRight, t);
        RGB rgb = hsvToRgb(h);
        glColor3f(rgb.r, rgb.g, rgb.b);

        glBegin(GL_LINES);
        glVertex2i(x, gradBottom);
        glVertex2i(x, gradTop);
        glEnd();
    }

    // Draw palette squares
    for (int i = 0; i < numPalette; ++i) {
        int x1 = paletteStartX + i * (paletteSquareSize + paletteGap);
        int x2 = x1 + paletteSquareSize;
        int y1 = paletteBottomY;
        int y2 = y1 + paletteSquareSize;

        RGB rgb = hsvToRgb(palette[i]);
        glColor3f(rgb.r, rgb.g, rgb.b);
        drawFilledRect(x1, y1, x2, y2);

        // Black border
        glColor3f(0.0f, 0.0f, 0.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2i(x1, y1);
        glVertex2i(x2, y1);
        glVertex2i(x2, y2);
        glVertex2i(x1, y2);
        glEnd();
    }

    glutSwapBuffers();
}

void reshape(int w, int h) {
    winW = w;
    winH = h;

    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, w, 0, h); // coordinates in pixels
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        int yGL = winH - y; // convert from window coords to OpenGL coords

        // Check which palette square (if any) was clicked
        for (int i = 0; i < numPalette; ++i) {
            int x1 = paletteStartX + i * (paletteSquareSize + paletteGap);
            int x2 = x1 + paletteSquareSize;
            int y1 = paletteBottomY;
            int y2 = y1 + paletteSquareSize;

            if (x >= x1 && x <= x2 && yGL >= y1 && yGL <= y2) {
                if (selectingLeft) {
                    colorLeft = palette[i];
                    std::cout << "Left color selected from palette index " << i << "\n";
                } else {
                    colorRight = palette[i];
                    std::cout << "Right color selected from palette index " << i << "\n";
                }
                selectingLeft = !selectingLeft; // toggle next selection
                glutPostRedisplay();
                break;
            }
        }
    }
}

void init() {
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f); // white background
}

// ----- main -----

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(winW, winH);
    glutCreateWindow("Question 2 - HSV Color Interpolation");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);

    glutMainLoop();
    return 0;
}
