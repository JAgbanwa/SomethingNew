cmake_minimum_required(VERSION 3.21)
project(SumOf3CubesViewer VERSION 8.13.31 LANGUAGES CXX)
# Link the MSVC C/C++ runtime statically for the portable distribution,
# avoiding a Visual C++ Redistributable prerequisite on clean PCs.
# This must precede target creation and relies on CMP0091 (CMake >=3.15).
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    # The project-local GMP static libraries are compiled with /GL in Release.
    # Specify /LTCG up front instead of making LINK restart on each executable.
    add_link_options("$<$<CONFIG:Release>:/LTCG>")
endif()

# Windows uses Win32/WGL and winsqlite3.dll; the exact scanner now requires
# GMP + GMPXX (reused if installed or built as MSVC static libraries locally).
# Non-Windows platforms still support the headless scientific CLI via SQLite3.
if(NOT WIN32)
    find_package(SQLite3 REQUIRED)
endif()

find_path(GMP_INCLUDE_DIR NAMES gmp.h REQUIRED)
find_library(GMP_LIBRARY NAMES gmp libgmp REQUIRED)
find_library(GMPXX_LIBRARY NAMES gmpxx libgmpxx REQUIRED)
add_library(sum3_data STATIC src/data.cpp src/legacy_python_conversion.cpp)
target_include_directories(sum3_data PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(sum3_data PUBLIC cxx_std_20)
# GMP headers are third-party code: report warnings in our code, not upstream headers.
target_include_directories(sum3_data SYSTEM PUBLIC "${GMP_INCLUDE_DIR}")
target_link_libraries(sum3_data PUBLIC "${GMPXX_LIBRARY}" "${GMP_LIBRARY}")
if(WIN32)
    # Defense in depth: every Win32 translation unit, including tests and
    # downstream data.cpp users, must see the same macro-free SDK headers.
    target_compile_definitions(sum3_data PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
endif()
if(NOT WIN32)
    target_link_libraries(sum3_data PUBLIC SQLite::SQLite3)
endif()


# Exact scanner: GMP integer cube roots and exact signed arithmetic.
add_library(sum3_scanner STATIC src/scanner_core.cpp src/scanner_storage.cpp)
target_include_directories(sum3_scanner PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(sum3_scanner PUBLIC cxx_std_20)
target_include_directories(sum3_scanner SYSTEM PUBLIC "${GMP_INCLUDE_DIR}")
target_link_libraries(sum3_scanner PUBLIC "${GMPXX_LIBRARY}" "${GMP_LIBRARY}")
add_executable(sum3_scan_batch src/scanner_batch.cpp)
target_link_libraries(sum3_scan_batch PRIVATE sum3_scanner)
target_compile_features(sum3_scan_batch PRIVATE cxx_std_20)
if(WIN32)
    target_compile_definitions(sum3_scanner PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    add_executable(sum3_scanner_ui WIN32 src/scanner_win32.cpp)
    target_link_libraries(sum3_scanner_ui PRIVATE sum3_scanner user32 gdi32 comctl32 comdlg32 shell32)
    target_compile_features(sum3_scanner_ui PRIVATE cxx_std_20)
else()
    target_link_libraries(sum3_scanner PUBLIC SQLite::SQLite3)
endif()

# Complete-source scientific slice census: independent of GPU previews and
# their sampling bias. The only growth term is the number of distinct slices.
add_library(sum3_slice_core STATIC src/complete_slice_stats.cpp)
target_include_directories(sum3_slice_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(sum3_slice_core PUBLIC sum3_data)
target_compile_features(sum3_slice_core PUBLIC cxx_std_20)
add_executable(sum3_slice_stats src/slice_stats_batch.cpp)
target_link_libraries(sum3_slice_stats PRIVATE sum3_slice_core)
target_compile_features(sum3_slice_stats PRIVATE cxx_std_20)

# Reproducible, constant-memory, read-only arithmetic verification tool.
add_library(sum3_audit_core STATIC src/dataset_audit.cpp)
target_include_directories(sum3_audit_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(sum3_audit_core PUBLIC sum3_scanner)
target_compile_features(sum3_audit_core PUBLIC cxx_std_20)
add_executable(sum3_audit src/audit_batch.cpp)
target_link_libraries(sum3_audit PRIVATE sum3_audit_core)
target_compile_features(sum3_audit PRIVATE cxx_std_20)

add_executable(sum3_report src/report_batch.cpp)
target_link_libraries(sum3_report PRIVATE sum3_data)
target_compile_features(sum3_report PRIVATE cxx_std_20)

add_executable(sumof3cubes src/main.cpp)
target_link_libraries(sumof3cubes PRIVATE sum3_data)
target_compile_features(sumof3cubes PRIVATE cxx_std_20)
if(WIN32)
    target_sources(sumof3cubes PRIVATE src/viewer_win32_gl.cpp)
    target_link_libraries(sumof3cubes PRIVATE opengl32 gdi32 user32 comdlg32 shell32)
    target_compile_definitions(sumof3cubes PRIVATE SUM3_WITH_VIEWER=1)
    message(STATUS "Native Win32/WGL/OpenGL scientific renderer; Windows system SQLite")
else()
    message(STATUS "Non-Windows: scientific data/analysis CLI only")
endif()

# Build-folder binaries receive a read-only copy of the dataset.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/data/examine.db")
    add_custom_command(TARGET sumof3cubes POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:sumof3cubes>/data"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/data/examine.db"
            "$<TARGET_FILE_DIR:sumof3cubes>/data/examine.db")
endif()

if(MSVC)
    target_compile_options(sum3_data PRIVATE /W4)
    target_compile_options(sumof3cubes PRIVATE /W4)
else()
    target_compile_options(sum3_data PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(sumof3cubes PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    # Exercise the same SQLite column-int64 API the Win32 preview loader uses.
    # This guards the no-vcpkg winsqlite3.dll adapter against missing exports.
    add_executable(sum3_sqlite_64bit_rowid_tests tests/test_sqlite_64bit_rowid.cpp)
    target_link_libraries(sum3_sqlite_64bit_rowid_tests PRIVATE sum3_data)
    target_compile_features(sum3_sqlite_64bit_rowid_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_sqlite_64bit_rowid_bridge COMMAND sum3_sqlite_64bit_rowid_tests)
    add_executable(sum3_staged_output_tests tests/test_staged_output.cpp)
    target_include_directories(sum3_staged_output_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_features(sum3_staged_output_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_atomic_export_no_clobber COMMAND sum3_staged_output_tests "${CMAKE_CURRENT_BINARY_DIR}")
    add_executable(sum3_complete_slice_stats_tests tests/test_complete_slice_stats.cpp)
    target_link_libraries(sum3_complete_slice_stats_tests PRIVATE sum3_slice_core sum3_scanner)
    target_compile_features(sum3_complete_slice_stats_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_complete_source_slice_census COMMAND sum3_complete_slice_stats_tests
        "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/data/examine.db")
    add_executable(sum3_audit_tests tests/test_dataset_audit.cpp)
    target_link_libraries(sum3_audit_tests PRIVATE sum3_audit_core)
    target_compile_features(sum3_audit_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_exact_dataset_audit COMMAND sum3_audit_tests
        "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/data/examine.db")
    add_executable(sum3_default_settings_tests tests/test_viewer_settings.cpp)
    target_include_directories(sum3_default_settings_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_features(sum3_default_settings_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_lowest_settings_at_startup COMMAND sum3_default_settings_tests)
    add_executable(sum3_scanner_tests tests/test_scanner_core.cpp)
    target_link_libraries(sum3_scanner_tests PRIVATE sum3_scanner)
    add_test(NAME sum3_scanner_exact_math_and_sqlite COMMAND sum3_scanner_tests "${CMAKE_CURRENT_BINARY_DIR}")
    add_executable(sum3_pottus_method_toggle_tests tests/test_pottus_method_toggle.cpp)
    target_link_libraries(sum3_pottus_method_toggle_tests PRIVATE sum3_audit_core)
    target_compile_features(sum3_pottus_method_toggle_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_exact_vs_original_pottus_loop COMMAND sum3_pottus_method_toggle_tests
        "${CMAKE_CURRENT_BINARY_DIR}")
    # Known (X,Y,Z,K) references test the actual GMP scanner Z against the
    # K=0-nearest-root convention; no false promise of universal recovery.
    add_executable(sum3_known_solution_z_tests tests/test_known_solution_z.cpp)
    target_link_libraries(sum3_known_solution_z_tests PRIVATE sum3_scanner)
    target_compile_features(sum3_known_solution_z_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_known_solution_z_regression COMMAND sum3_known_solution_z_tests
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/known_z_reference_subset.tsv")
    add_executable(sum3_viewer_layout_tests tests/test_viewer_layout.cpp)
    target_include_directories(sum3_viewer_layout_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_features(sum3_viewer_layout_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_responsive_viewer_layout COMMAND sum3_viewer_layout_tests)
    add_executable(sum3_research_views_tests tests/test_research_views.cpp)
    target_link_libraries(sum3_research_views_tests PRIVATE sum3_data)
    target_compile_features(sum3_research_views_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_research_views_exact_statistics COMMAND sum3_research_views_tests
        "${CMAKE_CURRENT_SOURCE_DIR}/data/examine.db")
    add_executable(sum3_visual_analytics_tests tests/test_visual_analytics.cpp)
    target_include_directories(sum3_visual_analytics_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_features(sum3_visual_analytics_tests PRIVATE cxx_std_20)
    target_link_libraries(sum3_visual_analytics_tests PRIVATE sum3_data)
    add_test(NAME sum3_visual_analytics COMMAND sum3_visual_analytics_tests
        "${CMAKE_CURRENT_SOURCE_DIR}/data/examine.db")
    add_executable(sum3_fly_navigation_tests tests/test_fly_navigation.cpp)
    target_include_directories(sum3_fly_navigation_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_features(sum3_fly_navigation_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_renandreas_fly_navigation COMMAND sum3_fly_navigation_tests)
    add_executable(sum3_preview_sampling_tests tests/test_preview_sampling.cpp)
    target_link_libraries(sum3_preview_sampling_tests PRIVATE sum3_data sum3_scanner)
    target_compile_features(sum3_preview_sampling_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_two_branch_preview_sampling COMMAND sum3_preview_sampling_tests
        "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/data/examine.db")
    add_executable(sum3_cancellation_view_tests tests/test_cancellation_view.cpp)
    target_include_directories(sum3_cancellation_view_tests PRIVATE src)
    target_compile_features(sum3_cancellation_view_tests PRIVATE cxx_std_20)
    # This test includes cancellation_view.hpp -> exact_k_scale.hpp ->
    # gmpxx.h. Link the project's data target so it inherits the SAME
    # public GMP header search path and static libraries as the real viewer.
    # Merely linking raw .lib paths does not provide /I for MSVC.
    target_link_libraries(sum3_cancellation_view_tests PRIVATE sum3_data)
    add_test(NAME sum3_cancellation_view_percent_math COMMAND sum3_cancellation_view_tests)

    add_executable(sum3_delta_transport_tests tests/test_delta_transport.cpp)
    target_include_directories(sum3_delta_transport_tests PRIVATE src)
    target_compile_features(sum3_delta_transport_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_adjacent_slice_delta_transport COMMAND sum3_delta_transport_tests
        "${CMAKE_CURRENT_BINARY_DIR}")

    add_executable(sum3_large_gmp_ratio_tests tests/test_gmp_large_ratio.cpp)
    target_link_libraries(sum3_large_gmp_ratio_tests PRIVATE sum3_data sum3_scanner)
    target_compile_features(sum3_large_gmp_ratio_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_exact_gmp_high_magnitude_ratio COMMAND sum3_large_gmp_ratio_tests "${CMAKE_CURRENT_BINARY_DIR}")
    # The source XYRatio REAL cannot resolve adjacent integers at 2^53;
    # global plotting and heatmap bins must reconstruct fractions from X/Y.
    add_executable(sum3_ratio_precision_tests tests/test_ratio_precision_global.cpp)
    target_link_libraries(sum3_ratio_precision_tests PRIVATE sum3_data sum3_scanner)
    target_compile_features(sum3_ratio_precision_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_exact_global_ratio_2p53 COMMAND sum3_ratio_precision_tests
        "${CMAKE_CURRENT_BINARY_DIR}")
    # Global ratio coordinates must determine the displayed cube/plane extent
    # and frame in both horizontal and vertical FOVs. Regression for the
    # one-observation-per-slice case where local X span is exactly zero.
    add_executable(sum3_scene_bounds_tests tests/test_scene_bounds.cpp)
    target_link_libraries(sum3_scene_bounds_tests PRIVATE sum3_data)
    target_compile_features(sum3_scene_bounds_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_global_projection_scene_bounds COMMAND sum3_scene_bounds_tests)
    # TEXT X coordinates must retain exact ordering beyond float64's 2^53 limit.
    add_executable(sum3_exact_order_tests tests/test_exact_viewer_order.cpp)
    target_link_libraries(sum3_exact_order_tests PRIVATE sum3_data)
    target_compile_features(sum3_exact_order_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_exact_X_magnitude_order COMMAND sum3_exact_order_tests
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/ordering_2p53.db")
    # TEXT Y sorting must be exact and signed for limited or preview views.
    add_executable(sum3_signed_y_numeric_order_tests tests/test_signed_y_numeric_order.cpp)
    target_link_libraries(sum3_signed_y_numeric_order_tests PRIVATE sum3_data sum3_scanner)
    target_compile_features(sum3_signed_y_numeric_order_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_exact_signed_y_numeric_order
        COMMAND sum3_signed_y_numeric_order_tests "${CMAKE_CURRENT_BINARY_DIR}")
    add_executable(sum3_scientific_integrity_tests tests/test_scientific_view_integrity.cpp)
    target_link_libraries(sum3_scientific_integrity_tests PRIVATE sum3_data)
    target_compile_features(sum3_scientific_integrity_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_scientific_integrity_and_slice_identity
        COMMAND sum3_scientific_integrity_tests
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/fixture.db"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/ordering_2p53.db"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/wrong_z_sign.db")
    add_executable(sum3_exact_k_calibration_tests tests/test_exact_k_calibration.cpp)
    target_link_libraries(sum3_exact_k_calibration_tests PRIVATE sum3_data)
    target_compile_features(sum3_exact_k_calibration_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_exact_k_percentile_and_near_plane
        COMMAND sum3_exact_k_calibration_tests
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/precision_k_scale.db")
    # Scientific views must reject malformed source rows even if they are
    # outside the rendered preview. Parser-only fixtures remain permissive.
    add_executable(sum3_native_scan_view_integrity_tests tests/test_native_scan_view_integrity.cpp)
    target_link_libraries(sum3_native_scan_view_integrity_tests PRIVATE sum3_data sum3_scanner)
    target_compile_features(sum3_native_scan_view_integrity_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_native_scan_view_provenance_integrity COMMAND sum3_native_scan_view_integrity_tests
        "${CMAKE_CURRENT_BINARY_DIR}")
    add_executable(sum3_scientific_malformed_tests tests/test_scientific_malformed_rejection.cpp)
    target_link_libraries(sum3_scientific_malformed_tests PRIVATE sum3_data sum3_scanner)
    target_compile_features(sum3_scientific_malformed_tests PRIVATE cxx_std_20)
    add_test(NAME sum3_scientific_rejects_malformed_source
        COMMAND sum3_scientific_malformed_tests "${CMAKE_CURRENT_BINARY_DIR}")
    add_executable(sum3_data_tests tests/test_data.cpp)
    target_link_libraries(sum3_data_tests PRIVATE sum3_data)
    add_test(NAME sum3_data_tests COMMAND sum3_data_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/fixture.db")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/data/examine.db")
        add_executable(sum3_real_db_tests tests/test_real_database.cpp)
        target_link_libraries(sum3_real_db_tests PRIVATE sum3_data)
        add_test(NAME sum3_supplied_database_parity
            COMMAND sum3_real_db_tests "${CMAKE_CURRENT_SOURCE_DIR}/data/examine.db")
    endif()
endif()

# Native legacy branch parity is checked against the unchanged Python
# conversion, not against a reimplementation of the oracle in test code.
if(BUILD_TESTING)
    add_executable(sum3_native_legacy_dump tests/legacy_native_dump.cpp)
    target_link_libraries(sum3_native_legacy_dump PRIVATE sum3_data)
    target_compile_features(sum3_native_legacy_dump PRIVATE cxx_std_20)
endif()


# Redistributable runtime package. The Windows archive contains compiled
# binaries, sample data, documentation and examples but no compiler/toolchain,
# vcpkg, source tree or intermediate build products. Keep executable and
# data/USER_MANUAL.pdf paths aligned with scanner_win32.cpp discovery rules.
install(TARGETS sumof3cubes sum3_scan_batch sum3_audit sum3_report sum3_slice_stats
    RUNTIME DESTINATION .)
if(WIN32)
    install(TARGETS sum3_scanner_ui RUNTIME DESTINATION .)
    install(FILES RUN_PORTABLE_WINDOWS.cmd RUN_LEGACY_ORIGINAL_PYTHON.cmd DESTINATION .)
    install(DIRECTORY legacy/ DESTINATION legacy)
endif()
install(FILES USER_MANUAL.pdf START_HERE.md README.md PYTHON_VS_SCIENTIFIC_EXPLAINED.md LEGACY_ORIGINAL.md SCIENCE_METHODS.md
    CANCELLATION_VIEW.md MATHEMATICS_V812.md KNOWN_Z_REGRESSION.md PROVENANCE.md DESTINATION .)
install(FILES data/examine.db DESTINATION data)
install(DIRECTORY examples/ DESTINATION examples)

set(CPACK_PACKAGE_NAME "SumOf3CubesStudio")
set(CPACK_PACKAGE_VENDOR "SumOf3Cubes Studio")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_GENERATOR "ZIP")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
if(WIN32)
    set(CPACK_PACKAGE_FILE_NAME "SumOf3CubesStudio-${PROJECT_VERSION}-Windows-x64")
else()
    # Linux output is a headless research-tools package, not a graphical app.
    set(CPACK_PACKAGE_FILE_NAME "SumOf3CubesStudio-${PROJECT_VERSION}-Linux-headless")
endif()
include(CPack)

# Verify the historical Python reference is retained verbatim; no Qt dependency.
find_package(Python3 QUIET COMPONENTS Interpreter)
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME sum3_native_legacy_matches_unchanged_python
        COMMAND "${Python3_EXECUTABLE}"
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_native_legacy_parity.py"
          "${CMAKE_CURRENT_SOURCE_DIR}/legacy/3dlatticeplot_3.py"
          "$<TARGET_FILE:sum3_native_legacy_dump>"
          "${CMAKE_CURRENT_SOURCE_DIR}/data/examine.db")
    set_tests_properties(sum3_native_legacy_matches_unchanged_python
        PROPERTIES SKIP_RETURN_CODE 77)
    # The parity test itself must not keep .db handles open: Windows refuses
    # to delete TemporaryDirectory files while a SQLite connection is alive.
    add_test(NAME sum3_legacy_parity_sqlite_file_handles
        COMMAND "${Python3_EXECUTABLE}"
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_legacy_parity_sqlite_lifetime.py"
          "${CMAKE_CURRENT_SOURCE_DIR}/legacy/3dlatticeplot_3.py"
          "$<TARGET_FILE:sum3_native_legacy_dump>"
          "${CMAKE_CURRENT_SOURCE_DIR}/data/examine.db")
    set_tests_properties(sum3_legacy_parity_sqlite_file_handles
        PROPERTIES SKIP_RETURN_CODE 77)
endif()
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME sum3_legacy_original_source_integrity
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_legacy_reference.py")
endif()
