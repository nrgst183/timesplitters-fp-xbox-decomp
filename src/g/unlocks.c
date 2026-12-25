/* flags: /Ob1 */
/* which levels, characters, weapons and challenges the player may use */

/* one unlock condition; tables of these sit in the menu data */
#include "level.h"
#include "profile.h"
#include "text.h"
#include "game.h"
#include "weapons.h"
#include "modes.h"
#include "net.h"
#include "rules.h"


extern Cond  dword_4D21F8[20], dword_4FCE08[5];

int   sub_1CCEB0(int kind);                   /* debug switch, see buttonCodes.c */
Progress *sub_69630(void);
int   sub_1CD3E0(Cond *cond, int);
int   sub_1CD920(int);
int sub_3567C0(void);

int sub_1CD040(void)
{
    int i, mask = 0;

    for (i = 0; i < 13; i++)
        if (sub_1CD940(i))
            mask |= 1 << i;
    return mask;
}

int sub_1CD070(void)
{
    return 3147;
}

int sub_1CD080(void)
{
    return dword_790954;
}

int sub_1CD090(int flags)
{
    int i, mask = 0;

    for (i = 0; i < 13; i++)
        if (dword_4FCC80[i].flags & flags)
            mask |= 1 << i;
    return mask;
}

int sub_1CD0C0(int cheat)
{
    return dword_4FCC80[cheat].flags;
}

void sub_1CD0D0(int cheat)
{
    dword_790954 |= 1 << cheat;
}

void sub_1CD0F0(int cheat)
{
    dword_790954 &= ~(1 << cheat);
}

void sub_1CD110(void)
{
    dword_790958 = dword_790954 = 0;
}

int sub_1CD120(void)
{
    int i, j, n;
    int count = 0;

    for (i = 0; i < 13; i++) {
        if (sub_1CD940(i)) {
            if (i == 12) {
                n = 0;
                for (j = 0; j < 5; j++)
                    if (sub_1CD920(j))
                        n++;
                if (n > 0)
                    count++;
            } else
                count++;
        }
    }
    return count;
}

/* cheats allowed in the current kind of game */
void sub_1CD170(void)
{
    dword_790958 = 0;
    if (dword_79094C == 103 || dword_79094C == 101 || (g_gameFlags & 0x8800040))
        return;
    if (byte_7DE455 == 10)
        dword_790958 = sub_1CD090(4);
    else if (netIsActive())
        dword_790958 = 0;
    else
        dword_790958 = sub_1CD090(2);
}

void sub_1CD1E0(void)
{
    if (g_gameFlags & 0x800040)
        dword_790958 = 0;
    else
        sub_1CD170();
}

void sub_1CD200(int on)
{
    int i, j;
    int value = on ? -1 : 0;

    for (i = 0; i < 3; i++) {
        sub_69900(0)->levels[0][i] = value;
        sub_69900(0)->levels[1][i] = value;
    }
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            sub_69900(0)->challenges[i][j] = value;
    for (i = 0; i < 48; i++)
        (&sub_69900(0)->best[0][0])[i].value = 4;
    sub_69900(0)->unlocked = value;
}

int sub_1CD2A0(int unused)
{
    switch (unused) {
    case 0:
    case 1:
    case 2:
        return 1;
    }
    return 1;
}

/* medal -1 accepts any */
int challengeWon(int id, int medal)
{
    int i;
    int word = id >> 5;
    int bit = id % 32;

    if (medal == -1) {
        for (i = 1; i < 5; i++)
            if (sub_69630()->challenges[i - 1][word] & (1 << bit))
                return 1;
        return 0;
    }
    return (sub_69630()->challenges[medal - 1][word] & (1 << bit)) != 0;
}

int challengeSetWon(int set, int medal)
{
    ChallengeSet *s = sub_22E070(set);
    int i = 0;
    int won = 1;

    for (; i < s->count; i++) {
        int id = s->ids[i];
        if (!challengeWon(id, medal))
            won = 0;
    }
    return won;
}

int levelFinished(int level, int difficulty, int exact, int mode)
{
    if (!exact && (sub_69630()->levels[1][difficulty] & (1 << level)))
        return 1;
    return (sub_69630()->levels[mode][difficulty] & (1 << level)) != 0;
}

int sub_1CD3E0(Cond *cond, int unused)
{
    int i, n, id;

    if (!sub_696D0(sub_356870(0)))
        return 0;
    if (cond->type && g_allUnlocked)
        return 1;
    switch (cond->type) {
    case 0:
        return 0;
    case 3:
        return levelFinished(12, cond->difficulty, 0, cond->mode);
    case 2:
        return levelFinished(cond->index, cond->difficulty, 0, cond->mode);
    case 5:
        return challengeWon(cond->index, cond->difficulty);
    case 4:
        return challengeSetWon(cond->index, cond->difficulty);
    case 6:
        n = 0;
        for (i = 0; i < 7; i++)
            if (challengeSetWon(i, cond->difficulty))
                n++;
        return n >= cond->index;
    case 8:
        for (i = 0; i < 9; i++)
            if (sub_22E070(i + 7)->type == cond->index && !challengeSetWon(i + 7, cond->difficulty))
                return 0;
        return 1;
    case 1:
        return 1;
    case 7:
        n = 1;
        if (cond->list)
            for (i = 0; (id = cond->list[i]) != -1; i++)
                if (!challengeSetWon(id, cond->difficulty))
                    n = 0;
        return n;
    }
    return 0;
}

