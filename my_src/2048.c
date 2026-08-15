#include "2048.h"
#include <stdbool.h>
#include "lvgl/lvgl.h"
#include "lvgl/src/libs/freetype/lv_freetype.h"
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

extern void my_ima();
extern void Game2048_button();
extern void snake_button();
extern void change_src();
static void esc_game_event(lv_event_t *e);

// 游戏结构体
static Game2048 game;

// 不同数值方块对应的背景色（从0到2048共12级）
// 索引 0:空(0) 1:2 2:4 3:8 4:16 5:32 6:64 7:128 8:256 9:512 10:1024 11:2048
static const uint32_t tile_colors[] = {
    0xFFFFD6, // 0（空）
    0xFFF0C4, // 2
    0xFFC3A9, // 4
    0xBFFF79, // 8
    0x69FFEE, // 16
    0x679EFF, // 32
    0x465EFF, // 64
    0x904AFF, // 128
    0xDA3EFF, // 256
    0xFF2F94, // 512
    0xF1FF00, // 1024
    0xFF0004  // 2048
};

// 字体缓存相关
// 作用：避免每次 create_font(size) 都重新加载 FreeType 字体，显著减少初始化时间与内存占用
#define FONT_CACHE_MAX 16
typedef struct {
    uint32_t size;       // 字号（key）
    lv_font_t *font;     // 已加载的字体对象（value）
} FontCacheEntry;

static FontCacheEntry font_cache[FONT_CACHE_MAX];
static int font_cache_count = 0;

// 字体创建与缓存：避免重复加载同一字号的FreeType字体
// 查找命中直接返回；未命中则创建并存入缓存
lv_font_t *create_font(uint32_t size) 
{
    // 先查找缓存，命中则直接返回（O(n)，n <= 16）
    for(int i = 0; i < font_cache_count; i++)
    {
        if(font_cache[i].size == size)
        {
            return font_cache[i].font;
        }
    }

    // 缓存未命中，创建新字体
    lv_font_t *font = lv_freetype_font_create(
        FONT_PATH,
        LV_FREETYPE_FONT_RENDER_MODE_NORMAL,   // 常规渲染模式
        size,                                  // 字号
        LV_FREETYPE_FONT_STYLE_NORMAL          // 常规样式
    );
    if (!font) 
    {
        LV_LOG_ERROR("Failed to create font: %s", FONT_PATH);
        return (lv_font_t *)lv_font_default();   // 失败时回退到默认字体
    }

    // 存入缓存（线性表结构，最多 FONT_CACHE_MAX 项）
    if(font_cache_count < FONT_CACHE_MAX)
    {
        font_cache[font_cache_count].size = size;
        font_cache[font_cache_count].font = font;
        font_cache_count++;
    }

    LV_LOG_INFO("Created and cached font size: %d", size);
    return font;
}

// 字体缓存清理：释放所有缓存的字体资源
void font_cache_cleanup(void)
{
    for(int i = 0; i < font_cache_count; i++)
    {
        lv_freetype_font_delete(font_cache[i].font);
        LV_LOG_INFO("Destroyed font size: %d", font_cache[i].size);
    }
    font_cache_count = 0;
}

// 初始化文本样式（封装字体+颜色设置）
void init_text_style(lv_style_t *style, lv_font_t *font, lv_color_t color) 
{
    lv_style_init(style);
    lv_style_set_text_font(style, font);
    lv_style_set_text_color(style, color);
} 

// 最高分持久化文件
#define BEST_SCORE_FILE "best_score.txt"

static void start_game_event(lv_event_t *e);
static void restart_game_event(lv_event_t *e);

// 从文件加载最高分
void load_best_score(void)
{
    FILE *f = fopen(BEST_SCORE_FILE, "r");
    if(f)
    {
        fscanf(f, "%d", &game.best_score);
        fclose(f);
    }
}

