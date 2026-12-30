/* heroname.c - see heroname.h */
#include "game/sys/heroname.h"

#include <string.h>

#include "game/core/mem.h"
#include "game/sys/memorytext.h"

#define SAVE_MAGIC   0x4e48 /* "HN" */
#define SAVE_VERSION 1
#define SAVE_HEADER  4      /* magic, version, bytes of the name */

/* How the texts of the languages spell it; a cry, a stammer and a shout too */
static const char *const s_aszSpelling[] = {
    "Kiyan", "KIYAN", "Ki...yan", "Kiiiiyan",
    "\xed\x82\xa4\xec\x95\x88",             /* Korean */
    "\xe3\x82\xad\xe3\x82\xa2\xe3\x83\xb3", /* Japanese */
    "\xe5\x87\xaf\xe6\x81\xa9",             /* simplified Chinese */
    "\xe5\x87\xb1\xe6\x81\xa9"              /* traditional Chinese */
};
#define SPELLING_COUNT    ((int)(sizeof s_aszSpelling / sizeof *s_aszSpelling))
#define SPELLING_CAPITALS 1
#define SPELLING_KOREAN   4

/* The Korean particles that depend on the letter before: after a consonant (as the original
 * name has) and after a vowel */
static const char *const s_aszParticle[][2] = {
    {"\xec\x9d\x80 ", "\xeb\x8a\x94 "},                         /* topic */
    {"\xec\x9d\xb4 ", "\xea\xb0\x80 "},                         /* subject */
    {"\xec\x9d\x84 ", "\xeb\xa5\xbc "},                         /* object */
    {"\xea\xb3\xbc ", "\xec\x99\x80 "},                         /* and */
    {"\xec\x9d\xb4\xeb\x9d\xbc", "\xeb\x9d\xbc"}                /* is */
};
#define PARTICLE_COUNT ((int)(sizeof s_aszParticle / sizeof *s_aszParticle))

static char s_szName[HERONAME_SIZE];

/* ---- letters ------------------------------------------------------------------------ */

/* The next character of UTF-8, 0 at the end or when it is broken */
static uint32_t heroname_Next(const char **ppText)
{
    const uint8_t *p = (const uint8_t *)*ppText;
    uint32_t n = *p;
    int nMore = 0;

    if (n == 0) {
        return 0;
    }
    p++;
    if (n >= 0x80) {
        nMore = n >= 0xf0 ? 3 : n >= 0xe0 ? 2 : n >= 0xc0 ? 1 : 0;
        if (nMore == 0) {
            return 0;
        }
        n &= 0x3fu >> nMore;
    }
    for (; nMore > 0; nMore--, p++) {
        if ((*p & 0xc0) != 0x80) {
            return 0;
        }
        n = n << 6 | (*p & 0x3fu);
    }
    *ppText = (const char *)p;
    return n;
}

int HERONAME_IsAllowed(uint32_t n)
{
    if (n < 0x80) {
        return (n >= 'a' && n <= 'z') || (n >= 'A' && n <= 'Z') || (n >= '0' && n <= '9') || n == ' ' ||
               n == '-' || n == '\'' || n == '.' || n == '_';
    }
    return (n >= 0xc0 && n <= 0x17f && n != 0xd7 && n != 0xf7) || /* Latin */
           (n >= 0x410 && n <= 0x44f) ||                          /* Cyrillic */
           (n >= 0x3041 && n <= 0x3096) || (n >= 0x30a1 && n <= 0x30fc) || /* kana */
           (n >= 0x4e00 && n <= 0x9fff) || (n >= 0xac00 && n <= 0xd7a3);
}

void HERONAME_Clean(char *szOut, const char *szIn, int bFinal)
{
    int nLength = 0, nChars = 0;

    for (;;) {
        const char *pBegin = szIn;
        const uint32_t n = heroname_Next(&szIn);
        const int nBytes = (int)(szIn - pBegin);

        if (n == 0) {
            if (*pBegin == '\0') {
                break;
            }
            szIn = pBegin + 1; /* not UTF-8 */
            continue;
        }
        if (!HERONAME_IsAllowed(n) || (n == ' ' && (nLength == 0 || szOut[nLength - 1] == ' '))) {
            continue;
        }
        if (nChars == HERONAME_MAX_CHARS || nLength + nBytes > HERONAME_MAX_BYTES) {
            break;
        }
        memcpy(szOut + nLength, pBegin, (size_t)nBytes);
        nLength += nBytes;
        nChars++;
    }
    while (bFinal && nLength > 0 && szOut[nLength - 1] == ' ') {
        nLength--;
    }
    szOut[nLength] = '\0';
}

/* ---- in a text ---------------------------------------------------------------------- */

