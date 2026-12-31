/* weaponfx.c - see weaponfx.h. Drawn first with Codixel (MIT, Copyright (c) 2026 mankidev,
 * github.com/mankidev/codixel); its colours and cloud are in weaponfxart.c. */
#include "weaponfx.h"

#include <math.h>
#include <string.h>

#define PI       3.14159265f
#define FAR_AWAY 255
#define COLOR(r, g, b) ((unsigned)(r) << 16 | (unsigned)(g) << 8 | (unsigned)(b))

static uint8_t  s_aNear[WEAPONFX_MAX * WEAPONFX_MAX];   /* square of the distance to the weapon */
static uint16_t s_aPlaceX[WEAPONFX_MAX * WEAPONFX_MAX]; /* the covered pixels */
static uint16_t s_aPlaceY[WEAPONFX_MAX * WEAPONFX_MAX];
static int      s_nPlaces;
static int      s_nLeft, s_nTop, s_nRight, s_nBottom; /* what an effect can reach, right and bottom excluded */

/* ---- tables ---- */

int WEAPONFX_FindItem(int nItemID, int *pPiece)
{
    int nLow = 0, nHigh = WEAPONFXART_nItems - 1;

    while (nLow <= nHigh) {
        const int nMid = (nLow + nHigh) / 2;
        const WEAPONFXITEM *pItem = &WEAPONFXART_aItem[nMid];

        if (pItem->nItemID == nItemID) {
            if (pPiece != NULL)
                *pPiece = pItem->nPiece;
            return pItem->nEffect;
        }
        if (pItem->nItemID < nItemID)
            nLow = nMid + 1;
        else
            nHigh = nMid - 1;
    }
    return WEAPONFX_NONE;
}

int WEAPONFX_FromOption(int nOptionID)
{
    static const uint8_t s_aEffect[] = {WEAPONFX_FIRE, WEAPONFX_WIND, WEAPONFX_FREEZE, WEAPONFX_DIVINE, WEAPONFX_DARKNESS,
                                        WEAPONFX_POISON};

    return nOptionID >= 17 && nOptionID <= 22 ? s_aEffect[nOptionID - 17] : WEAPONFX_NONE;
}

/* ---- colours ---- */

static unsigned fx_Color(int nEffect, int nStep)
{
    const uint8_t *p = WEAPONFXART_aColor[nEffect][nStep];

    return COLOR(p[0], p[1], p[2]);
}

static void fx_Tint(const WEAPONFX_VIEW *v, int x, int y, unsigned nColor, float fPart)
{
    uint16_t *p;
    int r, g, b, a;

    if (x < 0 || y < 0 || x >= v->nW || y >= v->nH)
        return;
    a = fPart >= 1 ? 256 : fPart <= 0 ? 0 : (int)(fPart * 256);
    p = &v->pLine[y * v->nStride + x];
    r = *p >> 11 << 3;
    g = (*p >> 5 & 0x3f) << 2;
    b = (*p & 0x1f) << 3;
    r += (((int)(nColor >> 16) - r) * a) >> 8;
    g += (((int)(nColor >> 8 & 0xff) - g) * a) >> 8;
    b += (((int)(nColor & 0xff) - b) * a) >> 8;
    *p = (uint16_t)(r >> 3 << 11 | g >> 2 << 5 | b >> 3);
}

static void fx_Dot(const WEAPONFX_VIEW *v, float x, float y, unsigned nColor, float fPart)
{
    fx_Tint(v, (int)floorf(x + .5f), (int)floorf(y + .5f), nColor, fPart);
}

static int fx_Is(const WEAPONFX_VIEW *v, int x, int y)
{
    return x >= 0 && y >= 0 && x < v->nW && y < v->nH && v->pCover[y * v->nW + x];
}

/* ---- noise ---- */

static float fx_Cloud(float x, float y)
{
    const int u = (int)floorf(x * WEAPONFXART_UNIT) & (WEAPONFXART_CLOUD - 1);
    const int w = (int)floorf(y * WEAPONFXART_UNIT) & (WEAPONFXART_CLOUD - 1);

    return (float)WEAPONFXART_aCloud[w * WEAPONFXART_CLOUD + u] / 255;
}

static unsigned fx_Random(unsigned n)
{
    n = (n ^ n >> 16) * 0x45d9f3bu;
    n = (n ^ n >> 16) * 0x45d9f3bu;
    return n ^ n >> 16;
}

static float fx_Part(unsigned n) { return (float)(fx_Random(n) & 0xffff) / 65536; }

