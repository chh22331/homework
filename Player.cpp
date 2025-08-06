#include "Player.h"
#include "Render.h"
#include <iostream>
#include <algorithm>
#include <cstring>
#include <fstream>       
#include <filesystem>    
#include <cmath>      

Player::Player()
    : posX(0.0), posY(0.0), dirX(-1.0), dirY(0.0), planeX(0.0), planeY(0.66)
    , velocityX(0.0), velocityY(0.0)
    , moveSpeed(Config::PLAYER_MOVE_SPEED), rotateSpeed(Config::PLAYER_ROTATE_SPEED)
    , accelerationSpeed(25.0), decelerationSpeed(25.0)
    , health(100.0), maxHealth(100.0), ammo(30), maxAmmo(120)
    , lastShotTime(0.0), fireRate(0.15), shotDamage(50.0), shotRange(50.0)
    , isAlive(true), canShoot(true)
    , invulnerabilityTime(0.0), maxInvulnerabilityTime(1.0)
    , worldMap(nullptr), mapWidth(64), mapHeight(64)
    , isReloading(false), reloadTime(0.0), maxReloadTime(1.5)
    , currentWeaponFrame(0), weaponAnimTimer(0.0)
    , walkBobTimer(0.0), walkBobAmount(0.02), currentBobOffset(0.0)
    , rendererRef(nullptr)
    , shotWidth(2.0), shotLength(15.0)
{
    bullets.reserve(100);
 
    weaponIdle.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
    weaponReload1.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
    weaponReload2.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
    weaponReload3.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
    currentWeaponTexture.resize(Config::TEX_WIDTH * Config::TEX_HEIGHT);
}

Player::~Player() {
    bullets.clear();
}
 
bool Player::initialize(double startX, double startY, double startDirX, double startDirY) {
    setPosition(startX, startY);
    setDirection(startDirX, startDirY);
    reset();
    return true;
}
 
void Player::setWorldMap(int* map, int width, int height) {
    worldMap = map;
    mapWidth = width;
    mapHeight = height;
}
 
void Player::handleMovement(double deltaTime, const Input& input) {
    bool hasForwardInput = input.isKeyDown(Config::KEY_MOVE_FORWARD);
    bool hasBackwardInput = input.isKeyDown(Config::KEY_MOVE_BACKWARD);
    bool hasLeftInput = input.isKeyDown(Config::KEY_MOVE_LEFT);
    bool hasRightInput = input.isKeyDown(Config::KEY_MOVE_RIGHT);

    bool hasAnyMovementInput = hasForwardInput || hasBackwardInput || hasLeftInput || hasRightInput;

    if (hasAnyMovementInput) {
        double accel = accelerationSpeed * deltaTime;
        double targetVelX = 0.0;
        double targetVelY = 0.0;
 
        if (hasForwardInput) {
            targetVelX += dirX * moveSpeed;
            targetVelY += dirY * moveSpeed;
        }
        if (hasBackwardInput) {
            targetVelX -= dirX * moveSpeed;
            targetVelY -= dirY * moveSpeed;
        }
 
        if (hasLeftInput) {
            targetVelX -= planeX * moveSpeed;
            targetVelY -= planeY * moveSpeed;
        }
        if (hasRightInput) {
            targetVelX += planeX * moveSpeed;
            targetVelY += planeY * moveSpeed;
        }
 
        double targetSpeed = sqrt(targetVelX * targetVelX + targetVelY * targetVelY);
        if (targetSpeed > moveSpeed) {
            targetVelX = (targetVelX / targetSpeed) * moveSpeed;
            targetVelY = (targetVelY / targetSpeed) * moveSpeed;
        }
 
        double velDiffX = targetVelX - velocityX;
        double velDiffY = targetVelY - velocityY;
 
        if (abs(velDiffX) > accel) {
            velocityX += (velDiffX > 0 ? accel : -accel);
        }
        else {
            velocityX = targetVelX;
        }

        if (abs(velDiffY) > accel) {
            velocityY += (velDiffY > 0 ? accel : -accel);
        }
        else {
            velocityY = targetVelY;
        }
    }
    else {
        double decel = decelerationSpeed * deltaTime;
        double minSpeed = 0.1;

        if (abs(velocityX) < minSpeed && abs(velocityY) < minSpeed) {
            velocityX = 0.0;
            velocityY = 0.0;
        }
        else {
            if (velocityX > 0) {
                velocityX = max(0.0, velocityX - decel);
            }
            else if (velocityX < 0) {
                velocityX = min(0.0, velocityX + decel);
            }

            if (velocityY > 0) {
                velocityY = max(0.0, velocityY - decel);
            }
            else if (velocityY < 0) {
                velocityY = min(0.0, velocityY + decel);
            }
        }
    }
 
    double newX = posX + velocityX * deltaTime;
    double newY = posY + velocityY * deltaTime;
 
    if (!checkCollision(newX, posY)) {
        posX = newX;
    }
    else {
        velocityX = 0.0;
    }

    if (!checkCollision(posX, newY)) {
        posY = newY;
    }
    else {
        velocityY = 0.0;
    }
}
 
