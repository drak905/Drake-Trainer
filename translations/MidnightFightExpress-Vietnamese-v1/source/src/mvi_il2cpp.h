/* Minimal IL2CPP runtime API bindings for the Midnight Fight Express Vietnamese pack (Unity 2020.3, metadata v27).
 * Everything is looked up BY NAME from GameAssembly.dll exports: no hard-coded offsets. */
#ifndef MVI_IL2CPP_H
#define MVI_IL2CPP_H
#include <stddef.h>
#include <stdint.h>

typedef struct Il2CppDomain Il2CppDomain;
typedef struct Il2CppAssembly Il2CppAssembly;
typedef struct Il2CppImage Il2CppImage;
typedef struct Il2CppClass Il2CppClass;
typedef struct Il2CppType Il2CppType;
typedef struct Il2CppFieldInfo Il2CppFieldInfo;
typedef struct Il2CppMethodInfo Il2CppMethodInfo;
typedef struct Il2CppObject Il2CppObject;
typedef struct Il2CppString Il2CppString;

#define IL2CPP_FN_LIST(X) \
    X(Il2CppDomain *, il2cpp_domain_get, (void)) \
    X(const Il2CppAssembly **, il2cpp_domain_get_assemblies, (Il2CppDomain *d, size_t *n)) \
    X(Il2CppImage *, il2cpp_assembly_get_image, (const Il2CppAssembly *a)) \
    X(const char *, il2cpp_image_get_name, (Il2CppImage *i)) \
    X(size_t, il2cpp_image_get_class_count, (Il2CppImage *i)) \
    X(Il2CppClass *, il2cpp_image_get_class, (Il2CppImage *i, size_t idx)) \
    X(Il2CppClass *, il2cpp_class_from_name, (Il2CppImage *i, const char *ns, const char *name)) \
    X(const char *, il2cpp_class_get_name, (Il2CppClass *k)) \
    X(const char *, il2cpp_class_get_namespace, (Il2CppClass *k)) \
    X(Il2CppClass *, il2cpp_class_get_parent, (Il2CppClass *k)) \
    X(Il2CppFieldInfo *, il2cpp_class_get_fields, (Il2CppClass *k, void **iter)) \
    X(Il2CppFieldInfo *, il2cpp_class_get_field_from_name, (Il2CppClass *k, const char *name)) \
    X(const char *, il2cpp_field_get_name, (Il2CppFieldInfo *f)) \
    X(const Il2CppType *, il2cpp_field_get_type, (Il2CppFieldInfo *f)) \
    X(size_t, il2cpp_field_get_offset, (Il2CppFieldInfo *f)) \
    X(int, il2cpp_field_get_flags, (Il2CppFieldInfo *f)) \
    X(void, il2cpp_field_static_get_value, (Il2CppFieldInfo *f, void *out)) \
    X(Il2CppMethodInfo *, il2cpp_class_get_methods, (Il2CppClass *k, void **iter)) \
    X(Il2CppMethodInfo *, il2cpp_class_get_method_from_name, (Il2CppClass *k, const char *name, int argc)) \
    X(const char *, il2cpp_method_get_name, (Il2CppMethodInfo *m)) \
    X(uint32_t, il2cpp_method_get_param_count, (Il2CppMethodInfo *m)) \
    X(const Il2CppType *, il2cpp_method_get_param, (Il2CppMethodInfo *m, uint32_t i)) \
    X(const char *, il2cpp_method_get_param_name, (Il2CppMethodInfo *m, uint32_t i)) \
    X(const Il2CppType *, il2cpp_method_get_return_type, (Il2CppMethodInfo *m)) \
    X(uint32_t, il2cpp_method_get_flags, (Il2CppMethodInfo *m, uint32_t *iflags)) \
    X(char *, il2cpp_type_get_name, (const Il2CppType *t)) \
    X(void, il2cpp_free, (void *p)) \
    X(Il2CppClass *, il2cpp_object_get_class, (Il2CppObject *o)) \
    X(Il2CppString *, il2cpp_string_new_utf16, (const uint16_t *text, int32_t len)) \
    X(uint16_t *, il2cpp_string_chars, (Il2CppString *s)) \
    X(int32_t, il2cpp_string_length, (Il2CppString *s)) \
    X(void, il2cpp_gc_wbarrier_set_field, (Il2CppObject *o, void **target, void *value)) \
    X(uint32_t, il2cpp_gchandle_new, (Il2CppObject *o, int32_t pinned)) \
    X(Il2CppObject *, il2cpp_gchandle_get_target, (uint32_t h)) \
    X(void *, il2cpp_thread_attach, (Il2CppDomain *d)) \
    X(Il2CppObject *, il2cpp_runtime_invoke, (Il2CppMethodInfo *m, void *obj, void **params, Il2CppObject **exc)) \
    X(const Il2CppType *, il2cpp_class_get_type, (Il2CppClass *k)) \
    X(Il2CppObject *, il2cpp_type_get_object, (const Il2CppType *t)) \
    X(void *, il2cpp_object_unbox, (Il2CppObject *o)) \
    X(Il2CppObject *, il2cpp_object_new, (Il2CppClass *k))

#define X(ret, name, args) extern ret (*name) args;
IL2CPP_FN_LIST(X)
#undef X

#endif
