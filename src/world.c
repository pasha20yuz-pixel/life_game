#include "world.h"
#include <stdlib.h>
#include <string.h>

static int *g_neighbor_counts = NULL;
static size_t g_neighbor_capacity = 0;

int count_neighbors(int world[HEIGHT][WIDTH], int y, int x) {
    int count = 0;
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;
            int ny = y + dy;
            int nx = x + dx;
            if (ny >= 0 && ny < HEIGHT && nx >= 0 && nx < WIDTH)
                count += world[ny][nx];
        }
    }
    return count;
}

void next_generation(int world[HEIGHT][WIDTH]) {
    int new_world[HEIGHT][WIDTH];
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            int neighbors = count_neighbors(world, y, x);
            if (world[y][x] == 1)
                new_world[y][x] = (neighbors == 2 || neighbors == 3) ? 1 : 0;
            else
                new_world[y][x] = (neighbors == 3) ? 1 : 0;
        }
    }
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            world[y][x] = new_world[y][x];
}

int count_live_cells_static(int world[HEIGHT][WIDTH]) {
    int cnt = 0;
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            cnt += world[y][x];
    return cnt;
}

// === Функции для динамических игровых полей ===

int count_neighbors_dynamic(int **world, int width, int height, int y, int x) {
    int count = 0;

    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;

            int ny = y + dy;
            int nx = x + dx;

            if (ny >= 0 && ny < height && nx >= 0 && nx < width) {
                count += world[ny][nx];
            }
        }
    }

    return count;
}

static inline void add_neighbors_safe(int *neighbor_counts, int width, int height, int y, int x) {
    for (int dy = -1; dy <= 1; dy++) {
        int ny = y + dy;
        if (ny < 0 || ny >= height) continue;
        int *target_row = neighbor_counts + (size_t)ny * (size_t)width;

        for (int dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;
            int nx = x + dx;
            if (nx >= 0 && nx < width) {
                target_row[nx]++;
            }
        }
    }
}

#if defined(__x86_64__) && defined(__GNUC__)
static inline void add_neighbors_inner(int *count_row, int width, int x) {
    int *mid = count_row + x;
    int *prev = mid - width;
    int *next = mid + width;

    __asm__ (
        "addl $1, -4(%[prev])\n\t"
        "addl $1,   (%[prev])\n\t"
        "addl $1,  4(%[prev])\n\t"
        "addl $1, -4(%[mid])\n\t"
        "addl $1,  4(%[mid])\n\t"
        "addl $1, -4(%[next])\n\t"
        "addl $1,   (%[next])\n\t"
        "addl $1,  4(%[next])\n\t"
        :
        : [prev] "r" (prev), [mid] "r" (mid), [next] "r" (next)
        : "memory"
    );
}

// Целиком ассемблерный цикл поиска непустого блока из 4 int (pxor вынесен за цикл)
static inline int find_nonzero_4_asm(const int *row, int x, int limit) {
    int count = (limit - x) >> 2;
    if (count <= 0) return limit;

    const int *p = row + x;
    int idx = x;
    __asm__ (
        "pxor %%xmm0, %%xmm0\n\t"
        ".align 16\n\t"
        "1:\n\t"
        "movdqu (%[p]), %%xmm1\n\t"
        "pcmpeqd %%xmm0, %%xmm1\n\t"
        "pmovmskb %%xmm1, %%eax\n\t"
        "cmpl $0xFFFF, %%eax\n\t"
        "jne 2f\n\t"
        "addq $16, %[p]\n\t"
        "addl $4, %[idx]\n\t"
        "decl %[rem]\n\t"
        "jnz 1b\n\t"
        "2:\n\t"
        : [p] "+r" (p), [idx] "+r" (idx), [rem] "+r" (count)
        :
        : "eax", "xmm0", "xmm1", "cc"
    );
    return idx;
}

