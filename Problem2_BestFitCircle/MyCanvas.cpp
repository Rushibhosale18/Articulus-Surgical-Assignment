#include "MyCanvas.h"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>

MyCanvas::MyCanvas()
    : _hasFittedCircle(false)
    , _hasFittedEllipse(false)
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::clearAll()
{
    _grid.clearSelection();
    _circleResult.reset();
    _ellipseResult.reset();
    _hasFittedCircle = false;
    _hasFittedEllipse = false;
    _statusError.clear();
}

void MyCanvas::fitBestCircle()
{
    _statusError.clear();
    const std::vector<GeometryUtils::Point2D> selected = _grid.getSelectedCoordinates();
    const CircleFitter::FitResult result = CircleFitter::fit(selected);

    if (!result.success)
    {
        _hasFittedCircle = false;
        _circleResult.reset();
        _statusError = result.errorMessage;
        std::cerr << "[Problem 2] Circle fit failed (" << selected.size()
                  << " point(s) selected): " << result.errorMessage << std::endl;
        return;
    }

    _circleResult = result;
    _hasFittedCircle = true;
    std::cout << "[Problem 2] Best-Fit Circle (" << selected.size() << " points): "
              << "Center=(" << _circleResult.centerX << ", " << _circleResult.centerY
              << "), Radius=" << _circleResult.radius
              << ", RMS Residual=" << _circleResult.rmsResidual << std::endl;
}

void MyCanvas::fitBestEllipse()
{
    _statusError.clear();
    const std::vector<GeometryUtils::Point2D> selected = _grid.getSelectedCoordinates();
    const EllipseFitter::FitResult result = EllipseFitter::fit(selected);

    if (!result.success)
    {
        _hasFittedEllipse = false;
        _ellipseResult.reset();
        _statusError = result.errorMessage;
        std::cerr << "[Extra Credit] Ellipse fit failed (" << selected.size()
                  << " point(s) selected): " << result.errorMessage << std::endl;
        return;
    }

    _ellipseResult = result;
    _hasFittedEllipse = true;
    const double angleDegrees = _ellipseResult.angleRadians * (180.0 / GeometryUtils::PI);
    std::cout << "[Extra Credit] Best-Fit Ellipse (" << selected.size() << " points): "
              << "Center=(" << _ellipseResult.centerX << ", " << _ellipseResult.centerY
              << "), SemiAxes=(" << _ellipseResult.semiMajor << ", " << _ellipseResult.semiMinor
              << "), Angle=" << angleDegrees << " deg"
              << ", RMS Algebraic Error=" << _ellipseResult.rmsAlgebraicError << std::endl;
}

void MyCanvas::onReshape(GLuint width, GLuint height)
{
    _grid.updateLayout(width, height, TOP_HUD_HEIGHT, BOTTOM_HUD_HEIGHT);
    if (_hasFittedCircle)
    {
        const CircleFitter::FitResult updated = CircleFitter::fit(_grid.getSelectedCoordinates());
        if (updated.success)
        {
            _circleResult = updated;
        }
        else
        {
            _hasFittedCircle = false;
            _circleResult.reset();
        }
    }
    if (_hasFittedEllipse)
    {
        const EllipseFitter::FitResult updated = EllipseFitter::fit(_grid.getSelectedCoordinates());
        if (updated.success)
        {
            _ellipseResult = updated;
        }
        else
        {
            _hasFittedEllipse = false;
            _ellipseResult.reset();
        }
    }
}

void MyCanvas::renderGridBackdrop()
{
    double minX = 0.0, minY = 0.0, maxX = 0.0, maxY = 0.0;
    _grid.getBounds(minX, minY, maxX, maxY);
    const double pad = _grid.getSpacing() * 0.72;

    drawRoundedPanel(static_cast<GLfloat>(minX - pad),
                     static_cast<GLfloat>(minY - pad),
                     static_cast<GLfloat>((maxX - minX) + 2.0 * pad),
                     static_cast<GLfloat>((maxY - minY) + 2.0 * pad),
                     10.0f,
                     15, 23, 42, 235,
                     42, 59, 99, 220);

    GLfloat prevWidth = 1.4f;
    glGetFloatv(GL_LINE_WIDTH, &prevWidth);
    glLineWidth(1.0f);

    const std::vector<GridModel::GridPoint>& points = _grid.getPoints();
    for (int r = 0; r < GridModel::GRID_ROWS; ++r)
    {
        const GridModel::GridPoint& rowStart = points[static_cast<size_t>(r * GridModel::GRID_COLUMNS)];
        const GridModel::GridPoint& rowEnd = points[static_cast<size_t>(r * GridModel::GRID_COLUMNS + (GridModel::GRID_COLUMNS - 1))];
        drawLine(static_cast<GLfloat>(rowStart.x), static_cast<GLfloat>(rowStart.y),
                 static_cast<GLfloat>(rowEnd.x), static_cast<GLfloat>(rowEnd.y),
                 36, 52, 84, 120);
    }
    for (int c = 0; c < GridModel::GRID_COLUMNS; ++c)
    {
        const GridModel::GridPoint& colStart = points[static_cast<size_t>(c)];
        const GridModel::GridPoint& colEnd = points[static_cast<size_t>((GridModel::GRID_ROWS - 1) * GridModel::GRID_COLUMNS + c)];
        drawLine(static_cast<GLfloat>(colStart.x), static_cast<GLfloat>(colStart.y),
                 static_cast<GLfloat>(colEnd.x), static_cast<GLfloat>(colEnd.y),
                 36, 52, 84, 120);
    }

    glLineWidth(prevWidth);
}

