/**
 * @file consolidated_tests.c
 * @brief Consolidated test runner that runs all unit tests
 *
 * This runner compiles all test object files together and provides
 * a unified interface for running tests with pattern matching.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Structure to hold test information
typedef struct {
  const char *name;
  int (*func)(void);
} Test;

// External main functions from each test file
extern int test_bufferz_main(void);
extern int test_stringref_main(void);
extern int test_growable_buffer_main(void);
extern int test_file_reader_main(void);
extern int test_fixedsizepool_main(void);
extern int test_sourcebuffer_main(void);
extern int test_expansion_data_main(void);
extern int test_sourcemgr_main(void);
extern int test_warning_kinds_main(void);
extern int test_error_limit_main(void);
extern int test_diag_recorder_main(void);
extern int test_diagnostic_render_main(void);
extern int test_expansion_loc_main(void);
extern int test_xmalloc_main(void);
extern int test_uintptr_table_main(void);
extern int test_stringbuffer_main(void);
extern int test_void_vector_main(void);
extern int test_varsize_fifo_main(void);
extern int test_varsizevector_main(void);
extern int test_typed_ptr_vector_main(void);
extern int test_algo_main(void);
extern int test_bumpallocator_main(void);
extern int test_terminal_main(void);
extern int test_testsourcemgr_main(void);
extern int test_string_table_main(void);
extern int test_ident_table_main(void);
extern int test_token_stream_main(void);
extern int test_token_stream_api_main(void);
extern int test_type_main(void);
extern int test_type_compat_main(void);
extern int test_type_noreturn_main(void);
extern int test_type_atomic_main(void);
extern int test_type_atomic_layout_main(void);
extern int test_decl_main(void);
extern int test_scope_main(void);
extern int test_sema_types_main(void);
extern int test_sema_decl_main(void);
extern int test_sema_expr_convert_main(void);
extern int test_sema_gnu_conditional_main(void);
extern int test_parse_decl_main(void);
extern int test_attr_main(void);
extern int test_parse_expr_main(void);
extern int test_parse_expr_warn_main(void);
extern int test_parse_expr_forms_main(void);
extern int test_body_expr_main(void);
extern int test_sema_attr_main(void);
extern int test_sema_availability_main(void);
extern int test_sema_knr_main(void);
extern int test_parse_body_errors_main(void);
extern int test_parse_stmt_main(void);
extern int test_stmt_main(void);
extern int test_tree_main(void);
extern int test_tree_dump_main(void);
extern int test_parse_atomic_main(void);
extern int test_sema_const_main(void);
extern int test_type_arith_main(void);
extern int test_int128_main(void);
extern int test_const_int_main(void);
extern int test_const_cases_main(void);
extern int test_const_float_main(void);
extern int test_const_complex_main(void);
extern int test_const_address_main(void);
extern int test_sema_arena_main(void);
extern int test_sema_atomic_main(void);
extern int test_sema_block_decl_main(void);
extern int test_sema_switch_main(void);
extern int test_sema_fallthrough_main(void);
extern int test_flow_points_main(void);
extern int test_sema_flow_main(void);
extern int test_sema_flow_cond_main(void);
extern int test_sema_call_warn_main(void);
extern int test_sema_return_address_main(void);
extern int test_sema_unused_main(void);
extern int test_sema_stmt_warn_main(void);
extern int test_sema_compare_warn_main(void);
extern int test_sema_sequence_main(void);
extern int test_sema_waiting_main(void);
extern int test_sema_warned_value_main(void);
extern int test_sema_jump_main(void);
extern int test_sema_init_main(void);
extern int test_sema_recovery_main(void);
extern int test_decl_dump_main(void);
extern int test_layout_assert_main(void);
extern int test_float_conv_main(void);
extern int test_float_format_main(void);
extern int test_float_env_main(void);
extern int test_float_literal_main(void);
extern int test_type_size_main(void);
extern int test_type_size_limit_main(void);
extern int test_record_layout_main(void);
extern int test_pragma_pack_main(void);
extern int test_stringref_void_table_main(void);
extern int test_parsestring_main(void);
extern int test_parsehostfloat_main(void);
extern int test_parsehostint_main(void);
extern int test_pplex_main(void);
extern int test_pp_cond_main(void);
extern int test_pp_directives_main(void);
extern int test_pp_expr_main(void);
extern int test_pp_line_main(void);
extern int test_pp_locations_main(void);
extern int test_pp_predefined_main(void);
extern int test_pp_dump_main(void);
extern int test_pp_feature_tests_main(void);
extern int test_pp_macros_main(void);
extern int test_pp_ops_main(void);
extern int test_pp_include_main(void);
extern int test_pp_pragma_main(void);
extern int test_small_vector_main(void);
extern int test_hello_main(void);
extern int test_rbtree_main(void);
extern int test_host_types_main(void);
extern int test_host_file_access_main(void);
extern int test_include_search_main(void);
extern int test_include_next_main(void);
extern int test_include_defaults_main(void);
extern int test_target_main(void);
extern int test_resource_dir_main(void);
extern int test_deployment_target_main(void);
extern int test_macos_sdk_main(void);

// Array of all tests
static Test tests[] = {
    {"bufferz", test_bufferz_main},
    {"stringref", test_stringref_main},
    {"growable_buffer", test_growable_buffer_main},
    {"file_reader", test_file_reader_main},
    {"fixedsizepool", test_fixedsizepool_main},
    {"sourcebuffer", test_sourcebuffer_main},
    {"expansion_data", test_expansion_data_main},
    {"sourcemgr", test_sourcemgr_main},
    {"warning_kinds", test_warning_kinds_main},
    {"error_limit", test_error_limit_main},
    {"diag_recorder", test_diag_recorder_main},
    {"diagnostic_render", test_diagnostic_render_main},
    {"expansion_loc", test_expansion_loc_main},
    {"xmalloc", test_xmalloc_main},
    {"uintptr_table", test_uintptr_table_main},
    {"stringbuffer", test_stringbuffer_main},
    {"void_vector", test_void_vector_main},
    {"varsize_fifo", test_varsize_fifo_main},
    {"varsizevector", test_varsizevector_main},
    {"typed_ptr_vector", test_typed_ptr_vector_main},
    {"algo", test_algo_main},
    {"bumpallocator", test_bumpallocator_main},
    {"terminal", test_terminal_main},
    {"testsourcemgr", test_testsourcemgr_main},
    {"string_table", test_string_table_main},
    {"ident_table", test_ident_table_main},
    {"token_stream", test_token_stream_main},
    {"token_stream_api", test_token_stream_api_main},
    {"type_table", test_type_main},
    {"type_compat", test_type_compat_main},
    {"type_noreturn", test_type_noreturn_main},
    {"type_atomic", test_type_atomic_main},
    {"type_atomic_layout", test_type_atomic_layout_main},
    {"decl", test_decl_main},
    {"scope", test_scope_main},
    {"sema_types", test_sema_types_main},
    {"sema_decl", test_sema_decl_main},
    {"sema_expr_convert", test_sema_expr_convert_main},
    {"sema_gnu_conditional", test_sema_gnu_conditional_main},
    {"parse_decl", test_parse_decl_main},
    {"attr", test_attr_main},
    {"parse_expr", test_parse_expr_main},
    {"parse_expr_warn", test_parse_expr_warn_main},
    {"parse_expr_forms", test_parse_expr_forms_main},
    {"body_expr", test_body_expr_main},
    {"sema_attr", test_sema_attr_main},
    {"sema_availability", test_sema_availability_main},
    {"sema_knr", test_sema_knr_main},
    {"parse_body_errors", test_parse_body_errors_main},
    {"parse_stmt", test_parse_stmt_main},
    {"stmt", test_stmt_main},
    {"tree", test_tree_main},
    {"tree_dump", test_tree_dump_main},
    {"parse_atomic", test_parse_atomic_main},
    {"sema_const", test_sema_const_main},
    {"type_arith", test_type_arith_main},
    {"int128", test_int128_main},
    {"const_int", test_const_int_main},
    {"const_cases", test_const_cases_main},
    {"const_float", test_const_float_main},
    {"const_complex", test_const_complex_main},
    {"const_address", test_const_address_main},
    {"sema_arena", test_sema_arena_main},
    {"sema_atomic", test_sema_atomic_main},
    {"sema_block_decl", test_sema_block_decl_main},
    {"sema_switch", test_sema_switch_main},
    {"sema_fallthrough", test_sema_fallthrough_main},
    {"flow_points", test_flow_points_main},
    {"sema_flow", test_sema_flow_main},
    {"sema_flow_cond", test_sema_flow_cond_main},
    {"sema_call_warn", test_sema_call_warn_main},
    {"sema_return_address", test_sema_return_address_main},
    {"sema_unused", test_sema_unused_main},
    {"sema_stmt_warn", test_sema_stmt_warn_main},
    {"sema_compare_warn", test_sema_compare_warn_main},
    {"sema_sequence", test_sema_sequence_main},
    {"sema_waiting", test_sema_waiting_main},
    {"sema_warned_value", test_sema_warned_value_main},
    {"sema_jump", test_sema_jump_main},
    {"sema_init", test_sema_init_main},
    {"sema_recovery", test_sema_recovery_main},
    {"decl_dump", test_decl_dump_main},
    {"layout_assert", test_layout_assert_main},
    {"float_conv", test_float_conv_main},
    {"float_format", test_float_format_main},
    {"float_env", test_float_env_main},
    {"float_literal", test_float_literal_main},
    {"type_size", test_type_size_main},
    {"type_size_limit", test_type_size_limit_main},
    {"record_layout", test_record_layout_main},
    {"pragma_pack", test_pragma_pack_main},
    {"stringref_void_table", test_stringref_void_table_main},
    {"parsestring", test_parsestring_main},
    {"parsehostfloat", test_parsehostfloat_main},
    {"parsehostint", test_parsehostint_main},
    {"pplex", test_pplex_main},
    {"pp_cond", test_pp_cond_main},
    {"pp_directives", test_pp_directives_main},
    {"pp_expr", test_pp_expr_main},
    {"pp_line", test_pp_line_main},
    {"pp_locations", test_pp_locations_main},
    {"pp_predefined", test_pp_predefined_main},
    {"pp_dump", test_pp_dump_main},
    {"pp_feature_tests", test_pp_feature_tests_main},
    {"pp_macros", test_pp_macros_main},
    {"pp_ops", test_pp_ops_main},
    {"pp_include", test_pp_include_main},
    {"pp_pragma", test_pp_pragma_main},
    {"small_vector", test_small_vector_main},
    {"hello", test_hello_main},
    {"rbtree", test_rbtree_main},
    {"host_types", test_host_types_main},
    {"host_file_access", test_host_file_access_main},
    {"include_search", test_include_search_main},
    {"include_next", test_include_next_main},
    {"include_defaults", test_include_defaults_main},
    {"target", test_target_main},
    {"resource_dir", test_resource_dir_main},
    {"deployment_target", test_deployment_target_main},
    {"macos_sdk", test_macos_sdk_main},
};

static const int num_tests = sizeof(tests) / sizeof(tests[0]);

static int run_test(const Test *test) {
  printf("========================================\n");
  printf("Running test: %s\n", test->name);
  printf("========================================\n");

  int result = test->func();

  if (result == 0) {
    printf("\n✓ Test %s PASSED\n\n", test->name);
  } else {
    printf("\n✗ Test %s FAILED (exit code: %d)\n\n", test->name, result);
  }

  return result;
}

static int matches_pattern(const char *name, const char *pattern) {
  if (!pattern || pattern[0] == '\0') {
    return 1; // Empty pattern matches all
  }
  return strstr(name, pattern) != NULL;
}

static void print_usage(const char *prog) {
  printf("Usage: %s [options] [pattern]\n", prog);
  printf("\nOptions:\n");
  printf("  -l, --list    List all available tests\n");
  printf("  -h, --help    Show this help message\n");
  printf("\nPattern:\n");
  printf("  Run only tests whose names contain the pattern (substring match)\n");
  printf("  If no pattern is specified, all tests are run\n");
}

static void list_tests(void) {
  printf("Available tests:\n");
  for (int i = 0; i < num_tests; i++) {
    printf("  %s\n", tests[i].name);
  }
}

int main(int argc, char *argv[]) {
  const char *pattern = NULL;

  // Parse arguments
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
      print_usage(argv[0]);
      return 0;
    } else if (strcmp(argv[i], "-l") == 0 || strcmp(argv[i], "--list") == 0) {
      list_tests();
      return 0;
    } else if (argv[i][0] != '-') {
      pattern = argv[i];
      break;
    } else {
      fprintf(stderr, "Unknown option: %s\n", argv[i]);
      print_usage(argv[0]);
      return 1;
    }
  }

  // Count matching tests
  int matching_tests = 0;
  for (int i = 0; i < num_tests; i++) {
    if (matches_pattern(tests[i].name, pattern)) {
      matching_tests++;
    }
  }

  if (matching_tests == 0) {
    printf("No tests match pattern: %s\n", pattern);
    return 0;
  }

  // Run tests
  printf("Running %d tests", matching_tests);
  if (pattern) {
    printf(" matching pattern '%s'", pattern);
  }
  printf("\n\n");

  int passed = 0;
  int failed = 0;

  for (int i = 0; i < num_tests; i++) {
    if (matches_pattern(tests[i].name, pattern)) {
      if (run_test(&tests[i]) == 0) {
        passed++;
      } else {
        failed++;
      }
    }
  }

  // Summary
  printf("========================================\n");
  printf("SUMMARY:\n");
  printf("  Total:  %d\n", passed + failed);
  printf("  Passed: %d\n", passed);
  printf("  Failed: %d\n", failed);
  printf("========================================\n");

  return failed > 0 ? 1 : 0;
}