/* The step of n that f (0..1) is in; two steps mix only in a thin strip */
static int fx_Step(float f, int n, int x, int y)
{
    static const uint8_t s_aBayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    const float t = (f < 0 ? 0 : f > .999f ? .999f : f) * (float)(n - 1);
    const int k = (int)t;
    const float s = (t - (float)k - .5f) / .35f + .5f;

    return k + (s > ((float)s_aBayer[(y & 3) * 4 + (x & 3)] + .5f) / 16);
}

/* ---- where the weapon is ---- */

static int fx_Cut(uint8_t *pShape, int nW, int nH, float hx, float hy, float tx, float ty, float fStart, int bBow)
{
    const float dx = tx - hx, dy = ty - hy, fLength2 = dx * dx + dy * dy;
    int n = 0;

    for (int y = 0; y < nH; y++) {
        for (int x = 0; x < nW; x++) {
            uint8_t *p = &pShape[y * nW + x];
            float s = 1;

            if (*p == 0)
                continue;
            if (fLength2 > 0) {
                s = (((float)x - hx) * dx + ((float)y - hy) * dy) / fLength2;
                if (bBow)
                    s = fabsf(s - .5f) * 2;
            }
            *p = s > fStart && !(bBow && *p == 2);
            n += *p;
        }
    }
    return n;
}

int WEAPONFX_Mark(uint8_t *pShape, int nW, int nH, int nMidX, int nMidY, int nKind, int nSprite, int nTurn, int bFlipX, int bFlipY)
{
    static const WEAPONFXENDS s_None;
    const WEAPONFXENDS *e = nSprite < WEAPONFXART_VIEWS ? &WEAPONFXART_aEnds[nKind][nSprite] : &s_None;
    const float a = (float)nTurn * PI / 18, c = cosf(a), s = sinf(a);
    float p[4] = {e->nHandX / 2.f, e->nHandY / 2.f, e->nTipX / 2.f, e->nTipY / 2.f};

    for (int i = 0; i < 4; i += 2) {
        const float x = bFlipX ? -p[i] : p[i], y = bFlipY ? -p[i + 1] : p[i + 1];

        p[i] = (float)nMidX + x * c - y * s;
        p[i + 1] = (float)nMidY + x * s + y * c;
    }
    return fx_Cut(pShape, nW, nH, p[0], p[1], p[2], p[3], WEAPONFXART_aStart[nKind] / 100.f, nKind == WEAPONKIND_BOW);
}

int WEAPONFX_MarkIcon(uint8_t *pShape, int nW, int nH, int nIconX, int nIconY, int nIconW, int nIconH, int nKind)
{
    const float x0 = (float)nIconX, y0 = (float)nIconY, x1 = x0 + (float)nIconW - 1, y1 = y0 + (float)nIconH - 1;
    const float fStart = WEAPONFXART_aIconStart[nKind] / 100.f;

    switch (nKind) {
    case WEAPONKIND_ORB:
    case WEAPONKIND_XBOW:
        return fx_Cut(pShape, nW, nH, 0, 0, 0, 0, 0, 0);
    case WEAPONKIND_STAFF:
        return fx_Cut(pShape, nW, nH, x0, y1, x1, y0, fStart, 0);
    case WEAPONKIND_BOW:
        return fx_Cut(pShape, nW, nH, x1, y0, x0, y1, fStart, 1);
    default:
        return fx_Cut(pShape, nW, nH, x1, y1, x0, y0, fStart, 0);
    }
}

static void fx_Collect(const WEAPONFX_VIEW *v)
{
    s_nPlaces = 0;
    s_nLeft = v->nW;
    s_nTop = v->nH;
    s_nRight = s_nBottom = 0;
    for (int y = 0; y < v->nH; y++) {
        for (int x = 0; x < v->nW; x++) {
            if (v->pCover[y * v->nW + x]) {
                s_aPlaceX[s_nPlaces] = (uint16_t)x;
                s_aPlaceY[s_nPlaces++] = (uint16_t)y;
                s_nLeft = x < s_nLeft ? x : s_nLeft;
                s_nRight = x > s_nRight ? x : s_nRight;
                s_nTop = y < s_nTop ? y : s_nTop;
                s_nBottom = y;
            }
        }
    }
    s_nLeft = s_nLeft > WEAPONFX_REACH ? s_nLeft - WEAPONFX_REACH : 0;
    s_nTop = s_nTop > WEAPONFX_REACH ? s_nTop - WEAPONFX_REACH : 0;
    s_nRight = s_nRight + WEAPONFX_REACH + 1 < v->nW ? s_nRight + WEAPONFX_REACH + 1 : v->nW;
    s_nBottom = s_nBottom + WEAPONFX_REACH + 1 < v->nH ? s_nBottom + WEAPONFX_REACH + 1 : v->nH;
}

