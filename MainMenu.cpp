#include "MainMenu.h"
#include <easyx.h>
#include <graphics.h>
#include <iostream>
#include <filesystem>
#include <algorithm>
#include <Windows.h>

namespace fs = std::filesystem;

MainMenu::MainMenu() :
    background(nullptr),
    menuWidth(Config::SCREEN_WIDTH),
    menuHeight(Config::SCREEN_HEIGHT),
    screenWidth(Config::SCREEN_WIDTH),
    screenHeight(Config::SCREEN_HEIGHT),
    showingLevelSelection(false),
    selectedLevelIndex(-1),
    levelListOffset(0),
    maxVisibleLevels(12),
    selectedLevelName(""),
    startGameAfterSelection(false)
{
    updateScreenSize();
    recalculateLayout();
    std::string levelDir = getLevelDirectory();
    createDirectories(levelDir);
    refreshLevelList();
    initialize();
}

MainMenu::~MainMenu() {
    if (background) {
        delete background;
        background = nullptr;
    }
}

bool MainMenu::initialize() {
    try {
        char appPath[MAX_PATH];
        GetModuleFileNameA(NULL, appPath, MAX_PATH);
        std::string path(appPath);
        
        size_t lastSlash = path.find_last_of("\\/");
        if (lastSlash != std::string::npos) {
            path = path.substr(0, lastSlash);
            size_t doomSlayerPos = path.find("DoomSlayer");
            if (doomSlayerPos != std::string::npos) {
                path = path.substr(0, doomSlayerPos + 10);
            }
        }
 
        std::string imagePath = path + "\\resources\\textures\\MainMenu.png";
 
        DWORD fileAttributes = GetFileAttributesA(imagePath.c_str());
        if (fileAttributes == INVALID_FILE_ATTRIBUTES) {
            std::cerr << "[MainMenu] 警告: 背景图片不存在 - " << imagePath << std::endl;
            return false;
        }
 
        background = new IMAGE();
        WCHAR wImagePath[MAX_PATH];
        MultiByteToWideChar(CP_ACP, 0, imagePath.c_str(), -1, wImagePath, MAX_PATH);
        loadimage(background, wImagePath, screenWidth, screenHeight);
 
        if (background->getwidth() <= 0 || background->getheight() <= 0) {
            std::cerr << "[MainMenu] 错误: 背景图片加载失败，尺寸无效" << std::endl;
            delete background;
            background = nullptr;
            return false;
        }
        return true;
    }
    catch (std::exception& e) {
        std::cerr << "[MainMenu] 错误: 初始化失败 - " << e.what() << std::endl;
        if (background) {
            delete background;
            background = nullptr;
        }
        return false;
    }
}

void MainMenu::recalculateLayout() {
    int buttonWidth = min(220, max(180, screenWidth / 4));
    int buttonHeight = min(60, max(45, screenHeight / 15));
    int startX = (screenWidth - buttonWidth) / 2;
    int startY = screenHeight * 0.65;  
    int spacing = buttonHeight * 1.3;

    buttons.clear();
    buttons.push_back(Button(startX, startY, buttonWidth, buttonHeight, L"开始游戏"));
    buttons.push_back(Button(startX, startY + spacing, buttonWidth, buttonHeight, L"关卡编辑"));
    buttons.push_back(Button(startX, startY + spacing * 2, buttonWidth, buttonHeight, L"素材编辑"));
    buttons.push_back(Button(startX, startY + spacing * 3, buttonWidth, buttonHeight, L"退出游戏"));
}
 
std::string MainMenu::getLevelDirectory() {
    char appPath[MAX_PATH];
    GetModuleFileNameA(NULL, appPath, MAX_PATH);

    std::string path(appPath);
    size_t lastSlash = path.find_last_of("\\/");
    if (lastSlash != std::string::npos) {
        path = path.substr(0, lastSlash);
        size_t doomSlayerPos = path.find("DoomSlayer");
        if (doomSlayerPos != std::string::npos) {
            path = path.substr(0, doomSlayerPos + 10);
        }
    }

    return path + "\\resources\\levels";
}
 
