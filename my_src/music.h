#ifndef __music_h__
#define __music_h__

#include "lvgl.h"

// ==================== 音乐播放器模块对外接口 ====================

// UI 创建与初始化
void music_ui();                      // 创建音乐播放器界面（歌单、控制面板等）
void music_init();                    // 音乐播放器初始化（屏蔽SIGPIPE、创建/复用屏幕）

// 按钮事件回调
void ESC_event_cb(lv_event_t *e);     // "返回"按钮：退出UI但保持后台播放
void stop_event_cb(lv_event_t *e);    // "停止"按钮：真正终止 mplayer 子进程

// 播放控制
void stop_music(void);                // 停止音乐（发送quit命令、关闭FIFO、回收子进程）

// 歌曲选择
void event_start_music1(lv_event_t *e);  // 点击歌单第1首（一路生花.mp3）
void event_start_music2(lv_event_t *e);  // 点击歌单第2首（2.mp3）

// 播放控制按钮
void event_prev_music(lv_event_t *e);    // "上一首"按钮（循环切换）
void event_next_music(lv_event_t *e);    // "下一首"按钮（循环切换）
void event_play_pause(lv_event_t *e);    // "播放/暂停"按钮
void event_volume_change(lv_event_t *e); // 音量滑动条事件

#endif