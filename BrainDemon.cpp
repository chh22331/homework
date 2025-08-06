#include "BrainDemon.h"
#include "Player.h"
#include "Render.h"
#include "config.h"
#include <iostream>
#include <algorithm>
#include <cmath>
#include <easyx.h>
#include <fstream>

BrainDemon::BrainDemon()
    : animationTimer(0.0), isFlipped(false), flipInterval(0.8)
    , attackRecoveryTime(0.0), maxAttackRecovery(1.0)
    , shootingRange(8.0), projectileSpeed(15.0)
    , hitStunDuration(0.0), maxHitStunDuration(1.0)
    , deathTimer(0.0), deathDisplayTime(5.0), shouldDestroy(false)
    , texturePath("DoomSlayer\\x64\\Release\\resources\\textures\\")
    , idleTextureName("enemy_2m.tex")
    , hitTextureName("enemy_2h.tex")
    , attackTextureName("enemy_2a.tex")
    , deadTextureName("enemy_2d.tex")
    , ammoTextureName("ammo.tex")
    , rendererRef(nullptr)
{
    moveSpeed = 3.0;         // 移动速度
    health = 100.0;          // 生命值
    maxHealth = 100.0;       // 最大生命值
    attackDamage = 30.0;     // 攻击伤害
    attackRange = 8.0;       // 攻击范围 (等于射击范围)
    detectionRange = 15.0;   // 感知范围
    maxAttackCooldown = 2.0; // 攻击冷却时间

    // 初始化纹理数据
    idleTextureData.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
    hitTextureData.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
    attackTextureData.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
    deadTextureData.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
    ammoTextureData.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
    currentTextureData.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
}

BrainDemon::~BrainDemon() {
    // 清理所有弹药精灵
    if (rendererRef) {
        for (const auto& projectile : projectiles) {
            if (projectile.spriteId != -1) {
                rendererRef->removeSprite(projectile.spriteId);
            }
        }
    }
    projectiles.clear();
}

bool BrainDemon::initialize(double startX, double startY, Player* player) {
    // 调用基类初始化
    if (!Enemy::initialize(startX, startY, player)) {
        return false;
    }
 
    if (!loadTextures()) {
        std::cerr << "[BrainDemon] 纹理加载失败" << std::endl;
        return false;
    }
    updateCurrentTexture();
    return true;
}

bool BrainDemon::initialize(double startX, double startY, Player* player, Renderer* renderer) {
    rendererRef = renderer;
    return initialize(startX, startY, player);
}

void BrainDemon::setAttackParameters(double range, double speed) {
    shootingRange = range;
    attackRange = range;
    projectileSpeed = speed;
}

bool BrainDemon::loadTextures() {
    bool texturesLoaded = false;
 
    std::vector<std::string> possiblePaths = {
        "resources\\textures\\",
    };
 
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
            possiblePaths.insert(possiblePaths.begin(), basePath + "\\resources\\textures\\");
        }
    }

    // 尝试从各个路径加载纹理
    for (const auto& path : possiblePaths) {
        if (loadTextureFromFile(path + idleTextureName, idleTextureData) &&
            loadTextureFromFile(path + hitTextureName, hitTextureData) &&
            loadTextureFromFile(path + attackTextureName, attackTextureData) &&
            loadTextureFromFile(path + deadTextureName, deadTextureData)&&
            loadTextureFromFile(path + ammoTextureName, ammoTextureData)) {
            texturesLoaded = true;
            break;
        }
    }

    if (!texturesLoaded) {
        std::cout << "[BrainDemon] 无法加载纹理文件，使用默认纹理" << std::endl;
        return false;
    }
    return true;  
}

