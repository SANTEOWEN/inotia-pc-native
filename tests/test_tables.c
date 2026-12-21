/*
 * Checks that every record struct in tables.h has the record size its table has in game.dat.
 * Usage: test_tables <game.dat>   (decoded, as written by tools/assetx). Without a readable file
 * the test is skipped (exit 77).
 */
#include <stdio.h>
#include <stdlib.h>
#include "game/data/tables.h"

static const size_t s_recordSize[EXCELDATA_TABLE_COUNT] = {
    sizeof(CHARCLASSBASE_Record),
    sizeof(STATUSINFOBASE_Record),
    sizeof(STATUSASSIGNBASE_Record),
    sizeof(STATUSDICEBASE_Record),
    sizeof(ATTRINITBASE_Record),
    sizeof(PORTRAITBASE_Record),
    sizeof(PORTRAITCLASSBASE_Record),
    sizeof(CHARACTERSTATEBASE_Record),
    sizeof(CHARACTERSTATECHANGEBASE_Record),
    sizeof(CONDITIONBASE_Record),
    sizeof(EXPRESSBASE_Record),
    sizeof(CONSTBASE_Record),
    sizeof(STATUSBASE_Record),
    sizeof(ITEMDATABASE_Record),
    sizeof(ITEMCLASSBASE_Record),
    sizeof(ITEMMIXLINKBASE_Record),
    sizeof(MANAGEMBASE_Record),
    sizeof(ITEMRARITYGRADEBASE_Record),
    sizeof(ITEMGRADEBASE_Record),
    sizeof(ITEMENCHANTBASE_Record),
    sizeof(ITEMSTATICBASE_Record),
    sizeof(ITEMRECOVERBASE_Record),
    sizeof(ITEMBUFFBASE_Record),
    sizeof(ITEMOPTINFOBASE_Record),
    sizeof(ITEMSTATICOPTBASE_Record),
    sizeof(DEALINFOBASE_Record),
    sizeof(RECIPEBASE_Record),
    sizeof(MIXTUREBASE_Record),
    sizeof(ACTDATABASE_Record),
    sizeof(ACTUNITBASE_Record),
    sizeof(ACTTRANSMITBASE_Record),
    sizeof(BUFFDATABASE_Record),
    sizeof(BUFFUNITBASE_Record),
    sizeof(ACTTRANSMIT_ADDBASE_Record),
    sizeof(SKILLDESCBASE_Record),
    sizeof(SKILLTRAINPOINTBASE_Record),
    sizeof(SKILLTRAINBASE_Record),
    sizeof(CHARACTERCOSTUMEGROUPBASE_Record),
    sizeof(CHARACTERCOSTUMEBASE_Record),
    sizeof(CHARACTERCOSTUMEPALETTEBASE_Record),
    sizeof(IMAGEFILEBASE_Record),
    sizeof(ANIMATIONAREABASE_Record),
    sizeof(ANIMATIONTYPEBASE_Record),
    sizeof(ANIMATIONDEFINEBASE_Record),
    sizeof(MONSTERCOSTUMEBASE_Record),
    sizeof(MONSKILLTYPEBASE_Record),
    sizeof(MONSKILLBASE_Record),
    sizeof(MONDATABASE_Record),
    sizeof(MONAIINFOBASE_Record),
    sizeof(QUESTDROPBASE_Record),
    sizeof(NPCFUNCBASE_Record),
    sizeof(NPCINFOBASE_Record),
    sizeof(NPCFUNCLINKBASE_Record),
    sizeof(NPCDESCBASE_Record),
    sizeof(NPCABILITYBASE_Record),
    sizeof(NPCCOSTUMEBASE_Record),
    sizeof(MAPFEATUREINFOBASE_Record),
    sizeof(MAPCOLORBASE_Record),
    sizeof(MAPINFOBASE_Record),
    sizeof(EVTINFOBASE_Record),
    sizeof(EVTCONDBASE_Record),
    sizeof(EVTCMDBASE_Record),
    sizeof(EFFECTINFOBASE_Record),
    sizeof(CHOICEBASE_Record),
    sizeof(QUESTGROUPBASE_Record),
    sizeof(QUESTINFOBASE_Record),
    sizeof(QUESTLINKBASE_Record),
    sizeof(QUESTCOMPLETEBASE_Record),
    sizeof(QUESTOBJECTCHANGEBASE_Record),
    sizeof(QUESTPREPAREBASE_Record),
    sizeof(QUESTREWARDBASE_Record),
    sizeof(QUESTGENBASE_Record),
    sizeof(SYMBOLBASE_Record),
    sizeof(TEXTDATABASE_Record),
    sizeof(TIPBASE_Record),
    sizeof(MONSTERDROPBASE_Record),
    sizeof(OPENITEMBOXBASE_Record),
    sizeof(DROPINFOBASE_Record),
    sizeof(DROPDETAILINFOBASE_Record),
    sizeof(DROPEVTBASE_Record),
    sizeof(SOUNDINFOBASE_Record),
    sizeof(HELPTEXTBASE_Record),
    sizeof(MAXLEVELBASE_Record),
    sizeof(INSTALLBASE_Record),
    sizeof(CASHITEMGROUPBASE_Record),
    sizeof(CASHITEMBASE_Record),
    sizeof(ITEMPACKBASE_Record),
    sizeof(PORTALINFOBASE_Record),
    sizeof(ITEMDESCBASE_Record),
    sizeof(COLORRATEBASE_Record),
    sizeof(COLORRATEDATABASE_Record),
    sizeof(MERCENARYINFOBASE_Record),
    sizeof(MERCENARYSKILLBASE_Record),
    sizeof(MERCENARYGROUPSKILLBASE_Record),
    sizeof(CHEATCHARBASE_Record),
    sizeof(CHEATCHARITEMBASE_Record),
    sizeof(SOUNDEFFECTBASE_Record),
    sizeof(SOUNDBGMBASE_Record),
    sizeof(CHARGEDITEMBASE_Record),
    sizeof(CHARGEDITEMPRODUCTBASE_Record),
};