// 将最高分保存到文件
static void save_best_score(void)
{
    FILE *f = fopen(BEST_SCORE_FILE, "w");
    if(f)
    {
        fprintf(f, "%d", game.best_score);
        fclose(f);
    }
}


// 创建游戏UI界面（棋盘、标签、按钮等）
// 整体布局（1024x600 分辨率）：
//   左侧 (50,30) ~ (550,530)：4x4 棋盘容器，16 个方块
//   右侧 (662,0) ~ (1024,600)：标题、分数、最高分、开始/重新开始/退出按钮
static void game_ui_creat()
{
    lv_font_t *font1=create_font(48);  // 分数数字
    lv_font_t *font2=create_font(40);  // 标签文字
    lv_font_t *font3=create_font(64);  // "2048"标题
    lv_font_t *font4=create_font(20);  // 退出按钮

    // 主容器
    game.container = lv_obj_create(lv_scr_act());
    lv_obj_set_size(game.container,1024,600);
    lv_obj_remove_flag(game.container, LV_OBJ_FLAG_SCROLLABLE);

    // "2048"大标题
    lv_obj_t *title = lv_label_create(game.container);
    lv_obj_set_size(title,300,108);
    lv_obj_set_pos(title,712,10);
    static lv_style_t style1;
    lv_label_set_text(title,"2048");
    init_text_style(&style1,font3,lv_color_hex(0xFF00F4));
    lv_obj_add_style(title,&style1,LV_STATE_DEFAULT);

    // "分数:" 标签
    lv_obj_t *score = lv_label_create(game.container);
    lv_obj_set_size(score,100,108);
    lv_obj_set_pos(score,662,128);
    static lv_style_t style2;
    lv_label_set_text(score, "分数:");
    init_text_style(&style2,font2,lv_color_hex(0x00));
    lv_obj_add_style(score,&style2,LV_STATE_DEFAULT);

    // 当前分数数字
    game.score_label = lv_label_create(game.container);
    lv_obj_set_size(game.score_label,200,108);
    lv_obj_set_pos(game.score_label,862,128);
    static lv_style_t style3;
    lv_label_set_text(game.score_label, "0");
    init_text_style(&style3,font2,lv_color_hex(0xFF0004));
    lv_obj_add_style(game.score_label,&style3,LV_STATE_DEFAULT);

    // "最高分数:" 标签
    lv_obj_t *best_score = lv_label_create(game.container);
    lv_obj_set_size(best_score,200,108);
    lv_obj_set_pos(best_score,662,246);
    static lv_style_t style4;
    lv_label_set_text(best_score, "最高分数:");
    init_text_style(&style4,font2,lv_color_hex(0x00));
    lv_obj_add_style(best_score,&style4,LV_STATE_DEFAULT);

    // 最高分数数字
    game.best_label = lv_label_create(game.container);
    lv_obj_set_size(game.best_label,200,108);
    lv_obj_set_pos(game.best_label,862,246);
    static lv_style_t style5;
    lv_label_set_text(game.best_label, "0");
    init_text_style(&style5,font2,lv_color_hex(0xFF0004));
    lv_obj_add_style(game.best_label,&style5,LV_STATE_DEFAULT);

    // "开始游戏"按钮
    game.start_but = lv_button_create(game.container);
    lv_obj_set_size(game.start_but,300,108);
    lv_obj_set_pos(game.start_but,662,344);
    lv_obj_set_style_radius(game.start_but, 10, 0);
    lv_obj_set_style_bg_color(game.start_but, lv_color_hex(0x8F7A66), 0);
    lv_obj_set_style_margin_bottom(game.start_but, 40, 0);
    lv_obj_t *start_label = lv_label_create(game.start_but);
    static lv_style_t style6;
    lv_label_set_text(start_label, "开始游戏");
    lv_obj_center(start_label);
    init_text_style(&style6,font2,lv_color_hex(0xFFFFFF));
    lv_obj_add_style(start_label,&style6,LV_STATE_DEFAULT);
    lv_obj_add_event_cb(game.start_but, start_game_event, LV_EVENT_CLICKED, NULL);

    // "重新开始"按钮
    lv_obj_t *restart_but = lv_button_create(game.container);
    lv_obj_set_size(restart_but,300,108);
    lv_obj_set_pos(restart_but,662,462);
    lv_obj_set_style_radius(restart_but,10,0);
    lv_obj_set_style_bg_color(restart_but, lv_color_hex(0x8F7A66),0);
    lv_obj_set_style_margin_bottom(restart_but, 40, 0);
    lv_obj_t *restart_label = lv_label_create(restart_but);
    static lv_style_t style7;
    lv_label_set_text(restart_label, "重新开始");
    lv_obj_center(restart_label);
    init_text_style(&style7,font2,lv_color_hex(0xFFFFFF));
    lv_obj_add_style(restart_label,&style7,LV_STATE_DEFAULT);
    lv_obj_add_event_cb(restart_but, restart_game_event, LV_EVENT_CLICKED, NULL);

    // "退出游戏"按钮（右上角）
    lv_obj_t *esc_but = lv_button_create(game.container);
    lv_obj_set_size(esc_but,100,30);
    lv_obj_set_pos(esc_but,880,0);
    lv_obj_set_style_radius(esc_but,10,0);
    lv_obj_set_style_bg_color(esc_but, lv_color_hex(0x07FF00),0);
    lv_obj_set_style_margin_bottom(esc_but, 40, 0);
    lv_obj_t *esc_label = lv_label_create(esc_but);
    static lv_style_t style8;
    lv_label_set_text(esc_label, "退出游戏");
    lv_obj_center(esc_label);
    init_text_style(&style8,font4,lv_color_hex(0x00));
    lv_obj_add_style(esc_label,&style8,LV_STATE_DEFAULT);
    lv_obj_add_event_cb(esc_but, esc_game_event, LV_EVENT_CLICKED, NULL);

    // 棋盘容器
    lv_obj_t *board_container = lv_obj_create(game.container);
    lv_obj_set_size(board_container, 500, 500);
    lv_obj_set_pos(board_container, 50, 30);
    lv_obj_set_style_bg_color(board_container, lv_color_hex(0x73FBFD), 0);
    lv_obj_set_style_radius(board_container, 10, 0);
    lv_obj_set_style_pad_all(board_container, 10, 0);
    lv_obj_remove_flag(board_container, LV_OBJ_FLAG_SCROLLABLE);

    // 4x4 网格容器
    lv_obj_t *grid = lv_obj_create(board_container);
    lv_obj_set_size(grid, 480, 480);
    lv_obj_set_style_bg_color(grid, lv_color_hex(0x73FBFD), 0);
    lv_obj_set_style_pad_all(grid, 0, 0);
    lv_obj_set_style_border_width(grid, 0, 0);
    lv_obj_remove_flag(grid, LV_OBJ_FLAG_SCROLLABLE);

    // 计算方块尺寸：4个方块 + 3个间隙 = 480px
    int tile_size = 114;
    int tile_margin = 8;

    // 创建16个方块（4x4），每个方块包含容器+数字标签
    for(int i = 0; i < 4; i++) 
    {
        for(int j = 0; j < 4; j++) 
        {
            game.board[i][j].tile = lv_obj_create(grid);
            lv_obj_set_size(game.board[i][j].tile, tile_size, tile_size);
            lv_obj_set_pos(game.board[i][j].tile, 
                j * (tile_size + tile_margin), 
                i * (tile_size + tile_margin));
            lv_obj_set_style_radius(game.board[i][j].tile, 10, 0);
            lv_obj_set_style_bg_color(game.board[i][j].tile, 
                lv_color_hex(tile_colors[0]), 0);
            lv_obj_set_style_shadow_width(game.board[i][j].tile, 0, 0);
            lv_obj_remove_flag(game.board[i][j].tile, LV_OBJ_FLAG_SCROLLABLE);

            game.board[i][j].label = lv_label_create(game.board[i][j].tile);
            lv_label_set_text(game.board[i][j].label, "");
            lv_obj_center(game.board[i][j].label);
            lv_obj_set_style_text_font(game.board[i][j].label, 
                &lv_font_montserrat_32, 0);
            lv_obj_set_style_text_color(game.board[i][j].label, 
                lv_color_hex(0xFF776E65), 0);
        }
    }
}