static void fx_Measure(const WEAPONFX_VIEW *v, int nReach)
{
    memset(s_aNear, FAR_AWAY, (size_t)(v->nW * v->nH));
    for (int k = 0; k < s_nPlaces; k++) {
        const int x = s_aPlaceX[k], y = s_aPlaceY[k];

        if (fx_Is(v, x - 1, y) && fx_Is(v, x + 1, y) && fx_Is(v, x, y - 1) && fx_Is(v, x, y + 1)) {
            s_aNear[y * v->nW + x] = 0;
            continue; /* the edge alone decides how far the rest is */
        }
        for (int j = -nReach; j <= nReach; j++) {
            for (int i = -nReach; i <= nReach; i++) {
                const int d = i * i + j * j;

                if (x + i >= 0 && y + j >= 0 && x + i < v->nW && y + j < v->nH && d < s_aNear[(y + j) * v->nW + x + i])
                    s_aNear[(y + j) * v->nW + x + i] = (uint8_t)d;
            }
        }
    }
}

/* ---- parts of the effects ---- */

/* Up to three flat rings around the weapon that breathe. nThird 0: none */
static void fx_Halo(const WEAPONFX_VIEW *v, int nTick, int bStrong, unsigned nFirst, unsigned nSecond, unsigned nThird, float fPower)
{
    const float fPulse = sinf((float)nTick * PI / 12) * .5f + .5f;

    for (int y = s_nTop; y < s_nBottom; y++) {
        for (int x = s_nLeft; x < s_nRight; x++) {
            const int d = s_aNear[y * v->nW + x];

            if (d <= 1)
                fx_Tint(v, x, y, nFirst, ((bStrong ? .6f : .34f) + fPulse * .2f) * fPower);
            else if (d <= 4)
                fx_Tint(v, x, y, nSecond, ((bStrong ? .36f : .16f) + fPulse * .14f) * fPower);
            else if (d <= 9 && nThird != 0 && (x + y) % 2)
                fx_Tint(v, x, y, nThird, (.14f + fPulse * .16f) * fPower);
        }
    }
}

typedef struct STREAM { /* flames, fumes, smoke or cold air that leaves the weapon */
    int      nHeight;
    int      nDirection; /* 1: goes up, -1: sinks */
    float    fNear, fRough, fCalm, fCut, fGain;
    float    fX, fY, fSpeed, fSway;
    int      nSteps;
    unsigned aColor[5];
    float    aPart[5];
} STREAM;

static void fx_Stream(const WEAPONFX_VIEW *v, int nTick, const STREAM *s, float fPower)
{
    const float t = (float)nTick * 1.4f;

    for (int y = s_nTop; y < s_nBottom; y++) {
        const float fSway = (fx_Cloud((float)y * .2f, t * .4f) - .5f) * s->fSway;

        for (int x = s_nLeft; x < s_nRight; x++) {
            int d = 0;
            float f, k;

            while (d <= s->nHeight && !fx_Is(v, x + (int)floorf(fSway * (float)d + .5f), y + d * s->nDirection))
                d++;
            if (d > s->nHeight)
                continue;
            f = 1 - (float)d / (float)(s->nHeight + 1);
            k = f * s->fNear + (fx_Cloud((float)x * s->fX, (float)y * s->fY + t * s->fSpeed) - .5f) * s->fRough * (s->fCalm + (1 - f) * (1 - s->fCalm));
            if (k > s->fCut) {
                const int q = fx_Step((k - s->fCut) * s->fGain, s->nSteps, x, y);

                fx_Tint(v, x, y, s->aColor[q], s->aPart[q] * fPower);
            }
        }
    }
}

typedef struct MOTE {
    float x, y, fPhase;
    int   nAge;
} MOTE;

/* Mote k of those that start on the weapon and live nLife ticks. 0: this one rests now */
static int fx_Mote(int k, int nTick, int nLife, int nRest, MOTE *p)
{
    const int nSpan = nLife + nRest;
    const int nTime = nTick + (int)(fx_Random((unsigned)k * 77 + 5) % (unsigned)nSpan);
    const unsigned nSeed = (unsigned)(nTime / nSpan) * 131 + (unsigned)k * 17;
    int n;

    p->nAge = nTime % nSpan;
    if (p->nAge >= nLife || s_nPlaces == 0)
        return 0;
    n = (int)(fx_Random(nSeed) % (unsigned)s_nPlaces);
    p->x = s_aPlaceX[n];
    p->y = s_aPlaceY[n];
    p->fPhase = fx_Part(nSeed + 1) * 6;
    return 1;
}

