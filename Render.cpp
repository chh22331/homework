#include "Render.h"
#include <algorithm>
#include <Windows.h>
#include <gl/GL.h>
#include <iostream>  
#include <fstream>  
#include <filesystem> 
#include<string>
#include <limits> 
#include "Player.h"
#include "Timer.h"
#include "Input.h"
#include "config.h"
#include "SoundManager.h"
#pragma comment(lib, "opengl32.lib")

Renderer::Renderer() :
    posX(8), posY(8),
    dirX(-1), dirY(0),
    planeX(0), planeY(0.66),
    screenBuffer(nullptr),
    vsyncEnabled(Config::VSYNC_ENABLED),
    fogEnabled(Config::FOG_ENABLED),
    fogColor(Config::FOG_COLOR),
    fogDensity(Config::FOG_DENSITY),
    fogStartDistance(Config::FOG_START_DISTANCE),
    fogMaxDistance(Config::FOG_MAX_DISTANCE),
    lightEnabled(Config::LIGHT_ENABLED),
    lightColor(Config::LIGHT_COLOR),
    lightIntensity(Config::LIGHT_INTENSITY),
    lightRadius(Config::LIGHT_RADIUS),
    lightFalloff(Config::LIGHT_FALLOFF),
    ambientLight(Config::AMBIENT_LIGHT),
    useBakedLighting(Config::USE_BAKED_LIGHTING),
    nextSpriteId(1),
    lightmapDirty(true),
    ceilingTextureEnabled(true),
    floorTextureEnabled(true),
    shadowFactor(1.0),
    playerRef(nullptr),
    enemiesInitialized(false),
    zBuffer(Config::SCREEN_WIDTH, 1e9)
{
 
    for (int i = 0; i < 64; i++) {
        for (int j = 0; j < 64; j++) {
            if (i == 0 || j == 0 || i == 64 - 1 || j == 64 - 1)
                worldMap[i][j] = 1; 
            else
                worldMap[i][j] = 0; 
        }
    }
 
    worldMap[3][3] = 1;
    worldMap[3][4] = 1;
    worldMap[3][5] = 1;
    worldMap[6][6] = 1;
    worldMap[6][7] = 1;
    worldMap[7][6] = 1;
    for (int x = 0; x < 64; x++) {
        for (int y = 0; y < 64; y++) {
            int resolution = Config::LIGHTMAP_RESOLUTION;
            lightMap[x][y].resize(resolution * resolution, 0.0);
        }
    }
}

Renderer::~Renderer() {
    if (screenBuffer) {
        delete[] screenBuffer;
    }
}

bool Renderer::initialize() {
    int style = 0;
    HWND hwnd = initgraph(Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT, style);
 
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
 
    int windowX = (screenWidth - Config::SCREEN_WIDTH) / 2;
    int windowY = (screenHeight - Config::SCREEN_HEIGHT) / 2;
 
    SetWindowText(hwnd, _T("DoomSlayer"));

    setbkcolor(BLACK);
    cleardevice();
 
    if (vsyncEnabled) {
        enableVSync();
    }
 
    screenBuffer = new DWORD[Config::SCREEN_WIDTH * Config::SCREEN_HEIGHT];
 
    if (lightSources.empty()) {
        addLightSource(8, 8, 0.5, 0.5,
            Config::LIGHT_COLOR,
            Config::LIGHT_INTENSITY,
            Config::LIGHT_RADIUS,
            Config::LIGHT_FALLOFF);
 
        addLightSource(3, 3, 0.5, 0.5, RGB(100, 150, 255), 0.8, 6.0, 1.5); 
        addLightSource(12, 12, 0.5, 0.5, RGB(255, 150, 100), 0.8, 6.0, 1.5);  
    }
 
    if (useBakedLighting) {
        bakeLighting();
    }
 
    return loadTextures();
}

bool Renderer::createDefaultTextures() {
    for (int i = 0; i < 8; i++) {
        wallTextures[i].resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);

        for (int x = 0; x < Config::TEX_WIDTH; x++) {
            for (int y = 0; y < Config::TEX_HEIGHT; y++) {
                int xorcolor = (x * 256 / Config::TEX_WIDTH) ^ (y * 256 / Config::TEX_HEIGHT);
 
                switch (i) {
                case 0: wallTextures[i][Config::TEX_WIDTH * y + x] = RGB(xorcolor, xorcolor, xorcolor); break; // 灰色
                case 1: wallTextures[i][Config::TEX_WIDTH * y + x] = RGB(xorcolor, 0, 0); break; // 红色
                case 2: wallTextures[i][Config::TEX_WIDTH * y + x] = RGB(0, xorcolor, 0); break; // 绿色
                case 3: wallTextures[i][Config::TEX_WIDTH * y + x] = RGB(0, 0, xorcolor); break; // 蓝色
                case 4: wallTextures[i][Config::TEX_WIDTH * y + x] = RGB(xorcolor, xorcolor, 0); break; // 黄色
                case 5: wallTextures[i][Config::TEX_WIDTH * y + x] = RGB(xorcolor, 0, xorcolor); break; // 紫色
                case 6: wallTextures[i][Config::TEX_WIDTH * y + x] = RGB(0, xorcolor, xorcolor); break; // 青色
                case 7: wallTextures[i][Config::TEX_WIDTH * y + x] = RGB(xorcolor / 2, xorcolor / 2, xorcolor / 2); break; // 深灰
                }
            }
        }
    }

    std::cout << "[Renderer] 创建了默认颜色纹理" << std::endl;
    return true;
}
 
bool Renderer::loadImageSafely(IMAGE* img, const wchar_t* filename, int width, int height) {
    try {
        if (_waccess(filename, 0) != 0) {
            std::cout << "[Renderer] 文件不存在: " << std::endl;
            return false;
        }
        loadimage(img, filename, width, height);
        int imgWidth = img->getwidth();
        int imgHeight = img->getheight();

        if (imgWidth <= 0 || imgHeight <= 0) {
            std::cout << "[Renderer] 图像尺寸无效" << std::endl;
            return false;
        }
        return true;
    }
    catch (const std::exception& e) {
        std::cout << "[Renderer] 加载图像异常: " << e.what() << std::endl;
        return false;
    }
    catch (...) {
        std::cout << "[Renderer] 加载图像未知异常" << std::endl;
        return false;
    }
}

bool Renderer::loadTextures() {
  
    for (int i = 0; i < 8; i++) {
        wallTextures[i].clear();
    }
    dynamicTextureMap.clear();
    loadedTextureNames.clear();
 
    std::vector<std::string> possiblePaths = {
        "resources\\textures",
        "..\\resources\\textures" 
    };
 
    char exePath[MAX_PATH];
    if (GetModuleFileNameA(NULL, exePath, MAX_PATH)) {
        std::string exePathStr(exePath);
        size_t lastSlash = exePathStr.find_last_of("\\/");
        if (lastSlash != std::string::npos) {
            std::string basePath = exePathStr.substr(0, lastSlash);
            possiblePaths.push_back(basePath + "\\resources\\textures");
        }
    }
 
    std::string texturePath;
    bool pathFound = false;

    for (const auto& path : possiblePaths) {
        if (std::filesystem::exists(path) && std::filesystem::is_directory(path)) {
            texturePath = path;
            pathFound = true;
            break;
        }
    }

    if (!pathFound) {
        std::cout << "[Renderer] 无法找到纹理目录，使用默认颜色纹理" << std::endl;
        createDefaultTextures();
        for (int i = 0; i < 8; i++) {
            std::string defaultName = "DEFAULT_" + std::to_string(i);
            loadedTextureNames.push_back(defaultName);
            dynamicTextureMap[defaultName] = i;
        }
        return true;
    }

    int textureIndex = 0;
    int loadedCount = 0;

    try {
        std::vector<std::filesystem::path> textureFiles;

        for (const auto& entry : std::filesystem::directory_iterator(texturePath)) {
            if (!entry.is_regular_file()) continue;

            auto ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

            if (ext == ".bmp" || ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".tex") {
                textureFiles.push_back(entry.path());
            }
        }
 
        std::sort(textureFiles.begin(), textureFiles.end());
 
        for (const auto& filePath : textureFiles) {
            if (textureIndex >= 8) {
                break; 
            }
 
            std::string textureName = filePath.stem().string();
            std::string originalTextureName = textureName; 
            std::transform(textureName.begin(), textureName.end(), textureName.begin(), ::toupper);
 
            bool loadSuccess = false;
            auto ext = filePath.extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

            if (ext == ".tex") {
                std::ifstream texFile(filePath.string(), std::ios::binary);
                if (texFile.is_open()) {
                    int width, height;
                    texFile.read((char*)&width, sizeof(int));
                    texFile.read((char*)&height, sizeof(int));

                    if (width == Config::TEX_WIDTH && height == Config::TEX_HEIGHT) {
                        wallTextures[textureIndex].resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);

                        for (int i = 0; i < Config::TEX_WIDTH * Config::TEX_HEIGHT; i++) {
                            COLORREF color;
                            texFile.read((char*)&color, sizeof(COLORREF));
                             
                            // tex 文件存储的是 BGR 格式，需要转换为 RGB
                            BYTE b = GetRValue(color); 
                            BYTE g = GetGValue(color);  
                            BYTE r = GetBValue(color); 
                            wallTextures[textureIndex][i] = RGB(r, g, b);
                        }
                        loadSuccess = true;
                        }
                    else {
                        std::cout << "[Renderer] .tex文件尺寸不匹配: " << width << "x" << height << std::endl;
                    }
                    texFile.close();
                }
            }

            else {
                IMAGE img;
                if (loadImageSafely(&img, filePath.wstring().c_str(), Config::TEX_WIDTH, Config::TEX_HEIGHT)) {
                    wallTextures[textureIndex].resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
                    DWORD* pMem = GetImageBuffer(&img);

                    for (int i = 0; i < Config::TEX_WIDTH * Config::TEX_HEIGHT; i++) {
                        // 转换为 RGB
                        DWORD bgrColor = pMem[i];
                        BYTE b = GetRValue(bgrColor);  
                        BYTE g = GetGValue(bgrColor); 
                        BYTE r = GetBValue(bgrColor);  
                        wallTextures[textureIndex][i] = RGB(r, g, b);
                    }
                    loadSuccess = true;
                    }
            }


            if (loadSuccess) {
                loadedTextureNames.push_back(originalTextureName);
                dynamicTextureMap[textureName] = textureIndex;
 
                if (textureName != originalTextureName) {
                    std::string upperOriginal = originalTextureName;
                    std::transform(upperOriginal.begin(), upperOriginal.end(), upperOriginal.begin(), ::toupper);
                    dynamicTextureMap[upperOriginal] = textureIndex;
                }

                textureIndex++;
                loadedCount++;
            }
        }
    }
    catch (const std::exception& e) {
        std::cerr << "[Renderer] 加载纹理异常: " << e.what() << std::endl;
    }
 
    if (loadedCount == 0) {
        std::cout << "[Renderer] 未加载到任何纹理，使用默认纹理" << std::endl;
        createDefaultTextures();
        for (int i = 0; i < 8; i++) {
            std::string defaultName = "DEFAULT_" + std::to_string(i);
            loadedTextureNames.push_back(defaultName);
            dynamicTextureMap[defaultName] = i;
        }
    }
    else {
        for (int i = loadedCount; i < 8; i++) {
            if (wallTextures[i].empty()) {
                wallTextures[i].resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
                for (int x = 0; x < Config::TEX_WIDTH; x++) {
                    for (int y = 0; y < Config::TEX_HEIGHT; y++) {
                        int xorcolor = (x * 256 / Config::TEX_WIDTH) ^ (y * 256 / Config::TEX_HEIGHT);
                        wallTextures[i][Config::TEX_WIDTH * y + x] = RGB(xorcolor, xorcolor, xorcolor);
                    }
                }
            }
        }
    }
    return true;
}

