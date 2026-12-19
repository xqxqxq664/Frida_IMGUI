[中文](README.md) | English

# Frida Static Library Dependency Instructions

Because the static library is too large, this project does not directly provide compiled static library files.

Please follow the steps below to manually prepare the dependency environment:

1. Go to the official Frida GitHub download page:
   https://github.com/frida/frida/releases/download/16.7.14/frida-gumjs-devkit-16.7.14-android-arm64.tar.xz
  - If you need to find it yourself, you can refer to the name
   frida-gumjs-devkit-16.7.14-android-arm64.tar.xz
2. Extract the file and copy the following three files:
   - frida-gumjs.h (header file)
   - libfrida-gumjs.a (static library file)
   - frida-gumjs-example.c
   
   to the current directory `Frida/arm64-v8a/`

3. Once preparation is complete, return to the project root directory to perform the CMake build.