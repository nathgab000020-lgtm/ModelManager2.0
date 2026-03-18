#version 330 core
out vec4 FragColor;

uniform int meshID;

void main()
{
    // Encode ID as RGB components
    float r = float((meshID + 1) & 0xFF) / 255.0;
    float g = float(((meshID + 1) >> 8) & 0xFF) / 255.0;
    float b = float(((meshID + 1) >> 16) & 0xFF) / 255.0;
    FragColor = vec4(r, g, b, 1.0);
}
