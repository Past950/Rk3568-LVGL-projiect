#include "snake.h"

extern const lv_font_t SiYuanHeiTi; 
extern void my_ima();
extern void Game2048_button();
extern void snake_button();
extern void change_src();

extern void init_text_style(lv_style_t *style, lv_font_t *font, lv_color_t color) ;
extern lv_font_t *create_font(uint32_t size);

static void esc_event_cb(lv_event_t * e);
static SnakeGame game;


// 初始化蛇：清空旧蛇身对象并在中央位置创建新蛇
// 初始化步骤：
//   1. 遍历网格，删除旧的蛇身 LVGL 对象（防内存泄漏）
//   2. 在屏幕中央 (GRID_WIDTH/2, GRID_HEIGHT/2) 创建长度为 3 的蛇
//   3. 蛇头使用粉色(0xEF88BE)，蛇身使用绿色(0x8BC34A)
//   4. 初始方向为向右
static void init_snake() {
    // 清除之前的蛇身LVGL对象（防止内存泄漏）
    for(int i = 0; i < GRID_WIDTH * GRID_HEIGHT; i++) {
        if(game.snake_parts[i]) {
            lv_obj_del(game.snake_parts[i]);
            game.snake_parts[i] = NULL;
        }
    }
    
    // 初始化蛇的位置（在屏幕中央）
    game.snake_length = 3;
    int start_x = GRID_WIDTH / 2;
    int start_y = GRID_HEIGHT / 2;
    
    // 依次创建蛇的每一节：蛇头在(start_x,start_y)，身体依次向左排列
    for(int i = 0; i < game.snake_length; i++) {
        game.snake_pos[i].x = start_x - i;
        game.snake_pos[i].y = start_y;
        
        // 创建蛇身显示对象
        game.snake_parts[i] = lv_obj_create(game.game_area);
        lv_obj_set_size(game.snake_parts[i], GRID_SIZE - 2, GRID_SIZE - 2);
        lv_obj_set_pos(game.snake_parts[i], 
                      game.snake_pos[i].x * GRID_SIZE + 1, 
                      game.snake_pos[i].y * GRID_SIZE + 1);
        
        // 蛇头颜色不同（粉色），身体为绿色
        if(i == 0) {
            lv_obj_set_style_bg_color(game.snake_parts[i], lv_color_hex(0xEF88BE), 0);
        } else {
            lv_obj_set_style_bg_color(game.snake_parts[i], lv_color_hex(0x8BC34A), 0);
        }
        
        lv_obj_set_style_radius(game.snake_parts[i], 5, 0);
        lv_obj_set_style_border_width(game.snake_parts[i], 0, 0);
    }
    
    // 初始化方向：默认向右
    game.current_dir = DIR_RIGHT;
    game.next_dir = DIR_RIGHT;
}


