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
    InitWindow(1600, 1200, "Particle Simulation uwu");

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
            DrawFPS(10, 10);
            GuiSetStyle(DEFAULT, TEXT_SIZE, 30);
            GuiSetStyle(DEFAULT, TEXT_COLOR_NORMAL, 0xFF0000FF);

            GuiSlider(
                (Rectangle){1100, 10, 400, 20},  "Particles x1000", TextFormat("%.0f", num_instances_x1000), 
                &num_instances_x1000, 0, MAX_N_PARTICLES / 1024
            );
            GuiSlider(
                (Rectangle){1100, 60, 400, 20}, "Particle Scale", TextFormat("%.1f", particle_scale),
                &particle_scale, 0, MAX_PARTICLE_SCALE
            );
            GuiSlider(
                (Rectangle){1100, 110, 400, 20}, "Speed", TextFormat("%.2f", time_scale),
                &time_scale, 0, MAX_TIME_SCALE
            );
            GuiSlider(
                (Rectangle){1100, 160, 400, 20}, "a", TextFormat("%.2f", a),
                &a, -1, 1
            );
            GuiSlider(
                (Rectangle){1100, 210, 400, 20}, "b", TextFormat("%.2f", b),
                &b, -1, 1
            );
            GuiSlider(
                (Rectangle){1100, 260, 400, 20}, "c", TextFormat("%.2f", c),
                &c, -1, 1
            );

            if (GuiButton((Rectangle){ 450, 20, 300, 40 }, "Restart (Space)") || IsKeyPressed(KEY_SPACE)) {
                time = 0;
            }
            if (GuiButton((Rectangle){ 200, 20, 200, 40 }, "Reset")) {
                time = 0;
                time_scale = DEFAULT_TIME_SCALE;
                a = DEFAULT_A;
                b = DEFAULT_B;
                c = DEFAULT_C;
                particle_scale = DEFAULT_PARTICLE_SCALE;
                num_instances_x1000 = DEFAULT_NUM_INSTANCES_X1000;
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