//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef NATIVEPG_SQLSTATE_COND_HPP
#define NATIVEPG_SQLSTATE_COND_HPP

#include <system_error>

#include "nativepg/sqlstate.hpp"

namespace nativepg {

/// TODO: document
enum class sqlstate_cond
{
    /// TODO: document
    warning = "01000"_sqlstate,

    /// TODO: document
    dynamic_result_sets_returned = "0100C"_sqlstate,

    /// TODO: document
    implicit_zero_bit_padding = "01008"_sqlstate,

    /// TODO: document
    null_value_eliminated_in_set_function = "01003"_sqlstate,

    /// TODO: document
    privilege_not_granted = "01007"_sqlstate,

    /// TODO: document
    privilege_not_revoked = "01006"_sqlstate,

    /// TODO: document
    deprecated_feature = "01P01"_sqlstate,

    /// TODO: document
    no_data = "02000"_sqlstate,

    /// TODO: document
    no_additional_dynamic_result_sets_returned = "02001"_sqlstate,

    /// TODO: document
    sql_statement_not_yet_complete = "03000"_sqlstate,

    /// TODO: document
    connection_exception = "08000"_sqlstate,

    /// TODO: document
    connection_does_not_exist = "08003"_sqlstate,

    /// TODO: document
    connection_failure = "08006"_sqlstate,

    /// TODO: document
    sqlclient_unable_to_establish_sqlconnection = "08001"_sqlstate,

    /// TODO: document
    sqlserver_rejected_establishment_of_sqlconnection = "08004"_sqlstate,

    /// TODO: document
    transaction_resolution_unknown = "08007"_sqlstate,

    /// TODO: document
    protocol_violation = "08P01"_sqlstate,

    /// TODO: document
    triggered_action_exception = "09000"_sqlstate,

    /// TODO: document
    feature_not_supported = "0A000"_sqlstate,

    /// TODO: document
    invalid_transaction_initiation = "0B000"_sqlstate,

    /// TODO: document
    locator_exception = "0F000"_sqlstate,

    /// TODO: document
    invalid_locator_specification = "0F001"_sqlstate,

    /// TODO: document
    invalid_grantor = "0L000"_sqlstate,

    /// TODO: document
    invalid_grant_operation = "0LP01"_sqlstate,

    /// TODO: document
    invalid_role_specification = "0P000"_sqlstate,

    /// TODO: document
    diagnostics_exception = "0Z000"_sqlstate,

    /// TODO: document
    stacked_diagnostics_accessed_without_active_handler = "0Z002"_sqlstate,

    /// TODO: document
    invalid_argument_for_xquery = "10608"_sqlstate,

    /// TODO: document
    case_not_found = "20000"_sqlstate,

    /// TODO: document
    cardinality_violation = "21000"_sqlstate,

    /// TODO: document
    data_exception = "22000"_sqlstate,

    /// TODO: document
    array_subscript_error = "2202E"_sqlstate,

    /// TODO: document
    character_not_in_repertoire = "22021"_sqlstate,

    /// TODO: document
    datetime_field_overflow = "22008"_sqlstate,

    /// TODO: document
    division_by_zero = "22012"_sqlstate,

    /// TODO: document
    error_in_assignment = "22005"_sqlstate,

    /// TODO: document
    escape_character_conflict = "2200B"_sqlstate,

    /// TODO: document
    indicator_overflow = "22022"_sqlstate,

    /// TODO: document
    interval_field_overflow = "22015"_sqlstate,

    /// TODO: document
    invalid_argument_for_logarithm = "2201E"_sqlstate,

    /// TODO: document
    invalid_argument_for_ntile_function = "22014"_sqlstate,

    /// TODO: document
    invalid_argument_for_nth_value_function = "22016"_sqlstate,

    /// TODO: document
    invalid_argument_for_power_function = "2201F"_sqlstate,

    /// TODO: document
    invalid_argument_for_width_bucket_function = "2201G"_sqlstate,

    /// TODO: document
    invalid_character_value_for_cast = "22018"_sqlstate,

    /// TODO: document
    invalid_datetime_format = "22007"_sqlstate,

    /// TODO: document
    invalid_escape_character = "22019"_sqlstate,

    /// TODO: document
    invalid_escape_octet = "2200D"_sqlstate,

    /// TODO: document
    invalid_escape_sequence = "22025"_sqlstate,

