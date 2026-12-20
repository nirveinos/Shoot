
#version 330

in vec2 fragTexCoord;
out vec4 finalColor;

uniform sampler2D texture0;

void main()
{
    vec4 color = texture(texture0, fragTexCoord);

    vec2 centre = fragTexCoord - vec2(0.6, 0.5);
    centre.x *= 800.0 / 450.0;
    float distanceFromCentre = length(centre);

    float light = 1.0 - smoothstep(0.25, 0.45, distanceFromCentre);

    float brightness = mix(0.02, 1.3, light);
    vec3 tint = vec3(1.0, 0.7, 0.6);
    finalColor = vec4(color.rgb * brightness * tint, color.a);
}