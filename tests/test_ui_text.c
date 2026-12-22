/*
 * Text layout of the UI (TEXTCTRL2, X_TEXTCTRL, UIPopupMsg with a text): needs fonts and so a
 * display (xvfb-run) like test_sgl_draw; skipped without the decoded assets. Draws the texts, so
 * --screenshot shows them.
 */
#include <stdio.h>
#include <string.h>

#include "game/core/mem.h"
#include "game/core/util.h"
#include "game/sgl/grp.h"
#include "game/sgl/grpx.h"
#include "game/sgl/sgl.h"
#include "game/ui/popup.h"
#include "game/ui/textctrl.h"
#include "game/ui/touch.h"
#include "game/ui/ui.h"
#include "platform/platform.h"
#include "platform/vfs.h"
#include "test_platform.h"

static int s_nFailed;
static int s_nOK;
static X_TEXTCTRL s_ctrl;
static const char s_szLong[] =
    "A village at the edge of the $Cdark forest$B asks for help.&NThe second paragraph is long "
    "enough to be wrapped twice at this width.";

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            s_nFailed++;                                                  \
        }                                                                 \
    } while (0)

/* ---- text ----------------------------------------------------------------- */

static int line_width(const TEXTCTRL2 *pCtrl, int nLine)
{
    const TEXTUNIT *pUnit;
    int nWidth = 0;
    int i;

    for (i = 0; i < pCtrl->units.nCount; i++) {
        pUnit = pCtrl->units.ppElem[i];
        if (pUnit->nLine == nLine)
            nWidth += pUnit->nWidth;
    }
    return nWidth;
}

static void test_textctrl2(void)
{
    static const char szText[] = "The quick brown fox jumps over the lazy dog again and again";
    TEXTCTRL2 ctrl;
    int nFull, i;

    nFull = GRPX_GetTextWidthWithFont(szText, (int)strlen(szText), 1);
    CHECK(nFull > 200);

    memset(&ctrl, 0, sizeof(ctrl));
    TEXTCTRL2_Set(&ctrl, szText, 200, 26 * 2 + 4, 4, 1, TEXTCTRL2_SCROLL, 0, 1);
    CHECK(ctrl.nLineCount > nFull / 200);
    CHECK(ctrl.nVisibleLines == 2);
    CHECK(ctrl.pLine != NULL && ctrl.pLine[0].nStart == 0);
    for (i = 0; i < ctrl.nLineCount; i++) {
        int nStart = ctrl.pLine[i].nStart;

        CHECK(line_width(&ctrl, i) <= 200);
        CHECK(i == 0 || szText[nStart - 1] == ' ' || szText[nStart] == ' '); /* between words */
    }
    TEXTCTRL2_MoveNextLine(&ctrl);
    CHECK(ctrl.nCurrentLine == 1);
    TEXTCTRL2_MovePrevLine(&ctrl);
    TEXTCTRL2_MovePrevLine(&ctrl);
    CHECK(ctrl.nCurrentLine == 0);
    TEXTCTRL2_Initialize(&ctrl);

    /* codes: new line, colour, page */
    TEXTCTRL2_Set(&ctrl, "one&Ntwo $Cred$B end", 400, 100, 0, 1, TEXTCTRL2_SCROLL, 0x1234, 1);
    CHECK(ctrl.nLineCount == 2);
    CHECK(ctrl.units.nCount == 4);
    if (ctrl.units.nCount == 4) {
        const TEXTUNIT *pOne = ctrl.units.ppElem[0];
        const TEXTUNIT *pRed = ctrl.units.ppElem[2];
        const TEXTUNIT *pEnd = ctrl.units.ppElem[3];

        CHECK(pOne->nLength == 3 && pOne->nLine == 0 && pOne->nColor == 0x1234);
        CHECK(pRed->nLength == 3 && pRed->nLine == 1);
        CHECK(pRed->nColor == TEXTCTRL2_GetColorFromCode('C'));
        CHECK(pEnd->nLine == 1 && pEnd->nColor == 0x1234);
    }
    TEXTCTRL2_Initialize(&ctrl);
    TEXTCTRL2_Set(&ctrl, "one&Ptwo", 400, 100, 0, 1, TEXTCTRL2_PAGE, 0, 1);
    CHECK(ctrl.nPageCount == 2 && ctrl.pPage[1] == 1);
    TEXTCTRL2_MoveNextPage(&ctrl);
    CHECK(ctrl.nCurrentPage == 1 && ctrl.nCurrentLine == 1);
    TEXTCTRL2_Initialize(&ctrl);
}

