#version 430

struct Particle {
    vec4 position;
    vec4 velocity;
    vec4 init_position;
};

layout(location = 0) in vec3 vertex_position;
layout(location = 0) uniform mat4 proj_matrix;
layout(location = 1) uniform mat4 view_matrix;
layout(location = 2) uniform float scale;

layout(std430, binding = 0) buffer Particles {
    Particle particles[];
};

out vec4 frag_color;

void main()
{
    vec3 vel = particles[gl_InstanceID].velocity.xyz;
    vec3 pos = particles[gl_InstanceID].position.xyz;

    frag_color.rgb = abs(normalize(vel)) + 0.2;
    frag_color.a = 1.0;

    vec3 vertex_view = vertex_position * scale * 0.005;
    vertex_view += (view_matrix * vec4(pos, 1)).xyz;

    gl_Position = proj_matrix * vec4(vertex_view, 1);
}