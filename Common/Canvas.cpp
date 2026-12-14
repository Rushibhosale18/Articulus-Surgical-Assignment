#include "Canvas.h"
#include <algorithm>
#include <cmath>

std::unique_ptr<Canvas> Canvas::_instance;

Canvas::Canvas()
: _width(0)
, _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::onReshape(GLuint width, GLuint height)
{
    (void)width;
    (void)height;
}

void Canvas::onMouseMotion(int x, int y)
{
    (void)x;
    (void)y;
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    const GLfloat glY = static_cast<GLfloat>(_height) - static_cast<GLfloat>(cy);
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(static_cast<GLfloat>(cx) + 0.5f, glY + 0.5f);
    glEnd();
}

void Canvas::drawPointStyled(GLfloat cx, GLint cy, GLfloat pointSize,
                             GLubyte red, GLubyte green, GLubyte blue, GLubyte alpha)
{
    GLfloat prevPointSize = 10.0f;
    glGetFloatv(GL_POINT_SIZE, &prevPointSize);
    glPointSize(pointSize);

    const GLfloat glY = static_cast<GLfloat>(_height) - static_cast<GLfloat>(cy);
    glColor4ub(red, green, blue, alpha);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, glY + 0.5f);
    glEnd();

    glPointSize(prevPointSize);
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    static const int numSlices = 72;
    static const GLfloat deltaAngle = 2.0f * std::atan2f(0.0f, -1.0f) / numSlices;
    const GLfloat glY = static_cast<GLfloat>(_height) - static_cast<GLfloat>(cy);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat angle = 0.0f;
    for (int i = 0; i < numSlices; ++i, angle += deltaAngle) {
        glVertex2f(static_cast<GLfloat>(cx) + 0.5f + static_cast<GLfloat>(radius) * std::cosf(angle),
                   glY + 0.5f + static_cast<GLfloat>(radius) * std::sinf(angle));
    }
    glEnd();
}

void Canvas::drawCircleFloat(GLfloat cx, GLfloat cy, GLfloat radius,
                             GLubyte red, GLubyte green, GLubyte blue, GLubyte alpha)
{
    if (radius <= 0.0f)
    {
        return;
    }

    static const int numSlices = 180;
    static const GLfloat deltaAngle = 2.0f * std::atan2f(0.0f, -1.0f) / numSlices;
    const GLfloat glY = static_cast<GLfloat>(_height) - cy;
    glColor4ub(red, green, blue, alpha);
    glBegin(GL_LINE_LOOP);
    GLfloat angle = 0.0f;
    for (int i = 0; i < numSlices; ++i, angle += deltaAngle)
    {
        glVertex2f(cx + 0.5f + radius * std::cosf(angle),
                   glY + 0.5f + radius * std::sinf(angle));
    }
    glEnd();
}

void Canvas::drawEllipseFloat(GLfloat cx, GLfloat cy, GLfloat semiMajor, GLfloat semiMinor, GLfloat angleRadians,
                              GLubyte red, GLubyte green, GLubyte blue, GLubyte alpha)
{
    if (semiMajor <= 0.0f || semiMinor <= 0.0f)
    {
        return;
    }

    static const int numSlices = 180;
    static const GLfloat deltaAngle = 2.0f * std::atan2f(0.0f, -1.0f) / numSlices;
    const GLfloat cosPhi = std::cosf(angleRadians);
    const GLfloat sinPhi = std::sinf(angleRadians);
    const GLfloat glY = static_cast<GLfloat>(_height) - cy;

    glColor4ub(red, green, blue, alpha);
    glBegin(GL_LINE_LOOP);
    GLfloat t = 0.0f;
    for (int i = 0; i < numSlices; ++i, t += deltaAngle)
    {
        const GLfloat localX = semiMajor * std::cosf(t);
        const GLfloat localY = semiMinor * std::sinf(t);
        const GLfloat dx = localX * cosPhi - localY * sinPhi;
        const GLfloat dy = localX * sinPhi + localY * cosPhi;
        glVertex2f(cx + 0.5f + dx, glY + 0.5f - dy);
    }
    glEnd();
}

void Canvas::drawLine(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2,
                      GLubyte red, GLubyte green, GLubyte blue, GLubyte alpha)
{
    const GLfloat glY1 = static_cast<GLfloat>(_height) - y1;
    const GLfloat glY2 = static_cast<GLfloat>(_height) - y2;
    glColor4ub(red, green, blue, alpha);
    glBegin(GL_LINES);
    glVertex2f(x1 + 0.5f, glY1 + 0.5f);
    glVertex2f(x2 + 0.5f, glY2 + 0.5f);
    glEnd();
}

