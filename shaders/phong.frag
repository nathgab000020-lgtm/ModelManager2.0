#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in vec4 vColor;

struct Material {
    sampler2D diffuse;
    sampler2D specular;
    float shininess;
    bool hasDiffuse;
}; 

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

uniform vec3 viewPos;
uniform DirLight dirLight;
uniform Material material;
uniform bool useTextures;
uniform bool useVertexColors; // New: Toggle for vertex colors
uniform vec3 selectionTint; // New: Selection tint color

// Function prototypes
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir);

void main()
{    
    // Properties
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    
    // Directional lighting
    vec3 result = CalcDirLight(dirLight, norm, viewDir);    
    
    // Apply selection tint
    if (selectionTint != vec3(0.0)) {
        result = mix(result, selectionTint, 0.3); // 30% tint
    }
    
    FragColor = vec4(result, 1.0);
}

// Calculates the color when using a directional light.
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(-light.direction);
    // Diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // Specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    
    // Default white color if no material or vertex colors
    vec3 diffuseColor = vec3(1.0, 1.0, 1.0); 
    
    // Only use vertex colors if explicitly enabled and they exist
    if (useVertexColors && length(vColor.rgb) > 0.001) {
        diffuseColor = vColor.rgb;
    }

    if(useTextures && material.hasDiffuse) {
        vec3 textureColor = vec3(texture(material.diffuse, TexCoords));
        if (useVertexColors && length(vColor.rgb) > 0.001) {
            diffuseColor *= textureColor; // Combine if both enabled
        } else {
            diffuseColor = textureColor;
        }
    }

    // Combine results
    vec3 ambient = light.ambient * diffuseColor;
    vec3 diffuse = light.diffuse * diff * diffuseColor;
    vec3 specular = light.specular * spec * 0.5; // Simplified specular
    return (ambient + diffuse + specular);
}
