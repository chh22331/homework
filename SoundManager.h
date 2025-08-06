/**
 * @file SoundManager.h
 * @brief 音效管理系统
 * @details 提供完整的音效播放、管理功能，支持BGM循环播放、音效播放、音量控制、
 *          位置音效、随机音效等。使用Windows MCI接口实现音频播放。
 */

#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <string>
#include <map>
#include <vector>
#include <random>

#pragma comment(lib, "winmm.lib")

//========================================================================
// 音效类型枚举
//========================================================================

/**
 * @enum SoundType
 * @brief 游戏中所有音效的类型定义
 */
enum class SoundType {
    // 背景音乐类型
    BGM_MAIN_MENU,      /**< 主菜单BGM */
    BGM_GAME,           /**< 游戏BGM */
    
    // 武器和战斗音效
    SFX_GUN_SHOT,       /**< 枪声（包含装弹音效） */
    
    // 玩家相关音效
    SFX_PLAYER_HURT,    /**< 玩家受伤 */
    SFX_PLAYER_DEATH,   /**< 玩家死亡 */
    SFX_FOOTSTEP,       /**< 脚步声 */
    
    // 游戏事件音效
    SFX_VICTORY,        /**< 胜利音效 */
    SFX_PICKUP,         /**< 拾取物品 */
    SFX_DOOR,           /**< 门开关声 */
    SFX_BUTTON_CLICK,   /**< 按钮点击声 */
    
    // 敌人音效（支持随机播放）
    SFX_DEMON_GROWL,    /**< 恶魔叫声（通用） */
    SFX_DEMON_HURT,     /**< 恶魔受伤（通用） */
    SFX_DEMON_DEATH     /**< 恶魔死亡（通用） */
};

// 前向声明
enum class EnemyType;

/**
 * @class SoundManager
 * @brief 游戏音效管理器
 * @details 负责所有音效的加载、播放、控制和管理
 */
class SoundManager {
private:
    //========================================================================
    // 音效信息结构
    //========================================================================
    
    /**
     * @struct SoundInfo
     * @brief 单个音效文件的信息
     */
    struct SoundInfo {
        std::string filename;   /**< 音效文件名 */
        bool isLooping;        /**< 是否循环播放 */
        int volume;            /**< 音量 (0-100) */
        DWORD alias;           /**< MCI设备别名 */
    };

    //========================================================================
    // 音效数据存储
    //========================================================================
    
    /** @brief 音效类型到音效信息的映射 */
    std::map<SoundType, SoundInfo> sounds;
    
    /** @brief 随机音效组存储 (文件名列表) */
    std::map<SoundType, std::vector<std::string>> randomSounds;
    
    /** @brief 文件名到MCI别名的映射 */
    std::map<std::string, DWORD> filenameToAlias;

    //========================================================================
    // 系统状态
    //========================================================================
    
    /** @brief 音效系统是否已初始化 */
    bool initialized;
    
    /** @brief 音效系统是否启用 */
    bool enabled;

    //========================================================================
    // 音量控制
    //========================================================================
    
    /** @brief 主音量 (0-100) */
    int masterVolume;
    
    /** @brief BGM音量 (0-100) */
    int bgmVolume;
    
    /** @brief 音效音量 (0-100) */
    int sfxVolume;

    //========================================================================
    // BGM状态管理
    //========================================================================
    
    /** @brief 当前播放的BGM类型 */
    SoundType currentBGM;
    
    /** @brief BGM是否正在播放 */
    bool isBGMPlaying;
    
    /** @brief 是否使用PlaySound API播放BGM */
    bool isUsingPlaySoundAPI;

    //========================================================================
    // 随机数生成
    //========================================================================
    
    /** @brief 随机数生成器 */
    std::default_random_engine randomEngine;
    
    /** @brief 随机数分布器 */
    std::uniform_int_distribution<int> randomDist;

    //========================================================================
    // 路径和别名管理
    //========================================================================
    
    /** @brief 音效文件目录路径 */
    std::string soundDirectory;
    
    /** @brief 下一个可用的MCI别名 */
    DWORD nextAlias;

    //========================================================================
    // 内部辅助方法
    //========================================================================
    
    /** @brief 加载单个音效文件 */
    bool loadSound(SoundType type, const std::string& filename, bool loop = false, int volume = 70);
    
    /** @brief 加载随机音效组 */
    bool loadRandomSoundGroup(SoundType baseType, const std::vector<std::string>& filenames);
    
