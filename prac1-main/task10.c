#include <SDL.h>
#include <stdio.h>

/* renderer рисует в окне, square хранит координаты и размер квадрата. */
static int draw_picture(SDL_Renderer *renderer, const SDL_Rect *square)
{
    /* Сначала заливаем всё окно белым. Последнее число — непрозрачность. */
    if (SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255) != 0 ||
        SDL_RenderClear(renderer) != 0) {
        return -1;
    }

    /* Меняем цвет на чёрный и закрашиваем квадрат. */
    if (SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) != 0 ||
        SDL_RenderFillRect(renderer, square) != 0) {
        return -1;
    }

    /* Показываем готовый рисунок в окне. */
    SDL_RenderPresent(renderer);
    return 0;
}

int main(int argc, char *argv[])
{
    /* SDL2 в Windows ожидает такую форму main. Аргументы здесь не нужны. */
    (void)argc;
    (void)argv;

    const int window_size = 600;
    const int square_size = 360;
    const int margin = (window_size - square_size) / 2;

    /* x и y — координаты левого верхнего угла, w и h — стороны. */
    SDL_Rect square = { margin, margin, square_size, square_size };

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("Black Square",
                                          SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED,
                                          window_size, window_size,
                                          SDL_WINDOW_SHOWN);
    if (window == NULL) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    /* Для двух заливок достаточно программной отрисовки. */
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (renderer == NULL) {
        fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    /* status станет 1 при ошибке, running — 0 при закрытии окна. */
    int status = 0;
    int running = 1;

    if (draw_picture(renderer, &square) != 0) {
        fprintf(stderr, "draw_picture: %s\n", SDL_GetError());
        status = 1;
    }

    while (running && status == 0) {
        SDL_Event event;

        /* Ждём событие, чтобы программа не крутила пустой цикл. */
        if (SDL_WaitEvent(&event) == 0) {
            fprintf(stderr, "SDL_WaitEvent: %s\n", SDL_GetError());
            status = 1;
            break;
        }

        if (event.type == SDL_QUIT) {
            running = 0;
        } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
            running = 0;
        } else if (event.type == SDL_WINDOWEVENT &&
                   event.window.event == SDL_WINDOWEVENT_EXPOSED) {
            /* Перерисовываем картину, когда окно снова нужно показать. */
            if (draw_picture(renderer, &square) != 0) {
                fprintf(stderr, "draw_picture: %s\n", SDL_GetError());
                status = 1;
            }
        }
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}