static void test_x_textctrl(void)
{
    int i;

    X_TEXTCTRL_InitTextControl(&s_ctrl);
    X_TEXTCTRL_SetTextControl(&s_ctrl, s_szLong, 400, GRPX_ALIGN_LEFT, 1, 0xffffffff);
    CHECK(s_ctrl.bUsed && s_ctrl.pImage != NULL);
    CHECK(s_ctrl.nLineCount >= 4 && s_ctrl.nHeight >= s_ctrl.nLineCount * 20);
    CHECK(s_ctrl.nSpanCount >= 1);
    for (i = 0; i < s_ctrl.nSpanCount; i++) {
        /* a wrapped span reaches up to a character over the edge, as in the original */
        CHECK(s_ctrl.aSpan[i].nX >= 0 && s_ctrl.aSpan[i].nX + s_ctrl.aSpan[i].nW <= 400 + 24);
        CHECK(s_ctrl.aSpan[i].nColor == X_TEXTCTRL_GetColorFromCode('C'));
    }
}

static void on_ok(intptr_t nParam)
{
    s_nOK += (int)nParam;
}

static void test_popup(void)
{
    ControlObject *pOK;
    TOUCHPOINT point = { 0, 0, 0 };
    UIRECT rect;

    UIPopupMsg_Init();
    UIPopupMsg_CreateOK("Saved.", UTIL_TEXT_COPY, UIPOPUPMSG_BANNER, on_ok, 5);
    CHECK(UIPopupMsg_bOn && UIPopupMsg_TextCtrl.nLineCount == 1);
    rect = ControlObject_GetAbsoluteRect(UIPopupMsg_GetMainControl());
    CHECK(rect.nX == 0 && rect.nW == SGL_GetScreenWidth());
    CHECK(rect.nH == UIPopupMsg_GetTextHeight() + 150);
    pOK = UIPopupMsg_GetOKButtonControl();
    rect = ControlObject_GetAbsoluteRect(pOK);
    point.nX = rect.nX + 10;
    point.nY = rect.nY + 10;
    UIPopupMsg_Event(CONTROL_INPUT_PRESS, (intptr_t)&point, 0);
    UIPopupMsg_Event(CONTROL_INPUT_RELEASE, (intptr_t)&point, 0);
    CHECK(s_nOK == 5 && !UIPopupMsg_bOn && UIPopupMsg_pText == NULL);
    CHECK(UIPopupMsg_TextCtrl.pImage == NULL);
}

static int Test_Init(void *user)
{
    int w, h;

    (void)user;
    plat_get_logical_size(&w, &h);
    test_platform_init(w, h);
    MEM_Create();
    SGL_grpInitialize(NULL, NULL, NULL);
    if (!GRP_Initialize())
        return -1;
    GRPX_CreateFont();
    TouchHandle_Create();
    InputLayer_Create();
    test_textctrl2();
    test_x_textctrl();
    test_popup();
    return 0;
}

static void Test_Update(void *user, double dt)
{
    (void)user;
    (void)dt;
    GRP_Clear(24, 32, 64);
    SGL_FrameBufferToScreen();
    GRPX_DrawRect(100, 60, 400, s_ctrl.nHeight, (int)0xff808080);
    X_TEXTCTRL_DrawTextControl(&s_ctrl, 100, 60);
    UI_DrawStringInWidthWithFont("One line, centred", 100, 300, 400, 1, 0, 2, 0xff00ffff);
    UI_DrawHDotLine(100, 340, 400, (int)0xff00ff00);
    SGL_Flush();
}

int main(int argc, char **argv)
{
    plat_config cfg;
    plat_app app = { 0 };
    char path[1024];
    FILE *f;
    int nResult;

    plat_config_defaults(&cfg);
    if (plat_parse_args(&cfg, argc, argv) != 0)
        return 2;
    snprintf(path, sizeof(path), "%s/UI_003.png", cfg.data_dir);
    f = fopen(path, "rb");
    if (f == NULL) {
        printf("skipped: %s not found\n", path);
        return 77;
    }
    fclose(f);
    if (cfg.max_frames == 0)
        cfg.max_frames = 3;
    app.title = "test_ui_text";
    app.init = Test_Init;
    app.update = Test_Update;
    nResult = plat_run(&app, &cfg);
    if (nResult == 0 && s_nFailed == 0)
        printf("ui_text: all checks passed\n");
    return nResult != 0 ? nResult : s_nFailed != 0;
}
