# Inotia 4 — Android platform layer map (for the native PC port)

Scope: every way `libgame.so` (arm64-v8a, 2.9 MB, **not stripped**: 8,600 dynamic symbols, 6,278 exported
functions) depends on Android, and what replaces each dependency on PC (SDL2 + desktop OpenGL 1.x
fixed function, no emulation).

Sources used:
- `libgame.so` imports (`nm -D -u`), exports, and an aarch64 disassembly. A script resolved, for each function,
  the strings it references (adrp/add pairs) and the JNI function-table slots it calls (`ldr xN,[env,#off]; blr xN`).
- Java decompiled with jadx 1.5.1 from `classes.dex` and `classes2.dex` (`/tmp/work/jadx/sources`).
- Raw tables in `/tmp/work`: `jnimap.tsv` (native function → JNI method strings), `xref.tsv` (method names
  found in both the .so and Java), `funcs.json` (per-function strings, calls and JNI slots), `dis.txt` (full disassembly).

The companion file **`docs/jni-calls.tsv`** lists every native→Java call (251 rows): native caller, Java class,
method, signature, JNI operations used, and the PC replacement.

---

## 0. TL;DR for the port

1. **The game already has a clean HAL.** All game code calls a WIPI-style C API: `CS_knl*` (kernel, timers, memory,
   crypto), `CS_grp*` (graphics), `CS_fs*` (files), `CS_mda*` (sound), `CS_net*` (sockets/http), `CS_uic*` (text input),
   `CS_hlp*` (helpers/app-properties), `CS_hub*`/`CS_ActiveUser*`/`CS_IapV4*`/`CS_Mercury*` (com2us/Hive SDK).
   Only the **214 `j*`/`ju*`/`jnet*` helper functions** and the **64 `Java_*` exports** touch JNI. Reimplement
   that layer (`j*` helpers plus the CS_* functions that wrap Java) in C++ against SDL2, then compile the game code above it.
