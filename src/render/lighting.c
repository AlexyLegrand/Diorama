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
    "uniform vec4 flatColor;\n"
    "uniform vec3 fogColor;\n"
    "uniform float fogNear;\n"
    "uniform float fogFar;\n"
    "out vec4 finalColor;\n"
    "uniform vec3 toLight;\n"
    "uniform vec3 sunColor;\n"
    "uniform float gloss;\n"
    "uniform float rimBoost;\n"
    "uniform vec3 strataTop;\n"
    "uniform vec3 strataMid;\n"
    "uniform vec3 strataBase;\n"
    "uniform float strataOn;\n"
    "uniform float skyMode;\n"
    "uniform float skyFogNear;\n"
    "uniform float skyFogFar;\n"
    "uniform float cloudFogTint;\n"
    "uniform float skyWrap;\n"
    "const vec3 SKY = vec3(0.62, 0.74, 1.0);\n"
    "const vec3 ICE_TOP = vec3(0.52, 0.81, 1.0);\n"
    "const vec3 BOUNCE = vec3(0.78, 0.66, 0.56);\n"
    "float solidAt(vec3 cell)\n"
    "{\n"
    "    ivec3 i = ivec3(floor(cell + 0.5));\n"
    "    ivec3 size = ivec3(levelSize);\n"
    "    if (i.y < 0) i.y = 0; /* the island base continues the y = 0 floor downwards */\n"
    "    if (any(lessThan(i, ivec3(0))) || any(greaterThanEqual(i, size))) return 0.0;\n"
    "    return texelFetch(occupancy, ivec2(i.x, i.y * size.z + i.z), 0).r;\n"
    "}\n"
    "float earthAt(vec3 cell)\n"
    "{\n"
    "    ivec3 i = ivec3(floor(cell + 0.5));\n"
    "    ivec3 size = ivec3(levelSize);\n"
    "    if (i.y < 0) return 1.0;\n"
    "    if (any(lessThan(i, ivec3(0))) || any(greaterThanEqual(i, size))) return 0.0;\n"
    "    return texelFetch(occupancy, ivec2(i.x, i.y * size.z + i.z), 0).g;\n"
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
    "vec3 cliffColor(vec3 base, vec3 p, vec3 n)\n"
    "{\n"
    "    vec3 cell = floor(p - n * 0.25 + 0.5);\n"
    "    float above = 0.0;\n"
    "    float run = 1.0;\n"
    "    for (int i = 1; i <= 4; i++) { run *= earthAt(cell + vec3(0.0, float(i), 0.0)); above += run; }\n"
    "    float local = p.y - cell.y;\n"
    "    float wave = (noise(vec2((p.x + p.z) * 1.1, above)) - 0.5) * 0.45;\n"
    "    float d = above + 0.5 - local + wave;\n"
    "    vec3 c = mix(strataTop, strataMid, smoothstep(0.5, 1.3, d));\n"
    "    c = mix(c, strataBase, smoothstep(2.0, 3.6, d));\n"
    "    float band = noise(vec2((p.x + p.z) * 3.0, d * 7.0));\n"
    "    c *= mix(0.9, 1.08, band);\n"
    "    float lip = above < 0.5 ? smoothstep(0.22, 0.32, local) : 0.0;\n"
    "    return mix(c, base, lip);\n"
    "}\n"
    "vec3 surfaceDetail(vec3 color, vec3 p, vec3 n)\n"
    "{\n"
    "    if (detail > 1.5 && n.y < 0.5) return cliffColor(color, p, n);\n"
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
    "    if (flatColor.a > 0.0) { finalColor = flatColor; return; }\n"
    "    vec4 base = texture(texture0, fragTexCoord) * colDiffuse * fragColor;\n"
    "    if (skyMode > 0.5) {\n"
    "        vec3 sn = normalize(fragNormal);\n"
    "        vec3 sv = normalize(viewPos - fragPosition);\n"
    "        float wrapped = skyWrap + (1.0 - skyWrap) * dot(sn, toLight);\n"
    "        vec3 skyAlbedo = skyMode > 1.5 ? mix(base.rgb, fogColor, cloudFogTint) : base.rgb;\n"
    "        vec3 skyLight = mix(BOUNCE, SKY, sn.y * 0.5 + 0.5) * 0.62 + sunColor * wrapped * 0.72;\n"
    "        float skyRim = pow(1.0 - max(dot(sn, sv), 0.0), 3.0) * 0.28;\n"
    "        vec3 skyColor = skyAlbedo * skyLight + mix(SKY, sunColor, 0.4) * skyRim;\n"
    "        float skyFog = smoothstep(skyFogNear, skyFogFar, length(viewPos - fragPosition));\n"
    "        finalColor = vec4(mix(skyColor, fogColor, skyFog), base.a);\n"
    "        return;\n"
    "    }\n"
    "    vec3 normal = normalize(fragNormal);\n"
    "    bool iceTop = gloss > 0.5 && normal.y > 0.6;\n"
    "    if (iceTop) normal = vec3(0.0, 1.0, 0.0);\n"
    "    vec3 an = abs(normal);\n"
    "    if ((detail > 0.5 || gloss > 0.5) && max(an.x, max(an.y, an.z)) < 0.97) {\n"
    "        /* seamless joints: a bevel with only one side open to the air shades like that flat face */\n"
    "        vec3 own = floor(fragPosition - normal * 0.25 + 0.5);\n"
    "        vec3 open = vec3(0.0);\n"
    "        int count = 0;\n"
    "        for (int k = 0; k < 3; k++) {\n"
    "            if (an[k] < 0.3) continue;\n"
    "            vec3 axis = vec3(0.0);\n"
    "            axis[k] = sign(normal[k]);\n"
    "            if (solidAt(own + axis) < 0.5) { open = axis; count++; }\n"
    "        }\n"
    "        if (count == 1) normal = open;\n"
    "    }\n"
    "    bool cliffSide = (detail > 1.5 || (gloss > 0.5 && strataOn > 0.5)) && normal.y < 0.5;\n"
    "    if (cliffSide) normal = abs(normal.x) > abs(normal.z) ? vec3(sign(normal.x), 0.0, 0.0) : vec3(0.0, 0.0, sign(normal.z));\n"
    "    vec3 to_view = normalize(viewPos - fragPosition);\n"
    "    vec3 albedo = surfaceDetail(base.rgb, fragPosition, normal);\n"
    "    if (iceTop) {\n"
    "        float crack = noise(fragPosition.xz * 1.3) * 0.6 + noise(fragPosition.xz * 4.1) * 0.4;\n"
    "        float line = 1.0 - smoothstep(0.0, 0.05, abs(noise(fragPosition.xz * 2.3 + 7.0) - 0.5));\n"
    "        albedo = ICE_TOP * mix(0.93, 1.05, crack) * (1.0 - 0.12 * line);\n"
    "    } else if (gloss > 0.5 && strataOn > 0.5 && normal.y < 0.5) {\n"
    "        albedo = cliffColor(albedo, fragPosition, normal);\n"
    "    }\n"
    "    float diffuse = max(dot(normal, toLight), 0.0) * shadowFactor(fragPosition, normal);\n"
    "    vec3 ambient = mix(BOUNCE, SKY, normal.y * 0.5 + 0.5) * ambientOcclusion(fragPosition, normal);\n"
    "    vec3 halfway = normalize(toLight + to_view);\n"
    "    float specular = pow(max(dot(normal, halfway), 0.0), 32.0) * 0.18 * diffuse;\n"
    "    float rim = pow(1.0 - max(dot(normal, to_view), 0.0), 3.0) * (0.28 + rimBoost);\n"
    "    vec3 light = ambient * 0.62 + sunColor * diffuse * 0.72;\n"
    "    vec3 color = albedo * light + sunColor * specular + mix(SKY, sunColor, 0.4) * rim * (0.4 + 0.6 * diffuse);\n"
    "    if (gloss > 0.5) {\n"
    "        float shine = pow(max(dot(normal, halfway), 0.0), 64.0) * diffuse;\n"
    "        float fresnel = pow(1.0 - max(dot(normal, to_view), 0.0), 4.0);\n"
    "        color = mix(color, SKY, fresnel * 0.45) + sunColor * shine * 0.9;\n"
    "    }\n"
    "    float fog = smoothstep(fogNear, fogFar, length(viewPos - fragPosition));\n"
    "    finalColor = vec4(mix(color, fogColor, fog), base.a);\n"
    "}\n";

