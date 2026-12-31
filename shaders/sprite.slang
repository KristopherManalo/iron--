// sprite.slang

struct vIn {
    [[vk::location(0)]]
    float2 position;

    [[vk::location(1)]]
    float2 texCoord;

    [[vk::location(2)]]
    float3 instancePosition;

    [[vk::location(3)]]
    float2 instanceScale;

    [[vk::location(4)]]
    float instanceRotation;

    [[vk::location(5)]]
    float4 instanceTint;

    [[vk::location(6)]]
    uint spriteIndex;
};

struct vOut {
    float4 position : SV_Position;

    [[vk::location(0)]]
    float2 texCoord : TEXCOORD0;

    [[vk::location(1)]]
    float4 tint : COLOR0;
};

struct CameraUBO {
    float4x4 view;
    float4x4 projection;
};

struct SpriteUV {
    float2 minUV;
    float2 maxUV;
};

[[vk::binding(0, 0)]]
Sampler2D spriteTexture;

[[vk::binding(1, 0)]]
ConstantBuffer<CameraUBO> camera;

[[vk::binding(2, 0)]]
StructuredBuffer<SpriteUV> atlasSprites;

[shader("vertex")]
vOut vertexMain(vIn input) {
    vOut output;

    // One sin/cos pair per invocation, fused with scale and
    // translation instead of separate rotate then add steps.
    float c = cos(input.instanceRotation);
    float s = sin(input.instanceRotation);
    float2 scaled = input.position.xy * input.instanceScale;
    float2 worldXY = float2(
        c * scaled.x - s * scaled.y + input.instancePosition.x,
        s * scaled.x + c * scaled.y + input.instancePosition.y
    );

    // Combine view and projection once per invocation instead
    // of two 4x4 * 4x4 / 4x4 * vec4 multiplies.
    float4x4 mvp = mul(camera.projection, camera.view);
    output.position = mul(
        mvp,
        float4(worldXY, input.instancePosition.z, 1.0)
    );

    output.tint = input.instanceTint;

    SpriteUV sprite = atlasSprites[input.spriteIndex];
    // lerp(min, max, t) == min + (max - min) * t
    output.texCoord = sprite.minUV +
        (sprite.maxUV - sprite.minUV) * input.texCoord;

    return output;
};


[shader("fragment")]
float4 fragmentMain(vOut input) : SV_Target {
    float4 texColor = spriteTexture.Sample(input.texCoord);

    return texColor * input.tint;
//    return float4(1.0, 0.0, 0.0, 1.0);
}
