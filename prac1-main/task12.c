#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define COLS 396
#define ROWS 128
#define CELL 2
#define FRAME_MS 40
#define NEW_FLAKES 8

/* Пустые клетки имеют значение 0. Цвета коры — неподвижные препятствия. */
enum Cell {
    EMPTY, FALLING, SETTLED, BARK_DARK, BARK, BARK_LIGHT
};

/* field[y][x] — клетка в строке y и столбце x. Строки идут сверху вниз. */
static unsigned char field[ROWS][COLS];

/* Рисуем участок ветки между (x1, y1) и (x2, y2).
   w1 и w2 — толщина ветки в начале и в конце. */
static void draw_branch(int x1, int y1, int x2, int y2, int w1, int w2)
{
    /* Делим ветку на короткие шаги, чтобы в ней не было дырок. */
    int steps = abs(x2 - x1) + abs(y2 - y1);
    if (steps == 0) {
        steps = 1;
    }

    for (int step = 0; step <= steps; step++) {
        int x = x1 + (x2 - x1) * step / steps;
        int y = y1 + (y2 - y1) * step / steps;
        int width = w1 + (w2 - w1) * step / steps;

        for (int row = y - width / 4; row <= y + width / 4; row++) {
            for (int col = x - width / 2; col <= x + width / 2; col++) {
                if (row >= 0 && row < ROWS && col >= 0 && col < COLS) {
                    int stripe = col - x + width / 2;
                    unsigned char color = BARK;
                    if (stripe == 0 || stripe == width) {
                        color = BARK_DARK;
                    } else if (stripe == width / 3 || stripe == width / 3 + 1) {
                        color = BARK_LIGHT;
                    }
                    field[row][col] = color;
                }
            }
        }
    }
}

/* base — столбец у корней, height — высота дерева, mirror равен 1 или -1. */
static void draw_tree(int base, int height, int mirror)
{
    /* Координаты и толщины заданы в процентах от высоты дерева.
       В каждой строке идут x1, y1, x2, y2, w1, w2. Точка (0, 0) у корней. */
    const int branches[][6] = {
        {  1, 38, -23, 58, 12,  4 },
        {-16, 52, -30, 75,  7,  3 },
        {-24, 64, -35, 70,  4,  2 },
        {  0, 54,  15, 70, 12,  5 },
        { 15, 70,  22, 89,  6,  3 },
        { 17, 74,  31, 78,  5,  2 },
        {  0, 68,  -9, 87,  8,  4 },
        { -9, 86, -20, 92,  5,  2 },
        {  2, 78,  10, 98,  8,  4 },
        {  0,  0,   3, 43, 21, 17 },
        {  3, 43,   0, 71, 17, 13 },
        {  0, 71,  -2, 95, 13,  5 }
    };

    for (size_t i = 0; i < sizeof branches / sizeof branches[0]; i++) {
        const int *branch = branches[i];
        draw_branch(base + mirror * branch[0] * height / 100,
                    ROWS - 1 - branch[1] * height / 100,
                    base + mirror * branch[2] * height / 100,
                    ROWS - 1 - branch[3] * height / 100,
                    1 + branch[4] * height / 100,
                    1 + branch[5] * height / 100);
    }
}

/* Снежинка ищет свободную клетку сразу под собой или по диагонали. */
static void move_flake(int x, int y)
{
    if (y == ROWS - 1) {
        field[y][x] = SETTLED;
        return;
    }

    unsigned char *below = field[y + 1];

    if (below[x] == EMPTY) {
        below[x] = FALLING;
        field[y][x] = EMPTY;
        return;
    }

    /* Если свободны обе диагонали, сторону выбираем случайно. */
    int left = x > 0 && below[x - 1] == EMPTY;
    int right = x + 1 < COLS && below[x + 1] == EMPTY;
    if (left || right) {
        if (left && right) {
            left = rand() % 2;
        }
        int next_x = left ? x - 1 : x + 1;
        below[next_x] = FALLING;
        field[y][x] = EMPTY;
        return;
    }

    /* Если сосед всё ещё падает, ждём следующего шага. */
    if (below[x] == FALLING ||
        (x > 0 && below[x - 1] == FALLING) ||
        (x + 1 < COLS && below[x + 1] == FALLING)) {
        return;
    }

    field[y][x] = SETTLED;
}