/* A glint that opens and closes at one place, then at another */
static void fx_Shine(const WEAPONFX_VIEW *v, int nTick, unsigned nNear, unsigned nFar, int bBig)
{
    static const int8_t s_aSize[8] = {-1, 0, 1, 2, 1, 1, -1, -1};
    int nSize = s_aSize[nTick % 8], n, x, y;

    if (nSize < 0 || s_nPlaces < 10)
        return;
    if (bBig && nTick % 8 == 4)
        nSize = 3;
    n = (int)(fx_Random((unsigned)(nTick / 8) * 31 + 7) % (unsigned)s_nPlaces);
    x = s_aPlaceX[n];
    y = s_aPlaceY[n];
    fx_Tint(v, x, y, 0xffffff, 1);
    for (int k = 1; k <= nSize; k++) {
        const unsigned c = k > 1 ? nFar : nNear;
        const float f = k > 1 ? .7f : .95f;

        fx_Tint(v, x + k, y, c, f);
        fx_Tint(v, x - k, y, c, f);
        fx_Tint(v, x, y + k, c, f);
        fx_Tint(v, x, y - k, c, f);
    }
}

/* A broken line of light between two places of the weapon, for two ticks */
static void fx_Bolt(const WEAPONFX_VIEW *v, int nTick, int nWhich)
{
    unsigned nSeed = (unsigned)(nTick / 2) * 97 + (unsigned)nWhich * 7001;
    float x, y, sx, sy, dx, dy;
    int a, b, n;

    if (s_nPlaces < 8 || (nWhich && fx_Part(nSeed) < .35f))
        return;
    a = (int)(fx_Random(nSeed + 1) % (unsigned)s_nPlaces);
    b = (int)(fx_Random(nSeed + 2) % (unsigned)s_nPlaces);
    x = sx = s_aPlaceX[a];
    y = sy = s_aPlaceY[a];
    dx = (float)s_aPlaceX[b] - sx;
    dy = (float)s_aPlaceY[b] - sy;
    n = (int)(sqrtf(dx * dx + dy * dy) / 3.2f);
    n = n < 3 ? 3 : n;
    for (int e = 1; e <= n; e++) {
        const float f = (float)e / (float)n, w = 11 * sinf(f * PI);
        const float nx = sx + dx * f + (fx_Part(nSeed + 10 + (unsigned)e * 2) - .5f) * w;
        const float ny = sy + dy * f + (fx_Part(nSeed + 11 + (unsigned)e * 2) - .5f) * w;
        const int nLong = (int)ceilf(fmaxf(1, fmaxf(fabsf(nx - x), fabsf(ny - y))));

        for (int c = 0; c <= nLong; c++) {
            const float u = x + (nx - x) * (float)c / (float)nLong, q = y + (ny - y) * (float)c / (float)nLong;

            fx_Dot(v, u + 1, q, COLOR(96, 150, 255), .3f);
            fx_Dot(v, u - 1, q, COLOR(96, 150, 255), .3f);
            fx_Dot(v, u, q + 1, COLOR(96, 150, 255), .3f);
            fx_Dot(v, u, q - 1, COLOR(96, 150, 255), .3f);
            fx_Dot(v, u, q, nTick % 2 ? COLOR(190, 222, 255) : 0xffffff, .98f);
        }
        x = nx;
        y = ny;
    }
}

/* Three streaks that run around the weapon, half of the way behind it */
static void fx_Streaks(const WEAPONFX_VIEW *v, int nTick, int bFront)
{
    float mx = 0, my = 0, xx = 0, yy = 0, xy = 0, a, c, s, fLong;

    if (s_nPlaces < 8)
        return;
    for (int k = 0; k < s_nPlaces; k++) {
        mx += s_aPlaceX[k];
        my += s_aPlaceY[k];
    }
    mx /= (float)s_nPlaces;
    my /= (float)s_nPlaces;
    for (int k = 0; k < s_nPlaces; k++) {
        const float x = s_aPlaceX[k] - mx, y = s_aPlaceY[k] - my;

        xx += x * x;
        yy += y * y;
        xy += x * y;
    }
    a = .5f * atan2f(2 * xy, xx - yy);
    c = cosf(a);
    s = sinf(a);
    fLong = sqrtf((xx + yy) / (float)s_nPlaces) * 1.75f;
    for (int k = 0; k < 3; k++) {
        for (int q = 0; q < 26; q++) {
            const float fAngle = (float)(nTick % 12) * PI / 6 + (float)k * 2.1f - (float)q * .085f;
            const float fTime = (float)(nTick % 12) / 12 + (float)k / 3 - (float)q * .011f + 1;
            const float u = ((fTime - floorf(fTime)) * 2 - 1) * fLong, w = cosf(fAngle) * (5.8f + (float)k * .8f);

            if ((sinf(fAngle) > 0) == bFront)
                fx_Dot(v, mx + u * c - w * s, my + u * s + w * c, q < 6 ? COLOR(240, 255, 250) : COLOR(150, 236, 208),
                       (1 - (float)q / 26) * (bFront ? .9f : .6f));
        }
    }
}

