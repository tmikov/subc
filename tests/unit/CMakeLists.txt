# Unit tests for c99 project

# Include the src directory for headers
include_directories(${PROJECT_SOURCE_DIR}/src)

# Consolidated test executable
add_executable(all_tests
    consolidated_tests.c
    ConstCases.c
    ExpansionWriter.c
    FloatFixture.c
    LayoutFixture.c
    MemFileAccess.c
    PPFixture.c
    SearchFixture.c
    SemaFixture.c
    StreamFixture.c
    BodyReader.c
    ParserFixture.c
    TestSourceMgr.c
    test_algo.c
    test_bufferz.c
    test_bumpallocator.c
    test_const_cases.c
    test_decl_dump.c
    test_layout_assert.c
    test_const_address.c
    test_sema_arena.c
    test_sema_atomic.c
    test_sema_block_decl.c
    test_sema_switch.c
    test_sema_fallthrough.c
    test_flow_points.c
    test_sema_flow.c
    test_sema_flow_cond.c
    test_sema_call_warn.c
    test_sema_return_address.c
    test_sema_unused.c
    test_sema_stmt_warn.c
    test_sema_compare_warn.c
    test_sema_sequence.c
    test_sema_waiting.c
    test_sema_warned_value.c
    test_sema_jump.c
    test_sema_init.c
    test_sema_recovery.c
    test_const_complex.c
    test_const_float.c
    test_const_int.c
    test_deployment_target.c
    test_diagnostic_render.c
    test_expansion_data.c
    test_expansion_loc.c
    test_file_reader.c
    test_fixedsizepool.c
    test_float_conv.c
    test_float_env.c
    test_float_format.c
    test_float_literal.c
    test_growable_buffer.c
    test_hello.c
    test_host_file_access.c
    test_host_types.c
    test_ident_table.c
    test_include_defaults.c
    test_include_next.c
    test_include_search.c
    test_int128.c
    test_macos_sdk.c
    test_parsehostfloat.c
    test_parsehostint.c
    test_parsestring.c
    test_pp_cond.c
    test_pp_directives.c
    test_pp_dump.c
    test_pp_feature_tests.c
    test_pp_expr.c
    test_pp_line.c
    test_pp_locations.c
    test_pp_predefined.c
    test_pp_macros.c
    test_pp_ops.c
    test_pp_include.c
    test_pp_pragma.c
    test_pragma_pack.c
    test_pplex.c
    test_rbtree.c
    test_record_layout.c
    test_resource_dir.c
    test_small_vector.c
    test_sourcebuffer.c
    test_sourcemgr.c
    test_error_limit.c
    test_diag_recorder.c
    test_warning_kinds.c
    test_string_table.c
    test_stringbuffer.c
    test_stringref.c
    test_stringref_void_table.c
    test_target.c
    test_terminal.c
    test_token_stream.c
    test_token_stream_api.c
    test_type.c
    test_type_arith.c
    test_type_atomic.c
    test_type_atomic_layout.c
    test_type_compat.c
    test_type_noreturn.c
    test_decl.c
    test_scope.c
    test_sema_types.c
    test_sema_decl.c
    test_sema_expr_convert.c
    test_sema_gnu_conditional.c
    test_parse_decl.c
    test_attr.c
    test_parse_expr.c
    test_parse_expr_warn.c
    test_parse_expr_forms.c
    test_parse_atomic.c
    test_body_expr.c
    test_sema_attr.c
    test_sema_availability.c
    test_sema_knr.c
    test_parse_body_errors.c
    test_parse_stmt.c
    test_stmt.c
    test_tree.c
    test_tree_dump.c
    test_sema_const.c
    test_type_size.c
    test_type_size_limit.c
    test_testsourcemgr.c
    test_typed_ptr_vector.c
    test_uintptr_table.c
    test_varsize_fifo.c
    test_varsizevector.c
    test_void_vector.c
    test_xmalloc.c
    # The driver's DeploymentTarget, MacosSdk and ResourceDir, which need nothing else of the
    # driver.
    ${PROJECT_SOURCE_DIR}/src/DeploymentTarget.c
    ${PROJECT_SOURCE_DIR}/src/MacosSdk.c
    ${PROJECT_SOURCE_DIR}/src/ResourceDir.c
)
# The template tests call the templates' placeholder functions directly.
target_link_libraries(all_tests incsearch c99core template_check)
# test_parse_stmt.c parses on a thread with a small stack.
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
target_link_libraries(all_tests Threads::Threads)
# test_parsehostfloat.c changes the floating-point environment; GCC needs this instead of
# "#pragma STDC FENV_ACCESS ON", which it does not implement.
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    set_source_files_properties(test_parsehostfloat.c PROPERTIES COMPILE_OPTIONS -frounding-math)
endif()

