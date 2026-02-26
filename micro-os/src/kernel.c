#define KERNEL_ADDR 0x1000

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct {
    u32 *buffer;
    u32 *backbuf;
    u16 width;
    u16 height;
    u16 pitch;
} Screen;

typedef struct {
    int x;
    int y;
    u8 buttons;
    u8 prev_buttons;
} Mouse;

typedef struct {
    int x, y, w, h;
    const char *title;
    u8 visible;
    u8 focused;
} Window;

#define MAX_WINDOWS 4

static Screen screen;
static Mouse mouse;
static u8 mouse_cycle;
static u8 mouse_byte[3];
static Window windows[MAX_WINDOWS];
static int window_count;
static int dragging;
static int drag_win;
static int drag_ox, drag_oy;
static u8 start_menu_open;
static u8 needs_redraw;

static inline void outb(u16 port, u8 val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline u8 inb(u16 port) {
    u8 ret;
    __asm__ volatile("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void io_wait(void) {
    outb(0x80, 0);
}

static void ps2_wait_input(void) {
    int timeout = 100000;
    while (timeout--) {
        if (!(inb(0x64) & 2)) return;
    }
}

static void ps2_wait_output(void) {
    int timeout = 100000;
    while (timeout--) {
        if (inb(0x64) & 1) return;
    }
}

static void ps2_write(u8 cmd) {
    ps2_wait_input();
    outb(0x60, cmd);
}

static void ps2_cmd(u8 cmd) {
    ps2_wait_input();
    outb(0x64, cmd);
}

static void mouse_write(u8 data) {
    ps2_cmd(0xD4);
    ps2_write(data);
    ps2_wait_output();
    inb(0x60);
}

static void init_mouse(void) {
    ps2_cmd(0xA8);
    io_wait();

    ps2_cmd(0x20);
    ps2_wait_output();
    u8 status = inb(0x60);
    status |= 2;
    status &= ~0x20;
    ps2_cmd(0x60);
    ps2_write(status);

    mouse_write(0xFF);
    mouse_write(0xF4);

    mouse.x = screen.width / 2;
    mouse.y = screen.height / 2;
    mouse.buttons = 0;
    mouse.prev_buttons = 0;
    mouse_cycle = 0;
}

static void mouse_handler(void) {
    u8 status = inb(0x64);
    if (!(status & 1)) return;
    if (!(status & 0x20)) return;

    mouse_byte[mouse_cycle] = inb(0x60);

    if (mouse_cycle == 0 && !(mouse_byte[0] & 0x08)) return;

    mouse_cycle++;

    if (mouse_cycle == 3) {
        mouse_cycle = 0;
        mouse.prev_buttons = mouse.buttons;
        mouse.buttons = mouse_byte[0] & 0x07;

        int dx = (int)mouse_byte[1] - ((mouse_byte[0] & 0x10) ? 256 : 0);
        int dy = (int)mouse_byte[2] - ((mouse_byte[0] & 0x20) ? 256 : 0);

        mouse.x += dx;
        mouse.y -= dy;

        if (mouse.x < 0) mouse.x = 0;
        if (mouse.y < 0) mouse.y = 0;
        if (mouse.x >= screen.width) mouse.x = screen.width - 1;
        if (mouse.y >= screen.height) mouse.y = screen.height - 1;
    }
}

static u8 scan_key(void) {
    u8 status = inb(0x64);
    if (!(status & 1)) return 0;
    if (status & 0x20) return 0;
    return inb(0x60);
}

static u8 mouse_just_pressed(u8 btn) {
    return (mouse.buttons & btn) && !(mouse.prev_buttons & btn);
}

static void draw_pixel(int x, int y, u32 color) {
    if (x < 0 || y < 0 || x >= screen.width || y >= screen.height) return;
    u32 offset = y * (screen.pitch / 4) + x;
    screen.backbuf[offset] = color;
}

static u32 read_pixel(int x, int y) {
    if (x < 0 || y < 0 || x >= screen.width || y >= screen.height) return 0;
    u32 offset = y * (screen.pitch / 4) + x;
    return screen.backbuf[offset];
}

static u32 blend_color(u32 base, u32 overlay, u8 alpha) {
    u8 br = (base >> 16) & 0xFF, bg = (base >> 8) & 0xFF, bb = base & 0xFF;
    u8 or_ = (overlay >> 16) & 0xFF, og = (overlay >> 8) & 0xFF, ob = overlay & 0xFF;
    u8 r = (or_ * alpha + br * (255 - alpha)) / 255;
    u8 g = (og * alpha + bg * (255 - alpha)) / 255;
    u8 b = (ob * alpha + bb * (255 - alpha)) / 255;
    return (r << 16) | (g << 8) | b;
}

static void draw_pixel_alpha(int x, int y, u32 color, u8 alpha) {
    if (alpha == 255) { draw_pixel(x, y, color); return; }
    if (alpha == 0) return;
    u32 base = read_pixel(x, y);
    draw_pixel(x, y, blend_color(base, color, alpha));
}

static void draw_rect(int x, int y, int w, int h, u32 color) {
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            draw_pixel(i, j, color);
}

static void draw_rect_alpha(int x, int y, int w, int h, u32 color, u8 alpha) {
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            draw_pixel_alpha(i, j, color, alpha);
}

static void draw_gradient_v(int x, int y, int w, int h, u32 c1, u32 c2) {
    for (int j = 0; j < h; j++) {
        u8 r1 = (c1 >> 16) & 0xFF, g1 = (c1 >> 8) & 0xFF, b1 = c1 & 0xFF;
        u8 r2 = (c2 >> 16) & 0xFF, g2 = (c2 >> 8) & 0xFF, b2 = c2 & 0xFF;
        u8 r = r1 + (r2 - r1) * j / h;
        u8 g = g1 + (g2 - g1) * j / h;
        u8 b = b1 + (b2 - b1) * j / h;
        u32 c = (r << 16) | (g << 8) | b;
        for (int i = x; i < x + w; i++)
            draw_pixel(i, y + j, c);
    }
}

static void clear_screen(u32 color) {
    u32 pixels = screen.height * (screen.pitch / 4);
    for (u32 i = 0; i < pixels; i++)
        screen.backbuf[i] = color;
}

static void flip(void) {
    u32 pixels = screen.height * (screen.pitch / 4);
    for (u32 i = 0; i < pixels; i++)
        screen.buffer[i] = screen.backbuf[i];
}

static void draw_char(int cx, int cy, char c, u32 color) {
    static const u8 font[128][8] = {
        [0 ... 127] = {0},
        ['A'] = {0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x00},
        ['B'] = {0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00},
        ['C'] = {0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00},
        ['D'] = {0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00},
        ['E'] = {0x7E,0x60,0x60,0x7C,0x60,0x60,0x7E,0x00},
        ['F'] = {0x7E,0x60,0x60,0x7C,0x60,0x60,0x60,0x00},
        ['G'] = {0x3C,0x66,0x60,0x6E,0x66,0x66,0x3E,0x00},
        ['H'] = {0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00},
        ['I'] = {0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00},
        ['J'] = {0x1E,0x0C,0x0C,0x0C,0x0C,0x6C,0x38,0x00},
        ['K'] = {0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00},
        ['L'] = {0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00},
        ['M'] = {0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00},
        ['N'] = {0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00},
        ['O'] = {0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},
        ['P'] = {0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00},
        ['Q'] = {0x3C,0x66,0x66,0x66,0x6A,0x6C,0x36,0x00},
        ['R'] = {0x7C,0x66,0x66,0x7C,0x6C,0x66,0x66,0x00},
        ['S'] = {0x3C,0x66,0x60,0x3C,0x06,0x66,0x3C,0x00},
        ['T'] = {0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00},
        ['U'] = {0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},
        ['V'] = {0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x00},
        ['W'] = {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00},
        ['X'] = {0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00},
        ['Y'] = {0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x00},
        ['Z'] = {0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00},
        ['a'] = {0x00,0x00,0x3C,0x06,0x3E,0x66,0x3E,0x00},
        ['b'] = {0x60,0x60,0x7C,0x66,0x66,0x66,0x7C,0x00},
        ['c'] = {0x00,0x00,0x3C,0x66,0x60,0x66,0x3C,0x00},
        ['d'] = {0x06,0x06,0x3E,0x66,0x66,0x66,0x3E,0x00},
        ['e'] = {0x00,0x00,0x3C,0x66,0x7E,0x60,0x3C,0x00},
        ['f'] = {0x1C,0x30,0x30,0x7C,0x30,0x30,0x30,0x00},
        ['g'] = {0x00,0x00,0x3E,0x66,0x66,0x3E,0x06,0x3C},
        ['h'] = {0x60,0x60,0x7C,0x66,0x66,0x66,0x66,0x00},
        ['i'] = {0x18,0x00,0x38,0x18,0x18,0x18,0x3C,0x00},
        ['j'] = {0x0C,0x00,0x1C,0x0C,0x0C,0x0C,0x6C,0x38},
        ['k'] = {0x60,0x60,0x66,0x6C,0x78,0x6C,0x66,0x00},
        ['l'] = {0x38,0x18,0x18,0x18,0x18,0x18,0x3C,0x00},
        ['m'] = {0x00,0x00,0x76,0x7F,0x6B,0x63,0x63,0x00},
        ['n'] = {0x00,0x00,0x7C,0x66,0x66,0x66,0x66,0x00},
        ['o'] = {0x00,0x00,0x3C,0x66,0x66,0x66,0x3C,0x00},
        ['p'] = {0x00,0x00,0x7C,0x66,0x66,0x7C,0x60,0x60},
        ['q'] = {0x00,0x00,0x3E,0x66,0x66,0x3E,0x06,0x06},
        ['r'] = {0x00,0x00,0x6C,0x76,0x60,0x60,0x60,0x00},
        ['s'] = {0x00,0x00,0x3E,0x60,0x3C,0x06,0x7C,0x00},
        ['t'] = {0x30,0x30,0x7C,0x30,0x30,0x30,0x1C,0x00},
        ['u'] = {0x00,0x00,0x66,0x66,0x66,0x66,0x3E,0x00},
        ['v'] = {0x00,0x00,0x66,0x66,0x66,0x3C,0x18,0x00},
        ['w'] = {0x00,0x00,0x63,0x63,0x6B,0x7F,0x36,0x00},
        ['x'] = {0x00,0x00,0x66,0x3C,0x18,0x3C,0x66,0x00},
        ['y'] = {0x00,0x00,0x66,0x66,0x66,0x3E,0x06,0x3C},
        ['z'] = {0x00,0x00,0x7E,0x0C,0x18,0x30,0x7E,0x00},
        [' '] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
        ['.'] = {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00},
        [','] = {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x30},
        ['-'] = {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00},
        ['|'] = {0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18},
        ['!'] = {0x18,0x18,0x18,0x18,0x18,0x00,0x18,0x00},
        ['0'] = {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00},
        ['1'] = {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00},
        ['2'] = {0x3C,0x66,0x06,0x1C,0x30,0x60,0x7E,0x00},
        ['3'] = {0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00},
        ['4'] = {0x0C,0x1C,0x3C,0x6C,0x7E,0x0C,0x0C,0x00},
        ['5'] = {0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00},
        ['6'] = {0x1C,0x30,0x60,0x7C,0x66,0x66,0x3C,0x00},
        ['7'] = {0x7E,0x06,0x0C,0x18,0x30,0x30,0x30,0x00},
        ['8'] = {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00},
        ['9'] = {0x3C,0x66,0x66,0x3E,0x06,0x0C,0x38,0x00},
        [':'] = {0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00},
    };

    if (c < 0 || c > 127) return;
    const u8 *glyph = font[(int)c];
    for (int row = 0; row < 8; row++)
        for (int col = 0; col < 8; col++)
            if (glyph[row] & (0x80 >> col))
                draw_pixel(cx + col, cy + row, color);
}

static void draw_string(int x, int y, const char *str, u32 color) {
    while (*str) {
        draw_char(x, y, *str, color);
        x += 8;
        str++;
    }
}

static void draw_cursor(int x, int y) {
    for (int i = 0; i < 16; i++) {
        for (int j = 0; j <= i && j < 10; j++)
            draw_pixel_alpha(x + j + 1, y + i + 1, 0x00000000, 120);
    }
    for (int i = 0; i < 14; i++)
        draw_pixel(x, y + i, 0x00FFFFFF);
    for (int i = 1; i < 14; i++) {
        int w = 0;
        if (i <= 10) w = i;
        else if (i == 11) w = 5;
        else if (i == 12) w = 4;
        else w = 3;
        if (w > 0) {
            draw_pixel(x + w, y + i, 0x00FFFFFF);
            for (int j = 1; j < w; j++)
                draw_pixel(x + j, y + i, 0x00E0E0F0);
        }
    }
}

#define COLOR_BG_TOP    0x001A1A3E
#define COLOR_BG_BOT    0x000D0D20
#define COLOR_TASKBAR   0x001C1C38
#define COLOR_WIN_BG    0x00222244
#define COLOR_WIN_BAR   0x003355AA
#define COLOR_WIN_BAR2  0x002A4488
#define COLOR_ACCENT    0x004488DD
#define COLOR_TEXT      0x00E8E8F8
#define COLOR_TEXT_DIM  0x008888AA
#define COLOR_CLOSE     0x00CC3333
#define COLOR_BORDER    0x00333366
#define COLOR_ICON_BG   0x002A2A55
#define COLOR_MENU_BG   0x00252548
#define COLOR_MENU_H    0x003355AA

static int point_in_rect(int px, int py, int rx, int ry, int rw, int rh) {
    return px >= rx && px < rx + rw && py >= ry && py < ry + rh;
}

static void create_window(int x, int y, int w, int h, const char *title) {
    if (window_count >= MAX_WINDOWS) return;
    Window *win = &windows[window_count];
    win->x = x; win->y = y; win->w = w; win->h = h;
    win->title = title;
    win->visible = 1; win->focused = 1;
    for (int i = 0; i < window_count; i++) windows[i].focused = 0;
    window_count++;
}

static void focus_window(int idx) {
    if (idx < 0 || idx >= window_count) return;
    for (int i = 0; i < window_count; i++) windows[i].focused = 0;
    Window tmp = windows[idx];
    for (int i = idx; i < window_count - 1; i++) windows[i] = windows[i + 1];
    windows[window_count - 1] = tmp;
    windows[window_count - 1].focused = 1;
}

static void close_window(int idx) {
    if (idx < 0 || idx >= window_count) return;
    for (int i = idx; i < window_count - 1; i++) windows[i] = windows[i + 1];
    window_count--;
}

static void draw_window_frame(Window *win) {
    int x = win->x, y = win->y, w = win->w, h = win->h;

    draw_rect_alpha(x + 4, y + 4, w, h, 0x00000000, 80);

    draw_rect(x, y, w, 1, COLOR_BORDER);
    draw_rect(x, y + h - 1, w, 1, COLOR_BORDER);
    draw_rect(x, y, 1, h, COLOR_BORDER);
    draw_rect(x + w - 1, y, 1, h, COLOR_BORDER);

    u32 bar_c1 = win->focused ? COLOR_WIN_BAR : COLOR_WIN_BAR2;
    u32 bar_c2 = win->focused ? COLOR_WIN_BAR2 : 0x00223366;
    draw_gradient_v(x + 1, y + 1, w - 2, 26, bar_c1, bar_c2);

    draw_string(x + 8, y + 9, win->title, COLOR_TEXT);

    draw_rect(x + w - 24, y + 5, 18, 16, COLOR_CLOSE);
    draw_string(x + w - 20, y + 9, "x", COLOR_TEXT);

    draw_rect(x + 1, y + 27, w - 2, h - 28, COLOR_WIN_BG);
}

static void draw_desktop(void) {
    draw_gradient_v(0, 0, screen.width, screen.height - 32, COLOR_BG_TOP, COLOR_BG_BOT);

    draw_rect(20, 20, 48, 48, COLOR_ICON_BG);
    draw_rect(21, 21, 46, 46, COLOR_ACCENT);
    draw_string(22, 74, "Shell", COLOR_TEXT);

    draw_rect(20, 100, 48, 48, COLOR_ICON_BG);
    draw_rect(21, 101, 46, 46, 0x00338855);
    draw_string(22, 154, "About", COLOR_TEXT);
}

static void draw_taskbar(void) {
    int bar_y = screen.height - 32;
    draw_rect(0, bar_y, screen.width, 32, COLOR_TASKBAR);
    draw_rect(0, bar_y, screen.width, 1, COLOR_BORDER);

    draw_rect(4, bar_y + 4, 80, 24, COLOR_ACCENT);
    draw_string(16, bar_y + 12, "MicroOS", COLOR_TEXT);

    int tx = 90;
    for (int i = 0; i < window_count; i++) {
        if (!windows[i].visible) continue;
        u32 bg = windows[i].focused ? COLOR_WIN_BAR : COLOR_WIN_BAR2;
        draw_rect(tx, bar_y + 4, 100, 24, bg);
        draw_string(tx + 4, bar_y + 12, windows[i].title, COLOR_TEXT);
        tx += 104;
    }
}

static void draw_start_menu(void) {
    if (!start_menu_open) return;
    int mx = 4, my = screen.height - 32 - 100;
    draw_rect_alpha(mx + 3, my + 3, 160, 100, 0x00000000, 80);
    draw_rect(mx, my, 160, 100, COLOR_MENU_BG);
    draw_rect(mx, my, 160, 1, COLOR_BORDER);
    draw_rect(mx, my, 1, 100, COLOR_BORDER);
    draw_rect(mx + 159, my, 1, 100, COLOR_BORDER);

    int hover_shell = point_in_rect(mouse.x, mouse.y, mx, my + 4, 160, 24);
    int hover_about = point_in_rect(mouse.x, mouse.y, mx, my + 32, 160, 24);
    int hover_info  = point_in_rect(mouse.x, mouse.y, mx, my + 60, 160, 24);

    if (hover_shell) draw_rect(mx + 1, my + 4, 158, 24, COLOR_MENU_H);
    draw_string(mx + 12, my + 12, "Shell", COLOR_TEXT);

    draw_rect(mx + 8, my + 30, 144, 1, COLOR_BORDER);

    if (hover_about) draw_rect(mx + 1, my + 32, 158, 24, COLOR_MENU_H);
    draw_string(mx + 12, my + 40, "About", COLOR_TEXT);

    if (hover_info) draw_rect(mx + 1, my + 60, 158, 24, COLOR_MENU_H);
    draw_string(mx + 12, my + 68, "System Info", COLOR_TEXT);
}

static void open_shell_window(void) {
    create_window(150, 80, 420, 280, "Shell");
}

static void open_about_window(void) {
    create_window(250, 120, 340, 200, "About");
}

static void open_info_window(void) {
    create_window(200, 100, 380, 240, "System Info");
}

static void draw_window_content(int idx) {
    Window *win = &windows[idx];
    int cx = win->x + 10, cy = win->y + 36;

    if (win->title[0] == 'S' && win->title[1] == 'h') {
        draw_string(cx, cy,      "MicroOS Shell v0.1", COLOR_ACCENT);
        draw_string(cx, cy + 16, "Nanokernel Design", COLOR_TEXT_DIM);
        draw_string(cx, cy + 40, "> Mouse: move cursor", COLOR_TEXT);
        draw_string(cx, cy + 56, "> Click: interact", COLOR_TEXT);
        draw_string(cx, cy + 72, "> Drag: move windows", COLOR_TEXT);
        draw_string(cx, cy + 88, "> ESC: redraw", COLOR_TEXT);
        draw_string(cx, cy + 112, "Kernel: 4KB | Image: 100KB", COLOR_TEXT_DIM);
    } else if (win->title[0] == 'A') {
        draw_string(cx, cy,      "MicroOS v0.1", COLOR_ACCENT);
        draw_string(cx, cy + 20, "A microscopic OS", COLOR_TEXT);
        draw_string(cx, cy + 40, "Built from scratch", COLOR_TEXT);
        draw_string(cx, cy + 56, "C and NASM Assembly", COLOR_TEXT);
        draw_string(cx, cy + 80, "No libc. No deps.", COLOR_TEXT_DIM);
    } else if (win->title[0] == 'S' && win->title[1] == 'y') {
        draw_string(cx, cy,      "System Information", COLOR_ACCENT);
        draw_string(cx, cy + 20, "CPU: i386 Protected Mode", COLOR_TEXT);
        draw_string(cx, cy + 36, "Video: VESA 1024x768x32", COLOR_TEXT);
        draw_string(cx, cy + 52, "Input: PS/2 Mouse + KB", COLOR_TEXT);
        draw_string(cx, cy + 68, "Memory: 32MB", COLOR_TEXT);
        draw_string(cx, cy + 88, "Boot: 512B bootloader", COLOR_TEXT_DIM);
    }
}

static void draw_all(void) {
    draw_desktop();
    for (int i = 0; i < window_count; i++) {
        if (!windows[i].visible) continue;
        draw_window_frame(&windows[i]);
        draw_window_content(i);
    }
    draw_taskbar();
    draw_start_menu();
    draw_cursor(mouse.x, mouse.y);
    flip();
}

static void handle_click(void) {
    int mx = mouse.x, my = mouse.y;
    int bar_y = screen.height - 32;

    if (point_in_rect(mx, my, 4, bar_y + 4, 80, 24)) {
        start_menu_open = !start_menu_open;
        needs_redraw = 1;
        return;
    }

    if (start_menu_open) {
        int menu_x = 4, menu_y = bar_y - 100;
        if (point_in_rect(mx, my, menu_x, menu_y + 4, 160, 24)) {
            open_shell_window();
            start_menu_open = 0;
            needs_redraw = 1;
            return;
        }
        if (point_in_rect(mx, my, menu_x, menu_y + 32, 160, 24)) {
            open_about_window();
            start_menu_open = 0;
            needs_redraw = 1;
            return;
        }
        if (point_in_rect(mx, my, menu_x, menu_y + 60, 160, 24)) {
            open_info_window();
            start_menu_open = 0;
            needs_redraw = 1;
            return;
        }
        start_menu_open = 0;
        needs_redraw = 1;
    }

    if (point_in_rect(mx, my, 20, 20, 48, 48)) {
        open_shell_window();
        needs_redraw = 1;
        return;
    }
    if (point_in_rect(mx, my, 20, 100, 48, 48)) {
        open_about_window();
        needs_redraw = 1;
        return;
    }

    for (int i = window_count - 1; i >= 0; i--) {
        Window *win = &windows[i];
        if (!win->visible) continue;

        if (point_in_rect(mx, my, win->x + win->w - 24, win->y + 5, 18, 16)) {
            close_window(i);
            needs_redraw = 1;
            return;
        }

        if (point_in_rect(mx, my, win->x, win->y, win->w, 28)) {
            if (i != window_count - 1) focus_window(i);
            dragging = 1;
            drag_win = window_count - 1;
            drag_ox = mx - windows[drag_win].x;
            drag_oy = my - windows[drag_win].y;
            needs_redraw = 1;
            return;
        }

        if (point_in_rect(mx, my, win->x, win->y, win->w, win->h)) {
            if (i != window_count - 1) focus_window(i);
            needs_redraw = 1;
            return;
        }
    }
}

void kernel_main(void) {
    u32 *info = (u32 *)(KERNEL_ADDR - 16);
    screen.buffer = (u32 *)info[0];
    screen.width = *((u16 *)&info[1]);
    screen.height = *(((u16 *)&info[1]) + 1);
    screen.pitch = *((u16 *)&info[2]);

    if (!screen.buffer || !screen.width || !screen.height) {
        screen.buffer = (u32 *)0xFD000000;
        screen.width = 1024;
        screen.height = 768;
        screen.pitch = 4096;
    }

    screen.backbuf = (u32 *)0x200000;

    init_mouse();

    window_count = 0;
    dragging = 0;
    start_menu_open = 0;
    needs_redraw = 1;

    create_window(200, 100, 420, 280, "Shell");

    int prev_mx = mouse.x, prev_my = mouse.y;

    while (1) {
        mouse_handler();

        u8 key = scan_key();
        if (key == 0x01) needs_redraw = 1;

        if (mouse_just_pressed(1)) handle_click();

        if (!(mouse.buttons & 1) && dragging) {
            dragging = 0;
            needs_redraw = 1;
        }

        if (dragging && (mouse.x != prev_mx || mouse.y != prev_my)) {
            windows[drag_win].x = mouse.x - drag_ox;
            windows[drag_win].y = mouse.y - drag_oy;
            needs_redraw = 1;
        }

        if (mouse.x != prev_mx || mouse.y != prev_my) {
            needs_redraw = 1;
            prev_mx = mouse.x;
            prev_my = mouse.y;
        }

        if (needs_redraw) {
            draw_all();
            needs_redraw = 0;
        }
    }
}
