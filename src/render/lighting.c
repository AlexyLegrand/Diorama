#include <stdlib.h>
#include "render/lighting.h"
#include "rlgl.h"

static const char *VERTEX_SHADER =
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec2 vertexTexCoord;\n"
    "in vec3 vertexNormal;\n"
    "in vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "uniform mat4 matModel;\n"
    "uniform mat4 matNormal;\n"
    "out vec3 fragPosition;\n"
    "out vec2 fragTexCoord;\n"
    "out vec4 fragColor;\n"
    "out vec3 fragNormal;\n"
    "void main()\n"
    "{\n"
    "    fragPosition = vec3(matModel * vec4(vertexPosition, 1.0));\n"
    "    fragTexCoord = vertexTexCoord;\n"
    "    fragColor = vertexColor;\n"
    "    fragNormal = normalize(vec3(matNormal * vec4(vertexNormal, 0.0)));\n"
    "    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

static const char *FRAGMENT_SHADER =
    "#version 330\n"
    "in vec3 fragPosition;\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "in vec3 fragNormal;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform vec3 viewPos;\n"
    "uniform sampler2D occupancy;\n"
    "uniform vec3 levelSize;\n"
    "uniform float aoStrength;\n"
    "uniform sampler2D shadowMap;\n"
    "uniform mat4 lightVP;\n"
    "uniform float shadowEnabled;\n"
    "uniform float shadowTexel;\n"
    "uniform float detail;\n"
    "uniform float depthOnly;\n"
    "uniform vec3 fogColor;\n"
    "uniform float fogNear;\n"
    "uniform float fogFar;\n"
    "out vec4 finalColor;\n"
    "uniform vec3 toLight;\n"
    "const vec3 SUN = vec3(1.0, 0.9, 0.76);\n"
    "const vec3 SKY = vec3(0.62, 0.74, 1.0);\n"
    "const vec3 BOUNCE = vec3(0.78, 0.66, 0.56);\n"
    "float solidAt(vec3 cell)\n"
    "{\n"
    "    ivec3 i = ivec3(floor(cell + 0.5));\n"
    "    ivec3 size = ivec3(levelSize);\n"
    "    if (any(lessThan(i, ivec3(0))) || any(greaterThanEqual(i, size))) return 0.0;\n"
    "    return texelFetch(occupancy, ivec2(i.x, i.y * size.z + i.z), 0).r;\n"
    "}\n"
    "float falloff(float d) { return 1.0 - smoothstep(0.5, 1.15, d); }\n"
    "float ambientOcclusion(vec3 p, vec3 n)\n"
    "{\n"
    "    if (any(lessThan(p, vec3(-1.5))) || any(greaterThan(p, levelSize + 0.5))) return 1.0;\n"
    "    vec3 an = abs(n);\n"
    "    vec3 axis = an.y > max(an.x, an.z) ? vec3(0.0, sign(n.y), 0.0)\n"
    "              : (an.x > an.z ? vec3(sign(n.x), 0.0, 0.0) : vec3(0.0, 0.0, sign(n.z)));\n"
    "    vec3 t1 = abs(axis.y) > 0.5 ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0);\n"
    "    vec3 t2 = abs(axis.z) > 0.5 ? vec3(1.0, 0.0, 0.0) : (abs(axis.x) > 0.5 ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 0.0, 1.0));\n"
    "    vec3 front = floor(p + axis * 0.5 + 0.5);\n"
    "    float occlusion = 0.0;\n"
    "    for (int a = -1; a <= 1; a++) {\n"
    "        for (int b = -1; b <= 1; b++) {\n"
    "            if (a == 0 && b == 0) continue;\n"
    "            vec3 cell = front + t1 * float(a) + t2 * float(b);\n"
    "            vec3 d = p - cell;\n"
    "            occlusion += solidAt(cell) * falloff(abs(dot(d, t1))) * falloff(abs(dot(d, t2)));\n"
    "        }\n"
    "    }\n"
    "    return 1.0 - aoStrength * clamp(occlusion * 0.55, 0.0, 1.0);\n"
    "}\n"
    "float shadowFactor(vec3 p, vec3 n)\n"
    "{\n"
    "    if (shadowEnabled < 0.5) return 1.0;\n"
    "    vec4 lp = lightVP * vec4(p + n * 0.02, 1.0);\n"
    "    vec3 uv = lp.xyz / lp.w * 0.5 + 0.5;\n"
    "    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0 || uv.z > 1.0) return 1.0;\n"
    "    float bias = max(0.0025 * (1.0 - dot(n, toLight)), 0.0008);\n"
    "    float lit = 0.0;\n"
    "    for (int x = 0; x < 2; x++) {\n"
    "        for (int y = 0; y < 2; y++) {\n"
    "            float depth = texture(shadowMap, uv.xy + (vec2(x, y) - 0.5) * 1.5 * shadowTexel).r;\n"
    "            lit += (uv.z - bias > depth) ? 0.0 : 1.0;\n"
    "        }\n"
    "    }\n"
    "    return lit / 4.0;\n"
    "}\n"
    "float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }\n"
    "float noise(vec2 p)\n"
    "{\n"
    "    vec2 i = floor(p);\n"
    "    vec2 f = fract(p);\n"
    "    f = f * f * (3.0 - 2.0 * f);\n"
    "    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),\n"
    "               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);\n"
    "}\n"
    "vec3 surfaceDetail(vec3 color, vec3 p, vec3 n)\n"
    "{\n"
    "    if (detail < 0.5) return color;\n"
    "    float grain;\n"
    "    if (n.y > 0.6) {\n"
    "        grain = noise(p.xz * 6.0) * 0.6 + noise(p.xz * 17.0) * 0.4;\n"
    "    } else {\n"
    "        vec2 q = abs(n.x) > abs(n.z) ? p.zy : p.xy;\n"
    "        grain = noise(q * vec2(5.0, 9.0)) * 0.5 + noise(vec2(q.x * 2.0, q.y * 22.0)) * 0.5;\n"
    "    }\n"
    "    return color * mix(0.9, 1.1, grain);\n"
    "}\n"
    "void main()\n"
    "{\n"
    "    if (depthOnly > 0.5) { finalColor = vec4(1.0); return; }\n"
    "    vec4 base = texture(texture0, fragTexCoord) * colDiffuse * fragColor;\n"
    "    vec3 normal = normalize(fragNormal);\n"
    "    vec3 to_view = normalize(viewPos - fragPosition);\n"
    "    vec3 albedo = surfaceDetail(base.rgb, fragPosition, normal);\n"
    "    float diffuse = max(dot(normal, toLight), 0.0) * shadowFactor(fragPosition, normal);\n"
    "    vec3 ambient = mix(BOUNCE, SKY, normal.y * 0.5 + 0.5) * ambientOcclusion(fragPosition, normal);\n"
    "    vec3 halfway = normalize(toLight + to_view);\n"
    "    float specular = pow(max(dot(normal, halfway), 0.0), 32.0) * 0.18 * diffuse;\n"
    "    float rim = pow(1.0 - max(dot(normal, to_view), 0.0), 3.0) * 0.28;\n"
    "    vec3 light = ambient * 0.62 + SUN * diffuse * 0.72;\n"
    "    vec3 color = albedo * light + SUN * specular + mix(SKY, SUN, 0.4) * rim * (0.4 + 0.6 * diffuse);\n"
    "    float fog = smoothstep(fogNear, fogFar, length(viewPos - fragPosition));\n"
    "    finalColor = vec4(mix(color, fogColor, fog), base.a);\n"
    "}\n";

