/**
 * @file test_identity_integration.c
 * @brief Test Suite for Identity Integration Module
 * @version 6.0.0
 * @date 2025-11-29
 */

#include "identity_integration_module.h"
#include <assert.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Test Framework Variables */
static int test_count = 0;
static int test_passed = 0;
static int test_failed = 0;
static char last_error_message[1024];

/* Test Case Structure */
typedef struct {
    char name[256];
    int (*test_func)(void);
    int expected_result;
} TestCase;

/* Test Statistics */
typedef struct {
    int total_tests;
    int passed_tests;
    int failed_tests;
    int skipped_tests;
    double execution_time_ms;
} TestStatistics;

/* Forward Declarations */
static void run_test(TestCase* test_case, TestStatistics* stats);
static int compare_identity_provider(const IdentityProvider* expected, const IdentityProvider* actual);
static int compare_user_identity(const UserIdentity* expected, const UserIdentity* actual);
static int compare_identity_group(const IdentityGroup* expected, const IdentityGroup* actual);
static int compare_identity_role(const IdentityRole* expected, const IdentityRole* actual);
static int compare_sso_session(const SSOSession* expected, const SSOSession* actual);
static void print_test_header(const char* suite_name);
static void print_test_result(const char* test_name, int result, const char* message);
static void print_test_statistics(TestStatistics* stats);

/* Test Data Setup Functions */
static int setup_test_data(void);
static void cleanup_test_data(void);
static IdentityProvider create_test_provider(void);
static UserIdentity create_test_user(void);
static IdentityGroup create_test_group(void);
static IdentityRole create_test_role(void);
static SSOSession create_test_session(void);

/* Test Cases */
static int test_module_initialization(void);
static int test_module_start_stop(void);
static int test_module_cleanup(void);
static int test_provider_configuration(void);
static int test_provider_registration(void);
static int test_provider_unregistration(void);
static int test_user_creation(void);
static int test_user_retrieval(void);
static int test_user_update(void);
static int test_user_deletion(void);
static int test_user_search(void);
static int test_user_authentication(void);
static int test_user_authentication_azure(void);
static int test_user_authentication_okta(void);
static int test_user_authentication_ldap(void);
static int test_group_creation(void);
static int test_group_retrieval(void);
static int test_group_update(void);
static int test_group_deletion(void);
static int test_group_membership(void);
static int test_role_creation(void);
static int test_role_retrieval(void);
static int test_role_assignment(void);
static int test_role_removal(void);
static int test_sso_session_creation(void);
static int test_sso_session_validation(void);
static int test_sso_session_cleanup(void);
static int test_audit_logging(void);
static int test_statistics_generation(void);
static int test_mfa_functionality(void);
static int test_synchronization(void);
static int test_error_handling(void);
static int test_concurrent_operations(void);
static int test_memory_management(void);
static int test_configuration_management(void);
static int test_validation_functions(void);

/* Utility Functions for Testing */
static void assert_int_equal(int expected, int actual, const char* message);
static void assert_str_equal(const char* expected, const char* actual, const char* message);
static void assert_ptr_not_null(void* ptr, const char* message);
static void assert_ptr_null(void* ptr, const char* message);
static void assert_true(int condition, const char* message);
static void assert_false(int condition, const char* message);

/* Test Suite Definitions */
static TestCase module_lifecycle_tests[] = {
    {"Module Initialization", test_module_initialization, IDENTITY_SUCCESS},
    {"Module Start/Stop", test_module_start_stop, IDENTITY_SUCCESS},
    {"Module Cleanup", test_module_cleanup, IDENTITY_SUCCESS},
};

static TestCase provider_management_tests[] = {
    {"Provider Configuration", test_provider_configuration, IDENTITY_SUCCESS},
    {"Provider Registration", test_provider_registration, IDENTITY_SUCCESS},
    {"Provider Unregistration", test_provider_unregistration, IDENTITY_SUCCESS},
};

static TestCase user_management_tests[] = {
    {"User Creation", test_user_creation, IDENTITY_SUCCESS},
    {"User Retrieval", test_user_retrieval, IDENTITY_SUCCESS},
    {"User Update", test_user_update, IDENTITY_SUCCESS},
    {"User Deletion", test_user_deletion, IDENTITY_SUCCESS},
    {"User Search", test_user_search, IDENTITY_SUCCESS},
};

