package com.inotia4.offline;

import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.os.Build;
import android.os.IBinder;
import android.os.Process;

import org.libsdl.app.SDL;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

/**
 * Tries the engine of a new APK before it is installed: loads its libmain.so in a process of its
 * own and lets it read the game's data (inotia_engine_test in src/main.c).
 */
public class UpdateTest extends Service {
    private static final String EXTRA_FOLDER = "folder";
    private static final String RESULT = "result.txt";
    private static final String OK = "ok";
    private static final int TIMEOUT_MS = 90 * 1000;

    /** Null when the new engine works, else what is wrong. Not for the main thread. */
    static String run(Context context, File apk, File folder) throws IOException, InterruptedException {
        File result = new File(folder, RESULT);
        File library = new File(folder, "libmain.so");
        File data = new File(context.getFilesDir(), "data");
        Intent intent = new Intent(context, UpdateTest.class).putExtra(EXTRA_FOLDER, folder.getPath());

        try (ZipFile zip = new ZipFile(apk)) {
            String version = GameActivity.readLine(open(zip, "assets/" + GameActivity.DATA_VERSION));
            File stamp = new File(context.getFilesDir(), GameActivity.DATA_VERSION);

            copy(open(zip, "lib/" + Build.SUPPORTED_ABIS[0] + "/libmain.so"), library);
            library.setReadOnly(); /* Android 17 loads no library that can still be changed */
            if (!stamp.isFile() || !version.equals(GameActivity.readLine(new FileInputStream(stamp)))) {
                data = new File(folder, "data");
                GameActivity.unzip(open(zip, "assets/" + GameActivity.DATA_ZIP), data);
            }
        }
        result.delete();
        context.startService(intent.putExtra("data", data.getPath()));
        for (long end = System.currentTimeMillis() + TIMEOUT_MS; System.currentTimeMillis() < end; Thread.sleep(200)) {
            if (result.isFile()) {
                String text = GameActivity.readLine(new FileInputStream(result));

                return text.equals(OK) ? null : text;
            }
        }
        context.stopService(intent);
        return "the engine crashes";
    }

    private static InputStream open(ZipFile zip, String name) throws IOException {
        ZipEntry entry = zip.getEntry(name);

        if (entry == null)
            throw new IOException("the update has no " + name);
        return zip.getInputStream(entry);
    }

    private static void copy(InputStream from, File file) throws IOException {
        byte[] buffer = new byte[64 * 1024];

        try (InputStream in = from; OutputStream out = new FileOutputStream(file)) {
            int n;

            while ((n = in.read(buffer)) > 0)
                out.write(buffer, 0, n);
        }
    }

    private static native String tryEngine(String data, String save);

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        if (intent == null) {
            stopSelf();
            return START_NOT_STICKY;
        }
        final File folder = new File(intent.getStringExtra(EXTRA_FOLDER));
        final String data = intent.getStringExtra("data");

        new Thread() {
            @Override
            public void run() {
                String text;

                try {
                    File save = new File(folder, "save");

                    save.mkdirs();
                    System.load(new File(folder, "libmain.so").getPath());
                    SDL.setContext(UpdateTest.this); /* what SDLActivity does at its start */
                    SDL.setupJNI();
                    text = tryEngine(data, save.getPath());
                } catch (Throwable e) {
                    text = e.toString();
                }
                try {
                    File part = new File(folder, RESULT + ".part");

                    try (OutputStream out = new FileOutputStream(part)) {
                        out.write((text == null ? OK : text.replace('\n', ' ')).getBytes("UTF-8"));
                    }
                    part.renameTo(new File(folder, RESULT));
                } catch (IOException ignored) {
                    /* run() gives up after a while */
                }
                stopSelf();
                Process.killProcess(Process.myPid()); /* the next test starts fresh */
            }
        }.start();
        return START_NOT_STICKY;
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }
}
