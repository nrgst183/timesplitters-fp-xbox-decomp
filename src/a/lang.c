/* language selection */
#include "text.h"
int __stdcall XGetLanguage(void);

int langGet(void)
{
    if (g_language != -1)
        return g_language;
    switch (XGetLanguage()) {
    case 4: return 1;
    case 3: return 2;
    case 6: return 3;
    case 5: return 4;
    }
    return 0;
}

int sub_229C0(void)
{
    int lang = 6;
    switch (XGetLanguage()) {
    case 1: lang = 0; break;
    case 3: lang = 3; break;
    case 4: lang = 1; break;
    case 5: lang = 4; break;
    case 6: lang = 2; break;
    }
    return lang;
}
