/// \file Attr.c
/// The table of the GNU attributes Clang 18 knows, and the lists of parsed attributes.
///
/// The table was extracted from Clang 18's `clang/include/clang/Basic/Attr.td` (llvmorg-18.1.3,
/// sha256 fa238313b86eb1211bd0d9661a14822d03bb0f11a65fb4c996db345cdb6ddb7b): every spelling
/// `GNU<"x">`, `GCC<"x">` and `Clang<"x">` of an attribute, the attributes restricted by
/// `TargetSpecificAttr` to a target that is none of subc's left out (those of x86-64 and of AArch64
/// flagged), each compared with Clang 18 on the four targets (`int v __attribute__((x));`:
/// unknown or not). ATTR_FLAG_GCC is a `GCC<>` spelling in Attr.td (Clang's isKnownToGCC());
/// ATTR_FLAG_TYPE was measured (`sizeof(int __attribute__((x)))` without `'x' attribute
/// ignored when parsing type`). ATTR_IGNORE is an attribute restricted by `LangOpts` to another
/// language for which Clang 18 says `'x' attribute ignored` on an object and on a function
/// (measured). ATTR_FLAG_KEPT_FUNCTION and ATTR_FLAG_KEPT_OBJECT were measured: a redeclaration
/// with the attribute after a definition, with a few shapes of arguments, gives Clang's
/// `attribute declaration must precede definition`. The kinds and the actions ATTR_ACT and
/// ATTR_REJECT are subc's choices.

#include "Attr.h"

#include <assert.h>
#include <string.h>

