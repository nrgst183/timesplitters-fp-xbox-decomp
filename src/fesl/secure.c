/* a connection by SSL 2.0 (the client's side), in C (the original's name of the file is not known) */
#include <stdlib.h>
#include "fesl/secure.h"

/* a name of X.509 for the kind of an entry: the bytes of its object identifier */
typedef struct FeslObjectId {
    int   kind;                 /* 0x00 0 = the end of the list */
    int   size;                 /* 0x04 */
    unsigned char text[16];     /* 0x08 */
} FeslObjectId;
enum { ID_COUNTRY = 1, ID_STATE, ID_CITY, ID_COMPANY, ID_UNIT, ID_COMMON, ID_RSA, ID_MD5_RSA, ID_SHA1_RSA };

static const FeslObjectId g_objectIds[] = {                     /* 0x4B6578 */
    { ID_COUNTRY,  3, { 0x55, 4, 6 } },
    { ID_CITY,     3, { 0x55, 4, 7 } },
    { ID_STATE,    3, { 0x55, 4, 8 } },
    { ID_COMPANY,  3, { 0x55, 4, 10 } },
    { ID_UNIT,     3, { 0x55, 4, 11 } },
    { ID_COMMON,   3, { 0x55, 4, 3 } },
    { ID_RSA,      9, { 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 1, 1, 1 } },
    { ID_MD5_RSA,  9, { 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 1, 1, 4 } },
    { ID_SHA1_RSA, 9, { 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 1, 1, 5 } },
    { 0 }
};
static const unsigned char g_cipher[3] = { 1, 0, 0x80 };        /* 0x4B6668 RC4 with 128 bits and MD5, the only one offered */
extern const FeslAuthority g_authorities[];                     /* 0x4B67F0 */

static struct {                 /* 0x7724DC what chance is made of */
    unsigned int start;         /* 0x00 the time of the first call */
    unsigned int times;         /* 0x04 the sum of the times of all calls */
    unsigned int calls;         /* 0x08 */
    unsigned int stack;         /* 0x0C the sum of what stood on the stack */
} g_chance;

/* fills out by chance; without out it only stirs */
void sub_3C1DC0(unsigned char *out, int size, FeslRc4 *work)
{
    int i;

    if (g_chance.start == 0)
        g_chance.start = sub_3C0CC0();
    g_chance.times += sub_3C0CC0();
    g_chance.calls++;
    for (i = 0; i < 32; i++)
        g_chance.stack += (&i)[i];
    if (out) {
        sub_3C6730(work, (const unsigned char *)&g_chance, sizeof(g_chance), 3);
        sub_3C6890(work, out, size);
    }
}

/* ends the connection and makes all ready for the next */
int sub_3C1E50(FeslSecure *c, int ssl)
{
    FeslSsl *s;
    int i;

    if (c->socket) {
        sub_3BC630(c->socket);
        c->socket = 0;
    }
    if (c->lookup) {
        c->lookup->free(c->lookup);
        c->lookup = 0;
    }
    c->state = SECURE_NONE;
    c->closed = 1;
    if (ssl == 0) {
        if (c->ssl) {
            sub_3ABC50(c->ssl);
            c->ssl = 0;
        }
    } else if (c->ssl == 0) {
        c->ssl = sub_3ABC20(sizeof(*c->ssl));
        if (c->ssl) {
            memset(c->ssl, 0, sizeof(*c->ssl));
            sub_3C1DC0(0, 0, &c->ssl->read);
        }
    }
    s = c->ssl;
    if (s) {
        s->challengeSize = 16;
        for (i = 0; i < s->challengeSize; i++)
            s->challenge[i] = (unsigned char)(i + '0');
        s->outDone = 0;
        s->outEnd = 0;
        s->outCount = 0;
        s->inDone = 0;
        s->inSize = 0;
        s->inCount = 0;
        s->inData = 0;
        s->masterSize = 0;
        s->readSize = 0;
        s->writeSize = 0;
    }
    if (ssl && s == 0)
        return -8;
    return 0;
}

