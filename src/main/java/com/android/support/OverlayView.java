package com.android.support;

import android.content.Context;
import android.graphics.PixelFormat;
import android.opengl.GLES30;
import android.opengl.GLSurfaceView;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import java.lang.reflect.Constructor;
import java.lang.reflect.Method;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public final class OverlayView extends GLSurfaceView implements GLSurfaceView.Renderer {
    private static final long START_DELAY_MS = 3000L;
    private static final long FRAME_MS = 16L;
    private static final long HIDE_POLL_MS = 250L;
    private static final long HIDE_RETRY_MS = 250L;
    private final Handler frameHandler = new Handler(Looper.getMainLooper());
    private final long renderAt;
    private volatile boolean active;
    private volatile boolean released;
    private volatile boolean hideKnown;
    private volatile boolean hideEnabled;
    private volatile boolean hideTarget;
    private volatile long hideRetryAt;
    private volatile long hidePollAt;
    private final Runnable frameTick = new Runnable() {
        @Override
        public void run() {
            if (!active) {
                return;
            }
            requestRender();
            frameHandler.postDelayed(this, FRAME_MS);
        }
    };

    public OverlayView(Context context) {
        super(context);
        renderAt = SystemClock.uptimeMillis() + START_DELAY_MS;
        setEGLConfigChooser(8, 8, 8, 8, 16, 0);
        getHolder().setFormat(PixelFormat.TRANSLUCENT);
        setEGLContextClientVersion(3);
        setPreserveEGLContextOnPause(true);
        setRenderer(this);
        setRenderMode(RENDERMODE_WHEN_DIRTY);
        setAlpha(1.0f);
    }

    @Override
    public void onSurfaceCreated(GL10 gl, EGLConfig config) {
        released = false;
        hideKnown = false;
        hideRetryAt = 0L;
        hidePollAt = 0L;
        GLES30.glClearColor(0f, 0f, 0f, 0f);
        init();
        syncStreamHide();
    }

    @Override
    public void onSurfaceChanged(GL10 gl, int width, int height) {
        resize(width, height);
    }

    @Override
    public void onDrawFrame(GL10 gl) {
        long now = SystemClock.uptimeMillis();
        if (now >= hidePollAt) {
            syncStreamHide();
            hidePollAt = now + HIDE_POLL_MS;
        }
        if (active && now >= renderAt) {
            step();
        } else {
            GLES30.glClear(GLES30.GL_COLOR_BUFFER_BIT);
        }
    }

    @Override
    protected void onDetachedFromWindow() {
        releaseRenderer();
        super.onDetachedFromWindow();
    }

    private void releaseRenderer() {
        if (released) {
            return;
        }
        released = true;
        active = false;
        frameHandler.removeCallbacks(frameTick);
        try {
            queueEvent(new Runnable() {
                @Override
                public void run() {
                    shutdown();
                }
            });
            requestRender();
        } catch (Throwable ignored) {
        }
    }

    private boolean setStreamHide(boolean enabled) {
        long now = SystemClock.uptimeMillis();
        if (hideTarget == enabled && now < hideRetryAt) {
            return false;
        }
        hideTarget = enabled;
        boolean applied = applySkipScreenshotCompat(enabled);
        if (applied) {
            hideEnabled = enabled;
            hideKnown = true;
            hideRetryAt = 0L;
        } else {
            hideRetryAt = now + HIDE_RETRY_MS;
        }
        return applied;
    }

    private static boolean isAndroid12() {
        int sdk = Build.VERSION.SDK_INT;
        return sdk == 31 || sdk == 32;
    }

    private boolean applySkipScreenshotCompat(boolean enabled) {
        if (isAndroid12() && applySkipScreenshotApi31(enabled)) {
            return true;
        }
        return applySkipScreenshot(enabled);
    }

    private boolean applySkipScreenshotApi31(boolean enabled) {
        Object transaction = null;
        try {
            Object surfaceControl = getSurfaceControl();
            if (surfaceControl == null) {
                return false;
            }

            Class<?> surfaceClass = Class.forName("android.view.SurfaceControl");
            Class<?> transactionClass = Class.forName(
                "android.view.SurfaceControl$Transaction");
            Constructor<?> constructor = transactionClass.getDeclaredConstructor();
            constructor.setAccessible(true);
            transaction = constructor.newInstance();

            Method setSkipScreenshot = transactionClass.getDeclaredMethod(
                "setSkipScreenshot", surfaceClass, boolean.class);
            setSkipScreenshot.setAccessible(true);
            setSkipScreenshot.invoke(transaction, surfaceControl, enabled);

            Method apply = transactionClass.getDeclaredMethod("apply");
            apply.setAccessible(true);
            apply.invoke(transaction);
            return true;
        } catch (Throwable ignored) {
            return false;
        } finally {
            if (transaction != null) {
                try {
                    Class<?> transactionClass = transaction.getClass();
                    Method close = transactionClass.getDeclaredMethod("close");
                    close.setAccessible(true);
                    close.invoke(transaction);
                } catch (Throwable ignored) {
                }
            }
        }
    }

    private void syncStreamHide() {
        boolean enabled = isStreamHideEnabled();
        if (hideKnown && hideEnabled == enabled) {
            return;
        }
        if (!hideKnown && !enabled) {
            hideEnabled = false;
            hideKnown = true;
            return;
        }
        setStreamHide(enabled);
    }

    public void setActive(boolean enabled) {
        active = enabled;
        setAlpha(enabled ? 1.0f : 0.0f);
        frameHandler.removeCallbacks(frameTick);
        requestRender();
        if (enabled) {
            long delay = Math.max(0L, renderAt - SystemClock.uptimeMillis());
            frameHandler.postDelayed(frameTick, delay);
        }
    }

    public static native void init();
    public static native void resize(int width, int height);
    public native void step();
    public static native void shutdown();
    public static native void touch(boolean down, float x, float y);
    public static native String getWindowRect();
    public static native boolean isStreamHideEnabled();
    private native boolean applySkipScreenshot(boolean enabled);
}


