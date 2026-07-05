// DMET 702 - Ray Casting Game (macOS / GLUT)
// Features: non-overlapping placement, frustum-aware spawn, score %, New Game button
#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>   // includes GL + GLU on macOS
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <limits>
#include <random>
#include <algorithm>
#include <optional>
#include <string>
#include <cstring>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ----------------- Math helpers -----------------
struct Vec3 {
    double x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(double X,double Y,double Z):x(X),y(Y),z(Z){}
    Vec3 operator+(const Vec3& b) const { return Vec3(x+b.x, y+b.y, z+b.z); }
    Vec3 operator-(const Vec3& b) const { return Vec3(x-b.x, y-b.y, z-b.z); }
    Vec3 operator*(double s) const { return Vec3(x*s, y*s, z*s); }
    Vec3 operator/(double s) const { return Vec3(x/s, y/s, z/s); }
};
static inline double dot(const Vec3& a, const Vec3& b){ return a.x*b.x + a.y*b.y + a.z*b.z; }
static inline double length(const Vec3& a){ return std::sqrt(dot(a,a)); }
static inline Vec3 normalize(const Vec3& a){ double L = length(a); return (L>0)? a/L : a; }

// ----------------- RNG -----------------
static std::mt19937_64 rng(1337);               // deterministic; swap to std::random_device for random each run
static std::uniform_real_distribution<double> u01(0.0, 1.0);
static inline double randRange(double a, double b){ return a + (b-a)*u01(rng); }

// ----------------- Objects -----------------
enum ObjType { SPHERE=0, CUBE=1, CONE=2 };
struct Color { float r,g,b; };

struct Object {
    ObjType type;
    Vec3    center;
    double  radius;     // sphere
    double  size;       // cube edge
    double  height;     // cone height (+Y axis)
    double  baseRadius; // cone base radius
    Color   color;
    bool    hit=false;

    // useful for quick broad-phase
    double boundingRadius() const {
        if (type == SPHERE) return radius;
        if (type == CUBE)   return 0.5 * size * std::sqrt(3.0);               // cube half-diagonal
        return std::sqrt(baseRadius*baseRadius + 0.25*height*height);         // cone farthest point from center
    }
};

std::vector<Object> objects;

// ----------------- Camera / Window -----------------
const Vec3 camPos(0,0,0);
int gWidth = 1000, gHeight = 700;
const double FOVY_DEG = 60.0;

// Compute frustum half-width/height at depth z (<0)
inline void frustumHalfExtentsAtZ(double z, double& halfW, double& halfH){
    double dist = -z; // z is negative in front of camera
    double fovy = FOVY_DEG * M_PI / 180.0;
    halfH = std::tan(fovy * 0.5) * dist;
    halfW = halfH * (double)gWidth / (double)gHeight;
}

// Per-object half extents used to keep the whole object on screen
inline void objectExtents(const Object& o, double& ex, double& ey){
    if (o.type == SPHERE){ ex = o.radius;         ey = o.radius; }
    else if (o.type == CUBE){ double h=0.5*o.size; ex = h;        ey = h; }
    else { /* CONE */        ex = o.baseRadius;    ey = 0.5*o.height; }
}

// ----------------- Scoring / UI -----------------
int shots=0, hits=0, total=0;
bool gameOver=false;

struct Button { int x,y,w,h; const char* label; } newGameBtn{10,10,140,36,"New Game (N)"};

