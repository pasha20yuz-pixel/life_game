#ifndef LEVELS_H
#define LEVELS_H


// Union для дополнительных параметров уровня (пока не используется, но для соответствия требованию)
typedef enum {
    LEVEL_GOAL_SURVIVAL = 0,
    LEVEL_GOAL_STILL_LIFE = 1,
    LEVEL_GOAL_OSCILLATOR = 2
} LevelGoalType;
typedef union {
    int int_param;
    float float_param;
    char string_param[64];
} LevelExtra;

typedef struct {
    int id;
    int width, height;
    int max_start_cells;
    int target_generations;
    LevelGoalType goal_type;
    char description[256];
    LevelExtra extra;   // демонстрация union
} Level;

Level* load_level(int level_id);
void free_level(Level *l);
int get_total_levels();

#endif
