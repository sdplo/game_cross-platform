#include <SDL.h>
#include <stdio.h>
#include <string.h>

#define WIDTH 720
#define HEIGHT 480
#define DEFAULT_BRIGHTNESS 60

/* Номера пунктов совпадают с их порядком при нажатии Tab. */
enum Control { RESET, HIGHLIGHT, BRIGHTNESS, QUIT, MENU_COUNT, NONE };

static const SDL_Rect controls[] = {
    { 220, 130, 280, 56 },  /* RESET */
    { 220, 200, 280, 54 },  /* HIGHLIGHT */
    { 220, 266, 280, 72 },  /* BRIGHTNESS */
    { 220, 352, 280, 46 }   /* QUIT */
};
static const SDL_Rect track = { 240, 309, 240, 6 };

typedef struct {
    int running;           /* Пока 1, программа работает. */
    int highlight;         /* 1 — подсвечиваем пункт под мышью. */
    int brightness;        /* Яркость фона панели от 0 до 100. */
    enum Control focus;    /* Пункт, который выбран с клавиатуры. */
    enum Control pressed;  /* Пункт, на котором нажали мышь. */
    SDL_Point mouse;       /* Последние координаты указателя. */
} Menu;

enum Color { BG, BORDER, TILE, HOVER, ACCENT, INK, TEXT, MUTED };

static const SDL_Color palette[] = {
    { 10,  14,  26, 255 }, { 49,  68,  96, 255 },
    { 24,  36,  59, 255 }, { 35,  53,  79, 255 }, { 96, 225, 204, 255 },
    {  9,  24,  32, 255 }, {232, 241, 252, 255 }, {156, 179, 207, 255 }
};

static void set_color(SDL_Renderer *renderer, enum Color index)
{
    SDL_Color color = palette[index];
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

static void fill(SDL_Renderer *renderer, SDL_Rect rect, enum Color color)
{
    set_color(renderer, color);
    SDL_RenderFillRect(renderer, &rect);
}

static void outline(SDL_Renderer *renderer, SDL_Rect rect, enum Color color)
{
    set_color(renderer, color);
    SDL_RenderDrawRect(renderer, &rect);
}

/* У каждой буквы 7 строк. Пять младших битов строки — её точки. */
static const unsigned char font[][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, /* A B */
    {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30}, /* C D */
    {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16}, /* E F */
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17}, /* G H */
    {31,4,4,4,4,4,31},     {7,2,2,2,18,18,12},      /* I J */
    {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31}, /* K L */
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, /* M N */
    {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16}, /* O P */
    {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17}, /* Q R */
    {15,16,16,14,1,1,30},   {31,4,4,4,4,4,4},       /* S T */
    {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4},  /* U V */
    {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17},  /* W X */
    {17,17,10,4,4,4,4},     {31,1,2,4,8,16,31},     /* Y Z */
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},      /* 0 1 */
    {14,17,1,2,4,8,31},     {30,1,1,14,1,1,30},     /* 2 3 */
    {2,6,10,18,31,2,2},     {31,16,16,30,1,1,30},   /* 4 5 */
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},      /* 6 7 */
    {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14},  /* 8 9 */
    {24,25,2,4,8,19,3}                             /* % */
};

/* scale задаёт размер одной точки шрифта в пикселях. */
static void draw_text(SDL_Renderer *renderer, const char *text, int x, int y,
                      int scale, enum Color color)
{
    set_color(renderer, color);
    for (; *text != '\0'; text++, x += 6 * scale) {
        int glyph;
        if (*text >= 'A' && *text <= 'Z') {
            glyph = *text - 'A';
        } else if (*text >= '0' && *text <= '9') {
            glyph = 26 + *text - '0';
        } else if (*text == '%') {
            glyph = 36;
        } else {
            continue;  /* Пробел занимает ширину буквы и ничего не рисует. */
        }

        for (int row = 0; row < 7; row++) {
            for (int col = 0; col < 5; col++) {
                if (font[glyph][row] & (1u << (4 - col))) {
                    SDL_Rect pixel = { x + col * scale, y + row * scale, scale, scale };
                    SDL_RenderFillRect(renderer, &pixel);
                }
            }
        }
    }
}

