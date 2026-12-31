package com.inotia4.offline;

import android.app.AlertDialog;
import android.content.Context;
import android.content.pm.PackageManager;
import android.content.res.AssetManager;
import android.os.Build;
import android.os.Bundle;
import android.util.Log;
import android.view.WindowManager;
import android.widget.TextView;
import android.widget.Toast;

import org.libsdl.app.SDLActivity;

import java.io.BufferedReader;
import java.io.BufferedInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/**
 * Starts the game (src/main.c, libmain.so) with SDL. The game reads its data as plain files,
 * so the first start of each version unpacks assets/data.zip into the app's private storage.
 */
public class GameActivity extends SDLActivity {
    private static final String TAG = "inotia4";
    static final String DATA_ZIP = "data.zip";
    private static final String SAVE_ZIP = "save.zip";
    static final String DATA_VERSION = "data.version"; /* changes with data.zip */

    private static final String CRASH_REPORT = "crash.txt";

    private static boolean sCreated; /* in this process */

    @Override
    protected String[] getLibraries() {
        return new String[] { "main" }; /* SDL is inside */
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        if (Build.VERSION.SDK_INT >= 28) {
            /* also draw beside the camera hole */
            getWindow().getAttributes().layoutInDisplayCutoutMode =
                WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        }
        super.onCreate(savedInstanceState);
        // After a key press Android draws a coloured line around the view that has
        // the focus, which here is the whole picture of the game.
        if (Build.VERSION.SDK_INT >= 26 && mSurface != null) {
            mSurface.setDefaultFocusHighlightEnabled(false);
        }
        if (sCreated) {
            RestartActivity.restart(this);
            return;
        }
        sCreated = true;
        catchJavaCrashes();
        showCrashReport();
        if (!isTestApp()) {
            Updater.finishUpdate(this);
            Updater.watch(this);
        }
    }

