#define _CRT_SECURE_NO_WARNINGS

#include <GL/glut.h>
#include <cmath>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#define PI 3.1415926535

using namespace std;

float camDistance = 55.0f;
float camYaw = 25.0f;
float camPitch = 18.0f;

int lastMouseX = 0;
int lastMouseY = 0;

bool leftButtonDown = false;

bool animation = true;

GLuint textures[11];

struct Image
{
    unsigned long sizeX;
    unsigned long sizeY;
    char* data;
};

struct Planet
{
    float distance;
    float radius;
    float orbitSpeed;
    float rotationSpeed;
    float orbitAngle;
    float rotationAngle;
    int textureID;
};

vector<Planet> planets;

struct Asteroid
{
    float angle;
    float distance;
    float size;
    float rotation;
};

vector<Asteroid> asteroids;

unsigned int getint(FILE* fp)
{
    unsigned int c, c1, c2, c3;

    c = getc(fp);
    c1 = getc(fp) << 8;
    c2 = getc(fp) << 16;
    c3 = getc(fp) << 24;

    return c | c1 | c2 | c3;
}

unsigned short getshort(FILE* fp)
{
    unsigned short c, c1;

    c = getc(fp);
    c1 = getc(fp) << 8;

    return c | c1;
}

bool ImageLoad(const char* filename, Image* image)
{
    FILE* file;

    if ((file = fopen(filename, "rb")) == NULL)
    {
        printf("Blad ladowania: %s\n", filename);
        return false;
    }

    fseek(file, 18, SEEK_CUR);

    image->sizeX = getint(file);
    image->sizeY = getint(file);

    unsigned long size = image->sizeX * image->sizeY * 3;

    unsigned short planes = getshort(file);

    if (planes != 1)
        return false;

    unsigned short bpp = getshort(file);

    if (bpp != 24)
    {
        printf("BMP musi byc 24-bit: %s\n", filename);
        return false;
    }

    fseek(file, 24, SEEK_CUR);

    image->data = (char*)malloc(size);

    fread(image->data, size, 1, file);

    for (unsigned long i = 0; i < size; i += 3)
    {
        char temp = image->data[i];
        image->data[i] = image->data[i + 2];
        image->data[i + 2] = temp;
    }
    fclose(file);

    return true;
}

void loadTexture(const char* filename, int id)
{
    Image* image = new Image();

    printf("Laduje: %s\n", filename);

    if (!ImageLoad(filename, image))
    {
        exit(1);
    }

    glBindTexture(GL_TEXTURE_2D, textures[id]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, image->sizeX, image->sizeY, 0, GL_RGB, GL_UNSIGNED_BYTE, image->data);
    
    free(image->data);

    delete image;
}

void createPlanets()
{
    planets.push_back({ 8,0.8,4.5,8,0,0,0 });    
    planets.push_back({ 12,1.0,3.5,6,0,0,1 });    
    planets.push_back({ 17,1.2,2.8,10,0,0,2 });   
    planets.push_back({ 23,1.0,2.0,8,0,0,3 });   
    planets.push_back({ 32,2.8,1.2,15,0,0,4 });   
    planets.push_back({ 42,2.3,0.8,12,0,0,5 });   
    planets.push_back({ 52,1.8,0.6,10,0,0,6 });  
    planets.push_back({ 62,1.7,0.5,9,0,0,7 });    
}

void createAsteroids()
{
    srand((unsigned)time(0));

    for (int i = 0; i < 700; i++)
    {
        Asteroid a;
        a.angle = rand() % 360;
        a.distance = 25.0f + (rand() % 700) / 100.0f;
        a.size = 0.01f + (rand() % 4) / 100.0f;
        a.rotation = rand() % 360;
        asteroids.push_back(a);
    }
}

void drawOrbit(float radius)
{
    glDisable(GL_TEXTURE_2D);

    glColor3f(0.12f, 0.12f, 0.12f);

    glBegin(GL_LINE_LOOP);

    for (int i = 0; i < 360; i++)
    {
        float angle = i * PI / 180.0f;
        glVertex3f(cos(angle) * radius,0,sin(angle) * radius);
    }
    glEnd();
    glEnable(GL_TEXTURE_2D);
}

