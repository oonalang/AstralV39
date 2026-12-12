package com.android.support;

import android.content.Context;
import android.content.SharedPreferences;

/** Appearance settings belong to the launcher and contain no runtime configuration. */
final class LauncherPreferences {
    private final SharedPreferences store;

    LauncherPreferences(Context context) {
        store = context.getSharedPreferences("launcher_appearance", Context.MODE_PRIVATE);
    }

    boolean reducedMotion() { return store.getBoolean("reduced_motion", false); }
    boolean videoEnabled() { return store.getBoolean("video_enabled", true); }
    String videoUri() { return store.getString("video_uri", ""); }

    void setReducedMotion(boolean value) { store.edit().putBoolean("reduced_motion", value).apply(); }
    void setVideoEnabled(boolean value) { store.edit().putBoolean("video_enabled", value).apply(); }
    void setVideoUri(String value) { store.edit().putString("video_uri", value).apply(); }
}
