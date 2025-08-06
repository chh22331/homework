/**
 * @file LevelEditor.h
 * @brief 关卡编辑器系统
 * @details 提供完整的关卡设计和编辑功能，支持地图绘制、敌人放置、光源设置、
 *          材质编辑等特性。用于创建和修改游戏关卡文件。
 */

#pragma once
#ifndef LEVEL_EDITOR_H
#define LEVEL_EDITOR_H

#include <easyx.h>
#include <string>
#include <vector>
#include <map>
#include <filesystem>
#include "Input.h"

/**
 * @class LevelEditor
 * @brief 关卡编辑器管理器
 * @details 提供完整的关卡编辑功能和用户界面
 */
class LevelEditor {
private:
    //========================================================================
    // 编辑器基础设置
    //========================================================================
    
    /** @brief 地图尺寸 */
    int mapWidth;
    int mapHeight;
    
    /** @brief 最大地图尺寸限制 */
    const int maxMapSize = 64;
    
    /** @brief 每个地图格子的显示尺寸 */
    int cellSize = 10;
    
    /** @brief 编辑区域尺寸 */
    int editorWidth;
    int editorHeight;
    
    /** @brief 材质面板宽度 */
    int panelWidth;

    //========================================================================
    // 地图数据
    //========================================================================
    
    /** @brief 世界地图数据 (0=空地，正数=墙的材质ID) */
    std::vector<std::vector<int>> worldMap;

    //========================================================================
    // 游戏对象结构定义
    //========================================================================
    
    /**
     * @struct Wall
     * @brief 墙体结构（已废弃，保留用于兼容性）
     */
    struct Wall {
        int x, y;            /**< 位置 */
        int rotation;        /**< 旋转角度(0=东, 90=南, 180=西, 270=北) */
        std::string texture; /**< 纹理名称 */
    };

    /**
     * @struct Pillar
     * @brief 柱体结构（替代墙体）
     */
    struct Pillar {
        int x, y;            /**< 位置 */
        std::string texture; /**< 纹理名称（四面使用同样材质） */
    };

    /**
     * @struct Light
     * @brief 光源结构
     */
    struct Light {
        int x, y;           /**< 位置 */
        COLORREF color;     /**< 光源颜色 */
        double intensity;   /**< 光源强度 */
        double radius;      /**< 光源半径 */
    };

    /**
     * @struct CeilingFloor
     * @brief 天花板和地板结构
     */
    struct CeilingFloor {
        std::string texture; /**< 纹理名称 */
        bool isEnabled;      /**< 是否启用 */
    };

    /**
     * @enum EnemyType
     * @brief 敌人类型枚举
     */
    enum class EnemyType {
        PINK_DEMON,    /**< 粉红魔 */
        BRAIN_DEMON    /**< 巨脑魔 */
    };

    /**
     * @struct Enemy
     * @brief 敌人结构
     */
    struct Enemy {
        int x, y;           /**< 位置 */
        EnemyType type;     /**< 敌人类型 */
        double health;      /**< 生命值（可选，使用默认值） */
        double range;       /**< 攻击范围（可选，使用默认值） */
        double speed;       /**< 移动速度（可选，使用默认值） */
    };

    //========================================================================
    // 游戏对象数据
    //========================================================================
    
    /** @brief 柱体列表 */
    std::vector<Pillar> pillars;
    
    /** @brief 光源列表 */
    std::vector<Light> lights;
    
    /** @brief 敌人列表 */
    std::vector<Enemy> enemies;
    
    /** @brief 天花板材质 */
    CeilingFloor ceiling;
    
    /** @brief 地板材质 */
    CeilingFloor floor;

    //========================================================================
    // 出生点设置
    //========================================================================
    
    /** @brief 出生点坐标 */
    int spawnX, spawnY;
    
    /** @brief 出生点旋转角度 */
    int spawnRotation;
    
    /** @brief 是否设置了出生点 */
    bool hasSpawnPoint;

    //========================================================================
    // 材质系统
    //========================================================================
    
    /** @brief 材质名称列表 */
    std::vector<std::string> textureNames;
    
    /** @brief 材质缓存 */
    std::map<std::string, IMAGE*> textureCache;
    
    /** @brief 当前选中的材质索引 */
    int selectedTextureIndex;

    //========================================================================
    // 编辑器模式枚举
    //========================================================================
    
