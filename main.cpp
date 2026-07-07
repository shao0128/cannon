#define cimg_max_buf_size 2147483648UL
#include "CImg.h"
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <string>

using namespace cimg_library;

// ==================== 常量定义 ====================
const int   SCREEN_W      = 900;          // 屏幕宽度
const int   SCREEN_H      = 600;          // 屏幕高度
const int   GROUND_Y      = 520;          // 地面 Y 坐标
const int   CANNON_X      = 80;           // 大炮底部 X
const int   CANNON_Y      = GROUND_Y;     // 大炮底部 Y
const int   CANNON_LEN    = 55;           // 炮管长度
const int   WHEEL_R       = 15;           // 轮子半径
const double INIT_SPEED   = 12.0;         // 初速度
const double GRAVITY      = 0.35;         // 重力加速度
const double ANGLE_MIN    = 10.0;         // 最小角度 (度)
const double ANGLE_MAX    = 80.0;         // 最大角度 (度)
const double ANGLE_STEP   = 1.5;          // 角度调节步长
const int    TARGET_R     = 20;           // 目标半径
const int    BALL_R       = 6;            // 炮弹半径
const int    FPS          = 60;           // 帧率
const int    TARGET_MIN_X = 400;          // 目标最小 X
const int    TARGET_MAX_X = SCREEN_W - 80;// 目标最大 X
const int    TARGET_MIN_Y = 150;          // 目标最小 Y
const int    TARGET_MAX_Y = GROUND_Y - 50;// 目标最大 Y

// 颜色定义
const unsigned char COLOR_SKY[]     = { 135, 206, 235 };
const unsigned char COLOR_GROUND[]  = { 60, 140, 60 };
const unsigned char COLOR_CANNON[]  = { 80, 80, 80 };
const unsigned char COLOR_WHEEL[]   = { 50, 50, 50 };
const unsigned char COLOR_BALL[]    = { 220, 50, 50 };
const unsigned char COLOR_TARGET[]  = { 255, 180, 0 };
const unsigned char COLOR_TEXT[]    = { 255, 255, 255 };
const unsigned char COLOR_TRAIL[]   = { 255, 100, 100 };

// ==================== 全局游戏状态 ====================
double angle      = 45.0;          // 当前炮管角度 (度)
bool   ballActive = false;         // 炮弹是否在飞行
bool   mouseAim   = true;          // 是否启用鼠标瞄准
double ballX, ballY;               // 炮弹位置
double ballVX, ballVY;             // 炮弹速度分量
int    score      = 0;             // 得分
int    targetX, targetY;           // 目标位置

// 轨迹记录 (用于绘制轨迹线)
const int MAX_TRAIL = 1000;
double trailX[MAX_TRAIL];
double trailY[MAX_TRAIL];
int    trailCount = 0;

// ==================== 辅助函数 ====================

// 生成随机目标位置
void spawnTarget() {
    targetX = TARGET_MIN_X + rand() % (TARGET_MAX_X - TARGET_MIN_X);
    targetY = TARGET_MIN_Y + rand() % (TARGET_MAX_Y - TARGET_MIN_Y);
}

// 将角度转为弧度
inline double toRad(double deg) {
    return deg * M_PI / 180.0;
}

// ==================== 碰撞检测 ====================
bool checkCollision() {
    double dx = ballX - targetX;
    double dy = ballY - targetY;
    double dist = std::sqrt(dx * dx + dy * dy);
    return dist < (BALL_R + TARGET_R);
}

// ==================== 发射炮弹 ====================
void fireCannonball() {
    double rad = toRad(angle);
    ballVX = INIT_SPEED * std::cos(rad);
    ballVY = -INIT_SPEED * std::sin(rad);  // Y轴向上为负
    ballX  = CANNON_X + CANNON_LEN * std::cos(rad);
    ballY  = CANNON_Y - CANNON_LEN * std::sin(rad);
    ballActive = true;
    trailCount = 0;
}

// ==================== 更新物理 ====================
void updatePhysics() {
    if (!ballActive) return;

    // 记录轨迹
    if (trailCount < MAX_TRAIL) {
        trailX[trailCount] = ballX;
        trailY[trailCount] = ballY;
        ++trailCount;
    }

    // 更新位置
    ballX += ballVX;
    ballY += ballVY;

    // 重力影响垂直速度
    ballVY += GRAVITY;

    // 碰撞检测 — 命中目标
    if (checkCollision()) {
        ballActive = false;
        ++score;
        spawnTarget();
        return;
    }

    // 落地检测
    if (ballY >= GROUND_Y - BALL_R) {
        ballActive = false;
        return;
    }

    // 飞出屏幕检测
    if (ballX > SCREEN_W + 50 || ballX < -50 || ballY < -100) {
        ballActive = false;
        return;
    }
}

