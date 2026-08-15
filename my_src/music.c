#include "music.h"
#include "2048.h"
#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include "lvgl/src/libs/freetype/lv_freetype.h"
#include <time.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <sys/wait.h>
#include <stdbool.h>
#include <errno.h>

extern void change_src();
extern void init_text_style(lv_style_t *style, lv_font_t *font, lv_color_t color) ;
extern lv_font_t *create_font(uint32_t size);

// mplayer 子进程管理相关静态变量
static pid_t mplayer_pid = -1;   // mplayer 子进程 PID
static bool is_playing = false;  // 当前是否处于播放状态
static bool is_start = false;    // mplayer 是否已启动
static lv_obj_t * volume_slider;       // 音量滑动条控件
static lv_obj_t * volume_value_label;   // 音量百分比显示标签
static int music_index = 0;      // 当前歌曲索引
static int fd = -1;              // FIFO 管道文件描述符，用于向 mplayer 发送命令
static char *music_name[] = {    // 歌曲列表
    "/1.mp3",
    "/2.mp3"
};
#define MUSIC_COUNT (sizeof(music_name) / sizeof(music_name[0]))


void music_ui()
{
    // 加载多种字号的字体用于不同层级的文字
    // font_music0: 40号大字 - 歌单标题
    // font_music: 24号中号 - 按钮文字（如"一路生花.mp3"）
    // font_music1: 15号小号 - 控制标签（"上一首"、"音量"等）
    lv_font_t *font_music0=create_font(40);   // 歌单标题
    lv_font_t *font_music=create_font(24);    // 按钮文字
    lv_font_t *font_music1=create_font(15);   // 控制面板标签

    // 音乐界面背景图
    lv_obj_t *music_ima_bg = lv_image_create(lv_screen_active());
    lv_obj_set_pos(music_ima_bg,0,0);
    lv_image_set_src(music_ima_bg,"A:/music_bg.bmp");

    // 主容器：承载所有控件
    lv_obj_t *main_container = lv_obj_create(lv_scr_act());
    lv_obj_set_size(main_container,1024,600);
    lv_obj_set_style_bg_opa(main_container, LV_OPA_TRANSP, 0);  // 透明
    lv_obj_remove_flag(main_container,LV_OBJ_FLAG_SCROLLABLE);

    // "返回"按钮：回到主菜单（mplayer 继续后台播放）
    lv_obj_t *ESC_but = lv_btn_create(main_container);
    lv_obj_set_pos(ESC_but,850,10);
    lv_obj_set_size(ESC_but, 100, 60);
    lv_obj_set_style_bg_color(ESC_but,lv_color_hex(0x73FBFD),0);
    lv_obj_set_style_bg_opa(ESC_but, LV_OPA_90, 0);
    lv_obj_set_style_radius(ESC_but,10,0);
    
    lv_obj_t *ESC_label = lv_label_create(ESC_but);
    static lv_style_t style_m;
    lv_label_set_text(ESC_label, "返  回");
    init_text_style(&style_m,font_music,lv_color_hex(0x00));
    lv_obj_add_style(ESC_label,&style_m,LV_STATE_DEFAULT);
    lv_obj_center(ESC_label);
    lv_obj_add_event_cb(ESC_but, ESC_event_cb, LV_EVENT_CLICKED, NULL);

    // "停止"按钮：真正结束 mplayer 进程并停止播放
    lv_obj_t *stop_but = lv_btn_create(main_container);
    lv_obj_set_pos(stop_but,850,80);
    lv_obj_set_size(stop_but, 100, 60);
    lv_obj_set_style_bg_color(stop_but,lv_color_hex(0xFF5555),0);  // 红色
    lv_obj_set_style_bg_opa(stop_but, LV_OPA_90, 0);
    lv_obj_set_style_radius(stop_but,10,0);
    
    lv_obj_t *stop_label = lv_label_create(stop_but);
    static lv_style_t style_stop;
    lv_label_set_text(stop_label, "停  止");
    init_text_style(&style_stop,font_music,lv_color_hex(0xFFFFFF));
    lv_obj_add_style(stop_label,&style_stop,LV_STATE_DEFAULT);
    lv_obj_center(stop_label);
    lv_obj_add_event_cb(stop_but, stop_event_cb, LV_EVENT_CLICKED, NULL);


    //创建歌曲容器（左侧绿色半透明卡片）
    lv_obj_t *music_container = lv_obj_create(main_container);
    lv_obj_set_size(music_container,250,300);
    lv_obj_set_pos(music_container,10,10);
    lv_obj_set_style_bg_color(music_container,lv_color_hex(0x0FFF51),0);
    lv_obj_remove_flag(music_container,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(music_container, LV_OPA_20, 0);

    //歌单标签
    lv_obj_t *music_label0 = lv_label_create(music_container);
    lv_obj_set_pos(music_label0,40,0);
    lv_label_set_text(music_label0,"歌     单");
    static lv_style_t style_0;
    init_text_style(&style_0,font_music0,lv_color_hex(0x002DFF));
    lv_obj_add_style(music_label0,&style_0,0);

    //音乐1按钮
    lv_obj_t *music_btn1 = lv_btn_create(music_container);
    lv_obj_set_size(music_btn1,180,50);
    lv_obj_set_pos(music_btn1,10,70);
    lv_obj_set_style_bg_color(music_btn1,lv_color_hex(0x73FBFD),0);
    lv_obj_set_style_radius(music_btn1,10,0);

    lv_obj_t *music_label1 = lv_label_create(music_btn1);
    static lv_style_t style1;
    lv_label_set_text(music_label1,"一路生花.mp3");
    lv_obj_center(music_label1);
    init_text_style(&style1,font_music,lv_color_hex(0x00));
    lv_obj_add_style(music_label1,&style1,0);
    lv_obj_add_event_cb(music_btn1,event_start_music1,LV_EVENT_CLICKED,NULL);

    //音乐2按钮
    lv_obj_t *music_btn2 = lv_btn_create(music_container);
    lv_obj_set_size(music_btn2,180,50);
    lv_obj_set_pos(music_btn2,10,130);
    lv_obj_set_style_bg_color(music_btn2,lv_color_hex(0x73FBFD),0);
    lv_obj_set_style_radius(music_btn2,10,0);

    lv_obj_t *music_label2 = lv_label_create(music_btn2);
    static lv_style_t style2;
    lv_label_set_text(music_label2,"2.mp3");
    lv_obj_center(music_label2);
    init_text_style(&style2,font_music,lv_color_hex(0x00));
    lv_obj_add_style(music_label2,&style2,0);
    lv_obj_add_event_cb(music_btn2,event_start_music2,LV_EVENT_CLICKED,NULL);

    // 创建控制面板容器（底部：上一首/播放暂停/下一首 + 音量）
    lv_obj_t *control_panel = lv_obj_create(main_container);
    lv_obj_set_size(control_panel, 800, 120);
    lv_obj_set_pos(control_panel, (1024 - 800) / 2+90, 450);  // 居中显示
    lv_obj_remove_flag(control_panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(control_panel, lv_color_hex(0x1E1E1E), 0);
    lv_obj_set_style_border_width(control_panel, 0, 0);
    lv_obj_set_style_radius(control_panel, 20, 0);
    lv_obj_set_style_bg_opa(control_panel, LV_OPA_0, 0);

    // 上一首按钮（左）
    lv_obj_t *prev_btn = lv_btn_create(control_panel);
    lv_obj_set_size(prev_btn, 70, 70);
    lv_obj_set_pos(prev_btn, 150, 10);
    lv_obj_set_style_radius(prev_btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(prev_btn, lv_color_hex(0xEA3FF7), 0);
    lv_obj_set_style_bg_color(prev_btn, lv_color_hex(0x73FBFD), LV_STATE_PRESSED);
    
    lv_obj_t *prev_label = lv_label_create(prev_btn);
    static lv_style_t style3;
    lv_label_set_text(prev_label, "上一首");
    init_text_style(&style3,font_music1,lv_color_hex(0xFFFFFF));
    lv_obj_add_style(prev_label,&style3,0);
    lv_obj_center(prev_label);
    lv_obj_add_event_cb(prev_btn, event_prev_music, LV_EVENT_CLICKED,NULL);

    // 播放/暂停按钮（中）
    lv_obj_t *play_pause_btn = lv_btn_create(control_panel);
    lv_obj_set_size(play_pause_btn, 80, 80);
    lv_obj_set_pos(play_pause_btn, 250, 5);
    lv_obj_set_style_radius(play_pause_btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(play_pause_btn, lv_color_hex(0x73FBFD), 0);
    lv_obj_set_style_bg_color(play_pause_btn, lv_color_hex(0x5AC8FA), LV_STATE_PRESSED);
    
    lv_obj_t *play_label = lv_label_create(play_pause_btn);
    static lv_style_t style4;
    lv_label_set_text(play_label, "播放/暂停");

    init_text_style(&style4,font_music1,lv_color_hex(0x00));
    lv_obj_add_style(play_label,&style4,0);
    lv_obj_center(play_label);
    lv_obj_add_event_cb(play_pause_btn, event_play_pause, LV_EVENT_CLICKED,NULL);

    // 下一首按钮（右）
    lv_obj_t *next_btn = lv_btn_create(control_panel);
    lv_obj_set_size(next_btn, 70, 70);
    lv_obj_set_pos(next_btn, 360, 10);
    lv_obj_set_style_radius(next_btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(next_btn, lv_color_hex(0xEA3FF7), 0);
    lv_obj_set_style_bg_color(next_btn, lv_color_hex(0x73FBFD), LV_STATE_PRESSED);
    
    lv_obj_t *next_label = lv_label_create(next_btn);
    lv_label_set_text(next_label, "下一首");
    init_text_style(&style3,font_music1,lv_color_hex(0xFFFFFF));
    lv_obj_add_style(next_label,&style3,0);
    lv_obj_center(next_label);
    lv_obj_add_event_cb(next_btn, event_next_music, LV_EVENT_CLICKED,NULL);

    // 音量标签
    lv_obj_t *volume_label = lv_label_create(control_panel);
    static lv_style_t style5;
    lv_label_set_text(volume_label, "音量");
    lv_obj_set_pos(volume_label, 480, 45);
    init_text_style(&style5,font_music1,lv_color_hex(0xFFFFFF));
    lv_obj_add_style(volume_label,&style5,0);

    // 音量滑动条
    volume_slider = lv_slider_create(control_panel);
    lv_obj_set_size(volume_slider, 200, 20);
    lv_obj_set_pos(volume_slider, 520, 45);
    lv_slider_set_range(volume_slider, 0, 100);
    lv_slider_set_value(volume_slider, 70, LV_ANIM_OFF);  // 默认音量70%
    
    // 设置滑动条样式：主轨道深灰、指示条青色、圆形滑块
    lv_obj_set_style_bg_color(volume_slider, lv_color_hex(0x4A4A4A), LV_PART_MAIN);
    lv_obj_set_style_bg_color(volume_slider, lv_color_hex(0x73FBFD), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(volume_slider, lv_color_hex(0xFFFFFF), LV_PART_KNOB);
    lv_obj_set_style_radius(volume_slider, 10, LV_PART_MAIN);
    lv_obj_set_style_radius(volume_slider, 10, LV_PART_INDICATOR);
    lv_obj_set_style_radius(volume_slider, LV_RADIUS_CIRCLE, LV_PART_KNOB);
    lv_obj_set_style_pad_all(volume_slider, 0, LV_PART_KNOB);
    
    // 音量值标签（显示百分比）
    volume_value_label = lv_label_create(control_panel);
    static lv_style_t style6;
    lv_label_set_text_fmt(volume_value_label, "%d%%", 70);
    lv_obj_set_pos(volume_value_label, 730, 45);
    init_text_style(&style6,font_music1,lv_color_hex(0xFFFFFF));
    lv_obj_add_style(volume_value_label,&style6,0);
    lv_obj_add_event_cb(volume_slider, event_volume_change, LV_EVENT_VALUE_CHANGED, volume_value_label);

}


// 停止按钮回调：调用 stop_music 真正终止 mplayer
void stop_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED)
    {
        stop_music();
    }
}

/* ------------------------------------------------------------
 * 停止音乐播放：
 *   1. 通过 FIFO 发送 "quit" 命令，通知 mplayer 退出
 *   2. 关闭 FIFO 文件描述符
 *   3. waitpid 回收子进程资源（避免僵尸进程）
 *   4. 重置所有播放状态
 * ------------------------------------------------------------ */
void stop_music(void)
{
    if (fd != -1) {
        write(fd, "quit\n", 5);     // 向 mplayer 发送 quit 命令
        close(fd);
        fd = -1;
    }
    
    if (mplayer_pid > 0) {
        int status;
        waitpid(mplayer_pid, &status, 0);   // 阻塞等待子进程退出
        mplayer_pid = -1;
    }
    
    is_start = false;
    is_playing = false;
    music_index = 0;
    printf("音乐已停止\n");
}

// 退出按钮回调：仅切换屏幕，mplayer 子进程仍在后台运行，实现后台播放
// 与 stop_music() 的区别：
//   - ESC_event_cb 只退出 UI，mplayer 进程不终止，音乐继续播放
//   - stop_music() 才真正终止 mplayer 子进程
void ESC_event_cb(lv_event_t *e)
{
    printf("点击退出按钮，mplayer继续后台播放\n");
    change_src();
}

/* ------------------------------------------------------------
 * 核心播放逻辑：启动 mplayer 或切换歌曲
 *  - 首次点击：fork() 子进程执行 mplayer，父进程打开 FIFO 用于后续控制
 *  - 非首次点击：通过 FIFO 发送 "loadfile" 命令切换歌曲
 *  - 使用 -slave -input file=/1.fifo 让 mplayer 以从机模式接受 FIFO 命令
 * ------------------------------------------------------------ */
static void start_mplayer(int index)
{
    music_index = index;
    
    if(is_start == false)
    {
        // 首次启动 mplayer
        is_playing = true;
        is_start = true;

        pid_t pid = fork();
        if(-1 == pid) {
            perror("fork失败");
            exit(0);
        }
        else if(pid == 0) {
            // 子进程：执行 mplayer 命令
            char cmd[100];
            sprintf(cmd, "mplayer -quiet -slave -input file=/1.fifo %s", music_name[music_index]);
            system(cmd);
            exit(0);
        }
        else {
            // 父进程：保存子进程 PID，打开 FIFO 管道
            mplayer_pid = pid;
            fd = open("/1.fifo", O_WRONLY);
            if(-1 == fd) {
                perror("打开管道失败");
                exit(0);
            }
            printf("mplayer启动 PID: %d, 播放: %s\n", pid, music_name[music_index]);
        }
    }
    else
    {
        // mplayer 已启动：发送 loadfile 命令切换歌曲
        if(fd != -1) {
            char cmd[100];
            sprintf(cmd, "loadfile %s\n", music_name[music_index]);
            write(fd, cmd, strlen(cmd));
            is_playing = true;
        }
    }
}

//music1 按钮回调：点击"一路生花.mp3"按钮，切换到第 0 首
void event_start_music1(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
        printf("切换到: %s\n", music_name[0]);
        start_mplayer(0);     // 调用统一播放逻辑
    }
}

//music2 按钮回调：点击"2.mp3"按钮，切换到第 1 首
void event_start_music2(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
        printf("切换到: %s\n", music_name[1]);
        start_mplayer(1);     // 调用统一播放逻辑
    }
}

//上一首 回调函数（循环播放，到首首时跳到末尾）
// 通过 FIFO 发送 "loadfile" 命令切换歌曲，mplayer 会平滑切换
void event_prev_music(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    
    if(code == LV_EVENT_CLICKED) {
        if(music_index <= 0)
            music_index = MUSIC_COUNT - 1;   // 循环到最后一首
        else
            music_index--;
        
        if(fd != -1) {
            char cmd[100];
            sprintf(cmd, "loadfile %s\n", music_name[music_index]);
            write(fd, cmd, strlen(cmd));
        }
    }
}

//下一首 回调函数（循环播放，到末尾时跳到首首）
// 通过 FIFO 发送 "loadfile" 命令切换歌曲
void event_next_music(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    
    if(code == LV_EVENT_CLICKED) {
        music_index++;
        if(music_index >= (int)MUSIC_COUNT)
            music_index = 0;                  // 循环到第一首
        
        if(fd != -1) {
            char cmd[100];
            sprintf(cmd, "loadfile %s\n", music_name[music_index]);
            write(fd, cmd, strlen(cmd));
        }
    }
}

//播放/暂停 回调函数
// - 未启动时：fork 启动 mplayer 并开始播放
// - 已启动时：通过 FIFO 发送 "pause" 命令（mplayer 会切换播放/暂停状态）
void event_play_pause(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    
    if(code == LV_EVENT_CLICKED)
    {
        is_playing = !is_playing;
        
        if(is_playing)
        {
            printf("播放\n");
            if(is_start == false)
            {
                // 首次启动（与 start_mplayer 逻辑相同，保持一致性）
                printf("启动播放\n");
                is_start = true;
 
                pid_t pid = fork();
                if(-1 == pid)
                {
                    perror("fork失败");
                    exit(0);
                }
                else if(pid == 0)
                {
                    printf("子进程\n");
                    char cmd[100];
                    sprintf(cmd, "mplayer -quiet -slave -input file=/1.fifo %s", music_name[music_index]);
                    printf("%s\n", cmd);
                    system(cmd);
                    exit(0);
                }
                else
                {
                    mplayer_pid = pid;
                    fd = open("/1.fifo", O_WRONLY);
                    if(-1 == fd)
                    {
                        perror("打开管道失败");
                        exit(0);
                    }
                    printf("父进程\n");
                }
            }
            else if(fd != -1) {
                write(fd, "pause\n", 5);    // 恢复播放
            }

        } else {
            printf("暂停\n");
            if(fd != -1) {
                write(fd, "pause\n", 5);    // mplayer 收到 pause 命令会切换状态
            }
        }
    }
}

//音量 回调函数：
//  - 更新 UI 上的音量百分比显示（lv_label_set_text_fmt）
//  - 发送 "volume X 1\n" 命令给 mplayer，X 为音量值，1 表示只设置主声道
//  - 音量范围 0~100，对应滑动条的范围
void event_volume_change(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    
    if(code == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t * slider = lv_event_get_target(e);
        int32_t value = lv_slider_get_value(slider);
        
        if(volume_value_label) {
            lv_label_set_text_fmt(volume_value_label, "%d%%", value);
        }
        
        if(fd != -1) {
            char cmd[100];
            sprintf(cmd, "volume %d 1\n", value);
            write(fd, cmd, strlen(cmd));
        }
    }
}


/* ------------------------------------------------------------
 * 音乐播放器初始化：
 *  - 屏蔽 SIGPIPE：防止 mplayer 退出后管道写入导致父进程崩溃
 *  - 静态 screen_music 使界面可重复进入（不重建 UI，仅切换屏幕）
 *  - 若 mplayer 仍在运行则保留状态；否则重置并等待子进程退出
 * ------------------------------------------------------------ */
void music_init()
{
    signal(SIGPIPE, SIG_IGN);     // 忽略 SIGPIPE 信号，防止父进程崩溃
    
    static lv_obj_t * screen_music = NULL;  
    if(screen_music == NULL)
    {
        screen_music = lv_obj_create(NULL);
        lv_screen_load(screen_music);
        music_ui();
    }
    else
    {
        // 再次进入：直接加载已有 screen，实现"返回主菜单→再次点击音乐"后界面保留
        lv_screen_load(screen_music);
        
        // 检查 mplayer 子进程是否仍在运行
        if(mplayer_pid > 0 && kill(mplayer_pid, 0) == 0)
        {
            printf("mplayer仍在运行，恢复播放状态\n");
        }
        else
        {
            // mplayer 已退出：回收子进程资源并重置状态
            if(mplayer_pid > 0)
            {
                int status;
                waitpid(mplayer_pid, &status, WNOHANG);   // 非阻塞回收
            }
            mplayer_pid = -1;
            is_start = false;
            is_playing = false;
            music_index = 0;
            printf("mplayer已停止，状态已重置\n");
        }
    }
}