/* The first spelling in the text, NULL if there is none */
static const char *heroname_Find(const char *szText, int *pnSpelling)
{
    const char *pFirst = NULL;

    for (int i = 0; i < SPELLING_COUNT; i++) {
        const char *pFound = strstr(szText, s_aszSpelling[i]);

        if (pFound != NULL && (pFirst == NULL || pFound < pFirst)) {
            pFirst = pFound;
            *pnSpelling = i;
        }
    }
    return pFirst;
}

int HERONAME_IsIn(const char *szText)
{
    int nSpelling;

    return heroname_Find(szText, &nSpelling) != NULL;
}

/* As far as a Korean reader hears it */
static int heroname_EndsWithVowel(const char *szName)
{
    uint32_t n, nLast = 0;

    while ((n = heroname_Next(&szName)) != 0) {
        nLast = n;
    }
    if (nLast >= 0xac00 && nLast <= 0xd7a3) {
        return (nLast - 0xac00) % 28 == 0;
    }
    return nLast != 0 && nLast < 0x80 && strchr("aeiouyAEIOUY2459", (int)nLast) != NULL;
}

typedef struct OUTPUT {
    char  *pOut;
    size_t nSize;
    size_t nLength;
} OUTPUT;

static void heroname_Put(OUTPUT *pOutput, const char *pText, size_t nLength)
{
    for (size_t i = 0; i < nLength; i++, pOutput->nLength++) {
        if (pOutput->pOut != NULL && pOutput->nLength + 1 < pOutput->nSize) {
            pOutput->pOut[pOutput->nLength] = pText[i];
        }
    }
}

static void heroname_PutName(OUTPUT *pOutput, const char *szName, int bCapitals)
{
    for (; *szName != '\0'; szName++) {
        const char c = bCapitals && *szName >= 'a' && *szName <= 'z' ? (char)(*szName - 'a' + 'A') : *szName;

        heroname_Put(pOutput, &c, 1);
    }
}

size_t HERONAME_Replace(char *szOut, size_t nSize, const char *szText, const char *szName)
{
    OUTPUT output = {szOut, nSize, 0};
    const char *pFound;
    int nSpelling = 0;

    while (szName[0] != '\0' && (pFound = heroname_Find(szText, &nSpelling)) != NULL) {
        heroname_Put(&output, szText, (size_t)(pFound - szText));
        heroname_PutName(&output, szName, nSpelling == SPELLING_CAPITALS);
        szText = pFound + strlen(s_aszSpelling[nSpelling]);
        if (nSpelling != SPELLING_KOREAN || !heroname_EndsWithVowel(szName)) {
            continue;
        }
        for (int i = 0; i < PARTICLE_COUNT; i++) {
            const size_t nParticle = strlen(s_aszParticle[i][0]);

            if (strncmp(szText, s_aszParticle[i][0], nParticle) == 0) {
                heroname_Put(&output, s_aszParticle[i][1], strlen(s_aszParticle[i][1]));
                szText += nParticle;
                break;
            }
        }
    }
    heroname_Put(&output, szText, strlen(szText));
    if (szOut != NULL && nSize > 0) {
        szOut[output.nLength < nSize ? output.nLength : nSize - 1] = '\0';
    }
    return output.nLength + 1;
}

/* ---- the running game --------------------------------------------------------------- */

static void heroname_Set(const char *szName, int bKeepTexts)
{
    char szClean[HERONAME_SIZE];

    HERONAME_Clean(szClean, szName, 1);
    if (strcmp(szClean, s_szName) != 0) {
        strcpy(s_szName, szClean);
        MEMORYTEXT_ApplyHeroName(bKeepTexts);
    }
}

void HERONAME_Set(const char *szName)
{
    heroname_Set(szName, 0);
}

void HERONAME_Rename(const char *szName)
{
    heroname_Set(szName, 1);
}

const char *HERONAME_Get(void)
{
    return s_szName;
}

/* ---- in the save file --------------------------------------------------------------- */

int HERONAME_Save(uint8_t *p)
{
    uint8_t *q = p;
    const int nLength = (int)strlen(s_szName);

    MEM_WriteUint16_S(&q, SAVE_MAGIC);
    MEM_WriteUint8_S(&q, SAVE_VERSION);
    MEM_WriteUint8_S(&q, (uint8_t)nLength);
    MEM_Write_S(&q, s_szName, nLength);
    return (int)(q - p);
}

void HERONAME_Read(char *szOut, const uint8_t *p)
{
    char szName[256];

    szOut[0] = '\0';
    if (p == NULL) {
        return;
    }
    memcpy(szName, p + SAVE_HEADER, p[SAVE_HEADER - 1]);
    szName[p[SAVE_HEADER - 1]] = '\0';
    HERONAME_Clean(szOut, szName, 1);
}
