/*
 *  Mono embedding C API bindings for the Turmoil macOS trainer.
 *
 *  Turmoil = Unity 2020.3.47f1 Mono Universal (arm64 + x86_64).
 *  Everything is resolved dynamically by name from libmonobdwgc-2.0.dylib.orig.
 *  mono_runtime_invoke is intentionally separate (orig_mono_runtime_invoke) because
 *  this proxy exports its own mono_runtime_invoke wrapper.
 */
#ifndef TM_MONO_H
#define TM_MONO_H

#include <stddef.h>
#include <stdint.h>

typedef struct MonoDomain MonoDomain;
typedef struct MonoAssembly MonoAssembly;
typedef struct MonoImage MonoImage;
typedef struct MonoClass MonoClass;
typedef struct MonoVTable MonoVTable;
typedef struct MonoClassField MonoClassField;
typedef struct MonoMethod MonoMethod;
typedef struct MonoMethodSignature MonoMethodSignature;
typedef struct MonoObject MonoObject;
typedef struct MonoString MonoString;
typedef struct MonoArray MonoArray;
typedef struct MonoType MonoType;
typedef struct MonoThread MonoThread;

#define TM_MONO_API(X) \
    X(MonoDomain *, mono_get_root_domain, (void)) \
    X(MonoDomain *, mono_domain_get, (void)) \
    X(MonoAssembly *, mono_domain_assembly_open, (MonoDomain *d, const char *name)) \
    X(void, mono_assembly_foreach, (void (*func)(void *data, void *user_data), void *user_data)) \
    X(MonoImage *, mono_assembly_get_image, (MonoAssembly *a)) \
    X(const char *, mono_image_get_name, (MonoImage *i)) \
    X(MonoClass *, mono_class_from_name, (MonoImage *i, const char *ns, const char *name)) \
    X(const char *, mono_class_get_name, (MonoClass *c)) \
    X(const char *, mono_class_get_namespace, (MonoClass *c)) \
    X(MonoClass *, mono_class_get_parent, (MonoClass *c)) \
    X(MonoType *, mono_class_get_type, (MonoClass *c)) \
    X(MonoClass *, mono_class_from_mono_type, (MonoType *t)) \
    X(int, mono_class_is_valuetype, (MonoClass *c)) \
    X(MonoVTable *, mono_class_vtable, (MonoDomain *d, MonoClass *c)) \
    X(MonoClassField *, mono_class_get_field_from_name, (MonoClass *c, const char *name)) \
    X(MonoMethod *, mono_class_get_method_from_name, (MonoClass *c, const char *name, int param_count)) \
    X(MonoMethod *, mono_class_get_methods, (MonoClass *c, void **iter)) \
    X(void, mono_field_get_value, (MonoObject *obj, MonoClassField *f, void *val)) \
    X(void, mono_field_set_value, (MonoObject *obj, MonoClassField *f, void *val)) \
    X(void, mono_field_static_get_value, (MonoVTable *vt, MonoClassField *f, void *val)) \
    X(void, mono_field_static_set_value, (MonoVTable *vt, MonoClassField *f, void *val)) \
    X(const char *, mono_method_get_name, (MonoMethod *m)) \
    X(MonoMethodSignature *, mono_method_signature, (MonoMethod *m)) \
    X(uint32_t, mono_signature_get_param_count, (MonoMethodSignature *sig)) \
    X(MonoType *, mono_signature_get_params, (MonoMethodSignature *sig, void **iter)) \
    X(char *, mono_type_get_name, (MonoType *t)) \
    X(void, mono_free, (void *p)) \
    X(void *, mono_object_unbox, (MonoObject *o)) \
    X(MonoClass *, mono_object_get_class, (MonoObject *o)) \
    X(uintptr_t, mono_array_length, (MonoArray *a)) \
    X(char *, mono_array_addr_with_size, (MonoArray *a, int size, uintptr_t idx)) \
    X(int32_t, mono_array_element_size, (MonoClass *c)) \
    X(MonoString *, mono_string_new, (MonoDomain *d, const char *s)) \
    X(uint16_t *, mono_string_chars, (MonoString *s)) \
    X(int32_t, mono_string_length, (MonoString *s)) \
    X(MonoObject *, mono_type_get_object, (MonoDomain *d, MonoType *t)) \
    X(MonoThread *, mono_thread_current, (void)) \
    X(MonoThread *, mono_thread_attach, (MonoDomain *d)) \
    X(void, mono_thread_detach, (MonoThread *t))

#define TM_DECL(ret, name, args) extern ret (*name) args;
TM_MONO_API(TM_DECL)
#undef TM_DECL

extern MonoObject *(*orig_mono_runtime_invoke)(MonoMethod *method, void *obj, void **params, MonoObject **exc);

#endif /* TM_MONO_H */
