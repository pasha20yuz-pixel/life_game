#include "world.h"
#include <stdlib.h>
#include <string.h>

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

void next_generation_dynamic(int **world, int width, int height, int *generation) {
    if (!world || width <= 0 || height <= 0) return;

    int **new_world = (int**)calloc(height, sizeof(int*));
    if (!new_world) return;

    for (int y = 0; y < height; y++) {
        new_world[y] = (int*)calloc(width, sizeof(int));

        if (!new_world[y]) {
            for (int i = 0; i < y; i++) {
                free(new_world[i]);
            }
            free(new_world);
            return;
        }
    }

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int neighbors = count_neighbors_dynamic(world, width, height, y, x);

            if (world[y][x] == 1) {
                new_world[y][x] = (neighbors == 2 || neighbors == 3) ? 1 : 0;
            } else {
                new_world[y][x] = (neighbors == 3) ? 1 : 0;
            }
        }
    }

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            world[y][x] = new_world[y][x];
        }

        free(new_world[y]);
    }

    free(new_world);

    if (generation) {
        (*generation)++;
    }
}