/* The light of the element on the weapon: tints it by its own brightness, so the drawing stays */
static void fx_Glaze(const WEAPONFX_VIEW *v, int nEffect, int nTick, float fPower)
{
    static const float s_aFlow[WEAPONFX_COUNT][2] = {
        [WEAPONFX_FIRE] = {0, 2}, [WEAPONFX_HELL] = {0, 1.6f}, [WEAPONFX_FREEZE] = {.25f, -.4f}, [WEAPONFX_POISON] = {0, -.8f},
        [WEAPONFX_DARKNESS] = {.3f, .9f}, [WEAPONFX_DIVINE] = {.7f, .7f}, [WEAPONFX_CALM] = {.3f, .3f}, [WEAPONFX_BLOOD] = {0, -.9f},
        [WEAPONFX_STORM] = {1.7f, 1.1f}, [WEAPONFX_MOON] = {.4f, .4f}, [WEAPONFX_SOUL] = {0, 1}, [WEAPONFX_NATURE] = {.4f, -.4f},
        [WEAPONFX_WIND] = {-1.5f, .5f}};
    const float t = (float)nTick * .17f;

    if (nEffect == WEAPONFX_CALM)
        fPower *= .5f;
    for (int k = 0; k < s_nPlaces; k++) {
        const int x = s_aPlaceX[k], y = s_aPlaceY[k];
        const unsigned c = v->pLine[y * v->nStride + x];
        const float l = ((float)(c >> 11) / 31 * .3f + (float)(c >> 5 & 0x3f) / 63 * .59f + (float)(c & 0x1f) / 31 * .11f);
        const float w = fx_Cloud((float)x * .17f + s_aFlow[nEffect][0] * t, (float)y * .17f + s_aFlow[nEffect][1] * t);
        const int bEdge = !fx_Is(v, x - 1, y) || !fx_Is(v, x + 1, y) || !fx_Is(v, x, y - 1) || !fx_Is(v, x, y + 1);
        const float f = (w > .6f ? .42f : w > .5f ? .26f : .1f) + (bEdge ? .16f : 0);
        const int n = (int)(l * 5.4f + (w > .6f ? 1.6f : w > .5f ? 1 : .6f));

        fx_Tint(v, x, y, fx_Color(nEffect, n > 6 ? 6 : n), fminf(.6f, f * fPower));
    }
}

/* ---- the effects ---- */

static void fx_Flames(const WEAPONFX_VIEW *v, int nTick, const unsigned *pColor, unsigned nRim, float fPower)
{
    STREAM s = {8, 1, .8f, 1.9f, .26f, .2f, 1.15f, .3f, .2f, 2.2f, .9f, 5, {0}, {1, 1, 1, 1, 1}};
    MOTE m;

    memcpy(s.aColor, pColor, sizeof(s.aColor));
    fx_Halo(v, nTick, 1, pColor[2], nRim, 0, fPower);
    fx_Stream(v, nTick, &s, fPower);
    for (int k = 0; k < 6; k++) {
        if (fx_Mote(k, nTick, 12, 4, &m))
            fx_Dot(v, m.x + sinf((float)m.nAge * .6f + m.fPhase) * .8f, m.y - 2 - (float)m.nAge * .9f, pColor[m.nAge < 4 ? 4 : m.nAge < 8 ? 3 : 2], fPower);
    }
}

static void fx_Drops(const WEAPONFX_VIEW *v, int nTick, int nCount, int nEffect, int nLight)
{
    MOTE m;

    for (int k = 0; k < nCount; k++) {
        if (!fx_Mote(k, nTick, 14, 6, &m))
            continue;
        for (int i = 0; i < 3; i++)
            fx_Dot(v, m.x, m.y + 3 - (float)i + (m.nAge < 4 ? (float)m.nAge * .3f : 1.2f + (float)(m.nAge - 4) * 1.2f), fx_Color(nEffect, nLight - i), .95f);
    }
}