// 更新指定位置方块的显示（颜色+文字+字体大小）
// 根据方块值自动选择颜色档位与字体大小：
//   - 值 ≤ 4：深色字 (0x776E65)，Montserrat 32号
//   - 值 > 4：浅色字 (0xF9F6F2)，根据位数自动缩减字体
//   - 值为 0 时：清空文字，恢复空色背景
static void update_tile_display(int x, int y)
{
    Tile *tile = &game.board[x][y];
    
    if(tile->value == 0)
    {
        lv_label_set_text(tile->label, "");
        lv_obj_set_style_bg_color(tile->tile, lv_color_hex(tile_colors[0]), 0);
        lv_obj_set_style_text_color(tile->label, lv_color_hex(0xFF776E65), 0);
    } 
    else
    {
        char value_str[10];
        snprintf(value_str, sizeof(value_str), "%d", tile->value);
        lv_label_set_text(tile->label, value_str);
        
        // 通过右移1位计算颜色索引（2->1, 4->2, 8->3, ...）
        int color_index = 0;
        int val = tile->value;
        while(val > 1 && color_index < (int)(sizeof(tile_colors)/sizeof(tile_colors[0]) - 1)) {
            val >>= 1;
            color_index++;
        }
        
        lv_obj_set_style_bg_color(tile->tile, lv_color_hex(tile_colors[color_index]), 0);
        
        // 小数值用深色字，大数值用浅色字
        if(tile->value <= 4) {
            lv_obj_set_style_text_color(tile->label, lv_color_hex(0x776E65), 0);
        } else {
            lv_obj_set_style_text_color(tile->label, lv_color_hex(0xF9F6F2), 0);
        }
        
        // 根据数值位数调整字体大小
        if(tile->value < 100) {
            lv_obj_set_style_text_font(tile->label, &lv_font_montserrat_32, 0);
        } else if(tile->value < 1000) {
            lv_obj_set_style_text_font(tile->label, &lv_font_montserrat_28, 0);
        } else {
            lv_obj_set_style_text_font(tile->label, &lv_font_montserrat_24, 0);
        }
    }
}

