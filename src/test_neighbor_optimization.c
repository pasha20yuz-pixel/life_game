#include <stdio.h>
#include <stdlib.h>
#include "world.h"

static int **create_world(int width, int height) {
    int **world = calloc(height, sizeof(int *));

    if (!world) return NULL;

    for (int y = 0; y < height; y++) {
        world[y] = calloc(width, sizeof(int));

        if (!world[y]) {
            for (int i = 0; i < y; i++) free(world[i]);
            free(world);
            return NULL;
        }
    }

    return world;
}

static void free_world(int **world, int height) {
    if (!world) return;

    for (int y = 0; y < height; y++) free(world[y]);
    free(world);
}

static void reference_generation(int **world, int width, int height) {
    int **next = create_world(width, height);

    if (!next) {
        fprintf(stderr, "Reference allocation failed\n");
        exit(2);
    }

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int neighbors =
                count_neighbors_dynamic(world, width, height, y, x);

            if (world[y][x] == 1)
                next[y][x] = (neighbors == 2 || neighbors == 3);
            else
                next[y][x] = (neighbors == 3);
        }
    }

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            world[y][x] = next[y][x];
        }
    }

    free_world(next, height);
}

static void initialize_world(
    int **world, int width, int height, int pattern
) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            switch (pattern) {
                case 0:
                    world[y][x] = 0;
                    break;
                case 1:
                    world[y][x] = 1;
                    break;
                case 2:
                    world[y][x] = (x + y) % 2;
                    break;
                case 3:
                    world[y][x] = (rand() % 100 < 30);
                    break;
            }
        }
    }
}

int main(void) {
    const int dimensions[][2] = {
        {1, 1},
        {1, 10},
        {10, 1},
        {2, 2},
        {3, 3},
        {25, 25},
        {200, 200}
    };

    const int dimension_count =
        sizeof(dimensions) / sizeof(dimensions[0]);

    int tests = 0;

    srand(12345);

    for (int d = 0; d < dimension_count; d++) {
        int width = dimensions[d][0];
        int height = dimensions[d][1];

        for (int pattern = 0; pattern < 4; pattern++) {
            int **optimized = create_world(width, height);
            int **reference = create_world(width, height);

            if (!optimized || !reference) {
                fprintf(stderr, "Test allocation failed\n");
                free_world(optimized, height);
                free_world(reference, height);
                return 2;
            }

            initialize_world(optimized, width, height, pattern);

            for (int y = 0; y < height; y++) {
                for (int x = 0; x < width; x++) {
                    reference[y][x] = optimized[y][x];
                }
            }

            int optimized_generation = 0;

            for (int step = 0; step < 20; step++) {
                reference_generation(reference, width, height);

                next_generation_dynamic(
                    optimized, width, height, &optimized_generation
                );

                for (int y = 0; y < height; y++) {
                    for (int x = 0; x < width; x++) {
                        if (optimized[y][x] != reference[y][x]) {
                            printf(
                                "FAIL: %dx%d, pattern %d, "
                                "generation %d, cell (%d,%d)\n",
                                width, height, pattern, step + 1, x, y
                            );

                            free_world(optimized, height);
                            free_world(reference, height);
                            return 1;
                        }
                    }
                }

                if (optimized_generation != step + 1) {
                    printf("FAIL: incorrect generation counter\n");
                    free_world(optimized, height);
                    free_world(reference, height);
                    return 1;
                }
            }

            tests++;
            free_world(optimized, height);
            free_world(reference, height);
        }
    }

    printf("All %d tests passed!\n", tests);
    printf("Compared every cell for 20 generations per test.\n");

    return 0;
}
