[中文](README.md) | English

## How to Modify and Update the Dex for Mounting (MyRenderer.java)?

- Since C++ compilation cannot directly include Java files, this project statically packages `classes.dex` into the `.so` file via `assets/dex_data.S`. If you modify `java_src/MyRenderer.java`, please follow the steps below to regenerate it:

1. Compile the Java file using Android Studio or `javac`.
2. Use the `d8` tool (located in the `build-tools` directory of the Android SDK) to convert the `.class` file into `classes.dex`. (The compiler compiles `classes.dex`.)
3. Replace the file of the same name in the `assets/` directory with the generated `classes.dex`.
4. Recompile the project (`dex_data.S` will automatically package the latest dex).
