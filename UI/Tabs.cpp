#include "Tabs.h"
#include "UIManager.h"
#include "KeyboardBridge.h"

#include <cstring>
#include <deque>
#include <string>
#include <vector>
#include <cstdlib>
#include <cstdio>
#include <algorithm>
#include <sstream>

extern void SaveConfigToFile(const char* content);
extern void SaveScriptToFile(const char* content);
extern const char* GetConfigCache();
extern const char* GetScriptCache();
extern const char* GetLogFilePath();
extern void StopAllScripts();

extern float g_fab_x;
extern float g_fab_y;
extern bool g_touch_penetration;

namespace Tabs {

bool s_show_tab_script = true;
bool s_show_tab_template = true;
bool s_show_tab_manage = true;
bool s_show_tab_settings = true;
bool s_show_tab_log = true;

bool s_auto_stop_enable = false;
int s_auto_stop_interval = 5; 
double s_auto_stop_timer = 0.0;

char s_scriptBuf[131072] = R"raw(console.log("Frida版本: " + Frida.version);
console.log("目标架构: " + Process.arch);

if (Java.available) {
    Java.perform(function() {
        var app = Java.use('android.app.ActivityThread').currentApplication();
        var pkg = app ? app.getPackageName() : "未获取到";
        console.log("目标包名: " + pkg);
    });
})raw";

float s_uiScale = 1.02f;
float s_roundLevel = 0.80f;
float s_bgAlpha = 0.90f;
int   s_bgPreset = 1;
int   s_ctrlPreset = 0;
int   s_accentPreset = 2;
bool  s_showFps = false;
int   s_fps_limit_idx = 0;
bool  s_touch_penetration = false;

bool g_hide_elf_header = false;
bool g_hide_so_info = true; 

std::vector<std::pair<std::string, std::string>> s_custom_templates;
std::vector<std::string> s_auto_start_scripts;

char  s_new_template_name[64] = "";
char  s_script_path[1024] = "";
int   s_delete_template_idx = -1;

int InputTextCallback(ImGuiInputTextCallbackData* data) {
    if (!KeyboardBridge::HasPending()) return 0;
    std::string text = KeyboardBridge::TakePending();
    data->DeleteChars(0, data->BufTextLen);
    data->InsertChars(0, text.c_str());
    char* userBuf = (char*)data->UserData;
    if (userBuf) { snprintf(userBuf, data->BufSize, "%s", text.c_str()); }
    return 0;
}

void SaveTemplatesToFile() {
    std::string logPath = GetLogFilePath();
    if (logPath.empty()) return;
    size_t pos = logPath.find_last_of('/');
    if (pos == std::string::npos) return;
    std::string dir = logPath.substr(0, pos);
    std::string path = dir + "/modmenu_templates.ini";
    
    FILE* f = fopen(path.c_str(), "w");
    if (f) {
        for (auto& t : s_custom_templates) {
            std::string code = t.second;
            for (size_t i = 0; i < code.length(); ++i) {
                if (code[i] == '\n') { code.replace(i, 1, "\\n"); i++; }
                else if (code[i] == '\r') { code.erase(i, 1); i--; }
            }
            fprintf(f, "%s|%s\n", t.first.c_str(), code.c_str());
        }
        fclose(f);
    }
}

void LoadTemplatesFromFile() {
    s_custom_templates.clear();
    std::string logPath = GetLogFilePath();
    if (logPath.empty()) return;
    size_t pos = logPath.find_last_of('/');
    if (pos == std::string::npos) return;
    std::string dir = logPath.substr(0, pos);
    std::string path = dir + "/modmenu_templates.ini";

    FILE* f = fopen(path.c_str(), "r");
    if (f) {
        static char line[262144];
        while (fgets(line, sizeof(line), f)) {
            std::string str(line);
            if (!str.empty() && str.back() == '\n') str.pop_back();
            
            size_t sep = str.find('|');
            if (sep != std::string::npos) {
                std::string name = str.substr(0, sep);
                std::string code = str.substr(sep + 1);
                size_t p = 0;
                while ((p = code.find("\\n", p)) != std::string::npos) {
                    code.replace(p, 2, "\n");
                    p++;
                }
                s_custom_templates.push_back({name, code});
            }
        }
        fclose(f);
    }
}

