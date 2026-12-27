#version 330 core

in vec3 normal;
out vec4 FragColor;
uniform vec4 colour;

void main() {
    vec3 L = normalize(vec3(1.0, 1.0, 0.0));
    float diffuse;

    if (length(normal) < 0.001) {
        diffuse = 0.7; // Adjust this between 0.0 and 1.0 to make it brighter or dimmer
    } else {
        vec3 N = normalize(normal);
        diffuse = max(dot(N, L), 0.0);
    }

    FragColor = min(0.3 * colour + 0.7 * diffuse * colour, vec4(1.0));
    FragColor.a = colour.a;
}