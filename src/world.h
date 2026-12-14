#ifndef WORLD_H
#define WORLD_H


#define WIDTH 25
#define HEIGHT 25

// Классические функции игры «Жизнь»
int count_neighbors(int world[HEIGHT][WIDTH], int y, int x);
void next_generation(int world[HEIGHT][WIDTH]);

// Функции для динамических игровых полей
int count_neighbors_dynamic(int **world, int width, int height, int y, int x);
void next_generation_dynamic(int **world, int width, int height, int *generation);

// Подсчёт живых клеток (для статического мира)
int count_live_cells_static(int world[HEIGHT][WIDTH]);

#endif