#include "Timer.h"
#include <Windows.h>
#include <timeapi.h>
#pragma comment(lib, "winmm.lib") 
 
unsigned int Timer::timerResolution = 1;
bool Timer::timerResolutionSet = false;
 
Timer::Timer() :
    currentTime(0),
    previousTime(0),
    deltaTime(0.0f),
    fixedTimeStep(Config::FIXED_TIME_STEP), 
    accumulatedTime(0.0f),
    fps(0),
    frameCount(0),
    elapsedTime(0.0f),
    secondCounter(0.0f),
    performanceFrequency(0),
    maxFPS(Config::MAX_FPS),
    targetFrameTime(1.0f / Config::MAX_FPS) {
 
    setTimerResolution(1);
 
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    performanceFrequency = static_cast<double>(frequency.QuadPart);
 
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    currentTime = counter.QuadPart;
    previousTime = currentTime;
}

Timer::~Timer() {
    restoreTimerResolution();
}

void Timer::setTimerResolution(unsigned int period) {
    if (!timerResolutionSet) {
        timerResolution = period;
        if (timeBeginPeriod(timerResolution) == TIMERR_NOERROR) {
            timerResolutionSet = true;
        }
    }
}

void Timer::restoreTimerResolution(unsigned int period) {
    if (timerResolutionSet) {
        timeEndPeriod(timerResolution);
        timerResolutionSet = false;
    }
}

void Timer::setMaxFPS(int fps) {
    maxFPS = fps;
    targetFrameTime = 1.0f / static_cast<float>(maxFPS);
}

void Timer::limitFrameRate() {
    if (deltaTime < targetFrameTime) {
        if (timerResolutionSet) {
            setTimerResolution(1);
        }
        double waitTime = targetFrameTime - deltaTime;
        int sleepMs = static_cast<int>((waitTime * 1000) - 1);

        if (sleepMs > 0) {
            Sleep(sleepMs);
        }
        LARGE_INTEGER startTime, currentTime;
        QueryPerformanceCounter(&startTime);

        while (true) {
            QueryPerformanceCounter(&currentTime);
            double elapsed = static_cast<double>(currentTime.QuadPart - startTime.QuadPart) / performanceFrequency;
            if (elapsed >= waitTime) {
                break;
            }
            if ((waitTime - elapsed) > 0.002) {
                Sleep(1);
            }
            else {
                YieldProcessor();
            }
        }
    }
}
 
void Timer::update() {
    previousTime = currentTime;
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    currentTime = counter.QuadPart;
 
    deltaTime = static_cast<float>((currentTime - previousTime) / performanceFrequency);
 
    if (deltaTime > 0.1f) {
        deltaTime = 0.1f;
    }
 
    accumulatedTime += deltaTime;
 
    frameCount++;
    secondCounter += deltaTime;
    elapsedTime += deltaTime;
 
    if (secondCounter >= 1.0f) {
        fps = frameCount;
        frameCount = 0;
        secondCounter -= 1.0f;
    }
    previousTime = currentTime;
}
 
float Timer::getDeltaTime() const {
    return deltaTime;
}
 
int Timer::getFPS() const {
    return fps;
}
 
float Timer::getElapsedTime() const {
    return elapsedTime;
}
 
bool Timer::shouldUpdateFixedStep() {
    if (accumulatedTime >= fixedTimeStep) {
        accumulatedTime -= fixedTimeStep;
        return true;
    }
    return false;
}
 
void Timer::setFixedTimeStep(float timeStep) {
    fixedTimeStep = timeStep;
}
 
float Timer::getFixedTimeStep() const {
    return fixedTimeStep;
}
 
void Timer::reset() {
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    currentTime = counter.QuadPart;
    previousTime = currentTime;
    deltaTime = 0.0f;
    accumulatedTime = 0.0f;
    fps = 0;
    frameCount = 0;
    elapsedTime = 0.0f;
    secondCounter = 0.0f;
}
 
void Timer::sleep(unsigned int milliseconds) {
    Sleep(milliseconds);
}
