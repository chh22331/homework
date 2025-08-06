# DoomSlayer 资源路径配置说明

## 资源目录结构

```
DoomSlayer/
└── resources/
    ├── sounds/                    # 音效文件目录
    │   ├── bgm_menu.wav           # 主菜单背景音乐
    │   ├── bgm_game.wav           # 游戏背景音乐
    │   ├── gun_shot_reload.wav    # 枪声+装弹音效（合并）
    │   ├── player_hurt.wav        # 玩家受伤
    │   ├── player_death.wav       # 玩家死亡
    │   ├── victory.wav            # 胜利音效
    │   ├── footstep.wav           # 脚步声
    │   ├── pickup.wav             # 拾取物品
    │   ├── door.wav               # 门开关声
    │   ├── button_click.wav       # 按钮点击
    │   ├── demon_growl1.wav       # 通用恶魔叫声1
    │   ├── demon_growl2.wav       # 通用恶魔叫声2
    │   ├── demon_growl3.wav       # 通用恶魔叫声3
    │   ├── demon_hurt1.wav        # 通用恶魔受伤1
    │   ├── demon_hurt2.wav        # 通用恶魔受伤2
    │   ├── demon_death1.wav       # 通用恶魔死亡1
    │   └── demon_death2.wav       # 通用恶魔死亡2
    │
    ├── textures/                  # 纹理文件目录
    │   ├── MainMenu.png           # 主菜单背景图片
    │   ├── wall_1.tex             # 墙体纹理文件
    │   ├── floor_1.tex            # 地板纹理文件
    │   ├── ceiling_1.tex          # 天花板纹理文件
    │   ├── weapon_0.tex           # 武器待机纹理
    │   ├── weapon_r1.tex          # 武器装弹纹理1
    │   ├── weapon_r2.tex          # 武器装弹纹理2
    │   ├── weapon_f.tex           # 武器射击纹理
    │   ├── enemy_1m.tex           # 粉红魔纹理
    │   ├── enemy_1h.tex           # 粉红魔受击纹理
    │   ├── enemy_1a.tex           # 粉红魔攻击纹理
    │   ├── enemy_1d.tex           # 粉红魔死亡纹理
    │   ├── enemy_2m.tex           # 巨脑魔纹理
    │   ├── enemy_2h.tex           # 巨脑魔受击纹理
    │   ├── enemy_2a.tex           # 巨脑魔攻击纹理
    │   ├── enemy_2d.tex           # 巨脑魔死亡纹理
    │   └── ammo.tex               # 弹药纹理
    │
    └── levels/                    # 关卡文件目录
        ├── level1.level           # 关卡文件
        ├── level2.level           # 关卡文件
        └── ...                    # 更多关卡文件
```

## 修改内容

### 1. 音效系统 (SoundManager.cpp)
- **路径变更**: 从 `x64\Release\resources\sounds` 改为 `resources\sounds`
- **音效合并**: 将枪声和装弹音效合并为单个文件 `gun_shot_reload.wav`
- **简化音效**: 所有敌人使用相同的通用音效

### 2. 纹理加载系统
- **Player.cpp**: 武器纹理路径从 `x64\Release\resources\textures` 改为 `resources\textures`
- **BrainDemon.cpp**: 敌人纹理路径从 `x64\Release\resources\textures` 改为 `resources\textures`
- **MainMenu.cpp**: 背景图片路径从 `x64\Release\resources\textures` 改为 `resources\textures`
- **LevelEditor.cpp**: 纹理加载路径从 `x64\Release\resources\textures` 改为 `resources\textures`

### 3. 关卡系统
- **MainMenu.cpp**: 关卡目录从 `x64\Release\resources\levels` 改为 `resources\levels`
- **LevelEditor.cpp**: 关卡保存/加载路径从 `x64\Release\resources\levels` 改为 `resources\levels`

## 路径解析机制

系统使用以下策略来查找资源：

1. **获取可执行文件路径**
2. **查找DoomSlayer目录**
3. **构建资源路径**: `DoomSlayer\resources\[子目录]`

```cpp
// 通用路径解析代码模式：
char exePath[MAX_PATH];
GetModuleFileNameA(NULL, exePath, MAX_PATH);
std::string exePathStr(exePath);
size_t lastSlash = exePathStr.find_last_of("\\/");
if (lastSlash != std::string::npos) {
    std::string basePath = exePathStr.substr(0, lastSlash);
    size_t doomSlayerPos = basePath.find("DoomSlayer");
    if (doomSlayerPos != std::string::npos) {
        basePath = basePath.substr(0, doomSlayerPos + 10);
    }
    resourcePath = basePath + "\\resources\\[子目录]\\";
}
```

## 使用说明

1. **资源放置**: 将所有资源文件放入对应的 `DoomSlayer\resources\` 子目录
2. **自动创建**: 系统会自动创建不存在的目录
3. **兼容性**: 支持多种构建配置（Debug/Release，x86/x64）
4. **容错处理**: 缺失资源文件时提供默认选项或优雅降级

## 优势

- **简化部署**: 资源文件位于项目根目录，便于管理
- **跨配置兼容**: 不依赖特定的构建配置路径
- **便于开发**: 开发和发布使用相同的资源路径
- **易于维护**: 统一的路径查找策略