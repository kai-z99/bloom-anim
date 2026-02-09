#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <math.h>
#include <string.h>

// --- Config ---
#define WIDTH 80
#define HEIGHT 40
#define GROUND_Y 35
#define PI 3.1415926535

// --- Colors ---
#define RESET "\x1b[0m"
#define GREEN "\x1b[32m"
#define BRIGHT_GREEN "\x1b[92m"
#define BROWN "\x1b[38;5;94m"
#define RED "\x1b[91m"
#define YELLOW "\x1b[93m"
#define PINK "\x1b[95m"
#define MAGENTA "\x1b[35m"
#define CYAN "\x1b[96m"
#define WHITE "\x1b[97m"

const char* PETAL_COLORS[] = {RED, YELLOW, PINK, MAGENTA, CYAN, WHITE};
const int NUM_PETAL_COLORS = 6;

// --- Canvas ---
typedef struct {
    char ch;
    const char* color;
    int layer; // 0=bg, 1=stem, 2=leaves, 3=petals
} Pixel;

Pixel canvas[HEIGHT][WIDTH];

// --- DNA ---
struct DNA {
    int stem_height;
    double stem_curve_freq; // How wavy
    double stem_curve_amp;  // How wide the wave
    int petal_count;        // 3 to 8
    double petal_sharpness; // Round vs Pointy
    int bloom_radius;       // Size
    const char* petal_color;
    const char* center_color;
    char petal_char;        // Fill character
} dna;

void init_canvas() {
    for(int y=0; y<HEIGHT; y++) {
        for(int x=0; x<WIDTH; x++) {
            canvas[y][x].ch = ' ';
            canvas[y][x].color = RESET;
            canvas[y][x].layer = 0;
        }
    }
    // Ground
    for(int x=0; x<WIDTH; x++) {
        canvas[GROUND_Y][x].ch = '_';
        canvas[GROUND_Y][x].color = BROWN;
        canvas[GROUND_Y][x].layer = 0;
    }
}

void plot(int x, int y, char ch, const char* color, int layer) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
    if (layer >= canvas[y][x].layer) {
        canvas[y][x].ch = ch;
        canvas[y][x].color = color;
        canvas[y][x].layer = layer;
    }
}

void render() {
    printf("\x1b[H"); // Home
    for(int y=0; y<HEIGHT; y++) {
        for(int x=0; x<WIDTH; x++) {
            if (canvas[y][x].ch == ' ') {
                putchar(' ');
            } else {
                printf("%s%c%s", canvas[y][x].color, canvas[y][x].ch, RESET);
            }
        }
        putchar('\n');
    }
}

void generate_dna(unsigned int seed) {
    srand(seed);
    dna.stem_height = 10 + rand() % 10; // 10-20
    dna.stem_curve_freq = 0.1 + (rand() % 20) / 100.0;
    dna.stem_curve_amp = 1.0 + (rand() % 30) / 10.0;
    
    dna.petal_count = 3 + rand() % 6; // 3-8 petals
    dna.petal_sharpness = 0.5 + (rand() % 20) / 10.0; // Shape factor
    dna.bloom_radius = 4 + rand() % 4; // 4-7
    
    dna.petal_color = PETAL_COLORS[rand() % NUM_PETAL_COLORS];
    dna.center_color = (rand() % 2 == 0) ? YELLOW : WHITE;
    
    char chars[] = {'@', '%', '#', '&', '*', 'o'};
    dna.petal_char = chars[rand() % 6];
}