void Player::update(double deltaTime, const Input& input, SoundManager& soundMgr) {
    if (!isAlive) return;
 
    if (invulnerabilityTime > 0.0) {
        invulnerabilityTime -= deltaTime;
    }
 
    handleMovement(deltaTime, input);
 
    bool isMoving = input.isKeyDown(Config::KEY_MOVE_FORWARD) ||
        input.isKeyDown(Config::KEY_MOVE_BACKWARD) ||
        input.isKeyDown(Config::KEY_MOVE_LEFT) ||
        input.isKeyDown(Config::KEY_MOVE_RIGHT);

    if (isMoving && (lastFootstepTime <= 0)) {
        soundMgr.playSound(SoundType::SFX_FOOTSTEP);
        lastFootstepTime = 0.5;
    }
    lastFootstepTime -= deltaTime;
 
    updateViewBob(deltaTime);
    handleRotation(deltaTime, input);
    handleShooting(deltaTime, input, soundMgr);
    updateBullets(deltaTime);
    updateReload(deltaTime);
    updateWeaponAnimation(deltaTime);
}
 
void Player::handleRotation(double deltaTime, const Input& input) {
    double rotSpeed = rotateSpeed * deltaTime;
 
    if (input.isKeyDown(Config::KEY_ROTATE_LEFT)) {
        double oldDirX = dirX;
        dirX = dirX * cos(rotSpeed) - dirY * sin(rotSpeed);
        dirY = oldDirX * sin(rotSpeed) + dirY * cos(rotSpeed);
        double oldPlaneX = planeX;
        planeX = planeX * cos(rotSpeed) - planeY * sin(rotSpeed);
        planeY = oldPlaneX * sin(rotSpeed) + planeY * cos(rotSpeed);
    }
    if (input.isKeyDown(Config::KEY_ROTATE_RIGHT)) {
        double oldDirX = dirX;
        dirX = dirX * cos(-rotSpeed) - dirY * sin(-rotSpeed);
        dirY = oldDirX * sin(-rotSpeed) + dirY * cos(-rotSpeed);
        double oldPlaneX = planeX;
        planeX = planeX * cos(-rotSpeed) - planeY * sin(-rotSpeed);
        planeY = oldPlaneX * sin(-rotSpeed) + planeY * cos(-rotSpeed);
    }
    if (input.getMouseDeltaX() != 0) {
        double mouseRotation = input.getMouseDeltaXf() * Config::MOUSE_ROTATE_FACTOR * deltaTime;
        double oldDirX = dirX;
        dirX = dirX * cos(-mouseRotation) - dirY * sin(-mouseRotation);
        dirY = oldDirX * sin(-mouseRotation) + dirY * cos(-mouseRotation);
        double oldPlaneX = planeX;
        planeX = planeX * cos(-mouseRotation) - planeY * sin(-mouseRotation);
        planeY = oldPlaneX * sin(-mouseRotation) + planeY * cos(-mouseRotation);
    }
}
 
bool Player::checkCollision(double newX, double newY) const {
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
 
void Player::handleShooting(double deltaTime, const Input& input, SoundManager& soundMgr) {
    updateReload(deltaTime);
    updateWeaponAnimation(deltaTime);

    if (input.isMouseLeftPressed() && !isReloading && hasAmmo()) {
        shootArea(soundMgr); 
    }
}
 
void Player::shoot() {
    if (!canShoot || !hasAmmo()) return;

    bullets.emplace_back(posX, posY, dirX, dirY, 20.0, shotDamage, 3.0);
    ammo--;
    lastShotTime = 0.0;
    canShoot = false;
}
 
void Player::updateBullets(double deltaTime) {
    for (auto& bullet : bullets) {
        if (!bullet.active) continue;
 
        bullet.x += bullet.dirX * bullet.speed * deltaTime;
        bullet.y += bullet.dirY * bullet.speed * deltaTime;
        bullet.lifetime -= deltaTime;
 
        if (bullet.lifetime <= 0 || checkCollision(bullet.x, bullet.y)) {
            bullet.active = false;
        }
    }
 
    bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
        [](const Bullet& b) { return !b.active; }), bullets.end());
}
 
