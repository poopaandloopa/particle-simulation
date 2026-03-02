#version 430

struct Particle {
    vec4 position;
    vec4 velocity;
    vec4 init_position;
};

layout(local_size_x = 256, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 0) buffer Particles {
    Particle particles[];
};

layout(location = 0) uniform float time;
layout(location = 1) uniform float delta_time;
layout(location = 2) uniform float time_scale;

layout(location = 3) uniform float a;
layout(location = 4) uniform float b;
layout(location = 5) uniform float c;

vec4 compute_velocity(vec4 pos)
{
    vec4 v = {0, 0, 0, 0};
    v.x = a * pos.x + pos.y * pos.z;
    v.y = b * pos.x + c * pos.y - pos.x * pos.z;
    v.z = -pos.z - pos.x * pos.y;
    return v;
}

void main()
{
    uint index = gl_GlobalInvocationID.x;

    Particle particle = particles[index];

    if (time == 0.0) {
        particle.position = particle.init_position;
    }

    vec4 k1 = compute_velocity(particle.position);
    vec4 k2 = compute_velocity(particle.position + k1 * delta_time * time_scale / 2);
    vec4 k3 = compute_velocity(particle.position + k2 * delta_time * time_scale / 2);
    vec4 k4 = compute_velocity(particle.position + k3 * delta_time * time_scale);

    particle.position += delta_time * time_scale * (k1 + 2*k2 + 2*k3 + k4) / 6.0f;
    particle.velocity = k1;
    particles[index] = particle;
}