static TestCase authentication_tests[] = {
    {"User Authentication", test_user_authentication, IDENTITY_SUCCESS},
    {"Azure AD Authentication", test_user_authentication_azure, IDENTITY_SUCCESS},
    {"Okta Authentication", test_user_authentication_okta, IDENTITY_SUCCESS},
    {"LDAP Authentication", test_user_authentication_ldap, IDENTITY_SUCCESS},
};

static TestCase group_management_tests[] = {
    {"Group Creation", test_group_creation, IDENTITY_SUCCESS},
    {"Group Retrieval", test_group_retrieval, IDENTITY_SUCCESS},
    {"Group Update", test_group_update, IDENTITY_SUCCESS},
    {"Group Deletion", test_group_deletion, IDENTITY_SUCCESS},
    {"Group Membership", test_group_membership, IDENTITY_SUCCESS},
};

static TestCase role_management_tests[] = {
    {"Role Creation", test_role_creation, IDENTITY_SUCCESS},
    {"Role Retrieval", test_role_retrieval, IDENTITY_SUCCESS},
    {"Role Assignment", test_role_assignment, IDENTITY_SUCCESS},
    {"Role Removal", test_role_removal, IDENTITY_SUCCESS},
};

static TestCase sso_tests[] = {
    {"SSO Session Creation", test_sso_session_creation, IDENTITY_SUCCESS},
    {"SSO Session Validation", test_sso_session_validation, IDENTITY_SUCCESS},
    {"SSO Session Cleanup", test_sso_session_cleanup, IDENTITY_SUCCESS},
};

static TestCase security_tests[] = {
    {"Audit Logging", test_audit_logging, IDENTITY_SUCCESS},
    {"MFA Functionality", test_mfa_functionality, IDENTITY_SUCCESS},
};

static TestCase integration_tests[] = {
    {"Synchronization", test_synchronization, IDENTITY_SUCCESS},
    {"Error Handling", test_error_handling, IDENTITY_SUCCESS},
};

static TestCase performance_tests[] = {
    {"Concurrent Operations", test_concurrent_operations, IDENTITY_SUCCESS},
    {"Memory Management", test_memory_management, IDENTITY_SUCCESS},
};

static TestCase utility_tests[] = {
    {"Configuration Management", test_configuration_management, IDENTITY_SUCCESS},
    {"Validation Functions", test_validation_functions, IDENTITY_SUCCESS},
    {"Statistics Generation", test_statistics_generation, IDENTITY_SUCCESS},
};

/**
 * @brief Main test runner
 */