// ----------------- Intersections -----------------
bool intersectSphere(const Vec3& P0, const Vec3& v, const Object& s, double& tHit, Vec3& pHit){
    Vec3 oc = P0 - s.center;
    double a = dot(v,v), b = 2.0*dot(oc,v), c = dot(oc,oc) - s.radius*s.radius;
    double disc = b*b - 4*a*c; if (disc < 0.0) return false;
    double sd = std::sqrt(disc);
    double t0 = (-b - sd)/(2*a), t1 = (-b + sd)/(2*a);
    double t = std::numeric_limits<double>::infinity();
    if (t0 > 1e-6) t = t0; else if (t1 > 1e-6) t = t1; else return false;
    tHit = t; pHit = P0 + v*t; return true;
}
bool intersectAABB(const Vec3& P0, const Vec3& v, const Object& c, double& tHit, Vec3& pHit){
    double h=0.5*c.size;
    Vec3 mn(c.center.x-h, c.center.y-h, c.center.z-h), mx(c.center.x+h, c.center.y+h, c.center.z+h);
    double tmin=0.0, tmax=1e30;
    auto slab=[&](double p,double d,double a,double b){
        if (std::abs(d)<1e-9){ if (p<a||p>b) return std::pair<double,double>(1,-1); return std::pair<double,double>(-1e30,1e30); }
        double t1=(a-p)/d, t2=(b-p)/d; if (t1>t2) std::swap(t1,t2); return std::pair<double,double>(t1,t2);
    };
    auto sx=slab(P0.x,v.x,mn.x,mx.x), sy=slab(P0.y,v.y,mn.y,mx.y), sz=slab(P0.z,v.z,mn.z,mx.z);
    tmin = std::max({tmin, sx.first, sy.first, sz.first});
    tmax = std::min({tmax, sx.second,sy.second,sz.second});
    if (tmax >= std::max(tmin,1e-6)){ tHit = (tmin>1e-6? tmin:tmax); pHit = P0 + v*tHit; return true; }
    return false;
}
bool intersectCone(const Vec3& P0, const Vec3& v, const Object& co, double& tHit, Vec3& pHit){
    double H = co.height, R = co.baseRadius; if (H<=1e-9) return false;
    double k=(R/H)*(R/H);
    Vec3 P0l(P0.x-co.center.x, P0.y-co.center.y, P0.z-co.center.z), vl=v;
    auto yShift=[&](double y){ return y - (H*0.5); };
    double px=P0l.x, py=P0l.y, pz=P0l.z, vx=vl.x, vy=vl.y, vz=vl.z, pyA=yShift(py);
    double A=(vx*vx+vz*vz) - k*(vy*vy), B=2.0*(px*vx+pz*vz) - 2.0*k*(pyA*vy), C=(px*px+pz*pz) - k*(pyA*pyA);
    double tSurf=std::numeric_limits<double>::infinity(); bool hitSurf=false; Vec3 pSurf;
    if (std::abs(A) < 1e-12){
        if (std::abs(B) > 1e-12){ double t=-C/B; if (t>1e-6){ Vec3 q=P0l+vl*t; if (q.y>=-H*0.5-1e-8 && q.y<=+H*0.5+1e-8){ tSurf=t; pSurf=q; hitSurf=true; } } }
    } else {
        double disc=B*B-4*A*C; if (disc>=0.0){ double sd=std::sqrt(disc); double t0=(-B-sd)/(2*A), t1=(-B+sd)/(2*A);
            auto tryT=[&](double t){ if (t>1e-6){ Vec3 q=P0l+vl*t; if (q.y>=-H*0.5-1e-8 && q.y<=+H*0.5+1e-8) return std::optional<Vec3>(q); } return std::optional<Vec3>(); };
            if (auto q0=tryT(t0)){ tSurf=t0; pSurf=*q0; hitSurf=true; }
            if (auto q1=tryT(t1)){ if (!hitSurf || t1<tSurf){ tSurf=t1; pSurf=*q1; hitSurf=true; } }
        }
    }
    double tBase=std::numeric_limits<double>::infinity(); bool hitBase=false; Vec3 pBase;
    if (std::abs(vy)>1e-12){ double t=(-H*0.5 - py)/vy; if (t>1e-6){ Vec3 q=P0l+vl*t; if (q.x*q.x+q.z*q.z <= R*R + 1e-9){ tBase=t; pBase=q; hitBase=true; } } }
    double tChosen=std::numeric_limits<double>::infinity(); Vec3 pChosen;
    if (hitSurf){ tChosen=tSurf; pChosen=pSurf; } if (hitBase && tBase<tChosen){ tChosen=tBase; pChosen=pBase; }
    if (tChosen< std::numeric_limits<double>::infinity()){ tHit=tChosen; pHit=Vec3(pChosen.x+co.center.x, pChosen.y+co.center.y, pChosen.z+co.center.z); return true; }
    return false;
}

// ----------------- Ray from mouse -----------------
bool makeRayFromClick(int mouseX, int mouseY, Vec3& P0, Vec3& dir){
    GLdouble model[16], proj[16]; GLint viewport[4];
    glGetDoublev(GL_MODELVIEW_MATRIX,  model);
    glGetDoublev(GL_PROJECTION_MATRIX, proj);
    glGetIntegerv(GL_VIEWPORT,         viewport);
    double winX=mouseX, winY=viewport[3]-mouseY-1;
    GLdouble xN,yN,zN,xF,yF,zF;
    if (gluUnProject(winX,winY,0.0,model,proj,viewport,&xN,&yN,&zN)!=GL_TRUE) return false;
    if (gluUnProject(winX,winY,1.0,model,proj,viewport,&xF,&yF,&zF)!=GL_TRUE) return false;
    Vec3 nearP(xN,yN,zN), farP(xF,yF,zF);
    dir = normalize(farP - nearP); P0 = camPos; return true;
}

