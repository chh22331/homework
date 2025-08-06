// main.cpp - DoomSlayer游戏主程序
// 负责游戏主循环、状态管理、系统初始化等核心功能

#include "Render.h"
#include "Input.h"
#include "Timer.h"
#include "config.h"
#include "MainMenu.h"
#include "MaterialEditor.h"
#include "LevelEditor.h"
#include "SoundManager.h"
#include "Player.h"   
#include <iostream>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>
#include <memory>
#include <thread> 
#include <chrono>

// 游戏结束状态枚举
enum class GameOverState {
    PLAYING,    // 正在游戏
    VICTORY,    // 胜利
    DEATH       // 死亡
};

/**
 * 加载关卡文件并同步玩家数据
 * @param levelName 关卡名称
 * @param renderer 渲染器引用
 * @param player 玩家对象引用
 * @return 是否加载成功
 */
bool loadLevelFile(const std::string& levelName, Renderer& renderer, Player& player) {
    bool success = renderer.loadLevelFile(levelName);

    if (success) {
        // 同步玩家位置和地图数据
        double playerX = renderer.getPlayerX();
        double playerY = renderer.getPlayerY();
        player.setPosition(playerX, playerY);
        player.setWorldMap(renderer.getWorldMap(), renderer.getMapWidth(), renderer.getMapHeight());
    }
    else {
        std::cerr << "[Main] 错误: 关卡加载失败 - " << levelName << std::endl;
    }

    return success;
}

/**
 * 创建测试关卡用于演示
 */
void createTestLevel(int* map, Player& player) {
    // 初始化空地图
    for (int x = 0; x < 64; x++) {
        for (int y = 0; y < 64; y++) {
            map[x * 64 + y] = 0;
        }
    }

    // 创建边界墙体
    for (int x = 0; x < 16; x++) {
        map[x * 64 + 0] = 1;   // 左墙
        map[x * 64 + 15] = 2;  // 右墙
    }
    for (int y = 0; y < 16; y++) {
        map[0 * 64 + y] = 3;   // 上墙
        map[15 * 64 + y] = 4;  // 下墙
    }

    // 创建房间结构
    for (int x = 7; x <= 9; x++) {
        for (int y = 7; y <= 9; y++) {
            if (x == 7 || x == 9 || y == 7 || y == 9) {
                map[x * 64 + y] = 5;
            }
        }
    }

    // 创建入口和出口
    map[8 * 64 + 7] = 0;
    map[8 * 64 + 6] = 0;
    map[8 * 64 + 10] = 0;

    // 放置装饰物体
    map[3 * 64 + 3] = 6;
    map[3 * 64 + 12] = 6;
    map[12 * 64 + 3] = 6;
    map[12 * 64 + 12] = 6;

    // 创建障碍物
    for (int x = 3; x <= 12; x++) {
        map[x * 64 + 6] = 7;
        map[x * 64 + 10] = 7;
    }

    player.setWorldMap(map, 64, 64);
}

/**
 * 绘制进度条UI组件
 */
void drawProgressBar(int x, int y, int width, int height, float progress, 
                    COLORREF bgColor, COLORREF fillColor, COLORREF borderColor) {
    setfillcolor(bgColor);
    solidrectangle(x, y, x + width, y + height);

    int fillWidth = (int)(width * progress);
    if (fillWidth > 0) {
        setfillcolor(fillColor);
        solidrectangle(x, y, x + fillWidth, y + height);
    }

    setlinecolor(borderColor);
    rectangle(x, y, x + width, y + height);
}

/**
 * 绘制带图标的文本
 */
void drawIconText(int x, int y, const TCHAR* icon, const TCHAR* text, 
                 COLORREF iconColor, COLORREF textColor) {
    setbkmode(TRANSPARENT);

    settextcolor(iconColor);
    settextstyle(20, 0, _T("微软雅黑"));
    outtextxy(x, y, icon);

    settextcolor(textColor);
    settextstyle(16, 0, _T("微软雅黑"));
    outtextxy(x + 25, y + 2, text);
}

/**
 * 获取存活敌人数量
 */
int getEnemyCount(const Renderer& renderer) {
    const auto& enemies = renderer.getEnemies();
    int count = 0;

    for (const auto& enemy : enemies) {
        if (enemy.active && enemy.instance && enemy.instance->getIsAlive()) {
            count++;
        }
    }

    return count;
}

/**
 * 绘制游戏HUD界面
 */
