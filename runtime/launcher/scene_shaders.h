#ifndef HEROS_TAIL_LAUNCHER_SCENE_SHADERS_H
#define HEROS_TAIL_LAUNCHER_SCENE_SHADERS_H

/* The valley in two passes: the first adds up its light as it is in the scene, the second develops it into what
 * is shown. Positions are pixels of the stage. tools/launcher_art.py has the numbers of the scene. */

#define TEXT(...) #__VA_ARGS__

static const char corner_source[] =
    "#version 450\n" TEXT(
    layout(location = 0) out vec2 at;
    void main() {
        at = vec2(gl_VertexIndex == 1 ? 2.0 : 0.0, gl_VertexIndex == 2 ? 2.0 : 0.0);
        gl_Position = vec4(at.x * 2.0 - 1.0, 1.0 - at.y * 2.0, 0.0, 1.0);
    });

/* The block is SceneNumbers in scene.c. */
#define COMMON "#version 450\n" TEXT( \
    layout(location = 0) in vec2 at; \
    layout(location = 0) out vec4 result; \
    layout(std140, set = 3, binding = 0) uniform State { \
        vec4 light;         /* time, the light in the gate, whether its crystals are there, their heat */ \
        vec4 pointer;       /* x, y, thing, glow */ \
        vec4 view;          /* sway, dive, away, how much is awake at least */ \
        vec4 look;          /* where the hatchling looks: x, y; its lids; how far the life has come */ \
        vec4 tints[4];      /* the gate: deep, middle, high, its light on the land */ \
        vec4 gate;          /* the middle, the reach to the side and up */ \
        vec4 box;           /* the part of the picture with the crystals: left, top, right, bottom */ \
        vec4 eyes[2]; \
    }; \
    const vec2 stage = vec2(1920.0, 1080.0); \
    float time = light.x; \
    vec3 linear(vec3 c, float scale) { return pow(c, vec3(2.2)) * scale; } \
    float hash(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); } \
    float noise(vec2 p) { \
        vec2 i = floor(p); \
        vec2 f = fract(p); \
        f = f * f * (3.0 - 2.0 * f); \
        return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); \
    } \
    float clouds(vec2 p) { \
        float sum = 0.0; \
        float share = 0.5; \
        for (int i = 0; i < 5; i++) { sum += share * noise(p); p = p * 2.03 + vec2(17.1, 9.2); share *= 0.5; } \
        return sum; \
    } \
)