void Player::takeDamage(double damage, SoundManager& soundMgr) {
    if (!isAlive || isInvulnerable()) return;

    health -= damage;
    soundMgr.playSound(SoundType::SFX_PLAYER_HURT);
    invulnerabilityTime = maxInvulnerabilityTime;

    if (health <= 0) {
        health = 0;
        isAlive = false;
    }
}
 
void Player::takeDamage(double damage) {
    if (!isAlive || isInvulnerable()) return;

    health -= damage;

    if (health <= 0) {
        health = 0;
        isAlive = false;
    }
    else {
        invulnerabilityTime = maxInvulnerabilityTime;
    }
}
 
void Player::heal(double amount) {
    if (!isAlive) return;
    health = min(maxHealth, health + amount);
}
 
bool Player::isInvulnerable() const {
    return invulnerabilityTime > 0.0;
}
 
void Player::addAmmo(int amount) {
    ammo = min(maxAmmo, ammo + amount);
}
 
bool Player::hasAmmo() const {
    return ammo > 0;
}
 
void Player::setPosition(double x, double y) {
    posX = x;
    posY = y;
}
 
void Player::setDirection(double dirX, double dirY) {
    this->dirX = dirX;
    this->dirY = dirY;
 
    planeX = -dirY * 0.66;
    planeY = dirX * 0.66;
}
 
void Player::setHealth(double hp) {
    health = std::clamp(hp, 0.0, maxHealth);
    isAlive = (health > 0);
}
 
void Player::setAmmo(int bullets) {
    ammo = std::clamp(bullets, 0, maxAmmo);
}
 
void Player::reset() {
    health = maxHealth;
    ammo = maxAmmo;
    isAlive = true;
    canShoot = true;
    velocityX = velocityY = 0.0;
    invulnerabilityTime = 0.0;
    lastShotTime = 0.0;
    bullets.clear();
}
 
void Player::renderDebugInfo() const {
    settextcolor(WHITE);
    setbkmode(TRANSPARENT);
 
    TCHAR debugInfo[256];
    _stprintf_s(debugInfo, _T("生命: %.0f/%.0f | 弹药: %d/%d | 位置: (%.1f, %.1f) | 速度: (%.1f, %.1f)"),
        health, maxHealth, ammo, maxAmmo, posX, posY, velocityX, velocityY);
    outtextxy(10, 50, debugInfo);
 
    TCHAR moveInfo[128];
    _stprintf_s(moveInfo, _T("加速度: %.1f | 减速度: %.1f | 最大速度: %.1f"),
        accelerationSpeed, decelerationSpeed, moveSpeed);
    outtextxy(10, 90, moveInfo);
 
    TCHAR statusInfo[128];
    _stprintf_s(statusInfo, _T("存活: %s | 可射击: %s | 无敌: %s | 子弹数: %d"),
        isAlive ? _T("是") : _T("否"),
        canShoot ? _T("是") : _T("否"),
        isInvulnerable() ? _T("是") : _T("否"),
        static_cast<int>(bullets.size()));
    outtextxy(10, 70, statusInfo);
}
 
void Player::setRenderer(Renderer* renderer) {
    rendererRef = renderer;
    loadWeaponTextures();
}
 
