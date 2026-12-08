#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

uniform sampler2D texture0;
uniform float u_time;
uniform float u_intensity;
uniform vec2 u_resolution;

out vec4 finalColor;

void main() {
    vec2 uv = fragTexCoord;
    float aspect = u_resolution.x / max(u_resolution.y, 1.0);
    float wave = sin(uv.y * 42.0 + u_time * 7.5)
               + 0.45 * sin(uv.y * 91.0 - u_time * 5.2);
    float envelope = smoothstep(0.02, 0.22, uv.y) * (1.0 - smoothstep(0.78, 0.98, uv.y));
    uv.x += wave * 0.0033 * u_intensity * envelope / max(aspect, 0.25);
    uv.y += cos(uv.x * 34.0 + u_time * 4.0) * 0.0010 * u_intensity * envelope;
    uv = clamp(uv, vec2(0.001), vec2(0.999));

    vec4 scene = texture(texture0, uv) * fragColor;
    float pulse = 0.5 + 0.5 * sin(u_time * 2.4 + uv.y * 12.0);
    float heat = clamp(u_intensity * (0.45 + 0.35 * pulse), 0.0, 1.0);
    vec3 crimson = vec3(0.55, 0.035, 0.025);
    scene.rgb = mix(scene.rgb, scene.rgb + crimson * (0.42 + 0.38 * heat), heat * 0.58);
    finalColor = scene;
}