# The measured layout fixtures that test_record_layout.c reads.
set_source_files_properties(test_record_layout.c PROPERTIES COMPILE_DEFINITIONS
    LAYOUT_EXPECTED_PATH="${PROJECT_SOURCE_DIR}/tests/layout/expected.txt")

# The measured constant cases that test_const_cases.c reads.
set_source_files_properties(test_const_cases.c PROPERTIES COMPILE_DEFINITIONS
    CONSTEVAL_EXPECTED_PATH="${PROJECT_SOURCE_DIR}/tests/consteval/expected.txt")

# Add test for running all tests
add_test(NAME all_tests COMMAND all_tests)

# Add individual test entries that use pattern matching
add_test(NAME bufferz COMMAND all_tests bufferz)
add_test(NAME stringref COMMAND all_tests stringref)
add_test(NAME growable_buffer COMMAND all_tests growable_buffer)
add_test(NAME file_reader COMMAND all_tests file_reader)
add_test(NAME sourcebuffer COMMAND all_tests sourcebuffer)
add_test(NAME expansion_data COMMAND all_tests expansion_data)
add_test(NAME sourcemgr COMMAND all_tests sourcemgr)
add_test(NAME warning_kinds COMMAND all_tests warning_kinds)
add_test(NAME error_limit COMMAND all_tests error_limit)
add_test(NAME diag_recorder COMMAND all_tests diag_recorder)
add_test(NAME diagnostic_render COMMAND all_tests diagnostic_render)
add_test(NAME expansion_loc COMMAND all_tests expansion_loc)
add_test(NAME testsourcemgr COMMAND all_tests testsourcemgr)
add_test(NAME xmalloc COMMAND all_tests xmalloc)
add_test(NAME uintptr_table COMMAND all_tests uintptr_table)
add_test(NAME stringbuffer COMMAND all_tests stringbuffer)
add_test(NAME void_vector COMMAND all_tests void_vector)
add_test(NAME varsize_fifo COMMAND all_tests varsize_fifo)
add_test(NAME varsizevector COMMAND all_tests varsizevector)
add_test(NAME typed_ptr_vector COMMAND all_tests typed_ptr_vector)
add_test(NAME algo COMMAND all_tests algo)
add_test(NAME bumpallocator COMMAND all_tests bumpallocator)
add_test(NAME terminal COMMAND all_tests terminal)
add_test(NAME string_table COMMAND all_tests string_table)
add_test(NAME ident_table COMMAND all_tests ident_table)
add_test(NAME token_stream COMMAND all_tests token_stream)
add_test(NAME token_stream_api COMMAND all_tests token_stream_api)
add_test(NAME type_table COMMAND all_tests type_table)
add_test(NAME type_compat COMMAND all_tests type_compat)
add_test(NAME type_noreturn COMMAND all_tests type_noreturn)
add_test(NAME type_atomic COMMAND all_tests type_atomic)
add_test(NAME type_atomic_layout COMMAND all_tests type_atomic_layout)
add_test(NAME decl COMMAND all_tests decl)
add_test(NAME scope COMMAND all_tests scope)
add_test(NAME sema_types COMMAND all_tests sema_types)
add_test(NAME sema_decl COMMAND all_tests sema_decl)
add_test(NAME sema_expr_convert COMMAND all_tests sema_expr_convert)
add_test(NAME sema_gnu_conditional COMMAND all_tests sema_gnu_conditional)
add_test(NAME parse_decl COMMAND all_tests parse_decl)
add_test(NAME attr COMMAND all_tests attr)
add_test(NAME parse_expr COMMAND all_tests parse_expr)
add_test(NAME parse_expr_warn COMMAND all_tests parse_expr_warn)
add_test(NAME parse_expr_forms COMMAND all_tests parse_expr_forms)
add_test(NAME parse_atomic COMMAND all_tests parse_atomic)
add_test(NAME stmt COMMAND all_tests stmt)
add_test(NAME tree COMMAND all_tests tree)
add_test(NAME tree_dump COMMAND all_tests tree_dump)
add_test(NAME body_expr COMMAND all_tests body_expr)
add_test(NAME sema_attr COMMAND all_tests sema_attr)
add_test(NAME sema_availability COMMAND all_tests sema_availability)
add_test(NAME sema_knr COMMAND all_tests sema_knr)
add_test(NAME parse_body_errors COMMAND all_tests parse_body_errors)
add_test(NAME parse_stmt COMMAND all_tests parse_stmt)
add_test(NAME sema_const COMMAND all_tests sema_const)
add_test(NAME type_arith COMMAND all_tests type_arith)
add_test(NAME int128 COMMAND all_tests int128)
add_test(NAME const_int COMMAND all_tests const_int)
add_test(NAME const_cases COMMAND all_tests const_cases)
add_test(NAME const_float COMMAND all_tests const_float)
add_test(NAME const_complex COMMAND all_tests const_complex)
add_test(NAME const_address COMMAND all_tests const_address)
add_test(NAME sema_arena COMMAND all_tests sema_arena)
add_test(NAME sema_atomic COMMAND all_tests sema_atomic)
add_test(NAME sema_block_decl COMMAND all_tests sema_block_decl)
add_test(NAME sema_switch COMMAND all_tests sema_switch)
add_test(NAME sema_fallthrough COMMAND all_tests sema_fallthrough)
add_test(NAME flow_points COMMAND all_tests flow_points)
add_test(NAME sema_flow COMMAND all_tests sema_flow)
add_test(NAME sema_flow_cond COMMAND all_tests sema_flow_cond)
add_test(NAME sema_call_warn COMMAND all_tests sema_call_warn)
add_test(NAME sema_return_address COMMAND all_tests sema_return_address)
add_test(NAME sema_unused COMMAND all_tests sema_unused)
add_test(NAME sema_stmt_warn COMMAND all_tests sema_stmt_warn)
add_test(NAME sema_compare_warn COMMAND all_tests sema_compare_warn)
add_test(NAME sema_sequence COMMAND all_tests sema_sequence)
add_test(NAME sema_waiting COMMAND all_tests sema_waiting)
add_test(NAME sema_warned_value COMMAND all_tests sema_warned_value)
add_test(NAME sema_jump COMMAND all_tests sema_jump)
add_test(NAME sema_init COMMAND all_tests sema_init)
add_test(NAME sema_recovery COMMAND all_tests sema_recovery)
add_test(NAME decl_dump COMMAND all_tests decl_dump)
add_test(NAME layout_assert COMMAND all_tests layout_assert)
add_test(NAME float_conv COMMAND all_tests float_conv)
add_test(NAME float_format COMMAND all_tests float_format)
add_test(NAME float_env COMMAND all_tests float_env)
add_test(NAME float_literal COMMAND all_tests float_literal)
add_test(NAME type_size COMMAND all_tests type_size)
add_test(NAME type_size_limit COMMAND all_tests type_size_limit)
add_test(NAME record_layout COMMAND all_tests record_layout)
add_test(NAME pragma_pack COMMAND all_tests pragma_pack)
add_test(NAME stringref_void_table COMMAND all_tests stringref_void_table)
add_test(NAME parsestring COMMAND all_tests parsestring)
add_test(NAME parsehostfloat COMMAND all_tests parsehostfloat)
add_test(NAME parsehostint COMMAND all_tests parsehostint)
add_test(NAME pplex COMMAND all_tests pplex)
add_test(NAME pp_cond COMMAND all_tests pp_cond)
add_test(NAME pp_directives COMMAND all_tests pp_directives)
add_test(NAME pp_expr COMMAND all_tests pp_expr)
add_test(NAME pp_line COMMAND all_tests pp_line)
add_test(NAME pp_locations COMMAND all_tests pp_locations)
add_test(NAME pp_predefined COMMAND all_tests pp_predefined)
add_test(NAME pp_dump COMMAND all_tests pp_dump)
add_test(NAME pp_feature_tests COMMAND all_tests pp_feature_tests)
add_test(NAME pp_macros COMMAND all_tests pp_macros)
add_test(NAME pp_ops COMMAND all_tests pp_ops)
add_test(NAME pp_include COMMAND all_tests pp_include)
add_test(NAME pp_pragma COMMAND all_tests pp_pragma)
add_test(NAME small_vector COMMAND all_tests small_vector)
add_test(NAME hello COMMAND all_tests hello)
add_test(NAME fixedsizepool COMMAND all_tests fixedsizepool)
add_test(NAME rbtree COMMAND all_tests rbtree)
add_test(NAME host_types COMMAND all_tests host_types)
add_test(NAME host_file_access COMMAND all_tests host_file_access)
add_test(NAME include_search COMMAND all_tests include_search)
add_test(NAME include_next COMMAND all_tests include_next)
add_test(NAME include_defaults COMMAND all_tests include_defaults)
add_test(NAME target COMMAND all_tests target)
add_test(NAME resource_dir COMMAND all_tests resource_dir)
add_test(NAME deployment_target COMMAND all_tests deployment_target)
add_test(NAME macos_sdk COMMAND all_tests macos_sdk)
# A backstop for a call of a tool that hangs where no forked child with an alarm guards it.
set_tests_properties(macos_sdk PROPERTIES TIMEOUT 60)
