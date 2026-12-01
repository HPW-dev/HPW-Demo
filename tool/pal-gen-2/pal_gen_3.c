#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

constexpr double PI = 3.14159265358979323846;

typedef struct {
    double L, C, h;
} Oklch;

typedef struct {
    int start;
    int end;
    Oklch c1;
    Oklch c2;
} Range;

typedef struct {
    uint8_t r, g, b;
} RGB;

static double srgb_to_linear(double c) {
    return (c <= 0.04045) ? (c / 12.92) : pow((c + 0.055) / 1.055, 2.4);
}

static double linear_to_srgb(double c) {
    if (c <= 0.0) return 0.0;
    if (c >= 1.0) return 1.0;
    return (c <= 0.0031308) ? (12.92 * c) : (1.055 * pow(c, 1.0 / 2.4) - 0.055);
}

static Oklch hex_to_oklch(uint32_t hex) {
    double r = srgb_to_linear(((hex >> 16) & 0xFF) / 255.0);
    double g = srgb_to_linear(((hex >> 8) & 0xFF) / 255.0);
    double b = srgb_to_linear((hex & 0xFF) / 255.0);

    double l = 0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b;
    double m = 0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b;
    double s = 0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b;

    double l_ = cbrt(l);
    double m_ = cbrt(m);
    double s_ = cbrt(s);

    double L = 0.2104542553 * l_ + 0.7936177850 * m_ - 0.0040720468 * s_;
    double a = 1.9779984951 * l_ - 2.4285922050 * m_ + 0.4505937099 * s_;
    double b_ = 0.0259040371 * l_ + 0.7827717662 * m_ - 0.8086757660 * s_;

    double C = hypot(a, b_);
    double h = (C < 1e-7) ? 0.0 : atan2(b_, a);
    if (h < 0.0) h += 2.0 * PI;

    return (Oklch){L, C, h};
}

static RGB oklch_to_rgb(Oklch c) {
    double a = c.C * cos(c.h);
    double b = c.C * sin(c.h);

    double l_ = c.L + 0.3963377774 * a + 0.2158037573 * b;
    double m_ = c.L - 0.1055613458 * a - 0.0638541728 * b;
    double s_ = c.L - 0.0894841775 * a - 1.2914855480 * b;

    double l = l_ * l_ * l_;
    double m = m_ * m_ * m_;
    double s = s_ * s_ * s_;

    double r = +4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s;
    double g = -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s;
    double bl = -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s;

    return (RGB){
        (uint8_t)lround(linear_to_srgb(r) * 255.0),
        (uint8_t)lround(linear_to_srgb(g) * 255.0),
        (uint8_t)lround(linear_to_srgb(bl) * 255.0)
    };
}

static Oklch lerp_oklch(Oklch a, Oklch b, double t) {
    double L = a.L + (b.L - a.L) * t;
    double C = a.C + (b.C - a.C) * t;
    double h = 0.0;

    if (a.C < 1e-7 && b.C < 1e-7) {
        h = 0.0;
    } else if (a.C < 1e-7) {
        h = b.h;
    } else if (b.C < 1e-7) {
        h = a.h;
    } else {
        double dh = b.h - a.h;
        if (dh > PI) dh -= 2.0 * PI;
        if (dh < -PI) dh += 2.0 * PI;
        h = a.h + dh * t;
        if (h < 0.0) h += 2.0 * PI;
        if (h >= 2.0 * PI) h -= 2.0 * PI;
    }

    return (Oklch){L, C, h};
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <config.txt> <output.ppm>\n", argv[0]);
        return 1;
    }

    FILE *fin = fopen(argv[1], "r");
    if (!fin) {
        perror("fopen input");
        return 1;
    }

    Range *ranges = nullptr;
    size_t count = 0;
    size_t cap = 0;

    int s, e;
    uint32_t hex1, hex2;
    while (fscanf(fin, "%d %d #%x #%x", &s, &e, &hex1, &hex2) == 4) {
        if (e < s) continue;
        if (count == cap) {
            cap = cap ? cap * 2 : 16;
            Range *tmp = realloc(ranges, cap * sizeof(Range));
            if (!tmp) {
                free(ranges);
                fclose(fin);
                return 1;
            }
            ranges = tmp;
        }
        ranges[count++] = (Range){s, e, hex_to_oklch(hex1), hex_to_oklch(hex2)};
    }
    fclose(fin);

    if (count == 0) {
        free(ranges);
        return 1;
    }

    int total_width = 0;
    for (size_t i = 0; i < count; ++i) {
        total_width += (ranges[i].end - ranges[i].start + 1);
    }

    RGB *row = malloc((size_t)total_width * sizeof(RGB));
    if (!row) {
        free(ranges);
        return 1;
    }

    int x = 0;
    for (size_t i = 0; i < count; ++i) {
        int len = ranges[i].end - ranges[i].start + 1;
        for (int j = 0; j < len; ++j) {
            double t = (len > 1) ? ((double)j / (double)(len - 1)) : 0.0;
            Oklch interp = lerp_oklch(ranges[i].c1, ranges[i].c2, t);
            row[x++] = oklch_to_rgb(interp);
        }
    }

    FILE *fout = fopen(argv[2], "wb");
    if (!fout) {
        perror("fopen output");
        free(row);
        free(ranges);
        return 1;
    }

    constexpr int height = 11;
    fprintf(fout, "P6\n%d %d\n255\n", total_width, height);
    for (int y = 0; y < height; ++y) {
        fwrite(row, sizeof(RGB), (size_t)total_width, fout);
    }

    fclose(fout);
    free(row);
    free(ranges);
    return 0;
}
