#include "MaterialEditor.h"
#include <easyx.h>
#include <graphics.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <windows.h>  
#include <direct.h>  
#include <ctime>  
#include <algorithm>  

MaterialEditor::MaterialEditor() :
    currentTextureIndex(0),
    selectedColorIndex(0),
    isDrawing(false),
    isErasing(false),
    isEyedropper(false),
    hasChanges(false),
    active(false),
    showingSaveDialog(false),
    showingLoadDialog(false),
    showingFileBrowser(false),
    selectedFileIndex(-1),
    fileListOffset(0),
    maxVisibleFiles(8),
    showingColorPicker(false),
    colorPickerR(0),
    colorPickerG(0),
    colorPickerB(0),
    colorPickerH(0),
    colorPickerS(0),
    colorPickerV(0),
    screenWidth(Config::SCREEN_WIDTH),
    screenHeight(Config::SCREEN_HEIGHT),
    showingNewTextureDialog(false),
    requestExit(false),
    exitAfterSave(false),
    skipNextMouseInput(false),
    prevMouseLeftPressed(false),
    prevMouseRightPressed(false)
{
    // 初始化纹理数据为32x32的透明图像
    // 使用RGB(255, 0, 255)作为透明色，这是洋红色，通常用作透明色键
    currentTexture.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT, RGB(255, 0, 255));
    textureName = "新建纹理";

    updateScreenSize();
    recalculateLayout();
 
    cellSize = 12;  
    editorX = 50;
    editorY = 50;
 
    colorSize = 20;
    paletteX = editorX + Config::TEX_WIDTH * cellSize + 30;  
    paletteY = editorY;
    paletteWidth = 8 * colorSize; 
    paletteHeight = 4 * colorSize; 
 
    buttonBarX = editorX;
    buttonBarY = editorY + Config::TEX_HEIGHT * cellSize + 30;
    buttonWidth = 120;
    buttonHeight = 30;
    buttonSpacing = 10; 
 
    initializeButtons();
 
    palette = {
        RGB(255, 0, 255),   // 透明色（洋红色用作透明）
        RGB(0, 0, 0),       // 黑色
        RGB(255, 255, 255), // 白色
        RGB(255, 0, 0),     // 红色
        RGB(0, 255, 0),     // 绿色
        RGB(0, 0, 255),     // 蓝色
        RGB(255, 255, 0),   // 黄色
        RGB(0, 255, 255),   // 青色
        RGB(128, 0, 0),     // 深红
        RGB(0, 128, 0),     // 深绿
        RGB(0, 0, 128),     // 深蓝
        RGB(128, 128, 0),   // 橄榄色
        RGB(128, 0, 128),   // 紫色
        RGB(0, 128, 128),   // 蓝绿
        RGB(128, 128, 128), // 灰色
        RGB(192, 192, 192), // 亮灰
        RGB(128, 64, 0),    // 棕色
        RGB(255, 128, 0),   // 橙色
        RGB(255, 192, 203), // 粉红
        RGB(139, 69, 19),   // 棕褐色
        RGB(244, 164, 96),  // 沙褐色
        RGB(210, 180, 140), // 褐色
        RGB(222, 184, 135), // 浅褐色
        RGB(245, 222, 179), // 小麦色
        RGB(160, 82, 45),   // 赭色
        RGB(210, 105, 30),  // 巧克力色
        RGB(205, 133, 63),  // 秘鲁色
        RGB(188, 143, 143), // 玫瑰褐色
        RGB(112, 128, 144), // 石板灰
        RGB(119, 136, 153), // 亮石板灰
        RGB(70, 130, 180),  // 钢蓝色
        RGB(65, 105, 225)   // 皇家蓝
    };
    memset(filenameBuffer, 0, sizeof(filenameBuffer));
}

void MaterialEditor::updateScreenSize() {
    HWND hwnd = GetHWnd();
    RECT rect;
    GetClientRect(hwnd, &rect);

    screenWidth = rect.right - rect.left;
    screenHeight = rect.bottom - rect.top;
 
    EDITOR_WIDTH = screenWidth;
    EDITOR_HEIGHT = screenHeight;
}

void MaterialEditor::recalculateLayout() {
    cellSize = min(12, max(8, screenWidth / 100)); 
    editorX = screenWidth * 0.05;  
    editorY = screenHeight * 0.08;  
 
    colorSize = min(20, max(16, screenWidth / 60));  
    paletteX = editorX + Config::TEX_WIDTH * cellSize + screenWidth * 0.04; 
    paletteY = editorY;
    paletteWidth = 8 * colorSize; 
    paletteHeight = 4 * colorSize; 
 
    buttonBarX = editorX;
    buttonBarY = editorY + Config::TEX_HEIGHT * cellSize + screenHeight * 0.05;
    buttonWidth = min(120, max(100, screenWidth / 8)); 
    buttonHeight = min(30, max(25, screenHeight / 20)); 
    buttonSpacing = buttonWidth * 0.1;  
 
    initializeButtons();
}

void MaterialEditor::initializeButtons() {
    buttons.clear();
 
    int buttonsPerRow = max(3, min(6, (int)((screenWidth - 2 * editorX) / (buttonWidth + buttonSpacing))));

    int x = buttonBarX;
    int y = buttonBarY;
    int buttonCount = 0;
 
    buttons.push_back(EditorButton(x, y, buttonWidth, buttonHeight, L"新建纹理"));
    buttonCount++;
    x += buttonWidth + buttonSpacing;

    if (buttonCount % buttonsPerRow == 0) {
        x = buttonBarX;
        y += buttonHeight + buttonSpacing;
    }

    buttons.push_back(EditorButton(x, y, buttonWidth, buttonHeight, L"保存纹理"));
    buttonCount++;
    x += buttonWidth + buttonSpacing;

    if (buttonCount % buttonsPerRow == 0) {
        x = buttonBarX;
        y += buttonHeight + buttonSpacing;
    }

    buttons.push_back(EditorButton(x, y, buttonWidth, buttonHeight, L"浏览纹理"));
    buttonCount++;
    x += buttonWidth + buttonSpacing;

    if (buttonCount % buttonsPerRow == 0) {
        x = buttonBarX;
        y += buttonHeight + buttonSpacing;
    }
 
    buttons.push_back(EditorButton(x, y, buttonWidth, buttonHeight, L"导入图片"));
    buttonCount++;
    x += buttonWidth + buttonSpacing;

    if (buttonCount % buttonsPerRow == 0) {
        x = buttonBarX;
        y += buttonHeight + buttonSpacing;
    }

    buttons.push_back(EditorButton(x, y, buttonWidth, buttonHeight, L"填充"));
    buttonCount++;
    x += buttonWidth + buttonSpacing;

    if (buttonCount % buttonsPerRow == 0) {
        x = buttonBarX;
        y += buttonHeight + buttonSpacing;
    }

    buttons.push_back(EditorButton(x, y, buttonWidth, buttonHeight, L"自定义颜色"));
    buttonCount++;
    x += buttonWidth + buttonSpacing;

    if (buttonCount % buttonsPerRow == 0) {
        x = buttonBarX;
        y += buttonHeight + buttonSpacing;
    }

    buttons.push_back(EditorButton(x, y, buttonWidth, buttonHeight, L"返回主菜单"));
}

MaterialEditor::~MaterialEditor() {
    // 清理资源
}

