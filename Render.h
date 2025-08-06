/**
 * @file Render.h
 * @brief 3D渲染引擎系统
 * @details 提供完整的伪3D射线投射渲染功能，包括墙体渲染、精灵渲染、光照系统、
 *          雾气效果、敌人管理等。采用经典的DooM风格射线投射算法实现。
 */

#pragma once
#ifndef RENDER_H
#define RENDER_H

#include <easyx.h>
#include <vector>
#include <cmath>
#include <map>
#include <set>
#include <memory>
#include <iostream>
#include "Enemy.h"
#include "PinkDemon.h"
#include "BrainDemon.h"

// 前向声明
class Player;
class Enemy;
class PinkDemon;
class BrainDemon;
class SoundManager;

//========================================================================
// 敌人系统枚举和结构
//========================================================================

/**
 * @enum EnemyType
 * @brief 敌人类型枚举
 */
enum class EnemyType {
    PINK_DEMON,    /**< 粉红魔（近战型） */
    BRAIN_DEMON    /**< 巨脑魔（远程型） */
};

/**
 * @struct EnemyData
 * @brief 敌人数据结构
 */
struct EnemyData {
    int x, y;                    /**< 地图格子位置 */
    EnemyType type;              /**< 敌人类型 */
    double health;               /**< 生命值 */
    double range;                /**< 攻击范围 */
    double speed;                /**< 移动速度 */
    std::unique_ptr<Enemy> instance; /**< 敌人实例指针 */
    int spriteId;                /**< 对应的精灵ID */
    bool active;                 /**< 是否激活 */

    /** @brief 敌人数据构造函数 */
    EnemyData() : x(0), y(0), type(EnemyType::PINK_DEMON),
        health(100.0), range(5.0), speed(3.0),
        spriteId(-1), active(false) {
    }
};

/**
 * @class Renderer
 * @brief 3D渲染引擎主类
 * @details 负责所有图形渲染和视觉效果处理
 */
class Renderer {
private:
    //========================================================================
    // 地图数据
    //========================================================================
    
    /** @brief 世界地图数据 (0=空地, 1+=墙) */
    int worldMap[64][64];

    //========================================================================
    // 纹理系统
    //========================================================================
    
    /** @brief 墙体纹理数组 (最多8种墙体纹理) */
    std::vector<COLORREF> wallTextures[8];
    
    /** @brief 动态纹理映射表 */
    std::map<std::string, int> dynamicTextureMap;
    
    /** @brief 已加载纹理名称列表 */
    std::vector<std::string> loadedTextureNames;

    //========================================================================
    // 天花板和地板纹理
    //========================================================================
    
    /** @brief 当前天花板纹理名称 */
    std::string currentCeilingTexture;
    
    /** @brief 当前地板纹理名称 */
    std::string currentFloorTexture;
    
    /** @brief 天花板纹理是否启用 */
    bool ceilingTextureEnabled;
    
    /** @brief 地板纹理是否启用 */
    bool floorTextureEnabled;

    //========================================================================
    // 光照系统
    //========================================================================
    
    /**
     * @struct LightSource
     * @brief 静态光源结构
     */
    struct LightSource {
        int x, y;           /**< 光源位置（地图坐标） */
        double localX, localY; /**< 光源在网格内的位置(0-1) */
        COLORREF color;     /**< 光源颜色 */
        double intensity;   /**< 光源强度 */
        double radius;      /**< 光源半径 */
        double falloff;     /**< 衰减因子 */
    };

    /** @brief 光照贴图数据 (预烘焙光照) */
    std::vector<double> lightMap[64][64];
    
    /** @brief 静态光源列表 */
    std::vector<LightSource> lightSources;
    
    /** @brief 是否使用预烘焙光照 */
    bool useBakedLighting;
    
    /** @brief 光照贴图是否需要重新生成 */
    bool lightmapDirty;
    
    /** @brief 是否启用光照 */
    bool lightEnabled;
    
    /** @brief 光源颜色 */
    COLORREF lightColor;
    
