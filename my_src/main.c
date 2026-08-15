/* ============================================================
 * 主入口：完成 LVGL 初始化、显示/输入设备注册、
 *       启动登录界面并进入 LVGL 主循环
 *
 * 运行环境：Linux + framebuffer 显示 + evdev 触摸输入
 * 目标平台：ARM 嵌入式开发板（通过 arm-linux-gcc 交叉编译）
 * ============================================================ */
#include "2048.h"
#include "snake.h"
#include "lvgl/lvgl.h"
#include "login_scr.h"
#include "music.h"
#include <unistd.h>

int main(void)
{
    // 1. LVGL 核心库初始化：注册内置对象、字体、样式等
    //    必须在任何 LVGL API 调用之前执行
    lv_init();

    /* 2. framebuffer 显示设备初始化 */
    //    基于 Linux /dev/fb0 帧缓冲创建显示设备，使 LVGL 将画面输出到 LCD
    //    lv_linux_fbdev_create() 分配显示设备结构体
    //    lv_linux_fbdev_set_file() 绑定帧缓冲设备文件
    lv_display_t * disp = lv_linux_fbdev_create();
    lv_linux_fbdev_set_file(disp, "/dev/fb0");

    /* 3. evdev 输入设备初始化 */
    //    注册触摸屏输入设备（指针类型），事件节点 /dev/input/event6
    //    LV_INDEV_TYPE_POINTER 表示触摸屏支持点击、滑动等手势
    lv_indev_t * indev = lv_evdev_create(LV_INDEV_TYPE_POINTER, "/dev/input/event6");

    /* 4. 启动应用：进入登录界面 */
    //    注意：lv_demo_widgets() 等示例函数已移除，改为调用自定义入口
    //    login_ui() 会创建登录界面（背景图、输入框、虚拟键盘、登录按钮）
    login_ui();

    /* 5. LVGL 主循环：
     *    - lv_timer_handler() 驱动 LVGL 内部定时器与事件处理
     *      包括：刷新显示、处理输入事件、执行动画等
     *    - usleep(5000) 让出 CPU，约 5ms 刷新一次，降低占用率
     *    - 裸机系统通常用定时器中断调度，此处采用轮询模式
     */
    while(1)
    {
        lv_timer_handler();
        usleep(5000);   // 5ms 延时，平衡流畅度与 CPU 占用
    }

    return 0;
}