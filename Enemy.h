/**
 * @file Enemy.h
 * @brief 敌人基础类系统
 * @details 定义所有敌人的基础行为和属性，包括AI逻辑、状态管理、攻击系统、
 *          移动系统等。为具体敌人类型提供通用接口和基础实现。
 */

#pragma once
#ifndef ENEMY_H
#define ENEMY_H

#include "config.h"
#include <cmath>
#include <memory>

// 前向声明
class Player;
class SoundManager;

//========================================================================
// 敌人状态枚举
//========================================================================

/**
 * @enum EnemyState
 * @brief 敌人AI状态定义
 */
enum class EnemyState {
    IDLE,       /**< 静止状态 - 未发现玩家 */
    MOVING,     /**< 移动状态 - 追击玩家 */
    ATTACKING,  /**< 攻击状态 - 正在攻击 */
    HIT,        /**< 受击状态 - 受到伤害后的硬直 */
    DEAD        /**< 死亡状态 - 已死亡 */
};

/**
 * @class Enemy
 * @brief 敌人基础类
 * @details 所有敌人类型的基类，提供基础的AI行为、状态管理、攻击和移动逻辑
 */
class Enemy {
protected:
    //========================================================================
    // 位置和方向
    //========================================================================
    
    /** @brief 敌人世界坐标 */
    double posX, posY;           
    
    /** @brief 敌人朝向向量 */
    double dirX, dirY;           
    
    /** @brief 面向玩家的角度 */
    double angleToPlayer;        

    //========================================================================
    // 移动系统
    //========================================================================
    
    /** @brief 移动速度 */
    double moveSpeed;            
    
    /** @brief 旋转速度 */
    double rotateSpeed;          
    
    /** @brief 速度向量 */
    double velocityX, velocityY; 

    //========================================================================
    // 基础属性
    //========================================================================
    
    /** @brief 当前生命值 */
    double health;               
    
    /** @brief 最大生命值 */
    double maxHealth;            
    
    /** @brief 攻击伤害 */
    double attackDamage;         
    
    /** @brief 攻击范围 */
    double attackRange;          
    
    /** @brief 感知范围 */
    double detectionRange;       

    //========================================================================
    // AI感知系统
    //========================================================================
    
    /** @brief 射线检测距离 */
    double rayDistance;          
    
    /** @brief 是否能看到玩家 */
    bool canSeePlayer;           

    //========================================================================
    // 状态管理
    //========================================================================
    
    /** @brief 当前AI状态 */
    EnemyState currentState;     
    
    /** @brief 当前状态持续时间 */
    double stateTime;            
    
    /** @brief 攻击冷却剩余时间 */
    double attackCooldown;       
    
    /** @brief 最大攻击冷却时间 */
    double maxAttackCooldown;    
    
    /** @brief 受击硬直剩余时间 */
    double hitStunTime;          
    
    /** @brief 最大受击硬直时间 */
    double maxHitStunTime;       

    //========================================================================
    // 状态标记
    //========================================================================
    
    /** @brief 是否存活 */
    bool isAlive;                
    
    /** @brief 玩家是否在感知范围内 */
    bool isPlayerInRange;        
    
    /** @brief 是否正在攻击 */
    bool isAttacking;            

    //========================================================================
    // 纹理系统
    //========================================================================
    
    /** @brief 静止纹理ID */
    int idleTexture;             
    
    /** @brief 移动纹理ID */
    int movingTexture;           
    
    /** @brief 攻击纹理ID */
    int attackingTexture;        
    
    /** @brief 受击纹理ID */
    int hitTexture;              
    
    /** @brief 死亡纹理ID */
    int deadTexture;             
    
    /** @brief 当前使用的纹理ID */
    int currentTexture;          

    //========================================================================
    // 外部系统引用
    //========================================================================
    
    /** @brief 世界地图引用 (用于射线检测和碰撞) */
    int* worldMap;
    
    /** @brief 地图尺寸 */
    int mapWidth, mapHeight;

    /** @brief 玩家引用 (用于感知和攻击) */
    Player* playerRef;
    
    /** @brief 音效管理器引用 */
    SoundManager* soundManagerRef;

public:
    //========================================================================
    // 构造和析构
    //========================================================================
    
    /** @brief 构造函数 */
    Enemy();

    /** @brief 虚析构函数 */
    virtual ~Enemy();

    //========================================================================
    // 初始化
    //========================================================================
    
    /** @brief 初始化敌人 (虚函数，子类可重写) */
    virtual bool initialize(double startX, double startY, Player* player);

