#include "mod.h"
#include "features.h"

static const char*FEATS[]={
"0_Category_ð« Vũ Khí",
"1_Toggle_Tăng tốc độ bắn",
"2_SeekBar(1,50,5)_Tốc độ bắn x (lần)",
"3_Toggle_Đạn nổ mọi súng",
"4_Toggle_Đạn vô hạn",
"10_Category_ð Xe Cộ",
"11_Toggle_Xe chạy tốc độ max",
"12_SeekBar(20,300,80)_Tốc độ tối đa (km/h)",
"13_Toggle_Bắn súng khi lái xe",
"14_Toggle_Xe bất tử",
"20_Category_ð¤ Nhân Vật",
"21_Toggle_Chế độ bất tử",
"22_Toggle_Không bị truy đuổi",
"-98_Button_Ẩn menu",
"-99_Button_Xóa menu",
};
static const int FC=(int)(sizeof(FEATS)/sizeof(FEATS[0]));

extern "C" JNIEXPORT jobjectArray JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_getFeatureList(JNIEnv*e,jobject){
    jclass sc=e->FindClass("java/lang/String");
    jobjectArray a=e->NewObjectArray(FC,sc,0);
    for(int i=0;i<FC;i++)e->SetObjectArrayElement(a,i,e->NewStringUTF(FEATS[i]));
    return a;
}
extern "C" JNIEXPORT void JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_Changes(JNIEnv*e,jobject,jint id,jstring jv){
    const char*v=e->GetStringUTFChars(jv,0);
    float fv=(float)atof(v);
    int bv=atoi(v)!=0?1:0;
    e->ReleaseStringUTFChars(jv,v);
    switch(id){
    case 1: g_fire_on=bv;   break;
    case 2: g_fire_mult=fv; break;
    case 3: g_expl_on=bv;   break;
    case 11:g_vspeed_on=bv; break;
    case 12:g_vspeed=fv;    break;
    case 13:g_shoot_car=bv; break;
    case 14:g_veh_inv=bv;   break;
    case 21:g_god=bv;       break;
    case 22:g_nowant=bv;    break;
    }
}
extern "C" JNIEXPORT jstring JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_setHeadingText(JNIEnv*e,jobject){
    return e->NewStringUTF("RGC6 MOD by LILBIG4DEV");
}
extern "C" JNIEXPORT jstring JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_setTitleText(JNIEnv*e,jobject){
    return e->NewStringUTF("v2.4");
}
extern "C" JNIEXPORT jboolean JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_isGameLibLoaded(JNIEnv*,jobject){
    static int done=0;
    if(!done){void*h=dlopen("libil2cpp.so",RTLD_NOW|RTLD_NOLOAD);if(h){dlclose(h);done=il2_load();}}
    return done?JNI_TRUE:JNI_FALSE;
}
extern "C" JNIEXPORT jobjectArray JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_settingsList(JNIEnv*e,jobject){
    return e->NewObjectArray(0,e->FindClass("java/lang/String"),0);
}

extern "C" JNIEXPORT jstring JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_Icon(JNIEnv*e,jobject){
    return e->NewStringUTF("https://i.imgur.com/0000000.png");
}

extern "C" JNIEXPORT jstring JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_IconWebViewData(JNIEnv*e,jobject){
    return e->NewStringUTF("");
}

extern "C" jint JNI_OnLoad(JavaVM*,void*){return JNI_VERSION_1_6;}