bool BrainDemon::loadTextureFromFile(const std::string& filename, std::vector<COLORREF>& textureData) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
 
    int width, height;
    file.read(reinterpret_cast<char*>(&width), sizeof(int));
    file.read(reinterpret_cast<char*>(&height), sizeof(int));

    // 验证尺寸
    if (width != Config::TEX_WIDTH || height != Config::TEX_HEIGHT) {
        std::cerr << "[BrainDemon] 纹理尺寸不匹配: " << width << "x" << height << std::endl;
        file.close();
        return false;
    }
 
    file.read(reinterpret_cast<char*>(textureData.data()),
        textureData.size() * sizeof(COLORREF));

    if (file.fail()) {
        file.close();
        return false;
    }

    // 【修复颜色通道】：将BGR转换为RGB
    for (auto& color : textureData) {
        BYTE b = GetRValue(color); 
        BYTE g = GetGValue(color); 
        BYTE r = GetBValue(color);  
        color = RGB(r, g, b); 
    }

    file.close();
    return true;
}

void BrainDemon::flipTextureHorizontally(std::vector<COLORREF>& textureData) {
    for (int y = 0; y < Config::TEX_HEIGHT; y++) {
        for (int x = 0; x < Config::TEX_WIDTH / 2; x++) {
            int leftIdx = y * Config::TEX_WIDTH + x;
            int rightIdx = y * Config::TEX_WIDTH + (Config::TEX_WIDTH - 1 - x);
            std::swap(textureData[leftIdx], textureData[rightIdx]);
        }
    }
}

std::vector<COLORREF> BrainDemon::createFlippedTexture(const std::vector<COLORREF>& originalTexture) {
    std::vector<COLORREF> flippedTexture = originalTexture;
    flipTextureHorizontally(flippedTexture);
    return flippedTexture;
}

void BrainDemon::update(double deltaTime, SoundManager& soundMgr) {
    if (shouldDestroy) return;
 
    animationTimer += deltaTime;
 
    if (attackRecoveryTime > 0.0) {
        attackRecoveryTime -= deltaTime;
    }
 
    if (hitStunDuration > 0.0) {
        hitStunDuration -= deltaTime;
    }
 
    if (currentState == EnemyState::DEAD) {
        deathTimer += deltaTime;
        if (deathTimer >= deathDisplayTime) {
            shouldDestroy = true;
        }
    }
 
    if (currentState == EnemyState::HIT && hitStunDuration > 0.0) {
        updateCurrentTexture();
        return;
    }
 
    if (!soundManagerRef) {
        soundManagerRef = &soundMgr;
    }
 
    Enemy::update(deltaTime, soundMgr);
    updateProjectiles(deltaTime);
    updateAnimation(deltaTime);
    updateCurrentTexture();
}

void BrainDemon::updateMovement(double deltaTime) {
    if (!canSeePlayer || !isPlayerInRange || currentState == EnemyState::HIT) {
        return;
    }
 
    moveToShootingRange(deltaTime);
}

void BrainDemon::moveToShootingRange(double deltaTime) {
    double distanceToPlayer = getDistanceToPlayer();

    // 如果玩家超出射击范围，移动到射击范围内
    if (distanceToPlayer > shootingRange) {
        double dx = playerRef->getX() - posX;
        double dy = playerRef->getY() - posY;
        double distance = sqrt(dx * dx + dy * dy);

        if (distance > 0.01) {
            dx /= distance;
            dy /= distance;

            // 计算新位置
            double newX = posX + dx * moveSpeed * deltaTime;
            double newY = posY + dy * moveSpeed * deltaTime;
 
            if (!checkCollision(newX, posY)) {
                posX = newX;
            }
            if (!checkCollision(posX, newY)) {
                posY = newY;
            }
        }
    }
    // 如果玩家太近，后退一些
    else if (distanceToPlayer < shootingRange * 0.7) {
        double dx = posX - playerRef->getX();
        double dy = posY - playerRef->getY();
        double distance = sqrt(dx * dx + dy * dy);

        if (distance > 0.01) {
            dx /= distance;
            dy /= distance;

            double newX = posX + dx * moveSpeed * 0.5 * deltaTime;
            double newY = posY + dy * moveSpeed * 0.5 * deltaTime;

            if (!checkCollision(newX, posY)) {
                posX = newX;
            }
            if (!checkCollision(posX, newY)) {
                posY = newY;
            }
        }
    }
}

