#include "MyCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    glutInit(&argc, argv);

    MyCanvas* canvas = new MyCanvas();
    canvas->create(600, 680, "Articulus Assignment - Problem 1: Circle Rasterization");

    std::cout << "Problem 1: Circle Rasterization\n"
              << "  - Left click and drag to define circle center and radius.\n"
              << "  - Release left mouse button to rasterize and show inner/outer circles.\n"
              << "  - Press 'C' to clear, or 'ESC' to exit." << std::endl;

    glutMainLoop();
    return 0;
}