    /** Called by the game (src/platform/android/update.c) on its own thread. */
    @SuppressWarnings("unused")
    public void checkForUpdate() {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (isTestApp())
                    say("This is a test version. It has no updates.");
                else
                    Updater.start(GameActivity.this);
            }
        });
    }

    /** The same way: the player wants the version that was found. */
    @SuppressWarnings("unused")
    public void installUpdate() {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                Updater.accept();
            }
        });
    }

    @SuppressWarnings("unused")
    public String versionName() {
        try {
            return getPackageManager().getPackageInfo(getPackageName(), 0).versionName;
        } catch (PackageManager.NameNotFoundException e) {
            return "?";
        }
    }

    /** Built with another package name (PACKAGE of build-apk.sh): updates are for the game itself. */
    private boolean isTestApp() {
        return !"com.inotia4.offline".equals(getPackageName());
    }

    /** Where the player can also find it with a USB cable. */
    private File crashReport() {
        File dir = getExternalFilesDir(null);

        return new File(dir != null ? dir : getFilesDir(), CRASH_REPORT);
    }

    private void catchJavaCrashes() {
        final Thread.UncaughtExceptionHandler old = Thread.getDefaultUncaughtExceptionHandler();
        final File report = crashReport();

        Thread.setDefaultUncaughtExceptionHandler(new Thread.UncaughtExceptionHandler() {
            @Override
            public void uncaughtException(Thread thread, Throwable e) {
                try (OutputStream out = new FileOutputStream(report)) {
                    out.write(Log.getStackTraceString(e).getBytes("UTF-8"));
                } catch (IOException ignored) {
                    /* the system still reports e */
                }
                if (old != null)
                    old.uncaughtException(thread, e);
            }
        });
    }

    /** A crash leaves a report (src/platform/crash.c); show it once, small enough for one screenshot. */
    private void showCrashReport() {
        File report = crashReport();
        StringBuilder text = new StringBuilder();

        if (!report.isFile())
            return;
        try (BufferedReader reader = new BufferedReader(
                new InputStreamReader(new FileInputStream(report), "UTF-8"))) {
            String line;

            while ((line = reader.readLine()) != null)
                text.append(line).append('\n');
        } catch (IOException e) {
            text.append(e);
        }
        File shown = new File(report.getPath() + ".old");
        shown.delete();
        if (!report.renameTo(shown))
            report.delete();
        AlertDialog dialog = new AlertDialog.Builder(this)
            .setTitle("The game crashed last time. Please send a screenshot of this.")
            .setMessage(versionText() + "\n" + text)
            .setPositiveButton("Continue", null)
            .show();
        TextView message = (TextView) dialog.findViewById(android.R.id.message);

        if (message != null) {
            message.setTextSize(9);
            message.setTextIsSelectable(true);
        }
    }

    private String versionText() {
        return "version " + versionName() + ", " + Build.MANUFACTURER + " " + Build.MODEL + ", Android "
            + Build.VERSION.RELEASE + ", " + Build.SUPPORTED_ABIS[0];
    }

    /** Android/data/com.inotia4.offline/files/save can be reached with a USB cable. */
    static File saveFolder(Context context) {
        File save = new File(context.getFilesDir(), "save");
        File external = context.getExternalFilesDir(null);

        if (external != null) {
            File dir = new File(external, "save");
            if (dir.isDirectory() || dir.mkdirs())
                save = dir;
        }
        save.mkdirs();
        return save;
    }

    /** Runs on the game's thread just before main(), so that unpacking does not block the screen. */
    @Override
    protected String[] getArguments() {
        File data = new File(getFilesDir(), "data");
        File save = saveFolder(this);

        try {
            unpackData(data);
            unpackSave(save);
        } catch (IOException e) {
            Log.e(TAG, "cannot unpack the game data", e);
            say("Cannot unpack the game data. Is there enough free storage?");
        }
        return new String[] { "--data", data.getPath(), "--save", save.getPath(),
            "--crash-report", crashReport().getPath() };
    }

    @Override
    protected void onDestroy() {
        boolean finishing = isFinishing();

        super.onDestroy();
        if (finishing)
            System.exit(0); /* the game's variables must start fresh the next time */
    }

    private void say(final String text) {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                Toast.makeText(GameActivity.this, text, Toast.LENGTH_LONG).show();
            }
        });
    }

    private void unpackData(File data) throws IOException {
        AssetManager assets = getAssets();
        File stamp = new File(getFilesDir(), DATA_VERSION);
        String version = readLine(assets.open(DATA_VERSION));

        if (stamp.isFile() && version.equals(readLine(new FileInputStream(stamp))))
            return;
        say("Preparing the game data...");
        stamp.delete();
        delete(data);
        unzip(assets.open(DATA_ZIP), data);
        try (OutputStream out = new FileOutputStream(stamp)) {
            out.write(version.getBytes("UTF-8"));
        }
    }

    /** A test version can bring a saved game (SAVE_ZIP of build-apk.sh). Saves that are there stay. */
    private void unpackSave(File save) throws IOException {
        String[] files = save.list();

        if (files != null && files.length > 0
                || !java.util.Arrays.asList(getAssets().list("")).contains(SAVE_ZIP))
            return;
        unzip(getAssets().open(SAVE_ZIP), save);
    }

    static void unzip(InputStream in, File data) throws IOException {
        byte[] buffer = new byte[64 * 1024];

        try (ZipInputStream zip = new ZipInputStream(new BufferedInputStream(in))) {
            String root = data.getCanonicalPath() + File.separator;
            ZipEntry entry;

            while ((entry = zip.getNextEntry()) != null) {
                File file = new File(data, entry.getName());

                if (!file.getCanonicalPath().startsWith(root))
                    throw new IOException("bad name " + entry.getName());
                if (entry.isDirectory()) {
                    file.mkdirs();
                    continue;
                }
                file.getParentFile().mkdirs();
                try (OutputStream out = new FileOutputStream(file)) {
                    int n;

                    while ((n = zip.read(buffer)) > 0)
                        out.write(buffer, 0, n);
                }
            }
        }
    }

    static String readLine(InputStream in) throws IOException {
        try (BufferedReader reader = new BufferedReader(new InputStreamReader(in, "UTF-8"))) {
            String line = reader.readLine();

            return line == null ? "" : line.trim();
        }
    }

    static void delete(File file) {
        File[] files = file.listFiles();

        if (files != null) {
            for (File f : files)
                delete(f);
        }
        file.delete();
    }
}
