#include "LevelEditor.h"
#include "config.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <filesystem>
namespace fs = std::filesystem;

LevelEditor::LevelEditor()
    : mapWidth(24),
    mapHeight(24),
    editorWidth(800),
    editorHeight(600),
    panelWidth(200),
    selectedTextureIndex(0),
    currentMode(MODE_PILLAR),
    selectedPillarIndex(-1),
    selectedLightIndex(-1),
    isDragging(false),
    scrollOffset(0),
    showHelp(false),
    hasSpawnPoint(false),
    spawnX(0),
    spawnY(0),
    spawnRotation(0),
    showingSaveDialog(false),
    showingLoadDialog(false),
    showingFileBrowser(false),
    showingNewMapDialog(false),
    selectedFileIndex(-1),
    fileListOffset(0),
    maxVisibleFiles(10),
    active(false),
    loadedLevelName("新建关卡"),
    dragOffsetX(0),
    dragOffsetY(0),
    dragStartX(0),
    dragStartY(0),
    ceilingMaterialMode(false),
    floorMaterialMode(false),
    newMapWidth(16),
    newMapHeight(16),
    isDraggingWidthSlider(false),
    isDraggingHeightSlider(false),
    selectedEnemyType(EnemyType::PINK_DEMON),
    selectedEnemyIndex(-1),
    isDraggingObject(false),
    dragStartGridX(0),
    dragStartGridY(0),
    originalObjectX(0),
    originalObjectY(0)
{
    worldMap.resize(maxMapSize, std::vector<int>(maxMapSize, 0));
    ceiling.isEnabled = false;
    ceiling.texture = "";
    floor.isEnabled = false;
    floor.texture = "";
    // 初始化文件名缓冲区
    memset(filenameBuffer, 0, sizeof(filenameBuffer));
}

LevelEditor::~LevelEditor()
{
    // 释放纹理缓存
    for (auto& texture : textureCache) {
        if (texture.second != nullptr) {
            delete texture.second;
        }
    }
    textureCache.clear();
}

void LevelEditor::setActive(bool active) {
    this->active = active;

    if (active) {
        showingSaveDialog = false;
        showingLoadDialog = false;
        showingFileBrowser = false;
    }
}

bool LevelEditor::initialize() {
    try {
        setbkcolor(RGB(0, 0, 0));
        cleardevice();
        loadTextures();
        std::string saveDir = getSaveDirectory();

        if (!createDirectories(saveDir)) {
            DWORD error = GetLastError();
            wchar_t errorMsg[512];
            swprintf_s(errorMsg, L"无法创建目录：%S\n错误代码：%d\n", saveDir.c_str(), error);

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
 
        DWORD attrib = GetFileAttributesA(saveDir.c_str());
        if (attrib == INVALID_FILE_ATTRIBUTES || !(attrib & FILE_ATTRIBUTE_DIRECTORY)) {
            std::cout << "[LevelEditor] ? 目录创建后无法访问" << std::endl;
            wchar_t errorMsg[256];
            MessageBox(GetHWnd(), errorMsg, L"初始化失败", MB_OK | MB_ICONERROR);
            return false;
        }
        createNewMap();
        return true;
    }
    catch (const std::exception& e) {
        std::cout << "[LevelEditor] ? 初始化异常: " << e.what() << std::endl;
        return false;
    }
    catch (...) {
        std::cout << "[LevelEditor] ? 初始化未知异常" << std::endl;
        return false;
    }
}

void LevelEditor::loadTextures()
{
    std::vector<std::string> possiblePaths = {
        "resources\\textures",
    };

    // 尝试获取当前可执行文件路径，然后添加相对路径
    char exePath[MAX_PATH];
    if (GetModuleFileNameA(NULL, exePath, MAX_PATH)) {
        std::string exePathStr(exePath);
        size_t lastSlash = exePathStr.find_last_of("\\/");
        if (lastSlash != std::string::npos) {
            std::string basePath = exePathStr.substr(0, lastSlash);
            size_t doomSlayerPos = basePath.find("DoomSlayer");
            if (doomSlayerPos != std::string::npos) {
                basePath = basePath.substr(0, doomSlayerPos + 10);  
            }
            possiblePaths.insert(possiblePaths.begin(), basePath + "\\resources\\textures");
        }
    }

    std::string texturesPath;
    bool pathFound = false;
 
    for (const auto& path : possiblePaths) {

        try {
            if (fs::exists(path) && fs::is_directory(path)) {
                texturesPath = path;
                pathFound = true;
                break;
            }
            else {
            }
        }
        catch (const std::exception& e) {
            std::cout << "[LevelEditor] ? 检查路径异常: " << path << " - " << e.what() << std::endl;
        }
        catch (...) {
            std::cout << "[LevelEditor] ? 检查路径未知异常: " << path << std::endl;
        }
    }

    // 如果仍然找不到路径，创建默认目录并添加默认纹理
    if (!pathFound) {
        std::cout << "[LevelEditor] 警告: 未找到纹理目录，创建默认目录" << std::endl;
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

            texturesPath = path + "\\resources\\textures";
            fs::create_directories(texturesPath);
            pathFound = true;
        }
        catch (const std::exception& e) {
            std::cout << "[LevelEditor] ? 创建目录异常: " << e.what() << std::endl;
            addDefaultTexture();
            return;
        }
    }

    int fileCount = 0;
    int loadedCount = 0;

    try {
        auto dirIter = fs::directory_iterator(texturesPath);
        for (const auto& entry : dirIter) {
            fileCount++;

            if (!entry.is_regular_file()) {
                continue;
            }

            auto ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);


            if (ext == ".bmp" || ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".tex") {
                std::string textureName = getFileNameWithoutExtension(entry.path().filename().string());

                try {
                    IMAGE* texture = new IMAGE();

                    // 对于.tex文件，需要从MaterialEditor中特殊处理
                    if (ext == ".tex") {

                        // 创建一个32x32的空白图像
                        texture->Resize(32, 32);
                        SetWorkingImage(texture);
                        setfillcolor(RGB(255, 0, 255)); // 默认透明色
                        solidrectangle(0, 0, 31, 31);
                        SetWorkingImage(nullptr);

                        // 读取.tex文件内容
                        std::ifstream file(entry.path().string(), std::ios::binary);
                        if (file.is_open()) {
                            // 读取头信息 (宽度和高度)
                            int width, height;
                            file.read((char*)&width, sizeof(int));
                            file.read((char*)&height, sizeof(int));

                            if (width == 32 && height == 32) {
                                // 获取图像缓冲区
                                DWORD* imgBuffer = GetImageBuffer(texture);

                                // 读取像素数据
                                for (int i = 0; i < width * height && file.good(); i++) {
                                    COLORREF color;
                                    file.read((char*)&color, sizeof(COLORREF));

                                    // 转换为EasyX格式并写入缓冲区
                                    BYTE r = GetRValue(color);
                                    BYTE g = GetGValue(color);
                                    BYTE b = GetBValue(color);
                                    imgBuffer[i] = RGB(b, g, r); // 注意RGB顺序
                                }

                                textureNames.push_back(textureName);
                                textureCache[textureName] = texture;
                                loadedCount++;
                                continue;  
                            }
                            else {
                                std::cout << "[LevelEditor] ? .tex文件尺寸不匹配: " << width << "x" << height << std::endl;
                            }
                            file.close();
                        }
                        else {
                            std::cout << "[LevelEditor] ? 无法打开.tex文件" << std::endl;
                        }

                        delete texture; 
                        continue;
                    }
 
                    if (loadImageSafely(texture, entry.path().wstring().c_str(), 32, 32)) {
                        textureNames.push_back(textureName);
                        textureCache[textureName] = texture;
                        loadedCount++;
                    }
                    else {
                        std::cerr << "[LevelEditor] ? 加载纹理失败: " << textureName << std::endl;
                        delete texture;
                    }
                }
                catch (const std::exception& e) {
                    std::cerr << "[LevelEditor] ? 加载纹理异常 " << textureName << ": " << e.what() << std::endl;
                }
                catch (...) {
                    std::cerr << "[LevelEditor] ? 加载纹理未知异常: " << textureName << std::endl;
                }
            }
            else {
                std::cout << "[LevelEditor] 跳过不支持的文件格式" << std::endl;
            }
        }
    }
    catch (const std::exception& e) {
        std::cerr << "[LevelEditor] ? 遍历目录异常: " << e.what() << std::endl;
    }
    catch (...) {
        std::cerr << "[LevelEditor] ? 遍历目录未知异常" << std::endl;
    }
 
    if (textureNames.empty()) {
        std::cout << "[LevelEditor] 未加载到任何纹理，添加默认纹理" << std::endl;
        addDefaultTexture();
    }
}

bool LevelEditor::loadImageSafely(IMAGE* img, const wchar_t* filename, int width, int height) {

    try {
        if (_waccess(filename, 0) != 0) {
            std::wcout << L"[LevelEditor] ? 文件不存在: " << filename << std::endl;
            return false;
        }
        loadimage(img, filename, width, height);
        int imgWidth = img->getwidth();
        int imgHeight = img->getheight();

        if (imgWidth <= 0 || imgHeight <= 0) {
            std::wcout << L"[LevelEditor] ? 图像尺寸无效" << std::endl;
            return false;
        }
        return true;
    }
    catch (const std::exception& e) {
        std::cout << "[LevelEditor] ? loadImageSafely 异常: " << e.what() << std::endl;
        return false;
    }
    catch (...) {
        std::wcout << L"[LevelEditor] ? loadImageSafely 未知异常" << std::endl;
        return false;
    }
}

void LevelEditor::addDefaultTexture() {

    try {
        textureNames.push_back("DEFAULT");
        IMAGE* defaultTexture = new IMAGE(32, 32);

        SetWorkingImage(defaultTexture);
        setfillcolor(RGB(255, 0, 0));
        fillrectangle(0, 0, 31, 31);
        setfillcolor(RGB(255, 255, 255));
        fillrectangle(4, 4, 27, 27);
        SetWorkingImage(nullptr);
        ;        textureCache["DEFAULT"] = defaultTexture;

    }
    catch (const std::exception& e) {
        std::cout << "[LevelEditor] ? 创建默认纹理异常: " << e.what() << std::endl;
    }
    catch (...) {
        std::cout << "[LevelEditor] ? 创建默认纹理未知异常" << std::endl;
    }

}

std::string LevelEditor::getFileNameWithoutExtension(const std::string& path)
{
    size_t lastSlash = path.find_last_of("/\\");
    std::string filename = (lastSlash != std::string::npos) ? path.substr(lastSlash + 1) : path;

    size_t lastDot = filename.find_last_of(".");
    return (lastDot != std::string::npos) ? filename.substr(0, lastDot) : filename;
}

