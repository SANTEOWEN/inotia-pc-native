package com.inotia4.offline;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.PendingIntent;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageInfo;
import android.content.pm.PackageInstaller;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkInfo;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.provider.Settings;
import android.util.Log;
import android.widget.Toast;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.io.BufferedInputStream;
import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.EOFException;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.DigestOutputStream;
import java.security.GeneralSecurityException;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.HashSet;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

/**
 * The update button of the settings, and the mark on the title screen when there is a newer version. An update is a patch (android/make-update.py): the new APK
 * without what the installed one already has, which are the game's own data and icons. The new APK
 * is put together here, compared with its checksum and signing key, and its engine is tried
 * (UpdateTest) before Android is asked to install it. The saves are copied first.
 */
final class Updater {
    private static final String TAG = "inotia4-update";
    private static final String INDEX = "latest.json";
    private static final String PATCH_MAGIC = "I4PATCH1";
    private static final String PREFS = "update";
    private static final String PREF_INSTALLING = "installing"; /* version code */
    private static final int MAX_INDEX = 64 * 1024;
    private static final int MAX_APK = 400 * 1024 * 1024;
    private static final int TIMEOUT_MS = 20 * 1000;
    private static final int TRIES = 4;
    private static final int LOOK_AGAIN_MS = 15 * 1000;
    private static final int ANSWER_MS = 8 * 1000; /* Android asks within a second or two */

    /** Something that the player can be told as it is. */
    private static final class UpdateException extends Exception {
        UpdateException(String text) {
            super(text);
        }
    }

    private static Updater sRunning; /* used on the main thread only */

    private final Activity mActivity;
    private final Context mContext;
    private final File mFolder;
    private AlertDialog mDialog;
    private volatile boolean mCancelled;
    private JSONObject mIndex, mPatch;

    private Updater(Activity activity) {
        mActivity = activity;
        mContext = activity.getApplicationContext();
        mFolder = new File(activity.getCacheDir(), "update");
    }

    static void start(Activity activity) {
        if (sRunning != null && sRunning.mDialog != null && sRunning.mDialog.isShowing())
            return;
        sRunning = new Updater(activity);
        sRunning.check();
    }

    /** At the start of the game: tells whether an update has arrived. */
    static void finishUpdate(Activity activity) {
        SharedPreferences prefs = activity.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
        final File folder = new File(activity.getCacheDir(), "update");

        new Thread() {
            @Override
            public void run() {
                GameActivity.delete(folder);
            }
        }.start();
        if (!prefs.contains(PREF_INSTALLING))
            return;
        try {
            PackageInfo info = installed(activity);

            if (info.versionCode >= prefs.getInt(PREF_INSTALLING, 0))
                Toast.makeText(activity, "Updated to version " + info.versionName + ". Your saves are kept.",
                    Toast.LENGTH_LONG).show();
        } catch (PackageManager.NameNotFoundException e) {
            Log.w(TAG, e);
        }
        prefs.edit().remove(PREF_INSTALLING).apply();
    }

    /* ---- the mark on the title screen ---- */

    /** Draws the mark or not; src/platform/android/update.c. */
    private static native void nativeUpdateReady(boolean ready);

    /**
     * Looks once for a newer version, as soon as the phone is online, which may be later than the start.
     * The player is told nothing but by the mark: no message when it fails, and the game does not wait.
     */
    static void watch(Activity activity) {
        final Updater updater = new Updater(activity);

        if (Build.VERSION.SDK_INT < 24) {
            if (updater.online())
                updater.look(null);
            return;
        }
        try {
            updater.manager().registerDefaultNetworkCallback(new ConnectivityManager.NetworkCallback() {
                @Override
                public void onAvailable(Network network) {
                    updater.look(this);
                }
            });
        } catch (RuntimeException e) { /* some phones refuse it */
            Log.w(TAG, e);
        }
    }

    private boolean mLooking; /* or done */