void WEAPONFX_DrawUnder(const WEAPONFX_VIEW *v, int nEffect, int nTick, int nPower)
{
    static const unsigned s_aFire[5] = {COLOR(96, 20, 40), COLOR(176, 40, 40), COLOR(226, 84, 40), COLOR(246, 150, 52), COLOR(254, 214, 110)};
    static const unsigned s_aHell[5] = {COLOR(22, 6, 28), COLOR(92, 12, 58), COLOR(178, 26, 74), COLOR(236, 66, 88), COLOR(255, 164, 150)};
    static const STREAM s_Cold = {7, -1, .75f, 2.1f, 1, .3f, 1.3f, .16f, .2f, -.55f, 1.2f, 3, {COLOR(124, 168, 224), COLOR(146, 192, 236), COLOR(210, 236, 252)}, {.3f, .46f, .64f}};
    static const STREAM s_Fumes = {6, 1, .7f, 2, 1, .3f, 1.2f, .2f, .16f, .5f, 1.6f, 3, {COLOR(40, 110, 44), COLOR(96, 176, 52), COLOR(170, 224, 76)}, {.34f, .48f, .6f}};
    static const STREAM s_Smoke = {8, 1, .8f, 2, .4f, .16f, 1.1f, .18f, .13f, .8f, 1.8f, 3, {COLOR(116, 62, 172), COLOR(58, 28, 88), COLOR(20, 10, 32)}, {.5f, .7f, .82f}};
    const float fPower = (float)nPower / 100;
    MOTE m;

    if (nEffect <= WEAPONFX_NONE || nEffect >= WEAPONFX_COUNT || v->nW > WEAPONFX_MAX || v->nH > WEAPONFX_MAX)
        return;
    fx_Collect(v);
    fx_Measure(v, nEffect == WEAPONFX_CALM ? 7 : 3);
    switch (nEffect) {
    case WEAPONFX_FIRE:
        fx_Flames(v, nTick, s_aFire, COLOR(190, 60, 40), fPower);
        break;
    case WEAPONFX_HELL:
        fx_Flames(v, nTick, s_aHell, COLOR(150, 22, 74), fPower);
        break;
    case WEAPONFX_FREEZE:
        fx_Halo(v, nTick, 1, COLOR(206, 236, 255), COLOR(120, 176, 236), 0, fPower);
        fx_Stream(v, nTick, &s_Cold, fPower);
        for (int k = 0; k < 5; k++) {
            if (fx_Mote(k, nTick, 16, 4, &m))
                fx_Dot(v, m.x + sinf((float)m.nAge * .35f + m.fPhase) * 1.3f, m.y + 2 + (float)m.nAge * .5f, COLOR(210, 236, 252), .95f);
        }
        break;
    case WEAPONFX_POISON:
        fx_Halo(v, nTick, 1, COLOR(150, 214, 70), COLOR(70, 140, 50), 0, fPower);
        fx_Stream(v, nTick, &s_Fumes, fPower);
        fx_Drops(v, nTick, 4, nEffect, 5);
        for (int k = 20; k < 23; k++) { /* bubbles that burst */
            float x, y;

            if (!fx_Mote(k, nTick, 14, 6, &m))
                continue;
            x = m.x + sinf((float)m.nAge * .4f + m.fPhase);
            y = m.y - 3 - (float)m.nAge * .45f;
            for (int i = 0; i < 4; i++) {
                const float w = m.nAge > 11 ? 2 : 1;

                fx_Dot(v, x + (i == 0 ? w : i == 1 ? -w : 0), y + (i == 2 ? w : i == 3 ? -w : 0), fx_Color(nEffect, 5), .8f);
            }
        }
        break;
    case WEAPONFX_DARKNESS:
        fx_Stream(v, nTick, &s_Smoke, fPower);
        fx_Halo(v, nTick, 1, COLOR(146, 84, 214), COLOR(70, 34, 112), 0, fPower * .8f);
        for (int k = 0; k < 4; k++) {
            if (fx_Mote(k, nTick, 14, 6, &m))
                fx_Dot(v, m.x + sinf((float)m.nAge * .3f + m.fPhase) * 1.5f, m.y - 3 - (float)m.nAge * .5f, fx_Color(nEffect, m.nAge < 6 ? 6 : 4), .95f);
        }
        break;
    case WEAPONFX_DIVINE:
        fx_Halo(v, nTick, 1, COLOR(255, 236, 150), COLOR(246, 200, 90), COLOR(240, 190, 90), fPower);
        for (int k = 0; k < 6; k++) {
            if (fx_Mote(k, nTick, 16, 3, &m))
                fx_Dot(v, m.x + sinf((float)m.nAge * .3f + m.fPhase), m.y - 2 - (float)m.nAge * .55f, m.nAge < 8 ? COLOR(255, 250, 214) : COLOR(250, 214, 110), .95f);
        }
        break;
    case WEAPONFX_CALM: /* outlines that leave slowly */
        for (int y = s_nTop; y < s_nBottom; y++) {
            for (int x = s_nLeft; x < s_nRight; x++) {
                const int d = s_aNear[y * v->nW + x];

                for (int k = 0; k < 2 && d > 0 && d < FAR_AWAY; k++) {
                    const float f = (float)((nTick + k * 12) % 24) / 24;

                    if (fabsf(sqrtf((float)d) - 1 - f * 5.5f) < .55f)
                        fx_Tint(v, x, y, COLOR(214, 224, 238), (1 - f) * .62f * fPower);
                }
            }
        }
        break;
    case WEAPONFX_BLOOD:
        fx_Halo(v, nTick, 1, COLOR(196, 32, 48), COLOR(120, 14, 34), 0, fPower);
        fx_Drops(v, nTick, 7, nEffect, 5);
        break;
    case WEAPONFX_STORM:
        fx_Halo(v, nTick, 0, COLOR(150, 186, 255), COLOR(80, 116, 210), 0, fPower);
        fx_Bolt(v, nTick, 0);
        for (int k = 0; k < 4; k++) {
            if (fx_Mote(k, nTick, 6, 7, &m))
                fx_Dot(v, m.x + cosf(m.fPhase) * 1.1f * (float)m.nAge, m.y + sinf(m.fPhase) * 1.1f * (float)m.nAge, m.nAge < 3 ? 0xffffff : COLOR(140, 190, 255), .95f);
        }
        break;
    case WEAPONFX_MOON:
        fx_Halo(v, nTick, 1, COLOR(226, 238, 255), COLOR(128, 166, 236), COLOR(92, 120, 206), fPower);
        for (int k = 0; k < 5; k++) {
            if (fx_Mote(k, nTick, 22, 2, &m) && (m.nAge + k) % 6 < 4)
                fx_Dot(v, m.x + cosf(m.fPhase) * 5 + sinf((float)m.nAge * .2f), m.y + sinf(m.fPhase) * 5 - (float)m.nAge * .18f, COLOR(226, 238, 255), .95f);
        }
        break;
    case WEAPONFX_SOUL:
        fx_Halo(v, nTick, 0, COLOR(124, 226, 206), COLOR(70, 160, 160), 0, fPower);
        for (int k = 0; k < 4; k++) {
            if (!fx_Mote(k, nTick, 18, 5, &m))
                continue;
            for (int e = m.nAge < 7 ? m.nAge : 7; e >= 0; e--) {
                const float x = m.x + sinf((float)(m.nAge - e) * .38f + m.fPhase) * 2.6f, y = m.y - (float)(m.nAge - e) * .75f;

                fx_Dot(v, x, y, fx_Color(nEffect, e < 2 ? 6 : e < 4 ? 4 : 3), .95f - (float)e * .1f);
                if (e == 1) {
                    fx_Dot(v, x + 1, y, fx_Color(nEffect, 5), .85f);
                    fx_Dot(v, x + 1, y - 1, fx_Color(nEffect, 6), .85f);
                }
            }
        }
        break;
    case WEAPONFX_NATURE:
        fx_Halo(v, nTick, 0, COLOR(170, 226, 120), COLOR(86, 160, 70), 0, fPower);
        for (int k = 0; k < 5; k++) {
            float w, x, y;
            int nSide;

            if (!fx_Mote(k, nTick, 20, 5, &m))
                continue;
            w = sinf((float)m.nAge * .3f + m.fPhase);
            x = m.x + w * 4;
            y = m.y + (float)m.nAge * .42f;
            nSide = w > 0 ? 1 : -1;
            fx_Dot(v, x, y, m.fPhase > 4 ? COLOR(250, 222, 120) : COLOR(186, 236, 120), 1);
            fx_Dot(v, x + (float)nSide, y, m.fPhase > 4 ? COLOR(250, 222, 120) : COLOR(186, 236, 120), .9f);
            fx_Dot(v, x + (float)nSide, y + (fabsf(w) > .6f ? 0 : 1), m.fPhase > 4 ? COLOR(206, 150, 60) : COLOR(84, 168, 70), 1);
        }
        break;
    case WEAPONFX_WIND:
        fx_Halo(v, nTick, 0, COLOR(150, 236, 208), COLOR(70, 160, 140), 0, fPower);
        fx_Streaks(v, nTick, 0);
        for (int k = 0; k < 4; k++) {
            if (fx_Mote(k, nTick, 11, 5, &m)) {
                fx_Dot(v, m.x + (float)m.nAge * 1.1f, m.y - (float)m.nAge * .25f, COLOR(200, 250, 232), .8f);
                fx_Dot(v, m.x + (float)m.nAge * 1.1f - 1, m.y - (float)m.nAge * .25f, COLOR(120, 214, 186), .5f);
            }
        }
        break;
    default:
        break;
    }
}