void LevelEditor::createNewMap()
{
    try {
        worldMap.clear();
        worldMap.resize(mapWidth, std::vector<int>(mapHeight, 0));
 
        pillars.clear();
        lights.clear();
        enemies.clear();  
 
        hasSpawnPoint = false;
        spawnX = 0;
        spawnY = 0;
        spawnRotation = 0;
 
        ceiling.isEnabled = false;
        ceiling.texture = "";
        floor.isEnabled = false;
        floor.texture = "";
 
        selectedPillarIndex = -1;
        selectedLightIndex = -1;
        selectedEnemyIndex = -1;  
        isDragging = false;
        currentMode = MODE_PILLAR;
 
        ceilingMaterialMode = false;
        floorMaterialMode = false;
 
        selectedTextureIndex = 0;
 
        scrollOffset = 0;
 
        isMiddleMouseDragging = false;
        mapOffsetX = 0;
        mapOffsetY = 0;
    }
    catch (const std::exception& e) {
        std::cout << "[LevelEditor] ? 创建新地图异常: " << e.what() << std::endl;
    }
}

void LevelEditor::handleSaveDialogInput() {
    ExMessage msg;
    bool hasEscapePressed = false;
    bool hasEnterPressed = false;
    bool hasBackspacePressed = false;
 
    while (peekmessage(&msg, EX_KEY)) {
        if (msg.message == WM_KEYDOWN) {
            if (msg.vkcode == VK_ESCAPE) {
                hasEscapePressed = true;
            }
            else if (msg.vkcode == VK_RETURN) {
                hasEnterPressed = true;
            }
            else if (msg.vkcode == VK_BACK) {
                hasBackspacePressed = true;
            }
        }
    }
 
    while (peekmessage(&msg, EX_CHAR)) {
        if (msg.message == WM_CHAR) {
            // 处理可打印字符
            if (msg.ch >= 32 && msg.ch <= 126) {
                int len = strlen(filenameBuffer);
                if (len < 254) { // 保留结尾的\0
                    filenameBuffer[len] = msg.ch;
                    filenameBuffer[len + 1] = '\0';
                }
            }
        }
    }
 
    if (hasEscapePressed) {
        showingSaveDialog = false;
        return;
    }

    if (hasEnterPressed) {
        if (strlen(filenameBuffer) > 0) {
            std::string filename = getSaveDirectory() + "\\" + filenameBuffer + ".level";
            if (saveMap(filename)) {
                loadedLevelName = filenameBuffer;
                showingSaveDialog = false;
            }
        }
        return;
    }
 
    if (hasBackspacePressed) {
        int len = strlen(filenameBuffer);
        if (len > 0) {
            filenameBuffer[len - 1] = '\0';
        }
    }
}

void LevelEditor::handleFileBrowserInput() {
    ExMessage msg;
    bool hasEscapePressed = false;
    bool hasEnterPressed = false;
    bool hasUpPressed = false;
    bool hasDownPressed = false;
    bool hasLeftMousePressed = false;
    int mouseX = 0;
    int mouseY = 0;
 
    while (peekmessage(&msg, EX_KEY)) {
        if (msg.message == WM_KEYDOWN) {
            switch (msg.vkcode) {
            case VK_ESCAPE:
                hasEscapePressed = true;
                break;
            case VK_RETURN:
                hasEnterPressed = true;
                break;
            case VK_UP:
                hasUpPressed = true;
                break;
            case VK_DOWN:
                hasDownPressed = true;
                break;
            }
        }
    }
 
    while (peekmessage(&msg, EX_MOUSE)) {
        if (msg.message == WM_LBUTTONDOWN) {
            hasLeftMousePressed = true;
            mouseX = msg.x;
            mouseY = msg.y;
        }
    }
 
    if (hasEscapePressed) {
        showingFileBrowser = false;
        return;
    }
 
    if (hasUpPressed && fileListOffset > 0) {
        fileListOffset--;
    }
    else if (hasDownPressed && fileListOffset + maxVisibleFiles < fileList.size()) {
        fileListOffset++;
    }
 
    if (hasEnterPressed && selectedFileIndex >= 0 && selectedFileIndex < fileList.size()) {
        std::string filename = getSaveDirectory() + "\\" + fileList[selectedFileIndex];
        if (loadMap(filename)) {
            loadedLevelName = getFileNameWithoutExtension(fileList[selectedFileIndex]);
            showingFileBrowser = false;
        }
        return;
    }
 
    if (hasLeftMousePressed) {
        handleFileBrowserMouseClick(mouseX, mouseY);
    }
}

void LevelEditor::handleFileBrowserMouseClick(int mouseX, int mouseY) {
    int dialogWidth = min(500, Config::SCREEN_WIDTH * 0.6);
    int dialogHeight = min(400, Config::SCREEN_HEIGHT * 0.7);
    int dialogX = (Config::SCREEN_WIDTH - dialogWidth) / 2;
    int dialogY = (Config::SCREEN_HEIGHT - dialogHeight) / 2;
 
    int fileY = dialogY + 70;  
    int fileHeight = 25;  
 
    for (int i = 0; i < maxVisibleFiles && i + fileListOffset < fileList.size(); i++) {
        int itemY = fileY + i * fileHeight;
        if (mouseX >= dialogX + 20 && mouseX <= dialogX + dialogWidth - 20 &&
            mouseY >= itemY && mouseY < itemY + fileHeight) {
            selectedFileIndex = i + fileListOffset;

            // 双击加载文件
            static DWORD lastClickTime = 0;
            DWORD currentTime = GetTickCount();
            if (currentTime - lastClickTime < 500) { // 500ms内的双击
                std::string filename = getSaveDirectory() + "\\" + fileList[selectedFileIndex];
                if (loadMap(filename)) {
                    loadedLevelName = getFileNameWithoutExtension(fileList[selectedFileIndex]);
                    showingFileBrowser = false;
                }
            }
            lastClickTime = currentTime;
            break;
        }
    }
 
    int btnY = dialogY + dialogHeight - 50;
    int btnWidth = 120;
    int btnHeight = 30;
    int loadBtnX = dialogX + dialogWidth / 2 - btnWidth / 2;

    if (selectedFileIndex >= 0 && mouseX >= loadBtnX && mouseX < loadBtnX + btnWidth &&
        mouseY >= btnY && mouseY < btnY + btnHeight) {
        std::string filename = getSaveDirectory() + "\\" + fileList[selectedFileIndex];
        if (loadMap(filename)) {
            loadedLevelName = getFileNameWithoutExtension(fileList[selectedFileIndex]);
            showingFileBrowser = false;
        }
    }
}

void LevelEditor::handleToolbarInput(int mouseX, int mouseY, bool hasMouseLeftPressed) {
    int toolbarY = 5;
    int toolbarHeight = 30;
    int buttonWidth = 65;  
    int buttonHeight = toolbarHeight;
    int buttonSpacing = 3;  
    int toolbarX = 220;  
 
    if (hasMouseLeftPressed) {
        if (currentMode == MODE_ENEMY) {
            int panelX = Config::SCREEN_WIDTH - panelWidth - 250;  
            int selectorY = Config::SCREEN_HEIGHT - 120; 
            int selectorHeight = 45;
            int selectorButtonWidth = 90;
            int selectorButtonHeight = selectorHeight - 20;
            int selectorButtonSpacing = 8;
            int btnY = selectorY + 18; 
            int pinkBtnX = panelX + 5;
            if (isPointInRect(mouseX, mouseY, pinkBtnX, btnY, selectorButtonWidth, selectorButtonHeight)) {
                selectedEnemyType = EnemyType::PINK_DEMON;
                return;
            }
 
            int brainBtnX = pinkBtnX + selectorButtonWidth + selectorButtonSpacing;
            if (isPointInRect(mouseX, mouseY, brainBtnX, btnY, selectorButtonWidth, selectorButtonHeight)) {
                selectedEnemyType = EnemyType::BRAIN_DEMON;
                return;
            }
        }

        // 按钮1-6: 各种模式
        for (int i = 0; i < 6; i++) {
            int btnX = toolbarX + i * (buttonWidth + buttonSpacing);
            if (isPointInRect(mouseX, mouseY, btnX, toolbarY, buttonWidth, buttonHeight)) {
                currentMode = static_cast<EditorMode>(i);
                return;
            }
        }

        // 菜单按钮区域
        int menuX = Config::SCREEN_WIDTH - 280;  
        int menuButtonWidth = 55;  

        // 帮助按钮
        if (isPointInRect(mouseX, mouseY, menuX, toolbarY, menuButtonWidth, buttonHeight)) {
            showHelp = !showHelp;
        }
        // 新建按钮
        else if (isPointInRect(mouseX, mouseY, menuX + menuButtonWidth + buttonSpacing, toolbarY, menuButtonWidth, buttonHeight)) {
            drawNewMapDialog();
        }
        // 保存按钮
        else if (isPointInRect(mouseX, mouseY, menuX + (menuButtonWidth + buttonSpacing) * 2, toolbarY, menuButtonWidth, buttonHeight)) {
            showingSaveDialog = true;
            memset(filenameBuffer, 0, sizeof(filenameBuffer));
            strcpy_s(filenameBuffer, loadedLevelName.c_str());
        }
        // 加载按钮
        else if (isPointInRect(mouseX, mouseY, menuX + (menuButtonWidth + buttonSpacing) * 3, toolbarY, menuButtonWidth, buttonHeight)) {
            showingFileBrowser = true;
            refreshFileList();
            selectedFileIndex = -1;
            fileListOffset = 0;
        }
    }
}

void LevelEditor::handleMapEditing(int gridX, int gridY, int mouseX, int mouseY, bool hasMouseLeftPressed, bool hasMouseRightPressed) {
    static bool isLeftMouseDown = false;
    static bool isRightMouseDown = false;

    if (hasMouseLeftPressed) {
        isLeftMouseDown = true;
    }
    else {
        ExMessage msg;
        if (peekmessage(&msg, EX_MOUSE) && msg.message == WM_LBUTTONUP) {
            isLeftMouseDown = false;
        }
    }

    if (hasMouseRightPressed) {
        isRightMouseDown = true;
    }
    else {
        ExMessage msg;
        if (peekmessage(&msg, EX_MOUSE) && msg.message == WM_RBUTTONUP) {
            isRightMouseDown = false;
        }
    }
 
    if (currentMode == MODE_SELECT) {
        handleSelectMode(gridX, gridY, mouseX, mouseY, hasMouseLeftPressed, hasMouseRightPressed, isLeftMouseDown);
    }
    else if (currentMode == MODE_PILLAR) {
        if (hasMouseLeftPressed) {
            int existingPillar = getPillarIndexAt(gridX, gridY);
            if (existingPillar == -1) {
                Pillar newPillar;
                newPillar.x = gridX;
                newPillar.y = gridY;
                newPillar.texture = textureNames[selectedTextureIndex];
                pillars.push_back(newPillar);
            }
            else {
                pillars[existingPillar].texture = textureNames[selectedTextureIndex];
            }
        }
        else if (hasMouseRightPressed) {
            int pillarIndex = getPillarIndexAt(gridX, gridY);
            if (pillarIndex != -1) {
                deletePillar(pillarIndex);
            }
        }
    }
    else if (currentMode == MODE_LIGHT) {
        if (hasMouseLeftPressed) {
            int existingLight = getLightIndexAt(gridX, gridY);
            if (existingLight == -1) {
                // 添加新光源，使用config.h中的配置
                Light newLight;
                newLight.x = gridX;
                newLight.y = gridY;
                newLight.color = Config::LIGHT_COLOR; 
                newLight.intensity = Config::LIGHT_INTENSITY; 
                newLight.radius = Config::LIGHT_RADIUS;  
                lights.push_back(newLight);
            }
        }
    }
    else if (currentMode == MODE_SPAWN) {
        if (hasMouseLeftPressed) {
            spawnX = gridX;
            spawnY = gridY;
            hasSpawnPoint = true;
        }
        else if (hasMouseRightPressed && hasSpawnPoint) {
            spawnRotation = (spawnRotation + 90) % 360;
        }
    }
    else if (currentMode == MODE_ENEMY) {
        if (hasMouseLeftPressed) {
            int existingEnemy = getEnemyIndexAt(gridX, gridY);
            if (existingEnemy == -1) {
                Enemy newEnemy;
                newEnemy.x = gridX;
                newEnemy.y = gridY;
                newEnemy.type = selectedEnemyType;
 
                if (selectedEnemyType == EnemyType::PINK_DEMON) {
                    newEnemy.health = 80.0;
                    newEnemy.range = 1.8;
                    newEnemy.speed = 4.0;
                }
                else if (selectedEnemyType == EnemyType::BRAIN_DEMON) {
                    newEnemy.health = 100.0;
                    newEnemy.range = 8.0;
                    newEnemy.speed = 3.0;
                }

                enemies.push_back(newEnemy);

            }
            else {
                enemies[existingEnemy].type = selectedEnemyType;
            }
        }
        else if (hasMouseRightPressed) {
            int enemyIndex = getEnemyIndexAt(gridX, gridY);
            if (enemyIndex != -1) {
                deleteEnemy(enemyIndex);
            }
        }
    }
    else if (currentMode == MODE_DELETE) {
        if (hasMouseLeftPressed) {
            int pillarIndex = getPillarIndexAt(gridX, gridY);
            if (pillarIndex != -1) {
                deletePillar(pillarIndex);
            }
            else {
                int enemyIndex = getEnemyIndexAt(gridX, gridY);
                if (enemyIndex != -1) {
                    deleteEnemy(enemyIndex);
                }
                else {
                    int lightIndex = getLightIndexAt(gridX, gridY);
                    if (lightIndex != -1) {
                        deleteLight(lightIndex);
                    }
                    else if (isSpawnPointAt(gridX, gridY)) {
                        clearSpawnPoint();
                    }
                }
            }
        }
    }
}