/* makes a record of it, ready to be sent.
   FORM UNCERTAIN: `& 255` on the four bytes of the counter. Shown: the third byte is loaded alone (0x3C204A), where the sister sub_3C2150 shifts the whole word (0x3C21BB),
   so the two were written differently. That it was this mask, and on all four bytes, is a guess: three spellings give the same bytes */
static int sub_3C1F80(FeslSecure *c, const unsigned char *data, int size)
{
    FeslSsl *s = c->ssl;
    unsigned char count[4];
    FeslMd5 md5;
    int head, start, end, length;

    if (size < 1 || size > 0x3E80)
        return -1;
    end = 4;
    head = end;
    if (s->writeSize > 0)
        end = 20;
    start = end;
    memcpy(s->out + start, data, size);
    end += size;
    if (s->blockSize > 0)
        size = (s->blockSize - size % s->blockSize) % s->blockSize;
    else
        size = 0;
    memset(s->out + end, 0, size);
    end += size;
    if (s->writeSize > 0) {
        count[0] = (unsigned char)((s->outCount >> 24) & 255);
        count[1] = (unsigned char)((s->outCount >> 16) & 255);
        count[2] = (unsigned char)((s->outCount >> 8) & 255);
        count[3] = (unsigned char)(s->outCount & 255);
        sub_3BC270(&md5);
        sub_3BC2A0(&md5, s->writeKey, s->writeSize);
        sub_3BC2A0(&md5, s->out + start, end - start);
        sub_3BC2A0(&md5, count, 4);
        sub_3BC300(&md5, s->out + 4, 16);
    }
    length = end - 4;
    if (s->writeSize > 0)
        sub_3C6890(&s->write, s->out + 4, length);
    if (size > 0) {
        head = 3;
        s->out[head] = (unsigned char)size;
    }
    s->out[--head] = (unsigned char)length;
    s->out[--head] = (unsigned char)(length >> 8);
    if (size == 0)
        s->out[head] |= 0x80;
    s->outDone = head;
    s->outEnd = end;
    s->outCount++;
    return 0;
}

/* the text of the record that has come whole, 0 when its check is wrong */
static unsigned char *sub_3C2150(FeslSecure *c)
{
    FeslSsl *s = c->ssl;
    unsigned char *data = s->in;
    int size;
    unsigned char count[4];
    unsigned char check[16];
    FeslMd5 md5;

    data += data[0] > 0x7F ? 2 : 3;
    size = s->in + s->inSize - data;
    if (s->readSize > 0) {
        sub_3C6890(&s->read, data, size);
        count[0] = (unsigned char)(s->inCount >> 24);
        count[1] = (unsigned char)(s->inCount >> 16);
        count[2] = (unsigned char)(s->inCount >> 8);
        count[3] = (unsigned char)s->inCount;
        sub_3BC270(&md5);
        sub_3BC2A0(&md5, s->readKey, s->readSize);
        sub_3BC2A0(&md5, data + 16, size - 16);
        sub_3BC2A0(&md5, count, 4);
        sub_3BC300(&md5, check, 16);
        if (memcmp(check, data, 16) != 0) {
            data = 0;
        } else {
            data += 16;
            s->inDone = s->inSize = size - 16;
        }
    }
    s->inCount++;
    return data;
}

static void sub_3C2260(const unsigned char *data, int size, unsigned char *out)
{
    FeslMd5 md5;

    sub_3BC270(&md5);
    sub_3BC2A0(&md5, data, size);
    sub_3BC300(&md5, out, 16);
}

static void sub_3C22A0(const unsigned char *data, int size, unsigned char *out)
{
    FeslSha1 sha;

    sub_3C6B30(&sha);
    sub_3C6B70(&sha, data, size);
    sub_3C6C30(&sha, out, 20);
}

/* what the authority has signed: the hash at the end of the opened signature */
static void sub_3C22E0(const FeslAuthority *authority, const unsigned char *sign, int signSize, unsigned char *hash, int hashSize)
{
    FeslRsa rsa;

    sub_3C7360(&rsa, authority->modulus, authority->modulusSize, authority->exponent, sizeof(authority->exponent));
    sub_3C7460(&rsa, sign, signSize);
    sub_3C7480(&rsa);
    memcpy(hash, rsa.data + (signSize & ~1) - hashSize, hashSize);
}

