#pragma once
#include <vector>
#include <string>
#include "imgui.h"

namespace Tabs {
    extern bool s_show_tab_script;
    extern bool s_show_tab_template;
    extern bool s_show_tab_manage;
    extern bool s_show_tab_settings;
    extern bool s_show_tab_log;

    extern bool s_auto_stop_enable;
    extern int s_auto_stop_interval; 
    extern double s_auto_stop_timer;

    extern char s_scriptBuf[131072];
    extern float s_uiScale;
    extern float s_roundLevel;
    extern float s_bgAlpha;
    extern int   s_bgPreset;
    extern int   s_ctrlPreset;
    extern int   s_accentPreset;
    extern bool  s_showFps;
    extern int   s_fps_limit_idx;
    extern bool  s_touch_penetration;

    extern bool g_hide_elf_header;
    extern bool g_hide_so_info;

    extern std::vector<std::pair<std::string, std::string>> s_custom_templates;
    extern std::vector<std::string> s_auto_start_scripts;
    
    extern char  s_new_template_name[64];
    extern char  s_script_path[1024];
    extern int   s_delete_template_idx;

    void ApplyColorScheme();
    void FillSwatchNames(const char** bg, const char** ctrl, const char** accent, int n);
    int SwatchCount();
    int InputTextCallback(ImGuiInputTextCallbackData* data);
    void PushLog(const std::string& log);

    void DrawScriptTab();
    void DrawTemplateTab();
    void DrawManageTab();
    void DrawLogTab();
    void DrawLogContent(bool fill_screen);
    void DrawLogArea();
    void DrawSettingsTab();
    
    void SaveTemplatesToFile();
    void LoadTemplatesFromFile();
    void PerformSilentSave();

    void DrawAll();
}