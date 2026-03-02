#include <limits.h>

#include <raylib.h>
#include <rlgl.h>

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#define MAX_N_PARTICLES 1000*1024
#define DEFAULT_TIME_SCALE 1.0f
#define DEFAULT_A 0.5f
#define DEFAULT_B 0.25f
#define DEFAULT_C -0.25f
#define DEFAULT_PARTICLE_SCALE 1.0f
#define DEFAULT_NUM_INSTANCES_X1000 100
#define WORK_GROUP_SIZE 256
#define MAX_PARTICLE_SCALE 5
#define MAX_TIME_SCALE 2
#define WINDOW_WIDTH 1600 
#define WINDOW_HEIGHT 1200
#define MAX_TEXT_SIZE 40

typedef struct {
    Vector4 position;
    Vector4 velocity;
    Vector4 init_position;
} Particle;

float get_random_float(float min, float max)
{
    return min + (max - min) * (float)GetRandomValue(0, INT_MAX) / INT_MAX;
}

void init_particles(Particle *particles, size_t n)
{
    for (size_t i = 0; i < n; ++i) {
        Particle *p = &particles[i];

        p->position = (Vector4){
            get_random_float(-1.0, 1.0),
            get_random_float(-1.0, 1.0),
            get_random_float(-1.0, 1.0),
            0
        };
        p->init_position = p->position;
        p->velocity = (Vector4){0.0, 0.0, 0.0, 0.0};
    }
}