void drawAsteroids()
{
    glDisable(GL_TEXTURE_2D);

    glColor3f(0.7f, 0.7f, 0.7f);

    for (auto& a : asteroids)
    {
        glPushMatrix();
        glRotatef(a.angle, 0, 1, 0);
        glTranslatef(a.distance, 0, 0);
        glRotatef(a.rotation, 1, 1, 1);
        glutSolidSphere(a.size, 5, 5);
        glPopMatrix();
    }
    glEnable(GL_TEXTURE_2D);
}

void drawSaturnRings()
{
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_TEXTURE_2D);
    glColor4f(0.8f,0.8f,0.6f,0.4f);

    for (float r = 2.0f; r < 3.2f; r += 0.05f)
    {
        glBegin(GL_LINE_LOOP);

        for (int i = 0; i < 360; i++)
        {
            float angle = i * PI / 180.0f;
            glVertex3f(cos(angle) * r, 0, sin(angle) * r);
        }
        glEnd();
    }
    glEnable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void drawEarthAtmosphere(GLUquadric* sphere)
{
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f( 0.2f, 0.5f,1.0f, 0.12f);
    gluSphere( sphere, 1.35f,60, 60);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void drawClouds(GLUquadric* sphere,float angle)
{
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1,1,1,0.08f);
    glRotatef(angle * 1.2f,0,1,0);
    gluSphere(sphere,1.25f,60,60);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void drawSky()
{
    glDisable(GL_LIGHTING);
    GLUquadric* sky = gluNewQuadric();
    gluQuadricTexture(sky,GL_TRUE);
    gluQuadricNormals(sky,GLU_SMOOTH);
    glPushMatrix();
    glBindTexture(GL_TEXTURE_2D,textures[10]);
    glColor3f(1, 1, 1);
    glRotatef(90, 1, 0, 0);
    gluSphere(sky, 200,80,80);
    glPopMatrix();
    gluDeleteQuadric(sky);
    glEnable(GL_LIGHTING);
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    float camX = sin(camYaw * PI / 180.0f) * camDistance;
    float camZ = cos(camYaw * PI / 180.0f) * camDistance;
    float camY = sin(camPitch * PI / 180.0f) * camDistance;
    gluLookAt(camX,camY,camZ,0,0,0,0,1,0);
    GLfloat lightPos[] = { 0,0,0,1 };
    GLfloat diffuse[] = { 2.0f,2.0f,2.0f,1 };
    GLfloat ambient[] = { 0.12f,0.12f,0.12f,1 };
    glLightfv(GL_LIGHT0,GL_POSITION,lightPos);
    glLightfv(GL_LIGHT0,GL_DIFFUSE,diffuse);
    glLightfv(GL_LIGHT0,GL_AMBIENT,ambient);
    GLfloat lightPos1[] = { 80.0f, 30.0f, 50.0f, 1.0f };
    GLfloat diffuse1[] = { 0.2f, 0.2f, 0.6f, 1.0f };

    glLightfv(GL_LIGHT1, GL_POSITION, lightPos1);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, diffuse1);
    drawSky();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    GLUquadric* glow = gluNewQuadric();
    gluQuadricTexture(glow,GL_TRUE);
    glPushMatrix();
    glColor4f(1.0f, 0.7f, 0.1f, 0.12f);
    gluSphere(glow,7.0f,80,80);
    glPopMatrix();
    gluDeleteQuadric(glow);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glPushMatrix();
    glDisable(GL_LIGHTING);
    glBindTexture(GL_TEXTURE_2D,textures[8]);
    glColor3f(1, 1, 1);
    GLUquadric* sun = gluNewQuadric();
    gluQuadricTexture(sun,GL_TRUE);
    gluQuadricNormals(sun, GLU_SMOOTH);
    glRotatef(90, 1, 0, 0);
    gluSphere(sun,4.5f,100,100);
    gluDeleteQuadric(sun);
    glEnable(GL_LIGHTING);
    glPopMatrix();
    drawAsteroids();

    for (int i = 0; i < planets.size(); i++)
    {
        Planet& p = planets[i];
        drawOrbit(p.distance);
        glPushMatrix();
        glRotatef(p.orbitAngle,0,1,0);
        glTranslatef(p.distance,0, 0);
        glRotatef(p.rotationAngle, 0, 1, 0);
        glBindTexture(GL_TEXTURE_2D,textures[p.textureID]);
        GLUquadric* sphere = gluNewQuadric();
        gluQuadricTexture(sphere, GL_TRUE);
        gluQuadricNormals(sphere, GLU_SMOOTH);
        glColor3f(1, 1, 1);
        glRotatef(90, 1, 0, 0);
        gluSphere(sphere,p.radius,60,60);

        if (i == 2)
        {
            drawClouds(sphere, p.rotationAngle);
            drawEarthAtmosphere(sphere);
            glRotatef(p.orbitAngle * 4,0,1,0);
            glTranslatef(2.0,0,0);
            glBindTexture( GL_TEXTURE_2D,textures[9]);
            gluSphere(sphere, 0.25, 40, 40);
        }

        if (i == 5)
        {
            glRotatef(90, 1, 0, 0);
            drawSaturnRings();
        }
        gluDeleteQuadric(sphere);
        glPopMatrix();
    }
    glutSwapBuffers();
}