    /**
     * @enum EditorMode
     * @brief 编辑器操作模式
     */
    enum EditorMode {
        MODE_PILLAR,    /**< 柱体模式（替代墙体模式） */
        MODE_LIGHT,     /**< 光源模式 */
        MODE_SPAWN,     /**< 出生点模式 */
        MODE_ENEMY,     /**< 敌人模式 */
        MODE_SELECT,    /**< 选择模式 */
        MODE_DELETE     /**< 删除模式 */
    };

    /** @brief 当前编辑模式 */
    EditorMode currentMode;

    //========================================================================
    // 选择和拖拽状态
    //========================================================================
    
    /** @brief 选中的柱体索引 */
    int selectedPillarIndex;
    
    /** @brief 选中的光源索引 */
    int selectedLightIndex;
    
    /** @brief 选中的敌人索引 */
    int selectedEnemyIndex;
    
    /** @brief 是否正在拖拽 */
    bool isDragging;
    
    /** @brief 拖拽起始位置 */
    int dragStartX, dragStartY;
    
    /** @brief 拖拽偏移 */
    int dragOffsetX, dragOffsetY;

    bool isDraggingObject;
    int dragStartGridX;
    int dragStartGridY;
    int originalObjectX;
    int originalObjectY;

    //========================================================================
    // UI状态控制
    //========================================================================
    
    /** @brief 天花板材质选择模式 */
    bool ceilingMaterialMode;
    
    /** @brief 地板材质选择模式 */
    bool floorMaterialMode;
    
    /** @brief 是否显示新建地图对话框 */
    bool showingNewMapDialog;

    /** @brief 滚动偏移 */
    int scrollOffset;
    
    /** @brief 是否显示帮助 */
    bool showHelp;

    //========================================================================
    // 文件管理对话框
    //========================================================================
    
    /** @brief 是否显示保存对话框 */
    bool showingSaveDialog;
    
    /** @brief 是否显示加载对话框 */
    bool showingLoadDialog;
    
    /** @brief 是否显示文件浏览器 */
    bool showingFileBrowser;
    
    /** @brief 文件名输入缓冲区 */
    char filenameBuffer[256];
    
    /** @brief 文件列表 */
    std::vector<std::string> fileList;
    
    /** @brief 选中的文件索引 */
    int selectedFileIndex;
    
    /** @brief 文件列表滚动偏移 */
    int fileListOffset;
    
    /** @brief 最大可见文件数量 */
    int maxVisibleFiles;

    //========================================================================
    // 编辑器状态
    //========================================================================
    
    /** @brief 编辑器是否处于活动状态 */
    bool active;
    
    /** @brief 最后加载的关卡名 */
    std::string loadedLevelName;

    //========================================================================
    // 视图控制
    //========================================================================
    
    /** @brief 当前鼠标坐标（用于悬停检测） */
    int hoverMouseX = 0;
    int hoverMouseY = 0;

    /** @brief 地图偏移（用于平移视图） */
    int mapOffsetX = 0;
    int mapOffsetY = 0;
    
    /** @brief 鼠标中键拖动相关 */
    bool isMiddleMouseDragging = false;
    int middleDragStartX = 0;
    int middleDragStartY = 0;

    //========================================================================
    // 敌人编辑
    //========================================================================
    
    /** @brief 当前选择的敌人类型 */
    EnemyType selectedEnemyType;

    //========================================================================
    // 新建地图对话框
    //========================================================================
    
    /** @brief 新地图尺寸 */
    int newMapWidth;
    int newMapHeight;
    
    /** @brief 滑块拖拽状态 */
    bool isDraggingWidthSlider;
    bool isDraggingHeightSlider;

    //========================================================================
    // 私有绘制方法
    //========================================================================
    
    /** @brief 绘制网格 */
    void drawGrid();
    
    /** @brief 绘制柱体 */
    void drawPillars();
    
    /** @brief 绘制光源 */
    void drawLights();
    
    /** @brief 绘制敌人 */
    void drawEnemies();
    
    /** @brief 绘制出生点 */
    void drawSpawnPoint();
    
    /** @brief 绘制天花板和地板信息 */
    void drawCeilingFloor();
    
    /** @brief 绘制材质面板 */
    void drawTexturePanel();
    
    /** @brief 绘制工具栏 */
    void drawToolbar();
    
    /** @brief 绘制状态栏 */
    void drawStatusBar();
    
    /** @brief 绘制帮助文本 */
    void drawHelpText();
    
    /** @brief 绘制文件对话框 */
    void drawFileDialog();
    
    /** @brief 绘制文件浏览器 */
    void drawFileBrowser();
    
    /** @brief 绘制新建地图对话框 */
    void drawNewMapDialog();
    
