#ifndef FESL_FRIENDS_H
#define FESL_FRIENDS_H
/* the friends and the muted players of the console's online service. C; include xonline.h before it */
#ifdef __cplusplus
extern "C" {
#endif

typedef struct FeslFriendList {                 /* 0x219C bytes */
    int   count;                                /* 0x0000 */
    XONLINE_FRIEND friends[MAX_FRIENDS];        /* 0x0004 */
} FeslFriendList;
ASSERT_SIZE(FeslFriendList, 0x219C);

typedef struct FeslFriendChange {               /* 0x1C bytes */
    char  name[16];                             /* 0x00 */
    int   kind;                                 /* 0x10 'A' = new, 'C' = changed, 'D' = gone */
    DWORD state;                                /* 0x14 XONLINE_FRIENDSTATE_FLAG_.. */
    DWORD changed;                              /* 0x18 the flags that are not as before */
} FeslFriendChange;

/* FeslFriends is a class of the library (fesl.h) */
typedef struct FeslFriendsC {                   /* 0x5620 bytes, made by 0x3C16A0 */
    void *(*alloc)(int size);                   /* 0x0000 */
    void (*release)(void *memory);              /* 0x0004 */
    int   known;                                /* 0x0008 1 = the friends have been read once; handed to the call for changes */
    XONLINETASK_HANDLE startTask;               /* 0x000C */
    XONLINETASK_HANDLE listTask;                /* 0x0010 */
    XONLINETASK_HANDLE muteTask;                /* 0x0014 */
    int   next;                                 /* 0x0018 the list that is filled next; the other one holds */
    FeslFriendList lists[2];                    /* 0x001C */
    FeslFriendChange changes[26];               /* 0x4354 25 are told at a time */
    void *changeArg;                            /* 0x462C */
    void (*changeCall)(struct FeslFriendsC *f, int count, int known, FeslFriendChange *changes, void *arg);        /* 0x4630 */
    void *logArg;                               /* 0x4634 */
    void (*logCall)(void *arg, const char *text);                                                           /* 0x4638 */
    void (*inviteCall)(struct FeslFriendsC *f, const char *name, int accepted, DWORD state, DWORD title, void *arg);   /* 0x463C a friend who took our invitation is there */
    void *inviteArg;                            /* 0x4640 */
    void (*muteCall)(struct FeslFriendsC *f, const char *users, void *arg);                                        /* 0x4644 */
    void *muteArg;                              /* 0x4648 */
    XNKID session;                              /* 0x464C */
    XONLINE_MUTELISTUSER muted[MAX_MUTELISTUSERS];      /* 0x4654 */
    DWORD mutedCount;                           /* 0x55F4 */
    XONLINETASK_HANDLE otherTask;               /* 0x55F8 closed at the end, never set in this file */
    char  presence[36];                         /* 0x55FC told to friends with an invitation, 31 characters are written (guess: the length) */
} FeslFriendsC;
ASSERT_SIZE(FeslFriendsC, 0x5620);

int  sub_3C1330(FeslFriendsC *f, DWORD user, XONLINETASK_HANDLE startTask, XONLINETASK_HANDLE listTask, FeslFriendList *list);
void sub_3C1400(FeslFriendsC *f, int count, FeslFriendList *list, FeslFriendChange *changes);
void sub_3C14B0(FeslFriendsC *f);
int  sub_3C1550(FeslFriendsC *f);
int  sub_3C15C0(FeslFriendsC *f);
int  sub_3C1650(FeslFriendsC *f, int unused, void (*call)(FeslFriendsC *, int, int, FeslFriendChange *, void *), void *arg);
void sub_3C1680(FeslFriendsC *f, void (*call)(FeslFriendsC *, const char *, void *), void *arg);
FeslFriendsC *sub_3C16A0(void *(*alloc)(int size), void (*release)(void *memory));
void sub_3C16E0(FeslFriendsC *f);
int  sub_3C1700(FeslFriendsC *f, const char *name);
int  sub_3C1750(FeslFriendsC *f, const char *name, int what);
int  sub_3C18A0(FeslFriendsC *f, const char *name, int what);
void sub_3C1A90(FeslFriendsC *f, const char *presence);
void sub_3C1AB0(FeslFriendsC *f, FeslFriendList *before, FeslFriendList *now, FeslFriendChange *changes);
void sub_3C1D20(FeslFriendsC *f);
#ifdef __cplusplus
}
#endif
#endif
