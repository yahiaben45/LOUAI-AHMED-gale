#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <unistd.h>
#include <sysutil/video.h>
#include <rsx/rsx.h>
#include <io/pad.h>

#define GCM_CMD_BUF_SIZE (0x10000)
#define GCM_HOST_MEM_SIZE (0x100000)

typedef struct {
    const char *zone;
    const char *hero_note;
    const char *question;
    const char *options[3];
    int correct_idx;
} AdventureStage;

static const AdventureStage STAGES[] = {
    {
        "STAGE 1/5: WATERFALL VALLEY",
        "Louay scouts ahead, Ahmed reads the map.",
        "Bridge has 6 safe planks and 4 broken planks. How many safe planks?",
        {"A) 6 Planks", "B) 4 Planks", "C) 10 Planks"},
        0
    },
    {
        "STAGE 2/5: CRYSTAL PATH",
        "Louay gathers blue crystals, Ahmed counts them.",
        "Louay finds 5 crystals and Ahmed finds 3 more. Total crystals?",
        {"A) 7 Crystals", "B) 8 Crystals", "C) 9 Crystals"},
        1
    },
    {
        "STAGE 3/5: ANCIENT TEMPLE GATE",
        "Ahmed & Louay solve the stone tablet puzzle.",
        "Which planet in our solar system is known as the Red Planet?",
        {"A) Earth", "B) Mars", "C) Mercury"},
        1
    },
    {
        "STAGE 4/5: WINDY TORCH HALL",
        "Louay leaps fast, Ahmed tracks the wind.",
        "Out of 9 torches, 4 blow out in the wind. How many stay lit?",
        {"A) 5 Torches", "B) 4 Torches", "C) 6 Torches"},
        0
    },
    {
        "STAGE 5/5: ROYAL TREASURE ROOM",
        "Final lock on the golden treasure chest!",
        "Pick the largest number to unlock the chest:",
        {"A) 15", "B) 21", "C) 18"},
        1
    }
};

#define TOTAL_STAGES ((int)(sizeof(STAGES) / sizeof(STAGES[0])))

static u32 *display_buffers[2] = {NULL, NULL};
static u32 display_pitch = 0;
static u32 screen_width = 1280;
static u32 screen_height = 720;
static int current_buffer = 0;
static gcmContextData *gcm_ctx = NULL;
static u32 label_val = 1;

static const u8 FONT8X8[128][8] = {
    [' '] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    ['!'] = {0x18,0x18,0x18,0x18,0x18,0x00,0x18,0x00},
    ['&'] = {0x38,0x44,0x38,0x76,0x44,0x44,0x3A,0x00},
    ['\'']= {0x18,0x18,0x10,0x00,0x00,0x00,0x00,0x00},
    ['('] = {0x0C,0x18,0x30,0x30,0x30,0x18,0x0C,0x00},
    [')'] = {0x30,0x18,0x0C,0x0C,0x0C,0x18,0x30,0x00},
    ['+'] = {0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00},
    [','] = {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x30},
    ['-'] = {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00},
    ['.'] = {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00},
    ['/'] = {0x06,0x0C,0x18,0x30,0x60,0x40,0x00,0x00},
    ['0'] = {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00},
    ['1'] = {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00},
    ['2'] = {0x3C,0x66,0x06,0x1C,0x30,0x60,0x7E,0x00},
    ['3'] = {0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00},
    ['4'] = {0x0C,0x1C,0x3C,0x6C,0x7E,0x0C,0x0C,0x00},
    ['5'] = {0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00},
    ['6'] = {0x3C,0x60,0x7C,0x66,0x66,0x66,0x3C,0x00},
    ['7'] = {0x7E,0x66,0x0C,0x18,0x18,0x18,0x18,0x00},
    ['8'] = {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00},
    ['9'] = {0x3C,0x66,0x66,0x3E,0x06,0x0C,0x38,0x00},
    [':'] = {0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00},
    ['?'] = {0x3C,0x66,0x06,0x1C,0x18,0x00,0x18,0x00},
    ['A'] = {0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x00},
    ['B'] = {0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00},
    ['C'] = {0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00},
    ['D'] = {0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00},
    ['E'] = {0x7E,0x60,0x60,0x7C,0x60,0x60,0x7E,0x00},
    ['F'] = {0x7E,0x60,0x60,0x7C,0x60,0x60,0x60,0x00},
    ['G'] = {0x3C,0x66,0x60,0x6E,0x66,0x66,0x3E,0x00},
    ['H'] = {0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00},
    ['I'] = {0x7E,0x18,0x18,0x18,0x18,0x18,0x7E,0x00},
    ['J'] = {0x1E,0x0C,0x0C,0x0C,0x6C,0x6C,0x38,0x00},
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
    ['f'] = {0x1C,0x36,0x30,0x7C,0x30,0x30,0x30,0x00},
    ['g'] = {0x00,0x00,0x3E,0x66,0x66,0x3E,0x06,0x3C},
    ['h'] = {0x60,0x60,0x7C,0x66,0x66,0x66,0x66,0x00},
    ['i'] = {0x18,0x00,0x38,0x18,0x18,0x18,0x7E,0x00},
    ['j'] = {0x0C,0x00,0x1C,0x0C,0x0C,0x0C,0x6C,0x38},
    ['k'] = {0x60,0x60,0x66,0x6C,0x78,0x6C,0x66,0x00},
    ['l'] = {0x38,0x18,0x18,0x18,0x18,0x18,0x7E,0x00},
    ['m'] = {0x00,0x00,0x76,0x7F,0x6B,0x63,0x63,0x00},
    ['n'] = {0x00,0x00,0x7C,0x66,0x66,0x66,0x66,0x00},
    ['o'] = {0x00,0x00,0x3C,0x66,0x66,0x66,0x3C,0x00},
    ['p'] = {0x00,0x00,0x7C,0x66,0x66,0x7C,0x60,0x60},
    ['q'] = {0x00,0x00,0x3E,0x66,0x66,0x3E,0x06,0x06},
    ['r'] = {0x00,0x00,0x76,0x66,0x60,0x60,0x60,0x00},
    ['s'] = {0x00,0x00,0x3E,0x60,0x3C,0x06,0x7C,0x00},
    ['t'] = {0x30,0x30,0x7C,0x30,0x30,0x36,0x1C,0x00},
    ['u'] = {0x00,0x00,0x66,0x66,0x66,0x66,0x3E,0x00},
    ['v'] = {0x00,0x00,0x66,0x66,0x66,0x3C,0x18,0x00},
    ['w'] = {0x00,0x00,0x63,0x63,0x6B,0x7F,0x36,0x00},
    ['x'] = {0x00,0x00,0x66,0x3C,0x18,0x3C,0x66,0x00},
    ['y'] = {0x00,0x00,0x66,0x66,0x66,0x3E,0x06,0x3C},
    ['z'] = {0x00,0x00,0x7E,0x0C,0x18,0x30,0x7E,0x00}
};

