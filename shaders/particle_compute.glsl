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

void main()
{
    uint index = gl_GlobalInvocationID.x;

    Particle particle = particles[index];

    if (time == 0) {
        particles[index].position = particle.init_position;
    }

    particle.velocity.x = a * particle.position.x + particle.position.y * particle.position.z;
    particle.velocity.y = b * particle.position.x + c * particle.position.y - particle.position.x * particle.position.z;
    particle.velocity.z = -particle.position.z - particle.position.x * particle.position.y;

    // update particle position (forward Euler method)
    // TODO: use RK4 instead or switch between FE and RK4
    particles[index].position += particle.velocity * delta_time * time_scale;
    particles[index].velocity = particle.velocity;
}