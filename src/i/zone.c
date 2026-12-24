/* story mode sections: an objective and data per section, 0x232100 - 0x233BC8 */
#include "i.h"
#include "level.h"
#include "game.h"
#include "sections.h"
#include "actors.h"
#include "maths.h"
#include "rooms.h"
#include "net.h"
#include "paths.h"
#include "sound.h"
#include "weapons.h"
#include "random.h"
#include "system.h"
#include "hits.h"
#include "chrcalls.h"
#include "matchvars.h"
#include "gamecalls.h"
#include "netcalls.h"

char *sub_2274A0(int a, int b);
void sub_222140(int *objective, int event), sub_225A50(int *objective, int event);
int  sub_208030();
int  sub_389B0();
void  sub_9C520(int i, Vec3 *out);
void  sub_BEA30(Vec3 *pos, int room);
void  sub_227A30(void);
void  sub_227A50(int a);
void  sub_228130(int objective, int text, int b, int c, int easy, int normal, int hard);
#define ROUND16(n) (((n) + 15) & ~15)

static __inline void sectionEvent(Section *section, int index, Prop *prop)
{
    if (dword_74C3B0->handler)
        dword_74C3B0->handler(section, index, prop);
}

/* id of a path node by its number, -1 if there is none */
static __forceinline int nodeId(int num)
{
    if (num >= 8000 && num < 8350)
        return g_pathPickupNodes[num - 8000].id;
    if (num >= 8350 && num < 8370)
        return g_pathTempNodes[num - 8350].id;
    if (num >= 0 && num < dword_7B6664)
        return g_pathNodes[num].id;
    return -1;
}



/* the first section whose objective is not done, or the last one */
int sub_232100(void)
{
    int i;
    if (byte_7DE455 != 3)
        return 0;
    for (i = 0; i < dword_74C3B0->count; i++)
        if (!sub_2273C0(dword_74C3B0->sections[i].objective))
            return i;
    return dword_74C3B0->count - 1;
}

Section *sub_232150(void)
{
    int i;
    if (byte_7DE455 != 3)
        return 0;
    for (i = 0; i < dword_74C3B0->count; i++)
        if (!sub_2273C0(dword_74C3B0->sections[i].objective))
            return &dword_74C3B0->sections[i];
    return &dword_74C3B0->sections[dword_74C3B0->count - 1];
}

/* tell a player what his team has to do in this section: text 0 or 1 of the objective */
void sub_2321C0(Player *player)
{
    Section *section = sub_232150();
    Chr *chr = player->prop->chr;
    Objective *objective = &dword_78CECC[section->objective];

    if (chr->team == 1) {
        sub_12D350(player->controller, 3, sub_2274A0(objective->text[0], (int)objective), 1.0f);
        if (dword_79094C != 100)
            sub_1649E0(sub_461C0(objective->text[0]), 5);
    } else if (chr->team == 2) {
        sub_12D350(player->controller, 3, sub_2274A0(objective->text[1], (int)objective), 1.0f);
        if (dword_79094C != 100)
            sub_1649E0(sub_461C0(objective->text[1]), 5);
    }
}

/* The sections of a mission with several machines. The one that decides works out for each section which parts are done, one bit each,
   0x8000 for all of it and a random number beside that; everybody then carries out what is new since the last time.
   Oddities of the original: pick-ups count as one part here and are not counted on below, so the bits of what follows them are not
   the same in both halves; and a pick-up that is not found is written to all the same.
   NONMATCHING: registers: the keyed prop (cases 3 and 4 of the second half) in esi for eax, number and list (case 7) exchanged in ebx and ebp;
   there the store of state->unk20 stands early too. Constants, calls and stores are the same.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (59 runs the same, none different, 11 to 28% executed);
   on made-up valid records 1,475 runs the same, 25 end in both at the write to a pick-up that is not found, 99% of the code (evidence, not a verdict) */
