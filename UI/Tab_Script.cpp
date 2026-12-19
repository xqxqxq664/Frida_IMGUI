#include "Tabs.h"
#include "KeyboardBridge.h"
#include <vector>
#include <string>
#include <cstring>
#include <cstdio>
#include <algorithm>

extern bool IsJsEngineReady();
extern int GetJsLogCount();
extern void ExecuteJs(const std::string& code, const std::string& name = "");
extern std::vector<std::pair<int, std::string>> GetActiveScripts();
extern void StopScript(int id);
extern void StopAllScripts();

namespace Tabs {

    void DrawScriptTab() {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Frida GumJS: %s", IsJsEngineReady() ? "已加载" : "未加载");
        ImGui::SameLine(); ImGui::Text("| 日志 %d 条", GetJsLogCount());
        ImGui::Separator(); ImGui::TextDisabled("自定义 JS 脚本区");
        
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextMultiline("##script", s_scriptBuf, sizeof(s_scriptBuf), ImVec2(-1, 150),
                                  ImGuiInputTextFlags_AllowTabInput | ImGuiInputTextFlags_CallbackAlways,
                                  InputTextCallback, s_scriptBuf);
        if (ImGui::IsItemActivated()) { KeyboardBridge::SetActiveBuffer(s_scriptBuf, sizeof(s_scriptBuf)); KeyboardBridge::Show(); }
        if (ImGui::IsItemDeactivated()) { KeyboardBridge::Hide(); }

        ImGui::Spacing();
        if (ImGui::Button("执行脚本", ImVec2(-1, 50))) { 
            ExecuteJs(s_scriptBuf, "自定义脚本"); 
            s_auto_stop_timer = ImGui::GetTime();
        }

        ImGui::Spacing(); ImGui::Separator(); ImGui::TextDisabled("保存为模板");
        
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.6f);
        ImGui::InputTextWithHint("##tname", "请输入模板名称...", s_new_template_name, sizeof(s_new_template_name), ImGuiInputTextFlags_CallbackAlways, InputTextCallback, s_new_template_name);
        if (ImGui::IsItemActivated()) { KeyboardBridge::SetActiveBuffer(s_new_template_name, sizeof(s_new_template_name)); KeyboardBridge::Show(); }
        if (ImGui::IsItemDeactivated()) { KeyboardBridge::Hide(); }
        
        ImGui::SameLine();
        if (ImGui::Button("保存", ImVec2(ImGui::GetContentRegionAvail().x, 0))) {
            KeyboardBridge::Hide(); 
            if (strlen(s_new_template_name) == 0) {
                snprintf(s_new_template_name, sizeof(s_new_template_name), "未命名脚本_%d", (int)ImGui::GetTime());
            }
            s_custom_templates.push_back({s_new_template_name, s_scriptBuf});
            SaveTemplatesToFile();
            PushLog("[System] 模板已成功保存至内存和本地: " + std::string(s_new_template_name));
            snprintf(s_new_template_name, sizeof(s_new_template_name), "");
        }

