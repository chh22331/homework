/**
 * @file Player.h
 * @brief 玩家角色控制系统
 * @details 管理玩家的移动、旋转、射击、生命值、弹药、武器动画等所有玩家相关功能。
 *          支持物理移动、碰撞检测、武器系统、视角晃动等特性。
 */

#pragma once
#ifndef PLAYER_H
#define PLAYER_H

#include "config.h"
#include "Input.h"
#include "SoundManager.h"
#include <cmath>
#include <vector>

// 前向声明
class Renderer;

//========================================================================
// 子弹数据结构
//========================================================================

/**
 * @struct Bullet
 * @brief 玩家发射的子弹数据
 */
struct Bullet {
    double x, y;           /**< 子弹位置 */
    double dirX, dirY;     /**< 子弹方向向量 */
    double speed;          /**< 子弹速度 */
    double damage;         /**< 子弹伤害 */
    double lifetime;       /**< 当前剩余生命周期 */
    double maxLifetime;    /**< 最大生命周期 */
    bool active;           /**< 子弹是否激活 */

    /** @brief 子弹构造函数 */
    Bullet(double posX, double posY, double dX, double dY, double spd = 20.0, double dmg = 25.0, double life = 3.0)
        : x(posX), y(posY), dirX(dX), dirY(dY), speed(spd), damage(dmg), lifetime(life), maxLifetime(life), active(true) {
    }
};

/**
 * @class Player
 * @brief 玩家角色类
 * @details 负责处理玩家的所有行为和状态管理
 */
class Player {
private:
    //========================================================================
    // 位置和方向
    //========================================================================
    
    /** @brief 玩家世界坐标X */
    double posX, posY;           
    
    /** @brief 玩家朝向向量 */
    double dirX, dirY;           
    
    /** @brief 摄像机平面向量 (用于射线投射) */
    double planeX, planeY;       

    //========================================================================
    // 移动物理系统
    //========================================================================
    
    /** @brief 速度向量 */
    double velocityX, velocityY; 
    
    /** @brief 最大移动速度 */
    double moveSpeed;            
    
    /** @brief 旋转速度 */
    double rotateSpeed;          
    
    /** @brief 加速度 (玩家输入时) */
    double accelerationSpeed;    
    
    /** @brief 减速度 (无输入时) */
    double decelerationSpeed;    

    //========================================================================
    // 玩家属性
    //========================================================================
    
    /** @brief 当前生命值 */
    double health;               
    
    /** @brief 最大生命值 */
    double maxHealth;            
    
    /** @brief 当前弹药量 */
    int ammo;                    
    
    /** @brief 最大弹药量 */
    int maxAmmo;                 

    //========================================================================
    // 射击系统
    //========================================================================
    
    /** @brief 上次射击时间 */
    double lastShotTime;         
    
    /** @brief 射击间隔时间 (秒) */
    double fireRate;             
    
    /** @brief 单次射击伤害 */
    double shotDamage;           
    
    /** @brief 射击有效范围 */
    double shotRange;            
    
    /** @brief 子弹数组 */
    std::vector<Bullet> bullets; 

    //========================================================================
    // 射击参数
    //========================================================================
    
    /** @brief 射击扩散宽度 */
    double shotWidth;           
    
    /** @brief 射击长度 */
    double shotLength;          

    //========================================================================
    // 玩家状态
    //========================================================================
    
    /** @brief 是否存活 */
    bool isAlive;                
    
    /** @brief 是否可以射击 */
    bool canShoot;               
    
    /** @brief 无敌剩余时间 */
    double invulnerabilityTime;  
    
    /** @brief 最大无敌时间 */
    double maxInvulnerabilityTime; 

    //========================================================================
    // 武器系统
    //========================================================================
    
    /** @brief 是否正在装填 */
    bool isReloading;           
    
    /** @brief 当前装填时间 */
    double reloadTime;          
    
    /** @brief 最大装填时间 (1.5秒) */
    double maxReloadTime;       
    
    /** @brief 当前武器动画帧 */
    int currentWeaponFrame;     
    
