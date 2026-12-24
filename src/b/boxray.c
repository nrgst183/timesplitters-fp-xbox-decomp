#include "types.h"
#include "rooms.h"
#include "boxray.h"

/* a line against boxes and flat faces */

void sub_47B30(BoxRay *ray, Vec3 *from, Vec3 *dir, float limit)
{
    ray->from.x = from->x;
    ray->from.y = from->y;
    ray->from.z = from->z;
    ray->dir.x = dir->x;
    ray->dir.y = dir->y;
    ray->dir.z = dir->z;
    ray->limit = limit;
    ray->inv.x = dir->x == 0.0f ? 0.0f : 1.0f / dir->x;
    ray->inv.y = dir->y == 0.0f ? 0.0f : 1.0f / dir->y;
    ray->inv.z = dir->z == 0.0f ? 0.0f : 1.0f / dir->z;
}

/* whether it meets the box (least and greatest corner) */
int sub_47BD0(BoxRay *ray, Vec3 *box)
{
    float first, last, a, b, t;
    if (ray->dir.x == 0.0f) {
        if (box[0].x > ray->from.x || ray->from.x > box[1].x)
            return 0;
        first = 0.0f;
        last = ray->limit;
    } else {
        first = (box[0].x - ray->from.x) * ray->inv.x;
        last = (box[1].x - ray->from.x) * ray->inv.x;
        if (first > last) {
            t = first;
            first = last;
            last = t;
        }
        if (last < 0.0f)
            return 0;
        if (first > ray->limit)
            return 0;
    }
    if (ray->dir.z == 0.0f) {
        if (box[0].z > ray->from.z || ray->from.z > box[1].z)
            return 0;
    } else {
        a = (box[0].z - ray->from.z) * ray->inv.z;
        b = (box[1].z - ray->from.z) * ray->inv.z;
        if (a > b) {
            t = a;
            a = b;
            b = t;
        }
        if (b < last) {
            if (b < 0.0f)
                return 0;
            last = b;
        }
        if (a > first) {
            if (a > ray->limit)
                return 0;
            first = a;
        }
        if (first > last)
            return 0;
    }
    if (ray->dir.y == 0.0f) {
        if (box[0].y > ray->from.y || ray->from.y > box[1].y)
            return 0;
    } else {
        a = (box[0].y - ray->from.y) * ray->inv.y;
        b = (box[1].y - ray->from.y) * ray->inv.y;
        if (a > b) {
            t = a;
            a = b;
            b = t;
        }
        if (b < last) {
            if (b < 0.0f)
                return 0;
            last = b;
        }
        if (a > first) {
            if (a > ray->limit)
                return 0;
            first = a;
        }
        if (first > last)
            return 0;
    }
    return 1;
}

#define AXIS(v, i) ((&(v)->x)[i])

/* the side of the edge from p to q on which the place (a, b) lies, seen along the third axis */
#define EDGE_SIDE(p, q, a, b) ((p[u] - q[u]) * (b - p[v]) + (q[v] - p[v]) * (a - p[u]))