static void step_snow(void)
{
    /* Идём снизу вверх. Клетки ниже уже обработаны,
       поэтому одна снежинка не успеет упасть сразу на несколько строк. */
    for (int y = ROWS - 1; y >= 0; y--) {
        for (int x = 0; x < COLS; x++) {
            if (field[y][x] == FALLING) {
                move_flake(x, y);
            }
        }
    }

    /* Добавляем новые снежинки в случайных местах верхней строки. */
    for (int i = 0; i < NEW_FLAKES; i++) {
        int x = rand() % COLS;
        if (field[0][x] == EMPTY) {
            field[0][x] = FALLING;
        }
    }
}

static void prepare_scene(void)
{
    draw_tree(27, 68, 1);
    draw_tree(81, 46, -1);
    draw_tree(123, 51, 1);
    draw_tree(175, 70, -1);
    draw_tree(229, 49, 1);
    draw_tree(282, 67, 1);
    draw_tree(340, 60, -1);
    draw_tree(383, 38, 1);

    /* Делаем несколько шагов заранее, чтобы снег уже шёл при открытии окна. */
    for (int i = 0; i < ROWS + 80; i++) {
        step_snow();
    }
}

static int draw_scene(SDL_Renderer *renderer)
{
    /* Номер цвета в таблице совпадает с номером состояния клетки. */
    const SDL_Color colors[] = {
        {  0,   0,   0, 255 },  /* пустое место */
        {244, 246, 255, 255 },  /* падающая снежинка */
        {255, 255, 255, 255 },  /* осевший снег */
        { 80,  41,  36, 255 },  /* тёмная кора */
        {145,  75,  49, 255 },  /* кора */
        {192, 111,  67, 255 }   /* светлая кора */
    };

    if (SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) != 0 ||
        SDL_RenderClear(renderer) != 0) {
        return -1;
    }

    unsigned char last_color = EMPTY;
    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLS; x++) {
            unsigned char cell = field[y][x];
            if (cell == EMPTY) {
                continue;
            }

            /* Цвет меняем, только когда следующая клетка другого цвета. */
            if (cell != last_color) {
                SDL_Color color = colors[cell];
                if (SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a) != 0) {
                    return -1;
                }
                last_color = cell;
            }

            if (cell == FALLING) {
                if (SDL_RenderDrawPoint(renderer, x * CELL, y * CELL) != 0) {
                    return -1;
                }
            } else {
                SDL_Rect rect = { x * CELL, y * CELL, CELL, CELL };
                if (SDL_RenderFillRect(renderer, &rect) != 0) {
                    return -1;
                }
            }
        }
    }

    return 0;
}

int main(int argc, char *argv[])
{
    /* Такая форма main нужна SDL2 в Windows. Аргументы здесь не используем. */
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("Snow - cellular automaton",
                                          SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED,
                                          COLS * CELL, ROWS * CELL,
                                          SDL_WINDOW_SHOWN);
    if (window == NULL) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (renderer == NULL) {
        fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    /* Начальное число для rand меняется при каждом запуске. */
    srand((unsigned int)time(NULL));
    prepare_scene();

    int running = 1;
    int status = 0;
    while (running) {
        Uint32 frame_start = SDL_GetTicks();
        SDL_Event event;

        /* Крестик окна или Esc останавливают программу. */
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT ||
                (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)) {
                running = 0;
            }
        }
        if (!running) {
            break;
        }

        if (draw_scene(renderer) != 0) {
            fprintf(stderr, "draw_scene: %s\n", SDL_GetError());
            status = 1;
            break;
        }
        SDL_RenderPresent(renderer);
        step_snow();

        /* Ждём остаток времени кадра. Один шаг занимает примерно 40 мс. */
        Uint32 elapsed = SDL_GetTicks() - frame_start;
        if (elapsed < FRAME_MS) {
            SDL_Delay(FRAME_MS - elapsed);
        }
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}
