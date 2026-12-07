#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float uPhase;    // monotonically increasing vsync-driven fluid clock
    float uMode;     // 0.0 = Power Saver, 1.0 = Balanced, 2.0 = Performance
    float uEnergy;   // live real CPU/RAM/GPU load (0.0..1.0)
    float uAspect;   // width / height
};

float waveHeight(float x, float t, float idx, float amp, float turb) {
    float p = idx * 1.47;
    // Smooth domain warp gives organic 3D silk folding
    float xw = x + sin(x * (2.6 + idx * 0.45) - t * (0.65 + idx * 0.08) + p) * 0.065 * turb;

    float w1 = sin(xw * (4.6 + idx * 0.85) + t * (1.05 + idx * 0.14) + p);
    float w2 = sin(xw * (7.8 - idx * 0.60) - t * (0.82 + idx * 0.11) + p * 1.7) * (0.42 + 0.16 * turb);
    float w3 = cos(xw * (11.5 + idx * 1.1) + t * (1.35 - idx * 0.09) - p * 0.8) * (0.16 * turb);

    // Performance mode adds subtle energetic high-frequency harmonic ripple
    float w4 = sin(xw * 18.0 - t * 2.4 + p * 2.3) * 0.06 * max(0.0, uMode - 1.0) * (0.5 + 0.5 * uEnergy);

    float env = 0.24 + 0.76 * pow(sin(clamp(x, 0.0, 1.0) * 3.14159265), 0.72);
    return (w1 + w2 + w3 + w4) * amp * env;
}

void main() {
    vec2 uv = qt_TexCoord0;
    float x = uv.x;
    float y = (uv.y - 0.5) * 2.0; // -1.0 .. +1.0

    float m = clamp(uMode, 0.0, 2.0);
    float wSaver = clamp(1.0 - m, 0.0, 1.0);
    float wBal   = clamp(1.0 - abs(m - 1.0), 0.0, 1.0);
    float wPerf  = clamp(m - 1.0, 0.0, 1.0);

    // ── Mode-reactive palette (Power Saver -> Balanced -> Performance) ───────
    vec3 colL = wSaver * vec3(0.05, 0.50, 0.74)
              + wBal   * vec3(0.14, 0.56, 1.00)
              + wPerf  * vec3(0.42, 0.28, 1.00);

    vec3 colM = wSaver * vec3(0.12, 0.36, 0.80)
              + wBal   * vec3(0.48, 0.26, 0.98)
              + wPerf  * vec3(0.88, 0.20, 0.98);

    vec3 colR = wSaver * vec3(0.18, 0.64, 0.78)
              + wBal   * vec3(0.70, 0.32, 1.00)
              + wPerf  * vec3(1.00, 0.30, 0.76);

    vec3 colSpec = wSaver * vec3(0.68, 0.94, 1.00)
                 + wBal   * vec3(0.88, 0.85, 1.00)
                 + wPerf  * vec3(1.00, 0.90, 1.00);

    // ── Mode-reactive fluid dynamics + live hardware load modulation ─────────
    float load = clamp(uEnergy, 0.0, 1.0);
    float ampScale  = (wSaver * 0.20 + wBal * 0.34 + wPerf * 0.46) + load * 0.11;
    float turb      = (wSaver * 0.22 + wBal * 0.58 + wPerf * 1.15) + load * 0.25;
    float glowBoost = (wSaver * 0.78 + wBal * 1.12 + wPerf * 1.48) + load * 0.24;
    float sparkVis  = (wSaver * 0.14 + wBal * 0.58 + wPerf * 1.25) + load * 0.25;

    float edgeX = smoothstep(0.0, 0.12, x) * smoothstep(1.0, 0.88, x);
    float edgeY = smoothstep(1.0, 0.16, abs(y));

    // Horizontal gradient across the fluid stream
    vec3 baseGrad = x < 0.5
        ? mix(colL, colM, smoothstep(0.0, 0.5, x))
        : mix(colM, colR, smoothstep(0.5, 1.0, x));

    vec3 col = vec3(0.0);

    // Soft internal ambient core illumination
    float coreDist = length(vec2((x - 0.5) * 1.35, y * 1.25));
    col += baseGrad * exp(-coreDist * coreDist * 2.6) * 0.26 * glowBoost;

    // ── 5 Intertwined Volumetric Translucent Silk-Liquid Ribbons ─────────────
    for (int i = 0; i < 5; ++i) {
        float fi = float(i);
        float layerAmp = ampScale * (0.72 + 0.14 * sin(fi * 1.9 + 0.5));
        float yc = waveHeight(x, uPhase, fi, layerAmp, turb);
        float d  = y - yc;

        // Organic twisting silk width along X
        float twist = 0.5 + 0.5 * sin(x * (4.2 + fi * 1.1) + uPhase * (0.75 - fi * 0.09) + fi * 2.1);
        float thick = (0.045 + (0.095 + 0.045 * wPerf) * twist) * (0.35 + 0.65 * edgeX);

        // Volumetric soft liquid body + silky Gaussian core
        float softBody = exp(-abs(d) / (thick * 1.55)) * 0.20;
        float silkCore = exp(-pow(d / max(0.018, thick * 0.52), 2.0)) * 0.34;

        // Refractive bright caustic filament along upper crest of each ribbon
        float crestD = d - thick * 0.34 * (1.0 - 0.4 * mod(fi, 2.0));
        float causticSharp = mix(54.0, 38.0, wPerf);
        float caustic = exp(-abs(crestD) * causticSharp) * (0.42 + 0.24 * twist);

        // Subtle per-layer hue shift so crossing silk ribbons refract realistically
        vec3 layerCol = mix(baseGrad, (mod(fi, 2.0) < 0.5 ? colL : colR), 0.28);

        col += layerCol * (softBody + silkCore) * (0.65 + 0.35 * glowBoost);
        col += mix(layerCol, colSpec, 0.72) * caustic * glowBoost;
    }

    // ── Drifting Luminous Energy Micro-Sparks (mode + load reactive) ─────────
    for (int p = 0; p < 7; ++p) {
        float fp = float(p);
        float speedP = 0.065 + mod(fp * 0.023, 0.06);
        float px = fract(fp * 0.153 + uPhase * speedP);
        float pyCenter = waveHeight(px, uPhase, mod(fp, 3.0), ampScale * 0.85, turb);
        float py = 0.5 + (pyCenter + sin(uPhase * 1.7 + fp * 2.3) * 0.14) * 0.5;

        vec2 delta = vec2((x - px) * uAspect, uv.y - py);
        float dist = length(delta);
        float fadeP = sin(px * 3.14159265);
        float twinkle = 0.55 + 0.45 * sin(uPhase * 3.2 + fp * 4.1);
        float spark = exp(-dist * 34.0) * 0.95 + exp(-dist * 11.0) * 0.22;

        col += mix(colSpec, baseGrad, 0.25) * spark * fadeP * twinkle * sparkVis * 0.65;
    }

    // Apply smooth border vignette
    col *= edgeX * edgeY;

    // Silky HDR highlight rolloff (preserves luminous lilac/white crests without harsh clipping)
    col = col / (1.0 + col * 0.34);

    float alpha = clamp(max(col.r, max(col.g, col.b)) * 1.35, 0.0, 1.0);
    fragColor = vec4(col, alpha) * qt_Opacity;
}

