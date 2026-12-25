/* which rooms of one block of a level can be reached or seen from another, 0x1CF630 to 0x1D1958. The meaning of the
   values is not known: 255 inside a block, 1 to 7 between two */
#include "actors.h"
#include "game.h"
#include "rooms.h"
#include "system.h"
#include <string.h>
#include "nearby.h"

typedef struct BlockRoom { int room; int value; } BlockRoom;
typedef struct BlockLink { unsigned int count; BlockRoom *rooms; } BlockLink;

/* g_numBlocks * g_numBlocks of them, by block */
static BlockLink *dword_75AF1C;
static int dword_4FCE70 = 255;      /* the block of the view, -1 none, 255 all rooms are shown */

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;

    return *(float *)&bits;
}

static int dword_75AF20;      /* the level has values of its own */

void sub_1CF630(void)
{
    dword_75AF1C = 0;
    dword_75AF20 = 0;
}

/* set the value of a room; the room has to be in the list, otherwise the entry before the first is written */
static void sub_1CF640(int block, int other, int room, int value)
{
    int link = g_numBlocks * block + other;
    int found = -1;
    unsigned int i;

    for (i = 0; i < dword_75AF1C[link].count; i++) {
        if (dword_75AF1C[link].rooms[i].room == room) {
            found = i;
            break;
        }
    }
    dword_75AF1C[link].rooms[found].value = value;
}

