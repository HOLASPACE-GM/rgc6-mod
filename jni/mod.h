#pragma once
#include <jni.h>
#include <android/log.h>
#include <dlfcn.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/mman.h>

#define TAG  "RGC6_MOD"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

struct Il2CppDomain;
struct Il2CppAssembly;
struct Il2CppImage;
struct Il2CppClass;
struct FieldInfo;
struct MethodInfo;

typedef Il2CppDomain*    (*t_domain_get)();
typedef Il2CppAssembly** (*t_domain_get_assemblies)(Il2CppDomain*, size_t*);
typedef Il2CppImage*     (*t_assembly_get_image)(Il2CppAssembly*);
typedef Il2CppClass*     (*t_class_from_name)(Il2CppImage*, const char*, const char*);
typedef FieldInfo*       (*t_class_get_field)(Il2CppClass*, const char*);
typedef int32_t          (*t_field_get_offset)(FieldInfo*);
typedef MethodInfo*      (*t_class_get_method)(Il2CppClass*, const char*, int);

struct IL2CPP {
    void* handle                        = nullptr;
    t_domain_get            domain_get  = nullptr;
    t_domain_get_assemblies dom_asm     = nullptr;
    t_assembly_get_image    asm_img     = nullptr;
    t_class_from_name       cls_name    = nullptr;
    t_class_get_field       cls_field   = nullptr;
    t_field_get_offset      fld_off     = nullptr;
    t_class_get_method      cls_method  = nullptr;

    bool load() {
        handle = dlopen("libil2cpp.so", RTLD_NOW | RTLD_GLOBAL);
        if (!handle) return false;
        domain_get = (t_domain_get)             dlsym(handle, "il2cpp_domain_get");
        dom_asm    = (t_domain_get_assemblies)  dlsym(handle, "il2cpp_domain_get_assemblies");
        asm_img    = (t_assembly_get_image)     dlsym(handle, "il2cpp_assembly_get_image");
        cls_name   = (t_class_from_name)        dlsym(handle, "il2cpp_class_from_name");
        cls_field  = (t_class_get_field)        dlsym(handle, "il2cpp_class_get_field_from_name");
        fld_off    = (t_field_get_offset)       dlsym(handle, "il2cpp_field_get_offset");
        cls_method = (t_class_get_method)       dlsym(handle, "il2cpp_class_get_method_from_name");
        return domain_get && dom_asm && asm_img && cls_name && cls_field && fld_off;
    }

    Il2CppClass* find_class(const char* ns, const char* name) {
        if (!domain_get) return nullptr;
        size_t count = 0;
        Il2CppDomain* dom = domain_get();
        if (!dom) return nullptr;
        Il2CppAssembly** asms = dom_asm(dom, &count);
        for (size_t i = 0; i < count; ++i) {
            Il2CppImage* img = asm_img(asms[i]);
            if (!img) continue;
            Il2CppClass* k = cls_name(img, ns, name);
            if (k) return k;
        }
        return nullptr;
    }

    int32_t field_offset(const char* ns, const char* cls, const char* field) {
        Il2CppClass* k = find_class(ns, cls);
        if (!k) return -1;
        FieldInfo* fi = cls_field(k, field);
        if (!fi) return -1;
        return fld_off(fi);
    }
} g_il2;

static bool arm64_hook(void* target, void* replace) {
    uintptr_t src = (uintptr_t)target;
    uintptr_t dst = (uintptr_t)replace;
    uint8_t stub[12];
    uint16_t lo = (uint16_t)(dst & 0xFFFFu);
    uint16_t hi = (uint16_t)((dst >> 16) & 0xFFFFu);
    ((uint32_t*)stub)[0] = 0xD2800011u | ((uint32_t)lo << 5);
    ((uint32_t*)stub)[1] = 0xF2A00011u | ((uint32_t)hi << 5);
    ((uint32_t*)stub)[2] = 0xD61F0220u;
    uintptr_t page = src & ~(uintptr_t)0xFFF;
    mprotect((void*)page, 0x2000, PROT_READ | PROT_WRITE | PROT_EXEC);
    memcpy(target, stub, 12);
    mprotect((void*)page, 0x2000, PROT_READ | PROT_EXEC);
    __builtin___clear_cache((char*)src, (char*)(src + 12));
    return true;
}
