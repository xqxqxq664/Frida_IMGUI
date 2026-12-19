#include "InputHandler.h"
#include "imgui.h"
#include "UIManager.h"

extern float g_fab_x;
extern float g_fab_y;
extern bool g_touch_penetration;

namespace InputHandler {

static bool  s_pendingUp = false;
static float s_pendingX = 0.0f;
static float s_pendingY = 0.0f;

bool Handle(int action, float x, float y) {
    ImGuiIO& io = ImGui::GetIO();

    // 将触摸事件同步至 ImGui 上下文
    switch (action) {
        case 0:
            s_pendingUp = false;
            io.AddMousePosEvent(x, y);
            io.AddMouseButtonEvent(0, true);
            break;
        case 2:
            io.AddMousePosEvent(x, y);
            break;
        case 1:
            io.AddMousePosEvent(x, y);
            s_pendingUp = true;
            s_pendingX = x;
            s_pendingY = y;
            break;
        case 3:
            s_pendingUp = false;
            io.AddMouseButtonEvent(0, false);
            break;
        default: break;
    }

    // 拦截悬浮球区域的触摸，防止拖动时穿透给底层游戏
    float fab_size = 110.0f; 
    if (g_fab_x >= 0 && g_fab_y >= 0) {
        if (x >= g_fab_x && x <= g_fab_x + fab_size && y >= g_fab_y && y <= g_fab_y + fab_size) {
            return true; 
        }
    }

    // 全局穿透模式开启时，除悬浮球外一律放行
    if (g_touch_penetration) {
        return false; 
    }

    // 依赖 ImGui 自身的命中判定（WantCaptureMouse）
    // 大窗口未开启或触摸点在窗口外时返回 false，实现原生的触摸透传
    return io.WantCaptureMouse;
}

void FlushPendingUp() {
    if (!s_pendingUp) return;
    s_pendingUp = false;
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(s_pendingX, s_pendingY);
    io.AddMouseButtonEvent(0, false);
}

}