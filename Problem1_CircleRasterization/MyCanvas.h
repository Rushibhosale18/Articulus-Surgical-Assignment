#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "GridModel.h"
#include "CircleRasterizer.h"

//! Application canvas for Problem 1: Interactive Circle Rasterization on a 20x20 grid.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();

    void display() override;
    void onReshape(GLuint width, GLuint height) override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

private:
    static const unsigned int TOP_HUD_HEIGHT = 64;
    static const unsigned int BOTTOM_HUD_HEIGHT = 76;

    void resetAll();
    void renderHud();
    void renderGridBackdrop();

    GridModel _grid;
    CircleRasterizer::RasterizationResult _result;
    bool _isDragging;
    bool _hasFinalCircle;
    double _centerX;
    double _centerY;
    double _currentRadius;
};

#endif // MyCanvas_h
