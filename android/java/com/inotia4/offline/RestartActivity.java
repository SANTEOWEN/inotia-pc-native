package com.inotia4.offline;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.os.Process;

/**
 * Runs in a process of its own: ends the game's process and starts the game again. The game keeps
 * its state in global variables, so it can run only once in a process, but Android may make a new
 * GameActivity in the same process (for example when the system's colors change).
 */
public class RestartActivity extends Activity {
    private static final String EXTRA_PID = "pid";

    static void restart(Activity game) {
        Intent intent = new Intent(game, RestartActivity.class);

        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK);
        intent.putExtra(EXTRA_PID, Process.myPid());
        game.startActivity(intent);
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        int pid = getIntent().getIntExtra(EXTRA_PID, 0);

        if (pid != 0 && pid != Process.myPid())
            Process.killProcess(pid);
        startActivity(new Intent(this, GameActivity.class)
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK));
        finish();
        Runtime.getRuntime().exit(0);
    }
}