    //========================================================================
    // 外部系统设置
    //========================================================================
    
    /** @brief 设置地图引用 */
    void setWorldMap(int* map, int width, int height);

    /** @brief 设置纹理ID */
    void setTextures(int idle, int moving, int attacking, int hit, int dead);
    
    /** @brief 设置音效管理器 */
    void setSoundManager(SoundManager* sm) { soundManagerRef = sm; }

    //========================================================================
    // 主更新循环
    //========================================================================
    
    /** @brief 主更新方法 (虚函数，子类可重写) */
    virtual void update(double deltaTime, SoundManager& soundMgr);

    //========================================================================
    // AI感知系统
    //========================================================================
    
    /** @brief 向玩家投射射线检测 */
    bool castRayToPlayer();
    
    /** @brief 通用射线检测 */
    bool castRay(double startX, double startY, double endX, double endY);
    
    /** @brief 感知玩家 */
    bool detectPlayer();
    
    /** @brief 获取到玩家的距离 */
    double getDistanceToPlayer() const;
    
    /** @brief 更新面向玩家的方向 */
    void updateFacingDirection();

    //========================================================================
    // 移动系统 (虚函数，子类可重写)
    //========================================================================
    
    /** @brief 更新移动 */
    virtual void updateMovement(double deltaTime);
    
    /** @brief 向玩家移动 */
    virtual void moveTowardsPlayer(double deltaTime);
    
    /** @brief 碰撞检测 */
    bool checkCollision(double newX, double newY) const;

    //========================================================================
    // 攻击系统 (虚函数，子类可重写)
    //========================================================================
    
    /** @brief 更新攻击逻辑 */
    virtual void updateAttack(double deltaTime);
    
    /** @brief 执行攻击 */
    virtual void performAttack();
    
    /** @brief 检查玩家是否在攻击范围内 */
    virtual bool isPlayerInAttackRange() const;

    //========================================================================
    // 状态管理系统 (虚函数，子类可重写)
    //========================================================================
    
    /** @brief 设置敌人状态 */
    void setState(EnemyState newState);
    
    /** @brief 更新状态逻辑 */
    virtual void updateState(double deltaTime);
    
    /** @brief 进入状态时的处理 */
    virtual void onStateEnter(EnemyState state);
    
    /** @brief 离开状态时的处理 */
    virtual void onStateExit(EnemyState state);

    //========================================================================
    // 伤害系统 (虚函数，子类可重写)
    //========================================================================
    
    /** @brief 受到伤害 */
    virtual void takeDamage(double damage, SoundManager& soundMgr);
    
    /** @brief 死亡处理 */
    virtual void die();

    //========================================================================
    // 渲染系统 (虚函数，子类可重写)
    //========================================================================
    
    /** @brief 渲染敌人 */
    virtual void render();
    
    /** @brief 更新当前纹理 */
    void updateTexture();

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
    
    /** @brief 获取面向玩家的角度 */
    double getAngleToPlayer() const { return angleToPlayer; }

    //========================================================================
    // 获取器 (属性和状态)
    //========================================================================
    
    /** @brief 获取当前生命值 */
    double getHealth() const { return health; }
    
    /** @brief 获取最大生命值 */
    double getMaxHealth() const { return maxHealth; }
    
    /** @brief 获取存活状态 */
    bool getIsAlive() const { return isAlive; }
    
    /** @brief 获取当前状态 */
    EnemyState getState() const { return currentState; }
    
    /** @brief 获取当前纹理ID */
    int getCurrentTexture() const { return currentTexture; }
    
    /** @brief 获取是否能看到玩家 */
    bool getCanSeePlayer() const { return canSeePlayer; }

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
    
    /** @brief 设置移动速度 */
    void setMoveSpeed(double speed) { moveSpeed = speed; }
    
    /** @brief 设置攻击伤害 */
    void setAttackDamage(double damage) { attackDamage = damage; }
    
    /** @brief 设置攻击范围 */
    void setAttackRange(double range) { attackRange = range; }
    
    /** @brief 设置感知范围 */
    void setDetectionRange(double range) { detectionRange = range; }
    
    /** @brief 设置攻击冷却时间 */
    void setAttackCooldown(double cooldown) { maxAttackCooldown = cooldown; }
    
    /** @brief 设置受击硬直时间 */
    void setHitStunTime(double stunTime) { maxHitStunTime = stunTime; }
};

#endif // ENEMY_H