/* the head of an element of ASN.1: its kind and size; the place behind it, 0 when it does not end before end */
static const unsigned char *sub_3C2350(const unsigned char *data, const unsigned char *end, int *kind, int *size)
{
    unsigned int length;
    int count;

    if (size)
        *size = 0;
    if (kind)
        *kind = 0;
    if (data == 0)
        return 0;
    if (data == end)
        return 0;
    if (kind)
        *kind = *data;
    data++;
    if (data == end)
        return 0;
    length = *data;
    data++;
    if (length > 0x7F) {
        count = length & 0x7F;
        for (length = 0; count > 0; count--) {
            if (data == end)
                return 0;
            length = (length << 8) | *data++;
        }
    }
    if (size)
        *size = length;
    return data;
}

static int sub_3C23C0(const unsigned char *data, int size)
{
    int i, kind = 0;

    for (i = 0; g_objectIds[i].kind != 0; i++) {
        if (size >= g_objectIds[i].size && memcmp(data, g_objectIds[i].text, g_objectIds[i].size) == 0) {
            kind = g_objectIds[i].kind;
            break;
        }
    }
    return kind;
}

/* a text of the certificate into a field; what does not fit is left out */
static __inline void copyText(char *out, int outSize, const unsigned char *data, int size)
{
    for (; size > 0 && outSize > 1; size--, outSize--)
        *out++ = *data++;
    if (outSize > 0)
        *out = 0;
}

/* reads the server's certificate and checks for whom it is and who has signed it.
   NONMATCHING: 3,161 bytes, 2 differ: base and index of one address change places at 0x3C2999 and 0x3C29CC (the company and the unit of the owner) */