static const Vector3 SUN_DIRECTION = { -0.5f, 0.8f, 0.45f };
static const float AO_STRENGTH = 0.55f;
static const float FOG_NEAR = 24.0f;
static const float FOG_FAR = 75.0f;
static const Vector3 FOG_COLOR = { 0.97f, 0.89f, 0.80f };

static Shader lighting_shader;
static int view_position_loc;
static int level_size_loc;
static int detail_loc;
static int occupancy_loc;
static int shadow_map_loc;
static int light_vp_loc;
static int shadow_enabled_loc;
static int shadow_texel_loc;
static int depth_only_loc;
static Texture2D occupancy;
static unsigned char *occupancy_pixels;
static int occupancy_width;
static int occupancy_height;

static void set_float(const char *name, float value)
{
    SetShaderValue(lighting_shader, GetShaderLocation(lighting_shader, name), &value, SHADER_UNIFORM_FLOAT);
}

void lighting_load(void)
{
    lighting_shader = LoadShaderFromMemory(VERTEX_SHADER, FRAGMENT_SHADER);
    lighting_shader.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocation(lighting_shader, "matModel");
    lighting_shader.locs[SHADER_LOC_MATRIX_NORMAL] = GetShaderLocation(lighting_shader, "matNormal");
    view_position_loc = GetShaderLocation(lighting_shader, "viewPos");
    level_size_loc = GetShaderLocation(lighting_shader, "levelSize");
    detail_loc = GetShaderLocation(lighting_shader, "detail");
    occupancy_loc = GetShaderLocation(lighting_shader, "occupancy");
    shadow_map_loc = GetShaderLocation(lighting_shader, "shadowMap");
    light_vp_loc = GetShaderLocation(lighting_shader, "lightVP");
    shadow_enabled_loc = GetShaderLocation(lighting_shader, "shadowEnabled");
    shadow_texel_loc = GetShaderLocation(lighting_shader, "shadowTexel");
    depth_only_loc = GetShaderLocation(lighting_shader, "depthOnly");
    Vector3 to_light = Vector3Normalize(SUN_DIRECTION);
    SetShaderValue(lighting_shader, GetShaderLocation(lighting_shader, "toLight"), &to_light, SHADER_UNIFORM_VEC3);
    set_float("aoStrength", AO_STRENGTH);
    set_float("fogNear", FOG_NEAR);
    set_float("fogFar", FOG_FAR);
    SetShaderValue(lighting_shader, GetShaderLocation(lighting_shader, "fogColor"), &FOG_COLOR, SHADER_UNIFORM_VEC3);
    lighting_set_detail(false);
    lighting_set_shadow(false, MatrixIdentity(), 0, 1);
}