bool MaterialEditor::createDirectories(const std::string& path) {
    std::string normalizedPath = path;
    std::replace(normalizedPath.begin(), normalizedPath.end(), '/', '\\');
 
    DWORD fileAttributes = GetFileAttributesA(normalizedPath.c_str());
    if (fileAttributes != INVALID_FILE_ATTRIBUTES &&
        (fileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
        return true;  
    }
 
    size_t pos = normalizedPath.find_last_of('\\');
    if (pos == std::string::npos) {
        return CreateDirectoryA(normalizedPath.c_str(), NULL) != 0 ||
            GetLastError() == ERROR_ALREADY_EXISTS;
    }
 
    std::string parentPath = normalizedPath.substr(0, pos);
    if (!createDirectories(parentPath)) {
        return false;  
    }
 
    return CreateDirectoryA(normalizedPath.c_str(), NULL) != 0 ||
        GetLastError() == ERROR_ALREADY_EXISTS;
}

bool MaterialEditor::initialize() {
    // 初始化工作，如创建保存目录等
    std::string saveDir = getSaveDirectory();

    // 尝试使用Windows API创建多级目录
    if (!createDirectories(saveDir)) {
        DWORD error = GetLastError();
        // 显示详细错误信息
        wchar_t errorMsg[512];
        swprintf_s(errorMsg, L"无法创建目录：%S\n错误代码：%d\n",
            saveDir.c_str(), error);

        // 获取Windows错误消息
        LPWSTR messageBuffer = nullptr;
        FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            NULL, error, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            (LPWSTR)&messageBuffer, 0, NULL);

        if (messageBuffer) {
            wcscat_s(errorMsg, L"\n错误信息：");
            wcscat_s(errorMsg, messageBuffer);
            LocalFree(messageBuffer);
        }

        MessageBox(GetHWnd(), errorMsg, L"初始化失败", MB_OK | MB_ICONERROR);
        return false;
    }

    // 验证目录是否存在
    DWORD attrib = GetFileAttributesA(saveDir.c_str());
    if (attrib == INVALID_FILE_ATTRIBUTES || !(attrib & FILE_ATTRIBUTE_DIRECTORY)) {
        wchar_t errorMsg[256];
        swprintf_s(errorMsg, L"目录创建后无法访问：%S\n请检查权限或防病毒软件设置", saveDir.c_str());
        MessageBox(GetHWnd(), errorMsg, L"初始化失败", MB_OK | MB_ICONERROR);
        return false;
    }

    return true;
}

