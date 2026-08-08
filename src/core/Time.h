#pragma once
#ifndef TIME_H
#define TIME_H

class Time {
public:
    static void init();
    static void update();
    static void setPaused(bool paused);
    static float getDeltaTime();
    static double getElapsedTime();
    static int getFrameCount();
    static float getFrameRate();
private:
    static double _lastFrameTime;
    static float _deltaTime;
    static double _elapsedTime;
    static int _frameCount;
    static bool _isPaused;
};

#endif
