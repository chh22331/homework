#include "SoundManager.h"
#include "Enemy.h" 
#include <iostream>
#include <filesystem>
#include <algorithm>
#include <thread>
#include <chrono>

namespace fs = std::filesystem;

SoundManager::SoundManager()
    : initialized(false)
    , enabled(true)
    , masterVolume(100)
    , bgmVolume(50)
    , sfxVolume(100)
    , currentBGM(SoundType::BGM_MAIN_MENU)
    , isBGMPlaying(false)
    , isUsingPlaySoundAPI(false)
    , nextAlias(1000)
    , randomEngine(std::random_device{}())
    , randomDist(0, 100)
{
    // 获取音效目录路径
    char appPath[MAX_PATH];
    GetModuleFileNameA(NULL, appPath, MAX_PATH);
    std::string path(appPath);
    size_t lastSlash = path.find_last_of("\\/");
    if (lastSlash != std::string::npos) {
        path = path.substr(0, lastSlash);
        size_t doomSlayerPos = path.find("DoomSlayer");
        if (doomSlayerPos != std::string::npos) {
            path = path.substr(0, doomSlayerPos + 10); 
        }
    }
    soundDirectory = path + "\\resources\\sounds";
}

SoundManager::~SoundManager() {
    cleanup();
}

std::string SoundManager::getAudioFileType(const std::string& filename) {
    std::string extension = filename.substr(filename.find_last_of('.') + 1);
    std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

    if (extension == "mp3") {
        return "MPEGVideo";  
    }
    else if (extension == "wav") {
        return "waveaudio";
    }
}

bool SoundManager::initialize() {
    try {
        // 创建音效目录
        if (!fs::exists(soundDirectory)) {
            fs::create_directories(soundDirectory);
            std::cout << "[SoundManager] 创建音效目录: " << soundDirectory << std::endl;
        }

        bool success = true;

        // BGM音效 
        success &= loadSound(SoundType::BGM_MAIN_MENU, "bgm_menu.wav", true, 25); 
        success &= loadSound(SoundType::BGM_GAME, "bgm_game.wav", true, 25); 

        // 武器音效 
        success &= loadSound(SoundType::SFX_GUN_SHOT, "gun_shot_reload.wav", false, 90);

        // 玩家音效 
        success &= loadSound(SoundType::SFX_PLAYER_HURT, "player_hurt.wav", false, 85);
        success &= loadSound(SoundType::SFX_PLAYER_DEATH, "player_death.wav", false, 100);
        success &= loadSound(SoundType::SFX_FOOTSTEP, "footstep.wav", false, 50);

        // 游戏事件音效 
        success &= loadSound(SoundType::SFX_VICTORY, "victory.wav", false, 95);
        success &= loadSound(SoundType::SFX_PICKUP, "pickup.wav", false, 80);
        success &= loadSound(SoundType::SFX_DOOR, "door.wav", false, 85);
        success &= loadSound(SoundType::SFX_BUTTON_CLICK, "button_click.wav", false, 100);

        // 恶魔音效 
        success &= loadSound(SoundType::SFX_DEMON_GROWL, "demon_growl1.wav", false, 130);  // 显著提高
        success &= loadSound(SoundType::SFX_DEMON_HURT, "demon_hurt1.wav", false, 120);    // 显著提高
        success &= loadSound(SoundType::SFX_DEMON_DEATH, "demon_death1.wav", false, 140);  // 最高音量

        // 加载随机恶魔音效组
        loadRandomSoundGroup(SoundType::SFX_DEMON_GROWL, { "demon_growl1.wav", "demon_growl2.wav", "demon_growl3.wav" });
        loadRandomSoundGroup(SoundType::SFX_DEMON_HURT, { "demon_hurt1.wav", "demon_hurt2.wav" });
        loadRandomSoundGroup(SoundType::SFX_DEMON_DEATH, { "demon_death1.wav", "demon_death2.wav" });

        initialized = success;

        if (initialized) {
            listLoadedSounds();
        }
        else {
            std::cout << "[SoundManager] 音效系统初始化失败，某些音效文件可能缺失" << std::endl;
        }

        return initialized;
    }
    catch (const std::exception& e) {
        std::cerr << "[SoundManager] 初始化异常: " << e.what() << std::endl;
        return false;
    }
}

