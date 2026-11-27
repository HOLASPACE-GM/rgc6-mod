#include "mod.h"
#include "features.h"
#include "hooks.cpp"

static const char* FEATURES[] = {
    "0_Category_🔫 VŨ KHÍ",
    "1_Toggle_Tăng tốc độ bắn",
    "2_SeekBar(1,50,5)_Tốc độ bắn x (lần)",
    "3_Toggle_Đạn nổ mọi súng",
    "4_Toggle_Đạn vô hạn",
    "5_Toggle_Không cần nạp đạn",
    "10_Category_🚗 XE CỘ",
    "11_Toggle_Xe chạy tốc độ max",
    "12_SeekBar(20,300,80)_Tốc độ tối đa (km/h)",
    "13_Toggle_Bắn súng khi lái xe",
    "14_Toggle_Xe bất tử",
    "20_Category_👤 NHÂN VẬT",
    "21_Toggle_Chế độ bất tử",
    "22_Toggle_Không bị truy đuổi",
    "23_SeekBar(1,10,1)_Tăng tốc độ đi bộ",
    "-98_Button_Ẩn menu",
    "-99_Button_Xóa menu",
};

static const int FEAT_COUNT = (int)(sizeof(FEATURES)/sizeof(FEATURES[0]));

extern "C" JNIEXPORT jobjectArray JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_getFeatureList(JNIEnv* e, jobject) {
    jclass sc = e->FindClass("java/lang/String");
    jobjectArray a = e->NewObjectArray(FEAT_COUNT, sc, nullptr);
    for (int i = 0; i < FEAT_COUNT; i++)
        e->SetObjectArrayElement(a, i, e->NewStringUTF(FEATURES[i]));
    return a;
}

extern "C" JNIEXPORT void JNICALL
Java_uk_lgl_modmenu_Preferences_Changes(JNIEnv* e, jobject, jint id, jstring jv) {
    const char* v = e->GetStringUTFChars(jv, nullptr);
    float fv = (float)atof(v);
    int   bv = atoi(v) != 0 ? 1 : 0;
    e->ReleaseStringUTFChars(jv, v);
    switch (id) {
        case 1:  atomic_store(&fire_rate_on,   bv); break;
        case 2:  atomic_store(&fire_rate_mult, fv); break;
        case 3:  atomic_store(&explosive_on,   bv); break;
        case 4:  atomic_store(&unlimited_ammo, bv); break;
        case 5:  atomic_store(&no_reload,      bv); break;
        case 11: atomic_store(&veh_speed_on,   bv); break;
        case 12: atomic_store(&veh_max_speed,  fv); break;
        case 13: atomic_store(&shoot_from_car, bv); break;
        case 14: atomic_store(&veh_invincible, bv); break;
        case 21: atomic_store(&god_mode,       bv); break;
        case 22: atomic_store(&no_wanted,      bv); break;
        case 23: atomic_store(&walk_speed_mult,fv);
                 atomic_store(&walk_speed_on, fv > 1.0f ? 1 : 0); break;
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_setHeadingText(JNIEnv* e, jobject) {
    return e->NewStringUTF("RGC6 MOD | LILBIG4DEV");
}

extern "C" JNIEXPORT jstring JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_setTitleText(JNIEnv* e, jobject) {
    return e->NewStringUTF("v2.4 Tieng Viet");
}

extern "C" JNIEXPORT jboolean JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_isGameLibLoaded(JNIEnv*, jobject) {
    static bool done = false;
    if (!done) {
        void* h = dlopen("libil2cpp.so", RTLD_NOW | RTLD_NOLOAD);
        if (h) { dlclose(h); done = install_hooks(); }
    }
    return done ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jobjectArray JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_settingsList(JNIEnv* e, jobject) {
    return e->NewObjectArray(0, e->FindClass("java/lang/String"), nullptr);
}

extern "C" jint JNI_OnLoad(JavaVM*, void*) {
    return JNI_VERSION_1_6;
}
