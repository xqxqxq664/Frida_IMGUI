#include "Tabs.h"
#include "UIManager.h"
#include "KeyboardBridge.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>

extern bool g_touch_penetration;
extern float g_fab_x;
extern float g_fab_y;
extern const char* GetLogFilePath();

namespace Tabs {
    static const char* s_fps_limits[] = { "无限制", "120 FPS", "90 FPS", "60 FPS", "30 FPS", "15 FPS", "5 FPS" };

    struct Swatch { const char* name; ImVec4 rgb; };

    static const Swatch kBgSwatches[] = {
        { "象牙白",   ImVec4(0.97f, 0.98f, 1.00f, 1.0f) },
        { "冷白",     ImVec4(0.91f, 0.94f, 0.98f, 1.0f) },
        { "暖白",     ImVec4(0.98f, 0.96f, 0.92f, 1.0f) },
        { "浅灰",     ImVec4(0.80f, 0.83f, 0.87f, 1.0f) },
        { "中灰",     ImVec4(0.44f, 0.47f, 0.51f, 1.0f) },
        { "石板灰",   ImVec4(0.22f, 0.25f, 0.30f, 1.0f) },
        { "深蓝灰",   ImVec4(0.10f, 0.14f, 0.21f, 1.0f) },
        { "墨黑",     ImVec4(0.05f, 0.06f, 0.08f, 1.0f) },
        { "墨绿",     ImVec4(0.06f, 0.11f, 0.09f, 1.0f) },
        { "暗紫",     ImVec4(0.10f, 0.07f, 0.14f, 1.0f) },
    };

    static const Swatch kCtrlSwatches[] = {
        { "淡蓝",     ImVec4(0.72f, 0.84f, 0.96f, 1.0f) },
        { "天蓝",     ImVec4(0.45f, 0.70f, 0.92f, 1.0f) },
        { "钢蓝",     ImVec4(0.28f, 0.48f, 0.72f, 1.0f) },
        { "青瓷",     ImVec4(0.55f, 0.82f, 0.80f, 1.0f) },
        { "薄荷",     ImVec4(0.62f, 0.88f, 0.72f, 1.0f) },
        { "淡紫",     ImVec4(0.78f, 0.72f, 0.94f, 1.0f) },
        { "暖橙",     ImVec4(0.94f, 0.72f, 0.52f, 1.0f) },
        { "玫瑰",     ImVec4(0.92f, 0.66f, 0.70f, 1.0f) },
        { "中性灰",   ImVec4(0.62f, 0.64f, 0.68f, 1.0f) },
        { "深炭",     ImVec4(0.20f, 0.23f, 0.27f, 1.0f) },
    };

    static const Swatch kAccentSwatches[] = {
        { "雾蓝",     ImVec4(0.32f, 0.52f, 0.78f, 1.0f) },
        { "纯白",     ImVec4(1.00f, 1.00f, 1.00f, 1.0f) },
        { "亮蓝",     ImVec4(0.26f, 0.59f, 0.98f, 1.0f) },
        { "湖青",     ImVec4(0.20f, 0.72f, 0.76f, 1.0f) },
        { "翠绿",     ImVec4(0.30f, 0.78f, 0.48f, 1.0f) },
        { "琥珀",     ImVec4(0.92f, 0.68f, 0.24f, 1.0f) },
        { "珊瑚",     ImVec4(0.94f, 0.45f, 0.42f, 1.0f) },
        { "丁香",     ImVec4(0.68f, 0.48f, 0.88f, 1.0f) },
        { "石墨",     ImVec4(0.30f, 0.33f, 0.38f, 1.0f) },
        { "银灰",     ImVec4(0.78f, 0.82f, 0.88f, 1.0f) },
    };

    static const int kSwatchCount = IM_ARRAYSIZE(kBgSwatches);

    static const char* BgName(int i)    { return kBgSwatches[i < 0 || i >= kSwatchCount ? 0 : i].name; }
    static const char* CtrlName(int i)  { return kCtrlSwatches[i < 0 || i >= kSwatchCount ? 0 : i].name; }
    static const char* AccentName(int i){ return kAccentSwatches[i < 0 || i >= kSwatchCount ? 0 : i].name; }

    static float Luma(ImVec4 c) { return 0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z; }

    static ImVec4 Mix(ImVec4 a, ImVec4 b, float t) {
        return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
                      a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
    }

    static ImVec4 Shade(ImVec4 c, float amt) {
        if (amt >= 0.0f) return ImVec4(c.x + (1.0f - c.x) * amt, c.y + (1.0f - c.y) * amt,
                                       c.z + (1.0f - c.z) * amt, c.w);
        float k = 1.0f + amt;
        return ImVec4(c.x * k, c.y * k, c.z * k, c.w);
    }