// 在随机空位生成新方块（90%概率为2，10%概率为4）
// 算法流程：
//   1. 遍历棋盘收集所有空位坐标到数组 empty_cells[]
//   2. 若有空位则随机选一个位置
//   3. 按 9:1 概率生成 2 或 4，并刷新该方块的显示
static void add_random_tile()
{
    int empty_cells[16][2];
    int empty_count = 0;

    // 收集所有空位置
    for(int i=0;i<4;i++)
    {
        for(int j=0;j<4;j++)
        {
            if(game.board[i][j].value == 0)
            {
                empty_cells[empty_count][0]= i;
                empty_cells[empty_count][1]= j;
                empty_count++;
            }
        }
    }

    if(empty_count>0)
    {
        int index = rand() % empty_count;
        int x = empty_cells[index][0];
        int y = empty_cells[index][1];
        game.board[x][y].value = (rand() % 10 == 0) ? 4 : 2;
        update_tile_display( x,  y);
    }
}

// 初始化/重置游戏棋盘
// 将所有方块置空、清零得分、随机生成 2 个初始方块、更新分数标签
static void init_board(void)
{
    game.score = 0;
    game.game_over = false;

    for(int i = 0;i<4;i++)
    {
        for(int j = 0;j<4;j++)
        {
            game.board[i][j].value=0;
            if(game.board[i][j].label)
            {
                lv_label_set_text(game.board[i][j].label,"");
                lv_obj_set_style_bg_color(game.board[i][j].tile,lv_color_hex(tile_colors[0]),0);
            }
        }
    }

    // 初始生成2个方块
    add_random_tile();
    add_random_tile();

    char score_buf[20];
    snprintf(score_buf,sizeof(score_buf),"%d",game.score);
    lv_label_set_text(game.score_label,score_buf);
}