void drawGameHUD(const Timer& timer, const Player& player, const Renderer& renderer) {
    // 绘制HUD背景区域
    setfillcolor(RGB(0, 0, 0));
    setfillstyle(BS_SOLID);

    // 顶部信息栏背景
    for (int y = 0; y < 80; y += 2) {
        if (y % 4 == 0) {
            setlinecolor(RGB(20, 20, 20));
            line(0, y, Config::SCREEN_WIDTH, y);
        }
    }

    // 底部操作提示栏背景
    int bottomBarHeight = 60;
    int bottomBarY = Config::SCREEN_HEIGHT - bottomBarHeight;
    for (int y = bottomBarY; y < Config::SCREEN_HEIGHT; y += 2) {
        if (y % 4 == 0) {
            setlinecolor(RGB(20, 20, 20));
            line(0, y, Config::SCREEN_WIDTH, y);
        }
    }

    // === 顶部信息显示 ===
    int topMargin = 10;
    int leftMargin = 15;
    int spacing = 180;

    // 生命值显示
    TCHAR healthText[64];
    _stprintf_s(healthText, _T("%.0f/%.0f"), player.getHealth(), player.getMaxHealth());
    drawIconText(leftMargin, topMargin, _T("♥"), healthText, RGB(255, 80, 80), RGB(255, 255, 255));

    float healthPercent = player.getHealth() / player.getMaxHealth();
    COLORREF healthBarColor = healthPercent > 0.6f ? RGB(80, 255, 80) :
        healthPercent > 0.3f ? RGB(255, 255, 80) : RGB(255, 80, 80);
    drawProgressBar(leftMargin, topMargin + 25, 150, 12, healthPercent,
        RGB(40, 40, 40), healthBarColor, RGB(120, 120, 120));

    // 弹药显示
    TCHAR ammoText[64];
    _stprintf_s(ammoText, _T("%d/%d"), player.getAmmo(), player.getMaxAmmo());
    drawIconText(leftMargin + spacing, topMargin, _T("⚡"), ammoText, RGB(255, 255, 80), RGB(255, 255, 255));

    float ammoPercent = (float)player.getAmmo() / player.getMaxAmmo();
    COLORREF ammoBarColor = ammoPercent > 0.3f ? RGB(80, 200, 255) : RGB(255, 100, 100);
    drawProgressBar(leftMargin + spacing, topMargin + 25, 150, 12, ammoPercent,
        RGB(40, 40, 40), ammoBarColor, RGB(120, 120, 120));

    // 敌人数量显示
    int enemyCount = getEnemyCount(renderer);
    TCHAR enemyText[64];
    _stprintf_s(enemyText, _T("剩余: %d"), enemyCount);
    drawIconText(leftMargin + spacing * 2, topMargin, _T("☠"), enemyText, RGB(255, 100, 100), RGB(255, 255, 255));

    // FPS显示
    TCHAR fpsText[32];
    _stprintf_s(fpsText, _T("FPS: %d"), timer.getFPS());
    settextcolor(RGB(200, 200, 200));
    settextstyle(14, 0, _T("微软雅黑"));
    setbkmode(TRANSPARENT);
    int fpsWidth = textwidth(fpsText);
    outtextxy(Config::SCREEN_WIDTH - fpsWidth - 15, 10, fpsText);

    // 位置信息（调试用）
    TCHAR posText[64];
    _stprintf_s(posText, _T("位置: (%.1f, %.1f)"), player.getX(), player.getY());
    settextcolor(RGB(150, 150, 150));
    settextstyle(12, 0, _T("微软雅黑"));
    int posWidth = textwidth(posText);
    outtextxy(Config::SCREEN_WIDTH - posWidth - 15, 30, posText);

    // === 底部操作提示 ===
    settextcolor(RGB(200, 200, 200));
    settextstyle(16, 0, _T("微软雅黑"));
    setbkmode(TRANSPARENT);

    TCHAR moveHint[128];
    _stprintf_s(moveHint, _T("移动: %c%c%c%c"),
        Config::KEY_MOVE_FORWARD, Config::KEY_MOVE_LEFT,
        Config::KEY_MOVE_BACKWARD, Config::KEY_MOVE_RIGHT);
    outtextxy(leftMargin, bottomBarY + 10, moveHint);

    drawIconText(leftMargin, bottomBarY + 30, _T("🔫"), _T("鼠标左键: 射击"),
        RGB(255, 200, 100), RGB(200, 200, 200));

    drawIconText(leftMargin + 200, bottomBarY + 30, _T("⚠"), _T("ESC: 返回主菜单"),
        RGB(255, 150, 150), RGB(200, 200, 200));

    // === 状态警告 ===
    // 装弹提示
    if (player.isPlayerReloading()) {
        settextcolor(RGB(255, 255, 100));
        settextstyle(18, 0, _T("微软雅黑"));
        TCHAR reloadText[] = _T("装弹中...");
        int reloadWidth = textwidth(reloadText);
        outtextxy((Config::SCREEN_WIDTH - reloadWidth) / 2, Config::SCREEN_HEIGHT / 2 + 100, reloadText);
    }

    // 低生命值警告
    if (player.getHealth() <= player.getMaxHealth() * 0.2f) {
        static double warningTimer = 0;
        warningTimer += 0.1;
        int alpha = (int)(128 + 127 * sin(warningTimer));

        settextcolor(RGB(255, alpha, alpha));
        settextstyle(24, 0, _T("微软雅黑"));
        TCHAR warningText[] = _T("生命值过低！");
        int warningWidth = textwidth(warningText);
        outtextxy((Config::SCREEN_WIDTH - warningWidth) / 2, Config::SCREEN_HEIGHT / 2 + 150, warningText);
    }

    // 弹药不足警告
    if (player.getAmmo() <= 5) {
        static double ammoWarningTimer = 0;
        ammoWarningTimer += 0.08;
        int alpha = (int)(100 + 100 * sin(ammoWarningTimer));

        settextcolor(RGB(255, 255, alpha));
        settextstyle(20, 0, _T("微软雅黑"));
        TCHAR ammoWarningText[] = _T("弹药不足！");
        int ammoWarningWidth = textwidth(ammoWarningText);
        outtextxy((Config::SCREEN_WIDTH - ammoWarningWidth) / 2, Config::SCREEN_HEIGHT / 2 + 180, ammoWarningText);
    }
}

