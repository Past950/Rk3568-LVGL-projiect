#ifndef __login_scr_h__
#define __login_scr_h__

// ==================== 登录界面与主菜单模块对外接口 ====================

// 屏幕切换相关
void change_src();                    // 登录成功后切换到主菜单
void relogin_event(lv_event_t *e);    // "重新登录"按钮回调

// 主菜单 UI 组件
void login_button();                  // 创建"重新登录"按钮（右下角）
void my_ima();                        // 加载主菜单背景图
void Game2048_button();               // 创建 2048 游戏入口按钮
void snake_button();                  // 创建贪吃蛇游戏入口按钮
void music_button();                  // 创建音乐播放器入口按钮

// 事件回调函数
void kb_event_cb(lv_event_t *e);              // 虚拟键盘事件回调（获焦显示/失焦隐藏）
void ok_button_event_cb(lv_event_t *e);       // 消息框按钮回调（确定/取消）
void login_button_click_event_cb(lv_event_t *e); // 登录按钮点击回调（验证账号密码）
void but_2048_event_cb(lv_event_t * e);        // 2048 按钮事件（加载游戏界面）
void but_snake_event_cb(lv_event_t * e);       // 贪吃蛇按钮事件（加载游戏界面）
void but_music_event_cb(lv_event_t *e);        // 音乐按钮事件（加载音乐界面）

// 登录界面创建
void login_ui();                      // 创建登录界面（含最高分清零、输入框、虚拟键盘等）

// ==================== 跨模块共享的全局函数（extern 声明） ====================

// 游戏模块
extern void snake_game_init();        // 贪吃蛇游戏初始化
extern void game_init(void);          // 2048 游戏初始化

// 通用工具函数
extern void init_text_style(lv_style_t *style, lv_font_t *font, lv_color_t color);  // 初始化文本样式
extern lv_font_t *create_font(uint32_t size);  // 创建/获取缓存字体
extern void font_cache_cleanup(void);  // 清理字体缓存

// 音乐模块
extern void music_init();             // 音乐播放器初始化
extern void stop_music(void);         // 停止音乐播放

// 2048 最高分相关
extern void load_best_score(void);    // 从文件加载最高分

#endif