bool Renderer::loadLevelFile(const std::string& levelName) {
    std::cout << "[Renderer] 开始加载关卡: '" << levelName << "'" << std::endl;
 
    std::vector<std::string> possiblePaths;
 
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

            possiblePaths.push_back(basePath + "\\resources\\levels");
        }
    }
 
    possiblePaths.push_back("resources\\levels");
    possiblePaths.push_back("..\\resources\\levels");
    possiblePaths.push_back("..\\x64\\Release\\resources\\levels");
 
    std::string levelDir;
    bool pathFound = false;

    for (const auto& path : possiblePaths) {       
        try {
            if (std::filesystem::exists(path) && std::filesystem::is_directory(path)) {
                levelDir = path;
                pathFound = true;
                break;
            }
        }
        catch (const std::exception& e) {
            std::cout << "[Renderer] 检查路径异常: " << path << " - " << e.what() << std::endl;
        }
    }

    if (!pathFound) {
        std::cerr << "[Renderer] 无法找到关卡目录" << std::endl;
        return false;
    }
 
    std::string levelPath = levelDir + "\\" + levelName + ".level";
    std::ifstream file(levelPath);
    if (!file.is_open()) {
        std::cerr << "[Renderer] 无法打开关卡文件: " << levelPath << std::endl;
 
        try {            
            for (const auto& entry : std::filesystem::directory_iterator(levelDir)) {
                if (entry.is_regular_file()) {
                    auto ext = entry.path().extension().string();
                    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);                    
                }
            }
        }
        catch (const std::exception& e) {
            std::cout << "[Renderer] 遍历目录异常: " << e.what() << std::endl;
        }

        return false;
    }
     
    try {
        int mapWidth, mapHeight;
        if (!(file >> mapWidth >> mapHeight)) {
            std::cerr << "[Renderer] 读取地图尺寸失败" << std::endl;
            file.close();
            return false;
        }

        std::cout << "[Renderer] 地图尺寸: " << mapWidth << "x" << mapHeight << std::endl;

        if (mapWidth <= 0 || mapWidth > 64 || mapHeight <= 0 || mapHeight > 64) {
            std::cerr << "[Renderer] 地图大小无效: " << mapWidth << "x" << mapHeight << std::endl;
            file.close();
            return false;
        }

        auto mapData = std::make_unique<int[]>(64 * 64);
        std::fill_n(mapData.get(), 64 * 64, 0);

        clearLightSources();
        clearEnemies();

        std::set<std::string> requiredTextures;

        int pillarCount;
        if (!(file >> pillarCount)) {
            std::cerr << "[Renderer] 读取柱体数量失败" << std::endl;
            file.close();
            return false;
        }

        std::cout << "[Renderer] 柱体数量: " << pillarCount << std::endl;

        // 修复：正确存储柱体数据
        std::vector<std::tuple<int, int, std::string>> pillarData;
        pillarData.reserve(pillarCount);

        for (int i = 0; i < pillarCount; i++) {
            int x, y;
            std::string texture;
            if (!(file >> x >> y >> texture)) {
                std::cerr << "[Renderer] 读取柱体数据失败，位置: " << i << std::endl;
                file.close();
                return false;
            }

            std::cout << "[Renderer] 读取柱体: (" << x << ", " << y << ") 纹理: " << texture << std::endl;

            requiredTextures.insert(texture);
            // 修复：实际存储数据
            pillarData.emplace_back(x, y, texture);
        }

        int lightCount;
        if (!(file >> lightCount)) {
            std::cerr << "[Renderer] 读取光源数量失败" << std::endl;
            file.close();
            return false;
        }

        std::cout << "[Renderer] 光源数量: " << lightCount << std::endl;

        for (int i = 0; i < lightCount; i++) {
            int x, y;
            if (!(file >> x >> y)) {
                std::cerr << "[Renderer] 读取光源数据失败，位置: " << i << std::endl;
                file.close();
                return false;
            }

            std::cout << "[Renderer] 添加光源: (" << x << ", " << y << ")" << std::endl;

            COLORREF lightColor = Config::LIGHT_COLOR;
            double lightIntensity = Config::LIGHT_INTENSITY;
            double lightRadius = Config::LIGHT_RADIUS;
            double lightFalloff = Config::LIGHT_FALLOFF;
            addLightSource(x, y, 0.5, 0.5, lightColor, lightIntensity, lightRadius, lightFalloff);
        }

        int enemyCount;
        if (!(file >> enemyCount)) {
            std::cout << "[Renderer] 无法读取敌人数量，可能是旧版本文件" << std::endl;
            enemyCount = 0;
        }

        std::cout << "[Renderer] 敌人数量: " << enemyCount << std::endl;

        if (enemyCount > 0) {
            for (int i = 0; i < enemyCount; i++) {
                int x, y, typeInt;
                double health, range, speed;

                if (file >> x >> y >> typeInt >> health >> range >> speed) {
                    EnemyType type = static_cast<EnemyType>(typeInt);
                    addEnemy(x, y, type, health, range, speed);
                    std::cout << "[Renderer] 添加敌人: (" << x << ", " << y << ") 类型: " << typeInt << std::endl;
                }
                else {
                    std::cout << "[Renderer] 读取敌人数据失败，跳过第 " << (i + 1) << " 个敌人" << std::endl;
                    file.clear();
                    std::string dummy;
                    std::getline(file, dummy);
                }
            }
        }

        int hasSpawn;
        if (!(file >> hasSpawn)) {
            std::cout << "[Renderer] 警告: 无法读取生成点数据，使用默认值" << std::endl;
            hasSpawn = 0;
        }

        double playerX = 7, playerY = 7;
        double dirX = 0, dirY = -1;

        if (hasSpawn == 1) {
            int spawnX, spawnY, rotation;
            if (file >> spawnX >> spawnY >> rotation) {
                playerX = spawnX + 0.5;
                playerY = spawnY + 0.5;

                double angleRad = rotation * 3.14159265 / 180.0;
                dirX = cos(angleRad);
                dirY = sin(angleRad);

                std::cout << "[Renderer] 设置生成点: (" << playerX << ", " << playerY << ") 角度: " << rotation << "°" << std::endl;
            }
            else {
                std::cout << "[Renderer] 读取生成点详细数据失败，使用默认生成点" << std::endl;
            }
        }

        // 修复：正确处理天花板纹理
        std::string ceilingTexture = "";
        bool hasCeilingTexture = false;
        if (!file.eof()) {
            int hasCeiling;
            if (file >> hasCeiling) {
                std::cout << "[Renderer] 天花板启用状态: " << hasCeiling << std::endl;
                if (hasCeiling == 1) {
                    if (file >> ceilingTexture && !ceilingTexture.empty()) {
                        hasCeilingTexture = true;
                        requiredTextures.insert(ceilingTexture);
                        std::cout << "[Renderer] 天花板纹理: " << ceilingTexture << std::endl;
                    }
                    else {
                        std::cout << "[Renderer] 天花板纹理读取失败或为空" << std::endl;
                    }
                }
                else {
                    ceilingTexture = "";  // 明确重置
                }
            }
        }

        // 修复：正确处理地板纹理
        std::string floorTexture = "";
        bool hasFloorTexture = false;
        if (!file.eof()) {
            int hasFloor;
            if (file >> hasFloor) {
                std::cout << "[Renderer] 地板启用状态: " << hasFloor << std::endl;
                if (hasFloor == 1) {
                    if (file >> floorTexture && !floorTexture.empty()) {
                        hasFloorTexture = true;
                        requiredTextures.insert(floorTexture);
                        std::cout << "[Renderer] 地板纹理: " << floorTexture << std::endl;
                    }
                    else {
                        std::cout << "[Renderer] 地板纹理读取失败或为空" << std::endl;
                    }
                }
                else {
                    floorTexture = "";  // 明确重置
                }
            }
        }

        file.close();

        std::cout << "[Renderer] 需要加载的纹理数量: " << requiredTextures.size() << std::endl;
        for (const auto& tex : requiredTextures) {
            std::cout << "[Renderer] 需要纹理: " << tex << std::endl;
        }

        if (!loadRequiredTextures(requiredTextures)) {
            std::cerr << "[Renderer] 加载纹理失败" << std::endl;
            return false;
        }

        // 修复：现在pillarData包含实际数据了
        std::cout << "[Renderer] 开始设置地图数据..." << std::endl;
        int wallCount = 0;
        for (const auto& pillar : pillarData) {
            int x = std::get<0>(pillar);
            int y = std::get<1>(pillar);
            std::string texture = std::get<2>(pillar);

            if (x >= 0 && x < 64 && y >= 0 && y < 64) {
                int wallId = 1;  // 默认墙体ID

                auto it = dynamicTextureMap.find(texture);
                if (it != dynamicTextureMap.end()) {
                    wallId = it->second + 1;  // 纹理索引+1作为墙体ID
                    std::cout << "[Renderer] 设置墙体: (" << x << ", " << y << ") 纹理: " << texture << " ID: " << wallId << std::endl;
                }
                else {
                    std::cout << "[Renderer] 警告: 未找到纹理 '" << texture << "'，使用默认ID: " << wallId << std::endl;
                }

                mapData[x * 64 + y] = wallId;
                wallCount++;
            }
            else {
                std::cout << "[Renderer] 警告: 墙体坐标越界: (" << x << ", " << y << ")" << std::endl;
            }
        }

        std::cout << "[Renderer] 总共设置了 " << wallCount << " 个墙体" << std::endl;

        currentCeilingTexture = ceilingTexture;
        currentFloorTexture = floorTexture;
        ceilingTextureEnabled = hasCeilingTexture;
        floorTextureEnabled = hasFloorTexture;

        std::cout << "[Renderer] 最终天花板设置: " << (ceilingTextureEnabled ? ceilingTexture : "禁用") << std::endl;
        std::cout << "[Renderer] 最终地板设置: " << (floorTextureEnabled ? floorTexture : "禁用") << std::endl;

        setMap(mapData.get());

        setPlayerPosition(playerX, playerY);
        setPlayerDirection(dirX, dirY);

        setLightEnabled(Config::LIGHT_ENABLED);
        setUseBakedLighting(Config::USE_BAKED_LIGHTING);
        setFogEnabled(Config::FOG_ENABLED);
        setFogParameters(Config::FOG_COLOR, Config::FOG_DENSITY,
            Config::FOG_START_DISTANCE, Config::FOG_MAX_DISTANCE);

        lightmapDirty = true;

        std::cout << "[Renderer] 关卡加载完成!" << std::endl;
        return true;

    }
    catch (const std::exception& e) {
        std::cerr << "[Renderer] 加载关卡异常: " << e.what() << std::endl;
        file.close();
        return false;
    }
}