/**
 * 绘制艺术字效果
 */
void drawArtText(const TCHAR* text, int x, int y, COLORREF color, int shadowOffset = 3) {
    // 绘制阴影
    settextcolor(BLACK);
    outtextxy(x + shadowOffset, y + shadowOffset, text);

    // 绘制边框
    settextcolor(RGB(50, 50, 50));
    for (int dx = -1; dx <= 1; dx++) {
        for (int dy = -1; dy <= 1; dy++) {
            if (dx != 0 || dy != 0) {
                outtextxy(x + dx, y + dy, text);
            }
        }
    }

    // 绘制主文本
    settextcolor(color);
    outtextxy(x, y, text);
}

/**
 * 绘制胜利界面
 */
void drawVictoryScreen(const Input& input) {
    // 半透明背景
    setfillcolor(RGB(0, 0, 0));
    setfillstyle(BS_SOLID);
    for (int y = 0; y < Config::SCREEN_HEIGHT; y += 4) {
        if (y % 8 == 0) {
            solidrectangle(0, y, Config::SCREEN_WIDTH, y + 2);
        }
    }

    settextstyle(48, 0, _T("宋体"));
    setbkmode(TRANSPARENT);

    // 胜利标题动画效果
    TCHAR victoryTitle[] = _T("★ 胜利 ★");
    int titleWidth = textwidth(victoryTitle);
    int titleX = (Config::SCREEN_WIDTH - titleWidth) / 2;
    int titleY = Config::SCREEN_HEIGHT / 2 - 100;

    static double flashTimer = 0;
    flashTimer += 0.1;
    int alpha = (int)(128 + 127 * sin(flashTimer));
    COLORREF flashColor = RGB(255, 255 - alpha / 2, 0);

    drawArtText(victoryTitle, titleX, titleY, flashColor, 5);

    // 胜利信息
    settextstyle(24, 0, _T("宋体"));
    TCHAR victoryMsg[] = _T("你消灭了所有敌人！");
    int msgWidth = textwidth(victoryMsg);
    int msgX = (Config::SCREEN_WIDTH - msgWidth) / 2;
    int msgY = titleY + 80;

    drawArtText(victoryMsg, msgX, msgY, RGB(255, 255, 255), 2);

    // ESC提示
    TCHAR escMsg[] = _T("按 ESC 返回主菜单");
    int escWidth = textwidth(escMsg);
    int escX = (Config::SCREEN_WIDTH - escWidth) / 2;
    int escY = msgY + 60;

    // 创建按键提示的闪烁效果
    int keyAlpha = (int)(128 + 127 * sin(flashTimer * 2));
    drawArtText(escMsg, escX, escY, RGB(keyAlpha, 255, keyAlpha), 2);
}