    /// TODO: document
    nonstandard_use_of_escape_character = "22P06"_sqlstate,

    /// TODO: document
    invalid_indicator_parameter_value = "22010"_sqlstate,

    /// TODO: document
    invalid_parameter_value = "22023"_sqlstate,

    /// TODO: document
    invalid_preceding_or_following_size = "22013"_sqlstate,

    /// TODO: document
    invalid_regular_expression = "2201B"_sqlstate,

    /// TODO: document
    invalid_row_count_in_limit_clause = "2201W"_sqlstate,

    /// TODO: document
    invalid_row_count_in_result_offset_clause = "2201X"_sqlstate,

    /// TODO: document
    invalid_tablesample_argument = "2202H"_sqlstate,

    /// TODO: document
    invalid_tablesample_repeat = "2202G"_sqlstate,

    /// TODO: document
    invalid_time_zone_displacement_value = "22009"_sqlstate,

    /// TODO: document
    invalid_use_of_escape_character = "2200C"_sqlstate,

    /// TODO: document
    most_specific_type_mismatch = "2200G"_sqlstate,

    /// TODO: document
    null_value_not_allowed = "22004"_sqlstate,

    /// TODO: document
    null_value_no_indicator_parameter = "22002"_sqlstate,

    /// TODO: document
    numeric_value_out_of_range = "22003"_sqlstate,

    /// TODO: document
    sequence_generator_limit_exceeded = "2200H"_sqlstate,

    /// TODO: document
    string_data_length_mismatch = "22026"_sqlstate,

    /// TODO: document
    string_data_right_truncation = "22001"_sqlstate,

    /// TODO: document
    substring_error = "22011"_sqlstate,

    /// TODO: document
    trim_error = "22027"_sqlstate,

    /// TODO: document
    unterminated_c_string = "22024"_sqlstate,

    /// TODO: document
    zero_length_character_string = "2200F"_sqlstate,

    /// TODO: document
    floating_point_exception = "22P01"_sqlstate,

    /// TODO: document
    invalid_text_representation = "22P02"_sqlstate,

    /// TODO: document
    invalid_binary_representation = "22P03"_sqlstate,

    /// TODO: document
    bad_copy_file_format = "22P04"_sqlstate,

    /// TODO: document
    untranslatable_character = "22P05"_sqlstate,

    /// TODO: document
    not_an_xml_document = "2200L"_sqlstate,

    /// TODO: document
    invalid_xml_document = "2200M"_sqlstate,

    /// TODO: document
    invalid_xml_content = "2200N"_sqlstate,

    /// TODO: document
    invalid_xml_comment = "2200S"_sqlstate,

    /// TODO: document
    invalid_xml_processing_instruction = "2200T"_sqlstate,

    /// TODO: document
    duplicate_json_object_key_value = "22030"_sqlstate,

    /// TODO: document
    invalid_argument_for_sql_json_datetime_function = "22031"_sqlstate,

    /// TODO: document
    invalid_json_text = "22032"_sqlstate,

    /// TODO: document
    invalid_sql_json_subscript = "22033"_sqlstate,

    /// TODO: document
    more_than_one_sql_json_item = "22034"_sqlstate,

    /// TODO: document
    no_sql_json_item = "22035"_sqlstate,

    /// TODO: document
    non_numeric_sql_json_item = "22036"_sqlstate,

    /// TODO: document
    non_unique_keys_in_a_json_object = "22037"_sqlstate,

    /// TODO: document
    singleton_sql_json_item_required = "22038"_sqlstate,

    /// TODO: document
    sql_json_array_not_found = "22039"_sqlstate,

    /// TODO: document
    sql_json_member_not_found = "2203A"_sqlstate,

    /// TODO: document
    sql_json_number_not_found = "2203B"_sqlstate,

    /// TODO: document
    sql_json_object_not_found = "2203C"_sqlstate,

    /// TODO: document
    too_many_json_array_elements = "2203D"_sqlstate,

    /// TODO: document
    too_many_json_object_members = "2203E"_sqlstate,

    /// TODO: document
    sql_json_scalar_required = "2203F"_sqlstate,

    /// TODO: document
    sql_json_item_cannot_be_cast_to_target_type = "2203G"_sqlstate,

    /// TODO: document
    integrity_constraint_violation = "23000"_sqlstate,

    /// TODO: document
    restrict_violation = "23001"_sqlstate,