bool Renderer::loadRequiredTextures(const std::set<std::string>& requiredTextures) {
    std::cout << "[Renderer] 开始加载所需纹理..." << std::endl;
 
    for (int i = 0; i < 8; i++) {
        wallTextures[i].clear();
    }
    dynamicTextureMap.clear();
    loadedTextureNames.clear();
 
    std::vector<std::string> possiblePaths;
 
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
            possiblePaths.push_back(basePath + "\\resources\\textures");
        }
    }
 
    possiblePaths.push_back("resources\\textures");

    std::string texturePath;
    bool pathFound = false;

    for (const auto& path : possiblePaths) {
        std::cout << "[Renderer] 检查纹理路径: " << path << std::endl;
        try {
            if (std::filesystem::exists(path) && std::filesystem::is_directory(path)) {
                texturePath = path;
                pathFound = true;
                std::cout << "[Renderer] 找到纹理目录: " << path << std::endl;
                break;
            }
        }
        catch (const std::exception& e) {
            std::cout << "[Renderer] 检查纹理路径异常: " << path << " - " << e.what() << std::endl;
        }
    }

    if (!pathFound) {
        std::cout << "[Renderer] 无法找到纹理目录，使用默认纹理" << std::endl;
        createDefaultTextures();
        for (int i = 0; i < 8; i++) {
            std::string defaultName = "DEFAULT_" + std::to_string(i);
            loadedTextureNames.push_back(defaultName);
            dynamicTextureMap[defaultName] = i;
        }
        return true;
    }
 
    int textureIndex = 0;
    int loadedCount = 0;

    for (const std::string& textureName : requiredTextures) {
        if (textureIndex >= 8) {
            std::cout << "[Renderer] 警告: 纹理槽位已满，跳过纹理: " << textureName << std::endl;
            break;
        }
        std::vector<std::string> extensions = { ".tex", ".bmp", ".jpg", ".jpeg", ".png" };
        bool loaded = false;

        for (const std::string& ext : extensions) {
            std::string filePath = texturePath + "\\" + textureName + ext;

            if (std::filesystem::exists(filePath)) {    

                if (ext == ".tex") {
                    std::ifstream texFile(filePath, std::ios::binary);
                    if (texFile.is_open()) {
                        int width, height;
                        texFile.read((char*)&width, sizeof(int));
                        texFile.read((char*)&height, sizeof(int));

                        if (width == Config::TEX_WIDTH && height == Config::TEX_HEIGHT) {
                            wallTextures[textureIndex].resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);

                            for (int i = 0; i < Config::TEX_WIDTH * Config::TEX_HEIGHT; i++) {
                                COLORREF color;
                                texFile.read((char*)&color, sizeof(COLORREF));
                                BYTE b = GetRValue(color);  
                                BYTE g = GetGValue(color);  
                                BYTE r = GetBValue(color);  
                                wallTextures[textureIndex][i] = RGB(r, g, b);
                            }
                            loaded = true;
                        }
                        else {
                            std::cout << "[Renderer] .tex文件尺寸不匹配: " << width << "x" << height << std::endl;
                        }
                        texFile.close();
                    }
                }
                else {
                    IMAGE img;
                    if (loadImageSafely(&img, std::filesystem::path(filePath).wstring().c_str(),
                        Config::TEX_WIDTH, Config::TEX_HEIGHT)) {
                        wallTextures[textureIndex].resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
                        DWORD* pMem = GetImageBuffer(&img);

                        for (int i = 0; i < Config::TEX_WIDTH * Config::TEX_HEIGHT; i++) {
                            DWORD bgrColor = pMem[i];
                            BYTE b = GetRValue(bgrColor); 
                            BYTE g = GetGValue(bgrColor);  
                            BYTE r = GetBValue(bgrColor); 
                            wallTextures[textureIndex][i] = RGB(r, g, b);
                        }
                        loaded = true;
                    }
                }

                if (loaded) {
                    loadedTextureNames.push_back(textureName);
                    dynamicTextureMap[textureName] = textureIndex;

                    textureIndex++;
                    loadedCount++;
                    break;  
                }
            }
        }

        if (!loaded) {
            std::cout << "[Renderer] 警告: 未找到纹理文件: " << textureName << std::endl;
        }
    }
 
    for (int i = loadedCount; i < 8; i++) {
        if (wallTextures[i].empty()) {
            wallTextures[i].resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
            for (int x = 0; x < Config::TEX_WIDTH; x++) {
                for (int y = 0; y < Config::TEX_HEIGHT; y++) {
                    int xorcolor = (x * 256 / Config::TEX_WIDTH) ^ (y * 256 / Config::TEX_HEIGHT);
                    wallTextures[i][Config::TEX_WIDTH * y + x] = RGB(xorcolor, xorcolor, xorcolor);
                }
            }
        }
    }
    return loadedCount > 0 || requiredTextures.empty();
}

void Renderer::update(float deltaTime) {
    if (useBakedLighting && lightmapDirty) {
        bakeLighting();
    }
    updateEnemies(static_cast<double>(deltaTime));
}

void Renderer::render() {
 
    memset(screenBuffer, 0, Config::SCREEN_WIDTH * Config::SCREEN_HEIGHT * sizeof(DWORD));
 
    std::fill(zBuffer.begin(), zBuffer.end(), 1e9);
    castRays();
    renderFloorAndCeiling();
    renderSprites();
    renderEnemies();
 
    if (playerRef) {
        renderWeaponHUD(playerRef->getCurrentWeaponTexture(), playerRef->getCurrentBobOffset());
    }
 
    DWORD* pMem = GetImageBuffer();
    memcpy(pMem, screenBuffer, Config::SCREEN_WIDTH * Config::SCREEN_HEIGHT * sizeof(DWORD));

    FlushBatchDraw();
}