void LevelEditor::handleSelectMode(int gridX, int gridY, int mouseX, int mouseY, bool hasMouseLeftPressed, bool hasMouseRightPressed, bool isLeftMouseDown) {
    if (!isLeftMouseDown) {
        isDraggingObject = false;
    }

    if (hasMouseLeftPressed) {
        int newSelectedPillar = getPillarIndexAt(gridX, gridY);
        int newSelectedLight = getLightIndexAt(gridX, gridY);
        int newSelectedEnemy = getEnemyIndexAt(gridX, gridY);

        if (newSelectedPillar != -1 || newSelectedLight != -1 || newSelectedEnemy != -1) {
            selectedPillarIndex = newSelectedPillar;
            selectedLightIndex = newSelectedLight;
            selectedEnemyIndex = newSelectedEnemy;

            if (newSelectedPillar != -1 || newSelectedLight != -1) {
                selectedPillarIndex = newSelectedPillar;
                selectedLightIndex = newSelectedLight;

                isDraggingObject = true;
                dragStartGridX = gridX;
                dragStartGridY = gridY;

                if (selectedPillarIndex != -1) {
                    originalObjectX = pillars[selectedPillarIndex].x;
                    originalObjectY = pillars[selectedPillarIndex].y;
                }
                else {
                    originalObjectX = lights[selectedLightIndex].x;
                    originalObjectY = lights[selectedLightIndex].y;
                }
            }
        }
        else if (selectedPillarIndex != -1 || selectedLightIndex != -1) {
            if (gridX >= 0 && gridX < mapWidth && gridY >= 0 && gridY < mapHeight) {
                if (selectedPillarIndex != -1) {
                    pillars[selectedPillarIndex].x = gridX;
                    pillars[selectedPillarIndex].y = gridY;
                }
                else if (selectedLightIndex != -1) {
                    lights[selectedLightIndex].x = gridX;
                    lights[selectedLightIndex].y = gridY;
                }
            }
        }
        else {
            selectedPillarIndex = -1;
            selectedLightIndex = -1;
            selectedEnemyIndex = -1;
        }
    }
 
    if (isDraggingObject && isLeftMouseDown &&
        (gridX != dragStartGridX || gridY != dragStartGridY)) {
        int offsetX = gridX - dragStartGridX;
        int offsetY = gridY - dragStartGridY;

        if (selectedPillarIndex != -1) {
            pillars[selectedPillarIndex].x = originalObjectX + offsetX;
            pillars[selectedPillarIndex].y = originalObjectY + offsetY;

            pillars[selectedPillarIndex].x = max(0, min(mapWidth - 1, pillars[selectedPillarIndex].x));
            pillars[selectedPillarIndex].y = max(0, min(mapHeight - 1, pillars[selectedPillarIndex].y));
        }
        else if (selectedLightIndex != -1) {
            lights[selectedLightIndex].x = originalObjectX + offsetX;
            lights[selectedLightIndex].y = originalObjectY + offsetY;

            lights[selectedLightIndex].x = max(0, min(mapWidth - 1, lights[selectedLightIndex].x));
            lights[selectedLightIndex].y = max(0, min(mapHeight - 1, lights[selectedLightIndex].y));
        }
    }

    if (hasMouseRightPressed) {
        if (selectedPillarIndex != -1) {
            deletePillar(selectedPillarIndex);
            selectedPillarIndex = -1;
        }
        else if (selectedLightIndex != -1) {
            deleteLight(selectedLightIndex);
            selectedLightIndex = -1;
        }
        else if (selectedEnemyIndex != -1) {
            deleteEnemy(selectedEnemyIndex);
            selectedEnemyIndex = -1;
        }
    }
}

void LevelEditor::drawNewMapDialog() {
    setfillcolor(RGB(0, 0, 0));
    solidrectangle(0, 0, Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT);
 
    int dialogWidth = 500;
    int dialogHeight = 300;
    int dialogX = (Config::SCREEN_WIDTH - dialogWidth) / 2;
    int dialogY = (Config::SCREEN_HEIGHT - dialogHeight) / 2;

    setfillcolor(RGB(60, 60, 60));
    solidrectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);

    setlinecolor(RGB(120, 120, 120));
    rectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);
 
    settextcolor(RGB(255, 255, 255));
    settextstyle(20, 0, L"微软雅黑");
    outtextxy(dialogX + 20, dialogY + 20, L"新建地图");
 
    int sliderWidth = 200;
    int sliderHeight = 20;
    int sliderX = dialogX + 150;
    int minValue = 1;
    int maxValue = maxMapSize;
 
    settextstyle(16, 0, L"微软雅黑");
    outtextxy(dialogX + 20, dialogY + 60, L"地图宽度:");

    int widthSliderY = dialogY + 80;
 
    setfillcolor(RGB(40, 40, 40));
    solidrectangle(sliderX, widthSliderY, sliderX + sliderWidth, widthSliderY + sliderHeight);
 
    setlinecolor(RGB(100, 100, 100));
    rectangle(sliderX, widthSliderY, sliderX + sliderWidth, widthSliderY + sliderHeight);
 
    int widthSliderPos = sliderX + ((newMapWidth - minValue) * sliderWidth) / (maxValue - minValue);
    setfillcolor(RGB(80, 120, 200));
    solidrectangle(widthSliderPos - 5, widthSliderY - 2, widthSliderPos + 5, widthSliderY + sliderHeight + 2);
 
    WCHAR widthValueText[16];
    swprintf_s(widthValueText, L"%d", newMapWidth);
    outtextxy(sliderX + sliderWidth + 15, widthSliderY + 2, widthValueText);
 
    outtextxy(dialogX + 20, dialogY + 110, L"地图高度:");

    int heightSliderY = dialogY + 130;
 
    setfillcolor(RGB(40, 40, 40));
    solidrectangle(sliderX, heightSliderY, sliderX + sliderWidth, heightSliderY + sliderHeight);
 
    setlinecolor(RGB(100, 100, 100));
    rectangle(sliderX, heightSliderY, sliderX + sliderWidth, heightSliderY + sliderHeight);
 
    int heightSliderPos = sliderX + ((newMapHeight - minValue) * sliderWidth) / (maxValue - minValue);
    setfillcolor(RGB(80, 120, 200));
    solidrectangle(heightSliderPos - 5, heightSliderY - 2, heightSliderPos + 5, heightSliderY + sliderHeight + 2);
 
    WCHAR heightValueText[16];
    swprintf_s(heightValueText, L"%d", newMapHeight);
    outtextxy(sliderX + sliderWidth + 15, heightSliderY + 2, heightValueText);
 
    settextstyle(12, 0, L"微软雅黑");
    settextcolor(RGB(180, 180, 180));
    outtextxy(sliderX, widthSliderY + 25, L"1");

    WCHAR maxValueText[8];
    swprintf_s(maxValueText, L"%d", maxValue);
    int maxTextWidth = textwidth(maxValueText);
    outtextxy(sliderX + sliderWidth - maxTextWidth, widthSliderY + 25, maxValueText);

    outtextxy(sliderX, heightSliderY + 25, L"1");
    outtextxy(sliderX + sliderWidth - maxTextWidth, heightSliderY + 25, maxValueText);
 
    settextstyle(16, 0, L"微软雅黑");
    settextcolor(RGB(255, 255, 255));

    setfillcolor(RGB(80, 120, 80));
    solidrectangle(dialogX + 200, dialogY + 220, dialogX + 280, dialogY + 250);
    outtextxy(dialogX + 220, dialogY + 227, L"确定");

    setfillcolor(RGB(120, 80, 80));
    solidrectangle(dialogX + 300, dialogY + 220, dialogX + 380, dialogY + 250);
    outtextxy(dialogX + 320, dialogY + 227, L"取消");
 
    settextstyle(14, 0, L"微软雅黑");
    settextcolor(RGB(200, 200, 200));
    outtextxy(dialogX + 20, dialogY + 180, L"拖动滑块调整地图大小，或按回车确认，ESC取消");
}

bool LevelEditor::isPointInRect(int x, int y, int rectX, int rectY, int rectWidth, int rectHeight) {
    return x >= rectX && x < rectX + rectWidth && y >= rectY && y < rectY + rectHeight;
}

