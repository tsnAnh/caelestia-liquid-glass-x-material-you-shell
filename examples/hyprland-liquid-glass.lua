-- Load after `local scheme = require("scheme.current")` is available.
local hyprglassPath = os.getenv("HOME") .. "/.local/lib/hyprland/hyprglass.so"
hl.plugin.load(hyprglassPath)

if hl.plugin.hyprglass then
    local hg = hl.plugin.hyprglass

    hg.preset("caelestia", {
        inherits = "clear",
        blur_strength = 2.0,
        blur_iterations = 5,
        lens_distortion = 0.16,
        refraction_strength = 0.0,
        chromatic_aberration = 0.0,
        fresnel_strength = 0.55,
        specular_strength = 0.8,
        glass_opacity = 0.84,
        edge_thickness = 0.06,
        tint_color = tonumber(scheme.background .. "A0", 16),
        light = {
            brightness = 1.12,
            contrast = 1.0,
            saturation = 1.0,
            adaptive_boost = 0.04,
        },
    })

    hg.config({
        default_theme = "light",
        default_preset = "caelestia",
        layers = { enabled = true },
    })

    hg.layer("quickshell", { preset = "caelestia", mask_threshold = 0.01 })
    hg.layer("caelestia-drawers", { preset = "caelestia", mask_threshold = 0.01 })
end
