#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "GridModel.h"
#include "CircleFitter.h"
#include "EllipseFitter.h"
#include <string>

//! Application canvas for Problem 2: Interactive Point Selection, Best-Fit Circle ('G'),
//! and Extra Credit Best-Fit Ellipse ('E').
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();

    void display() override;
    void onReshape(GLuint width, GLuint height) override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    static const unsigned int TOP_HUD_HEIGHT = 64;
    static const unsigned int BOTTOM_HUD_HEIGHT = 76;

    void fitBestCircle();
    void fitBestEllipse();
    void clearAll();
    void renderGridBackdrop();
    void renderHud();

    GridModel _grid;
    CircleFitter::FitResult _circleResult;
    EllipseFitter::FitResult _ellipseResult;
    bool _hasFittedCircle;
    bool _hasFittedEllipse;
    std::string _statusError;
};

#endif // MyCanvas_h