/**
 * 绘制死亡界面
 */
void drawDeathScreen(const Input& input) {
    // 半透明红色背景
    setfillcolor(RGB(80, 0, 0));
    setfillstyle(BS_SOLID);
    for (int y = 0; y < Config::SCREEN_HEIGHT; y += 3) {
        if (y % 6 == 0) {
            solidrectangle(0, y, Config::SCREEN_WIDTH, y + 2);
        }
    }

    settextstyle(48, 0, _T("宋体"));
    setbkmode(TRANSPARENT);

    // 死亡标题动画效果
    TCHAR deathTitle[] = _T("☠ 你死了 ☠");
    int titleWidth = textwidth(deathTitle);
    int titleX = (Config::SCREEN_WIDTH - titleWidth) / 2;
    int titleY = Config::SCREEN_HEIGHT / 2 - 100;

    // 创建脉动效果
    static double pulseTimer = 0;
    pulseTimer += 0.08;
    int pulse = (int)(50 + 50 * sin(pulseTimer));
    COLORREF deathColor = RGB(255, pulse, pulse);

    drawArtText(deathTitle, titleX, titleY, deathColor, 5);

    // 设置较小字体显示选项
    settextstyle(24, 0, _T("宋体"));

    // 重新开始提示
    TCHAR restartMsg[] = _T("按 R 重新开始");
    int restartWidth = textwidth(restartMsg);
    int restartX = (Config::SCREEN_WIDTH - restartWidth) / 2;
    int restartY = titleY + 80;

    // 创建按键闪烁效果
    static double blinkTimer = 0;
    blinkTimer += 0.15;
    int blink = (int)(128 + 127 * sin(blinkTimer));

    drawArtText(restartMsg, restartX, restartY, RGB(255, 255, blink), 2);

    // ESC提示
    TCHAR escMsg[] = _T("按 ESC 返回主菜单");
    int escWidth = textwidth(escMsg);
    int escX = (Config::SCREEN_WIDTH - escWidth) / 2;
    int escY = restartY + 50;

    drawArtText(escMsg, escX, escY, RGB(200, 200, 200), 2);
}

/**
 * 检查游戏结束状态
 */
GameOverState checkGameState(const Player& player, const Renderer& renderer) {
    if (!player.getIsAlive()) {
        return GameOverState::DEATH;
    }

    const auto& enemies = renderer.getEnemies();
    bool hasAliveEnemies = false;

    for (const auto& enemy : enemies) {
        if (enemy.active && enemy.instance && enemy.instance->getIsAlive()) {
            hasAliveEnemies = true;
            break;
        }
    }

    if (!hasAliveEnemies && !enemies.empty()) {
        return GameOverState::VICTORY;
    }

    return GameOverState::PLAYING;
}

/**
 * 重新加载当前关卡
 */
bool reloadCurrentLevel(const std::string& levelName, Renderer& renderer, Player& player) {
    renderer.clearEnemies();
    player.reset();

    bool levelLoaded = false;

    if (!levelName.empty()) {
        levelLoaded = loadLevelFile(levelName, renderer, player);
    }

    if (!levelLoaded) {
        // 创建默认测试关卡
        auto testMap = std::make_unique<int[]>(64 * 64);
        createTestLevel(testMap.get(), player);
        renderer.setMap(testMap.get());

        // 添加测试敌人
        renderer.addEnemy(10, 10, EnemyType::PINK_DEMON, 80.0, 2.0, 3.0);
        renderer.addEnemy(12, 8, EnemyType::BRAIN_DEMON, 100.0, 8.0, 2.0);

        // 设置玩家初始状态
        player.setPosition(8.0, 12.0);
        player.setDirection(0.0, -1.0);

        // 配置光照系统
        renderer.setLightEnabled(true);
        renderer.setUseBakedLighting(true);

        renderer.clearLightSources();
        renderer.addLightSource(8, 8, 0.5, 0.5, RGB(255, 220, 180), 1.0, 8.0, 1.5);
        renderer.addLightSource(3, 3, 0.5, 0.5, RGB(100, 150, 255), 0.8, 6.0, 1.5);
        renderer.addLightSource(12, 12, 0.5, 0.5, RGB(255, 150, 100), 0.8, 6.0, 1.5);

        levelLoaded = true;
    }
    return levelLoaded;
}