void Renderer::castRays() {
    for (int x = 0; x < Config::SCREEN_WIDTH; x++) {
        double cameraX = 2 * x / double(Config::SCREEN_WIDTH) - 1; 
        double rayDirX = dirX + planeX * cameraX;
        double rayDirY = dirY + planeY * cameraX;
 
        int mapX = int(posX);
        int mapY = int(posY);
 
        double deltaDistX = std::abs(1 / rayDirX);
        double deltaDistY = std::abs(1 / rayDirY);

        double perpWallDist; 
 
        int stepX;
        int stepY;
        double sideDistX;
        double sideDistY;

        if (rayDirX < 0) {
            stepX = -1;
            sideDistX = (posX - mapX) * deltaDistX;
        }
        else {
            stepX = 1;
            sideDistX = (mapX + 1.0 - posX) * deltaDistX;
        }

        if (rayDirY < 0) {
            stepY = -1;
            sideDistY = (posY - mapY) * deltaDistY;
        }
        else {
            stepY = 1;
            sideDistY = (mapY + 1.0 - posY) * deltaDistY;
        }
 
        bool hit = false;  
        bool side;  

        while (!hit) {
            if (sideDistX < sideDistY) {
                sideDistX += deltaDistX;
                mapX += stepX;
                side = false;
            }
            else {
                sideDistY += deltaDistY;
                mapY += stepY;
                side = true;
            }
            if (worldMap[mapX][mapY] > 0) hit = true;
        }
 
        if (side == false)
            perpWallDist = (mapX - posX + (1 - stepX) / 2) / rayDirX;
        else
            perpWallDist = (mapY - posY + (1 - stepY) / 2) / rayDirY;

        int lineHeight = int(Config::SCREEN_HEIGHT / perpWallDist);
 
        int drawStart = -lineHeight / 2 + Config::SCREEN_HEIGHT / 2;
        if (drawStart < 0) drawStart = 0;
        int drawEnd = lineHeight / 2 + Config::SCREEN_HEIGHT / 2;
        if (drawEnd >= Config::SCREEN_HEIGHT) drawEnd = Config::SCREEN_HEIGHT - 1;
 
        double wallX; 
        if (side == false)
            wallX = posY + perpWallDist * rayDirY;
        else
            wallX = posX + perpWallDist * rayDirX;
        wallX -= floor(wallX);

        int texX = int(wallX * double(Config::TEX_WIDTH));
        if ((side == false && rayDirX > 0) || (side == true && rayDirY < 0))
            texX = Config::TEX_WIDTH - texX - 1;
 
        renderWall(x, perpWallDist, mapX, mapY, wallX, side, rayDirX, rayDirY);
    }
}
 
void Renderer::setLightParameters(COLORREF color, double intensity, double radius, double falloff) {
    lightColor = color;
    lightIntensity = intensity;
    lightRadius = radius;
    lightFalloff = falloff;
}
 
COLORREF Renderer::applyLighting(COLORREF baseColor, double distance, double worldX, double worldY) {
    if (!lightEnabled) return baseColor;

    double totalLightFactor = 0.0;
 
    for (const auto& light : lightSources) {
        double lightWorldX = light.x + light.localX;
        double lightWorldY = light.y + light.localY;
 
        double dx = worldX - lightWorldX;
        double dy = worldY - lightWorldY;
        double distToLight = sqrt(dx * dx + dy * dy);
 
        if (distToLight >= light.radius) continue;
 
        double normalizedDist = distToLight / light.radius;
        double lightFactor = 0.0;
 
        if (light.falloff == 1.0) {
            lightFactor = 1.0 - normalizedDist;
        }
        else if (light.falloff == 2.0) {
            lightFactor = 1.0 - normalizedDist * normalizedDist;
        }
        else {
            lightFactor = 1.0 - pow(normalizedDist, light.falloff);
        }
        lightFactor *= light.intensity;
        lightFactor = (((0.0) > ((((1.0) < (lightFactor)) ? (1.0) : (lightFactor)))) ? (0.0) : ((((1.0) < (lightFactor)) ? (1.0) : (lightFactor))));
        totalLightFactor += lightFactor;
    }
    
    totalLightFactor = (((1.0) < (totalLightFactor)) ? (1.0) : (totalLightFactor));

    double finalLightFactor = ambientLight + totalLightFactor * (1.0 - ambientLight);
    finalLightFactor = (((1.0) < (finalLightFactor)) ? (1.0) : (finalLightFactor));
 
    int baseR = GetRValue(baseColor);
    int baseG = GetGValue(baseColor);
    int baseB = GetBValue(baseColor);
 
    int r = static_cast<int>(baseR * finalLightFactor);
    int g = static_cast<int>(baseG * finalLightFactor);
    int b = static_cast<int>(baseB * finalLightFactor);
 
    r = (((0) > ((((255) < (r)) ? (255) : (r)))) ? (0) : ((((255) < (r)) ? (255) : (r))));
    g = (((0) > ((((255) < (g)) ? (255) : (g)))) ? (0) : ((((255) < (g)) ? (255) : (g))));
    b = (((0) > ((((255) < (b)) ? (255) : (b)))) ? (0) : ((((255) < (b)) ? (255) : (b))));

    return RGB(r, g, b);
}

void Renderer::renderWall(int x, double perpWallDist, int mapX, int mapY, double wallX, bool side, double rayDirX, double rayDirY) {
    int lineHeight = int(Config::SCREEN_HEIGHT / perpWallDist);
 
    int drawStart = -lineHeight / 2 + Config::SCREEN_HEIGHT / 2;
    if (drawStart < 0) drawStart = 0;
    int drawEnd = lineHeight / 2 + Config::SCREEN_HEIGHT / 2;
    if (drawEnd >= Config::SCREEN_HEIGHT) drawEnd = Config::SCREEN_HEIGHT - 1;
 
    int texNum = worldMap[mapX][mapY] - 1;  
    if (texNum < 0 || texNum >= 8) {
        texNum = 0;  
    }
 
    if (wallTextures[texNum].empty()) {
        for (int i = 0; i < 8; i++) {
            if (!wallTextures[i].empty()) {
                texNum = i;
                break;
            }
        }
 
        if (wallTextures[texNum].empty()) {
            wallTextures[texNum].resize(Config::TEX_WIDTH * Config::TEX_HEIGHT, RGB(128, 128, 128));
        }
    }
 
    int texX = int(wallX * double(Config::TEX_WIDTH));
    if ((side == false && rayDirX > 0) || (side == true && rayDirY < 0))
        texX = Config::TEX_WIDTH - texX - 1;
 
    texX = (((0) > ((((texX) < (Config::TEX_WIDTH - 1)) ? (texX) : (Config::TEX_WIDTH - 1)))) ? (0) : ((((texX) < (Config::TEX_WIDTH - 1)) ? (texX) : (Config::TEX_WIDTH - 1))));
 
    double worldX = posX + perpWallDist * rayDirX;
    double worldY = posY + perpWallDist * rayDirY;
 
    if (x >= 0 && x < Config::SCREEN_WIDTH) {
        zBuffer[x] = perpWallDist;
    }
 
    for (int y = drawStart; y < drawEnd; y++) {
        double texPos = ((y - Config::SCREEN_HEIGHT / 2 + lineHeight / 2) * Config::TEX_HEIGHT) / lineHeight;
        int texY = int(texPos) & (Config::TEX_HEIGHT - 1);
 
        texY = (((0) > ((((texY) < (Config::TEX_HEIGHT - 1)) ? (texY) : (Config::TEX_HEIGHT - 1)))) ? (0) : ((((texY) < (Config::TEX_HEIGHT - 1)) ? (texY) : (Config::TEX_HEIGHT - 1))));
        COLORREF color = wallTextures[texNum][Config::TEX_HEIGHT * texY + texX];
        if (side) {
            int r = GetRValue(color) / 2;
            int g = GetGValue(color) / 2;
            int b = GetBValue(color) / 2;
            color = RGB(r, g, b);
        }
 
        if (lightEnabled) {
            if (useBakedLighting) {
                int adjacentX = mapX;
                int adjacentY = mapY;
                double localX = 0, localY = 0;

                if (side) {  
                    if (rayDirY > 0) { 
                        adjacentY = mapY - 1;
                        localX = wallX;
                        localY = 0.99;
                    }
                    else { 
                        adjacentY = mapY + 1;
                        localX = wallX;
                        localY = 0.01;
                    }
                }
                else {  
                    if (rayDirX > 0) {  
                        adjacentX = mapX - 1;
                        localX = 0.99;
                        localY = wallX;
                    }
                    else {  
                        adjacentX = mapX + 1;
                        localX = 0.01;
                        localY = wallX;
                    }
                }
                if (adjacentX >= 0 && adjacentX < 64 &&
                    adjacentY >= 0 && adjacentY < 64 &&
                    worldMap[adjacentX][adjacentY] == 0) {
                    color = applyBakedLighting(color, adjacentX, adjacentY, localX, localY);
                }
                else {
                    int r = static_cast<int>(GetRValue(color) * ambientLight);
                    int g = static_cast<int>(GetGValue(color) * ambientLight);
                    int b = static_cast<int>(GetBValue(color) * ambientLight);
                    color = RGB(r, g, b);
                }
            }
            else {
                color = applyLighting(color, perpWallDist, worldX, worldY);
            }
        }
        if (fogEnabled && fogDensity > 0) {
            double fogFactor = 1.0;

            if (perpWallDist > fogStartDistance) {
                double normalizedDist = (perpWallDist - fogStartDistance) / (fogMaxDistance - fogStartDistance);
                normalizedDist = normalizedDist > 1.0 ? 1.0 : normalizedDist;
                fogFactor = exp(-fogDensity * normalizedDist * 10);
                fogFactor = fogFactor < 0.02 ? 0.02 : fogFactor; 
            }
            int r = int(GetRValue(color) * fogFactor + GetRValue(fogColor) * (1 - fogFactor));
            int g = int(GetGValue(color) * fogFactor + GetGValue(fogColor) * (1 - fogFactor));
            int b = int(GetBValue(color) * fogFactor + GetBValue(fogColor) * (1 - fogFactor));

            color = RGB(r, g, b);
        }
        screenBuffer[y * Config::SCREEN_WIDTH + x] = color;
    }
}
 