static const Vector3 SUN_DIRECTION = { -0.5f, 0.8f, 0.45f };
static const float AO_STRENGTH = 0.55f;
static const float FOG_NEAR = 24.0f;
static const float FOG_FAR = 75.0f;
/* Backdrop (clouds, islands, birds): no shadows, wrapped diffuse, its own fog toward the warm horizon. */
static const float SKY_FOG_NEAR = 18.0f;
static const float SKY_FOG_FAR = 70.0f;
static const float CLOUD_FOG_TINT = 0.25f;
static const float SKY_WRAP = 0.55f;
static const Vector3 FOG_COLOR = { 0.97f, 0.89f, 0.80f };
/* Used when a .sky has no "strata" line: warm browns close to the Prairie dirt. */
static const Vector3 STRATA_DEFAULT[3] = {
    { 0.50f, 0.34f, 0.19f }, { 0.38f, 0.24f, 0.13f }, { 0.22f, 0.13f, 0.07f },
};
/* Snowy worlds (a "snowfall" line) without a strata line: snow, ice rock, deep blue-gray. */
static const Vector3 STRATA_COLD[3] = {
    { 0.80f, 0.86f, 0.92f }, { 0.55f, 0.68f, 0.80f }, { 0.34f, 0.43f, 0.52f },
};
static const Vector3 SUN_COLOR = { 1.0f, 0.9f, 0.76f };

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
static int flat_color_loc;
static int fog_color_loc;
static int sun_color_loc;
static int gloss_loc;
static int rim_boost_loc;
static int strata_loc[3];
static int strata_on_loc;
static int sky_mode_loc;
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
    flat_color_loc = GetShaderLocation(lighting_shader, "flatColor");
    fog_color_loc = GetShaderLocation(lighting_shader, "fogColor");
    sun_color_loc = GetShaderLocation(lighting_shader, "sunColor");
    gloss_loc = GetShaderLocation(lighting_shader, "gloss");
    rim_boost_loc = GetShaderLocation(lighting_shader, "rimBoost");
    strata_loc[0] = GetShaderLocation(lighting_shader, "strataTop");
    strata_loc[1] = GetShaderLocation(lighting_shader, "strataMid");
    strata_loc[2] = GetShaderLocation(lighting_shader, "strataBase");
    strata_on_loc = GetShaderLocation(lighting_shader, "strataOn");
    sky_mode_loc = GetShaderLocation(lighting_shader, "skyMode");
    Vector3 to_light = Vector3Normalize(SUN_DIRECTION);
    SetShaderValue(lighting_shader, GetShaderLocation(lighting_shader, "toLight"), &to_light, SHADER_UNIFORM_VEC3);
    set_float("aoStrength", AO_STRENGTH);
    set_float("fogNear", FOG_NEAR);
    set_float("fogFar", FOG_FAR);
    set_float("skyFogNear", SKY_FOG_NEAR);
    set_float("skyFogFar", SKY_FOG_FAR);
    set_float("cloudFogTint", CLOUD_FOG_TINT);
    set_float("skyWrap", SKY_WRAP);
    lighting_set_sky(SKY_MODE_OFF);
    lighting_set_palette(FOG_COLOR, SUN_COLOR);
    lighting_set_gloss(false);
    lighting_set_detail(false);
    lighting_set_strata(STRATA_DEFAULT, false);
    lighting_set_shadow(false, MatrixIdentity(), 0, 1);
}