void sub_232270(void)
{
    int i, j, k;

    if (netIsHost()) {
        for (i = 0; i < dword_74C3B0->count; i++) {
            Section *section = &dword_74C3B0->sections[i];
            unsigned short was = section->done & 0x83FF;
            unsigned short now = 0;

            switch (section->kind) {
            case 0: {
                ObjTargets *targets = dword_78CECC[section->objective].targets;

                for (k = 0; k < 10; k++)
                    if (!targets->prop[k] || targets->prop[k]->health < 0.0f)
                        now |= 1 << k;
                break;
            }
            case 2: {
                ObjTargets *targets = dword_78CECC[section->objective].targets;

                for (k = 0; k < 10; k++)
                    if (targets->prop[k] && targets->prop[k]->keyed->on)
                        now |= 1 << k;
                break;
            }
            case 3: {
                int shift = 0, parts = 0;
                ScriptTargets *targets = sub_33ADE0(i);
                int count = targets->count;

                for (j = 0; j < count; j++) {
                    ScriptTarget *target = &targets->list[j];
                    int done = 0;

                    switch (target->action->verb) {
                    case 1:
                    case 2: {
                        ScriptArea *area = sub_3397F0(sub_3383A0(target->index)->index);

                        for (k = 0; k < area->count; k++)
                            if (area->inside[k])
                                done |= 1 << k;
                        parts = area->count;
                        break;
                    }
                    case 8:
                    case 9: {
                        LevelSetup *level = sub_6A850(dword_79094C);
                        EditorGroup *group = &level->groups[sub_3383A0(target->index)->index];
                        int item = group->item;
                        int type = word_524F58[item].unk08;
                        int kind = sub_2F7990(item);
                        int bit = 0;

                        for (k = 0; k < g_numPickups; k++) {
                            Pickup *p = &g_pickups[k];

                            if (p->rule->flags & 0x100 && p->type == type && p->kind == kind) {
                                if (!(p->prop->flags & 2))
                                    done |= 1 << bit;
                                bit++;
                            }
                        }
                        parts = 1;
                        break;
                    }
                    case 7:
                        if (sub_3383A0(target->index)->flags & 0x10)
                            done = 1;
                        parts = 1;
                        break;
                    case 0:
                    case 3:
                    case 4:
                        if (sub_33B000(target))
                            done = 1;
                        parts = 1;
                        break;
                    }
                    now |= done << shift;
                    shift += parts;
                }
                break;
            }
            }
            if (sub_2273C0(section->objective))
                now |= 0x8000;
            if (now != was) {
                if (sub_2273C0(section->objective))
                    now |= (unsigned char)((syncRand() * 2.3283064e-10f) * 31.0f + 0.5f) << 10;
                dword_74C3B0->sections[section->objective].done = now;
            }
        }
    }
    for (i = 0; i < dword_74C3B0->count; i++) {
        Section *section = &dword_74C3B0->sections[i];

        if (dword_74C3B0->sections[section->objective].done != dword_74C3B0->sections[section->objective].shown) {
            unsigned short now = section->done & 0x83FF;
            unsigned short was = section->shown & 0x83FF;

            switch (section->kind) {
            case 0: {
                ObjTargets *targets = dword_78CECC[section->objective].targets;

                for (k = 0; k < 10; k++)
                    if (!((was >> k) & 1) && ((now >> k) & 1))
                        sectionEvent(section, k, targets->prop[k]);
                break;
            }
            case 2: {
                ObjTargets *targets = dword_78CECC[section->objective].targets;

                for (k = 0; k < 10; k++) {
                    if (targets->prop[k]) {
                        KeyedProp *keyed = targets->prop[k]->keyed;

                        if (((was >> k) & 1) != ((now >> k) & 1)) {
                            sectionEvent(section, k, targets->prop[k]);
                            if (((now >> k) & 1) && !keyed->on)
                                sub_B80A0(keyed);
                            if (!((now >> k) & 1) && keyed->on)
                                sub_B80A0(keyed);
                        }
                    }
                }
                break;
            }
            case 3: {
                int bit = 0;
                ScriptTargets *targets = sub_33ADE0(i);
                int count;

                if (!targets)
                    return;
                count = targets->count;
                for (j = 0; j < count; j++) {
                    ScriptTarget *target = &targets->list[j];
                    int done = sub_33B000(target);
                    unsigned short old = was >> bit;
                    unsigned short new = now >> bit;

                    switch (target->action->verb) {
                    case 0: {
                        Prop *prop = target->prop;
                        int destroy = 0;

                        if (!(new & 1) && (old & 1)) {
                            if (done)
                                destroy = 1;
                            sectionEvent(section, j, prop);
                        } else if ((new & 1) && !(old & 1)) {
                            if (!done)
                                destroy = 1;
                            sectionEvent(section, j, prop);
                        }
                        if (destroy) {
                            Damage hit;

                            sub_B91F0(&hit);
                            hit.target = prop;
                            hit.weapon = hit.attacker = g_players[sub_356800(0)].prop;
                            hit.amount = prop->health * 2.0f;
                            hit.unk14 = hit.type = 3;
                            sub_BB6C0(&hit);
                        }
                        bit++;
                        break;
                    }
                    case 3:
                    case 4: {
                        Prop *prop = target->prop;
                        int change = 0, on = 0;

                        if (!(new & 1) && (old & 1)) {
                            if (done)
                                change = 1;
                            sectionEvent(section, j, prop);
                        } else if ((new & 1) && !(old & 1)) {
                            if (!done) {
                                on = 1;
                                change = 1;
                            }
                            sectionEvent(section, j, prop);
                        }
                        if (change && prop) {
                            KeyedProp *keyed = prop->keyed;

                            if (on) {
                                if (!keyed->on)
                                    sub_B80A0(keyed);
                            } else {
                                if (keyed->on)
                                    sub_B80A0(keyed);
                            }
                        }
                        bit++;
                        break;
                    }
                    case 7:
                        if (done && !(new & 1))
                            break;
                        if ((new & 1) && !(old & 1) && !done) {
                            Prop *prop = 0;
                            ScriptState *state = sub_3383A0(target->index);
                            EditorGroup *group = &dword_74C36C->groups[target->action->group];
                            int type = word_524F58[group->item].unk08;
                            int kind = sub_2F7990(group->item);
                            int number = sub_3384F0(type, 0, 0, kind);
                            Pickup **list = memAlloc(ROUND16(number * sizeof(Pickup *)), 0);

                            sub_3384F0(type, list, 0, kind);
                            for (k = 0; k < number; k++) {
                                Prop *other = list[k]->prop;

                                if (state->value == nodeId(other->pickup->unk3C)) {
                                    if (other->flags & 3)
                                        prop = other;
                                    break;
                                }
                            }
                            sectionEvent(section, j, prop);
                            state->unk20 = 1;
                            state->flags |= 0x10;
                            prop->flags &= ~3;
                            memFree(list);
                        }
                        bit++;
                        break;
                    case 8:
                    case 9: {
                        ScriptState *state = sub_3383A0(target->index);
                        EditorGroup *group = &dword_74C36C->groups[target->action->group];
                        int type = word_524F58[group->item].unk08;
                        int kind = sub_2F7990(group->item);
                        int number = sub_3384F0(type, 0, 1, kind);
                        Pickup **list = memAlloc(ROUND16(number * sizeof(Pickup *)), 0);

                        sub_3384F0(type, list, 1, kind);
                        for (k = 0; k < number; k++) {
                            Prop *prop = list[k]->prop;

                            if ((new & (1 << k)) && !(old & (1 << k))) {
                                sectionEvent(section, j, prop);
                                if (prop->flags & 3) {
                                    state->unk20 = 1;
                                    state->flags |= 0x10;
                                    prop->flags &= ~3;
                                }
                            }
                        }
                        memFree(list);
                        break;
                    }
                    case 1:
                    case 2: {
                        int reached = 0;
                        ScriptState *state = sub_3383A0(target->index);
                        ScriptArea *area = sub_3397F0(state->index);

                        for (k = 0; k < area->count; k++) {
                            if ((new & (1 << k)) && !(old & (1 << k))) {
                                sectionEvent(section, j, 0);
                                if (!area->inside[k]) {
                                    area->inside[k] = 1;
                                    reached++;
                                }
                                if (target->action->verb == 1 || reached == area->count) {
                                    state->unk20 = 1;
                                    state->state = 1;
                                }
                            }
                            bit++;
                        }
                        break;
                    }
                    }
                }
                break;
            }
            }
            if (now & 0x8000) {
                sectionEvent(section, 15, 0);
                sub_2274C0(section->objective, 0.0f);
            }
            dword_74C3B0->sections[section->objective].shown = dword_74C3B0->sections[section->objective].done;
        }
    }
}