    private synchronized void look(final ConnectivityManager.NetworkCallback callback) {
        if (mLooking)
            return;
        mLooking = true;
        new Thread() {
            @Override
            public void run() {
                for (int left = TRIES; left > 0; left--) {
                    try {
                        boolean ready = downloadIndex().getInt("versionCode") > installed(mContext).versionCode;

                        nativeUpdateReady(ready);
                        if (callback != null)
                            manager().unregisterNetworkCallback(callback);
                        return;
                    } catch (Exception | LinkageError e) {
                        Log.w(TAG, "cannot look for an update", e);
                    }
                    SystemClock.sleep(LOOK_AGAIN_MS);
                }
                synchronized (Updater.this) {
                    mLooking = false; /* again when the next network comes */
                }
            }
        }.start();
    }

    private JSONObject downloadIndex() throws IOException, JSONException {
        ByteArrayOutputStream text = new ByteArrayOutputStream();

        download(INDEX, text, MAX_INDEX, null);
        return new JSONObject(text.toString("UTF-8"));
    }

    /* ---- dialogs, on the main thread ---- */

    private AlertDialog.Builder dialog(String title, String text) {
        if (mDialog != null)
            mDialog.dismiss();
        return new AlertDialog.Builder(mActivity, android.R.style.Theme_DeviceDefault_Dialog_Alert)
            .setTitle(title).setMessage(text).setCancelable(false);
    }

