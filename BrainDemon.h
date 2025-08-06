/**
 * @file BrainDemon.h
 * @brief 巨脑恶魔敌人类
 * @details 远程攻击型敌人实现，具有弹药发射、远程攻击、射击AI等特性。
 *          继承自Enemy基类，实现特化的远程战斗AI行为。
 */

#pragma once
#ifndef BRAINDEMON_H
#define BRAINDEMON_H

#include "Enemy.h"
#include "config.h"
#include <vector>
#include <string>
#include <memory>

// 前向声明
class Player;
class Renderer;

//========================================================================
// 弹药数据结构
//========================================================================

/**
 * @struct Projectile
 * @brief 巨脑恶魔发射的弹药数据
 */
struct Projectile {
    double x, y;           /**< 弹药位置 */
    double dirX, dirY;     /**< 弹药方向向量 */
    double speed;          /**< 弹药速度 */
    double damage;         /**< 弹药伤害 */
    double lifetime;       /**< 当前剩余生命周期 */
    double maxLifetime;    /**< 最大生命周期 */
    bool active;           /**< 弹药是否激活 */
    std::vector<COLORREF> textureData; /**< 弹药纹理数据 */
    int spriteId;          /**< 精灵ID，用于渲染系统 */

    /** @brief 弹药构造函数 */
    Projectile(double posX, double posY, double dX, double dY, double spd, double dmg, double life)
        : x(posX), y(posY), dirX(dX), dirY(dY), speed(spd), damage(dmg),
        lifetime(life), maxLifetime(life), active(true), spriteId(-1) {
    }
};

/**
 * @class BrainDemon
 * @brief 巨脑恶魔类 - 远程攻击型敌人
 * @details 智能远程攻击敌人，能够发射弹药并保持安全距离
 */
class BrainDemon : public Enemy {
private:
    //========================================================================
    // 动画系统
    //========================================================================
    
    /** @brief 动画计时器 */
    double animationTimer;        
    
    /** @brief 是否翻转纹理 */
    bool isFlipped;              
    
    /** @brief 翻转间隔时间 */
    double flipInterval;         

    //========================================================================
    // 攻击系统
    //========================================================================
    
    /** @brief 攻击后摇剩余时间 */
    double attackRecoveryTime;    
    
    /** @brief 最大攻击后摇时间 */
    double maxAttackRecovery;     
    
    /** @brief 射击有效范围 */
    double shootingRange;         
    
    /** @brief 弹药飞行速度 */
    double projectileSpeed;       
    
    /** @brief 弹药列表 */
    std::vector<Projectile> projectiles; 

    //========================================================================
    // 受击系统
    //========================================================================
    
    /** @brief 受击硬直剩余时间 */
    double hitStunDuration;       
    
    /** @brief 最大受击硬直时间 */
    double maxHitStunDuration;    

    //========================================================================
    // 死亡系统
    //========================================================================
    
    /** @brief 死亡计时器 */
    double deathTimer;           
    
    /** @brief 死亡显示时间 */
    double deathDisplayTime;     
    
    /** @brief 是否应该销毁 */
    bool shouldDestroy;          

    //========================================================================
    // 纹理资源路径
    //========================================================================
    
    /** @brief 纹理基础路径 */
    std::string texturePath;     
    
    /** @brief 静止纹理名称 */
    std::string idleTextureName; 
    
    /** @brief 受击纹理名称 */
    std::string hitTextureName;  
    
    /** @brief 攻击纹理名称 */
    std::string attackTextureName; 
    
    /** @brief 死亡纹理名称 */
    std::string deadTextureName; 
    
    /** @brief 弹药纹理名称 */
    std::string ammoTextureName; 

    //========================================================================
    // 纹理数据
    //========================================================================
    
    /** @brief 静止状态纹理数据 */
    std::vector<COLORREF> idleTextureData;
    
    /** @brief 受击状态纹理数据 */
    std::vector<COLORREF> hitTextureData;
    
    /** @brief 攻击状态纹理数据 */
    std::vector<COLORREF> attackTextureData;
    
    /** @brief 死亡状态纹理数据 */
    std::vector<COLORREF> deadTextureData;
    