    /** @brief 获取音效文件完整路径 */
    std::string getSoundPath(const std::string& filename);
    
    /** @brief 获取指定类型音效的音量 */
    DWORD getVolumeForType(SoundType type);
    
    /** @brief 获取音频文件类型 */
    std::string getAudioFileType(const std::string& filename);

public:
    //========================================================================
    // 构造和析构
    //========================================================================
    
    /** @brief 构造函数 - 初始化音效管理器 */
    SoundManager();
    
    /** @brief 析构函数 - 清理资源 */
    ~SoundManager();

    //========================================================================
    // 初始化和清理
    //========================================================================
    
    /** @brief 初始化音效系统 */
    bool initialize();
    
    /** @brief 清理音效系统 */
    void cleanup();

    //========================================================================
    // 基本播放控制
    //========================================================================
    
    /** @brief 播放指定音效 */
    bool playSound(SoundType type);
    
    /** @brief 停止指定音效 */
    bool stopSound(SoundType type);
    
    /** @brief 停止所有音效 */
    bool stopAllSounds();
    
    /** @brief 暂停指定音效 */
    bool pauseSound(SoundType type);
    
    /** @brief 恢复指定音效 */
    bool resumeSound(SoundType type);

    //========================================================================
    // BGM专用控制
    //========================================================================
    
    /** @brief 播放背景音乐 */
    bool playBGM(SoundType bgmType);
    
    /** @brief 停止背景音乐 */
    bool stopBGM();
    
    /** @brief 暂停背景音乐 */
    bool pauseBGM();
    
    /** @brief 恢复背景音乐 */
    bool resumeBGM();
    
    /** @brief 淡出背景音乐 */
    void fadeOutBGM(int durationMs = 2000);
    
    /** @brief 淡入背景音乐 */
    void fadeInBGM(SoundType bgmType, int durationMs = 2000);

    //========================================================================
    // 特殊音效播放
    //========================================================================
    
    /** @brief 播放随机音效（用于恶魔叫声等） */
    bool playRandomSound(SoundType baseType);
    
    /** @brief 播放位置音效（根据距离调整音量） */
    void playPositionalSound(SoundType type, double distance, double maxDistance = 10.0);

    //========================================================================
    // 音量控制
    //========================================================================
    
    /** @brief 设置主音量 */
    void setMasterVolume(int volume);
    
    /** @brief 设置BGM音量 */
    void setBGMVolume(int volume);
    
    /** @brief 设置音效音量 */
    void setSFXVolume(int volume);
    
    /** @brief 优化设置WAV文件音量 */
    bool setWavVolumeOptimized(DWORD alias, DWORD volume);

    //========================================================================
    // 音量获取
    //========================================================================
    
    /** @brief 获取主音量 */
    int getMasterVolume() const { return masterVolume; }
    
    /** @brief 获取BGM音量 */
    int getBGMVolume() const { return bgmVolume; }
    
    /** @brief 获取音效音量 */
    int getSFXVolume() const { return sfxVolume; }

    //========================================================================
    // 系统控制
    //========================================================================
    
    /** @brief 启用或禁用音效系统 */
    void setEnabled(bool enable) { enabled = enable; }
    
    /** @brief 检查音效系统是否启用 */
    bool isEnabled() const { return enabled; }

    //========================================================================
    // 状态查询
    //========================================================================
    
    /** @brief 检查指定音效是否正在播放 */
    bool isSoundPlaying(SoundType type);
    
    /** @brief 检查BGM是否正在播放 */
    bool isBGMActive() const;
    
    /** @brief 获取当前BGM类型 */
    SoundType getCurrentBGM() const;

    //========================================================================
    // 游戏状态相关音效控制
    //========================================================================
    
    /** @brief 进入编辑器模式时的音效处理 */
    void enterEditorMode();
    
    /** @brief 退出编辑器模式时的音效处理 */
    void exitEditorMode();
    
    /** @brief 游戏结束时的音效处理 */
    void onGameEnd(bool isVictory);
    
    /** @brief 游戏重新开始时的音效处理 */
    void onGameRestart();
    
    /** @brief 游戏开始时的音效处理 */
    void onGameStart();

    //========================================================================
    // 调试和工具功能
    //========================================================================
    
    /** @brief 列出所有已加载的音效 */
    void listLoadedSounds() const;
    
    /** @brief 重新加载所有音效 */
    bool reloadSounds();
};