// ----------------- Overlap testing helpers -----------------
static inline double clampd(double a, double lo, double hi){ return std::max(lo, std::min(a, hi)); }

bool objectsOverlap(const Object& a, const Object& b, double PAD){
    // Broad phase: bounding spheres
    double dist = length(a.center - b.center);
    if (dist > a.boundingRadius() + b.boundingRadius() + PAD) return false;

    // Sphere–Sphere
    if (a.type==SPHERE && b.type==SPHERE){
        return dist < (a.radius + b.radius + PAD);
    }

    // AABB for cube
    auto cubeAABB = [](const Object& c, Vec3& mn, Vec3& mx, double pad){
        double h=0.5*c.size; mn = Vec3(c.center.x-h-pad, c.center.y-h-pad, c.center.z-h-pad);
                             mx = Vec3(c.center.x+h+pad, c.center.y+h+pad, c.center.z+h+pad);
    };
    // AABB for cone (cylinder-like bound, vertical half height)
    auto coneAABB = [](const Object& co, Vec3& mn, Vec3& mx, double pad){
        double h2=0.5*co.height, r=co.baseRadius+pad;
        mn = Vec3(co.center.x-r, co.center.y-h2-pad, co.center.z-r);
        mx = Vec3(co.center.x+r, co.center.y+h2+pad, co.center.z+r);
    };

    // Sphere–Cube
    if ((a.type==SPHERE && b.type==CUBE) || (a.type==CUBE && b.type==SPHERE)){
        const Object& sph = (a.type==SPHERE? a:b);
        const Object& cub = (a.type==CUBE ? a:b);
        Vec3 mn,mx; cubeAABB(cub,mn,mx,0.0);
        double cx = clampd(sph.center.x, mn.x, mx.x);
        double cy = clampd(sph.center.y, mn.y, mx.y);
        double cz = clampd(sph.center.z, mn.z, mx.z);
        double d = length(Vec3(cx,cy,cz) - sph.center);
        return d < (sph.radius + PAD);
    }

    // Sphere–Cone (height-aware based on cone radius at sphere's Y)
    if ((a.type==SPHERE && b.type==CONE) || (a.type==CONE && b.type==SPHERE)){
        const Object& sph  = (a.type==SPHERE? a:b);
        const Object& cone = (a.type==CONE ? a:b);
        double h2 = 0.5*cone.height, yMin = cone.center.y - h2, yMax = cone.center.y + h2;
        if (sph.center.y + sph.radius + PAD < yMin) return false;
        if (sph.center.y - sph.radius - PAD > yMax) return false;
        double t = (sph.center.y - yMin) / cone.height; t = clampd(t, 0.0, 1.0);
        double rAtY = cone.baseRadius * t;
        double dx = sph.center.x - cone.center.x, dz = sph.center.z - cone.center.z;
        double radial = std::sqrt(dx*dx + dz*dz);
        return radial < (sph.radius + rAtY + PAD);
    }

    // Cube–Cube, Cube–Cone, Cone–Cone via AABB–AABB (with padding)
    Vec3 a0,a1,b0,b1;
    if (a.type==CUBE) cubeAABB(a,a0,a1,PAD); else coneAABB(a,a0,a1,PAD);
    if (b.type==CUBE) cubeAABB(b,b0,b1,PAD); else coneAABB(b,b0,b1,PAD);
    bool sepX = (a1.x < b0.x) || (b1.x < a0.x);
    bool sepY = (a1.y < b0.y) || (b1.y < a0.y);
    bool sepZ = (a1.z < b0.z) || (b1.z < a0.z);
    return !(sepX || sepY || sepZ);
}

