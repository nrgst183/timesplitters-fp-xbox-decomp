/* render states and the vertex constant matrices */

#define D3DCOMPILE_PUREDEVICE 1         /* the inline functions do not keep the simple states */
#include <xtl.h>
#include <string.h>
#include "types.h"
#include "maths.h"
#include "texture.h"
#include "sound.h"

/* a render state, 24 bytes; those whose value is not yet known to the card stand in a list */
typedef struct RenderState {
    int   unk00;
    int   sent;                 /* 0x04 what the card has */
    int   value;                /* 0x08 */
    int   unk0C;
    struct RenderState *next, *prev;    /* 0x10 0: not in the list */
} RenderState;
ASSERT_SIZE(RenderState, 24);

extern RenderState dword_4B8D28[35];
static RenderState unk_563014;          /* the ends of the list */

int stateGet(int state) { return dword_4B8D28[state].value; }

/* returns the old value */
int stateSet(int state, int value)
{
    RenderState *s = &dword_4B8D28[state];
    int old;

    if (s->sent == value) {
        old = s->value;
        s->value = value;
        if (s->next) {
            s->prev->next = s->next;
            s->next->prev = s->prev;
            s->next = 0;
            s->prev = 0;
        }
        return old;
    }
    old = s->value;
    s->value = value;
    if (!s->next) {
        s->next = unk_563014.next;
        s->prev = &unk_563014;
        s->next->prev = s;
        unk_563014.next = s;
    }
    return old;
}

extern int  dword_563918, dword_563914;
extern char byte_563034[];
extern Mtx  unk_563188[];

void sub_22020(void) { dword_563918++; }
int sub_22030(void) { return dword_563918; }

void sub_22520(Mtx *m, int slot)
{
    byte_563034[slot] = 1;
    sub_1530E0(&unk_563188[slot], m);
    byte_4B9074 = 1;
    if (slot > dword_563914)
        dword_563914 = slot;
}

unsigned char sub_21740(void) { return unk_563014.next != &unk_563014; }

/* everything to the card again as it was sent before, and nothing waits any more */
void sub_211C0(void)
{
    int i;

    for (i = 0; i < 35; i++) {
        RenderState *s = &dword_4B8D28[i];

        D3DDevice_SetRenderState(s->unk00, s->sent);
        s->value = s->sent;
        s->next = 0;
        s->prev = 0;
    }
    unk_563014.next = &unk_563014;
    unk_563014.prev = &unk_563014;
}

/* sends the states that have changed */
void sub_214C0(void)
{
    RenderState *s = unk_563014.next;

    while (s != &unk_563014) {
        RenderState *next = s->next;

        D3DDevice_SetRenderState(s->unk00, s->value);
        s->sent = s->value;
        s->next = 0;
        s->prev = 0;
        s = next;
    }
    unk_563014.next = &unk_563014;
    unk_563014.prev = &unk_563014;
}

extern char  byte_563910;               /* the 40 numbers from here on have changed */
extern float dword_563078[40];          /* a colour(?) and 1, then up to 3 lamps(?), 12 numbers each; src/a/flush.c hands all over at once */

static __inline float absf(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

/* the lamps(?) of the vertex shader, 10 numbers each; the last two are the ends of a range, and the card gets 1 / range as well */
void sub_22110(float *colour, int count, float *in)
{
    byte_563910 = 1;
    dword_563078[0] = colour[0];
    dword_563078[1] = colour[1];
    dword_563078[2] = colour[2];
    dword_563078[3] = 1.0f;
    if (in) {
        float *out = &dword_563078[4];
        int i;

        for (i = 0; i < count; i++) {
            float range, scale;

            *out++ = *in++;
            *out++ = *in++;
            *out++ = *in++;
            *out++ = *in++;
            *out++ = *in++;
            *out++ = *in++;
            *out++ = *in++;
            *out++ = *in++;
            range = in[1] - in[0];
            scale = absf(range) < 0.00001f ? 1.0f : 1.0f / range;
            *out++ = *in++;
            *out++ = *in++;
            *out++ = scale;
            *out++ = 0.0f;
        }
    }
}

extern int   dword_563954;              /* how the program was started, 3: from the dashboard with a line of arguments(?) */
extern char  unk_563958[3072];
extern int   dword_564558;              /* 1 once it is known */
extern char  unk_564560[3072];          /* a copy that is cut into words */
extern char *dword_56391C[];
extern char  byte_565160;               /* 0: no arguments */

/* the words of the command line
   FORM UNCERTAIN: that the loop ends by a value (more) at the empty word, and by break where no blank follows, is a guess. Shown: the three ways out go to three copies of the ending (0x220A2 to 0x220E7, 0x220B0 to 0x220D4, 0x220CA to 0x220FA).
   In the texts tried our compiler gives them out so only with the value at the empty word alone, behind the work. Not the same code: no value, the value at the other way out or at both, the value set in the first arm (done) */
void sub_22040(int *count, char ***words)
{
    char *p = &byte_565160;
    int n, more = 1;

    if (!dword_564558) {
        XGetLaunchInfo((DWORD *)&dword_563954, (LAUNCH_DATA *)unk_563958);
        dword_564558 = 1;
    }
    memcpy(unk_564560, unk_563958, sizeof(unk_564560));
    if (dword_563954 == 3)
        p = unk_564560;
    n = 1;
    while (more) {
        char *word = p;
        char *end;

        while (*word <= ' ' && *word)
            word++;
        if (*word) {
            dword_56391C[n++] = word;
            end = strstr(word, " ");
            if (!end)
                break;
            *end = 0;
            p = end + 1;
        } else {
            more = 0;
        }
    }
    *count = n;
    *words = dword_56391C;
}