    /** @brief 光源强度 */
    double lightIntensity;
    
    /** @brief 光源影响半径 */
    double lightRadius;
    
    /** @brief 光照衰减因子 */
    double lightFalloff;
    
    /** @brief 环境光强度 */
    double ambientLight;
    
    /** @brief 当前阴影因子 */
    double shadowFactor;

    //========================================================================
    // 雾气效果系统
    //========================================================================
    
    /** @brief 是否启用雾气 */
    bool fogEnabled;
    
    /** @brief 雾气颜色 */
    COLORREF fogColor;
    
    /** @brief 雾气密度 */
    double fogDensity;
    
    /** @brief 雾气开始生效的距离 */
    double fogStartDistance;
    
    /** @brief 雾气达到最大效果的距离 */
    double fogMaxDistance;

    //========================================================================
    // 玩家相关数据 (仅用于渲染)
    //========================================================================
    
    /** @brief 玩家位置 */
    double posX, posY;
    
    /** @brief 视线方向向量 */
    double dirX, dirY;
    
    /** @brief 摄像平面向量 */
    double planeX, planeY;

    //========================================================================
    // 渲染缓冲区
    //========================================================================
    
    /** @brief 屏幕像素缓冲区 */
    DWORD* screenBuffer;
    
    /** @brief Z缓冲区 (深度缓冲) */
    std::vector<double> zBuffer;

    //========================================================================
    // 精灵渲染系统
    //========================================================================
    
    /**
     * @struct Sprite
     * @brief 精灵对象结构
     */
    struct Sprite {
        double x, y;                    /**< 世界坐标 */
        std::vector<COLORREF> texture;  /**< 纹理数据 */
        int textureWidth, textureHeight; /**< 纹理尺寸 */
        double scale;                   /**< 缩放因子 */
        bool visible;                   /**< 是否可见 */
        int id;                         /**< 精灵ID */

        /** @brief 精灵构造函数 */
        Sprite() : x(0), y(0), textureWidth(32), textureHeight(32),
            scale(1.0), visible(true), id(0) {
        }
    };

    /** @brief 精灵列表 */
    std::vector<Sprite> sprites;
    
    /** @brief 下一个精灵ID */
    int nextSpriteId;

    //========================================================================
    // 敌人管理系统
    //========================================================================
    
    /** @brief 敌人列表 */
    std::vector<EnemyData> enemies;
    
    /** @brief 玩家引用 */
    Player* playerRef;
    
    /** @brief 敌人是否已初始化 */
    bool enemiesInitialized;

    //========================================================================
    // 外部系统引用
    //========================================================================
    
    /** @brief 音效管理器引用 */
    SoundManager* soundManagerRef;

    //========================================================================
    // 渲染控制
    //========================================================================
    
    /** @brief 垂直同步是否启用 */
    bool vsyncEnabled;

    //========================================================================
    // 私有渲染方法
    //========================================================================
    
    /** @brief 投射射线进行墙体渲染 */
    void castRays();
    
    /** @brief 渲染单个墙面 */
    void renderWall(int x, double perpWallDist, int mapX, int mapY, double wallX, bool side, double rayDirX, double rayDirY);
    
    /** @brief 渲染地板和天花板 */
    void renderFloorAndCeiling();

    //========================================================================
    // 私有光照方法
    //========================================================================
    
    /** @brief 应用实时光照 */
    COLORREF applyLighting(COLORREF baseColor, double distance, double worldX, double worldY);
    
    /** @brief 应用预烘焙光照 */
    COLORREF applyBakedLighting(COLORREF baseColor, int mapX, int mapY, double localX, double localY);
    
    /** @brief 烘焙光照 */
    void bakeLighting();
    
    /** @brief 计算光照强度 */
    double calculateLightIntensity(int mapX, int mapY, double localX, double localY, int lightX, int lightY);
    
    /** @brief 检查两点间是否有墙体遮挡 */
    bool isWallBetweenPoints(double x1, double y1, double x2, double y2);

