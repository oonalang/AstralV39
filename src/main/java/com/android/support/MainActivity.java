package com.android.support;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.os.AsyncTask;
import android.os.Build;
import android.os.Bundle;
import android.widget.Toast;
import android.content.ActivityNotFoundException;
import android.net.Uri;
import android.provider.Settings;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.IOException;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.ArrayList;
import java.util.List;

public class MainActivity extends Activity {
    public static String libname = "libAstral.so";
    public static String downloadurl = "https://astralprtctn.com/ProtectMe/libAstral.so";

	public String GameActivity = "com.tencent.tmgp.cod.CODMainActivity";

	public boolean hasLaunched = false;
	private LauncherUi launcherUi;
    private LauncherPreferences appearance;
    private static final int PICK_VIDEO = 4101;
	static long serverLastModified;
	static int fileLength = 0;
	static int currentProgress = 0;
    private static String sLastAhookUrl = "";

	@Override
	protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        appearance = new LauncherPreferences(this);
        launcherUi = new LauncherUi(this);
        applyAppearance();
        if (savedInstanceState != null && savedInstanceState.getBoolean("appearance_open", false)) {
            showAppearance();
        } else {
            showHome();
        }
    }

    private boolean appearanceOpen;

    private void showHome() {
        appearanceOpen = false;
        launcherUi.showHome(new Runnable() {
            @Override public void run() { beginStartup(); }
        }, new Runnable() {
            @Override public void run() { showAppearance(); }
        }, new Runnable() {
            @Override public void run() { finish(); }
        });
    }

    private void applyAppearance() {
        launcherUi.setReducedMotion(appearance.reducedMotion());
        launcherUi.setVideoUrl(appearance.videoEnabled() ? appearance.videoUri() : "");
    }

    private void showAppearance() {
        appearanceOpen = true;
        launcherUi.showSettings(appearance.reducedMotion(), appearance.videoEnabled(),
            !appearance.videoUri().isEmpty(), new Runnable() {
                @Override public void run() {
                    appearance.setReducedMotion(!appearance.reducedMotion());
                    applyAppearance();
                    showAppearance();
                }
            }, new Runnable() {
                @Override public void run() {
                    appearance.setVideoEnabled(!appearance.videoEnabled());
                    applyAppearance();
                    showAppearance();
                }
            }, new Runnable() {
                @Override public void run() { chooseVideo(); }
            }, new Runnable() {
                @Override public void run() { replaceVideo(""); }
            }, new Runnable() {
                @Override public void run() { showHome(); }
            });
    }

    private void chooseVideo() {
        Intent picker = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        picker.addCategory(Intent.CATEGORY_OPENABLE);
        picker.setType("video/*");
        picker.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
        try {
            startActivityForResult(picker, PICK_VIDEO);
        } catch (ActivityNotFoundException failure) {
            Toast.makeText(this, "No video picker is available on this device.", Toast.LENGTH_LONG).show();
        }
    }

    private void replaceVideo(String uri) {
        String previous = appearance.videoUri();
        appearance.setVideoUri(uri);
        applyAppearance();
        if (!previous.isEmpty() && !previous.equals(uri)) {
            try {
                getContentResolver().releasePersistableUriPermission(Uri.parse(previous), Intent.FLAG_GRANT_READ_URI_PERMISSION);
            } catch (SecurityException ignored) {
                // A document provider may already have revoked the grant.
            }
        }
        showAppearance();
    }

    @Override protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != PICK_VIDEO || resultCode != RESULT_OK || data == null || data.getData() == null) return;
        Uri uri = data.getData();
        try {
            getContentResolver().takePersistableUriPermission(uri, Intent.FLAG_GRANT_READ_URI_PERMISSION);
            replaceVideo(uri.toString());
        } catch (SecurityException failure) {
            Toast.makeText(this, "This video cannot be saved. Choose a file from device storage.", Toast.LENGTH_LONG).show();
        }
    }

    @Override protected void onResume() {
        super.onResume();
        if (launcherUi != null) launcherUi.setResumed(true);
    }

    @Override protected void onPause() {
        if (launcherUi != null) launcherUi.setResumed(false);
        super.onPause();
    }

    @Override protected void onDestroy() {
        if (launcherUi != null) launcherUi.dispose();
        super.onDestroy();
    }

    @Override protected void onSaveInstanceState(Bundle state) {
        state.putBoolean("appearance_open", appearanceOpen);
        super.onSaveInstanceState(state);
    }

    @Override public void onBackPressed() {
        if (launcherUi == null || !launcherUi.handleBack()) super.onBackPressed();
    }

    private void beginStartup() {
		if (hasLaunched) {
			return;
		}

		hasLaunched = true;

		if (Build.VERSION.SDK_INT >= 23) {
			if (!Settings.canDrawOverlays(this)) {
				Intent intent = new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION, Uri.parse("package:" + this.getPackageName()));
				this.startActivity(intent);
			}
		}


		new FileDownloadTask().execute();
    }

   
	private static class LibrarySpec {
		final String fileName;
		final String downloadUrl;
		final String modifiedKey;

		LibrarySpec(String fileName, String downloadUrl, String modifiedKey) {
			this.fileName = fileName;
			this.downloadUrl = downloadUrl;
			this.modifiedKey = modifiedKey;
		}
	}

    private static String getEglDownloadUrl(Context context) {
        try {
            return getAhookUrl(context);
        } catch (Throwable t) {
            return null;
        }
    }

    private static File getEglLibFile(Context context) {
        return new File(context.getFilesDir(), aLibname);
    }

	private class FileDownloadTask extends AsyncTask<Void, Integer, Boolean> {
		private final List<LibrarySpec> libraries = new ArrayList<>();
        private boolean ahookAvailableThisRun = false;

        @Override
        protected void onPreExecute() {
            super.onPreExecute();
            ahookAvailableThisRun = false;
			libraries.clear();
            String ahookUrl = getEglDownloadUrl(MainActivity.this);
            sLastAhookUrl = (ahookUrl == null) ? "" : ahookUrl;
			libraries.add(new LibrarySpec(libname, downloadurl, "last_modified_libAstral"));
            if (ahookUrl != null && !ahookUrl.isEmpty()) {
			    libraries.add(new LibrarySpec(aLibname, ahookUrl, "last_modified_libAhook"));
            }
			launcherUi.showProgress("Preparing…", "ASTRAL V39", 0);
		}

		@Override
        protected Boolean doInBackground(Void... ignored) {
			boolean astralOk = false;
			boolean eglOk = false;

			for (int i = 0; i < libraries.size(); i++) {
				LibrarySpec spec = libraries.get(i);
				boolean isPrimaryLib = spec.fileName.equals(libname);
				boolean ok = downloadLibrary(spec, i, libraries.size());
				if (isPrimaryLib) {
					astralOk = ok;
				} else if (spec.fileName.equals(aLibname)) {
					eglOk = ok;
                    ahookAvailableThisRun = ok;
				}
			}

			if (!astralOk) {
				return false;
			}
			return true;
        }

        @Override
        protected void onProgressUpdate(Integer... values) {
            super.onProgressUpdate(values);
            launcherUi.updateProgress("Downloading…", values[0], 0, 0);
        }

        @Override
        protected void onPostExecute(Boolean result) {
            launcherUi.dismiss();

            File libFile = new File(MainActivity.this.getFilesDir().getAbsolutePath() + "/" + libname);
            File eglLibFile = getEglLibFile(MainActivity.this);

            if (result) {
                if (libFile.exists()) {
                    if (ahookAvailableThisRun && eglLibFile.exists()) {
                        try {
                            System.load(eglLibFile.getAbsolutePath());
                        } catch (Throwable t) {
                        }
                    }
                    System.load(libFile.getAbsolutePath());
                    applyAhookSafetyUrl(sLastAhookUrl);
                    startOverlayService();
                    startGame();
                }
            } else {
                if (libFile.exists()) {
                    if (ahookAvailableThisRun && eglLibFile.exists()) {
                        try {
                            System.load(eglLibFile.getAbsolutePath());
                        } catch (Throwable t) {
                        }
                    }
                    System.load(libFile.getAbsolutePath());
                    applyAhookSafetyUrl(sLastAhookUrl);
                    startOverlayService();
                    startGame();
                }
            }
        }

		private boolean downloadLibrary(LibrarySpec spec, int index, int totalCount) {
			HttpURLConnection httpConn = null;
			try {
                URL url = new URL(spec.downloadUrl);
				httpConn = (HttpURLConnection) url.openConnection();
				int responseCode = httpConn.getResponseCode();
				if (responseCode != HttpURLConnection.HTTP_OK) {
                    if (spec.fileName.equals(aLibname)) {
                        File staleAhook = new File(MainActivity.this.getFilesDir(), aLibname);
                        if (staleAhook.exists()) {
                            boolean deleted = staleAhook.delete();
                        }
                    }
					return false;
				}

				serverLastModified = httpConn.getLastModified();
				long storedLastModified = getLastModifiedTimeFromPrefs(spec.modifiedKey);
				File targetFile = new File(MainActivity.this.getFilesDir(), spec.fileName);
				if (serverLastModified == storedLastModified && targetFile.exists()) {
					publishProgress(((index + 1) * 100) / totalCount);
					return true;
				}

				fileLength = httpConn.getContentLength();
				byte[] buffer = new byte[4096];
				int bytesRead;
				int totalBytesRead = 0;
				try (InputStream inputStream = httpConn.getInputStream();
					 FileOutputStream outputStream = new FileOutputStream(targetFile)) {
					while ((bytesRead = inputStream.read(buffer)) != -1) {
						outputStream.write(buffer, 0, bytesRead);
						totalBytesRead += bytesRead;
						int baseProgress = (index * 100) / totalCount;
						int slotSpan = 100 / totalCount;
						int inFileProgress = fileLength > 0 ? (int) ((totalBytesRead * slotSpan) / fileLength) : 0;
						currentProgress = Math.min(100, baseProgress + inFileProgress);
						publishProgress(currentProgress);
					}
				}

				saveLastModifiedTime(spec.modifiedKey, serverLastModified);
				return true;
			} catch (IOException e) {
				return new File(MainActivity.this.getFilesDir(), spec.fileName).exists();
			} finally {
				if (httpConn != null) {
					httpConn.disconnect();
				}
			}
        }

        private long getLastModifiedTimeFromPrefs(String key) {
            return getSharedPreferences("library_prefs", MODE_PRIVATE).getLong(key, 0);
        }

        private void saveLastModifiedTime(String key, long lastModified) {
            getSharedPreferences("library_prefs", MODE_PRIVATE).edit()
                .putLong(key, lastModified)
                .apply();
        }
    }

    
    private void startGame() {
        try {
           
            Intent intent = new Intent(MainActivity.this, Class.forName(GameActivity));
            startActivity(intent);
        } catch (ClassNotFoundException e) {
        }
    }

    private void startOverlayService() {
        try {
            Menu.setGameActivity(GameActivity);
            startService(new Intent(MainActivity.this, Menu.class));
        } catch (Throwable ignored) {
        }
    }

    private static native void applyAhookSafetyUrl(String url);

    private static String buildBaseUrl(Context context) {
        return "https://astralprtctn.x10.mx/ProtectMe/";
    }

    public static String getAstralUrl(Context context) {
        return buildBaseUrl(context) + "libAstral.so";
    }

    public static String getAhookUrl(Context context) {
        return buildBaseUrl(context) + "libRhook.so";
    }

    public static String aLibname = "libRhook.so";
}