/**
 * 游戏主循环函数
 */
void runGame(Renderer& renderer, Input& input, Timer& timer, const std::string& levelName, SoundManager& soundManager) {
    // 初始化玩家
    Player player;
    if (!player.initialize(8.0, 12.0, 0.0, -1.0)) {
        std::cerr << "[Main] 错误: 玩家初始化失败!" << std::endl;
        return;
    }

    // 建立系统间引用关系
    renderer.setSoundManager(&soundManager);
    renderer.setPlayerReference(&player);
    player.setRenderer(&renderer);
    player.setSoundManager(&soundManager);

    // 加载关卡
    bool levelLoaded = reloadCurrentLevel(levelName, renderer, player);
    if (!levelLoaded) {
        std::cerr << "[Main] 错误: 关卡加载失败!" << std::endl;
        return;
    }

    soundManager.onGameStart();

    // 游戏状态
    GameOverState gameState = GameOverState::PLAYING;
    bool gameJustStarted = true;

    // 游戏主循环
    bool running = true;
    while (running) {
        timer.update();
        input.update();

        if (input.isKeyDown(Config::KEY_EXIT)) {
            running = false;
            continue;
        }

        switch (gameState) {
        case GameOverState::PLAYING:
        {
            // 确保游戏BGM正常播放
            if (gameJustStarted) {
                if (!soundManager.isBGMActive() || soundManager.getCurrentBGM() != SoundType::BGM_GAME) {
                    soundManager.onGameStart();
                }
                gameJustStarted = false;
            }

            // 游戏逻辑更新
            player.update(timer.getDeltaTime(), input, soundManager);

            renderer.setPlayerPosition(player.getX(), player.getY());
            renderer.setPlayerDirection(player.getDirX(), player.getDirY());
            renderer.update(timer.getDeltaTime());

            // 检查游戏状态变化
            GameOverState newGameState = checkGameState(player, renderer);
            if (newGameState != gameState) {
                if (newGameState == GameOverState::VICTORY) {
                    soundManager.onGameEnd(true);
                }
                else if (newGameState == GameOverState::DEATH) {
                    soundManager.onGameEnd(false);
                }
            }
            gameState = newGameState;
            break;
        }

        case GameOverState::VICTORY:
            if (input.isKeyPressed(Config::KEY_EXIT)) {
                running = false;
            }
            break;

        case GameOverState::DEATH:
            if (input.isKeyPressed('R')) {
                if (reloadCurrentLevel(levelName, renderer, player)) {
                    soundManager.onGameRestart();
                    gameState = GameOverState::PLAYING;
                    gameJustStarted = true;
                }
                else {
                    std::cerr << "[Main] 错误: 关卡重新加载失败" << std::endl;
                }
            }
            else if (input.isKeyPressed(Config::KEY_EXIT)) {
                running = false;
            }
            break;
        }

        // 渲染
        renderer.render();

        switch (gameState) {
        case GameOverState::PLAYING:
            drawGameHUD(timer, player, renderer);
            if (input.isKeyDown(VK_F1)) {
                player.renderDebugInfo();
            }
            break;

        case GameOverState::VICTORY:
            drawVictoryScreen(input);
            break;

        case GameOverState::DEATH:
            drawDeathScreen(input);
            break;
        }

        if (!renderer.isVSyncEnabled()) {
            timer.limitFrameRate();
        }

        FlushBatchDraw();
    }

    soundManager.stopBGM();
}

/**
 * 程序入口点
 */