void WEAPONFX_DrawOver(const WEAPONFX_VIEW *v, int nEffect, int nTick, int nPower)
{
    if (nEffect <= WEAPONFX_NONE || nEffect >= WEAPONFX_COUNT || v->nW > WEAPONFX_MAX || v->nH > WEAPONFX_MAX)
        return;
    fx_Collect(v);
    fx_Glaze(v, nEffect, nTick, (float)nPower / 100);
    switch (nEffect) {
    case WEAPONFX_FREEZE:
        fx_Shine(v, nTick, COLOR(210, 236, 252), COLOR(146, 192, 236), 0);
        break;
    case WEAPONFX_DIVINE:
        fx_Shine(v, nTick, COLOR(255, 250, 210), COLOR(252, 220, 120), 1);
        break;
    case WEAPONFX_MOON:
        fx_Shine(v, nTick, COLOR(232, 242, 255), COLOR(150, 184, 244), 1);
        break;
    case WEAPONFX_NATURE:
        fx_Shine(v, nTick, COLOR(214, 250, 170), COLOR(130, 206, 100), 0);
        break;
    case WEAPONFX_WIND:
        fx_Streaks(v, nTick, 1);
        break;
    case WEAPONFX_STORM:
        fx_Bolt(v, nTick, 1);
        for (int k = 0; k < s_nPlaces && nTick % 12 < 2; k++)
            fx_Tint(v, s_aPlaceX[k], s_aPlaceY[k], COLOR(200, 226, 255), .4f);
        break;
    case WEAPONFX_BLOOD:
        for (int k = 0; k < s_nPlaces; k++) {
            if (!fx_Is(v, s_aPlaceX[k], s_aPlaceY[k] + 1))
                fx_Tint(v, s_aPlaceX[k], s_aPlaceY[k], COLOR(190, 28, 42), .72f);
        }
        break;
    case WEAPONFX_CALM: { /* one line of light crosses the blade */
        int nLow = 9999, nHigh = -9999, nAt;

        for (int k = 0; k < s_nPlaces; k++) {
            const int n = s_aPlaceX[k] + s_aPlaceY[k];

            nLow = n < nLow ? n : nLow;
            nHigh = n > nHigh ? n : nHigh;
        }
        nAt = nHigh + 4 - (nHigh - nLow + 8) * (nTick % 24) / 24;
        for (int k = 0; k < s_nPlaces; k++) {
            const int n = s_aPlaceX[k] + s_aPlaceY[k] - nAt;

            if (n >= -1 && n <= 1)
                fx_Tint(v, s_aPlaceX[k], s_aPlaceY[k], 0xffffff, .8f);
        }
        break;
    }
    default:
        break;
    }
}