void MaterialEditor::update(const Input& input) {
    if (!active) {
        showingSaveDialog = false;
        showingLoadDialog = false;
        showingFileBrowser = false;
        showingColorPicker = false;
        showingNewTextureDialog = false;
        requestExit = false;
        exitAfterSave = false;
        isDrawing = false;
        isErasing = false;
        isEyedropper = false;
        skipNextMouseInput = false;
        return;
    }
 
    int mouseX = input.getMouseX();
    int mouseY = input.getMouseY();
 
    updateButtonStates(mouseX, mouseY);
 
    bool hasMouseLeftPressed = input.isMouseLeftPressed();
    bool hasMouseRightPressed = input.isMouseRightPressed();
    bool hasEscapePressed = input.isKeyPressed(VK_ESCAPE);
    bool hasEnterPressed = input.isKeyPressed(VK_RETURN);
    bool hasBackspacePressed = input.isKeyPressed(VK_BACK);
    bool altKeyDown = input.isKeyDown(VK_MENU);
  
    if (skipNextMouseInput) {
        bool mouseStateChanged = (hasMouseLeftPressed != prevMouseLeftPressed) ||
            (hasMouseRightPressed != prevMouseRightPressed);

        if (mouseStateChanged && (!hasMouseLeftPressed && !hasMouseRightPressed)) {
            skipNextMouseInput = false;
        }
        else {
            hasMouseLeftPressed = false;
            hasMouseRightPressed = false;
        }
    }
 
    prevMouseLeftPressed = input.isMouseLeftPressed();
    prevMouseRightPressed = input.isMouseRightPressed();

    if (showingSaveDialog || showingNewTextureDialog) {
        if (hasEscapePressed) {
            showingSaveDialog = false;
            showingNewTextureDialog = false;
            if (exitAfterSave) {
                exitAfterSave = false;
                requestExit = false;
            }
        } 
        else if (hasEnterPressed) {
            if (strlen(filenameBuffer) > 0) {
                if (showingSaveDialog) {
                    std::string filename = getSaveDirectory() + "\\" + std::string(filenameBuffer) + ".tex";
                    if (saveTexture(filename)) {
                        textureName = std::string(filenameBuffer);
                        hasChanges = false;
                        showingSaveDialog = false;
 
                        if (exitAfterSave) {
                            active = false;
                            exitAfterSave = false;
                            requestExit = false;
                        }
                    }
                }
                else if (showingNewTextureDialog) {
                    textureName = std::string(filenameBuffer);
                    std::fill(currentTexture.begin(), currentTexture.end(), RGB(255, 0, 255));
                    hasChanges = false;
                    showingNewTextureDialog = false;
                }
            }
        }
        else if (hasBackspacePressed) {
            int len = strlen(filenameBuffer);
            if (len > 0) {
                filenameBuffer[len - 1] = '\0';
            }
        }
        else {
            while (input.hasCharInput()) {
                char ch = input.getNextChar();

                if (ch != '\0') {
                    int len = strlen(filenameBuffer);
 
                    if (len < sizeof(filenameBuffer) - 1) {
                        if (ch != '\\' && ch != '/' && ch != ':' && ch != '*' &&
                            ch != '?' && ch != '"' && ch != '<' && ch != '>' && ch != '|') {
                            filenameBuffer[len] = ch;
                            filenameBuffer[len + 1] = '\0';
                        }
                    }
                }
            }
        }
        return; 
    }
 
    if (showingFileBrowser) {
        if (hasEscapePressed) {
            showingFileBrowser = false;
        }
        else if (hasEnterPressed) {
            if (selectedFileIndex >= 0 && selectedFileIndex < (int)fileList.size()) {
                std::string filename = getSaveDirectory() + "\\" + fileList[selectedFileIndex];
                if (loadTexture(filename)) {
                    textureName = fileList[selectedFileIndex].substr(0, fileList[selectedFileIndex].find_last_of('.'));
                    showingFileBrowser = false;
                }
            }
        }
        else if (input.isKeyPressed(VK_UP)) {
            if (selectedFileIndex > 0) {
                selectedFileIndex--;
                if (selectedFileIndex < fileListOffset) {
                    fileListOffset = selectedFileIndex;
                }
            }
        }
        else if (input.isKeyPressed(VK_DOWN)) {
            if (selectedFileIndex < (int)fileList.size() - 1) {
                selectedFileIndex++;
                if (selectedFileIndex >= fileListOffset + maxVisibleFiles) {
                    fileListOffset = selectedFileIndex - maxVisibleFiles + 1;
                }
            }
        }
        else if (hasMouseLeftPressed) {
            int dialogWidth = min(400, screenWidth * 0.6);
            int dialogHeight = min(400, screenHeight * 0.7);
            int dialogX = (EDITOR_WIDTH - dialogWidth) / 2;
            int dialogY = (EDITOR_HEIGHT - dialogHeight) / 2;

            int fileY = dialogY + 70;
            int fileHeight = 20;

            for (int i = 0; i < maxVisibleFiles && i + fileListOffset < (int)fileList.size(); i++) {
                int itemY = fileY + i * fileHeight;
                if (mouseX >= dialogX + 20 && mouseX <= dialogX + dialogWidth - 20 &&
                    mouseY >= itemY && mouseY < itemY + fileHeight) {
                    selectedFileIndex = i + fileListOffset;
 
                    static DWORD lastClickTime = 0;
                    DWORD currentTime = GetTickCount();
                    if (currentTime - lastClickTime < 500) {
                        std::string filename = getSaveDirectory() + "\\" + fileList[selectedFileIndex];
                        if (loadTexture(filename)) {
                            textureName = fileList[selectedFileIndex].substr(0, fileList[selectedFileIndex].find_last_of('.'));
                            showingFileBrowser = false;
                        }
                    }
                    lastClickTime = currentTime;
                    break;
                }
            }
        }
        return; 
    }
 
    if (showingColorPicker) {
        if (hasEscapePressed) {
            showingColorPicker = false;
        }
        else {
            static bool isDraggingSlider = false;

            if (hasMouseLeftPressed || (isDraggingSlider && input.isMouseLeftPressed())) {
                isDraggingSlider = true;

                int dialogWidth = min(500, screenWidth * 0.7);
                int dialogHeight = min(500, screenHeight * 0.8);
                int dialogX = (EDITOR_WIDTH - dialogWidth) / 2;
                int dialogY = (EDITOR_HEIGHT - dialogHeight) / 2;

                int previewX = dialogX + 20;
                int previewY = dialogY + 60;
                int sliderHeight = 25;
                int sliderWidth = 256;
                int sliderX = dialogX + 130;
                int sliderSpacing = 8;
 
                int sliderY = previewY;
                if (mouseY >= sliderY && mouseY < sliderY + sliderHeight) {
                    if (mouseX >= sliderX && mouseX < sliderX + sliderWidth) {
                        colorPickerR = mouseX - sliderX;
                        colorPickerR = max(0, min(255, colorPickerR));
                        updateHSVfromRGB();
                    }
                }
 
                sliderY += sliderHeight + sliderSpacing;
                if (mouseY >= sliderY && mouseY < sliderY + sliderHeight) {
                    if (mouseX >= sliderX && mouseX < sliderX + sliderWidth) {
                        colorPickerG = mouseX - sliderX;
                        colorPickerG = max(0, min(255, colorPickerG));
                        updateHSVfromRGB();
                    }
                }
 
                sliderY += sliderHeight + sliderSpacing;
                if (mouseY >= sliderY && mouseY < sliderY + sliderHeight) {
                    if (mouseX >= sliderX && mouseX < sliderX + sliderWidth) {
                        colorPickerB = mouseX - sliderX;
                        colorPickerB = max(0, min(255, colorPickerB));
                        updateHSVfromRGB();
                    }
                }
 
                sliderY += sliderHeight + sliderSpacing * 3;
                if (mouseY >= sliderY && mouseY < sliderY + sliderHeight) {
                    if (mouseX >= sliderX && mouseX < sliderX + sliderWidth) {
                        colorPickerH = (mouseX - sliderX) * 360 / sliderWidth;
                        colorPickerH = max(0, min(359, colorPickerH));
                        updateRGBfromHSV();
                    }
                }
 
                sliderY += sliderHeight + sliderSpacing;
                if (mouseY >= sliderY && mouseY < sliderY + sliderHeight) {
                    if (mouseX >= sliderX && mouseX < sliderX + sliderWidth) {
                        colorPickerS = (mouseX - sliderX) * 100 / sliderWidth;
                        colorPickerS = max(0, min(100, colorPickerS));
                        updateRGBfromHSV();
                    }
                }
 
                sliderY += sliderHeight + sliderSpacing;
                if (mouseY >= sliderY && mouseY < sliderY + sliderHeight) {
                    if (mouseX >= sliderX && mouseX < sliderX + sliderWidth) {
                        colorPickerV = (mouseX - sliderX) * 100 / sliderWidth;
                        colorPickerV = max(0, min(100, colorPickerV));
                        updateRGBfromHSV();
                    }
                }
 
                int btnWidth = 120;
                int btnHeight = 30;
                int btnY = dialogY + dialogHeight - btnHeight - 20;
 
                int addBtnX = dialogX + 100;
                if (mouseX >= addBtnX && mouseX < addBtnX + btnWidth &&
                    mouseY >= btnY && mouseY < btnY + btnHeight) {
                    COLORREF newColor = RGB(colorPickerR, colorPickerG, colorPickerB);
                    palette.push_back(newColor);
                    selectedColorIndex = palette.size() - 1;
                    showingColorPicker = false;
                }
 
                int cancelBtnX = dialogX + dialogWidth - btnWidth - 100;
                if (mouseX >= cancelBtnX && mouseX < cancelBtnX + btnWidth &&
                    mouseY >= btnY && mouseY < btnY + btnHeight) {
                    showingColorPicker = false;
                }
            }
            else {
                isDraggingSlider = false;
            }
        }
        return; 
    }
 
    static bool wasDrawing = false;
    static bool wasErasing = false;
 
    if (hasMouseLeftPressed) {
        if (altKeyDown) {
            isEyedropper = true;
            if (pixelInEditor(mouseX, mouseY)) {
                int texX, texY;
                getTextureCoord(mouseX, mouseY, texX, texY);
                if (texX >= 0 && texX < Config::TEX_WIDTH && texY >= 0 && texY < Config::TEX_HEIGHT) {
                    COLORREF pickedColor = currentTexture[texY * Config::TEX_WIDTH + texX];
                    if (pickedColor != RGB(255, 0, 255)) {
                        // 检查是否已存在于调色板中
                        bool colorExists = false;
                        for (size_t i = 0; i < palette.size(); i++) {
                            if (palette[i] == pickedColor) {
                                selectedColorIndex = i;
                                colorExists = true;
                                break;
                            }
                        }
                        if (!colorExists) {
                            palette.push_back(pickedColor);
                            selectedColorIndex = palette.size() - 1;
                        }
                    }
                }
            }
        }
        else if (pixelInEditor(mouseX, mouseY)) {
            isDrawing = true;
            wasDrawing = true;
            int texX, texY;
            getTextureCoord(mouseX, mouseY, texX, texY);
            if (texX >= 0 && texX < Config::TEX_WIDTH && texY >= 0 && texY < Config::TEX_HEIGHT) {
                currentTexture[texY * Config::TEX_WIDTH + texX] = palette[selectedColorIndex];
                hasChanges = true;
            }
        }
        else if (pixelInPalette(mouseX, mouseY)) {
            int colorIndex = getPaletteIndex(mouseX, mouseY);
            if (colorIndex >= 0 && colorIndex < palette.size()) {
                selectedColorIndex = colorIndex;
            }
        }
        else {
            for (size_t i = 0; i < buttons.size(); i++) {
                if (buttons[i].contains(mouseX, mouseY)) {
                    handleButtonClick(i);
                    break;
                }
            }
        }
    }
    else {
        if (wasDrawing) {
            isDrawing = false;
            wasDrawing = false;
        }
        if (!altKeyDown) {
            isEyedropper = false;
        }
    }
 
    if (hasMouseRightPressed) {
        if (pixelInEditor(mouseX, mouseY)) {
            isErasing = true;
            wasErasing = true;
            int texX, texY;
            getTextureCoord(mouseX, mouseY, texX, texY);
            if (texX >= 0 && texX < Config::TEX_WIDTH && texY >= 0 && texY < Config::TEX_HEIGHT) {
                currentTexture[texY * Config::TEX_WIDTH + texX] = RGB(255, 0, 255);
                hasChanges = true;
            }
        }
    }
    else {
        if (wasErasing) {
            isErasing = false;
            wasErasing = false;
        }
    }
 
    if (isDrawing && pixelInEditor(mouseX, mouseY) && !isEyedropper) {
        int texX, texY;
        getTextureCoord(mouseX, mouseY, texX, texY);
        if (texX >= 0 && texX < Config::TEX_WIDTH && texY >= 0 && texY < Config::TEX_HEIGHT) {
            currentTexture[texY * Config::TEX_WIDTH + texX] = palette[selectedColorIndex];
            hasChanges = true;
        }
    }
 
    if (isErasing && pixelInEditor(mouseX, mouseY)) {
        int texX, texY;
        getTextureCoord(mouseX, mouseY, texX, texY);
        if (texX >= 0 && texX < Config::TEX_WIDTH && texY >= 0 && texY < Config::TEX_HEIGHT) {
            currentTexture[texY * Config::TEX_WIDTH + texX] = RGB(255, 0, 255);
            hasChanges = true;
        }
    }
 
    ExMessage msg;
    while (peekmessage(&msg, EX_MOUSE)) {
        if (msg.message == WM_MBUTTONDOWN) {
            if (pixelInEditor(msg.x, msg.y)) {
                int texX, texY;
                getTextureCoord(msg.x, msg.y, texX, texY);
                if (texX >= 0 && texX < Config::TEX_WIDTH && texY >= 0 && texY < Config::TEX_HEIGHT) {
                    COLORREF pickedColor = currentTexture[texY * Config::TEX_WIDTH + texX];
                    if (pickedColor != RGB(255, 0, 255)) {
                        bool colorExists = false;
                        for (size_t i = 0; i < palette.size(); i++) {
                            if (palette[i] == pickedColor) {
                                selectedColorIndex = i;
                                colorExists = true;
                                break;
                            }
                        }
                        if (!colorExists) {
                            palette.push_back(pickedColor);
                            selectedColorIndex = palette.size() - 1;
                        }
                    }
                }
            }
        }
    }
 
    if (hasEscapePressed) {
        if (!requestExit) {
            active = false;
            requestExit = false;
            exitAfterSave = false;
        }
    }

}