bool MainMenu::createDirectories(const std::string& path) {
    std::string normalizedPath = path;
    std::replace(normalizedPath.begin(), normalizedPath.end(), '/', '\\');
     
    DWORD fileAttributes = GetFileAttributesA(normalizedPath.c_str());
    if (fileAttributes != INVALID_FILE_ATTRIBUTES &&
        (fileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
        return true;
    }
     
    size_t pos = normalizedPath.find_last_of('\\');
    if (pos != std::string::npos) {
        std::string parentPath = normalizedPath.substr(0, pos);
        if (!createDirectories(parentPath)) {
            return false;
        }
    }

    return CreateDirectoryA(normalizedPath.c_str(), NULL) != 0 ||
           GetLastError() == ERROR_ALREADY_EXISTS;
}
 
void MainMenu::refreshLevelList() {
    levelList.clear();

    std::string levelDir = getLevelDirectory();
    std::string searchPattern = levelDir + "\\*.level";

    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA(searchPattern.c_str(), &findData);

    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                levelList.push_back(findData.cFileName);
            }
        } while (FindNextFileA(hFind, &findData));

        FindClose(hFind);
    }

    std::sort(levelList.begin(), levelList.end());
}
 
std::string MainMenu::getFileNameWithoutExtension(const std::string& path) {
    size_t lastSlash = path.find_last_of("/\\");
    std::string filename = (lastSlash != std::string::npos) ? path.substr(lastSlash + 1) : path;

    size_t lastDot = filename.find_last_of(".");
    return (lastDot != std::string::npos) ? filename.substr(0, lastDot) : filename;
}
 
GameState MainMenu::update(const Input& input) {
    int mouseX = input.getMouseX();
    int mouseY = input.getMouseY();
    bool hasMouseLeftPressed = input.isMouseLeftPressed();
 
    if (showingLevelSelection) {
        if (startGameAfterSelection) {
            startGameAfterSelection = false;
            return GameState::PLAYING_GAME;
        }

        if (input.isKeyPressed(VK_ESCAPE)) {
            showingLevelSelection = false;
            return GameState::MAIN_MENU;
        }
 
        if (input.isKeyPressed(VK_UP) && selectedLevelIndex > 0) {
            selectedLevelIndex--;
            if (selectedLevelIndex < levelListOffset) {
                levelListOffset = selectedLevelIndex;
            }
        }
        else if (input.isKeyPressed(VK_DOWN) && selectedLevelIndex < levelList.size() - 1) {
            selectedLevelIndex++;
            if (selectedLevelIndex >= levelListOffset + maxVisibleLevels) {
                levelListOffset = selectedLevelIndex - maxVisibleLevels + 1;
            }
        }
 
        if (input.isKeyPressed(VK_RETURN) && selectedLevelIndex >= 0 && selectedLevelIndex < levelList.size()) {
            selectedLevelName = getFileNameWithoutExtension(levelList[selectedLevelIndex]);
            return GameState::PLAYING_GAME;
        }
 
        if (hasMouseLeftPressed) {
            handleLevelSelectionMouseClick(mouseX, mouseY);
        }

        return GameState::LEVEL_SELECTION;
    }
 
    for (auto& button : buttons) {
        button.hovered = button.contains(mouseX, mouseY);
    }
 
    if (hasMouseLeftPressed) {
        for (size_t i = 0; i < buttons.size(); i++) {
            if (buttons[i].contains(mouseX, mouseY)) {
                switch (i) {
                case 0: 
                    refreshLevelList();
                    if (levelList.empty()) {
                        selectedLevelName = "";
                        return GameState::PLAYING_GAME;
                    }
                    else {
                        showingLevelSelection = true;
                        selectedLevelIndex = 0;
                        levelListOffset = 0;
                        return GameState::LEVEL_SELECTION;
                    }

                case 1: 
                    return GameState::EDITING_LEVEL;

                case 2: 
                    return GameState::EDITING_MATERIAL;

                case 3: 
                    exit(0);
                    break;
                }
            }
        }
    }

    if (input.isKeyPressed(VK_ESCAPE)) {
        exit(0);
    }
    
    return GameState::MAIN_MENU;
}
 
