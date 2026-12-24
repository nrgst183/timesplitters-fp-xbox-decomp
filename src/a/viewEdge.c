/* The part of a view that is certain to be seen on a television. */
#include "types.h"
#include "draw.h"
#include "actors.h"
#include "game.h"
#include "system.h"
#include "screen.h"
#include "menu.h"
#include "drawcalls.h"
#include "nearby.h"


/* takes a border of 38 off the sides of the present view that lie at the edge of the screen; the view that was in use is given back, `view` holds the smaller one */
Camera *sub_240B0(Camera *view, int always)
{
    Camera *old = dword_7E71C8;

    if (dword_79094C > 100 || (!always && sub_1CDAE0() == 1))
        return old;
    *view = *old;
    sub_55D80(view);
    switch (sub_1CDAE0()) {
    case 1:
        sub_56050((int)(old->x0 + 38.0f), (int)(old->y0 + 38.0f), (int)(old->x1 - 38.0f), (int)(old->y1 - 38.0f));
        break;
    case 2:
        if (dword_7B0C7C->controller == 0)
            sub_56050((int)(old->x0 + 38.0f), (int)(old->y0 + 38.0f), (int)(old->x1 - 38.0f), old->y1);
        else
            sub_56050((int)(old->x0 + 38.0f), old->y0, (int)(old->x1 - 38.0f), (int)(old->y1 - 38.0f));
        break;
    default:
        switch (dword_7B0C7C->controller) {
        case 0:
            sub_56050((int)(old->x0 + 38.0f), (int)(old->y0 + 38.0f), old->x1, old->y1);
            break;
        case 1:
            sub_56050(old->x0, (int)(old->y0 + 38.0f), (int)(old->x1 - 38.0f), old->y1);
            break;
        case 2:
            sub_56050((int)(old->x0 + 38.0f), old->y0, old->x1, (int)(old->y1 - 38.0f));
            break;
        case 3:
            sub_56050(old->x0, old->y0, (int)(old->x1 - 38.0f), (int)(old->y1 - 38.0f));
            break;
        }
        break;
    }
    return old;
}

/* how far things keep from the sides of the view of the present player: the edge of the screen, or 5 where two views meet */
void sub_242E0(float *left, float *top, float *right, float *bottom)
{
    int x = sub_22B40();
    int y = sub_22B90();

    switch (sub_1CDAE0()) {
    case 1:
        *left = (float)x;
        *top = (float)y;
        *right = (float)-x;
        *bottom = (float)-y;
        break;
    case 2:
        if (byte_7DE455 == 10 && g_numPlayers > 1 && sub_CB0F0()) {
            *left = (float)x;
            *top = (float)y;
            *right = (float)-x;
            *bottom = (float)-y;
        } else {
            switch (dword_7B0C7C->controller) {
            case 0:
                *left = (float)x;
                *top = (float)y;
                *right = (float)-x;
                *bottom = -5.0f;
                break;
            case 1:
                *left = (float)x;
                *top = 5.0f;
                *right = (float)-x;
                *bottom = (float)-y;
                break;
            }
        }
        break;
    case 3:
        switch (dword_7B0C7C->controller) {
        case 0:
            *left = (float)x;
            *top = (float)y;
            *right = (float)-x;
            *bottom = -5.0f;
            break;
        case 1:
            *left = (float)x;
            *top = 5.0f;
            *right = -5.0f;
            *bottom = (float)-y;
            break;
        case 2:
            *left = 5.0f;
            *top = 5.0f;
            *right = (float)-x;
            *bottom = (float)-y;
            break;
        }
        break;
    default:
        switch (dword_7B0C7C->controller) {
        case 0:
            *left = (float)x;
            *top = (float)y;
            *right = -5.0f;
            *bottom = -5.0f;
            break;
        case 1:
            *left = 5.0f;
            *top = (float)y;
            *right = (float)-x;
            *bottom = -5.0f;
            break;
        case 2:
            *left = (float)x;
            *top = 5.0f;
            *right = -5.0f;
            *bottom = (float)-y;
            break;
        case 3:
            *left = 5.0f;
            *top = 5.0f;
            *right = (float)-x;
            *bottom = (float)-y;
            break;
        }
        break;
    }
}
