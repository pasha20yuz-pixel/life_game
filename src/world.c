#include "world.h"
#include <emmintrin.h>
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
    __m128i zero = _mm_setzero_si128();

    // Первый проход: пропускаем пустые блоки по 4 клетки через SSE2
    for (int y = 0; y < height; y++) {
        const int *row = world[y];
        int *count_row = neighbor_counts + (size_t)y * (size_t)width;
        int inside_y = (y > 0 && y < last_y);
        int x = 0;

        for (; x + 3 < width; x += 4) {
            __m128i v = _mm_loadu_si128((const __m128i *)(row + x));
            if (_mm_movemask_epi8(_mm_cmpeq_epi32(v, zero)) == 0xFFFF) {
                continue;
            }

            for (int k = 0; k < 4; k++) {
                int cx = x + k;
                if (row[cx] == 0) continue;

                if (inside_y && cx > 0 && cx < last_x) {
                    add_neighbors_inner(count_row, width, cx);
                } else {
                    add_neighbors_safe(neighbor_counts, width, height, y, cx);
                }
            }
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

    // Второй проход: пропускаем блоки по 4 клетки, где и world == 0, и count == 0
    for (int y = 0; y < height; y++) {
        int *row = world[y];
        const int *count_row = neighbor_counts + (size_t)y * (size_t)width;
        int x = 0;

        for (; x + 3 < width; x += 4) {
            __m128i w = _mm_loadu_si128((const __m128i *)(row + x));
            __m128i c = _mm_loadu_si128((const __m128i *)(count_row + x));
            __m128i combined = _mm_or_si128(w, c);
            if (_mm_movemask_epi8(_mm_cmpeq_epi32(combined, zero)) == 0xFFFF) {
                continue;
            }

            for (int k = 0; k < 4; k++) {
                int cx = x + k;
                int n = count_row[cx];
                if (row[cx] != 0) {
                    if (n != 2 && n != 3) row[cx] = 0;
                } else if (n == 3) {
                    row[cx] = 1;
                }
            }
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
