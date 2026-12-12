package com.android.support;

import android.app.Activity;
import android.app.Application;
import android.app.Service;
import android.content.Intent;
import android.graphics.PixelFormat;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.IBinder;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;

public final class Menu extends Service {
    private static volatile String gameActivity = "com.tencent.tmgp.cod.CODMainActivity";
    private static final long TOUCH_SYNC_MS = 33L;

    private WindowManager wm;
    private OverlayView overlay;
    private View touchView;
    private WindowManager.LayoutParams renderLp;
    private WindowManager.LayoutParams touchLp;
    private Activity host;
    private boolean viewsAdded;
    private boolean active;
    private int touchX = Integer.MIN_VALUE;
    private int touchY = Integer.MIN_VALUE;
    private int touchW = Integer.MIN_VALUE;
    private int touchH = Integer.MIN_VALUE;
    private final Handler handler = new Handler();
    private final Runnable touchSync = new Runnable() {
        @Override
        public void run() {
            if (!viewsAdded) {
                return;
            }
            syncTouchRect();
            if (viewsAdded) {
                handler.postDelayed(this, TOUCH_SYNC_MS);
            }
        }
    };

    private final Application.ActivityLifecycleCallbacks lifecycle =
        new Application.ActivityLifecycleCallbacks() {
            @Override public void onActivityCreated(Activity activity, Bundle state) { }
            @Override public void onActivityStarted(Activity activity) { }
            @Override public void onActivityResumed(Activity activity) {
                if (isGameActivity(activity)) {
                    showViews(activity);
                }
            }
            @Override public void onActivityPaused(Activity activity) {
                if (isGameActivity(activity)) {
                    pauseViews(activity);
                }
            }
            @Override public void onActivityStopped(Activity activity) {
                if (isGameActivity(activity)) {
                    pauseViews(activity);
                }
            }
            @Override public void onActivitySaveInstanceState(Activity activity, Bundle state) { }
            @Override public void onActivityDestroyed(Activity activity) {
                if (isGameActivity(activity)) {
                    releaseViews(activity);
                }
            }
        };

    public static void setGameActivity(String name) {
        if (name != null && !name.isEmpty()) {
            gameActivity = name;
        }
    }

    @Override
    public void onCreate() {
        super.onCreate();
        getApplication().registerActivityLifecycleCallbacks(lifecycle);
    }

    private boolean isGameActivity(Activity activity) {
        return activity != null && gameActivity.equals(activity.getClass().getName());
    }

    private void showViews(Activity activity) {
        if (viewsAdded && host != activity) {
            removeViews();
        }
        if (!viewsAdded) {
            host = activity;
            wm = activity.getWindowManager();
            addViews(activity);
        }
        if (!viewsAdded || active) {
            return;
        }
        active = true;
        notifyOverlayMode(true);
        overlay.setActive(true);
        renderLp.alpha = 1.0f;
        try {
            wm.updateViewLayout(overlay, renderLp);
        } catch (Throwable ignored) { }
        handler.removeCallbacks(touchSync);
        handler.post(touchSync);
    }

    private void addViews(Activity activity) {
        overlay = new OverlayView(activity);
        touchView = new View(activity);
        renderLp = createRenderParams();
        touchLp = createTouchParams();
        touchView.setOnTouchListener(new View.OnTouchListener() {
            @Override
            public boolean onTouch(View view, MotionEvent event) {
                int action = event.getActionMasked();
                boolean down = action != MotionEvent.ACTION_UP
                    && action != MotionEvent.ACTION_CANCEL;
                OverlayView.touch(down, event.getRawX(), event.getRawY());
                return true;
            }
        });
        try {
            wm.addView(overlay, renderLp);
            wm.addView(touchView, touchLp);
            viewsAdded = true;
        } catch (Throwable ignored) {
            removeViews();
        }
    }