    //========================================================================
    // 私有精灵渲染方法
    //========================================================================
    
    /** @brief 渲染所有精灵 */
    void renderSprites();
    
    /** @brief 渲染单个精灵 */
    void renderSprite(const Sprite& sprite);
    
    /** @brief 检查精灵是否面向摄像机 */
    bool isSpriteFacingCamera(double spriteX, double spriteY) const;
    
    /** @brief 计算精灵到摄像机的距离 */
    double calculateSpriteDistance(double spriteX, double spriteY) const;
    
    /** @brief 按距离排序精灵 */
    void sortSpritesByDistance();

    //========================================================================
    // 私有敌人管理方法
    //========================================================================
    
    /** @brief 初始化敌人实例 */
    void initializeEnemies();
    
    /** @brief 更新敌人状态 */
    void updateEnemies(double deltaTime);
    
    /** @brief 渲染敌人 */
    void renderEnemies();
    
    /** @brief 创建敌人实例 */
    std::unique_ptr<Enemy> createEnemyInstance(EnemyType type, double x, double y);
    
    /** @brief 销毁非活动敌人 */
    void destroyInactiveEnemies();

    //========================================================================
    // 私有纹理加载方法
    //========================================================================
    
    /** @brief 按需加载纹理 */
    bool loadRequiredTextures(const std::set<std::string>& requiredTextures);

    //========================================================================
    // 私有垂直同步方法
    //========================================================================
    
    /** @brief 启用垂直同步 */
    void enableVSync();
    
    /** @brief 禁用垂直同步 */
    void disableVSync();

public:
    //========================================================================
    // 构造和析构
    //========================================================================
    
    /** @brief 构造函数 */
    Renderer();
    
    /** @brief 析构函数 */
    ~Renderer();

    //========================================================================
    // 初始化
    //========================================================================
    
    /** @brief 初始化渲染器 */
    bool initialize();

    //========================================================================
    // 纹理管理
    //========================================================================
    
    /** @brief 加载纹理 */
    bool loadTextures();
    
    /** @brief 创建默认纹理 */
    bool createDefaultTextures();
    
    /** @brief 安全加载图片 */
    bool loadImageSafely(IMAGE* img, const wchar_t* filename, int width, int height);

    //========================================================================
    // 关卡管理
    //========================================================================
    
    /** @brief 加载关卡文件 */
    bool loadLevelFile(const std::string& levelName);

    //========================================================================
    // 主循环方法
    //========================================================================
    
    /** @brief 更新渲染器状态 */
    void update(float deltaTime);
    
    /** @brief 渲染场景 */
    void render();

    //========================================================================
    // 地图管理
    //========================================================================
    
    /** @brief 设置地图 */
    void setMap(int* map);
    
    /** @brief 获取世界地图 */
    int* getWorldMap() { return &worldMap[0][0]; }
    
    /** @brief 获取世界地图 (const版本) */
    const int* getWorldMap() const { return &worldMap[0][0]; }
    
    /** @brief 获取地图宽度 */
    int getMapWidth() const { return 64; }
    
    /** @brief 获取地图高度 */
    int getMapHeight() const { return 64; }

    //========================================================================
    // 玩家系统管理
    //========================================================================
    
    /** @brief 设置玩家引用 */
    void setPlayerReference(Player* player) { playerRef = player; }
    
    /** @brief 获取玩家X坐标 */
    double getPlayerX() const { return posX; }
    
    /** @brief 获取玩家Y坐标 */
    double getPlayerY() const { return posY; }
    
    /** @brief 设置玩家位置 */
    void setPlayerPosition(double x, double y);
    
    /** @brief 设置玩家方向 */
    void setPlayerDirection(double x, double y);

    //========================================================================
    // 敌人管理接口
    //========================================================================
    
    /** @brief 添加敌人 */
    void addEnemy(int x, int y, EnemyType type, double health = 0, double range = 0, double speed = 0);
    