void SoundManager::cleanup() {
    if (initialized) {
        stopAllSounds();

        // 关闭所有MCI设备
        for (const auto& pair : sounds) {
            std::string command = "close " + std::to_string(pair.second.alias);
            mciSendStringA(command.c_str(), nullptr, 0, nullptr);
        }
 
        for (const auto& pair : filenameToAlias) {
            std::string command = "close " + std::to_string(pair.second);
            mciSendStringA(command.c_str(), nullptr, 0, nullptr);
        }

        sounds.clear();
        randomSounds.clear();
        filenameToAlias.clear();  
        initialized = false;
        isBGMPlaying = false;
        isUsingPlaySoundAPI = false;
    }
}

bool SoundManager::loadSound(SoundType type, const std::string& filename, bool loop, int volume) {
    if (!enabled) return true; // 如果音效被禁用，认为加载成功

    std::string fullPath = getSoundPath(filename);
 
    if (!fs::exists(fullPath)) {
        std::cout << "[SoundManager] 音效文件不存在: " << fullPath << std::endl;
        return false;
    }

    DWORD alias = nextAlias++;

    // 获取文件类型
    std::string audioType = getAudioFileType(filename);
    std::string extension = filename.substr(filename.find_last_of('.') + 1);
    std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

    // 构建MCI打开命令
    std::string openCommand;
    if (extension == "mp3") {
        // MP3文件使用特殊的打开方式
        openCommand = "open \"" + fullPath + "\" alias " + std::to_string(alias);
    }
    else {
        // 其他格式文件使用标准方式
        openCommand = "open \"" + fullPath + "\" type " + audioType + " alias " + std::to_string(alias);
    }

    MCIERROR result = mciSendStringA(openCommand.c_str(), nullptr, 0, nullptr);

    if (result != 0) {
        char errorBuffer[256];
        mciGetErrorStringA(result, errorBuffer, sizeof(errorBuffer));
        std::cerr << "[SoundManager] 无法加载音效 " << filename << " (类型: " << audioType << "): " << errorBuffer << std::endl;

        // 如果是MP3文件加载失败，尝试指定类型
        if (extension == "mp3") {
            openCommand = "open \"" + fullPath + "\" type MPEGVideo alias " + std::to_string(alias);
            result = mciSendStringA(openCommand.c_str(), nullptr, 0, nullptr);

            if (result != 0) {
                mciGetErrorStringA(result, errorBuffer, sizeof(errorBuffer));
                std::cerr << "[SoundManager] 使用 MPEGVideo 类型无法加载 MP3: " << errorBuffer << std::endl;
                std::cout << "[SoundManager] 注意：系统可能不支持 MP3 播放，请考虑使用 WAV 格式" << std::endl;
                return false;
            }
        }
        else if (audioType != "waveaudio") {
            // 非MP3文件尝试使用waveaudio
            openCommand = "open \"" + fullPath + "\" type waveaudio alias " + std::to_string(alias);
            result = mciSendStringA(openCommand.c_str(), nullptr, 0, nullptr);

            if (result != 0) {
                mciGetErrorStringA(result, errorBuffer, sizeof(errorBuffer));
                std::cerr << "[SoundManager] 使用 waveaudio 类型无法加载音效: " << errorBuffer << std::endl;
                return false;
            }
            audioType = "waveaudio";
        }
        else {
            return false;
        }
    }

    // 存储音效信息
    SoundInfo info;
    info.filename = filename;
    info.isLooping = loop;
    info.volume = volume;
    info.alias = alias;

    sounds[type] = info;
    return true;
}

