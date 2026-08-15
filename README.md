# LVGL 游戏合集

基于 LVGL v9.0.0-dev 开发的嵌入式小游戏合集，运行于 ARM Linux 开发板，通过 framebuffer 显示 + evdev 触摸输入。

## 功能特性

| 模块 | 说明 |
|------|------|
| 🔐 登录界面 | 账号密码验证，虚拟键盘输入，最高分持久化清零 |
| 🎮 2048 游戏 | 4×4 棋盘，触摸滑动手势操作，分数实时记录，历史最高分存储 |
| 🐍 贪吃蛇 | 35×30 网格，触摸手势控制方向，支持暂停/重开，最高分记录 |
| 🎵 音乐播放器 | 基于 mplayer 子进程 + FIFO 管道通信，支持播放/暂停/上下首/音量调节 |

## 技术栈

- **GUI 框架**: LVGL v9.0.0-dev
- **字体渲染**: FreeType + 动态字号缓存
- **交叉编译**: arm-linux-gcc 7.5.0
- **构建系统**: CMake
- **显示接口**: Linux framebuffer (`/dev/fb0`)
- **输入接口**: Linux evdev 触摸屏 (`/dev/input/event6`)
- **音频**: mplayer 子进程 + FIFO 命名管道

## 项目结构

```
project_lvgl_game/
├── CMakeLists.txt              # 根构建配置（交叉编译设置、子目录添加）
├── my_src/
│   ├── CMakeLists.txt          # 可执行文件构建配置
│   ├── lv_conf.h               # LVGL 配置头文件
│   ├── main.c                  # 主入口：LVGL 初始化、设备注册、主循环
│   ├── login_scr.c/h           # 登录界面 + 主菜单
│   ├── 2048.c/h                # 2048 游戏实现
│   ├── snake.c/h               # 贪吃蛇游戏实现
│   ├── music.c/h               # 音乐播放器实现
│   ├── SiYuanHeiTi.c           # 思源黑体字体资源
│   └── mouse_cursor_icon.c     # 鼠标光标图标资源
├── third_part/
│   └── freetype/
│       ├── include/freetype2/  # FreeType 头文件
│       └── lib/libfreetype.a   # FreeType 预编译库
└── lvgl/                       # LVGL 库源码（v9.0.0-dev）
    ├── src/
    ├── demos/
    └── CMakeLists.txt
```

## 编译与运行

### 前置条件

- Linux 主机（Ubuntu 20.04+ 推荐）
- ARM 交叉编译工具链：`gcc-linaro-7.5.0-2019.12-x86_64_aarch64-linux-gnu`
- 目标开发板需具备：
  - framebuffer 显示设备 (`/dev/fb0`)
  - evdev 触摸输入设备 (`/dev/input/eventX`)
  - mplayer 播放器（音乐模块）

### 修改路径

根据你的实际环境，修改 `CMakeLists.txt` 中的交叉编译器路径：

```cmake
set(CMAKE_C_COMPILER /path/to/arm-linux-gcc)
set(CMAKE_CXX_COMPILER /path/to/arm-linux-g++)
```

同时修改 `my_src/main.c` 中的设备节点：

```c
lv_linux_fbdev_set_file(disp, "/dev/fb0");                              // 显示设备
lv_indev_t * indev = lv_evdev_create(LV_INDEV_TYPE_POINTER, "/dev/input/event6");  // 触摸设备
```

### 编译

```bash
# 创建并进入构建目录
mkdir build && cd build

# CMake 配置
cmake ..

# 编译
make -j$(nproc)
```

编译产物位于 `bin/main`。

### 部署运行

将 `bin/main` 及相关资源拷贝到开发板：

```bash
# 字体文件（2048 游戏使用）
cp DroidSansFallback.ttf /path/to/board/

# 背景音乐文件（music 模块使用）
cp 1.mp3 2.mp3 /path/to/board/

# 可执行文件
cp bin/main /path/to/board/

# 运行
cd /path/to/board/ && chmod +x main && ./main
```

## 架构说明

### 程序流程

```
main()
  ├── lv_init()                  # LVGL 核心初始化
  ├── framebuffer 显示设备注册
  ├── evdev 触摸输入设备注册
  ├── login_ui()                 # 进入登录界面
  │     ├── 账号密码输入
  │     └── 登录成功 → change_src()
  │           └── 主菜单（背景 + 4 个按钮）
  │                 ├── 2048 游戏
  │                 ├── 贪吃蛇
  │                 ├── 音乐播放器
  │                 └── 重新登录
  └── while(1) { lv_timer_handler(); usleep(5000); }  # LVGL 主循环
```

### 2048 游戏

- 4×4 网格，方块颜色从浅到深表示数值递增（2 → 2048）
- 支持触摸滑动手势（上下左右四个方向）
- 使用 FreeType 动态渲染不同字号的数字
- 字体缓存机制（最多 16 个字号），避免重复加载
- 最高分持久化存储于 `best_score.txt`

### 贪吃蛇

- 35×30 网格（700×600 像素）
- 蛇头粉色 (#EF88BE)、蛇身绿色 (#8BC34A)
- 支持暂停/继续/重新开始
- 速度随分数递增，增加挑战性
- 最高分持久化存储

### 音乐播放器

- 通过 `fork()` 创建 mplayer 子进程
- 使用 FIFO 命名管道向 mplayer 发送控制命令（pause、quit 等）
- 音量通过 LVGL 滑动条实时调节
- 歌单循环切换（上一首/下一首）
- 支持后台播放（退出 UI 后 mplayer 继续运行）
- 屏蔽 SIGPIPE 信号防止管道写入导致崩溃

### 字体系统

- 使用 FreeType 渲染 TTF 字体（DroidSansFallback.ttf 支持中文）
- `create_font(size)` 带缓存的字体创建函数，字号 15/24/40 等按需加载
- `font_cache_cleanup()` 清理所有缓存字体防止内存泄漏

## 资源文件

| 资源 | 用途 |
|------|------|
| `DroidSansFallback.ttf` | 2048 游戏中文字体渲染 |
| `SiYuanHeiTi.c` | 思源黑体（编译进程序） |
| `mouse_cursor_icon.c` | 鼠标光标图标（编译进程序） |
| `music_bg.bmp` | 音乐播放器背景图 |
| `1.mp3`、`2.mp3` | 背景音乐文件 |
| `best_score.txt` | 最高分持久化文件（自动生成） |

## 注意事项

- 音乐模块依赖 mplayer，需确保开发板已安装或静态编译 mplayer
- 字体文件 `DroidSansFallback.ttf` 需放置在可执行文件同目录下
- 若使用不同屏幕分辨率，需调整 `lv_conf.h` 中的 `LV_COLOR_DEPTH`
- 开发板需配置 framebuffer 驱动及触摸屏驱动正常工作
- 交叉编译工具链路径请根据实际安装位置修改

## License

本项目基于 LVGL MIT 许可证发布。