void MaterialEditor::updateButtonStates(int mouseX, int mouseY) {
    // 更新按钮悬停状态
    for (auto& button : buttons) {
        button.hovered = button.contains(mouseX, mouseY);
    }
}

void MaterialEditor::handleButtonClick(int buttonIndex) {
    switch (buttonIndex) {
    case 0: 
 
        if (hasChanges) {
            if (MessageBox(GetHWnd(), L"是否保存当前纹理？", L"提示", MB_YESNO) == IDYES) {
                showingSaveDialog = true;
                return;
            }
        }
        showingNewTextureDialog = true;
        memset(filenameBuffer, 0, sizeof(filenameBuffer));
        strcpy_s(filenameBuffer, "新建纹理"); 
        break;
    case 1: 
        showingSaveDialog = true;
        memset(filenameBuffer, 0, sizeof(filenameBuffer));
        strcpy_s(filenameBuffer, textureName.c_str());  
        break;
    case 2: 
        showingFileBrowser = true;
        refreshFileList(); 
        selectedFileIndex = -1;
        fileListOffset = 0;
        break;
    case 3: 
        showImageImportDialog();
        break;
    case 4: 
        fillTexture(palette[selectedColorIndex]);
        hasChanges = true;
        break;
    case 5: 
    {   
        showingColorPicker = true;
        COLORREF currentColor = palette[selectedColorIndex];
        colorPickerR = GetRValue(currentColor);
        colorPickerG = GetGValue(currentColor);
        colorPickerB = GetBValue(currentColor);
        updateHSVfromRGB();  
    }
    break;
    case 6:  
        active = false;
        requestExit = false;
        exitAfterSave = false;
        break;

    }
}

void MaterialEditor::render() {
    if (!active) return;
 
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
    drawUI();
    FlushBatchDraw();
}

void MaterialEditor::drawUI() {
    setfillcolor(RGB(40, 40, 40));
    solidrectangle(0, 0, EDITOR_WIDTH, EDITOR_HEIGHT);
 
    drawGrid();
    drawTextureWithCheckerboard(); 
    drawPalette();
    drawButtons();
    drawToolbar();
 
    if (showingSaveDialog || showingLoadDialog) {
        drawFileDialog();
    }
 
    if (showingFileBrowser) {
        drawFileBrowser();
    }
 
    if (showingColorPicker) {
        drawColorPicker();
    }

}

void MaterialEditor::drawFileDialog() {
    setfillcolor(RGB(0, 0, 0, 200));
    solidrectangle(0, 0, screenWidth, screenHeight);
 
    int dialogWidth = min(400, screenWidth * 0.6);
    int dialogHeight = min(200, screenHeight * 0.4);
    int dialogX = (screenWidth - dialogWidth) / 2;
    int dialogY = (screenHeight - dialogHeight) / 2;
 
    setfillcolor(RGB(60, 60, 60));
    solidrectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);

    setlinecolor(RGB(120, 120, 120));
    rectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);
 
    settextcolor(RGB(255, 255, 255));
    settextstyle(20, 0, L"微软雅黑");

    std::wstring title = showingSaveDialog ? L"保存纹理" : L"加载纹理";
    outtextxy(dialogX + 20, dialogY + 20, title.c_str());
 
    setfillcolor(RGB(30, 30, 30));
    solidrectangle(dialogX + 20, dialogY + 60, dialogX + dialogWidth - 20, dialogY + 90);

    setlinecolor(RGB(100, 100, 100));
    rectangle(dialogX + 20, dialogY + 60, dialogX + dialogWidth - 20, dialogY + 90);
 
    WCHAR wFilename[256];
    MultiByteToWideChar(CP_ACP, 0, filenameBuffer, -1, wFilename, 256);
    outtextxy(dialogX + 25, dialogY + 65, wFilename);
 
    settextstyle(16, 0, L"微软雅黑");
    settextcolor(RGB(200, 200, 200));
    outtextxy(dialogX + 20, dialogY + 110, L"输入文件名（不含扩展名）并按回车确认，或按ESC取消");

    std::string saveDir = getSaveDirectory();
    std::wstring wSaveDir;
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, saveDir.c_str(), static_cast<int>(saveDir.length()), NULL, 0);
    wSaveDir.resize(size_needed);
    MultiByteToWideChar(CP_UTF8, 0, saveDir.c_str(), static_cast<int>(saveDir.length()), &wSaveDir[0], size_needed);

    std::wstring pathInfo = L"保存路径：" + wSaveDir;
}

void MaterialEditor::drawTextureWithCheckerboard() {
    for (int y = 0; y < Config::TEX_HEIGHT; y++) {
        for (int x = 0; x < Config::TEX_WIDTH; x++) {
            COLORREF color = currentTexture[y * Config::TEX_WIDTH + x];
 
            if (color == RGB(255, 0, 255)) {
                color = getCheckerboardPixel(x, y);
            }

            setfillcolor(color);
            solidrectangle(editorX + x * cellSize, editorY + y * cellSize,
                editorX + (x + 1) * cellSize - 1, editorY + (y + 1) * cellSize - 1);
        }
    }
 
    setlinecolor(RGB(255, 255, 0)); 
    for (int y = 0; y < Config::TEX_HEIGHT; y++) {
        for (int x = 0; x < Config::TEX_WIDTH; x++) {
            if (currentTexture[y * Config::TEX_WIDTH + x] != RGB(255, 0, 255)) {
                if (y == 0 || currentTexture[(y - 1) * Config::TEX_WIDTH + x] == RGB(255, 0, 255)) {
                    line(editorX + x * cellSize, editorY + y * cellSize,
                        editorX + (x + 1) * cellSize, editorY + y * cellSize);
                }
                if (y == Config::TEX_HEIGHT - 1 || currentTexture[(y + 1) * Config::TEX_WIDTH + x] == RGB(255, 0, 255)) {
                    line(editorX + x * cellSize, editorY + (y + 1) * cellSize,
                        editorX + (x + 1) * cellSize, editorY + (y + 1) * cellSize);
                }
                if (x == 0 || currentTexture[y * Config::TEX_WIDTH + (x - 1)] == RGB(255, 0, 255)) {
                    line(editorX + x * cellSize, editorY + y * cellSize,
                        editorX + x * cellSize, editorY + (y + 1) * cellSize);
                }
                if (x == Config::TEX_WIDTH - 1 || currentTexture[y * Config::TEX_WIDTH + (x + 1)] == RGB(255, 0, 255)) {
                    line(editorX + (x + 1) * cellSize, editorY + y * cellSize,
                        editorX + (x + 1) * cellSize, editorY + (y + 1) * cellSize);
                }
            }
        }
    }
}
 
