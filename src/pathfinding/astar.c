/* In ROM bank 0 (no bank pragma), which the battle code in bank 1 can call
   directly; bank 1 has no room left.  Bank 1 stays mapped while it runs, so
   the walkable-cell callback into grid.c still works. */

#include <string.h>
#include "astar.h"

/* ── Grid size and index mapping ─────────────────────────────────────────
   Maps vary in size (10x9 up to the largest map, see Maps/maps.h), so the
   width is set at run time and cells are indexed y * width + x.          */
static uint8_t grid_w, grid_h;

#define IDX(x, y)  ((uint16_t)(y) * grid_w + (x))

void astar_set_size(uint8_t w, uint8_t h)
{
    grid_w = w;
    grid_h = h;
}

/* ── Per-node state ───────────────────────────────────────────────────────
   Two flat byte arrays, each reset with one memset.  node_info holds the
   open/closed flags and the direction back to the node's parent, so the
   path is rebuilt by walking those directions from the goal.            */
static uint8_t node_g   [ASTAR_MAX_CELLS]; /* g-cost from start; 0xFF = unvisited */
static uint8_t node_info[ASTAR_MAX_CELLS]; /* flags | parent direction          */

#define FLAG_OPEN   0x01u
#define FLAG_CLOSED 0x02u
#define FLAG_PARENT 0x04u          /* has a parent (every node but the start) */
#define PAR_SHIFT   4u             /* bits 4-5: DIR index *into* this node   */
#define PAR_DIR(i)  ((uint8_t)((node_info[i] >> PAR_SHIFT) & 3u))

/* ── Min-heap (binary heap on f = g + h) ─────────────────────────────────
   Lazy deletion: stale entries pushed before a node was closed are simply
   skipped when popped (FLAG_CLOSED check).  A node can be pushed again when
   a cheaper route reaches it first, so the heap is capped; on the rare
   overflow the extra entry is dropped and the search may miss a path.    */
typedef struct { uint8_t f; uint8_t x; uint8_t y; } HeapEntry;
static HeapEntry heap[ASTAR_MAX_CELLS];
static uint16_t  heap_size;

static void heap_push(uint8_t f, uint8_t x, uint8_t y) {
    uint16_t i, p;
    HeapEntry tmp;
    if (heap_size >= ASTAR_MAX_CELLS) return;
    i = heap_size++;
    heap[i].f = f;
    heap[i].x = x;
    heap[i].y = y;
    /* Sift up until heap property holds */
    while (i > 0u) {
        p = (i - 1u) >> 1;
        if (heap[p].f <= heap[i].f) break;
        tmp = heap[p]; heap[p] = heap[i]; heap[i] = tmp;
        i = p;
    }
}

/* Pop the entry with the lowest f; caller must ensure heap_size > 0. */
static void heap_pop(uint8_t *ox, uint8_t *oy) {
    uint16_t i = 0u, l, r, s;
    HeapEntry tmp;
    *ox = heap[0].x;
    *oy = heap[0].y;
    heap[0] = heap[--heap_size];
    /* Sift down */
    while (1) {
        l = (i << 1) + 1u;
        r = l + 1u;
        s = i;
        if (l < heap_size && heap[l].f < heap[s].f) s = l;
        if (r < heap_size && heap[r].f < heap[s].f) s = r;
        if (s == i) break;
        tmp = heap[s]; heap[s] = heap[i]; heap[i] = tmp;
        i = s;
    }
}

/* ── Heuristic ───────────────────────────────────────────────────────────*/
static uint8_t manhattan(uint8_t ax, uint8_t ay, uint8_t bx, uint8_t by) {
    uint8_t dx = (ax > bx) ? (ax - bx) : (bx - ax);
    uint8_t dy = (ay > by) ? (ay - by) : (by - ay);
    return dx + dy;
}

static const int8_t DIR_DX[4] = {  0,  0, -1,  1 };
static const int8_t DIR_DY[4] = { -1,  1,  0,  0 };

/* ── Public API ──────────────────────────────────────────────────────────*/
uint8_t astar_find(uint8_t sx, uint8_t sy,
                   uint8_t gx, uint8_t gy,
                   astar_walkable_fn walkable,
                   AStarPos *out_path)
{
    uint16_t total = (uint16_t)grid_w * grid_h;
    uint16_t si, ci, ni;
    uint8_t  cx, cy, cg, ng, dir, len, tx, ty, d;
    int8_t   nx, ny;

    memset(node_g,    0xFF, total);
    memset(node_info, 0,    total);
    heap_size = 0u;

    si = IDX(sx, sy);
    node_g   [si] = 0u;
    node_info[si] = FLAG_OPEN;      /* no FLAG_PARENT: the path starts here */
    heap_push(manhattan(sx, sy, gx, gy), sx, sy);

    while (heap_size > 0u) {
        heap_pop(&cx, &cy);
        ci = IDX(cx, cy);

        /* Lazy deletion: discard entries pushed before this node was closed */
        if (node_info[ci] & FLAG_CLOSED) continue;
        node_info[ci] |= FLAG_CLOSED;

        if (cx == gx && cy == gy) {
            /* Every step costs 1, so the path has g + 1 cells. */
            if (node_g[ci] >= ASTAR_MAX_PATH) return 0u;
            len = (uint8_t)(node_g[ci] + 1u);
            /* Walk the parent directions back from the goal, writing the
               path from its end. */
            tx = gx; ty = gy;
            d = len;
            while (d > 0u) {
                --d;
                out_path[d].x = tx;
                out_path[d].y = ty;
                ni = IDX(tx, ty);
                if (!(node_info[ni] & FLAG_PARENT)) break;
                dir = PAR_DIR(ni);
                tx = (uint8_t)(tx - DIR_DX[dir]);
                ty = (uint8_t)(ty - DIR_DY[dir]);
            }
            return len;
        }

        /* ── Expand 4 neighbours ──────────────────────────────────────── */
        cg = node_g[ci];
        for (dir = 0u; dir < 4u; ++dir) {
            nx = (int8_t)cx + DIR_DX[dir];
            ny = (int8_t)cy + DIR_DY[dir];
            if (nx < 0 || ny < 0 ||
                (uint8_t)nx >= grid_w || (uint8_t)ny >= grid_h)
                continue;

            ni = IDX(nx, ny);
            if (node_info[ni] & FLAG_CLOSED) continue;
            if (!walkable((uint8_t)nx, (uint8_t)ny)) continue;

            ng = cg + 1u;
            if (ng < node_g[ni]) {
                node_g   [ni] = ng;
                node_info[ni] = (uint8_t)(FLAG_OPEN | FLAG_PARENT |
                                          (dir << PAR_SHIFT));
                /* Push new entry; stale old entry (if any) ignored via lazy deletion */
                heap_push(ng + manhattan((uint8_t)nx, (uint8_t)ny, gx, gy),
                          (uint8_t)nx, (uint8_t)ny);
            }
        }
    }

    return 0u;   /* no path found */
}