int sub_3C2410(FeslSecure *c, FeslCert *cert, const unsigned char *data, int size)
{
    const unsigned char *end = data + size;
    const unsigned char *body, *bodyEnd, *issuerEnd, *subjectEnd, *algorithmEnd, *partEnd, *keyEnd;
    const FeslAuthority *authority;
    unsigned char hash[20], signedHash[20];
    int kind, id, bodySize, hashSize;

    memset(cert, 0, sizeof(*cert));
    /* all of it, then the part that is signed */
    data = sub_3C2350(data, end, &kind, &size);
    if (data == 0 || kind != 0x30)
        return -1;
    body = data;
    data = sub_3C2350(data, end, &kind, &size);
    if (data == 0 || kind != 0x30)
        return -2;
    bodySize = size + 4;            /* with its own head, which is taken to be 4 bytes */
    bodyEnd = data + size;
    if (*data != 2) {
        data = sub_3C2350(data, end, 0, &size);
        if (data == 0)
            return -3;
        data += size;
    }
    data = sub_3C2350(data, bodyEnd, &kind, &size);
    if (data == 0 || size < 0 || size > sizeof(cert->serial))
        return -4;
    cert->serialSize = size;
    memcpy(cert->serial, data, size);
    data = sub_3C2350(data + size, bodyEnd, &kind, &size);
    if (data == 0 || kind != 0x30)
        return -5;
    algorithmEnd = data + size;
    data = sub_3C2350(data, bodyEnd, &kind, &size);
    if (data == 0 || kind != 6)
        return -6;
    cert->signKind = sub_3C23C0(data, size);
    if (cert->signKind == 0)
        return -7;
    data = sub_3C2350(algorithmEnd, bodyEnd, &kind, &size);
    if (data == 0 || kind != 0x30)
        return -8;
    issuerEnd = data + size;
    /* single entries, each with its object identifier and a text */
    id = 0;
    while ((data = sub_3C2350(data, issuerEnd, &kind, &size)) != 0) {
        if (kind == 0x30 || kind == 0x31)
            continue;
        if (kind == 6) {
            id = sub_3C23C0(data, size);
        } else if (kind == 0x13 || kind == 0x14) {
            if (id == ID_COUNTRY)
                copyText(cert->issuer.country, sizeof(cert->issuer.country), data, size);
            else if (id == ID_STATE)
                copyText(cert->issuer.state, sizeof(cert->issuer.state), data, size);
            else if (id == ID_CITY)
                copyText(cert->issuer.city, sizeof(cert->issuer.city), data, size);
            else if (id == ID_COMPANY)
                copyText(cert->issuer.company, sizeof(cert->issuer.company), data, size);
            else if (id == ID_UNIT)
                copyText(cert->issuer.unit, sizeof(cert->issuer.unit), data, size);
            else if (id == ID_COMMON)
                copyText(cert->issuer.common, sizeof(cert->issuer.common), data, size);
            id = 0;
        }
        data += size;
    }
    data = sub_3C2350(issuerEnd, end, &kind, &size);
    if (data == 0 || kind != 0x30)
        return -9;
    data = sub_3C2350(data, end, &kind, &size);
    if (data == 0 || kind != 0x17)
        return -10;
    copyText(cert->from, sizeof(cert->from), data, size);
    data += size;
    data = sub_3C2350(data, end, &kind, &size);
    if (data == 0 || kind != 0x17)
        return -11;
    copyText(cert->until, sizeof(cert->until), data, size);
    data += size;
    data = sub_3C2350(data, end, &kind, &size);
    if (data == 0 || kind != 0x30)
        return -12;
    subjectEnd = data + size;
    id = 0;
    while ((data = sub_3C2350(data, subjectEnd, &kind, &size)) != 0) {
        if (kind == 0x30 || kind == 0x31)
            continue;
        if (kind == 6) {
            id = sub_3C23C0(data, size);
        } else if (kind == 0x13 || kind == 0x14) {
            if (id == ID_COUNTRY)
                copyText(cert->subject.country, sizeof(cert->subject.country), data, size);
            else if (id == ID_STATE)
                copyText(cert->subject.state, sizeof(cert->subject.state), data, size);
            else if (id == ID_CITY)
                copyText(cert->subject.city, sizeof(cert->subject.city), data, size);
            else if (id == ID_COMPANY)
                copyText(cert->subject.company, sizeof(cert->subject.company), data, size);
            else if (id == ID_UNIT)
                copyText(cert->subject.unit, sizeof(cert->subject.unit), data, size);
            else if (id == ID_COMMON)
                copyText(cert->subject.common, sizeof(cert->subject.common), data, size);
            id = 0;
        }
        data += size;
    }
    data = sub_3C2350(subjectEnd, end, &kind, &size);
    if (data == 0 || kind != 0x30)
        return -13;
    data = sub_3C2350(data, end, &kind, &size);
    if (data == 0 || kind != 0x30)
        return -14;
    partEnd = data + size;
    data = sub_3C2350(data, partEnd, &kind, &size);
    if (data == 0 || kind != 6)
        return -15;
    cert->keyKind = sub_3C23C0(data, size);
    data = sub_3C2350(partEnd, end, &kind, &size);
    if (data == 0 || kind != 3 || size < 1 || size > sizeof(cert->key))
        return -16;
    cert->keySize = size - 1;
    memcpy(cert->key, data + 1, size - 1);
    /* behind the signed part: how it is signed, and the signature */
    data = sub_3C2350(bodyEnd, algorithmEnd, &kind, &size);        /* the original's end: one that lies in front of it, so nothing ends it */
    if (data == 0 || kind != 0x30)
        return -18;
    partEnd = data + size;
    data = sub_3C2350(data, partEnd, &kind, &size);
    if (data == 0 || kind != 6)
        return -19;
    cert->signKind = sub_3C23C0(data, size);
    data = sub_3C2350(partEnd, end, &kind, &size);
    if (data == 0 || kind != 3 || size - 1 < 0 || size - 1 > sizeof(cert->sign))
        return -20;
    cert->signSize = size - 1;
    memcpy(cert->sign, data + 1, size - 1);
    if (cert->keyKind == ID_RSA) {
        keyEnd = cert->key + cert->keySize;
        data = sub_3C2350(cert->key, keyEnd, &kind, &size);
        if (data == 0 || kind != 0x30)
            return -21;
        data = sub_3C2350(data, keyEnd, &kind, &size);
        if (data == 0 || kind != 2 || size < 4 || size > sizeof(cert->modulus))
            return -22;
        if (data[0] == 0) {
            cert->modulusSize = size - 1;
            memcpy(cert->modulus, data + 1, size - 1);
        } else {
            cert->modulusSize = size;
            memcpy(cert->modulus, data, size);
        }
        data += size;
        data = sub_3C2350(data, cert->key + cert->keySize, &kind, &size);
        if (data == 0 || kind != 2 || size < 1 || size > sizeof(cert->exponent))
            return -23;
        if (data[0] == 0) {
            cert->exponentSize = size - 1;
            memcpy(cert->exponent, data + 1, size - 1);
        } else {
            cert->exponentSize = size;
            memcpy(cert->exponent, data, size);
        }
    }
    if (strcmp(c->name, cert->subject.common) != 0)
        return -24;
    for (authority = g_authorities; authority->country; authority++) {
        if (strcmp(authority->country, cert->issuer.country) == 0 && strcmp(authority->state, cert->issuer.state) == 0
            && strcmp(authority->city, cert->issuer.city) == 0 && strcmp(authority->company, cert->issuer.company) == 0
            && strcmp(authority->common, cert->issuer.common) == 0)
            break;
    }
    if (authority->country == 0)
        return -25;
    if (authority->modulusSize != cert->signSize)
        return -26;
    switch (cert->signKind) {
    case ID_MD5_RSA:
        sub_3C2260(body, bodySize, hash);
        hashSize = 16;
        break;
    case ID_SHA1_RSA:
        sub_3C22A0(body, bodySize, hash);
        hashSize = 20;
        break;
    default:
        hashSize = 0;
        break;
    }
    sub_3C22E0(authority, cert->sign, cert->signSize, signedHash, hashSize);
    if (memcmp(hash, signedHash, hashSize) != 0)
        return -27;
    return 0;
}

