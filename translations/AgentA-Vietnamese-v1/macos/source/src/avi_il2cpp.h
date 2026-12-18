#ifndef AVI_IL2CPP_H
#define AVI_IL2CPP_H

#include <stddef.h>
#include <stdint.h>

typedef struct Il2CppDomain Il2CppDomain;
typedef struct Il2CppAssembly Il2CppAssembly;
typedef struct Il2CppImage Il2CppImage;
typedef struct Il2CppClass Il2CppClass;
typedef struct Il2CppFieldInfo Il2CppFieldInfo;
typedef struct Il2CppMethodInfo Il2CppMethodInfo;
typedef struct Il2CppObject Il2CppObject;
typedef struct Il2CppString Il2CppString;
typedef struct Il2CppArray Il2CppArray;
typedef struct Il2CppType Il2CppType;
typedef struct Il2CppThread Il2CppThread;

#define IL2CPP_FN_LIST(X) \
    X(Il2CppDomain *, il2cpp_domain_get, (void)) \
    X(const Il2CppAssembly **, il2cpp_domain_get_assemblies, (Il2CppDomain *d, size_t *n)) \
    X(Il2CppImage *, il2cpp_assembly_get_image, (const Il2CppAssembly *a)) \
    X(const char *, il2cpp_image_get_name, (Il2CppImage *i)) \
    X(Il2CppClass *, il2cpp_class_from_name, (Il2CppImage *i, const char *ns, const char *name)) \
    X(Il2CppFieldInfo *, il2cpp_class_get_field_from_name, (Il2CppClass *c, const char *name)) \
    X(size_t, il2cpp_field_get_offset, (Il2CppFieldInfo *f)) \
    X(void, il2cpp_field_static_get_value, (Il2CppFieldInfo *f, void *v)) \
    X(void, il2cpp_field_get_value, (Il2CppObject *o, Il2CppFieldInfo *f, void *v)) \
    X(void, il2cpp_field_set_value, (Il2CppObject *o, Il2CppFieldInfo *f, void *v)) \
    X(void, il2cpp_gc_wbarrier_set_field, (Il2CppObject *obj, void **targetAddress, void *value)) \
    X(Il2CppMethodInfo *, il2cpp_class_get_method_from_name, (Il2CppClass *c, const char *name, int argc)) \
    X(const Il2CppType *, il2cpp_method_get_param, (Il2CppMethodInfo *m, uint32_t i)) \
    X(uint32_t, il2cpp_method_get_param_count, (Il2CppMethodInfo *m)) \
    X(char *, il2cpp_type_get_name, (const Il2CppType *t)) \
    X(void, il2cpp_free, (void *p)) \
    X(Il2CppObject *, il2cpp_runtime_invoke, (Il2CppMethodInfo *m, void *obj, void **params, Il2CppObject **exc)) \
    X(uint32_t, il2cpp_array_length, (Il2CppArray *a)) \
    X(Il2CppString *, il2cpp_string_new_utf16, (const uint16_t *text, int32_t len)) \
    X(uint16_t *, il2cpp_string_chars, (Il2CppString *s)) \
    X(int32_t, il2cpp_string_length, (Il2CppString *s)) \
    X(const Il2CppType *, il2cpp_class_get_type, (Il2CppClass *c)) \
    X(Il2CppObject *, il2cpp_type_get_object, (const Il2CppType *t)) \
    X(uint32_t, il2cpp_gchandle_new, (Il2CppObject *o, int pinned)) \
    X(Il2CppThread *, il2cpp_thread_attach, (Il2CppDomain *d))

#define AVI_DECL(ret, name, args) extern ret (*name) args;
IL2CPP_FN_LIST(AVI_DECL)
#undef AVI_DECL

#endif /* AVI_IL2CPP_H */