void Renderer::renderFloorAndCeiling() {
    static bool debugOutputShown = false; 

    for (int y = 0; y < Config::SCREEN_HEIGHT; y++) {
        if (y == Config::SCREEN_HEIGHT / 2) continue;
        double rayDirY0 = dirY - planeY;
        double rayDirY1 = dirY + planeY;
        double rayDirX0 = dirX - planeX;
        double rayDirX1 = dirX + planeX;
 
        int p = y - Config::SCREEN_HEIGHT / 2;
        double posZ = 0.5 * Config::SCREEN_HEIGHT;
        double rowDistance = posZ / std::abs(p);
 
        double floorStepX = rowDistance * (rayDirX1 - rayDirX0) / Config::SCREEN_WIDTH;
        double floorStepY = rowDistance * (rayDirY1 - rayDirY0) / Config::SCREEN_WIDTH;
 
        double floorX = posX + rowDistance * rayDirX0;
        double floorY = posY + rowDistance * rayDirY0;
 
        double fogFactor = 1.0;
        if (fogEnabled && fogDensity > 0 && rowDistance > fogStartDistance) {
            double normalizedDist = (rowDistance - fogStartDistance) / (fogMaxDistance - fogStartDistance);
            normalizedDist = normalizedDist > 1.0 ? 1.0 : normalizedDist;
            fogFactor = exp(-fogDensity * normalizedDist * 10);
            fogFactor = fogFactor < 0.02 ? 0.02 : fogFactor;
        }

        for (int x = 0; x < Config::SCREEN_WIDTH; x++) {
            if (screenBuffer[y * Config::SCREEN_WIDTH + x] == 0) {
                double worldX = floorX + x * floorStepX;
                double worldY = floorY + x * floorStepY;
 
                int mapX = static_cast<int>(worldX);
                int mapY = static_cast<int>(worldY);

                COLORREF baseColor;
                bool isCeiling = (y < Config::SCREEN_HEIGHT / 2);
 
                if (isCeiling && ceilingTextureEnabled && !currentCeilingTexture.empty()) {
                    auto it = dynamicTextureMap.find(currentCeilingTexture);
                    if (it != dynamicTextureMap.end() && !wallTextures[it->second].empty()) {
                        double texU = worldX;
                        double texV = worldY;
 
                        texU = texU - floor(texU);
                        texV = texV - floor(texV);
 
                        if (texU < 0) texU += 1.0;
                        if (texV < 0) texV += 1.0;
 
                        texV = 1.0 - texV; 
 
                        int texX = static_cast<int>(texU * Config::TEX_WIDTH) % Config::TEX_WIDTH;
                        int texY = static_cast<int>(texV * Config::TEX_HEIGHT) % Config::TEX_HEIGHT;
 
                        texX = (((0) > ((((texX) < (Config::TEX_WIDTH - 1)) ? (texX) : (Config::TEX_WIDTH - 1)))) ? (0) : ((((texX) < (Config::TEX_WIDTH - 1)) ? (texX) : (Config::TEX_WIDTH - 1))));
                        texY = (((0) > ((((texY) < (Config::TEX_HEIGHT - 1)) ? (texY) : (Config::TEX_HEIGHT - 1)))) ? (0) : ((((texY) < (Config::TEX_HEIGHT - 1)) ? (texY) : (Config::TEX_HEIGHT - 1))));

                        baseColor = wallTextures[it->second][texY * Config::TEX_WIDTH + texX];
 
                        if (!debugOutputShown && x == 100 && y == 100) {
                            int r = GetRValue(baseColor);
                            int g = GetGValue(baseColor);
                            int b = GetBValue(baseColor);
                        }
                    }
                    else {
                        baseColor = RGB(0, 0, 50); 
                    }
                }
                else if (!isCeiling && floorTextureEnabled && !currentFloorTexture.empty()) {
                    auto it = dynamicTextureMap.find(currentFloorTexture);
                    if (it != dynamicTextureMap.end() && !wallTextures[it->second].empty()) {
                        double texU = worldX;
                        double texV = worldY;
 
                        texU = texU - floor(texU);
                        texV = texV - floor(texV);
 
                        if (texU < 0) texU += 1.0;
                        if (texV < 0) texV += 1.0;
 
                        int texX = static_cast<int>(texU * Config::TEX_WIDTH) % Config::TEX_WIDTH;
                        int texY = static_cast<int>(texV * Config::TEX_HEIGHT) % Config::TEX_HEIGHT;
 
                        texX = (((0) > ((((texX) < (Config::TEX_WIDTH - 1)) ? (texX) : (Config::TEX_WIDTH - 1)))) ? (0) : ((((texX) < (Config::TEX_WIDTH - 1)) ? (texX) : (Config::TEX_WIDTH - 1))));
                        texY = (((0) > ((((texY) < (Config::TEX_HEIGHT - 1)) ? (texY) : (Config::TEX_HEIGHT - 1)))) ? (0) : ((((texY) < (Config::TEX_HEIGHT - 1)) ? (texY) : (Config::TEX_HEIGHT - 1))));

                        baseColor = wallTextures[it->second][texY * Config::TEX_WIDTH + texX];
 
                        if (!debugOutputShown && x == 100 && y == 500) {
                            int r = GetRValue(baseColor);
                            int g = GetGValue(baseColor);
                            int b = GetBValue(baseColor);
                            debugOutputShown = true;
                        }
                    }
                    else {
                        baseColor = RGB(50, 50, 50); 
                    }
                }
                else {
                    baseColor = isCeiling ? RGB(0, 0, 50) : RGB(50, 50, 50);
                }
 
                if (lightEnabled) {
                    if (useBakedLighting && mapX >= 0 && mapX < 64 &&
                        mapY >= 0 && mapY < 64 && worldMap[mapX][mapY] == 0) {
                        double localX = worldX - mapX;
                        double localY = worldY - mapY;
                        baseColor = applyBakedLighting(baseColor, mapX, mapY, localX, localY);
                    }
                    else {
                        if (useBakedLighting) {
                            int r = static_cast<int>(GetRValue(baseColor) * ambientLight);
                            int g = static_cast<int>(GetGValue(baseColor) * ambientLight);
                            int b = static_cast<int>(GetBValue(baseColor) * ambientLight);
                            baseColor = RGB(r, g, b);
                        }
                        else {
                            baseColor = applyLighting(baseColor, rowDistance, worldX, worldY);
                        }
                    }
                }
                if (fogEnabled && fogDensity > 0) {
                    int r = int(GetRValue(baseColor) * fogFactor + GetRValue(fogColor) * (1 - fogFactor));
                    int g = int(GetGValue(baseColor) * fogFactor + GetGValue(fogColor) * (1 - fogFactor));
                    int b = int(GetBValue(baseColor) * fogFactor + GetBValue(fogColor) * (1 - fogFactor));
                    baseColor = RGB(r, g, b);
                }

                screenBuffer[y * Config::SCREEN_WIDTH + x] = baseColor;
            }
        }
    }
}

void Renderer::setMap(int* map) {
    for (int x = 0; x < 64; x++) {
        for (int y = 0; y < 64; y++) {
            worldMap[x][y] = map[x * 64 + y]; 
        }
    }
    lightmapDirty = true;
}

void Renderer::setPlayerPosition(double x, double y) {
    if (x >= 0 && x < 64 && y >= 0 && y < 64 && worldMap[int(x)][int(y)] == 0) {
        posX = x;
        posY = y;
    }
}

void Renderer::setPlayerDirection(double x, double y) {
    double length = sqrt(x * x + y * y);
    if (length > 0) {
        dirX = x / length;
        dirY = y / length;
        planeX = -dirY * 0.66;
        planeY = dirX * 0.66;
    }
}

void Renderer::setFogParameters(COLORREF color, double density, double startDist, double maxDist) {
    fogColor = color;
    fogDensity = density;
    fogStartDistance = startDist;
    fogMaxDistance = maxDist;
}
 
void Renderer::enableVSync() {
    HDC hdc = GetDC(GetHWnd());

    PIXELFORMATDESCRIPTOR pfd = { 0 };
    pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 24;

    int pixelFormat = ChoosePixelFormat(hdc, &pfd);
    if (pixelFormat) {
        SetPixelFormat(hdc, pixelFormat, &pfd);
        HGLRC tempContext = wglCreateContext(hdc);
        wglMakeCurrent(hdc, tempContext);
 
        typedef BOOL(APIENTRY* PFNWGLSWAPINTERVALEXTPROC)(int interval);
        PFNWGLSWAPINTERVALEXTPROC wglSwapIntervalEXT = 0;
        wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");

        if (wglSwapIntervalEXT) {
            wglSwapIntervalEXT(1);
            vsyncEnabled = true;
        }
 
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(tempContext);
    }

    ReleaseDC(GetHWnd(), hdc);
}
 
