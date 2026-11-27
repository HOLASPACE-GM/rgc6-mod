#pragma once
#include <jni.h>
#include <android/log.h>
#include <dlfcn.h>
#include <string>
#include <cstring>
#include <cstdint>
#include <unistd.h>
#include <pthread.h>
#include <sys/mman.h>

#define TAG  "RGC6_MOD"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

// ─── il2cpp API types ──────────────────────────────────────────────────────
struct Il2CppDomain;
struct Il2CppAssembly;
struct Il2CppImage;
struct Il2CppClass;
struct Il2CppObject;
struct FieldInfo;
struct MethodInfo;

typedef Il2CppDomain*   (*t_il2cpp_domain_get)();
typedef Il2CppAssembly**(*t_il2cpp_domain_get_assemblies)(Il2CppDomain*, size_t*);
typedef Il2CppImage*    (*t_il2cpp_assembly_get_image)(Il2CppAssembly*);
typedef Il2CppClass*    (*t_il2cpp_class_from_name)(Il2CppImage*, const char* ns, const char* name);
typedef FieldInfo*      (*t_il2cpp_class_get_field_from_name)(Il2CppClass*, const char*);
typedef int32_t         (*t_il2cpp_field_get_offset)(FieldInfo*);
typedef MethodInfo*     (*t_il2cpp_class_get_method_from_name)(Il2CppClass*, const char*, int);
typedef const char*     (*t_il2cpp_class_get_name)(Il2CppClass*);
typedef Il2CppClass*    (*t_il2cpp_class_get_nested_types)(Il2CppClass*, void**);
typedef Il2CppClass*    (*t_il2cpp_class_get_parent)(Il2CppClass*);

struct IL2CPP {
    void* handle = nullptr;
    t_il2cpp_domain_get              domain_get              = nullptr;
    t_il2cpp_domain_get_assemblies   domain_get_assemblies   = nullptr;
    t_il2cpp_assembly_get_image      assembly_get_image      = nullptr;
    t_il2cpp_class_from_name         class_from_name         = nullptr;
    t_il2cpp_class_get_field_from_name class_get_field       = nullptr;
    t_il2cpp_field_get_offset        field_get_offset        = nullptr;
    t_il2cpp_class_get_method_from_name class_get_method     = nullptr;
    t_il2cpp_class_get_name          class_get_name          = nullptr;

    bool load() {
        handle = dlopen("libil2cpp.so", RTLD_NOW | RTLD_GLOBAL);
        if (!handle) { LOGE("dlopen libil2cpp.so failed: %s", dlerror()); return false; }
#define BIND(fn) fn = (decltype(fn))dlsym(handle, "il2cpp_" #fn); \
        if (!fn) { LOGE("dlsym il2cpp_" #fn " failed"); return false; }
        BIND(domain_get)
        BIND(domain_get_assemblies)
        BIND(assembly_get_image)
        BIND(class_from_name)
        BIND(class_get_field)
        BIND(field_get_offset)
        BIND(class_get_method)
        BIND(class_get_name)
#undef BIND
        return true;
    }

    Il2CppClass* find_class(const char* ns, const char* name) {
        size_t count = 0;
        Il2CppDomain* domain = domain_get();
        if (!domain) return nullptr;
        Il2CppAssembly** assemblies = domain_get_assemblies(domain, &count);
        for (size_t i = 0; i < count; ++i) {
            Il2CppImage* img = assembly_get_image(assemblies[i]);
            if (!img) continue;
            Il2CppClass* klass = class_from_name(img, ns, name);
            if (klass) return klass;
        }
        return nullptr;
    }

    // Returns byte offset of field within instance, or -1
    int32_t field_offset(const char* ns, const char* class_name, const char* field_name) {
        Il2CppClass* klass = find_class(ns, class_name);
        if (!klass) { LOGE("class not found: %s.%s", ns, class_name); return -1; }
        FieldInfo* fi = class_get_field(klass, field_name);
        if (!fi)  { LOGE("field not found: %s.%s.%s", ns, class_name, field_name); return -1; }
        return field_get_offset(fi);
    }
} g_il2;

// ─── ARM64 inline hook ─────────────────────────────────────────────────────
// Writes: MOVZ x17, #lo16 / MOVK x17, #hi16, LSL#16 / BR x17  (12 bytes)
static bool hook(void* target, void* replacement) {
    uintptr_t src = (uintptr_t)target;
    uintptr_t dst = (uintptr_t)replacement;
    uint8_t  stub[12];
    uint16_t lo = dst & 0xFFFF;
    uint16_t hi = (dst >> 16) & 0xFFFF;
    // MOVZ X17, #lo
    *(uint32_t*)(stub+0) = 0xD2800011u | ((uint32_t)lo << 5);
    // MOVK X17, #hi, LSL#16
    *(uint32_t*)(stub+4) = 0xF2A00011u | ((uint32_t)hi << 5);
    // BR X17
    *(uint32_t*)(stub+8) = 0xD61F0220u;
    // make writable
    uintptr_t page = src & ~0xFFFuLL;
    mprotect((void*)page, 0x2000, PROT_READ | PROT_WRITE | PROT_EXEC);
    memcpy(target, stub, 12);
    mprotect((void*)page, 0x2000, PROT_READ | PROT_EXEC);
    __builtin___clear_cache((char*)src, (char*)src + 12);
    return true;
}

// ─── Memory write helpers ──────────────────────────────────────────────────
inline void write_float(uintptr_t addr, float v) {
    uintptr_t page = addr & ~0xFFFuLL;
    mprotect((void*)page, 0x2000, PROT_READ | PROT_WRITE | PROT_EXEC);
    *reinterpret_cast<float*>(addr) = v;
    mprotect((void*)page, 0x2000, PROT_READ | PROT_EXEC);
}
inline void write_int(uintptr_t addr, int32_t v) {
    uintptr_t page = addr & ~0xFFFuLL;
    mprotect((void*)page, 0x2000, PROT_READ | PROT_WRITE | PROT_EXEC);
    *reinterpret_cast<int32_t*>(addr) = v;
    mprotect((void*)page, 0x2000, PROT_READ | PROT_EXEC);
}
inline void write_bool(uintptr_t addr, bool v) {
    write_int(addr, v ? 1 : 0);
}