// 核心算法：列向上移动合并
// 使用双指针（write_pos指向待写入位置，last_pos指向最后一个非空值位置）
// 算法流程（以一列为单位）：
//   1. 从顶部(row=0)向下扫描每个单元格
//   2. 遇到非零值：
//        - 缓存到 last_value/last_pos
//        - 若下一个非零值与之相同 → 合并到 write_pos，得分增加
//        - 若不同 → 将 last_value 写入 write_pos，指针上移
//   3. 扫描结束后把最后一个缓存值落到 write_pos
// 返回值：true 表示本次移动确实有变化（用于判断是否需要生成新方块）
static bool move_col_up(int col)
{
    bool moved = false;
    int write_pos = 0;    // 写入位置（从顶部开始）
    int last_value = 0;   // 上一次遇到的非零值
    int last_pos = -1;    // 上一次非零值的位置

    for(int row = 0;row<4;row++)
    {
        if(game.board[row][col].value !=0)
        {
            if(last_value == 0)
            {
                last_value = game.board[row][col].value;
                last_pos = row;
            }
            else if(game.board[row][col].value == last_value)
            {
                // 相邻同值合并
                int merge_value = last_value * 2;
                game.score += merge_value;
                game.board[write_pos][col].value = merge_value;

                if(last_pos != write_pos)
                {
                    game.board[last_pos][col].value = 0;
                }
                if(row != write_pos)
                {
                    game.board[row][col].value = 0;
                }
                
                write_pos++;
                last_value = 0;
                last_pos = -1;
                moved = true;
            } 
            else
            {
                // 不同值，移动到write_pos位置
                if(write_pos != last_pos)
                {
                    game.board[write_pos][col].value = last_value;
                    game.board[last_pos][col].value = 0;
                    moved = true;
                }
                
                last_value = game.board[row][col].value;
                last_pos = row;
                write_pos++;
            }
        }
    }
    
    // 处理最后一个值
    if(last_value != 0 && write_pos != last_pos)
    {
        game.board[write_pos][col].value = last_value;
        game.board[last_pos][col].value = 0;
        moved = true;
    }
    return moved;
}

// 核心算法：列向下移动合并（与 move_col_up 对称，起始指针在底部 row=3）
static bool move_col_down(int col)
{
    bool moved = false;
    int write_pos = 3;    // 从底部开始
    int last_value = 0;
    int last_pos = -1;
    
    for(int row =3; row >= 0; row--)
    {
        if(game.board[row][col].value != 0) {
            if(last_value == 0)
            {
                last_value = game.board[row][col].value;
                last_pos = row;
            } 
            else if(game.board[row][col].value == last_value)
            {
                int merge_value = last_value * 2;
                game.score += merge_value;
                game.board[write_pos][col].value = merge_value;

                if(last_pos != write_pos)
                {
                    game.board[last_pos][col].value = 0;
                }
                if(row != write_pos)
                {
                    game.board[row][col].value = 0;
                }
                
                write_pos--;
                last_value = 0;
                last_pos = -1;
                moved = true;
            } 
            else
            {
                if(write_pos != last_pos)
                {
                    game.board[write_pos][col].value = last_value;
                    game.board[last_pos][col].value = 0;
                    moved = true;
                }
                
                last_value = game.board[row][col].value;
                last_pos = row;
                write_pos--;
            }
        }
    }
    
    if(last_value != 0 && write_pos != last_pos)
    {
        game.board[write_pos][col].value = last_value;
        game.board[last_pos][col].value = 0;
        moved = true;
    }
    return moved;
}

