// menu.cpp — JNI bridge for uk.lgl.modmenu FloatingModMenuService
// language: C++17, target: arm64-v8a
// Implements the same JNI interface the existing lgl framework expects.

#include "mod.h"
#include "features.h"
#include "hooks.cpp"

// ─── Menu feature list ─────────────────────────────────────────────────────
// Format used by uk.lgl.modmenu framework:
//   "ID_Type_Label"
// Types: Toggle, Button, SeekBar(min,max,default), Category
// IDs must be unique; negative IDs are reserved (-98=hide, -99=remove).

static const char* FEATURES[] = {
    // ── Vũ khí (Weapon) ──────────────────────────────────────────────────
    "0_Category_🔫 VŨ KHÍ",
    "1_Toggle_Tăng tốc độ bắn",
    "2_SeekBar(1,50,5)_Tốc độ bắn x (lần)",
    "3_Toggle_Đạn nổ mọi súng",
    "4_Toggle_Đạn vô hạn",
    "5_Toggle_Không cần nạp đạn",

    // ── Xe (Vehicle) ──────────────────────────────────────────────────────
    "10_Category_🚗 XE CỘ",
    "11_Toggle_Xe chạy tốc độ max",
    "12_SeekBar(20,300,80)_Tốc độ tối đa (km/h)",
    "13_Toggle_Bắn súng khi lái xe",
    "14_Toggle_Xe bất tử (đạn không nổ xe)",

    // ── Nhân vật (Player) ─────────────────────────────────────────────────
    "20_Category_👤 NHÂN VẬT",
    "21_Toggle_Chế độ bất tử",
    "22_Toggle_Không bị truy đuổi",
    "23_SeekBar(1,10,1)_Tăng tốc độ đi bộ",

    // ── Ẩn/Xóa menu ───────────────────────────────────────────────────────
    "-98_Button_Ẩn menu",
    "-99_Button_Xóa menu",
};

static const int FEATURE_COUNT = sizeof(FEATURES) / sizeof(FEATURES[0]);

// ─── JNI: getFeatureList — called once to populate the menu UI ─────────────
extern "C"
JNIEXPORT jobjectArray JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_getFeatureList(JNIEnv* env, jobject) {
    jclass strClass = env->FindClass("java/lang/String");
    jobjectArray arr = env->NewObjectArray(FEATURE_COUNT, strClass, nullptr);
    for (int i = 0; i < FEATURE_COUNT; ++i)
        env->SetObjectArrayElement(arr, i, env->NewStringUTF(FEATURES[i]));
    return arr;
}

// ─── JNI: Preferences_Changes — toggle/slider callback from UI ─────────────
// Called every time the user flips a toggle or moves a slider.
//   id    = the feature ID number
//   value = "1"/"0" for Toggle, integer string for SeekBar
extern "C"
JNIEXPORT void JNICALL
Java_uk_lgl_modmenu_Preferences_Changes(JNIEnv* env, jobject, jint id, jstring jval) {
    const char* val = env->GetStringUTFChars(jval, nullptr);
    float fval = (float)atof(val);
    bool  bval = (atoi(val) != 0);
    env->ReleaseStringUTFChars(jval, val);

    switch (id) {
        // ── Weapon ────────────────────────────────────────────────────────
        case 1:  feat::fire_rate_on.store(bval);           break;
        case 2:  feat::fire_rate_mult.store(fval);         break;
        case 3:  feat::explosive_bullets.store(bval);      break;
        case 4:  feat::unlimited_ammo.store(bval);         break;
        case 5:  feat::no_reload.store(bval);              break;
        // ── Vehicle ───────────────────────────────────────────────────────
        case 11: feat::vehicle_speed_on.store(bval);       break;
        case 12: feat::vehicle_max_speed.store(fval);      break;
        case 13: feat::shoot_from_car.store(bval);         break;
        case 14: feat::vehicle_invincible.store(bval);     break;
        // ── Player ────────────────────────────────────────────────────────
        case 21: feat::god_mode.store(bval);               break;
        case 22: feat::no_wanted.store(bval);              break;
        case 23: feat::walk_speed_mult.store(fval);
                 feat::walk_speed_on.store(fval > 1.0f);  break;
        default: break;
    }
}

// ─── JNI: setHeadingText — menu title bar ─────────────────────────────────
extern "C"
JNIEXPORT jstring JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_setHeadingText(JNIEnv* env, jobject) {
    return env->NewStringUTF("Real Gangster Crime 6 | MOD by LILBIG4DEV");
}

// ─── JNI: setTitleText — subtitle ─────────────────────────────────────────
extern "C"
JNIEXPORT jstring JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_setTitleText(JNIEnv* env, jobject) {
    return env->NewStringUTF("v2.4 | Tiếng Việt");
}

// ─── JNI: isGameLibLoaded — gate before features run ─────────────────────
extern "C"
JNIEXPORT jboolean JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_isGameLibLoaded(JNIEnv* env, jobject) {
    // Try to open libil2cpp.so; if it's loaded, install hooks once.
    static bool hooks_done = false;
    if (!hooks_done) {
        void* h = dlopen("libil2cpp.so", RTLD_NOW | RTLD_NOLOAD);
        if (h) {
            dlclose(h);
            hooks_done = install_hooks();
        }
        return hooks_done ? JNI_TRUE : JNI_FALSE;
    }
    return JNI_TRUE;
}

// ─── JNI: settingsList — persistent preference keys ───────────────────────
// Return array of keys that the framework should save to SharedPreferences.
extern "C"
JNIEXPORT jobjectArray JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_settingsList(JNIEnv* env, jobject) {
    // Return empty array; we handle state in-memory only
    jclass strClass = env->FindClass("java/lang/String");
    return env->NewObjectArray(0, strClass, nullptr);
}

// ─── JNI_OnLoad — entry point ─────────────────────────────────────────────
extern "C" jint JNI_OnLoad(JavaVM* vm, void*) {
    LOGI("RGC6 Mod JNI_OnLoad");
    // Hook installation is deferred to isGameLibLoaded() 
    // so Unity has time to load libil2cpp.so first.
    return JNI_VERSION_1_6;
}
