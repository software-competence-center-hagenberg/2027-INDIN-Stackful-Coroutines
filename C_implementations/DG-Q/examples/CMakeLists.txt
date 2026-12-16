# ── plc_utils: shared utility library ────────────────────────────────────
add_library(plc_utils ../common/plc_utils.c)
target_include_directories(plc_utils
    PUBLIC ${CMAKE_SOURCE_DIR}/common   # consumed by examples + test_runner
)

# ── plc_examples: all PLC example implementations ─────────────────────────
# Collect sources dynamically — re-configures on file add/remove
file(GLOB_RECURSE EXAMPLE_SOURCES CONFIGURE_DEPENDS *.c)

# ── Coroutine variant toggle ──────────────────────────────────────────────
# When USE_COROUTINE=ON, the coroutine variant (_cr.c) is built for all
# eligible cases instead of the step-chain variant.
#
# Eligible cases: 01, 02, 03, 04, 05, 06, 07, 08, 09, 10, 11, 12, 13, 14, 15,
#                  16, 17, 18, 19, 20, 21, 22, 23, 24, 25 (all cases)
#
# Both variants export the same API symbols — only one may be linked.
option(USE_COROUTINE "Build coroutine variants for eligible cases" OFF)

# Always exclude archived variants
list(FILTER EXAMPLE_SOURCES EXCLUDE REGEX "cr_old/")

if(USE_COROUTINE)
    # Exclude step-chain implementations; keep _cr.c
    list(FILTER EXAMPLE_SOURCES EXCLUDE REGEX
        "case01_conveyor_belt\\.c$|case02_tank_level\\.c$|case03_motor_stardelta\\.c$|case04_traffic_light\\.c$|case05_automated_gate\\.c$|case06_pneumatic_cylinder\\.c$|case07_silo_weighing\\.c$|case08_boiler_level\\.c$|case09_packaging_machine\\.c$|case10_temperature_pid\\.c$|case11_bottle_filling\\.c$|case12_batch_mixing\\.c$|case13_cnc_tool_change\\.c$|case14_redundant_pump\\.c$|case15_escalator_control\\.c$|case16_oil_separator\\.c$|case17_high_speed_counter\\.c$|case18_elevator_control\\.c$|case19_hvac_ahu\\.c$|case20_car_wash\\.c$|case21_agv_docking\\.c$|case22_fire_alarm\\.c$|case23_asrs_crane\\.c$|case24_robot_pick_place\\.c$|case25_wind_turbine\\.c$")
else()
    # Exclude coroutine variants; keep step-chain
    list(FILTER EXAMPLE_SOURCES EXCLUDE REGEX "_cr\\.c$")
endif()

add_library(plc_examples STATIC ${EXAMPLE_SOURCES})
target_link_libraries(plc_examples PUBLIC plc_utils)

if(USE_COROUTINE)
    target_link_libraries(plc_examples PRIVATE sp_coroutine)
    target_sources(plc_examples PRIVATE
        ../common/cr.c
    )
    target_compile_definitions(plc_examples PRIVATE USE_COROUTINE)
    target_include_directories(plc_examples PRIVATE
        ${CMAKE_SOURCE_DIR}/third_party/sp_coroutine
    )
endif()

target_include_directories(plc_examples
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}  # consumers can #include "caseXX_*.h"
)