// ==================== 渲染 ====================
void render(CImg<unsigned char>& canvas, int mouseX, int mouseY) {
    // 1. 天空背景
    canvas.draw_rectangle(0, 0, SCREEN_W - 1, GROUND_Y - 1,
                          COLOR_SKY);

    // 2. 地面
    canvas.draw_rectangle(0, GROUND_Y, SCREEN_W - 1, SCREEN_H - 1,
                          COLOR_GROUND);
    // 地面线条
    canvas.draw_line(0, GROUND_Y, SCREEN_W - 1, GROUND_Y,
                     (unsigned char*)CImg<unsigned char>::vector(40, 100, 40).data());

    // 3. 大炮底座
    canvas.draw_circle(CANNON_X, CANNON_Y - WHEEL_R, WHEEL_R,
                       COLOR_WHEEL);
    canvas.draw_circle(CANNON_X, CANNON_Y - WHEEL_R, WHEEL_R - 3,
                       (unsigned char*)CImg<unsigned char>::vector(100, 100, 100).data());

    // 4. 炮管
    double rad = toRad(angle);
    int tipX = (int)(CANNON_X + CANNON_LEN * std::cos(rad));
    int tipY = (int)(CANNON_Y - CANNON_LEN * std::sin(rad));
    canvas.draw_line(CANNON_X, CANNON_Y, tipX, tipY,
                     COLOR_CANNON, 0.5f);
    // 炮管加粗
    canvas.draw_line(CANNON_X, CANNON_Y + 1, tipX, tipY + 1,
                     COLOR_CANNON, 0.5f);
    canvas.draw_line(CANNON_X, CANNON_Y - 1, tipX, tipY - 1,
                     COLOR_CANNON, 0.5f);
    canvas.draw_circle(tipX, tipY, 4, COLOR_CANNON);

    // 瞄准虚线 (炮弹未发射时显示)
    if (!ballActive && mouseAim) {
        // 从炮口向鼠标方向画虚线
        double aimDX = mouseX - tipX;
        double aimDY = mouseY - tipY;
        double aimLen = std::sqrt(aimDX * aimDX + aimDY * aimDY);
        if (aimLen > 0) {
            double ux = aimDX / aimLen;
            double uy = aimDY / aimLen;
            const int dashLen = 8;
            const int gapLen  = 6;
            double dist = 0;
            bool draw = true;
            while (dist < aimLen && dist < 400) {
                double segEnd = dist + (draw ? dashLen : gapLen);
                if (segEnd > aimLen) segEnd = aimLen;
                if (segEnd > 400) segEnd = 400;
                if (draw) {
                    canvas.draw_line(
                        (int)(tipX + ux * dist), (int)(tipY + uy * dist),
                        (int)(tipX + ux * segEnd), (int)(tipY + uy * segEnd),
                        (unsigned char*)CImg<unsigned char>::vector(255, 255, 100).data(), 0.5f);
                }
                dist = segEnd;
                draw = !draw;
            }
        }
    }

    // 5. 炮弹轨迹
    if (ballActive && trailCount > 1) {
        for (int i = 1; i < trailCount; ++i) {
            canvas.draw_line((int)trailX[i-1], (int)trailY[i-1],
                             (int)trailX[i],   (int)trailY[i],
                             COLOR_TRAIL, 0.5f);
        }
    }

    // 6. 炮弹
    if (ballActive) {
        canvas.draw_circle((int)ballX, (int)ballY, BALL_R, COLOR_BALL);
        canvas.draw_circle((int)ballX, (int)ballY, BALL_R - 2,
                           (unsigned char*)CImg<unsigned char>::vector(255, 100, 100).data());
    }

    // 7. 目标
    // 靶心
    canvas.draw_circle(targetX, targetY, TARGET_R, COLOR_TARGET);
    canvas.draw_circle(targetX, targetY, TARGET_R - 5,
                       (unsigned char*)CImg<unsigned char>::vector(255, 60, 60).data());
    canvas.draw_circle(targetX, targetY, TARGET_R - 10,
                       (unsigned char*)CImg<unsigned char>::vector(255, 255, 255).data());
    // 十字准心
    canvas.draw_line(targetX - TARGET_R, targetY, targetX + TARGET_R, targetY,
                     (unsigned char*)CImg<unsigned char>::vector(200, 0, 0).data(), 0.5f);
    canvas.draw_line(targetX, targetY - TARGET_R, targetX, targetY + TARGET_R,
                     (unsigned char*)CImg<unsigned char>::vector(200, 0, 0).data(), 0.5f);

    // 8. UI 文字
    char buf[128];

    // 分数
    std::sprintf(buf, "Score: %d", score);
    canvas.draw_text(15, 15, buf, COLOR_TEXT,
                     (unsigned char*)CImg<unsigned char>::vector(0, 0, 0).data(),
                     1.0f, 23);

    // 角度
    std::sprintf(buf, "Angle: %.1f deg", angle);
    canvas.draw_text(15, 45, buf, COLOR_TEXT,
                     (unsigned char*)CImg<unsigned char>::vector(0, 0, 0).data(),
                     1.0f, 23);

    // 操作说明
    const int infoX = SCREEN_W - 290;
    canvas.draw_text(infoX, 10, "MOUSE : Aim Cannon",
                     (unsigned char*)CImg<unsigned char>::vector(255, 255, 200).data(),
                     (unsigned char*)CImg<unsigned char>::vector(0, 0, 0).data(),
                     1.0f, 17);
    canvas.draw_text(infoX, 30, "LEFT CLICK / SPACE : Fire",
                     (unsigned char*)CImg<unsigned char>::vector(255, 255, 200).data(),
                     (unsigned char*)CImg<unsigned char>::vector(0, 0, 0).data(),
                     1.0f, 17);
    canvas.draw_text(infoX, 50, "UP / DOWN : Fine Tune",
                     (unsigned char*)CImg<unsigned char>::vector(255, 255, 200).data(),
                     (unsigned char*)CImg<unsigned char>::vector(0, 0, 0).data(),
                     1.0f, 17);
    canvas.draw_text(infoX, 70, "ESC : Quit Game",
                     (unsigned char*)CImg<unsigned char>::vector(255, 255, 200).data(),
                     (unsigned char*)CImg<unsigned char>::vector(0, 0, 0).data(),
                     1.0f, 17);

    // 瞄准模式指示
    const char* aimMode = mouseAim ? "Aim: MOUSE" : "Aim: KEYBOARD";
    canvas.draw_text(15, 75, aimMode,
                     mouseAim ? (unsigned char*)CImg<unsigned char>::vector(100, 255, 100).data()
                              : (unsigned char*)CImg<unsigned char>::vector(255, 255, 100).data(),
                     (unsigned char*)CImg<unsigned char>::vector(0, 0, 0).data(),
                     1.0f, 18);

    // 状态提示
    if (!ballActive) {
        canvas.draw_text(SCREEN_W / 2 - 80, SCREEN_H - 35,
                         "Press SPACE to fire!",
                         (unsigned char*)CImg<unsigned char>::vector(255, 255, 150).data(),
                         (unsigned char*)CImg<unsigned char>::vector(0, 0, 0).data(),
                         1.0f, 20);
    }
}