bool SoundManager::loadRandomSoundGroup(SoundType baseType, const std::vector<std::string>& filenames) {
    randomSounds[baseType] = filenames;

    // 为每个文件创建MCI别名并建立映射
    for (const auto& filename : filenames) {
        std::string fullPath = getSoundPath(filename);
        if (fs::exists(fullPath)) {
            DWORD alias = nextAlias++;
            std::string audioType = getAudioFileType(filename);
            std::string extension = filename.substr(filename.find_last_of('.') + 1);
            std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

            std::string openCommand;
            if (extension == "mp3") {
                openCommand = "open \"" + fullPath + "\" alias " + std::to_string(alias);
            }
            else {
                openCommand = "open \"" + fullPath + "\" type " + audioType + " alias " + std::to_string(alias);
            }

            MCIERROR result = mciSendStringA(openCommand.c_str(), nullptr, 0, nullptr);

            if (result == 0) {
                // 建立文件名到别名的映射
                filenameToAlias[filename] = alias;
            }
            else {
                // 尝试替代方式
                if (extension == "mp3") {
                    openCommand = "open \"" + fullPath + "\" type MPEGVideo alias " + std::to_string(alias);
                    result = mciSendStringA(openCommand.c_str(), nullptr, 0, nullptr);
                }
                else if (audioType != "waveaudio") {
                    openCommand = "open \"" + fullPath + "\" type waveaudio alias " + std::to_string(alias);
                    result = mciSendStringA(openCommand.c_str(), nullptr, 0, nullptr);
                }

                if (result == 0) {
                    filenameToAlias[filename] = alias;
                }
                else {
                    char errorBuffer[256];
                    mciGetErrorStringA(result, errorBuffer, sizeof(errorBuffer));
                    std::cerr << "[SoundManager] 无法加载随机音效文件: " << filename << " - " << errorBuffer << std::endl;
                }
            }
        }
        else {
            std::cout << "[SoundManager] 随机音效文件不存在: " << fullPath << std::endl;
        }
    }

    return true;
}
 
bool SoundManager::playBGM(SoundType bgmType) {
    if (bgmType != SoundType::BGM_MAIN_MENU && bgmType != SoundType::BGM_GAME) {
        return false;
    }

    if (isBGMPlaying && currentBGM == bgmType) {
        return true;
    }

    auto it = sounds.find(bgmType);
    if (it == sounds.end()) return false;

    const SoundInfo& info = it->second;
 
    if (isBGMPlaying) {
        PlaySoundA(NULL, NULL, 0);
 
        auto currentIt = sounds.find(currentBGM);
        if (currentIt != sounds.end()) {
            std::string stopCmd = "stop " + std::to_string(currentIt->second.alias);
            mciSendStringA(stopCmd.c_str(), nullptr, 0, nullptr);
        }
 
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        isBGMPlaying = false;
        isUsingPlaySoundAPI = false;
    }

    // 使用MCI系统播放BGM
    std::string stopCommand = "stop " + std::to_string(info.alias);
    mciSendStringA(stopCommand.c_str(), nullptr, 0, nullptr);

    std::string seekCommand = "seek " + std::to_string(info.alias) + " to start";
    mciSendStringA(seekCommand.c_str(), nullptr, 0, nullptr);

    // 设置音量
    std::string extension = info.filename.substr(info.filename.find_last_of('.') + 1);
    std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

    if (extension != "mp3") {
        DWORD volume = getVolumeForType(bgmType);
        std::string volumeCommand = "setaudio " + std::to_string(info.alias) + " volume to " + std::to_string(volume);
        mciSendStringA(volumeCommand.c_str(), nullptr, 0, nullptr);
    }

    // 使用MCI的repeat命令实现循环播放
    std::string playCommand = "play " + std::to_string(info.alias) + " repeat";
    MCIERROR result = mciSendStringA(playCommand.c_str(), nullptr, 0, nullptr);

    if (result == 0) {
        currentBGM = bgmType;
        isBGMPlaying = true;
        isUsingPlaySoundAPI = false;
        return true;
    }
    else {
        // 如果repeat失败，尝试普通播放
        playCommand = "play " + std::to_string(info.alias);
        result = mciSendStringA(playCommand.c_str(), nullptr, 0, nullptr);

        if (result == 0) {
            currentBGM = bgmType;
            isBGMPlaying = true;
            isUsingPlaySoundAPI = false;
            std::cout << "[SoundManager] 成功使用MCI播放BGM(非循环): " << info.filename << std::endl;
            return true;
        }
        else {
            char errorBuffer[256];
            mciGetErrorStringA(result, errorBuffer, sizeof(errorBuffer));
            std::cerr << "[SoundManager] BGM播放失败: " << errorBuffer << std::endl;
            return false;
        }
    }
}
 