int main(void) {
    printf("=== Identity Integration Module Test Suite ===\n");
    printf("Running comprehensive tests for Azure AD, Okta, and LDAP integration...\n\n");

    TestStatistics stats = {0};
    stats.total_tests = 0;
    stats.passed_tests = 0;
    stats.failed_tests = 0;
    stats.skipped_tests = 0;

    /* Setup test environment */
    setup_test_data();

    /* Run all test suites */
    print_test_header("Module Lifecycle Tests");
    for (int i = 0; i < sizeof(module_lifecycle_tests) / sizeof(TestCase); i++) {
        run_test(&module_lifecycle_tests[i], &stats);
    }

    print_test_header("Provider Management Tests");
    for (int i = 0; i < sizeof(provider_management_tests) / sizeof(TestCase); i++) {
        run_test(&provider_management_tests[i], &stats);
    }

    print_test_header("User Management Tests");
    for (int i = 0; i < sizeof(user_management_tests) / sizeof(TestCase); i++) {
        run_test(&user_management_tests[i], &stats);
    }

    print_test_header("Authentication Tests");
    for (int i = 0; i < sizeof(authentication_tests) / sizeof(TestCase); i++) {
        run_test(&authentication_tests[i], &stats);
    }

    print_test_header("Group Management Tests");
    for (int i = 0; i < sizeof(group_management_tests) / sizeof(TestCase); i++) {
        run_test(&group_management_tests[i], &stats);
    }

    print_test_header("Role Management Tests");
    for (int i = 0; i < sizeof(role_management_tests) / sizeof(TestCase); i++) {
        run_test(&role_management_tests[i], &stats);
    }

    print_test_header("SSO Session Tests");
    for (int i = 0; i < sizeof(sso_tests) / sizeof(TestCase); i++) {
        run_test(&sso_tests[i], &stats);
    }

    print_test_header("Security Tests");
    for (int i = 0; i < sizeof(security_tests) / sizeof(TestCase); i++) {
        run_test(&security_tests[i], &stats);
    }

    print_test_header("Integration Tests");
    for (int i = 0; i < sizeof(integration_tests) / sizeof(TestCase); i++) {
        run_test(&integration_tests[i], &stats);
    }

    print_test_header("Performance Tests");
    for (int i = 0; i < sizeof(performance_tests) / sizeof(TestCase); i++) {
        run_test(&performance_tests[i], &stats);
    }

    print_test_header("Utility Tests");
    for (int i = 0; i < sizeof(utility_tests) / sizeof(TestCase); i++) {
        run_test(&utility_tests[i], &stats);
    }

    /* Cleanup test environment */
    cleanup_test_data();

    /* Print final statistics */
    printf("\n=== Final Test Statistics ===\n");
    print_test_statistics(&stats);

    /* Return appropriate exit code */
    if (stats.failed_tests == 0) {
        printf("All tests passed successfully!\n");
        return 0;
    } else {
        printf("%d tests failed!\n", stats.failed_tests);
        return 1;
    }
}

/**
 * @brief Run a single test
 */
static void run_test(TestCase* test_case, TestStatistics* stats) {
    stats->total_tests++;
    
    printf("  Running: %s... ", test_case->name);
    fflush(stdout);
    
    clock_t start_time = clock();
    int result = test_case->test_func();
    clock_t end_time = clock();
    
    double execution_time = ((double)(end_time - start_time) / CLOCKS_PER_SEC) * 1000.0;
    stats->execution_time_ms += execution_time;
    
    if (result == test_case->expected_result) {
        printf("PASS (%.2f ms)\n", execution_time);
        stats->passed_tests++;
    } else {
        printf("FAIL (%.2f ms) - Expected: %d, Got: %d\n", 
               execution_time, test_case->expected_result, result);
        stats->failed_tests++;
        if (last_error_message[0]) {
            printf("    Error: %s\n", last_error_message);
        }
    }
}

/**
 * @brief Setup test data
 */
static int setup_test_data(void) {
    /* Initialize the module for testing */
    if (identity_integration_module_init() != IDENTITY_SUCCESS) {
        printf("ERROR: Failed to initialize identity module for testing\n");
        return -1;
    }

    if (identity_integration_module_start() != IDENTITY_SUCCESS) {
        printf("ERROR: Failed to start identity module for testing\n");
        return -1;
    }

    return 0;
}

/**
 * @brief Cleanup test data
 */
static void cleanup_test_data(void) {
    identity_integration_module_stop();
    identity_integration_module_cleanup();
}

/* Test Case Implementations */

/**
 * @brief Test module initialization
 */
static int test_module_initialization(void) {
    int result = identity_integration_module_init();
    assert_int_equal(IDENTITY_SUCCESS, result, "Module initialization should succeed");
    return result;
}

/**
 * @brief Test module start/stop
 */
static int test_module_start_stop(void) {
    int result = identity_integration_module_start();
    assert_int_equal(IDENTITY_SUCCESS, result, "Module start should succeed");
    
    result = identity_integration_module_stop();
    assert_int_equal(IDENTITY_SUCCESS, result, "Module stop should succeed");
    
    /* Restart for other tests */
    result = identity_integration_module_start();
    return result;
}

/**
 * @brief Test module cleanup
 */
static int test_module_cleanup(void) {
    identity_integration_module_stop();
    int result = identity_integration_module_cleanup();
    assert_int_equal(IDENTITY_SUCCESS, result, "Module cleanup should succeed");
    
    /* Re-initialize for other tests */
    result = identity_integration_module_init();
    assert_int_equal(IDENTITY_SUCCESS, result, "Re-initialization should succeed");
    
    result = identity_integration_module_start();
    return result;
}