void MyCanvas::renderHud()
{
    const GLfloat w = static_cast<GLfloat>(_width);
    const GLfloat h = static_cast<GLfloat>(_height);
    const GLfloat margin = 14.0f;

    // Top Header Panel
    drawRoundedPanel(margin, 10.0f, w - 2.0f * margin, 48.0f, 8.0f,
                     17, 27, 51, 245,
                     59, 130, 246, 170);

    drawText(margin + 14.0f, 30.0f, "Articulus C++ | Best-Fit Circle & Ellipse",
             GLUT_BITMAP_HELVETICA_18, 241, 245, 249);
    drawText(margin + 14.0f, 48.0f,
             "Click points to toggle  |  [G] Fit Circle  |  [E] Fit Ellipse  |  [C] Clear  |  [ESC] Exit",
             GLUT_BITMAP_HELVETICA_12, 148, 163, 184);

    // Bottom Status Panel
    const GLfloat footerY = h - 66.0f;
    const GLubyte borderR = _statusError.empty() ? 139 : 239;
    const GLubyte borderG = _statusError.empty() ? 92 : 68;
    const GLubyte borderB = _statusError.empty() ? 246 : 68;

    drawRoundedPanel(margin, footerY, w - 2.0f * margin, 54.0f, 8.0f,
                     17, 27, 51, 245,
                     borderR, borderG, borderB, 190);

    const int selectedCount = _grid.getSelectedCount();
    std::ostringstream line1;
    std::ostringstream line2;
    line1 << std::fixed << std::setprecision(1);
    line2 << std::fixed << std::setprecision(2);

    if (!_statusError.empty())
    {
        line1 << "Selected: " << selectedCount << " / 400 pts  |  Fit Failed";
        line2 << "Error: " << _statusError;
        drawText(margin + 14.0f, footerY + 21.0f, line1.str(), GLUT_BITMAP_HELVETICA_12, 252, 165, 165);
        drawText(margin + 14.0f, footerY + 40.0f, line2.str(), GLUT_BITMAP_HELVETICA_12, 248, 113, 113);
        return;
    }

    if (_hasFittedCircle && _circleResult.success && _hasFittedEllipse && _ellipseResult.success)
    {
        const double angleDeg = _ellipseResult.angleRadians * (180.0 / GeometryUtils::PI);
        line1 << "Circle: C(" << _circleResult.centerX << ", " << _circleResult.centerY
              << ") R=" << _circleResult.radius << " RMS=" << std::setprecision(2) << _circleResult.rmsResidual;
        line2 << std::setprecision(1)
              << "Ellipse: C(" << _ellipseResult.centerX << ", " << _ellipseResult.centerY
              << ") a=" << _ellipseResult.semiMajor << " b=" << _ellipseResult.semiMinor
              << " Ang=" << angleDeg << " deg";
        drawText(margin + 14.0f, footerY + 21.0f, line1.str(), GLUT_BITMAP_HELVETICA_12, 147, 197, 253);
        drawText(margin + 14.0f, footerY + 40.0f, line2.str(), GLUT_BITMAP_HELVETICA_12, 134, 239, 172);
    }
    else if (_hasFittedCircle && _circleResult.success)
    {
        line1 << "Best-Fit Circle (" << selectedCount << " pts)  |  Center: ("
              << _circleResult.centerX << ", " << _circleResult.centerY << ")";
        line2 << std::setprecision(2) << "Radius: " << _circleResult.radius
              << " px  |  RMS Residual: " << _circleResult.rmsResidual << " px";
        drawText(margin + 14.0f, footerY + 21.0f, line1.str(), GLUT_BITMAP_HELVETICA_12, 147, 197, 253);
        drawText(margin + 14.0f, footerY + 40.0f, line2.str(), GLUT_BITMAP_HELVETICA_12, 226, 232, 240);
    }
    else if (_hasFittedEllipse && _ellipseResult.success)
    {
        const double angleDeg = _ellipseResult.angleRadians * (180.0 / GeometryUtils::PI);
        line1 << "Best-Fit Ellipse (" << selectedCount << " pts)  |  Center: ("
              << _ellipseResult.centerX << ", " << _ellipseResult.centerY << ")";
        line2 << std::setprecision(1) << "Semi-Major: " << _ellipseResult.semiMajor
              << " px  |  Semi-Minor: " << _ellipseResult.semiMinor
              << " px  |  Angle: " << angleDeg << " deg";
        drawText(margin + 14.0f, footerY + 21.0f, line1.str(), GLUT_BITMAP_HELVETICA_12, 134, 239, 172);
        drawText(margin + 14.0f, footerY + 40.0f, line2.str(), GLUT_BITMAP_HELVETICA_12, 226, 232, 240);
    }
    else
    {
        line1 << "Selected: " << selectedCount << " / 400 pts";
        line2 << "Click points (blue = selected), then press [G] for Circle or [E] for Ellipse.";
        drawText(margin + 14.0f, footerY + 21.0f, line1.str(), GLUT_BITMAP_HELVETICA_12, 147, 197, 253);
        drawText(margin + 14.0f, footerY + 40.0f, line2.str(), GLUT_BITMAP_HELVETICA_12, 148, 163, 184);
    }
}

