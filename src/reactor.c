#include "reactor.h"
#include "base.h"
#include <stdio.h>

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

            c->flux = 1.0;
            c->fuel_temp = 280.0;
            c->coolant_temp = 270.0;
            if (c->type == RC_MAN || c->type == RC_AUTO) {
                c->rod_pos = 0.45;
            } else {
                c->rod_pos = 0.0;
            }

            c->steam_quality = 0.04;
            c->xenon = 0.01;
            c->iodine = 0.01;
        }
    }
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

            f64 reactivity = (c->rod_pos * 0.02) + (c->steam_quality * 0.015) - (c->xenon * 0.05);
            f64 d = 0.05;

            f64 f_left = (x > 0) ? reactor.core[y][x-1].flux : c->flux;
            f64 f_right = (x < 31) ? reactor.core[y][x+1].flux : c->flux;
            f64 f_up = (y > 0) ? reactor.core[y-1][x].flux : c->flux;
            f64 f_down = (y < 31) ? reactor.core[y+1][x].flux : c->flux;
            
            f64 flux_delta = (reactivity * c->flux * dt);
            f64 diffusion = d * (f_left + f_right + f_up + f_down - (4 * c->flux));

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

            f64 dI = (c->flux * 0.03) - (lambda_i * c->iodine);
            c->iodine += dI * dt;

            f64 dXe = (lambda_i * c->iodine) - (lambda_xe * c->xenon) - (sigma_xe * c->flux * c->xenon);
            c->xenon += dXe * dt;

            if (c->xenon < 0) c->xenon = 0;
        }
    }
}

void reactor_render(void) {
    if (tab == 0) {
        for (int y = 0; y < 32; y++) {
            for (int x = 0; x < 32; x++) {
                if (reactor.core[y][x].type == EMPTY || reactor.core[y][x].type == FUEL) {
                    printf("   ");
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
                }

                printf("%.2f%c ", reactor.core[y][x].fuel_temp, c);
            }
            printf("\n");
        }
    }
}