int sub_1CD560(int feature)
{
    if (g_allUnlocked)
        return 1;
    return (sub_69630()->unlocked & (1 << feature)) != 0;
}

void sub_1CD590(int feature)
{
    int i;
    int bit = 1 << feature;

    for (i = 0; i < dword_5236C4; i++)
        sub_69900(i)->unlocked |= bit;
}

/* text that explains how to meet a condition */
char *sub_1CD5D0(Cond *cond, char *dst)
{
    int id;
    char *name;

    switch (cond->type) {
    case 0:
        return 0;
    case 2:
        if (cond->mode)
            return 0;
        {
            LevelInfo *level = &word_4D1AC0[cond->index];
            switch (cond->difficulty) {
            case 1:  id = 5759; break;
            case 2:  id = 5760; break;
            default: id = 5758; break;
            }
            name = textToUpper(sub_3D7B0(level->nameId));
        }
        sub_3D7F0(dst, sub_3D7B0(id), "s", name);
        return dst;
    case 3:
        if (cond->mode)
            return sub_3D7B0(5765);
        switch (cond->difficulty) {
        case 1:  return sub_3D7B0(5763);
        case 2:  return sub_3D7B0(5764);
        default: return sub_3D7B0(5762);
        }
    case 4: {
        ChallengeSet *s = sub_22E070(cond->index);
        id = cond->index >= 7 ? 5747 : 5743;
        sub_3D7F0(dst, sub_3D7B0(id), "s", textToUpper(sub_3D7B0(s->nameId)));
        return dst;
    }
    case 5:
        name = sub_3D7B0(gameModeGetDef(cond->index)->nameId);
        if (cond->index < 21) {
            switch (cond->difficulty) {
            case 2:  id = 5741; break;
            case 3:  id = 5742; break;
            default: id = 5740; break;
            }
        } else {
            switch (cond->difficulty) {
            case 2:  id = 5745; break;
            case 3:  id = 5746; break;
            default: id = 5744; break;
            }
        }
        sub_3D7F0(dst, sub_3D7B0(id), "s", textToUpper(name));
        return dst;
    case 6:
        switch (cond->difficulty) {
        case 2:  return sub_3D7B0(5767);
        case 3:  return sub_3D7B0(5768);
        default: return sub_3D7B0(5766);
        }
    case 8:
        id = 0;
        switch (cond->difficulty) {
        default:
            switch (cond->index) {
            case 0: id = 5748; break;
            case 1: id = 5751; break;
            case 2: id = 5754; break;
            }
            break;
        case 3:
            switch (cond->index) {
            case 0: id = 5750; break;
            case 1: id = 5753; break;
            case 2: id = 5756; break;
            }
            break;
        case 2:
            switch (cond->index) {
            case 0: id = 5749; break;
            case 1: id = 5752; break;
            case 2: id = 5755; break;
            }
            break;
        }
        return sub_3D7B0(id);
    }
    return 0;
}

int sub_1CD890(int level, int unused, int mode)
{
    Cond cond;

    if (sub_1CCEB0(1))
        return 1;
    if (level == 0)
        return 1;
    cond.type = 2;
    cond.index = level - 1;
    cond.difficulty = 0;
    cond.mode = mode;
    return sub_1CD3E0(&cond, 1);
}

int sub_1CD8F0(Cond *cond)
{
    return sub_1CD3E0(cond, 0);
}

int sub_1CD900(int i)
{
    return sub_1CD3E0(&dword_4D21F8[i], 0);
}

int sub_1CD920(int i)
{
    return sub_1CD3E0(&dword_4FCE08[i], 0);
}

int sub_1CD940(int cheat)
{
    Cond *cond = &dword_4FCC80[cheat].cond;

    if (cond->type == 0)
        return 0;
    if (sub_1CCEB0(5))
        return 1;
    return sub_1CD3E0(cond, 0);
}

int sub_1CD980(int a, int b)
{
    Cond *cond = sub_2BE5E0(a, b);

    if (!cond || cond->type == 0)
        return 0;
    if (sub_1CCEB0(4))
        return 1;
    return sub_1CD3E0(cond, 0);
}

int sub_1CD9D0(int i)
{
    return sub_1CD3E0(&dword_4FA128[i].cond, 0);
}

int sub_1CD9F0(int i)
{
    if (sub_1CCEB0(2))
        return 1;
    return sub_1CD3E0(&dword_4D2388[i].cond, 0);
}

int sub_1CDA20(int set)
{
    int open;
    ChallengeSet *s = sub_22E070(set);

    if (set < 7)
        open = sub_1CCEB0(3);
    else
        open = sub_1CCEB0(2);
    if (open)
        return 1;
    return sub_1CD3E0(&s->cond, 0);
}

int sub_1CDA70(int id, int set)
{
    if (g_allUnlocked)
        return 1;
    if (id < 21) {
        if (sub_1CCEB0(3))
            return 1;
    } else {
        if (sub_1CCEB0(2))
            return 1;
    }
    if (sub_1CDA20(set)) {
        ModeDef *challenge = gameModeGetDef(id);
        return sub_1CD3E0(&challenge->cond, 0);
    }
    return 0;
}

int sub_1CDAE0(void) { return sub_3567C0(); }