    /** @brief 移除敌人 */
    void removeEnemy(int x, int y);
    
    /** @brief 清除所有敌人 */
    void clearEnemies();
    
    /** @brief 获取敌人列表 */
    const std::vector<EnemyData>& getEnemies() const { return enemies; }
    
    /** @brief 获取活动敌人实例 */
    std::vector<Enemy*> getActiveEnemies() const;

    //========================================================================
    // 精灵管理接口
    //========================================================================
    
    /** @brief 添加精灵 */
    int addSprite(double x, double y, const std::vector<COLORREF>& texture,
        int texWidth = 32, int texHeight = 32, double scale = 1.0);
    
    /** @brief 移除精灵 */
    void removeSprite(int spriteId);
    
    /** @brief 更新精灵位置 */
    void updateSpritePosition(int spriteId, double x, double y);
    
    /** @brief 更新精灵纹理 */
    void updateSpriteTexture(int spriteId, const std::vector<COLORREF>& texture);
    
    /** @brief 设置精灵可见性 */
    void setSpriteVisible(int spriteId, bool visible);
    
    /** @brief 清除所有精灵 */
    void clearSprites();

    //========================================================================
    // 敌人专用精灵接口
    //========================================================================
    
    /** @brief 添加敌人精灵 */
    int addEnemySprite(double x, double y, const std::vector<COLORREF>& texture);
    
    /** @brief 更新敌人精灵 */
    void updateEnemySprite(int spriteId, double x, double y, const std::vector<COLORREF>& texture);

    //========================================================================
    // HUD渲染接口
    //========================================================================
    
    /** @brief 渲染武器HUD */
    void renderWeaponHUD(const std::vector<COLORREF>& weaponTexture, double bobOffset);
    
    /** @brief 获取屏幕缓冲区访问权限 */
    DWORD* getScreenBuffer() { return screenBuffer; }

    //========================================================================
    // 垂直同步控制
    //========================================================================
    
    /** @brief 设置垂直同步 */
    void setVSync(bool enabled);
    
    /** @brief 检查垂直同步是否启用 */
    bool isVSyncEnabled() const { return vsyncEnabled; };

    //========================================================================
    // 雾气效果控制
    //========================================================================
    
    /** @brief 设置雾气参数 */
    void setFogParameters(COLORREF color, double density, double startDistance, double maxDistance);
    
    /** @brief 检查雾气是否启用 */
    bool isFogEnabled() const { return fogDensity > 0; }
    
    /** @brief 设置雾气启用状态 */
    void setFogEnabled(bool enabled) { fogEnabled = enabled; }

    //========================================================================
    // 光照系统控制
    //========================================================================
    
    /** @brief 设置光照启用状态 */
    void setLightEnabled(bool enabled) { lightEnabled = enabled; }
    
    /** @brief 设置光照参数 */
    void setLightParameters(COLORREF color, double intensity, double radius, double falloff);
    
    /** @brief 检查光照是否启用 */
    bool isLightEnabled() const { return lightEnabled; }

    //========================================================================
    // 预烘焙光照控制
    //========================================================================
    
    /** @brief 设置是否使用预烘焙光照 */
    void setUseBakedLighting(bool use) { useBakedLighting = use; }
    
    /** @brief 检查是否使用预烘焙光照 */
    bool isUsingBakedLighting() const { return useBakedLighting; }
    
    /** @brief 强制重新烘焙光照 */
    void rebakeLighting() { lightmapDirty = true; }

    //========================================================================
    // 光源管理
    //========================================================================
    
    /** @brief 添加静态光源 */
    void addLightSource(int x, int y, double localX, double localY,
        COLORREF color, double intensity, double radius, double falloff);
    
    /** @brief 清除所有光源 */
    void clearLightSources();

    //========================================================================
    // 外部系统设置
    //========================================================================
    
    /** @brief 设置音效管理器 */
    void setSoundManager(SoundManager* soundMgr) { soundManagerRef = soundMgr; }
};

#endif // RENDER_H

