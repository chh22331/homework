#include "PinkDemon.h"
#include "Player.h"
#include "config.h"
#include <iostream>
#include <algorithm>
#include <cmath>
#include <easyx.h>
#include <fstream>

PinkDemon::PinkDemon()
    : strafeSpeed(3.0), strafeDirection(1.0), strafeTimer(0.0), strafeChangeInterval(1.5)
    , animationTimer(0.0), isFlipped(false), flipInterval(0.4)
    , attackRecoveryTime(0.0), maxAttackRecovery(1.0)
    , hitStunDuration(0.0), maxHitStunDuration(0.8)
    , deathTimer(0.0), deathDisplayTime(5.0), shouldDestroy(false)
    , texturePath("DoomSlayer\\x64\\Release\\resources\\textures\\")
    , idleTextureName("enemy_1m.tex")
    , hitTextureName("enemy_1h.tex")
    , attackTextureName("enemy_1a.tex")
    , deadTextureName("enemy_1d.tex")
{
    moveSpeed = 4.0;         // 移动速度
    health = 80.0;           // 生命值
    maxHealth = 80.0;        // 最大生命值
    attackDamage = 20.0;     // 攻击伤害
    attackRange = 1.4;       // 攻击范围
    detectionRange = 12.0;   // 感知范围
    maxAttackCooldown = 0.5; // 攻击冷却时间
 
    idleTextureData.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
    hitTextureData.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
    attackTextureData.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
    deadTextureData.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
    currentTextureData.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
}

PinkDemon::~PinkDemon() {
    // 清理资源
}

bool PinkDemon::initialize(double startX, double startY, Player* player) {
    if (!Enemy::initialize(startX, startY, player)) {
        return false;
    }
 
    if (!loadTextures()) {
        std::cerr << "[PinkDemon] 纹理加载失败" << std::endl;
        return false;
    }
 
    updateCurrentTexture();

    return true;
}

bool PinkDemon::loadTextures() {
    bool texturesLoaded = false;
 
    std::vector<std::string> possiblePaths = {
        "resources\\textures\\",
        "..\\resources\\textures\\",
        "..\\x64\\Release\\resources\\textures\\",
        "DoomSlayer\\x64\\Release\\resources\\textures\\"
    };
 
    char exePath[MAX_PATH];
    if (GetModuleFileNameA(NULL, exePath, MAX_PATH)) {
        std::string exePathStr(exePath);
        size_t lastSlash = exePathStr.find_last_of("\\/");
        if (lastSlash != std::string::npos) {
            std::string basePath = exePathStr.substr(0, lastSlash);
            possiblePaths.push_back(basePath + "\\resources\\textures\\");
        }
    }
 
    for (const auto& path : possiblePaths) {
         
        if (loadTextureFromFile(path + idleTextureName, idleTextureData) &&
            loadTextureFromFile(path + hitTextureName, hitTextureData) &&
            loadTextureFromFile(path + attackTextureName, attackTextureData) &&
            loadTextureFromFile(path + deadTextureName, deadTextureData)) {
            texturesLoaded = true;
            break;
        }
    }
    if (!texturesLoaded) {
        std::cout << "[PinkDemon] 无法加载纹理文件，创建默认纹理" << std::endl;
        return false;
    }
    return true;
}

bool PinkDemon::loadTextureFromFile(const std::string& filename, std::vector<COLORREF>& textureData) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
 
    int width, height;
    file.read(reinterpret_cast<char*>(&width), sizeof(int));
    file.read(reinterpret_cast<char*>(&height), sizeof(int));
 
    if (width != Config::TEX_WIDTH || height != Config::TEX_HEIGHT) {
        std::cerr << "[PinkDemon] 纹理尺寸不匹配: " << width << "x" << height << std::endl;
        file.close();
        return false;
    }
 
    file.read(reinterpret_cast<char*>(textureData.data()),
        textureData.size() * sizeof(COLORREF));

    if (file.fail()) {
        std::cerr << "[PinkDemon] 读取纹理文件失败: " << filename << std::endl;
        file.close();
        return false;
    }

    // 将BGR转换为RGB
    for (auto& color : textureData) {
        BYTE b = GetRValue(color);  
        BYTE g = GetGValue(color);  
        BYTE r = GetBValue(color);  
        color = RGB(r, g, b);  
    }

    file.close();
    return true;
}

