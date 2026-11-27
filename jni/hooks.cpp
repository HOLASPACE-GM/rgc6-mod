#include "mod.h"
#include "features.h"

namespace off {
    int32_t fireRate           = -1;
    int32_t explosiveBullet    = -1;
    int32_t maxSpeed           = -1;
    int32_t canShootFromCar    = -1;
    int32_t isGodMode          = -1;
    int32_t bulletsCount       = -1;
}

typedef float (*fn_getFireRate)(void*);
typedef bool  (*fn_canShoot)(void*);
typedef void  (*fn_applyDmg)(void*, float, void*);
typedef float (*fn_getSpeed)(void*);

static fn_getFireRate  orig_fire  = nullptr;
static fn_canShoot     orig_shoot = nullptr;
static fn_applyDmg     orig_dmg   = nullptr;
static fn_getSpeed     orig_speed = nullptr;

static float hook_getFireRate(void* self) {
    float base = orig_fire ? orig_fire(self) : 1.0f;
    if (atomic_load(&fire_rate_on))
        return base * atomic_load(&fire_rate_mult);
    return base;
}

static bool hook_canShoot(void* self) {
    if (atomic_load(&shoot_from_car)) return true;
    return orig_shoot ? orig_shoot(self) : false;
}

static void hook_applyDmg(void* self, float dmg, void* src) {
    if (atomic_load(&veh_invincible)) return;
    if (orig_dmg) orig_dmg(self, dmg, src);
}

static float hook_getSpeed(void* self) {
    if (atomic_load(&veh_speed_on))
        return atomic_load(&veh_max_speed);
    return orig_speed ? orig_speed(self) : 80.0f;
}

static void* patcher(void*) {
    sleep(5);
    while (1) {
        usleep(33333);
    }
    return nullptr;
}

bool install_hooks() {
    if (!g_il2.load()) return false;
    sleep(3);

    off::fireRate        = g_il2.field_offset("Naxeex.Top.Common.Weapon", "RangeWeaponInfo", "fireRate");
    off::explosiveBullet = g_il2.field_offset("Naxeex.Top.Common.WeaponModifications", "RangeWeaponExplosiveBulletsMod", "explosiveBulletChance");
    off::maxSpeed        = g_il2.field_offset("Naxeex.Top.Mission.Vehicle", "VehicleParent", "maxSpeed");
    off::canShootFromCar = g_il2.field_offset("Naxeex.Top.Mission.PlayerWeapon", "RangeWeaponTypeControl", "canShootFromCar");
    off::isGodMode       = g_il2.field_offset("Naxeex.Top.Mission.Player", "PlayerManager", "isGodMode");

    LOGI("fireRate=%d explosive=%d maxSpeed=%d canShoot=%d godMode=%d",
         off::fireRate, off::explosiveBullet, off::maxSpeed, off::canShootFromCar, off::isGodMode);

    typedef void* (*fn_method_ptr)(MethodInfo*);
    fn_method_ptr get_ptr = (fn_method_ptr)dlsym(g_il2.handle, "il2cpp_method_get_method_pointer");
    if (!get_ptr) return false;

    Il2CppClass* wc = g_il2.find_class("Naxeex.Top.Common.Weapon", "RangeWeaponInfo");
    if (wc) {
        MethodInfo* m = g_il2.cls_method(wc, "get_FireRate", 0);
        if (m) { orig_fire = (fn_getFireRate)get_ptr(m); arm64_hook(get_ptr(m), (void*)hook_getFireRate); }
    }

    Il2CppClass* vc = g_il2.find_class("Naxeex.Top.Mission.Vehicle", "VehicleParent");
    if (vc) {
        MethodInfo* ms = g_il2.cls_method(vc, "get_MaxSpeed", 0);
        MethodInfo* md = g_il2.cls_method(vc, "ApplyDamageToVehicle", 2);
        if (ms) { orig_speed = (fn_getSpeed)get_ptr(ms); arm64_hook(get_ptr(ms), (void*)hook_getSpeed); }
        if (md) { orig_dmg = (fn_applyDmg)get_ptr(md);   arm64_hook(get_ptr(md), (void*)hook_applyDmg); }
    }

    Il2CppClass* sc = g_il2.find_class("Naxeex.Top.Mission.PlayerWeapon", "RangeWeaponTypeControl");
    if (sc) {
        MethodInfo* m = g_il2.cls_method(sc, "get_CanShootFromCar", 0);
        if (m) { orig_shoot = (fn_canShoot)get_ptr(m); arm64_hook(get_ptr(m), (void*)hook_canShoot); }
    }

    pthread_t tid;
    pthread_create(&tid, nullptr, patcher, nullptr);
    pthread_detach(tid);
    return true;
}
