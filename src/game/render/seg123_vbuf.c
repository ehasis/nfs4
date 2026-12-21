/* seg123: vertex buffer pool (vbuf_*): vertices allocated from the top/bottom, quad index list, flush to the renderer. */
#include "nfs4.h"
#include <strings.h>

/* buffer layout (ints): [0]=render state, [1]=top (next free vertex from the top, starts 0xfff),
   [2]=bottom (next free from the bottom), [3]=index count (4 per quad);
   vertices (32 bytes each) at +0x10, index array at +0x20010. */
typedef void (__stdcall *drawlinemesh_fn)(int, int *, int *);

/* draws every queued quad that uses a vertex above the top mark, removes it from the list, resets the pool */
/* 0x4ec0b0 */
void vbuf_flush_quads(int *buf)
{
    int i = 0;
    int *idx = (int *)((char *)buf + 0x20010);
    char *verts = (char *)buf + 0x10;

    render_setstate(1, buf[0]);
    thrashed_compute_vertex_outcodes(buf[3] >> 2, verts, idx);
    while (i < buf[3]) {
        if (idx[i] > buf[1]) {
            clip_draw_quad((unsigned int *)(verts + idx[i] * 32), (unsigned int *)(verts + idx[i + 1] * 32),
                           (unsigned int *)(verts + idx[i + 2] * 32), (unsigned int *)(verts + idx[i + 3] * 32));
            bcopy(&idx[i + 4], &idx[i], (buf[3] - i) * 4 - 16);
            buf[3] -= 4;
        } else {
            i += 4;
        }
    }
    buf[1] = 0xfff;
    if (buf[1] < buf[2])
        vbuf_reset_pool(buf, buf[0]);
}

/* empties the pool and presets the per-vertex constant fields */
/* 0x4ec200 */
void vbuf_reset_pool(int *buf, int renderstate)
{
    int i;

    buf[1] = 0xfff;
    buf[2] = 0;
    buf[3] = 0;
    buf[0] = renderstate;
    for (i = 0; i < 0x1000; i++) {
        buf[i * 8 + 6] = 0x37800080;
        buf[i * 8 + 7] = 0x3f7fff00;
        buf[i * 8 + 9] = 0;
    }
}

/* takes one vertex from the top; flushes when top meets bottom */
/* 0x4ec280 */
void vbuf_alloc_vertex_top(int *buf, void **out_ptr, int *out_index)
{
    int top = buf[1];

    *out_index = top;
    buf[1] = top - 1;
    *out_ptr = ((char *)buf + 0x10 + top * 32);
    if (buf[1] < buf[2])
        vbuf_flush_quads(buf);
}

/* takes one vertex from the bottom; flushes when top meets bottom */
/* 0x4ec2e0 */
void vbuf_alloc_vertex_bottom(int *buf, void **out_ptr, int *out_index)
{
    int bot = buf[2];

    *out_index = bot;
    buf[2] = bot + 1;
    *out_ptr = ((char *)buf + 0x10 + bot * 32);
    if (buf[1] < buf[2])
        vbuf_flush_quads(buf);
}

/* takes count consecutive vertices from the bottom */
/* 0x4ec340 */
void vbuf_alloc_vertices_bottom(int *buf, int count, void **out_ptr, int *out_index)
{
    *out_index = buf[2];
    *out_ptr = ((char *)buf + 0x10 + buf[2] * 32);
    buf[2] += count;
    if (buf[1] < buf[2])
        vbuf_flush_quads(buf);
}

/* appends a quad (4 vertex indices); an identical quad already queued (first index below top) is removed first */
/* 0x4ec3a0 */
void vbuf_add_quad(int *buf, int i0, int i1, int i2, int i3)
{
    int *idx = (int *)((char *)buf + 0x20010);

    if (i0 < buf[1])
        vbuf_remove_quad(buf, i0, i1, i2, i3);
    idx[buf[3]++] = i0;
    idx[buf[3]++] = i1;
    idx[buf[3]++] = i2;
    idx[buf[3]++] = i3;
}

/* removes the first queued quad matching the four indices, shifting the rest down */
/* 0x4ec460 */
void vbuf_remove_quad(int *buf, int i0, int i1, int i2, int i3)
{
    int *idx = (int *)((char *)buf + 0x20010);
    int i;

    for (i = 0; i < buf[3]; i += 4) {
        if (idx[i] == i0 && idx[i + 1] == i1 && idx[i + 2] == i2 && idx[i + 3] == i3) {
            bcopy(&idx[i + 4], &idx[i], (buf[3] - i) * 4 - 16);
            buf[3] -= 4;
            return;
        }
    }
}

/* like vbuf_flush_quads but hands the whole index list to the mesh drawer, then drops quads above top */
/* 0x4ec520 */
void vbuf_flush_quads_cull(int *buf)
{
    int i = 0;
    int *idx = (int *)((char *)buf + 0x20010);
    char *verts = (char *)buf + 0x10;

    if (buf[3] == 0)
        return;
    render_setstate(1, buf[0]);
    thrashed_compute_vertex_outcodes(buf[3] >> 2, verts, idx);
    clip_draw_quad_mesh(buf[3] >> 2, verts, idx);
    while (i < buf[3]) {
        if (idx[i] > buf[1]) {
            bcopy(&idx[i + 4], &idx[i], (buf[3] - i) * 4 - 16);
            buf[3] -= 4;
        } else {
            i += 4;
        }
    }
    buf[1] = 0xfff;
}

/* line buffer: count at [0], 0x400 vertices at +0xc.. (stride 32), index list at +0x8004 */
/* 0x4ec610 */
void vbuf_init_line_buffer(int *buf)
{
    int i;

    buf[0] = 0;
    for (i = 0; i < 0x400; i++) {
        buf[0x2001 + i] = i;
        buf[i * 8 + 3] = 0x37800080;
        buf[i * 8 + 4] = 0x3f7fff00;
        buf[i * 8 + 6] = 0;
    }
}

/* submits the queued line segments to THRASH (stdcall, 3 args) and empties the list */
/* 0x4ec690 */
void vbuf_flush_lines(int *buf)
{
    if (buf[0] != 0) {
        render_setstate(1, 0);
        ((drawlinemesh_fn)p_THRASH_drawlinemesh)(buf[0] / 2, buf + 1, buf + 0x2001);
        buf[0] = 0;
    }
}