    private void tell(final String title, final String text) {
        mActivity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (!mActivity.isFinishing())
                    mDialog = dialog(title, text).setPositiveButton("OK", null).show();
            }
        });
    }

    private void showProgress(String title, String text) {
        mDialog = dialog(title, text).setNegativeButton("Cancel", new DialogInterface.OnClickListener() {
            @Override
            public void onClick(DialogInterface d, int which) {
                mCancelled = true;
                abandon();
            }
        }).show();
    }

    private void progress(final String text) {
        mActivity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (!mCancelled && mDialog != null)
                    mDialog.setMessage(text);
            }
        });
    }

    /** Runs a step on a thread of its own and shows what goes wrong. */
    private abstract class Step extends Thread {
        abstract void work() throws Exception;

        @Override
        public void run() {
            try {
                work();
            } catch (Exception e) {
                Log.w(TAG, e);
                if (mCancelled)
                    return;
                if (e instanceof UpdateException)
                    tell("No update", e.getMessage());
                else if (!online())
                    offline();
                else if (e instanceof FileNotFoundException)
                    tell("No update", "There is no update to download yet.");
                else
                    tell("The update did not work", "Nothing was changed. Please try again later.\n\n" + e);
            }
        }
    }

    /* ---- looking for an update ---- */

    private ConnectivityManager manager() {
        return (ConnectivityManager) mContext.getSystemService(Context.CONNECTIVITY_SERVICE);
    }

    @SuppressWarnings("deprecation") /* the new way needs Android 6 */
    private boolean online() {
        NetworkInfo info = manager().getActiveNetworkInfo();

        return info != null && info.isConnected();
    }

    private void offline() {
        mActivity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (mActivity.isFinishing())
                    return;
                mDialog = dialog("You are offline",
                        "Please turn on Wi-Fi or mobile data to get the update, then come back and tap Try again.")
                    .setPositiveButton("Try again", new DialogInterface.OnClickListener() {
                        @Override
                        public void onClick(DialogInterface d, int which) {
                            check();
                        }
                    })
                    .setNeutralButton("Internet settings", new DialogInterface.OnClickListener() {
                        @Override
                        public void onClick(DialogInterface d, int which) {
                            mActivity.startActivity(new Intent(Build.VERSION.SDK_INT >= 29
                                ? Settings.Panel.ACTION_INTERNET_CONNECTIVITY : Settings.ACTION_WIRELESS_SETTINGS));
                            offline();
                        }
                    })
                    .setNegativeButton("Cancel", null)
                    .show();
            }
        });
    }

    private void check() {
        mCancelled = false;
        if (!online()) {
            offline();
            return;
        }
        showProgress("Update", "Looking for a new version...");
        new Step() {
            @Override
            void work() throws Exception {
                mIndex = downloadIndex();
                if (!mCancelled)
                    offer();
            }
        }.start();
    }

    private void offer() throws JSONException, PackageManager.NameNotFoundException, UpdateException {
        final PackageInfo info = installed(mContext);

        if (mIndex.getInt("versionCode") <= info.versionCode)
            throw new UpdateException("You already have the newest version, " + info.versionName + ".");
        mPatch = findPatch(info.versionCode);
        if (mPatch == null)
            throw new UpdateException("Version " + mIndex.getString("versionName") + " is out, but your version "
                + info.versionName + " is too old for the update button. Please install the new APK by hand.");
        final String title = "Version " + mIndex.getString("versionName");
        final String text = "You have version " + info.versionName + ". The download has "
            + megabytes(mPatch.getLong("size")) + " MB.\n\n" + mIndex.optString("news", mIndex.optString("notes"));

        mActivity.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (mActivity.isFinishing() || mCancelled)
                    return;
                mDialog.dismiss();
                nativeOffer(title, text);
            }
        });
    }

    /** Shows the notes in the game's own window; src/platform/android/update.c. */
    private static native void nativeOffer(String title, String notes);

    /** "Update" was pressed there. */
    static void accept() {
        if (sRunning != null && sRunning.mPatch != null && !sRunning.mActivity.isFinishing())
            sRunning.askPermission();
    }

    private JSONObject findPatch(int installed) throws JSONException {
        JSONArray patches = mIndex.getJSONArray("patches");

        for (int i = 0; i < patches.length(); i++) {
            JSONArray from = patches.getJSONObject(i).getJSONArray("from");

            for (int k = 0; k < from.length(); k++) {
                if (from.getInt(k) == installed)
                    return patches.getJSONObject(i);
            }
        }
        return null;
    }

    /** Android lets an app install something only after the player has allowed it once. */
    private void askPermission() {
        if (Build.VERSION.SDK_INT < 26 || mActivity.getPackageManager().canRequestPackageInstalls()) {
            install();
            return;
        }
        mDialog = dialog("One permission is needed",
                "Android asks once whether this game may install its own updates. Turn on the switch on the next "
                + "screen, come back and tap Continue. If the game closes, open it and tap Check for update again.")
            .setPositiveButton("Continue", new DialogInterface.OnClickListener() {
                @Override
                public void onClick(DialogInterface d, int which) {
                    askPermission();
                }
            })
            .setNeutralButton("Open the switch", new DialogInterface.OnClickListener() {
                @Override
                public void onClick(DialogInterface d, int which) {
                    mActivity.startActivity(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                        Uri.parse("package:" + mActivity.getPackageName())));
                    askPermission();
                }
            })
            .setNegativeButton("Cancel", null)
            .show();
    }

    /* ---- the update itself ---- */

    private void install() {
        showProgress("Updating", "Downloading...");
        new Step() {
            @Override
            void work() throws Exception {
                File patch = new File(mFolder, "update.patch");
                File apk = UpdateFile.file(mContext);
                String wrong;

                GameActivity.delete(mFolder);
                mFolder.mkdirs();
                download(patch);
                progress("Putting the new version together...");
                build(patch, apk);
                patch.delete();
                progress("Testing the new version...");
                checkPackage(apk);
                wrong = UpdateTest.run(mContext, apk, mFolder);
                if (wrong != null)
                    throw new UpdateException("The new version failed its test on this phone, so it was not installed. "
                        + "Your game is unchanged.\n\n" + wrong);
                if (mCancelled)
                    return;
                progress("Copying your saves...");
                backUpSaves();
                progress("Your phone will now ask you to confirm the update. The game closes for it; just open it again.");
                commit(apk);
                mMain.postDelayed(new Runnable() {
                    @Override
                    public void run() {
                        if (!mAnswered && !mCancelled)
                            waitForAnswer();
                    }
                }, ANSWER_MS);
            }
        }.start();
    }

    /* ---- when the phone does not ask ---- */

    private final Handler mMain = new Handler(Looper.getMainLooper());
    private boolean mAnswered;   /* Android has answered; main thread */
    private volatile int mSession = -1;   /* of the installer; -1: given up */

    /**
     * Some phones never show the question of an installer session, or close it at once, and tell nothing
     * (seen on HyperOS). This stays behind the question, and offers to open the APK as a file manager would.
     */
    private void waitForAnswer() {
        if (mActivity.isFinishing())
            return;
        mAnswered = true;
        if (Build.VERSION.SDK_INT < 24) { /* its installer reads no content:// */
            mDialog = dialog("Confirm the update", "Please confirm the update in the window of your phone.")
                .setNegativeButton("Close", null).show();
            return;
        }
        mDialog = dialog("Confirm the update",
                "Please confirm the update in the window of your phone.\n\nNo window? Tap Open installer.")
            .setPositiveButton("Open installer", new DialogInterface.OnClickListener() {
                @Override
                public void onClick(DialogInterface d, int which) {
                    openInstaller();
                }
            })
            .setNegativeButton("Close", null)
            .show();
    }

    private void openInstaller() {
        Intent intent = new Intent(Intent.ACTION_VIEW).setDataAndType(UpdateFile.URI, UpdateFile.TYPE)
            .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);

        abandon();
        try {
            mActivity.startActivity(intent);
            waitForAnswer(); /* to try again */
        } catch (RuntimeException e) { /* there is none, or it is locked */
            Log.w(TAG, e);
            tell("Not updated", "Your phone did not open its installer. Your game is unchanged. Please install "
                + "the new APK by hand, over this game: your saves are kept.\n\n" + e.getMessage());
        }
    }

    private void abandon() {
        int id = mSession;

        mSession = -1;
        if (id == -1)
            return;
        try {
            mContext.getPackageManager().getPackageInstaller().abandonSession(id);
        } catch (RuntimeException e) { /* it is over already */
            Log.w(TAG, e);
        }
    }

    private interface Listener {
        void onBytes(long count);
    }

    private void download(String name, OutputStream out, long max, Listener listener) throws IOException {
        HttpURLConnection connection =
            (HttpURLConnection) new URL(mContext.getString(R.string.update_url) + name).openConnection();
        byte[] buffer = new byte[32 * 1024];
        long count = 0;

        connection.setConnectTimeout(TIMEOUT_MS);
        connection.setReadTimeout(TIMEOUT_MS);
        connection.setUseCaches(false);
        try (InputStream in = connection.getInputStream()) {
            int n;

            while ((n = in.read(buffer)) > 0) {
                count += n;
                if (count > max)
                    throw new IOException(name + " is too long");
                if (mCancelled)
                    throw new IOException("cancelled");
                out.write(buffer, 0, n);
                if (listener != null)
                    listener.onBytes(count);
            }
        } finally {
            connection.disconnect();
        }
    }

    private void download(File patch) throws IOException, JSONException, GeneralSecurityException {
        for (int left = TRIES - 1; ; left--) {
            try {
                downloadOnce(patch);
                return;
            } catch (IOException e) { /* mobile connections break */
                if (left == 0 || mCancelled || e instanceof FileNotFoundException)
                    throw e;
                Log.w(TAG, e);
            }
        }
    }

    private void downloadOnce(File patch) throws IOException, JSONException, GeneralSecurityException {
        final long size = mPatch.getLong("size");
        MessageDigest digest = MessageDigest.getInstance("SHA-256");

        try (OutputStream out = new DigestOutputStream(new FileOutputStream(patch), digest)) {
            download(mPatch.getString("file"), out, size, new Listener() {
                private int mPercent = -1;

                @Override
                public void onBytes(long count) {
                    int percent = (int) (count * 100 / size);

                    if (percent != mPercent)
                        progress("Downloading... " + percent + "%");
                    mPercent = percent;
                }
            });
        }
        checkSum(digest, mPatch.getString("sha256"), "The download is damaged");
    }

    /** The format is described in android/make-update.py. */
    private void build(File patch, File apk) throws IOException, JSONException, GeneralSecurityException {
        MessageDigest digest = MessageDigest.getInstance("SHA-256");
        byte[] buffer = new byte[64 * 1024];
        byte[] magic = new byte[PATCH_MAGIC.length()];
        long total = 0;

        try (DataInputStream in = new DataInputStream(new BufferedInputStream(new FileInputStream(patch)));
             ZipFile old = new ZipFile(mContext.getApplicationInfo().sourceDir);
             OutputStream out = new DigestOutputStream(new FileOutputStream(apk), digest)) {
            in.readFully(magic);
            if (!new String(magic, "US-ASCII").equals(PATCH_MAGIC))
                throw new IOException("not a patch");
            for (int count = in.readInt(); count > 0; count--) {
                String name = in.readUTF(); /* of a file in the installed APK, empty: from the patch */
                long offset = in.readLong(), length = in.readLong();

                total += length;
                if (offset < 0 || length < 0 || total > MAX_APK)
                    throw new IOException("bad patch");
                if (name.isEmpty()) {
                    copy(in, out, length, buffer);
                    continue;
                }
                ZipEntry entry = old.getEntry(name);

                if (entry == null || entry.getMethod() != ZipEntry.STORED)
                    throw new IOException("the installed game has no " + name);
                try (InputStream from = old.getInputStream(entry)) {
                    while (offset > 0) {
                        long n = from.skip(offset);

                        if (n <= 0)
                            throw new EOFException(name);
                        offset -= n;
                    }
                    copy(from, out, length, buffer);
                }
            }
        }
        checkSum(digest, mIndex.getString("apkSha256"), "The new version is damaged");
    }

    private void copy(InputStream in, OutputStream out, long length, byte[] buffer) throws IOException {
        while (length > 0) {
            int n = in.read(buffer, 0, (int) Math.min(length, buffer.length));

            if (n <= 0)
                throw new EOFException();
            if (mCancelled)
                throw new IOException("cancelled");
            out.write(buffer, 0, n);
            length -= n;
        }
    }

    private static void checkSum(MessageDigest digest, String expected, String text) throws IOException {
        StringBuilder hex = new StringBuilder();

        for (byte b : digest.digest())
            hex.append(String.format("%02x", b & 0xff));
        if (!hex.toString().equals(expected))
            throw new IOException(text);
    }

    /** What Android would refuse as well, but with less to say. */
    @SuppressWarnings("deprecation") /* the new way does not read files on every Android */
    private void checkPackage(File apk) throws JSONException, PackageManager.NameNotFoundException, UpdateException {
        PackageManager manager = mContext.getPackageManager();
        PackageInfo update = manager.getPackageArchiveInfo(apk.getPath(), PackageManager.GET_SIGNATURES);
        PackageInfo info = manager.getPackageInfo(mContext.getPackageName(), PackageManager.GET_SIGNATURES);

        if (update == null || !update.packageName.equals(info.packageName)
                || update.versionCode != mIndex.getInt("versionCode") || update.versionCode <= info.versionCode)
            throw new UpdateException("The update is not a newer version of this game, so it was not installed.");
        if (update.signatures != null && update.signatures.length > 0 && info.signatures != null
                && !new HashSet<Signature>(Arrays.asList(update.signatures))
                    .equals(new HashSet<Signature>(Arrays.asList(info.signatures))))
            throw new UpdateException("The update was not made with the key of this game, so it was not installed.");
    }

    /** To the folder save-backup beside the saves; only the last copy is kept. */
    private void backUpSaves() throws IOException {
        File save = GameActivity.saveFolder(mContext);
        File backup = new File(save.getParentFile(), "save-backup");
        File part = new File(save.getParentFile(), "save-backup.part");

        GameActivity.delete(part);
        copyFolder(save, part);
        GameActivity.delete(backup);
        if (!part.renameTo(backup))
            throw new IOException("cannot copy the saves");
    }

    private void copyFolder(File from, File to) throws IOException {
        File[] files = from.listFiles();

        if (!to.mkdirs() || files == null)
            throw new IOException("cannot copy " + from);
        for (File file : files) {
            File copy = new File(to, file.getName());

            if (file.isDirectory()) {
                copyFolder(file, copy);
                continue;
            }
            try (InputStream in = new FileInputStream(file); OutputStream out = new FileOutputStream(copy)) {
                copy(in, out, file.length(), new byte[16 * 1024]);
            }
        }
    }

    private void commit(File apk) throws IOException, JSONException {
        PackageInstaller installer = mContext.getPackageManager().getPackageInstaller();
        PackageInstaller.SessionParams params =
            new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);
        Intent intent = new Intent(mContext, InstallResult.class);
        /* the installer adds its answer to the intent */
        int flags = PendingIntent.FLAG_UPDATE_CURRENT | (Build.VERSION.SDK_INT >= 31 ? PendingIntent.FLAG_MUTABLE : 0);
        int id;

        params.setAppPackageName(mContext.getPackageName());
        params.setSize(apk.length());
        id = installer.createSession(params);
        try (PackageInstaller.Session session = installer.openSession(id)) {
            try (InputStream in = new FileInputStream(apk); OutputStream out = session.openWrite("apk", 0, apk.length())) {
                copy(in, out, apk.length(), new byte[64 * 1024]);
                session.fsync(out);
            }
            mContext.getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit()
                .putInt(PREF_INSTALLING, mIndex.getInt("versionCode")).commit();
            mSession = id;
            session.commit(PendingIntent.getBroadcast(mContext, id, intent, flags).getIntentSender());
        } catch (IOException | RuntimeException e) {
            installer.abandonSession(id);
            throw e;
        }
    }

    /** Android's answer. After a success it ends the game, so mostly only the others arrive. */
    public static class InstallResult extends BroadcastReceiver {
        @Override
        @SuppressWarnings("deprecation")
        public void onReceive(Context context, Intent intent) {
            int status = intent.getIntExtra(PackageInstaller.EXTRA_STATUS, PackageInstaller.STATUS_FAILURE);
            String message = intent.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE);
            Updater updater = sRunning;

            if (updater != null && updater.mSession != intent.getIntExtra(PackageInstaller.EXTRA_SESSION_ID, -1))
                return; /* given up for the other way, or of an earlier try */
            if (status == PackageInstaller.STATUS_PENDING_USER_ACTION) {
                Intent confirm = (Intent) intent.getParcelableExtra(Intent.EXTRA_INTENT);

                if (updater == null || updater.mCancelled)
                    return;
                updater.waitForAnswer(); /* first: the question comes over it */
                try {
                    if (confirm != null)
                        updater.mActivity.startActivity(confirm);
                } catch (RuntimeException e) {
                    Log.w(TAG, e);
                }
                return;
            }
            if (status == PackageInstaller.STATUS_SUCCESS)
                return;
            Log.w(TAG, "installer: " + status + " " + message);
            context.getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit().remove(PREF_INSTALLING).apply();
            if (updater == null)
                return;
            updater.mAnswered = true;
            if (status == PackageInstaller.STATUS_FAILURE_ABORTED)
                updater.failed("The update was not confirmed. Your game is unchanged.");
            else
                updater.failed("Android did not install the update. Your game is unchanged.\n\n" + message);
        }
    }

    /** HyperOS says "aborted" too when it refuses the session itself, so the other way is always offered. */
    private void failed(String text) {
        mSession = -1;
        if (mActivity.isFinishing())
            return;
        AlertDialog.Builder builder = dialog("Not updated", text).setNegativeButton("Close", null);

        if (Build.VERSION.SDK_INT >= 24)
            builder.setPositiveButton("Open installer", new DialogInterface.OnClickListener() {
                @Override
                public void onClick(DialogInterface d, int which) {
                    openInstaller();
                }
            });
        mDialog = builder.show();
    }

    /* ---- */

    @SuppressWarnings("deprecation")
    private static PackageInfo installed(Context context) throws PackageManager.NameNotFoundException {
        return context.getPackageManager().getPackageInfo(context.getPackageName(), 0);
    }

    private static String megabytes(long size) {
        return String.format("%.1f", size / 1048576.0);
    }
}
