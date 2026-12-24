#ifndef IGCS_H
#define IGCS_H
/* the scenes that the game draws itself, 24 entries */
typedef struct IgcsFile {
    char  path[0x50];           /* 0x00 pak/igcs/igcs1 */
    char  name[8];              /* 0x50 igcs_01 */
    int   id;                   /* 0x58 */
} IgcsFile;
ASSERT_SIZE(IgcsFile, 92);
extern IgcsFile dword_513E60[24];
#endif
