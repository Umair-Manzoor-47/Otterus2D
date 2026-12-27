#pragma once

#include <array>

namespace otterus_rendering
{
    struct DefaultShaderSource
    {
        const char* name;
        const char* vertexSource;
        const char* fragmentSource;
    };

    inline constexpr std::array<DefaultShaderSource, 6> DEFAULT_SHADERS = {{
        {
            "basic",
            R"glsl(#version 450 core
layout (location = 0) in vec2 aPosition;
layout (location = 1) in vec2 aTexCoords;
layout (location = 2) in vec4 aColor;

out vec2 fragUVs;
out vec4 fragColor;
uniform mat4 uProjection;
void main()
{
    gl_Position = uProjection * vec4(aPosition, 0.0, 1.0);
    fragUVs = aTexCoords;
    fragColor = aColor;
}
)glsl",
            R"glsl(#version 450 core
out vec4 color;
in vec2 fragUVs;
in vec4 fragColor;

uniform sampler2D uTexture;
void main()
{
    vec4 textureColor = texture(uTexture, fragUVs);
    color = textureColor * fragColor;
}
)glsl"
        },
        {
            "color",
            R"glsl(#version 450 core
layout (location = 0) in vec2 vertexPosition;
layout (location = 1) in vec4 vertexColor;

out vec4 fragmentColor;
uniform mat4 uProjection;
void main()
{
    gl_Position.xy = (uProjection * vec4(vertexPosition, 0.0, 1.0)).xy;
    gl_Position.z = 0.0;
    gl_Position.w = 1.0;

    fragmentColor = vertexColor;
}
)glsl",
            R"glsl(#version 450 core
out vec4 color;

in vec4 fragmentColor;

void main()
{
    color = fragmentColor;
}
)glsl"
        },
        {
            "circle",
            R"glsl(#version 450 core

layout (location = 0) in vec2 aPosition;
layout (location = 1) in vec2 aUVs;
layout (location = 2) in vec4 aColor;
layout (location = 3) in float aLineThickness;

out vec2 fragUVs;
out vec4 fragColor;
out float fragLineThickness;

uniform mat4 uProjection;

void main()
{
    gl_Position = uProjection * vec4(aPosition, 0.0, 1.0);
    fragUVs = aUVs;
    fragColor = aColor;
    fragLineThickness = aLineThickness;
}
)glsl",
            R"glsl(#version 450 core

in vec2 fragUVs;
in vec4 fragColor;
in float fragLineThickness;

out vec4 color;

void main()
{
    float distance = 1 - length(fragUVs);
    float wd = fwidth(distance);
    float circle = smoothstep(0, wd, distance);

    circle *= smoothstep(fragLineThickness + wd, fragLineThickness, distance);

    if (circle == 0.0)
        discard;

    color = fragColor;
    color.a *= circle;
}
)glsl"
        },
        {
            "font",
            R"glsl(#version 450 core

layout(location = 0) in vec2 position;
layout(location = 1) in vec4 color;
layout(location = 2) in vec2 uvs;

uniform mat4 uProjection;

out vec4 vertexColor;
out vec2 vertexUVs;

void main()
{
    gl_Position = uProjection * vec4(position.x, position.y, 0.0, 1.0);
    vertexColor = color;
    vertexUVs = uvs;
}
)glsl",
            R"glsl(#version 450 core

in vec4 vertexColor;
in vec2 vertexUVs;

uniform sampler2D atlas;

out vec4 finalColor;

void main()
{
    vec4 pixelColor = vec4(1, 1, 1, texture(atlas, vertexUVs).r);
    finalColor = pixelColor * vertexColor;
}
)glsl"
        },
        {
            "light",
            R"glsl(#version 450 core
layout (location = 0) in vec2 aPosition;
layout (location = 1) in vec2 aTexCoords;
layout (location = 2) in vec4 aColor;
layout (location = 3) in float aIntensity;
layout (location = 4) in float aFalloff;
layout (location = 5) in vec2 aDirection;
layout (location = 6) in float aInnerCos;
layout (location = 7) in float aOuterCos;
layout (location = 8) in float aIsSpotlight;

out vec2 fragUVs;
out vec4 fragColor;
flat out float fragIntensity;
flat out float fragFalloff;
flat out vec2 fragDirection;
flat out float fragInnerCos;
flat out float fragOuterCos;
flat out float fragIsSpotlight;

uniform mat4 uProjection;

void main()
{
    gl_Position = uProjection * vec4(aPosition, 0.0, 1.0);
    fragUVs = aTexCoords;
    fragColor = aColor;
    fragIntensity = aIntensity;
    fragFalloff = aFalloff;
    fragDirection = aDirection;
    fragInnerCos = aInnerCos;
    fragOuterCos = aOuterCos;
    fragIsSpotlight = aIsSpotlight;
}
)glsl",
            R"glsl(#version 450 core
in vec2 fragUVs;
in vec4 fragColor;
flat in float fragIntensity;
flat in float fragFalloff;
flat in vec2 fragDirection;
flat in float fragInnerCos;
flat in float fragOuterCos;
flat in float fragIsSpotlight;

out vec4 color;

void main()
{
    vec2 offset = (fragUVs - vec2(0.5)) * 2.0;
    float dist = length(offset);

    if (dist >= 1.0)
        discard;

    float atten = pow(1.0 - dist, fragFalloff);

    if (fragIsSpotlight > 0.5 && dist > 0.0001)
    {
        float theta = dot(offset / dist, fragDirection);
        float spot = clamp((theta - fragOuterCos) / max(fragInnerCos - fragOuterCos, 0.0001), 0.0, 1.0);
        atten *= spot;
    }

    color = vec4(fragColor.rgb * fragColor.a * fragIntensity * atten, 1.0);
}
)glsl"
        },
        {
            "composite",
            R"glsl(#version 450 core
layout (location = 0) in vec2 aPosition;
layout (location = 1) in vec2 aTexCoords;

out vec2 fragUVs;

void main()
{
    gl_Position = vec4(aPosition, 0.0, 1.0);
    fragUVs = aTexCoords;
}
)glsl",
            R"glsl(#version 450 core
in vec2 fragUVs;
out vec4 color;

uniform sampler2D uSceneTexture;
uniform sampler2D uLightTexture;

void main()
{
    vec4 sceneColor = texture(uSceneTexture, fragUVs);
    vec3 lightColor = texture(uLightTexture, fragUVs).rgb;

    color = vec4(sceneColor.rgb * lightColor, sceneColor.a);
}
)glsl"
        }
    }};
}
