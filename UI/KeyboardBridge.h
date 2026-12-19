#pragma once
#include <jni.h>
#include <string>
#include <optional>

namespace KeyboardBridge {

    void Init(JNIEnv* env, jclass rendererCls, JavaVM* vm);

    // Tabs 里 InputText 激活时调
    void SetActiveBuffer(char* buf, int size);

    // 弹/收键盘（可被 Tabs 主动调）
    void Show();
    void Hide();

    // 每帧 Tick（当前为占位，主要逻辑下沉到 callback）
    void Tick();

    // Java 输入法回调入口
    void OnImeText(const char* text);

    // 是否有待注入的文字
    bool HasPending();
    // 兼容旧接口：无条件取走（不校验归属）
    std::string TakePending();

    // 按 buffer 认领：仅当 buf 是当前激活缓冲区时返回待注入文本。
    // 返回 nullopt 表示「没有属于该框的待注入文本」；
    // 返回空串是合法值，表示用户在输入法里把内容全部删掉了。
    // Tabs 的 InputTextCallback 必须用这个，否则 CallbackAlways 下第一个输入框会抢走全部文本。
    std::optional<std::string> TakePendingFor(char* buf);

    // 键盘是否已弹
    bool IsShown();

    // 收到 Java 侧"键盘已关闭"通知
    void OnJavaKeyboardClosed();

} // namespace KeyboardBridge