void MainMenu::handleLevelSelectionMouseClick(int mouseX, int mouseY) {
    int dialogWidth = min(600, screenWidth * 0.7);
    int dialogHeight = min(500, screenHeight * 0.8);
    int dialogX = (screenWidth - dialogWidth) / 2;
    int dialogY = (screenHeight - dialogHeight) / 2;
 
    int fileY = dialogY + 80;
    int fileHeight = 35;

    for (int i = 0; i < maxVisibleLevels && i + levelListOffset < levelList.size(); i++) {
        int itemY = fileY + i * fileHeight;
        if (mouseX >= dialogX + 30 && mouseX <= dialogX + dialogWidth - 50 &&
            mouseY >= itemY && mouseY < itemY + fileHeight) {
            selectedLevelIndex = i + levelListOffset;
            static DWORD lastClickTime = 0;
            DWORD currentTime = GetTickCount();
            if (currentTime - lastClickTime < 500) {
                selectedLevelName = getFileNameWithoutExtension(levelList[selectedLevelIndex]);
                startGameAfterSelection = true;
            }
            lastClickTime = currentTime;
            break;
        }
    }
 
    int btnY = dialogY + dialogHeight - 70;
    int btnWidth = 140;
    int btnHeight = 40;
    int startBtnX = dialogX + dialogWidth / 2 - btnWidth / 2;

    if (selectedLevelIndex >= 0 && mouseX >= startBtnX && mouseX < startBtnX + btnWidth &&
        mouseY >= btnY && mouseY < btnY + btnHeight) {
        selectedLevelName = getFileNameWithoutExtension(levelList[selectedLevelIndex]);
        startGameAfterSelection = true;
    }
 
    if (levelList.size() > maxVisibleLevels) {
        int scrollBarHeight = dialogHeight - 150;
        int scrollBarY = dialogY + 80;
        int scrollBarWidth = 15;
        int scrollBarX = dialogX + dialogWidth - 40;

        if (mouseX >= scrollBarX && mouseX <= scrollBarX + scrollBarWidth &&
            mouseY >= scrollBarY && mouseY < scrollBarY + scrollBarHeight / 2) {
            if (levelListOffset > 0) {
                levelListOffset--;
            }
        }
        else if (mouseX >= scrollBarX && mouseX <= scrollBarX + scrollBarWidth &&
                mouseY >= scrollBarY + scrollBarHeight / 2 && mouseY <= scrollBarY + scrollBarHeight) {
            if (levelListOffset + maxVisibleLevels < levelList.size()) {
                levelListOffset++;
            }
        }
    }
}
 
void MainMenu::render() {
    HWND hwnd = GetHWnd();
    RECT rect;
    GetClientRect(hwnd, &rect);
    int newWidth = rect.right - rect.left;
    int newHeight = rect.bottom - rect.top;

    if (newWidth != screenWidth || newHeight != screenHeight) {
        updateScreenSize();
        recalculateLayout();
    }

    cleardevice();
    drawBackground();

    if (showingLevelSelection) {
        drawLevelSelection();
    }
    else {
        drawButtons();
    }

    FlushBatchDraw();
}
 
void MainMenu::drawBackground() {
    if (background) {
        putimage(0, 0, background);
    }
    else {
        for (int y = 0; y < menuHeight; y++) {
            int red = max(0, 80 - int(80.0 * y / menuHeight));
            int green = 0;
            int blue = max(0, 20 - int(20.0 * y / menuHeight));
            COLORREF color = RGB(red, green, blue);
            setlinecolor(color);
            line(0, y, menuWidth, y);
        }
    }
}
 
void MainMenu::drawButtons() {
    for (const auto& button : buttons) {
        setfillcolor(RGB(20, 20, 20));
        solidrectangle(button.x + 4, button.y + 4,
            button.x + button.width + 4, button.y + button.height + 4);
 
        if (button.hovered) {
            setfillcolor(RGB(150, 30, 30));
            setlinecolor(RGB(220, 50, 50));
        }
        else {
            setfillcolor(RGB(80, 20, 20));
            setlinecolor(RGB(150, 40, 40));
        }
 
        fillrectangle(button.x, button.y, button.x + button.width, button.y + button.height);
        setlinestyle(PS_SOLID, 2);
        rectangle(button.x, button.y, button.x + button.width, button.y + button.height);
 
        setlinecolor(RGB(200, 200, 200));
        setlinestyle(PS_SOLID, 1);
        line(button.x + 1, button.y + 1, button.x + button.width - 1, button.y + 1);
        line(button.x + 1, button.y + 1, button.x + 1, button.y + button.height - 1);
 
        settextstyle(26, 0, L"微软雅黑");
        settextcolor(RGB(240, 240, 240));
        setbkmode(TRANSPARENT);

        int textWidth = textwidth(button.text.c_str());
        int textHeight = textheight(button.text.c_str());
        int textX = button.x + (button.width - textWidth) / 2;
        int textY = button.y + (button.height - textHeight) / 2;
 
        settextcolor(RGB(50, 50, 50));
        outtextxy(textX + 2, textY + 2, button.text.c_str());
 
        settextcolor(RGB(240, 240, 240));
        outtextxy(textX, textY, button.text.c_str());
    }
}
 
