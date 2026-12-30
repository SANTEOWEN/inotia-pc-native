# Updates of the Android app

The settings have a row "Update" under "About" (`uioption.c`, only on Android). It opens the dialogs of
`android/java/com/inotia4/offline/Updater.java`, which

1. asks the player to turn on the internet when there is none,
2. reads `latest.json` from the branch `updates` of this repository
   (`update_url` in `android/res/values/strings.xml`),
3. downloads the patch for the installed version and builds the new APK from it and the
   installed APK; both have a SHA-256 in `latest.json`,
4. checks the package name, the version and the signing key,
5. loads the new `libmain.so` in a process of its own and lets it read the game's data
   (`UpdateTest.java`, `inotia_engine_test` in `src/main.c`),
6. copies the folder `save` to `save-backup`,
7. gives the APK to Android, which asks the player to confirm.

If a step fails, nothing is installed.

## Building a version on Windows

1. Put the APK of the newest version and `offline.keystore` into the folder `releases`
   (Downloads works too). Neither may ever be on GitHub; git ignores both.
2. Double-click `build.bat`. The first time it downloads about 1.4 GB of compilers to
   `%LOCALAPPDATA%\inotia-build` and needs 9 GB of free space. Later builds only compile what changed.
3. It asks for the version name and what is new, makes the APK, the PC zip and the update in
   `releases`, and asks whether to send your commits and the update to GitHub.

`tools/build_release.py` does the work and runs on Linux as well. The game's data and icons come
from the APK of the version before, so it cannot change those.

The name of the game is the first line of `game-name.txt`. Change it there and build: the app, the
window of the PC version, its README and the names of the files follow. The package name
`com.inotia4.offline` and the keystore stay as they are, or phones would take it for another app
that has no saves.

## Publishing a version by hand

    VERSION_CODE=8 VERSION_NAME=1.7 android/build-apk.sh game.apk inotia4-1.7.apk
    android/make-update.py inotia4-1.7.apk FOLDER --notes "What is new" \
        --from inotia4-1.6.apk

Commit what is in FOLDER to the branch `updates` and push it.

- Every APK that was handed out has to be kept: a patch is made from exactly that file.
  Give all of them after `--from`, so that players who skipped a version can update too.
- 1.6 (code 7) is the first version with the button. Older ones need a new APK by hand.
- Always sign with the same keystore. Android refuses an update with another key.
- A patch holds our code and the files that changed. `make-update.py` refuses one that
  would hold data of the game, because the branch is public. The APK itself is never
  published.
- The test uses the new library with the Java classes of the installed version. A new
  version of SDL can change those, so try such an update from every older version.
- For a trial, build both APKs with `UPDATE_URL=http://127.0.0.1:8099/`, serve FOLDER with
  `python3 -m http.server 8099` and run `adb reverse tcp:8099 tcp:8099`.