// ==================== 主函数 ====================
int main() {
    std::srand((unsigned int)std::time(nullptr));

    // 初始化目标
    spawnTarget();

    // 创建画布和窗口
    CImg<unsigned char> canvas(SCREEN_W, SCREEN_H, 1, 3, 0);
    CImgDisplay display(canvas, "Cannon Game - 加农炮游戏");

    // 用于按键防抖
    bool keyUpPressed   = false;
    bool keyDownPressed = false;
    bool keySpacePressed = false;
    bool mousePressed    = false;

    while (!display.is_closed()) {
        // ===== 输入处理 =====

        // 获取鼠标位置
        int mouseX = display.mouse_x();
        int mouseY = display.mouse_y();

        // 鼠标瞄准：根据鼠标位置自动计算角度
        if (mouseAim && !ballActive) {
            double dx = mouseX - CANNON_X;
            double dy = CANNON_Y - mouseY;  // 屏幕Y轴向下，转换为数学Y轴向上
            if (dx > 0) {  // 只在前方半区生效
                double targetAngle = std::atan2(dy, dx) * 180.0 / M_PI;
                if (targetAngle < ANGLE_MIN) targetAngle = ANGLE_MIN;
                if (targetAngle > ANGLE_MAX) targetAngle = ANGLE_MAX;
                angle = targetAngle;
            }
        }

        // 上方向键 - 增加角度（键盘优先，会暂时覆盖鼠标）
        if (display.is_keyARROWUP()) {
            if (!keyUpPressed) {
                mouseAim = false;  // 键盘操作时关闭鼠标瞄准
                angle += ANGLE_STEP;
                if (angle > ANGLE_MAX) angle = ANGLE_MAX;
                keyUpPressed = true;
            }
        } else {
            keyUpPressed = false;
        }

        // 下方向键 - 减小角度
        if (display.is_keyARROWDOWN()) {
            if (!keyDownPressed) {
                mouseAim = false;  // 键盘操作时关闭鼠标瞄准
                angle -= ANGLE_STEP;
                if (angle < ANGLE_MIN) angle = ANGLE_MIN;
                keyDownPressed = true;
            }
        } else {
            keyDownPressed = false;
        }

        // 空格键 - 发射
        if (display.is_keySPACE()) {
            if (!keySpacePressed) {
                if (!ballActive) {
                    mouseAim = true;  // 发射后恢复鼠标瞄准
                    fireCannonball();
                }
                keySpacePressed = true;
            }
        } else {
            keySpacePressed = false;
        }

        // 鼠标左键点击 - 发射
        if (display.button() & 1) {
            if (!mousePressed) {
                if (!ballActive) {
                    mouseAim = true;
                    fireCannonball();
                }
                mousePressed = true;
            }
        } else {
            mousePressed = false;
        }

        // 鼠标右键 - 切换瞄准模式
        if (display.button() & 2) {
            mouseAim = !mouseAim;
        }

        // ESC 退出
        if (display.is_keyESC()) {
            break;
        }

        // ===== 物理更新 =====
        updatePhysics();

        // ===== 渲染 =====
        render(canvas, mouseX, mouseY);
        display.display(canvas);

        // 控制帧率
        display.wait(1000 / FPS);
    }

    return 0;
}
