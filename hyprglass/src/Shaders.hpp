// Auto-generated shader header - Do not edit!
#pragma once

#include <unordered_map>
#include <string>

inline const std::unordered_map<std::string, const char*> SHADERS = {
    {"liquidglass.frag", R"GLSL(
#version 300 es
precision highp float;

/*
 * Apple-style Liquid Glass Fragment Shader — Thick-glass refraction model
 *
 * The window is modeled as a thick convex glass slab:
 *   - Center: flat surface → clean frosted blur, no distortion
 *   - Edges: curved surface → refraction pulls in content from beyond
 *     the window boundary, creating natural color bleeding
 *
 * Rendering layers:
 * 1. Edge refraction via smooth outward direction + exponential proximity
 * 2. Chromatic aberration (per-channel refraction scale)
 * 3. Edge raw-texture blend for vivid color pickup
 * 4. Subtle center dome lens magnification
 * 5. Frosted tint (brightness boost + desaturation)
 * 6. Configurable color tint overlay
 * 7. Fresnel edge glow
 * 8. Specular highlight (top)
 * 9. Inner shadow (bottom rim)
 */

uniform sampler2D tex;
uniform vec2 fullSize;
uniform float radius;
uniform vec2 uvPadding;

uniform float refractionStrength;
uniform float chromaticAberration;
uniform float fresnelStrength;
uniform float specularStrength;
uniform float glassOpacity;
uniform float edgeThickness;
uniform vec3 tintColor;
uniform float tintAlpha;
uniform float lensDistortion;
uniform float brightness;
uniform float contrast;
uniform float saturation;
uniform float vibrancy;
uniform float vibrancyDarkness;
uniform float adaptiveDim;
uniform float adaptiveBoost;
uniform float roundingPower;

uniform sampler2D rawTex;
uniform int useRawRefraction;
uniform sampler2D maskTex;
uniform int useMask;
uniform vec2 maskUVOffset;
uniform vec2 maskUVScale;
uniform float maskAlphaThreshold;

in vec2 v_texcoord;
layout(location = 0) out vec4 fragColor;

// ============================================================================
// TEXTURE SAMPLING (window UV -> padded texture UV)
// ============================================================================

vec2 toTexUV(vec2 wuv) {
    return wuv * (1.0 - 2.0 * uvPadding) + uvPadding;
}

vec4 sampleBlurred(vec2 wuv) {
    vec2 tuv = toTexUV(wuv);
    return texture(tex, clamp(tuv, 0.001, 0.999));
}

vec4 sampleRaw(vec2 wuv) {
    vec2 tuv = toTexUV(wuv);
    return texture(rawTex, clamp(tuv, 0.001, 0.999));
}

// ============================================================================
// SDF
// ============================================================================

float lpNorm(vec2 v, float p) {
    return pow(pow(abs(v.x), p) + pow(abs(v.y), p), 1.0 / p);
}

float getRoundedBoxSDF(vec2 uv, float r) {
    vec2 p = (uv - 0.5) * fullSize;
    vec2 halfSize = fullSize * 0.5;
    float clampedR = min(r, min(halfSize.x, halfSize.y));
    vec2 q = abs(p) - halfSize + clampedR;
    return min(max(q.x, q.y), 0.0) + lpNorm(max(q, 0.0), roundingPower) - clampedR;
}

float getCornerSDF(vec2 uv) {
    return getRoundedBoxSDF(uv, radius);
}

// ============================================================================
// REFRACTION DIRECTION
// Pixel-space direction toward window center — perfectly smooth everywhere,
// no SDF gradient needed. On straight edges the perpendicular pixel distance
// dominates, giving approximately edge-normal direction. At corners it
// naturally follows the diagonal.
// ============================================================================

vec2 refractionDir(vec2 uv) {
    vec2 toCenterPx = (vec2(0.5) - uv) * fullSize;
    float len = length(toCenterPx);
    return len > 0.1 ? toCenterPx / len : vec2(0.0);
}

// ============================================================================
// MAIN — Thick-glass refraction model
// ============================================================================

void main() {
    vec2 uv = v_texcoord;

    // Layers only: sample the temp FBO to get the rendered surface pixel.
    // Discard fully transparent fragments so glass only covers visible content.
    // For windows, hasMask is false and this block is skipped entirely.
    vec4 surfacePixel = vec4(0.0);
    bool hasMask = (useMask == 1);
    vec2 maskUV = uv * maskUVScale + maskUVOffset;
    if (hasMask) {
        surfacePixel = texture(maskTex, clamp(maskUV, 0.001, 0.999));
        if (surfacePixel.a < maskAlphaThreshold) discard;
    }

    float cornerSdf = getCornerSDF(uv);

    if (cornerSdf > 0.0) {
        discard;
    }

    float cornerAlpha = 1.0 - smoothstep(-1.5, 0.5, cornerSdf);
    if (cornerAlpha < 0.001) discard;

    float minDim = min(fullSize.x, fullSize.y);
    float bezelWidthPx = edgeThickness * minDim;

    // ========================================
    // EDGE PROXIMITY + DIRECTION
    // edgeProximity: 1.0 at boundary, exponential decay inward
    // inwardDir: pixel-space direction toward center (smooth everywhere)
    // ========================================
    float edgeProximity = exp(cornerSdf / bezelWidthPx);
    vec2 inwardDir = refractionDir(uv);

    // Layer surfaces such as Caelestia are fullscreen even when their visible
    // panels are not. Derive edges from the rendered alpha mask so refraction
    // follows each panel instead of the monitor boundary.
    if (hasMask) {
        edgeProximity = 0.0;
        vec2 maskDirection = vec2(0.0);
        vec2 maskPixel = maskUVScale / fullSize;
        const float edgeSearchStepPx = 4.5;
        const float edgeSearchRadiusPx = 72.0;
        float nearestOutsidePx = edgeSearchRadiusPx + edgeSearchStepPx;

        for (int i = 1; i <= 16; ++i) {
            float distancePx = float(i) * edgeSearchStepPx;
            vec2 stepUV = maskPixel * distancePx;
            vec2 diagonalUV = stepUV * 0.70710678;
            float outsideLeft = 1.0 - step(maskAlphaThreshold, texture(maskTex, clamp(maskUV - vec2(stepUV.x, 0.0), 0.001, 0.999)).a);
            float outsideRight = 1.0 - step(maskAlphaThreshold, texture(maskTex, clamp(maskUV + vec2(stepUV.x, 0.0), 0.001, 0.999)).a);
            float outsideTop = 1.0 - step(maskAlphaThreshold, texture(maskTex, clamp(maskUV - vec2(0.0, stepUV.y), 0.001, 0.999)).a);
            float outsideBottom = 1.0 - step(maskAlphaThreshold, texture(maskTex, clamp(maskUV + vec2(0.0, stepUV.y), 0.001, 0.999)).a);
            float outsideTopLeft = 1.0 - step(maskAlphaThreshold, texture(maskTex, clamp(maskUV - diagonalUV, 0.001, 0.999)).a);
            float outsideTopRight = 1.0 - step(maskAlphaThreshold, texture(maskTex, clamp(maskUV + vec2(diagonalUV.x, -diagonalUV.y), 0.001, 0.999)).a);
            float outsideBottomLeft = 1.0 - step(maskAlphaThreshold, texture(maskTex, clamp(maskUV + vec2(-diagonalUV.x, diagonalUV.y), 0.001, 0.999)).a);
            float outsideBottomRight = 1.0 - step(maskAlphaThreshold, texture(maskTex, clamp(maskUV + diagonalUV, 0.001, 0.999)).a);
            vec2 direction = vec2(outsideLeft - outsideRight, outsideTop - outsideBottom) + 0.70710678 * vec2(
                outsideTopLeft + outsideBottomLeft - outsideTopRight - outsideBottomRight,
                outsideTopLeft + outsideTopRight - outsideBottomLeft - outsideBottomRight
            );

            if (dot(direction, direction) > 0.0) {
                float proximity = 1.0 - float(i - 1) / 16.0;
                nearestOutsidePx = min(nearestOutsidePx, distancePx);
                maskDirection += direction * proximity;
            }
        }

        if (dot(maskDirection, maskDirection) > 0.0) {
            inwardDir = normalize(maskDirection);
            float insidePx = max(nearestOutsidePx - edgeSearchStepPx, 0.0);
            float outsidePx = nearestOutsidePx;
            for (int i = 0; i < 6; ++i) {
                float midpointPx = (insidePx + outsidePx) * 0.5;
                float sampleAlpha = texture(maskTex, clamp(maskUV - inwardDir * maskPixel * midpointPx, 0.001, 0.999)).a;
                if (sampleAlpha < maskAlphaThreshold)
                    outsidePx = midpointPx;
                else
                    insidePx = midpointPx;
            }
            edgeProximity = clamp(1.0 - outsidePx / edgeSearchRadiusPx, 0.0, 1.0);
        }
    }

    // ========================================
    // EDGE REFRACTION
    // Offset sampling UV inward (toward center) at edges — like looking
    // through the curved thick edge of a glass slab. This compresses
    // and distorts what's already behind the window, without reaching
    // beyond the window boundary.
    // ========================================
    float refractionPx = hasMask ? min(refractionStrength * 50.0, 52.0) : refractionStrength * 50.0;
    float refractionMag = edgeProximity * refractionPx;
    if (hasMask) {
        float edgeLimit = 1000000.0;
        if (abs(inwardDir.x) > 0.001) {
            float availableX = inwardDir.x < 0.0 ? uv.x * fullSize.x : (1.0 - uv.x) * fullSize.x;
            edgeLimit = min(edgeLimit, availableX / abs(inwardDir.x));
        }
        if (abs(inwardDir.y) > 0.001) {
            float availableY = inwardDir.y < 0.0 ? uv.y * fullSize.y : (1.0 - uv.y) * fullSize.y;
            edgeLimit = min(edgeLimit, availableY / abs(inwardDir.y));
        }
        refractionMag = min(refractionMag, max(edgeLimit - 1.0, 0.0));
    }
    vec2 baseOffset = inwardDir * refractionMag / fullSize;

    // ========================================
    // CHROMATIC ABERRATION — per-channel refraction scale
    // Blue refracts more than red → natural spectral fringing at edges.
    // ========================================
    float chromaSpread = chromaticAberration * 0.35;
    vec2 offsetR = baseOffset * (1.0 - chromaSpread);
    vec2 offsetG = baseOffset;
    vec2 offsetB = baseOffset * (1.0 + chromaSpread);

    // ========================================
    // CENTER DOME LENS (subtle magnification in the flat interior)
    // Fades near edges so it doesn't interfere with edge refraction.
    // ========================================
    vec2 domeUV = vec2(0.0);
    if (lensDistortion > 0.001) {
        vec2 c = (uv - 0.5) * 2.0;
        vec2 dGrad = vec2(
            -4.0 * c.x * (1.0 - c.y * c.y),
            -4.0 * c.y * (1.0 - c.x * c.x)
        );
        float lensMaxPx = lensDistortion * minDim * 0.006;
        float lensFade = 1.0 - edgeProximity;
        domeUV = dGrad * lensMaxPx * lensFade / fullSize;
    }

    // ========================================
    // BACKGROUND SAMPLING
    // Blurred scene fills the pane; raw scene is mixed only near mask edges
    // so refraction bends recognizable content instead of another soft layer.
    // ========================================
    vec3 color;
    vec2 uvR = uv + offsetR + domeUV;
    vec2 uvG = uv + offsetG + domeUV;
    vec2 uvB = uv + offsetB + domeUV;

    if (chromaticAberration > 0.001 && edgeProximity > 0.01) {
        color.r = sampleBlurred(uvR).r;
        color.g = sampleBlurred(uvG).g;
        color.b = sampleBlurred(uvB).b;
    } else {
        color = sampleBlurred(uvG).rgb;
    }

    if (useRawRefraction == 1 && edgeProximity > 0.01) {
        vec3 rawColor;
        if (chromaticAberration > 0.001) {
            rawColor.r = sampleRaw(uvR).r;
            rawColor.g = sampleRaw(uvG).g;
            rawColor.b = sampleRaw(uvB).b;
        } else {
            rawColor = sampleRaw(uvG).rgb;
        }
        color = mix(color, rawColor, edgeProximity);
    }
    // ========================================
    // FROSTED TINT (per-theme tone mapping)
    // ========================================
    float blurredLum = dot(color, vec3(0.2126, 0.7152, 0.0722));

    // Frosted desaturation
    color = mix(vec3(blurredLum), color, saturation);

    // Tight smoothstep range maps the blur-compressed luminance (~0.3-0.7)
    // to the full [0,1] adaptive range, creating visible per-region differentiation
    float lumCurve = smoothstep(0.25, 0.55, blurredLum);

    // Dim: multiplicative — effective at darkening bright areas
    color *= brightness * (1.0 - adaptiveDim * lumCurve);

    // Boost: additive lift — multiplicative can't brighten near-black content
    color += vec3(adaptiveBoost * (1.0 - lumCurve) * 0.5);

    // Contrast (pivot around midpoint)
    color = mix(vec3(0.5), color, contrast);

    // Vibrancy (selective saturation boost scaled by existing saturation)
    float currentLum = dot(color, vec3(0.2126, 0.7152, 0.0722));
    float sat = max(color.r, max(color.g, color.b)) - min(color.r, min(color.g, color.b));
    float darkFactor = 1.0 - vibrancyDarkness * (1.0 - blurredLum);
    color = mix(vec3(currentLum), color, 1.0 + vibrancy * sat * darkFactor);

    // ========================================
    // COLOR TINT OVERLAY
    // ========================================
    color = mix(color, tintColor, tintAlpha);

    // ========================================
    // FRESNEL RIM GLOW (edge zone)
    // ========================================
    if (fresnelStrength > 0.001) {
        float fresnel = edgeProximity * edgeProximity * fresnelStrength * 0.15;
        color += vec3(1.0) * fresnel;
    }

    // ========================================
    // SPECULAR — subtle top highlight (edge zone)
    // ========================================
    if (specularStrength > 0.001) {
        float topBias = pow(max(1.0 - uv.y, 0.0), 2.0);
        float spec = topBias * edgeProximity * edgeProximity * specularStrength * 0.08;
        color += vec3(1.0, 0.99, 0.97) * spec;
    }


    float glassA = glassOpacity * cornerAlpha;

    if (hasMask) {
        // Layers only: composite the rendered surface over the glass effect
        // in a single pass. surfacePixel is premultiplied alpha from Hyprland's
        // surface rendering, so we unpremultiply before the 'over' blend.
        float sourceA = surfacePixel.a;
        // Preserve low-alpha selection and hover indicators; Caelestia's shared
        // panel mask fill is kept nearly transparent in shell configuration.
        float surfA = sourceA;
        vec3 surfRGB = sourceA > 0.001 ? surfacePixel.rgb / sourceA : vec3(0.0);

        float compA = surfA + glassA * (1.0 - surfA);
        vec3 compRGB = compA > 0.001
            ? (surfRGB * surfA + color * glassA * (1.0 - surfA)) / compA
            : vec3(0.0);

        // Hyprland's compositor expects premultiplied alpha (blend GL_ONE, GL_ONE_MINUS_SRC_ALPHA).
        fragColor = vec4(compRGB * compA, compA);
    } else {
        // Windows: output the glass effect alone, surface is rendered separately by Hyprland.
        // Premultiplied: without this, a fading window's glass keeps full RGB contribution
        // because the GL_ONE source factor adds raw color regardless of alpha.
        fragColor = vec4(color * glassA, glassA);
    }
}
)GLSL"},

    {"gaussianblur.frag", R"GLSL(
#version 300 es
precision highp float;

uniform sampler2D tex;
uniform vec2 direction; // (1.0/width, 0.0) for horizontal, (0.0, 1.0/height) for vertical
uniform float blurRadius; // kernel radius in pixels

in vec2 v_texcoord;
layout(location = 0) out vec4 fragColor;

void main() {
    // Compute sigma from radius (covers ~3 sigma)
    float sigma = max(blurRadius / 3.0, 0.001);
    float invSigma2 = -0.5 / (sigma * sigma);

    int samples = min(int(ceil(blurRadius)), 24);

    // Center tap
    float w0 = 1.0;
    vec4 result = texture(tex, v_texcoord) * w0;
    float totalWeight = w0;

    // Linear sampling: pair adjacent taps (i, i+1) into a single bilinear fetch.
    // The interpolated offset between two texels yields their weighted average
    // in one texture() call, halving the total tap count.
    for (int i = 1; i <= samples; i += 2) {
        float x1 = float(i);
        float x2 = float(i + 1);
        float w1 = exp(x1 * x1 * invSigma2);
        float w2 = (i + 1 <= samples) ? exp(x2 * x2 * invSigma2) : 0.0;
        float wSum = w1 + w2;
        if (wSum < 0.0001) continue;

        // Offset biased toward the heavier weight
        float offset = (x1 * w1 + x2 * w2) / wSum;

        result += texture(tex, v_texcoord + direction * offset) * wSum;
        result += texture(tex, v_texcoord - direction * offset) * wSum;
        totalWeight += 2.0 * wSum;
    }

    fragColor = result / totalWeight;
}
)GLSL"},
};