void LevelEditor::render() {
    if (!active) {
        return;
    }
    try {
        cleardevice();
 
        setfillcolor(RGB(10, 10, 10));
        solidrectangle(0, 0, Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT);

        // 绘制编辑区域背景 - 应用地图偏移
        int editorX = 10 + mapOffsetX;
        int editorY = 40 + mapOffsetY;
        setfillcolor(RGB(0, 0, 0));
        solidrectangle(editorX, editorY, editorX + mapWidth * cellSize, editorY + mapHeight * cellSize);
 
        drawGrid();
        drawCeilingFloor();
        drawPillars();
        drawEnemies();
        drawLights();
        drawSpawnPoint();
 
        setfillcolor(RGB(10, 10, 10));
        solidrectangle(0, 0, Config::SCREEN_WIDTH, 40);
        settextcolor(RGB(255, 255, 255));
        settextstyle(24, 0, _T("宋体"));
        outtextxy(10, 10, _T("关卡编辑器"));

        std::string titleWithLevel = "当前关卡: " + loadedLevelName;
        settextstyle(16, 0, _T("宋体"));
        std::wstring wstr = std::wstring(titleWithLevel.begin(), titleWithLevel.end());
        outtextxy(220, 15, wstr.c_str());
 
        drawToolbar();
 
        int statusY = Config::SCREEN_HEIGHT - 30;
        setfillcolor(RGB(40, 40, 40));
        solidrectangle(0, statusY, Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT);
 
        drawStatusBar();
        drawTexturePanel();
 
        if (showHelp) {
            drawHelpText();
        }
 
        if (showingNewMapDialog) {
            drawNewMapDialog();
        }
 
        if (showingSaveDialog) {
            drawFileDialog();
        }
 
        if (showingFileBrowser) {
            drawFileBrowser();
        }

    }
    catch (const std::exception& e) {
        std::cout << "[LevelEditor] ? 渲染异常: " << e.what() << std::endl;
    }
    catch (...) {
        std::cout << "[LevelEditor] ? 渲染未知异常" << std::endl;
    }
}

void LevelEditor::drawToolbar() {
    int toolbarY = 5;
    int toolbarHeight = 30;
    int buttonWidth = 65; 
    int buttonHeight = toolbarHeight;
    int buttonSpacing = 3;  
    int toolbarX = 220;  
 
    static int lastMouseX = 0;
    static int lastMouseY = 0;
 
    int mouseX = lastMouseX;
    int mouseY = lastMouseY;
 
    const char* modeNames[] = { "墙体", "光源", "生成", "敌人", "选择", "删除" };

    for (int i = 0; i < 6; i++) {  
        int btnX = toolbarX + i * (buttonWidth + buttonSpacing);
 
        bool isHovered = isPointInRect(mouseX, mouseY, btnX, toolbarY, buttonWidth, buttonHeight);
 
        if (currentMode == i) {
            if (isHovered) {
                setfillcolor(RGB(100, 140, 220));  
            }
            else {
                setfillcolor(RGB(80, 120, 200));  
            }
        }
        else {
            if (isHovered) {
                setfillcolor(RGB(80, 80, 80));  
            }
            else {
                setfillcolor(RGB(60, 60, 60));  
            }
        }

        solidrectangle(btnX, toolbarY, btnX + buttonWidth, toolbarY + buttonHeight);
 
        if (isHovered) {
            setlinecolor(RGB(150, 150, 150));
            setlinestyle(PS_SOLID, 1);
            rectangle(btnX, toolbarY, btnX + buttonWidth, toolbarY + buttonHeight);
        }

        settextcolor(RGB(255, 255, 255));
        settextstyle(14, 0, _T("宋体"));  
 
        WCHAR wModeName[64];
        MultiByteToWideChar(CP_ACP, 0, modeNames[i], -1, wModeName, 64);
 
        int textWidth = textwidth(wModeName);
        int textHeight = textheight(wModeName);
        outtextxy(btnX + (buttonWidth - textWidth) / 2, toolbarY + (buttonHeight - textHeight) / 2, wModeName);
    }
 
    if (currentMode == MODE_ENEMY) {
        drawEnemyTypeSelector();
    }
 
    int menuX = Config::SCREEN_WIDTH - 330;  
    int menuButtonWidth = 55; 
    const char* menuNames[] = { "帮助", "新建", "保存", "加载", "主菜单" };  

    for (int i = 0; i < 5; i++) {  
        int btnX = menuX + i * (menuButtonWidth + buttonSpacing);
 
        bool isHovered = isPointInRect(mouseX, mouseY, btnX, toolbarY, menuButtonWidth, buttonHeight);
 
        if (i == 0 && showHelp) {
            if (isHovered) {
                setfillcolor(RGB(100, 220, 140));  
            }
            else {
                setfillcolor(RGB(80, 200, 120));  
            }
        }
        else if (i == 4) {
            if (isHovered) {
                setfillcolor(RGB(140, 100, 100)); 
            }
            else {
                setfillcolor(RGB(120, 80, 80));  
            }
        }
        else {
            if (isHovered) {
                setfillcolor(RGB(100, 100, 100));  
            }
            else {
                setfillcolor(RGB(80, 80, 80));  
            }
        }

        solidrectangle(btnX, toolbarY, btnX + menuButtonWidth, toolbarY + buttonHeight);
 
        if (isHovered) {
            setlinecolor(RGB(200, 200, 200));
            setlinestyle(PS_SOLID, 1);
            rectangle(btnX, toolbarY, btnX + menuButtonWidth, toolbarY + buttonHeight);
        }

        settextcolor(RGB(255, 255, 255));
        settextstyle(14, 0, _T("宋体"));  
 
        WCHAR wmenuName[64];
        MultiByteToWideChar(CP_ACP, 0, menuNames[i], -1, wmenuName, 64);
        int textWidth = textwidth(wmenuName);
        int textHeight = textheight(wmenuName);
        outtextxy(btnX + (menuButtonWidth - textWidth) / 2, toolbarY + (buttonHeight - textHeight) / 2, wmenuName);
    }
}

void LevelEditor::drawEnemyTypeSelector() {
    int panelX = Config::SCREEN_WIDTH - panelWidth - 250;  
    int selectorY = Config::SCREEN_HEIGHT - 120;  
    int selectorHeight = 45;   
    int buttonWidth = 90; 
    int buttonHeight = selectorHeight - 20;
    int buttonSpacing = 8;                       
    int selectorWidth = (buttonWidth + buttonSpacing) * 2 + 10;  
 
    setfillcolor(RGB(40, 40, 40));
    solidrectangle(panelX, selectorY, panelX + selectorWidth, selectorY + selectorHeight);
 
    setlinecolor(RGB(120, 120, 120));
    rectangle(panelX, selectorY, panelX + selectorWidth, selectorY + selectorHeight);
 
    settextcolor(RGB(255, 255, 255));
    settextstyle(14, 0, _T("宋体"));
    outtextxy(panelX + 5, selectorY + 2, _T("敌人类型"));
 
    int pinkBtnX = panelX + 5;
    int btnY = selectorY + 18;  

    if (selectedEnemyType == EnemyType::PINK_DEMON) {
        setfillcolor(RGB(255, 100, 150)); 
        setlinecolor(RGB(255, 150, 200));
    }
    else {
        setfillcolor(RGB(200, 80, 120)); 
        setlinecolor(RGB(150, 60, 100));
    }
    solidrectangle(pinkBtnX, btnY, pinkBtnX + buttonWidth, btnY + buttonHeight);
    rectangle(pinkBtnX, btnY, pinkBtnX + buttonWidth, btnY + buttonHeight);
 
    int pinkCenterX = pinkBtnX + buttonWidth / 2;
    int pinkCenterY = btnY + buttonHeight / 2;
 
    setfillcolor(RGB(255, 150, 200));
    fillcircle(pinkCenterX - 20, pinkCenterY, 6);
 
    settextcolor(RGB(255, 255, 255));
    settextstyle(12, 0, _T("宋体"));
    outtextxy(pinkCenterX - 8, pinkCenterY - 6, _T("粉红魔"));
 
    int brainBtnX = pinkBtnX + buttonWidth + buttonSpacing;

    if (selectedEnemyType == EnemyType::BRAIN_DEMON) {
        setfillcolor(RGB(150, 100, 80));  
        setlinecolor(RGB(180, 130, 110));
    }
    else {
        setfillcolor(RGB(120, 80, 60));  
        setlinecolor(RGB(100, 60, 40));
    }
    solidrectangle(brainBtnX, btnY, brainBtnX + buttonWidth, btnY + buttonHeight);
    rectangle(brainBtnX, btnY, brainBtnX + buttonWidth, btnY + buttonHeight);
 
    int brainCenterX = brainBtnX + buttonWidth / 2;
    int brainCenterY = btnY + buttonHeight / 2;
 
    setfillcolor(RGB(160, 120, 80));
    fillcircle(brainCenterX - 20, brainCenterY, 6);
 
    settextcolor(RGB(255, 255, 255));
    settextstyle(12, 0, _T("宋体"));
    outtextxy(brainCenterX - 8, brainCenterY - 6, _T("巨脑魔"));
}

void LevelEditor::drawEnemies() {
    int editorX = 10 + mapOffsetX;  
    int editorY = 40 + mapOffsetY;  

    for (size_t i = 0; i < enemies.size(); i++) {
        const Enemy& enemy = enemies[i];
 
        int x = editorX + enemy.x * cellSize;
        int y = editorY + enemy.y * cellSize;
        int centerX = x + cellSize / 2;
        int centerY = y + cellSize / 2;
        int radius = min(cellSize / 2 - 2, 12);
 
        if (enemy.type == EnemyType::PINK_DEMON) {
            if (static_cast<int>(i) == selectedEnemyIndex) {
                setfillcolor(RGB(255, 150, 200));
                setlinecolor(RGB(255, 200, 0)); 
                setlinestyle(PS_SOLID, 2);
            }
            else {
                setfillcolor(RGB(255, 100, 150));
                setlinecolor(RGB(200, 80, 120));
                setlinestyle(PS_SOLID, 1);
            }
 
            fillcircle(centerX, centerY, radius);
 
            settextstyle(min(16, cellSize - 4), 0, _T("宋体"));
            settextcolor(RGB(255, 255, 255));

            int textWidth = textwidth(_T("粉"));
            int textHeight = textheight(_T("粉"));
            int textX = centerX - textWidth / 2;
            int textY = centerY - textHeight / 2;
            outtextxy(textX, textY, _T("粉"));
        }
        else if (enemy.type == EnemyType::BRAIN_DEMON) {
            if (static_cast<int>(i) == selectedEnemyIndex) {
                setfillcolor(RGB(160, 120, 80));
                setlinecolor(RGB(255, 200, 0)); 
                setlinestyle(PS_SOLID, 2);
            }
            else {
                setfillcolor(RGB(120, 80, 60));
                setlinecolor(RGB(100, 60, 40));
                setlinestyle(PS_SOLID, 1);
            }
            fillcircle(centerX, centerY, radius);
 
            settextstyle(min(16, cellSize - 4), 0, _T("宋体"));
            settextcolor(RGB(255, 255, 255));

            int textWidth = textwidth(_T("脑"));
            int textHeight = textheight(_T("脑"));
            int textX = centerX - textWidth / 2;
            int textY = centerY - textHeight / 2;
            outtextxy(textX, textY, _T("脑"));
        }
    }
}