// Целиком ассемблерный цикл поиска непустого блока (world != 0 || count != 0)
static inline int find_nonzero_pair_4_asm(const int *w, const int *c, int x, int limit) {
    int count = (limit - x) >> 2;
    if (count <= 0) return limit;

    const int *pw = w + x;
    const int *pc = c + x;
    int idx = x;
    __asm__ (
        "pxor %%xmm0, %%xmm0\n\t"
        ".align 16\n\t"
        "1:\n\t"
        "movdqu (%[pw]), %%xmm1\n\t"
        "movdqu (%[pc]), %%xmm2\n\t"
        "por %%xmm2, %%xmm1\n\t"
        "pcmpeqd %%xmm0, %%xmm1\n\t"
        "pmovmskb %%xmm1, %%eax\n\t"
        "cmpl $0xFFFF, %%eax\n\t"
        "jne 2f\n\t"
        "addq $16, %[pw]\n\t"
        "addq $16, %[pc]\n\t"
        "addl $4, %[idx]\n\t"
        "decl %[rem]\n\t"
        "jnz 1b\n\t"
        "2:\n\t"
        : [pw] "+r" (pw), [pc] "+r" (pc), [idx] "+r" (idx), [rem] "+r" (count)
        :
        : "eax", "xmm0", "xmm1", "xmm2", "cc"
    );
    return idx;
}
#else
static inline void add_neighbors_inner(int *count_row, int width, int x) {
    int *prev_row = count_row - width;
    int *next_row = count_row + width;

    prev_row[x - 1]++;
    prev_row[x]++;
    prev_row[x + 1]++;

    count_row[x - 1]++;
    count_row[x + 1]++;

    next_row[x - 1]++;
    next_row[x]++;
    next_row[x + 1]++;
}

static inline int find_nonzero_4_asm(const int *row, int x, int limit) {
    while (x + 3 < limit) {
        if ((row[x] | row[x + 1] | row[x + 2] | row[x + 3]) != 0) break;
        x += 4;
    }
    return x;
}

static inline int find_nonzero_pair_4_asm(const int *w, const int *c, int x, int limit) {
    while (x + 3 < limit) {
        if ((w[x] | w[x + 1] | w[x + 2] | w[x + 3] |
             c[x] | c[x + 1] | c[x + 2] | c[x + 3]) != 0) break;
        x += 4;
    }
    return x;
}
#endif

void next_generation_dynamic(int **world, int width, int height, int *generation) {
    if (!world || width <= 0 || height <= 0) return;

    size_t total = (size_t)width * (size_t)height;

    if (total > g_neighbor_capacity) {
        int *new_buf = (int *)realloc(g_neighbor_counts, total * sizeof(int));
        if (!new_buf) return;
        g_neighbor_counts = new_buf;
        g_neighbor_capacity = total;
    }

    int *neighbor_counts = g_neighbor_counts;
    memset(neighbor_counts, 0, total * sizeof(int));

    int last_y = height - 1;
    int last_x = width - 1;

    // Первый проход: ассемблерный цикл сканирования строки + обновление 8 соседей
    for (int y = 0; y < height; y++) {
        const int *row = world[y];
        int *count_row = neighbor_counts + (size_t)y * (size_t)width;
        int inside_y = (y > 0 && y < last_y);
        int x = 0;

        while (x + 3 < width) {
            x = find_nonzero_4_asm(row, x, width);
            if (x + 3 >= width) break;

            for (int k = 0; k < 4; k++) {
                int cx = x + k;
                if (row[cx] == 0) continue;

                if (inside_y && cx > 0 && cx < last_x) {
                    add_neighbors_inner(count_row, width, cx);
                } else {
                    add_neighbors_safe(neighbor_counts, width, height, y, cx);
                }
            }
            x += 4;
        }

        // Хвост строки
        for (; x < width; x++) {
            if (row[x] == 0) continue;

            if (inside_y && x > 0 && x < last_x) {
                add_neighbors_inner(count_row, width, x);
            } else {
                add_neighbors_safe(neighbor_counts, width, height, y, x);
            }
        }
    }

    // Второй проход: ассемблерный цикл пропуска пустых блоков (world == 0 && count == 0)
    for (int y = 0; y < height; y++) {
        int *row = world[y];
        const int *count_row = neighbor_counts + (size_t)y * (size_t)width;
        int x = 0;

        while (x + 3 < width) {
            x = find_nonzero_pair_4_asm(row, count_row, x, width);
            if (x + 3 >= width) break;

            for (int k = 0; k < 4; k++) {
                int cx = x + k;
                int n = count_row[cx];
                if (row[cx] != 0) {
                    if (n != 2 && n != 3) row[cx] = 0;
                } else if (n == 3) {
                    row[cx] = 1;
                }
            }
            x += 4;
        }

        // Хвост строки
        for (; x < width; x++) {
            int n = count_row[x];
            if (row[x] != 0) {
                if (n != 2 && n != 3) row[x] = 0;
            } else if (n == 3) {
                row[x] = 1;
            }
        }
    }

    if (generation) {
        (*generation)++;
    }
}