void PerformSilentSave() {
    char configStr[16384] = {0};
    snprintf(configStr, sizeof(configStr),
        "ui_scale=%.2f\nbg_preset=%d\nctrl_preset=%d\naccent_preset=%d\nbg_alpha=%.2f\n"
        "show_fps=%d\nfps_limit=%d\nfab_x=%.1f\nfab_y=%.1f\npenetration=%d\n"
        "tab_script=%d\ntab_template=%d\ntab_manage=%d\ntab_settings=%d\ntab_log=%d\n"
        "auto_stop=%d\nauto_stop_int=%d\nhide_elf=%d\nhide_soinfo=%d\nround=%.2f\n",
        s_uiScale, s_bgPreset, s_ctrlPreset, s_accentPreset, s_bgAlpha,
        s_showFps ? 1 : 0, s_fps_limit_idx, g_fab_x, g_fab_y, s_touch_penetration ? 1 : 0,
        s_show_tab_script ? 1 : 0, s_show_tab_template ? 1 : 0, s_show_tab_manage ? 1 : 0, s_show_tab_settings ? 1 : 0, s_show_tab_log ? 1 : 0,
        s_auto_stop_enable ? 1 : 0, s_auto_stop_interval, g_hide_elf_header ? 1 : 0, g_hide_so_info ? 1 : 0,
        s_roundLevel);

    std::string autoStartStr = "auto_start=";
    for (size_t i = 0; i < s_auto_start_scripts.size(); ++i) {
        autoStartStr += s_auto_start_scripts[i];
        if (i < s_auto_start_scripts.size() - 1) autoStartStr += "|";
    }
    autoStartStr += "\n";
    strncat(configStr, autoStartStr.c_str(), sizeof(configStr) - strlen(configStr) - 1);

    SaveConfigToFile(configStr);
    SaveScriptToFile(s_scriptBuf);
    SaveTemplatesToFile();
}

