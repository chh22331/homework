/**
 * @file PinkDemon.h
 * @brief 粉红恶魔敌人类
 * @details 近战型敌人实现，具有横移攻击模式、动画翻转、快速移动等特性。
 *          继承自Enemy基类，实现特化的AI行为。
 */

#pragma once
#ifndef PINKDEMON_H
#define PINKDEMON_H

#include "Enemy.h"
#include <string>
#include <vector>
#include <memory>

/**
 * @class PinkDemon
 * @brief 粉红恶魔类 - 近战敌人
 * @details 快速移动的近战敌人，具有横移攻击模式和动画效果
 */
class PinkDemon : public Enemy {
private:
    //========================================================================
    // 特殊移动系统
    //========================================================================
    
    /** @brief 左右横移速度 */
    double strafeSpeed;          
    
    /** @brief 横移方向 (-1=左, 1=右) */
    double strafeDirection;      
    
    /** @brief 横移计时器 */
    double strafeTimer;          
    
    /** @brief 横移方向改变间隔 */
    double strafeChangeInterval; 

    //========================================================================
    // 动画系统
    //========================================================================
    
    /** @brief 动画计时器 */
    double animationTimer;       
    
    /** @brief 是否翻转纹理 */
    bool isFlipped;              
    
    /** @brief 翻转间隔时间 (0.4秒) */
    double flipInterval;         

    //========================================================================
    // 攻击系统
    //========================================================================
    
    /** @brief 攻击后摇剩余时间 */
    double attackRecoveryTime;   
    
    /** @brief 最大攻击后摇时间 (1秒) */
    double maxAttackRecovery;    

    //========================================================================
    // 受击系统
    //========================================================================
    
    /** @brief 受击停止剩余时间 */
    double hitStunDuration;      
    
    /** @brief 最大受击停止时间 (0.8秒) */
    double maxHitStunDuration;   

    //========================================================================
    // 死亡系统
    //========================================================================
    
    /** @brief 死亡计时器 */
    double deathTimer;           
    
    /** @brief 死亡显示时间 (5秒) */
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
    
    /** @brief 当前显示的纹理数据 */
    std::vector<COLORREF> currentTextureData;

    //========================================================================
    // 私有辅助方法
    //========================================================================
    
    /** @brief 从文件加载纹理 */
    bool loadTextureFromFile(const std::string& filename, std::vector<COLORREF>& textureData);
    
    /** @brief 水平翻转纹理 */
    void flipTextureHorizontally(std::vector<COLORREF>& textureData);
    
    /** @brief 创建翻转后的纹理副本 */
    std::vector<COLORREF> createFlippedTexture(const std::vector<COLORREF>& originalTexture);

public:
    //========================================================================
    // 构造和析构
    //========================================================================
    
    /** @brief 构造函数 */
    PinkDemon();

    /** @brief 虚析构函数 */
    virtual ~PinkDemon();

    //========================================================================
    // 初始化
    //========================================================================
    
    /** @brief 初始化粉红恶魔 */
    bool initialize(double startX, double startY, Player* player) override;

    /** @brief 加载纹理资源 */
    bool loadTextures();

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
    
    /** @brief 更新横移移动 */
    void updateStrafeMovement(double deltaTime);

    //========================================================================
    // 攻击系统 (重写基类方法)
    //========================================================================
    
    /** @brief 更新攻击逻辑 */
    void updateAttack(double deltaTime) override;
    
    /** @brief 执行攻击 */
    void performAttack() override;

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
    // 动画系统
    //========================================================================
    
    /** @brief 更新动画 */
    void updateAnimation(double deltaTime);

    //========================================================================
    // 渲染系统
    //========================================================================
    
    /** @brief 更新当前纹理 */
    void updateCurrentTexture();

    //========================================================================
    // 获取器
    //========================================================================
    
    /** @brief 获取是否应该销毁 */
    bool getShouldDestroy() const { return shouldDestroy; }
    
    /** @brief 获取当前纹理数据 */
    const std::vector<COLORREF>& getCurrentTextureData() const { return currentTextureData; }

    //========================================================================
    // 设置器
    //========================================================================
    
    /** @brief 设置横移速度 */
    void setStrafeSpeed(double speed) { strafeSpeed = speed; }
    
    /** @brief 设置翻转间隔 */
    void setFlipInterval(double interval) { flipInterval = interval; }
    
    /** @brief 设置攻击恢复时间 */
    void setAttackRecoveryTime(double time) { maxAttackRecovery = time; }
    
    /** @brief 设置受击硬直持续时间 */
    void setHitStunDuration(double duration) { maxHitStunDuration = duration; }
    
    /** @brief 设置死亡显示时间 */
    void setDeathDisplayTime(double time) { deathDisplayTime = time; }
};

#endif // PINKDEMON_H