
#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include <vector>
#include <cstdlib>

class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();

    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMove(int x, int y) override;

private:
    struct GridPoint
    {
        int x;
        int y;
        bool selected;
    };

    std::vector<GridPoint> gridPoints;

    bool showBestFitCircle = false;
    float circleCenterX = 0.0f;
    float circleCenterY = 0.0f;
    float circleRadius = 0.0f;

    bool isDrawingCircle = false;
    int circleStartX = 0;
    int circleStartY = 0;
    int circleCurrentX = 0;
    int circleCurrentY = 0;
    bool hasFinalCircle = false;
    float finalCircleRadius = 0.0f;

    void initializeGrid();
    void calculateBestFitCircle();
};
#endif // MyCanvas_h