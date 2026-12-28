/* texts and lists of messages with a scroll bar, on the screens of computers */
#include "widget.h"
#include "draw.h"
#include "text.h"
#include "level.h"
#include "uicalls.h"


/* the texts of a log, one below the other; marks in front of a text are left out. Only the log is used */
void sub_376960(TextLog *log, ScreenState *screen)
{
    int old = textSetFont(26);
    float y = log->y0 + 0.2f;
    int i;

    for (i = 0; i < 16; i++) {
        char *text;

        if (!(log->y1 > y))
            break;
        text = sub_3D7B0(log->texts[i]);
        while (*text == '!' || *text == '$' || *text == '*')
            text++;
        sub_41DC0((float)(log->x0 + 4), y, text, log->colour);
        y += 14.0f;
    }
    textSetFont(old);
    sub_36CFB0();
}

/* adds a text to a log; returns the place */
void sub_376A20(TextLog *log, int text)
{
    int i;

    for (i = 0; i < 16; i++)
        if (!log->texts[i]) {
            log->texts[i] = text;
            break;
        }
}

void sub_376A50(TextBox *box, ScreenItem *item, int x0, int y0, int x1, int y1, int text, int font, int barWidth)
{
    int lines = 1;
    int old = textSetFont(font);
    int height = y1 - y0;
    char *wrapped;

    box->x0 = (float)x0;
    box->y0 = (float)y0;
    box->x1 = (float)x1;
    box->y1 = (float)y1;
    box->font = font;
    box->item = item;
    box->barWidth = barWidth;
    box->text = text;
    box->bar.x1 = x1;
    box->bar.x0 = x1 - barWidth;
    box->bar.y0 = y0;
    wrapped = textWrap(sub_3D7B0(text), (float)(x1 - x0 - barWidth));
    textHeight(wrapped);
    box->numLines = (int)(height / flt_7E7264);
    for (; *wrapped; wrapped++)
        if (*wrapped == '\n')
            lines++;
    if (lines > box->numLines) {
        box->bar.last = lines - box->numLines + 0.99f;
        box->bar.size = height * box->numLines / lines;
    } else {
        box->bar.last = -1.0f;
        box->bar.size = height;
    }
    box->bar.y1 = y1 - box->bar.size;
    box->bar.grip = -1.0f;
    box->bar.pos = 0.0f;
    textSetFont(old);
}

/* another text in a box */
void sub_376BA0(TextBox *box, int text)
{
    int lines = 1;
    int old = textSetFont(box->font);
    int width = (int)(box->x1 - box->x0);
    int height = (int)(box->y1 - box->y0);
    char *wrapped;

    box->text = text;
    wrapped = textWrap(sub_3D7B0(text), (float)(width - box->barWidth));
    for (; *wrapped; wrapped++)
        if (*wrapped == '\n')
            lines++;
    if (lines > box->numLines) {
        box->bar.last = lines - box->numLines + 0.99f;
        box->bar.size = height * box->numLines / lines;
    } else {
        box->bar.last = -1.0f;
        box->bar.size = height;
    }
    box->bar.grip = -1.0f;
    box->bar.pos = 0.0f;
    box->bar.y1 = (int)(box->y1 - box->bar.size);
    textSetFont(old);
}

/* the scroll bar of a box, while its item is in front */
void sub_376C80(TextBox *box, ScreenState *screen, int event)
{
    ScreenSet *set = sub_36CFA0();

    if (box->item->order == set->numItems - 1)
        sub_36E5F0(screen, &box->bar, event);
}

/* draws the lines that are in view. Does not end the text in time when it is shorter than the box: a 0 is written over its last letter
   but one or behind it.
   FORM UNCERTAIN: first has a value before text is set, and nothing reads it. Shown: in text + first the sum is made in the register of text (0x376D82), and first is set to 0 behind the calls (0x376D36).
   That it was a start value of 0 is a guess. Not the same bytes: the loop going on from the start value, a start value for old, end, lines or text, up to eight unread locals, one to three steps without code */
