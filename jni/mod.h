#pragma once
#include <jni.h>
#include <android/log.h>
#include <dlfcn.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/mman.h>
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,"RGC6",__VA_ARGS__)
struct Il2CppDomain;struct Il2CppImage;struct Il2CppClass;struct FieldInfo;struct MethodInfo;struct Il2CppAssembly;
typedef Il2CppDomain*(*fn_dg)();
typedef Il2CppAssembly**(*fn_da)(Il2CppDomain*,size_t*);
typedef Il2CppImage*(*fn_ai)(Il2CppAssembly*);
typedef Il2CppClass*(*fn_cn)(Il2CppImage*,const char*,const char*);
typedef FieldInfo*(*fn_cf)(Il2CppClass*,const char*);
typedef int32_t(*fn_fo)(FieldInfo*);
typedef MethodInfo*(*fn_cm)(Il2CppClass*,const char*,int);
static void*   g_handle;
static fn_dg   g_dg;
static fn_da   g_da;
static fn_ai   g_ai;
static fn_cn   g_cn;
static fn_cf   g_cf;
static fn_fo   g_fo;
static fn_cm   g_cm;
static int il2_load(){
    g_handle=dlopen("libil2cpp.so",RTLD_NOW|RTLD_GLOBAL);
    if(!g_handle)return 0;
    g_dg=(fn_dg)dlsym(g_handle,"il2cpp_domain_get");
    g_da=(fn_da)dlsym(g_handle,"il2cpp_domain_get_assemblies");
    g_ai=(fn_ai)dlsym(g_handle,"il2cpp_assembly_get_image");
    g_cn=(fn_cn)dlsym(g_handle,"il2cpp_class_from_name");
    g_cf=(fn_cf)dlsym(g_handle,"il2cpp_class_get_field_from_name");
    g_fo=(fn_fo)dlsym(g_handle,"il2cpp_field_get_offset");
    g_cm=(fn_cm)dlsym(g_handle,"il2cpp_class_get_method_from_name");
    return g_dg&&g_da&&g_ai&&g_cn&&g_cf&&g_fo;
}
static Il2CppClass* find_class(const char*ns,const char*name){
    if(!g_dg)return 0;
    size_t c=0;
    Il2CppDomain*d=g_dg();
    if(!d)return 0;
    Il2CppAssembly**a=g_da(d,&c);
    for(size_t i=0;i<c;i++){Il2CppImage*img=g_ai(a[i]);if(!img)continue;Il2CppClass*k=g_cn(img,ns,name);if(k)return k;}
    return 0;
}
static int32_t field_off(const char*ns,const char*cls,const char*f){
    Il2CppClass*k=find_class(ns,cls);if(!k)return -1;
    FieldInfo*fi=g_cf(k,f);if(!fi)return -1;
    return g_fo(fi);
}
