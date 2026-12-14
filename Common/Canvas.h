#ifndef Canvas_h
#define Canvas_h

#include <string>
#include <memory>
#include "glut.h"

//! Canvas represents a 2D window with built-in support for drawing points and circles, as well as
//! receiving and processing window refresh, window resize, mouse input, and keyboard input events.
//! The canvas coordinate system origin is located in the upper left hand corner with the X axis 
//! pointing right and the Y axis pointing down.
class Canvas
{
public:
    //! Default destructor.
    virtual ~Canvas();
    //! Create a canvas of a specific initial size displaying the given text string in the title bar.
    //! \param width    Initial canvas width in pixels.
    //! \param height   Initial canvas height in pixels.
    //! \param title    Canvas title string.
    void create(GLuint width, GLuint height, const std::string& title);
    //! Receive window resize events.
    //! \param width    New window width in pixels.
    //! \param height   New window height in pixels.
    void reshape(GLuint width, GLuint height);
    //! Hook invoked after reshape completes so derived classes can update layout.
    //! \param width    New window width in pixels.
    //! \param height   New window height in pixels.
    virtual void onReshape(GLuint width, GLuint height);
    //! Receive a window refresh event and redraw the entire canvas.
    virtual void display() = 0;
    //! Receive and process keyboard input events.
    //! \param key      Keyboard character.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;
    //! Receive and process mouse input events.
    //! \param button   Which mouse button the event is generated for,
    //!                 one of GLUT_LEFT_BUTTON, GLUT_MIDDLE_BUTTON, or GLUT_RIGHT_BUTTON.
    //! \param state    Mouse button state, one of GLUT_UP or GLUT_DOWN.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    //! Receive and process mouse drag (active motion) events while a mouse button is held down.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseMotion(int x, int y);
    //! Access the singleton canvas instance.
    static Canvas& GetInstance();
protected:
    //! Default constructor, protected for singleton object.
    Canvas();
    //! Disable copy constructor for singleton object.
    Canvas(const Canvas&) = delete;
    //! Disable assignment operator for singleton object.
    Canvas& operator=(const Canvas&) = delete;
    //! Trigger a window refresh event to redraw the canvas.
    void refresh();
    //! Clear the canvas to the background color.
    void clear();
    //! Show the canvas on the screen.
    void swapBuffers();
    //! Draw a point on the canvas at the specified location using the given RGB color.
    void drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw an antialiased point with custom pixel diameter and alpha.
    void drawPointStyled(GLfloat cx, GLint cy, GLfloat pointSize,
                         GLubyte red, GLubyte green, GLubyte blue, GLubyte alpha = 255);
    //! Draw a circle on the canvas at the specified location with the given radius and RGB color.
    void drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a floating-point precision circle without rounding center or radius to integers.
    void drawCircleFloat(GLfloat cx, GLfloat cy, GLfloat radius,
                         GLubyte red, GLubyte green, GLubyte blue, GLubyte alpha = 255);
    //! Draw a rotated floating-point precision ellipse.
    void drawEllipseFloat(GLfloat cx, GLfloat cy, GLfloat semiMajor, GLfloat semiMinor, GLfloat angleRadians,
                          GLubyte red, GLubyte green, GLubyte blue, GLubyte alpha = 255);
    //! Draw a straight antialiased line segment in canvas coordinates.
    void drawLine(GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2,
                  GLubyte red, GLubyte green, GLubyte blue, GLubyte alpha = 255);
    //! Draw a crosshair marker at the given canvas coordinates.
    void drawCrosshair(GLfloat cx, GLfloat cy, GLfloat armLength,
                       GLubyte red, GLubyte green, GLubyte blue, GLubyte alpha = 255);
    //! Draw a rounded rectangle panel with fill and 1px border in canvas coordinates.
    void drawRoundedPanel(GLfloat x, GLfloat y, GLfloat width, GLfloat height, GLfloat radius,
                          GLubyte fillR, GLubyte fillG, GLubyte fillB, GLubyte fillA,
                          GLubyte borderR, GLubyte borderG, GLubyte borderB, GLubyte borderA);
    //! Draw bitmap text at canvas pixel coordinates (x, y).
    void drawText(GLfloat x, GLfloat y, const std::string& text, void* font,
                  GLubyte red, GLubyte green, GLubyte blue);
    //! Set the singleton canvas instance.
    static void SetInstance(Canvas* instance);
protected:
    GLuint _width;
    GLuint _height;
    static std::unique_ptr<Canvas> _instance;
};

#endif // Canvas_h
