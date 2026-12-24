/* colours: red, green and blue against hue, saturation and value, and mixing two; 0x154890 - 0x154FE0 */
#include <math.h>
#include "maths.h"

#ifndef MIN
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#endif
#define MAKE_COLOUR(r, g, b, a) (((((((r) << 8) | ((g) & 0xFF)) << 8) | ((b) & 0xFF)) << 8) | ((a) & 0xFF))
#define RED(c)   ((c) >> 24)
#define GREEN(c) (((c) >> 16) & 0xFF)
#define BLUE(c)  (((c) >> 8) & 0xFF)
#define ALPHA(c) ((c) & 0xFF)
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* red, green and blue (0 to 1) as hue in degrees, saturation and value */
void sub_154890(float *rgb, float *hsv)
{
    float r = rgb[0], g = rgb[1], b = rgb[2];
    float most, least, delta;

    most = MAX(g, r);
    if (b > most)
        most = b;
    least = MIN(r, g);
    if (least > b)
        least = b;
    hsv[2] = most;
    if (most != 0.0f)
        hsv[1] = (most - least) / most;
    else
        hsv[1] = 0.0f;
    if (hsv[1] == 0.0f) {
        hsv[0] = 0.0f;
        return;
    }
    delta = most - least;
    if (most == r)
        hsv[0] = (g - b) / delta;
    else if (most == g)
        hsv[0] = (b - r) / delta + 2.0f;
    else if (most == b)
        hsv[0] = (r - g) / delta + 4.0f;
    hsv[0] *= 60.0f;
    if (hsv[0] < 0.0f)
        hsv[0] += 360.0f;
}

/* the way back */
void sub_154990(float *hsv, float *rgb)
{
    float hue = hsv[0];
    float whole, part, p, q, t;

    while (hue >= 360.0f)
        hue -= 360.0f;
    hue *= 0.016666668f;
    whole = (float)floor(hue);
    part = hue - whole;
    p = (1.0f - hsv[1]) * hsv[2];
    q = (1.0f - hsv[1] * part) * hsv[2];
    t = (1.0f - (1.0f - part) * hsv[1]) * hsv[2];
    switch ((unsigned int)whole) {
    case 0:
        rgb[0] = hsv[2];
        rgb[1] = t;
        rgb[2] = p;
        break;
    case 1:
        rgb[0] = q;
        rgb[1] = hsv[2];
        rgb[2] = p;
        break;
    case 2:
        rgb[0] = p;
        rgb[1] = hsv[2];
        rgb[2] = t;
        break;
    case 3:
        rgb[0] = p;
        rgb[1] = q;
        rgb[2] = hsv[2];
        break;
    case 4:
        rgb[0] = t;
        rgb[1] = p;
        rgb[2] = hsv[2];
        break;
    case 5:
        rgb[0] = hsv[2];
        rgb[1] = p;
        rgb[2] = q;
        break;
    }
}

/* the parts are bytes */
#define COLOUR_OF(r, g, b, a) (((((((r) << 8) | (g)) << 8) | (b)) << 8) | (a))

/* the colour of a hue, with half the alpha */
unsigned int sub_154B50(float *hsv)
{
    float rgb[3];

    sub_154990(hsv, rgb);
    return COLOUR_OF((unsigned char)(unsigned int)(rgb[0] * 127.0f), (unsigned char)(unsigned int)(rgb[1] * 127.0f), (unsigned char)(unsigned int)(rgb[2] * 127.0f), 0x80);
}

void sub_154BC0(unsigned int colour, float *hsv)
{
    float rgb[3];

    rgb[0] = ((colour >> 23) & 0xFE) * 0.00390625f;
    rgb[1] = ((colour >> 15) & 0xFE) * 0.00390625f;
    rgb[2] = ((colour >> 7) & 0xFE) * 0.00390625f;
    sub_154890(rgb, hsv);
}

/* a colour between two, t = 0 is b; the alpha is that of a */
int sub_154C50(unsigned int a, unsigned int b, float t)
{
    float s = 1.0f - t;
    return COLOUR_OF((unsigned char)(unsigned int)(RED(b) * s + RED(a) * t), (unsigned char)(unsigned int)(GREEN(b) * s + GREEN(a) * t),
                       (unsigned char)(unsigned int)(BLUE(b) * s + BLUE(a) * t), ALPHA(a));
}

/* the same with the alpha */
unsigned int sub_154D50(unsigned int a, unsigned int b, float t)
{
    float s = 1.0f - t;
    return COLOUR_OF((unsigned char)(unsigned int)(RED(b) * s + RED(a) * t), (unsigned char)(unsigned int)(GREEN(b) * s + GREEN(a) * t),
                       (unsigned char)(unsigned int)(BLUE(b) * s + BLUE(a) * t), (unsigned char)(unsigned int)((ALPHA(b) * s) + (ALPHA(a) * t)));
}

/* a colour with less light; alpha stays */
unsigned int sub_154E90(unsigned int colour, float light)
{
    return ((unsigned int)((colour >> 24) * light) << 24) | (((unsigned int)(((colour >> 16) & 0xFF) * light) & 0xFF) << 16)
        | (((unsigned int)(((colour >> 8) & 0xFF) * light) & 0xFF) << 8) | (colour & 0xFF);
}

/* the sum of two colours */
unsigned int sub_154F30(unsigned int a, unsigned int b)
{
    unsigned int red = a >> 24, green = (a >> 16) & 0xFF, blue = (a >> 8) & 0xFF, alpha = a & 0xFF;
    unsigned int red2 = b >> 24, green2 = (b >> 16) & 0xFF, blue2 = (b >> 8) & 0xFF, alpha2 = b & 0xFF;

    red = MIN(red + red2, 0xFF);
    green = MIN(green + green2, 0xFF);
    blue = MIN(blue + blue2, 0xFF);
    alpha = MIN(alpha + alpha2, 0xFF);
    return MAKE_COLOUR(red, green, blue, alpha);
}

/* scale the alpha (low byte) of a colour */
unsigned int colourScaleAlpha(unsigned int colour, float scale)
{
    if (scale > 1.0f)
        scale = 1.0f;
    else if (scale < 0.0f)
        scale = 0.0f;
    return (colour & 0xFFFFFF00) | (unsigned int)((colour & 0xFF) * scale);
}