void Canvas::drawCrosshair(GLfloat cx, GLfloat cy, GLfloat armLength,
                           GLubyte red, GLubyte green, GLubyte blue, GLubyte alpha)
{
    GLfloat prevWidth = 1.3f;
    glGetFloatv(GL_LINE_WIDTH, &prevWidth);
    glLineWidth(1.4f);

    drawLine(cx - armLength, cy, cx + armLength, cy, red, green, blue, alpha);
    drawLine(cx, cy - armLength, cx, cy + armLength, red, green, blue, alpha);

    glLineWidth(prevWidth);
}

void Canvas::drawRoundedPanel(GLfloat x, GLfloat y, GLfloat width, GLfloat height, GLfloat radius,
                              GLubyte fillR, GLubyte fillG, GLubyte fillB, GLubyte fillA,
                              GLubyte borderR, GLubyte borderG, GLubyte borderB, GLubyte borderA)
{
    if (width <= 2.0f || height <= 2.0f)
    {
        return;
    }

    const GLfloat r = (std::min)(radius, 0.45f * (std::min)(width, height));
    const GLfloat pi = std::atan2f(0.0f, -1.0f);
    static const int cornerSteps = 8;

    const GLfloat xLeft = x;
    const GLfloat xRight = x + width;
    const GLfloat yTop = static_cast<GLfloat>(_height) - y;
    const GLfloat yBottom = static_cast<GLfloat>(_height) - (y + height);

    // Corner centers in OpenGL (+Y up) coordinates:
    // Top-right, top-left, bottom-left, bottom-right.
    const GLfloat cx[4] = { xRight - r, xLeft + r, xLeft + r, xRight - r };
    const GLfloat cy[4] = { yTop - r,   yTop - r,  yBottom + r, yBottom + r };
    const GLfloat startAng[4] = { 0.0f, 0.5f * pi, pi, 1.5f * pi };

    glColor4ub(fillR, fillG, fillB, fillA);
    glBegin(GL_POLYGON);
    for (int c = 0; c < 4; ++c)
    {
        for (int i = 0; i <= cornerSteps; ++i)
        {
            const GLfloat a = startAng[c] + (0.5f * pi) * (static_cast<GLfloat>(i) / cornerSteps);
            glVertex2f(cx[c] + r * std::cosf(a), cy[c] + r * std::sinf(a));
        }
    }
    glEnd();

    GLfloat prevWidth = 1.3f;
    glGetFloatv(GL_LINE_WIDTH, &prevWidth);
    glLineWidth(1.0f);
    glColor4ub(borderR, borderG, borderB, borderA);
    glBegin(GL_LINE_LOOP);
    for (int c = 0; c < 4; ++c)
    {
        for (int i = 0; i <= cornerSteps; ++i)
        {
            const GLfloat a = startAng[c] + (0.5f * pi) * (static_cast<GLfloat>(i) / cornerSteps);
            glVertex2f(cx[c] + r * std::cosf(a), cy[c] + r * std::sinf(a));
        }
    }
    glEnd();
    glLineWidth(prevWidth);
}

void Canvas::drawText(GLfloat x, GLfloat y, const std::string& text, void* font,
                      GLubyte red, GLubyte green, GLubyte blue)
{
    if (_width == 0 || _height == 0 || text.empty())
    {
        return;
    }

    const GLfloat clampedX = (std::max)(2.0f, (std::min)(static_cast<GLfloat>(_width) - 4.0f, x));
    const GLfloat glY = (std::max)(4.0f, (std::min)(static_cast<GLfloat>(_height) - 4.0f,
                                                     static_cast<GLfloat>(_height) - y));

    glColor3ub(red, green, blue);
    glRasterPos2f(clampedX, glY);
    for (size_t i = 0; i < text.size(); ++i)
    {
        glutBitmapCharacter(font, static_cast<unsigned char>(text[i]));
    }
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    onReshape(_width, _height);
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    if (width <= 0 || height <= 0)
    {
        return;
    }
    Canvas::GetInstance().reshape(static_cast<GLuint>(width), static_cast<GLuint>(height));
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMotion(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat pointSize = 9.5f;
    static const GLfloat lineWidth = 1.4f;
    // Deep dark navy canvas background (#0B1120).
    static const GLfloat backColor[4] = { 0.043f, 0.067f, 0.125f, 1.0f };
    _width = width;
    _height = height;
    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    glPointSize(pointSize);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glLineWidth(lineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