static const char valley_source[] = COMMON
    "const float sun_scale = " SUN_SCALE ";\n"
    "const float gate_scale = " GATE_SCALE ";\n"
    "const float glow_scale = " GLOW_SCALE ";\n"
    "const float moon_scale = " MOON_SCALE ";\n"
    "const float crystal_scale = " CRYSTAL_SCALE ";\n" TEXT(
    layout(set = 2, binding = 0) uniform sampler2D suns;
    layout(set = 2, binding = 1) uniform sampler2D gates;
    layout(set = 2, binding = 2) uniform sampler2D glows;
    layout(set = 2, binding = 3) uniform sampler2D moons;
    layout(set = 2, binding = 4) uniform sampler2D crystals;
    layout(set = 2, binding = 5) uniform sampler2D normals;
    layout(set = 2, binding = 6) uniform sampler2D colours;
    layout(set = 2, binding = 7) uniform sampler2D masks;       /* solid awake, solid withered, inside the gate */
    layout(set = 2, binding = 8) uniform sampler2D fields;      /* the way from the gate, wind, nearness */
    layout(set = 2, binding = 9) uniform sampler2D lockeds;     /* the crystals awake: by day above, their own light below */
    layout(set = 2, binding = 10) uniform sampler2D things;

    float number_at(vec2 px) { return texelFetch(things, clamp(ivec2(px), ivec2(0), ivec2(1919, 1079)), 0).r * 25.5; }
    float is_thing(vec2 px) { return abs(number_at(px) - pointer.z) < 0.5 ? 1.0 : 0.0; }

    vec3 band(float t, vec3 a, vec3 b, vec3 c, vec3 d, vec3 e) {
        return t < 0.35 ? mix(a, b, t / 0.35) : t < 0.62 ? mix(b, c, (t - 0.35) / 0.27)
             : t < 0.84 ? mix(c, d, (t - 0.62) / 0.22) : mix(d, e, clamp((t - 0.84) / 0.16, 0.0, 1.0));
    }
    vec3 sky(vec2 px, float awake) {
        float up = clamp(px.y / 560.0, 0.0, 1.0);
        vec3 day = band(up, vec3(0.045, 0.040, 0.28), vec3(0.17, 0.11, 0.50), vec3(0.62, 0.23, 0.58), vec3(1.25, 0.52, 0.42), vec3(1.55, 0.92, 0.46));
        vec3 night = band(up, vec3(0.010, 0.007, 0.030), vec3(0.028, 0.014, 0.072), vec3(0.075, 0.023, 0.120), vec3(0.150, 0.034, 0.180), vec3(0.26, 0.045, 0.24));
        vec2 p = vec2(px.x / 330.0 + time * mix(0.030, 0.007, awake), px.y / 120.0 * (1.25 - 0.4 * up));
        p.x += 0.5 * noise(p + 40.0);
        float here = clouds(p);
        float below = clouds(p + vec2(0.05, 0.10));
        float thick = clamp((here - mix(0.40, 0.50, awake)) * 5.5, 0.0, 1.0) * 0.88;
        float edge = clamp((here - below) * 7.0 + 0.42, 0.0, 1.0);
        vec3 lit = mix(vec3(0.21, 0.085, 0.30), vec3(1.55, 0.78, 0.72), awake);
        vec3 shade = mix(vec3(0.018, 0.010, 0.045), vec3(0.36, 0.17, 0.56), awake);
        vec3 c = mix(mix(night, day, awake), mix(shade, lit, edge) * (0.45 + 0.75 * up), thick);
        /* Lightning far behind the clouds while the enemy is here. */
        float strike = pow(max(noise(vec2(time * 0.9, 3.0)) - 0.62, 0.0) * 2.6, 2.0) * step(0.45, noise(vec2(time * 11.0, 7.0)));
        c += vec3(0.55, 0.20, 0.75) * strike * (1.0 - awake) * (0.4 + thick) * smoothstep(0.75, 0.0, abs(px.x / 1920.0 - noise(vec2(floor(time * 0.45), 5.0))));
        vec2 cell = floor(px / 9.0);
        float star = step(0.9945, hash(cell)) * smoothstep(4.2, 0.6, length(px - (cell + 0.2 + 0.6 * vec2(hash(cell + 3.1), hash(cell + 7.7))) * 9.0));
        c += star * (0.6 + 0.4 * sin(time * 2.0 + 40.0 * hash(cell + 1.7))) * clamp(0.42 - up, 0.0, 1.0) * 3.2 * (1.0 - thick) * awake;
        return c;
    }
    vec3 inside_gate(vec2 px) {
        vec2 p = (px - gate.xy) / (gate.zw * vec2(1.15, 1.10));
        float r = length(p);
        float turn = atan(p.y, p.x) + 4.2 * exp(-r * 1.6) - time * 0.20;
        float run = log(r + 0.16) * 1.9 + time * (0.14 + 1.5 * view.y);
        vec2 arm = vec2(cos(turn), sin(turn));
        float slow = clouds(arm * 1.35 + vec2(run, -run * 0.6) + 9.0);
        float fast = clouds(arm * 3.1 + vec2(run * 1.9, run) + slow * 1.7 + 20.0);
        float b = clamp((slow * 0.55 + fast * 0.55 - 0.32) / 0.42, 0.0, 1.0);
        vec3 c = b < 0.55 ? mix(tints[0].rgb, tints[1].rgb, b / 0.55) : mix(tints[1].rgb, tints[2].rgb, (b - 0.55) / 0.45);
        c = mix(c * c * 1.1 + c * 0.25, c, 0.45);
        c += tints[2].rgb * (exp(-r * r * 7.0) * 0.55 + pow(fast, 6.0) * 6.0);
        return c * (0.62 + 0.30 * smoothstep(1.25, 0.5, r));
    }
    /* The pointer carries a small warm light. */
    vec3 beam(vec2 px, vec3 colour, vec3 normal) {
        vec3 to = vec3(pointer.xy - px, 170.0);
        float near = 1.0 / (1.0 + dot(to, to) / 46000.0);
        vec3 dir = normalize(to);
        float shine = pow(max(dot(normal, normalize(dir + vec3(0.0, 0.0, 1.0))), 0.0), 34.0);
        return (colour * max(dot(normal, dir), 0.0) * 0.55 + shine * 0.10) * vec3(1.0, 0.84, 0.55) * near * near;
    }
    vec3 eye(vec3 c, vec2 px, int which) {
        vec2 q = (px - eyes[which].xy) / eyes[which].zw;
        vec2 i = (q - look.xy * vec2(0.34, 0.26)) / 0.66;
        float r = length(i);
        float lit = dot(c, vec3(0.33));
        vec3 iris = mix(vec3(1.0, 0.78, 0.12), vec3(0.92, 0.27, 0.02), smoothstep(0.20, 0.85, r));
        iris = mix(iris, vec3(0.20, 0.03, 0.0), smoothstep(0.80, 1.0, r)) * (0.82 + 0.35 * noise(vec2(atan(i.y, i.x) * 6.0, r * 2.0)));
        float pupil = smoothstep(0.06, -0.06, length(i * vec2(2.7, 1.45)) - 1.0);
        vec3 ball = mix(c, mix(iris * (lit * 1.15 + 0.10), vec3(0.004, 0.002, 0.004), pupil), smoothstep(1.06, 0.96, r));
        ball = mix(ball, vec3(1.7), smoothstep(0.30, 0.20, length(i - vec2(-0.32, -0.42))));
        ball += vec3(0.35, 0.40, 0.55) * smoothstep(0.24, 0.10, length(i - vec2(0.36, 0.44)));
        float lid = mix(-1.5, 1.3, look.z) + 0.28 * q.x * q.x;
        vec3 skin = vec3(0.05, 0.36, 0.33) * (lit * 1.1 + 0.03) * (0.72 + 0.35 * smoothstep(-1.0, 0.8, q.y));
        ball = mix(ball, skin, smoothstep(0.06, -0.06, q.y - lid));
        return mix(ball, skin * 0.35, smoothstep(0.10, 0.02, abs(q.y - lid)) * step(0.02, look.z));
    }
    void main() {
        /* Into the gate, and never quite as far as the edge of the pictures. */
        vec2 px = 0.5 * stage + (at - 0.5) * stage * 0.984;
        px = gate.xy + (px - gate.xy) * exp(-3.4 * view.y * view.y);
        vec2 uv = px / stage;
        vec2 drift = vec2(sin(time * 0.11), 0.6 * sin(time * 0.083 + 1.0)) * 0.30;
        uv += (pointer.xy / stage - 0.5 + drift) * view.x * (texture(fields, uv).b - 0.5) * vec2(0.016, 0.010);
        px = uv * stage;
        vec4 field = texture(fields, uv);
        float gust = 0.55 + 0.75 * noise(vec2(time * 0.30 - px.x * 0.0016, 2.0));
        float swing = 0.62 * sin(time * 1.5 + px.x * 0.013 + px.y * 0.006) + 0.38 * sin(time * 2.7 + px.x * 0.031);
        uv += vec2(swing * gust * 10.0, swing * swing * 2.6) * field.g / stage;
        px = uv * stage;

        float come = look.w;
        float way = field.r * 32.0;
        float ragged = way + (clouds(px / 46.0) - 0.5) * 5.2 + (clouds(px / 13.0 + 7.0) - 0.5) * 1.3;
        float awake = max(clamp((come - ragged) / 0.55, 0.0, 1.0), view.w);
        vec4 mask = texture(masks, uv);
        vec3 colour = linear(texture(colours, uv).rgb, 1.0);
        vec3 normal = normalize(texture(normals, uv).rgb * 2.0 - 1.0);
        float far = 1.0 - field.b;
        vec3 c = vec3(0.0);

        if (awake > 0.0) {
            float shadow = 0.80 + 0.36 * smoothstep(0.30, 0.62, clouds(vec2(px.x * 0.0013 + time * 0.018, px.y * 0.0030 + 3.0)));
            vec3 day = linear(texture(suns, uv).rgb, sun_scale) * mix(shadow, 1.0, far * 0.7);
            day += linear(texture(gates, uv).rgb, gate_scale) * tints[3].rgb * light.y * (0.86 + 0.28 * noise(vec2(time * 1.3, 1.0)));
            day += linear(texture(glows, uv).rgb, glow_scale) * (0.85 + 0.30 * sin(time * 0.8 + px.x * 0.011 + px.y * 0.007));
            vec2 p = (px - gate.xy) / gate.zw;
            float hole = mask.b * smoothstep(-1.13, -0.98, p.y);
            if (hole > 0.0)
                day = mix(day, inside_gate(px) * light.y + vec3(0.012, 0.010, 0.040) * (1.0 - light.y), hole);
            vec2 inner = min(px - box.xy, box.zw - px);
            float there = clamp(min(inner.x, inner.y) / 26.0, 0.0, 1.0);
            if (there > 0.0 && light.z > 0.0) {
                vec2 on = (px - box.xy) / (box.zw - box.xy) * vec2(1.0, 0.5);
                float open = length(p * vec2(0.9, 0.7)) + (clouds(px / 38.0 + 30.0) - 0.5) * 0.9;
                float stays = clamp((open - (1.0 - light.z) * 2.2) * 5.0 + 1.0, 0.0, 1.0);
                vec3 dark = linear(texture(lockeds, on).rgb, sun_scale) * mix(shadow, 1.0, 0.3);
                dark += linear(texture(lockeds, on + vec2(0.0, 0.5)).rgb, crystal_scale) * light.w * (0.80 + 0.35 * noise(vec2(time * 1.7, 4.0)));
                day = mix(day, dark, there * stays);
                day += vec3(1.5, 0.55, 1.3) * there * stays * (1.0 - stays) * 3.0;
            }
            float number = number_at(px);
            if (number > 19.5 && number < 21.5)
                day = eye(day, px, int(number - 19.5));
            /* Haze between the hills, and rays that fall in from the right. */
            day += vec3(0.30, 0.13, 0.26) * far * far * 0.30 * mask.r;
            if (mask.r < 1.0)
                day += sky(px, 1.0) * (1.0 - mask.r);
            float ray = (px.x + px.y * 0.72 - 1700.0) / 240.0;
            float rays = clouds(vec2(ray * 1.3, time * 0.035)) * clouds(vec2(ray * 3.7 + 4.0, 8.0 - time * 0.05));
            day += vec3(1.0, 0.70, 0.42) * rays * rays * 0.75 * smoothstep(900.0, 60.0, px.y) * smoothstep(500.0, 1500.0, px.x);
            c = day * awake;
        }
        if (awake < 1.0) {
            float pulse = 0.78 + 0.30 * sin(time * 1.15) + 0.20 * noise(vec2(time * 2.1, 6.0));
            vec3 night = linear(texture(moons, uv).rgb, moon_scale);
            night += linear(texture(crystals, uv).rgb, crystal_scale) * pulse * light.w;
            float fog = clouds(vec2(px.x * 0.0030 + time * 0.050, px.y * 0.008)) * clouds(vec2(px.x * 0.0019 - time * 0.031, px.y * 0.006 + 4.0));
            night += vec3(0.055, 0.014, 0.070) * fog * smoothstep(420.0, 760.0, px.y) * mask.g;
            night += vec3(0.010, 0.003, 0.016) * far * mask.g;
            if (mask.g < 1.0)
                night += sky(px, 0.0) * (1.0 - mask.g);
            /* Just before the life comes the land begins to shine. */
            float soon = exp(-max(ragged - come, 0.0) / 1.3) * step(0.01, come);
            night += (night * 2.2 + vec3(0.10, 0.035, 0.085)) * soon * 0.8;
            c += night * (1.0 - awake);
        }
        if (come > 0.0 && come < 39.0) {
            float edge = (ragged - come) / 0.20;
            c += vec3(1.5, 1.02, 0.36) * exp(-edge * edge) * (0.35 + 0.9 * clouds(px / 30.0 + time * 0.2));
            c += c * 0.42 * awake * exp(-max(come - ragged, 0.0) / 2.4);
        }
        c += beam(px, colour * mix(0.35, 1.0, awake), normal) * max(mask.r, mask.g) * (1.0 - mask.b);
        if (pointer.z > 0.5 && pointer.w > 0.0) {
            float inside = 0.0;
            float beside = 0.0;
            for (int i = 0; i < 12; i++) {
                vec2 to = vec2(cos(float(i) * 0.5236), sin(float(i) * 0.5236));
                inside += is_thing(px + to * 1.2) / 12.0;
                beside = max(beside, max(is_thing(px + to * 3.5), is_thing(px + to * 7.0) * 0.45));
            }
            c += c * 0.32 * inside * pointer.w;
            c += mix(vec3(0.95, 0.25, 0.95), vec3(1.0, 0.80, 0.40), awake) * beside * (1.0 - inside) * 0.70 * pointer.w;
        }
        result = vec4(max(c, 0.0), 1.0);
    });

