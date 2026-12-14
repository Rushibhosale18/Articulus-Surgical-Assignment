#include "MyCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    glutInit(&argc, argv);

    MyCanvas* canvas = new MyCanvas();
    canvas->create(600, 680, "Articulus Assignment - Problem 2: Best-Fit Circle & Ellipse");

    std::cout << "Problem 2: Best-Fit Circle (with Extra Credit Best-Fit Ellipse)\n"
              << "  - Left click grid points to toggle selection (gray <-> blue).\n"
              << "  - Press 'G' to compute and display the best-fit circle (blue).\n"
              << "  - Press 'E' to compute and display the best-fit ellipse (green, Extra Credit).\n"
              << "  - Press 'C' to clear all selections and fitted geometry.\n"
              << "  - Press 'ESC' to exit." << std::endl;

    glutMainLoop();
    return 0;
}
