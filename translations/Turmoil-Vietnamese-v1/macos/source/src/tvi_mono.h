#ifndef TVI_MONO_H
#define TVI_MONO_H

#include <stddef.h>
#include <stdint.h>

typedef struct MonoDomain MonoDomain;
typedef struct MonoAssembly MonoAssembly;
typedef struct MonoImage MonoImage;
typedef struct MonoClass MonoClass;
typedef struct MonoClassField MonoClassField;
typedef struct MonoMethod MonoMethod;
typedef struct MonoMethodSignature MonoMethodSignature;
typedef struct MonoVTable MonoVTable;
typedef struct MonoObject MonoObject;
typedef struct MonoString MonoString;
typedef struct MonoArray MonoArray;
typedef struct MonoType MonoType;
typedef struct MonoThread MonoThread;

#define TVI_MONO_FN_LIST(X) \
    X(MonoDomain *, mono_get_root_domain, (void)) \
    X(MonoDomain *, mono_domain_get, (void)) \
    X(MonoThread *, mono_thread_attach, (MonoDomain *d)) \
    X(MonoAssembly *, mono_domain_assembly_open, (MonoDomain *d, const char *name)) \
    X(MonoImage *, mono_assembly_get_image, (MonoAssembly *a)) \
    X(MonoClass *, mono_class_from_name, (MonoImage *img, const char *ns, const char *name)) \
    X(MonoClass *, mono_class_get_parent, (MonoClass *c)) \
    X(const char *, mono_class_get_name, (MonoClass *c)) \
    X(MonoMethod *, mono_class_get_methods, (MonoClass *c, void **iter)) \
    X(MonoMethod *, mono_class_get_method_from_name, (MonoClass *c, const char *name, int argc)) \
    X(const char *, mono_method_get_name, (MonoMethod *m)) \
    X(MonoMethodSignature *, mono_method_signature, (MonoMethod *m)) \
    X(uint32_t, mono_signature_get_param_count, (MonoMethodSignature *s)) \
    X(MonoType *, mono_signature_get_params, (MonoMethodSignature *s, void **iter)) \
    X(char *, mono_type_get_name, (MonoType *t)) \
    X(MonoClassField *, mono_class_get_field_from_name, (MonoClass *c, const char *name)) \
    X(MonoVTable *, mono_class_vtable, (MonoDomain *d, MonoClass *c)) \
    X(void, mono_field_get_value, (MonoObject *obj, MonoClassField *f, void *val)) \
    X(void, mono_field_set_value, (MonoObject *obj, MonoClassField *f, void *val)) \
    X(void, mono_field_static_get_value, (MonoVTable *vt, MonoClassField *f, void *val)) \
    X(void, mono_field_static_set_value, (MonoVTable *vt, MonoClassField *f, void *val)) \
    X(MonoType *, mono_class_get_type, (MonoClass *c)) \
    X(MonoObject *, mono_type_get_object, (MonoDomain *d, MonoType *t)) \
    X(MonoClass *, mono_object_get_class, (MonoObject *obj)) \
    X(void *, mono_object_unbox, (MonoObject *obj)) \
    X(MonoObject *, mono_object_new, (MonoDomain *d, MonoClass *c)) \
    X(MonoObject *, mono_value_box, (MonoDomain *d, MonoClass *c, void *val)) \
    X(MonoString *, mono_string_new, (MonoDomain *d, const char *text)) \
    X(MonoString *, mono_string_new_utf16, (MonoDomain *d, const uint16_t *text, int32_t len)) \
    X(char *, mono_string_to_utf8, (MonoString *s)) \
    X(uint16_t *, mono_string_chars, (MonoString *s)) \
    X(int32_t, mono_string_length, (MonoString *s)) \
    X(uintptr_t, mono_array_length, (MonoArray *a)) \
    X(char *, mono_array_addr_with_size, (MonoArray *a, int size, uintptr_t idx)) \
    X(uint32_t, mono_gchandle_new, (MonoObject *obj, int pinned)) \
    X(void, mono_gchandle_free, (uint32_t handle)) \
    X(void, mono_free, (void *p)) \
    X(MonoObject *, mono_runtime_invoke, (MonoMethod *m, void *obj, void **params, MonoObject **exc)) \
    X(MonoObject *, mono_runtime_invoke_array, (MonoMethod *m, void *obj, MonoArray *params, MonoObject **exc))

#define TVI_DECL(ret, name, args) extern ret (*name) args;
TVI_MONO_FN_LIST(TVI_DECL)
#undef TVI_DECL

#endif /* TVI_MONO_H */
