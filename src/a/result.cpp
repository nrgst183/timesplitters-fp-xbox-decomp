/* error reporting for online results; the messages are not used in this build */

#include "fesl.h"

extern "C" {
#include "net.h"
#include "accounts.h"

struct Menu;
int sub_31B40(void);
int sub_31C80(int name);
int sub_35DE70(void);
void sub_31AB0(void);
void sub_31AE0(void);
void sub_31C50(int i, int name);
}

extern "C" int sub_37270(char *where, OnlineResult *r, char *text)
{
    if (r->sub_3ABE60()) {
        r->sub_3BE4D0();
        return 1;
    }
    return 0;
}

extern "C" void sub_372A0(void) { sub_31AB0(); }

extern "C" void sub_372B0(struct Menu *menu) { sub_31AE0(); }

extern "C" void sub_372F0(void) { sub_35DE70(); }

extern "C" void sub_31B10(void);
extern "C" void sub_37300(void) { sub_31B10(); }

extern "C" int sub_37310(void) { return sub_31B40(); }

extern "C" NameRec *sub_37320(int *count) { return sub_31BA0(count); }

extern "C" void sub_37330(int player, int item) { sub_31C50(player, item); }

extern "C" int sub_37340(int name) { return sub_31C80(name); }