    static ImVec4 Hover(ImVec4 c, bool light) { return Shade(c, light ? -0.12f : 0.14f); }
    static ImVec4 Press(ImVec4 c, bool light) { return Shade(c, light ? -0.22f : 0.26f); }

    static int ClampIdx(int v) { return v < 0 ? 0 : (v >= kSwatchCount ? kSwatchCount - 1 : v); }

    static float ClampAlpha(float a) { return a < 0.10f ? 0.10f : (a > 0.98f ? 0.98f : a); }

    static ImVec4 WithAlpha(ImVec4 c, float a) { return ImVec4(c.x, c.y, c.z, a); }

    void ApplyColorScheme() {
        ImGuiStyle& s = ImGui::GetStyle();
        ImGui::StyleColorsDark();

        ImVec4 bg = kBgSwatches[ClampIdx(s_bgPreset)].rgb;
        ImVec4 ctrl = kCtrlSwatches[ClampIdx(s_ctrlPreset)].rgb;
        ImVec4 accent = kAccentSwatches[ClampIdx(s_accentPreset)].rgb;
        float a = ClampAlpha(s_bgAlpha);

        bool light = Luma(bg) > 0.55f;
        ImVec4 txt = light ? ImVec4(0.13f, 0.16f, 0.21f, 1.0f) : ImVec4(0.94f, 0.96f, 1.00f, 1.0f);
        ImVec4 dim = Mix(txt, bg, 0.45f);

        if (Luma(accent) - Luma(bg) > -0.18f && Luma(accent) - Luma(bg) < 0.18f) {
            accent = Mix(accent, light ? ImVec4(0.24f, 0.26f, 0.30f, 1.0f)
                                      : ImVec4(0.86f, 0.90f, 0.96f, 1.0f), 0.65f);
        }
        ImVec4 ctrlAdj = Mix(ctrl, txt, 0.12f);
        ImVec4 surface = Shade(bg, light ? -0.04f : 0.06f);
        ImVec4 popup = Shade(bg, light ? -0.02f : 0.09f);
        ImVec4 title = Shade(bg, light ? -0.10f : 0.13f);
        ImVec4 border = Mix(txt, bg, 0.76f);
        float titleA = a + (1.0f - a) * 0.55f;
        float popupA = a + (1.0f - a) * 0.30f;
        float childA = a + (1.0f - a) * 0.15f;

        s.Colors[ImGuiCol_Text]                  = txt;
        s.Colors[ImGuiCol_TextDisabled]          = dim;
        s.Colors[ImGuiCol_WindowBg]              = WithAlpha(bg, a);
        s.Colors[ImGuiCol_ChildBg]               = WithAlpha(surface, childA);
        s.Colors[ImGuiCol_PopupBg]               = WithAlpha(popup, popupA);
        s.Colors[ImGuiCol_Border]                = border;
        s.Colors[ImGuiCol_BorderShadow]          = ImVec4(0, 0, 0, 0);
        s.Colors[ImGuiCol_TitleBg]               = WithAlpha(title, titleA);
        s.Colors[ImGuiCol_TitleBgCollapsed]      = WithAlpha(title, titleA);
        s.Colors[ImGuiCol_TitleBgActive]         = WithAlpha(Shade(title, light ? -0.06f : 0.10f), titleA);
        s.Colors[ImGuiCol_MenuBarBg]             = WithAlpha(surface, childA);
        s.Colors[ImGuiCol_ScrollbarBg]           = WithAlpha(surface, 0.35f);
        s.Colors[ImGuiCol_ScrollbarGrab]         = ctrlAdj;
        s.Colors[ImGuiCol_ScrollbarGrabHovered]  = Hover(ctrlAdj, light);
        s.Colors[ImGuiCol_ScrollbarGrabActive]   = Press(ctrlAdj, light);
        s.Colors[ImGuiCol_FrameBg]               = Mix(ctrlAdj, bg, 0.28f);
        s.Colors[ImGuiCol_FrameBgHovered]        = Hover(ctrlAdj, light);
        s.Colors[ImGuiCol_FrameBgActive]         = Press(ctrlAdj, light);
        s.Colors[ImGuiCol_Button]                = ctrlAdj;
        s.Colors[ImGuiCol_ButtonHovered]         = Hover(ctrlAdj, light);
        s.Colors[ImGuiCol_ButtonActive]          = Press(ctrlAdj, light);
        s.Colors[ImGuiCol_Header]                = Mix(ctrlAdj, bg, 0.20f);
        s.Colors[ImGuiCol_HeaderHovered]         = Hover(ctrlAdj, light);
        s.Colors[ImGuiCol_HeaderActive]          = Press(ctrlAdj, light);
        s.Colors[ImGuiCol_Separator]             = border;
        s.Colors[ImGuiCol_SeparatorHovered]      = Hover(border, light);
        s.Colors[ImGuiCol_SeparatorActive]       = accent;
        s.Colors[ImGuiCol_ResizeGrip]            = Mix(ctrlAdj, bg, 0.35f);
        s.Colors[ImGuiCol_ResizeGripHovered]     = ctrlAdj;
        s.Colors[ImGuiCol_ResizeGripActive]      = accent;
        s.Colors[ImGuiCol_Tab]                   = Mix(ctrlAdj, bg, 0.42f);
        s.Colors[ImGuiCol_TabHovered]            = Hover(Mix(ctrlAdj, bg, 0.42f), light);
        s.Colors[ImGuiCol_TabActive]             = ctrlAdj;
        s.Colors[ImGuiCol_CheckMark]             = accent;
        s.Colors[ImGuiCol_SliderGrab]            = accent;
        s.Colors[ImGuiCol_SliderGrabActive]      = Press(accent, light);
        s.Colors[ImGuiCol_TextSelectedBg]        = WithAlpha(accent, 0.38f);
        s.Colors[ImGuiCol_DragDropTarget]        = accent;
        s.Colors[ImGuiCol_NavHighlight]          = accent;
    }

