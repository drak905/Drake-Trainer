/* Minimal IL2CPP C API bindings for Disco Elysium Vietnamese pack (Unity 2020.3.12f1). */
#ifndef DVI_IL2CPP_H
#define DVI_IL2CPP_H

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
typedef struct Il2CppArray Il2CppArray;

#define DVI_METHOD_PTR_OFFSET 0x00u
#define DVI_ARRAY_LEN_OFFSET  0x18u
#define DVI_ARRAY_DATA_OFFSET 0x20u

#define DVI_IL2CPP_FN_LIST(X) \
    X(Il2CppDomain *, il2cpp_domain_get, (void)) \
    X(const Il2CppAssembly **, il2cpp_domain_get_assemblies, (Il2CppDomain *d, size_t *n)) \
    X(Il2CppImage *, il2cpp_assembly_get_image, (const Il2CppAssembly *a)) \
    X(const char *, il2cpp_image_get_name, (Il2CppImage *i)) \
    X(Il2CppClass *, il2cpp_class_from_name, (Il2CppImage *i, const char *ns, const char *name)) \
    X(const char *, il2cpp_class_get_name, (Il2CppClass *k)) \
    X(const char *, il2cpp_class_get_namespace, (Il2CppClass *k)) \
    X(Il2CppFieldInfo *, il2cpp_class_get_field_from_name, (Il2CppClass *k, const char *name)) \
    X(size_t, il2cpp_field_get_offset, (Il2CppFieldInfo *f)) \
    X(const Il2CppType *, il2cpp_field_get_type, (Il2CppFieldInfo *f)) \
    X(void, il2cpp_field_static_get_value, (Il2CppFieldInfo *f, void *out)) \
    X(void, il2cpp_field_static_set_value, (Il2CppFieldInfo *f, void *val)) \
    X(void, il2cpp_field_get_value, (Il2CppObject *o, Il2CppFieldInfo *f, void *out)) \
    X(void, il2cpp_field_set_value, (Il2CppObject *o, Il2CppFieldInfo *f, void *val)) \
    X(Il2CppMethodInfo *, il2cpp_class_get_methods, (Il2CppClass *k, void **iter)) \
    X(Il2CppMethodInfo *, il2cpp_class_get_method_from_name, (Il2CppClass *k, const char *name, int argc)) \
    X(const char *, il2cpp_method_get_name, (Il2CppMethodInfo *m)) \
    X(uint32_t, il2cpp_method_get_param_count, (Il2CppMethodInfo *m)) \
    X(const Il2CppType *, il2cpp_method_get_param, (Il2CppMethodInfo *m, uint32_t i)) \
    X(const Il2CppType *, il2cpp_method_get_return_type, (Il2CppMethodInfo *m)) \
    X(char *, il2cpp_type_get_name, (const Il2CppType *t)) \
    X(void, il2cpp_free, (void *p)) \
    X(Il2CppClass *, il2cpp_object_get_class, (Il2CppObject *o)) \
    X(Il2CppObject *, il2cpp_object_new, (Il2CppClass *k)) \
    X(Il2CppClass *, il2cpp_class_from_type, (const Il2CppType *t)) \
    X(Il2CppString *, il2cpp_string_new, (const char *s)) \
    X(Il2CppString *, il2cpp_string_new_utf16, (const uint16_t *text, int32_t len)) \
    X(uint16_t *, il2cpp_string_chars, (Il2CppString *s)) \
    X(int32_t, il2cpp_string_length, (Il2CppString *s)) \
    X(Il2CppArray *, il2cpp_array_new, (Il2CppClass *elem_type, uintptr_t len)) \
    X(uint32_t, il2cpp_array_length, (Il2CppArray *a)) \
    X(uint32_t, il2cpp_gchandle_new, (Il2CppObject *o, int32_t pinned)) \
    X(void *, il2cpp_thread_current, (void)) \
    X(void *, il2cpp_thread_attach, (Il2CppDomain *d)) \
    X(Il2CppObject *, il2cpp_runtime_invoke, (Il2CppMethodInfo *m, void *obj, void **params, Il2CppObject **exc)) \
    X(const Il2CppType *, il2cpp_class_get_type, (Il2CppClass *k)) \
    X(Il2CppObject *, il2cpp_type_get_object, (const Il2CppType *t)) \
    X(void *, il2cpp_object_unbox, (Il2CppObject *o)) \
    X(void *, il2cpp_resolve_icall, (const char *name))

#define DVI_DECL(ret, name, args) extern ret (*name) args;
DVI_IL2CPP_FN_LIST(DVI_DECL)
#undef DVI_DECL

#endif /* DVI_IL2CPP_H */
