set(UNITY_SRC "${CMAKE_CURRENT_SOURCE_DIR}/unity/src/unity.c")

if(NOT EXISTS "${UNITY_SRC}")
    message(FATAL_ERROR
        "Unity test framework not found at ${UNITY_SRC}.\n"
        "Please run: git submodule update --init --recursive"
    )
endif()

add_library(unity STATIC "${UNITY_SRC}")
target_include_directories(unity SYSTEM PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/unity/src"
)

set(INA226_TEST_COMPILE_OPTIONS
    -pedantic
    -Wall
    -Wextra
    -Wformat=2
    -Wconversion
    -Wsign-conversion
    -Wshadow
    -Wundef
    -Wstrict-prototypes
    -Wvla
    -Wdouble-promotion
)

add_library(ina226_mock_i2c STATIC
    host/mock_i2c.c
)

target_include_directories(ina226_mock_i2c PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/host"
)

target_compile_options(ina226_mock_i2c PRIVATE
    ${INA226_TEST_COMPILE_OPTIONS}
)

target_link_libraries(ina226_mock_i2c PUBLIC
    ina226
)

if(INA226_ENABLE_SANITIZERS OR INA226_ENABLE_COVERAGE)
    target_link_libraries(ina226_mock_i2c PRIVATE ina226_instrumentation)
endif()

function(ina226_add_host_test target_name source_file)
    add_executable(${target_name}
        "${source_file}"
    )

    target_compile_options(${target_name} PRIVATE
        ${INA226_TEST_COMPILE_OPTIONS}
    )

    target_link_libraries(${target_name} PRIVATE
        ina226
        ina226_mock_i2c
        unity
    )

    if(INA226_ENABLE_SANITIZERS OR INA226_ENABLE_COVERAGE)
        target_link_libraries(${target_name} PRIVATE ina226_instrumentation)
    endif()

    add_test(
        NAME ${target_name}
        COMMAND ${target_name}
    )
endfunction()

ina226_add_host_test(test_measurements host/test_measurements.c)
ina226_add_host_test(test_alerts host/test_alerts.c)
ina226_add_host_test(test_calibration host/test_calibration.c)
ina226_add_host_test(test_config host/test_config.c)
ina226_add_host_test(test_device_and_transport host/test_device_and_transport.c)
