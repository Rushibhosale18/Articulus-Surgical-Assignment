#include "MyCanvas.h"
#include "GeometryUtils.h"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>

MyCanvas::MyCanvas()
    : _isDragging(false)
    , _hasFinalCircle(false)
    , _centerX(0.0)
    , _centerY(0.0)
    , _currentRadius(0.0)
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::resetAll()
{
    _isDragging = false;
    _hasFinalCircle = false;
    _centerX = 0.0;
    _centerY = 0.0;
    _currentRadius = 0.0;
    _result.reset();
    _grid.clearSelection();
}

void MyCanvas::onReshape(GLuint width, GLuint height)
{
    _grid.updateLayout(width, height, TOP_HUD_HEIGHT, BOTTOM_HUD_HEIGHT);
    if (_hasFinalCircle)
    {
        CircleRasterizer::rasterize(_grid, _centerX, _centerY, _currentRadius, _result);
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

    // Subtle coordinate lattice lines behind the 20x20 grid points.
    GLfloat prevWidth = 1.3f;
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

    drawText(margin + 14.0f, 30.0f, "Articulus C++ | Circle Rasterization",
             GLUT_BITMAP_HELVETICA_18, 241, 245, 249);
    drawText(margin + 14.0f, 48.0f,
             "Drag on grid to draw circle  |  [C] Reset  |  [ESC] Exit",
             GLUT_BITMAP_HELVETICA_12, 148, 163, 184);

    // Bottom Status Panel
    const GLfloat footerY = h - 66.0f;
    drawRoundedPanel(margin, footerY, w - 2.0f * margin, 54.0f, 8.0f,
                     17, 27, 51, 245,
                     139, 92, 246, 170);

    std::ostringstream line1;
    std::ostringstream line2;
    line1 << std::fixed << std::setprecision(1);
    line2 << std::fixed << std::setprecision(1);

    if (_isDragging)
    {
        line1 << "Previewing Circle  |  Center: (" << _centerX << ", " << _centerY
              << ")  |  Radius: " << _currentRadius << " px";
        line2 << "Release left mouse button to rasterize nearest grid points.";
        drawText(margin + 14.0f, footerY + 21.0f, line1.str(), GLUT_BITMAP_HELVETICA_12, 147, 197, 253);
        drawText(margin + 14.0f, footerY + 40.0f, line2.str(), GLUT_BITMAP_HELVETICA_12, 196, 181, 253);
    }
    else if (_hasFinalCircle)
    {
        line1 << "Center: (" << _result.centerX << ", " << _result.centerY
              << ")  |  Orig R: " << _result.originalRadius
              << " px  |  Selected: " << _result.selectedPointIndices.size() << " pts";
        if (_result.hasSelectedPoints)
        {
            line2 << "Inner R: " << _result.innerRadius << " px  |  Outer R: "
                  << _result.outerRadius << " px   [Blue: Original & Points | Red: Bounds]";
        }
        else
        {
            line2 << "No grid points within radial error threshold (circle empty or outside grid).";
        }
        drawText(margin + 14.0f, footerY + 21.0f, line1.str(), GLUT_BITMAP_HELVETICA_12, 226, 232, 240);
        drawText(margin + 14.0f, footerY + 40.0f, line2.str(), GLUT_BITMAP_HELVETICA_12, 252, 165, 165);
    }
    else
    {
        line1 << "Ready  |  20 x 20 Grid (400 Points)";
        line2 << "Left-click and drag anywhere to define an un-snapped center and radius.";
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

    // 2. Draw all 400 grid points (slate-gray by default, luminous blue when selected).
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

    // 3. Draw temporary preview circle while dragging, or final circle + inner/outer bounds.
    if (_isDragging)
    {
        drawCrosshair(static_cast<GLfloat>(_centerX), static_cast<GLfloat>(_centerY), 5.0f, 167, 139, 250, 220);
        if (_currentRadius > 0.0)
        {
            glLineWidth(1.8f);
            drawCircleFloat(static_cast<GLfloat>(_centerX),
                            static_cast<GLfloat>(_centerY),
                            static_cast<GLfloat>(_currentRadius),
                            96, 165, 250, 230);
        }
    }
    else if (_hasFinalCircle)
    {
        drawCrosshair(static_cast<GLfloat>(_result.centerX), static_cast<GLfloat>(_result.centerY), 5.0f, 167, 139, 250, 220);
        if (_result.originalRadius > 0.0)
        {
            glLineWidth(3.2f);
            drawCircleFloat(static_cast<GLfloat>(_result.centerX),
                            static_cast<GLfloat>(_result.centerY),
                            static_cast<GLfloat>(_result.originalRadius),
                            59, 130, 246, 255);
        }

        if (_result.hasSelectedPoints)
        {
            glLineWidth(1.35f);
            if (_result.innerRadius > 0.0)
            {
                drawCircleFloat(static_cast<GLfloat>(_result.centerX),
                                static_cast<GLfloat>(_result.centerY),
                                static_cast<GLfloat>(_result.innerRadius),
                                248, 81, 73, 240);
            }
            if (_result.outerRadius > 0.0)
            {
                drawCircleFloat(static_cast<GLfloat>(_result.centerX),
                                static_cast<GLfloat>(_result.centerY),
                                static_cast<GLfloat>(_result.outerRadius),
                                248, 81, 73, 240);
            }
        }
    }

    glLineWidth(prevLineWidth);

    // 4. Draw header and footer HUD overlays.
    renderHud();

    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON)
    {
        return;
    }

    const double mouseX = static_cast<double>(x);
    const double mouseY = static_cast<double>(y);

    if (state == GLUT_DOWN)
    {
        resetAll();
        _centerX = mouseX;
        _centerY = mouseY;
        _isDragging = true;
        refresh();
    }
    else if (state == GLUT_UP && _isDragging)
    {
        _isDragging = false;
        _currentRadius = GeometryUtils::distance(_centerX, _centerY, mouseX, mouseY);
        CircleRasterizer::rasterize(_grid, _centerX, _centerY, _currentRadius, _result);
        _hasFinalCircle = true;

        std::cout << "[Problem 1] Center=(" << _result.centerX << ", " << _result.centerY
                  << "), Radius=" << _result.originalRadius
                  << ", SelectedPoints=" << _result.selectedPointIndices.size();
        if (_result.hasSelectedPoints)
        {
            std::cout << ", InnerRadius=" << _result.innerRadius
                      << ", OuterRadius=" << _result.outerRadius;
        }
        else
        {
            std::cout << " (no grid points matched circumference threshold)";
        }
        std::cout << std::endl;

        refresh();
    }
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (!_isDragging)
    {
        return;
    }

    _currentRadius = GeometryUtils::distance(_centerX, _centerY,
                                             static_cast<double>(x),
                                             static_cast<double>(y));
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;

    switch (key)
    {
    case 'c':
    case 'C':
        resetAll();
        std::cout << "[Problem 1] Canvas reset." << std::endl;
        refresh();
        break;
    case 27: // ESC
        exit(0);
        break;
    default:
        break;
    }
}
