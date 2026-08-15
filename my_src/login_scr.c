#include "2048.h"
#include "snake.h"
#include "music.h"
#include "lvgl/lvgl.h"
#include "login_scr.h"
#include <stdio.h>

/* ------------------------------------------------------------
 * 登录成功后切换到主菜单
 *  - 新建一个屏幕 screen 并作为当前活动屏幕
 *  - 依次在其上绘制：背景图、2048、贪吃蛇、重新登录、音乐按钮
 *  - 移除滚动标志，防止触摸滑动误触
 * ------------------------------------------------------------ */
void change_src()
{
    // 创建主菜单屏幕并加载
    lv_obj_t *main_scr = lv_obj_create(NULL);
    lv_screen_load(main_scr);
    lv_obj_remove_flag(main_scr, LV_OBJ_FLAG_SCROLLABLE);

    // 依次创建：背景图、2048按钮、贪吃蛇按钮、重新登录按钮、音乐按钮
    my_ima();
    Game2048_button();
    snake_button();
    login_button();
    music_button();
}

// 重新登录按钮回调：停止后台音乐、重置最高分、返回登录界面
// 执行顺序说明：
//   1. stop_music() —— 先停止后台 mplayer，避免残留子进程占据资源
//   2. load_best_score() —— login_ui() 中已将 best_score.txt 置为 "0"，
//      此处重新读取以确保内存中的 game.best_score 与文件保持一致
//   3. 切换屏幕并重新进入 login_ui()，完成新的登录流程
void relogin_event(lv_event_t *e)
{
    stop_music();          // 终止mplayer子进程，关闭FIFO管道、回收僵尸进程
    load_best_score();     // 从 best_score.txt 重新加载最高分（此时文件内容为 "0"）

    // 创建新的屏幕对象并加载，替换掉当前的主菜单屏幕
    lv_obj_t *scr_login = lv_obj_create(NULL);
    lv_screen_load(scr_login);
    lv_obj_remove_flag(scr_login, LV_OBJ_FLAG_SCROLLABLE);  // 禁用滚动，防止误触滑动
    login_ui();            // 重新构建登录界面（含最高分清零操作）
}

// 创建"重新登录"按钮（主菜单右下角绿色按钮）
void login_button()
{
    // 按钮尺寸 150x50，位置 (800, 450)
    lv_obj_t * login_but=lv_button_create(lv_screen_active());
    lv_obj_set_size(login_but,150,50);
    lv_obj_set_pos(login_but,800,450);

    // 绿色半透明样式
    static lv_style_t style;
    lv_style_set_bg_color(&style,lv_color_hex(0x00FF17));   // 绿色背景
    lv_style_set_bg_opa(&style,LV_OPA_50);                  // 50% 透明度
    lv_style_set_radius(&style,10);                         // 圆角半径
    lv_obj_add_style(login_but,&style,LV_STATE_DEFAULT);

    // 按钮文字标签
    static lv_style_t style1;
    lv_font_t *fonts=create_font(28);                      // 复用字体缓存
    lv_obj_t * label = lv_label_create(login_but);
    lv_label_set_text(label,"重新登录");
    lv_obj_center(label);
    init_text_style(&style1,fonts,lv_color_hex(0x00));     // 黑色文字
    lv_obj_add_style(label,&style1,LV_STATE_DEFAULT);

    // 绑定点击回调
    lv_obj_add_event_cb(login_but, relogin_event, LV_EVENT_CLICKED, NULL);
}

// 键盘事件回调：文本框获焦时显示键盘，失焦时隐藏
// 实现虚拟键盘与输入框的焦点绑定：
//   - 获焦(LV_EVENT_FOCUSED)：显示键盘并将其绑定到该文本框，
//     用户在键盘上的按键会自动写入文本框
//   - 失焦(LV_EVENT_DEFOCUSED)：隐藏键盘并解除绑定，
//     防止键入内容继续写入
void kb_event_cb(lv_event_t *e)
{
    lv_obj_t * ta = lv_event_get_target(e);       // 触发事件的文本框
    lv_obj_t * kb = (lv_obj_t *)lv_event_get_user_data(e);  // 键盘对象
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED)   // 文本框被聚焦（光标进入）
   {
       lv_obj_remove_flag(kb,LV_OBJ_FLAG_HIDDEN);   // 显示键盘
       lv_keyboard_set_textarea(kb,ta);             // 将键盘绑定到该文本框，键入内容会写入
   }
   else if(code == LV_EVENT_DEFOCUSED)  // 文本框失焦
   {
       lv_obj_add_flag(kb,LV_OBJ_FLAG_HIDDEN);     // 隐藏键盘
       lv_keyboard_set_textarea(kb,NULL);           // 解除绑定
   }
}