void DrawAll() {
    static bool s_styleApplied = false;
    if (!s_styleApplied) {
        ImGui::GetStyle().ScrollbarSize = 50.0f;
        s_styleApplied = true;
    }

    static bool s_configLoaded = false;
    if (!s_configLoaded) {
        std::string configStr = GetConfigCache();
        if (!configStr.empty()) {
            char line[1024];
            const char* ptr = configStr.c_str();
            int legacyTheme = -1;
            bool hasScheme = false;
            while (*ptr) {
                size_t lineLen = strcspn(ptr, "\n");
                if (lineLen > 0 && lineLen < sizeof(line)) {
                    snprintf(line, sizeof(line), "%.*s", (int)lineLen, ptr);
                    char* eq = strchr(line, '=');
                    if (eq) {
                        *eq = '\0';
                        const char* key = line; const char* val = eq + 1;
                        if (strcmp(key, "ui_scale") == 0) { s_uiScale = atof(val); ImGui::GetIO().FontGlobalScale = s_uiScale; }
                        else if (strcmp(key, "bg_preset") == 0) { s_bgPreset = atoi(val); hasScheme = true; }
                        else if (strcmp(key, "ctrl_preset") == 0) { s_ctrlPreset = atoi(val); hasScheme = true; }
                        else if (strcmp(key, "accent_preset") == 0) { s_accentPreset = atoi(val); hasScheme = true; }
                        else if (strcmp(key, "bg_alpha") == 0) { s_bgAlpha = atof(val); hasScheme = true; }
                        else if (strcmp(key, "frost") == 0) { float v = atof(val); s_bgAlpha = 0.10f + 0.88f * (v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v)); }
                        else if (strcmp(key, "round") == 0) { s_roundLevel = atof(val); if (s_roundLevel < 0.0f) s_roundLevel = 0.0f; if (s_roundLevel > 1.0f) s_roundLevel = 1.0f; }
                        else if (strcmp(key, "theme") == 0) { legacyTheme = atoi(val); }
                        else if (strcmp(key, "show_fps") == 0) { s_showFps = (atoi(val) != 0); }
                        else if (strcmp(key, "fps_limit") == 0) { s_fps_limit_idx = atoi(val); }
                        else if (strcmp(key, "fab_x") == 0) { g_fab_x = atof(val); }
                        else if (strcmp(key, "fab_y") == 0) { g_fab_y = atof(val); }
                        else if (strcmp(key, "penetration") == 0) { s_touch_penetration = (atoi(val) != 0); g_touch_penetration = s_touch_penetration; }
                        else if (strcmp(key, "hide_elf") == 0) { g_hide_elf_header = (atoi(val) != 0); }
                        else if (strcmp(key, "hide_soinfo") == 0) { g_hide_so_info = (atoi(val) != 0); }
                        else if (strcmp(key, "tab_script") == 0) { s_show_tab_script = (atoi(val) != 0); }
                        else if (strcmp(key, "tab_template") == 0) { s_show_tab_template = (atoi(val) != 0); }
                        else if (strcmp(key, "tab_manage") == 0) { s_show_tab_manage = (atoi(val) != 0); }
                        else if (strcmp(key, "tab_settings") == 0) { s_show_tab_settings = (atoi(val) != 0); }
                        else if (strcmp(key, "tab_log") == 0) { s_show_tab_log = (atoi(val) != 0); }
                        else if (strcmp(key, "auto_stop") == 0) { s_auto_stop_enable = (atoi(val) != 0); }
                        else if (strcmp(key, "auto_stop_int") == 0) { s_auto_stop_interval = atoi(val); }
                        else if (strcmp(key, "auto_start") == 0) {
                            s_auto_start_scripts.clear();
                            std::string valStr(val);
                            std::stringstream ss(valStr);
                            std::string item;
                            while (std::getline(ss, item, '|')) {
                                if (!item.empty()) s_auto_start_scripts.push_back(item);
                            }
                        }
                    }
                }
                ptr += lineLen; if (*ptr == '\n') ptr++;
            }
            if (!hasScheme && legacyTheme >= 0) {
                static const int kBgMap[9]   = { 7, 0, 6, 9, 8, 7, 6, 7, 3 };
                static const int kCtrlMap[9] = { 9, 8, 2, 5, 4, 7, 3, 8, 8 };
                static const int kAccMap[9]  = { 2, 8, 2, 7, 4, 6, 3, 1, 8 };
                int t = legacyTheme > 8 ? 8 : legacyTheme;
                s_bgPreset = kBgMap[t];
                s_ctrlPreset = kCtrlMap[t];
                s_accentPreset = kAccMap[t];
                s_bgAlpha = 0.94f;
            }
            int n = SwatchCount();
            if (s_bgPreset < 0 || s_bgPreset >= n) s_bgPreset = 0;
            if (s_ctrlPreset < 0 || s_ctrlPreset >= n) s_ctrlPreset = 0;
            if (s_accentPreset < 0 || s_accentPreset >= n) s_accentPreset = 0;
            if (s_bgAlpha < 0.10f) s_bgAlpha = 0.10f;
            if (s_bgAlpha > 0.98f) s_bgAlpha = 0.98f;
        }
        ApplyColorScheme();
        std::string scriptStr = GetScriptCache();
        if (!scriptStr.empty()) { snprintf(s_scriptBuf, sizeof(s_scriptBuf), "%s", scriptStr.c_str()); }
        
        LoadTemplatesFromFile();
        s_auto_stop_timer = ImGui::GetTime();
        s_configLoaded = true;
        s_show_tab_settings = true;
    }

    if (s_auto_stop_enable) {
        if (ImGui::GetTime() - s_auto_stop_timer >= s_auto_stop_interval) {
            StopAllScripts();
            s_auto_stop_timer = ImGui::GetTime(); 
        }
    }

    static double last_save_time = ImGui::GetTime();
    if (ImGui::GetTime() - last_save_time >= 15.0) {
        last_save_time = ImGui::GetTime();
        PerformSilentSave();
    }

    if (ImGui::BeginTabBar("MainTabs")) {
        if (s_show_tab_script && ImGui::BeginTabItem("  脚本  ###tab_script")) { DrawScriptTab();   ImGui::EndTabItem(); }
        if (s_show_tab_template && ImGui::BeginTabItem("  模板  ###tab_template")) { DrawTemplateTab(); ImGui::EndTabItem(); }
        if (s_show_tab_manage && ImGui::BeginTabItem("  管理  ###tab_manage")) { DrawManageTab();   ImGui::EndTabItem(); }
        if (s_show_tab_log && ImGui::BeginTabItem("  日志  ###tab_log")) { DrawLogTab(); ImGui::EndTabItem(); }
        if (s_show_tab_settings && ImGui::BeginTabItem("  设置  ###tab_settings")) { DrawSettingsTab(); ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
}

}