    /// TODO: document
    not_null_violation = "23502"_sqlstate,

    /// TODO: document
    foreign_key_violation = "23503"_sqlstate,

    /// TODO: document
    unique_violation = "23505"_sqlstate,

    /// TODO: document
    check_violation = "23514"_sqlstate,

    /// TODO: document
    exclusion_violation = "23P01"_sqlstate,

    /// TODO: document
    invalid_cursor_state = "24000"_sqlstate,

    /// TODO: document
    invalid_transaction_state = "25000"_sqlstate,

    /// TODO: document
    active_sql_transaction = "25001"_sqlstate,

    /// TODO: document
    branch_transaction_already_active = "25002"_sqlstate,

    /// TODO: document
    held_cursor_requires_same_isolation_level = "25008"_sqlstate,

    /// TODO: document
    inappropriate_access_mode_for_branch_transaction = "25003"_sqlstate,

    /// TODO: document
    inappropriate_isolation_level_for_branch_transaction = "25004"_sqlstate,

    /// TODO: document
    no_active_sql_transaction_for_branch_transaction = "25005"_sqlstate,

    /// TODO: document
    read_only_sql_transaction = "25006"_sqlstate,

    /// TODO: document
    schema_and_data_statement_mixing_not_supported = "25007"_sqlstate,

    /// TODO: document
    no_active_sql_transaction = "25P01"_sqlstate,

    /// TODO: document
    in_failed_sql_transaction = "25P02"_sqlstate,

    /// TODO: document
    idle_in_transaction_session_timeout = "25P03"_sqlstate,

    /// TODO: document
    transaction_timeout = "25P04"_sqlstate,

    /// TODO: document
    invalid_sql_statement_name = "26000"_sqlstate,

    /// TODO: document
    triggered_data_change_violation = "27000"_sqlstate,

    /// TODO: document
    invalid_authorization_specification = "28000"_sqlstate,

    /// TODO: document
    invalid_password = "28P01"_sqlstate,

    /// TODO: document
    dependent_privilege_descriptors_still_exist = "2B000"_sqlstate,

    /// TODO: document
    dependent_objects_still_exist = "2BP01"_sqlstate,

    /// TODO: document
    invalid_transaction_termination = "2D000"_sqlstate,

    /// TODO: document
    sql_routine_exception = "2F000"_sqlstate,

    /// TODO: document
    function_executed_no_return_statement = "2F005"_sqlstate,

    /// TODO: document
    modifying_sql_data_not_permitted = "2F002"_sqlstate,

    /// TODO: document
    prohibited_sql_statement_attempted = "2F003"_sqlstate,

    /// TODO: document
    reading_sql_data_not_permitted = "2F004"_sqlstate,

    /// TODO: document
    invalid_cursor_name = "34000"_sqlstate,

    /// TODO: document
    external_routine_exception = "38000"_sqlstate,

    /// TODO: document
    containing_sql_not_permitted = "38001"_sqlstate,

    /// TODO: document
    external_routine_invocation_exception = "39000"_sqlstate,

    /// TODO: document
    invalid_sqlstate_returned = "39001"_sqlstate,

    /// TODO: document
    trigger_protocol_violated = "39P01"_sqlstate,

    /// TODO: document
    srf_protocol_violated = "39P02"_sqlstate,

    /// TODO: document
    event_trigger_protocol_violated = "39P03"_sqlstate,

    /// TODO: document
    savepoint_exception = "3B000"_sqlstate,

    /// TODO: document
    invalid_savepoint_specification = "3B001"_sqlstate,

    /// TODO: document
    invalid_catalog_name = "3D000"_sqlstate,

    /// TODO: document
    invalid_schema_name = "3F000"_sqlstate,

    /// TODO: document
    transaction_rollback = "40000"_sqlstate,

    /// TODO: document
    transaction_integrity_constraint_violation = "40002"_sqlstate,

    /// TODO: document
    serialization_failure = "40001"_sqlstate,

    /// TODO: document
    statement_completion_unknown = "40003"_sqlstate,

    /// TODO: document
    deadlock_detected = "40P01"_sqlstate,

    /// TODO: document
    syntax_error_or_access_rule_violation = "42000"_sqlstate,

    /// TODO: document
    syntax_error = "42601"_sqlstate,

    /// TODO: document
    insufficient_privilege = "42501"_sqlstate,

    /// TODO: document
    cannot_coerce = "42846"_sqlstate,