FeslSecure *sub_3C3070(void)
{
    FeslSecure *c = sub_3ABC20(sizeof(*c));

    if (c)
        memset(c, 0, sizeof(*c));
    return c;
}

void sub_3C30A0(FeslSecure *c)
{
    sub_3C1E50(c, 0);
    sub_3ABC50(c);
}

FeslSecure *sub_3C30C0(FeslSecure *c, int ssl, struct sockaddr *address, int *size)
{
    FeslNetSocket *socket;
    FeslSecure *made;

    if (ssl != 0)
        return 0;
    socket = sub_3BC860(c->socket, address, size);
    if (socket) {
        made = sub_3C3070();
        if (made) {
            made->socket = socket;
            memcpy(&made->address, address, *size);
            made->state = SECURE_PLAIN;
            return made;
        }
        sub_3BC630(socket);
    }
    return 0;
}

int sub_3C3150(FeslSecure *c, int ssl, const char *name, unsigned int address, int port)
{
    int result, i;

    result = sub_3C1E50(c, ssl);
    if (result != 0)
        return result;
    c->socket = sub_3BC580(AF_INET, SOCK_STREAM, 0);
    if (c->socket == 0)
        return -9;
    SOCKADDR_CLEAR(&c->address);
    if (name == 0)
        name = "";
    if (port <= 0)
        port = c->ssl ? 443 : 80;
    for (i = 0; name[i] != 0 && name[i] != ':' && i < sizeof(c->name) - 1; i++)
        c->name[i] = name[i];
    c->name[i] = 0;
    sub_3BD0F0(&c->address, c->name);
    if (NET_GET(SOCKADDR_BYTES(&c->address, 4)) == 0)
        NET_SET(SOCKADDR_BYTES(&c->address, 4), address);
    if (name[i] == ':') {
        SOCKADDR_BYTES(&c->address, 2)[0] = (unsigned char)(atoi(name + i + 1) >> 8);
        SOCKADDR_BYTES(&c->address, 2)[1] = (unsigned char)atoi(name + i + 1);
    } else {
        SOCKADDR_BYTES(&c->address, 2)[0] = (unsigned char)(port >> 8);
        SOCKADDR_BYTES(&c->address, 2)[1] = (unsigned char)port;
    }
    if (NET_GET(SOCKADDR_BYTES(&c->address, 4)) == 0) {
        c->lookup = sub_3BCE10(c->name, 30000);
        c->state = SECURE_LOOKUP;
    } else {
        c->state = SECURE_CONNECT;
    }
    return 0;
}