void BrainDemon::updateAttack(double deltaTime) {
    if (currentState == EnemyState::ATTACKING) {
        if (attackRecoveryTime <= 0.0) {
            if (isPlayerInAttackRange()) {
                performAttack();
            }
 
            attackRecoveryTime = maxAttackRecovery;
 
            if (canSeePlayer && isPlayerInRange) {
                setState(EnemyState::MOVING);
            }
            else {
                setState(EnemyState::IDLE);
            }
        }
    }
}

void BrainDemon::performAttack() {
    if (!playerRef || !isPlayerInAttackRange()) return;

    if (soundManagerRef) {
        soundManagerRef->playRandomSound(SoundType::SFX_DEMON_GROWL);
    }
    else {
        std::cerr << "[BrainDemon] 错误：音效管理器引用为空" << std::endl;
    }
 
    shootProjectile();
}

void BrainDemon::shootProjectile() {
    double dx = playerRef->getX() - posX;
    double dy = playerRef->getY() - posY;
    double distance = sqrt(dx * dx + dy * dy);

    if (distance > 0.01) {
        dx /= distance;
        dy /= distance;
 
        Projectile projectile(posX, posY, dx, dy, projectileSpeed, attackDamage, 5.0);
        projectile.textureData = ammoTextureData;

        // 为弹药创建精灵并记录ID
        if (rendererRef) {
            projectile.spriteId = rendererRef->addSprite(posX, posY, ammoTextureData);
        }

        projectiles.push_back(projectile);
     }
}

void BrainDemon::updateProjectiles(double deltaTime) {
    for (auto it = projectiles.begin(); it != projectiles.end();) {
        auto& projectile = *it;

        if (!projectile.active) {
            ++it;
            continue;
        }

        // 更新弹药位置
        projectile.x += projectile.dirX * projectile.speed * deltaTime;
        projectile.y += projectile.dirY * projectile.speed * deltaTime;

        // 更新精灵位置
        if (rendererRef && projectile.spriteId != -1) {
            rendererRef->updateSpritePosition(projectile.spriteId, projectile.x, projectile.y);
        }

        // 更新生命周期
        projectile.lifetime -= deltaTime;
        if (projectile.lifetime <= 0.0) {
            projectile.active = false;
            if (rendererRef && projectile.spriteId != -1) {
                rendererRef->removeSprite(projectile.spriteId);
            }
            it = projectiles.erase(it);
            continue;
        }
 
        if (checkCollision(projectile.x, projectile.y)) {
            projectile.active = false;
 
            if (rendererRef && projectile.spriteId != -1) {
                rendererRef->removeSprite(projectile.spriteId);
            }
            it = projectiles.erase(it);
            continue;
        }

        // 检查玩家碰撞
        double dx = projectile.x - playerRef->getX();
        double dy = projectile.y - playerRef->getY();
        double distance = sqrt(dx * dx + dy * dy);

        if (distance < 0.5) {  
            if (soundManagerRef) {
                playerRef->takeDamage(projectile.damage, *soundManagerRef);
            }
            else {
                playerRef->takeDamage(projectile.damage); // 备用方法
            }
            projectile.active = false;
 
            if (rendererRef && projectile.spriteId != -1) {
                rendererRef->removeSprite(projectile.spriteId);
            }
            it = projectiles.erase(it);
            continue;
        }

        ++it;
    }
}

void BrainDemon::onStateEnter(EnemyState state) {
    switch (state) {
    case EnemyState::IDLE:
        break;
    case EnemyState::MOVING:
        break;
    case EnemyState::ATTACKING:
        attackRecoveryTime = maxAttackRecovery;
        break;
    case EnemyState::HIT:
        hitStunDuration = maxHitStunDuration;
        break;
    case EnemyState::DEAD:
        deathTimer = 0.0;
        break;
    }
}