void PinkDemon::flipTextureHorizontally(std::vector<COLORREF>& textureData) {
    for (int y = 0; y < Config::TEX_HEIGHT; y++) {
        for (int x = 0; x < Config::TEX_WIDTH / 2; x++) {
            int leftIdx = y * Config::TEX_WIDTH + x;
            int rightIdx = y * Config::TEX_WIDTH + (Config::TEX_WIDTH - 1 - x);
            std::swap(textureData[leftIdx], textureData[rightIdx]);
        }
    }
}

std::vector<COLORREF> PinkDemon::createFlippedTexture(const std::vector<COLORREF>& originalTexture) {
    std::vector<COLORREF> flippedTexture = originalTexture;
    flipTextureHorizontally(flippedTexture);
    return flippedTexture;
}

void PinkDemon::update(double deltaTime, SoundManager& soundMgr) {
    if (shouldDestroy) return;
 
    animationTimer += deltaTime;
    strafeTimer += deltaTime;
 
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
        std::cout << "[PinkDemon] 设置音效管理器引用" << std::endl;
    }
 
    Enemy::update(deltaTime, soundMgr);
    updateAnimation(deltaTime);
    updateCurrentTexture();
}

void PinkDemon::updateMovement(double deltaTime) {
    if (!canSeePlayer || !isPlayerInRange || currentState == EnemyState::HIT) {
        return;
    }
 
    double distanceToPlayer = getDistanceToPlayer();

    if (distanceToPlayer > attackRange) {
        double dx = playerRef->getX() - posX;
        double dy = playerRef->getY() - posY;
        double distance = sqrt(dx * dx + dy * dy);

        if (distance > 0.01) {
            dx /= distance;
            dy /= distance;
 
            updateStrafeMovement(deltaTime);
 
            double perpX = -dy; 
            double perpY = dx;

            double finalDx = dx + perpX * strafeDirection * 0.3; 
            double finalDy = dy + perpY * strafeDirection * 0.3;
 
            double finalDistance = sqrt(finalDx * finalDx + finalDy * finalDy);
            if (finalDistance > 0.01) {
                finalDx /= finalDistance;
                finalDy /= finalDistance;
            }
 
            double newX = posX + finalDx * moveSpeed * deltaTime;
            double newY = posY + finalDy * moveSpeed * deltaTime;
 
            if (!checkCollision(newX, posY)) {
                posX = newX;
            }
            if (!checkCollision(posX, newY)) {
                posY = newY;
            }
        }
    }
}

void PinkDemon::updateStrafeMovement(double deltaTime) {
    if (strafeTimer >= strafeChangeInterval) {
        strafeDirection *= -1.0; 
        strafeTimer = 0.0;
    }
}

void PinkDemon::updateAttack(double deltaTime) {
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

void PinkDemon::performAttack() {
    if (!playerRef || !isPlayerInAttackRange()) return;
 
    if (soundManagerRef) {
        playerRef->takeDamage(attackDamage, *soundManagerRef);
    }
    else {
        std::cerr << "[PinkDemon] 错误：音效管理器引用为空" << std::endl;
        playerRef->takeDamage(attackDamage);
    }
}

void PinkDemon::onStateEnter(EnemyState state) {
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

void PinkDemon::onStateExit(EnemyState state) {
    switch (state) {
    case EnemyState::HIT:
        hitStunDuration = 0.0;
        break;
    default:
        break;
    }
}

void PinkDemon::takeDamage(double damage, SoundManager& soundMgr) {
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

void PinkDemon::die() {
    isAlive = false;
    setState(EnemyState::DEAD);
    deathTimer = 0.0;
}

void PinkDemon::updateAnimation(double deltaTime) {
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

void PinkDemon::updateCurrentTexture() {
    std::vector<COLORREF> sourceTexture;
 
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
 
    if (currentState == EnemyState::MOVING && isFlipped) {
        currentTextureData = createFlippedTexture(sourceTexture);
    }
    else {
        currentTextureData = sourceTexture;
    }
}

void PinkDemon::updateState(double deltaTime) {
    if (!isAlive || currentState == EnemyState::DEAD) {
        return;
    }
 
    if (currentState == EnemyState::HIT && hitStunDuration > 0.0) {
        return;
    }
 
    if (canSeePlayer && isPlayerInRange) {
        double distanceToPlayer = getDistanceToPlayer();
 
        if (distanceToPlayer <= attackRange) {
            if (attackCooldown <= 0.0 && currentState != EnemyState::ATTACKING) {
                setState(EnemyState::ATTACKING);
            }
            else if (currentState == EnemyState::ATTACKING) {
                updateAttack(deltaTime);
            }
            else {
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