void sub_376CB0(TextBox *box)
{
    int colour = sub_36CF90();
    int skip = (int)sub_36E5D0(&box->bar);
    float barWidth = 0.0f;
    int old, first = 0, end, lines;
    char *text;

    if (box->bar.last != -1.0f) {
        sub_36E560(&box->bar);
        barWidth = (float)box->barWidth;
    }
    old = textSetFont(26);
    text = textWrap(sub_3D7B0(box->text), box->x1 - box->x0 - barWidth);
    for (first = 0; skip; first++) {
        if (text[first]) {
            if (text[first] == '\n')
                skip--;
        } else {
            skip = 0;
            first--;
        }
    }
    lines = box->numLines;
    for (end = first; lines; end++) {
        if (text[end]) {
            if (text[end] == '\n')
                lines--;
        } else
            lines = 0;
    }
    text[end - 1] = 0;
    sub_41DC0(box->x0, box->y0, text + first, colour);
    textSetFont(old);
}

/* an empty list of messages; opens: the item that shows one */
void sub_376DA0(TextBox *box, ScreenItem *item, int x0, int y0, int x1, int y1, int font, int barWidth, int opens)
{
    int old = textSetFont(font);
    int height = y1 - y0;

    box->x0 = (float)x0;
    box->y0 = (float)y0;
    box->x1 = (float)x1;
    box->y1 = (float)y1;
    box->opens = opens;
    box->item = item;
    box->barWidth = barWidth;
    box->font = font;
    box->bar.x0 = x1 - barWidth;
    box->bar.y0 = y0;
    box->bar.x1 = x1;
    box->numLines = (int)(height / (flt_7E7264 * 1.2f));
    box->bar.last = -1.0f;
    box->bar.grip = -1.0f;
    box->bar.size = height;
    box->bar.pos = 0.0f;
    box->bar.y1 = y1 - height;
    textSetFont(old);
}

/* the scroll bar for the messages of a list, two lines each */
void sub_376E80(TextBox *box)
{
    int lines = 0;
    int old = textSetFont(box->font);
    int height = (int)(box->y1 - box->y0);
    int i;

    for (i = 0; i < box->numMessages; i++)
        if (!(box->messages[i]->flags & 1))
            lines += 2;
    if (lines > box->numLines) {
        box->bar.last = lines - box->numLines + 0.99f;
        box->bar.size = height * box->numLines / lines;
    } else {
        box->bar.last = -1.0f;
        box->bar.size = height;
    }
    box->bar.grip = -1.0f;
    box->bar.pos = 0.0f;
    box->bar.y1 = (int)(box->y1 - box->bar.size);
    textSetFont(old);
}

/* a box moves with its item */
void sub_377560(TextBox *box, float x0, float y0, float x1, float y1)
{
    box->x0 = x0;
    box->y0 = y0;
    box->x1 = x1;
    box->y1 = y1;
    box->bar.x0 = (int)(x1 - box->barWidth);
    box->bar.y0 = (int)y0;
    box->bar.x1 = (int)x1;
    box->bar.y1 = (int)(y1 - box->bar.size);
}

void sub_3775D0(TextBox *box, ScreenMessage *message)
{
    box->messages[box->numMessages++] = message;
    sub_376E80(box);
}

/* a click in a list of messages: the text of the message is put in another box, and its item is opened. The first message in view may
   show only its second line, when an odd number of lines is above */