    /// TODO: document
    grouping_error = "42803"_sqlstate,

    /// TODO: document
    windowing_error = "42P20"_sqlstate,

    /// TODO: document
    invalid_recursion = "42P19"_sqlstate,

    /// TODO: document
    invalid_foreign_key = "42830"_sqlstate,

    /// TODO: document
    invalid_name = "42602"_sqlstate,

    /// TODO: document
    name_too_long = "42622"_sqlstate,

    /// TODO: document
    reserved_name = "42939"_sqlstate,

    /// TODO: document
    datatype_mismatch = "42804"_sqlstate,

    /// TODO: document
    indeterminate_datatype = "42P18"_sqlstate,

    /// TODO: document
    collation_mismatch = "42P21"_sqlstate,

    /// TODO: document
    indeterminate_collation = "42P22"_sqlstate,

    /// TODO: document
    wrong_object_type = "42809"_sqlstate,

    /// TODO: document
    generated_always = "428C9"_sqlstate,

    /// TODO: document
    undefined_column = "42703"_sqlstate,

    /// TODO: document
    undefined_function = "42883"_sqlstate,

    /// TODO: document
    undefined_table = "42P01"_sqlstate,

    /// TODO: document
    undefined_parameter = "42P02"_sqlstate,

    /// TODO: document
    undefined_object = "42704"_sqlstate,

    /// TODO: document
    duplicate_column = "42701"_sqlstate,

    /// TODO: document
    duplicate_cursor = "42P03"_sqlstate,

    /// TODO: document
    duplicate_database = "42P04"_sqlstate,

    /// TODO: document
    duplicate_function = "42723"_sqlstate,

    /// TODO: document
    duplicate_prepared_statement = "42P05"_sqlstate,

    /// TODO: document
    duplicate_schema = "42P06"_sqlstate,

    /// TODO: document
    duplicate_table = "42P07"_sqlstate,

    /// TODO: document
    duplicate_alias = "42712"_sqlstate,

    /// TODO: document
    duplicate_object = "42710"_sqlstate,

    /// TODO: document
    ambiguous_column = "42702"_sqlstate,

    /// TODO: document
    ambiguous_function = "42725"_sqlstate,

    /// TODO: document
    ambiguous_parameter = "42P08"_sqlstate,

    /// TODO: document
    ambiguous_alias = "42P09"_sqlstate,

    /// TODO: document
    invalid_column_reference = "42P10"_sqlstate,

    /// TODO: document
    invalid_column_definition = "42611"_sqlstate,

    /// TODO: document
    invalid_cursor_definition = "42P11"_sqlstate,

    /// TODO: document
    invalid_database_definition = "42P12"_sqlstate,

    /// TODO: document
    invalid_function_definition = "42P13"_sqlstate,

    /// TODO: document
    invalid_prepared_statement_definition = "42P14"_sqlstate,

    /// TODO: document
    invalid_schema_definition = "42P15"_sqlstate,

    /// TODO: document
    invalid_table_definition = "42P16"_sqlstate,

    /// TODO: document
    invalid_object_definition = "42P17"_sqlstate,

    /// TODO: document
    with_check_option_violation = "44000"_sqlstate,

    /// TODO: document
    insufficient_resources = "53000"_sqlstate,

    /// TODO: document
    disk_full = "53100"_sqlstate,

    /// TODO: document
    out_of_memory = "53200"_sqlstate,

    /// TODO: document
    too_many_connections = "53300"_sqlstate,

    /// TODO: document
    configuration_limit_exceeded = "53400"_sqlstate,

    /// TODO: document
    program_limit_exceeded = "54000"_sqlstate,

    /// TODO: document
    statement_too_complex = "54001"_sqlstate,

    /// TODO: document
    too_many_columns = "54011"_sqlstate,

    /// TODO: document
    too_many_arguments = "54023"_sqlstate,

    /// TODO: document
    object_not_in_prerequisite_state = "55000"_sqlstate,

    /// TODO: document
    object_in_use = "55006"_sqlstate,

    /// TODO: document
    cant_change_runtime_param = "55P02"_sqlstate,

    /// TODO: document
    lock_not_available = "55P03"_sqlstate,

    /// TODO: document
    unsafe_new_enum_value_usage = "55P04"_sqlstate,

    /// TODO: document
    operator_intervention = "57000"_sqlstate,