void sub_1CF6C0(void)
{
    int numBlocks = g_numBlocks;
    int block, other, count, i;
    unsigned int size;

    dword_75AF20 = 0;
    if (numBlocks <= 0)
        return;
    size = (numBlocks * numBlocks * sizeof(BlockLink) + 15) & ~15;
    dword_75AF1C = memAlloc(size, 1);
    memset(dword_75AF1C, 0, size);
    for (block = 0; block < numBlocks; block++) {
        count = 0;
        for (i = 0; i < g_numRooms; i++)
            if (g_blockOfRoom[i] == block)
                count++;
        for (other = 0; other < numBlocks; other++) {
            unsigned int size = (count * sizeof(BlockRoom) + 15) & ~15;
            int n;

            dword_75AF1C[numBlocks * other + block].count = count;
            dword_75AF1C[numBlocks * other + block].rooms = memAlloc(size, 1);
            memset(dword_75AF1C[numBlocks * other + block].rooms, 0, size);
            n = 0;
            for (i = 0; i < g_numRooms; i++) {
                if (g_blockOfRoom[i] != block)
                    continue;
                dword_75AF1C[numBlocks * other + block].rooms[n].room = i;
                if (dword_79094C == 9) {
                    if (block == 10 && other == 2 || block == 13 && other == 4 || block == 13 && other == 5
                        || block == 11 && other == 9 || block == 2 && other == 10 || block == 4 && other == 13
                        || block == 5 && other == 13 || block == 4 && other == 15)
                        dword_75AF1C[numBlocks * other + block].rooms[n].value = 1;
                    else if (block == 13 && other == 14 || block == 1 && other == 2 || block == 12 && other == 13
                        || block == 14 && other == 13
                        || block == 15 && other == 14 || block == 6 && other == 5)
                        dword_75AF1C[numBlocks * other + block].rooms[n].value = 2;
                    else if (block == other)
                        dword_75AF1C[numBlocks * other + block].rooms[n].value = 1;
                    else if (block - 1 == other)
                        dword_75AF1C[numBlocks * other + block].rooms[n].value = 1;
                    else if (block + 1 == other)
                        dword_75AF1C[numBlocks * other + block].rooms[n].value = 1;
                    else
                        dword_75AF1C[numBlocks * other + block].rooms[n].value = 2;
                } else if (block == other) {
                    dword_75AF1C[numBlocks * other + block].rooms[n].value = 255;
                }
                n++;
            }
        }
    }
    if (dword_79094C == 4) {
        sub_1CF640(0, 1, 63, 1);
        sub_1CF640(0, 7, 77, 1);
        sub_1CF640(0, 9, 81, 1);
        sub_1CF640(0, 10, 82, 5);
        sub_1CF640(0, 10, 83, 1);
        sub_1CF640(0, 10, 84, 1);
        sub_1CF640(0, 10, 85, 3);
        sub_1CF640(0, 12, 88, 1);
        sub_1CF640(1, 2, 65, 1);
        sub_1CF640(1, 2, 66, 1);
        sub_1CF640(1, 4, 71, 1);
        sub_1CF640(1, 10, 82, 5);
        sub_1CF640(1, 10, 83, 1);
        sub_1CF640(1, 10, 84, 1);
        sub_1CF640(1, 10, 85, 2);
        sub_1CF640(1, 12, 88, 1);
        sub_1CF640(2, 1, 63, 2);
        sub_1CF640(2, 1, 64, 1);
        sub_1CF640(2, 3, 68, 1);
        sub_1CF640(2, 4, 70, 1);
        sub_1CF640(2, 4, 71, 3);
        sub_1CF640(3, 2, 65, 3);
        sub_1CF640(3, 2, 66, 1);
        sub_1CF640(3, 4, 70, 1);
        sub_1CF640(3, 4, 71, 3);
        sub_1CF640(3, 5, 72, 2);
        sub_1CF640(3, 6, 73, 1);
        sub_1CF640(4, 2, 66, 1);
        sub_1CF640(4, 3, 68, 1);
        sub_1CF640(4, 3, 69, 1);
        sub_1CF640(4, 5, 72, 2);
        sub_1CF640(5, 3, 68, 1);
        sub_1CF640(5, 3, 69, 1);
        sub_1CF640(5, 4, 70, 1);
        sub_1CF640(5, 4, 71, 3);
        sub_1CF640(5, 6, 73, 1);
        sub_1CF640(5, 6, 74, 3);
        sub_1CF640(5, 6, 75, 2);
        sub_1CF640(5, 8, 79, 1);
        sub_1CF640(5, 8, 80, 1);
        sub_1CF640(6, 3, 69, 1);
        sub_1CF640(6, 5, 72, 2);
        sub_1CF640(6, 7, 76, 1);
        sub_1CF640(6, 7, 77, 3);
        sub_1CF640(6, 8, 78, 1);
        sub_1CF640(6, 8, 79, 1);
        sub_1CF640(6, 8, 80, 1);
        sub_1CF640(6, 9, 81, 2);
        sub_1CF640(6, 10, 82, 5);
        sub_1CF640(6, 10, 84, 1);
        sub_1CF640(7, 0, 62, 1);
        sub_1CF640(7, 1, 63, 1);
        sub_1CF640(7, 6, 73, 1);
        sub_1CF640(7, 6, 74, 3);
        sub_1CF640(7, 6, 75, 1);
        sub_1CF640(7, 8, 78, 1);
        sub_1CF640(7, 8, 79, 1);
        sub_1CF640(7, 9, 81, 3);
        sub_1CF640(7, 10, 82, 7);
        sub_1CF640(7, 10, 83, 2);
        sub_1CF640(7, 10, 84, 1);
        sub_1CF640(7, 10, 85, 3);
        sub_1CF640(8, 4, 71, 4);
        sub_1CF640(8, 6, 73, 1);
        sub_1CF640(8, 6, 74, 1);
        sub_1CF640(8, 6, 75, 1);
        sub_1CF640(8, 7, 76, 1);
        sub_1CF640(8, 7, 77, 3);
        sub_1CF640(8, 9, 81, 2);
        sub_1CF640(8, 10, 82, 3);
        sub_1CF640(9, 0, 62, 1);
        sub_1CF640(9, 1, 63, 1);
        sub_1CF640(9, 6, 74, 1);
        sub_1CF640(9, 6, 75, 1);
        sub_1CF640(9, 7, 76, 1);
        sub_1CF640(9, 7, 77, 3);
        sub_1CF640(9, 8, 78, 1);
        sub_1CF640(9, 10, 82, 3);
        sub_1CF640(9, 10, 83, 1);
        sub_1CF640(9, 10, 84, 1);
        sub_1CF640(9, 10, 85, 3);
        sub_1CF640(9, 12, 88, 1);
        sub_1CF640(10, 0, 62, 1);
        sub_1CF640(10, 1, 63, 3);
        sub_1CF640(10, 1, 64, 1);
        sub_1CF640(10, 2, 66, 1);
        sub_1CF640(10, 7, 77, 3);
        sub_1CF640(10, 8, 78, 2);
        sub_1CF640(10, 9, 81, 3);
        sub_1CF640(10, 10, 82, 3);
        sub_1CF640(10, 11, 87, 1);
        sub_1CF640(10, 11, 86, 1);
        sub_1CF640(10, 12, 88, 1);
        sub_1CF640(11, 10, 82, 3);
        sub_1CF640(11, 10, 83, 2);
        sub_1CF640(11, 10, 84, 2);
        sub_1CF640(11, 10, 85, 3);
        sub_1CF640(12, 0, 62, 1);
        sub_1CF640(12, 1, 63, 2);
        sub_1CF640(12, 1, 64, 1);
        sub_1CF640(12, 2, 66, 1);
        sub_1CF640(12, 4, 71, 1);
        sub_1CF640(12, 9, 81, 1);
        sub_1CF640(12, 10, 82, 3);
        sub_1CF640(12, 10, 83, 1);
        sub_1CF640(12, 10, 84, 1);
        sub_1CF640(12, 10, 85, 3);
        dword_75AF20 = 1;
    }
    if (dword_79094C == 11) {
        sub_1CF640(20, 19, 94, 1);
        sub_1CF640(19, 18, 93, 1);
        sub_1CF640(18, 16, 91, 1);
        sub_1CF640(18, 17, 92, 1);
        sub_1CF640(18, 19, 94, 1);
        sub_1CF640(17, 16, 91, 1);
        sub_1CF640(17, 18, 93, 1);
        sub_1CF640(16, 17, 92, 1);
        sub_1CF640(16, 18, 93, 1);
        sub_1CF640(16, 15, 86, 1);
        sub_1CF640(16, 15, 88, 1);
        sub_1CF640(16, 15, 87, 1);
        sub_1CF640(16, 15, 89, 1);
        sub_1CF640(16, 15, 90, 1);
        sub_1CF640(15, 16, 91, 1);
        sub_1CF640(15, 17, 92, 1);
        sub_1CF640(15, 18, 93, 1);
        sub_1CF640(15, 14, 70, 1);
        sub_1CF640(15, 14, 84, 1);
        sub_1CF640(15, 14, 83, 1);
        sub_1CF640(15, 14, 82, 1);
        sub_1CF640(15, 14, 81, 1);
        sub_1CF640(15, 14, 80, 1);
        sub_1CF640(15, 14, 79, 1);
        sub_1CF640(15, 14, 78, 1);
        sub_1CF640(15, 14, 77, 1);
        sub_1CF640(15, 14, 76, 1);
        sub_1CF640(15, 14, 75, 1);
        sub_1CF640(15, 14, 74, 1);
        sub_1CF640(15, 14, 73, 1);
        sub_1CF640(15, 14, 71, 1);
        sub_1CF640(15, 14, 72, 1);
        sub_1CF640(15, 14, 85, 1);
        sub_1CF640(14, 15, 86, 1);
        sub_1CF640(14, 15, 88, 1);
        sub_1CF640(14, 15, 87, 1);
        sub_1CF640(14, 15, 89, 1);
        sub_1CF640(14, 15, 90, 1);
        sub_1CF640(14, 13, 67, 1);
        sub_1CF640(14, 13, 68, 1);
        sub_1CF640(14, 13, 69, 1);
        sub_1CF640(13, 12, 49, 1);
        sub_1CF640(13, 12, 50, 1);
        sub_1CF640(13, 12, 51, 1);
        sub_1CF640(13, 12, 52, 1);
        sub_1CF640(13, 12, 53, 1);
        sub_1CF640(13, 12, 54, 1);
        sub_1CF640(13, 12, 55, 1);
        sub_1CF640(13, 12, 56, 1);
        sub_1CF640(13, 12, 57, 1);
        sub_1CF640(13, 12, 58, 1);
        sub_1CF640(13, 12, 59, 1);
        sub_1CF640(13, 12, 60, 1);
        sub_1CF640(13, 12, 61, 1);
        sub_1CF640(13, 12, 62, 1);
        sub_1CF640(13, 12, 63, 1);
        sub_1CF640(13, 12, 64, 1);
        sub_1CF640(13, 12, 65, 1);
        sub_1CF640(13, 14, 70, 1);
        sub_1CF640(13, 14, 84, 1);
        sub_1CF640(13, 14, 83, 1);
        sub_1CF640(13, 14, 82, 1);
        sub_1CF640(13, 14, 81, 1);
        sub_1CF640(13, 14, 80, 1);
        sub_1CF640(13, 14, 79, 1);
        sub_1CF640(13, 14, 78, 1);
        sub_1CF640(13, 14, 77, 1);
        sub_1CF640(13, 14, 76, 1);
        sub_1CF640(13, 14, 75, 1);
        sub_1CF640(13, 14, 74, 1);
        sub_1CF640(13, 14, 73, 1);
        sub_1CF640(13, 14, 71, 1);
        sub_1CF640(13, 14, 72, 1);
        sub_1CF640(13, 14, 85, 1);
        sub_1CF640(12, 11, 48, 1);
        sub_1CF640(12, 13, 67, 1);
        sub_1CF640(12, 13, 68, 1);
        sub_1CF640(12, 13, 69, 1);
        sub_1CF640(11, 10, 39, 1);
        sub_1CF640(11, 10, 40, 1);
        sub_1CF640(11, 10, 41, 1);
        sub_1CF640(11, 10, 42, 1);
        sub_1CF640(11, 10, 43, 1);
        sub_1CF640(11, 10, 44, 1);
        sub_1CF640(11, 10, 45, 1);
        sub_1CF640(11, 10, 46, 1);
        sub_1CF640(11, 10, 47, 1);
        sub_1CF640(11, 12, 49, 1);
        sub_1CF640(11, 12, 50, 1);
        sub_1CF640(11, 12, 51, 1);
        sub_1CF640(11, 12, 52, 1);
        sub_1CF640(11, 12, 53, 1);
        sub_1CF640(11, 12, 54, 1);
        sub_1CF640(11, 12, 56, 1);
        sub_1CF640(11, 12, 57, 1);
        sub_1CF640(11, 12, 58, 1);
        sub_1CF640(11, 12, 59, 1);
        sub_1CF640(11, 12, 60, 1);
        sub_1CF640(11, 12, 61, 1);
        sub_1CF640(11, 12, 62, 1);
        sub_1CF640(11, 12, 63, 1);
        sub_1CF640(11, 12, 64, 1);
        sub_1CF640(11, 12, 65, 1);
        sub_1CF640(10, 9, 38, 1);
        sub_1CF640(10, 11, 48, 1);
        sub_1CF640(9, 10, 39, 1);
        sub_1CF640(9, 10, 40, 1);
        sub_1CF640(9, 10, 41, 1);
        sub_1CF640(9, 10, 42, 1);
        sub_1CF640(9, 10, 43, 1);
        sub_1CF640(9, 10, 44, 1);
        sub_1CF640(9, 10, 45, 1);
        sub_1CF640(9, 10, 46, 1);
        sub_1CF640(9, 10, 47, 1);
        sub_1CF640(9, 8, 37, 1);
        sub_1CF640(8, 9, 38, 1);
        sub_1CF640(8, 7, 36, 1);
        sub_1CF640(7, 8, 37, 1);
        sub_1CF640(7, 6, 35, 1);
        sub_1CF640(7, 5, 17, 1);
        sub_1CF640(7, 5, 18, 1);
        sub_1CF640(7, 5, 19, 1);
        sub_1CF640(7, 5, 20, 1);
        sub_1CF640(7, 5, 21, 1);
        sub_1CF640(7, 5, 22, 1);
        sub_1CF640(7, 5, 23, 1);
        sub_1CF640(7, 5, 24, 1);
        sub_1CF640(7, 5, 25, 1);
        sub_1CF640(7, 5, 26, 1);
        sub_1CF640(7, 5, 27, 1);
        sub_1CF640(7, 5, 28, 1);
        sub_1CF640(7, 5, 29, 1);
        sub_1CF640(7, 5, 30, 1);
        sub_1CF640(7, 5, 31, 1);
        sub_1CF640(7, 5, 32, 1);
        sub_1CF640(7, 5, 33, 1);
        sub_1CF640(7, 5, 34, 1);
        sub_1CF640(6, 7, 36, 1);
        sub_1CF640(6, 5, 17, 1);
        sub_1CF640(6, 5, 18, 1);
        sub_1CF640(6, 5, 19, 1);
        sub_1CF640(6, 5, 20, 1);
        sub_1CF640(6, 5, 21, 1);
        sub_1CF640(6, 5, 22, 1);
        sub_1CF640(6, 5, 23, 1);
        sub_1CF640(6, 5, 24, 1);
        sub_1CF640(6, 5, 25, 1);
        sub_1CF640(6, 5, 26, 1);
        sub_1CF640(6, 5, 27, 1);
        sub_1CF640(6, 5, 28, 1);
        sub_1CF640(6, 5, 29, 1);
        sub_1CF640(6, 5, 30, 1);
        sub_1CF640(6, 5, 31, 1);
        sub_1CF640(6, 5, 32, 1);
        sub_1CF640(6, 5, 33, 1);
        sub_1CF640(6, 5, 34, 1);
        sub_1CF640(5, 4, 8, 1);
        sub_1CF640(5, 4, 9, 1);
        sub_1CF640(5, 4, 10, 1);
        sub_1CF640(5, 4, 11, 1);
        sub_1CF640(5, 4, 12, 1);
        sub_1CF640(5, 4, 13, 1);
        sub_1CF640(5, 4, 14, 1);
        sub_1CF640(5, 4, 15, 1);
        sub_1CF640(5, 4, 16, 1);
        sub_1CF640(5, 6, 35, 1);
        sub_1CF640(5, 7, 36, 1);
        sub_1CF640(4, 5, 17, 1);
        sub_1CF640(4, 5, 18, 1);
        sub_1CF640(4, 5, 19, 1);
        sub_1CF640(4, 5, 20, 1);
        sub_1CF640(4, 5, 21, 1);
        sub_1CF640(4, 5, 22, 1);
        sub_1CF640(4, 5, 23, 1);
        sub_1CF640(4, 5, 24, 1);
        sub_1CF640(4, 5, 25, 1);
        sub_1CF640(4, 5, 26, 1);
        sub_1CF640(4, 5, 27, 1);
        sub_1CF640(4, 5, 28, 1);
        sub_1CF640(4, 5, 29, 1);
        sub_1CF640(4, 5, 30, 1);
        sub_1CF640(4, 5, 31, 1);
        sub_1CF640(4, 5, 32, 1);
        sub_1CF640(4, 5, 33, 1);
        sub_1CF640(4, 5, 34, 1);
        sub_1CF640(4, 3, 4, 1);
        sub_1CF640(4, 3, 5, 1);
        sub_1CF640(4, 3, 6, 1);
        sub_1CF640(4, 3, 7, 1);
        sub_1CF640(3, 4, 8, 1);
        sub_1CF640(3, 4, 9, 1);
        sub_1CF640(3, 4, 10, 1);
        sub_1CF640(3, 4, 11, 1);
        sub_1CF640(3, 4, 12, 1);
        sub_1CF640(3, 4, 13, 1);
        sub_1CF640(3, 4, 14, 1);
        sub_1CF640(3, 4, 15, 1);
        sub_1CF640(3, 4, 16, 1);
        sub_1CF640(3, 2, 3, 1);
        sub_1CF640(3, 1, 2, 1);
        sub_1CF640(2, 3, 4, 1);
        sub_1CF640(2, 3, 5, 1);
        sub_1CF640(2, 3, 6, 1);
        sub_1CF640(2, 3, 7, 1);
        sub_1CF640(2, 1, 2, 1);
        sub_1CF640(1, 2, 3, 1);
        sub_1CF640(1, 0, 1, 1);
        sub_1CF640(1, 3, 4, 1);
        sub_1CF640(1, 3, 5, 1);
        sub_1CF640(1, 3, 6, 1);
        sub_1CF640(1, 3, 7, 1);
        sub_1CF640(0, 1, 2, 1);
        dword_75AF20 = 1;
    }
    if (dword_79094C == 18) {
        sub_1CF640(0, 1, 26, 3);
        sub_1CF640(0, 2, 27, 1);
        sub_1CF640(0, 2, 28, 1);
        sub_1CF640(0, 2, 29, 1);
        sub_1CF640(0, 2, 30, 1);
        sub_1CF640(0, 2, 31, 1);
        sub_1CF640(0, 2, 32, 1);
        sub_1CF640(0, 2, 33, 1);
        sub_1CF640(0, 2, 34, 1);
        sub_1CF640(0, 3, 35, 1);
        sub_1CF640(0, 3, 36, 1);
        sub_1CF640(0, 3, 37, 1);
        sub_1CF640(0, 3, 38, 1);
        sub_1CF640(0, 3, 39, 1);
        sub_1CF640(0, 3, 40, 1);
        sub_1CF640(1, 0, 1, 1);
        sub_1CF640(1, 0, 2, 1);
        sub_1CF640(1, 0, 3, 1);
        sub_1CF640(1, 0, 4, 1);
        sub_1CF640(1, 0, 5, 1);
        sub_1CF640(1, 0, 6, 1);
        sub_1CF640(1, 0, 7, 1);
        sub_1CF640(1, 0, 8, 1);
        sub_1CF640(1, 0, 9, 1);
        sub_1CF640(1, 0, 10, 1);
        sub_1CF640(1, 0, 11, 1);
        sub_1CF640(1, 0, 12, 1);
        sub_1CF640(1, 0, 13, 1);
        sub_1CF640(1, 0, 14, 1);
        sub_1CF640(1, 0, 15, 1);
        sub_1CF640(1, 0, 16, 1);
        sub_1CF640(1, 0, 17, 1);
        sub_1CF640(1, 0, 18, 1);
        sub_1CF640(1, 0, 19, 1);
        sub_1CF640(1, 0, 20, 1);
        sub_1CF640(1, 0, 21, 1);
        sub_1CF640(1, 0, 22, 1);
        sub_1CF640(1, 2, 27, 1);
        sub_1CF640(1, 2, 28, 1);
        sub_1CF640(1, 2, 29, 1);
        sub_1CF640(1, 2, 30, 1);
        sub_1CF640(1, 2, 31, 1);
        sub_1CF640(1, 2, 32, 1);
        sub_1CF640(1, 2, 33, 1);
        sub_1CF640(1, 2, 34, 1);
        sub_1CF640(1, 3, 35, 1);
        sub_1CF640(1, 3, 36, 1);
        sub_1CF640(1, 3, 37, 1);
        sub_1CF640(1, 3, 38, 1);
        sub_1CF640(1, 3, 39, 1);
        sub_1CF640(1, 3, 40, 1);
        sub_1CF640(1, 1, 26, 5);
        sub_1CF640(3, 0, 1, 1);
        sub_1CF640(3, 0, 2, 1);
        sub_1CF640(3, 0, 3, 1);
        sub_1CF640(3, 0, 4, 1);
        sub_1CF640(3, 0, 5, 1);
        sub_1CF640(3, 0, 6, 1);
        sub_1CF640(3, 0, 7, 1);
        sub_1CF640(3, 0, 8, 1);
        sub_1CF640(3, 0, 9, 1);
        sub_1CF640(3, 0, 10, 1);
        sub_1CF640(3, 0, 11, 1);
        sub_1CF640(3, 0, 12, 1);
        sub_1CF640(3, 0, 13, 1);
        sub_1CF640(3, 0, 14, 1);
        sub_1CF640(3, 0, 15, 1);
        sub_1CF640(3, 0, 16, 1);
        sub_1CF640(3, 0, 17, 1);
        sub_1CF640(3, 0, 18, 1);
        sub_1CF640(3, 0, 19, 1);
        sub_1CF640(3, 0, 20, 1);
        sub_1CF640(3, 0, 21, 1);
        sub_1CF640(3, 0, 22, 1);
        sub_1CF640(3, 1, 26, 3);
        sub_1CF640(3, 2, 27, 1);
        sub_1CF640(3, 2, 28, 1);
        sub_1CF640(3, 2, 29, 1);
        sub_1CF640(3, 2, 30, 1);
        sub_1CF640(3, 2, 31, 1);
        sub_1CF640(3, 2, 32, 1);
        sub_1CF640(3, 2, 33, 1);
        sub_1CF640(3, 2, 34, 1);
        sub_1CF640(4, 0, 1, 1);
        sub_1CF640(4, 0, 2, 1);
        sub_1CF640(4, 0, 3, 1);
        sub_1CF640(4, 0, 4, 1);
        sub_1CF640(4, 0, 5, 1);
        sub_1CF640(4, 0, 6, 1);
        sub_1CF640(4, 0, 7, 1);
        sub_1CF640(4, 0, 8, 1);
        sub_1CF640(4, 0, 9, 1);
        sub_1CF640(4, 0, 10, 1);
        sub_1CF640(4, 0, 11, 1);
        sub_1CF640(4, 0, 12, 1);
        sub_1CF640(4, 0, 13, 1);
        sub_1CF640(4, 0, 14, 1);
        sub_1CF640(4, 0, 15, 1);
        sub_1CF640(4, 0, 16, 1);
        sub_1CF640(4, 0, 17, 1);
        sub_1CF640(4, 0, 18, 1);
        sub_1CF640(4, 0, 19, 1);
        sub_1CF640(4, 0, 20, 1);
        sub_1CF640(4, 0, 21, 1);
        sub_1CF640(4, 0, 22, 1);
        sub_1CF640(4, 1, 26, 3);
        dword_75AF20 = 1;
    }
    if (dword_79094C == 9)
        dword_75AF20 = 1;
}