void sub_3772E0(TextBox *box, ScreenState *screen, int event, TextBox *shows)
{
    int skip = (int)sub_36E5D0(&box->bar);
    int old = textSetFont(26);
    float height = flt_7E7264 * 1.5f;
    int line = 0;
    int y = (int)box->y0;
    float barWidth = 0.0f;
    ScreenSet *set = sub_36CFA0();
    int i;

    if (box->item->order == set->numItems - 1) {
        if (box->bar.last != -1.0f) {
            sub_36E5F0(screen, &box->bar, event);
            barWidth = (float)box->barWidth;
        }
        if (event == 3) {
            for (i = skip / 2; i < box->numMessages; i++) {
                if (line == 0 && skip % 2) {
                    if (line >= box->numLines)
                        break;
                    if (!(box->messages[i]->flags & 1)) {
                        if (screen->y >= y && screen->y <= y + height && screen->x >= box->x0 && screen->x <= box->x1 - barWidth - 5.0f) {
                            sub_370530(screen, box->opens);
                            sub_376BA0(shows, box->messages[i]->text);
                        }
                        line++;
                        y = (int)(y + height * 1.2f);
                    }
                } else {
                    if (line >= box->numLines)
                        break;
                    if (!(box->messages[i]->flags & 1)) {
                        if (screen->y >= y && screen->y <= y + height * 2.0f && screen->x >= box->x0 && screen->x <= box->x1 - barWidth - 5.0f) {
                            sub_370530(screen, box->opens);
                            sub_376BA0(shows, box->messages[i]->text);
                        }
                        line++;
                        if (line >= box->numLines)
                            break;
                        y = (int)(y + height);
                        line++;
                        y = (int)(y + height * 1.2f);
                    }
                }
            }
            textSetFont(old);
        }
    }
}

/* draws a list of messages, two lines each: who sent it, cut to the width, and what it is about */
void sub_376F40(TextBox *box, ScreenState *screen)
{
    char from[256];
    char *text;
    int colour = sub_36CF90();
    int old = textSetFont(26);
    int skip = (int)sub_36E5D0(&box->bar);
    float height = flt_7E7264 * 1.5f;
    int y = (int)box->y0;
    int line = 0;
    float barWidth = 0.0f;
    int i;

    if (box->bar.last != -1.0f) {
        sub_36E560(&box->bar);
        barWidth = (float)box->barWidth;
    }
    for (i = skip / 2; i < box->numMessages; i++) {
        int alpha = 20;

        if (line == 0 && skip % 2) {
            if (line >= box->numLines)
                break;
            if (!(box->messages[i]->flags & 1)) {
                if (screen->y >= y && screen->y <= y + height)
                    alpha = 40;
                sub_1EFB0((int)box->x0, y, (int)(box->x1 - barWidth - 5.0f), (int)(y + height), alpha);
                if (box->messages[i]->flags & 8)
                    sub_36D640((int)(box->x0 + 15.0f), y, 908, 127, 8.0f);
                sub_41DC0(box->x0 + 35.0f, (float)y, sub_3D7B0(box->messages[i]->subject), colour);
                line++;
                y = (int)(y + height * 1.2f);
            }
        } else {
            if (line >= box->numLines)
                break;
            if (!(box->messages[i]->flags & 1)) {
                text = sub_3D7B0(box->messages[i]->from);
                sub_40B60(text, from, box->x1 - barWidth - 10.0f - 35.0f - box->x0);
                if (screen->y >= y && screen->y <= y + height * 2.0f)
                    alpha = 40;
                sub_1EFB0((int)box->x0, y, (int)(box->x1 - barWidth - 5.0f), (int)(y + height * 2.0f), alpha);
                if (box->messages[i]->flags & 8)
                    sub_36D640((int)(box->x0 + 15.0f), (int)(y + height), 908, 127, 8.0f);
                sub_41DC0(box->x0 + 35.0f, (float)y, from, colour);
                y = (int)(y + height);
                line++;
                if (line >= box->numLines)
                    break;
                sub_41DC0(box->x0 + 35.0f, (float)y, sub_3D7B0(box->messages[i]->subject), colour);
                line++;
                y = (int)(y + height * 1.2f);
            }
        }
    }
    textSetFont(old);
}
