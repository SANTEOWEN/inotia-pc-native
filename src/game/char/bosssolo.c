/* bosssolo.c - see bosssolo.h. */
#include "game/char/bosssolo.h"

#include "game/char/mastermode.h"
#include "game/char/player.h"
#include "game/sys/math.h"

static int bosssolo_IsSlowed(const CHAR *pChar)
{
    return MASTERMODE_IsBoss(pChar) && pChar->nTeam != CHAR_TEAM_PARTY && PARTY_GetSize() < 2;
}

int BOSSSOLO_GetMoveSpeed(const CHAR *pChar, int nSpeed)
{
    return bosssolo_IsSlowed(pChar) ? MATH_Min(nSpeed, BOSSSOLO_MOVE_MAX) : nSpeed;
}

int BOSSSOLO_GetAttackFrame(const CHAR *pChar, int nFrames)
{
    return bosssolo_IsSlowed(pChar) ? MATH_Max(nFrames, BOSSSOLO_ATTACK_MIN) : nFrames;
}