        ImGui::Spacing(); ImGui::Separator(); ImGui::TextDisabled("按路径执行自定义脚本");

        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 110.0f);
        ImGui::InputTextWithHint("##script_path", "请输入脚本路径...", s_script_path, sizeof(s_script_path), ImGuiInputTextFlags_CallbackAlways, InputTextCallback, s_script_path);
        if (ImGui::IsItemActivated()) { KeyboardBridge::SetActiveBuffer(s_script_path, sizeof(s_script_path)); KeyboardBridge::Show(); }
        if (ImGui::IsItemDeactivated()) { KeyboardBridge::Hide(); }
        ImGui::SameLine();
        if (ImGui::Button("执行", ImVec2(ImGui::GetContentRegionAvail().x, 0))) {
            KeyboardBridge::Hide();
            if (strlen(s_script_path) == 0) {
                PushLog("[System] 请先输入脚本路径");
            } else {
                FILE* f = fopen(s_script_path, "rb");
                if (!f) {
                    PushLog("[System] 脚本文件打开失败: " + std::string(s_script_path));
                } else {
                    std::string code;
                    char chunk[4096];
                    size_t n;
                    bool tooLarge = false;
                    while ((n = fread(chunk, 1, sizeof(chunk), f)) > 0) {
                        code.append(chunk, n);
                        if (code.size() > 16 * 1024 * 1024) { tooLarge = true; break; }
                    }
                    fclose(f);
                    if (tooLarge) {
                        PushLog("[System] 脚本文件过大(>16MB): " + std::string(s_script_path));
                    } else if (code.empty()) {
                        PushLog("[System] 脚本文件为空: " + std::string(s_script_path));
                    } else {
                        ExecuteJs(code, "路径脚本");
                        PushLog("[System] 已按路径执行脚本: " + std::string(s_script_path));
                        s_auto_stop_timer = ImGui::GetTime();
                    }
                }
            }
        }

        DrawLogArea();
    }

    void DrawTemplateTab() {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "我的自定义模板");
        ImGui::Separator();

        if (s_custom_templates.empty()) {
            ImGui::TextDisabled("暂无自定义模板。请在“脚本”页输入名字并点击保存。");
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.1f, 0.1f, 0.8f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.8f, 0.2f, 0.2f, 0.9f));
            if (ImGui::Button("清空所有自定义脚本", ImVec2(-1, 30))) {
                s_custom_templates.clear();
                s_auto_start_scripts.clear();
                SaveTemplatesToFile();
                PerformSilentSave();
            }
            ImGui::PopStyleColor(2);
            ImGui::Spacing();

            ImGui::BeginChild("TemplateList", ImVec2(-1, 200), true);
            for (int i = 0; i < (int)s_custom_templates.size(); ++i) {
                ImGui::PushID(s_custom_templates[i].first.c_str());
                
                bool isAutoStart = std::find(s_auto_start_scripts.begin(), s_auto_start_scripts.end(), s_custom_templates[i].first) != s_auto_start_scripts.end();
                
                if (ImGui::Checkbox("自启", &isAutoStart)) {
                    if (isAutoStart) {
                        s_auto_start_scripts.push_back(s_custom_templates[i].first);
                    } else {
                        s_auto_start_scripts.erase(std::remove(s_auto_start_scripts.begin(), s_auto_start_scripts.end(), s_custom_templates[i].first), s_auto_start_scripts.end());
                    }
                    PerformSilentSave(); 
                }
                
                ImGui::SameLine();

                if (ImGui::Button(s_custom_templates[i].first.c_str(), ImVec2(ImGui::GetContentRegionAvail().x - 50, 0))) {
                    ExecuteJs(s_custom_templates[i].second, "模板-" + s_custom_templates[i].first);
                    s_auto_stop_timer = ImGui::GetTime(); 
                }
                ImGui::SameLine();
                
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.1f, 0.1f, 0.8f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.8f, 0.2f, 0.2f, 0.9f));
                if (ImGui::Button("×", ImVec2(35, 0))) { s_delete_template_idx = i; }
                ImGui::PopStyleColor(2);
                ImGui::PopID();
            }
            ImGui::EndChild();

            if (s_delete_template_idx >= 0 && s_delete_template_idx < (int)s_custom_templates.size()) {
                std::string nameToDel = s_custom_templates[s_delete_template_idx].first;
                s_custom_templates.erase(s_custom_templates.begin() + s_delete_template_idx);
                s_auto_start_scripts.erase(std::remove(s_auto_start_scripts.begin(), s_auto_start_scripts.end(), nameToDel), s_auto_start_scripts.end());
                SaveTemplatesToFile();
                PerformSilentSave();
                s_delete_template_idx = -1; 
            }
        }

        DrawLogArea();
    }

    void DrawManageTab() {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "脚本运行管理");
        ImGui::Separator();
        
        auto scripts = GetActiveScripts();
        
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.1f, 0.1f, 0.8f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.8f, 0.2f, 0.2f, 0.9f));
        if (ImGui::Button("停止并清理所有脚本", ImVec2(-1, 45))) {
            StopAllScripts();
            s_auto_stop_timer = ImGui::GetTime(); 
        }
        ImGui::PopStyleColor(2);
        
        ImGui::Spacing();
        
        if (scripts.empty()) {
            ImGui::TextDisabled("当前没有正在运行的脚本。\n去“脚本”页写下你的第一段代码吧！");
        } else {
            ImGui::BeginChild("ScriptList", ImVec2(-1, 0), true);
            for (auto& pair : scripts) {
                ImGui::PushID(pair.first); 
                ImGui::AlignTextToFramePadding();
                ImGui::Text("ID: %d | %s", pair.first, pair.second.c_str());
                ImGui::SameLine(ImGui::GetWindowWidth() - 100); 
                
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.1f, 0.1f, 0.8f));
                if (ImGui::Button("停止", ImVec2(80, 30))) { StopScript(pair.first); }
                ImGui::PopStyleColor();
                ImGui::Separator();
                ImGui::PopID();
            }
            ImGui::EndChild();
        }
    }
}