    /** @brief 弹药纹理数据 */
    std::vector<COLORREF> ammoTextureData;
    
    /** @brief 当前显示的纹理数据 */
    std::vector<COLORREF> currentTextureData;

    //========================================================================
    // 外部系统引用
    //========================================================================
    
    /** @brief 渲染器引用 */
    Renderer* rendererRef;

public:
    //========================================================================
    // 构造和析构
    //========================================================================
    
    /** @brief 构造函数 */
    BrainDemon();

    /** @brief 虚析构函数 */
    virtual ~BrainDemon();

    //========================================================================
    // 初始化
    //========================================================================
    
    /** @brief 初始化巨脑恶魔 (基础版本) */
    bool initialize(double startX, double startY, Player* player);

    /** @brief 初始化巨脑恶魔 (包含渲染器版本) */
    bool initialize(double startX, double startY, Player* player, Renderer* renderer);

    //========================================================================
    // 外部系统设置
    //========================================================================
    
    /** @brief 设置渲染器引用 */
    void setRenderer(Renderer* renderer) { rendererRef = renderer; }

    /** @brief 设置攻击参数 */
    void setAttackParameters(double range, double speed);

    //========================================================================
    // 主更新循环
    //========================================================================
    
    /** @brief 主更新方法 */
    void update(double deltaTime, SoundManager& soundMgr) override;

    //========================================================================
    // 移动系统 (重写基类方法)
    //========================================================================
    
    /** @brief 更新移动逻辑 */
    void updateMovement(double deltaTime) override;
    
    /** @brief 移动到射击范围 */
    void moveToShootingRange(double deltaTime);

    //========================================================================
    // 攻击系统 (重写基类方法)
    //========================================================================
    
    /** @brief 更新攻击逻辑 */
    void updateAttack(double deltaTime) override;
    
    /** @brief 执行攻击 */
    void performAttack() override;
    
    /** @brief 更新弹药 */
    void updateProjectiles(double deltaTime);
    
    /** @brief 发射弹药 */
    void shootProjectile();

    //========================================================================
    // 状态管理 (重写基类方法)
    //========================================================================
    
    /** @brief 更新状态逻辑 */
    void updateState(double deltaTime) override;
    
    /** @brief 进入状态时的处理 */
    void onStateEnter(EnemyState state) override;
    
    /** @brief 离开状态时的处理 */
    void onStateExit(EnemyState state) override;

    //========================================================================
    // 伤害系统 (重写基类方法)
    //========================================================================
    
    /** @brief 受到伤害 */
    void takeDamage(double damage, SoundManager& soundMgr) override;
    
    /** @brief 死亡处理 */
    void die() override;

    //========================================================================
    // 纹理系统
    //========================================================================
    
    /** @brief 加载纹理资源 */
    bool loadTextures();
    
    /** @brief 从文件加载纹理 */
    bool loadTextureFromFile(const std::string& filename, std::vector<COLORREF>& textureData);
    
    /** @brief 更新当前纹理 */
    void updateCurrentTexture();
    
    /** @brief 水平翻转纹理 */
    void flipTextureHorizontally(std::vector<COLORREF>& textureData);
    
    /** @brief 创建翻转后的纹理副本 */
    std::vector<COLORREF> createFlippedTexture(const std::vector<COLORREF>& originalTexture);

    //========================================================================
    // 动画系统
    //========================================================================
    
    /** @brief 更新动画 */
    void updateAnimation(double deltaTime);

    //========================================================================
    // 渲染系统 (重写基类方法)
    //========================================================================
    
    /** @brief 渲染巨脑恶魔 */
    void render() override;

    //========================================================================
    // 获取器
    //========================================================================
    
    /** @brief 获取是否应该销毁 */
    bool getShouldDestroy() const { return shouldDestroy; }
    
    /** @brief 获取弹药列表 */
    const std::vector<Projectile>& getProjectiles() const { return projectiles; }
    
    /** @brief 获取当前纹理数据 */
    const std::vector<COLORREF>& getCurrentTextureData() const { return currentTextureData; }
};

#endif // BRAINDEMON_H