bool SoundManager::playSound(SoundType type) {
    if (!enabled || !initialized) return false;

    // BGM类型重定向
    if (type == SoundType::BGM_MAIN_MENU || type == SoundType::BGM_GAME) {
        return playBGM(type);
    }

    auto it = sounds.find(type);
    if (it == sounds.end()) {
        std::cout << "[SoundManager] 音效未找到: " << static_cast<int>(type) << std::endl;
        return false;
    }

    const SoundInfo& info = it->second;

    // 停止并重置音频设备
    std::string stopCommand = "stop " + std::to_string(info.alias);
    mciSendStringA(stopCommand.c_str(), nullptr, 0, nullptr);

    std::string seekCommand = "seek " + std::to_string(info.alias) + " to start";
    mciSendStringA(seekCommand.c_str(), nullptr, 0, nullptr);
 
    DWORD volume = getVolumeForType(type);
 
    setWavVolumeOptimized(info.alias, volume);
 
    std::string playCommand = "play " + std::to_string(info.alias);
    MCIERROR result = mciSendStringA(playCommand.c_str(), nullptr, 0, nullptr);

    if (result != 0) {
        char errorBuffer[256];
        mciGetErrorStringA(result, errorBuffer, sizeof(errorBuffer));
        std::cerr << "[SoundManager] WAV播放失败: " << errorBuffer << std::endl;
        return false;
    }
    return true;
}

bool SoundManager::stopSound(SoundType type) {
    if (!initialized) return false;

    auto it = sounds.find(type);
    if (it == sounds.end()) return false;

    std::string command = "stop " + std::to_string(it->second.alias);
    MCIERROR result = mciSendStringA(command.c_str(), nullptr, 0, nullptr);

    // 如果停止的是当前BGM，更新状态
    if (type == currentBGM) {
        isBGMPlaying = false;
        isUsingPlaySoundAPI = false;  
    }

    return result == 0;
}

bool SoundManager::stopAllSounds() {
    if (!initialized) return false;
    PlaySoundA(NULL, NULL, 0);

    // 等待PlaySound API完成停止
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    bool success = true;
    for (const auto& pair : sounds) {
        std::string command = "stop " + std::to_string(pair.second.alias);
        MCIERROR result = mciSendStringA(command.c_str(), nullptr, 0, nullptr);
        if (result != 0) success = false;
    }

    isBGMPlaying = false;
    isUsingPlaySoundAPI = false;  
    return success;
}