// ----------------- Scene generation -----------------
void addRandomObjects(){
    objects.clear();

    const int NUM_SPHERES = 4;
    const int NUM_CUBES   = 4;
    const int NUM_CONES   = 4;
    const double PAD = 0.7;          // spacing between shapes
    const double SCREEN_PAD = 0.2;   // margin from screen edge

    auto randColor = [&](){
        return Color{ (float)randRange(0.2,0.95), (float)randRange(0.2,0.95), (float)randRange(0.2,0.95) };
    };

    // Frustum-aware placement + overlap rejection
    auto tryPlace = [&](Object& obj, int maxAttempts=20000){
        for (int attempt=0; attempt<maxAttempts; ++attempt){
            // choose a depth comfortably in front of camera
            double z = randRange(-20.0, -8.0);

            // compute frustum half extents at that z
            double halfW, halfH; frustumHalfExtentsAtZ(z, halfW, halfH);

            // object extents to ensure fully visible
            double ex, ey; objectExtents(obj, ex, ey);

            // if object too large at this depth, try another z
            if (ex >= halfW - SCREEN_PAD || ey >= halfH - SCREEN_PAD) continue;

            // pick x,y within visible area while keeping whole object in view
            double minX = -(halfW - ex - SCREEN_PAD), maxX =  (halfW - ex - SCREEN_PAD);
            double minY = -(halfH - ey - SCREEN_PAD), maxY =  (halfH - ey - SCREEN_PAD);

            obj.center = Vec3(randRange(minX, maxX), randRange(minY, maxY), z);

            // overlap check against already placed
            bool bad=false;
            for (const auto& e : objects){
                if (objectsOverlap(obj, e, PAD)){ bad=true; break; }
            }
            if (!bad) return true;
        }
        return false;
    };

    // spheres
    for (int i=0;i<NUM_SPHERES;i++){
        Object s; s.type=SPHERE; s.radius=randRange(0.6,1.1); s.color=randColor();
        if (tryPlace(s)) objects.push_back(s); else std::printf("Warn: couldn't place sphere %d\n", i+1);
    }
    // cubes
    for (int i=0;i<NUM_CUBES;i++){
        Object c; c.type=CUBE; c.size=randRange(1.0,1.8); c.color=randColor();
        if (tryPlace(c)) objects.push_back(c); else std::printf("Warn: couldn't place cube %d\n", i+1);
    }
    // cones
    for (int i=0;i<NUM_CONES;i++){
        Object co; co.type=CONE; co.height=randRange(2.0,3.2); co.baseRadius=randRange(0.7,1.1); co.color=randColor();
        if (tryPlace(co)) objects.push_back(co); else std::printf("Warn: couldn't place cone %d\n", i+1);
    }

    std::printf("Placed %d objects (requested %d)\n", (int)objects.size(), NUM_SPHERES+NUM_CUBES+NUM_CONES);
    total = (int)objects.size(); shots=0; hits=0; gameOver=false;
}

void resetGame(){
    for (auto& o: objects) o.hit=false;
    shots=0; hits=0; total=(int)objects.size(); gameOver=false;
    std::printf("New Game\n"); fflush(stdout);
}

// ----------------- HUD -----------------
void drawString(int x, int y, const char* s){
    glRasterPos2i(x,y);
    for (const char* p=s; *p; ++p) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *p);
}
void drawHUD(){
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    gluOrtho2D(0, gWidth, gHeight, 0);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_DEPTH_TEST);

    // Button
    glColor3f(0.9f,0.9f,0.9f);
    glBegin(GL_QUADS);
      glVertex2i(newGameBtn.x, newGameBtn.y);
      glVertex2i(newGameBtn.x+newGameBtn.w, newGameBtn.y);
      glVertex2i(newGameBtn.x+newGameBtn.w, newGameBtn.y+newGameBtn.h);
      glVertex2i(newGameBtn.x, newGameBtn.y+newGameBtn.h);
    glEnd();
    glColor3f(0.2f,0.2f,0.2f);
    glLineWidth(2.f);
    glBegin(GL_LINE_LOOP);
      glVertex2i(newGameBtn.x, newGameBtn.y);
      glVertex2i(newGameBtn.x+newGameBtn.w, newGameBtn.y);
      glVertex2i(newGameBtn.x+newGameBtn.w, newGameBtn.y+newGameBtn.h);
      glVertex2i(newGameBtn.x, newGameBtn.y+newGameBtn.h);
    glEnd();
    glColor3f(0.f,0.f,0.f);
    drawString(newGameBtn.x+10, newGameBtn.y+24, newGameBtn.label);

    // HUD right
    char buf[256];
    double score = (shots>0)? (100.0*hits/shots) : 0.0;
    std::snprintf(buf, sizeof(buf), "Hits: %d / %d   Shots: %d   Score: %.1f%%%s",
                  hits, total, shots, score, gameOver? "   [GAME OVER]": "");
    drawString(gWidth - 10 - (int)std::strlen(buf)*10, 24, buf);

    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_MODELVIEW); glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// ----------------- Rendering -----------------