static void draw_centered(SDL_Renderer *renderer, const char *text, SDL_Rect rect,
                          int scale, enum Color color)
{
    int width = ((int)strlen(text) * 6 - 1) * scale;
    draw_text(renderer, text, rect.x + (rect.w - width) / 2,
              rect.y + (rect.h - 7 * scale) / 2, scale, color);
}

/* Определяем, какой видимый элемент находится под указателем. */
static enum Control control_at(const Menu *menu)
{
    for (int i = RESET; i < MENU_COUNT; i++) {
        if (SDL_PointInRect(&menu->mouse, &controls[i])) {
            return (enum Control)i;
        }
    }
    return NONE;
}

static void draw_control(SDL_Renderer *renderer, const Menu *menu,
                         enum Control control, enum Control hover)
{
    SDL_Rect rect = controls[control];
    enum Color color = TILE;
    if (hover == control || menu->pressed == control) {
        color = HOVER;
    }
    if (control == RESET && hover != RESET && menu->pressed != RESET) {
        color = ACCENT;
    }
    fill(renderer, rect, color);
    if (menu->focus == control || hover == control) {
        /* Отступ от кнопки помогает увидеть рамку на светлом фоне. */
        SDL_Rect outer = { rect.x - 3, rect.y - 3, rect.w + 6, rect.h + 6 };
        outline(renderer, outer, ACCENT);
    } else {
        outline(renderer, rect, BORDER);
    }
}

static void draw_menu(SDL_Renderer *renderer, const Menu *menu)
{
    const SDL_Rect panel = { 174, 24, 372, 432 };
    const SDL_Rect title_area = { panel.x, 49, panel.w, 48 };
    const SDL_Rect footer_area = { panel.x, 414, panel.w, 25 };
    enum Control hover = menu->highlight ? control_at(menu) : NONE;

    /* Ползунок меняет цвет фона панели. Надписи сохраняют свой цвет. */
    int light = menu->brightness * 30 / 100;
    SDL_SetRenderDrawColor(renderer, 12 + light, 20 + light, 33 + light, 255);
    SDL_RenderFillRect(renderer, &panel);
    outline(renderer, panel, BORDER);
    draw_centered(renderer, "SETTINGS", title_area, 6, TEXT);
    fill(renderer, (SDL_Rect){ 333, 107, 54, 2 }, ACCENT);

    for (int i = RESET; i < MENU_COUNT; i++) {
        draw_control(renderer, menu, (enum Control)i, hover);
    }
    enum Color reset_text = hover == RESET || menu->pressed == RESET ? TEXT : INK;
    draw_centered(renderer, "RESET", controls[RESET], 3, reset_text);
    draw_centered(renderer, "QUIT", controls[QUIT], 3, TEXT);

    draw_text(renderer, "HIGHLIGHT", 240, 220, 2, TEXT);
    SDL_Rect box = { 459, 217, 20, 20 };
    outline(renderer, box, menu->highlight ? ACCENT : MUTED);
    if (menu->highlight) {
        set_color(renderer, ACCENT);
        SDL_RenderDrawLine(renderer, 463, 226, 467, 230);
        SDL_RenderDrawLine(renderer, 467, 230, 475, 221);
    }

    draw_text(renderer, "BRIGHTNESS", 240, 283, 2, TEXT);
    char value[8];
    snprintf(value, sizeof value, "%d%%", menu->brightness);
    draw_text(renderer, value, 480 - (int)strlen(value) * 12 + 2, 283, 2, ACCENT);
    fill(renderer, track, BORDER);
    int thumb_x = track.x + track.w * menu->brightness / 100;
    fill(renderer, (SDL_Rect){ track.x, track.y, thumb_x - track.x, track.h }, ACCENT);
    fill(renderer, (SDL_Rect){ thumb_x - 4, track.y - 5, 8, 16 }, ACCENT);
    draw_centered(renderer, "TAB FOCUS  ENTER SELECT", footer_area, 1, MUTED);
}