void BrainDemon::onStateExit(EnemyState state) {
    switch (state) {
    case EnemyState::HIT:
        hitStunDuration = 0.0;
        break;
    default:
        break;
    }
}

void BrainDemon::takeDamage(double damage, SoundManager& soundMgr) {
    if (!isAlive) return;

    health -= damage;
 

    if (health <= 0) {
        health = 0;
        soundMgr.playRandomSound(SoundType::SFX_DEMON_DEATH);
        die();
    }
    else {
        soundMgr.playRandomSound(SoundType::SFX_DEMON_HURT);
        setState(EnemyState::HIT);
    }
}

void BrainDemon::die() {
    isAlive = false;
    setState(EnemyState::DEAD);
    deathTimer = 0.0;
}

void BrainDemon::updateAnimation(double deltaTime) {
    // 移动状态下的轴对称翻转动画
    if (currentState == EnemyState::MOVING) {
        if (animationTimer >= flipInterval) {
            isFlipped = !isFlipped;
            animationTimer = 0.0;
        }
    }
    else {
        isFlipped = false;
        animationTimer = 0.0;
    }
}

void BrainDemon::render() {
    // 由于当前系统使用基于精灵的渲染，这个方法主要用于调试信息
    /*
    if (currentState != EnemyState::DEAD) {
        std::cout << "[BrainDemon] 渲染 - 状态: " << static_cast<int>(currentState)
            << " 翻转: " << (isFlipped ? "是" : "否")
            << " 弹药数量: " << projectiles.size() << std::endl;
    }
    */
}

void BrainDemon::updateCurrentTexture() {
    std::vector<COLORREF> sourceTexture;

    // 根据状态选择纹理
    switch (currentState) {
    case EnemyState::IDLE:
    case EnemyState::MOVING:
        sourceTexture = idleTextureData;
        break;
    case EnemyState::ATTACKING:
        sourceTexture = attackTextureData;
        break;
    case EnemyState::HIT:
        sourceTexture = hitTextureData;
        break;
    case EnemyState::DEAD:
        sourceTexture = deadTextureData;
        break;
    }

    // 应用翻转
    if (currentState == EnemyState::MOVING && isFlipped) {
        currentTextureData = createFlippedTexture(sourceTexture);
    }
    else {
        currentTextureData = sourceTexture;
    }
}
 
void BrainDemon::updateState(double deltaTime) {
    if (!isAlive || currentState == EnemyState::DEAD) {
        return;
    }
 
    if (currentState == EnemyState::HIT && hitStunDuration > 0.0) {
        return;
    }
 
    if (canSeePlayer && isPlayerInRange) {
        double distanceToPlayer = getDistanceToPlayer();

        if (distanceToPlayer <= shootingRange) {

            if (attackCooldown <= 0.0 && currentState != EnemyState::ATTACKING) {
                                 setState(EnemyState::ATTACKING);
            }
            else if (currentState != EnemyState::ATTACKING && attackCooldown > 0.0) {

                if (currentState != EnemyState::MOVING) {
                    setState(EnemyState::MOVING);
                }
            }
        }
        else if (distanceToPlayer <= detectionRange) {
            if (currentState != EnemyState::MOVING) {
                setState(EnemyState::MOVING);
            }
        }
    }
    else {
        if (currentState != EnemyState::IDLE) {
            setState(EnemyState::IDLE);
        }
    }

    // 根据当前状态执行相应的更新
    switch (currentState) {
    case EnemyState::MOVING:
        updateMovement(deltaTime);
        break;
    case EnemyState::ATTACKING:
        updateAttack(deltaTime);
        break;
    case EnemyState::IDLE:
    case EnemyState::HIT:
    case EnemyState::DEAD:
        break;
    }
}