// 核心算法：行向左移动合并（以行为单位，从左到右扫描）
static bool move_row_left(int row)
{
    bool moved = false;
    int write_pos = 0;
    int last_value = 0;
    int last_pos = -1;
    
    for(int col = 0; col < 4; col++)
    {
        if(game.board[row][col].value != 0)
        {
            if(last_value == 0)
            {
                last_value = game.board[row][col].value;
                last_pos = col;
            } 
            else if(game.board[row][col].value == last_value)
            {
                int merge_value = last_value * 2;
                game.score += merge_value;
                game.board[row][write_pos].value = merge_value;

                if(last_pos != write_pos)
                {
                    game.board[row][last_pos].value = 0;
                }
                if(col != write_pos)
                {
                    game.board[row][col].value = 0;
                }
                
                write_pos++;
                last_value = 0;
                last_pos= -1;
                moved = true;
            } 
            else
            {
                if(write_pos != last_pos)
                {
                    game.board[row][write_pos].value = last_value;
                    game.board[row][last_pos].value = 0;
                    moved = true;
                }
                
                last_value = game.board[row][col].value;
                last_pos = col;
                write_pos++;
            }
        }
    }
    
    if(last_value != 0 && write_pos != last_pos)
    {
        game.board[row][write_pos].value = last_value;
        game.board[row][last_pos].value = 0;
        moved = true;
    }
    return moved;
}

// 核心算法：行向右移动合并（与 move_row_left 对称，从右向左扫描）
static bool move_row_right(int row)
{
    bool moved = false;
    int write_pos = 3;
    int last_value = 0;
    int last_pos = -1;
    
    for(int col =3; col >= 0; col--)
    {
        if(game.board[row][col].value != 0)
        {
            if(last_value == 0)
            {
                last_value = game.board[row][col].value;
                last_pos = col;
            } 
            else if(game.board[row][col].value == last_value)
            {
                int merge_value = last_value * 2;
                game.score += merge_value;
                game.board[row][write_pos].value = merge_value;
                if(last_pos != write_pos)
                {
                    game.board[row][last_pos].value = 0;
                }
                if(col != write_pos)
                {
                    game.board[row][col].value = 0;
                }
                
                write_pos--;
                last_value = 0;
                last_pos = -1;
                moved = true;
            } 
            else
            {
                if(write_pos != last_pos)
                {
                    game.board[row][write_pos].value = last_value;
                    game.board[row][last_pos].value = 0;
                    moved = true;
                }
                
                last_value = game.board[row][col].value;
                last_pos = col;
                write_pos--;
            }
        }
    }
    
    if(last_value != 0 && write_pos != last_pos)
    {
        game.board[row][write_pos].value = last_value;
        game.board[row][last_pos].value = 0;
        moved = true;
    }
    return moved;
}

// 四个方向的批量移动封装
static bool move_up(void)
{
    bool moved = false;
    for(int col = 0; col < 4; col++)
    {
        if(move_col_up(col)) moved = true;
    }
    return moved;
}

static bool move_down(void)
{
    bool moved = false;
    for(int col = 0; col < 4; col++)
    {
        if(move_col_down(col)) moved = true;
    }
    return moved;
}

static bool move_left(void)
{
    bool moved = false;
    for(int row = 0; row < 4; row++)
    {
        if(move_row_left(row)) moved = true;
    }
    return moved;
}

static bool move_right(void)
{
    bool moved = false;
    for(int row = 0; row < 4; row++)
    {
        if(move_row_right(row)) moved = true;
    }
    return moved;
}

