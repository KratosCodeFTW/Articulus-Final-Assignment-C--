
#include "MyCanvas.h"
#include <iostream>
#include <cstdlib>
#include <string>
#include <cmath>
#include <algorithm>

MyCanvas::MyCanvas()
{
    initializeGrid();
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::initializeGrid()
{
    gridPoints.clear();

    if (_width == 0 || _height == 0)
        return;

    for (int row = 0; row < 20; row++)
    {
        for (int col = 0; col < 20; col++)
        {
            int x = (col + 1) * _width / 21;
            int y = (row + 1) * _height / 21;

            gridPoints.push_back({ x, y, false });
        }
    }
}

void MyCanvas::display()
{
    clear();

    if (gridPoints.empty())
    {
        initializeGrid();
    }

    int selectedCount = 0;

    for (const auto& point : gridPoints)
    {
        if (point.selected)
        {
            drawPoint(point.x, point.y, 0, 0, 255);
            selectedCount++;
        }
        else
        {
            drawPoint(point.x, point.y, 127, 127, 127);
        }
    }
    if (showBestFitCircle)
    {
        drawCircle(
            static_cast<GLint>(circleCenterX),
            static_cast<GLint>(circleCenterY),
            static_cast<GLuint>(circleRadius),
            255, 0, 0
        );
    }
    std::string text = "Selected Points: " + std::to_string(selectedCount);

    glColor3ub(0, 0, 0);
    glRasterPos2i(10, 10);

    for (char ch : text)
    {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, ch);
    }

    if (isDrawingCircle || hasFinalCircle)
    {
        float radius;

        if (isDrawingCircle)
        {
            float dx = circleCurrentX - circleStartX;
            float dy = circleCurrentY - circleStartY;
            radius = sqrt(dx * dx + dy * dy);
        }
        else
        {
            radius = finalCircleRadius;
        }

        // Draw original circle in thick blue
        glLineWidth(3.0f);

        drawCircle(
            circleStartX,
            circleStartY,
            static_cast<GLuint>(radius),
            0, 0, 255
        );

        glLineWidth(1.0f);

        // Draw inner and outer red circles after final drawing
        if (hasFinalCircle)
        {
            float minRadius = 1000000.0f;
            float maxRadius = 0.0f;
            bool foundPoint = false;

            for (const auto& point : gridPoints)
            {
                if (point.selected)
                {
                    float dx = point.x - circleStartX;
                    float dy = point.y - circleStartY;

                    float distance = sqrt(dx * dx + dy * dy);

                    if (distance < minRadius)
                        minRadius = distance;

                    if (distance > maxRadius)
                        maxRadius = distance;

                    foundPoint = true;
                }
            }

            if (foundPoint)
            {
                // Inner red circle
                drawCircle(
                    circleStartX,
                    circleStartY,
                    static_cast<GLuint>(minRadius),
                    255, 0, 0
                );

                // Outer red circle
                drawCircle(
                    circleStartX,
                    circleStartY,
                    static_cast<GLuint>(maxRadius),
                    255, 0, 0
                );
            }
        }
    }

    swapBuffers();
}



void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON)
    {
        if (state == GLUT_DOWN)
        {
            isDrawingCircle = true;
            hasFinalCircle = false;

            // Clear previous circle and selected points
            for (auto& point : gridPoints)
                point.selected = false;

            circleStartX = x;
            circleStartY = y;
            circleCurrentX = x;
            circleCurrentY = y;

            showBestFitCircle = false;
        }
        else if (state == GLUT_UP && isDrawingCircle)
        {
            isDrawingCircle = false;

            circleCurrentX = x;
            circleCurrentY = y;

            float dx = x - circleStartX;
            float dy = y - circleStartY;
            finalCircleRadius = sqrt(dx * dx + dy * dy);

            // Select grid points nearest to the circumference
            for (auto& point : gridPoints)
            {
                float px = point.x - circleStartX;
                float py = point.y - circleStartY;
                float distance = sqrt(px * px + py * py);

                point.selected = (abs(distance - finalCircleRadius) <= 10.0f);
            }

            hasFinalCircle = true;
            refresh();
        }
    }
}