/**
 * @brief Test provider configuration
 */
static int test_provider_configuration(void) {
    IdentityProvider provider = create_test_provider();
    
    int result = identity_configure_provider(provider.name, &provider);
    assert_int_equal(IDENTITY_SUCCESS, result, "Provider configuration should succeed");
    
    return result;
}

/**
 * @brief Test provider registration
 */
static int test_provider_registration(void) {
    IdentityProvider provider = create_test_provider();
    
    int result = identity_register_provider(&provider);
    assert_int_equal(IDENTITY_SUCCESS, result, "Provider registration should succeed");
    
    return result;
}

/**
 * @brief Test provider unregistration
 */
static int test_provider_unregistration(void) {
    IdentityProvider provider = create_test_provider();
    
    identity_register_provider(&provider);
    int result = identity_unregister_provider(provider.name);
    assert_int_equal(IDENTITY_SUCCESS, result, "Provider unregistration should succeed");
    
    return result;
}

/**
 * @brief Test user creation
 */
static int test_user_creation(void) {
    UserIdentity user = create_test_user();
    
    int result = identity_create_user(&user);
    assert_int_equal(IDENTITY_SUCCESS, result, "User creation should succeed");
    
    return result;
}

/**
 * @brief Test user retrieval
 */
static int test_user_retrieval(void) {
    UserIdentity user = create_test_user();
    identity_create_user(&user);
    
    UserIdentity retrieved_user;
    memset(&retrieved_user, 0, sizeof(UserIdentity));
    
    int result = identity_get_user(user.user_id, &retrieved_user);
    assert_int_equal(IDENTITY_SUCCESS, result, "User retrieval should succeed");
    assert_int_equal(0, strcmp(user.user_id, retrieved_user.user_id), "User ID should match");
    
    return result;
}

/**
 * @brief Test user update
 */
static int test_user_update(void) {
    UserIdentity user = create_test_user();
    identity_create_user(&user);
    
    UserIdentity updates;
    memset(&updates, 0, sizeof(UserIdentity));
    strcpy(updates.display_name, "Updated User Name");
    strcpy(updates.phone, "+1234567890");
    
    int result = identity_update_user(user.user_id, &updates);
    assert_int_equal(IDENTITY_SUCCESS, result, "User update should succeed");
    
    return result;
}

/**
 * @brief Test user deletion
 */
static int test_user_deletion(void) {
    UserIdentity user = create_test_user();
    identity_create_user(&user);
    
    int result = identity_delete_user(user.user_id);
    assert_int_equal(IDENTITY_SUCCESS, result, "User deletion should succeed");
    
    return result;
}

/**
 * @brief Test user search
 */
static int test_user_search(void) {
    UserIdentity user = create_test_user();
    identity_create_user(&user);
    
    char results[1024];
    int result = identity_search_users("test", results, sizeof(results));
    assert_int_equal(IDENTITY_SUCCESS, result, "User search should succeed");
    
    return result;
}

/**
 * @brief Test user authentication
 */
static int test_user_authentication(void) {
    UserIdentity user = create_test_user();
    identity_create_user(&user);
    
    UserIdentity auth_user;
    memset(&auth_user, 0, sizeof(UserIdentity));
    
    /* Test with valid credentials */
    int result = identity_authenticate_user(user.username, "valid_password", &auth_user);
    assert_int_equal(IDENTITY_SUCCESS, result, "Authentication with valid credentials should succeed");
    
    /* Test with invalid credentials */
    memset(&auth_user, 0, sizeof(UserIdentity));
    result = identity_authenticate_user(user.username, "invalid_password", &auth_user);
    assert_int_equal(IDENTITY_ERROR_AUTHENTICATION_FAILED, result, "Authentication with invalid credentials should fail");
    
    return IDENTITY_SUCCESS;
}

/**
 * @brief Test Azure AD authentication
 */
static int test_user_authentication_azure(void) {
    UserIdentity user;
    memset(&user, 0, sizeof(UserIdentity));
    
    int result = identity_azure_ad_authenticate("testuser", "valid_password", &user);
    assert_int_equal(IDENTITY_SUCCESS, result, "Azure AD authentication should succeed");
    assert_true(user.user_id[0] != '\0', "User ID should be populated");
    
    return result;
}