/* where the line meets a face, not further than its limit, which then becomes that place; the vertices are floats or, packed, shorts in 1024ths */
int sub_47D50(BoxRay *ray, void *vertices, PartFaces *faces, Vec3 *origin, int packed, Face *face, int oneSided, Vec3 *pos, Vec3 *normal)
{
    int n;
    float t;
    if (packed) {
        signed char *corners;
        float *from, *dir;
        float nx, ny, nz, speed, a, b;
        short *last, *next;
        unsigned u, v;
        int i, sideA, sideB;
        corners = faces->corners + face->corners;
        from = &ray->from.x;
        dir = &ray->dir.x;
        nx = face->normal[0] * (1.0f / 127.0f);
        ny = face->normal[1] * (1.0f / 127.0f);
        nz = face->normal[2] * (1.0f / 127.0f);
        speed = ray->dir.x * nx + ray->dir.y * ny + ray->dir.z * nz;
        if ((oneSided && speed >= 0.0f) || speed == 0.0f)
            return 0;
        n = face->numCorners;
        {
            Vec3 p;
            p.x = ((short *)vertices + corners[n - 1] * 4)[0] * (1.0f / 1024.0f) + origin->x;
            p.y = ((short *)vertices + corners[n - 1] * 4)[1] * (1.0f / 1024.0f) + origin->y;
            p.z = ((short *)vertices + corners[n - 1] * 4)[2] * (1.0f / 1024.0f) + origin->z;
            t = ((p.x * nx + p.y * ny + p.z * nz) - (from[0] * nx + from[1] * ny + from[2] * nz)) / speed;
        }
        if (t < 0.0f)
            return 0;
        if (t > ray->limit)
            return 0;
        u = face->unk04 & 3;
        v = face->unk04 >> 2 & 3;
        a = from[u] + dir[u] * t;
        b = from[v] + dir[v] * t;
        sideA = (short)((a - AXIS(origin, u)) * 1024.0f);
        sideB = (short)((b - AXIS(origin, v)) * 1024.0f);
        last = (short *)vertices + corners[n - 1] * 4;
        if (oneSided) {
            for (i = 0; i < n; i++) {
                next = (short *)vertices + corners[i] * 4;
                if (EDGE_SIDE(last, next, sideA, sideB) > 0)
                    return 0;
                last = next;
            }
        } else {
            int in = 1, out = 1;
            for (i = 0; i < n; i++) {
                next = (short *)vertices + corners[i] * 4;
                if (EDGE_SIDE(last, next, sideA, sideB) > 0)
                    out = 0;
                else
                    in = 0;
                if (!out && !in)
                    return 0;
                last = next;
            }
        }
        ray->limit = t;
        if (pos) {
            int w = face->unk04 >> 4 & 3;
            AXIS(pos, u) = a;
            AXIS(pos, v) = b;
            AXIS(pos, w) = dir[w] * t + from[w];
        }
        if (normal) {
            normal->x = nx;
            normal->y = ny;
            normal->z = nz;
        }
        return 1;
    } else {
        signed char *corners;
        float *from, *dir;
        float nx, ny, nz, speed, a, b;
        float *last, *next;
        unsigned u, v;
        int i;
        corners = faces->corners + face->corners;
        from = &ray->from.x;
        dir = &ray->dir.x;
        nx = face->normal[0] * (1.0f / 127.0f);
        ny = face->normal[1] * (1.0f / 127.0f);
        nz = face->normal[2] * (1.0f / 127.0f);
        speed = ray->dir.x * nx + ray->dir.y * ny + ray->dir.z * nz;
        if ((oneSided && speed >= 0.0f) || speed == 0.0f)
            return 0;
        n = face->numCorners;
        last = (float *)vertices + corners[n - 1] * 4;
        t = ((last[0] * nx + last[1] * ny + last[2] * nz) - (from[0] * nx + from[1] * ny + from[2] * nz)) / speed;
        if (t < 0.0f)
            return 0;
        if (t > ray->limit)
            return 0;
        u = face->unk04 & 3;
        v = face->unk04 >> 2 & 3;
        a = from[u] + dir[u] * t;
        b = from[v] + dir[v] * t;
        if (oneSided) {
            for (i = 0; i < n; i++) {
                next = (float *)vertices + corners[i] * 4;
                if (EDGE_SIDE(last, next, a, b) > 0.0f)
                    return 0;
                last = next;
            }
        } else {
            int in = 1, out = 1;
            for (i = 0; i < n; i++) {
                next = (float *)vertices + corners[i] * 4;
                if (EDGE_SIDE(last, next, a, b) > 0.0f)
                    out = 0;
                else
                    in = 0;
                if (!out && !in)
                    return 0;
                last = next;
            }
        }
        ray->limit = t;
        if (pos) {
            int w = face->unk04 >> 4 & 3;
            AXIS(pos, u) = a;
            AXIS(pos, v) = b;
            AXIS(pos, w) = dir[w] * t + from[w];
        }
        if (normal) {
            normal->x = nx;
            normal->y = ny;
            normal->z = nz;
        }
        return 1;
    }
}