    /** @brief 武器动画计时器 */
    double weaponAnimTimer;     

    //========================================================================
    // 视角晃动系统
    //========================================================================
    
    /** @brief 行走晃动计时器 */
    double walkBobTimer;        
    
    /** @brief 晃动幅度 */
    double walkBobAmount;       
    
    /** @brief 当前晃动偏移 */
    double currentBobOffset;    

    //========================================================================
    // 武器纹理资源
    //========================================================================
    
    /** @brief 武器空闲纹理 (weapon_0.tex) */
    std::vector<COLORREF> weaponIdle;      
    
    /** @brief 武器装填纹理1 (weapon_r1.tex) */
    std::vector<COLORREF> weaponReload1;   
    
    /** @brief 武器装填纹理2 (weapon_r2.tex) */
    std::vector<COLORREF> weaponReload2;   
    
    /** @brief 武器射击纹理 (weapon_f.tex) */
    std::vector<COLORREF> weaponReload3;   
    
    /** @brief 当前显示的武器纹理 */
    std::vector<COLORREF> currentWeaponTexture; 

    //========================================================================
    // 外部系统引用
    //========================================================================
    
    /** @brief 渲染器引用 (用于显示武器和攻击敌人) */
    Renderer* rendererRef;

    /** @brief 世界地图引用 (用于碰撞检测) */
    int* worldMap;
    
    /** @brief 地图尺寸 */
    int mapWidth, mapHeight;

    /** @brief 音效管理器指针 */
    SoundManager* soundManager; 
    
    /** @brief 上次脚步声时间 */
    double lastFootstepTime;    

public:
    //========================================================================
    // 构造和析构
    //========================================================================
    
    /** @brief 构造函数 */
    Player();

    /** @brief 析构函数 */
    ~Player();

    //========================================================================
    // 初始化
    //========================================================================
    
    /** @brief 初始化玩家 */
    bool initialize(double startX, double startY, double startDirX, double startDirY);

    /** @brief 设置地图引用 */
    void setWorldMap(int* map, int width, int height);

    //========================================================================
    // 主更新循环
    //========================================================================
    
    /** @brief 主更新方法 (每帧调用) */
    void update(double deltaTime, const Input& input, SoundManager& soundMgr);

    //========================================================================
    // 移动系统
    //========================================================================
    
    /** @brief 处理移动输入 */
    void handleMovement(double deltaTime, const Input& input);
    
    /** @brief 处理旋转输入 */
    void handleRotation(double deltaTime, const Input& input);
    
    /** @brief 应用减速 */
    void applyDeceleration(double deltaTime);
    
    /** @brief 碰撞检测 */
    bool checkCollision(double newX, double newY) const;

    //========================================================================
    // 射击系统
    //========================================================================
    
    /** @brief 处理射击输入 */
    void handleShooting(double deltaTime, const Input& input, SoundManager& soundMgr);
    
    /** @brief 执行射击 */
    void shoot();
    
    /** @brief 区域射击 */
    void shootArea(SoundManager& soundMgr);
    
    /** @brief 更新子弹 */
    void updateBullets(double deltaTime);

    //========================================================================
    // 武器系统
    //========================================================================
    
    /** @brief 加载武器纹理 */
    bool loadWeaponTextures();
    
    /** @brief 更新武器动画 */
    void updateWeaponAnimation(double deltaTime);
    
    /** @brief 更新装填状态 */
    void updateReload(double deltaTime);
    
    /** @brief 渲染武器 */
    void renderWeapon() const;

    //========================================================================
    // 视角效果
    //========================================================================
    
    /** @brief 更新视角晃动 */
    void updateViewBob(double deltaTime);
    
    /** @brief 获取当前晃动偏移 */
    double getCurrentBobOffset() const { return currentBobOffset; }

    //========================================================================
    // 生命和伤害系统
    //========================================================================
    
    /** @brief 受到伤害 */
    void takeDamage(double damage, SoundManager& soundMgr);
    
