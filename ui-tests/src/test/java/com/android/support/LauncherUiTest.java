package com.android.support;

import android.app.Activity;
import android.content.Intent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.TextView;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.robolectric.Robolectric;
import org.robolectric.RobolectricTestRunner;
import org.robolectric.annotation.Config;
import org.robolectric.android.controller.ActivityController;
import static org.junit.Assert.*;
import static org.robolectric.Shadows.shadowOf;

@RunWith(RobolectricTestRunner.class)
@Config(manifest = Config.NONE, sdk = 29)
public class LauncherUiTest {
    private TextView find(View root, String label) {
        if (root instanceof TextView && label.equals(((TextView)root).getText().toString())) return (TextView)root;
        if (root instanceof ViewGroup) {
            ViewGroup group = (ViewGroup)root;
            for (int i = 0; i < group.getChildCount(); i++) {
                TextView found = find(group.getChildAt(i), label);
                if (found != null) return found;
            }
        }
        return null;
    }

    private TextView text(Activity activity, String label) {
        TextView view = find(activity.getWindow().getDecorView(), label);
        assertNotNull("Missing visible label " + label, view);
        return view;
    }

    @Test public void appearanceNavigationAndPreferencesSurviveRecreation() {
        ActivityController<MainActivity> controller = Robolectric.buildActivity(MainActivity.class).setup();
        MainActivity activity = controller.get();
        text(activity, "APPEARANCE").performClick();
        text(activity, "REDUCE MOTION  OFF").performClick();
        text(activity, "VIDEO BACKGROUND  ON").performClick();
        assertTrue(new LauncherPreferences(activity).reducedMotion());
        assertFalse(new LauncherPreferences(activity).videoEnabled());
        controller.recreate();
        activity = controller.get();
        text(activity, "REDUCE MOTION  ON");
        text(activity, "VIDEO BACKGROUND  OFF");
        activity.onBackPressed();
        text(activity, "CONTINUE");
        activity.onBackPressed();
        assertTrue(activity.isFinishing());
        controller.pause().stop().destroy();
    }

    @Test public void videoSelectionUsesDocumentPickerAndCancellationKeepsSettings() {
        ActivityController<MainActivity> controller = Robolectric.buildActivity(MainActivity.class).setup();
        MainActivity activity = controller.get();
        text(activity, "APPEARANCE").performClick();
        text(activity, "CHOOSE LOCAL VIDEO").performClick();
        Intent intent = shadowOf(activity).getNextStartedActivityForResult().intent;
        assertEquals(Intent.ACTION_OPEN_DOCUMENT, intent.getAction());
        assertEquals("video/*", intent.getType());
        assertTrue(intent.hasCategory(Intent.CATEGORY_OPENABLE));
        activity.onActivityResult(4101, Activity.RESULT_CANCELED, null);
        assertEquals("", new LauncherPreferences(activity).videoUri());
        text(activity, "Appearance");
        controller.pause().stop().destroy();
    }

    @Test public void replacingAndRemovingVideoReleaseOldDocumentGrants() {
        ActivityController<MainActivity> controller = Robolectric.buildActivity(MainActivity.class).setup();
        MainActivity activity = controller.get();
        text(activity, "APPEARANCE").performClick();
        android.net.Uri first = android.net.Uri.parse("content://documents/video/first");
        android.net.Uri second = android.net.Uri.parse("content://documents/video/second");
        activity.onActivityResult(4101, Activity.RESULT_OK, new Intent().setData(first));
        assertEquals(first.toString(), new LauncherPreferences(activity).videoUri());
        activity.onActivityResult(4101, Activity.RESULT_OK, new Intent().setData(second));
        assertEquals(second.toString(), new LauncherPreferences(activity).videoUri());
        assertEquals(1, activity.getContentResolver().getPersistedUriPermissions().size());
        assertEquals(second, activity.getContentResolver().getPersistedUriPermissions().get(0).getUri());
        text(activity, "REMOVE VIDEO").performClick();
        assertEquals("", new LauncherPreferences(activity).videoUri());
        assertTrue(activity.getContentResolver().getPersistedUriPermissions().isEmpty());
        controller.pause().stop().destroy();
    }

    @Test public void callbacksAndBackWorkWithoutNativeRuntime() {
        ActivityController<Activity> controller = Robolectric.buildActivity(Activity.class).setup();
        Activity activity = controller.get();
        LauncherUi ui = new LauncherUi(activity);
        ui.setReducedMotion(true);
        final int[] calls = {0, 0, 0};
        ui.showHome(() -> calls[0]++, () -> calls[1]++, () -> calls[2]++);
        text(activity, "CONTINUE").performClick();
        text(activity, "APPEARANCE").performClick();
        assertTrue(ui.handleBack());
        assertArrayEquals(new int[] {1, 1, 1}, calls);
        ui.dispose();
        assertFalse(ui.handleBack());
        controller.pause().stop().destroy();
    }

    @Test public void progressClampsAndIgnoresUpdatesAfterDispose() {
        ActivityController<Activity> controller = Robolectric.buildActivity(Activity.class).setup();
        Activity activity = controller.get();
        LauncherUi ui = new LauncherUi(activity);
        ui.setReducedMotion(true);
        ui.showProgress("Preparing", "ASTRAL V39", 0);
        ui.updateProgress("Downloading", -25, 0, 0);
        text(activity, "0%");
        ui.updateProgress("Downloading", 180, 0, 0);
        text(activity, "100%");
        assertFalse(ui.handleBack());
        ui.dispose();
        ui.updateProgress("Late callback", 50, 0, 0);
        controller.pause().stop().destroy();
    }

    @Test @Config(qualifiers = "w320dp-h480dp-mdpi")
    public void smallPortraitKeepsPanelInsideViewport() { assertPanelBounds(320, 480); }

    @Test @Config(qualifiers = "w800dp-h360dp-land-mdpi")
    public void landscapeKeepsPanelInsideViewport() { assertPanelBounds(800, 360); }

    private void assertPanelBounds(int width, int height) {
        ActivityController<Activity> controller = Robolectric.buildActivity(Activity.class).setup();
        Activity activity = controller.get();
        LauncherUi ui = new LauncherUi(activity);
        ui.setReducedMotion(true);
        ui.showSettings(false, true, true, () -> {}, () -> {}, () -> {}, () -> {}, () -> {});
        ViewGroup root = activity.findViewById(android.R.id.content);
        root.measure(View.MeasureSpec.makeMeasureSpec(width, View.MeasureSpec.EXACTLY),
            View.MeasureSpec.makeMeasureSpec(height, View.MeasureSpec.EXACTLY));
        root.layout(0, 0, width, height);
        ViewGroup stage = (ViewGroup)root.getChildAt(0);
        View scroll = stage.getChildAt(2);
        assertTrue(scroll.getWidth() > 0);
        assertTrue(scroll.getWidth() <= width);
        assertTrue(scroll.getHeight() <= Math.round(height * .84f));
        assertTrue(scroll.getLeft() >= 0);
        assertTrue(scroll.getBottom() <= height);
        ui.dispose();
        controller.pause().stop().destroy();
    }
}
