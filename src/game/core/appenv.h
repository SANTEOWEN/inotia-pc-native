/* appenv.h - small C++ singletons created by InitializeApp: ApplicationVersion
 * and LocaleInformation (theApplicationVersion, theLocaleInformation).
 * Source: /tmp/work/decomp_raw/src/{ApplicationVersion,LocaleInformation}.c. */
#ifndef INOTIA_GAME_CORE_APPENV_H
#define INOTIA_GAME_CORE_APPENV_H

#ifdef __cplusplus
#include <stdint.h>

/* Version parts, indices of ApplicationVersion::GetVersion. */
enum VersionType {
    VERSION_TYPE_0 = 0, /* meaning of the four parts not known; defaults 3, 3, 0, 0 */
    VERSION_TYPE_1 = 1,
    VERSION_TYPE_2 = 2,
    VERSION_TYPE_3 = 3,
    VERSION_TYPE_COUNT = 4
};

class ApplicationVersion {
public:
    ApplicationVersion();
    virtual ~ApplicationVersion();
    uint64_t GetVersion(VersionType eType);
    int      SetVersion(VersionType eType, uint64_t nValue);

private:
    uint64_t m_aVersion[VERSION_TYPE_COUNT];
};

#define LOCALE_COUNTRY_COUNT  240
#define LOCALE_LANGUAGE_COUNT 492

/* 60-byte records in the original's rodata. */
struct LOCALECOUNTRY {
    uint32_t    nNumeric;   /* ISO 3166 numeric */
    const char *szName;
    const char *szCode;     /* alpha-2 */
    const char *szCode3;    /* alpha-3 */
};
struct LOCALELANGUAGE {
    const char *szCode;     /* ISO 639-1 (or "pt-PT", "zh-Hans", "zh-Hant") */
    const char *szCode3;    /* ISO 639-2 */
    const char *szName;
};

class LocaleInformation {
public:
    LocaleInformation();
    virtual ~LocaleInformation();
    int         Initialize();
    void        Uninitialize();
    const char *GetCountryCode();
    int         GetIndex() const;
    const char *GetCountryName();
    const char *GetCountryCode3Letter();
    uint32_t    GetCountryCodeNumeric();
    const char *GetLanguageName();
    const char *GetLanguageCode3Letter();
    const char *GetLanguageCode();

private:
    int m_nCountry;  /* index into the country table (default 226 = US) */
    int m_nLanguage; /* index into the language table (default 121 = en) */
};

extern ApplicationVersion *theApplicationVersion;
extern LocaleInformation  *theLocaleInformation;
#endif
#endif