    void FillSwatchNames(const char** bg, const char** ctrl, const char** accent, int n) {
        for (int i = 0; i < n && i < kSwatchCount; ++i) {
            bg[i] = BgName(i);
            ctrl[i] = CtrlName(i);
            accent[i] = AccentName(i);
        }
    }

    int SwatchCount() { return kSwatchCount; }

    void DrawSettingsTab() {
        static const char* bgNames[16];
        static const char* ctrlNames[16];
        static const char* accentNames[16];
        static bool namesReady = false;
        if (!namesReady) {
            FillSwatchNames(bgNames, ctrlNames, accentNames, SwatchCount());
            namesReady = true;
        }
        int count = SwatchCount();

        if (ImGui::CollapsingHeader("UI 外观")) {
            ImGui::Text("背景板颜色");
            ImGui::SetNextItemWidth(-1);
            if (ImGui::Combo("##bg_preset", &s_bgPreset, bgNames, count)) ApplyColorScheme();

            ImGui::Spacing();
            ImGui::Text("控件颜色");
            ImGui::SetNextItemWidth(-1);
            if (ImGui::Combo("##ctrl_preset", &s_ctrlPreset, ctrlNames, count)) ApplyColorScheme();

            ImGui::Spacing();
            ImGui::Text("强调色");
            ImGui::SetNextItemWidth(-1);
            if (ImGui::Combo("##accent_preset", &s_accentPreset, accentNames, count)) ApplyColorScheme();

            ImGui::Spacing();
            ImGui::Text("UI 缩放：%.2f", s_uiScale);
            ImGui::SetNextItemWidth(-1);
            if (ImGui::SliderFloat("##uiscale", &s_uiScale, 0.5f, 2.5f, "%.2f")) {
                ImGui::GetIO().FontGlobalScale = s_uiScale;
            }

            ImGui::Spacing();
            ImGui::Text("背景不透明度：%.2f", s_bgAlpha);
            ImGui::SetNextItemWidth(-1);
            if (ImGui::SliderFloat("##bgalpha", &s_bgAlpha, 0.10f, 0.98f, "%.2f")) ApplyColorScheme();

            ImGui::Spacing();
            ImGui::Text("圆角程度：%.2f", s_roundLevel);
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("##round", &s_roundLevel, 0.0f, 1.0f, "%.2f");
        }

        ImGui::Spacing();

        if (ImGui::Checkbox("小悬浮球触摸穿透", &s_touch_penetration)) {
            g_touch_penetration = s_touch_penetration;
        }
        ImGui::SameLine(); ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("开启后，点击悬浮球也会点到底下的游戏；\n关闭后，点击悬浮球完全不会影响游戏。");
        }

        ImGui::Checkbox("调试 FPS", &s_showFps);
        if (s_showFps) {
            ImGui::SetNextItemWidth(-1);
            ImGui::Combo("##fps_limit", &s_fps_limit_idx, s_fps_limits, IM_ARRAYSIZE(s_fps_limits));
        }
        
        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();

