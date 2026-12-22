/* appenv.cpp - ApplicationVersion and LocaleInformation.
 * Source: /tmp/work/decomp_raw/src/{ApplicationVersion,LocaleInformation}.c. */
#include "game/core/appenv.h"

#include <string.h>

#include "game/core/core_extern.h"

ApplicationVersion *theApplicationVersion;
LocaleInformation  *theLocaleInformation;

#include "game/core/locale_tables.inc"

#define LOCALE_DEFAULT_COUNTRY  226 /* US */
#define LOCALE_DEFAULT_LANGUAGE 121 /* en */
#define LOCALE_PT_BR            0x163
#define LOCALE_PT_PT            0x1e9
#define LOCALE_ZH_HANS          0x1ea
#define LOCALE_ZH_HANT          0x1eb

/* 0x0022eeb0 size 40 */
ApplicationVersion::ApplicationVersion()
{
    m_aVersion[0] = 3;
    m_aVersion[1] = 3;
    m_aVersion[2] = 0;
    m_aVersion[3] = 0;
}

/* 0x0022eed8 size 4 */
ApplicationVersion::~ApplicationVersion() {}

/* 0x0022ef00 size 28 */
uint64_t ApplicationVersion::GetVersion(VersionType eType)
{
    if ((unsigned)eType < VERSION_TYPE_COUNT)
        return m_aVersion[eType];
    return 0;
}

/* 0x0022ef1c size 36 */
int ApplicationVersion::SetVersion(VersionType eType, uint64_t nValue)
{
    if ((unsigned)eType < VERSION_TYPE_COUNT) {
        m_aVersion[eType] = nValue;
        return 0;
    }
    return -1;
}

/* 0x0022eb80 size 32 */
LocaleInformation::LocaleInformation() : m_nCountry(LOCALE_DEFAULT_COUNTRY), m_nLanguage(LOCALE_DEFAULT_LANGUAGE) {}

/* 0x0022eba0 size 20 */
LocaleInformation::~LocaleInformation() {}

/* 0x0022ebb4 size 4 */
void LocaleInformation::Uninitialize() {}

static bool locale_CountryIs(int nCountry, const char *szCode)
{
    return strcmp(s_aCountry[nCountry].szCode, szCode) == 0;
}

/* 0x0022ebdc size 492
 * Country from jGetInitialCountry; language from jGetInitialLanguage, with
 * zh and pt refined by the country. Unknown codes keep the defaults. */
int LocaleInformation::Initialize()
{
    char szCode[20];
    int i;

    jGetInitialCountry(szCode, sizeof szCode);
    for (i = 0; i < LOCALE_COUNTRY_COUNT; i++) {
        if (strncmp(szCode, s_aCountry[i].szCode, 2) == 0) {
            m_nCountry = i;
            break;
        }
    }

    jGetInitialLanguage(szCode, sizeof szCode);
    if (strcmp(szCode, "zh") == 0) {
        if (locale_CountryIs(m_nCountry, "CN") || locale_CountryIs(m_nCountry, "HANS"))
            m_nLanguage = LOCALE_ZH_HANS;
        else if (locale_CountryIs(m_nCountry, "TW") || locale_CountryIs(m_nCountry, "HK") ||
                 locale_CountryIs(m_nCountry, "MO") || locale_CountryIs(m_nCountry, "HANT"))
            m_nLanguage = LOCALE_ZH_HANT;
    } else if (strcmp(szCode, "pt") == 0) {
        if (locale_CountryIs(m_nCountry, "PT"))
            m_nLanguage = LOCALE_PT_PT;
        else if (locale_CountryIs(m_nCountry, "BR"))
            m_nLanguage = LOCALE_PT_BR;
    } else {
        for (i = 0; i < LOCALE_LANGUAGE_COUNT; i++) {
            if (strncmp(szCode, s_aLanguage[i].szCode, 2) == 0) {
                m_nLanguage = i;
                break;
            }
        }
    }
    return 1;
}

/* 0x0022edc8 size 32 */
const char *LocaleInformation::GetCountryCode() { return s_aCountry[m_nCountry].szCode; }

/* 0x0022ede8 size 8 */
int LocaleInformation::GetIndex() const { return m_nCountry; }

/* 0x0022edf0 size 32 */
const char *LocaleInformation::GetCountryName() { return s_aCountry[m_nCountry].szName; }

/* 0x0022ee10 size 32 */
const char *LocaleInformation::GetCountryCode3Letter() { return s_aCountry[m_nCountry].szCode3; }

/* 0x0022ee30 size 32 */
uint32_t LocaleInformation::GetCountryCodeNumeric() { return s_aCountry[m_nCountry].nNumeric; }

/* 0x0022ee50 size 32 */
const char *LocaleInformation::GetLanguageName() { return s_aLanguage[m_nLanguage].szName; }

/* 0x0022ee70 size 32 */
const char *LocaleInformation::GetLanguageCode3Letter() { return s_aLanguage[m_nLanguage].szCode3; }

/* 0x0022ee90 size 32 */
const char *LocaleInformation::GetLanguageCode() { return s_aLanguage[m_nLanguage].szCode; }
