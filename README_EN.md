[中文](README.md) | English

# Frida_IMGUI

## 1. Introduction

Frida_IMGUI is a Frida console running inside an App. It packages frida-gumjs into a shared library, injects it into an Android App, and renders the Frida console with ImGui.

## 2. Project Advantages

- **Easy to use**: Simply inject the shared library into the App to get started quickly without a computer.
- **Stealth enhancements**:
  - 1.Frida signature thread renaming: automatically iterates over and renames threads such as `gum-js-loop` during initialization.
  - 2.memfd remapping to hide the library file: automatically started during initialization, hiding the injected library file.
  - 3.Non-Hook rendering approach: calls Android APIs via JNI reflection to render ImGui, with no hooked rendering functions.
- **Graphical interaction and multi-script management**: supports script saving, unloading running scripts, custom UI color schemes, etc.

## 3. Usage

This project provides two deployment and usage options: static packaging (Root-free) and Root dynamic injection.

### Option A: Static Packaging

By modifying the original APK, the `.so` is statically packaged into the application to run without Root.

1. Unpack the target APK using APK decompile/repack tools (such as MT Manager, etc.).
2. Place the compiled `libFrida_IMGUI.so` into the `lib/arm64-v8a/` folder of the unpacked directory.
3. Locate the target app's entry Activity (or custom Application) and insert the shared library loading logic into the Smali code of the `onCreate` method:

```smali
const-string v0, "Frida_IMGUI"
invoke-static {v0}, Ljava/lang/System;->loadLibrary(Ljava/lang/String;)V
```
(Make sure .locals ≥ 1, add 1 if insufficient)

4. Repack the APK. The floating window will load after the app starts.

### Option B: Dynamic Injection

No need to modify the target APK; the project is loaded via dynamic injection.

1. Injection tool: use any shared library / so injection tool to inject libFrida_IMGUI.so into the target process.


## 4. Build Guide
1. Download the frida-gumjs devkit (arm64-v8a) and place libfrida-gumjs.a under Frida/arm64-v8a/
2. NDK + CMake: arm64-v8a, API 24, c++_static, Release
3. cmake --build, output at build/libFrida_IMGUI.so

## 5. Credits

This project would not be possible without the following excellent open-source projects:

- Dear ImGui: provides an extremely powerful immediate-mode rendering UI framework.
- Frida: provides top-tier dynamic instrumentation technology and the GumJS script engine.

For legally authorized security research and learning only; users bear all consequences of improper use, and the author assumes no liability.

This project is open-sourced under the MIT License.