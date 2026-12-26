[中文](README.md) | English

# Frida_IMGUI

![License](https://img.shields.io/badge/License-MIT-green)
![Stars](https://img.shields.io/github/stars/xqxqxq664/Frida_IMGUI?style=flat&logo=github)
![Downloads](https://img.shields.io/github/downloads/xqxqxq664/Frida_IMGUI/total?color=blue)

## 1. Introduction

Frida_IMGUI is a Frida console that runs entirely inside an Android app. It packages frida-gumjs into a shared library, injects it into an Android app, and renders the Frida console with ImGui.

## 2. Advantages

- **Easy to use**: Simply inject the shared library into the app; no PC required.
- **Enhanced stealth**:
  - 1.Frida signature thread renaming: automatically enumerates and renames threads such as `gum-js-loop` during initialization.
  - 2.memfd remapping to hide the library file: starts automatically during initialization and hides the injected library file.
  - 3.Hook-free rendering: renders ImGui via Android APIs called through JNI reflection, without hooking rendering functions.
- **Graphical interaction and multi-script management**: supports saving scripts, unloading and running scripts, custom UI color schemes, etc.

## 3. Usage

This project provides two deployment and usage options: static packaging (root-free) and dynamic injection (root).

### Option A: Static Packaging

By modifying the original APK to statically package the `.so` into the app, it runs without root.

1. Use an APK decompiling/repackaging tool (such as MT Manager) to unpack the target APK.
2. Place the compiled `libFrida_IMGUI.so` into the `lib/arm64-v8a/` folder of the unpacked directory.
3. Locate the target app's entry Activity (or custom Application) and insert the shared library loading logic into the Smali code corresponding to the `onCreate` method:

```smali
const-string v0, "Frida_IMGUI"
invoke-static {v0}, Ljava/lang/System;->loadLibrary(Ljava/lang/String;)V
```
(Ensure .locals ≥ 1; increment by 1 if insufficient)

4. Repackage the APK. Once the app starts, the floating window will load.

### Option B: Dynamic Injection

No need to modify the target APK; load the project via dynamic injection.

1. Injection tool: use any shared library / so injection tool to inject libFrida_IMGUI.so into the target process.


## 4. Build Guide
1. Download the frida-gumjs devkit (arm64-v8a) and place libfrida-gumjs.a in Frida/arm64-v8a/
2. NDK + CMake: arm64-v8a, API 24, c++_static, Release
3. cmake --build; output: build/libFrida_IMGUI.so

## 5. Acknowledgements

This project would not be possible without the following excellent open-source projects:

- Dear ImGui: provides an extremely powerful immediate-mode rendering UI framework.
- Frida: provides top-tier dynamic instrumentation technology and the GumJS scripting engine.

If you find this project useful, please consider giving it a ⭐ Star — it's the best way to support the author!

For legally authorized security research and learning only. Misuse is at your own risk.

This project is open source under the MIT License.