    private void pauseViews(Activity activity) {
        if (host != activity || !active) {
            return;
        }
        active = false;
        handler.removeCallbacks(touchSync);
        renderLp.alpha = 0.0f;
        touchLp.width = 0;
        touchLp.height = 0;
        resetTouchCache();
        try {
            wm.updateViewLayout(overlay, renderLp);
            wm.updateViewLayout(touchView, touchLp);
        } catch (Throwable ignored) { }
        overlay.setActive(false);
        notifyOverlayMode(false);
    }

    private void releaseViews(Activity activity) {
        if (host == activity) {
            pauseViews(activity);
            removeViews();
        }
    }

    private WindowManager.LayoutParams createRenderParams() {
        WindowManager.LayoutParams params = new WindowManager.LayoutParams(
            WindowManager.LayoutParams.MATCH_PARENT,
            WindowManager.LayoutParams.MATCH_PARENT,
            WindowManager.LayoutParams.TYPE_APPLICATION,
            WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN
                | WindowManager.LayoutParams.FLAG_FULLSCREEN
                | WindowManager.LayoutParams.FLAG_LAYOUT_INSET_DECOR
                | WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                | WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE
                | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS,
            PixelFormat.RGBA_8888
        );
        setCommonParams(params);
        params.alpha = 1.0f;
        params.setTitle("AstralOverlay");
        return params;
    }

    private WindowManager.LayoutParams createTouchParams() {
        WindowManager.LayoutParams params = new WindowManager.LayoutParams(
            0,
            0,
            WindowManager.LayoutParams.TYPE_APPLICATION,
            WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN
                | WindowManager.LayoutParams.FLAG_FULLSCREEN
                | WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS,
            PixelFormat.TRANSLUCENT
        );
        setCommonParams(params);
        return params;
    }

    private void setCommonParams(WindowManager.LayoutParams params) {
        params.gravity = Gravity.LEFT | Gravity.TOP;
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            params.layoutInDisplayCutoutMode =
                WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        }
    }

    private void syncTouchRect() {
        if (wm == null || touchView == null || touchLp == null) {
            return;
        }
        try {
            String[] parts = OverlayView.getWindowRect().split("\\|");
            if (parts.length != 4) {
                return;
            }
            int x = Integer.parseInt(parts[0]);
            int y = Integer.parseInt(parts[1]);
            int width = Integer.parseInt(parts[2]);
            int height = Integer.parseInt(parts[3]);
            if (x == touchX && y == touchY && width == touchW && height == touchH) {
                return;
            }
            touchLp.x = x;
            touchLp.y = y;
            touchLp.width = width;
            touchLp.height = height;
            wm.updateViewLayout(touchView, touchLp);
            touchX = x;
            touchY = y;
            touchW = width;
            touchH = height;
        } catch (Throwable ignored) { }
    }

    private void resetTouchCache() {
        touchX = Integer.MIN_VALUE;
        touchY = Integer.MIN_VALUE;
        touchW = Integer.MIN_VALUE;
        touchH = Integer.MIN_VALUE;
    }

    private void removeViews() {
        handler.removeCallbacks(touchSync);
        if (active) {
            notifyOverlayMode(false);
        }
        active = false;
        viewsAdded = false;
        resetTouchCache();
        if (wm != null && touchView != null) {
            try { wm.removeViewImmediate(touchView); } catch (Throwable ignored) { }
        }
        if (wm != null && overlay != null) {
            try { wm.removeViewImmediate(overlay); } catch (Throwable ignored) { }
        }
        touchView = null;
        overlay = null;
        renderLp = null;
        touchLp = null;
        host = null;
        wm = null;
    }

    @Override public int onStartCommand(Intent intent, int flags, int startId) { return START_NOT_STICKY; }
    @Override public void onTaskRemoved(Intent rootIntent) { stopSelf(); super.onTaskRemoved(rootIntent); }
    @Override public void onDestroy() {
        getApplication().unregisterActivityLifecycleCallbacks(lifecycle);
        removeViews();
        super.onDestroy();
    }
    @Override public IBinder onBind(Intent intent) { return null; }

    static native void notifyOverlayMode(boolean active);
}

