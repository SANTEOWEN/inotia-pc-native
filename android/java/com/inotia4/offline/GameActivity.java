package com.inotia4.offline;

import android.content.res.AssetManager;
import android.os.Build;
import android.os.Bundle;
import android.util.Log;
import android.view.WindowManager;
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
    private static final String DATA_ZIP = "data.zip";
    private static final String DATA_VERSION = "data.version"; /* changes with data.zip */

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
    }

    /** Runs on the game's thread just before main(), so that unpacking does not block the screen. */
    @Override
    protected String[] getArguments() {
        File data = new File(getFilesDir(), "data");
        File save = new File(getFilesDir(), "save");
        File external = getExternalFilesDir(null);

        /* Android/data/com.inotia4.offline/files/save can be reached with a USB cable */
        if (external != null) {
            File dir = new File(external, "save");
            if (dir.isDirectory() || dir.mkdirs())
                save = dir;
        }
        save.mkdirs();
        try {
            unpackData(data);
        } catch (IOException e) {
            Log.e(TAG, "cannot unpack the game data", e);
            say("Cannot unpack the game data. Is there enough free storage?");
        }
        return new String[] { "--data", data.getPath(), "--save", save.getPath() };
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
        byte[] buffer = new byte[64 * 1024];

        if (stamp.isFile() && version.equals(readLine(new FileInputStream(stamp))))
            return;
        say("Preparing the game data...");
        stamp.delete();
        delete(data);
        try (ZipInputStream zip = new ZipInputStream(new BufferedInputStream(assets.open(DATA_ZIP)))) {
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
        try (OutputStream out = new FileOutputStream(stamp)) {
            out.write(version.getBytes("UTF-8"));
        }
    }

    private static String readLine(InputStream in) throws IOException {
        try (BufferedReader reader = new BufferedReader(new InputStreamReader(in, "UTF-8"))) {
            String line = reader.readLine();

            return line == null ? "" : line.trim();
        }
    }

    private static void delete(File file) {
        File[] files = file.listFiles();

        if (files != null) {
            for (File f : files)
                delete(f);
        }
        file.delete();
    }
}