void MyCanvas::display()
{
    if (_width > 0 && _height > 0 && _grid.getSpacing() <= 0.0)
    {
        _grid.updateLayout(_width, _height, TOP_HUD_HEIGHT, BOTTOM_HUD_HEIGHT);
    }

    clear();

    // 1. Draw framed grid backdrop and subtle lattice lines.
    renderGridBackdrop();

    // 2. Draw all 400 grid points (slate-gray when unselected, luminous blue when selected).
    const std::vector<GridModel::GridPoint>& points = _grid.getPoints();
    for (size_t i = 0; i < points.size(); ++i)
    {
        const GLint px = static_cast<GLint>(std::floor(points[i].x + 0.5));
        const GLint py = static_cast<GLint>(std::floor(points[i].y + 0.5));
        if (points[i].selected)
        {
            drawPointStyled(static_cast<GLfloat>(px), py, 15.0f, 59, 130, 246, 95);
            drawPoint(px, py, 59, 130, 246);
        }
        else
        {
            drawPoint(px, py, 132, 146, 172);
        }
    }

    GLfloat prevLineWidth = 1.4f;
    glGetFloatv(GL_LINE_WIDTH, &prevLineWidth);

    // 3. Draw fitted circle (blue) if valid.
    if (_hasFittedCircle && _circleResult.success)
    {
        drawCrosshair(static_cast<GLfloat>(_circleResult.centerX),
                      static_cast<GLfloat>(_circleResult.centerY),
                      5.0f, 96, 165, 250, 220);
        glLineWidth(2.6f);
        drawCircleFloat(static_cast<GLfloat>(_circleResult.centerX),
                        static_cast<GLfloat>(_circleResult.centerY),
                        static_cast<GLfloat>(_circleResult.radius),
                        59, 130, 246, 255);
    }

    // 4. Draw fitted ellipse (emerald green, extra credit) if valid.
    if (_hasFittedEllipse && _ellipseResult.success)
    {
        drawCrosshair(static_cast<GLfloat>(_ellipseResult.centerX),
                      static_cast<GLfloat>(_ellipseResult.centerY),
                      5.0f, 74, 222, 128, 220);
        glLineWidth(2.6f);
        drawEllipseFloat(static_cast<GLfloat>(_ellipseResult.centerX),
                         static_cast<GLfloat>(_ellipseResult.centerY),
                         static_cast<GLfloat>(_ellipseResult.semiMajor),
                         static_cast<GLfloat>(_ellipseResult.semiMinor),
                         static_cast<GLfloat>(_ellipseResult.angleRadians),
                         34, 197, 94, 255);
    }

    glLineWidth(prevLineWidth);

    // 5. Draw header and footer HUD overlays.
    renderHud();

    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN)
    {
        return;
    }

    if (_grid.togglePointAt(static_cast<double>(x), static_cast<double>(y)))
    {
        _statusError.clear();
        refresh();
    }
}

void MyCanvas::onKeyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;

    switch (key)
    {
    case 'g':
    case 'G':
        fitBestCircle();
        refresh();
        break;
    case 'e':
    case 'E':
        fitBestEllipse();
        refresh();
        break;
    case 'c':
    case 'C':
        clearAll();
        std::cout << "[Problem 2] Selection and fitted geometry cleared." << std::endl;
        refresh();
        break;
    case 27: // ESC
        exit(0);
        break;
    default:
        break;
    }
}
