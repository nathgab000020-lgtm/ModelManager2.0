#version 330 core
out vec4 FragColor;
in vec3 color;

uniform vec3 uColor;
uniform bool useUniformColor;

void main()
{
    if (useUniformColor) {
        FragColor = vec4(uColor, 1.0);
    } else {
        FragColor = vec4(color, 1.0);
    }
}