// 消息框按钮回调：通过按钮文本区分"确定"/"取消"
void ok_button_event_cb(lv_event_t *e)
{
    lv_obj_t * but = lv_event_get_target(e);        // 获取被点击的按钮
    lv_obj_t * lab = lv_obj_get_child(but,0);       // 获取按钮上的文字标签
    const char * text = lv_label_get_text(lab);     // 获取文字内容
    lv_obj_t * msg = (lv_obj_t*)lv_event_get_user_data(e);  // 获取消息框对象

    // 根据按钮文字执行不同操作
    if(strcmp(text,"确定")==0)
    {
        printf("确定\n");
        lv_msgbox_close(msg);
    }
    else if(strcmp(text,"取消")==0)
    {
        printf("取消\n");
        lv_msgbox_close(msg);
    }
}

// 登录按钮回调：验证用户名密码（从屏幕子控件中获取文本框）
// 验证流程：
//   1. 通过 lv_obj_get_child() 按索引获取用户名/密码文本框
//      注意：索引依赖 login_ui() 中子控件的创建顺序，需保持一致
//   2. 读取文本框内容，与预设账号密码比对
//   3. 成功 → 切换到主菜单；失败 → 弹出错误提示消息框
void login_button_click_event_cb(lv_event_t * e)
{
    // 通过子控件索引获取用户名和密码输入框
    // 注意：屏幕子控件顺序依赖 login_ui() 中创建顺序，索引需保持一致
    lv_obj_t * user_ta = lv_obj_get_child(lv_screen_active(),3);
    lv_obj_t * pass_ta = lv_obj_get_child(lv_screen_active(),4);
    const char * user_ta_text = lv_textarea_get_text(user_ta);
    const char * pass_ta_text = lv_textarea_get_text(pass_ta);

    static lv_style_t style;
    lv_font_t *font = create_font(20);
    init_text_style(&style,font,lv_color_hex(0x00));

    // 账号：wyy  密码：123456
    if(strcmp(user_ta_text,"wyy")==0 && strcmp(pass_ta_text,"123456")==0)
   {
        printf("登录成功\n");
        change_src();      // 跳转主菜单
   }
   else
   {
       printf("登录失败\n");
       // 弹出错误提示消息框
       lv_obj_t * msg = lv_msgbox_create(lv_screen_active());
       lv_obj_set_size(msg,300,300);
       lv_msgbox_add_title(msg, "警报");
       lv_msgbox_add_text(msg,"登录失败");
       lv_msgbox_add_close_button(msg);
       lv_obj_add_style(msg,&style,LV_STATE_DEFAULT);
       lv_obj_t *but1 = lv_msgbox_add_footer_button(msg,"确定");
       lv_obj_t *but2 = lv_msgbox_add_footer_button(msg,"取消");
       lv_obj_add_event_cb(but1,ok_button_event_cb,LV_EVENT_CLICKED,(void*)msg);
       lv_obj_add_event_cb(but2,ok_button_event_cb,LV_EVENT_CLICKED,(void*)msg);
   }
}

