/**
 * @file MaterialEditor.h
 * @brief 素材编辑器系统
 * @details 提供纹理创建和编辑功能，支持像素级编辑、调色板、文件管理等特性。
 *          用于创建游戏中使用的墙体纹理、精灵纹理等资源。
 */

#pragma once
#ifndef MATERIAL_EDITOR_H
#define MATERIAL_EDITOR_H

#include <easyx.h>
#include <vector>
#include <string>
#include "config.h"
#include "Input.h"

 //========================================================================
 // UI控件结构
 //========================================================================

 /**
  * @struct EditorButton
  * @brief 编辑器按钮UI控件
  */
struct EditorButton {
    int x, y, width, height;    /**< 按钮位置和尺寸 */
    std::wstring text;          /**< 按钮显示文本 */
    bool hovered;               /**< 是否被鼠标悬停 */

    /** @brief 编辑器按钮构造函数 */
    EditorButton(int x, int y, int width, int height, const std::wstring& text)
        : x(x), y(y), width(width), height(height), text(text), hovered(false) {
    }

    /** @brief 检查点是否在按钮内 */
    bool contains(int mouseX, int mouseY) const {
        return (mouseX >= x && mouseX <= x + width && mouseY >= y && mouseY <= y + height);
    }
};

/**
 * @class MaterialEditor
 * @brief 素材编辑器管理器
 * @details 提供完整的纹理编辑功能和用户界面
 */
class MaterialEditor {
private:
    //========================================================================
    // 编辑器尺寸设置
    //========================================================================

    /** @brief 编辑器总宽度 */
    int EDITOR_WIDTH = Config::SCREEN_WIDTH;

    /** @brief 编辑器总高度 */
    int EDITOR_HEIGHT = Config::SCREEN_HEIGHT;

    //========================================================================
    // 纹理数据
    //========================================================================

    /** @brief 当前编辑的纹理数据 */
    std::vector<COLORREF> currentTexture;

    /** @brief 当前纹理索引 */
    int currentTextureIndex;

    /** @brief 纹理名称 */
    std::string textureName;

    //========================================================================
    // 编辑区域设置
    //========================================================================

    /** @brief 编辑区域位置 */
    int editorX, editorY;

    /** @brief 每个像素在编辑区域中的显示尺寸 */
    int cellSize;

    //========================================================================
    // 调色板系统
    //========================================================================

    /** @brief 调色板颜色数组 */
    std::vector<COLORREF> palette;

    /** @brief 当前选中的颜色索引 */
    int selectedColorIndex;

    /** @brief 调色板区域位置和尺寸 */
    int paletteX, paletteY;
    int paletteWidth, paletteHeight;

    /** @brief 调色板中每个颜色块的尺寸 */
    int colorSize;

    //========================================================================
    // 工具栏和按钮
    //========================================================================

    /** @brief 工具栏按钮数组 */
    std::vector<EditorButton> buttons;

    /** @brief 按钮栏位置和尺寸 */
    int buttonBarX, buttonBarY;
    int buttonWidth, buttonHeight;
    int buttonSpacing;

    //========================================================================
    // 对话框状态
    //========================================================================

    /** @brief 是否显示保存对话框 */
    bool showingSaveDialog;

    /** @brief 是否显示加载对话框 */
    bool showingLoadDialog;

    /** @brief 是否显示文件浏览器 */
    bool showingFileBrowser;

    /** @brief 是否显示新建纹理对话框 */
    bool showingNewTextureDialog;

    /** @brief 是否显示图片导入对话框 */
    bool showingImageImportDialog = false;

    /** @brief 文件名输入缓冲区 */
    char filenameBuffer[256];

    //========================================================================
    // 文件管理
    //========================================================================

    /** @brief 文件列表 */
    std::vector<std::string> fileList;

    /** @brief 选中的文件索引 */
    int selectedFileIndex;

    /** @brief 文件列表滚动偏移 */
    int fileListOffset;

    /** @brief 最大可见文件数量 */
    int maxVisibleFiles;

    //========================================================================
    // 编辑状态
    //========================================================================

    /** @brief 是否正在绘制 */
    bool isDrawing;

    /** @brief 是否正在擦除 */
    bool isErasing;

    /** @brief 是否有未保存的更改 */
    bool hasChanges;

    /** @brief 是否使用吸管工具 */
    bool isEyedropper;

    /** @brief 是否跳过下一次鼠标输入（用于修复导入图片后的鼠标状态问题） */
    bool skipNextMouseInput;

    /**@brief 上一帧的鼠标状态，用于检测真正的按键变化  */
    bool prevMouseLeftPressed;
    bool prevMouseRightPressed;

    //========================================================================
    // 预览系统
    //========================================================================

    /** @brief 预览区域位置和尺寸 */
    int previewX, previewY;
    int previewSize;

    //========================================================================
    // 退出控制
    //========================================================================

    /** @brief 是否请求退出 */
    bool requestExit;