int LevelEditor::getEnemyIndexAt(int x, int y) {
    for (size_t i = 0; i < enemies.size(); i++) {
        if (enemies[i].x == x && enemies[i].y == y) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void LevelEditor::deleteEnemy(int index) {
    if (index >= 0 && index < enemies.size()) {
        enemies.erase(enemies.begin() + index);
        if (selectedEnemyIndex == index) {
            selectedEnemyIndex = -1;
        }
        else if (selectedEnemyIndex > index) {
            selectedEnemyIndex--;
        }
    }
}

void LevelEditor::drawGrid()
{
    int editorX = 10 + mapOffsetX; 
    int editorY = 40 + mapOffsetY;   
 
    setlinecolor(RGB(30, 30, 30));
    setlinestyle(PS_SOLID, 1);
 
    for (int x = 0; x <= mapWidth; x++) {
        line(editorX + x * cellSize, editorY, editorX + x * cellSize, editorY + mapHeight * cellSize);
    }
 
    for (int y = 0; y <= mapHeight; y++) {
        line(editorX, editorY + y * cellSize, editorX + mapWidth * cellSize, editorY + y * cellSize);
    }
}

void LevelEditor::drawCeilingFloor()
{
    int editorX = 10;
    int editorY = 40 + mapHeight * cellSize + 5;
    int infoWidth = mapWidth * cellSize / 2 - 5;
 
    COLORREF ceilingBgColor = ceilingMaterialMode ? RGB(80, 80, 120) : RGB(50, 50, 70);
    setfillcolor(ceilingBgColor);
    solidrectangle(editorX, editorY, editorX + infoWidth, editorY + 30);
 
    if (ceilingMaterialMode) {
        setlinecolor(RGB(200, 200, 0));
        setlinestyle(PS_SOLID, 2);
        rectangle(editorX, editorY, editorX + infoWidth, editorY + 30);
    }

    settextstyle(16, 0, _T("宋体"));
    settextcolor(RGB(255, 255, 255));
    outtextxy(editorX + 5, editorY + 7, _T("天花板:")); 

    if (ceiling.isEnabled) {
 
        if (textureCache.find(ceiling.texture) != textureCache.end()) {
            IMAGE* texture = textureCache[ceiling.texture];
            putimage(editorX + 60, editorY + 5, texture);
        }
        std::string displayName = ceiling.texture;
        if (displayName.length() > 12) {
            displayName = displayName.substr(0, 9) + "...";
        }
        std::wstring wstr = std::wstring(displayName.begin(), displayName.end());
        outtextxy(editorX + 95, editorY + 7, wstr.c_str());
    }
    else {
        outtextxy(editorX + 60, editorY + 7, _T("未设置"));
    }
 
    COLORREF floorBgColor = floorMaterialMode ? RGB(120, 80, 60) : RGB(70, 50, 30);
    setfillcolor(floorBgColor);
    solidrectangle(editorX + infoWidth + 10, editorY, editorX + infoWidth * 2 + 10, editorY + 30);

    if (floorMaterialMode) {
        setlinecolor(RGB(200, 200, 0));
        setlinestyle(PS_SOLID, 2);
        rectangle(editorX + infoWidth + 10, editorY, editorX + infoWidth * 2 + 10, editorY + 30);
    }

    settextstyle(16, 0, _T("宋体"));
    settextcolor(RGB(255, 255, 255));
    outtextxy(editorX + infoWidth + 15, editorY + 7, _T("地板:"));  

    if (floor.isEnabled) {
        if (textureCache.find(floor.texture) != textureCache.end()) {
            IMAGE* texture = textureCache[floor.texture];
            putimage(editorX + infoWidth + 70, editorY + 5, texture); 
        }
        std::string displayName = floor.texture;
        if (displayName.length() > 12) {
            displayName = displayName.substr(0, 9) + "...";
        }
        std::wstring wstr = std::wstring(displayName.begin(), displayName.end());
        outtextxy(editorX + infoWidth + 105, editorY + 7, wstr.c_str()); 
    }
    else {
        outtextxy(editorX + infoWidth + 70, editorY + 7, _T("未设置")); 
    }
}

void LevelEditor::drawPillars()
{
    int editorX = 10 + mapOffsetX; 
    int editorY = 40 + mapOffsetY; 

    for (size_t i = 0; i < pillars.size(); i++) {
        const Pillar& pillar = pillars[i];
 
        int x = editorX + pillar.x * cellSize;
        int y = editorY + pillar.y * cellSize;
 
        if (textureCache.find(pillar.texture) != textureCache.end()) {
            IMAGE* texture = textureCache[pillar.texture];

            putimage(x, y, cellSize, cellSize, texture, 0, 0);
        }
        else {
            // 如果找不到材质，则使用默认填充色
            setfillcolor(RGB(200, 200, 200));
            solidrectangle(x, y, x + cellSize, y + cellSize);

            // 绘制一个图案表示缺失的纹理
            setlinecolor(RGB(100, 100, 100));
            line(x, y, x + cellSize, y + cellSize);
            line(x, y + cellSize, x + cellSize, y);
        }
        if (static_cast<int>(i) == selectedPillarIndex) {
            setlinecolor(RGB(255, 200, 0));
            setlinestyle(PS_SOLID, 2);
            rectangle(x - 1, y - 1, x + cellSize + 1, y + cellSize + 1);
        }
    }
}

void LevelEditor::drawLights()
{
    int editorX = 10 + mapOffsetX; 
    int editorY = 40 + mapOffsetY; 

    for (size_t i = 0; i < lights.size(); i++) {
        const Light& light = lights[i];
 
        int x = editorX + light.x * cellSize;
        int y = editorY + light.y * cellSize;
        int centerX = x + cellSize / 2;
        int centerY = y + cellSize / 2;
        int radius = min(cellSize / 2 - 2, 12);
 
        if (static_cast<int>(i) == selectedLightIndex) {
            setfillcolor(RGB(255, 255, 255));
            setlinecolor(RGB(255, 200, 0));
            setlinestyle(PS_SOLID, 2);
        }
        else {
            setfillcolor(RGB(255, 255, 255));
            setlinecolor(RGB(150, 150, 150));
            setlinestyle(PS_SOLID, 1);
        }
 
        fillcircle(centerX, centerY, radius);
 
        settextstyle(min(18, cellSize - 4), 0, _T("宋体"));
        settextcolor(RGB(0, 0, 0));
 
        int textWidth = textwidth(_T("光"));
        int textHeight = textheight(_T("光"));
        int textX = centerX - textWidth / 2;
        int textY = centerY - textHeight / 2;

        outtextxy(textX, textY, _T("光"));
    }
}

void LevelEditor::drawSpawnPoint()
{
    if (!hasSpawnPoint) return;

    int editorX = 10 + mapOffsetX;  
    int editorY = 40 + mapOffsetY; 
 
    int x = editorX + spawnX * cellSize;
    int y = editorY + spawnY * cellSize;
    int centerX = x + cellSize / 2;
    int centerY = y + cellSize / 2;
 
    setfillcolor(RGB(255, 255, 0));
    setlinecolor(RGB(200, 200, 0));
    setlinestyle(PS_SOLID, 2);
 
    int arrowSize = min(cellSize / 2, 10);
 
    double angle = spawnRotation * 3.14159265 / 180.0;
    int px1 = centerX + cos(angle) * arrowSize;
    int py1 = centerY + sin(angle) * arrowSize;
    int px2 = centerX + cos(angle + 2.5) * arrowSize / 1.5;
    int py2 = centerY + sin(angle + 2.5) * arrowSize / 1.5;
    int px3 = centerX + cos(angle - 2.5) * arrowSize / 1.5;
    int py3 = centerY + sin(angle - 2.5) * arrowSize / 1.5;

    POINT pts[] = { {px1, py1}, {px2, py2}, {px3, py3} };
    fillpolygon(pts, 3);
 
    setfillcolor(RGB(255, 200, 0));
    fillcircle(centerX, centerY, arrowSize / 3);
}

void LevelEditor::drawTexturePanel()
{
    int panelX = Config::SCREEN_WIDTH - panelWidth;
    int panelY = 40;
    int panelHeight = Config::SCREEN_HEIGHT - 80;
 
    setfillcolor(RGB(30, 30, 30));
    solidrectangle(panelX, panelY, panelX + panelWidth, panelY + panelHeight);
 
    settextcolor(RGB(255, 255, 255));
    settextstyle(18, 0, _T("宋体"));
    outtextxy(panelX + 10, panelY + 5, _T("材质库"));
 
    int itemHeight = 40;
    int startY = panelY + 30;
    int visibleItems = (panelHeight - 30) / itemHeight;
 
    int maxOffset = max(0, static_cast<int>(textureNames.size()) - visibleItems);
    scrollOffset = max(0, min(scrollOffset, maxOffset));

    for (int i = 0; i < visibleItems && i + scrollOffset < textureNames.size(); i++) {
        int itemIndex = i + scrollOffset;
        int itemY = startY + i * itemHeight;
 
        if (itemIndex == selectedTextureIndex) {
            setfillcolor(RGB(60, 100, 150));
            solidrectangle(panelX, itemY, panelX + panelWidth, itemY + itemHeight);
        }
 
        if (textureCache.find(textureNames[itemIndex]) != textureCache.end()) {
            IMAGE* texture = textureCache[textureNames[itemIndex]];
            putimage(panelX + 5, itemY + 4, texture);
        }
 
        settextcolor(itemIndex == selectedTextureIndex ? RGB(255, 255, 255) : RGB(200, 200, 200));
        settextstyle(16, 0, _T("宋体"));
 
        std::string displayName = textureNames[itemIndex];
        if (displayName.length() > 15) {
            displayName = displayName.substr(0, 12) + "...";
        }
        std::wstring wstr = std::wstring(displayName.begin(), displayName.end());
        outtextxy(panelX + 45, itemY + 10, wstr.c_str());
    }
 
    if (static_cast<int>(textureNames.size()) > visibleItems) {
        int scrollBarHeight = panelHeight - 30;
        int scrollBarWidth = 12;  
        int scrollBarX = panelX + panelWidth - scrollBarWidth - 2;
 
        setfillcolor(RGB(50, 50, 50));
        solidrectangle(scrollBarX, startY, scrollBarX + scrollBarWidth, startY + scrollBarHeight);
 
        setlinecolor(RGB(80, 80, 80));
        rectangle(scrollBarX, startY, scrollBarX + scrollBarWidth, startY + scrollBarHeight);
 
        float visibleRatio = static_cast<float>(visibleItems) / textureNames.size();
        int thumbHeight = max(20, static_cast<int>(scrollBarHeight * visibleRatio));
 
        int thumbPos = 0;
        if (maxOffset > 0) {
            thumbPos = static_cast<int>(static_cast<float>(scrollOffset) / maxOffset * (scrollBarHeight - thumbHeight));
        }
 
        setfillcolor(RGB(120, 120, 120));
        solidrectangle(scrollBarX + 1, startY + thumbPos,
            scrollBarX + scrollBarWidth - 1, startY + thumbPos + thumbHeight);
 
        setlinecolor(RGB(150, 150, 150));
        rectangle(scrollBarX + 1, startY + thumbPos,
            scrollBarX + scrollBarWidth - 1, startY + thumbPos + thumbHeight);
 
        if (textureNames.size() > visibleItems) {
            settextcolor(RGB(150, 150, 150));
            settextstyle(12, 0, _T("宋体"));
 
            WCHAR scrollInfo[64];
            swprintf_s(scrollInfo, L"%d-%d / %d",
                scrollOffset + 1,
                min(scrollOffset + visibleItems, static_cast<int>(textureNames.size())),
                static_cast<int>(textureNames.size()));

            int textWidth = textwidth(scrollInfo);
            outtextxy(panelX + (panelWidth - textWidth) / 2, panelY + panelHeight - 15, scrollInfo);
        }
    }
}

void LevelEditor::drawStatusBar()
{
    int statusY = Config::SCREEN_HEIGHT - 30;
 
    setfillcolor(RGB(40, 40, 40));
    solidrectangle(0, statusY, Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT);

    std::string modeText = "模式: ";
    switch (currentMode) {
    case MODE_PILLAR:    modeText += "墙体 (1)"; break;
    case MODE_LIGHT:   modeText += "光源 (2)"; break;
    case MODE_SPAWN:   modeText += "玩家 (3)"; break;
    case MODE_SELECT:  modeText += "选择 (4)"; break;
    case MODE_DELETE:  modeText += "删除 (5)"; break;
    }

    settextcolor(RGB(255, 255, 255));
    settextstyle(16, 0, _T("宋体"));
 
    WCHAR wModeText[256];
    MultiByteToWideChar(CP_UTF8, 0, modeText.c_str(), -1, wModeText, 256);
    outtextxy(10, statusY + 5, wModeText);
 
    char sizeBuffer[64];
    sprintf_s(sizeBuffer, "地图大小: %d x %d", mapWidth, mapHeight);

    WCHAR wSizeText[256];
    MultiByteToWideChar(CP_UTF8, 0, sizeBuffer, -1, wSizeText, 256);
    outtextxy(200, statusY + 5, wSizeText);
 
    outtextxy(Config::SCREEN_WIDTH - 200, statusY + 5, _T("按 H 键获取帮助"));
}

void LevelEditor::drawHelpText() {
    setfillcolor(RGB(0, 0, 0, 180));
    solidrectangle(50, 50, Config::SCREEN_WIDTH - 50, Config::SCREEN_HEIGHT - 50);
 
    settextcolor(RGB(255, 255, 255));
    settextstyle(24, 0, _T("宋体"));
    outtextxy(70, 70, _T("关卡编辑器帮助"));
 
    settextstyle(18, 0, _T("宋体"));
    int lineHeight = 25;
    int y = 120;

    const char* helpLines[] = {
        "工具栏功能:",
        "柱体: 材质栏选择材质，左键放置墙",
        "光源: 左键放置光源",
        "生成点: 左键设置位置，右键旋转方向",
        "选择: 左键选择对象，再左键空白处以移动对象",
        "删除: 左键删除选中的元素",
        "天花板: 先左键天花板按钮，再选择材质以应用材质",
        "地板: 先左键地板按钮，再选择材质以应用材质",
        "",
        "菜单按钮:",
        "帮助: 显示/隐藏本帮助",
        "新建: 创建新地图",
        "保存: 保存当前地图",
        "加载: 加载已有地图",
        "",
        "材质面板:",
        "鼠标左键: 选择材质",
        "上下方向键: 滚动材质列表"
        "",
        "编辑面板:",
        "鼠标中键: 按住拖动编辑面板"
    };

    for (const char* line : helpLines) {
        WCHAR wLine[256];
        MultiByteToWideChar(CP_ACP, 0, line, -1, wLine, 256);

        outtextxy(70, y, wLine);
        y += lineHeight;
    }
 
    int btnWidth = 100;
    int btnHeight = 30;
    int btnX = Config::SCREEN_WIDTH - 150;
    int btnY = Config::SCREEN_HEIGHT - 80;

    setfillcolor(RGB(60, 60, 60));
    solidrectangle(btnX, btnY, btnX + btnWidth, btnY + btnHeight);

    settextcolor(RGB(255, 255, 255));
    settextstyle(16, 0, _T("宋体"));
    outtextxy(btnX + 20, btnY + 7, _T("关闭帮助"));
}

int LevelEditor::getLightIndexAt(int x, int y)
{
    for (size_t i = 0; i < lights.size(); i++) {
        if (lights[i].x == x && lights[i].y == y) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool LevelEditor::isSpawnPointAt(int x, int y)
{
    return hasSpawnPoint && spawnX == x && spawnY == y;
}

void LevelEditor::deleteLight(int index)
{
    if (index >= 0 && index < lights.size()) {
        lights.erase(lights.begin() + index);
        if (selectedLightIndex == index) {
            selectedLightIndex = -1;
        }
        else if (selectedLightIndex > index) {
            selectedLightIndex--;
        }
    }
}

void LevelEditor::clearSpawnPoint()
{
    hasSpawnPoint = false;
}

void LevelEditor::clearCeiling()
{
    ceiling.isEnabled = false;
    ceiling.texture = "";
}

void LevelEditor::clearFloor()
{
    floor.isEnabled = false;
    floor.texture = "";
}

bool LevelEditor::saveMap(const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        MessageBox(GetHWnd(), L"无法创建关卡文件！", L"保存失败", MB_OK | MB_ICONERROR);
        return false;
    }
 
    file << mapWidth << " " << mapHeight << std::endl;
 
    file << pillars.size() << std::endl;
    for (const Pillar& pillar : pillars) {
        file << pillar.x << " " << pillar.y << " " << pillar.texture << std::endl;
    }
 
    file << lights.size() << std::endl;
    for (const Light& light : lights) {
        file << light.x << " " << light.y << std::endl;
    }
 
    file << enemies.size() << std::endl;
    for (const Enemy& enemy : enemies) {
        file << enemy.x << " " << enemy.y << " " << static_cast<int>(enemy.type)
            << " " << enemy.health << " " << enemy.range << " " << enemy.speed << std::endl;
    }
 
    file << (hasSpawnPoint ? 1 : 0) << std::endl;
    if (hasSpawnPoint) {
        file << spawnX << " " << spawnY << " " << spawnRotation << std::endl;
    }
 
    file << (ceiling.isEnabled ? 1 : 0) << std::endl;
    if (ceiling.isEnabled) {
        file << ceiling.texture << std::endl;
    }
 
    file << (floor.isEnabled ? 1 : 0) << std::endl;
    if (floor.isEnabled) {
        file << floor.texture << std::endl;
    }

    file.close();
 
    MessageBox(GetHWnd(), L"关卡已成功保存！", L"保存成功", MB_OK | MB_ICONINFORMATION);
    return true;
}

bool LevelEditor::loadMap(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        MessageBox(GetHWnd(), L"无法打开关卡文件！", L"加载失败", MB_OK | MB_ICONERROR);
        return false;
    }

    file >> mapWidth >> mapHeight;

    if (mapWidth <= 0 || mapWidth > maxMapSize || mapHeight <= 0 || mapHeight > maxMapSize) {
        MessageBox(GetHWnd(), L"地图尺寸无效！", L"加载失败", MB_OK | MB_ICONERROR);
        file.close();
        return false;
    }
 
    pillars.clear();
    lights.clear();
    enemies.clear();  
    hasSpawnPoint = false;
    selectedPillarIndex = -1;
    selectedLightIndex = -1;
    selectedEnemyIndex = -1;  
 
    isDragging = false;
    ceilingMaterialMode = false;
    floorMaterialMode = false;
 
    int pillarCount;
    file >> pillarCount;
    for (int i = 0; i < pillarCount; i++) {
        Pillar pillar;
        file >> pillar.x >> pillar.y >> pillar.texture;
        pillars.push_back(pillar);
    }

    int lightCount;
    file >> lightCount;

    for (int i = 0; i < lightCount; i++) {
        Light light;
        file >> light.x >> light.y;

        // 检查下一行是否包含更多数据（旧格式兼容）
        std::streampos pos = file.tellg();
        std::string nextLine;
        std::getline(file, nextLine);
        std::getline(file, nextLine);

        if (!nextLine.empty()) {
            std::istringstream iss(nextLine);
            int r, g, b;
            double intensity, radius;

            // 尝试解析旧格式数据
            if (iss >> r >> g >> b >> intensity >> radius) {
                std::cout << "[LevelEditor] 检测到旧格式光源数据，已忽略RGB("
                    << r << "," << g << "," << b << ")，使用config.h配置" << std::endl;
                // 旧格式数据已读取并忽略
            }
            else {
                file.seekg(pos);
            }
        }
        else {
            file.seekg(pos);
        }

        // 使用config.h中的默认光源属性
        light.color = Config::LIGHT_COLOR;
        light.intensity = Config::LIGHT_INTENSITY;
        light.radius = Config::LIGHT_RADIUS;

        lights.push_back(light);
    }

    int enemyCount;
    file >> enemyCount;

    for (int i = 0; i < enemyCount; i++) {
        Enemy enemy;
        int enemyType;
        file >> enemy.x >> enemy.y >> enemyType >> enemy.health >> enemy.range >> enemy.speed;
        enemy.type = static_cast<EnemyType>(enemyType);
        enemies.push_back(enemy);
    }

    int hasSpawn;
    file >> hasSpawn;
    hasSpawnPoint = (hasSpawn == 1);
    if (hasSpawnPoint) {
        file >> spawnX >> spawnY >> spawnRotation;
    }

    bool tempCeilingEnabled = false;
    std::string tempCeilingTexture = "";
    bool tempFloorEnabled = false;
    std::string tempFloorTexture = "";

    if (!file.eof()) {
        int hasCeiling;
        if (file >> hasCeiling) {
            tempCeilingEnabled = (hasCeiling == 1);
            if (tempCeilingEnabled) {
                file >> tempCeilingTexture;
            }
        }
    }

    if (!file.eof()) {
        int hasFloor;
        if (file >> hasFloor) {
            tempFloorEnabled = (hasFloor == 1);
            if (tempFloorEnabled) {
                file >> tempFloorTexture;
            }
        }
    }

    file.close();

    ceiling.isEnabled = tempCeilingEnabled;
    ceiling.texture = tempCeilingTexture;
    floor.isEnabled = tempFloorEnabled;
    floor.texture = tempFloorTexture;

    // 重新初始化地图数组
    worldMap.clear();
    worldMap.resize(mapWidth, std::vector<int>(mapHeight, 0));

    MessageBox(GetHWnd(), L"关卡已成功加载！", L"加载成功", MB_OK | MB_ICONINFORMATION);
    return true;
}

void LevelEditor::update(const Input& input) {
    if (!active) {
        return;
    }
 
    hoverMouseX = input.getMouseX();
    hoverMouseY = input.getMouseY();
 
    static bool prevMouseLeftDown = false;
    static bool prevMouseRightDown = false;
    static bool prevMouseMiddleDown = false;

    bool currentMouseLeftDown = input.isMouseLeftPressed();
    bool currentMouseRightDown = input.isMouseRightPressed();
    bool currentMouseMiddleDown = input.isKeyDown(VK_MBUTTON);

    bool hasMouseLeftPressed = currentMouseLeftDown && !prevMouseLeftDown;
    bool hasMouseRightPressed = currentMouseRightDown && !prevMouseRightDown;
    bool hasMouseMiddlePressed = currentMouseMiddleDown && !prevMouseMiddleDown;

    prevMouseLeftDown = currentMouseLeftDown;
    prevMouseRightDown = currentMouseRightDown;
    prevMouseMiddleDown = currentMouseMiddleDown;
 
    int mouseX = input.getMouseX();
    int mouseY = input.getMouseY();
    bool hasEscapePressed = input.isKeyPressed(VK_ESCAPE);
    bool hasEnterPressed = input.isKeyPressed(VK_RETURN);
    bool hasBackspacePressed = input.isKeyPressed(VK_BACK);
 
    if (hasEscapePressed && !showingNewMapDialog && !showingSaveDialog && !showingFileBrowser && !showHelp) {
        setActive(false);
        return;
    }
 
    if (currentMouseMiddleDown) {
        if (!isMiddleMouseDragging) {
            isMiddleMouseDragging = true;
            middleDragStartX = mouseX;
            middleDragStartY = mouseY;
        }
        else {
            int deltaX = mouseX - middleDragStartX;
            int deltaY = mouseY - middleDragStartY;

            if (deltaX != 0 || deltaY != 0) {
                mapOffsetX += deltaX;
                mapOffsetY += deltaY;
 
                middleDragStartX = mouseX;
                middleDragStartY = mouseY;
            }
        }
    }
    else {
        isMiddleMouseDragging = false;
    }
 
    if (showingNewMapDialog) {
        if (hasEscapePressed) {
            showingNewMapDialog = false;
            newMapWidth = 16;
            newMapHeight = 16;
            isDraggingWidthSlider = false;
            isDraggingHeightSlider = false;
            return;
        }
 
        if (hasEnterPressed) {
            if (newMapWidth > 0 && newMapWidth <= maxMapSize && newMapHeight > 0 && newMapHeight <= maxMapSize) {
                mapWidth = newMapWidth;
                mapHeight = newMapHeight;
                createNewMap();
                loadedLevelName = "新建关卡";
                showingNewMapDialog = false;

                newMapWidth = 16;
                newMapHeight = 16;
                isDraggingWidthSlider = false;
                isDraggingHeightSlider = false;
            }
            return;
        }
 
        if (currentMouseLeftDown) {
            int dialogWidth = 500;
            int dialogHeight = 300;
            int dialogX = (Config::SCREEN_WIDTH - dialogWidth) / 2;
            int dialogY = (Config::SCREEN_HEIGHT - dialogHeight) / 2;
 
            int sliderWidth = 200;
            int sliderHeight = 20;
            int sliderX = dialogX + 150;
            int minValue = 1;
            int maxValue = maxMapSize;
 
            int widthSliderY = dialogY + 80;
            if (mouseY >= widthSliderY - 5 && mouseY <= widthSliderY + sliderHeight + 5 &&
                mouseX >= sliderX && mouseX <= sliderX + sliderWidth) {
                isDraggingWidthSlider = true;
            }
 
            int heightSliderY = dialogY + 130;
            if (mouseY >= heightSliderY - 5 && mouseY <= heightSliderY + sliderHeight + 5 &&
                mouseX >= sliderX && mouseX <= sliderX + sliderWidth) {
                isDraggingHeightSlider = true;
            }
 
            if (isDraggingWidthSlider) {
                int relativeX = max(0, min(sliderWidth, mouseX - sliderX));
                newMapWidth = minValue + (relativeX * (maxValue - minValue)) / sliderWidth;
                newMapWidth = max(minValue, min(maxValue, newMapWidth));
            }

            if (isDraggingHeightSlider) {
                int relativeX = max(0, min(sliderWidth, mouseX - sliderX));
                newMapHeight = minValue + (relativeX * (maxValue - minValue)) / sliderWidth;
                newMapHeight = max(minValue, min(maxValue, newMapHeight));
            }
        }
        else {
            isDraggingWidthSlider = false;
            isDraggingHeightSlider = false;
        }
 
        if (hasMouseLeftPressed) {
            int dialogWidth = 500;
            int dialogHeight = 300;
            int dialogX = (Config::SCREEN_WIDTH - dialogWidth) / 2;
            int dialogY = (Config::SCREEN_HEIGHT - dialogHeight) / 2;
 
            if (mouseX >= dialogX + 200 && mouseX <= dialogX + 280 &&
                mouseY >= dialogY + 220 && mouseY <= dialogY + 250) {
                if (newMapWidth > 0 && newMapWidth <= maxMapSize && newMapHeight > 0 && newMapHeight <= maxMapSize) {
                    mapWidth = newMapWidth;
                    mapHeight = newMapHeight;
                    createNewMap();
                    loadedLevelName = "新建关卡";
                    showingNewMapDialog = false;

                    newMapWidth = 16;
                    newMapHeight = 16;
                    isDraggingWidthSlider = false;
                    isDraggingHeightSlider = false;
                }
            }
            else if (mouseX >= dialogX + 300 && mouseX <= dialogX + 380 &&
                mouseY >= dialogY + 220 && mouseY <= dialogY + 250) {
                showingNewMapDialog = false;
                newMapWidth = 16;
                newMapHeight = 16;
                isDraggingWidthSlider = false;
                isDraggingHeightSlider = false;
            }
        }
        return;
    }
 
    if (showingSaveDialog) {
        if (hasEscapePressed) {
            showingSaveDialog = false;
            return;
        }

        if (hasEnterPressed) {
            if (strlen(filenameBuffer) > 0) {
                std::string filename = getSaveDirectory() + "\\" + filenameBuffer + ".level";
                if (saveMap(filename)) {
                    loadedLevelName = filenameBuffer;
                    showingSaveDialog = false;
                }
            }
            return;
        }

        if (hasBackspacePressed) {
            int len = strlen(filenameBuffer);
            if (len > 0) {
                filenameBuffer[len - 1] = '\0';
            }
        }
 
        while (input.hasCharInput()) {
            char ch = input.getNextChar();
            if (ch != '\0' && ch >= 32 && ch <= 126) {
                int len = strlen(filenameBuffer);
                if (len < 254) {  
                    if (ch != '\\' && ch != '/' && ch != ':' && ch != '*' &&
                        ch != '?' && ch != '"' && ch != '<' && ch != '>' && ch != '|') {
                        filenameBuffer[len] = ch;
                        filenameBuffer[len + 1] = '\0';
                    }
                }
            }
        }
        return;
    }
 
    if (showingFileBrowser) {
        if (hasEscapePressed) {
            showingFileBrowser = false;
            return;
        }

        if (hasEnterPressed && selectedFileIndex >= 0 && selectedFileIndex < fileList.size()) {
            std::string filename = getSaveDirectory() + "\\" + fileList[selectedFileIndex];
            if (loadMap(filename)) {
                loadedLevelName = getFileNameWithoutExtension(fileList[selectedFileIndex]);
                showingFileBrowser = false;
            }
            return;
        }
 
        if (input.isKeyPressed(VK_UP) && fileListOffset > 0) {
            fileListOffset--;
        }
        else if (input.isKeyPressed(VK_DOWN) && fileListOffset + maxVisibleFiles < fileList.size()) {
            fileListOffset++;
        }
 
        if (hasMouseLeftPressed) {
            handleFileBrowserMouseClick(mouseX, mouseY);
        }
        return;
    }
 
    if (showHelp) {
        if (hasEscapePressed) {
            showHelp = false;
            return;
        }

        if (hasMouseLeftPressed) {
            int btnWidth = 100;
            int btnHeight = 30;
            int btnX = Config::SCREEN_WIDTH - 150;
            int btnY = Config::SCREEN_HEIGHT - 80;

            if (isPointInRect(mouseX, mouseY, btnX, btnY, btnWidth, btnHeight)) {
                showHelp = false;
                return;
            }
        }
        return;
    }
 
    if (hasEscapePressed) {
        setActive(false);
        return;
    }
 
    int toolbarY = 5;
    int toolbarHeight = 30;
    int buttonWidth = 65;
    int buttonHeight = toolbarHeight;
    int buttonSpacing = 3;
    int toolbarX = 220;

    if (hasMouseLeftPressed) {
 
        if (currentMode == MODE_ENEMY) {
            int panelX = Config::SCREEN_WIDTH - panelWidth - 250;
            int selectorY = Config::SCREEN_HEIGHT - 120;
            int selectorHeight = 45;
            int selectorButtonWidth = 90;
            int selectorButtonHeight = selectorHeight - 20; 
            int selectorButtonSpacing = 8;
            int btnY = selectorY + 18;
 
            int pinkBtnX = panelX + 5;
            if (isPointInRect(mouseX, mouseY, pinkBtnX, btnY, selectorButtonWidth, selectorButtonHeight)) {
                selectedEnemyType = EnemyType::PINK_DEMON;
                goto skipToolbarProcessing; 
            }
 
            int brainBtnX = pinkBtnX + selectorButtonWidth + selectorButtonSpacing;
            if (isPointInRect(mouseX, mouseY, brainBtnX, btnY, selectorButtonWidth, selectorButtonHeight)) {
                selectedEnemyType = EnemyType::BRAIN_DEMON;
                goto skipToolbarProcessing; 
            }
        }
 
        int toolbarY = 5;
        int toolbarHeight = 30;
        int buttonWidth = 65;
        int buttonHeight = toolbarHeight;
        int buttonSpacing = 3;
        int toolbarX = 220;

        for (int i = 0; i < 6; i++) {  
            int btnX = toolbarX + i * (buttonWidth + buttonSpacing);
            if (isPointInRect(mouseX, mouseY, btnX, toolbarY, buttonWidth, buttonHeight)) {
                currentMode = static_cast<EditorMode>(i);
                goto skipToolbarProcessing;  
            }
        }
 
        int menuX = Config::SCREEN_WIDTH - 330;  
        int menuButtonWidth = 55;
 
        if (isPointInRect(mouseX, mouseY, menuX, toolbarY, menuButtonWidth, buttonHeight)) {
            showHelp = !showHelp;
        }
        else if (isPointInRect(mouseX, mouseY, menuX + menuButtonWidth + buttonSpacing, toolbarY, menuButtonWidth, buttonHeight)) {
            showingNewMapDialog = true;  
        }
        else if (isPointInRect(mouseX, mouseY, menuX + (menuButtonWidth + buttonSpacing) * 2, toolbarY, menuButtonWidth, buttonHeight)) {
            showingSaveDialog = true;
            memset(filenameBuffer, 0, sizeof(filenameBuffer));
            strcpy_s(filenameBuffer, loadedLevelName.c_str());
        }
        else if (isPointInRect(mouseX, mouseY, menuX + (menuButtonWidth + buttonSpacing) * 3, toolbarY, menuButtonWidth, buttonHeight)) {
            showingFileBrowser = true;
            refreshFileList();
            selectedFileIndex = -1;
            fileListOffset = 0;
        }
        else if (isPointInRect(mouseX, mouseY, menuX + (menuButtonWidth + buttonSpacing) * 4, toolbarY, menuButtonWidth, buttonHeight)) {
            setActive(false); 
            return;  
        }
    }

skipToolbarProcessing:
 
    int availableWidth = Config::SCREEN_WIDTH - panelWidth - 20; 
    int availableHeight = Config::SCREEN_HEIGHT - 120; 

    int maxCellSizeByWidth = availableWidth / mapWidth;
    int maxCellSizeByHeight = availableHeight / mapHeight;
    cellSize = min(min(maxCellSizeByWidth, maxCellSizeByHeight), 40); 
    cellSize = max(cellSize, 20);  
 
    int editorX = 10 + mapOffsetX;
    int editorY = 40 + mapOffsetY;
    int gridX = (mouseX - editorX) / cellSize;
    int gridY = (mouseY - editorY) / cellSize;
 
    bool isInMapArea = gridX >= 0 && gridX < mapWidth && gridY >= 0 && gridY < mapHeight;
 
    bool isInTexturePanel = mouseX > Config::SCREEN_WIDTH - panelWidth && mouseY > 40 && mouseY < Config::SCREEN_HEIGHT - 40;

    if (isInTexturePanel) {
        int panelHeight = Config::SCREEN_HEIGHT - 80;
        int itemHeight = 40;
        int visibleItems = (panelHeight - 30) / itemHeight;
        int maxOffset = max(0, static_cast<int>(textureNames.size()) - visibleItems);
 
        if (input.isKeyPressed(VK_PRIOR)) {
            scrollOffset = max(0, scrollOffset - visibleItems);
        }
        else if (input.isKeyPressed(VK_NEXT)) {
            scrollOffset = min(maxOffset, scrollOffset + visibleItems);
        }
        else if (input.isKeyPressed(VK_UP)) {
            scrollOffset = max(0, scrollOffset - 1);
        }
        else if (input.isKeyPressed(VK_DOWN)) {
            scrollOffset = min(maxOffset, scrollOffset + 1);
        }
        else if (input.isKeyPressed(VK_HOME)) {
            scrollOffset = 0;
        }
        else if (input.isKeyPressed(VK_END)) {
            scrollOffset = maxOffset;
        }
    }
 
    int baseEditorX = 10;  // 固定基础坐标，与drawCeilingFloor()保持一致
    int baseEditorY = 40;  // 固定基础坐标，与drawCeilingFloor()保持一致
    int ceilingFloorY = baseEditorY + mapHeight * cellSize + 5;
    int infoWidth = mapWidth * cellSize / 2 - 5;
    bool isInCeilingArea = isPointInRect(mouseX, mouseY, baseEditorX, ceilingFloorY, infoWidth, 30);
    bool isInFloorArea = isPointInRect(mouseX, mouseY, baseEditorX + infoWidth + 10, ceilingFloorY, infoWidth, 30);

    if (isInTexturePanel && hasMouseLeftPressed) {
        int panelX = Config::SCREEN_WIDTH - panelWidth;
        int panelY = 40;
        int itemHeight = 40;
        int startY = panelY + 30;
        int clickedItemIndex = (mouseY - startY) / itemHeight + scrollOffset;

        if (clickedItemIndex >= 0 && clickedItemIndex < textureNames.size()) {
            selectedTextureIndex = clickedItemIndex;
 
            if (ceilingMaterialMode) {
                ceiling.isEnabled = true;
                ceiling.texture = textureNames[selectedTextureIndex];
                ceilingMaterialMode = false;  
            }
            else if (floorMaterialMode) {
                floor.isEnabled = true;
                floor.texture = textureNames[selectedTextureIndex];
                floorMaterialMode = false;  
            }
        }
    }
    else if (hasMouseLeftPressed && (isInCeilingArea || isInFloorArea)) {
        if (isInCeilingArea) {
            ceilingMaterialMode = !ceilingMaterialMode;
            floorMaterialMode = false; 
        }
        else if (isInFloorArea) {
            floorMaterialMode = !floorMaterialMode;
            ceilingMaterialMode = false; 
        }
    }
    else if (isInMapArea && (hasMouseLeftPressed || hasMouseRightPressed)) {
        handleMapEditing(gridX, gridY, mouseX, mouseY, hasMouseLeftPressed, hasMouseRightPressed);
    }
    else if (hasMouseRightPressed && (isInCeilingArea || isInFloorArea)) {
        if (isInCeilingArea) {
            clearCeiling();
            ceilingMaterialMode = false;
        }
        else if (isInFloorArea) {
            clearFloor();
            floorMaterialMode = false;
        }
    }
 
    ExMessage msg;
    while (peekmessage(&msg, EX_MOUSE)) {
        if (msg.message == WM_MOUSEWHEEL) {
            int wheelDelta = msg.wheel / 120;
 
            if (mouseX > Config::SCREEN_WIDTH - panelWidth && mouseY > 40 && mouseY < Config::SCREEN_HEIGHT - 40) {
                int panelHeight = Config::SCREEN_HEIGHT - 80;
                int itemHeight = 40;
                int visibleItems = (panelHeight - 30) / itemHeight;
                int maxOffset = max(0, static_cast<int>(textureNames.size()) - visibleItems);
 
                if (wheelDelta > 0 && scrollOffset > 0) {
                    scrollOffset = max(0, scrollOffset - 1);
                }
                else if (wheelDelta < 0 && scrollOffset < maxOffset) {
                    scrollOffset = min(maxOffset, scrollOffset + 1);
                }
            }
        }
    }
}

bool LevelEditor::handleCommand(const std::string& command)
{
    if (command == "help") {
        showHelp = true;
        return true;
    }
    else if (command == "new") {
        HWND hwnd = GetHWnd();

        TCHAR widthInput[8] = _T("");
        TCHAR heightInput[8] = _T("");

        InputBox(widthInput, 8, _T("请输入地图宽度(1-64):"), _T("地图尺寸"), _T("16"), 0, 0, false);
        InputBox(heightInput, 8, _T("请输入地图高度(1-64):"), _T("地图尺寸"), _T("16"), 0, 0, false);

        int newWidth = _ttoi(widthInput);
        int newHeight = _ttoi(heightInput);
 
        if (newWidth > 0 && newWidth <= maxMapSize && newHeight > 0 && newHeight <= maxMapSize) {
            mapWidth = newWidth;
            mapHeight = newHeight;
            createNewMap();
        }
        return true;
    }
    else if (command.substr(0, 4) == "save") {
        std::string filename = "level.map";
        if (command.length() > 5) {
            filename = command.substr(5);
        }
        saveMap(filename);
        return true;
    }
    else if (command.substr(0, 4) == "load") {
        std::string filename = "level.map";
        if (command.length() > 5) {
            filename = command.substr(5);
        }
        loadMap(filename);
        return true;
    }
    else if (command == "clearceil" || command == "clearceling") {
        clearCeiling();
        return true;
    }
    else if (command == "clearfloor") {
        clearFloor();
        return true;
    }

    return false;
}

std::string LevelEditor::getSaveDirectory() {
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

bool LevelEditor::createDirectories(const std::string& path) {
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

int LevelEditor::getPillarIndexAt(int x, int y)
{
    for (size_t i = 0; i < pillars.size(); i++) {
        if (pillars[i].x == x && pillars[i].y == y) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void LevelEditor::deletePillar(int index)
{
    if (index >= 0 && index < pillars.size()) {
        pillars.erase(pillars.begin() + index);
        if (selectedPillarIndex == index) {
            selectedPillarIndex = -1;
        }
        else if (selectedPillarIndex > index) {
            selectedPillarIndex--;
        }
    }
}

void LevelEditor::refreshFileList() {
    fileList.clear();
 
    std::string saveDir = getSaveDirectory();
    std::string searchPattern = saveDir + "\\*.level";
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

void LevelEditor::drawFileDialog() {
    setfillcolor(RGB(0, 0, 0));
    setfillstyle(BS_SOLID);
    settextstyle(12, 0, L"宋体");
    settextcolor(RGB(255, 255, 255));
    solidrectangle(0, 0, Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT);
 
    int dialogWidth = min(400, Config::SCREEN_WIDTH * 0.6);
    int dialogHeight = min(200, Config::SCREEN_HEIGHT * 0.4);
    int dialogX = (Config::SCREEN_WIDTH - dialogWidth) / 2;
    int dialogY = (Config::SCREEN_HEIGHT - dialogHeight) / 2;

    setfillcolor(RGB(60, 60, 60));
    solidrectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);

    setlinecolor(RGB(120, 120, 120));
    rectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);
 
    settextcolor(RGB(255, 255, 255));
    settextstyle(20, 0, L"微软雅黑");
    outtextxy(dialogX + 20, dialogY + 20, L"保存关卡");
 
    setfillcolor(RGB(30, 30, 30));
    solidrectangle(dialogX + 20, dialogY + 60, dialogX + dialogWidth - 20, dialogY + 90);

    setlinecolor(RGB(100, 100, 100));
    rectangle(dialogX + 20, dialogY + 60, dialogX + dialogWidth - 20, dialogY + 90);
 
    WCHAR wFilenameBuffer[256];
    MultiByteToWideChar(CP_ACP, 0, filenameBuffer, -1, wFilenameBuffer, 256);
    outtextxy(dialogX + 25, dialogY + 65, wFilenameBuffer);
 
    settextstyle(16, 0, L"微软雅黑");
    settextcolor(RGB(200, 200, 200));
    outtextxy(dialogX + 20, dialogY + 110, L"输入关卡名称并按回车确认，或按ESC取消");

    std::string saveDir = getSaveDirectory();
 
    WCHAR wSaveDir[MAX_PATH];
    MultiByteToWideChar(CP_ACP, 0, saveDir.c_str(), -1, wSaveDir, MAX_PATH);
 
    WCHAR pathInfo[MAX_PATH + 30];
    swprintf_s(pathInfo, L"保存路径：%s", wSaveDir);
 
    settextstyle(12, 0, L"宋体");
    outtextxy(dialogX + 20, dialogY + 140, pathInfo);
}

void LevelEditor::drawFileBrowser() {
    setfillcolor(RGB(0, 0, 0));
    solidrectangle(0, 0, Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT);
 
    int dialogWidth = min(500, Config::SCREEN_WIDTH * 0.6);
    int dialogHeight = min(400, Config::SCREEN_HEIGHT * 0.7);
    int dialogX = (Config::SCREEN_WIDTH - dialogWidth) / 2;
    int dialogY = (Config::SCREEN_HEIGHT - dialogHeight) / 2;

    setfillcolor(RGB(60, 60, 60));
    solidrectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);

    setlinecolor(RGB(120, 120, 120));
    rectangle(dialogX, dialogY, dialogX + dialogWidth, dialogY + dialogHeight);
 
    settextcolor(RGB(255, 255, 255));
    settextstyle(20, 0, L"微软雅黑");
    outtextxy(dialogX + 20, dialogY + 20, L"选择关卡");
 
    if (fileList.empty()) {
        settextcolor(RGB(200, 200, 200));
        settextstyle(16, 0, L"微软雅黑");
        outtextxy(dialogX + 20, dialogY + 70, L"没有找到关卡文件");
    }
    else {
        settextcolor(RGB(220, 220, 220));
        settextstyle(16, 0, L"微软雅黑");

        int y = dialogY + 70;
        int fileHeight = 25;
 
        for (int i = 0; i < maxVisibleFiles && i + fileListOffset < fileList.size(); i++) {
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
 
        int btnWidth = 120;
        int btnHeight = 30;
        int btnY = dialogY + dialogHeight - 50;
        int btnX = dialogX + dialogWidth / 2 - btnWidth / 2;

        setfillcolor(selectedFileIndex >= 0 ? RGB(60, 100, 60) : RGB(80, 80, 80));
        solidrectangle(btnX, btnY, btnX + btnWidth, btnY + btnHeight);

        settextcolor(RGB(255, 255, 255));
        settextstyle(16, 0, L"微软雅黑");
        outtextxy(btnX + btnWidth / 2 - textwidth(L"加载关卡") / 2,
            btnY + btnHeight / 2 - textheight(L"加载关卡") / 2,
            L"加载关卡");
    }
 
    settextcolor(RGB(200, 200, 200));
    settextstyle(16, 0, L"微软雅黑");
    outtextxy(dialogX + 20, dialogY + dialogHeight - 80, L"使用方向键选择，回车确认，ESC取消");
}