# Metronome

> 基于 [JUCE 8.0](https://github.com/juce-framework/JUCE) 开发的可自定义拍号音频节拍器插件，支持 Standalone / VST3 格式。

---

## 功能特性

| 功能 | 说明 |
|------|------|
| **BPM 调节** | 20–300 BPM，覆盖极慢到极快节奏 |
| **音量控制** | -20 dB ～ +6 dB，精确到 0.1 dB |
| **内置音高偏移器** | -12 ～ +12 半音移调，基于 [Signalsmith Stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch) |
| **预设拍号** | 2/4, 3/4, 4/4, 6/8 一键切换 |
| **自定义拍号** | 支持 2–16 拍任意组合，每拍独立设置音色（强音 / 次强音 / 弱音 / 静音），颜色可视化 |
| **音色选择** | 7 种内置音色：Agogo, Castanets, Close Hat, Drum Brush, Kick Drum, Woodblock, Xylophone2 |
| **节拍进度可视化** | 实时亮度变化的节拍条形指示器 |
| **试听功能** | 设置界面内直接预览强音/次强音/弱音音色 |
| **状态持久化** | 插件参数和自定义拍号序列完整保存/恢复 |

### 特色：自定义拍号

相比传统节拍器仅支持固定拍号（如 4/4），本插件支持**任意 2–16 拍**的自定义节奏型：

- 通过 `+/-` 按钮增减拍数
- 点击每拍矩形切换音色角色：绿色（弱音）→ 橙色（次强音）→ 红色（强音）→ 灰色（静音）
- 自定义数据随插件状态持久化，下次打开自动恢复

---

## 环境要求

### 编译器 & 工具链

| 工具 | 最低版本 | 说明 |
|------|---------|------|
| **CMake** | ≥ 3.22 | 构建系统 |
| **MSVC** | Visual Studio 2022+ | Windows 下需 `cl.exe` |
| **vcpkg** | 任意版本 | C++ 包管理器 |
| **Ninja** | 任意版本 | CMake 生成器（可选） |

### 依赖库

| 库 | 版本 | 来源 |
|----|------|------|
| **JUCE** | 8.0.12 | GitHub (FetchContent 自动拉取) |
| **Signalsmith Stretch** | 1.1.0 | vcpkg (`vcpkg.json`) |

### 音色文件

项目使用二进制嵌入方式（`juce_add_binary_data`），以下 `.wav` 文件需放在 `audio/` 目录：

```
audio/Agogo.wav
audio/Castanets.wav
audio/close_hat.wav
audio/Drum_Brush_Kit.wav
audio/kick_drum.wav
audio/Woodblock.wav
audio/Xylophone2.wav
```

---

## 构建

### Windows (Visual Studio)

```powershell
# 1. 确保 vcpkg 已集成并安装依赖
vcpkg install

# 2. CMake 配置（通过 vcpkg toolchain）
cmake -B build/debug -G Ninja ^
  -DCMAKE_BUILD_TYPE=Debug ^
  -DCMAKE_C_COMPILER=cl ^
  -DCMAKE_CXX_COMPILER=cl ^
  -DCMAKE_CXX_STANDARD=20 ^
  -DCMAKE_TOOLCHAIN_FILE=<vcpkg_root>/scripts/buildsystems/vcpkg.cmake

# 3. 构建
cmake --build build/debug
```

输出产物位于 `build/debug/Metronome_artefacts/`：
- `Metronome.exe` — Standalone 可执行文件
- `Metronome.vst3/` — VST3 插件

### macOS

```bash
# vcpkg 安装依赖
vcpkg install

# CMake 配置（使用 Xcode 生成器或 Ninja）
cmake -B build -G Xcode \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_TOOLCHAIN_FILE=<vcpkg_root>/scripts/buildsystems/vcpkg.cmake

cmake --build build
```

如需生成 AU 插件，在 `CMakeLists.txt:30` 取消注释 `AU`。

---

## 项目架构

```
metronome/
├── PluginProcessor.h/cpp    # JUCE AudioProcessor 入口，管理生命周期与序列化
├── PluginEditor.h/cpp       # JUCE AudioProcessorEditor 入口，持有主界面
├── metronome.h/cpp          # ★ 核心模块，包含所有音频与 UI 逻辑
├── UISet.h/cpp              # 通用 UI 组件库（Slider, Button, ComboBox 等）
├── dspFilters.h/cpp         # 滤波器与重采样 DSP 工具
├── mathFunc.h/cpp           # 数学辅助函数
├── table.h/cpp              # 查找表
├── constants.h              # 全局常量定义（参数 ID、颜色、默认值等）
├── CMakeLists.txt           # 构建配置
├── vcpkg.json               # vcpkg 依赖清单
└── audio/                   # 音色 .wav 文件
```

### 核心线程架构

项目遵循 JUCE 的**音频 / UI 双线程**模型，核心代码集中在 `metronome.h/cpp`：

```
┌──────────────────────────────────────────────────────┐
│              音频线程 (Audio Thread)                   │
│  metronomeMachineProcessor                            │
│  ├── syncParametersFromAPVTS()  ← APVTS 参数同步      │
│  ├── produceMetronome()         ← 逐采样生成节拍音    │
│  ├── tryListen()                ← 试听音色播放        │
│  └── tryListenTimeSig()         ← 自定义拍号试听      │
│                                                      │
│  线程安全通信：                                       │
│    std::atomic<bool> isOpen, isSetup                  │
│    std::atomic<int>  currentBeat, atomicSamplesCount  │
│    std::atomic<shared_ptr<...>> diyVector             │
├──────────────────────────────────────────────────────┤
│              UI 线程 (Message Thread)                  │
│  metronomeMachineEditor (主界面)                      │
│  ├── 三个 verticalSlider (BPM/音量/变调)              │
│  ├── PlayStopButton (开关)                           │
│  ├── BeatBlock (节拍进度可视化)                       │
│  └── MetronomeSetupBlock (设置界面)                   │
│       ├── ComboBox ×4 (强音/次强音/弱音/拍号)         │
│       ├── 试听按钮 ×3                                 │
│       └── DIYArea (自定义拍号)                        │
│            ├── noneButton[16] ← 每拍音色切换          │
│            ├── +/- 按钮 ← 修改拍数                     │
│            └── 颜色可视化 (绿/橙/红/灰)                 │
└──────────────────────────────────────────────────────┘
```

### 关键数据流

1. **参数变更**：UI 滑块/ComboBox → `SliderAttachment`/`ComboBoxAttachment` → APVTS → `syncParametersFromAPVTS()` → 音频线程
2. **节拍进度**：`produceMetronome()` 更新 `atomicSamplesCount` → `BeatBlock::timerCallback()` 30Hz 轮询 → UI 亮度变化
3. **自定义拍号**：`DIYArea` 内编辑 → 点击返回 → `saveDIYVector()` → `atomic<shared_ptr<vector>>` → `updateTimeSigID()` → 音频线程使用
4. **状态持久化**：`getStateInformation()` → `ValueTree` + 二进制序列化 `diyVector` → `setStateInformation()` → `antiSerial()` 恢复

---

## 已知限制

- 音色不支持用户导入，仅限内置 7 种

## 许可

Proprietary / All rights reserved. Created by YUSEKX.