int main() {
    // 系统初始化
    initgraph(Config::SCREEN_WIDTH, Config::SCREEN_HEIGHT);

    // 初始化音效系统
    auto soundManager = std::make_unique<SoundManager>();
    if (!soundManager->initialize()) {
        std::cerr << "[Main] 警告: 音效系统初始化失败，将以静音模式运行" << std::endl;
        soundManager->setEnabled(false);
    }

    // 检查窗口句柄
    HWND hwnd = GetHWnd();
    if (hwnd == NULL) {
        std::cerr << "[Main] 错误: 窗口句柄无效!" << std::endl;
    }

    // 初始化渲染器
    auto renderer = std::make_unique<Renderer>();
    if (!renderer->initialize()) {
        std::cerr << "[Main] 错误: 渲染器初始化失败!" << std::endl;
        return 1;
    }

    // 初始化输入系统
    Input input;
    input.setMouseSensitivity(Config::DEFAULT_MOUSE_SENSITIVITY);
    input.showCursor(true);
    input.setCenterMouse(false);

    // 初始化计时器
    Timer timer;
    timer.setFixedTimeStep(Config::FIXED_TIME_STEP);
    timer.setMaxFPS(Config::MAX_FPS);

    // 初始化各个模块
    auto mainMenu = std::make_unique<MainMenu>();
    if (!mainMenu->initialize()) {
        std::cerr << "[Main] 错误: 主菜单初始化失败!" << std::endl;
        return 1;
    }

    auto materialEditor = std::make_unique<MaterialEditor>();
    if (!materialEditor->initialize()) {
        std::cerr << "[Main] 错误: 素材编辑器初始化失败!" << std::endl;
        return 1;
    }

    auto levelEditor = std::make_unique<LevelEditor>();
    if (!levelEditor->initialize()) {
        std::cerr << "[Main] 错误: 关卡编辑器初始化失败!" << std::endl;
        return 1;
    }

    // 配置渲染设置
    renderer->setVSync(Config::VSYNC_ENABLED);
    BeginBatchDraw();

    // 播放主菜单音乐
    soundManager->playBGM(SoundType::BGM_MAIN_MENU);

    // 主状态循环
    GameState currentState = GameState::MAIN_MENU;
    bool running = true;

    while (running) {
        input.update();
        GameState newState = currentState;

        switch (currentState) {
        case GameState::MAIN_MENU:
        {
            // 确保主菜单BGM播放
            if (!soundManager->isBGMActive() || soundManager->getCurrentBGM() != SoundType::BGM_MAIN_MENU) {
                soundManager->stopBGM();
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                soundManager->playBGM(SoundType::BGM_MAIN_MENU);
            }

            newState = mainMenu->update(input);
            mainMenu->render();

            if (input.isMouseLeftPressed()) {
                soundManager->playSound(SoundType::SFX_BUTTON_CLICK);
            }
            break;
        }

        case GameState::LEVEL_SELECTION:
        {
            newState = mainMenu->update(input);
            mainMenu->render();

            if (newState == GameState::PLAYING_GAME) {
                input.resetMouseButtons();
                input.showCursor(false);
                input.setCenterMouse(true);
            }
            break;
        }

        case GameState::PLAYING_GAME:
        {
            runGame(*renderer, input, timer, mainMenu->getSelectedLevelName(), *soundManager);

            newState = GameState::MAIN_MENU;

            input.showCursor(true);
            input.setCenterMouse(false);
            input.update();
            break;
        }

        case GameState::EDITING_MATERIAL:
        {
            static bool editorModeEntered = false;
            if (!editorModeEntered) {
                soundManager->stopAllSounds();
                editorModeEntered = true;
            }

            if (!materialEditor->isActive()) {
                materialEditor->setActive(true);
            }

            materialEditor->update(input);
            materialEditor->render();

            if (!materialEditor->isActive()) {
                editorModeEntered = false;
                newState = GameState::MAIN_MENU;
                input.showCursor(true);
                input.setCenterMouse(false);
                input.update();
            }
            break;
        }

        case GameState::EDITING_LEVEL:
        {
            static bool levelEditorModeEntered = false;
            if (!levelEditorModeEntered) {
                soundManager->stopAllSounds();
                levelEditorModeEntered = true;
            }

            if (!levelEditor->isActive()) {
                levelEditor->setActive(true);
            }

            levelEditor->update(input);
            levelEditor->render();

            if (!levelEditor->isActive()) {
                levelEditorModeEntered = false;
                newState = GameState::MAIN_MENU;
                input.showCursor(true);
                input.setCenterMouse(false);
                input.update();
            }
            break;
        }
        }

        // 处理状态转换
        if (newState != currentState) {
            switch (newState) {
            case GameState::EDITING_MATERIAL:
            case GameState::EDITING_LEVEL:
                input.resetMouseButtons();
                break;

            case GameState::MAIN_MENU:
                if (currentState == GameState::PLAYING_GAME ||
                    currentState == GameState::EDITING_MATERIAL ||
                    currentState == GameState::EDITING_LEVEL) {
                    input.resetInputState();
                }
                break;

            case GameState::PLAYING_GAME:
                input.resetMouseButtons();
                break;
            }
        }

        currentState = newState;
        FlushBatchDraw();
    }

    // 程序清理
    soundManager->stopAllSounds();
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    EndBatchDraw();
    soundManager->cleanup();
    soundManager.reset();

    closegraph();
    return 0;
}