Vector3 lighting_sun_direction(void)
{
    return Vector3Normalize(SUN_DIRECTION);
}

void lighting_unload(void)
{
    if (IsTextureValid(occupancy)) {
        UnloadTexture(occupancy);
    }
    free(occupancy_pixels);
    UnloadShader(lighting_shader);
}

void lighting_apply(Model *model)
{
    for (int i = 0; i < model->materialCount; i++) {
        model->materials[i].shader = lighting_shader;
    }
}

void lighting_update(Vector3 camera_position)
{
    SetShaderValue(lighting_shader, view_position_loc, &camera_position, SHADER_UNIFORM_VEC3);
}

static bool occludes(BlockType type)
{
    return type == BLOCK_GROUND || type == BLOCK_CRATE || type == BLOCK_PLATFORM || type == BLOCK_STAIRS;
}

static void resize_occupancy(int width, int height)
{
    if (IsTextureValid(occupancy) && occupancy_width == width && occupancy_height == height) {
        return;
    }
    if (IsTextureValid(occupancy)) {
        UnloadTexture(occupancy);
    }
    free(occupancy_pixels);
    occupancy_pixels = calloc((size_t)(width * height * 4), 1);
    Image image = { occupancy_pixels, width, height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
    occupancy = LoadTextureFromImage(image);
    occupancy_width = width;
    occupancy_height = height;
}

void lighting_set_level(const Level *level)
{
    int width = level->width;
    int height = level->height * level->depth;

    if (width <= 0 || height <= 0) {
        return;
    }
    resize_occupancy(width, height);
    for (int y = 0; y < level->height; y++) {
        for (int z = 0; z < level->depth; z++) {
            for (int x = 0; x < width; x++) {
                int i = ((y * level->depth + z) * width + x) * 4;
                occupancy_pixels[i] = occludes(level->cells[y][x][z].type) ? 255 : 0;
            }
        }
    }
    UpdateTexture(occupancy, occupancy_pixels);
    Vector3 size = { (float)level->width, (float)level->height, (float)level->depth };
    SetShaderValue(lighting_shader, level_size_loc, &size, SHADER_UNIFORM_VEC3);
}

void lighting_set_depth_only(bool enabled)
{
    float value = enabled ? 1.0f : 0.0f;

    SetShaderValue(lighting_shader, depth_only_loc, &value, SHADER_UNIFORM_FLOAT);
}

void lighting_set_detail(bool enabled)
{
    float value = enabled ? 1.0f : 0.0f;

    SetShaderValue(lighting_shader, detail_loc, &value, SHADER_UNIFORM_FLOAT);
}

void lighting_set_shadow(bool enabled, Matrix light_vp, unsigned int shadow_texture, int shadow_size)
{
    float on = enabled ? 1.0f : 0.0f;
    float texel = 1.0f / (float)shadow_size;
    int occupancy_slot = OCCUPANCY_TEXTURE_SLOT;
    int shadow_slot = SHADOW_TEXTURE_SLOT;

    rlEnableShader(lighting_shader.id);
    if (IsTextureValid(occupancy)) {
        rlActiveTextureSlot(OCCUPANCY_TEXTURE_SLOT);
        rlEnableTexture(occupancy.id);
        rlSetUniform(occupancy_loc, &occupancy_slot, SHADER_UNIFORM_INT, 1);
    }
    if (enabled) {
        rlActiveTextureSlot(SHADOW_TEXTURE_SLOT);
        rlEnableTexture(shadow_texture);
        rlSetUniform(shadow_map_loc, &shadow_slot, SHADER_UNIFORM_INT, 1);
    }
    rlActiveTextureSlot(0);
    rlDisableShader();
    SetShaderValueMatrix(lighting_shader, light_vp_loc, light_vp);
    SetShaderValue(lighting_shader, shadow_enabled_loc, &on, SHADER_UNIFORM_FLOAT);
    SetShaderValue(lighting_shader, shadow_texel_loc, &texel, SHADER_UNIFORM_FLOAT);
}