int main(void)
{
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Particle Simulation uwu");

    char *particle_compute_code = LoadFileText("shaders/particle_compute.glsl");
    int particle_compute_shader = rlCompileShader(particle_compute_code, RL_COMPUTE_SHADER);
    int particle_compute_program = rlLoadComputeShaderProgram(particle_compute_shader);
    UnloadFileText(particle_compute_code);

    Shader particle_shader = LoadShader("shaders/particle_vertex.glsl", "shaders/particle_fragment.glsl");

    Particle *particles = (Particle*)malloc(sizeof(Particle) * MAX_N_PARTICLES);
    init_particles(particles, MAX_N_PARTICLES);

    int particles_buffer = rlLoadShaderBuffer(sizeof(Particle) * MAX_N_PARTICLES, particles, RL_DYNAMIC_COPY);

    int particles_vao = rlLoadVertexArray();
    rlEnableVertexArray(particles_vao);

    Vector3 vertices[] = {
        { -0.86, -0.5, 0.0 },
        { 0.86, -0.5, 0.0 },
        { 0.0f,  1.0f, 0.0f }
    };

    rlEnableVertexAttribute(0);
    int vertex_buffer = rlLoadVertexBuffer(vertices, sizeof(vertices), false);
    rlSetVertexAttribute(0, 3, RL_FLOAT, false, 0, 0);
    rlDisableVertexArray();

    float time = 0;
    float time_scale = DEFAULT_TIME_SCALE;
    float a = DEFAULT_A;
    float b = DEFAULT_B;
    float c = DEFAULT_C;
    float particle_scale = DEFAULT_PARTICLE_SCALE;
    float num_instances_x1000 = DEFAULT_NUM_INSTANCES_X1000;

    bool show_gui = true;

    Camera camera = { { 2, 2, 2 }, { 0, 0, 0 }, { 0, 1, 0 }, 35.0, CAMERA_PERSPECTIVE };

    while (!WindowShouldClose()) {
        float delta_time = GetFrameTime();
        if(IsKeyDown(KEY_LEFT_SHIFT)) UpdateCamera(&camera, CAMERA_THIRD_PERSON);

        // compute shader
        rlEnableShader(particle_compute_program);
            rlSetUniform(0, &time, RL_SHADER_UNIFORM_FLOAT, 1);
            rlSetUniform(1, &delta_time, RL_SHADER_UNIFORM_FLOAT, 1);
            rlSetUniform(2, &time_scale, RL_SHADER_UNIFORM_FLOAT, 1);
            rlSetUniform(3, &a, RL_SHADER_UNIFORM_FLOAT, 1);
            rlSetUniform(4, &b, RL_SHADER_UNIFORM_FLOAT, 1);
            rlSetUniform(5, &c, RL_SHADER_UNIFORM_FLOAT, 1);

            rlBindShaderBuffer(particles_buffer, 0);

            rlComputeShaderDispatch(MAX_N_PARTICLES / 256, 1, 1);
        rlDisableShader();

        BeginDrawing();
            ClearBackground(BLACK);
            BeginMode3D(camera);

            // draw particles
            rlEnableShader(particle_shader.id);
                Matrix projection = rlGetMatrixProjection();
                Matrix view = GetCameraMatrix(camera);

                SetShaderValueMatrix(particle_shader, 0, projection);
                SetShaderValueMatrix(particle_shader, 1, view);
                SetShaderValue(particle_shader, 2, &particle_scale, RL_SHADER_UNIFORM_FLOAT);

                rlBindShaderBuffer(particles_buffer, 0);

                rlEnableVertexArray(particles_vao);
                rlDrawVertexArrayInstanced(0, 3, num_instances_x1000 * 1000);
                rlDisableVertexArray();
            rlDisableShader();

            EndMode3D();

            time += delta_time;

            // GUI
            DrawFPS(0, 0);
            int text_size = 3 * WINDOW_WIDTH / 160;
            text_size = text_size < MAX_TEXT_SIZE ? text_size : MAX_TEXT_SIZE;
            GuiSetStyle(DEFAULT, TEXT_SIZE, text_size);
            GuiSetStyle(DEFAULT, TEXT_COLOR_NORMAL, 0xFF0000FF);

            const int slider_x = 5 * WINDOW_WIDTH / 8;
            const int slider_y_init = WINDOW_HEIGHT / 120;
            const int slider_delta_y = WINDOW_HEIGHT / 24;
            const int slider_width = WINDOW_WIDTH / 4;
            const int slider_hight = WINDOW_HEIGHT / 60;

            if (IsKeyPressed(KEY_TAB)) show_gui = !show_gui;

            if (show_gui) {
                GuiSlider(
                    (Rectangle){slider_x, slider_y_init, slider_width, slider_hight}, 
                    "Particles x1000", TextFormat("%.0f", num_instances_x1000), 
                    &num_instances_x1000, 0, MAX_N_PARTICLES / 1024
                );
                GuiSlider(
                    (Rectangle){slider_x, slider_y_init + slider_delta_y, slider_width, slider_hight},
                    "Particle Scale", TextFormat("%.1f", particle_scale),
                    &particle_scale, 0, MAX_PARTICLE_SCALE
                );
                GuiSlider(
                    (Rectangle){slider_x, slider_y_init + 2*slider_delta_y, slider_width, slider_hight}, 
                    "Speed", TextFormat("%.2f", time_scale),
                    &time_scale, 0, MAX_TIME_SCALE
                );
                GuiSlider(
                    (Rectangle){slider_x, slider_y_init + 3*slider_delta_y, slider_width, slider_hight}, 
                    "a", TextFormat("%.2f", a),
                    &a, -1, 1
                );
                GuiSlider(
                    (Rectangle){slider_x, slider_y_init + 4*slider_delta_y, slider_width, slider_hight}, 
                    "b", TextFormat("%.2f", b),
                    &b, -1, 1
                );
                GuiSlider(
                    (Rectangle){slider_x, slider_y_init + 5*slider_delta_y, slider_width, slider_hight}, 
                    "c", TextFormat("%.2f", c),
                    &c, -1, 1
                );

                if (GuiButton((Rectangle){WINDOW_WIDTH / 4, WINDOW_HEIGHT / 60, 3 * WINDOW_WIDTH / 16, WINDOW_HEIGHT / 30}, 
                    "Restart (Space)") || IsKeyPressed(KEY_SPACE)) {
                    time = 0;
                }
                if (GuiButton((Rectangle){WINDOW_WIDTH / 16, WINDOW_HEIGHT / 60, WINDOW_WIDTH / 8, WINDOW_HEIGHT / 30}, 
                    "Reset")) {
                    time = 0;
                    time_scale = DEFAULT_TIME_SCALE;
                    a = DEFAULT_A;
                    b = DEFAULT_B;
                    c = DEFAULT_C;
                    particle_scale = DEFAULT_PARTICLE_SCALE;
                    num_instances_x1000 = DEFAULT_NUM_INSTANCES_X1000;
                }
            }

        EndDrawing();
    }

    free(particles);
    rlUnloadShaderBuffer(particles_buffer);
    UnloadShader(particle_shader);
    rlUnloadVertexArray(particles_vao);
    rlUnloadVertexBuffer(vertex_buffer);

    CloseWindow();
    return 0;
}