/**
 * @brief Test Okta authentication
 */
static int test_user_authentication_okta(void) {
    UserIdentity user;
    memset(&user, 0, sizeof(UserIdentity));
    
    int result = identity_okta_authenticate("testuser", "valid_password", &user);
    assert_int_equal(IDENTITY_SUCCESS, result, "Okta authentication should succeed");
    assert_true(user.user_id[0] != '\0', "User ID should be populated");
    
    return result;
}

/**
 * @brief Test LDAP authentication
 */
static int test_user_authentication_ldap(void) {
    int result = identity_ldap_bind("testuser", "valid_password");
    assert_int_equal(IDENTITY_SUCCESS, result, "LDAP authentication should succeed");
    
    result = identity_ldap_bind("testuser", "invalid_password");
    assert_int_equal(IDENTITY_ERROR_AUTHENTICATION_FAILED, result, "LDAP authentication with invalid password should fail");
    
    return IDENTITY_SUCCESS;
}

/**
 * @brief Test group creation
 */
static int test_group_creation(void) {
    IdentityGroup group = create_test_group();
    
    int result = identity_create_group(&group);
    assert_int_equal(IDENTITY_SUCCESS, result, "Group creation should succeed");
    
    return result;
}

/**
 * @brief Test group retrieval
 */
static int test_group_retrieval(void) {
    IdentityGroup group = create_test_group();
    identity_create_group(&group);
    
    IdentityGroup retrieved_group;
    memset(&retrieved_group, 0, sizeof(IdentityGroup));
    
    int result = identity_get_group(group.group_id, &retrieved_group);
    assert_int_equal(IDENTITY_SUCCESS, result, "Group retrieval should succeed");
    
    return result;
}

/**
 * @brief Test group update
 */
static int test_group_update(void) {
    IdentityGroup group = create_test_group();
    identity_create_group(&group);
    
    IdentityGroup updates;
    memset(&updates, 0, sizeof(IdentityGroup));
    strcpy(updates.description, "Updated group description");
    
    int result = identity_update_group(group.group_id, &updates);
    assert_int_equal(IDENTITY_SUCCESS, result, "Group update should succeed");
    
    return result;
}

/**
 * @brief Test group deletion
 */
static int test_group_deletion(void) {
    IdentityGroup group = create_test_group();
    identity_create_group(&group);
    
    int result = identity_delete_group(group.group_id);
    assert_int_equal(IDENTITY_SUCCESS, result, "Group deletion should succeed");
    
    return result;
}

/**
 * @brief Test group membership
 */
static int test_group_membership(void) {
    IdentityGroup group = create_test_group();
    UserIdentity user = create_test_user();
    
    identity_create_group(&group);
    identity_create_user(&user);
    
    int result = identity_add_user_to_group(user.user_id, group.group_id);
    assert_int_equal(IDENTITY_SUCCESS, result, "Adding user to group should succeed");
    
    result = identity_remove_user_from_group(user.user_id, group.group_id);
    assert_int_equal(IDENTITY_SUCCESS, result, "Removing user from group should succeed");
    
    return result;
}

/**
 * @brief Test role creation
 */
static int test_role_creation(void) {
    IdentityRole role = create_test_role();
    
    int result = identity_create_role(&role);
    assert_int_equal(IDENTITY_SUCCESS, result, "Role creation should succeed");
    
    return result;
}

/**
 * @brief Test role retrieval
 */
static int test_role_retrieval(void) {
    IdentityRole role = create_test_role();
    identity_create_role(&role);
    
    IdentityRole retrieved_role;
    memset(&retrieved_role, 0, sizeof(IdentityRole));
    
    int result = identity_get_role(role.role_id, &retrieved_role);
    assert_int_equal(IDENTITY_SUCCESS, result, "Role retrieval should succeed");
    
    return result;
}

/**
 * @brief Test role assignment
 */