void sub_232E30(Prop *prop)
{
    prop->flags |= 0x10;
    prop->health = 4.0f;
}

static __inline int sectionOf(int objective)
{
    int i;

    for (i = 0; i < dword_74C3B0->count; i++) {
        if (dword_74C3B0->sections[i].objective == objective)
            return i;
    }
    return -1;
}

/* event 15 of the objective of a section on an edited map */
void sub_232E50(int *objective, int event)
{
    if (event == 15) {
        int section = sectionOf(*objective);

        if (section != -1)
            sub_33B040(section);
    }
}

/* the function of the level that hears of the events of the sections */
void *sub_232EA0(void)
{
    switch (dword_79094C) {
    case 29:
        return sub_208030;
    case 27:
        return sub_222140;
    case 48:
        return sub_389B0;
    case 59:
        return sub_225A50;
    case 100:
        return sub_232E50;
    }
    return 0;
}

/* where the characters should go in this section: path nodes, points and props, as many as max. Returns how many. */
int sub_232F40(int *nodes, Vec3 *points, Prop **props, int max)
{
    Section *section = sub_232150();
    Objective *objective = &dword_78CECC[section->objective];

    switch (section->kind) {
    case 0: {
        ObjTargets *targets = objective->targets;
        int count = 0;
        int i;

        for (i = 0; i < 10 && count < max; i++) {
            Prop *prop = targets->prop[i];

            if (prop && prop->health > 0.0f) {
                if (nodes)
                    nodes[count] = prop->unk110;
                if (points) {
                    points[count].x = prop->centre.x + prop->pos.x;
                    points[count].y = prop->centre.y + prop->pos.y;
                    points[count].z = prop->centre.z + prop->pos.z;
                }
                if (props)
                    props[count] = prop;
                count++;
            }
        }
        return count;
    }
    case 2: {
        ObjTargets *targets = objective->targets;
        int count = 0;
        int i;

        for (i = 0; i < 10 && count < max; i++) {
            Prop *prop = targets->prop[i];

            if (prop) {
                KeyedProp *keyed = prop->keyed;

                if (!keyed->on) {
                    if (nodes)
                        nodes[count] = keyed->node;
                    if (points) {
                        Vec3 pos;

                        if (keyed->unk50 >= 0) {
                            Vec3 *point = (Vec3 *)sub_12E90(prop, keyed->unk50);
                            float m[16];

                            pos.x = point->x;
                            pos.y = point->y;
                            pos.z = point->z;
                            sub_153440(m, prop->heading * 0.017453292f);
                            matRotateVec(m, &pos);
                            pos.x = prop->pos.x + pos.x;
                            pos.y = prop->pos.y + pos.y;
                            pos.z = prop->pos.z + pos.z;
                        } else {
                            pos.x = prop->centre.x + prop->pos.x;
                            pos.y = prop->centre.y + prop->pos.y;
                            pos.z = prop->centre.z + prop->pos.z;
                        }
                        points[count].x = pos.x;
                        points[count].y = pos.y;
                        points[count].z = pos.z;
                    }
                    if (props)
                        props[count] = prop;
                    count++;
                }
            }
        }
        return count;
    }
    case 1: {
        Vec3 pos;

        sub_9C520(S32(section, 0x78), &pos);
        if (nodes)
            *nodes = sub_9BCF0(&pos, 0.0f);
        if (points) {
            points->x = pos.x;
            points->y = pos.y;
            points->z = pos.z;
        }
        if (props)
            *props = 0;
        return 1;
    }
    case 3:
        return sub_33B650(nodes, points, props, max);
    }
    return 0;
}