2. **Rendering is plain GLES 1.1 fixed-function with 16.16 fixed-point calls.** No EGL calls in the .so (Java's GLSurfaceView owns the context). 56 GL entry points; all map to
   desktop GL 1.3+ (fixed→float conversion). Two items are not trivial: **`GL_FIXED` vertex/texcoord/color arrays** (19 of the 21 call sites whose type resolves to a constant)
   need float conversion at draw time, and **`GL_OES_compressed_paletted_texture` (PALETTE8_* formats)** is not supported on desktop GL, so expand
   those textures to RGBA in software.
3. **Assets** are in the APK under `assets/common/game_res/` (+ optional `<lang>/game_res`, `<lang>_r<COUNTRY>/game_res`)
   with a **`.jpg` suffix appended to every file** so aapt stores them uncompressed. Native reads them with raw
   `open()/lseek()/mmap()` on the APK at an offset it gets from Java (`AssetFileDescriptor`). PC: extract them to a directory, strip `.jpg`,
   and resolve paths in `File::GetFullPathName`.
4. **Sound** is Java `MediaPlayer` (streaming BGM) + `SoundPool` (SE). All files are **Ogg Vorbis** (`SOUND/BGM/BGMxx`,
   `SOUND/SE/*`). FMOD is not used: `nativeUseFmod` returns 0, and there are no FMOD imports.
5. **Text is rendered by Java** (`android.graphics.Canvas`, `Typeface.SERIF`) into an `int[]` ARGB buffer that native
   pins with `GetIntArrayElements` and uploads as an alpha texture. PC: FreeType or stb_truetype with a CJK-capable font.
6. **Offline blockers (details in §10):** the main menu **quits the game** if the Hive ActiveUser/DID step fails.
   `ActiveUserCallback(1)` leads to the `GET_USER_DID_FAIL` popup, and its OK button calls `C2S_HubGameExit` → `CS_knlExit`. Gem spending
   (revive, stat/skill reset, mixing with gems, mercenary slots, quest clear) goes through `C2S_HubBeginWithFlow` →
   TCP game server `inotia4.com2us.net`, so the gem ledger is server-authoritative. Hercules anti-tamper is **Java-only** (androidx-startup
   initializer); the native `nativeHerculesInit` is an empty `ret`. The native `Protection` class (root/speed-hack/memory-hack checks
   using `system()`/`popen("date +%s")`/`kill`) runs in `nativeStartClet`/`nativeResumeClet` and has to be removed.

---

## 1. Process / library facts

| Item | Finding |
|---|---|
| Libraries | `libgame.so` (game + wrapper), `libHercules.so` (Hive anti-cheat, loaded **only from Java** by `com.hive.hercules.HerculesInitializer` / `com.com2us.security.Hercules`). |
| NEEDED | `libGLESv1_CM`, `libdl`, `liblog`, `libc`, `libm`. No `libandroid` (so no AAssetManager or ANativeWindow), no `libEGL`, no `libOpenSLES`. |
| Load | `MainActivity.<clinit>`: `System.loadLibrary("game")`. `JNI_OnLoad` → `user_JNI_OnLoad` stores the `JavaVM*`. Every `j*` helper uses `jGetEnv()`. |
| Symbol binding | Internal calls go through the **PLT** (for example `bl CS_knlEncryptDataEx@plt`), so every CS_* function is preemptible. When cross-checking decompiled code this makes call graphs exact. |
| libc-only Android API | `__system_property_get` (only `ro.arch`/`exynos9810` in the libunwind workaround; harmless), `__android_log_print`, `android_set_abort_message`. |
| Threads | `pthread_*` used by `Protection` (speed-hack thread, exit thread), `MMappedFile`/`ResourceManager` mutexes, and the NM_ network layer. |
| C++ runtime | libc++ (`std::__ndk1`) statically linked, `cJSON` + `jansson` (`json_*`), libpng (`png_*`), and an LZMA decoder (`LZMA_Compression_Decode`). All portable. |

### Native configuration block
`Java_..._CWrapperData_nativeInitialize(timezoneOffset)` calls `getWrapperData()`, which fills a static config struct, and then
`jSetDataFromNative(...)` → `CWrapperData.setDataFromNative(String assetFolder, String assetSuffix, int rendererType,
int colorFormat, bool selfTexCache, bool useSGL, bool fullStretch, int viewportAlign, int defW, int defH,
String encoding, String marketArmId, bool keepScreenOn, int brightness, int volumeStyle, bool terminateIfCracked, int revision)`.
Values seen in `getWrapperData`/`nativeInitialize`:
- asset suffix `".jpg"`
- text encoding `"UTF-8"`
- defined original size appears to be **480×320** (shorts at struct+40/+42); the Ghidra pass should confirm this
- the revision is parsed from a digit string with `atoi` and has to match the Java constant 3401 (`CWrapperData.isVersionValid()`)

The renderer type is read through `jWD_GetRendererType()`. `nativeStart` branches on 0 (`RenderCoreInitialize`, the "pact" GL
wrapper), 2 (`CS_grpBegin`) and 5 (`pactViewport`). The port only needs the one actually used; Ghidra should confirm which.
All `jWD_Get*` functions are plain getters of that struct, so on PC they become constants.

---

## 2. Startup sequence (Android) and the PC equivalent

Android order (Java `CWrapperActivity` + `CWrapperKernel` state machine; the native calls are in **bold**):

1. `MainActivity.<clinit>` → `loadLibrary("game")` → `JNI_OnLoad`.
2. `CWrapper.<clinit>` → **`CWrapper.nativeSetClass()`** → `user_setClass()` registers a name→init-function hash map.
   Each wrapper Java object (`CWrapperData`, `CEventHandler`, `CFont`, `CSoundManager`, `CHttpManager`,
   `CTextInput`, `CUserInput`, `CUtility`, `CSensor`, `CGameManager`, `CFunctionTaskRunner`, `WrapperUserDefined`) calls
   **`CWrapper.nativeInitialize(className)`** in its constructor. Native looks up the class name and runs e.g. `jFontInitialize`,
   `jSoundManagerInitialize`, `jHttpManagerInitialize`, `jGameManagerInitialize`, `jUtilityInitialize`. These cache `NewGlobalRef(this)` + `jmethodID`s.
   `nativeFinalize(className)` runs the matching `j*Finalize`.
3. `CWrapperData` singleton → **`CWrapperData.nativeInitialize(tzOffset)`** (config struct + `setDataFromNative`; see §1).
4. `CWrapperActivity.onCreate`:
   - creates `CCustomGLSurfaceView` and `CFunctionTaskRunner` (→ `CFunction.initialize`, `CResource.initialize`: AssetManager,
     language folder list `<lang>_r<CC>/game_res`, `<lang>/game_res`, `common/game_res`)
   - `setContentView(R.layout.main)`
   - polls until the layout has a size, then `initialize()`:
     - `CCommonAPI.initialize` → **`CCommonAPI.nativeInitialize`** (FindClass CCommonAPI, global ref)
     - `createSingletonInstance()`: `CEventHandler` (→ **`nativeEventHandlerInitialize(ByteBuffer mgr, ByteBuffer queue, 8, 256)`**),
       `CGameManager` (EGL config RGBA8888/16-bit depth or RGB565, `CRenderer`, `RENDERMODE_WHEN_DIRTY`, `initializeDisplay` → **`nativeSetScreenSize`**),
       `CWrapperTimer`, `CSensor` (→ **`nativeSensorInitialize(float[])`**), `CUserInput`, `CTextInput`,
       `CSGLFont(2048,2048)` or `CFont(512,256)` (→ **`nativeFontInitialize(int[] pixels, w, h, scale)`**), `CSoundManager`,
       `CHttpManager`, `CUtility` (loads the encrypted SharedPreferences "AppProperty")
     - version check, then `processExternalModules` (Flurry reflection + ARM DRM reflection; both classes are absent, so both are no-ops)
     - `unlockStartClet("INITIALIZE_WRAPPER")`
5. `MainActivity.onCreate` (after super):
   - `HiveActivity.onCreate`
   - `new ActiveUser` (→ `jniInitialize`)
   - `new Mercury` (→ `nativeMercuryInitialize`)
   - `HubBridge.hubInitializeJNI` (→ **`callCSHubInitialize`**: GetJavaVM + global ref of HubBridge)
   - `new InAppV4` (→ `jniInAppV4Initialize`)
   - `setPlayGamesAuth()`. This **locks start** (`lockStartCletForModule("GOOGLE_PLAY_GAMES_AUTH")`) until Play Games sign-in
     succeeds **or fails**, so it does not block offline.
   - `new WrapperUserDefined`
6. GL surface created → `CRenderer.onSurfaceCreated` → after 500 ms on the GL thread → **`CWrapperKernel.nativeStart()`**:
   `TM_Initialize`, `__android_init` (texture store), `RenderCoreInitialize(origW, origH)` (GL state, one texture,
   `glLoadMatrixf`), `InitializeApp(...)` (`CS_grpInitialize`, `ResourceManager`, `LocaleInformation`, `ApplicationVersion`),
   `CS_grpBegin`/`pactViewport`, FindClass CWrapperKernel, `CS_knlSetVersion`.
   - `onSurfaceChanged(w,h)` → **`nativeReapplyScreenSize(w,h)`** → `SGL_ReapplyScreenSize`
   - `GLSurfaceView.onSizeChanged` → **`nativeOnScreenSizeChanged`** (grpEnd/grpBegin/`pactViewport`)
7. Once every start lock is released (`INITIALIZE_WRAPPER`, `GOOGLE_PLAY_GAMES_AUTH`): **`nativeStartClet()`**:
   - `Protection` init, speed-hack thread, memory-hack and root checks → `jShowDialogAndExit` if `terminateIfCracked`
   - `startClet()`: `CS_ActiveUserSetLogged`, `CS_SetModuleOrientation`, `jSetOriginalSize`, `OriginalDisplay_ConfigInfo`,
     `SGL_grpInitialize`, `MEM_Create`, `UTIL_GetUDID`, `APPINFO_Initialize` (reads `envinfo.dat`), `GMAELOADER_LanguageSetting`,
     `IMGSYS_LoadTitleImg`, `CS_knlDefTimer(...)`
   - `DelegateCall_startClet`: popup/UI init, `STATE_Set(init)`, **`CS_knlSetTimer(mainTimer, 10 ms, 0)`**, `HubSave_ProcessInitialize`
8. `APPLICATION_STARTED` → `CWrapperTimer` thread starts (§3) and the touch listener is attached.
9. Game states: `STATE_ProcessInit` (preload/install/load; sub-state 2 calls `CS_ActiveUserSetServerId` + **`CS_ActiveUserStartEx(LIVE_SERVER)`**
   + `OpenActivity` spinner, then moves on) → Logo (`Default.png`) → Grade → Title → MainMenu.
   The Hive callbacks run asynchronously (§10).

**PC startup:**
1. `SDL_Init`, then create the window and GL context (compatibility, 1.3+).
2. Fill the config struct with constants and set the screen sizes (`nativeSetScreenSize` equivalent: original 480×320?, display = drawable size, device = window size).
3. `nativeStart` body (without FindClass).
4. Font, sound and text-input init.
5. `nativeStartClet` body **without** `Protection`.
6. Enter the main loop.

No start locks are needed.

---

## 3. Frame loop

Android:
- `CWrapperTimer` thread: `while(state != EXIT) { queueEventForcedly(() -> { CWrapperKernel.onProcess(); sync.stop(); }); sync.join(); }`.
  It runs back to back with no sleep and executes one **`nativeProcess()`** at a time on the GL thread.
- `nativeProcess()` = `jProcessEvent()` (drain the input ring, §4) + `TM_Run()`. `TM_Run` fires expired `CS_knlSetTimer`
  timers using `CS_knlCurrentTime` (gettimeofday ms). The main game timer is **10 ms**; game logic and drawing happen in its callback.
- Present: the game draws with GL, then `SGL_grpFlushLcd`/`SGL_Flush_Android_GL11` → **`jRequestRender`** → `CGameManager.requestRender()`
  → `GLSurfaceView.requestRender()`. `CRenderer.onDrawFrame` is **empty**, so the effect is just `eglSwapBuffers` on the GL thread.
  Frame rate is bounded by vsync. `MainActivity.pinDisplayTo60Hz` forces 60 Hz.
- Pause/resume: `onPause` → `nativePauseClet` (→ `pauseClet` → `ProcessPause`) → `nativePause` (empty). `onResume` → `nativeCheckQueueEvent`
  handshake (native calls static `CWrapperKernel.confirmQueueEvent()`), then `nativeResume` (empty) → `nativeResumeClet` (Protection
  re-check + `resumeClet`: BGM restore, `SGL_Androidresume`, timers). A lost GL context → `nativeSurfaceRecreated`
  (`RendercoreFinalize`/`RenderCoreInitialize` + `__android_rebindAll` reuploads every texture from `textureStore`).
- Exit: `CS_knlExit` → `jOnExitApplication` → `CWrapperKernel.onExitApplication()` → timer EXIT → `nativeDestroyClet`
  (`destroyClet`: Hub uninit, sound stop, `GAME_Destory`, …) → `nativeDestroy` (`NM_close_all`, `TM_Uninitialize`, `CS_grpEnd`,
  `RendercoreFinalize`, removes a temp file in the user dir).

PC loop:
```
while (running) {
  pump SDL events -> push into the same event queue (or call handleCletEvent_Wrapper directly)
  jProcessEvent();  TM_Run();           // == nativeProcess
  if (renderRequested) { SDL_GL_SwapWindow(win); renderRequested = false; }   // jRequestRender sets the flag
  else SDL_Delay(1);                                                           // avoid spinning; vsync paces the rest
}
```
- Focus loss/minimize → `pauseClet`; restore → `resumeClet`.
- SDL_QUIT → same path as `CS_knlExit`.
- No surface-recreation path is needed (`__android_rebindAll` is unused on PC).

---

## 4. Input

Java → native transport: a **shared ring buffer in two direct ByteBuffers**.
- `mgr` (16 bytes, little-endian): write index (long), read index (long).
- `queue` (2048 bytes = 256 × 8 bytes, **big-endian**, the Java default). Each record is `s16 type, s16 p1, s16 p2, u8 p3, u8 p4`.

`jProcessEvent` locks a mutex, reads the records (`rev16` byte-swap), and dispatches `handleCletEvent_Wrapper(type,p1,p2,p3,p4)`
(or `_CS`/`_MV` depending on `jWD_GetEventType`). All of these end in `handleCletEvent`. `nativeRemoveAll` clears the ring.

| type | meaning | p1 | p2 | p3 | p4 | Android source |
|---|---|---|---|---|---|---|
| 1 | touch press | x | y | pointer id + 1 | pointer count | `CTouchListener` ACTION_DOWN/POINTER_DOWN |
| 2 | touch drag | x | y | id + 1 | count | ACTION_MOVE (every pointer) |
| 3 | touch release | x | y | id + 1 | count | ACTION_UP/POINTER_UP; also a synthetic release when a finger leaves the game rect |
| 4096 | key press | Android keycode | -1 | -1 | -1 | `CWrapperActivity.onKeyDown` (volume keys excluded; **BACK = 4** is forwarded) |
| 4097 | key release | keycode | -1 | | | `onKeyUp` |
| 256 | gamepad axis | axis id (0 LX, 1 LY, 11 RX, 14 RY, 15 HAT_X, 16 HAT_Y, 17 LTRIGGER, 18 RTRIGGER) | value × 1000 | -1 | -1 | `onGenericMotionEvent` |

Touch coordinates are converted by Java **before** queueing: `CFunction.convertDisplaytoOriginal()` maps display pixels to the game's original
coordinate space. Touches outside the viewport rect are dropped.

PC mapping:
- Left mouse button → touch id 1 (press/drag/release), coordinates scaled from window space to original space.
- `SDL_FINGER*` → multi-touch.
- Keyboard: Esc/Backspace → 4 (BACK), arrows → 19/20/21/22 (DPAD), Enter/Space → 23/66, plus any keys the game binds
  (`KEYSET_HasCodeImpl`, `KEY_*`; take the exact list from Ghidra).
- `SDL_GameController`: buttons → Android `KEYCODE_BUTTON_*` (A=96, B=97, X=99, Y=100, L1=102, R1=103, START=108, SELECT=109), axes → type 256.

Back button on the main menu → `jExitPopup` (Java yes/no dialog) → `WrapperUserDefined.nativeExitCB` → `CS_knlExit`.
PC: `SDL_ShowMessageBox` yes/no (or the in-game popup), then the exit path.

Other input-like sources:
- `CSensor` accelerometer → `nativeSensorInitialize(float[3])`. Native keeps the pinned array and reads it at any time. PC: static zeros.
- Text entry, `CTextInput` (Android EditText overlay; 35 property getters/setters `juic*`; result `CTextInput.nativeCallback(id, event)`) and
  `CUserInput` (`createUserInput(type[, initial bytes])`, result `CUserInput.nativeCallback(byte[] utf8)`). PC: `SDL_StartTextInput`
  with an overlay rectangle at the requested frame, collect UTF-8, and call the same native callbacks when the user finishes.
  These callbacks call function pointers registered through `CS_uicSetCallback`.

---

## 5. Display / screen size

- Java computes the letterboxed viewport (`CGameManager.initializeDisplay`: defined original W/H, `isFullStretch`, alignment
  none/top/center/bottom) and calls `nativeSetScreenSize(origW, origH, dispW, dispH, devW, devH)`. Native reads these back through
  `jWD_GetOriginal*`/`GetDisplay*`/`GetDevice*`.
- `CGameManager.setDisplay(x,y,w,h)` is called by native (`jSetDisplay`) to move the GL view inside the device layout.
- Safe-area insets: `nativeSetSafeInsets(l,t,r,b)` → `SGL_SetSafeInsets`. PC: all zeros.
- SGL keeps a "world" vs "UI" coordinate system (`SGL_UiToWorld*`, `SGL_GetWorldUsed*`, `SGL_SetLetterboxBarWhite`), so the PC window can be any
  size. On `SDL_WINDOWEVENT_SIZE_CHANGED` recompute the viewport and call the `nativeReapplyScreenSize` body (`SGL_ReapplyScreenSize`).
- The colour buffer is RGBA8888 or RGB565 with a 16-bit depth buffer and no stencil (the EGL chooser). PC: RGBA8, depth 16 or 24.

---

## 6. Graphics: OpenGL ES 1.1 → desktop GL

The .so calls GL directly. The wrapper layers are `pact*` (78 functions, a GL-state wrapper), `SGL_*` (2D sprite/text engine),
`CSOGL_grp*`/`CSFB_grp*`/`CS_grp*` (WIPI graphics API on top of SGL), and `textureStore`/`__android_*` (texture cache for context loss).
No EGL, no GLES2, no extensions queried by name (no `glGetString`).

Desktop notes:
- Use a **compatibility** profile (or a 2.1 context). On Windows, `glActiveTexture`/`glClientActiveTexture`/`glCompressedTexImage2D`
  are GL 1.3 entry points; load them with `SDL_GL_GetProcAddress` (or glad).
- GLfixed is 16.16: `f = x / 65536.0f`.
- **Do not scale enum-valued parameters** passed through `*x` calls. `glTexEnvx(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE)` and
  `glTexParameterx(..., GL_TEXTURE_MIN_FILTER, GL_LINEAR)` pass the enum unchanged; only numeric params (colors, sizes, matrices) are scaled.

| GLES1 function (call sites) | Desktop GL mapping |
|---|---|
| glActiveTexture (17), glClientActiveTexture (15) | same (GL 1.3 entry point) |
| glAlphaFunc (9) | same (ES ref is GLclampf) |
| glBindTexture (50), glGenTextures (19), glDeleteTextures (24) | same |
| glBlendFunc (31), glDepthMask (10), glStencilMask (3), glScissor (6), glViewport (11), glShadeModel (7) | same |
| glClear (9), glClearColor (3), glFinish (2), glGetError (2), glIsEnabled (2), glGetIntegerv (8) | same |
| glClearColorx (5) | glClearColor(x/65536…) |
| glColor4x (31) | glColor4f(x/65536…) |
| glColorPointer (6), glVertexPointer (9), glTexCoordPointer (12), glNormalPointer (2) | **`GL_FIXED` (0x140C) arrays are used everywhere.** of the 21 call sites whose `type` argument resolves to a constant, 19 pass `type=GL_FIXED`: `_Z13SGL_InitStatev`, `SGL_grpResume`, `SGL_DrawTexturePart[Ex]`, `pactDrawArrays/Elements`, `InnerProcessMultiTextureMixAlphaMap`. Only `RenderCoreInitialize` uses GL_FLOAT. Desktop GL has no GL_FIXED vertex type, so the shim must record (size, type, stride, ptr) per array and, at `glDrawArrays/glDrawElements`, convert the referenced vertices (first..first+count, or max index) to a float scratch buffer (x/65536; GL_FIXED colors → float 0..1). Alternatively patch the SGL vertex builders to emit floats directly. |
| glDrawArrays (31), glDrawElements (5) | same (indices GL_UNSIGNED_SHORT/BYTE) |
| glEnable (44), glDisable (81), glEnableClientState (15), glDisableClientState (9) | same |
| glMatrixMode (21), glLoadIdentity (19), glPushMatrix (9), glPopMatrix (9), glLoadMatrixf (2) | same |
| glLoadMatrixx (2), glMultMatrixx (10) | convert 16 fixed → float, glLoadMatrixf/glMultMatrixf |
| glOrthox (10), glFrustumx (2) | glOrtho/glFrustum with doubles = x/65536 |
| glRotatex (9), glScalex (9), glTranslatex (13) | glRotatef/glScalef/glTranslatef |
| glGetFixedv (15) | glGetFloatv then × 65536 (used for matrix read-back in `pactGetScreenCoord`, `SGL_Context_GLfixed::Translate/Rotate`) |
| glGetPointerv (2) | same |
| glLightxv (7) | glLightfv with converted values (position/direction/colour all scale) |
| glLineWidthx (2), glPointSizex (2) | glLineWidth/glPointSize(x/65536) |
| glTexEnvf (7) | same |
| glTexEnvx (65) | glTexEnvi for enum pnames (MODE, COMBINE_*, SRC*, OPERAND*); glTexEnvf(x/65536) only for RGB_SCALE/ALPHA_SCALE |
| glTexEnvxv (5) | GL_TEXTURE_ENV_COLOR → glTexEnvfv(x/65536). Used by multi-texture combine (`InnerMultiTextureSubtract/Multiply`): GL_COMBINE is GL 1.3 core |
| glTexParameteri (41), glTexParameterf (5) | same |
| glTexParameterx (25) | glTexParameteri (enum values, no scaling) |
| glTexImage2D (19), glTexSubImage2D (21) | same. Formats GL_RGBA/RGB/ALPHA/LUMINANCE with UNSIGNED_BYTE / UNSIGNED_SHORT_4_4_4_4 / 5_6_5 / 5_5_5_1 all exist on desktop |
| **glCompressedTexImage2D (6)** | **Not supported on desktop.** Called from `__android_create`, `textureStore::create/update/rebindAll` with `GL_PALETTE8_RGBA8_OES` 0x8B96, `PALETTE8_R5_G6_B5_OES` 0x8B97, `PALETTE8_RGBA4_OES` 0x8B98, `PALETTE8_RGB5_A1_OES` 0x8B99. Expand palette + indices to RGBA8 (or to the matching packed type) and call glTexImage2D. This is the game's 8-bit indexed sprite format. |
| glCopyTexImage2D (2), glCopyTexSubImage2D (2) | same (`pactCopyTex*`, offscreen/"SaveLCD" effects) |

Context-loss handling (`textureStore`, `__android_rebindAll`, `nativeSurfaceRecreated`) can be dropped on PC.

---

## 7. Assets and files

### 7.1 Read-only game data (APK assets)
- Layout in the APK: `assets/common/game_res/<name>.jpg` (736 entries, all **Stored**). Types: 445 `*.dat`, 105 `*.png`, 1 `*.fnt`,
  and `SOUND/BGM/BGM01..13`, `SOUND/SE/*` (Ogg Vorbis; no extension before `.jpg`). Only `common` is shipped; the lookup also tries
  `<lang>_r<COUNTRY>/game_res` and `<lang>/game_res` first.
- Native open path: `File::Open` → `File::GetFullPathName(name)`, which tries in order:
  1. `getUserDir()+pkg+"/"+name` (downloaded/override files, format `"%s%s/%s"`)
  2. `/sdcard/Android/data/<pkg>/files/resources/<lang>_r<CC>/<assetFolder>/<name>`, then `.../<lang>/...`, then `.../common/...` (a `stat()` on each)
  3. `CS_fsGetFileDescriptor` → `jGetFileDescriptorFromAsset` → Java `CResource.getFileDescriptorFromAsset(name, int[2])`. That returns the APK's
     `FileDescriptor` plus `[startOffset, length]` of `<langFolder>/<name>.jpg`. Native `dup()`s the fd, reads the `descriptor` int field, and builds
     the pseudo-path **`"@<offset>|<length>|<apkPath>"`** (`jGetApkFilePath`). `ParseOffsetAndLengthAndPath` decodes it, then
     `open()` + `lseek(offset)`, or `MMappedFile` → `mmap`. It then calls `closeFileDescriptor(name)`.
- `CS_knlGetResource(id)` → `ResourceManager::FindInformation` → `MMappedFile::Open` + `PackageDecoder::Decode` (LZMA-compressed package
  entries inside the `.dat` files). Pure C++, portable as is.
- **PC:**
  - Extract `assets/` once (a tool/script, from the user's own APK) to `data/`, stripping the trailing `.jpg`.
  - `GetFullPathName` = first existing of `data/<lang>_r<CC>/game_res/<name>`, `data/<lang>/game_res/<name>`, `data/common/game_res/<name>`, else the user-dir override.
  - `MMappedFile` → `mmap` (POSIX) / `CreateFileMapping` (Windows), or read the whole file into memory.
  - The Android XML resources the game reads at runtime have to be extracted too (see 7.4).

### 7.2 Writable files (saves etc.)
`CS_fsOpen/IsExist/MkDir/List/Remove/Rename/RmDir/...` all build `jGetUserDir() + jGetPackageName() + "/" + name`.
`getUserDir()` returns `filesDir` up to the package name, i.e. `/data/user/0/`, so files live directly under
`/data/user/0/com.com2us.inotia4.normal.freefull.google.global.android.common/`. Plain POSIX `open/read/write/lseek/fsync/stat/mkdir/opendir`.
`CS_fsTotalSpace/Available` use `statfs`.

Files written by the game:
- `<folder>/save%d.dat` (+ `.tmp`, `.bak`, `.bak%d` rotation). `<folder>` = `HubSave_GetFolderName()` = hex MD5 (`CC_MD5` → Java
  `CCommonAPI.generateHash(...,"MD5")`) of the save key. Legacy `save%d.dat` / `thpcheckslot%d.dat` in the root are migrated
  (`HubSave_MigrateLegacySlot`).
- Save content is encrypted with `ENCRYPT_Process2` (native, key = `HubSave_GetKey()`).
- `envinfo.dat` (`APPINFO_Save/Load`, also ENCRYPT_Process2; holds the local key from `APPINFO_EnsureKey` = MD5 of time + program id).
- `Com2usProtection.sav` (`Protection::load/save`, `CS_knlEncryptData` with the Com2uS UDID). Not needed on PC.
- Tutorial files (`Tutorialdatasave/load`), merge/backup files (`SAVE_Merge*`, `SAVE_v119*`).

**PC:** base dir = `SDL_GetPrefPath("Com2uS", "Inotia4")`. Keep the relative layout so Android save folders can be copied over.

### 7.3 Key/value "AppProperty" store
`CS_hlpGet/Set/RemoveAppProperty` → `jGet/Set/RemoveAppProperty` → `CUtility.get/set/removeAppProperty(byte[] key[, byte[] value])`.
On Android this is SharedPreferences `"AppProperty"` with keys `"APv3" + Base64(AES(key))` and values `Base64(AES(value))`. The AES key is
derived from **ANDROID_ID** (`Crypto.GetKey`).
- Keys seen: `Hub2uniqueUserId`, `Hub2uniqueDeviceId`, `Hub2sessionKey`, `guestuid`, `candidateUid`, `DID`, plus the save key read by `HubSave_LoadKey`.
- The special key `APPLICATIONID` returns the package name.
- **PC:** a plain JSON/INI file in the pref path (no encryption needed).
- **To import Android saves you need the `HubSave` key**, which lives in this encrypted store (or in `envinfo.dat`). Decrypting the prefs needs the device's ANDROID_ID.

### 7.4 Android resources read at runtime (localized strings)
`GetCharStringFromPlist(file, key, lang)` → `jGetStringFromXmlEx` → `WrapperUserDefined.GetStringFromXmlEx(file, key, index)`. That parses
**`res/xml/<file>.xml`**, a plist-like `<key>…</key><array><string>…</string>…` structure where index = language.
Files present: `res/xml/config.xml`, `hubjoin.xml`, `clause.xml`, `hive.xml`. These are compiled binary AXML in the APK, so decode
them at build time (apktool/axmldec) and ship them as text. Implement a tiny parser with the same semantics: index i, falling back to 0.
Used for every popup string (e.g. `config` / `GET_USER_DID_FAIL`, `HUB_LOGIN_INFO`, `FORCE_CLIENT_UPDATE`, `CHECK_MAINTENANCE`, `RETRY_LATER`).

---

## 8. Fonts / text rendering

- Java side:
  - `CSGLFont` (2048×2048 ARGB bitmap, used when `useSGL` or renderer type 3) or `CFont` (512×256).
  - Paint: anti-aliased, white, `Typeface.create(Typeface.SERIF, style & ~4)`.
  - Style bits: 1 = bold, 2 = italic, 4 = underline.
  - Text bytes are decoded with the configured encoding (UTF-8).
- Native side:
  - `jFontInitialize` caches `getStringWidth([BII)I`, `drawText([BII[I)I`, `getStringWidthHeightInRect([BIIII[I)I` and `drawTextInRect([BIIIII)I`.
  - `nativeFontInitialize(int[] buf, w, h, scale)` pins `buf` (`GetIntArrayElements` + global ref) and returns the pointer through `jGetPixelBufferPointer`.

| native | Java | semantics |
|---|---|---|
| `jGetStringWidth(text,size,style)` | `getStringWidth` | `Paint.measureText + 1` |
| `jDrawText/jDrawTextEx(text,size,style,int[] startIdx)` | `drawText` | draws one line at baseline y = size into the bitmap, copies `width × (size*1.3)` pixels into `buf` **with stride = string width**, returns the width. The `[I` variant handles chunks wider than the bitmap: `startIdx` in/out, -1 when done |
| `jGetStringWidthHeightInRect(text,size,style,rectW,wrapMode,int[2] out)` | `getStringWidthHeightInRect` | word-wrap measure (Latin words stay whole, CJK breaks anywhere) |
| `jDrawTextInRect(text,size,style,align(0 L,1 C,2 R),rectW,wrapMode)` | `drawTextInRect` | word-wrapped draw into `buf` with stride `rectW` |

Native consumers: `SGL_RenderFontToAlphaImage[InRect[Ex]]`, `__utilDrawString`, `SGL_grpDrawString*`, and a string-image cache
(`SGL_grpCreateStringImageInRectWithCache`). They take the alpha channel from `buf`.

**PC:** implement those four functions with FreeType (or stb_truetype) writing ARGB (white, alpha = coverage) into the same buffer
layout. Ship a font covering Latin, Hangul, Kana and Han (e.g. Noto Serif CJK / Noto Sans CJK, since the game ships ko/ja/zh-Hans/zh-Hant/de/fr/en strings).
Port the line-breaking rules from `CSGLFont.findWordBreak/isLatin`.
`SGL_CreateFontWithFaceName`/`SGL_GetFontFamilyNames` exist natively too, plus an image font `i_imgfont.dat` / `.fnt` (bitmap glyph data, already portable).

---

## 9. Sound

- Native API `CS_mda*`:
  - `SOUNDSYSTEM_Create` builds `"SOUND/SE/%s"` / `"SOUND/BGM/%s"` → `CS_mdaSoundCreate(name, isStreaming)` → `jSoundCreate` → `CSoundManager.soundCreate(String, boolean)`.
  - `CSoundManager.soundCreate` resolves `<langFolder>/<name>.jpg` in assets (or the sdcard path) and creates `CMediaPlayer` (streaming, BGM) or `CSoundPool` (SE). It returns an int id.
- Calls:

  | native | Java |
  |---|---|
  | `soundPrepare(id)` | prepare the sound |
  | `soundPlay(id, loop)` | MediaPlayer `setLooping` / SoundPool loop -1 |
  | `soundPause` / `soundResume` / `soundStop` / `soundDestroy` | pause / resume / stop / destroy |
  | `soundSetVolume(id, 0..100)` / `soundGetVolume` | per-sound volume |
  | `setVolume(vol, streaming)` / `getVolume(streaming)` | global volume per class (stream vs. SE) |
  | `getCurrentPlaying(streaming)` | currently playing id |
  | `stopAll(streaming)` / `stopCurrent(streaming)` | stop sounds of one class |
- `CS_mdaClip*` + `CS_mdaPlay` (`SOUNDPLAYER_*`, legacy "Yamaha_MA2" MMF clip path) and `CS_mdaClipPutDataByFile` (reads via CS_fs). The `CS_mdaPlay`/`CS_mdaClipCreate` bodies are trivial on Android (empty stubs).
- Vibration: `CS_mdaVibrator` → `jStartVibrate(ms)`/`jStopVibrate` → `CFunction.startVibrate`. PC: no-op or `SDL_GameControllerRumble`.
- FMOD: **not used** (`nativeUseFmod` returns 0, no FMOD symbols). `WrapperUserDefined.copyFmodAsset/getMediaPath` are dead code.
- **PC:**
  - One SDL audio device with a software mixer: decode SE fully with `stb_vorbis_decode_memory` and stream BGM with `stb_vorbis_open_*`.
  - Implement handles with loop, pause/resume and 0..100 volume, with separate stream/SE master volumes.
  - The original Android behaviour is one BGM (MediaPlayer) and SoundPool SEs with 1 priority/stream each; match roughly (allow ~16 concurrent SEs).

---

## 10. Network, login, IAP, ads: what must be stubbed, and offline blockers

### 10.1 Transports used by native
- **Raw TCP** to the game server **`inotia4.com2us.net`** (`Network_Connect` → `CS_netConnect`/`CS_netSocket`/`CS_netSocketConnectByAddr`; NM_* uses
  `socket/connect/select/sendto/recvfrom/getaddrinfo` directly). Binary protocol (`NW_*`, `Network_SendData` with a `CC_MD5` signature,
  `Network_NextInterrup` state machine). It carries gem balance (`C2S_HubSetGemValue`), purchase confirmation (`NetworkStore_*`), item delivery, and
  guest-UID migration/transfer.
- **HTTPS via Java** `CWrapperHttp`/`CHttpManager` (`jnetHttp*`, callbacks `nativeConnectCB/nativeConnectingCB/nativeIsExistConnectingCB`) to
  **`https://api-inotia4.qpyou.cn/cli_gateway.php`**, `HttpConnectPage`: `version_check`, `health_check`, `savedata_exist/download/upload/delete`
  (cloud save), maintenance info.
- **Hive / Peppermint** (`HubBridge` static methods, see `jni-calls.tsv`). Async results come back as
  `HubBridge.hubCallbackWithJSON(json, cbPtr, userData)` → native calls `cbPtr(utf8json, userData)`. Requests: `auth`, `guestAcquireUid`,
  `guestBind`, `asyncRequest("device/registered" | "guest/create" | "guest/auth" | "user/me" | "savedata/download" | ...)`, `logout`, `userDelete`,
  `showDialog("home")`, ...
- **ActiveUser** (Hive device registration, DID, age range, terms, notices). Callback pointers are passed as `long`. For example
  `jniActiveUserNotifier(ptr, state)` compiles to `mov w0,w3; br x2`, i.e. `((void(*)(int))ptr)(state)`. Age range, notices and permissions
  callbacks pass `strdup`'d JSON strings.
- **InAppV4** (Hive IAP v4): `marketConnect/getProductInfo/purchase/restore/transactionFinish/...` with callbacks `csMarketListCB`,
  `csGetProductInfoCB`, `csPurchaseCB`, `csRestoreCB`, `csTransactionFinishCB`, ...
- **Mercury** (cross-promo banners/review popup), **Offerwall**, **Push**, **Flurry** (`WrapperStatistics` class is absent from the APK, so these calls are already no-ops),
  **Google Play Games** achievements (`UnlockAchievement`/`IncrementAchievement`/`ShowAchievements`). `IsGooglePlaySignedIn`/`ShowLeaderboard`/
  `SubmitLeaderboardScore`/`ShowAllLeaderboards` are looked up natively but **don't exist in this APK's Java**.

### 10.2 The login flow as it runs
```
STATE_ProcessInit(sub 2) -> CS_ActiveUserSetServerId; CS_ActiveUserStartEx(LIVE_SERVER); OpenActivity(spinner)
   Java ActiveUser.start -> ... -> jniActiveUserNotifier(ptr, 0=DID ok | 1=DID fail)
ActiveUserCallback(state):
   0 -> OpenActivity; C2S_HubInit (CS_hubInitializeEx(pkg)); C2S_HubMigrationStart; CS_ActiveUserGetAgeRange(Inotia_AgeRangeCB)
        Inotia_AgeRangeCB -> C2S_HubAutoLogin (asyncRequest "device/registered" -> hubCallbackRegisteredDevice -> CS_hubAuth
                              -> hubCallbackAuth: stores uid/did/sessionkey app-properties, HubSave_ProcessLogin (moves/renames
                              save folder to the account key), HttpConnectPage(version_check) -> maintenance / force-update popups)
                           -> C2S_HubInitMercury; Inotia_IapV4MarketConnect
   1 -> SetHubFirstLoginState(2)
STATE_ProcessMainMenu: if HubFirstLoginState==2 && !Inotia_IsAgeRangeBlocked():
        UIPopupMsg_CreateOK(GetCharStringFromPlist("config","GET_USER_DID_FAIL"), onOK = C2S_HubGameExit)  // -> CS_knlExit
```

### 10.3 Offline-play blockers and where they are

| # | Blocker | Location | PC fix |
|---|---|---|---|
| B1 | **DID failure kills the game at the main menu.** With no network, ActiveUser reports state 1, then the `GET_USER_DID_FAIL` popup's OK handler is `C2S_HubGameExit` → `CS_knlExit`. | `ActiveUserCallback` (0x17fdbc), `STATE_ProcessMainMenu` (0x20b394; GOT slot 0x2c5db0 = `C2S_HubGameExit`) | `CS_ActiveUserStartEx` stub calls the registered notifier with **0**; `CS_ActiveUserGetDID` returns a persistent fake DID. |
| B2 | Hub login chain expects JSON callbacks (`device/registered`, `auth`, `guest/*`, `user/me`). Without them `Hub2uniqueUserId` etc. stay empty, the spinner (`OpenActivity`) may never close, and menu items that require `isAuthUser()` change. | `C2S_HubAutoLogin`, `hubCallbackRegisteredDevice`, `hubCallbackAuth`, `hubCallbackGuestAuth`, `STATE_EnterMainMenu` (`isAuthUser`) | A local fake Hub. Every `CS_hub*`/`asyncRequest` immediately invokes `cb(json, ud)` with `{"error_code":0, "uid":"<local>", "did":"<local>", "sessionkey":"offline", "is_registered":1, "is_auth":1, "is_verified":1}`-style payloads. Exact field sets per callback are listed in each `hubCallback*` string table. Alternatively bypass `C2S_Hub*` entirely and mark the user as a guest. `CloseActivity` must be reached. |
| B3 | `hubCallbackAuth` → `HttpConnectPage(version_check)` against `cli_gateway.php`. Failures lead to `PopupRetryLater` / `PopupMaintenance` / `PopupForceUpdate`. | `HttpConnectPage`, `HttpProcessMaintenance`, `Popup*` | HTTP stub returns a canned "OK, current version" JSON, or skip the call in the fake-Hub path. |
| B4 | **Gem economy is server-side.** Gem-gated actions call `C2S_HubBeginWithFlow` → `Network_Connect` to `inotia4.com2us.net` and get the balance from server packets (`C2S_HubSetGemValue` in `Network_NextInterrup`). The callers: `UIMercenary_ButtonListExe`, `UIMix_ButtonMixingGemExe`, `UIPlay_CallInAppShopProc`, `UIQuestMenu_ButtonClearExe`, `UISkill_ButtonSkillPointResetExe`, `CharacterInfo_ButtonStatResetExe`, `Wipeout_ButtonReviveExe`, `Wipeout_ButtonSpecialReviveExe`, `InAppV4MarketListCB`. | `C2S_HubBeginWithFlow`, `Network_*`, `NetworkStore_*` | Core questing/combat does not need these. Choose: (a) disable these buttons offline, or (b) implement a local gem ledger that answers `NetworkStore_*` requests locally (a game-design decision for the project owner). |
| B5 | IAP (Hive IAPv4) | `CS_IapV4*`, `Inotia_Buy_*`, `InApp_*`, `NetworkStore_*` | Stub `marketConnect` → callback with error/empty market list. The store shows "unavailable". |
| B6 | Cloud save `savedata/*` | `C2SHubSaveDataCheckExistFromServer`, `hubGameData*Callback`, `GameDataUpLoad/Download_Confirm*` | Stub to "no server data". Local saves (`save%d.dat`) work without it. |
| B7 | **Native anti-tamper `Protection`**: root check (`system()` writing `temp` + looking for `.su`), memory-hack check (`system()` + decrypted signature list), speed-hack thread (`popen("date +%s")` vs `CS_knlCurrentTime`), downloading a hack-app list over HTTP from an encrypted URL (`Protection::NetConnectCB`), `threadExitApplication` → `kill(getpid())`. All end in `jShowDialogAndExit`. | `nativeStartClet`, `nativeResumeClet`, `nativePauseClet`, `nativeDestroyClet`, `CS_hlpIsCracked`, `_ZN10Protection*` | Leave `Protection` out of the PC build (call `startClet/resumeClet/...` directly). `jWD_GetIsTerminateIfCracked()` → false. |
| B8 | Hercules (Hive anti-cheat, `libHercules.so`) | Java only: `com.hive.hercules.HerculesInitializer` (androidx-startup), `com.com2us.security.Hercules`. Native `MainActivity.nativeHerculesInit` is a bare `ret`; `CS_SetUseHercules` has no callers. | Nothing to do: don't port it. |
| B9 | Play Games sign-in start lock | `MainActivity.setPlayGamesAuth` (Java) | Not a blocker (unlocks on failure too). No PC equivalent needed. |
| B10 | Age-range gate | `Inotia_IsAgeRangeBlocked`, `CS_ActiveUserGetAgeRange` | Age-range stub callback returns an adult/unrestricted JSON so it is not blocked. |

### 10.4 Recommended PC stubs (offline success)
- `CS_ActiveUser*`:
  - `StartEx` → notifier(0)
  - `GetAgeRange[Ex]` → notifier(unrestricted JSON)
  - `GetDID` → local id
  - `ShowTerms`/`UserAgree` → agree callback
  - `UpdateNotice*` → "no notice"
  - setters → no-op
- `CS_hub*` → immediate JSON success callbacks (fake guest account). `CS_hubShowDialog` → no-op.
- `CS_IapV4*` → error callbacks ("market unavailable"); `GetSelectedMarket` → 0; `GetAccountUuid` → "".
- `CS_Mercury*`, `Offerwall`, `Push`, `jFlurry*`, achievements/leaderboards → no-op / return 0 / false.
- `jnetHttp*`: return failure codes, except the canned `version_check` (B3) if the fake-Hub path still calls it.
- `CS_net*` sockets: return failure (no connection). The callers show "network error" popups only in the gem/IAP flows (B4/B5).

---

## 11. Remaining native→Java helpers (device info, UI, misc.)

All are listed in `jni-calls.tsv`. Suggested PC behaviour:

| Native helper | Java | PC replacement |
|---|---|---|
| `jGetPackageName`, `_Z18jGetAppPackageNamePc` | `CFunction.getPackageName`, `WrapperUserDefined.GetPackageName` | constant `com.com2us.inotia4.normal.freefull.google.global.android.common` (keep it: it's part of save paths and hashes) |
| `jGetUserDir`, `jGetApkFilePath`, `jgetMediaPath` | CFunction / WUD | pref path, assets dir |
| `jGetLanguage`, `jGetCountry`, `jGetInitialLanguage/Country` | CFunction | `SDL_GetPreferredLocales` (or a config option); defaults "en"/"US" |
| `jGetDeviceId`, `jGetPhoneNumber`, `jGetMIN`, `jGetMacAddress`, `jGetNonModifiedMacAddress`, `jGetCom2usUDID`, `_Z12jGetSerialNoPc` | CFunction / CCommonAPI / WUD | stable fake values (native defaults: `NULLERROR`, `01000000000`, `1000000000`, `00:00:00:00:00:00`). **Keep them stable**: the UDID feeds `Protection` and some hashes. |
| `jGetDeviceModel`, `jGetSystemVersion`, `C2S_System_GetSystemProperty` (MODEL, SYSTEMVERSION, PHONEMODEL, …) | CFunction | "PC", OS version string |
| `jGetActiveNetwork`, `jGetActiveAirplaneMode`, `jGetRoaming`, `jIsActiveUsim` | CCommonAPI / CFunction | report "no network"; then `C2S_HubMain` shows its own popup instead of trying |
| `jGenerateHash` (MD5 via `CC_MD5`), `jGetCC_MD5`, `jGetSHA256Hash` | CCommonAPI.generateHash / WUD | implement MD5/SHA-256 in C (hex lower-case, `%02x`) |
| `jGetAppProperty` / `jSetAppProperty` / `jRemoveAppProperty` | CUtility | KV file (§7.3) |
| `jGetStringFromXml[Ex]` | WUD | text plist parser (§7.4) |
| `jOpenActivity`/`jCloseActivity`, `jShowLoadDialog`/`jDismissLoadDialog` | WUD ActivityIndicator/ProgressDialog | draw a spinner overlay or no-op |
| `_Z11jAlertPopupPcS_i` (`AndroidPopupOpen`), `_Z14sns_alertPopupPhS_` (`alertPopup`), `jExitPopup`, `jShowDialogAndExit` | WUD / CUtility | `SDL_ShowMessageBox` |
| `jWebView` (`makeWebView`), `jGotoURL`, `jGotoPLUS`, `jShortcut` | CUtility / WUD | `SDL_OpenURL` or no-op |
| `jMemory_*` (7 functions), `jGetNativeAvailableMemory` | WUD / CFunction | constants (e.g. 512 MB) |
| `jIsGooglePlayGamesPC` | WUD | false |
| `jStartVibrate`/`jStopVibrate` | CFunction | no-op / rumble |
| `jSetDisplay`, `jRequestRender` | CGameManager | viewport, swap flag |
| `jOnExitApplication` | CWrapperKernel.onExitApplication | quit main loop |
| `nativeCheckQueueEvent` → `confirmQueueEvent` | CWrapperKernel | not needed |
| `jCloseFileDescriptor[All]`, `jGetFileDescriptorFromAsset` | CResource | not needed (direct file IO) |

---

## 12. Java→native entry points (all 64 `Java_*` exports)

| Export | Purpose | PC |
|---|---|---|
| `CWrapper.nativeSetClass/nativeInitialize/nativeFinalize` | registry of wrapper modules → `j*Initialize/Finalize` | call the inits directly |
| `CWrapperData.nativeInitialize/nativeSetScreenSize/nativeFinalize` | config + screen sizes | §1, §5 |
| `CWrapperKernel.nativeStart/StartClet/Process/Pause/PauseClet/Resume/ResumeClet/DestroyClet/Destroy/SurfaceRecreated/OnScreenSizeChanged/ReapplyScreenSize/SetSafeInsets/CheckQueueEvent` | lifecycle + loop | §2, §3 (drop Protection) |
| `CEventHandler.nativeEventHandlerInitialize/nativeRemoveAll` | input ring | §4 |
| `CFont.nativeFontInitialize` | pins the text pixel buffer | §8 |
| `CSensor.nativeSensorInitialize` | pins the accelerometer float[3] | zeros |
| `CCommonAPI.nativeInitialize/nativeUninitialize` | class ref | none |
| `CTextInput.nativeCallback(int,int)`, `CUserInput.nativeCallback(byte[])` | text-entry results | §4 |
| `CWrapperHttp.nativeConnectCB/ConnectingCB/IsExistConnectingCB` | HTTP progress/result into `NM_http_*` | stub / libcurl |
| `CUtility.nativeWebviewCB(int)` | WebView closed | call after the browser opens |
| `WrapperUserDefined.nativeExitCB` | exit confirmed → `CS_knlExit` | §4 |
| `MainActivity.nativeHerculesInit` (empty), `nativeUseFmod` (returns 0) | none | drop |
| `HubBridge.callCSHubInitialize`, `hubCallbackWithJSON` | Hive bridge | fake Hub (§10.4) |
| `ActiveUser.jni*Notifier` (11), `jniInitialize/Uninitialize` | ActiveUser callbacks | fake ActiveUser |
| `InAppV4.cs*CB` (9), `jniInAppV4Initialize` | IAP callbacks | IAP stub |
| `Mercury.native*`, `jniRequest*Notifier` (5) | promo callbacks | no-op |

---

## 13. Build-time asset pipeline (needed by the port)
1. Extract `assets/**` from the user's APK into `data/`, stripping the `.jpg` suffix (`common/game_res/...`).
2. Decode `res/xml/{config,hubjoin,clause,hive}.xml` from binary AXML to text for §7.4.
3. Provide a TTF/OTF with CJK coverage for §8.
4. (Optional) A save importer: needs the Android `AppProperty` prefs plus ANDROID_ID, or `envinfo.dat`, to recover the HubSave key.

## 14. Open items for the Ghidra pass
- Confirm the renderer type and the 480×320 defined size in `getWrapperData` (struct offsets +24…+130).
- GL_FIXED vertex arrays are confirmed (see §6). Decide between a draw-time conversion shim and rewriting the SGL vertex builders to floats.
- Key-code table used by `handleCletEvent` / `KEYSET_*` (which Android keycodes the game recognises).
- Exact JSON fields each `hubCallback*` requires for the fake-Hub success path (string tables are in `/tmp/work/funcs.json`).
- `ENCRYPT_Process2` and `HubSave_LoadKey`/`APPINFO_EnsureKey`: confirm that a purely local key works for a fresh offline install (it appears to: `APPINFO_EnsureKey` generates one from time + program id when none is stored).
