[English](README_EN.md) | 简体中文

# Frida_IMGUI

![License](https://img.shields.io/badge/License-MIT-green)
![Stars](https://img.shields.io/github/stars/xqxqxq664/Frida_IMGUI?style=flat&logo=github)
![Downloads](https://img.shields.io/github/downloads/xqxqxq664/Frida_IMGUI/total?color=blue)

## 1. 项目介绍

Frida_IMGUI 是纯安卓端运行在App内部的Frida控制台。将frida-gumjs打包进共享库，通过注入进安卓App，用ImGui渲染Frida控制台的项目。

## 2. 项目优势

- **使用简便**：仅需将共享库注入进 App，无需电脑可快速使用。
- **隐藏性增强**：
  - 1.Frida特征线程更改：初始化时自动遍历并重命名 `gum-js-loop` 等线程。
  - 2.memfd重映射隐藏库文件：初始化时自动启动，隐藏注入后的库文件。
  - 3.非Hook的渲染方式：通过JNI反射调用安卓 API 进行渲染ImGui，无hook渲染函数。
- **图形化交互与多脚本管理**：支持脚本保存，卸载运行脚本，自定义 UI 配色等。

## 3. 使用说明

本项目提供两种部署与使用方案：静态打包（免 Root） 与 Root 动态注入。

### 方案 A：静态打包

通过修改原版 APK，将 `.so` 静态打包进应用中，实现免 Root 运行。

1. 使用各类 APK 反编译/重打包工具（如 MT管理器 等）解包目标 APK。
2. 将编译好的 `libFrida_IMGUI.so` 放入解包目录的 `lib/arm64-v8a/` 文件夹中。
3. 找到目标应用的入口 Activity（或自定义 Application），在 `onCreate` 方法对应的 Smali 代码中插入加载共享库逻辑：

```smali
const-string v0, "Frida_IMGUI"
invoke-static {v0}, Ljava/lang/System;->loadLibrary(Ljava/lang/String;)V
```
(确认.locals ≥ 1，不足则加 1)

4. 重新打包 APK。应用启动后，悬浮窗将加载。

### 方案 B：动态注入

无需修改目标 APK，利用动态注入加载项目。

1. 注入工具：使用各类共享库/so注入工具，将 libFrida_IMGUI.so 注入到目标进程。


## 4. 编译指南
1. 下载 frida-gumjs devkit（arm64-v8a），把 libfrida-gumjs.a 放到 Frida/arm64-v8a/
2. NDK + CMake：arm64-v8a、API 24、c++_static、Release
3. cmake --build，产物 build/libFrida_IMGUI.so

## 5. 鸣谢项目

本项目的实现离不开以下优秀的开源项目：

- Dear ImGui：提供了极其强大的即时渲染 UI 框架。
- Frida：提供了顶级的动态插桩技术与 GumJS 脚本引擎。

如果您喜欢本项目，请给项目点一个 ⭐ Star，这将是对作者最大的鼓励！

仅供合法授权的安全研究与学习，不当使用后果自负。

本项目基于 MIT License 协议开源。