#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>

struct Point6D {
    float a[6]; // attributes 1..9
};

std::vector<Point6D> points;

// window info
int winW = 800;
int winH = 800;

// visualization mode: 0=scatterplot matrix, 1=dimensional stacking, 2=color icons
int visMode = 0;

// --- for color icons ---
Point6D queryPoint;          // query point (we'll use the first point)
std::vector<float> dists;    // distance of each point to query
float distMin = 0.0f, distMax = 1.0f;

// -----------------------------------------------------
// data loading
// -----------------------------------------------------
bool loadData(const std::string &filename) {
    std::ifstream in(filename);
    if (!in) {
        std::cerr << "ERROR: Cannot open file '" << filename << "'\n";
        return false;
    }

    points.clear();
    while (true) {
        Point6D p;
        bool ok = true;
        for (int i = 0; i < 6; ++i) {
            if (!(in >> p.a[i])) {
                ok = false;
                break;
            }
        }
        if (!ok) break;
        points.push_back(p);
    }

    if (points.empty()) {
        std::cerr << "ERROR: No data read from file.\n";
        return false;
    }

    std::cout << "Loaded " << points.size() << " 6D points.\n";
    return true;
}

// normalize attribute value 1..9 to 0..1
inline float normAttr(float v) {
    return (v - 1.0f) / 8.0f;
}

// -----------------------------------------------------
// color icons: distances to query point
// -----------------------------------------------------
void computeDistancesForColorIcons() {
    if (points.empty()) return;

    // use first point as query
    queryPoint = points[0];
    std::cout << "Using first point as query for color icons.\n";

    dists.resize(points.size());
    distMin = 1e9f;
    distMax = 0.0f;

    // normalize query
    float q[6];
    for (int k = 0; k < 6; ++k)
        q[k] = normAttr(queryPoint.a[k]);

    for (size_t i = 0; i < points.size(); ++i) {
        float sum2 = 0.0f;
        for (int k = 0; k < 6; ++k) {
            float v = normAttr(points[i].a[k]);
            float diff = v - q[k];
            sum2 += diff * diff;
        }
        float d = std::sqrt(sum2);
        dists[i] = d;
        if (d < distMin) distMin = d;
        if (d > distMax) distMax = d;
    }

    if (distMax == distMin) distMax = distMin + 1.0f;
    std::cout << "Distances range: [" << distMin << ", " << distMax << "]\n";
}

// map distance -> RGB color (red = close to query, blue = far)
void colorForDistance(float d) {
    float t = (d - distMin) / (distMax - distMin); // 0..1 (0=close? let’s invert)
    float sim = 1.0f - t; // similarity 1..0 (1 = close)

    float r = sim;
    float g = 0.0f;
    float b = 1.0f - sim;
    glColor3f(r, g, b);
}

// -----------------------------------------------------
// scatterplot matrix (6x6)
// -----------------------------------------------------


void drawScatterplotMatrix() {
    if (points.empty()) return;

    int dims = 6;
    float margin = 40.0f;

    float usableW = winW - 2.0f * margin;
    float usableH = winH - 2.0f * margin;
    float cellW   = usableW / dims;
    float cellH   = usableH / dims;

    // ---------- draw grid ----------
    glColor3f(0.8f, 0.8f, 0.8f);      // grey grid
    glLineWidth(1.0f);

    for (int row = 0; row < dims; ++row) {
        for (int col = 0; col < dims; ++col) {
            float x0 = margin + col * cellW;
            float y0 = margin + row * cellH;
            float x1 = x0 + cellW;
            float y1 = y0 + cellH;

            glBegin(GL_LINE_LOOP);
            glVertex2f(x0, y0);
            glVertex2f(x1, y0);
            glVertex2f(x1, y1);
            glVertex2f(x0, y1);
            glEnd();
        }
    }

    // ---------- plot points ----------
    glPointSize(2.0f);
    glColor3f(0.0f, 0.0f, 0.0f);      // black points

    for (int row = 0; row < dims; ++row) {
        for (int col = 0; col < dims; ++col) {

            int yDim = row;      // SAME order on rows and columns
            int xDim = col;

            float x0 = margin + col * cellW;
            float y0 = margin + row * cellH;
            float innerW = cellW - 6.0f;
            float innerH = cellH - 6.0f;

            glBegin(GL_POINTS);
            for (size_t i = 0; i < points.size(); ++i) {
                float vx = normAttr(points[i].a[xDim]);  // 0..1
                float vy = normAttr(points[i].a[yDim]);  // 0..1

                float px = x0 + 3.0f + vx * innerW;
                float py = y0 + 3.0f + vy * innerH;
                glVertex2f(px, py);
            }
            glEnd();
        }
    }
}






