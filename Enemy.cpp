#include "Enemy.h"
#include "Player.h"
#include "SoundManager.h"
#include <iostream>
#include <algorithm>
#include <cstring>

Enemy::Enemy()
    : posX(0.0), posY(0.0), dirX(0.0), dirY(-1.0), angleToPlayer(0.0)
    , moveSpeed(2.0), rotateSpeed(3.0), velocityX(0.0), velocityY(0.0)
    , health(50.0), maxHealth(50.0), attackDamage(15.0), attackRange(1.5), detectionRange(8.0)
    , rayDistance(15.0), canSeePlayer(false)
    , currentState(EnemyState::IDLE), stateTime(0.0)
    , attackCooldown(0.0), maxAttackCooldown(2.0), hitStunTime(0.0), maxHitStunTime(0.3)
    , isAlive(true), isPlayerInRange(false), isAttacking(false)
    , idleTexture(1), movingTexture(2), attackingTexture(3), hitTexture(4), deadTexture(5)
    , currentTexture(1)
    , worldMap(nullptr), mapWidth(64), mapHeight(64)
    , playerRef(nullptr), soundManagerRef(nullptr)
{
}

Enemy::~Enemy() {
    // 清理资源
}

bool Enemy::initialize(double startX, double startY, Player* player) {
    setPosition(startX, startY);
    playerRef = player;
 
    setState(EnemyState::IDLE);
    return true;
}

void Enemy::setWorldMap(int* map, int width, int height) {
    worldMap = map;
    mapWidth = width;
    mapHeight = height;
}

void Enemy::setTextures(int idle, int moving, int attacking, int hit, int dead) {
    idleTexture = idle;
    movingTexture = moving;
    attackingTexture = attacking;
    hitTexture = hit;
    deadTexture = dead;
    updateTexture();
}

void Enemy::update(double deltaTime, SoundManager& soundMgr) {
    if (!isAlive) return;
    stateTime += deltaTime;
 
    if (hitStunTime > 0) {
        hitStunTime -= deltaTime;
        if (hitStunTime <= 0) {
            setState(EnemyState::IDLE);
        }
    }
 
    if (attackCooldown > 0) {
        attackCooldown -= deltaTime;
    }
 
    if (detectPlayer()) {
        canSeePlayer = castRayToPlayer();
        updateFacingDirection();

        // 随机播放通用恶魔叫声 
        static double growlTimer = 0;
        growlTimer += deltaTime;

        if (growlTimer > 3.0 && canSeePlayer) { 
            if (rand() % 100 < 35) { // 35%概率
                if (soundMgr.playRandomSound(SoundType::SFX_DEMON_GROWL)) {
                }
                growlTimer = 0;
            }
        }
    }
    else {
        canSeePlayer = false;
    }
 
    updateState(deltaTime);
    updateTexture();
}

bool Enemy::castRayToPlayer() {
    if (!playerRef) return false;

    double playerX = playerRef->getX();
    double playerY = playerRef->getY();

    return castRay(posX, posY, playerX, playerY);
}

bool Enemy::castRay(double startX, double startY, double endX, double endY) {
    if (!worldMap) return false;

    // 计算射线方向
    double dx = endX - startX;
    double dy = endY - startY;
    double distance = sqrt(dx * dx + dy * dy);

    if (distance > rayDistance) return false;

    // 归一化方向向量
    dx /= distance;
    dy /= distance;
 
    double step = 0.1;
    double currentX = startX;
    double currentY = startY;

    // 沿射线检测
    for (double t = 0; t < distance; t += step) {
        currentX = startX + dx * t;
        currentY = startY + dy * t;
 
        if (currentX < 0 || currentX >= mapWidth || currentY < 0 || currentY >= mapHeight) {
            return false;
        }
 
        int mapX = static_cast<int>(currentX);
        int mapY = static_cast<int>(currentY);

        if (mapX >= 0 && mapX < mapWidth && mapY >= 0 && mapY < mapHeight) {
            if (worldMap[mapX * mapHeight + mapY] != 0) {
                return false;  
            }
        }
    }

    return true;  
}

bool Enemy::detectPlayer() {
    if (!playerRef) return false;

    double distance = getDistanceToPlayer();
    isPlayerInRange = (distance <= detectionRange);

    if (isPlayerInRange) {
        canSeePlayer = castRayToPlayer();
    }
    else {
        canSeePlayer = false;
    }

    return canSeePlayer;
}

double Enemy::getDistanceToPlayer() const {
    if (!playerRef) return 999.0;

    double dx = playerRef->getX() - posX;
    double dy = playerRef->getY() - posY;
    return sqrt(dx * dx + dy * dy);
}