// 生成食物：随机位置且不与蛇身重叠
// 算法：循环生成随机坐标，直到位置合法（不在蛇身上）
// 食物显示为红色圆形(0xFF5252)
static void generate_food() {
    // 移除旧食物对象
    if(game.food_obj) {
        lv_obj_del(game.food_obj);
    }
    
    // 循环生成直到食物位置合法（不在蛇身上）
    int valid_position = 0;
    while(!valid_position) {
        valid_position = 1;
        game.food_pos.x = rand() % GRID_WIDTH;
        game.food_pos.y = rand() % GRID_HEIGHT;
        
        // 检查是否与蛇身重叠
        for(int i = 0; i < game.snake_length; i++) {
            if(game.snake_pos[i].x == game.food_pos.x && 
               game.snake_pos[i].y == game.food_pos.y) {
                valid_position = 0;
                break;
            }
        }
    }
    
    // 创建食物显示对象：红色圆形
    game.food_obj = lv_obj_create(game.game_area);
    lv_obj_set_size(game.food_obj, GRID_SIZE - 2, GRID_SIZE - 2);
    lv_obj_set_pos(game.food_obj, 
                  game.food_pos.x * GRID_SIZE + 1, 
                  game.food_pos.y * GRID_SIZE + 1);
    lv_obj_set_style_bg_color(game.food_obj, lv_color_hex(0xFF5252), 0);
    lv_obj_set_style_radius(game.food_obj, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(game.food_obj, 0, 0);
}
// 游戏结束处理：更新状态标签并暂停定时器
// 调用时机：撞墙或撞到自身时触发
static void game_over() {
    game.state = GAME_OVER;
    lv_label_set_text(game.state_label, "状态:游戏结束");
    lv_obj_set_style_text_color(game.state_label, lv_color_hex(0xFF5252), 0);
    
    // 停止游戏定时器，蛇不再移动
    if(game.game_timer) {
        lv_timer_pause(game.game_timer);
    }
}

// 开始游戏：从准备/结束状态进入游戏中状态
// 从 GAME_OVER 状态重新开始时会：
//   - 清零分数、重置蛇/食物
//   - 恢复初始速度 250ms
//   - 启动或恢复定时器
static void start_game() 
{
    if(game.state == GAME_START)
    {
        return ;
    }
    if(game.state == GAME_OVER) {
        // 重置游戏：清零分数、重置蛇和食物、恢复初始速度
        game.score = 0;
        lv_label_set_text_fmt(game.score_label, "当前分数:%d", game.score);
        lv_label_set_text(game.state_label, "状态:游戏中");
        lv_obj_set_style_text_color(game.state_label, lv_color_hex(0x4CAF50), 0);
        game.period = 250;
        lv_timer_set_period(game.game_timer,game.period);
        init_snake();
        generate_food();
    }
    
    game.state = GAME_START;
    lv_label_set_text(game.state_label, "状态:游戏中");
    lv_obj_set_style_text_color(game.state_label, lv_color_hex(0x4CAF50), 0);
    
    // 启动/恢复游戏定时器
    if(game.game_timer) {
        lv_timer_resume(game.game_timer);
    }
}

// 暂停/继续游戏切换
// GAME_START → GAME_PAUSED：暂停定时器、更新标签为橙色
// GAME_PAUSED → GAME_START：恢复定时器、更新标签为绿色
static void pause_game() {
    if(game.state == GAME_START) {
        game.state = GAME_PAUSED;
        lv_label_set_text(game.state_label, "状态:已暂停");
        lv_obj_set_style_text_color(game.state_label, lv_color_hex(0xFF9800), 0);
        
        if(game.game_timer) {
            lv_timer_pause(game.game_timer);
        }
    } else if(game.state == GAME_PAUSED) {
        game.state = GAME_START;
        lv_label_set_text(game.state_label, "状态:游戏中");
        lv_obj_set_style_text_color(game.state_label, lv_color_hex(0x4CAF50), 0);
        
        if(game.game_timer) {
            lv_timer_resume(game.game_timer);
        }
    }
}

// 重新开始游戏：完全重置
// 无论当前状态，均重置为 GAME_START：清零分数、恢复初始速度、重建蛇和食物
static void restart_game() {
    game.score = 0;
    lv_label_set_text_fmt(game.score_label, "当前分数:%d", game.score);
    
    init_snake();
    generate_food();
    
    game.state = GAME_START;
    lv_label_set_text(game.state_label, "状态:游戏中");
    lv_obj_set_style_text_color(game.state_label, lv_color_hex(0x4CAF50), 0);
    
    if(game.game_timer) {
        game.period = 250;            // 恢复初始速度
        lv_timer_set_period(game.game_timer,game.period);
        lv_timer_resume(game.game_timer);
    }
}


// 按钮回调函数
static void start_game_cb(lv_event_t *e) {
    start_game();
}

static void pause_game_cb(lv_event_t *e) {
    pause_game();
}

static void restart_game_cb(lv_event_t *e) {
    restart_game();
}

// 创建游戏区域网格(该区域起始位置 (0,0) 大小(700,600))
// 在深色背景上绘制浅色网格线（垂直线 + 水平线各 GRID_WIDTH+1 / GRID_HEIGHT+1 条）
// 网格线颜色 0x2E2E4E，区域背景 0x1A1A2E
static void create_game_area(lv_obj_t *parent) {
    // 创建游戏区域容器（深色背景）
    game.game_area = lv_obj_create(parent);
    lv_obj_set_size(game.game_area, GAME_AREA_WIDTH, GAME_AREA_HEIGHT);
    lv_obj_set_pos(game.game_area, 0, 0);
    lv_obj_set_style_border_width(game.game_area, 0, 0);
    lv_obj_set_style_pad_all(game.game_area,0,0);
    lv_obj_set_style_border_color(game.game_area, lv_color_hex(0x4A90E2), 0);
    lv_obj_set_style_bg_color(game.game_area, lv_color_hex(0x1A1A2E), 0);
    lv_obj_set_style_radius(game.game_area, 0, 0);
    lv_obj_clear_flag(game.game_area, LV_OBJ_FLAG_SCROLLABLE);
    
    // 绘制垂直网格线
    for(int i = 0; i <= GRID_WIDTH; i++) {
        lv_obj_t *line = lv_obj_create(game.game_area);
        lv_obj_set_size(line, 1, GAME_AREA_HEIGHT);
        lv_obj_set_pos(line, i * GRID_SIZE, 0);
        lv_obj_set_style_bg_color(line, lv_color_hex(0x2E2E4E), 0);
        lv_obj_set_style_border_width(line, 0, 0);
    }
    
    // 绘制水平网格线
    for(int i = 0; i <= GRID_HEIGHT; i++) {
        lv_obj_t *line = lv_obj_create(game.game_area);
        lv_obj_set_size(line, GAME_AREA_WIDTH, 1);
        lv_obj_set_pos(line, 0, i * GRID_SIZE);
        lv_obj_set_style_bg_color(line, lv_color_hex(0x2E2E4E), 0);
        lv_obj_set_style_border_width(line, 0, 0);
    }
}

// 创建控制面板(该区域起始位置 (710,0) 大小(300,600))
// 包含：标题、当前分数、最高分数、游戏状态、开始/暂停/重新开始/退出 按钮
// 使用思源黑体（SiYuanHeiTi）渲染中文标签
static void create_control_panel(lv_obj_t *parent) 
{
    // 游戏标题（使用思源黑体）
    lv_obj_t *title = lv_label_create(parent);
    lv_obj_set_pos(title,710,20);
    lv_obj_set_size(title,300,60);
    lv_obj_set_style_text_font(title, &SiYuanHeiTi, 0);
    lv_label_set_text(title, "贪吃蛇游戏");
    lv_obj_set_style_text_color(title, lv_color_hex(0x4FC3F7), 0);

    
    // 显示当前分数的标签
    game.score_label = lv_label_create(parent);
    lv_obj_set_pos(game.score_label,710,90);
    lv_obj_set_size(game.score_label,300,60);
    lv_label_set_text(game.score_label, "当前分数:0");
    lv_obj_set_style_text_color(game.score_label, lv_color_hex(0x4CAF50), 0);
    lv_obj_set_style_text_font(game.score_label, &SiYuanHeiTi, 0);
    
    // 显示最高分的标签
    game.high_score_label = lv_label_create(parent);
    lv_obj_set_pos(game.high_score_label,710,160);
    lv_obj_set_size(game.high_score_label,300,60);
    lv_label_set_text(game.high_score_label, "最高分数:0");
    lv_obj_set_style_text_color(game.high_score_label, lv_color_hex(0xFF9800), 0);
    lv_obj_set_style_text_font(game.high_score_label, &SiYuanHeiTi, 0);
    
    // 显示游戏状态的标签
    game.state_label = lv_label_create(parent);
    lv_obj_set_pos(game.state_label,710,230);
    lv_obj_set_size(game.state_label,300,60);
    lv_label_set_text(game.state_label, "状态:准备开始");
    lv_obj_set_style_text_color(game.state_label, lv_color_hex(0x4FC3F7), 0);
    lv_obj_set_style_text_font(game.state_label, &SiYuanHeiTi, 0);
    
    // 开始按钮
    lv_obj_t *start_btn = lv_btn_create(parent);
    lv_obj_set_size(start_btn, 300, 60);
    lv_obj_set_pos(start_btn,710,300);
    lv_obj_add_event_cb(start_btn, start_game_cb, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *start_label = lv_label_create(start_btn);
    lv_obj_set_style_text_font(start_label, &SiYuanHeiTi, 0);
    lv_label_set_text(start_label, "开始游戏");
    lv_obj_center(start_label);
    
    // 暂停/继续按钮
    lv_obj_t *pause_btn = lv_btn_create(parent);
    lv_obj_set_size(pause_btn, 300, 60);
    lv_obj_set_pos(pause_btn,710,370);
    lv_obj_add_event_cb(pause_btn, pause_game_cb, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *pause_label = lv_label_create(pause_btn);
    lv_obj_set_style_text_font(pause_label, &SiYuanHeiTi, 0);
    lv_label_set_text(pause_label, "暂停/继续");
    lv_obj_center(pause_label);
    
    // 重新开始按钮
    lv_obj_t *restart_btn = lv_btn_create(parent);
    lv_obj_set_size(restart_btn, 300, 60);
    lv_obj_set_pos(restart_btn,710,440);
    lv_obj_add_event_cb(restart_btn, restart_game_cb, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *restart_label = lv_label_create(restart_btn);
    lv_obj_set_style_text_font(restart_label, &SiYuanHeiTi, 0);
    lv_label_set_text(restart_label, "重新开始");
    lv_obj_center(restart_label);
    
    // 返回按钮：退出贪吃蛇游戏
    lv_font_t *font_e=create_font(30);
    lv_obj_t *esc_btn = lv_btn_create(parent);
    lv_obj_set_pos(esc_btn,710,510);
    lv_obj_set_size(esc_btn, 300, 60);
    lv_obj_add_event_cb(esc_btn, esc_event_cb, LV_EVENT_CLICKED, NULL);
    
    
    lv_obj_t *esc_label = lv_label_create(esc_btn);
    static lv_style_t style_e;
    lv_label_set_text(esc_label, "退出游戏");
    init_text_style(&style_e,font_e,lv_color_hex(0xFFFFFF));
    lv_obj_add_style(esc_label,&style_e,LV_STATE_DEFAULT);
    lv_obj_center(esc_label);

    
}
static void esc_event_cb(lv_event_t * e)
{
	//获取事件的编码
    lv_event_code_t code = lv_event_get_code(e);

    if(code==LV_EVENT_CLICKED)//控件的多个事件共用同一个回调函数，利用code来区分
    {
        change_src();   // 返回主菜单
    }
}

// 游戏定时器回调：每 period 毫秒调用一次，驱动蛇移动
// 执行流程：
//   1. 若游戏不在 GAME_START 状态则直接返回
//   2. 应用最新方向（next_dir → current_dir）
//   3. 保存蛇尾位置（吃食物时在此新增一节）
//   4. 从尾向前逐节移动蛇身
//   5. 按方向移动蛇头
//   6. 撞墙/撞自身检测 → 触发 game_over()
//   7. 吃食物处理：在蛇尾新增一节、加速、加分、重生成食物
//   8. 同步更新所有蛇身 LVGL 对象的显示位置
static void game_timer_cb(lv_timer_t *timer) {
    if(game.state != GAME_START) return;

    // 应用最新方向
    game.current_dir = game.next_dir;
    
    // 保存蛇尾位置（若吃到食物则在蛇尾处新增一节）
    lv_point_t prev_tail = game.snake_pos[game.snake_length - 1];
    
    // 移动蛇身：从尾向前逐节移动
    for(int i = game.snake_length - 1; i > 0; i--) {
        game.snake_pos[i] = game.snake_pos[i - 1];
    }
    
    // 根据方向移动蛇头
    switch(game.current_dir) {
        case DIR_UP:
            game.snake_pos[0].y--;
            break;
        case DIR_DOWN:
            game.snake_pos[0].y++;
            break;
        case DIR_LEFT:
            game.snake_pos[0].x--;
            break;
        case DIR_RIGHT:
            game.snake_pos[0].x++;
            break;
    }
    
    // 撞墙检测：蛇头超出边界则游戏结束
    if(game.snake_pos[0].x < 0 || game.snake_pos[0].x >= GRID_WIDTH ||
       game.snake_pos[0].y < 0 || game.snake_pos[0].y >= GRID_HEIGHT) {
        game_over();
        return;
    }
    
    // 撞到自身检测
    for(int i = 1; i < game.snake_length; i++) {
        if(game.snake_pos[0].x == game.snake_pos[i].x &&
           game.snake_pos[0].y == game.snake_pos[i].y) {
            game_over();
            return;
        }
    }
    
    // 吃到食物：在 prev_tail 位置增加蛇身一节，并加速
    if(game.snake_pos[0].x == game.food_pos.x &&
       game.snake_pos[0].y == game.food_pos.y) {
        game.snake_pos[game.snake_length] = prev_tail;
        
        // 创建新的蛇身段LVGL对象
        game.snake_parts[game.snake_length] = lv_obj_create(game.game_area);
        lv_obj_set_size(game.snake_parts[game.snake_length], GRID_SIZE - 2, GRID_SIZE - 2);
        lv_obj_set_pos(game.snake_parts[game.snake_length], 
                      prev_tail.x * GRID_SIZE + 1, 
                      prev_tail.y * GRID_SIZE + 1);
        lv_obj_set_style_bg_color(game.snake_parts[game.snake_length], lv_color_hex(0x8BC34A), 0);
        lv_obj_set_style_radius(game.snake_parts[game.snake_length], 5, 0);
        lv_obj_set_style_border_width(game.snake_parts[game.snake_length], 0, 0);
        
        game.snake_length++;
        // 每吃到一个食物蛇运动间隔减少 3ms（速度递增）
        game.period -= 3;
        lv_timer_set_period(game.game_timer,game.period);    

        // 增加分数
        game.score += 10;
        lv_label_set_text_fmt(game.score_label, "当前分数:%d", game.score);
        
        // 更新最高分
        if(game.score > game.high_score) {
            game.high_score = game.score;
            lv_label_set_text_fmt(game.high_score_label, "最高分数:%d", game.high_score);
        }
        
        // 重新生成食物
        generate_food();
    }
    
    // 同步更新所有蛇身的LVGL显示位置
    for(int i = 0; i < game.snake_length; i++) {
        if(game.snake_parts[i]) {
            lv_obj_set_pos(game.snake_parts[i], 
                          game.snake_pos[i].x * GRID_SIZE + 1, 
                          game.snake_pos[i].y * GRID_SIZE + 1);
        }
    }
}

// 触摸屏滑动事件(手势事件)处理：根据滑动方向更新 next_dir
// 方向约束：禁止 180° 掉头（否则蛇头立即撞到身体）
//   - 向上滑动 → next_dir = DIR_UP（当前方向不能是 DIR_DOWN）
//   - 向下滑动 → next_dir = DIR_DOWN（当前方向不能是 DIR_UP）
//   - 向左滑动 → next_dir = DIR_LEFT（当前方向不能是 DIR_RIGHT）
//   - 向右滑动 → next_dir = DIR_RIGHT（当前方向不能是 DIR_LEFT）
// 注意：此处只设置 next_dir，真正切换方向在定时器回调 game_timer_cb 中执行
static void gestur_event_handler(lv_event_t *e) 
{
    lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
    switch(dir) {
        case LV_DIR_TOP://上
            if(game.current_dir != DIR_DOWN)
            {
                game.next_dir = DIR_UP;
            }
            break;
        case LV_DIR_BOTTOM://下
            if(game.current_dir != DIR_UP) 
            {
                game.next_dir = DIR_DOWN;
            }
            break;
        case LV_DIR_LEFT://左
            if(game.current_dir != DIR_RIGHT) 
            {
                game.next_dir = DIR_LEFT;
            }
            break;
        case LV_DIR_RIGHT://右
            if(game.current_dir != DIR_LEFT) 
            {
                game.next_dir = DIR_RIGHT;
            }
            break;
        default:
            break;
    }
    
}


// 初始化贪吃蛇游戏：清理旧资源、创建UI、启动定时器与手势监听
// 初始化流程：
//   1. 删除旧定时器 game_timer（若存在）
//   2. 删除旧游戏区域 game_area（及其子控件）
//   3. 清零 SnakeGame 结构体
//   4. 设置初始状态：GAME_READY，速度 250ms
//   5. 创建游戏区域网格 + 控制面板
//   6. 初始化蛇 + 生成食物
//   7. 创建游戏定时器（每 period 毫秒触发一次）
//   8. 注册全屏手势事件监听
void snake_game_init() 
{
    // 删除旧定时器（若存在）
    if(game.game_timer)
    {
        lv_timer_del(game.game_timer);
        game.game_timer = NULL;
    }
    
    // 删除旧游戏区域及其所有子控件
    if(game.game_area)
    {
        lv_obj_del(game.game_area);
    }
    
    memset(&game, 0, sizeof(SnakeGame));
    
    srand(time(NULL));        // 随机种子
    
    game.state = GAME_READY;
    game.period = 250;        // 初始移动间隔 250ms
    
    create_game_area(lv_screen_active());     // 左侧游戏区
    create_control_panel(lv_screen_active()); // 右侧控制面板
    
    init_snake();             // 创建初始蛇
    generate_food();          // 生成食物
    
    // 创建游戏主循环定时器
    game.game_timer = lv_timer_create(game_timer_cb, game.period, NULL);
    
    // 注册手势事件监听
    lv_obj_add_event_cb(lv_screen_active(), gestur_event_handler, LV_EVENT_GESTURE, NULL);
}