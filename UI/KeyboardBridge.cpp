#include "KeyboardBridge.h"
#include <cstring>
#include <string>
#include <mutex>
#include <utility>

namespace KeyboardBridge {

static char*    g_buf     = nullptr;
static int      g_bufSize = 0;

static std::mutex   g_mtx;
static std::string  g_pendingText;
static bool         g_hasPending = false;
static bool         g_shown = false;

static JavaVM*      g_vm = nullptr;
static jclass       g_rendererCls = nullptr;
static jmethodID    g_showMid = nullptr;
static jmethodID    g_hideMid = nullptr;

void Init(JNIEnv* env, jclass rendererCls, JavaVM* vm) {
    g_vm = vm;
    g_rendererCls = (jclass)env->NewGlobalRef(rendererCls);

    g_showMid = env->GetStaticMethodID(rendererCls, "showKeyboard", "(Ljava/lang/String;)V");
    g_hideMid = env->GetStaticMethodID(rendererCls, "hideKeyboard", "()V");

    if (!g_showMid) env->ExceptionClear();
    if (!g_hideMid) env->ExceptionClear();
}


static std::string CurrentBufferText() {
    if (!g_buf || g_bufSize <= 0) return {};
    size_t len = strnlen(g_buf, (size_t)g_bufSize);
    return std::string(g_buf, len);
}

static bool CallJavaShow(const std::string& text) {
    if (!g_showMid || !g_rendererCls || !g_vm) return false;

    JNIEnv* env = nullptr;
    bool needDetach = false;
    if (g_vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) {
        if (g_vm->AttachCurrentThread(&env, nullptr) != JNI_OK) return false;
        needDetach = true;
    }

    bool ok = true;
    jstring jText = env->NewStringUTF(text.c_str());
    if (jText) {
        env->CallStaticVoidMethod(g_rendererCls, g_showMid, jText);
        env->DeleteLocalRef(jText);
    } else {
        ok = false;
    }
    if (env->ExceptionCheck()) { env->ExceptionClear(); ok = false; }
    if (needDetach) g_vm->DetachCurrentThread();
    return ok;
}

static bool CallJavaHide() {
    if (!g_hideMid || !g_rendererCls || !g_vm) return false;

    JNIEnv* env = nullptr;
    bool needDetach = false;
    if (g_vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) {
        if (g_vm->AttachCurrentThread(&env, nullptr) != JNI_OK) return false;
        needDetach = true;
    }

    bool ok = true;
    env->CallStaticVoidMethod(g_rendererCls, g_hideMid);
    if (env->ExceptionCheck()) { env->ExceptionClear(); ok = false; }
    if (needDetach) g_vm->DetachCurrentThread();
    return ok;
}

void SetActiveBuffer(char* buf, int size) {
    std::string initial;
    bool needReshow = false;
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        g_buf = buf;
        g_bufSize = size;
        // 切换输入框时丢弃上一个框尚未被认领的文本，避免串框
        g_pendingText.clear();
        g_hasPending = false;
        initial = CurrentBufferText();
        // 键盘已经弹着时，必须用新框的内容重置 Java 侧 EditText，
        // 否则 Show() 会被 g_shown 短路，输入法仍预填着旧框文本。
        needReshow = g_shown;
    }
    if (needReshow) CallJavaShow(initial);
}

void Show() {
    std::string initial;
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        if (!g_buf || g_bufSize <= 0) return;
        if (g_shown) return;
        initial = CurrentBufferText();
        g_shown = true;
    }
    if (!CallJavaShow(initial)) {
        std::lock_guard<std::mutex> lock(g_mtx);
        g_shown = false;   // 调用失败时允许下次重试
    }
}

void Hide() {
    {
        std::lock_guard<std::mutex> lock(g_mtx);
        if (!g_shown) return;
        g_shown = false;
        g_hasPending = false;
        g_pendingText.clear();
    }
    CallJavaHide();
}

void Tick() {}

void OnImeText(const char* text) {
    if (!text) return;

    // Java 侧应回传 EditText 的完整文本，而不是增量字符：
    // InputTextCallback 采用整段覆盖写入。
    std::string t = text;
    while (!t.empty() && (t.back() == '\n' || t.back() == '\r')) t.pop_back();

    std::lock_guard<std::mutex> lock(g_mtx);
    // 没有激活的输入框时不缓存，否则残留文本会在之后被某个框错误认领
    if (!g_buf) return;
    g_pendingText = std::move(t);
    g_hasPending = true;
}

bool HasPending() {
    std::lock_guard<std::mutex> lock(g_mtx);
    return g_hasPending;
}

std::string TakePending() {
    std::lock_guard<std::mutex> lock(g_mtx);
    g_hasPending = false;
    std::string ret = std::move(g_pendingText);
    g_pendingText.clear();
    return ret;
}

std::optional<std::string> TakePendingFor(char* buf) {
    if (!buf) return std::nullopt;
    std::lock_guard<std::mutex> lock(g_mtx);
    if (!g_hasPending || buf != g_buf) return std::nullopt;
    g_hasPending = false;
    std::string ret = std::move(g_pendingText);
    g_pendingText.clear();
    return ret;
}

bool IsShown() {
    std::lock_guard<std::mutex> lock(g_mtx);
    return g_shown;
}

void OnJavaKeyboardClosed() {
    std::lock_guard<std::mutex> lock(g_mtx);
    g_shown = false;
    g_hasPending = false;
    g_pendingText.clear();
}

} // namespace KeyboardBridge
