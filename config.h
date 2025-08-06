/**
 * @file config.h
 * @brief 游戏全局配置文件
 * @details 包含游戏运行所需的所有常量配置，如屏幕参数、性能设置、按键绑定、
 *          图形效果参数等。所有常量都定义在Config命名空间中以避免命名冲突。
 */

#pragma once
#ifndef CONFIG_H
#define CONFIG_H

#include <Windows.h>

namespace Config {
    //========================================================================
    // 基础显示设置
    //========================================================================
    
    /** @brief 屏幕宽度 (像素) */
    constexpr int SCREEN_WIDTH = 1280;
    
    /** @brief 屏幕高度 (像素) */
    constexpr int SCREEN_HEIGHT = 800;

    /** @brief 数学常量 PI */
    constexpr double PI = 3.14159265358979323846;
    
    /** @brief 视野角度 (70度转换为弧度) */
    constexpr double FOV = 70.0 * PI / 180.0;

    //========================================================================
    // 纹理和资源设置
    //========================================================================
    
    /** @brief 纹理标准宽度 (像素) */
    constexpr int TEX_WIDTH = 32;
    
    /** @brief 纹理标准高度 (像素) */
    constexpr int TEX_HEIGHT = 32;

    //========================================================================
    // 性能和渲染设置
    //========================================================================
    
    /** @brief 最大帧率限制 */
    constexpr int MAX_FPS = 60;
    
    /** @brief 是否启用垂直同步 */
    constexpr bool VSYNC_ENABLED = true;
    
    /** @brief 固定物理更新时间步长 (秒) */
    constexpr float FIXED_TIME_STEP = 1.0f / 30.0f;

    //========================================================================
    // 输入控制设置
    //========================================================================
    
    // 移动控制按键
    /** @brief 向前移动按键 */
    constexpr int KEY_MOVE_FORWARD = 'W';
    
    /** @brief 向后移动按键 */
    constexpr int KEY_MOVE_BACKWARD = 'S';
    
    /** @brief 向左移动按键 */
    constexpr int KEY_MOVE_LEFT = 'A';
    
    /** @brief 向右移动按键 */
    constexpr int KEY_MOVE_RIGHT = 'D';

    // 旋转控制按键
    /** @brief 向左旋转按键 (键盘) */
    constexpr int KEY_ROTATE_LEFT = VK_LEFT;
    
    /** @brief 向右旋转按键 (键盘) */
    constexpr int KEY_ROTATE_RIGHT = VK_RIGHT;

    // 系统控制按键
    /** @brief 退出/暂停按键 */
    constexpr int KEY_EXIT = VK_ESCAPE;

    // 鼠标设置
    /** @brief 默认鼠标灵敏度 */
    constexpr float DEFAULT_MOUSE_SENSITIVITY = 0.03f;

    //========================================================================
    // 玩家参数设置
    //========================================================================
    
    /** @brief 玩家基础移动速度 (单位/秒) */
    constexpr float PLAYER_MOVE_SPEED = 8.0f;
    
    /** @brief 玩家基础旋转速度 (弧度/秒) */
    constexpr float PLAYER_ROTATE_SPEED = 3.0f;
    
    /** @brief 鼠标旋转速度倍数 */
    constexpr float MOUSE_ROTATE_FACTOR = 5.0f;

    //========================================================================
    // 视觉效果设置
    //========================================================================
    
    // 雾气效果参数
    /** @brief 是否启用雾气效果 */
    constexpr bool FOG_ENABLED = true;
    
    /** @brief 雾气颜色 (灰蓝色) */
    constexpr COLORREF FOG_COLOR = RGB(180, 180, 200);
    
    /** @brief 雾气密度 (0.0-无限大) */
    constexpr double FOG_DENSITY = 1.0;
    
    /** @brief 雾气开始生效的距离 */
    constexpr double FOG_START_DISTANCE = 5.0;
    
    /** @brief 雾气达到最大效果的距离 */
    constexpr double FOG_MAX_DISTANCE = 30.0;

    //========================================================================
    // 光照系统设置
    //========================================================================
    
    // 基础光照参数
    /** @brief 是否启用点光源系统 */
    constexpr bool LIGHT_ENABLED = true;
    
    /** @brief 默认光源颜色 (暖白色) */
    constexpr COLORREF LIGHT_COLOR = RGB(255, 255, 200);
    
    /** @brief 光源强度 (0.0-1.0) */
    constexpr double LIGHT_INTENSITY = 0.8;
    
    /** @brief 光源影响半径 */
    constexpr double LIGHT_RADIUS = 8.0;
    
    /** @brief 光照衰减因子 */
    constexpr double LIGHT_FALLOFF = 1.5;
    
    /** @brief 环境光强度 (0.0-1.0) */
    constexpr double AMBIENT_LIGHT = 0.1;

    // 光照贴图和烘焙设置
    /** @brief 是否使用预烘焙光照 */
    constexpr bool USE_BAKED_LIGHTING = true;
    
    /** @brief 每个地图格子的光照贴图分辨率 */
    constexpr int LIGHTMAP_RESOLUTION = 64;
    
    /** @brief 阴影质量采样数 (越高越平滑但越慢) */
    constexpr int LIGHTMAP_SAMPLES = 4;
    
    /** @brief 是否显示光照烘焙进度 */
    constexpr bool SHOW_BAKING_PROGRESS = true;

    // 高质量阴影设置
    /** @brief 启用软阴影 */
    constexpr bool SOFT_SHADOWS = true;
    
    /** @brief 启用阴影抗锯齿 */
    constexpr bool SHADOW_ANTIALIASING = true;
    
    /** @brief 采样扩散范围 */
    constexpr double SHADOW_SAMPLE_SPREAD = 0.1;
    
    /** @brief 阴影射线采样数 */
    constexpr int SHADOW_SAMPLES = 24;
    
    /** @brief 启用阴影平滑 */
    constexpr bool SHADOW_SMOOTHING = true;
    
    /** @brief 平滑卷积核大小 */
    constexpr int SHADOW_SMOOTH_KERNEL = 1;

    //========================================================================
    // GPU加速设置 (预留功能)
    //========================================================================
    
    /** @brief 启用GPU渲染 (预留) */
    constexpr bool USE_GPU_RENDERING = true;
    
    /** @brief 启用GPU光照计算 (预留) */
    constexpr bool USE_GPU_LIGHTING = true;
    
    /** @brief 启用GPU纹理处理 (预留) */
    constexpr bool USE_GPU_TEXTURING = true;
    
    /** @brief GPU失败时回退到CPU (预留) */
    constexpr bool FALLBACK_TO_CPU = true;
}

#endif // CONFIG_H


