#version 330

in vec3 fragPosition;
in vec2 fragTexCoord;
in vec3 fragNormal;
in vec4 fragColor;

uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 u_sunDirection;
uniform vec3 u_cameraPosition;
uniform vec3 u_fogColor;
uniform float u_fogDensity;

out vec4 finalColor;

void main() {
    vec4 base = texture(texture0, fragTexCoord) * colDiffuse * fragColor;
    vec3 normal = normalize(fragNormal);
    vec3 lightDirection = normalize(u_sunDirection);
    vec3 viewDirection = normalize(u_cameraPosition - fragPosition);
    vec3 halfDirection = normalize(lightDirection + viewDirection);

    float diffuse = max(dot(normal, lightDirection), 0.0);
    float specular = pow(max(dot(normal, halfDirection), 0.0), 30.0) * 0.16;
    vec3 lit = base.rgb * (0.43 + diffuse * 0.68) + vec3(specular);

    float distanceToCamera = length(u_cameraPosition - fragPosition);
    float fog = 1.0 - exp(-u_fogDensity * u_fogDensity * distanceToCamera * distanceToCamera);
    lit = mix(lit, u_fogColor, clamp(fog, 0.0, 0.72));
    finalColor = vec4(lit, base.a);
}