static void draw_rect(u32 *buf, int x, int y, int w, int h, u32 argb) {
    for (int py = y; py < y + h; py++) {
        if (py < 0 || py >= (int)screen_height) continue;
        for (int px = x; px < x + w; px++) {
            if (px < 0 || px >= (int)screen_width) continue;
            buf[py * (display_pitch / 4) + px] = argb;
        }
    }
}

static void draw_char(u32 *buf, int x, int y, char ch, int scale, u32 argb) {
    unsigned char uc = (unsigned char)ch;
    if (uc >= 128) uc = '?';
    const u8 *glyph = FONT8X8[uc];
    for (int row = 0; row < 8; row++) {
        u8 bits = glyph[row];
        for (int col = 0; col < 8; col++) {
            if (bits & (0x80 >> col)) {
                draw_rect(buf, x + col * scale, y + row * scale, scale, scale, argb);
            }
        }
    }
}

static void draw_text(u32 *buf, int x, int y, const char *str, int scale, u32 argb) {
    int cur_x = x;
    int cur_y = y;
    for (size_t i = 0; str[i] != '\0'; i++) {
        if (str[i] == '\n') {
            cur_x = x;
            cur_y += 8 * scale + 6;
            continue;
        }
        if (cur_x + 8 * scale > (int)screen_width - 40) {
            cur_x = x;
            cur_y += 8 * scale + 6;
        }
        draw_char(buf, cur_x, cur_y, str[i], scale, argb);
        cur_x += 8 * scale + scale;
    }
}

static int init_video_rsx(void) {
    videoState state;
    if (videoGetState(0, 0, &state) != 0) return -1;

    videoResolution res;
    if (videoGetResolution(state.displayMode.resolution, &res) != 0) {
        res.width = 1280;
        res.height = 720;
    }
    screen_width = res.width;
    screen_height = res.height;

    videoConfiguration vcfg;
    memset(&vcfg, 0, sizeof(videoConfiguration));
    vcfg.resolution = state.displayMode.resolution;
    vcfg.format = VIDEO_BUFFER_FORMAT_XRGB;
    vcfg.pitch = screen_width * 4;
    display_pitch = vcfg.pitch;

    if (videoConfigure(0, &vcfg, NULL, 0) != 0) return -1;
    videoSetWaitFlip(1);

    void *host_mem = memalign(1024 * 1024, GCM_HOST_MEM_SIZE);
    if (!host_mem) return -1;
    gcm_ctx = rsxInit(host_mem, GCM_CMD_BUF_SIZE, GCM_HOST_MEM_SIZE);
    if (!gcm_ctx) return -1;

    u32 buf_size = display_pitch * screen_height;
    for (int i = 0; i < 2; i++) {
        display_buffers[i] = (u32 *)rsxMemalign(64, buf_size);
        if (!display_buffers[i]) return -1;
        u32 offset = 0;
        gcmAddressToOffset(display_buffers[i], &offset);
        gcmSetDisplayBuffer(i, offset, display_pitch, screen_width, screen_height);
    }

    gcmSetFlipMode(GCM_FLIP_VSYNC);
    return 0;
}

