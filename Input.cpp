// Input.cpp
#include "Input.h"
#include <easyx.h>
#include <iostream>

Input::Input() :
    mouseX(0),
    mouseY(0),
    mouseDeltaX(0),
    prevMouseX(0),
    mouseSensitivity(Config::DEFAULT_MOUSE_SENSITIVITY),
    mouseWheelDelta(0),
    centerMouse(true) {
    memset(keyStates, 0, sizeof(keyStates));
    memset(prevKeyStates, 0, sizeof(prevKeyStates));
 
    mouseLeftDown = false;
    mouseRightDown = false;
    mouseMiddleDown = false;  
}

void Input::update() {
    memcpy(prevKeyStates, keyStates, sizeof(keyStates));
    prevMouseX = mouseX;

    // 处理所有待处理的消息
    ExMessage msg;
    mouseWheelDelta = 0;

    // 获取并处理所有待处理的消息
    while (peekmessage(&msg, EX_KEY | EX_MOUSE | EX_CHAR)) {
        switch (msg.message) {
        case WM_KEYDOWN:
            keyStates[msg.vkcode] = true;
            break;

        case WM_KEYUP:
            keyStates[msg.vkcode] = false;
            break;

        case WM_CHAR:
        {
            char ch = (char)msg.ch;
            // 只处理可打印字符
            if (ch >= 32 && ch <= 126) {
                charInputQueue.push(ch);
            }
        }
        break;

        case WM_MOUSEMOVE:
            mouseX = msg.x;
            mouseY = msg.y;
            break;

        case WM_MOUSEWHEEL:
            mouseWheelDelta += msg.wheel / 120;
            break;

        case WM_LBUTTONDOWN:
            mouseLeftDown = true;
            break;

        case WM_LBUTTONUP:
            mouseLeftDown = false;
            break;

        case WM_RBUTTONDOWN:
            mouseRightDown = true;
            break;

        case WM_RBUTTONUP:
            mouseRightDown = false;
            break;

        case WM_MBUTTONDOWN:
            mouseMiddleDown = true;
            keyStates[VK_MBUTTON] = true;
            break;

        case WM_MBUTTONUP:
            mouseMiddleDown = false;
            keyStates[VK_MBUTTON] = false;
            break;
        }
    }
 
    if (centerMouse) {
        mouseDeltaX = prevMouseX - mouseX;
 
        int centerX = getwidth() / 2;
        int centerY = getheight() / 2;

        // 使用EasyX的消息系统更新鼠标位置
        flushmessage(EX_MOUSE);

        // 使用Windows API设置鼠标位置
        POINT center = { centerX, centerY };
        HWND hwnd = GetHWnd();
        ClientToScreen(hwnd, &center);
        SetCursorPos(center.x, center.y);
  
        mouseX = centerX;
        mouseY = centerY;
    }
    else {
        mouseDeltaX = 0;
    }
}

bool Input::isKeyDown(int key) const {
    return keyStates[key];
}

bool Input::isKeyPressed(int key) const {
    return keyStates[key] && !prevKeyStates[key];
}

bool Input::isKeyReleased(int key) const {
    return !keyStates[key] && prevKeyStates[key];
}

int Input::getMouseDeltaX() const {
    return mouseDeltaX;
}

float Input::getMouseDeltaXf() const {
    return static_cast<float>(mouseDeltaX) * mouseSensitivity;
}

int Input::getMouseX() const {
    return mouseX;
}

int Input::getMouseY() const {
    return mouseY;
}

int Input::getMouseWheelDelta() const {
    return mouseWheelDelta;
}

bool Input::isMouseLeftPressed() const {
    return mouseLeftDown;
}

bool Input::isMouseRightPressed() const {
    return mouseRightDown;
}

bool Input::isMouseMiddlePressed() const {
    return mouseMiddleDown;
}

bool Input::hasCharInput() const {
    return !charInputQueue.empty();
}

char Input::getNextChar() const {
    if (!charInputQueue.empty()) {
        char ch = charInputQueue.front();
        charInputQueue.pop(); 
        return ch;
    }
    return '\0';
}

void Input::clearCharInput() const {
    while (!charInputQueue.empty()) {
        charInputQueue.pop();  
    }
}

void Input::setMouseSensitivity(float sensitivity) {
    mouseSensitivity = sensitivity;
}

void Input::setCenterMouse(bool center) {
    centerMouse = center;
 
    if (center) {
        int centerX = getwidth() / 2;
        int centerY = getheight() / 2;

        POINT center = { centerX, centerY };
        HWND hwnd = GetHWnd();
        ClientToScreen(hwnd, &center);
        SetCursorPos(center.x, center.y);
 
        mouseX = centerX;
        prevMouseX = centerX;
        mouseDeltaX = 0;
 
        flushmessage(EX_MOUSE);
    }
}

void Input::showCursor(bool show) {
    ::ShowCursor(show);
}
 
void Input::resetInputState() {
    memset(keyStates, 0, sizeof(keyStates));
    memset(prevKeyStates, 0, sizeof(prevKeyStates));
 
    resetMouseButtons();
    mouseDeltaX = 0;
    mouseWheelDelta = 0;
 
    clearCharInput();
    flushmessage(EX_KEY | EX_MOUSE | EX_CHAR);
}

void Input::resetMouseButtons() {
    mouseLeftDown = false;
    mouseRightDown = false;
    mouseMiddleDown = false;
    flushmessage(EX_MOUSE);
}