void MainMenu::updateScreenSize() {
    HWND hwnd = GetHWnd();
    if (!hwnd || !IsWindow(hwnd)) {
        screenWidth = Config::SCREEN_WIDTH;
        screenHeight = Config::SCREEN_HEIGHT;
        return;
    }

    RECT rect;
    if (!GetClientRect(hwnd, &rect)) {
        screenWidth = Config::SCREEN_WIDTH;
        screenHeight = Config::SCREEN_HEIGHT;
        return;
    }

    int newWidth = rect.right - rect.left;
    int newHeight = rect.bottom - rect.top;
 
    if (newWidth <= 0 || newHeight <= 0 || newWidth > 4096 || newHeight > 2160) {
        screenWidth = Config::SCREEN_WIDTH;
        screenHeight = Config::SCREEN_HEIGHT;
        return;
    }

    screenWidth = newWidth;
    screenHeight = newHeight;
 
    if (background) {
        delete background;
        background = new IMAGE();
        try {
            loadimage(background, L"..\\resources\\textures\\MainMenu.png", screenWidth, screenHeight);
        }
        catch (...) {
            delete background;
            background = nullptr;
        }
    }
}
 
void MainMenu::drawLevelSelection() {
    setfillcolor(RGB(0, 0, 0));
    setfillstyle(BS_SOLID);
    solidrectangle(0, 0, screenWidth, screenHeight);
 
    for (int i = 0; i < screenWidth; i += 2) {
        for (int j = 0; j < screenHeight; j += 2) {
            putpixel(i, j, RGB(0, 0, 0));
        }
    }
 
    int dialogWidth = min(600, screenWidth * 0.7);
    int dialogHeight = min(500, screenHeight * 0.8);
    int dialogX = (screenWidth - dialogWidth) / 2;
    int dialogY = (screenHeight - dialogHeight) / 2;
 
    setfillcolor(RGB(10, 10, 10));
    solidrectangle(dialogX + 8, dialogY + 8, dialogX + dialogWidth + 8, dialogY + dialogHeight + 8);
 
    setfillcolor(RGB(40, 40, 50));
    solidrectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);
 
    setlinecolor(RGB(100, 100, 120));
    setlinestyle(PS_SOLID, 3);
    rectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);
 
    setfillcolor(RGB(60, 20, 20));
    solidrectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + 60);

    setlinecolor(RGB(120, 40, 40));
    line(dialogX, dialogY + 60, dialogX + dialogWidth, dialogY + 60);
 
    settextcolor(RGB(255, 255, 255));
    settextstyle(24, 0, L"微软雅黑");
    setbkmode(TRANSPARENT);
    int titleWidth = textwidth(L"选择关卡");
    outtextxy(dialogX + (dialogWidth - titleWidth) / 2, dialogY + 18, L"选择关卡");
 
    if (levelList.empty()) {
        settextcolor(RGB(200, 200, 200));
        settextstyle(18, 0, L"微软雅黑");
        int noLevelWidth = textwidth(L"未找到任何关卡文件");
        outtextxy(dialogX + (dialogWidth - noLevelWidth) / 2, dialogY + 200, L"未找到任何关卡文件");

        settextcolor(RGB(150, 150, 150));
        settextstyle(14, 0, L"微软雅黑");
        std::wstring hint = L"请将关卡文件(.level)放入 resources/levels 目录";
        int hintWidth = textwidth(hint.c_str());
        outtextxy(dialogX + (dialogWidth - hintWidth) / 2, dialogY + 240, hint.c_str());
    }
    else {
        drawLevelListContent(dialogX, dialogY, dialogWidth, dialogHeight);
    }
 
    settextcolor(RGB(180, 180, 180));
    settextstyle(14, 0, L"微软雅黑");
    std::wstring hint = L"↑↓ 选择关卡 | Enter/双击 开始游戏 | Esc 返回主菜单";
    int hintWidth = textwidth(hint.c_str());
    outtextxy(dialogX + (dialogWidth - hintWidth) / 2, dialogY + dialogHeight - 25, hint.c_str());
}
 