static const char develop_source[] = COMMON TEXT(
    layout(set = 2, binding = 0) uniform sampler2D scene;
    void main() {
        float away = view.z;
        vec3 c = texture(scene, at).rgb;
        if (away > 0.001) {
            vec3 soft = vec3(0.0);
            for (int i = 0; i < 16; i++) {
                float a = float(i) * 2.39996;
                float r = sqrt((float(i) + 0.5) / 16.0) * 12.0 * away;
                soft += textureLod(scene, at + vec2(cos(a), sin(a)) * r / stage, 2.7 * away).rgb;
            }
            c = mix(c, soft / 16.0, min(away * 3.0, 1.0));
            c = mix(c, c * vec3(0.62, 0.50, 0.72), away * 0.85);
        }
        vec3 bloom = textureLod(scene, at, 2.0).rgb * 0.16 + textureLod(scene, at, 3.0).rgb * 0.22 + textureLod(scene, at, 4.0).rgb * 0.26
                     + textureLod(scene, at, 5.0).rgb * 0.22 + textureLod(scene, at, 6.0).rgb * 0.14;
        c += bloom * bloom / (bloom + 0.8) * 0.34 * (1.0 - 0.5 * away);
        float inside = smoothstep(0.60, 1.0, view.y);
        c = mix(c, vec3(0.7) + tints[2].rgb * 1.6, inside * inside);
        vec2 edge = at - 0.5;
        c *= 1.04 * (1.0 - 0.60 * dot(edge, edge) * (1.0 - inside));
        c = clamp(c * (2.51 * c + 0.03) / (c * (2.43 * c + 0.59) + 0.14), 0.0, 1.0);
        c = mix(c * 12.92, 1.055 * pow(max(c, vec3(1e-5)), vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c));
        result = vec4(c + (hash(at * stage + fract(time)) - 0.5) * 0.010, 1.0);
    });

#undef TEXT
#undef COMMON

#endif
