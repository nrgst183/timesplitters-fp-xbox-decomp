#include <string.h>
#include "actors.h"
#include "maths.h"
#include "sound.h"
#include "game.h"

/* mouth movement for spoken lines, derived from the text of the line */

typedef struct MouthKey {
    float time;                 /* 0..1 over the whole line */
    unsigned char open;
} MouthKey;

typedef struct LipSync {
    int   numKeys;              /* 0x000 0 = free */
    int   key;                  /* 0x004 */
    float time;                 /* 0x008 */
    float rate;                 /* 0x00C 1 / length in seconds */
    MouthKey keys[128];         /* 0x010 */
    int   sound;                /* 0x410 */
} LipSync;


extern LipSync g_lipSyncs[3];

void  emitterHandleRelease(struct Emitter **handle);

static __inline float absf(float x)
{
    int i = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&i;
}

static __inline void lipSyncFree(LipSync **p)
{
    if (*p)
        (*p)->numKeys = 0;
    *p = 0;
}

void sub_1CB240(void)
{
    memset(g_lipSyncs, 0, sizeof(g_lipSyncs));
}

void lipSyncUpdate(Chr *chr)
{
    if (!chr->lipSync)
        return;
    if (chr->lipSync->sound >= 0 && sub_45540(chr->lipSync->sound) && sub_45500(chr->lipSync->sound)) {
        float dt = 1.0f / dword_4E8CEC;
        chr->lipSync->time += dt * chr->lipSync->rate * dword_4E794C;
        while (chr->lipSync->time >= chr->lipSync->keys[chr->lipSync->key + 1].time) {
            chr->lipSync->key++;
            if (chr->lipSync->key >= chr->lipSync->numKeys - 1) {
                emitterHandleRelease((struct Emitter **)&chr->lipSync);
                return;
            }
        }
    } else if (chr->lipSync->time > 0.0f)
        lipSyncFree(&chr->lipSync);
}

/* turn the jaw */
void lipSyncApply(Chr *chr)
{
    float matrix[16];
    float t, a, b;

    if (!chr->lipSync || chr->prop->obj->skeleton->type != 124)
        return;
    
    t = (chr->lipSync->time - chr->lipSync->keys[chr->lipSync->key].time) / (chr->lipSync->keys[chr->lipSync->key + 1].time - chr->lipSync->keys[chr->lipSync->key].time);
    a = chr->lipSync->keys[chr->lipSync->key].open * (1.0f / 255.0f);
    b = chr->lipSync->keys[chr->lipSync->key + 1].open * (1.0f / 255.0f);
    sub_153490(matrix, (a * (1.0f - t) + b * t) * 0.5f);
    sub_153650(&chr->prop->obj->mtx[chr->prop->obj->bones->jaw * 16], matrix);
}

/* vowels and digits open the mouth, capitals more so; then the 128 most
   significant points are kept as keys */
static void lipSyncBuild(char *text, LipSync *lip)
{
    float open[200];
    int   used[200];
    int   i, n, count, best;
    float bestDiff;

    memset(used, 0, sizeof(used));
    open[0] = 0.0f;
    n = 1;
    for (; *text; text++) {
        char c = *text;
        if (c == 'a' || c == 'i' || c == 'o' || c == 'u' || (c >= '0' && c <= '9'))
            open[n] = 0.3f;
        else if (c >= 'a' && c <= 'z')
            open[n] = 0.2f;
        else if (c == 'A' || c == 'I' || c == 'O' || c == 'U')
            open[n] = 0.4f;
        else if (c >= 'A' && c <= 'Z')
            open[n] = 0.3f;
        else if (c == '\'')
            continue;
        else if (c == '.' || c == '!' || c == '?') {
            open[n] = 0.0f;
            n++;
            open[n] = 0.0f;
        } else
            open[n] = 0.0f;
        n++;
        if (n >= 196)
            break;
    }
    while (n > 1 && open[n - 1] <= 0.0f)
        n--;
    open[n] = 0.0f;
    n++;
    used[0] = 1;
    used[n - 1] = 1;
    for (count = 2; count < 128; count++) {
        best = -1;
        bestDiff = 0.01f;
        for (i = 1; i < n - 1; i++) {
            if (!used[i]) {
                int next = i + 1;
                float diff = absf(open[i] - (open[next] + open[i - 1]) * 0.5f);
                if ((open[i] > open[i - 1]) == (open[i] > open[i + 1]))
                    diff *= 3.0f;
                if (diff > bestDiff) {
                    bestDiff = diff;
                    best = i;
                }
            }
        }
        if (best == -1)
            break;
        used[best] = 1;
    }
    count = 0;
    for (i = 0; i < n; i++) {
        if (used[i]) {
            lip->keys[count].time = (float)i / ((float)n - 1.0f);
            lip->keys[count].open = (unsigned char)(open[i] * 255.0f);
            count++;
        }
    }
    lip->numKeys = count;
}

void lipSyncStart(Chr *chr, char *text, int sound, float length)
{
    int i;

    if (chr->prop->obj->skeleton->type != 124)
        return;
    if (!chr->lipSync) {
        for (i = 0; i < 3; i++) {
            if (g_lipSyncs[i].numKeys == 0) {
                chr->lipSync = &g_lipSyncs[i];
                break;
            }
        }
    }
    if (chr->lipSync) {
        memset(chr->lipSync, 0, sizeof(LipSync));
        lipSyncBuild(text, chr->lipSync);
        chr->lipSync->rate = 1.0f / length;
        chr->lipSync->sound = sound;
    }
}