typedef struct FeslHello {      /* the first record: what we can */
    unsigned char kind;         /* 0x00 1 */
    unsigned char version[2];   /* 0x01 */
    unsigned char cipherSize[2];    /* 0x03 */
    unsigned char idSize[2];    /* 0x05 */
    unsigned char challengeSize[2]; /* 0x07 */
    unsigned char data[1];      /* 0x09 the ciphers, then the challenge */
} FeslHello;

typedef struct FeslMasterKey {  /* the second: the key, for the server's eyes only */
    unsigned char kind;         /* 0x00 2 */
    unsigned char cipher[3];    /* 0x01 */
    unsigned char plainSize[2]; /* 0x04 */
    unsigned char keySize[2];   /* 0x06 */
    unsigned char argumentSize[2];  /* 0x08 */
    unsigned char data[1];      /* 0x0A */
} FeslMasterKey;

void sub_3C32F0(FeslSecure *c)
{
    FeslSsl *s = c->ssl;
    unsigned char record[1024];
    FeslMd5 md5;
    FeslRsa rsa;
    unsigned char *data, *place;
    int result, certSize, cipherSize, idSize;

    if (c->socket && c->state >= SECURE_HELLO && c->state <= SECURE_OPEN) {
        if (s->outDone < s->outEnd) {
            result = sub_3BC920(c->socket, (char *)s->out + s->outDone, s->outEnd - s->outDone, 0, 0, 0);
            if (result > 0)
                s->outDone += result;
            if (s->outDone == s->outEnd)
                s->outDone = s->outEnd = 0;
        }
        if (s->inSize < 4) {
            result = sub_3BCA00(c->socket, (char *)s->in + s->inSize, 4 - s->inSize, 0, 0, 0);
            if (result > 0) {
                s->inSize += result;
                s->inDone = s->inSize;
            }
            if (result < 0)
                c->closed = 1;
        }
        if (s->inSize == 4) {
            s->inSize = (s->in[0] << 8) | s->in[1];
            if (s->inSize < 0x8000)
                s->inSize = (s->inSize & 0x3FFF) + s->in[2] + 3;
            else
                s->inSize = (s->inSize & 0x7FFF) + 2;
        }
        if (s->inDone < s->inSize) {
            result = sub_3BCA00(c->socket, (char *)s->in + s->inDone, s->inSize - s->inDone, 0, 0, 0);
            if (result > 0)
                s->inDone += result;
            if (result < 0)
                c->closed = 1;
        }
    }

    if (c->state == SECURE_LOOKUP) {
        if (c->lookup->poll(c->lookup)) {
            if (c->lookup->address == 0) {
                c->state = SECURE_NO_ADDRESS;
            } else {
                c->state = SECURE_CONNECT;
                NET_SET(SOCKADDR_BYTES(&c->address, 4), c->lookup->address);
            }
            c->lookup->free(c->lookup);
            c->lookup = 0;
        }
    }
    if (c->state == SECURE_CONNECT) {
        sub_3BC7D0(c->socket, &c->address, sizeof(c->address));
        c->state = SECURE_WAIT;
    }
    if (c->state == SECURE_WAIT) {
        result = sub_3BCB80(c->socket, FESL_TAG('s', 't', 'a', 't'), 0, 0);
        if (result > 0) {
            c->state = s ? SECURE_HELLO : SECURE_PLAIN;
            c->closed = 0;
        }
        if (result < 0) {
            c->state = SECURE_NO_SERVER;
            c->closed = 1;
        }
    }
    if (c->state == SECURE_HELLO) {
        FeslHello *hello = (FeslHello *)record;

        memset(hello, 0, sizeof(*hello));
        hello->kind = 1;
        hello->version[0] = 0;
        hello->version[1] = 2;
        hello->cipherSize[0] = 0;
        hello->cipherSize[1] = sizeof(g_cipher);
        data = hello->data;
        memcpy(data, g_cipher, sizeof(g_cipher));
        data += sizeof(g_cipher);
        hello->idSize[0] = 0;
        hello->idSize[1] = 0;
        hello->challengeSize[0] = (unsigned char)(s->challengeSize >> 8);
        hello->challengeSize[1] = (unsigned char)s->challengeSize;
        memcpy(data, s->challenge, s->challengeSize);
        data += s->challengeSize;
        sub_3C1F80(c, record, data - record);
        c->state = SECURE_CERT;
    }
    if (c->state == SECURE_CERT && s->inDone == s->inSize && s->inSize > 4) {
        data = sub_3C2150(c);
        certSize = (data[5] << 8) | data[6];
        cipherSize = (data[7] << 8) | data[8];
        idSize = (data[9] << 8) | data[10];
        place = data + 11;
        if (sub_3C2410(c, &s->cert, place, certSize) < 0) {
            c->state = SECURE_BAD_CERT;
        } else {
            place += certSize;
            memcpy(s->cipher, place, sizeof(s->cipher));
            s->connectionSize = idSize;
            memcpy(s->connection, place + cipherSize, idSize);
            c->state = SECURE_KEY;
            s->inDone = s->inSize = 0;
        }
    }
    if (c->state == SECURE_KEY) {
        FeslMasterKey *master = (FeslMasterKey *)record;

        s->masterSize = s->cipher[2] >> 3;
        sub_3C1DC0(s->master, s->masterSize, &s->read);
        sub_3BC270(&md5);
        sub_3BC2A0(&md5, s->master, s->masterSize);
        sub_3BC2A0(&md5, "0", -1);
        sub_3BC2A0(&md5, s->challenge, s->challengeSize);
        sub_3BC2A0(&md5, s->connection, s->connectionSize);
        s->readSize = 16;
        sub_3BC300(&md5, s->readKey, 16);
        sub_3C6730(&s->read, s->readKey, s->readSize, 1);
        sub_3C7360(&rsa, s->cert.modulus, s->cert.modulusSize, s->cert.exponent, s->cert.exponentSize);
        sub_3C73C0(&rsa, s->master, s->masterSize);
        sub_3C7480(&rsa);
        memset(master, 0, sizeof(*master));
        master->kind = 2;
        master->cipher[0] = s->cipher[0];
        master->cipher[1] = s->cipher[1];
        master->cipher[2] = s->cipher[2];
        master->keySize[0] = (unsigned char)(s->cert.modulusSize >> 8);
        master->keySize[1] = (unsigned char)s->cert.modulusSize;
        memcpy(master->data, rsa.data, s->cert.modulusSize);
        sub_3C1F80(c, record, s->cert.modulusSize + 10);
        c->state = SECURE_VERIFY;
    }
    if (c->state == SECURE_VERIFY && s->inDone == s->inSize && s->inSize > 4) {
        sub_3C2150(c);
        c->state = SECURE_FINISH;
        s->inDone = s->inSize = 0;
    }
    if (c->state == SECURE_FINISH) {
        sub_3BC270(&md5);
        sub_3BC2A0(&md5, s->master, s->masterSize);
        sub_3BC2A0(&md5, "1", -1);
        sub_3BC2A0(&md5, s->challenge, s->challengeSize);
        sub_3BC2A0(&md5, s->connection, s->connectionSize);
        s->writeSize = 16;
        sub_3BC300(&md5, s->writeKey, 16);
        sub_3C6730(&s->write, s->writeKey, s->writeSize, 1);
        record[0] = 3;
        memcpy(record + 1, s->connection, s->connectionSize);
        sub_3C1F80(c, record, s->connectionSize + 1);
        c->state = SECURE_FINISHED;
    }
    if (c->state == SECURE_FINISHED && s->inDone == s->inSize && s->inSize > 4) {
        sub_3C2150(c);
        s->inDone = s->inSize = 0;
        c->state = SECURE_OPEN;
    }
}