    /** @brief 受到伤害 (无音效版本) */
    void takeDamage(double damage);
    
    /** @brief 治疗 */
    void heal(double amount);
    
    /** @brief 检查是否无敌 */
    bool isInvulnerable() const;

    //========================================================================
    // 弹药系统
    //========================================================================
    
    /** @brief 添加弹药 */
    void addAmmo(int amount);
    
    /** @brief 检查是否有弹药 */
    bool hasAmmo() const;

    //========================================================================
    // 外部系统设置
    //========================================================================
    
    /** @brief 设置渲染器引用 */
    void setRenderer(Renderer* renderer);
    
    /** @brief 设置音效管理器 */
    void setSoundManager(SoundManager* sm) { soundManager = sm; }

    //========================================================================
    // 状态重置
    //========================================================================
    
    /** @brief 重置玩家状态 */
    void reset();

    //========================================================================
    // 获取器 (位置和方向)
    //========================================================================
    
    /** @brief 获取X坐标 */
    double getX() const { return posX; }
    
    /** @brief 获取Y坐标 */
    double getY() const { return posY; }
    
    /** @brief 获取方向向量X */
    double getDirX() const { return dirX; }
    
    /** @brief 获取方向向量Y */
    double getDirY() const { return dirY; }
    
    /** @brief 获取摄像机平面向量X */
    double getPlaneX() const { return planeX; }
    
    /** @brief 获取摄像机平面向量Y */
    double getPlaneY() const { return planeY; }

    //========================================================================
    // 获取器 (属性)
    //========================================================================
    
    /** @brief 获取当前生命值 */
    double getHealth() const { return health; }
    
    /** @brief 获取最大生命值 */
    double getMaxHealth() const { return maxHealth; }
    
    /** @brief 获取当前弹药 */
    int getAmmo() const { return ammo; }
    
    /** @brief 获取最大弹药 */
    int getMaxAmmo() const { return maxAmmo; }
    
    /** @brief 获取存活状态 */
    bool getIsAlive() const { return isAlive; }

    //========================================================================
    // 获取器 (武器和战斗)
    //========================================================================
    
    /** @brief 获取当前武器纹理 */
    const std::vector<COLORREF>& getCurrentWeaponTexture() const { return currentWeaponTexture; }
    
    /** @brief 获取子弹数组 */
    const std::vector<Bullet>& getBullets() const { return bullets; }
    
    /** @brief 检查是否正在装填 */
    bool isPlayerReloading() const { return isReloading; }

    //========================================================================
    // 设置器 (位置和方向)
    //========================================================================
    
    /** @brief 设置位置 */
    void setPosition(double x, double y);
    
    /** @brief 设置方向 */
    void setDirection(double dirX, double dirY);

    //========================================================================
    // 设置器 (属性)
    //========================================================================
    
    /** @brief 设置生命值 */
    void setHealth(double hp);
    
    /** @brief 设置弹药 */
    void setAmmo(int bullets);

    //========================================================================
    // 设置器 (移动参数)
    //========================================================================
    
    /** @brief 设置移动速度 */
    void setMoveSpeed(double speed) { moveSpeed = speed; }
    
    /** @brief 设置旋转速度 */
    void setRotateSpeed(double speed) { rotateSpeed = speed; }
    
    /** @brief 设置加速度 */
    void setAccelerationSpeed(double accel) { accelerationSpeed = accel; }
    
    /** @brief 设置减速度 */
    void setDecelerationSpeed(double decel) { decelerationSpeed = decel; }

    //========================================================================
    // 设置器 (射击参数)
    //========================================================================
    
    /** @brief 设置射击间隔 */
    void setFireRate(double rate) { fireRate = rate; }
    
    /** @brief 设置射击伤害 */
    void setShotDamage(double damage) { shotDamage = damage; }
    
    /** @brief 设置射击范围 */
    void setShotRange(double range) { shotRange = range; }

    //========================================================================
    // 调试功能
    //========================================================================
    
    /** @brief 渲染调试信息 */
    void renderDebugInfo() const;
};

#endif // PLAYER_H