void MainMenu::drawLevelListContent(int dialogX, int dialogY, int dialogWidth, int dialogHeight) {
    setfillcolor(RGB(30, 30, 35));
    solidrectangle(dialogX + 20, dialogY + 80, dialogX + dialogWidth - 40, dialogY + dialogHeight - 100);

    setlinecolor(RGB(80, 80, 90));
    rectangle(dialogX + 20, dialogY + 80, dialogX + dialogWidth - 40, dialogY + dialogHeight - 100);
 
    settextcolor(RGB(220, 220, 220));
    settextstyle(18, 0, L"微软雅黑");

    int y = dialogY + 85;
    int fileHeight = 35;

    for (int i = 0; i < maxVisibleLevels && i + levelListOffset < levelList.size(); i++) {
        if (i + levelListOffset == selectedLevelIndex) {
            setfillcolor(RGB(80, 60, 100));
            solidrectangle(dialogX + 25, y, dialogX + dialogWidth - 45, y + fileHeight - 2);

            setlinecolor(RGB(150, 120, 180));
            rectangle(dialogX + 25, y, dialogX + dialogWidth - 45, y + fileHeight - 2);
        }

        std::string fileName = levelList[i + levelListOffset];
 
        WCHAR wFilename[MAX_PATH];
        MultiByteToWideChar(CP_ACP, 0, fileName.c_str(), -1, wFilename, MAX_PATH);
 
        std::wstring displayName = wFilename;
        size_t dotPos = displayName.find_last_of(L'.');
        if (dotPos != std::wstring::npos) {
            displayName = displayName.substr(0, dotPos);
        }
 
        settextcolor(RGB(180, 180, 180));
        outtextxy(dialogX + 35, y + 8, L"📄");

        settextcolor(i + levelListOffset == selectedLevelIndex ? RGB(255, 255, 255) : RGB(220, 220, 220));
        outtextxy(dialogX + 60, y + 8, displayName.c_str());

        y += fileHeight;
    }
 
    if (levelList.size() > maxVisibleLevels) {
        drawScrollBar(dialogX, dialogY, dialogWidth, dialogHeight);
    }
    drawStartGameButton(dialogX, dialogY, dialogWidth, dialogHeight);
}
 
void MainMenu::drawScrollBar(int dialogX, int dialogY, int dialogWidth, int dialogHeight) {
    int scrollBarHeight = dialogHeight - 180;
    int scrollBarY = dialogY + 80;
    int scrollBarWidth = 15;
    int scrollBarX = dialogX + dialogWidth - 35;
 
    setfillcolor(RGB(60, 60, 70));
    solidrectangle(scrollBarX, scrollBarY, scrollBarX + scrollBarWidth, scrollBarY + scrollBarHeight);
 
    float visibleRatio = (float)maxVisibleLevels / levelList.size();
    int thumbHeight = max(20, (int)(scrollBarHeight * visibleRatio));
    int maxOffset = levelList.size() - maxVisibleLevels;
    int thumbY = scrollBarY + (maxOffset > 0 ? 
        (int)((float)levelListOffset / maxOffset * (scrollBarHeight - thumbHeight)) : 0);
 
    setfillcolor(RGB(120, 120, 140));
    solidrectangle(scrollBarX + 2, thumbY, scrollBarX + scrollBarWidth - 2, thumbY + thumbHeight);

    setlinecolor(RGB(150, 150, 170));
    rectangle(scrollBarX + 2, thumbY, scrollBarX + scrollBarWidth - 2, thumbY + thumbHeight);
}
 
void MainMenu::drawStartGameButton(int dialogX, int dialogY, int dialogWidth, int dialogHeight) {
    int btnWidth = 140;
    int btnHeight = 40;
    int btnY = dialogY + dialogHeight - 70;
    int btnX = dialogX + dialogWidth / 2 - btnWidth / 2;
 
    setfillcolor(RGB(10, 10, 10));
    solidrectangle(btnX + 3, btnY + 3, btnX + btnWidth + 3, btnY + btnHeight + 3);
 
    bool isEnabled = selectedLevelIndex >= 0;
    setfillcolor(isEnabled ? RGB(60, 120, 60) : RGB(80, 80, 80));
    solidrectangle(btnX, btnY, btnX + btnWidth, btnY + btnHeight);

    setlinecolor(isEnabled ? RGB(100, 160, 100) : RGB(120, 120, 120));
    setlinestyle(PS_SOLID, 2);
    rectangle(btnX, btnY, btnX + btnWidth, btnY + btnHeight);
     
    settextcolor(isEnabled ? RGB(255, 255, 255) : RGB(180, 180, 180));
    settextstyle(18, 0, L"微软雅黑");
    int btnTextWidth = textwidth(L"开始游戏");
    int btnTextHeight = textheight(L"开始游戏");
    outtextxy(btnX + (btnWidth - btnTextWidth) / 2,
              btnY + (btnHeight - btnTextHeight) / 2,
              L"开始游戏");
}