int sub_3C39B0(FeslSecure *c, const char *data, int size)
{
    FeslSsl *s = c->ssl;
    int result = -1;

    if (size < 0)
        size = strlen(data);
    if (size > 0x3E80)
        size = 0x3E80;
    if (c->state == SECURE_OPEN) {
        result = 0;
        if (s->outEnd == 0) {
            result = sub_3C1F80(c, (const unsigned char *)data, size);
            if (result >= 0)
                result = size;
        }
    }
    if (c->state == SECURE_PLAIN)
        result = sub_3BC920(c->socket, data, size, 0, 0, 0);
    return result;
}

int sub_3C3A30(FeslSecure *c, char *data, int size)
{
    FeslSsl *s = c->ssl;
    int result = -1;

    if (c->state == SECURE_OPEN) {
        result = 0;
        if (s->inData == 0 && s->inDone == s->inSize) {
            if (s->inSize > 4) {
                s->inPlace = 0;
                s->inData = sub_3C2150(c);
            } else if (c->closed) {
                result = -1;
            }
        }
        if (s->inData) {
            result = s->inSize - s->inPlace;
            if (size < result)
                result = size;
            memcpy(data, s->inData + s->inPlace, result);
            s->inPlace += result;
            if (s->inPlace >= s->inSize) {
                s->inDone = s->inSize = 0;
                s->inData = 0;
            }
        }
    }
    if (c->state == SECURE_PLAIN)
        result = sub_3BCA00(c->socket, data, size, 0, 0, 0);
    if (result > 0 && result < size)
        data[result] = 0;
    return result;
}

