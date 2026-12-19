package com.example.application3;

import android.content.Context;
import android.graphics.PixelFormat;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.text.Editable;
import android.text.TextWatcher;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;
import javax.microedition.khronos.opengles.GL10;
import javax.microedition.khronos.egl.EGLConfig;

public class MyRenderer implements GLSurfaceView.Renderer {

    public static native void nativeOnSurfaceCreated();
    public static native void nativeOnSurfaceChanged(int width, int height);
    public static native void nativeOnDrawFrame();
    public static native boolean nativeOnTouch(int action, float x, float y);
    public static native void nativeOnImeText(String text);
    public static native void nativeOnKeyboardClosed();

    private static final String TAG = "MyRenderer";

    private static GLSurfaceView g_renderView = null;
    private static View g_touchView = null;
    private static View g_gameContent = null;
    private static ViewGroup g_root = null;

    private static android.app.Activity g_activity = null;
    private static EditText g_hiddenEdit = null;

    private static volatile android.app.Activity sResumed = null;
    private static volatile boolean sCallbacksRegistered = false;
    private static volatile boolean g_attaching = false;
    private static volatile boolean g_attached = false;

    @Override
    public void onSurfaceCreated(GL10 gl, EGLConfig config) {
        nativeOnSurfaceCreated();
    }

    @Override
    public void onSurfaceChanged(GL10 gl, int width, int height) {
        nativeOnSurfaceChanged(width, height);
    }

    @Override
    public void onDrawFrame(GL10 gl) {
        nativeOnDrawFrame();
    }

    public static void init(Context ctx) {
        if (sCallbacksRegistered) return;
        try {
            final android.app.Application app = (android.app.Application) ctx.getApplicationContext();
            if (app == null) return;
            sCallbacksRegistered = true;
            app.registerActivityLifecycleCallbacks(new android.app.Application.ActivityLifecycleCallbacks() {
                @Override public void onActivityCreated(android.app.Activity a, Bundle b) {}
                @Override public void onActivityStarted(android.app.Activity a) {}
                @Override public void onActivityResumed(android.app.Activity a) { sResumed = a; }
                @Override public void onActivityPaused(android.app.Activity a) {}
                @Override public void onActivityStopped(android.app.Activity a) {}
                @Override public void onActivitySaveInstanceState(android.app.Activity a, Bundle b) {}
                @Override public void onActivityDestroyed(android.app.Activity a) {
                    if (sResumed == a) sResumed = null;
                }
            });
        } catch (Throwable t) {
            android.util.Log.e(TAG, "init failed", t);
            sCallbacksRegistered = false;
        }
    }

    public static boolean isAttached() {
        return g_attached;
    }

    private static int scoreActivity(android.app.Activity a) {
        if (a == null) return -1;
        try {
            if (a.isFinishing() || a.isDestroyed()) return -1;
            int s = 0;
            View decor = a.getWindow().getDecorView();
            if (decor != null && decor.getWindowToken() != null) s += 10;
            if (a.hasWindowFocus()) s += 5;
            return s;
        } catch (Throwable t) {
            return -1;
        }
    }

    public static android.app.Activity getActivity() {
        android.app.Activity best = sResumed;
        int bestScore = scoreActivity(best);

        try {
            Class<?> activityThreadCls = Class.forName("android.app.ActivityThread");
            java.lang.reflect.Method currentMethod = activityThreadCls.getMethod("currentActivityThread");
            Object activityThread = currentMethod.invoke(null);

            java.lang.reflect.Field mActivitiesField = activityThreadCls.getDeclaredField("mActivities");
            mActivitiesField.setAccessible(true);
            java.util.Map<?, ?> activities = (java.util.Map<?, ?>) mActivitiesField.get(activityThread);
            if (activities != null) {
                for (Object record : activities.values()) {
                    if (record == null) continue;
                    android.app.Activity a = null;
                    try {
                        java.lang.reflect.Field f = record.getClass().getDeclaredField("activity");
                        f.setAccessible(true);
                        Object v = f.get(record);
                        if (v instanceof android.app.Activity) a = (android.app.Activity) v;
                    } catch (Throwable t) {
                    }
                    int s = scoreActivity(a);
                    if (s > bestScore) {
                        bestScore = s;
                        best = a;
                    }
                }
            }
        } catch (Throwable t) {
            android.util.Log.e(TAG, "getActivity reflection failed", t);
        }
        return bestScore >= 0 ? best : null;
    }

    public static void keepOnTop() {
        if (g_root == null) return;
        g_root.post(new Runnable() {
            @Override
            public void run() {
                try {
                    if (g_renderView != null) g_renderView.bringToFront();
                    if (g_touchView  != null) g_touchView.bringToFront();
                } catch (Throwable t) {}
            }
        });
    }

