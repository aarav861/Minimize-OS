#include <fcntl.h>
#include <linux/fb.h>
#include <png.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

static uint8_t *load_png(const char *path, int *w, int *h) {
    FILE *fp = fopen(path, "rb"); if (!fp) return NULL;
    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    png_infop info = png_create_info_struct(png);
    if (setjmp(png_jmpbuf(png))) { fclose(fp); return NULL; }
    png_init_io(png, fp); png_read_info(png, info);
    *w = png_get_image_width(png, info); *h = png_get_image_height(png, info);
    png_byte ct = png_get_color_type(png, info), bd = png_get_bit_depth(png, info);
    if (bd == 16) png_set_strip_16(png);
    if (ct == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png);
    if (ct == PNG_COLOR_TYPE_GRAY && bd < 8) png_set_expand_gray_1_2_4_to_8(png);
    if (png_get_valid(png, info, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png);
    if (ct == PNG_COLOR_TYPE_RGB || ct == PNG_COLOR_TYPE_GRAY || ct == PNG_COLOR_TYPE_PALETTE) png_set_filler(png, 0xFF, PNG_FILLER_AFTER);
    if (ct == PNG_COLOR_TYPE_GRAY || ct == PNG_COLOR_TYPE_GRAY_ALPHA) png_set_gray_to_rgb(png);
    png_read_update_info(png, info);
    uint8_t *buf = malloc((*w) * (*h) * 4);
    png_bytep *rows = malloc(sizeof(png_bytep) * (*h));
    for (int y = 0; y < *h; y++) rows[y] = buf + y * (*w) * 4;
    png_read_image(png, rows); free(rows);
    png_destroy_read_struct(&png, &info, NULL); fclose(fp);
    return buf;
}

static inline void put_px(uint8_t *fb, int stride, int bpp, int x, int y, uint8_t r, uint8_t g, uint8_t b) {
    if (bpp == 32) *(uint32_t *)(fb + y * stride + x * 4) = (0xFFU << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    else if (bpp == 16) *(uint16_t *)(fb + y * stride + x * 2) = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}

int main(void) {
    if (fork() > 0) return 0;
    int fd = -1;
    for (int i = 0; i < 60 && fd < 0; i++) {
        fd = open("/dev/fb0", O_RDWR);
        if (fd < 0) usleep(50000);
    }
    if (fd < 0) return 0;

    struct fb_var_screeninfo vinfo; struct fb_fix_screeninfo finfo;
    if (ioctl(fd, FBIOGET_VSCREENINFO, &vinfo) < 0 || ioctl(fd, FBIOGET_FSCREENINFO, &finfo) < 0) { close(fd); return 0; }
    uint8_t *fb = mmap(0, finfo.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (fb == MAP_FAILED) { close(fd); return 0; }

    int W = vinfo.xres, H = vinfo.yres, stride = finfo.line_length, bpp = vinfo.bits_per_pixel;
    int lw = 0, lh = 0, target = 128;
    uint8_t *logo = load_png("/usr/share/icons/minimize-start.png", &lw, &lh);
    int ox = (W - target) / 2, oy = (H - target) / 2;

    for (int step = 0; step < 300 && access("/tmp/splash.stop", F_OK) != 0; step++) {
        if (step == 0 || step % 15 == 0) {
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) put_px(fb, stride, bpp, x, y, 0, 0, 0);
            if (logo && lw > 0 && lh > 0) {
                for (int y = 0; y < target; y++) for (int x = 0; x < target; x++) {
                    uint8_t *px = logo + ((y * lh / target) * lw + (x * lw / target)) * 4;
                    float a = px[3] / 255.0f;
                    if (ox + x >= 0 && ox + x < W && oy + y >= 0 && oy + y < H)
                        put_px(fb, stride, bpp, ox + x, oy + y, (uint8_t)(px[0]*a), (uint8_t)(px[1]*a), (uint8_t)(px[2]*a));
                }
            }
        }
        usleep(50000);
    }
    if (logo) free(logo);
    munmap(fb, finfo.smem_len); close(fd); return 0;
}