int sub_3C3B40(FeslSecure *c, int what, void *data, int size)
{
    int result = -1;

    if (c->socket) {
        result = sub_3BCB80(c->socket, what, data, size);
        if (what == FESL_TAG('s', 't', 'a', 't')) {
            if (c->state == SECURE_LOOKUP || (result > 0 && c->state != SECURE_PLAIN && c->state != SECURE_OPEN))
                result = 0;
        }
    }
    return result;
}

int sub_3C3B90(const FeslTicket *ticket, char *key, char *text)
{
    if (key)
        memcpy(key, ticket->key, sizeof(ticket->key));
    if (text)
        memcpy(text, ticket->text, sizeof(ticket->text));
    return 1;
}

int sub_3C3BD0(FeslCrypt *crypt, const char *key)
{
    crypt->on = 0;
    if (key) {
        crypt->on = 1;
        crypt->used = 0;
        sub_3C6730(&crypt->write, (const unsigned char *)key, 16, -1);
        sub_3C6730(&crypt->read, (const unsigned char *)key + 16, 16, -1);
    }
    return crypt->on;
}

void sub_3C3C20(FeslCrypt *crypt, unsigned char *data, int size)
{
    if (crypt->on) {
        sub_3C6890(&crypt->read, data, size);
        crypt->used = 1;
    }
}

int sub_3C3C50(FeslCrypt *crypt, const unsigned char *packet, int size)
{
    FeslMd5 md5;
    unsigned char check[16];

    if (crypt->on && crypt->used) {
        if (size < 8)
            return -1;
        sub_3BC270(&md5);
        sub_3BC2A0(&md5, packet, size - 8);
        sub_3BC300(&md5, check, 16);
        return memcmp(packet + size - 8, check, 8) == 0 ? 0 : -2;
    }
    return 0;
}

int sub_3C3CD0(FeslCrypt *crypt, int size)
{
    if (crypt->on && crypt->used && size >= 8)
        size -= 8;
    return size;
}

int sub_3C3D00(FeslCrypt *crypt, int size)
{
    if (crypt->on)
        size += 8;
    return size;
}

int sub_3C3D20(FeslCrypt *crypt, unsigned char *packet, int size)
{
    FeslMd5 md5;
    int rest = size - 8;

    if (crypt->on) {
        if (rest < 0)
            return -1;
        sub_3BC270(&md5);
        sub_3BC2A0(&md5, packet, rest);
        sub_3BC300(&md5, packet + rest, 8);
    }
    return 0;
}

void sub_3C3D80(FeslCrypt *crypt, unsigned char *packet, int size)
{
    if (crypt->on)
        sub_3C6890(&crypt->write, packet, size);
}