/* the door `key` is shut (guess): the block of the view is one of two, take the other */
static int sub_1D1280(int key, int from, int to)
{
    Prop *door = sub_B2350(key);

    if (door && !sub_B0F90(door)) {
        if (dword_4FCE70 == from) {
            dword_4FCE70 = to;
            return 1;
        }
        if (dword_4FCE70 == to)
            dword_4FCE70 = from;
        return 1;
    }
    return 0;
}

void sub_1D12D0(void)
{
    int i;

    if (dword_75AF20)
        for (i = 1; i < g_numRooms; i++)
            g_roomObjs[i]->obj->shownParts = 255;
}

/* each view: show in every room the parts that belong to the block it is in; then what single levels want */
void sub_1D1310(void)
{
    int other, link;
    unsigned int i;

    if (!dword_75AF20)
        return;
    if (dword_4E7944 > 0)
        dword_4FCE70 = g_blockOfRoom[dword_7B0CC0->room];
    if (dword_7B0C7C)
        dword_7B0C7C->unk1548 = dword_4FCE70;
    dword_7B0CC0->unk2C0 = dword_4FCE70;
    if (dword_4FCE70 == 255) {
        for (other = 0; other < g_numBlocks; other++)
            for (i = 0; i < dword_75AF1C[other].count; i++)
                g_roomObjs[dword_75AF1C[other].rooms[i].room]->obj->shownParts = 255;
        if (dword_79094C == 4)
            g_roomObjs[82]->obj->shownParts = 3;
        return;
    }
    if (dword_4FCE70 < 0)
        return;
    for (other = 0; other < g_numBlocks; other++) {
        link = g_numBlocks * dword_4FCE70 + other;

        for (i = 0; i < dword_75AF1C[link].count; i++)
            g_roomObjs[dword_75AF1C[link].rooms[i].room]->obj->shownParts = dword_75AF1C[link].rooms[i].value;
    }
    if (dword_79094C == 18) {
        if (sub_1D1280('DTSL', 1, 3) || sub_1D1280('DTSH', 0, 3) || sub_1D1280('GBDD', 0, 4)) {
            for (other = 0; other < g_numBlocks; other++) {
                link = g_numBlocks * dword_4FCE70 + other;

                for (i = 0; i < dword_75AF1C[link].count; i++)
                    g_roomObjs[dword_75AF1C[link].rooms[i].room]->obj->shownParts |= dword_75AF1C[link].rooms[i].value;
            }
        }
    }
    if (dword_79094C == 4) {
        if (dword_4FCE70 == 0 || dword_4FCE70 == 1 || dword_4FCE70 == 12 || dword_4FCE70 == 6 || dword_4FCE70 == 7 || dword_4FCE70 == 9) {
            sub_879C0(82);
            sub_879C0(167);
            sub_879C0(166);
            sub_879C0(169);
            sub_879C0(83);
            sub_879C0(62);
        } else {
            sub_879E0(82);
            sub_879E0(167);
            sub_879E0(166);
            sub_879E0(169);
            sub_879E0(83);
            sub_879E0(62);
        }
    }
    if (dword_79094C == 9) {
        if (dword_7B0C7C->unkF54 == 54) {
            sub_879C0(79);
            sub_879C0(93);
            sub_879C0(95);
            sub_879C0(80);
        } else {
            sub_879E0(79);
            sub_879E0(93);
            sub_879E0(95);
            sub_879E0(80);
        }
        if (dword_4FCE70 == 2 || dword_4FCE70 == 10)
            sub_879C0(76);
        else
            sub_879E0(76);
    }
    if (dword_79094C == 11) {
        Prop *train = propFindByName('LPTR');

        if (dword_4FCE70 == -1 || (dword_4FCE70 != 20 && absFloat(dword_7B0CC0->unk27C.z) > 4.0f)) {
            train->obj->shownParts = ~(1 << (&dword_75AF14)[dword_7B0C7C->num]);
        } else if (dword_4FCE70 != 255 && dword_7B0C7C) {
            Prop *list[6];
            int n = propGroupList('FLWL', list, 6);
            int k;

            (&dword_75AF14)[dword_7B0C7C->num] = dword_4FCE70;
            if (dword_4FCE70 == 20) {
                Prop *gate = propFindByName('FLWG');

                train->obj->shownParts = 0x1EE0;
                if (gate) {
                    if (dword_7B0C7C->unkF54 == 97) {
                        gate->flags |= 1;
                        gate->roomNum = 213;
                        for (k = 0; k < n; k++) {
                            list[k]->pos.x = list[k]->unk0A8.x + train->pos.x;
                            list[k]->flags |= 0x40000001;
                            list[k]->roomNum = 213;
                        }
                    } else {
                        for (k = 0; k < n; k++)
                            list[k]->flags &= ~1;
                    }
                }
            } else {
                if (dword_7B0C7C->num == 0)
                    train->obj->shownParts = -1;
                for (k = 0; k < n; k++)
                    list[k]->flags &= ~1;
                train->obj->shownParts &= ~(1 << dword_4FCE70);
                if (dword_4FCE70 != 19)
                    train->obj->shownParts &= ~(1 << (dword_4FCE70 + 1));
                if (dword_4FCE70 != 0)
                    train->obj->shownParts &= ~(1 << (dword_4FCE70 - 1));
                if (dword_4FCE70 == 1) {
                    train->obj->shownParts &= ~8;
                } else if (dword_4FCE70 == 5) {
                    train->obj->shownParts &= ~0x80;
                } else if (dword_4FCE70 == 7) {
                    train->obj->shownParts &= ~0x200;
                    train->obj->shownParts &= ~0x20;
                } else if (dword_4FCE70 == 3) {
                    train->obj->shownParts &= ~2;
                }
            }
        }
    }
}
