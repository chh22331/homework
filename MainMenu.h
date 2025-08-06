/**
 * @file MainMenu.h
 * @brief 主菜单系统
 * @details 游戏主菜单界面管理，包括菜单导航、关卡选择、按钮交互等功能。
 *          支持动态关卡列表、用户界面响应等特性。
 */

#pragma once
#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include <easyx.h>
#include <vector>
#include <string>
#include "Input.h"

//========================================================================
// 游戏状态枚举
//========================================================================

/**
 * @enum GameState
 * @brief 游戏主要状态定义
 */
enum class GameState {
    MAIN_MENU,          /**< 主菜单状态 */
    PLAYING_GAME,       /**< 游戏进行状态 */
    EDITING_MATERIAL,   /**< 素材编辑状态 */
    EDITING_LEVEL,      /**< 关卡编辑状态 */
    LEVEL_SELECTION     /**< 关卡选择状态 */
};

//========================================================================
// UI控件结构
//========================================================================

/**
 * @struct Button
 * @brief 按钮UI控件
 */
struct Button {
    int x, y, width, height;    /**< 按钮位置和尺寸 */
    std::wstring text;          /**< 按钮显示文本 */
    bool hovered;               /**< 是否被鼠标悬停 */

    /** @brief 按钮构造函数 */
    Button(int x, int y, int width, int height, const std::wstring& text)
        : x(x), y(y), width(width), height(height), text(text), hovered(false) {
    }

    /** @brief 检查点是否在按钮内 */
    bool contains(int mouseX, int mouseY) const {
        return (mouseX >= x && mouseX <= x + width && mouseY >= y && mouseY <= y + height);
    }
};

/**
 * @class MainMenu
 * @brief 主菜单管理器
 * @details 负责主菜单的显示、交互和状态管理
 */
class MainMenu {
private:
    //========================================================================
    // 视觉资源
    //========================================================================
    
    /** @brief 背景图片 */
    IMAGE* background;
    
    /** @brief 菜单标题 */
    std::wstring title;

    //========================================================================
    // UI控件
    //========================================================================
    
    /** @brief 按钮列表 */
    std::vector<Button> buttons;

    //========================================================================
    // 菜单尺寸和布局
    //========================================================================
    
    /** @brief 菜单区域宽度 */
    int menuWidth;
    
    /** @brief 菜单区域高度 */
    int menuHeight;

    //========================================================================
    // 屏幕适配
    //========================================================================
    
    /** @brief 屏幕宽度 */
    int screenWidth, screenHeight;

    //========================================================================
    // 关卡选择系统
    //========================================================================
    
    /** @brief 是否显示关卡选择界面 */
    bool showingLevelSelection;
    
    /** @brief 关卡文件列表 */
    std::vector<std::string> levelList;
    
    /** @brief 当前选中的关卡索引 */
    int selectedLevelIndex;
    
    /** @brief 关卡列表滚动偏移 */
    int levelListOffset;
    
    /** @brief 最大可见关卡数量 */
    int maxVisibleLevels;
    
    /** @brief 当前选中的关卡名称 */
    std::string selectedLevelName;

    //========================================================================
    // 状态控制
    //========================================================================
    
    /** @brief 选择关卡后是否开始游戏 */
    bool startGameAfterSelection;

    //========================================================================
    // 私有绘制方法
    //========================================================================
    
    /** @brief 绘制背景 */
    void drawBackground();
    
    /** @brief 绘制标题 */
    void drawTitle();
    
    /** @brief 绘制按钮 */
    void drawButtons();
    
    /** @brief 绘制关卡选择界面 */
    void drawLevelSelection();
    
    /** @brief 绘制关卡列表内容 */
    void drawLevelListContent(int dialogX, int dialogY, int dialogWidth, int dialogHeight);
    
    /** @brief 绘制滚动条 */
    void drawScrollBar(int dialogX, int dialogY, int dialogWidth, int dialogHeight);
    
    /** @brief 绘制开始游戏按钮 */
    void drawStartGameButton(int dialogX, int dialogY, int dialogWidth, int dialogHeight);

    //========================================================================
    // 私有输入处理方法
    //========================================================================
    
    /** @brief 处理关卡选择界面的鼠标点击 */
    void handleLevelSelectionMouseClick(int mouseX, int mouseY);

    //========================================================================
    // 私有布局和适配方法
    //========================================================================
    
    /** @brief 更新屏幕尺寸 */
    void updateScreenSize();
    
    /** @brief 重新计算布局 */
    void recalculateLayout();

    //========================================================================
    // 私有文件管理方法
    //========================================================================
    
    /** @brief 刷新关卡列表 */
    void refreshLevelList();
    
    /** @brief 获取关卡存储目录 */
    std::string getLevelDirectory();
    
    /** @brief 创建目录结构 */
    bool createDirectories(const std::string& path);
    
    /** @brief 获取不含扩展名的文件名 */
    std::string getFileNameWithoutExtension(const std::string& path);

public:
    //========================================================================
    // 构造和析构
    //========================================================================
    
    /** @brief 构造函数 */
    MainMenu();
    
    /** @brief 析构函数 */
    ~MainMenu();

    //========================================================================
    // 初始化
    //========================================================================
    
    /** @brief 初始化主菜单 */
    bool initialize();

    //========================================================================
    // 主循环方法
    //========================================================================
    
    /** @brief 更新主菜单状态 */
    GameState update(const Input& input);
    
    /** @brief 渲染主菜单 */
    void render();

    //========================================================================
    // 获取器
    //========================================================================
    
    /** @brief 获取选中的关卡名称 */
    const std::string& getSelectedLevelName() const { return selectedLevelName; }
};

#endif // MAIN_MENU_H