COLORREF MaterialEditor::getCheckerboardPixel(int x, int y) {
    int checkerSize = 4; 
    int patternX = (x + y) % (checkerSize * 2); 

    if (patternX < checkerSize) {
        return RGB(200, 200, 200); 
    }
    else {
        return RGB(150, 150, 150); 
    }
}
 
void MaterialEditor::drawPreview() {
    settextcolor(RGB(255, 255, 255));
    settextstyle(16, 0, L"宋体");
    outtextxy(previewX, previewY - 20, L"预览");
 
    setlinecolor(RGB(200, 200, 200));
    rectangle(previewX - 1, previewY - 1,
        previewX + previewSize + 1, previewY + previewSize + 1);
 
    for (int y = 0; y < Config::TEX_HEIGHT; y++) {
        for (int x = 0; x < Config::TEX_WIDTH; x++) {
            COLORREF color = currentTexture[y * Config::TEX_WIDTH + x];
 
            if (color == RGB(0, 0, 0)) {
                color = getCheckerboardPixel(x, y);
            }

            setfillcolor(color);

            float scaleX = (float)previewSize / Config::TEX_WIDTH;
            float scaleY = (float)previewSize / Config::TEX_HEIGHT;

            solidrectangle(previewX + (int)(x * scaleX), previewY + (int)(y * scaleY),
                previewX + (int)((x + 1) * scaleX), previewY + (int)((y + 1) * scaleY));
        }
    }
}
 
void MaterialEditor::refreshFileList() {
    fileList.clear();
 
    std::string saveDir = getSaveDirectory();
    std::string searchPattern = saveDir + "\\*.tex";
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA(searchPattern.c_str(), &findData);

    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                fileList.push_back(findData.cFileName);
            }
        } while (FindNextFileA(hFind, &findData));

        FindClose(hFind);
    }
    std::sort(fileList.begin(), fileList.end());
}
 
void MaterialEditor::drawFileBrowser() {

    setfillcolor(RGB(0, 0, 0, 200));
    solidrectangle(0, 0, screenWidth, screenHeight);
 
    int dialogWidth = min(400, screenWidth * 0.6);
    int dialogHeight = min(400, screenHeight * 0.7);
    int dialogX = (screenWidth - dialogWidth) / 2;
    int dialogY = (screenHeight - dialogHeight) / 2;

    setfillcolor(RGB(60, 60, 60));
    solidrectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);

    setlinecolor(RGB(120, 120, 120));
    rectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);
 
    settextcolor(RGB(255, 255, 255));
    settextstyle(20, 0, L"微软雅黑");
    outtextxy(dialogX + 20, dialogY + 20, L"浏览纹理");
     
    if (fileList.empty()) {
        settextcolor(RGB(200, 200, 200));
        settextstyle(16, 0, L"微软雅黑");
        outtextxy(dialogX + 20, dialogY + 70, L"没有找到纹理文件");
    }
    else {
        settextcolor(RGB(220, 220, 220));
        settextstyle(16, 0, L"微软雅黑");

        int y = dialogY + 70;
        int fileHeight = 20;
 
        for (int i = 0; i < maxVisibleFiles && i + fileListOffset < (int)fileList.size(); i++) {
            if (i + fileListOffset == selectedFileIndex) {
                setfillcolor(RGB(80, 80, 100));
                solidrectangle(dialogX + 20, y, dialogX + dialogWidth - 20, y + fileHeight);
            }

            std::string fileName = fileList[i + fileListOffset];
 
            WCHAR wFilename[MAX_PATH];
            MultiByteToWideChar(CP_ACP, 0, fileName.c_str(), -1, wFilename, MAX_PATH);

            std::wstring displayName = wFilename;
            size_t dotPos = displayName.find_last_of(L'.');
            if (dotPos != std::wstring::npos) {
                displayName = displayName.substr(0, dotPos);
            }

            outtextxy(dialogX + 25, y, displayName.c_str());
            y += fileHeight;
        }
 
        if (fileList.size() > maxVisibleFiles) {
            int scrollBarHeight = dialogHeight - 100;
            int scrollBarY = dialogY + 70;
            int scrollBarWidth = 10;
            int scrollBarX = dialogX + dialogWidth - 30;
 
            setfillcolor(RGB(40, 40, 40));
            solidrectangle(scrollBarX, scrollBarY, scrollBarX + scrollBarWidth, scrollBarY + scrollBarHeight);
 
            float visibleRatio = (float)maxVisibleFiles / fileList.size();
            int thumbHeight = (int)(scrollBarHeight * visibleRatio);
            int thumbY = scrollBarY + (int)((float)fileListOffset / (fileList.size() - maxVisibleFiles) * (scrollBarHeight - thumbHeight));
 
            setfillcolor(RGB(120, 120, 120));
            solidrectangle(scrollBarX, thumbY, scrollBarX + scrollBarWidth, thumbY + thumbHeight);
        }
    }
 
    settextcolor(RGB(200, 200, 200));
    settextstyle(16, 0, L"微软雅黑");
    outtextxy(dialogX + 20, dialogY + dialogHeight - 40, L"使用方向键选择，回车确认，ESC取消");
}
 