        if (ImGui::CollapsingHeader("隐藏性增强", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Checkbox("抹除 ELF 头特征", &g_hide_elf_header);
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("物理隐藏动态库特征，防内存扫描，需重启生效");
            }

            ImGui::Checkbox("memfd重映射隐藏库文件", &g_hide_so_info);
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("重映射内存页为 memfd，此功能默认开启，隐藏库文件，需重启生效");
            }
        }

        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();

        if (ImGui::CollapsingHeader("界面标签页显示设置", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Checkbox("脚本页", &s_show_tab_script);
            ImGui::SameLine();
            ImGui::Checkbox("模板页", &s_show_tab_template);
            ImGui::SameLine();
            ImGui::Checkbox("管理页", &s_show_tab_manage);
            
            ImGui::Checkbox("日志页", &s_show_tab_log);

            bool true_val = true;
            ImGui::BeginDisabled();
            ImGui::Checkbox("设置页(常驻)", &true_val);
            ImGui::EndDisabled();
        }

        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();

        if (ImGui::CollapsingHeader("自动化控制", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Checkbox("定时卸载全部脚本", &s_auto_stop_enable);
            if (s_auto_stop_enable) {
                ImGui::SetNextItemWidth(-1);
                ImGui::SliderInt("##auto_stop_int", &s_auto_stop_interval, 1, 60, "间隔 %d 秒");
                
                float remaining = s_auto_stop_interval - (float)(ImGui::GetTime() - s_auto_stop_timer);
                if (remaining < 0) remaining = 0;
                ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "距离下次卸载还有: %.1f 秒", remaining);
            }
        }

        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();

        ImGui::TextDisabled("配置管理");
        if (ImGui::Button("保存当前设置与脚本", ImVec2(-1, 50))) {
            PerformSilentSave(); 
            ImGui::OpenPopup("保存成功");
        }
        
        if (ImGui::Button("删除所有配置", ImVec2(-1, 50))) {
            std::string logPath = GetLogFilePath();
            if (!logPath.empty()) {
                size_t pos = logPath.find_last_of('/');
                if (pos != std::string::npos) {
                    std::string dir = logPath.substr(0, pos);
                    std::remove((dir + "/modmenu_config.ini").c_str());
                    std::remove((dir + "/modmenu_script.js").c_str());
                    std::remove((dir + "/modmenu_templates.ini").c_str());
                }
            }
            
            s_uiScale = 1.02f;
            s_roundLevel = 0.80f;
            s_bgPreset = 1;
            s_ctrlPreset = 0;
            s_accentPreset = 2;
            s_bgAlpha = 0.90f;
            ImGui::GetIO().FontGlobalScale = s_uiScale;
            s_showFps = false;
            s_fps_limit_idx = 0;
            ApplyColorScheme();
            
            s_touch_penetration = false;
            g_touch_penetration = false;
            g_hide_elf_header = false;
            g_hide_so_info = true;
            s_custom_templates.clear();
            
            s_show_tab_script = true;
            s_show_tab_template = true;
            s_show_tab_manage = true;
            s_show_tab_settings = true;
            s_show_tab_log = true;

            s_auto_stop_enable = false;
            s_auto_stop_interval = 5;

            g_fab_x = -1; 
            g_fab_y = -1;
            snprintf(s_scriptBuf, sizeof(s_scriptBuf), "console.log('Hello Frida GumJS!');\n");

            ImGui::OpenPopup("删除成功");
        }

        if (ImGui::BeginPopupModal("保存成功", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("配置、脚本及自定义模板已成功保存！"); ImGui::Spacing();
            if (ImGui::Button("确定", ImVec2(-1, 40))) { ImGui::CloseCurrentPopup(); } ImGui::EndPopup();
        }
        
        if (ImGui::BeginPopupModal("删除成功", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("所有配置、脚本及模板已清空，恢复默认！"); ImGui::Spacing();
            if (ImGui::Button("确定", ImVec2(-1, 40))) { ImGui::CloseCurrentPopup(); } ImGui::EndPopup();
        }

        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
        ImGui::Text("分辨率：%d x %d", UIManager::GetWidth(), UIManager::GetHeight());
        ImGui::Text("ImGui 版本：%s", IMGUI_VERSION);
        ImGui::Text("项目版本：1.1.1");
        ImGui::Text("状态：运行中");
        if (s_showFps) { ImGui::Spacing(); ImGui::Text("FPS：%.1f", ImGui::GetIO().Framerate); }

        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
        ImGui::TextDisabled("--- 鸣谢 (Open Source Projects) ---");
        ImGui::BulletText("本项目");
        ImGui::TextColored(ImVec4(0.4f, 0.6f, 1.0f, 1.0f), "  https://github.com/xqxqxq664/Frida_IMGUI");
        ImGui::BulletText("Dear ImGui - 强大的 C++ 即时渲染 UI 库");
        ImGui::TextColored(ImVec4(0.4f, 0.6f, 1.0f, 1.0f), "  https://github.com/ocornut/imgui");
        ImGui::BulletText("Frida - 动态插桩工具包 (GumJS 引擎)");
        ImGui::TextColored(ImVec4(0.4f, 0.6f, 1.0f, 1.0f), "  https://github.com/frida/frida");
        ImGui::BulletText("Android NDK & OpenGL ES");
        ImGui::Spacing();
        ImGui::TextWrapped("感谢上述开源项目及其贡献者，本项目基于它们才得以实现。");
    }
}