/* the one of these nodes that is nearest to a node, -1 when there is none */
int sub_233250(int node)
{
    int nodes[10];
    int count = sub_232F40(nodes, 0, 0, 10);
    float best = 3.4028235e38f;
    int found = -1;
    int area = sub_9D4A0(pathGetNode(node));
    int i;

    for (i = 0; i < count; i++) {
        float distance = sub_275F40(area, sub_9D4A0(pathGetNode(nodes[i])));

        if (found == -1 || distance < best) {
            found = nodes[i];
            best = distance;
        }
    }
    return found;
}

static __forceinline int countBroken(Objective *objective, int *who, int *number)
{
    ObjTargets *targets = objective->targets;
    int done = 0;
    int count = 0;
    int i;

    for (i = 0; i < 10; i++) {
        Prop *prop = targets->prop[i];

        if (prop && prop->health <= 0.0f) {
            Prop *attacker = objFromId(&prop->unk214);

            if (attacker && attacker->player)
                who[count++] = attacker->player->num;
            done++;
        } else {
            break;
        }
    }
    *number = count;
    return done;
}

static __forceinline int isDone(Objective *objective, int *who, int *number)
{
    ObjTargets *targets = objective->targets;
    int count = 0;
    int total = 0;
    int done = 0;
    int i;

    for (i = 0; i < 10; i++) {
        Prop *prop = targets->prop[i];

        if (!prop)
            break;
        if (prop->keyed->on) {
            if (prop->keyed->user->player)
                who[count++] = prop->keyed->user->player->num;
            done++;
        }
        total++;
    }
    *number = count;
    return total == done;
}


