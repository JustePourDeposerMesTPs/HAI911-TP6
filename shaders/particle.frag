#version 430

out vec4 fragColor;

// Input du geometry shader
in vec2 UV;

uniform vec4 color = vec4(1.0, 1.0, 1.0, 1.0);
uniform sampler2D tex;

void main(void)
{
    vec4 texColor = texture(tex, UV);

    // Discard fragments where the texture is transparent (alpha ~ 0)
    if (texColor.a < 0.01)
        discard;

    // Modulate the texture with the provided color
    fragColor = texColor * color;
}