    /** @brief 退出后是否保存 */
    bool exitAfterSave;

    //========================================================================
    // 屏幕适配
    //========================================================================

    /** @brief 屏幕尺寸 */
    int screenWidth, screenHeight;

    //========================================================================
    // 颜色选择器
    //========================================================================

    /** @brief 是否显示颜色选择器 */
    bool showingColorPicker;

    /** @brief RGB颜色值 */
    int colorPickerR, colorPickerG, colorPickerB;

    /** @brief HSV颜色值 */
    int colorPickerH, colorPickerS, colorPickerV;

    //========================================================================
    // 编辑器状态
    //========================================================================

    /** @brief 编辑器是否处于活动状态 */
    bool active;

    //========================================================================
    // 私有绘制方法
    //========================================================================

    /** @brief 绘制网格 */
    void drawGrid();

    /** @brief 绘制纹理 */
    void drawTexture();

    /** @brief 绘制带透明背景的纹理 */
    void drawTextureWithCheckerboard();

    /** @brief 绘制调色板 */
    void drawPalette();

    /** @brief 绘制预览 */
    void drawPreview();

    /** @brief 绘制工具栏 */
    void drawToolbar();

    /** @brief 绘制按钮 */
    void drawButtons();

    /** @brief 绘制文件对话框 */
    void drawFileDialog();

    /** @brief 绘制文件浏览器 */
    void drawFileBrowser();

    /** @brief 绘制颜色选择器 */
    void drawColorPicker();

    /** @brief 绘制用户界面 */
    void drawUI();

    //========================================================================
    // 私有输入处理方法
    //========================================================================

    /** @brief 检查像素是否在编辑区域内 */
    bool pixelInEditor(int x, int y);

    /** @brief 检查像素是否在调色板内 */
    bool pixelInPalette(int x, int y);

    /** @brief 获取纹理坐标 */
    void getTextureCoord(int mouseX, int mouseY, int& texX, int& texY);

    /** @brief 获取调色板索引 */
    int getPaletteIndex(int mouseX, int mouseY);

    //========================================================================
    // 私有纹理操作方法
    //========================================================================

    /** @brief 创建新纹理 */
    void createNewTexture();

    /** @brief 加载纹理文件 */
    bool loadTexture(const std::string& filename);

    /** @brief 保存纹理文件 */
    bool saveTexture(const std::string& filename);

    /** @brief 用指定颜色填充纹理 */
    void fillTexture(COLORREF color);

    //========================================================================
    // 私有文件和路径方法
    //========================================================================

    /** @brief 获取保存目录 */
    std::string getSaveDirectory();

    /** @brief 创建目录结构 */
    bool createDirectories(const std::string& path);

    /** @brief 刷新文件列表 */
    void refreshFileList();

    //========================================================================
    // 私有UI控制方法
    //========================================================================

    /** @brief 更新按钮状态 */
    void updateButtonStates(int mouseX, int mouseY);

    /** @brief 处理按钮点击 */
    void handleButtonClick(int buttonIndex);

    /** @brief 初始化按钮 */
    void initializeButtons();

    /** @brief 更新屏幕尺寸 */
    void updateScreenSize();

    /** @brief 重新计算布局 */
    void recalculateLayout();

    //========================================================================
    // 私有颜色系统方法
    //========================================================================

    /** @brief 从RGB更新HSV */
    void updateRGBfromHSV();

    /** @brief 从HSV更新RGB */
    void updateHSVfromRGB();

    /** @brief 从HSV值获取颜色 */
    COLORREF getHSVColor(int h, int s, int v);

    /** @brief 获取棋盘背景像素颜色 */
    COLORREF getCheckerboardPixel(int x, int y);

    //========================================================================
    // 私有图片导入方法
    //========================================================================

    /** @brief 导入图片到纹理 */
    bool importImageToTexture(const std::string& filename);

    /** @brief 显示图片导入对话框 */
    void showImageImportDialog();

    /** @brief 裁剪和缩放图片 */
    bool cropAndResizeImage(IMAGE* srcImage, IMAGE* dstImage, int targetSize);

public:
    //========================================================================
    // 构造和析构
    //========================================================================

    /** @brief 构造函数 */
    MaterialEditor();

    /** @brief 析构函数 */
    ~MaterialEditor();

    //========================================================================
    // 初始化
    //========================================================================

    /** @brief 初始化素材编辑器 */
    bool initialize();

    //========================================================================
    // 主循环方法
    //========================================================================

    /** @brief 更新编辑器状态 */
    void update(const Input& input);

    /** @brief 渲染编辑器 */
    void render();

    /** @brief 重置编辑器状态 */
    void reset();

    //========================================================================
    // 状态控制
    //========================================================================

    /** @brief 检查编辑器是否活动 */
    bool isActive() const;

    /** @brief 设置编辑器活动状态 */
    void setActive(bool active);
};

#endif // MATERIAL_EDITOR_H

