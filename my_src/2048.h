#ifndef __2048_h__
#define __2048_h__

#include "lvgl.h"

// FreeType 字体配置
// FONT_PATH: 字体文件路径（DroidSansFallback.ttf 支持中文显示）
// 该字体通过 FreeType 渲染，可动态创建任意字号的字体
#define FONT_PATH "./DroidSansFallback.ttf"
// 定义渲染模式常量
#ifndef LV_FREETYPE_FONT_RENDER_MODE_NORMAL
#define LV_FREETYPE_FONT_RENDER_MODE_NORMAL 0   // 常规渲染模式（抗锯齿）
#endif

#ifndef LV_FREETYPE_FONT_STYLE_NORMAL
#define LV_FREETYPE_FONT_STYLE_NORMAL 0         // 常规字体样式
#endif

// 单个方块（Tile）数据结构
// 用于表示 4x4 棋盘中的一个格子
typedef struct
{
    int value;           // 方块上的数字（0 表示空，2/4/8/.../2048）
    lv_obj_t *label;     // 方块内的文字标签（显示数字）
    lv_obj_t *tile;      // 方块背景对象（显示颜色）
} Tile;

// 2048 游戏整体结构体
// 存储游戏状态、棋盘数据、UI 控件引用
typedef struct
{
    Tile board[4][4];    // 4x4 棋盘：board[row][col]
    int score;           // 当前得分（合并方块时累加）
    int best_score;      // 历史最高分（持久化到 best_score.txt）
    bool game_over;      // 游戏是否结束（棋盘填满且无可合并）
    lv_obj_t *score_label;       // 当前分数显示标签
    lv_obj_t *best_label;        // 最高分显示标签
    lv_obj_t *start_but;         // "开始游戏"按钮
    lv_obj_t *container;         // 主容器（包含所有 UI 元素）
} Game2048;

// 对外接口函数
void game_init(void);          // 初始化2048游戏（创建UI、加载最高分、注册手势）
void font_cache_cleanup(void); // 清理字体缓存（释放所有已加载的字体）
void load_best_score(void);   // 从 best_score.txt 加载历史最高分

#endif