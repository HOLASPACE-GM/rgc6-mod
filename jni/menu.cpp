#include "mod.h"
#include "features.h"

static const char*FEATS[]={
"0_Category_[VU KHI]",
"1_Toggle_Tang toc do ban",
"2_SeekBar(1,50,5)_Toc do ban (lan)",
"3_Toggle_Dan no moi sung",
"4_Toggle_Dan vo han",
"10_Category_[XE CO]",
"11_Toggle_Xe chay toc max",
"12_SeekBar(20,300,80)_Toc do (km/h)",
"13_Toggle_Ban sung khi lai xe",
"14_Toggle_Xe bat tu",
"20_Category_[NHAN VAT]",
"21_Toggle_Bat tu (God Mode)",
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
Java_uk_lgl_modmenu_Preferences_Changes(JNIEnv*e,jobject,jobject ctx,jint id,jstring key,jint type,jboolean bv,jstring jv){
    const char*v=e->GetStringUTFChars(jv,0);
    float fv=(float)atof(v);
    int ibv=bv?1:0;
    e->ReleaseStringUTFChars(jv,v);
    switch(id){
    case 1: g_fire_on=ibv;   break;
    case 2: g_fire_mult=fv;  break;
    case 3: g_expl_on=ibv;   break;
    case 11:g_vspeed_on=ibv; break;
    case 12:g_vspeed=fv;     break;
    case 13:g_shoot_car=ibv; break;
    case 14:g_veh_inv=ibv;   break;
    case 21:g_god=ibv;       break;
    case 22:g_nowant=ibv;    break;
    }
}
extern "C" JNIEXPORT jstring JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_setHeadingText(JNIEnv*e,jobject){
    return e->NewStringUTF("RGC6 MOD - HOLASPACEGM");
}
extern "C" JNIEXPORT jstring JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_setTitleText(JNIEnv*e,jobject){
    return e->NewStringUTF("v2.4 | Admin: HOLASPACEGM");
}
extern "C" JNIEXPORT jboolean JNICALL
Java_uk_lgl_modmenu_FloatingModMenuService_isGameLibLoaded(JNIEnv*,jobject){
    return JNI_TRUE;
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