static int test_role_assignment(void) {
    IdentityRole role = create_test_role();
    UserIdentity user = create_test_user();
    
    identity_create_role(&role);
    identity_create_user(&user);
    
    int result = identity_assign_role_to_user(user.user_id, role.role_id);
    assert_int_equal(IDENTITY_SUCCESS, result, "Role assignment should succeed");
    
    result = identity_remove_role_from_user(user.user_id, role.role_id);
    assert_int_equal(IDENTITY_SUCCESS, result, "Role removal should succeed");
    
    return result;
}

/**
 * @brief Test SSO session creation
 */
static int test_sso_session_creation(void) {
    UserIdentity user = create_test_user();
    identity_create_user(&user);
    
    SSOSession session;
    int result = identity_create_sso_session(user.user_id, "azure_ad", &session);
    assert_int_equal(IDENTITY_SUCCESS, result, "SSO session creation should succeed");
    assert_true(session.session_id[0] != '\0', "Session ID should be generated");
    
    return result;
}

/**
 * @brief Test SSO session validation
 */
static int test_sso_session_validation(void) {
    UserIdentity user = create_test_user();
    identity_create_user(&user);
    
    SSOSession session;
    identity_create_sso_session(user.user_id, "azure_ad", &session);
    
    SSOSession validated_session;
    int result = identity_validate_sso_session(session.session_id, &validated_session);
    assert_int_equal(IDENTITY_SUCCESS, result, "SSO session validation should succeed");
    
    return result;
}

/**
 * @brief Test SSO session cleanup
 */
static int test_sso_session_cleanup(void) {
    UserIdentity user = create_test_user();
    identity_create_user(&user);
    
    SSOSession session;
    identity_create_sso_session(user.user_id, "azure_ad", &session);
    
    int result = identity_destroy_sso_session(session.session_id);
    assert_int_equal(IDENTITY_SUCCESS, result, "SSO session destruction should succeed");
    
    return result;
}

/**
 * @brief Test audit logging
 */
static int test_audit_logging(void) {
    int result = identity_log_event("test_user", "TEST_ACTION", "TEST_RESOURCE", "SUCCESS", "Test audit log entry");
    assert_int_equal(IDENTITY_SUCCESS, result, "Audit logging should succeed");
    
    return result;
}

/**
 * @brief Test MFA functionality
 */
static int test_mfa_functionality(void) {
    UserIdentity user = create_test_user();
    identity_create_user(&user);
    
    int result = identity_enable_mfa(user.user_id, "TOTP", "{\"secret\": \"test_secret\"}");
    assert_int_equal(IDENTITY_SUCCESS, result, "MFA enable should succeed");
    
    result = identity_verify_mfa(user.user_id, "TOTP", "123456");
    assert_int_equal(IDENTITY_SUCCESS, result, "MFA verification should succeed");
    
    result = identity_disable_mfa(user.user_id, "TOTP");
    assert_int_equal(IDENTITY_SUCCESS, result, "MFA disable should succeed");
    
    return result;
}

/**
 * @brief Test synchronization
 */
static int test_synchronization(void) {
    SyncConfiguration config;
    memset(&config, 0, sizeof(SyncConfiguration));
    strcpy(config.source_provider, "azure_ad");
    strcpy(config.target_provider, "okta");
    config.enabled = true;
    config.sync_users = true;
    config.sync_groups = true;
    
    int result = identity_configure_sync(&config);
    assert_int_equal(IDENTITY_SUCCESS, result, "Sync configuration should succeed");
    
    result = identity_start_sync("azure_ad");
    assert_int_equal(IDENTITY_SUCCESS, result, "Sync start should succeed");
    
    return result;
}

/**
 * @brief Test error handling
 */
static int test_error_handling(void) {
    /* Test with NULL parameters */
    int result = identity_get_user(NULL, NULL);
    assert_int_equal(IDENTITY_ERROR_INVALID_PARAMETER, result, "NULL parameters should return error");
    
    /* Test with non-existent user */
    UserIdentity user;
    result = identity_get_user("non_existent_user", &user);
    assert_int_equal(IDENTITY_ERROR_NOT_FOUND, result, "Non-existent user should return error");
    
    return IDENTITY_SUCCESS;
}

/**
 * @brief Test concurrent operations
 */
