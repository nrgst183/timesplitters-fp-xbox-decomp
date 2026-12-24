/* 0x25EA50 - 0x25F9B6, bots and objectives of a level */
#include "actors.h"
#include "game.h"
#include "level.h"
#include "menu.h"
#include "chrcalls.h"
#include "gamecalls.h"


void debugNull();
int  igcsExists(int id);
int  sub_66570(void);
PathNode *sub_25C5C0(PathNode *);

void sub_25EA50(void)
{
    int id = sub_66570();
    int a = sub_61EE0(0);
    int b = sub_66560();
    int node, player;
    if (!igcsExists(id)) {
        if (b == a) {
            node = g_chrs[0].node;
            player = 1;
        } else {
            node = g_chrs[1].node;
            player = 0;
        }
        node = pathGetNodeNum(sub_25C5C0(&g_pathNodes[node]));
        sub_25C440(player, node, 2, 1, 1);
    }
}

/* how many of a kind are done; *need gets how many there should be */
int sub_25F370(int kind, int *need)
{
    int i;
    int total = 0, done = 0, chrs = 0;
    int count = dword_74C36C->numObjectives;    /* number of objectives */
    for (i = 0; i < count; i++) {
        if (dword_7BC5C0[i] == kind) {
            ChrDef *def = &dword_74C36C->objectives[i];
            ObjectiveState *state = &dword_7A2820[i];
            if (sub_6C890(def->unk0C, def->unk2C)) {
                if (def->maxMade == 0x7FFFFFFF)
                    total += state->unk00[0];
                else
                    total += def->maxMade;
                done += state->unk00[2];
            }
        }
    }
    for (i = g_numPlayers; i < dword_74C37C; i++) {
        Chr *chr = dword_7A3580[i];
        if (chr->def->type == kind) {
            if (((byte_7DE455 == 10 ? chr->flags10 : chr->flags18) & 1) || (chr->flags24 & 8))
                chrs++;
        }
    }
    if (need)
        *need = total;
    return chrs + done;
}

/* done when the objective it depends on is done, or its character is */
void sub_25F520(int n)
{
    ChrDef *def = &dword_74C36C->objectives[n];
    ObjectiveState *state = &dword_7A2820[n];
    int i;
    sub_1622C0(n);
    if (state->done == 1)
        return;
    for (i = 0; i < dword_74C36C->numObjectives; i++) {
        ChrDef *other = &dword_74C36C->objectives[i];
        if (other->team == def->unk34) {
            ObjectiveState *s = &dword_7A2820[i];
            if (sub_6C890(other->unk0C, other->unk2C)) {
                if (s->unk00[2] == 1)
                    state->done = 1;
                else {
                    Prop *p = propFindByName(def->unk34);
                    if (p) {
                        Chr *chr = p->chr;
                        if (chr->def->team == def->unk34 && sub_174E0(chr, 1))
                            state->done = 1;
                    }
                }
                return;
            }
        }
    }
}

/* create the characters of a level; the first loop only loads what they need */
void sub_25F830(void)
{
    int i, type;
    int info;
    dword_7A2958 = dword_74C36C->numBots;
    for (i = 0; i < sub_6BC00(); i++) {
        sub_6BC50(i, &type, &info);
        if (type != -1 && !sub_D7640(type)) {
            Prop *p = sub_DAC30(type, info, g_numPlayers + i, 0.0f, 0.0f, 0.0f, 0.0f, -1, 0, -1);
            Chr *chr = p->chr;
            chr->flags18 = 0;
            chr->flags10 = 0;
            p->flags &= ~0x61;
            sub_DAAE0(chr);
            if (chr->unkBC4) {
                propFree(chr->unkBC4);
                chr->unkBC4 = 0;
            }
            propFree(p);
            chr->prop = 0;
        }
    }
    for (i = 0; i < dword_74C36C->numBots; i++) {
        ChrDef *def = &dword_74C36C->bots[i];
        int kind;
        int look;
        sub_6BC50(def->unk16, &kind, &look);
        dword_7A2D00[i] = sub_DAC30(kind, look, g_numPlayers + i, 0.0f, 0.0f, 0.0f, 0.0f, def->node, 1, -1);
        dword_7A2D00[i]->chr->def = def;
        dword_7A2D00[i]->chr->group = 0;
        propSetName(def->team, dword_7A2D00[i]);
        sub_D7570(dword_7A2D00[i]->chr);
    }
    debugNull();
}