/* the function of each section's objective. event 4: another section begins, its pickups appear. event 3, each tick: is it done? */
void sub_2332F0(Objective *objective, int event)
{
    switch (event) {
    case 4: {
        Section *section = sub_232150();
        Player *player = dword_7B0C7C;
        int i;

        if (dword_78CECC[section->objective].number == objective->number)
            break;
        if (netIsActive() && netIsHost()) {
            for (i = 0; i < g_numPlayers; i++) {
                Player *p = &g_players[i];
                Chr *chr = p->prop->chr;

                if (sub_3568C0(chr->index)) {
                    p->unk1504 = sub_6C1E0(chr, 0);
                    sub_35A090(p);
                }
            }
        }
        for (i = 0; i < g_numPlayers; i++) {
            dword_7B0C7C = &g_players[i];
            if (dword_7B0C7C->controller > -1)
                sub_2321C0(dword_7B0C7C);
        }
        for (i = 0; i < section->numPickups; i++) {
            Prop *prop = propFindByName(section->pickups[i]);

            if (prop) {
                Pickup *pickup = prop->pickup;

                if (pickup) {
                    pickup->unk10 &= ~2;
                    if (pickup->kind == 0x800) {
                        prop->flags |= 2;
                        pickup->unkD4->flags |= 1;
                    } else {
                        prop->flags |= 3;
                    }
                    if (byte_7DE455 != 10 && g_roomVisible[prop->roomNum]) {
                        Vec3 pos;

                        pos.x = pickup->home.x;
                        pos.y = pickup->home.y;
                        pos.z = pickup->home.z;
                        pos.y += 1.0f;
                        sub_BEA30(&pos, prop->roomNum);
                    }
                }
            }
        }
        dword_7B0C7C = player;
        break;
    }
    case 3: {
        Section *section = &dword_74C3B0->sections[objective->number];
        int who[16];
        int i, j;

        if (section != sub_232150() || objective->state == 5 || objective->state == 4 || !netIsHost())
            break;
        if (section->kind == 1) {
            for (i = 0; i < g_numPlayers; i++) {
                Prop *prop = g_players[i].prop;

                if (prop->health > 0.0f) {
                    Chr *chr = prop->chr;

                    if (chr->team == 1 && (!netIsActive() || (sub_3568C0(chr->index) && (dword_774180[unk_777240[i].client->index].flags & 0x10)))) {
                        int area = sub_9D4A0(pathGetNode(chr->node));

                        for (j = 0; j < section->numAreas; j++) {
                            if (area == section->areas[j]) {
                                statAdd(81, i, 1.0f);
                                sub_2274C0(objective->number, 0.0f);
                            }
                        }
                    }
                }
            }
            for (i = g_numPlayers; i < dword_74C37C; i++) {
                Chr *chr = dword_7A3580[i];

                if (chr->team == 1 && chr->prop->health > 0.0f) {
                    int area = sub_9D4A0(pathGetNode(chr->node));

                    for (j = 0; j < section->numAreas; j++) {
                        if (area == section->areas[j])
                            sub_2274C0(objective->number, 0.0f);
                    }
                }
            }
        } else if (section->kind == 0) {
            int count;
            int done;

            done = countBroken(objective, who, &count);
            if (done != objective->progress) {
                objective->progress = done;
                if (objective->goal - done == 0) {
                    sub_2274C0(objective->number, 0.0f);
                    for (i = 0; i < count; i++)
                        statAdd(81, who[i], 1.0f);
                }
            }
        } else if (section->kind == 2) {
            int count;

            if (isDone(objective, who, &count)) {
                sub_2274C0(objective->number, 0.0f);
                for (i = 0; i < count; i++)
                    statAdd(81, who[i], 1.0f);
            }
        } else if (section->kind == 3) {
            if (sub_33F980())
                sub_2274C0(objective->number, 0.0f);
        }
        break;
    }
    }
}

