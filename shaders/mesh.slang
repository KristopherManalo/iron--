// mesh.slang
// 3D mesh: instanced model matrix + tint, diffuse shading.
// texCoord is carried through but unused in v1 (no texture sampler).

struct vIn {
    [[vk::location(0)]]
    float3 position;

    [[vk::location(1)]]
    float3 normal;

    [[vk::location(2)]]
    float2 texCoord;

    // Model matrix columns (glm::mat4 is column-major).
    [[vk::location(3)]]
    float4 modelCol0;

    [[vk::location(4)]]
    float4 modelCol1;

    [[vk::location(5)]]
    float4 modelCol2;

    [[vk::location(6)]]
    float4 modelCol3;

    [[vk::location(7)]]
    float4 tint;
};

struct vOut {
    float4 position : SV_Position;

    [[vk::location(0)]]
    float3 normal : NORMAL0;

    [[vk::location(1)]]
    float4 tint : COLOR0;

    [[vk::location(2)]]
    float2 texCoord : TEXCOORD0;
};

struct CameraUBO {
    float4x4 view;
    float4x4 projection;
};

[[vk::binding(0, 0)]]
ConstantBuffer<CameraUBO> camera;

[shader("vertex")]
vOut vertexMain(vIn input) {
    vOut output;

    // world = model * (position, 1), expanded over the four
    // columns to avoid depending on matrix-constructor layout.
    float3 worldPosition = input.modelCol0.xyz * input.position.x
        + input.modelCol1.xyz * input.position.y
        + input.modelCol2.xyz * input.position.z
        + input.modelCol3.xyz;

    // Upper 3x3 only: translation (col3) must not affect normals.
    float3 worldNormal = input.modelCol0.xyz * input.normal.x
        + input.modelCol1.xyz * input.normal.y
        + input.modelCol2.xyz * input.normal.z;

    float4x4 mvp = mul(camera.projection, camera.view);
    output.position = mul(mvp, float4(worldPosition, 1.0));
    output.normal = normalize(worldNormal);
    output.tint = input.tint;
    output.texCoord = input.texCoord;

    return output;
}

[shader("fragment")]
float4 fragmentMain(vOut input) : SV_Target {
    float3 lightDir = normalize(float3(0.5, 1.0, 0.5));
    float diffuse = max(dot(normalize(input.normal), lightDir), 0.0);
    float3 shaded = input.tint.rgb * (0.3 + 0.7 * diffuse);
    return float4(shaded, input.tint.a);
}
