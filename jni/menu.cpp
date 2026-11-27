#include "mod.h"
#include "features.h"

static const char*FEATS[]={
"0_Category_🔫 VU KHI",
"1_Toggle_Tang toc do ban",
"2_SeekBar(1,50,5)_Toc do ban x (lan)",
"3_Toggle_Dan no moi sung",
"4_Toggle_Dan vo han",
"10_Category_🚗 XE CO",
"11_Toggle_Xe chay toc do max",
"12_SeekBar(20,300,80)_Toc do toi da",
"13_Toggle_Ban sung khi lai xe",
"14_Toggle_Xe bat tu",
"20_Category_👤 NHAN VAT",
"21_Toggle_Che do bat tu",
"22_Toggle_Khong bi truy duoi",
"-98_Button_An menu",
"-99_Button_Xoa menu",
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
Java_uk_lgl_modmenu_Preferences_Changes(JNIEnv*e,jobject,jint id,jstring jv){
    const char*v=e->GetStringUTFChars(jv,0);
    float fv=(float)atof(v);int bv=atoi(v)!=0;
    e->ReleaseStringUTFChars(jv,v);
    switch(id){
    case 1:atomic_store(&g_fire_on,bv);break;
    case 2:atomic_store(&g_fire_mult,fv);break;
    case 3:atomic_store(&g_expl_on,bv);break;
    case 11:atomic_store(&g_vspeed_on,bv);break;
    case 12:atomic_store(&g_vspeed,fv);break;
    case 13:atomic_store(&g_shoot_car,bv);break;
    case 14:atomic_store(&g_veh_inv,bv);break;
    case 21:atomic_store(&g_god,bv);break;
    case 22:atomic_store(&g_nowant,bv);break;
    }
}
extern "C" JNIEXPORT jstring JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_setHeadingText(JNIEnv*e,jobject){return e->NewStringUTF("RGC6 MOD");}
extern "C" JNIEXPORT jstring JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_setTitleText(JNIEnv*e,jobject){return e->NewStringUTF("v2.4");}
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
extern "C" jint JNI_OnLoad(JavaVM*,void*){return JNI_VERSION_1_6;}
