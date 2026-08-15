#ifndef __SNAKE_H__
#define __SNAKE_H__
#include "lvgl.h"
#include <stdlib.h>
#include <time.h>

// 游戏常量定义
#define GRID_SIZE 20   // 单个格子大小（像素）
#define GRID_WIDTH 35  // 网格列数（35列 × 20px = 700px 游戏区域宽度）
#define GRID_HEIGHT 30 // 网格行数（30行 × 20px = 600px 游戏区域高度）
#define GAME_AREA_WIDTH (GRID_WIDTH * GRID_SIZE)   // 游戏区域总宽度
#define GAME_AREA_HEIGHT (GRID_HEIGHT * GRID_SIZE)  // 游戏区域总高度

// 游戏状态枚举
typedef enum {
    GAME_READY,   // 初始化完成，等待玩家点击"开始游戏"
    GAME_START,   // 游戏进行中，蛇在移动
    GAME_PAUSED,  // 游戏暂停
    GAME_OVER     // 游戏结束（撞墙或撞自身）
} GameState;

// 方向枚举：控制蛇的移动方向
typedef enum {
    DIR_UP,       // 向上移动（y 坐标递减）
    DIR_DOWN,     // 向下移动（y 坐标递增）
    DIR_LEFT,     // 向左移动（x 坐标递减）
    DIR_RIGHT     // 向右移动（x 坐标递增）
} Direction;

// 游戏结构体：存储贪吃蛇游戏的所有状态和 UI 控件
typedef struct {
    lv_obj_t *game_area;           // 游戏区域容器（左侧 700x600）
    lv_obj_t *score_label;         // 当前分数显示标签
    lv_obj_t *high_score_label;    // 最高分数显示标签
    lv_obj_t *state_label;         // 游戏状态显示标签

    // 蛇身相关
    lv_obj_t *snake_parts[GRID_WIDTH * GRID_HEIGHT];  // 蛇身各节的 LVGL 对象指针
    lv_point_t snake_pos[GRID_WIDTH * GRID_HEIGHT];    // 蛇身各节在网格中的坐标
    int snake_length;                                 // 蛇的当前长度（单位：节）

    // 食物相关
    lv_obj_t *food_obj;   // 食物的 LVGL 对象指针
    lv_point_t food_pos;  // 食物在网格中的坐标

    // 方向控制
    Direction current_dir;  // 当前实际前进方向
    Direction next_dir;     // 下一步方向（由手势事件更新，下一个定时器周期生效）

    // 分数与速度
    int score;              // 当前分数（每吃一个食物 +10）
    int high_score;         // 历史最高分数
    GameState state;        // 当前游戏状态

    // 定时器
    lv_timer_t *game_timer; // 游戏主循环定时器
    int period;             // 定时器周期（毫秒），越小蛇移动越快
} SnakeGame;

// 对外接口：初始化贪吃蛇游戏
void snake_game_init();

#endif