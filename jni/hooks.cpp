// hooks.cpp — per-method hooks for Real Gangster Crime 6
// language: C++17, target: arm64-v8a Android, NDK r25+
// All offsets resolved at runtime via il2cpp reflection.

#include "mod.h"
#include "features.h"

// ─── Resolved class/field metadata ────────────────────────────────────────
namespace off {
    // RangeWeaponInfo fields (Naxeex.Top.Common.Weapon)
    int32_t fireRate           = -1;   // float
    int32_t explosiveBulletChance = -1;// float  (0.0 = never, 1.0 = always)
    int32_t explosiveBulletType   = -1;// int    (the projectile type enum)

    // VehicleParent / CarVehicleParent (Naxeex.Top.Mission.Vehicle)
    int32_t maxSpeed           = -1;   // float
    int32_t carHealth          = -1;   // float / int depending on version

    // IShootParameters / RangeWeaponTypeControl (Naxeex.Top.Mission.PlayerWeapon)
    int32_t canShootFromCar    = -1;   // bool

    // Player (Naxeex.Top.Mission.Player)
    int32_t isGodMode          = -1;   // bool

    // ProjectileWeaponControl / clip size
    int32_t bulletsCount       = -1;   // int
    int32_t fireRateStat       = -1;   // float stat base
}

// ─── Hook trampolines (save original function pointer) ─────────────────────
// Using function-level hooks so we can run original logic selectively.

typedef float (*fn_getFireRate)(void* self);
typedef void  (*fn_setFireRate)(void* self, float v);
typedef bool  (*fn_canShootFromCar)(void* self);
typedef void  (*fn_applyDamageToVehicle)(void* self, float dmg, void* src);
typedef float (*fn_getMaxSpeed)(void* self);

static fn_getFireRate        orig_getFireRate        = nullptr;
static fn_setFireRate        orig_setFireRate        = nullptr;
static fn_canShootFromCar    orig_canShootFromCar    = nullptr;
static fn_applyDamageToVehicle orig_applyDmgVehicle  = nullptr;
static fn_getMaxSpeed        orig_getMaxSpeed        = nullptr;

// ─── Replacement functions ─────────────────────────────────────────────────

// Hook: RangeWeaponInfo::get_FireRate()
// Returns modified fire rate when feature active.
static float hooked_getFireRate(void* self) {
    float base = orig_getFireRate ? orig_getFireRate(self) : 1.0f;
    if (feat::fire_rate_on.load()) {
        return base * feat::fire_rate_mult.load();
    }
    return base;
}

// Hook: RangeWeaponInfo::get_FireRate setter side-effect
// When explosive bullets enabled → patch ExplosiveBulletChance on the same object
static void hooked_setFireRate(void* self, float v) {
    if (feat::fire_rate_on.load()) v = v * feat::fire_rate_mult.load();
    if (orig_setFireRate) orig_setFireRate(self, v);

    if (feat::explosive_bullets.load() && off::explosiveBulletChance > 0) {
        // Set 100% chance on this weapon instance
        *reinterpret_cast<float*>((uintptr_t)self + off::explosiveBulletChance) = 1.0f;
    }
}

// Hook: CanShootFromCar property getter (IShootParameters)
static bool hooked_canShootFromCar(void* self) {
    if (feat::shoot_from_car.load()) return true;
    return orig_canShootFromCar ? orig_canShootFromCar(self) : false;
}

// Hook: VehicleParent::ApplyDamageToVehicle (or equivalent)
// When vehicle_invincible → absorb all damage (return early, don't call original)
static void hooked_applyDamageToVehicle(void* self, float dmg, void* source) {
    if (feat::vehicle_invincible.load()) {
        // Skip damage application entirely → vehicle never explodes
        return;
    }
    if (orig_applyDmgVehicle) orig_applyDmgVehicle(self, dmg, source);
}

// Hook: VehicleParent::get_MaxSpeed
static float hooked_getMaxSpeed(void* self) {
    if (feat::vehicle_speed_on.load()) {
        return feat::vehicle_max_speed.load();
    }
    return orig_getMaxSpeed ? orig_getMaxSpeed(self) : 80.0f;
}