bool Player::loadWeaponTextures() {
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
 
    auto loadTexture = [](const std::string& filename, std::vector<COLORREF>& textureData) -> bool {
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "[Player] 错误: 无法打开武器纹理 - " << filename << std::endl;
            return false;
        }
 
        int width, height;
        file.read(reinterpret_cast<char*>(&width), sizeof(int));
        file.read(reinterpret_cast<char*>(&height), sizeof(int));

        if (width != Config::TEX_WIDTH || height != Config::TEX_HEIGHT) {
            std::cerr << "[Player] 错误: 武器纹理尺寸不匹配 - " << filename << std::endl;
            file.close();
            return false;
        }
 
        file.read(reinterpret_cast<char*>(textureData.data()),
            textureData.size() * sizeof(COLORREF));

        if (file.fail()) {
            std::cerr << "[Player] 错误: 读取武器纹理失败 - " << filename << std::endl;
            file.close();
            return false;
        }
 
        for (auto& color : textureData) {
            BYTE b = GetRValue(color);
            BYTE g = GetGValue(color);
            BYTE r = GetBValue(color);
            color = RGB(r, g, b);
        }

        file.close();
        return true;
    };
 
    std::string weaponIdleName = "weapon_0.tex";
    std::string weaponReload1Name = "weapon_r1.tex";
    std::string weaponReload2Name = "weapon_r2.tex";
    std::string weaponReload3Name = "weapon_f.tex";

    bool texturesLoaded = false;
 
    for (const auto& path : possiblePaths) {
        if (loadTexture(path + weaponIdleName, weaponIdle) &&
            loadTexture(path + weaponReload1Name, weaponReload1) &&
            loadTexture(path + weaponReload2Name, weaponReload2) &&
            loadTexture(path + weaponReload3Name, weaponReload3)) {
            texturesLoaded = true;
            break;
        }
    }

    if (texturesLoaded) {
        currentWeaponTexture = weaponIdle;
    }
    else {
        std::fill(weaponIdle.begin(), weaponIdle.end(), RGB(128, 128, 128));
        std::fill(weaponReload1.begin(), weaponReload1.end(), RGB(100, 100, 100));
        std::fill(weaponReload2.begin(), weaponReload2.end(), RGB(80, 80, 80));
        std::fill(weaponReload3.begin(), weaponReload3.end(), RGB(80, 80, 80));
        currentWeaponTexture = weaponIdle;
        texturesLoaded = true;
    }

    return texturesLoaded;
}
 
void Player::updateWeaponAnimation(double deltaTime) {
    if (!isReloading) {
        currentWeaponTexture = weaponIdle;
        return;
    }

    weaponAnimTimer += deltaTime;
 
    double frameTime = maxReloadTime / 4.0;

    if (weaponAnimTimer < frameTime) {
        currentWeaponTexture = weaponReload3;
    }
    else if (weaponAnimTimer < frameTime * 2) {
        currentWeaponTexture = weaponReload1;
    }
    else if (weaponAnimTimer < frameTime * 3) {
        currentWeaponTexture = weaponReload2;
    }
    else {
        currentWeaponTexture = weaponReload1;
    }
}
 
void Player::updateReload(double deltaTime) {
    if (!isReloading) return;

    reloadTime += deltaTime;
    if (reloadTime >= maxReloadTime) {
        isReloading = false;
        reloadTime = 0.0;
        weaponAnimTimer = 0.0;
        canShoot = true;
        currentWeaponTexture = weaponIdle;
    }
}
 
void Player::updateViewBob(double deltaTime) {
    double speed = sqrt(velocityX * velocityX + velocityY * velocityY);

    if (speed > 0.1) {
        walkBobTimer += deltaTime * speed * 3.0;
        currentBobOffset = sin(walkBobTimer) * walkBobAmount * speed;
    }
    else {
        currentBobOffset *= 0.95;
        if (abs(currentBobOffset) < 0.001) {
            currentBobOffset = 0.0;
            walkBobTimer = 0.0;
        }
    }
}
 
void Player::shootArea(SoundManager& soundMgr) {
    if (!canShoot || !hasAmmo() || isReloading || !rendererRef) return;
 
    soundMgr.playSound(SoundType::SFX_GUN_SHOT);
    std::vector<Enemy*> enemies = rendererRef->getActiveEnemies();
    int hitCount = 0;

    for (Enemy* enemy : enemies) {
        if (!enemy || !enemy->getIsAlive()) continue;
 
        double dx = enemy->getX() - posX;
        double dy = enemy->getY() - posY;
        double distance = sqrt(dx * dx + dy * dy);
 
        if (distance > shotLength) continue;
 
        double dotProduct = dx * dirX + dy * dirY;
        if (dotProduct <= 0) continue;
 
        double crossProduct = dx * dirY - dy * dirX;
        double perpDistance = abs(crossProduct);

        if (perpDistance <= shotWidth / 2.0) {
            bool blocked = false;
            int steps = static_cast<int>(distance * 2);
            for (int i = 1; i <= steps; i++) {
                double t = static_cast<double>(i) / steps;
                double checkX = posX + dx * t;
                double checkY = posY + dy * t;

                if (checkCollision(checkX, checkY)) {
                    blocked = true;
                    break;
                }
            }

            if (!blocked) {
                enemy->takeDamage(shotDamage, soundMgr);
                hitCount++;
            }
        }
    }
 
    ammo--;
    isReloading = true;
    canShoot = false;
    reloadTime = 0.0;
    weaponAnimTimer = 0.0;
}
 
void Player::renderWeapon() const {
    if (!rendererRef || currentWeaponTexture.empty()) {
        return;
    }

    rendererRef->renderWeaponHUD(currentWeaponTexture, currentBobOffset);
}