void MaterialEditor::drawColorPicker() {
    setfillcolor(RGB(0, 0, 0, 200));
    solidrectangle(0, 0, EDITOR_WIDTH, EDITOR_HEIGHT);
 
    int dialogWidth = min(500, screenWidth * 0.7);
    int dialogHeight = min(500, screenHeight * 0.8); 
    int dialogX = (screenWidth - dialogWidth) / 2;
    int dialogY = (screenHeight - dialogHeight) / 2;

    setfillcolor(RGB(60, 60, 60));
    solidrectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);

    setlinecolor(RGB(120, 120, 120));
    rectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);
 
    settextcolor(RGB(255, 255, 255));
    settextstyle(20, 0, L"微软雅黑");
    outtextxy(dialogX + 20, dialogY + 20, L"自定义颜色");
 
    int previewX = dialogX + 20;
    int previewY = dialogY + 60;  
    int previewSize = 80;

    setfillcolor(RGB(colorPickerR, colorPickerG, colorPickerB));
    solidrectangle(previewX, previewY, previewX + previewSize, previewY + previewSize);

    setlinecolor(RGB(180, 180, 180));
    rectangle(previewX, previewY, previewX + previewSize, previewY + previewSize);
 
    settextcolor(RGB(220, 220, 220));
    settextstyle(16, 0, L"微软雅黑");
 
    int sliderY = dialogY + 70; 
    int sliderHeight = 25; 
    int sliderWidth = 256;
    int sliderX = dialogX + 130;
    int labelX = dialogX + 110;
    int sliderSpacing = 8;  
 
    sliderY = previewY;
    outtextxy(labelX, sliderY + 5, L"R:");
    for (int i = 0; i < 256; i++) {
        setfillcolor(RGB(i, 0, 0));
        solidrectangle(sliderX + i, sliderY, sliderX + i, sliderY + sliderHeight);
    }
 
    setfillcolor(RGB(255, 255, 255));
    solidrectangle(sliderX + colorPickerR - 1, sliderY - 5, sliderX + colorPickerR + 1, sliderY + sliderHeight + 5);
 
    wchar_t valueText[8];
    swprintf_s(valueText, L"%d", colorPickerR);
    outtextxy(sliderX + sliderWidth + 10, sliderY + 5, valueText);
 
    sliderY += sliderHeight + sliderSpacing;
    outtextxy(labelX, sliderY + 5, L"G:");
    for (int i = 0; i < 256; i++) {
        setfillcolor(RGB(0, i, 0));
        solidrectangle(sliderX + i, sliderY, sliderX + i, sliderY + sliderHeight);
    }
 
    setfillcolor(RGB(255, 255, 255));
    solidrectangle(sliderX + colorPickerG - 1, sliderY - 5, sliderX + colorPickerG + 1, sliderY + sliderHeight + 5);
 
    swprintf_s(valueText, L"%d", colorPickerG);
    outtextxy(sliderX + sliderWidth + 10, sliderY + 5, valueText);
 
    sliderY += sliderHeight + sliderSpacing;
    outtextxy(labelX, sliderY + 5, L"B:");
    for (int i = 0; i < 256; i++) {
        setfillcolor(RGB(0, 0, i));
        solidrectangle(sliderX + i, sliderY, sliderX + i, sliderY + sliderHeight);
    }
 
    setfillcolor(RGB(255, 255, 255));
    solidrectangle(sliderX + colorPickerB - 1, sliderY - 5, sliderX + colorPickerB + 1, sliderY + sliderHeight + 5);
 
    swprintf_s(valueText, L"%d", colorPickerB);
    outtextxy(sliderX + sliderWidth + 10, sliderY + 5, valueText);
 
    sliderY += sliderHeight + sliderSpacing;
    settextstyle(16, 0, L"微软雅黑");
    outtextxy(sliderX, sliderY, L"HSV值调整:");
    sliderY += sliderSpacing * 2;
 
    outtextxy(labelX, sliderY + 5, L"H:");
    for (int i = 0; i < sliderWidth; i++) {
        int h = i * 360 / sliderWidth;
        setfillcolor(getHSVColor(h, 100, 100));
        solidrectangle(sliderX + i, sliderY, sliderX + i, sliderY + sliderHeight);
    }
 
    setfillcolor(RGB(255, 255, 255));
    int hPos = colorPickerH * sliderWidth / 360;
    solidrectangle(sliderX + hPos - 1, sliderY - 5, sliderX + hPos + 1, sliderY + sliderHeight + 5);
 
    swprintf_s(valueText, L"%d°", colorPickerH);
    outtextxy(sliderX + sliderWidth + 10, sliderY + 5, valueText);
 
    sliderY += sliderHeight + sliderSpacing;
    outtextxy(labelX, sliderY + 5, L"S:");
    for (int i = 0; i < sliderWidth; i++) {
        int s = i * 100 / sliderWidth;
        setfillcolor(getHSVColor(colorPickerH, s, colorPickerV));
        solidrectangle(sliderX + i, sliderY, sliderX + i, sliderY + sliderHeight);
    }
 
    setfillcolor(RGB(255, 255, 255));
    int sPos = colorPickerS * sliderWidth / 100;
    solidrectangle(sliderX + sPos - 1, sliderY - 5, sliderX + sPos + 1, sliderY + sliderHeight + 5);
 
    swprintf_s(valueText, L"%d%%", colorPickerS);
    outtextxy(sliderX + sliderWidth + 10, sliderY + 5, valueText);
 
    sliderY += sliderHeight + sliderSpacing;
    outtextxy(labelX, sliderY + 5, L"V:");
    for (int i = 0; i < sliderWidth; i++) {
        int v = i * 100 / sliderWidth;
        setfillcolor(getHSVColor(colorPickerH, colorPickerS, v));
        solidrectangle(sliderX + i, sliderY, sliderX + i, sliderY + sliderHeight);
    }
 
    setfillcolor(RGB(255, 255, 255));
    int vPos = colorPickerV * sliderWidth / 100;
    solidrectangle(sliderX + vPos - 1, sliderY - 5, sliderX + vPos + 1, sliderY + sliderHeight + 5);
 
    swprintf_s(valueText, L"%d%%", colorPickerV);
    outtextxy(sliderX + sliderWidth + 10, sliderY + 5, valueText);
 
    int btnWidth = 120;
    int btnHeight = 30;
    int btnY = dialogY + dialogHeight - btnHeight - 20; 
 
    int addBtnX = dialogX + 100;
    setfillcolor(RGB(60, 100, 60));
    solidrectangle(addBtnX, btnY, addBtnX + btnWidth, btnY + btnHeight);

    settextcolor(RGB(220, 220, 220));
    settextstyle(16, 0, L"微软雅黑");
    int textWidth = textwidth(L"添加到调色板");
    int textHeight = textheight(L"添加到调色板");
    int textX = addBtnX + (btnWidth - textWidth) / 2;
    int textY = btnY + (btnHeight - textHeight) / 2;
    outtextxy(textX, textY, L"添加到调色板");
 
    int cancelBtnX = dialogX + dialogWidth - btnWidth - 100;
    setfillcolor(RGB(100, 60, 60));
    solidrectangle(cancelBtnX, btnY, cancelBtnX + btnWidth, btnY + btnHeight);

    textWidth = textwidth(L"取消");
    textX = cancelBtnX + (btnWidth - textWidth) / 2;
    outtextxy(textX, textY, L"取消");
}
 
void MaterialEditor::updateHSVfromRGB() {
    // RGB转换为HSV
    int r = colorPickerR;
    int g = colorPickerG;
    int b = colorPickerB;

    double rd = r / 255.0;
    double gd = g / 255.0;
    double bd = b / 255.0;

    double maxVal = max(max(rd, gd), bd);
    double minVal = min(min(rd, gd), bd);
    double delta = maxVal - minVal;

    // 计算HSV值
    // 色相H (0-359)
    if (delta == 0) {
        colorPickerH = 0;
    }
    else if (maxVal == rd) {
        colorPickerH = (int)(60 * fmod(((gd - bd) / delta), 6));
    }
    else if (maxVal == gd) {
        colorPickerH = (int)(60 * (((bd - rd) / delta) + 2));
    }
    else {
        colorPickerH = (int)(60 * (((rd - gd) / delta) + 4));
    }

    if (colorPickerH < 0) {
        colorPickerH += 360;
    }
 
    if (maxVal == 0) {
        colorPickerS = 0;
    }
    else {
        colorPickerS = (int)((delta / maxVal) * 100);
    }
 
    colorPickerV = (int)(maxVal * 100);
}

void MaterialEditor::updateRGBfromHSV() {
    double h = colorPickerH;
    double s = colorPickerS / 100.0;
    double v = colorPickerV / 100.0;

    double c = v * s;
    double x = c * (1 - fabs(fmod(h / 60.0, 2) - 1));
    double m = v - c;

    double rd, gd, bd;

    if (h < 60) {
        rd = c; gd = x; bd = 0;
    }
    else if (h < 120) {
        rd = x; gd = c; bd = 0;
    }
    else if (h < 180) {
        rd = 0; gd = c; bd = x;
    }
    else if (h < 240) {
        rd = 0; gd = x; bd = c;
    }
    else if (h < 300) {
        rd = x; gd = 0; bd = c;
    }
    else {
        rd = c; gd = 0; bd = x;
    }

    colorPickerR = (int)((rd + m) * 255);
    colorPickerG = (int)((gd + m) * 255);
    colorPickerB = (int)((bd + m) * 255);
}

COLORREF MaterialEditor::getHSVColor(int h, int s, int v) {
    double hue = h;
    double sat = s / 100.0;
    double val = v / 100.0;

    double c = val * sat;
    double x = c * (1 - fabs(fmod(hue / 60.0, 2) - 1));
    double m = val - c;

    double rd, gd, bd;

    if (hue < 60) {
        rd = c; gd = x; bd = 0;
    }
    else if (hue < 120) {
        rd = x; gd = c; bd = 0;
    }
    else if (hue < 180) {
        rd = 0; gd = c; bd = x;
    }
    else if (hue < 240) {
        rd = 0; gd = x; bd = c;
    }
    else if (hue < 300) {
        rd = x; gd = 0; bd = c;
    }
    else {
        rd = c; gd = 0; bd = x;
    }

    int r = (int)((rd + m) * 255);
    int g = (int)((gd + m) * 255);
    int b = (int)((bd + m) * 255);

    return RGB(r, g, b);
}

