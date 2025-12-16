#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "vec3.h"

#define WIDTH  800
#define HEIGHT 600


typedef struct {
        uint8_t r, g, b;
} Pixel;

Pixel image[HEIGHT][WIDTH];

typedef struct {
        Vec3 origin;
        Vec3 direction;
} Ray;

typedef struct {
        int start_y;
        int end_y;
} ThreadData;


double sdf_sphere(Vec3, double);
double sdf_scene(Vec3);
void fold_sphere(Vec3 *, double *, Vec3, double);
Vec3 estimate_normal(Vec3);
Vec3 trace_ray(Ray);
void *render_section(void *);


double sdf_sphere(Vec3 p, double radius) {
    return v_length(p) - radius;
}

void fold_sphere(Vec3 *p, double *scale, Vec3 center, double r) {
    Vec3 p_centered = v_sub(*p, center);
    double d2       = v_length_sq(p_centered);

    if (d2 < r * r && d2 > 1e-6) {
        double k = (r * r) / d2;
        *p       = v_add(center, v_mul(p_centered, k));
        *scale *= k;
    }
}

double sdf_scene(Vec3 p) {
    double d1 = sdf_sphere(v_sub(p, vec3(-1, 0, 0)), 1.0);
    double d2 = sdf_sphere(v_sub(p, vec3(1, 0, 0)), 1.0);
    return fmin(d1, d2); // union
}

Vec3 estimate_normal(Vec3 p) {
    const double h = 0.001;
    double grad_x =
        sdf_scene(vec3(p.x + h, p.y, p.z)) - sdf_scene(vec3(p.x - h, p.y, p.z));
    double grad_y =
        sdf_scene(vec3(p.x, p.y + h, p.z)) - sdf_scene(vec3(p.x, p.y - h, p.z));
    double grad_z =
        sdf_scene(vec3(p.x, p.y, p.z + h)) - sdf_scene(vec3(p.x, p.y, p.z - h));

    return v_normalize(vec3(grad_x, grad_y, grad_z));
}

Vec3 trace_ray(Ray ray) {
    double t              = 0.0; // 光が進んだ総距離
    const int MAX_STEPS   = 1000;
    const double MAX_DIST = 100.0;
    const double EPSILON  = 0.001;

    for (int i = 0; i < MAX_STEPS; ++i) {
        // 現在地
        Vec3 p   = v_add(ray.origin, v_mul(ray.direction, t));

        double d = sdf_scene(p);

        if (d < EPSILON) {
            Vec3 n           = estimate_normal(p);
            Vec3 light_dir   = v_normalize(vec3(0.5, 1.0, 1.0));

            double diff      = fmax(v_dot(n, light_dir), 0.0);
            double ambient   = 0.1;

            double intensity = fmin(1.0, diff + ambient);
            return vec3(intensity * 0.8, intensity * 0.8, intensity);
        }
        if (t > MAX_DIST) break;

        t += d;
    }

    return vec3(0.0, 0.0, 0.0);
}

void *render_section(void *arg) {
    ThreadData *data = (ThreadData *)arg;
    Vec3 camera_pos  = vec3(0.0, 0.0, 4.0);

    for (int y = data->start_y; y < data->end_y; ++y) {
        for (int x = 0; x < WIDTH; ++x) {
            double aspect = (double)WIDTH / HEIGHT;
            double u      = ((double)x / WIDTH * 2.0 - 1.0) * aspect;
            double v      = (double)y / HEIGHT * 2.0 - 1.0;

            Vec3 ray_dir  = v_normalize(vec3(u, v, -1.0));
            Ray ray       = {camera_pos, ray_dir};
            Vec3 colour   = trace_ray(ray);

            image[y][x].r = (uint8_t)(colour.x * 255.0);
            image[y][x].g = (uint8_t)(colour.y * 255.0);
            image[y][x].b = (uint8_t)(colour.z * 255.0);
        }
    }
    return NULL;
}

int main(int argc, char **argv) {
    const int NUM_THREADS = 16;
    pthread_t threads[NUM_THREADS];
    ThreadData thread_data[NUM_THREADS];

    int rows_per_thread = HEIGHT / NUM_THREADS;

    printf("Rendering with %d threads...\n", NUM_THREADS);

    for (int i = 0; i < NUM_THREADS; ++i) {
        thread_data[i].start_y = i * rows_per_thread;
        thread_data[i].end_y =
            (i == NUM_THREADS - 1) ? HEIGHT : (i + 1) * rows_per_thread;

        if (pthread_create(&threads[i], NULL, render_section, &thread_data[i])
            != 0) {
            perror("Failed to create thread");
            return 1;
        }
    }
    for (int i = 0; i < NUM_THREADS; ++i) pthread_join(threads[i], NULL);

    puts("Saving image...");
    FILE *fp = fopen("output.ppm", "w");
    fprintf(fp, "P3\n%d %d\n255\n", WIDTH, HEIGHT);
    for (int y = 0; y < HEIGHT; ++y)
        for (int x = 0; x < WIDTH; ++x)
            fprintf(
                fp,
                "%d %d %d\n",
                image[y][x].r,
                image[y][x].g,
                image[y][x].b
            );
    fclose(fp);

    puts("Done. Saved to output.ppm");
    return 0;
}