// 游戏结束检测：棋盘填满且无相邻相同值
// 两步检查法：
//   1. 扫描是否存在空位（值为0的格子），有空位则游戏继续
//   2. 扫描是否存在相邻可合并（水平或垂直方向上两个相邻格值相同），
//      有可合并则游戏继续
//   3. 以上均不满足 → 返回 true 表示游戏结束
static bool check_game_over(void)
{
    // 先检查是否有空位
    for(int i = 0; i < 4; i++)
    {
        for(int j = 0; j < 4; j++)
        {
            if(game.board[i][j].value == 0)
            {
                return false;
            }
        }
    }
    
    // 再检查是否有相邻可合并
    for(int i = 0; i < 4; i++)
    {
        for(int j = 0; j < 4; j++)
        {
            int current = game.board[i][j].value;
            if(j < 4 - 1 && game.board[i][j+1].value == current)
                return false;
            if(i < 4 - 1 && game.board[i+1][j].value == current)
                return false;
        }
    }
    return true;
}

// 开始游戏按钮回调
static void start_game_event(lv_event_t *e) 
{
    init_board();
    lv_obj_add_state(game.start_but, LV_STATE_DISABLED);
}

// 重新开始按钮回调
static void restart_game_event(lv_event_t *e) 
{
    init_board();
    lv_obj_add_state(game.start_but, LV_STATE_DISABLED);
}

// 退出游戏：返回主菜单
static void esc_game_event(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED)
    {
        change_src();
    }
}

// 触摸屏手势事件处理：根据滑动方向调用对应移动函数
// 流程：判断方向 → 移动 → 生成新方块 → 更新分数/最高分 → 刷新显示 → 判断是否 Game Over
// 注意：只有 move_xxx() 返回 true（棋盘实际发生变化）才会生成新方块，
//       避免无效滑动导致棋盘不断刷新
static void gestur_event_handler(lv_event_t *e)
{
    if(!game.game_over)
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
        bool moved = false;
        switch(dir)
        {
            case LV_DIR_TOP:    moved = move_up(); break;
            case LV_DIR_BOTTOM: moved = move_down(); break;
            case LV_DIR_LEFT:   moved = move_left(); break;
            case LV_DIR_RIGHT:  moved = move_right(); break;
            default: break;
        }
        
        if(moved)
        {
            add_random_tile();                              // 移动后随机生成新方块
            lv_label_set_text_fmt(game.score_label,"%d",game.score);
            
            // 更新最高分并持久化
            if(game.score > game.best_score)
            {
                game.best_score = game.score;
                lv_label_set_text_fmt(game.best_label,"%d",game.best_score);
                save_best_score();
            }
            
            // 刷新所有方块显示
            for(int i = 0; i < 4; i++)
                for(int j = 0; j < 4; j++)
                    update_tile_display(i, j);

            if(check_game_over())
            {
                printf("游戏结束\n");
                game.game_over = true;
                lv_obj_t *msgbox = lv_msgbox_create(lv_screen_active());
                lv_obj_set_size(msgbox,200,100);
                lv_msgbox_add_title(msgbox,"gameover");
                lv_msgbox_add_close_button(msgbox);
                lv_obj_center(msgbox);
            }
        }
    }
}


// 2048游戏初始化：清理旧容器、加载最高分、注册手势事件、创建UI
// 初始化流程：
//   1. 删除旧容器（防止二次进入时内存泄漏）
//   2. 清零 game 结构体
//   3. 从 best_score.txt 读取历史最高分
//   4. 初始化随机数种子
//   5. 注册全屏手势事件（监听滑动方向）
//   6. 创建棋盘 UI 并显示历史最高分
void game_init(void)
{
    // 清理旧容器防止内存泄漏（再次进入游戏时先删除上一次的界面）
    if(game.container)
    {
        lv_obj_del(game.container);
    }

    memset(&game, 0, sizeof(Game2048));

    load_best_score();        // 从 best_score.txt 读取历史最高分
    srand(time(NULL));        // 初始化随机数种子

    // 注册全屏手势事件（监听屏幕上的滑动手势）
    lv_obj_add_event_cb(lv_screen_active(), gestur_event_handler, LV_EVENT_GESTURE, NULL);
    
    game_ui_creat();          // 创建棋盘与右侧控件
    lv_label_set_text_fmt(game.best_label,"%d",game.best_score);
}