void WEAPONFX_DrawSlash(const WEAPONFX_VIEW *v, int nMidX, int nMidY, int nFromX, int nFromY, int nEffect, int nPower)
{
    static const uint8_t s_aStep[3] = {2, 3, 5};
    static const float s_aPart[3] = {.3f, .46f, .7f};
    float bx = 0, by = 0, fRadius = 0, fFrom, fTurn;

    if (nEffect <= WEAPONFX_NONE || nEffect >= WEAPONFX_COUNT || v->nW > WEAPONFX_MAX || v->nH > WEAPONFX_MAX)
        return;
    fx_Collect(v);
    if (s_nPlaces == 0)
        return;
    for (int k = 0; k < s_nPlaces; k++) {
        const float x = (float)s_aPlaceX[k] - (float)nMidX, y = (float)s_aPlaceY[k] - (float)nMidY;

        bx += x;
        by += y;
        fRadius = fmaxf(fRadius, sqrtf(x * x + y * y));
    }
    bx /= (float)s_nPlaces;
    by /= (float)s_nPlaces;
    fRadius -= 1;
    fFrom = atan2f((float)(nFromY - nMidY), (float)(nFromX - nMidX));
    fTurn = remainderf(atan2f(by, bx) - fFrom, 2 * PI);
    if (fabsf(fTurn) < .35f || hypotf(bx + (float)(nMidX - nFromX), by + (float)(nMidY - nFromY)) < 9)
        return;
    for (int y = 0; y < v->nH; y++) {
        for (int x = 0; x < v->nW; x++) {
            const float dx = (float)(x - nMidX), dy = (float)(y - nMidY), d = sqrtf(dx * dx + dy * dy);
            float s, e, g;
            int l;

            if (d > fRadius || d < fRadius * .5f)
                continue;
            s = remainderf(atan2f(dy, dx) - fFrom, 2 * PI) / fTurn;
            if (s <= 0 || s > 1)
                continue;
            e = (fRadius - d) / (fRadius * .42f * s);
            if (e > 1)
                continue;
            g = s * (1 - e * .75f);
            l = g > .5f ? 2 : g > .22f;
            if (l || (x + y) % 2 == 0)
                fx_Tint(v, x, y, fx_Color(nEffect, s_aStep[l]), s_aPart[l] * (float)nPower / 100);
        }
    }
}