static void flip_frame(int buf_idx) {
    gcmSetFlip(gcm_ctx, buf_idx);
    rsxFlushBuffer(gcm_ctx);
    gcmSetWaitFlip(gcm_ctx);
    u32 offset = 0;
    gcmAddressToOffset(display_buffers[buf_idx], &offset);
    gcmSetWriteBackendLabel(gcm_ctx, 0, label_val++);
}

static void render_scene(int stage_idx, int sel_idx, int score, const char *status_msg) {
    u32 *buf = display_buffers[current_buffer];
    const AdventureStage *st = &STAGES[stage_idx];

    draw_rect(buf, 0, 0, screen_width, screen_height, 0xFF0A1D2B);
    draw_rect(buf, 30, 24, screen_width - 60, 64, 0xFF133348);
    draw_rect(buf, 30, 84, screen_width - 60, 4, 0xFFEAB308);

    char header_buf[128];
    snprintf(header_buf, sizeof(header_buf), "AHMED & LOUAY: LOST TREASURE  |  SCORE: %d/%d", score, TOTAL_STAGES);
    draw_text(buf, 50, 44, header_buf, 3, 0xFFFACC15);

    draw_rect(buf, 30, 110, screen_width - 60, 310, 0xFF0F2737);
    draw_text(buf, 55, 130, st->zone, 3, 0xFF38BDF8);
    draw_text(buf, 55, 175, st->hero_note, 2, 0xFFFDE047);
    draw_text(buf, 55, 225, st->question, 3, 0xFFFFFFFF);

    int box_w = (screen_width - 120) / 3;
    for (int i = 0; i < 3; i++) {
        int bx = 40 + i * (box_w + 20);
        int by = 455;
        int bh = 120;
        u32 bg_col = (i == sel_idx) ? 0xFFEAB308 : 0xFF1E293B;
        u32 txt_col = (i == sel_idx) ? 0xFF0F172A : 0xFFFFFFFF;
        draw_rect(buf, bx, by, box_w, bh, bg_col);
        draw_text(buf, bx + 18, by + 46, st->options[i], 3, txt_col);
    }

    draw_rect(buf, 30, 600, screen_width - 60, 88, 0xFF081620);
    draw_text(buf, 50, 615, status_msg, 2, 0xFF4ADE80);
    draw_text(buf, 50, 652, "Controls: D-Pad Left/Right = Move  |  Cross (X) = Select  |  Start = Exit", 2, 0xFFCBD5E1);

    flip_frame(current_buffer);
    current_buffer ^= 1;
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    if (init_video_rsx() != 0) {
        return -1;
    }

    padInfo padinfo;
    padData paddata;
    ioPadInit(7);

    int stage_idx = 0;
    int sel_idx = 0;
    int score = 0;
    char status_msg[160] = "Choose the right answer to advance Ahmed & Louay!";
    int running = 1;

    while (running) {
        ioPadGetInfo(&padinfo);
        for (int i = 0; i < MAX_PADS; i++) {
            if (padinfo.status[i]) {
                ioPadGetData(i, &paddata);

                if (paddata.button[CELL_PAD_BTN_OFFSET_DIGITAL1] & BTN_LEFT) {
                    sel_idx = (sel_idx + 2) % 3;
                    usleep(180000);
                }
                if (paddata.button[CELL_PAD_BTN_OFFSET_DIGITAL1] & BTN_RIGHT) {
                    sel_idx = (sel_idx + 1) % 3;
                    usleep(180000);
                }
                if (paddata.button[CELL_PAD_BTN_OFFSET_DIGITAL2] & BTN_CROSS) {
                    if (sel_idx == STAGES[stage_idx].correct_idx) {
                        score++;
                        stage_idx++;
                        sel_idx = 0;
                        if (stage_idx >= TOTAL_STAGES) {
                            snprintf(status_msg, sizeof(status_msg), "VICTORY! Ahmed & Louay found the treasure! Score: %d/%d", score, TOTAL_STAGES);
                            stage_idx = 0;
                            score = 0;
                        } else {
                            snprintf(status_msg, sizeof(status_msg), "Great job! Next stage unlocked. Score: %d/%d", score, TOTAL_STAGES);
                        }
                    } else {
                        snprintf(status_msg, sizeof(status_msg), "Not quite! Check the clue and try again.");
                    }
                    usleep(250000);
                }
                if (paddata.button[CELL_PAD_BTN_OFFSET_DIGITAL1] & BTN_START) {
                    running = 0;
                }
            }
        }

        render_scene(stage_idx, sel_idx, score, status_msg);
        usleep(16666);
    }

    ioPadEnd();
    return 0;
}