bool SoundManager::stopBGM() {
    if (!isBGMPlaying) return true;
 
    PlaySoundA(NULL, NULL, 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    bool result = stopSound(currentBGM);

    isBGMPlaying = false;
    isUsingPlaySoundAPI = false;

    return result;
}
 
void SoundManager::enterEditorMode() {
    stopAllSounds();
}
 
void SoundManager::exitEditorMode() {
    playBGM(SoundType::BGM_MAIN_MENU);
}
 
void SoundManager::onGameEnd(bool isVictory) {
 
    if (isBGMPlaying) {
        stopBGM();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
 
    if (isVictory) {
        playSound(SoundType::SFX_VICTORY);
    }
    else {
        playSound(SoundType::SFX_PLAYER_DEATH);
    }
}

bool SoundManager::playRandomSound(SoundType baseType) {
    if (this == nullptr || !enabled || !initialized) {
        std::cout << "[SoundManager] playRandomSound: 系统未准备好" << std::endl;
        return false;
    }

    try {
        auto it = randomSounds.find(baseType);
        if (it == randomSounds.end() || it->second.empty()) {
            std::cout << "[SoundManager] 未找到随机音效组，尝试播放基础音效: " << static_cast<int>(baseType) << std::endl;
            return playSound(baseType);
        }

        // 随机选择一个音效文件
        int index = randomDist(randomEngine) % it->second.size();
        const std::string& filename = it->second[index];

        // 使用文件名映射查找别名
        auto aliasIt = filenameToAlias.find(filename);
        if (aliasIt == filenameToAlias.end()) {
            std::cerr << "[SoundManager] 未找到文件的别名映射: " << filename << std::endl;
            return playSound(baseType);  
        }

        DWORD alias = aliasIt->second;
 
        std::string statusCommand = "status " + std::to_string(alias) + " mode";
        char statusBuffer[256];
        MCIERROR statusResult = mciSendStringA(statusCommand.c_str(), statusBuffer, sizeof(statusBuffer), nullptr);

        if (statusResult != 0) {
            std::cerr << "[SoundManager] 无法获取设备状态，别名: " << alias << std::endl;
            return playSound(baseType);  
        }
 
        std::string stopCommand = "stop " + std::to_string(alias);
        mciSendStringA(stopCommand.c_str(), nullptr, 0, nullptr);

        std::string seekCommand = "seek " + std::to_string(alias) + " to start";
        mciSendStringA(seekCommand.c_str(), nullptr, 0, nullptr);
 
        std::string extension = filename.substr(filename.find_last_of('.') + 1);
        std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

        if (extension != "mp3") {
            DWORD volume = getVolumeForType(baseType);
            std::string volumeCommand = "setaudio " + std::to_string(alias) + " volume to " + std::to_string(volume);
            MCIERROR volumeResult = mciSendStringA(volumeCommand.c_str(), nullptr, 0, nullptr);

            if (volumeResult != 0) {
                std::cout << "[SoundManager] 音量设置失败，使用默认音量" << std::endl;
            }
        }
 
        std::string playCommand = "play " + std::to_string(alias);
        MCIERROR result = mciSendStringA(playCommand.c_str(), nullptr, 0, nullptr);

        if (result == 0) {
            return true;
        }
        else {
            char errorBuffer[256];
            mciGetErrorStringA(result, errorBuffer, sizeof(errorBuffer));
            std::cerr << "[SoundManager] 播放随机音效失败: " << filename << " - " << errorBuffer << std::endl;
            return false;
        }
    }
    catch (const std::exception& e) {
        std::cerr << "[SoundManager] playRandomSound异常: " << e.what() << std::endl;
        return false;
    }
    catch (...) {
        std::cerr << "[SoundManager] playRandomSound未知异常" << std::endl;
        return false;
    }
}

void SoundManager::playPositionalSound(SoundType type, double distance, double maxDistance) {
    if (!enabled || !initialized) return;

    double volumeMultiplier = 1.0;
    if (distance > 0 && maxDistance > 0) {
        double calculated = 1.0 - (distance / maxDistance);
        volumeMultiplier = (calculated > 0.1) ? calculated : 0.1;
    }

    auto it = sounds.find(type);
    if (it != sounds.end()) {
        std::string extension = it->second.filename.substr(it->second.filename.find_last_of('.') + 1);
        std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

        if (extension != "mp3") {
            DWORD originalVolume = getVolumeForType(type);
            DWORD adjustedVolume = static_cast<DWORD>(originalVolume * volumeMultiplier);

            std::string volumeCommand = "setaudio " + std::to_string(it->second.alias) + " volume to " + std::to_string(adjustedVolume);
            mciSendStringA(volumeCommand.c_str(), nullptr, 0, nullptr);

            playSound(type);

            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            volumeCommand = "setaudio " + std::to_string(it->second.alias) + " volume to " + std::to_string(originalVolume);
            mciSendStringA(volumeCommand.c_str(), nullptr, 0, nullptr);
        }
        else {
            playSound(type);
        }
    }
}
 
bool SoundManager::setWavVolumeOptimized(DWORD alias, DWORD volume) {
    // WAV文件音量设置的多种尝试方法（按优先级排序）
    std::string volumeCommand = "setaudio " + std::to_string(alias) + " volume to " + std::to_string(volume);
    MCIERROR result = mciSendStringA(volumeCommand.c_str(), nullptr, 0, nullptr);

    if (result == 0) {
        return true;
    }
    volumeCommand = "set " + std::to_string(alias) + " audio volume " + std::to_string(volume);
    result = mciSendStringA(volumeCommand.c_str(), nullptr, 0, nullptr);

    if (result == 0) {
        return true;
    }
 
    volumeCommand = "set " + std::to_string(alias) + " volume " + std::to_string(volume);
    result = mciSendStringA(volumeCommand.c_str(), nullptr, 0, nullptr);

    if (result == 0) {
        return true;
    }

    // 所有方法都失败
    char errorBuffer[256];
    mciGetErrorStringA(result, errorBuffer, sizeof(errorBuffer));
    std::cout << "[SoundManager] WAV音量设置失败: " << errorBuffer << std::endl;
    return false;
}

void SoundManager::setMasterVolume(int volume) {
    masterVolume = std::clamp(volume, 0, 100);

    for (const auto& pair : sounds) {
        if (isSoundPlaying(pair.first)) {
            std::string extension = pair.second.filename.substr(pair.second.filename.find_last_of('.') + 1);
            std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

            if (extension != "mp3") {
                DWORD newVolume = getVolumeForType(pair.first);
                std::string command = "setaudio " + std::to_string(pair.second.alias) + " volume to " + std::to_string(newVolume);
                mciSendStringA(command.c_str(), nullptr, 0, nullptr);
            }
        }
    }
}

void SoundManager::setBGMVolume(int volume) {
    bgmVolume = std::clamp(volume, 0, 100);

    if (isBGMPlaying) {
        auto it = sounds.find(currentBGM);
        if (it != sounds.end()) {
            std::string extension = it->second.filename.substr(it->second.filename.find_last_of('.') + 1);
            std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

            if (extension != "mp3") {
                DWORD newVolume = getVolumeForType(currentBGM);
                std::string command = "setaudio " + std::to_string(it->second.alias) + " volume to " + std::to_string(newVolume);
                mciSendStringA(command.c_str(), nullptr, 0, nullptr);
            }
        }
    }
}

void SoundManager::setSFXVolume(int volume) {
    sfxVolume = std::clamp(volume, 0, 100);
}

bool SoundManager::isBGMActive() const {
    return isBGMPlaying;
}

SoundType SoundManager::getCurrentBGM() const {
    return currentBGM;
}

bool SoundManager::isSoundPlaying(SoundType type) {
    auto it = sounds.find(type);
    if (it == sounds.end()) return false;

    std::string command = "status " + std::to_string(it->second.alias) + " mode";
    char buffer[256];
    MCIERROR result = mciSendStringA(command.c_str(), buffer, sizeof(buffer), nullptr);

    if (result == 0) {
        std::string status(buffer);
        return status.find("playing") != std::string::npos;
    }

    return false;
}

void SoundManager::listLoadedSounds() const {
    /*
    *调试用函数
    std::cout << "[SoundManager] 已加载的音效:" << std::endl;
    for (const auto& pair : sounds) {
        std::cout << "  - 类型: " << static_cast<int>(pair.first)
            << ", 文件: " << pair.second.filename
            << ", 别名: " << pair.second.alias
            << ", 循环: " << (pair.second.isLooping ? "是" : "否") << std::endl;
    }
    */
}

std::string SoundManager::getSoundPath(const std::string& filename) {
    return soundDirectory + "\\" + filename;
}

DWORD SoundManager::getVolumeForType(SoundType type) {
    int baseVolume = sounds.at(type).volume;
    int typeVolume = (type == SoundType::BGM_MAIN_MENU || type == SoundType::BGM_GAME) ? bgmVolume : sfxVolume;

    double volumeRatio = (baseVolume / 100.0) * (typeVolume / 100.0) * (masterVolume / 100.0);
    DWORD result = static_cast<DWORD>(volumeRatio * 100.0);
 
    return (((result) < (static_cast<DWORD>(1000))) ? (result) : (static_cast<DWORD>(1000)));
}

bool SoundManager::pauseSound(SoundType type) {
    auto it = sounds.find(type);
    if (it == sounds.end()) return false;

    std::string command = "pause " + std::to_string(it->second.alias);
    return mciSendStringA(command.c_str(), nullptr, 0, nullptr) == 0;
}

bool SoundManager::resumeSound(SoundType type) {
    auto it = sounds.find(type);
    if (it == sounds.end()) return false;

    std::string command = "resume " + std::to_string(it->second.alias);
    return mciSendStringA(command.c_str(), nullptr, 0, nullptr) == 0;
}

bool SoundManager::pauseBGM() {
    if (isBGMPlaying) {
        return pauseSound(currentBGM);
    }
    return false;
}

bool SoundManager::resumeBGM() {
    if (isBGMPlaying) {
        return resumeSound(currentBGM);
    }
    return false;
}

void SoundManager::fadeOutBGM(int durationMs) {
    if (!isBGMPlaying) return;

    auto it = sounds.find(currentBGM);
    if (it != sounds.end()) {
        std::string extension = it->second.filename.substr(it->second.filename.find_last_of('.') + 1);
        std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

        if (extension != "mp3") {
            int steps = 20;
            int stepDelay = durationMs / steps;
            int originalVolume = bgmVolume;

            for (int i = steps; i >= 0; i--) {
                int volume = (originalVolume * i) / steps;
                setBGMVolume(volume);
                std::this_thread::sleep_for(std::chrono::milliseconds(stepDelay));
            }

            stopBGM();
            setBGMVolume(originalVolume);
        }
        else {
            stopBGM();
        }
    }
}

void SoundManager::fadeInBGM(SoundType bgmType, int durationMs) {
    if (isBGMPlaying && currentBGM == bgmType) {
        return;
    }

    auto it = sounds.find(bgmType);
    if (it != sounds.end()) {
        std::string extension = it->second.filename.substr(it->second.filename.find_last_of('.') + 1);
        std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

        if (extension != "mp3") {
            int originalVolume = bgmVolume;
            setBGMVolume(0);

            if (playBGM(bgmType)) {
                int steps = 20;
                int stepDelay = durationMs / steps;

                for (int i = 0; i <= steps; i++) {
                    int volume = (originalVolume * i) / steps;
                    setBGMVolume(volume);
                    std::this_thread::sleep_for(std::chrono::milliseconds(stepDelay));
                }
            }
        }
        else {
            playBGM(bgmType);
        }
    }
}

bool SoundManager::reloadSounds() {
    cleanup();
    return initialize();
}

void SoundManager::onGameRestart() {
 
    stopAllSounds();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    playBGM(SoundType::BGM_GAME);
}
 
void SoundManager::onGameStart() {
    if (!isBGMPlaying || currentBGM != SoundType::BGM_GAME) {
        if (isBGMPlaying) {
            stopBGM();
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        playBGM(SoundType::BGM_GAME);
    }
}