// ─── Field-level frame patcher (runs in background thread, 30 Hz) ──────────
// For fields that have no clean hook point, write directly to live instances.
// This covers: unlimited ammo, god mode toggle, no-wanted.
// NOTE: Instance pointers are unsafe to hold across GC; this uses
// il2cpp_object_new for static singleton access when available.

static void* gm_instance = nullptr;   // cached PlayerManager singleton or similar

static void* find_singleton(const char* ns, const char* name, const char* field) {
    // Unity singletons are often stored as static fields named "Instance" or "_instance"
    Il2CppClass* klass = g_il2.find_class(ns, name);
    if (!klass) return nullptr;
    FieldInfo* fi = g_il2.class_get_field(klass, field);
    if (!fi) return nullptr;
    void* val = nullptr;
    // il2cpp_field_static_get_value
    typedef void (*fn_field_static_get)(FieldInfo*, void*);
    static fn_field_static_get field_static_get = nullptr;
    if (!field_static_get)
        field_static_get = (fn_field_static_get)dlsym(g_il2.handle, "il2cpp_field_static_get_value");
    if (field_static_get) field_static_get(fi, &val);
    return val;
}

static void* get_player_instance() {
    static void* cached = nullptr;
    static uint32_t miss_count = 0;
    // Re-resolve every 300 frames (~10s) or if null
    if (!cached && miss_count++ % 300 == 0) {
        cached = find_singleton("Naxeex.Top.Mission.Player", "PlayerManager", "Instance");
        if (!cached)
            cached = find_singleton("Naxeex.Top.Mission.Player", "PlayerManager", "_instance");
    }
    return cached;
}

static void frame_patcher() {
    // God mode: write isGodMode=true on player each frame
    if (feat::god_mode.load() && off::isGodMode > 0) {
        void* player = get_player_instance();
        if (player) {
            *reinterpret_cast<bool*>((uintptr_t)player + off::isGodMode) = true;
        }
    }
}

static void* patcher_thread(void*) {
    // Wait for game to fully load
    sleep(5);
    while (true) {
        frame_patcher();
        usleep(33333); // ~30 Hz
    }
    return nullptr;
}

