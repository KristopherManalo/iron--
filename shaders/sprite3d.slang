// sprite3d.slang
// Billboard sprites in 3D space: the quad offset is placed along
// the camera's right/up axes, so the quad always faces Camera3d.
// rotation spins around the camera forward axis.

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

struct Camera3dUBO {
    float4x4 view;
    float4x4 projection;
    float4 right;
    float4 up;
};

struct SpriteUV {
    float2 minUV;
    float2 maxUV;
};

[[vk::binding(0, 0)]]
Sampler2D spriteTexture;

[[vk::binding(1, 0)]]
ConstantBuffer<Camera3dUBO> camera;

[[vk::binding(2, 0)]]
StructuredBuffer<SpriteUV> atlasSprites;

[shader("vertex")]
vOut vertexMain(vIn input) {
    vOut output;

    float c = cos(input.instanceRotation);
    float s = sin(input.instanceRotation);
    float2 scaled = input.position.xy * input.instanceScale;
    float2 rotated = float2(
        c * scaled.x - s * scaled.y,
        s * scaled.x + c * scaled.y
    );

    // Billboard: offset in world space along camera right/up.
    float3 offset = camera.right.xyz * rotated.x
        + camera.up.xyz * rotated.y;
    float3 worldPos = input.instancePosition + offset;

    float4x4 mvp = mul(camera.projection, camera.view);
    output.position = mul(mvp, float4(worldPos, 1.0));

    output.tint = input.instanceTint;

    SpriteUV sprite = atlasSprites[input.spriteIndex];
    output.texCoord = sprite.minUV +
        (sprite.maxUV - sprite.minUV) * input.texCoord;

    return output;
}

[shader("fragment")]
float4 fragmentMain(vOut input) : SV_Target {
    float4 color = spriteTexture.Sample(input.texCoord) * input.tint;

    if (color.a < 0.01f) {
        discard;
    }

    return color;
}