void Enemy::updateFacingDirection() {
    if (!playerRef) return;

    double dx = playerRef->getX() - posX;
    double dy = playerRef->getY() - posY;
    double distance = sqrt(dx * dx + dy * dy);

    if (distance > 0.01) {
        dirX = dx / distance;
        dirY = dy / distance;
        angleToPlayer = atan2(dy, dx);
    }
}

void Enemy::updateMovement(double deltaTime) {
    if (!canSeePlayer || !isPlayerInRange) return;

    // 计算移动方向
    double dx = playerRef->getX() - posX;
    double dy = playerRef->getY() - posY;
    double distance = sqrt(dx * dx + dy * dy);

    if (distance > attackRange) {
        // 归一化方向向量
        dx /= distance;
        dy /= distance;
 
        double newX = posX + dx * moveSpeed * deltaTime;
        double newY = posY + dy * moveSpeed * deltaTime;

        // 检查碰撞
        if (!checkCollision(newX, posY)) {
            posX = newX;
        }
        if (!checkCollision(posX, newY)) {
            posY = newY;
        }
    }
}

void Enemy::moveTowardsPlayer(double deltaTime) {
    updateMovement(deltaTime);
}

bool Enemy::checkCollision(double newX, double newY) const {
    if (!worldMap) return false;
 
    if (newX < 0 || newX >= mapWidth || newY < 0 || newY >= mapHeight) {
        return true;
    }
 
    int mapX = static_cast<int>(newX);
    int mapY = static_cast<int>(newY);

    if (mapX < 0 || mapX >= mapWidth || mapY < 0 || mapY >= mapHeight) {
        return true;
    }

    return worldMap[mapX * mapHeight + mapY] != 0;
}

void Enemy::updateAttack(double deltaTime) {
    if (stateTime >= 0.5) {  
        if (isPlayerInAttackRange()) {
            performAttack();
        }
 
        attackCooldown = maxAttackCooldown;
        setState(EnemyState::MOVING);
    }
}

void Enemy::performAttack() {
    if (!playerRef || !isPlayerInAttackRange() || !soundManagerRef) return;
 
    playerRef->takeDamage(attackDamage, *soundManagerRef);
}

bool Enemy::isPlayerInAttackRange() const {
    if (!playerRef) return false;

    double distance = getDistanceToPlayer();
    return distance <= attackRange;
}

void Enemy::setState(EnemyState newState) {
    if (currentState != newState) {
        onStateExit(currentState);
        currentState = newState;
        stateTime = 0.0;
        onStateEnter(newState);
    }
}

void Enemy::updateState(double deltaTime) {
    // 子类可以重写此方法来添加特定的状态逻辑
}

void Enemy::onStateEnter(EnemyState state) {
    switch (state) {
    case EnemyState::IDLE:
        break;
    case EnemyState::MOVING:
        break;
    case EnemyState::ATTACKING:
        isAttacking = true;
        break;
    case EnemyState::HIT:
        hitStunTime = maxHitStunTime;
        break;
    case EnemyState::DEAD:
        break;
    }
}

void Enemy::onStateExit(EnemyState state) {
    switch (state) {
    case EnemyState::ATTACKING:
        isAttacking = false;
        break;
    default:
        break;
    }
}

void Enemy::takeDamage(double damage, SoundManager& soundMgr) {
    if (!isAlive) return;

    health -= damage;
     
    if (health <= 0) {
        health = 0;
        bool soundResult = soundMgr.playRandomSound(SoundType::SFX_DEMON_DEATH);
        die();
    }
    else {
        bool soundResult = soundMgr.playRandomSound(SoundType::SFX_DEMON_HURT);

        hitStunTime = maxHitStunTime;
        setState(EnemyState::HIT);
    }
}

void Enemy::die() {
    isAlive = false;
    setState(EnemyState::DEAD);
}

void Enemy::render() {
    // 基类不实现具体的渲染逻辑
}

void Enemy::updateTexture() {
    switch (currentState) {
    case EnemyState::IDLE:
        currentTexture = idleTexture;
        break;
    case EnemyState::MOVING:
        currentTexture = movingTexture;
        break;
    case EnemyState::ATTACKING:
        currentTexture = attackingTexture;
        break;
    case EnemyState::HIT:
        currentTexture = hitTexture;
        break;
    case EnemyState::DEAD:
        currentTexture = deadTexture;
        break;
    }
}

void Enemy::setPosition(double x, double y) {
    posX = x;
    posY = y;
}

void Enemy::setDirection(double dirX, double dirY) {
    this->dirX = dirX;
    this->dirY = dirY;
}

void Enemy::setHealth(double hp) {
    health = std::clamp(hp, 0.0, maxHealth);
    isAlive = (health > 0);

    if (!isAlive) {
        setState(EnemyState::DEAD);
    }
}