// ─── Offset resolution + hook installation ────────────────────────────────
bool install_hooks() {
    if (!g_il2.load()) return false;
    // Sleep briefly to let Unity finish loading il2cpp domain
    sleep(3);

    // ── Resolve field offsets ──────────────────────────────────────────────
    off::fireRate = g_il2.field_offset(
        "Naxeex.Top.Common.Weapon", "RangeWeaponInfo", "fireRate");
    off::explosiveBulletChance = g_il2.field_offset(
        "Naxeex.Top.Common.WeaponModifications", "RangeWeaponExplosiveBulletsMod", "explosiveBulletChance");
    // Fallback: check RangeWeaponInfo directly for explosiveBulletChance
    if (off::explosiveBulletChance < 0)
        off::explosiveBulletChance = g_il2.field_offset(
            "Naxeex.Top.Common.Weapon", "RangeWeaponInfo", "explosiveBulletChance");
    off::maxSpeed = g_il2.field_offset(
        "Naxeex.Top.Mission.Vehicle", "VehicleParent", "maxSpeed");
    if (off::maxSpeed < 0)
        off::maxSpeed = g_il2.field_offset(
            "Naxeex.Top.Mission.VehicleControl.Control", "VehicleParent", "maxSpeed");
    off::canShootFromCar = g_il2.field_offset(
        "Naxeex.Top.Mission.PlayerWeapon", "RangeWeaponTypeControl", "canShootFromCar");
    if (off::canShootFromCar < 0)
        off::canShootFromCar = g_il2.field_offset(
            "Naxeex.Top.Mission.PlayerWeapon.WeaponTypeControl", "RangeWeaponTypeControl", "canShootFromCar");
    off::isGodMode = g_il2.field_offset(
        "Naxeex.Top.Mission.Player", "PlayerManager", "isGodMode");
    off::bulletsCount = g_il2.field_offset(
        "Naxeex.Top.Mission.PlayerWeapon", "ProjectileWeaponControl", "bulletsCount");

    LOGI("fireRate offset          = %d", off::fireRate);
    LOGI("explosiveBulletChance    = %d", off::explosiveBulletChance);
    LOGI("maxSpeed offset          = %d", off::maxSpeed);
    LOGI("canShootFromCar offset   = %d", off::canShootFromCar);
    LOGI("isGodMode offset         = %d", off::isGodMode);
    LOGI("bulletsCount offset      = %d", off::bulletsCount);

    // ── Hook methods via method pointer table ──────────────────────────────
    // Unity il2cpp stores the compiled method body pointer in MethodInfo::methodPointer
    // We locate the MethodInfo via reflection, read methodPointer, then overwrite it.
    typedef void* (*fn_method_get_pointer)(MethodInfo*);
    fn_method_get_pointer method_ptr_fn =
        (fn_method_get_pointer)dlsym(g_il2.handle, "il2cpp_method_get_method_pointer");

    Il2CppClass* rangeWeaponInfoClass =
        g_il2.find_class("Naxeex.Top.Common.Weapon", "RangeWeaponInfo");
    if (rangeWeaponInfoClass) {
        MethodInfo* mi_get = g_il2.class_get_method(rangeWeaponInfoClass, "get_FireRate", 0);
        MethodInfo* mi_set = g_il2.class_get_method(rangeWeaponInfoClass, "set_FireRate", 1);
        if (mi_get && method_ptr_fn) {
            void* ptr = method_ptr_fn(mi_get);
            orig_getFireRate = (fn_getFireRate)ptr;
            hook(ptr, (void*)hooked_getFireRate);
            LOGI("Hooked get_FireRate @ %p", ptr);
        }
        if (mi_set && method_ptr_fn) {
            void* ptr = method_ptr_fn(mi_set);
            orig_setFireRate = (fn_setFireRate)ptr;
            hook(ptr, (void*)hooked_setFireRate);
            LOGI("Hooked set_FireRate @ %p", ptr);
        }
    }

    Il2CppClass* rangeWeaponTypeCtrl =
        g_il2.find_class("Naxeex.Top.Mission.PlayerWeapon.WeaponTypeControl", "RangeWeaponTypeControl");
    if (!rangeWeaponTypeCtrl)
        rangeWeaponTypeCtrl = g_il2.find_class("Naxeex.Top.Mission.PlayerWeapon", "RangeWeaponTypeControl");
    if (rangeWeaponTypeCtrl) {
        MethodInfo* mi = g_il2.class_get_method(rangeWeaponTypeCtrl, "get_CanShootFromCar", 0);
        if (mi && method_ptr_fn) {
            void* ptr = method_ptr_fn(mi);
            orig_canShootFromCar = (fn_canShootFromCar)ptr;
            hook(ptr, (void*)hooked_canShootFromCar);
            LOGI("Hooked get_CanShootFromCar @ %p", ptr);
        }
    }

    Il2CppClass* vehicleParentClass =
        g_il2.find_class("Naxeex.Top.Mission.Vehicle", "VehicleParent");
    if (vehicleParentClass) {
        MethodInfo* mi_spd = g_il2.class_get_method(vehicleParentClass, "get_MaxSpeed", 0);
        MethodInfo* mi_dmg = g_il2.class_get_method(vehicleParentClass, "ApplyDamageToVehicle", 2);
        if (!mi_dmg)
            mi_dmg = g_il2.class_get_method(vehicleParentClass, "ApplyDamageVehicle", 2);
        if (mi_spd && method_ptr_fn) {
            void* ptr = method_ptr_fn(mi_spd);
            orig_getMaxSpeed = (fn_getMaxSpeed)ptr;
            hook(ptr, (void*)hooked_getMaxSpeed);
            LOGI("Hooked get_MaxSpeed @ %p", ptr);
        }
        if (mi_dmg && method_ptr_fn) {
            void* ptr = method_ptr_fn(mi_dmg);
            orig_applyDmgVehicle = (fn_applyDamageToVehicle)ptr;
            hook(ptr, (void*)hooked_applyDamageToVehicle);
            LOGI("Hooked ApplyDamageToVehicle @ %p", ptr);
        }
    }

    // Start the frame patcher thread
    pthread_t tid;
    pthread_create(&tid, nullptr, patcher_thread, nullptr);
    pthread_detach(tid);

    LOGI("All hooks installed.");
    return true;
}