/* the sections of the level: an objective for each, and the path nodes where the teams start */
void sub_2338D0(void)
{
    LevelSetup *level = sub_6A850(dword_79094C);
    int i;

    if (!level || byte_7DE455 != 3)
        return;
    dword_74C3B0->count = 0;
    dword_74C3B0->handler = sub_232EA0();
    for (i = 0; i < level->numSections; i++) {
        SectionSetup *setup = &level->sections[i];
        int n = setup->unk04;
        int j = 0, k = 0;

        dword_74C3B0->sections[n].objective = n;
        dword_74C3B0->sections[n].unk0C = 0;
        dword_74C3B0->sections[n].unk0E = 0;
        dword_74C3B0->sections[n].numPickups = 0;
        dword_74C3B0->sections[n].done = 0;
        dword_74C3B0->sections[n].shown = 0;
        dword_74C3B0->sections[n].unk98 = 0;
        dword_74C3B0->sections[n].kind = setup->unk14;
        dword_74C3B0->count++;
        sub_228130(setup->unk04, setup->unk08, setup->unk0C, setup->unk10, 0, 0, 0);
        switch (setup->unk14) {
        case 1:
            dword_74C3B0->sections[n].areas[0] = setup->unk1C;
            dword_74C3B0->sections[n].numAreas++;
            break;
        case 0:
            sub_227A30();
            sub_227880(setup->unk18);
            break;
        case 2:
            sub_227880(setup->unk18);
            break;
        }
        for (; j < 16; j++) {
            if (setup->nodesB[j] > 0) {
                dword_74C3B0->sections[n].nodesB[j] = setup->nodesB[j];
                dword_74C3B0->sections[n].unk0E++;
            }
        }
        for (; k < 16; k++) {
            if (setup->nodesA[k] > 0) {
                dword_74C3B0->sections[n].nodesA[k] = setup->nodesA[k];
                dword_74C3B0->sections[n].unk0C++;
            }
        }
        sub_227A50((int)sub_2332F0);
    }
}
