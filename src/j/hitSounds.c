/* 0x2561D0: which sounds a prop makes when it hits something */

/* the first and the last sound, and how loud; each of the three may be left out */
#define HIT_SOUNDS(from, to, loud) { \
    if (first) \
        *first = from; \
    if (last) \
        *last = to; \
    if (volume) \
        *volume = loud; \
}

/* by the number of the model; kinds 0x20 and 0x40 have a list of their own. 0 when the model has none */
int sub_2561D0(int model, int kind, int *first, int *last, float *volume)
{
    if (kind != 0x20 && kind != 0x40) {
        switch (model) {
        case 252:
            HIT_SOUNDS(3456, 3457, 4.0f);
            break;
        case 384: case 385: case 386:
            HIT_SOUNDS(3333, 3334, 4.0f);
            break;
        case 258:
            HIT_SOUNDS(3445, 3446, 4.0f);
            break;
        case 273: case 274:
            HIT_SOUNDS(3326, 3327, 3.0f);
            break;
        case 847: case 848: case 849: case 850: case 867:
            HIT_SOUNDS(3326, 3327, 3.0f);
            break;
        case 448: case 449: case 450: case 451: case 452: case 453: case 454: case 455:
            HIT_SOUNDS(335, 336, 4.0f);
            break;
        case 426: case 446:
            HIT_SOUNDS(3335, 3337, 3.0f);
            break;
        case 836:
            HIT_SOUNDS(3324, 3325, 3.0f);
            break;
        case 914: case 915: case 933:
            HIT_SOUNDS(3306, 3306, 4.0f);
            break;
        case 952:
            HIT_SOUNDS(3308, 3309, 4.0f);
            break;
        case 924:
            HIT_SOUNDS(3312, 3312, 4.0f);
            break;
        case 857: case 858: case 859: case 860: case 861: case 862: case 863: case 864:
            HIT_SOUNDS(3328, 3329, 3.0f);
            break;
        case 407: case 868:
            HIT_SOUNDS(3330, 3330, 3.0f);
            break;
        case 961:
            HIT_SOUNDS(3307, 3307, 4.0f);
            break;
        case 387: case 393: case 433: case 551: case 552: case 553: case 554: case 555: case 556: case 681: case 682:
        case 683: case 806: case 1110: case 1111:
            HIT_SOUNDS(3296, 3296, 2.0f);
            break;
        case 1084:
            HIT_SOUNDS(3318, 3318, 4.0f);
            break;
        case 1095: case 1096:
            HIT_SOUNDS(3319, 3320, 4.0f);
            break;
        case 1081: case 1082:
            HIT_SOUNDS(3317, 3317, 4.0f);
            break;
        case 1147:
            HIT_SOUNDS(3315, 3316, 4.0f);
            break;
        case 165: case 561: case 562: case 563: case 564: case 565: case 566: case 580: case 598: case 663: case 725:
        case 842: case 1086: case 1159: case 1341: case 1353:
            HIT_SOUNDS(3291, 3291, 4.0f);
            break;
        case 494: case 495: case 1265:
            HIT_SOUNDS(3299, 3299, 4.0f);
            break;
        case 1260:
            HIT_SOUNDS(3300, 3300, 4.0f);
            break;
        case 447: case 1123: case 1264:
            HIT_SOUNDS(3313, 3314, 4.0f);
            break;
        case 222: case 223: case 224: case 1288: case 1289: case 1290:
            HIT_SOUNDS(5662, 5662, 4.0f);
            break;
        case 1357: case 1358: case 1359:
            HIT_SOUNDS(3294, 3295, 6.0f);
            break;
        case 1269:
            HIT_SOUNDS(3301, 3302, 3.0f);
            break;
        case 1283:
            HIT_SOUNDS(876, 877, 2.0f);
            break;
        case 20: case 21: case 22: case 418: case 583: case 1455: case 1458: case 1461: case 1464: case 1467:
        case 1474: case 1479: case 1482: case 1487: case 1490: case 1495: case 1500: case 1505: case 1508: case 1511:
        case 1517:
            HIT_SOUNDS(1586, 1591, 1.0f);
            break;
        case 837: case 838: case 839: case 840: case 841: case 901: case 2200:
            HIT_SOUNDS(3331, 3332, 3.0f);
            break;
        case 227: case 388: case 441: case 525: case 526: case 723: case 829: case 831: case 898: case 1112: case 1113:
        case 1114: case 1131: case 1227: case 2231: case 2232: case 2233: case 2234: case 2235: case 2236:
            HIT_SOUNDS(3290, 3290, 2.0f);
            break;
        case 949: case 2243: case 2245: case 2247:
            HIT_SOUNDS(3310, 3311, 4.0f);
            break;
        case 1158: case 2244: case 2246: case 2248:
            HIT_SOUNDS(3303, 3305, 4.0f);
            break;
        case 1120: case 2237: case 2238: case 2239: case 2240: case 2241: case 2242:
            HIT_SOUNDS(3528, 3529, 4.0f);
            break;
        case 164: case 648: case 649: case 650: case 651: case 652: case 653: case 654: case 655: case 656: case 657:
        case 687: case 692: case 693: case 724: case 799: case 800: case 1079: case 1115: case 1354: case 2226:
        case 2228: case 2230:
            HIT_SOUNDS(3294, 3295, 4.0f);
            break;
        case 2227: case 2229:
            HIT_SOUNDS(3531, 3532, 4.0f);
            break;
        case 163: case 228: case 438: case 1263:
            HIT_SOUNDS(3292, 3292, 4.0f);
            break;
        default:
            return 0;
        }
    } else {
        switch (model) {
        case 301: case 302: case 303: case 304: case 305: case 306: case 307: case 308: case 309: case 310: case 311:
        case 312: case 313: case 314: case 322: case 324: case 337: case 339: case 348: case 892: case 1072: case 1205:
            HIT_SOUNDS(3292, 3292, 4.0f);
            break;
        case 325: case 326: case 327: case 328: case 329: case 330: case 338: case 891: case 1071: case 1204:
        case 1758: case 1761: case 1782: case 1785:
            HIT_SOUNDS(3322, 3322, 4.0f);
            break;
        default:
            HIT_SOUNDS(3321, 3321, 4.0f);
            break;
        }
    }
    return 1;
}