void drawObject(const Object& o){
    Color c = o.hit ? Color{0.f,0.f,0.f} : o.color;
    glColor3f(c.r, c.g, c.b);
    glPushMatrix();
    glTranslatef((float)o.center.x, (float)o.center.y, (float)o.center.z);
    if (o.type==SPHERE){
        glutSolidSphere(o.radius, 40, 28);
    } else if (o.type==CUBE){
        glutSolidCube(o.size);
    } else {
        // Cone: GLUT cone along +Z; rotate -90° about X to make axis +Y, then center it
        glRotatef(-90.f, 1.f, 0.f, 0.f);
        glTranslatef(0.f, 0.f, (float)(-o.height*0.5));
        glutSolidCone(o.baseRadius, o.height, 40, 3);
    }
    glPopMatrix();
}
void display(){
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    for (const auto& o: objects) drawObject(o);
    drawHUD();
    glutSwapBuffers();
}
void reshape(int w, int h){
    gWidth = std::max(w,1); gHeight = std::max(h,1);
    glViewport(0,0,gWidth,gHeight);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(FOVY_DEG, (double)gWidth/(double)gHeight, 0.1, 200.0);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
}

// ----------------- Interaction -----------------
bool clickInsideButton(int mx, int my, const Button& b){
    return (mx>=b.x && mx<=b.x+b.w && my>=b.y && my<=b.y+b.h);
}
void endGameIfFinished(){
    if (!gameOver && hits >= total){
        gameOver=true;
        std::printf("Game Over. Score: %d out of %d | Shots: %d\n", hits, total, shots);
        fflush(stdout);
    }
}
void mouse(int button, int state, int x, int y){
    if (button==GLUT_LEFT_BUTTON && state==GLUT_DOWN){
        if (clickInsideButton(x,y,newGameBtn)){ resetGame(); glutPostRedisplay(); return; }
        Vec3 P0,dir; if (!makeRayFromClick(x,y,P0,dir)) return;
        shots += 1;

        double bestT=std::numeric_limits<double>::infinity(); int bestIdx=-1; Vec3 bestPoint;
        for (int i=0;i<(int)objects.size();++i){
            const auto& o=objects[i]; double t; Vec3 p; bool hit=false;
            if (o.type==SPHERE) hit=intersectSphere(P0,dir,o,t,p);
            else if (o.type==CUBE) hit=intersectAABB(P0,dir,o,t,p);
            else hit=intersectCone(P0,dir,o,t,p);
            if (hit && t<bestT){ bestT=t; bestIdx=i; bestPoint=p; }
        }
        if (bestIdx>=0){
            if (!objects[bestIdx].hit){ hits += 1;}
         

            const char* tname = (objects[bestIdx].type==SPHERE? "Sphere" : objects[bestIdx].type==CUBE? "Cube":"Cone");
            std::printf("HIT: %s at (%.4f, %.4f, %.4f)\n", tname, bestPoint.x, bestPoint.y, bestPoint.z); fflush(stdout);
        } else {
            std::printf("No hit.\n"); fflush(stdout);
        }
        endGameIfFinished();
        glutPostRedisplay();
    }
}
void keyboard(unsigned char key, int, int){
    switch(key){
        case 27: std::exit(0); break;                 // ESC
        case 'r': case 'R':
            addRandomObjects(); std::printf("New Game (regenerated scene)\n"); fflush(stdout); glutPostRedisplay(); break;
        case 'n': case 'N':
            resetGame(); glutPostRedisplay(); break;
        default: break;
    }
}

// ----------------- Init / Main -----------------
void initGL(){
    glEnable(GL_DEPTH_TEST);
    glClearColor(1.f,1.f,1.f,1.f);
}
int main(int argc, char** argv){
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(gWidth, gHeight);
    glutCreateWindow("DMET 702 - Ray Casting Game");

    initGL(); reshape(gWidth, gHeight); addRandomObjects();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutKeyboardFunc(keyboard);

    std::printf("Controls:\n  Left click: fire\n  N: New Game (reset hits/score)\n  R: Regenerate scene\n  ESC: quit\n");
    glutMainLoop();
    return 0;
}