void MyCanvas::onMouseMove(int x, int y)
{
    if (isDrawingCircle)
    {
        circleCurrentX = x;
        circleCurrentY = y;
        refresh();
    }
}

void MyCanvas::onKeyboard(unsigned char key, int x, int y)
{
    switch (key)
    {
    case 'c':
    case 'C':
        for (auto& point : gridPoints)
            point.selected = false;
        showBestFitCircle = false;
        break;

    case 'g':
    case 'G':
        calculateBestFitCircle();
        break;

    case 'a':
    case 'A':
        for (auto& point : gridPoints)
            point.selected = true;
        break;

    case 27:
        exit(0);
        break;
    }

    int selectedCount = 0;

    for (const auto& point : gridPoints)
    {
        if (point.selected)
            selectedCount++;
    }

    std::cout << "Selected Points: " << selectedCount << std::endl;

    refresh();
}

void MyCanvas::calculateBestFitCircle()
{
    std::vector<GridPoint> selected;

    for (const auto& point : gridPoints)
    {
        if (point.selected)
            selected.push_back(point);
    }

    if (selected.size() < 3)
    {
        std::cout << "Select at least 3 points!" << std::endl;
        showBestFitCircle = false;
        return;
    }

    double matrix[3][4] = {};

    for (const auto& point : selected)
    {
        double x = point.x;
        double y = point.y;
        double z = -(x * x + y * y);

        matrix[0][0] += x * x;
        matrix[0][1] += x * y;
        matrix[0][2] += x;
        matrix[0][3] += x * z;

        matrix[1][0] += x * y;
        matrix[1][1] += y * y;
        matrix[1][2] += y;
        matrix[1][3] += y * z;

        matrix[2][0] += x;
        matrix[2][1] += y;
        matrix[2][2] += 1;
        matrix[2][3] += z;
    }

    // Gaussian elimination with partial pivoting
    for (int i = 0; i < 3; i++)
    {
        int pivot = i;

        for (int j = i + 1; j < 3; j++)
        {
            if (std::abs(matrix[j][i]) >
                std::abs(matrix[pivot][i]))
                pivot = j;
        }

        if (std::abs(matrix[pivot][i]) < 1e-10)
        {
            std::cout << "Cannot calculate circle: points are degenerate."
                << std::endl;
            showBestFitCircle = false;
            return;
        }

        for (int k = 0; k < 4; k++)
            std::swap(matrix[i][k], matrix[pivot][k]);

        double divisor = matrix[i][i];

        for (int k = i; k < 4; k++)
            matrix[i][k] /= divisor;

        for (int j = 0; j < 3; j++)
        {
            if (j == i) continue;

            double factor = matrix[j][i];

            for (int k = i; k < 4; k++)
                matrix[j][k] -= factor * matrix[i][k];
        }
    }

    double A = matrix[0][3];
    double B = matrix[1][3];
    double C = matrix[2][3];

    double centerX = -A / 2.0;
    double centerY = -B / 2.0;
    double radiusSquared =
        centerX * centerX + centerY * centerY - C;

    if (radiusSquared <= 0 || !std::isfinite(radiusSquared))
    {
        std::cout << "Invalid circle." << std::endl;
        showBestFitCircle = false;
        return;
    }

    circleCenterX = static_cast<float>(centerX);
    circleCenterY = static_cast<float>(centerY);
    circleRadius = static_cast<float>(std::sqrt(radiusSquared));

    showBestFitCircle = true;

    std::cout << "Best-fit circle calculated!" << std::endl;
    std::cout << "Center: (" << circleCenterX << ", "
        << circleCenterY << ")" << std::endl;
    std::cout << "Radius: " << circleRadius << std::endl;
}