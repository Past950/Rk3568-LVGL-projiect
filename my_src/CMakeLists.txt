# ============================================================
# 项目构建配置 - LVGL 游戏合集（2048 + 贪吃蛇 + 音乐播放器）
# 交叉编译：使用 arm-linux-gcc 生成 ARM 平台可执行文件
# ============================================================

# 添加可执行文件
# 包含的源文件：
#   - main.c       : 主入口，初始化 LVGL、显示设备、输入设备
#   - login_scr.c  : 登录界面 + 主菜单（背景图、按钮、虚拟键盘）
#   - 2048.c       : 2048 游戏实现（棋盘、合并算法、手势控制）
#   - snake.c      : 贪吃蛇游戏实现（蛇移动、碰撞检测、食物生成）
#   - music.c      : 音乐播放器（mplayer 子进程、FIFO 通信、音量控制）
#   - SiYuanHeiTi.c: 思源黑体字体资源
#   - mouse_cursor_icon.c : 鼠标光标图标资源
add_executable(main
    main.c
    mouse_cursor_icon.c
    2048.c
    snake.c
    SiYuanHeiTi.c
    login_scr.c
    music.c
)

# 确保在链接前lv_conf.h已被复制
# lvgl 目标会先生成配置头文件，main 依赖它以确保编译时头文件就绪
add_dependencies(main lvgl)

# 链接库
#   - lvgl          : LVGL 核心库
#   - lvgl::examples: LVGL 示例组件
#   - lvgl::demos   : LVGL 演示组件
#   - lvgl::thorvg  : ThorVG 矢量图形库
#   - m             : 数学库（用于图形计算）
#   - pthread       : POSIX 线程库（LVGL 内部多线程支持）
#   - freetype      : FreeType 字体渲染库
target_link_libraries(main
    lvgl
    lvgl::examples
    lvgl::demos
    lvgl::thorvg
    m
    pthread
    freetype
)

# 添加自定义目标以便运行
# 使用方法：make run 即可编译并执行程序
add_custom_target(run 
    COMMAND ${EXECUTABLE_OUTPUT_PATH}/main 
    DEPENDS main
)