    /** @brief 绘制敌人类型选择器 */
    void drawEnemyTypeSelector();

    //========================================================================
    // 私有纹理和资源方法
    //========================================================================
    
    /** @brief 加载纹理 */
    void loadTextures();
    
    /** @brief 安全加载图片 */
    bool loadImageSafely(IMAGE* img, const wchar_t* filename, int width, int height);
    
    /** @brief 添加默认纹理 */
    void addDefaultTexture();

    //========================================================================
    // 私有文件和路径方法
    //========================================================================
    
    /** @brief 获取不含扩展名的文件名 */
    std::string getFileNameWithoutExtension(const std::string& path);
    
    /** @brief 获取保存目录 */
    std::string getSaveDirectory();
    
    /** @brief 创建目录结构 */
    bool createDirectories(const std::string& path);
    
    /** @brief 刷新关卡文件列表 */
    void refreshFileList();

    //========================================================================
    // 私有查找和索引方法
    //========================================================================
    
    /** @brief 获取指定位置的柱体索引 */
    int getPillarIndexAt(int x, int y);
    
    /** @brief 获取指定位置的光源索引 */
    int getLightIndexAt(int x, int y);
    
    /** @brief 获取指定位置的敌人索引 */
    int getEnemyIndexAt(int x, int y);
    
    /** @brief 检查指定位置是否有出生点 */
    bool isSpawnPointAt(int x, int y);

    //========================================================================
    // 私有删除和清理方法
    //========================================================================
    
    /** @brief 删除柱体 */
    void deletePillar(int index);
    
    /** @brief 删除光源 */
    void deleteLight(int index);
    
    /** @brief 删除敌人 */
    void deleteEnemy(int index);
    
    /** @brief 清除出生点 */
    void clearSpawnPoint();
    
    /** @brief 清除天花板材质 */
    void clearCeiling();
    
    /** @brief 清除地板材质 */
    void clearFloor();

    //========================================================================
    // 私有地图操作方法
    //========================================================================
    
    /** @brief 保存地图 */
    bool saveMap(const std::string& filename);
    
    /** @brief 加载地图 */
    bool loadMap(const std::string& filename);
    
    /** @brief 创建新地图 */
    void createNewMap();

    //========================================================================
    // 私有输入处理方法
    //========================================================================
    
    /** @brief 处理保存对话框输入 */
    void handleSaveDialogInput();
    
    /** @brief 处理文件浏览器输入 */
    void handleFileBrowserInput();
    
    /** @brief 处理文件浏览器鼠标点击 */
    void handleFileBrowserMouseClick(int mouseX, int mouseY);
    
    /** @brief 处理工具栏输入 */
    void handleToolbarInput(int mouseX, int mouseY, bool hasMouseLeftPressed);
    
    /** @brief 处理地图编辑 */
    void handleMapEditing(int gridX, int gridY, int mouseX, int mouseY, bool hasMouseLeftPressed, bool hasMouseRightPressed);
    
    /** @brief 处理选择模式 */
    void handleSelectMode(int gridX, int gridY, int mouseX, int mouseY, bool hasMouseLeftPressed, bool hasMouseRightPressed, bool isLeftMouseDown);

    //========================================================================
    // 私有工具方法
    //========================================================================
    
    /** @brief 检查点是否在矩形内 */
    bool isPointInRect(int x, int y, int rectX, int rectY, int rectWidth, int rectHeight);

public:
    //========================================================================
    // 构造和析构
    //========================================================================
    
    /** @brief 构造函数 */
    LevelEditor();
    
    /** @brief 析构函数 */
    ~LevelEditor();

    //========================================================================
    // 初始化
    //========================================================================
    
    /** @brief 初始化关卡编辑器 */
    bool initialize();

    //========================================================================
    // 主循环方法
    //========================================================================
    
    /** @brief 更新编辑器状态 */
    void update(const Input& input);
    
    /** @brief 渲染编辑器 */
    void render();

    //========================================================================
    // 命令处理
    //========================================================================
    
    /** @brief 处理命令 */
    bool handleCommand(const std::string& command);

    //========================================================================
    // 状态控制
    //========================================================================
    
    /** @brief 检查编辑器是否活动 */
    bool isActive() const { return active; }
    
    /** @brief 设置编辑器活动状态 */
    void setActive(bool active);

    //========================================================================
    // 获取器
    //========================================================================
    
    /** @brief 获取最后加载的关卡名 */
    std::string getLoadedLevelName() const { return loadedLevelName; }
};

#endif // LEVEL_EDITOR_H