// 创建登录界面：每次登录将best_score.txt清零，重置2048最高分
// 界面布局（分辨率 1024x600）：
//   - 背景图 login_bg.bmp 铺满屏幕
//   - "用户名"标签 + 输入框 (250, 100)
//   - "密码"标签 + 输入框 (250, 200)
//   - 虚拟键盘 (初始隐藏)
//   - "登录"按钮 (500, 150)
void login_ui()
{
    // 每次进入登录界面，将最高分重置为0
    // 目的：确保每次登录玩家都是从 0 分开始，最高分不会跨会话保留
    {
        FILE *f = fopen("best_score.txt", "w");
        if(f)
        {
            fprintf(f, "0");   // 以 "w" 模式打开会清空文件后写入 "0"
            fclose(f);
        }
    }

    static lv_style_t style;
    lv_font_t *font = create_font(20);          // 字体缓存：20号字体
    init_text_style(&style,font,lv_color_hex(0x00));   // 初始化黑色文字样式

    // 登录背景图片（置于最底层）
    lv_obj_t *login_bg = lv_image_create(lv_screen_active());
    lv_obj_set_pos(login_bg,0,0);
    lv_image_set_src(login_bg,"A:/login_bg.bmp");
    lv_obj_move_to_index(login_bg, 0);

    // "用户名"标签
    lv_obj_t * label1=lv_label_create(lv_screen_active());
    lv_obj_set_size(label1,100,50);
    lv_obj_set_pos(label1,150,110);
    lv_label_set_text(label1,"用户名");
    lv_obj_add_style(label1,&style,LV_STATE_DEFAULT);

    // "密码"标签
    lv_obj_t * label2=lv_label_create(lv_screen_active());
    lv_obj_set_size(label2,100,50);
    lv_obj_set_pos(label2,150,210);
    lv_label_set_text(label2,"密    码");
    lv_obj_add_style(label2,&style,LV_STATE_DEFAULT);

    // 用户名输入框
    lv_obj_t * ta1 = lv_textarea_create(lv_screen_active());
    lv_obj_set_size(ta1,150,50);
    lv_obj_set_pos(ta1,250,100);

    // 密码输入框
    lv_obj_t * ta2 = lv_textarea_create(lv_screen_active());
    lv_obj_set_size(ta2,150,50);
    lv_obj_set_pos(ta2,250,200);

    // 虚拟键盘：初始隐藏，获焦时自动显示
    lv_obj_t * kb = lv_keyboard_create(lv_screen_active());
    lv_obj_add_flag(kb,LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(ta1,kb_event_cb,LV_EVENT_FOCUSED,(void*)kb);
    lv_obj_add_event_cb(ta1,kb_event_cb,LV_EVENT_DEFOCUSED,(void*)kb);
    lv_obj_add_event_cb(ta2,kb_event_cb,LV_EVENT_FOCUSED,(void*)kb);
    lv_obj_add_event_cb(ta2,kb_event_cb,LV_EVENT_DEFOCUSED,(void*)kb);

    // 登录按钮（带青色半透明背景）
    lv_obj_t *button = lv_button_create(lv_screen_active());
    lv_obj_set_size(button,100,70);
    lv_obj_set_pos(button,500,150);
    static lv_style_t style1;
    lv_style_init(&style1);
    lv_style_set_bg_color(&style1,lv_color_hex(0x73FBFD));   // 青色
    lv_style_set_bg_opa(&style1,LV_OPA_50);
    lv_obj_add_style(button,&style1,LV_STATE_DEFAULT);
    lv_obj_t *label = lv_label_create(button);
    lv_label_set_text(label,"登录");
    lv_obj_center(label);
    lv_obj_add_style(label,&style,LV_STATE_DEFAULT);
    lv_obj_add_event_cb(button,login_button_click_event_cb,
        LV_EVENT_CLICKED,NULL);
}

// 主菜单背景图
void my_ima()
{
    // 加载背景位图作为主菜单底图
    lv_obj_t *ima_bg = lv_image_create(lv_screen_active());
    lv_obj_set_pos(ima_bg,0,0);
    lv_image_set_src(ima_bg,"A:./bg.bmp");
}

// 2048游戏入口按钮（主菜单左上）
void Game2048_button()
{
    // 图片按钮：按下与松开均显示 2048.bmp
    lv_obj_t * ib = lv_imagebutton_create(lv_screen_active());
    lv_obj_set_pos(ib,10,10);
    lv_imagebutton_set_src(ib,LV_IMAGEBUTTON_STATE_PRESSED,NULL,"A:./2048.bmp",NULL);
    lv_imagebutton_set_src(ib,LV_IMAGEBUTTON_STATE_RELEASED,NULL,"A:./2048.bmp",NULL);
    lv_obj_add_event_cb(ib,but_2048_event_cb,LV_EVENT_CLICKED,NULL);
}

// 贪吃蛇游戏入口按钮（主菜单左下）
void snake_button()
{
    lv_obj_t * ib = lv_imagebutton_create(lv_screen_active());
    lv_obj_set_pos(ib,10,300);
    lv_imagebutton_set_src(ib,LV_IMAGEBUTTON_STATE_PRESSED,NULL,"A:./snake.bmp",NULL);
    lv_imagebutton_set_src(ib,LV_IMAGEBUTTON_STATE_RELEASED,NULL,"A:./snake.bmp",NULL);
    lv_obj_add_event_cb(ib,but_snake_event_cb,LV_EVENT_CLICKED,NULL);
}

// 音乐播放器入口按钮（主菜单右上）
void music_button()
{
    lv_obj_t * ib = lv_imagebutton_create(lv_screen_active());
    lv_obj_set_pos(ib,800,10);
    lv_imagebutton_set_src(ib,LV_IMAGEBUTTON_STATE_PRESSED,NULL,"A:./music.bmp",NULL);
    lv_imagebutton_set_src(ib,LV_IMAGEBUTTON_STATE_RELEASED,NULL,"A:./music.bmp",NULL);
    lv_obj_add_event_cb(ib,but_music_event_cb,LV_EVENT_CLICKED,NULL);
}

// 2048按钮事件：加载2048游戏界面
void but_2048_event_cb(lv_event_t * e)
{
    lv_obj_t *scr_2048=lv_obj_create(NULL);
    lv_screen_load(scr_2048);
    game_init();    // 进入2048游戏初始化流程
}

// 贪吃蛇按钮事件：加载贪吃蛇游戏界面
void but_snake_event_cb(lv_event_t * e)
{
    lv_obj_t *scr_snake=lv_obj_create(NULL);
    lv_screen_load(scr_snake);
    snake_game_init();    // 进入贪吃蛇游戏初始化流程
}

// 音乐按钮事件：加载音乐播放器界面
void but_music_event_cb(lv_event_t *e)
{
    lv_obj_t *scr_music=lv_obj_create(NULL);
    lv_screen_load(scr_music);
    music_init();    // 进入音乐播放器初始化流程（保留后台播放能力）
}