/* Следим, чтобы яркость не вышла за пределы ползунка. */
static void set_brightness(Menu *menu, int value)
{
    if (value < 0) {
        value = 0;
    }
    if (value > 100) {
        value = 100;
    }
    menu->brightness = value;
}

static void activate(Menu *menu, enum Control control)
{
    switch (control) {
    case RESET:
        menu->highlight = 1;
        menu->brightness = DEFAULT_BRIGHTNESS;
        break;
    case HIGHLIGHT:
        menu->highlight = !menu->highlight;
        break;
    case QUIT:
        menu->running = 0;
        break;
    default:
        break;
    }
}

static void handle_key(Menu *menu, const SDL_KeyboardEvent *key)
{
    SDL_Keycode code = key->keysym.sym;
    if (code == SDLK_LEFT && menu->focus == BRIGHTNESS) {
        set_brightness(menu, menu->brightness - 5);
    } else if (code == SDLK_RIGHT && menu->focus == BRIGHTNESS) {
        set_brightness(menu, menu->brightness + 5);
    }

    /* Удержание Enter или пробела не должно многократно нажимать кнопку. */
    if (key->repeat) {
        return;
    }
    if (code == SDLK_ESCAPE) {
        activate(menu, QUIT);
    } else if (code == SDLK_TAB) {
        int step = key->keysym.mod & KMOD_SHIFT ? -1 : 1;
        menu->focus = (enum Control)((menu->focus + step + MENU_COUNT) % MENU_COUNT);
    } else if (code == SDLK_RETURN || code == SDLK_SPACE) {
        activate(menu, menu->focus);
    }
}

static void handle_event(Menu *menu, const SDL_Event *event)
{
    switch (event->type) {
    case SDL_QUIT:
        menu->running = 0;
        break;
    case SDL_KEYDOWN:
        handle_key(menu, &event->key);
        break;
    case SDL_MOUSEMOTION:
        menu->mouse = (SDL_Point){ event->motion.x, event->motion.y };
        if (menu->pressed == BRIGHTNESS) {
            set_brightness(menu, (menu->mouse.x - track.x) * 100 / track.w);
        }
        break;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
        if (event->button.button == SDL_BUTTON_LEFT) {
            menu->mouse = (SDL_Point){ event->button.x, event->button.y };
            enum Control hit = control_at(menu);

            if (event->type == SDL_MOUSEBUTTONDOWN) {
                menu->pressed = hit;
                if (hit != NONE) {
                    menu->focus = hit;
                }
                if (hit == BRIGHTNESS) {
                    set_brightness(menu, (menu->mouse.x - track.x) * 100 / track.w);
                }
            } else {
                if (menu->pressed == BRIGHTNESS) {
                    set_brightness(menu, (menu->mouse.x - track.x) * 100 / track.w);
                } else if (menu->pressed == hit) {
                    activate(menu, hit);
                }
                menu->pressed = NONE;
            }
        }
        break;
    case SDL_WINDOWEVENT:
        if (event->window.event == SDL_WINDOWEVENT_LEAVE) {
            menu->mouse = (SDL_Point){ -1, -1 };
        } else if (event->window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
            menu->pressed = NONE;
        }
        break;
    default:
        break;
    }
}

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("Settings - SDL2 menu",
                                           SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                           WIDTH, HEIGHT, SDL_WINDOW_SHOWN);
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

    /* Изначально подсветка включена, фокус на RESET. */
    Menu menu = { 1, 1, DEFAULT_BRIGHTNESS, RESET, NONE, { -1, -1 } };
    while (menu.running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            handle_event(&menu, &event);
        }
        if (!menu.running) {
            break;
        }

        set_color(renderer, BG);
        SDL_RenderClear(renderer);
        draw_menu(renderer, &menu);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