Vector3 lighting_default_fog(void)
{
    return FOG_COLOR;
}

Vector3 lighting_default_sun(void)
{
    return SUN_COLOR;
}

void lighting_set_palette(Vector3 fog, Vector3 sun)
{
    SetShaderValue(lighting_shader, fog_color_loc, &fog, SHADER_UNIFORM_VEC3);
    SetShaderValue(lighting_shader, sun_color_loc, &sun, SHADER_UNIFORM_VEC3);
}

const Vector3 *lighting_default_strata(bool cold)
{
    return cold ? STRATA_COLD : STRATA_DEFAULT;
}

void lighting_set_strata(const Vector3 colors[3], bool explicit_line)
{
    float on = explicit_line ? 1.0f : 0.0f;

    for (int i = 0; i < 3; i++) {
        SetShaderValue(lighting_shader, strata_loc[i], &colors[i], SHADER_UNIFORM_VEC3);
    }
    SetShaderValue(lighting_shader, strata_on_loc, &on, SHADER_UNIFORM_FLOAT);
}

void lighting_set_sky(int mode)
{
    float value = (float)mode;

    SetShaderValue(lighting_shader, sky_mode_loc, &value, SHADER_UNIFORM_FLOAT);
}

void lighting_set_gloss(bool enabled)
{
    float value = enabled ? 1.0f : 0.0f;

    SetShaderValue(lighting_shader, gloss_loc, &value, SHADER_UNIFORM_FLOAT);
}

void lighting_set_rim_boost(float boost)
{
    SetShaderValue(lighting_shader, rim_boost_loc, &boost, SHADER_UNIFORM_FLOAT);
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
    return type == BLOCK_GROUND || type == BLOCK_ICE || type == BLOCK_CRATE || type == BLOCK_PLATFORM || type == BLOCK_STAIRS
           || type == BLOCK_TOGGLE;
}

/* Earth gives the cliff strata their depth; a stone, brick or wood block on top does not. */
static bool is_earth(BlockType type, unsigned char material)
{
    return (type == BLOCK_GROUND && material == 0) || type == BLOCK_ICE;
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
                BlockType type = level->cells[y][x][z].type;
                occupancy_pixels[i] = occludes(type) ? 255 : 0;
                occupancy_pixels[i + 1] = is_earth(type, level->material[y][x][z]) ? 255 : 0;
            }
        }
    }
    UpdateTexture(occupancy, occupancy_pixels);
    Vector3 size = { (float)level->width, (float)level->height, (float)level->depth };
    SetShaderValue(lighting_shader, level_size_loc, &size, SHADER_UNIFORM_VEC3);
}

void lighting_set_flat(Vector4 color)
{
    SetShaderValue(lighting_shader, flat_color_loc, &color, SHADER_UNIFORM_VEC4);
}

void lighting_set_depth_only(bool enabled)
{
    float value = enabled ? 1.0f : 0.0f;

    SetShaderValue(lighting_shader, depth_only_loc, &value, SHADER_UNIFORM_FLOAT);
}

/* Ground blocks: grain plus the world-space rock strata on cliff sides. */
void lighting_set_cliff(bool enabled)
{
    float value = enabled ? 2.0f : 0.0f;

    SetShaderValue(lighting_shader, detail_loc, &value, SHADER_UNIFORM_FLOAT);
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