    /// TODO: document
    query_canceled = "57014"_sqlstate,

    /// TODO: document
    admin_shutdown = "57P01"_sqlstate,

    /// TODO: document
    crash_shutdown = "57P02"_sqlstate,

    /// TODO: document
    cannot_connect_now = "57P03"_sqlstate,

    /// TODO: document
    database_dropped = "57P04"_sqlstate,

    /// TODO: document
    idle_session_timeout = "57P05"_sqlstate,

    /// TODO: document
    system_error = "58000"_sqlstate,

    /// TODO: document
    io_error = "58030"_sqlstate,

    /// TODO: document
    undefined_file = "58P01"_sqlstate,

    /// TODO: document
    duplicate_file = "58P02"_sqlstate,

    /// TODO: document
    file_name_too_long = "58P03"_sqlstate,

    /// TODO: document
    config_file_error = "F0000"_sqlstate,

    /// TODO: document
    lock_file_exists = "F0001"_sqlstate,

    /// TODO: document
    fdw_error = "HV000"_sqlstate,

    /// TODO: document
    fdw_column_name_not_found = "HV005"_sqlstate,

    /// TODO: document
    fdw_dynamic_parameter_value_needed = "HV002"_sqlstate,

    /// TODO: document
    fdw_function_sequence_error = "HV010"_sqlstate,

    /// TODO: document
    fdw_inconsistent_descriptor_information = "HV021"_sqlstate,

    /// TODO: document
    fdw_invalid_attribute_value = "HV024"_sqlstate,

    /// TODO: document
    fdw_invalid_column_name = "HV007"_sqlstate,

    /// TODO: document
    fdw_invalid_column_number = "HV008"_sqlstate,

    /// TODO: document
    fdw_invalid_data_type = "HV004"_sqlstate,

    /// TODO: document
    fdw_invalid_data_type_descriptors = "HV006"_sqlstate,

    /// TODO: document
    fdw_invalid_descriptor_field_identifier = "HV091"_sqlstate,

    /// TODO: document
    fdw_invalid_handle = "HV00B"_sqlstate,

    /// TODO: document
    fdw_invalid_option_index = "HV00C"_sqlstate,

    /// TODO: document
    fdw_invalid_option_name = "HV00D"_sqlstate,

    /// TODO: document
    fdw_invalid_string_length_or_buffer_length = "HV090"_sqlstate,

    /// TODO: document
    fdw_invalid_string_format = "HV00A"_sqlstate,

    /// TODO: document
    fdw_invalid_use_of_null_pointer = "HV009"_sqlstate,

    /// TODO: document
    fdw_too_many_handles = "HV014"_sqlstate,

    /// TODO: document
    fdw_out_of_memory = "HV001"_sqlstate,

    /// TODO: document
    fdw_no_schemas = "HV00P"_sqlstate,

    /// TODO: document
    fdw_option_name_not_found = "HV00J"_sqlstate,

    /// TODO: document
    fdw_reply_handle = "HV00K"_sqlstate,

    /// TODO: document
    fdw_schema_not_found = "HV00Q"_sqlstate,

    /// TODO: document
    fdw_table_not_found = "HV00R"_sqlstate,

    /// TODO: document
    fdw_unable_to_create_execution = "HV00L"_sqlstate,

    /// TODO: document
    fdw_unable_to_create_reply = "HV00M"_sqlstate,

    /// TODO: document
    fdw_unable_to_establish_connection = "HV00N"_sqlstate,

    /// TODO: document
    plpgsql_error = "P0000"_sqlstate,

    /// TODO: document
    raise_exception = "P0001"_sqlstate,

    /// TODO: document
    no_data_found = "P0002"_sqlstate,

    /// TODO: document
    too_many_rows = "P0003"_sqlstate,

    /// TODO: document
    assert_failure = "P0004"_sqlstate,

    /// TODO: document
    internal_error = "XX000"_sqlstate,

    /// TODO: document
    data_corrupted = "XX001"_sqlstate,

    /// TODO: document
    index_corrupted = "XX002"_sqlstate,

    /// TODO: document
    bad_sqlstate = -1,
};

/// std interop
inline std::error_condition make_error_condition(sqlstate_cond value)
{
    return std::error_condition(static_cast<int>(value), get_sqlstate_category());
}

}  // namespace nativepg

template <>
struct std::is_error_condition_enum<nativepg::sqlstate_cond> : true_type
{
};

#endif