void Renderer::disableVSync() {
    HDC hdc = GetDC(GetHWnd());

    PIXELFORMATDESCRIPTOR pfd = { 0 };
    pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 24;

    int pixelFormat = ChoosePixelFormat(hdc, &pfd);
    if (pixelFormat) {
        SetPixelFormat(hdc, pixelFormat, &pfd);
        HGLRC tempContext = wglCreateContext(hdc);
        wglMakeCurrent(hdc, tempContext);

        typedef BOOL(APIENTRY* PFNWGLSWAPINTERVALEXTPROC)(int interval);
        PFNWGLSWAPINTERVALEXTPROC wglSwapIntervalEXT = 0;
        wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");

        if (wglSwapIntervalEXT) {
            wglSwapIntervalEXT(0);
            vsyncEnabled = false;
        }

        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(tempContext);
    }

    ReleaseDC(GetHWnd(), hdc);
}
 
void Renderer::setVSync(bool enabled) {
    if (enabled != vsyncEnabled) {
        if (enabled) {
            enableVSync();
        }
        else {
            disableVSync();
        }
    }
}

void Renderer::addLightSource(int x, int y, double localX, double localY,
    COLORREF color, double intensity, double radius, double falloff) {
    LightSource light;
    light.x = x;
    light.y = y;
    light.localX = localX;
    light.localY = localY;
    light.color = color;
    light.intensity = intensity;
    light.radius = radius;
    light.falloff = falloff;

    lightSources.push_back(light);
    lightmapDirty = true; 
}
 
void Renderer::clearLightSources() {
    lightSources.clear();
    lightmapDirty = true;  
}
 
bool Renderer::isWallBetweenPoints(double x1, double y1, double x2, double y2) {
    double dx = x2 - x1;
    double dy = y2 - y1;
    double length = sqrt(dx * dx + dy * dy);

    if (length < 0.001) return false; 
 
    int numSamples = (((static_cast<int>(length * 4)) < (Config::SHADOW_SAMPLES)) ? (static_cast<int>(length * 4)) : (Config::SHADOW_SAMPLES));
    numSamples = (((2) > (numSamples)) ? (2) : (numSamples));  

    int wallHits = 0;

    for (int i = 1; i < numSamples; i++) { 
        double t = static_cast<double>(i) / numSamples;
        double x = x1 + t * dx;
        double y = y1 + t * dy;

        int mapX = static_cast<int>(x);
        int mapY = static_cast<int>(y);
 
        if (mapX < 0 || mapX >= 64 || mapY < 0 || mapY >= 64) {
            continue;
        }
 
        if (worldMap[mapX][mapY] > 0) {
            wallHits++;
            if (!Config::SOFT_SHADOWS) {
                return true;
            }
        }
    }
    if (Config::SOFT_SHADOWS) {
        shadowFactor = static_cast<double>(wallHits) / numSamples;
        return shadowFactor > 0.3; // 30%以上遮挡才算阴影
    }

    return false;
}
 
double Renderer::calculateLightIntensity(int mapX, int mapY, double localX, double localY,
    int lightX, int lightY) {
 
    LightSource* light = nullptr;
    for (auto& l : lightSources) {
        if (l.x == lightX && l.y == lightY) {
            light = &l;
            break;
        }
    }

    if (!light) return 0.0;
 
    double worldX = mapX + localX;
    double worldY = mapY + localY;
    double lightWorldX = lightX + light->localX;
    double lightWorldY = lightY + light->localY;
 
    double dx = lightWorldX - worldX;
    double dy = lightWorldY - worldY;
    double distance = sqrt(dx * dx + dy * dy);
 
    if (distance >= light->radius) return 0.0;
 
    bool inShadow = false;
    if (Config::SOFT_SHADOWS) {
        int shadowSamples = (((Config::SHADOW_SAMPLES) < (9)) ? (Config::SHADOW_SAMPLES) : (9)); 
        int hitCount = 0;

        for (int i = 0; i < shadowSamples; i++) {
            double t = static_cast<double>(i) / (shadowSamples - 1);
            double testX = worldX + t * dx;
            double testY = worldY + t * dy;

            int testMapX = static_cast<int>(testX);
            int testMapY = static_cast<int>(testY);

            if (testMapX >= 0 && testMapX < 64 && testMapY >= 0 && testMapY < 64) {
                if (worldMap[testMapX][testMapY] > 0) {
                    hitCount++;
                }
            }
        }
 
        inShadow = (hitCount > shadowSamples / 2);
    }
    else {
        inShadow = isWallBetweenPoints(worldX, worldY, lightWorldX, lightWorldY);
    }
    if (inShadow) {
        return light->intensity * 0.1;  
    }
 
    double normalizedDist = distance / light->radius;
    double intensity = 0.0;
 
    if (light->falloff == 1.0) {
        intensity = 1.0 - normalizedDist;
    }
    else if (light->falloff == 2.0) {
        intensity = 1.0 - normalizedDist * normalizedDist;
    }
    else {
        intensity = 1.0 - pow(normalizedDist, light->falloff);
    }

    intensity *= light->intensity;

    return (((0.0) > ((((1.0) < (intensity)) ? (1.0) : (intensity)))) ? (0.0) : ((((1.0) < (intensity)) ? (1.0) : (intensity))));
}

void Renderer::bakeLighting() {
    if (lightSources.empty() || !lightmapDirty) {
        return; 
    }
 
    if (Config::SHOW_BAKING_PROGRESS) {
        HWND hwnd = GetHWnd();
        SetWindowText(hwnd, _T("DoomSlayer - 正在烘焙光照..."));
    }
 
    for (int x = 0; x < 64; x++) {
        for (int y = 0; y < 64; y++) {
            std::fill(lightMap[x][y].begin(), lightMap[x][y].end(), 0.0);
        }
    }
 
    for (size_t lightIndex = 0; lightIndex < lightSources.size(); lightIndex++) {
        LightSource& light = lightSources[lightIndex];
        int lightX = light.x;
        int lightY = light.y;
        int resolution = Config::LIGHTMAP_RESOLUTION;
 
        int startX = (((0) > (lightX - static_cast<int>(light.radius) - 1)) ? (0) : (lightX - static_cast<int>(light.radius) - 1));
        int endX = (((64 - 1) < (lightX + static_cast<int>(light.radius) + 1)) ? (64 - 1) : (lightX + static_cast<int>(light.radius) + 1));
        int startY = (((0) > (lightY - static_cast<int>(light.radius) - 1)) ? (0) : (lightY - static_cast<int>(light.radius) - 1));
        int endY = (((64 - 1) < (lightY + static_cast<int>(light.radius) + 1)) ? (64 - 1) : (lightY + static_cast<int>(light.radius) + 1));
 
        for (int mapX = startX; mapX <= endX; mapX++) {
            for (int mapY = startY; mapY <= endY; mapY++) {
                if (worldMap[mapX][mapY] > 0) {
                    continue;
                }
 
                for (int lx = 0; lx < resolution; lx++) {
                    for (int ly = 0; ly < resolution; ly++) {
                        double localX = (lx + 0.5) / resolution;
                        double localY = (ly + 0.5) / resolution;
 
                        double intensity = calculateLightIntensity(mapX, mapY, localX, localY, lightX, lightY);
 
                        lightMap[mapX][mapY][ly * resolution + lx] += intensity;
 
                        if (lightMap[mapX][mapY][ly * resolution + lx] > 1.0) {
                            lightMap[mapX][mapY][ly * resolution + lx] = 1.0;
                        }
                    }
                }
            }
        }
    }
 
    lightmapDirty = false;
    if (Config::SHOW_BAKING_PROGRESS) {
        HWND hwnd = GetHWnd();
        SetWindowText(hwnd, _T("DoomSlayer"));
    }
}

