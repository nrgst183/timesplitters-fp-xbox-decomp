/* flags: /GS */
/* the accounts on the console, as the game asks for them (the original's name of the file is not known) */
#include "fesl/util.h"
#include "fesl/platform.h"

/* an account that is empty at first */
struct EmptyUser : public FeslSavedUser { EmptyUser() { name[0] = 0; } };

OnlineObject::OnlineObject()
{
    data = new EmptyUser;
}

char *OnlineObject::sub_3ABA20()
{
    return ((FeslSavedUser *)data)->name;
}

void OnlineObject::sub_3ABA30(char *code)
{
    FeslSavedUser *user = (FeslSavedUser *)data;

    sub_3A9CB0(user->passcode, sizeof(user->passcode), code);
}

FeslId::FeslId()
{
}

int FeslId::sub_3ABA60(const char *options)
{
    return sub_3B5530(options);
}

void FeslId::sub_3ABA70(int value)
{
    sub_3B5990('serv', value, 0, 0);
}

void FeslId::sub_3ABA90(int flags)
{
    sub_3B5C50(flags);
}

/* the accounts on this console; how many, negative = an error */
int FeslId::sub_3ABAA0(int what, OnlineObject *out, int max)
{
    if (max <= 0 || !out)
        return -3;

    FeslSavedUser *users = new FeslSavedUser[max];
    int count = sub_3B5670(what, users, max);

    if (count > 0) {
        for (int i = 0; i < max && i < count; i++)
            *(FeslSavedUser *)out[i].data = users[i];
    }
    delete users;
    return count;
}

int FeslId::sub_3ABB30(OnlineObject *account, const char *service)
{
    return sub_3B5780((FeslSavedUser *)account->data, service);
}

void FeslId::sub_3ABB50()
{
    sub_3B5930();
}

int FeslId::sub_3ABB60(int command, int data, int size)
{
    return sub_3B59D0(command, (void *)data, size);
}

OnlineObject::~OnlineObject()
{
    if (data)
        delete data;
}