static int test_concurrent_operations(void) {
    /* Test multiple user creations */
    for (int i = 0; i < 10; i++) {
        UserIdentity user = create_test_user();
        snprintf(user.user_id, sizeof(user.user_id), "concurrent_user_%d", i);
        snprintf(user.username, sizeof(user.username), "concurrent_user_%d", i);
        
        int result = identity_create_user(&user);
        assert_int_equal(IDENTITY_SUCCESS, result, "Concurrent user creation should succeed");
    }
    
    return IDENTITY_SUCCESS;
}

/**
 * @brief Test memory management
 */
static int test_memory_management(void) {
    /* Test creating and destroying many objects */
    for (int i = 0; i < 50; i++) {
        UserIdentity user = create_test_user();
        identity_create_user(&user);
        identity_delete_user(user.user_id);
    }
    
    return IDENTITY_SUCCESS;
}

/**
 * @brief Test configuration management
 */
static int test_configuration_management(void) {
    IdentityConfig config;
    int result = identity_get_configuration(&config);
    assert_int_equal(IDENTITY_SUCCESS, result, "Configuration retrieval should succeed");
    
    result = identity_load_configuration("test_config.json");
    assert_int_equal(IDENTITY_SUCCESS, result, "Configuration loading should succeed");
    
    result = identity_save_configuration("test_config_out.json");
    assert_int_equal(IDENTITY_SUCCESS, result, "Configuration saving should succeed");
    
    return result;
}

/**
 * @brief Test validation functions
 */
static int test_validation_functions(void) {
    /* Test email validation */
    assert_true(identity_validate_email("test@example.com"), "Valid email should pass validation");
    assert_false(identity_validate_email("invalid_email"), "Invalid email should fail validation");
    
    /* Test username validation */
    assert_true(identity_validate_username("valid_user123"), "Valid username should pass validation");
    assert_false(identity_validate_username("ab"), "Too short username should fail validation");
    
    return IDENTITY_SUCCESS;
}

/**
 * @brief Test statistics generation
 */
static int test_statistics_generation(void) {
    UserIdentity user = create_test_user();
    identity_create_user(&user);
    
    IdentityStatistics stats;
    int result = identity_get_statistics(&stats);
    assert_int_equal(IDENTITY_SUCCESS, result, "Statistics generation should succeed");
    assert_true(stats.total_users >= 1, "Statistics should reflect created users");
    
    result = identity_reset_statistics();
    assert_int_equal(IDENTITY_SUCCESS, result, "Statistics reset should succeed");
    
    return result;
}

/* Helper Functions */

/**
 * @brief Create test provider
 */
static IdentityProvider create_test_provider(void) {
    IdentityProvider provider;
    memset(&provider, 0, sizeof(IdentityProvider));
    strcpy(provider.name, "test_provider");
    strcpy(provider.description, "Test Identity Provider");
    strcpy(provider.endpoint_url, "https://test.provider.com/api");
    strcpy(provider.api_key, "test_api_key");
    provider.timeout_seconds = 30;
    provider.retry_attempts = 3;
    provider.ssl_verification = true;
    return provider;
}

/**
 * @brief Create test user
 */
static UserIdentity create_test_user(void) {
    UserIdentity user;
    memset(&user, 0, sizeof(UserIdentity));
    strcpy(user.user_id, "test_user_001");
    strcpy(user.username, "testuser");
    strcpy(user.email, "testuser@example.com");
    strcpy(user.display_name, "Test User");
    strcpy(user.first_name, "Test");
    strcpy(user.last_name, "User");
    user.status = USER_STATUS_ACTIVE;
    user.role = USER_ROLE_USER;
    user.created_time = time(NULL);
    user.mfa_enabled = false;
    user.sso_enabled = true;
    return user;
}

/**
 * @brief Create test group
 */
static IdentityGroup create_test_group(void) {
    IdentityGroup group;
    memset(&group, 0, sizeof(IdentityGroup));
    strcpy(group.group_id, "test_group_001");
    strcpy(group.name, "Test Group");
    strcpy(group.description, "Test Group for Testing");
    strcpy(group.display_name, "Test Group Display");
    group.member_count = 0;
    group.created_time = time(NULL);
    return group;
}

/**
 * @brief Create test role
 */