COLORREF Renderer::applyBakedLighting(COLORREF baseColor, int mapX, int mapY, double localX, double localY) {
    if (!useBakedLighting || !lightEnabled || mapX < 0 || mapX >= 64 ||
        mapY < 0 || mapY >= 64) {
        return baseColor;
    }

    int resolution = Config::LIGHTMAP_RESOLUTION;
    localX = (((0.0) > ((((1.0) < (localX)) ? (1.0) : (localX)))) ? (0.0) : ((((1.0) < (localX)) ? (1.0) : (localX))));
    localY = (((0.0) > ((((1.0) < (localY)) ? (1.0) : (localY)))) ? (0.0) : ((((1.0) < (localY)) ? (1.0) : (localY))));
 
    double texX = localX * (resolution - 1);
    double texY = localY * (resolution - 1);
 
    int x0 = static_cast<int>(std::floor(texX));
    int y0 = static_cast<int>(std::floor(texY));
    int x1 = (((x0 + 1) < (resolution - 1)) ? (x0 + 1) : (resolution - 1));
    int y1 = (((y0 + 1) < (resolution - 1)) ? (y0 + 1) : (resolution - 1));
 
    x0 = (((0) > ((((resolution - 1) < (x0)) ? (resolution - 1) : (x0)))) ? (0) : ((((resolution - 1) < (x0)) ? (resolution - 1) : (x0))));
    y0 = (((0) > ((((resolution - 1) < (y0)) ? (resolution - 1) : (y0)))) ? (0) : ((((resolution - 1) < (y0)) ? (resolution - 1) : (y0))));

    double fracX = texX - x0;
    double fracY = texY - y0;
 
    double s00 = lightMap[mapX][mapY][y0 * resolution + x0];
    double s01 = lightMap[mapX][mapY][y1 * resolution + x0];
    double s10 = lightMap[mapX][mapY][y0 * resolution + x1];
    double s11 = lightMap[mapX][mapY][y1 * resolution + x1];
 
    double s0 = s00 * (1.0 - fracX) + s10 * fracX;
    double s1 = s01 * (1.0 - fracX) + s11 * fracX;
    double lightFactor = s0 * (1.0 - fracY) + s1 * fracY;
 
    double totalLightFactor = ambientLight + lightFactor * (1.0 - ambientLight);
    totalLightFactor = (((1.0) < (totalLightFactor)) ? (1.0) : (totalLightFactor));
 
    int baseR = GetRValue(baseColor);
    int baseG = GetGValue(baseColor);
    int baseB = GetBValue(baseColor);

    int r = static_cast<int>(baseR * totalLightFactor);
    int g = static_cast<int>(baseG * totalLightFactor);
    int b = static_cast<int>(baseB * totalLightFactor);
 
    r = (((0) > ((((255) < (r)) ? (255) : (r)))) ? (0) : ((((255) < (r)) ? (255) : (r))));
    g = (((0) > ((((255) < (g)) ? (255) : (g)))) ? (0) : ((((255) < (g)) ? (255) : (g))));
    b = (((0) > ((((255) < (b)) ? (255) : (b)))) ? (0) : ((((255) < (b)) ? (255) : (b))));

    return RGB(r, g, b);
}
 
int Renderer::addSprite(double x, double y, const std::vector<COLORREF>& texture,
    int texWidth, int texHeight, double scale) {
    Sprite sprite;
    sprite.x = x;
    sprite.y = y;
    sprite.texture = texture;
    sprite.textureWidth = texWidth;
    sprite.textureHeight = texHeight;
    sprite.scale = scale;
    sprite.visible = true;
    sprite.id = nextSpriteId++;

    sprites.push_back(sprite);
    return sprite.id;
}

void Renderer::removeSprite(int spriteId) {
    sprites.erase(std::remove_if(sprites.begin(), sprites.end(),
        [spriteId](const Sprite& s) { return s.id == spriteId; }), sprites.end());
}

void Renderer::updateSpritePosition(int spriteId, double x, double y) {
    for (auto& sprite : sprites) {
        if (sprite.id == spriteId) {
            sprite.x = x;
            sprite.y = y;
            break;
        }
    }
}

void Renderer::updateSpriteTexture(int spriteId, const std::vector<COLORREF>& texture) {
    for (auto& sprite : sprites) {
        if (sprite.id == spriteId) {
            sprite.texture = texture;
            break;
        }
    }
}

void Renderer::setSpriteVisible(int spriteId, bool visible) {
    for (auto& sprite : sprites) {
        if (sprite.id == spriteId) {
            sprite.visible = visible;
            break;
        }
    }
}

void Renderer::clearSprites() {
    sprites.clear();
}
 
int Renderer::addEnemySprite(double x, double y, const std::vector<COLORREF>& texture) {
    return addSprite(x, y, texture, Config::TEX_WIDTH, Config::TEX_HEIGHT, 1.0);
}

void Renderer::updateEnemySprite(int spriteId, double x, double y, const std::vector<COLORREF>& texture) {
    for (auto& sprite : sprites) {
        if (sprite.id == spriteId) {
            sprite.x = x;
            sprite.y = y;
            sprite.texture = texture;
            break;
        }
    }
}
 
void Renderer::renderSprite(const Sprite& sprite) {
    // 计算精灵相对于玩家的位置
    double spriteX = sprite.x - posX;
    double spriteY = sprite.y - posY;

    // 计算距离
    double distance = sqrt(spriteX * spriteX + spriteY * spriteY);
    if (distance < 0.01) return; // 避免除零

    // 使用逆转换矩阵将精灵坐标转换到相机空间
    double invDet = 1.0 / (planeX * dirY - dirX * planeY);
    double transformX = invDet * (dirY * spriteX - dirX * spriteY);
    double transformY = invDet * (-planeY * spriteX + planeX * spriteY);

    // 如果精灵在相机后面，不渲染
    if (transformY <= 0) return;

    // 计算精灵在屏幕上的x坐标
    int spriteScreenX = int((Config::SCREEN_WIDTH / 2) * (1 + transformX / transformY));

    // 计算精灵的大小
    int spriteHeight = abs(int(Config::SCREEN_HEIGHT / transformY)) * sprite.scale;
    int spriteWidth = spriteHeight; // 假设精灵是正方形

    // 计算绘制区域（不受屏幕边界限制的原始区域）
    int drawStartY = -spriteHeight / 2 + Config::SCREEN_HEIGHT / 2;
    int drawEndY = spriteHeight / 2 + Config::SCREEN_HEIGHT / 2;
    int originalDrawStartX = -spriteWidth / 2 + spriteScreenX;  // 保存原始起始X坐标
    int originalDrawEndX = spriteWidth / 2 + spriteScreenX;      // 保存原始结束X坐标

    // 计算实际渲染区域（受屏幕边界限制）
    int drawStartX = originalDrawStartX;
    int drawEndX = originalDrawEndX;

    // 限制绘制区域在屏幕范围内
    if (drawStartX < 0) drawStartX = 0;
    if (drawEndX >= Config::SCREEN_WIDTH) drawEndX = Config::SCREEN_WIDTH - 1;
    if (drawStartY < 0) drawStartY = 0;
    if (drawEndY >= Config::SCREEN_HEIGHT) drawEndY = Config::SCREEN_HEIGHT - 1;

    // 渲染精灵
    for (int stripe = drawStartX; stripe < drawEndX; stripe++) {
        // 【关键修复】基于原始绘制区域计算正确的纹理坐标
        int texX = int((stripe - originalDrawStartX) * sprite.textureWidth / spriteWidth);
        if (texX < 0) texX = 0;
        if (texX >= sprite.textureWidth) texX = sprite.textureWidth - 1;

        // 【关键修复：正确的深度测试】
        // 检查精灵是否比当前列的墙体更近
        if (stripe >= 0 && stripe < Config::SCREEN_WIDTH && transformY < zBuffer[stripe]) {
            for (int y = drawStartY; y < drawEndY; y++) {
                // 计算纹理的y坐标
                int texY = int((y - drawStartY) * sprite.textureHeight / spriteHeight);
                if (texY < 0) texY = 0;
                if (texY >= sprite.textureHeight) texY = sprite.textureHeight - 1;

                // 获取纹理颜色
                COLORREF color = sprite.texture[texY * sprite.textureWidth + texX];

                // 检查透明度（品红色为透明）
                if (color != RGB(255, 0, 255)) {
                    // 应用光照效果
                    if (lightEnabled) {
                        if (useBakedLighting) {
                            // 使用烘焙光照
                            int mapX = static_cast<int>(sprite.x);
                            int mapY = static_cast<int>(sprite.y);
                            if (mapX >= 0 && mapX < 64 && mapY >= 0 && mapY < 64) {
                                double localX = sprite.x - mapX;
                                double localY = sprite.y - mapY;
                                color = applyBakedLighting(color, mapX, mapY, localX, localY);
                            }
                        }
                        else {
                            // 使用实时光照
                            color = applyLighting(color, distance, sprite.x, sprite.y);
                        }
                    }

                    // 应用雾气效果
                    if (fogEnabled && fogDensity > 0 && distance > fogStartDistance) {
                        double normalizedDist = (distance - fogStartDistance) / (fogMaxDistance - fogStartDistance);
                        normalizedDist = normalizedDist > 1.0 ? 1.0 : normalizedDist;

                        double fogFactor = exp(-fogDensity * normalizedDist * 10);
                        fogFactor = fogFactor < 0.02 ? 0.02 : fogFactor;

                        int r = int(GetRValue(color) * fogFactor + GetRValue(fogColor) * (1 - fogFactor));
                        int g = int(GetGValue(color) * fogFactor + GetGValue(fogColor) * (1 - fogFactor));
                        int b = int(GetBValue(color) * fogFactor + GetBValue(fogColor) * (1 - fogFactor));

                        color = RGB(r, g, b);
                    }

                    // 【修复：直接设置像素，因为深度测试已经通过】
                    if (y >= 0 && y < Config::SCREEN_HEIGHT) {
                        screenBuffer[y * Config::SCREEN_WIDTH + stripe] = color;
                    }
                }
            }
        }
    }
}

void Renderer::renderSprites() {
    if (sprites.empty()) return;
 
    sortSpritesByDistance();
    for (const auto& sprite : sprites) {
        if (sprite.visible && !sprite.texture.empty()) {
            renderSprite(sprite);
        }
    }
}

bool Renderer::isSpriteFacingCamera(double spriteX, double spriteY) const {
    double dx = posX - spriteX;
    double dy = posY - spriteY;
 
    double cameraDirX = dirX;
    double cameraDirY = dirY;
 
    double dotProduct = dx * cameraDirX + dy * cameraDirY;

    return dotProduct > 0;
}