/// The attributes, sorted by name (bytewise).
static const AttrInfo kAttrs[] = {
    {"NSObject", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"__clang_arm_builtin_alias", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_AARCH64},
    {"__clang_arm_mve_strict_polymorphism", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"__const",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"aarch64_sve_pcs", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"aarch64_vector_pcs", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"abi_tag",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"acquire_capability", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"acquire_handle", ATTR_OTHER, ATTR_DROP, 0},
    {"acquire_shared_capability", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"acquired_after", ATTR_OTHER, ATTR_DROP, 0},
    {"acquired_before", ATTR_OTHER, ATTR_DROP, 0},
    {"address_space", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"alias", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"align_value", ATTR_OTHER, ATTR_DROP, 0},
    {"aligned", ATTR_ALIGNED, ATTR_ACT, ATTR_FLAG_GCC},
    {"alloc_align", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"alloc_size", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"always_destroy", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_OBJECT},
    {"always_inline", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"amdgpu_flat_work_group_size", ATTR_OTHER, ATTR_DROP, 0},
    {"amdgpu_kernel", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"amdgpu_num_sgpr", ATTR_OTHER, ATTR_DROP, 0},
    {"amdgpu_num_vgpr", ATTR_OTHER, ATTR_DROP, 0},
    {"amdgpu_waves_per_eu", ATTR_OTHER, ATTR_DROP, 0},
    {"analyzer_noreturn", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"annotate", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"argument_with_type_tag", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"arm_sve_vector_bits", ATTR_OTHER, ATTR_REJECT, ATTR_FLAG_TYPE},
    {"artificial", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"assert_capability", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"assert_exclusive_lock", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"assert_shared_capability", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"assert_shared_lock", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"assume", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"assume_aligned", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"availability", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"available_only_in_default_eval_method", ATTR_OTHER, ATTR_DROP, 0},
    {"blocks", ATTR_OTHER, ATTR_DROP, 0},
    {"bounded", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"btf_decl_tag", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"btf_type_tag", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"callable_when", ATTR_OTHER, ATTR_DROP, 0},
    {"callback", ATTR_OTHER, ATTR_DROP, 0},
    {"called_once", ATTR_OTHER, ATTR_IGNORE, 0},
    {"capability", ATTR_OTHER, ATTR_DROP, 0},
    {"carries_dependency", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"cdecl", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_TYPE},
    {"cf_audited_transfer", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"cf_consumed", ATTR_OTHER, ATTR_DROP, 0},
    {"cf_returns_not_retained", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"cf_returns_retained", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"cf_unknown_transfer", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"cfi_canonical_jump_table", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"clang_builtin_alias", ATTR_OTHER, ATTR_DROP, 0},
    {"cleanup", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"cmse_nonsecure_call", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"code_align", ATTR_OTHER, ATTR_DROP, 0},
    {"cold", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"common", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_OBJECT},
    {"const",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"constant", ATTR_OTHER, ATTR_IGNORE, 0},
    {"constructor", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"consumable", ATTR_OTHER, ATTR_DROP, 0},
    {"consumable_auto_cast_state", ATTR_OTHER, ATTR_DROP, 0},
    {"consumable_set_state_on_read", ATTR_OTHER, ATTR_DROP, 0},
    {"convergent", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"coro_disable_lifetimebound", ATTR_OTHER, ATTR_IGNORE, 0},
    {"coro_lifetimebound", ATTR_OTHER, ATTR_IGNORE, 0},
    {"coro_only_destroy_when_complete", ATTR_OTHER, ATTR_IGNORE, 0},
    {"coro_return_type", ATTR_OTHER, ATTR_IGNORE, 0},
    {"coro_wrapper", ATTR_OTHER, ATTR_IGNORE, 0},
    {"counted_by", ATTR_OTHER, ATTR_DROP, 0},
    {"cpu_dispatch", ATTR_OTHER, ATTR_DROP, 0},
    {"cpu_specific", ATTR_OTHER, ATTR_DROP, 0},
    {"cudart_builtin", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"deprecated", ATTR_DEPRECATED, ATTR_ACT, ATTR_FLAG_GCC},
    {"destructor", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"device", ATTR_OTHER, ATTR_IGNORE, 0},
    {"device_builtin", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"device_builtin_surface_type", ATTR_OTHER, ATTR_IGNORE, 0},
    {"device_builtin_texture_type", ATTR_OTHER, ATTR_IGNORE, 0},
    {"diagnose_as_builtin", ATTR_OTHER, ATTR_DROP, 0},
    {"diagnose_if", ATTR_OTHER, ATTR_DROP, 0},
    {"disable_sanitizer_instrumentation",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"disable_tail_calls", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"enable_if", ATTR_OTHER, ATTR_DROP, 0},
    {"enforce_read_only_placement", ATTR_OTHER, ATTR_DROP, 0},
    {"enforce_tcb", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"enforce_tcb_leaf", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"enum_extensibility", ATTR_OTHER, ATTR_DROP, 0},
    {"error", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"exclude_from_explicit_instantiation",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"exclusive_lock_function", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"exclusive_locks_required", ATTR_OTHER, ATTR_DROP, 0},
    {"exclusive_trylock_function", ATTR_OTHER, ATTR_DROP, 0},
    {"ext_vector_type", ATTR_OTHER, ATTR_REJECT, ATTR_FLAG_TYPE},
    {"external_source_symbol", ATTR_OTHER, ATTR_DROP, 0},
    {"fallthrough", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"fastcall", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_TYPE},
    {"flag_enum", ATTR_OTHER, ATTR_DROP, 0},
    {"flatten", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"force_align_arg_pointer",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_X86_64 | ATTR_FLAG_KEPT_FUNCTION},
    {"format", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"format_arg", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"function_return", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_X86_64},
    {"global", ATTR_OTHER, ATTR_IGNORE, 0},
    {"gnu_inline", ATTR_GNU_INLINE, ATTR_ACT, ATTR_FLAG_GCC},
    {"guarded_by", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_OBJECT},
    {"guarded_var", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_OBJECT},
    {"host", ATTR_OTHER, ATTR_IGNORE, 0},
    {"hot", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"ibaction", ATTR_OTHER, ATTR_DROP, 0},
    {"iboutlet", ATTR_OTHER, ATTR_DROP, 0},
    {"iboutletcollection", ATTR_OTHER, ATTR_DROP, 0},
    {"ifunc", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"init_priority", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"intel_ocl_bicc", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"intel_reqd_sub_group_size", ATTR_OTHER, ATTR_DROP, 0},
    {"internal_linkage", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_OBJECT},
    {"interrupt", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_X86_64},
    {"kernel", ATTR_OTHER, ATTR_IGNORE, 0},
    {"launch_bounds", ATTR_OTHER, ATTR_IGNORE, 0},
    {"leaf", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"lifetimebound", ATTR_OTHER, ATTR_IGNORE, 0},
    {"loader_uninitialized", ATTR_OTHER, ATTR_DROP, 0},
    {"lock_returned", ATTR_OTHER, ATTR_DROP, 0},
    {"lockable", ATTR_OTHER, ATTR_DROP, 0},
    {"locks_excluded", ATTR_OTHER, ATTR_DROP, 0},
    {"lto_visibility_public", ATTR_OTHER, ATTR_DROP, 0},
    {"m68k_rtd", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"malloc", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"managed", ATTR_OTHER, ATTR_IGNORE, 0},
    {"matrix_type", ATTR_OTHER, ATTR_REJECT, ATTR_FLAG_TYPE},
    {"may_alias", ATTR_MAY_ALIAS, ATTR_ACT, ATTR_FLAG_GCC | ATTR_FLAG_TYPE},
    {"maybe_undef", ATTR_OTHER, ATTR_DROP, 0},
    {"mig_server_routine", ATTR_OTHER, ATTR_DROP, 0},
    {"min_vector_width", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"minsize", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"mode", ATTR_MODE, ATTR_ACT, ATTR_FLAG_GCC},
    {"ms_abi", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_TYPE},
    {"ms_struct", ATTR_MS_STRUCT, ATTR_REJECT, ATTR_FLAG_GCC},
    {"musttail", ATTR_OTHER, ATTR_DROP, 0},
    {"naked", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"neon_polyvector_type", ATTR_OTHER, ATTR_REJECT, ATTR_FLAG_TYPE},
    {"neon_vector_type", ATTR_OTHER, ATTR_REJECT, ATTR_FLAG_TYPE},
    {"no_address_safety_analysis",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"no_builtin", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"no_caller_saved_registers",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_TYPE | ATTR_FLAG_X86_64},
    {"no_destroy", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_OBJECT},
    {"no_instrument_function", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"no_profile_instrument_function",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"no_randomize_layout", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"no_sanitize", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"no_sanitize_address",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"no_sanitize_memory",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"no_sanitize_thread",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"no_speculative_load_hardening", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"no_split_stack", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"no_stack_protector", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"no_thread_safety_analysis", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"nocf_check", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_TYPE},
    {"nocommon", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_OBJECT},
    {"nodebug",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"noderef", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"noduplicate", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"noescape", ATTR_OTHER, ATTR_DROP, 0},
    {"noinline", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"nomerge", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"nonnull", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"noreturn", ATTR_NORETURN, ATTR_ACT, ATTR_FLAG_GCC | ATTR_FLAG_TYPE},
    {"nosvm", ATTR_OTHER, ATTR_IGNORE, 0},
    {"not_tail_called", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"nothrow", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"nouwtable", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"ns_consumed", ATTR_OTHER, ATTR_DROP, 0},
    {"ns_consumes_self", ATTR_OTHER, ATTR_DROP, 0},
    {"ns_error_domain", ATTR_OTHER, ATTR_DROP, 0},
    {"ns_returns_autoreleased", ATTR_OTHER, ATTR_DROP, 0},
    {"ns_returns_not_retained", ATTR_OTHER, ATTR_DROP, 0},
    {"ns_returns_retained", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"nv_weak", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"objc_arc_weak_reference_unavailable", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_boxable", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_bridge", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_bridge_mutable", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_bridge_related", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_class_stub", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_designated_initializer", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_direct", ATTR_OTHER, ATTR_IGNORE, 0},
    {"objc_direct_members", ATTR_OTHER, ATTR_IGNORE, 0},
    {"objc_exception", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_externally_retained", ATTR_OTHER, ATTR_IGNORE, 0},
    {"objc_gc", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"objc_independent_class", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_method_family", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_non_runtime_protocol", ATTR_OTHER, ATTR_IGNORE, 0},
    {"objc_nonlazy_class", ATTR_OTHER, ATTR_IGNORE, 0},
    {"objc_ownership", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"objc_precise_lifetime", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_protocol_requires_explicit_implementation", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_requires_property_definitions", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_requires_super", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_returns_inner_pointer", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_root_class", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_runtime_name", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_runtime_visible", ATTR_OTHER, ATTR_DROP, 0},
    {"objc_subclassing_restricted", ATTR_OTHER, ATTR_DROP, 0},
    {"opencl_constant", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"opencl_generic", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"opencl_global", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"opencl_global_device", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"opencl_global_host", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"opencl_local", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"opencl_private", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"opencl_unroll_hint", ATTR_OTHER, ATTR_DROP, 0},
    {"optnone", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"os_consumed", ATTR_OTHER, ATTR_DROP, 0},
    {"os_consumes_this", ATTR_OTHER, ATTR_DROP, 0},
    {"os_returns_not_retained", ATTR_OTHER, ATTR_DROP, 0},
    {"os_returns_retained", ATTR_OTHER, ATTR_DROP, 0},
    {"os_returns_retained_on_non_zero", ATTR_OTHER, ATTR_DROP, 0},
    {"os_returns_retained_on_zero", ATTR_OTHER, ATTR_DROP, 0},
    {"overloadable", ATTR_OVERLOADABLE, ATTR_ACT, 0},
    {"ownership_holds", ATTR_OTHER, ATTR_DROP, 0},
    {"ownership_returns", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"ownership_takes", ATTR_OTHER, ATTR_DROP, 0},
    {"packed", ATTR_PACKED, ATTR_ACT, ATTR_FLAG_GCC},
    {"param_typestate", ATTR_OTHER, ATTR_DROP, 0},
    {"pascal", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"pass_dynamic_object_size", ATTR_OTHER, ATTR_DROP, 0},
    {"pass_object_size", ATTR_OTHER, ATTR_DROP, 0},
    {"patchable_function_entry", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"pcs", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_TYPE},
    {"pointer_with_type_tag", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"preferred_name", ATTR_OTHER, ATTR_DROP, 0},
    {"preferred_type", ATTR_OTHER, ATTR_DROP, 0},
    {"preserve_all", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"preserve_most", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"pt_guarded_by", ATTR_OTHER, ATTR_DROP, 0},
    {"pt_guarded_var", ATTR_OTHER, ATTR_DROP, 0},
    {"pure",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"randomize_layout", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"regcall", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_TYPE},
    {"regparm", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_TYPE},
    {"reinitializes", ATTR_OTHER, ATTR_DROP, 0},
    {"release_capability", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"release_generic_capability", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"release_handle", ATTR_OTHER, ATTR_DROP, 0},
    {"release_shared_capability", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"reqd_work_group_size", ATTR_OTHER, ATTR_DROP, 0},
    {"require_constant_initialization", ATTR_OTHER, ATTR_IGNORE, 0},
    {"requires_capability", ATTR_OTHER, ATTR_DROP, 0},
    {"requires_shared_capability", ATTR_OTHER, ATTR_DROP, 0},
    {"retain",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"return_typestate", ATTR_OTHER, ATTR_DROP, 0},
    {"returns_nonnull", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"returns_twice", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"riscv_rvv_vector_bits", ATTR_OTHER, ATTR_REJECT, ATTR_FLAG_TYPE},
    {"scoped_lockable", ATTR_OTHER, ATTR_DROP, 0},
    {"section",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"selectany",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"sentinel", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"set_typestate", ATTR_OTHER, ATTR_DROP, 0},
    {"shared", ATTR_OTHER, ATTR_IGNORE, 0},
    {"shared_capability", ATTR_OTHER, ATTR_DROP, 0},
    {"shared_lock_function", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"shared_locks_required", ATTR_OTHER, ATTR_DROP, 0},
    {"shared_trylock_function", ATTR_OTHER, ATTR_DROP, 0},
    {"speculative_load_hardening", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"standalone_debug", ATTR_OTHER, ATTR_IGNORE, 0},
    {"stdcall", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_TYPE},
    {"suppress", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_OBJECT},
    {"swift_async", ATTR_OTHER, ATTR_DROP, 0},
    {"swift_async_context", ATTR_OTHER, ATTR_DROP, 0},
    {"swift_async_error", ATTR_OTHER, ATTR_DROP, 0},
    {"swift_async_name", ATTR_OTHER, ATTR_DROP, 0},
    {"swift_attr", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"swift_bridge", ATTR_OTHER, ATTR_DROP, 0},
    {"swift_bridged_typedef", ATTR_OTHER, ATTR_DROP, 0},
    {"swift_context", ATTR_OTHER, ATTR_DROP, 0},
    {"swift_error", ATTR_OTHER, ATTR_DROP, 0},
    {"swift_error_result", ATTR_OTHER, ATTR_DROP, 0},
    {"swift_indirect_result", ATTR_OTHER, ATTR_DROP, 0},
    {"swift_name", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_OBJECT},
    {"swift_newtype", ATTR_OTHER, ATTR_DROP, 0},
    {"swift_objc_members", ATTR_OTHER, ATTR_DROP, 0},
    {"swift_private", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"swift_wrapper", ATTR_OTHER, ATTR_DROP, 0},
    {"swiftasynccall", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"swiftcall", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"sycl_kernel", ATTR_OTHER, ATTR_IGNORE, 0},
    {"sycl_special_class", ATTR_OTHER, ATTR_IGNORE, 0},
    {"sysv_abi", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_TYPE},
    {"target", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"target_clones", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"target_version", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"test_typestate", ATTR_OTHER, ATTR_DROP, 0},
    {"thiscall", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_TYPE},
    {"tls_model", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"transparent_union", ATTR_TRANSPARENT_UNION, ATTR_ACT, ATTR_FLAG_GCC},
    {"trivial_abi", ATTR_OTHER, ATTR_IGNORE, 0},
    {"try_acquire_capability", ATTR_OTHER, ATTR_DROP, 0},
    {"try_acquire_shared_capability", ATTR_OTHER, ATTR_DROP, 0},
    {"type_tag_for_datatype", ATTR_OTHER, ATTR_DROP, 0},
    {"type_visibility", ATTR_OTHER, ATTR_DROP, 0},
    {"unavailable", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"uninitialized", ATTR_OTHER, ATTR_DROP, 0},
    {"unlock_function", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"unsafe_buffer_usage", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"unused", ATTR_UNUSED, ATTR_ACT, ATTR_FLAG_GCC},
    {"use_handle", ATTR_OTHER, ATTR_DROP, 0},
    {"used",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"using_if_exists", ATTR_OTHER, ATTR_DROP, 0},
    {"vec_type_hint", ATTR_OTHER, ATTR_DROP, 0},
    {"vecreturn", ATTR_OTHER, ATTR_DROP, 0},
    {"vector_size", ATTR_OTHER, ATTR_REJECT, ATTR_FLAG_GCC | ATTR_FLAG_TYPE},
    {"vectorcall", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_TYPE},
    {"visibility",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"warn_unused", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"warn_unused_result", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION},
    {"warning", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
    {"weak",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"weak_import", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"weakref",
     ATTR_OTHER,
     ATTR_DROP,
     ATTR_FLAG_GCC | ATTR_FLAG_KEPT_FUNCTION | ATTR_FLAG_KEPT_OBJECT},
    {"work_group_size_hint", ATTR_OTHER, ATTR_DROP, 0},
    {"xray_always_instrument", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"xray_log_args", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"xray_never_instrument", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_KEPT_FUNCTION},
    {"zero_call_used_regs", ATTR_OTHER, ATTR_DROP, ATTR_FLAG_GCC},
};

StringRef Attr_normalizeName(StringRef spelling) {
  if (spelling.length >= 4 && spelling.data[0] == '_' && spelling.data[1] == '_' &&
      spelling.data[spelling.length - 1] == '_' && spelling.data[spelling.length - 2] == '_')
    return StringRef_substr(spelling, 2, spelling.length - 4);
  return spelling;
}

/// \param name A name.
/// \param entry A name of the table, NUL-terminated.
/// \return a negative, zero or positive value as \p name sorts before, as or after \p entry.
static int compareName(StringRef name, const char *entry) {
  size_t len = strlen(entry);
  size_t n = name.length < len ? name.length : len;
  int c = n ? memcmp(name.data, entry, n) : 0;
  if (c)
    return c;
  return name.length < len ? -1 : name.length > len ? 1 : 0;
}

const AttrInfo *Attr_lookup(StringRef spelling, const Target *target) {
  StringRef name = Attr_normalizeName(spelling);
  size_t lo = 0, hi = sizeof(kAttrs) / sizeof(kAttrs[0]);
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    int c = compareName(name, kAttrs[mid].name);
    if (c < 0) {
      hi = mid;
    } else if (c > 0) {
      lo = mid + 1;
    } else {
      const AttrInfo *info = &kAttrs[mid];
      if ((info->flags & ATTR_FLAG_X86_64) && target->arch != TARGET_ARCH_X86_64)
        return NULL;
      if ((info->flags & ATTR_FLAG_AARCH64) && target->arch != TARGET_ARCH_AARCH64)
        return NULL;
      return info;
    }
  }
  return NULL;
}

size_t Attr_tableSize(void) {
  return sizeof(kAttrs) / sizeof(kAttrs[0]);
}

const AttrInfo *Attr_tableEntry(size_t i) {
  assert(i < Attr_tableSize() && "index out of range");
  return &kAttrs[i];
}

void AttrList_init(AttrList *list) {
  list->first = list->last = NULL;
}

void AttrList_append(AttrList *list, Attr *a) {
  a->next = NULL;
  if (list->last)
    list->last->next = a;
  else
    list->first = a;
  list->last = a;
}

void AttrList_appendList(AttrList *list, AttrList *other) {
  if (!other->first)
    return;
  if (list->last)
    list->last->next = other->first;
  else
    list->first = other->first;
  list->last = other->last;
  other->first = other->last = NULL;
}

bool AttrList_has(const AttrList *list, AttrKind kind) {
  return AttrList_find(list, kind) != NULL;
}

const Attr *AttrList_find(const AttrList *list, AttrKind kind) {
  for (const Attr *a = list->first; a; a = a->next) {
    if (a->kind == kind)
      return a;
  }
  return NULL;
}

bool AttrList_hasRejected(const AttrList *list) {
  for (const Attr *a = list->first; a; a = a->next) {
    if (a->info && a->info->action == ATTR_REJECT && a->kind != ATTR_MS_STRUCT)
      return true;
  }
  return false;
}