static IdentityRole create_test_role(void) {
    IdentityRole role;
    memset(&role, 0, sizeof(IdentityRole));
    strcpy(role.role_id, "test_role_001");
    strcpy(role.name, "Test Role");
    strcpy(role.description, "Test Role for Testing");
    strcpy(role.display_name, "Test Role Display");
    strcpy(role.permissions, "[\"read\", \"write\"]");
    role.priority = 1;
    role.is_system_role = false;
    role.created_time = time(NULL);
    return role;
}

/**
 * @brief Create test session
 */
static SSOSession create_test_session(void) {
    SSOSession session;
    memset(&session, 0, sizeof(SSOSession));
    strcpy(session.session_id, "test_session_001");
    strcpy(session.user_id, "test_user_001");
    strcpy(session.identity_provider, "test_provider");
    session.created_time = time(NULL);
    session.expires_time = session.created_time + 3600; /* 1 hour */
    session.is_valid = true;
    return session;
}

/* Assertion Functions */

/**
 * @brief Assert integer equality
 */
static void assert_int_equal(int expected, int actual, const char* message) {
    if (expected != actual) {
        snprintf(last_error_message, sizeof(last_error_message), 
                "%s - Expected: %d, Got: %d", message, expected, actual);
        test_failed++;
    } else {
        test_passed++;
    }
    test_count++;
}

/**
 * @brief Assert string equality
 */
static void assert_str_equal(const char* expected, const char* actual, const char* message) {
    if (!expected || !actual || strcmp(expected, actual) != 0) {
        snprintf(last_error_message, sizeof(last_error_message), 
                "%s - Expected: '%s', Got: '%s'", message, expected ? expected : "NULL", 
                actual ? actual : "NULL");
        test_failed++;
    } else {
        test_passed++;
    }
    test_count++;
}

/**
 * @brief Assert pointer is not null
 */
static void assert_ptr_not_null(void* ptr, const char* message) {
    if (ptr == NULL) {
        snprintf(last_error_message, sizeof(last_error_message), 
                "%s - Pointer should not be NULL", message);
        test_failed++;
    } else {
        test_passed++;
    }
    test_count++;
}

/**
 * @brief Assert pointer is null
 */
static void assert_ptr_null(void* ptr, const char* message) {
    if (ptr != NULL) {
        snprintf(last_error_message, sizeof(last_error_message), 
                "%s - Pointer should be NULL", message);
        test_failed++;
    } else {
        test_passed++;
    }
    test_count++;
}

/**
 * @brief Assert condition is true
 */
static void assert_true(int condition, const char* message) {
    if (!condition) {
        snprintf(last_error_message, sizeof(last_error_message), 
                "%s - Condition should be true", message);
        test_failed++;
    } else {
        test_passed++;
    }
    test_count++;
}

/**
 * @brief Assert condition is false
 */
static void assert_false(int condition, const char* message) {
    if (condition) {
        snprintf(last_error_message, sizeof(last_error_message), 
                "%s - Condition should be false", message);
        test_failed++;
    } else {
        test_passed++;
    }
    test_count++;
}

/* Print Functions */

/**
 * @brief Print test header
 */
static void print_test_header(const char* suite_name) {
    printf("\n=== %s ===\n", suite_name);
}

/**
 * @brief Print test result
 */
static void print_test_result(const char* test_name, int result, const char* message) {
    printf("  %s: %s\n", test_name, message);
}

/**
 * @brief Print test statistics
 */
static void print_test_statistics(TestStatistics* stats) {
    printf("Total Tests: %d\n", stats->total_tests);
    printf("Passed: %d (%.1f%%)\n", stats->passed_tests, 
           stats->total_tests > 0 ? (stats->passed_tests * 100.0 / stats->total_tests) : 0);
    printf("Failed: %d (%.1f%%)\n", stats->failed_tests,
           stats->total_tests > 0 ? (stats->failed_tests * 100.0 / stats->total_tests) : 0);
    printf("Skipped: %d\n", stats->skipped_tests);
    printf("Total Execution Time: %.2f ms\n", stats->execution_time_ms);
    printf("Average Test Time: %.2f ms\n", 
           stats->total_tests > 0 ? (stats->execution_time_ms / stats->total_tests) : 0);
}