static const char *const s_name[EXCELDATA_TABLE_COUNT] = {
    "CHARCLASSBASE",
    "STATUSINFOBASE",
    "STATUSASSIGNBASE",
    "STATUSDICEBASE",
    "ATTRINITBASE",
    "PORTRAITBASE",
    "PORTRAITCLASSBASE",
    "CHARACTERSTATEBASE",
    "CHARACTERSTATECHANGEBASE",
    "CONDITIONBASE",
    "EXPRESSBASE",
    "CONSTBASE",
    "STATUSBASE",
    "ITEMDATABASE",
    "ITEMCLASSBASE",
    "ITEMMIXLINKBASE",
    "MANAGEMBASE",
    "ITEMRARITYGRADEBASE",
    "ITEMGRADEBASE",
    "ITEMENCHANTBASE",
    "ITEMSTATICBASE",
    "ITEMRECOVERBASE",
    "ITEMBUFFBASE",
    "ITEMOPTINFOBASE",
    "ITEMSTATICOPTBASE",
    "DEALINFOBASE",
    "RECIPEBASE",
    "MIXTUREBASE",
    "ACTDATABASE",
    "ACTUNITBASE",
    "ACTTRANSMITBASE",
    "BUFFDATABASE",
    "BUFFUNITBASE",
    "ACTTRANSMIT_ADDBASE",
    "SKILLDESCBASE",
    "SKILLTRAINPOINTBASE",
    "SKILLTRAINBASE",
    "CHARACTERCOSTUMEGROUPBASE",
    "CHARACTERCOSTUMEBASE",
    "CHARACTERCOSTUMEPALETTEBASE",
    "IMAGEFILEBASE",
    "ANIMATIONAREABASE",
    "ANIMATIONTYPEBASE",
    "ANIMATIONDEFINEBASE",
    "MONSTERCOSTUMEBASE",
    "MONSKILLTYPEBASE",
    "MONSKILLBASE",
    "MONDATABASE",
    "MONAIINFOBASE",
    "QUESTDROPBASE",
    "NPCFUNCBASE",
    "NPCINFOBASE",
    "NPCFUNCLINKBASE",
    "NPCDESCBASE",
    "NPCABILITYBASE",
    "NPCCOSTUMEBASE",
    "MAPFEATUREINFOBASE",
    "MAPCOLORBASE",
    "MAPINFOBASE",
    "EVTINFOBASE",
    "EVTCONDBASE",
    "EVTCMDBASE",
    "EFFECTINFOBASE",
    "CHOICEBASE",
    "QUESTGROUPBASE",
    "QUESTINFOBASE",
    "QUESTLINKBASE",
    "QUESTCOMPLETEBASE",
    "QUESTOBJECTCHANGEBASE",
    "QUESTPREPAREBASE",
    "QUESTREWARDBASE",
    "QUESTGENBASE",
    "SYMBOLBASE",
    "TEXTDATABASE",
    "TIPBASE",
    "MONSTERDROPBASE",
    "OPENITEMBOXBASE",
    "DROPINFOBASE",
    "DROPDETAILINFOBASE",
    "DROPEVTBASE",
    "SOUNDINFOBASE",
    "HELPTEXTBASE",
    "MAXLEVELBASE",
    "INSTALLBASE",
    "CASHITEMGROUPBASE",
    "CASHITEMBASE",
    "ITEMPACKBASE",
    "PORTALINFOBASE",
    "ITEMDESCBASE",
    "COLORRATEBASE",
    "COLORRATEDATABASE",
    "MERCENARYINFOBASE",
    "MERCENARYSKILLBASE",
    "MERCENARYGROUPSKILLBASE",
    "CHEATCHARBASE",
    "CHEATCHARITEMBASE",
    "SOUNDEFFECTBASE",
    "SOUNDBGMBASE",
    "CHARGEDITEMBASE",
    "CHARGEDITEMPRODUCTBASE",
};

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : getenv("INOTIA_GAME_DAT");
    FILE *fp;
    long size;
    unsigned char *data;
    unsigned ntables, i, base;
    int failures = 0;

    if (path == NULL || (fp = fopen(path, "rb")) == NULL) {
        printf("SKIP: no decoded game.dat (pass a path or set INOTIA_GAME_DAT)\n");
        return 77;
    }
    fseek(fp, 0, SEEK_END);
    size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    data = (unsigned char *)malloc((size_t)size);
    if (data == NULL || fread(data, 1, (size_t)size, fp) != (size_t)size) {
        printf("FAIL: cannot read %s\n", path);
        fclose(fp);
        return 1;
    }
    fclose(fp);

    ntables = data[0] | (unsigned)data[1] << 8;
    if (ntables != EXCELDATA_TABLE_COUNT) {
        printf("FAIL: %u tables, expected %d\n", ntables, EXCELDATA_TABLE_COUNT);
        return 1;
    }
    base = 2 + 3 * (ntables + 1);
    for (i = 0; i < ntables; i++) {
        const unsigned char *p = data + 2 + 3 * i;
        unsigned long off = p[0] | (unsigned long)p[1] << 8 | (unsigned long)p[2] << 16;
        const unsigned char *rec = data + base + off;
        unsigned long count;
        unsigned recordSize;

        if (base + off + 6 > (unsigned long)size) {
            printf("FAIL: table %u header out of range\n", i);
            failures++;
            continue;
        }
        count = rec[0] | (unsigned long)rec[1] << 8 | (unsigned long)rec[2] << 16 | (unsigned long)rec[3] << 24;
        recordSize = rec[4] | (unsigned)rec[5] << 8;
        if (recordSize != s_recordSize[i]) {
            printf("FAIL: table %u %s: record size %u, struct %u\n", i, s_name[i], recordSize,
                   (unsigned)s_recordSize[i]);
            failures++;
        }
        if (base + off + 6 + count * recordSize > (unsigned long)size) {
            printf("FAIL: table %u %s: %lu records overrun the file\n", i, s_name[i], count);
            failures++;
        }
    }
    free(data);
    if (failures == 0)
        printf("OK: %u tables match their record structs\n", ntables);
    return failures != 0;
}