double Renderer::calculateSpriteDistance(double spriteX, double spriteY) const {
    double dx = spriteX - posX;
    double dy = spriteY - posY;
    return sqrt(dx * dx + dy * dy);
}

void Renderer::sortSpritesByDistance() {
    std::sort(sprites.begin(), sprites.end(), [this](const Sprite& a, const Sprite& b) {
        double distA = calculateSpriteDistance(a.x, a.y);
        double distB = calculateSpriteDistance(b.x, b.y);
        return distA > distB; 
        });
}
 
void Renderer::addEnemy(int x, int y, EnemyType type, double health, double range, double speed) {
    EnemyData enemyData;
    enemyData.x = x;
    enemyData.y = y;
    enemyData.type = type;
    enemyData.active = true;
 
    if (type == EnemyType::PINK_DEMON) {
        enemyData.health = (health > 0) ? health : 80.0;
        enemyData.range = (range > 0) ? range : 1.8;
        enemyData.speed = (speed > 0) ? speed : 4.0;
    }
    else if (type == EnemyType::BRAIN_DEMON) {
        enemyData.health = (health > 0) ? health : 100.0;
        enemyData.range = (range > 0) ? range : 8.0;
        enemyData.speed = (speed > 0) ? speed : 3.0;
    }

    enemies.push_back(std::move(enemyData));   
}

void Renderer::removeEnemy(int x, int y) {
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
        [x, y](const EnemyData& enemy) {
            return enemy.x == x && enemy.y == y;
        }), enemies.end());
}

void Renderer::clearEnemies() {
    for (auto& enemy : enemies) {
        if (enemy.spriteId != -1) {
            removeSprite(enemy.spriteId);
        }
    }
    enemies.clear();
    enemiesInitialized = false;
}

std::unique_ptr<Enemy> Renderer::createEnemyInstance(EnemyType type, double x, double y) {
    std::unique_ptr<Enemy> enemy;

    if (type == EnemyType::PINK_DEMON) {
        auto pinkDemon = std::make_unique<PinkDemon>();
        if (pinkDemon->initialize(x + 0.5, y + 0.5, playerRef)) {
            pinkDemon->setWorldMap(getWorldMap(), getMapWidth(), getMapHeight());
            enemy = std::move(pinkDemon);
        }
        else {
            std::cerr << "[Renderer] 粉红魔初始化失败" << std::endl;
        }
    }
    else if (type == EnemyType::BRAIN_DEMON) {
        auto brainDemon = std::make_unique<BrainDemon>();
        if (brainDemon->initialize(x + 0.5, y + 0.5, playerRef)) {
            brainDemon->setWorldMap(getWorldMap(), getMapWidth(), getMapHeight());
            brainDemon->setRenderer(this); 
            enemy = std::move(brainDemon);
        }
        else {
            std::cerr << "[Renderer] 巨脑魔初始化失败" << std::endl;
        }
    }

    return enemy;
}

void Renderer::initializeEnemies() {
    if (enemiesInitialized || !playerRef) return;

    for (auto& enemyData : enemies) {
        if (!enemyData.active) continue;
 
        enemyData.instance = createEnemyInstance(enemyData.type, enemyData.x, enemyData.y);

        if (enemyData.instance) {
            enemyData.instance->setHealth(enemyData.health);
            enemyData.instance->setAttackRange(enemyData.range);
            enemyData.instance->setMoveSpeed(enemyData.speed);
 
            if (soundManagerRef) {
                enemyData.instance->setSoundManager(soundManagerRef);
            }
            else {
                std::cerr << "[Renderer] 错误：音效管理器引用为空！敌人将无法播放音效" << std::endl;
            }
 
            std::vector<COLORREF> defaultTexture(Config::TEX_WIDTH * Config::TEX_HEIGHT);
            if (enemyData.type == EnemyType::PINK_DEMON) {
                std::fill(defaultTexture.begin(), defaultTexture.end(), RGB(255, 100, 150));
            }
            else if (enemyData.type == EnemyType::BRAIN_DEMON) {
                std::fill(defaultTexture.begin(), defaultTexture.end(), RGB(120, 80, 60));
            }

            enemyData.spriteId = addEnemySprite(
                enemyData.instance->getX(),
                enemyData.instance->getY(),
                defaultTexture
            );
        }
        else {
            std::cerr << "[Renderer] 创建敌人实例失败" << std::endl;
            enemyData.active = false;
        }
    }

    enemiesInitialized = true;
}

void Renderer::updateEnemies(double deltaTime) {
    if (!enemiesInitialized) {
        initializeEnemies();
    }
    if (!soundManagerRef) {
        std::cerr << "[Renderer] 警告：音效管理器引用为空！敌人音效将无法工作" << std::endl;
        return;
    }

    for (auto& enemyData : enemies) {
        if (!enemyData.active || !enemyData.instance) continue;
        try {
            enemyData.instance->update(deltaTime, *soundManagerRef);
        }
        catch (const std::exception& e) {
            std::cerr << "[Renderer] 敌人更新异常: " << e.what() << std::endl;
            continue;
        }
        catch (...) {
            std::cerr << "[Renderer] 敌人更新未知异常" << std::endl;
            continue;
        }
 
        if (enemyData.spriteId != -1) {
            std::vector<COLORREF> currentTexture;

            if (enemyData.type == EnemyType::PINK_DEMON) {
                auto* pinkDemon = static_cast<PinkDemon*>(enemyData.instance.get());
                currentTexture = pinkDemon->getCurrentTextureData();
            }
            else if (enemyData.type == EnemyType::BRAIN_DEMON) {
                auto* brainDemon = static_cast<BrainDemon*>(enemyData.instance.get());
                currentTexture = brainDemon->getCurrentTextureData();
            }
 
            if (currentTexture.empty()) {
                currentTexture.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
                if (enemyData.type == EnemyType::PINK_DEMON) {
                    std::fill(currentTexture.begin(), currentTexture.end(), RGB(255, 100, 150));
                }
                else {
                    std::fill(currentTexture.begin(), currentTexture.end(), RGB(120, 80, 60));
                }
            }
 
            updateEnemySprite(
                enemyData.spriteId,
                enemyData.instance->getX(),
                enemyData.instance->getY(),
                currentTexture
            );
        }
 
        if (!enemyData.instance->getIsAlive()) {
            if (enemyData.type == EnemyType::PINK_DEMON) {
                auto* pinkDemon = static_cast<PinkDemon*>(enemyData.instance.get());
                if (pinkDemon->getShouldDestroy()) {                     
                    enemyData.active = false;
                }
            }
            else if (enemyData.type == EnemyType::BRAIN_DEMON) {
                auto* brainDemon = static_cast<BrainDemon*>(enemyData.instance.get());
                if (brainDemon->getShouldDestroy()) {
                    enemyData.active = false;
                }
            }
        }
    }
    destroyInactiveEnemies();
}
 
void Renderer::destroyInactiveEnemies() {
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
        [this](EnemyData& enemy) {
            if (!enemy.active) {
                if (enemy.spriteId != -1) {
                    removeSprite(enemy.spriteId);
                }                 
                return true;
            }
            return false;
        }), enemies.end());
}

void Renderer::renderEnemies() {
    for (const auto& enemyData : enemies) {
        if (!enemyData.active || !enemyData.instance) continue;
        if (enemyData.type == EnemyType::BRAIN_DEMON) {
            auto* brainDemon = static_cast<BrainDemon*>(enemyData.instance.get());
            const auto& projectiles = brainDemon->getProjectiles();

            for (const auto& projectile : projectiles) {
                if (projectile.active && !projectile.textureData.empty()) {
                    // 这里简化处理，可以扩展为更复杂的弹药管理系统
                }
            }
        }
    }
}

std::vector<Enemy*> Renderer::getActiveEnemies() const {
    std::vector<Enemy*> activeEnemies;
    for (const auto& enemyData : enemies) {
        if (enemyData.active && enemyData.instance) {
            activeEnemies.push_back(enemyData.instance.get());
        }
    }
    return activeEnemies;
}

void Renderer::renderWeaponHUD(const std::vector<COLORREF>& weaponTexture, double bobOffset) {
    if (weaponTexture.empty()) return;
 
    int weaponScale = 10;
    int weaponWidth = Config::TEX_WIDTH * weaponScale;
    int weaponHeight = Config::TEX_HEIGHT * weaponScale;
 
    int startX = (Config::SCREEN_WIDTH - weaponWidth) / 2;
    int startY = Config::SCREEN_HEIGHT - weaponHeight + 20;
 
    for (int y = 0; y < weaponHeight; y++) {
        for (int x = 0; x < weaponWidth; x++) {
            int screenX = startX + x;
            int screenY = startY + y;
 
            if (screenX < 0 || screenX >= Config::SCREEN_WIDTH ||
                screenY < 0 || screenY >= Config::SCREEN_HEIGHT) {
                continue;
            }
 
            int texX = x / weaponScale;
            int texY = y / weaponScale;
 
            if (texX >= Config::TEX_WIDTH) texX = Config::TEX_WIDTH - 1;
            if (texY >= Config::TEX_HEIGHT) texY = Config::TEX_HEIGHT - 1;

            COLORREF color = weaponTexture[texY * Config::TEX_WIDTH + texX];
 
            if (color != RGB(255, 0, 255)) {
                screenBuffer[screenY * Config::SCREEN_WIDTH + screenX] = color;
            }
        }
    }
}