void update(int value)
{
    if (animation)
    {
        for (auto& p : planets)
        {
            p.orbitAngle += p.orbitSpeed * 0.02f;
            p.rotationAngle +=  p.rotationSpeed * 0.2f;

            if (p.orbitAngle > 360)
                p.orbitAngle -= 360;

            if (p.rotationAngle > 360)
                p.rotationAngle -= 360;
        }
    }
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

void reshape(int w, int h)
{
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60,(float)w / h,1,500);
    glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key,int x,int y)
{
    switch (key)
    {
    case 'q':
        camDistance -= 1;
        break;

    case 'e':
        camDistance += 1;
        break;

    case ' ':
        animation = !animation;
        break;

    case 27:
        exit(0);
    }
    glutPostRedisplay();
}

void mouse(int button,int state,int x,int y)
{
    if (button == GLUT_LEFT_BUTTON)
    {
        if (state == GLUT_DOWN)
        {
            leftButtonDown = true;
            lastMouseX = x;
            lastMouseY = y;
        }
        else
        {
            leftButtonDown = false;
        }
    }

    if (button == 3)
    {
        camDistance -= 1;
    }

    if (button == 4)
    {
        camDistance += 1;
    }
}

void motion(int x, int y)
{
    if (leftButtonDown)
    {
        camYaw += (x - lastMouseX) * 0.3f;
        camPitch += (y - lastMouseY) * 0.3f;

        if (camPitch > 89)
            camPitch = 89;

        if (camPitch < -89)
            camPitch = -89;

        lastMouseX = x;
        lastMouseY = y;

        glutPostRedisplay();
    }
}
void init()
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_COLOR_MATERIAL);

    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    glShadeModel(GL_SMOOTH);

    glClearColor(0, 0, 0, 1);

    glGenTextures(11, textures);

    loadTexture("textures/2k_mercury.bmp", 0);
    loadTexture("textures/2k_venus_atmosphere.bmp", 1);
    loadTexture("textures/2k_earth_daymap.bmp", 2);
    loadTexture("textures/2k_mars.bmp", 3);
    loadTexture("textures/2k_jupiter.bmp", 4);
    loadTexture("textures/2k_saturn.bmp", 5);
    loadTexture("textures/2k_uranus.bmp", 6);
    loadTexture("textures/2k_neptune.bmp", 7);
    loadTexture("textures/2k_sun.bmp", 8);
    loadTexture("textures/2k_moon.bmp", 9);
    loadTexture("textures/2k_stars.bmp", 10);

    createPlanets();
    createAsteroids();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);

    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);

    glutInitWindowSize(1600, 900);

    glutCreateWindow("Układ Słoneczny");

    init();

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutReshapeFunc(reshape);
    glutTimerFunc(16, update, 0);
    glutMainLoop();

    return 0;
}