void drawDimensionalStacking() {
    if (points.empty()) return;

    float margin = 40.0f;
    float w = winW - 2.0f * margin;
    float h = winH - 2.0f * margin;

    const int base = 9;        // 9 possible values 1..9 -> 0..8

    // We only stack TWO dimensions per axis: A1/A3 on X, A2/A4 on Y
    // => total of base*base = 81 cells per axis
    float smallW = w / float(base * base);   // width of the smallest cell
    float smallH = h / float(base * base);   // height of the smallest cell

    float bigW = smallW * base;  // width of one big block (A1)
    float bigH = smallH * base;  // height of one big block (A2)

    // ---------- big 9x9 grid for A1/A2 ----------
    glColor3f(0.0f, 0.0f, 0.0f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (int i = 0; i <= base; ++i) {
        float x = margin + i * bigW;
        float y = margin + i * bigH;

        // vertical line
        glVertex2f(x, margin);
        glVertex2f(x, margin + h);

        // horizontal line
        glVertex2f(margin, y);
        glVertex2f(margin + w, y);
    }
    glEnd();

    // ---------- inner 81x81 grid for A3/A4 (lighter) ----------
    glColor3f(0.0f, 0.0f, 0.0f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (int i = 0; i <= base * base; ++i) {   // 0..81
        float x = margin + i * smallW;
        float y = margin + i * smallH;

        glVertex2f(x, margin);
        glVertex2f(x, margin + h);
        glVertex2f(margin, y);
        glVertex2f(margin + w, y);
    }
    glEnd();

    // ---------- draw colored squares ----------
    glBegin(GL_QUADS);
    for (size_t i = 0; i < points.size(); ++i) {
        const Point6D &p = points[i];

        // map 1..9 -> 0..8, clamp just in case
        auto clamp9 = [](float v) {
            int a = int(v) - 1;
            if (a < 0) a = 0;
            if (a > 8) a = 8;
            return a;
        };

        int a1 = clamp9(p.a[0]);   // outer X
        int a2 = clamp9(p.a[1]);   // outer Y
        int a3 = clamp9(p.a[2]);   // inner X
        int a4 = clamp9(p.a[3]);   // inner Y
     

        // index of smallest cell: 0..80 on each axis
        int idxX = a1 * base + a3;   // combine A1 and A3
        int idxY = a2 * base + a4;   // combine A2 and A4

        // center of that cell
        float cx = margin + (idxX + 0.5f) * smallW;
        float cy = margin + (idxY + 0.5f) * smallH;

        float halfW = smallW * 0.3f;
        float halfH = smallH * 0.3f;

        // use A5, A6 (and maybe one more dim) for color
        float r = (p.a[4] - 1.0f) / 8.0f;   // A5
        float g = (p.a[5] - 1.0f) / 8.0f;   // A6
        float b = (p.a[2] - 1.0f) / 8.0f;   // reuse A3, for example
        glColor3f(r, g, b);

        glVertex2f(cx - halfW, cy - halfH);
        glVertex2f(cx + halfW, cy - halfH);
        glVertex2f(cx + halfW, cy + halfH);
        glVertex2f(cx - halfW, cy + halfH);
    }
    glEnd();
}






// -----------------------------------------------------
// color icons (grid 100x100, one colored cell per point)
// color encodes distance to query point
// -----------------------------------------------------
void drawColorIcons() {
    if (points.empty() || dists.empty()) return;

    // We know there are 10,000 points -> 100 x 100 grid
    int nCols = 100;
    int nRows = 100;

    float margin = 40.0f;
    float w = winW - 2 * margin;
    float h = winH - 2 * margin;

    float cellW = w / nCols;
    float cellH = h / nRows;

    glBegin(GL_QUADS);
    for (size_t i = 0; i < points.size(); ++i) {
        int row = int(i / nCols); // 0..99
        int col = int(i % nCols); // 0..99

        float x0 = margin + col * cellW;
        float y0 = margin + row * cellH;
        float x1 = x0 + cellW;
        float y1 = y0 + cellH;

        colorForDistance(dists[i]);

        glVertex2f(x0, y0);
        glVertex2f(x1, y0);
        glVertex2f(x1, y1);
        glVertex2f(x0, y1);
    }
    glEnd();
}

// -----------------------------------------------------
// GLUT callbacks
// -----------------------------------------------------
void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    if (visMode == 0) {
        drawScatterplotMatrix();
    } else if (visMode == 1) {
        drawDimensionalStacking();
    } else if (visMode == 2) {
        drawColorIcons();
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

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case '1':
            visMode = 0;
            std::cout << "Mode: Scatterplot matrix\n";
            break;
        case '2':
            visMode = 1;
            std::cout << "Mode: Dimensional stacking\n";
            break;
        case '3':
            visMode = 2;
            std::cout << "Mode: Color icons (distance to query)\n";
            break;
        case 'q':
        case 'Q':
        case 27: // ESC
            std::exit(0);
    }
    glutPostRedisplay();
}

void initGL() {
    glClearColor(1, 1, 1, 1); // white background
}

// -----------------------------------------------------
// main
// -----------------------------------------------------
int main(int argc, char** argv) {
    // make sure points6D.txt is in the working directory (same trick as Q1)
    if (!loadData("points6D.txt")) {
        return 1;
    }
    computeDistancesForColorIcons();

    std::cout << "Press 1 = Scatterplot matrix, 2 = Dimensional stacking, "
              << "3 = Color icons, q = quit.\n";

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(winW, winH);
    glutCreateWindow("Question 3 - Visualization Techniques");

    initGL();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);

    glutMainLoop();
    return 0;
}

