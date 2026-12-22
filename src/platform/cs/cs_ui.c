/* cs_ui.c - the Java dialogs and device UI the native side asked for
 * (WrapperUserDefined, CUtility): alert/exit dialogs, the loading spinner,
 * web view / URL / shortcuts, vibration-free notices.
 *
 * Dialogs use SDL message boxes. They block like the Android AlertDialog
 * blocked input; with cs_config.no_dialogs (headless runs) they are logged
 * and answered with the negative/dismiss button instead. */
#include "cs_internal.h"

#include <SDL.h>
#include <stdio.h>
#include <string.h>

#define TAG "cs_ui"

static int dialogs_enabled(void) { return !cs_get_config()->no_dialogs; }

/* Returns the id of the pressed button, or -1 (closed / no dialogs). */
static int message_box(const char *title, const char *message, const char *yes, const char *no)
{
    SDL_MessageBoxButtonData buttons[2];
    SDL_MessageBoxData box;
    int n = 0, pressed = -1;

    plat_log_info(TAG, "dialog \"%s\": %s", title ? title : "", message ? message : "");
    if (!dialogs_enabled()) return -1;
    if (no) {
        buttons[n].flags = SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT;
        buttons[n].buttonid = 0;
        buttons[n].text = no;
        n++;
    }
    buttons[n].flags = SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT | (no ? 0 : SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT);
    buttons[n].buttonid = 1;
    buttons[n].text = yes ? yes : "OK";
    n++;
    memset(&box, 0, sizeof box);
    box.flags = SDL_MESSAGEBOX_INFORMATION;
    box.window = SDL_GL_GetCurrentWindow();
    box.title = title ? title : "";
    box.message = message ? message : "";
    box.numbuttons = n;
    box.buttons = buttons;
    if (SDL_ShowMessageBox(&box, &pressed) != 0) return -1;
    return pressed;
}

/* WrapperUserDefined.AndroidPopupOpen(title, message, kind): kind 0 offered
 * "OK" = open the com2us redirect page, "Cancel" = dismiss; others just OK. */
void jAlertPopup(const char *title, const char *message, int kind)
{
    if (kind == 0) {
        if (message_box(title, message, "OK", "Cancel") == 1)
            jGotoURL("http://bridge.com2us.com/redirect/r.c2s?g=404");
    } else {
        message_box(title, message, "OK", NULL);
    }
}

/* WrapperUserDefined.alertPopup(byte[] title, byte[] message) */
void sns_alertPopup(const unsigned char *title, const char *message)
{
    message_box((const char *)title, message, "OK", NULL);
}

/* WrapperUserDefined.ExitPopup(title, message, "yes|no"): the positive
 * button calls nativeExitCB -> CS_knlExit. */
void jExitPopup(const char *title, const char *message, const char *buttons_pipe_separated)
{
    char yes[64] = "Yes", no[64] = "No";
    const char *bar = buttons_pipe_separated ? strchr(buttons_pipe_separated, '|') : NULL;

    if (bar) {
        snprintf(yes, sizeof yes, "%.*s", (int)(bar - buttons_pipe_separated), buttons_pipe_separated);
        snprintf(no, sizeof no, "%s", bar + 1);
    }
    if (message_box(title, message, yes, no) == 1)
        Java_com_com2us_wrapper_WrapperUserDefined_nativeExitCB();
}

/* CUtility.showDialogAndExit(reason): Protection's "cracked" exit. Never
 * reached on PC (no Protection); kept as a logged exit. */
void jShowDialogAndExit(intptr_t reason)
{
    plat_log_error(TAG, "showDialogAndExit(%d)", (int)reason);
    CS_knlExit(0);
}

/* Loading spinner (ActivityIndicator / ProgressDialog). The game draws its
 * own "please wait" states; on PC the overlay is only tracked. */
static int g_activityOpen;
static int g_loadDialogOpen;

void jOpenActivity(void) { g_activityOpen = 1; }
void jCloseActivity(void) { g_activityOpen = 0; }
void jShowLoadDialog(int show_cancel) { (void)show_cancel; g_loadDialogOpen = 1; }
void jDismissLoadDialog(void) { g_loadDialogOpen = 0; }

/* WrapperUserDefined.GotoURL */
void jGotoURL(const char *url)
{
    if (url == NULL || !*url) return;
    plat_log_info(TAG, "open URL %s", url);
    if (dialogs_enabled()) {
#if SDL_VERSION_ATLEAST(2, 0, 14)
        SDL_OpenURL(url);
#endif
    }
}

/* WrapperUserDefined.GotoPLUS(n): Korean T store cross-sell intents. */
void jGotoPLUS(intptr_t which) { plat_log_info(TAG, "GotoPLUS(%d): not available", (int)which); }
void jGotoMoreGame(void) { plat_log_info(TAG, "more games: not available"); }

/* CUtility.Shortcut(type, target): home-screen shortcut / market links. */
intptr_t jShortcut(unsigned type, const char *target)
{
    plat_log_info(TAG, "shortcut %u %s: not available", type, target ? target : "");
    return 0;
}

/* CUtility.makeWebView(url, w, h): an in-app browser; PC opens the system
 * browser and reports the view as closed on the next tick. */
static void webview_closed(void *arg)
{
    (void)arg;
    cs_webview_closed(0);
}

intptr_t jWebView(const char *url, intptr_t w, intptr_t h)
{
    (void)w; (void)h;
    jGotoURL(url);
    cs_defer(webview_closed, NULL);
    return 0;
}

void jRequestNotice(void) {}
