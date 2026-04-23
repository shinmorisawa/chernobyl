#include "reactor.h"
#include "base.h"
#include "color.h"
#include "terminal.h"

extern u64 tab;

Reactor reactor = {0};

static f64 thermal_power = 0;
static f64 generator_output = 0;
static f64 orm = 0; // operational reactivity margin

void reactor_init(void) {
    f64 center = 15.5f;
    f64 radius = 15.0f;
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 32; x++) {
            Channel* c = &reactor.core[y][x];
            f64 dx = x - center;
            f64 dy = y - center;
            if (dx*dx + dy*dy >= radius*radius) {
                c->type = EMPTY;
                c->is_active = false;
                continue;
            }

            c->is_active = true;    

            if ((x % 2 == 0) && (y % 2 == 0)) {
                if ((x % 4 == 0) && (x % 4 == 0)) {
                    c->type = RC_AUTO;
                } else {
                    c->type = RC_MAN;
                }
            } else {
                c->type = FUEL;
            }

            c->flux = 5.9;
            c->fuel_temp = 280.0;
            c->coolant_temp = 270.0;
            if (c->type == RC_MAN || c->type == RC_AUTO) {
                c->rod_pos = 0.50;
                c->target_rod_pos = 0.50;
            } else {
                c->rod_pos = 0.0;
            }

            c->steam_quality = 0.5;
            c->xenon = 0.19;
            c->iodine = 0.5;
        }
    }
}

f64 get_neighbor_flux(int y, int x, f64 default_flux) {
    if (x < 0 || x > 31 || y < 0 || y > 31) return default_flux;
    if (!reactor.core[y][x].is_active) return default_flux;
    return reactor.core[y][x].flux;
}

void reactor_tick(f64 dt) {
    (void)generator_output;
    (void)orm;
    (void)thermal_power;

    f64 next_flux[32][32] = {0};

    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 32; x++) {
            Channel* c = &reactor.core[y][x];
            if (!c->is_active) continue;

            f64 rod_speed = 0.03;
            if (c->target_rod_pos > 1.0) c->target_rod_pos = 1.0;
            if (c->target_rod_pos < 0.0)   c->target_rod_pos = 0.0;
            if (c->rod_pos != c->target_rod_pos) {
                f64 delta = rod_speed * dt;

                if (c->rod_pos < c->target_rod_pos) {
                    c->rod_pos += delta;
                    if (c->rod_pos > c->target_rod_pos) c->rod_pos = c->target_rod_pos;
                } else {
                    c->rod_pos -= delta;
                    if (c->rod_pos < c->target_rod_pos) c->rod_pos = c->target_rod_pos;
                }
            }

            if (c->steam_quality < 0.0) c->steam_quality = 0.0;
            if (c->steam_quality > 1.0) c->steam_quality = 1.0;

            f64 reactivity = (c->rod_pos * 0.02) + (c->steam_quality * 0.015) - (c->xenon * 0.06) - (c->flux * 0.001);
            f64 d = 0.05;

            f64 f_left  = get_neighbor_flux(y, x - 1, c->flux);
            f64 f_right = get_neighbor_flux(y, x + 1, c->flux);
            f64 f_up    = get_neighbor_flux(y - 1, x, c->flux);
            f64 f_down  = get_neighbor_flux(y + 1, x, c->flux);
            
            f64 flux_delta = (reactivity * c->flux * dt);
            f64 diffusion = d * (f_left + f_right + f_up + f_down - (4 * c->flux));
            if (x == 16 && y == 16) {
                printf("flux:%f delta:%f diff:%f dt:%f\n", c->flux, flux_delta, diffusion, dt);
            }

            next_flux[y][x] = c->flux + flux_delta + diffusion;
        }
    }

    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 32; x++) {
            Channel* c = &reactor.core[y][x];
            if (!c->is_active) continue;

            c->flux = next_flux[y][x];
            if (c->flux < 0) c->flux = 0;

            c->fuel_temp += c->flux * 5.0 * dt;
            c->fuel_temp -= (c->fuel_temp - c->coolant_temp) * 0.1 * dt;
            c->steam_quality += (c->fuel_temp - 280.0) * 0.0001 * dt;

            f64 lambda_i = 0.02;
            f64 lambda_xe = 0.01;
            f64 sigma_xe = 0.05;

            f64 dI = (c->flux * 0.01) - (lambda_i * c->iodine);
            c->iodine += dI * dt;

            f64 dXe = (lambda_i * c->iodine) - (lambda_xe * c->xenon) - (sigma_xe * c->flux * c->xenon);
            c->xenon += dXe * dt;

            if (c->xenon < 0) c->xenon = 0;
        }
    }

    Channel* c = &reactor.core[16][16];
    printf("rod:%f xe:%f steam:%f flux:%f react:%f\n",
           c->rod_pos,
           c->xenon,
           c->steam_quality,
           c->flux,
           (c->rod_pos * 0.02) + (c->steam_quality * 0.015) - (c->xenon * 0.06) - (c->flux * 0.001)
           );
}

void reactor_az5(void) {
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 32; x++) {
            Channel* c = &reactor.core[y][x];
            if (c->type == RC_MAN || c->type == RC_AUTO || c->type == RC_EMER) {
                c->target_rod_pos = 0.0;
                c->type = RC_EMER;
            }
        }
    }
}

f64 reactor_flux(void) {
    f64 sum = 0;
    int count = 0;
    for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 32; x++) {
            if (reactor.core[y][x].type == EMPTY) continue;
            sum += reactor.core[y][x].flux;
            count++;
        }
    }

    if (count == 0) return 0;
    return sum / count;
}

void reactor_render(void) {
    if (tab == 0) {
        for (int y = 0; y < 32; y++) {
            for (int x = 0; x < 32; x++) {
                if (reactor.core[y][x].type == EMPTY || reactor.core[y][x].type == FUEL) {
                    printf("    ");
                    continue;
                }

                char c;
                switch (reactor.core[y][x].type) {
                    case EMPTY:
                        c = 'N';
                        break;
                    case FUEL:
                        c = 'F';
                        break;
                    case RC_AUTO:
                        c = 'A';
                        break;
                    case RC_MAN:
                        c = 'M';
                        break;
                    case RC_EMER:
                        c = 'Z';
                        break;
                    case COOLANT:
                        c = 'C';
                        break;
                    default:
                        c = '?';
                        break;
                }

                f64 normalized = clamp(reactor.core[y][x].flux / 12.0, 0.0, 1.0);
                
                ColorOKLCH low = {.l = 0.4, .c = 0.1, .h = 0.7};
                ColorOKLCH high = {.l = 0.8, .c = 0.2, .h = 0.0};

                ColorOKLCH lerped = color_oklch_lerp(low, high, normalized);
                ColorRGB rgb = color_oklch_to_rgb(lerped);
                rgb = linear_to_srgb(rgb);

                int r = clamp((int)(rgb.r * 255), 0, 255);
                int g = clamp((int)(rgb.g * 255), 0, 255);
                int b = clamp((int)(rgb.b * 255), 0, 255);

                printf("\033[48;2;%d;%d;%dm%3.0f%c\033[0m", r, g, b, (1.0 - reactor.core[y][x].rod_pos) * 100.0, c);
            }
            printf("\n");
        }
    }
}