    public static void showKeyboard(final String initialText) {
        if (g_activity == null) return;
        g_activity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                try {
                    if (g_hiddenEdit == null) {
                        g_hiddenEdit = new EditText(g_activity);
                        g_hiddenEdit.setAlpha(0.01f);
                        g_hiddenEdit.setBackgroundColor(0x00000000);

                        g_hiddenEdit.addTextChangedListener(new TextWatcher() {
                            @Override public void beforeTextChanged(CharSequence s, int st, int c, int a) {}
                            @Override public void onTextChanged(CharSequence s, int st, int b, int c) {}
                            @Override public void afterTextChanged(Editable s) {
                                nativeOnImeText(s.toString());
                            }
                        });

                        ViewGroup root = (ViewGroup) g_activity.getWindow().getDecorView();
                        root.addView(g_hiddenEdit, new ViewGroup.LayoutParams(1, 1));
                    }

                    g_hiddenEdit.setText(initialText);
                    g_hiddenEdit.setSelection(initialText.length());
                    g_hiddenEdit.requestFocus();

                    InputMethodManager imm = (InputMethodManager)
                        g_activity.getSystemService(Context.INPUT_METHOD_SERVICE);
                    imm.showSoftInput(g_hiddenEdit, InputMethodManager.SHOW_IMPLICIT);
                } catch (Throwable t) {
                    android.util.Log.e(TAG, "showKeyboard failed", t);
                }
            }
        });
    }

    public static void hideKeyboard() {
        if (g_activity == null) return;
        g_activity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                try {
                    if (g_hiddenEdit != null) {
                        InputMethodManager imm = (InputMethodManager)
                            g_activity.getSystemService(Context.INPUT_METHOD_SERVICE);
                        imm.hideSoftInputFromWindow(g_hiddenEdit.getWindowToken(), 0);
                    }
                    nativeOnKeyboardClosed();
                } catch (Throwable t) {
                    android.util.Log.e(TAG, "hideKeyboard failed", t);
                }
            }
        });
    }

    private static boolean forwardToGame(MotionEvent event) {
        if (g_gameContent == null) return false;
        try {
            MotionEvent copy = MotionEvent.obtain(event);
            g_gameContent.dispatchTouchEvent(copy);
            copy.recycle();
        } catch (Throwable t) {
        }
        return true;
    }

    public static void createAndAttach(final android.app.Activity act) {
        if (act == null || g_attached) return;
        synchronized (MyRenderer.class) {
            if (g_attaching) return;
            g_attaching = true;
        }
        act.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                GLSurfaceView glsv = null;
                View touch = null;
                ViewGroup root = null;
                try {
                    if (act.isFinishing() || act.isDestroyed()) {
                        throw new IllegalStateException("activity already dead");
                    }

                    g_gameContent = act.findViewById(android.R.id.content);
                    root = (ViewGroup) act.getWindow().getDecorView();

                    glsv = new GLSurfaceView(act);
                    glsv.setEGLContextClientVersion(3);
                    glsv.setZOrderOnTop(true);
                    glsv.getHolder().setFormat(PixelFormat.TRANSLUCENT);
                    glsv.setEGLConfigChooser(8, 8, 8, 8, 16, 0);
                    glsv.setRenderer(new MyRenderer());
                    glsv.setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);

                    touch = new View(act);
                    touch.setBackgroundColor(0x00000000);
                    touch.setOnTouchListener(new View.OnTouchListener() {
                        @Override
                        public boolean onTouch(View v, MotionEvent event) {
                            boolean want = nativeOnTouch(
                                event.getActionMasked(),
                                event.getX(),
                                event.getY()
                            );
                            if (want) return true;
                            return forwardToGame(event);
                        }
                    });

                    final ViewGroup rootRef = root;
                    final GLSurfaceView glsvRef = glsv;
                    final View touchRef = touch;

                    rootRef.addView(glsvRef, new ViewGroup.LayoutParams(
                        ViewGroup.LayoutParams.MATCH_PARENT,
                        ViewGroup.LayoutParams.MATCH_PARENT
                    ));
                    rootRef.addView(touchRef, new ViewGroup.LayoutParams(
                        ViewGroup.LayoutParams.MATCH_PARENT,
                        ViewGroup.LayoutParams.MATCH_PARENT
                    ));

                    g_root = rootRef;
                    g_renderView = glsvRef;
                    g_touchView = touchRef;
                    g_activity = act;

                    glsvRef.post(new Runnable() {
                        @Override
                        public void run() {
                            if (glsvRef.isAttachedToWindow()) {
                                g_attached = true;
                            } else {
                                try {
                                    rootRef.removeView(glsvRef);
                                    rootRef.removeView(touchRef);
                                } catch (Throwable t) {}
                                g_renderView = null;
                                g_touchView = null;
                                g_gameContent = null;
                                g_root = null;
                                g_activity = null;
                                synchronized (MyRenderer.class) {
                                    g_attaching = false;
                                }
                            }
                        }
                    });
                } catch (Throwable t) {
                    android.util.Log.e(TAG, "createAndAttach failed", t);
                    if (root != null) {
                        try { if (glsv != null) root.removeView(glsv); } catch (Throwable x) {}
                        try { if (touch != null) root.removeView(touch); } catch (Throwable x) {}
                    }
                    g_renderView = null;
                    g_touchView = null;
                    g_gameContent = null;
                    g_root = null;
                    g_activity = null;
                    synchronized (MyRenderer.class) {
                        g_attaching = false;
                    }
                }
            }
        });
    }
}
