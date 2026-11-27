#pragma once
#include <atomic>

// ─── Feature toggle flags ──────────────────────────────────────────────────
// All written by JNI from Java FloatingModMenuService toggle callbacks.
// Read by the patched game methods every frame.

namespace feat {
    // [0] Fire rate multiplier (slider 1x–50x)
    std::atomic<float> fire_rate_mult{1.0f};
    std::atomic<bool>  fire_rate_on{false};

    // [1] Explosive bullets – all ranged weapons
    std::atomic<bool>  explosive_bullets{false};

    // [2] Vehicle max speed (slider 20–300 km/h → maps to game units)
    std::atomic<float> vehicle_max_speed{80.0f};   // default ~80
    std::atomic<bool>  vehicle_speed_on{false};

    // [3] Shoot any gun from vehicle
    std::atomic<bool>  shoot_from_car{false};

    // [4] Vehicle invincible while player is inside (player's bullets still blow NPCs)
    std::atomic<bool>  vehicle_invincible{false};

    // [5] Unlimited ammo
    std::atomic<bool>  unlimited_ammo{false};

    // [6] No reload
    std::atomic<bool>  no_reload{false};

    // [7] God mode (player)
    std::atomic<bool>  god_mode{false};

    // [8] Wanted level freeze
    std::atomic<bool>  no_wanted{false};

    // [9] Walk speed multiplier
    std::atomic<float> walk_speed_mult{1.0f};
    std::atomic<bool>  walk_speed_on{false};
}
