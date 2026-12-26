/* update.c - Android: the way from the settings to GameActivity.checkForUpdate, and the
 * way back for the mark on the title screen, and the
 * trial of a new libmain.so before it is installed (UpdateTest.java).
 *
 * In a folder of its own because it needs the jni.h of the NDK, not that of
 * src/platform/cs. */
#include "platform/platform.h"

#include <SDL.h>
#include <jni.h>

static char s_version[32];

const char *plat_android_version(void)
{
    if (s_version[0] == '\0') {
        JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
        jobject activity = (jobject)SDL_AndroidGetActivity();
        jclass type = (*env)->GetObjectClass(env, activity);
        jmethodID method = (*env)->GetMethodID(env, type, "versionName", "()Ljava/lang/String;");
        jstring text = (jstring)(*env)->CallObjectMethod(env, activity, method);
        const char *chars = (*env)->GetStringUTFChars(env, text, NULL);

        SDL_strlcpy(s_version, chars, sizeof s_version);
        (*env)->ReleaseStringUTFChars(env, text, chars);
        (*env)->DeleteLocalRef(env, text);
        (*env)->DeleteLocalRef(env, type);
        (*env)->DeleteLocalRef(env, activity);
    }
    return s_version;
}

void plat_android_check_update(void)
{
    JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
    jobject activity = (jobject)SDL_AndroidGetActivity();
    jclass type = (*env)->GetObjectClass(env, activity);
    jmethodID method = (*env)->GetMethodID(env, type, "checkForUpdate", "()V");

    (*env)->CallVoidMethod(env, activity, method);
    (*env)->DeleteLocalRef(env, type);
    (*env)->DeleteLocalRef(env, activity);
}

/* From Updater.look, on a thread of its own */
JNIEXPORT void JNICALL Java_com_inotia4_offline_Updater_nativeUpdateReady(JNIEnv *env, jclass type, jboolean ready)
{
    (void)env;
    (void)type;
    plat_set_update_ready(ready);
}

/* In the new library, in a process of its own. NULL when it works, else what is wrong. */
JNIEXPORT jstring JNICALL Java_com_inotia4_offline_UpdateTest_tryEngine(JNIEnv *env, jclass type, jstring data,
                                                                        jstring save)
{
    const char *data_dir = (*env)->GetStringUTFChars(env, data, NULL);
    const char *save_dir = (*env)->GetStringUTFChars(env, save, NULL);
    const int step = inotia_engine_test(data_dir, save_dir);
    char text[64];

    (void)type;
    (*env)->ReleaseStringUTFChars(env, data, data_dir);
    (*env)->ReleaseStringUTFChars(env, save, save_dir);
    if (step == 0) return NULL;
    SDL_snprintf(text, sizeof text, "the engine stops at step %d", step);
    return (*env)->NewStringUTF(env, text);
}