// Draw the bloom at (cx, cy) with current progress (0.0 to 1.0)
void draw_bloom(int cx, int cy, double progress) {
    double current_radius = dna.bloom_radius * progress;
    if (current_radius < 0.5) return;

    // Scan a box around the center
    int box = (int)current_radius + 2;
    
    for (int dy = -box; dy <= box; dy++) {
        for (int dx = -box * 2; dx <= box * 2; dx++) {
            // Correct aspect ratio for terminal char (approx 2x tall as wide)
            double x = dx * 0.5; 
            double y = dy;
            
            double r = sqrt(x*x + y*y);
            double theta = atan2(y, x);
            
            // Polar equation for flower: r = R + A * cos(k * theta)
            // But we want the limit shape.
            // Shape defined by: r_max(theta) = size * (1 + SHARPNESS * cos(PETALS * theta)) / (1+SHARPNESS)
            
            // Simpler "Rose" curve influence
            // We check if current point (r, theta) is inside the petal shape
            
            double petal_influence = cos(dna.petal_count * theta);
            // Normalize influence to 0..1 roughly? No, let's modulate max radius
            
            // r_limit varies with angle
            // shape function: 0.5 to 1.0 variation usually
            double shape_factor = 1.0 - dna.petal_sharpness * fabs(sin(dna.petal_count * theta * 0.5));
            // try: r < size * (1 + sin(k*theta)) 
            
            // Let's use a "blobby" flower formula
            double r_boundary = current_radius * (0.8 + 0.4 * cos(dna.petal_count * theta));
            
            if (r < r_boundary) {
                // Determine character/shading based on distance from center
                char texture = dna.petal_char;
                int layer = 3;
                
                // Center
                if (r < current_radius * 0.25) {
                    plot(cx + dx, cy + dy, ':', dna.center_color, 4);
                } else if (r < current_radius * 0.35) {
                    plot(cx + dx, cy + dy, 'O', dna.center_color, 4);
                } else {
                    // Petal Body
                    // Edge shading?
                    if (r > r_boundary * 0.85) texture = '.';
                    plot(cx + dx, cy + dy, texture, dna.petal_color, 3);
                }
            }
        }
    }
}

int main(int argc, char* argv[]) {
    unsigned int seed = (argc > 1) ? atoi(argv[1]) : time(NULL);
    generate_dna(seed);

    printf("\x1b[2J\x1b[?25l"); // Clear + Hide Cursor

    // --- Animation Loop ---
    
    // 1. Grow Stem
    int stem_x_points[HEIGHT];
    int start_x = WIDTH / 2;
    
    for (int h = 0; h < dna.stem_height; h++) {
        int y = GROUND_Y - 1 - h;
        
        // Wavy logic
        double wave = sin(h * dna.stem_curve_freq) * dna.stem_curve_amp;
        int x = start_x + (int)wave;
        stem_x_points[h] = x; // Store for later reference (leaves/bloom)

        init_canvas();
        
        // Redraw full stem up to h
        for (int i=0; i<=h; i++) {
            int sy = GROUND_Y - 1 - i;
            int sx = stem_x_points[i];
            plot(sx, sy, '|', GREEN, 1);
            
            // Leaves
            if (i > 2 && i % 4 == 0) {
                if (i % 8 == 0) {
                    plot(sx+1, sy, '\\', BRIGHT_GREEN, 2);
                    plot(sx+2, sy-1, '_', BRIGHT_GREEN, 2);
                } else {
                    plot(sx-1, sy, '/', BRIGHT_GREEN, 2);
                    plot(sx-2, sy-1, '_', BRIGHT_GREEN, 2);
                }
            }
        }
        
        render();
        usleep(80000);
    }

    // 2. Bloom
    int bloom_cx = stem_x_points[dna.stem_height - 1];
    int bloom_cy = GROUND_Y - dna.stem_height;

    for (int step = 0; step <= 20; step++) {
        init_canvas();
        
        // Re-draw Stem (Static now)
        for (int i=0; i<dna.stem_height; i++) {
            int sy = GROUND_Y - 1 - i;
            int sx = stem_x_points[i];
            plot(sx, sy, '|', GREEN, 1);
             if (i > 2 && i % 4 == 0) {
                if (i % 8 == 0) {
                    plot(sx+1, sy, '\\', BRIGHT_GREEN, 2);
                    plot(sx+2, sy-1, '_', BRIGHT_GREEN, 2);
                } else {
                    plot(sx-1, sy, '/', BRIGHT_GREEN, 2);
                    plot(sx-2, sy-1, '_', BRIGHT_GREEN, 2);
                }
            }
        }

        // Draw Expanding Bloom
        draw_bloom(bloom_cx, bloom_cy, step / 20.0);
        
        render();
        usleep(50000);
    }

    printf("\n\x1b[?25h"); // Show Cursor
    return 0;
}