void MaterialEditor::drawGrid() {
    setlinecolor(RGB(70, 70, 70)); 
    setlinestyle(PS_SOLID, 1); 

    for (int x = 0; x <= Config::TEX_WIDTH; x++) {
        line(editorX + x * cellSize, editorY,
            editorX + x * cellSize, editorY + Config::TEX_HEIGHT * cellSize);
    }
    for (int y = 0; y <= Config::TEX_HEIGHT; y++) {
        line(editorX, editorY + y * cellSize,
            editorX + Config::TEX_WIDTH * cellSize, editorY + y * cellSize);
    }
 
    setlinecolor(RGB(20, 20, 20)); 
    setlinestyle(PS_SOLID, 2); 

    for (int x = 0; x <= Config::TEX_WIDTH; x += 4) {
        line(editorX + x * cellSize, editorY,
            editorX + x * cellSize, editorY + Config::TEX_HEIGHT * cellSize);
    }
    for (int y = 0; y <= Config::TEX_HEIGHT; y += 4) {
        line(editorX, editorY + y * cellSize,
            editorX + Config::TEX_WIDTH * cellSize, editorY + y * cellSize);
    }
 
    setlinecolor(RGB(200, 200, 200)); 
    setlinestyle(PS_SOLID, 3); 

    rectangle(editorX - 1, editorY - 1,
        editorX + Config::TEX_WIDTH * cellSize + 1,
        editorY + Config::TEX_HEIGHT * cellSize + 1);
 
    setlinestyle(PS_SOLID, 1);
}

void MaterialEditor::drawTexture() {
    for (int y = 0; y < Config::TEX_HEIGHT; y++) {
        for (int x = 0; x < Config::TEX_WIDTH; x++) {
            COLORREF color = currentTexture[y * Config::TEX_WIDTH + x];
            setfillcolor(color);
            solidrectangle(editorX + x * cellSize, editorY + y * cellSize,
                editorX + (x + 1) * cellSize - 1, editorY + (y + 1) * cellSize - 1);
        }
    }
}

void MaterialEditor::drawPalette() {
    settextcolor(RGB(255, 255, 255));
    settextstyle(16, 0, L"宋体");
    outtextxy(paletteX, paletteY - 20, L"调色板");
 
    int cols = paletteWidth / colorSize;
    int rows = (int)ceil((float)palette.size() / cols);  
 
    paletteHeight = rows * colorSize;
 
    for (size_t i = 0; i < palette.size(); i++) {
        int row = i / cols;
        int col = i % cols;

        int x1 = paletteX + col * colorSize;
        int y1 = paletteY + row * colorSize;
        int x2 = x1 + colorSize - 1;
        int y2 = y1 + colorSize - 1;
 
        setfillcolor(palette[i]);
        solidrectangle(x1, y1, x2, y2);
 
        if (i == selectedColorIndex) {
            setlinecolor(RGB(255, 255, 255));
            rectangle(x1 - 2, y1 - 2, x2 + 2, y2 + 2);
        }
    }
    COLORREF selected = palette[selectedColorIndex];
    int r = GetRValue(selected);
    int g = GetGValue(selected);
    int b = GetBValue(selected);

    wchar_t colorInfo[64];
    swprintf_s(colorInfo, L"RGB: %d, %d, %d", r, g, b);
    outtextxy(paletteX, paletteY + paletteHeight + 10, colorInfo);
}

void MaterialEditor::drawButtons() {
    for (const auto& button : buttons) {
        // 设置按钮颜色
        if (button.hovered) {
            setfillcolor(RGB(80, 80, 100));
            setlinecolor(RGB(120, 120, 200));
        }
        else {
            setfillcolor(RGB(60, 60, 80));
            setlinecolor(RGB(100, 100, 150));
        }

        // 绘制按钮背景
        fillrectangle(button.x, button.y, button.x + button.width, button.y + button.height);

        // 绘制按钮文本
        settextcolor(RGB(220, 220, 220));
        settextstyle(16, 0, L"微软雅黑");
        setbkmode(TRANSPARENT);

        int textWidth = textwidth(button.text.c_str());
        int textHeight = textheight(button.text.c_str());
        int textX = button.x + (button.width - textWidth) / 2;
        int textY = button.y + (button.height - textHeight) / 2;

        outtextxy(textX, textY, button.text.c_str());
    }
}

void MaterialEditor::drawToolbar() {
    settextcolor(RGB(255, 255, 255));
    settextstyle(min(16, max(12, screenHeight / 40)), 0, L"宋体");

    int lastButtonY = buttonBarY;
    int lastButtonHeight = buttonHeight;

    for (const auto& btn : buttons) {
        if (btn.y + btn.height > lastButtonY + lastButtonHeight) {
            lastButtonY = btn.y;
            lastButtonHeight = btn.height;
        }
    }

    int infoX = buttonBarX;
    int infoY = lastButtonY + lastButtonHeight + screenHeight * 0.03;
 
    wchar_t nameInfo[128];
    swprintf_s(nameInfo, L"当前纹理: %S", textureName.c_str());
    outtextxy(infoX, infoY, nameInfo);
 
    infoY += screenHeight * 0.03;
    outtextxy(infoX, infoY, L"左键: 绘制");
    infoY += screenHeight * 0.03;
    outtextxy(infoX, infoY, L"右键: 擦除（透明）");
 
    infoY += screenHeight * 0.03;
    outtextxy(infoX, infoY, L"Alt+左键: 吸管工具");
 
    infoY += screenHeight * 0.04;
    if (hasChanges) {
        outtextxy(infoX, infoY, L"* 有未保存的更改 *");
    }
 
    outtextxy(paletteX, paletteY + paletteHeight + screenHeight * 0.05, L"提示: 第一个颜色为透明色");
 
    if (isEyedropper) {
        settextcolor(RGB(255, 255, 0));  
        outtextxy(infoX, infoY + screenHeight * 0.03, L"吸管模式: 点击纹理选择颜色");
        settextcolor(RGB(255, 255, 255));  
    }
}

bool MaterialEditor::pixelInEditor(int x, int y) {
    return (x >= editorX && x < editorX + Config::TEX_WIDTH * cellSize &&
        y >= editorY && y < editorY + Config::TEX_HEIGHT * cellSize);
}

bool MaterialEditor::pixelInPalette(int x, int y) {
    return (x >= paletteX && x < paletteX + paletteWidth &&
        y >= paletteY && y < paletteY + paletteHeight);
}

void MaterialEditor::getTextureCoord(int mouseX, int mouseY, int& texX, int& texY) {
    texX = (mouseX - editorX) / cellSize;
    texY = (mouseY - editorY) / cellSize;
}

int MaterialEditor::getPaletteIndex(int mouseX, int mouseY) {
    int col = (mouseX - paletteX) / colorSize;
    int row = (mouseY - paletteY) / colorSize;
    int cols = paletteWidth / colorSize;
 
    int index = row * cols + col;
 
    if (index >= 0 && index < (int)palette.size()) {
        return index;
    }
    return -1;
}

void MaterialEditor::createNewTexture() {
    if (hasChanges) {
        if (MessageBox(GetHWnd(), L"是否保存当前纹理？", L"提示", MB_YESNO) == IDYES) {
            showingSaveDialog = true;
            return;
        }
    }
 
    std::fill(currentTexture.begin(), currentTexture.end(), RGB(255, 0, 255)); 
    hasChanges = false;
    textureName = "新建纹理";
}

bool MaterialEditor::loadTexture(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        MessageBox(GetHWnd(), L"无法打开纹理文件！", L"错误", MB_OK | MB_ICONERROR);
        return false;
    }
 
    int width, height;
    file.read((char*)&width, sizeof(int));
    file.read((char*)&height, sizeof(int));

    if (width != Config::TEX_WIDTH || height != Config::TEX_HEIGHT) {
        file.close();
        MessageBox(GetHWnd(), L"纹理尺寸不匹配！", L"错误", MB_OK | MB_ICONERROR);
        return false;
    }
 
    for (int i = 0; i < width * height; i++) {
        COLORREF color;
        file.read((char*)&color, sizeof(COLORREF));
        if (file.good() && i < currentTexture.size()) {
            currentTexture[i] = color;
        }
    }

    file.close();
    hasChanges = false;
 
    std::string name = filename.substr(filename.find_last_of('\\') + 1);
    name = name.substr(0, name.find_last_of('.'));
    textureName = name;

    return true;
}

bool MaterialEditor::saveTexture(const std::string& filename) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        MessageBox(GetHWnd(), L"无法创建纹理文件！", L"错误", MB_OK | MB_ICONERROR);
        return false;
    }
 
    int width = Config::TEX_WIDTH;
    int height = Config::TEX_HEIGHT;
    file.write((char*)&width, sizeof(int));
    file.write((char*)&height, sizeof(int));
 
    for (const COLORREF& color : currentTexture) {
        file.write((char*)&color, sizeof(COLORREF));
    }

    file.close();
 
    wchar_t message[256];
    swprintf_s(message, L"纹理已保存到：%S", filename.c_str());
    MessageBox(GetHWnd(), message, L"保存成功", MB_OK | MB_ICONINFORMATION);

    return true;
}

void MaterialEditor::fillTexture(COLORREF color) {
    std::fill(currentTexture.begin(), currentTexture.end(), color);
    hasChanges = true;
}

std::string MaterialEditor::getSaveDirectory() {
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

    return path + "\\resources\\textures";
}

void MaterialEditor::reset() {
    createNewTexture();
    selectedColorIndex = 0;
    isDrawing = false;
    isErasing = false;
    isEyedropper = false;  
    hasChanges = false;
    showingSaveDialog = false;
    showingLoadDialog = false;
    showingFileBrowser = false;
    showingColorPicker = false;
    skipNextMouseInput = false;
    prevMouseLeftPressed = false;
    prevMouseRightPressed = false;
}

bool MaterialEditor::isActive() const {
    return active;
}

void MaterialEditor::setActive(bool active) {
    this->active = active;

    if (active) {
        BeginBatchDraw();
        updateScreenSize(); 
        recalculateLayout();  
        reset();
    }
    else {
        EndBatchDraw();
    }
}
 
void MaterialEditor::showImageImportDialog() {
    static bool isDialogOpen = false;
    if (isDialogOpen) {
        return;
    }

    isDialogOpen = true;

    char szFile[MAX_PATH] = { 0 };

    OPENFILENAMEA ofn = { 0 };
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetHWnd();
    ofn.lpstrFilter = "图片文件\0*.bmp;*.jpg;*.jpeg;*.png;*.gif;*.tif\0所有文件\0*.*\0";
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

    bool wasBatchDrawing = true;
    EndBatchDraw();

    FlushBatchDraw();
    cleardevice();

    BOOL result = GetOpenFileNameA(&ofn);

    BeginBatchDraw();

    if (result) {
        if (importImageToTexture(szFile)) {
            std::string fullPath(szFile);
            size_t lastSlash = fullPath.find_last_of("\\/");
            size_t lastDot = fullPath.find_last_of(".");

            if (lastSlash != std::string::npos && lastDot != std::string::npos && lastDot > lastSlash) {
                textureName = fullPath.substr(lastSlash + 1, lastDot - lastSlash - 1);
            }
            else {
                textureName = "导入纹理";
            }

            hasChanges = true;
        }
    }
 
    isDrawing = false;
    isErasing = false;
    isEyedropper = false;
 
    skipNextMouseInput = true;

    isDialogOpen = false;
}

bool MaterialEditor::importImageToTexture(const std::string& filename) {
    IMAGE srcImage;
    WCHAR wFilename[MAX_PATH];
    MultiByteToWideChar(CP_ACP, 0, filename.c_str(), -1, wFilename, MAX_PATH);

    try {
        loadimage(&srcImage, wFilename);
 
        if (srcImage.getwidth() <= 0 || srcImage.getheight() <= 0) {
            MessageBox(GetHWnd(), L"加载图片失败或图片为空！", L"错误", MB_OK | MB_ICONERROR);
            return false;
        }
    }
    catch (...) {
        MessageBox(GetHWnd(), L"无法加载图片文件！", L"错误", MB_OK | MB_ICONERROR);
        return false;
    }
 
    IMAGE finalImage;
    finalImage.Resize(Config::TEX_WIDTH, Config::TEX_HEIGHT);
 
    if (!cropAndResizeImage(&srcImage, &finalImage, Config::TEX_WIDTH)) {
        MessageBox(GetHWnd(), L"处理图像失败！", L"错误", MB_OK | MB_ICONERROR);
        return false;
    }
 
    DWORD* imgBuffer = GetImageBuffer(&finalImage);
    if (!imgBuffer) {
        MessageBox(GetHWnd(), L"无法获取图像缓冲区！", L"错误", MB_OK | MB_ICONERROR);
        return false;
    }
 
    bool hasNonBlackPixels = false;

    for (int i = 0; i < Config::TEX_WIDTH * Config::TEX_HEIGHT; i++) {
        DWORD pixel = imgBuffer[i];
        BYTE b = (pixel & 0xFF);         // 蓝色分量
        BYTE g = ((pixel >> 8) & 0xFF);  // 绿色分量
        BYTE r = ((pixel >> 16) & 0xFF); // 红色分量

        COLORREF rgbColor = RGB(r, g, b);
 
        if (r > 10 || g > 10 || b > 10) {
            hasNonBlackPixels = true;
        }
 
        if (abs(r - 255) < 10 && g < 10 && abs(b - 255) < 10) {
            rgbColor = RGB(255, 0, 255); // 设为透明色
        }

        currentTexture[i] = rgbColor;
    }

    if (!hasNonBlackPixels) {
        MessageBox(GetHWnd(), L"警告：导入的图像全部为黑色或接近黑色！", L"警告", MB_OK | MB_ICONWARNING);
    }

    return true;
}

bool MaterialEditor::cropAndResizeImage(IMAGE* srcImage, IMAGE* dstImage, int targetSize) {
    int srcWidth = srcImage->getwidth();
    int srcHeight = srcImage->getheight();

    if (srcWidth <= 0 || srcHeight <= 0) {
        return false;
    }
 
    int cropSize = min(srcWidth, srcHeight);
    int cropX = (srcWidth - cropSize) / 2;
    int cropY = (srcHeight - cropSize) / 2;
 
    IMAGE croppedImage;
    croppedImage.Resize(cropSize, cropSize);
 
    DWORD* srcBuffer = GetImageBuffer(srcImage);
    DWORD* cropBuffer = GetImageBuffer(&croppedImage);
    DWORD* dstBuffer = GetImageBuffer(dstImage);

    if (!srcBuffer || !cropBuffer || !dstBuffer) {
        return false;
    }
 
    for (int y = 0; y < cropSize; y++) {
        for (int x = 0; x < cropSize; x++) {
            int srcIndex = (y + cropY) * srcWidth + (x + cropX);
            int cropIndex = y * cropSize + x;

            if (srcIndex >= 0 && srcIndex < srcWidth * srcHeight) {
                cropBuffer[cropIndex] = srcBuffer[srcIndex];
            }
        }
    }
 
    double scaleRatio = (double)cropSize / targetSize;
    for (int y = 0; y < targetSize; y++) {
        for (int x = 0; x < targetSize; x++) {
            int srcX = (int)(x * scaleRatio);
            int srcY = (int)(y * scaleRatio);

            srcX = min(max(0, srcX), cropSize - 1);
            srcY = min(max(0, srcY), cropSize - 1);

            int srcIndex = srcY * cropSize + srcX;
            int dstIndex = y * targetSize + x;

            dstBuffer[dstIndex] = cropBuffer[srcIndex];
        }
    }

    return true;
}
