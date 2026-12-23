cmake_minimum_required(VERSION 3.20)
project(avm_rpg LANGUAGES CXX)
include(CTest)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# The fold expressions over the generated site lists nest deeper than Clang's default limit of 256.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-fbracket-depth=1024)
endif()
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build configuration" FORCE)
endif()

# Optional full-device QA reuses a matching AVM checkout's existing Ardens library.
# Installed SDK users can run guest_integration.py with LLDB alone.
set(AVM_SOURCE_ROOT "" CACHE PATH "Optional AVM source checkout for full-device QA")
set(AVM_BUILD_ROOT "" CACHE PATH "Matching RelWithDebInfo AVM build")
if(AVM_SOURCE_ROOT AND AVM_BUILD_ROOT)
    add_executable(rpg_device_tests tests/device_tests.cpp src/battlefields.cpp generated/sprites.cpp)
    add_executable(rpg_audio_timing_tests tests/audio_timing.cpp generated/sprites.cpp)
    foreach(qa_target IN ITEMS rpg_device_tests rpg_audio_timing_tests)
        target_compile_features(${qa_target} PRIVATE cxx_std_20)
        target_include_directories(${qa_target} PRIVATE src generated
            "${AVM_SOURCE_ROOT}/tests/interp"
            "${AVM_SOURCE_ROOT}/deps/Ardens/src"
            "${AVM_SOURCE_ROOT}/deps/Ardens/deps"
            "${AVM_SOURCE_ROOT}/deps/Ardens/deps/bitsery/include")
        if(MSVC)
            target_compile_options(${qa_target} PRIVATE /Zc:__cplusplus)
            target_link_libraries(${qa_target} PRIVATE
                "${AVM_BUILD_ROOT}/ardens-build/ardensdebuggerlib.lib"
                "${AVM_BUILD_ROOT}/ardens-build/deps/fmt/fmt.lib"
                "${AVM_BUILD_ROOT}/ardens-build/deps/miniz/miniz.lib")
        else()
            target_link_libraries(${qa_target} PRIVATE
                "${AVM_BUILD_ROOT}/ardens-build/libardensdebuggerlib.a"
                "${AVM_BUILD_ROOT}/ardens-build/deps/fmt/libfmt.a"
                "${AVM_BUILD_ROOT}/ardens-build/deps/miniz/libminiz.a")
        endif()
    endforeach()
endif()
set(AVM_SDK_ROOT "" CACHE PATH "Installed AVM SDK")
option(RPG_BUILD_GUEST "Build guest programs using installed SDK" ON)
set(RULES src/encounter.cpp src/equipment.cpp src/supplies.cpp src/shop.cpp src/game.cpp src/companions.cpp src/party_progress.cpp src/runtime_workspace.cpp src/world.cpp src/save.cpp src/npc.cpp src/soundscape.cpp src/logic/npc_logic.cpp src/logic/npc_appearance.cpp src/logic/story.cpp
    src/logic/lights_out_cave.cpp src/logic/laser_vault.cpp src/logic/mirror_room.cpp src/logic/trade_board.cpp src/logic/march_board.cpp src/logic/lock_board.cpp src/logic/undercroft.cpp src/logic/mine_cart.cpp src/logic/inscription_shrine.cpp
    src/logic/village_services.cpp src/logic/debug_start.cpp src/logic/crystal_cave.cpp
    src/logic/sliding_blocks.cpp src/logic/runic_cave.cpp
    src/logic/barn.cpp src/logic/barn_cellar.cpp src/logic/sunken_hall.cpp
    src/overlay.cpp src/quests/go_home.cpp src/quests/giant_rat.cpp src/quests/trouble_close_to_home.cpp
    src/quests/missing_watchman.cpp src/quests/clear_the_mine.cpp src/quests/lost_explorer.cpp
    src/quests/cold_iron.cpp src/quests/rubbings.cpp src/quests/fallen_brother.cpp src/quests/beneath_stonehaven.cpp src/quests/fifth_seal.cpp src/quests/shorter_road.cpp src/quests/hollow_mountain.cpp src/quests/last_crossing.cpp src/quests/madness.cpp src/quests/reader_of_marks.cpp src/quests/chains_below.cpp src/quests/hungry_mirror.cpp src/quests/moon_hunt.cpp src/quests/serpent_ford.cpp src/quests/briar_queen.cpp src/quests/bell_of_the_dead.cpp src/quests/black_knight.cpp src/quests/stolen_hour.cpp src/quests/ghost_ship.cpp src/quests/wizards_familiar.cpp src/quests/vanishing_act.cpp src/quests/unbeatable.cpp src/quests/backward_burglar.cpp src/logic/veteran.cpp
    generated/dialog.cpp src/cutscene_stage.cpp src/battle.cpp src/battle_dragon.cpp src/battle_enemies.cpp src/battlefields.cpp src/battle_ai.cpp src/rng.cpp generated/map_assets.cpp src/chunk_dispatch.cpp generated/npc_routes.cpp
    src/quest_runtime.cpp)
add_library(rpg_rules STATIC ${RULES})
target_compile_features(rpg_rules PUBLIC cxx_std_20)
target_include_directories(rpg_rules PUBLIC src generated)
# Host stand-ins for the AVM battle screen, shared by tests that link chunk dispatch.
add_library(rpg_story_stubs STATIC tests/story_stub.cpp)
target_compile_features(rpg_story_stubs PRIVATE cxx_std_20)
target_include_directories(rpg_story_stubs PRIVATE src generated)
if(MSVC)
    target_compile_options(rpg_rules PRIVATE /W4)
else()
    target_compile_options(rpg_rules PRIVATE -Wall -Wextra)
endif()
# Engine tests compile the rules against a synthetic cast, maps, enemies and patrol, so that they
# do not depend on the game's content. The story is replaced by silent stand-ins. The dialog
# scripts stay, because map handlers speak them.
set(FIXTURE_RULES ${RULES})
list(REMOVE_ITEM FIXTURE_RULES src/logic/story.cpp src/quests/go_home.cpp src/quests/giant_rat.cpp
    src/quests/trouble_close_to_home.cpp src/quests/missing_watchman.cpp src/quests/clear_the_mine.cpp
    src/quests/lost_explorer.cpp src/quests/cold_iron.cpp src/quests/rubbings.cpp src/quests/fallen_brother.cpp src/quests/beneath_stonehaven.cpp src/quests/fifth_seal.cpp src/quests/shorter_road.cpp src/quests/hollow_mountain.cpp src/quests/last_crossing.cpp src/quests/madness.cpp src/quests/reader_of_marks.cpp src/quests/chains_below.cpp src/quests/hungry_mirror.cpp src/quests/moon_hunt.cpp src/quests/serpent_ford.cpp src/quests/briar_queen.cpp src/quests/bell_of_the_dead.cpp src/quests/black_knight.cpp src/quests/stolen_hour.cpp src/quests/ghost_ship.cpp src/quests/wizards_familiar.cpp src/quests/vanishing_act.cpp src/quests/unbeatable.cpp src/quests/backward_burglar.cpp src/logic/veteran.cpp generated/npc_routes.cpp)
set(FIXTURE_DEFINITIONS RPG_NPC_ID_LIMIT=84 RPG_ENEMY_CATALOG_HEADER="fixtures/enemies.h"
    RPG_NPC_CONTENT_HEADER="fixtures/content.h")
function(fixture_rules name)
    add_library(${name} STATIC ${FIXTURE_RULES} tests/fixtures/routes.cpp)
    target_compile_features(${name} PUBLIC cxx_std_20)
    target_include_directories(${name} PUBLIC src generated tests tests/fixtures)
    target_compile_definitions(${name} PUBLIC ${ARGN})
    add_dependencies(${name} rpg_assets)
endfunction()
fixture_rules(rpg_fixture_rules ${FIXTURE_DEFINITIONS} RPG_NPC_POLICY_HEADER="fixtures/policies.h"
    RPG_QUEST_REGISTRY_HEADER="fixtures/quests.h")
# The fixture maps install themselves from a static initializer, so they link as objects.
add_library(rpg_fixture_world OBJECT tests/fixtures/field.cpp tests/fixtures/stubs.cpp)
target_link_libraries(rpg_fixture_world PRIVATE rpg_fixture_rules)
function(fixture_test name target)
    add_executable(${target} ${ARGN} $<TARGET_OBJECTS:rpg_fixture_world>)
    target_link_libraries(${target} PRIVATE rpg_fixture_rules rpg_story_stubs)
    add_test(NAME ${name} COMMAND ${target})
endfunction()
fixture_test(core rpg_tests tests/test_core.cpp)
foreach(fixture IN ITEMS index hook residence)
    add_library(rpg_${fixture}_dispatch OBJECT src/chunk_dispatch.cpp)
    target_include_directories(rpg_${fixture}_dispatch PRIVATE src generated tests tests/fixtures)
    target_compile_definitions(rpg_${fixture}_dispatch PRIVATE ${FIXTURE_DEFINITIONS}
        RPG_NPC_POLICY_HEADER="${fixture}_policies.h")
    add_dependencies(rpg_${fixture}_dispatch rpg_assets)
endforeach()
set(SCALING_RULES ${FIXTURE_RULES})
list(REMOVE_ITEM SCALING_RULES src/logic/npc_logic.cpp src/logic/npc_appearance.cpp)
add_library(rpg_scaling_rules STATIC ${SCALING_RULES} tests/fixtures/routes.cpp)
target_compile_features(rpg_scaling_rules PUBLIC cxx_std_20)
target_include_directories(rpg_scaling_rules PUBLIC src generated tests tests/fixtures)
target_compile_definitions(rpg_scaling_rules PUBLIC RPG_NPC_ID_LIMIT=77 RPG_DISABLE_ENEMY_SPAWNS RPG_NPC_POLICY_HEADER="scaling_policies.h")
add_dependencies(rpg_scaling_rules rpg_assets)
add_executable(rpg_npc_scaling_tests tests/test_npc_scaling.cpp tests/fixtures/field.cpp tests/fixtures/stubs.cpp)
target_link_libraries(rpg_npc_scaling_tests PRIVATE rpg_scaling_rules rpg_story_stubs)
add_test(NAME npc_scaling COMMAND rpg_npc_scaling_tests)
# Location rules alone, without the fixture maps, which would link the whole game.
add_executable(rpg_npc_policy_tests tests/test_npc_policies.cpp)
target_link_libraries(rpg_npc_policy_tests PRIVATE rpg_fixture_rules)
add_test(NAME npc_policies COMMAND rpg_npc_policy_tests)
add_test(NAME npc_policy_validation COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_npc_policy_validation.py
    ${CMAKE_CXX_COMPILER} ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
fixture_test(essential_npcs rpg_npc_tests tests/test_npc.cpp)
fixture_test(npc_lifecycle_hooks rpg_npc_hook_tests tests/test_npc_hooks.cpp
    $<TARGET_OBJECTS:rpg_hook_dispatch>)
fixture_test(npc_dialog rpg_npc_dialog_tests tests/test_npc_dialog.cpp)
fixture_test(npc_residence rpg_npc_residence_tests tests/test_npc_residence.cpp
    $<TARGET_OBJECTS:rpg_residence_dispatch>)
fixture_test(npc_index rpg_npc_index_tests tests/test_npc_index.cpp
    $<TARGET_OBJECTS:rpg_index_dispatch>)
fixture_test(npc_continuity rpg_npc_continuity_tests tests/test_npc_continuity.cpp
    $<TARGET_OBJECTS:rpg_residence_dispatch>)
fixture_test(npc_detour rpg_npc_detour_tests tests/test_npc_detour.cpp)
add_executable(rpg_flag_tests tests/test_flags.cpp)
target_include_directories(rpg_flag_tests PRIVATE src)
add_test(NAME flags COMMAND rpg_flag_tests)
fixture_test(chunk_world rpg_world_tests tests/test_world.cpp)
add_executable(rpg_story_tests tests/test_story.cpp)
target_link_libraries(rpg_story_tests PRIVATE rpg_rules rpg_story_stubs)
target_include_directories(rpg_story_tests PRIVATE generated)
add_dependencies(rpg_story_tests rpg_assets)
add_test(NAME story COMMAND rpg_story_tests)
# The same runtime compiled against a 200-quest catalog to exercise dispatch, flag bitsets,
# Journal ordering and bounded settling at scale.
fixture_rules(rpg_quest_catalog_rules ${FIXTURE_DEFINITIONS} RPG_NPC_POLICY_HEADER="fixtures/policies.h"
    RPG_QUEST_ID_LIMIT=201 RPG_QUEST_REGISTRY_HEADER="quest_catalog_registry.h")
add_executable(rpg_quest_catalog_tests tests/test_quest_catalog.cpp tests/fixtures/field.cpp tests/fixtures/stubs.cpp)
target_link_libraries(rpg_quest_catalog_tests PRIVATE rpg_quest_catalog_rules rpg_story_stubs)
target_include_directories(rpg_quest_catalog_tests PRIVATE generated tests)
add_test(NAME quest_catalog COMMAND rpg_quest_catalog_tests)
add_test(NAME quest_validation COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_quest_validation.py
    ${CMAKE_CXX_COMPILER} ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
add_test(NAME chunk_limit_validation COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_chunk_limit_validation.py
    ${CMAKE_CXX_COMPILER} ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
add_executable(rpg_world_map_tests tests/test_world_map.cpp)
target_include_directories(rpg_world_map_tests PRIVATE src generated)
add_dependencies(rpg_world_map_tests rpg_assets)
add_test(NAME world_map COMMAND rpg_world_map_tests)
# Test Party navigation, equipment requests, and the class chooser without the AVM runtime.
add_executable(rpg_party_ui_tests tests/test_party_ui.cpp src/party_ui.cpp src/class_choice.cpp)
target_link_libraries(rpg_party_ui_tests PRIVATE rpg_rules rpg_story_stubs)
target_compile_features(rpg_party_ui_tests PRIVATE cxx_std_20)
target_include_directories(rpg_party_ui_tests PRIVATE src generated)
add_dependencies(rpg_party_ui_tests rpg_assets)
add_test(NAME party_ui COMMAND rpg_party_ui_tests)

add_executable(rpg_supplies_tests tests/test_supplies.cpp src/supplies_ui.cpp src/shop_ui.cpp)
target_link_libraries(rpg_supplies_tests PRIVATE rpg_rules)
add_test(NAME supplies COMMAND rpg_supplies_tests)
add_executable(rpg_cutscene_tests tests/test_cutscene.cpp)
target_link_libraries(rpg_cutscene_tests PRIVATE rpg_rules rpg_story_stubs)
target_include_directories(rpg_cutscene_tests PRIVATE generated)
add_dependencies(rpg_cutscene_tests rpg_assets)
add_test(NAME cutscene COMMAND rpg_cutscene_tests)
add_executable(rpg_ambient_tests tests/test_ambient.cpp)
target_link_libraries(rpg_ambient_tests PRIVATE rpg_rules rpg_story_stubs)
target_include_directories(rpg_ambient_tests PRIVATE generated)
add_test(NAME ambient COMMAND rpg_ambient_tests)
add_executable(rpg_soundscape_tests tests/test_soundscape.cpp)
target_link_libraries(rpg_soundscape_tests PRIVATE rpg_rules rpg_story_stubs)
target_include_directories(rpg_soundscape_tests PRIVATE generated)
add_test(NAME soundscape COMMAND rpg_soundscape_tests)

# The crystal cave's obstacles, their traversal and the environmental defeat.
add_executable(rpg_crystal_cave_tests tests/test_crystal_cave.cpp)
target_link_libraries(rpg_crystal_cave_tests PRIVATE rpg_rules rpg_story_stubs)
target_include_directories(rpg_crystal_cave_tests PRIVATE generated)
add_dependencies(rpg_crystal_cave_tests rpg_assets)
add_test(NAME crystal_cave COMMAND rpg_crystal_cave_tests)
add_executable(rpg_runic_cave_tests tests/test_runic_cave.cpp)
target_link_libraries(rpg_runic_cave_tests PRIVATE rpg_rules rpg_story_stubs)
add_dependencies(rpg_runic_cave_tests rpg_assets)
add_test(NAME runic_cave COMMAND rpg_runic_cave_tests)
add_executable(rpg_sunken_hall_tests tests/test_sunken_hall.cpp)
target_link_libraries(rpg_sunken_hall_tests PRIVATE rpg_rules rpg_story_stubs)
add_dependencies(rpg_sunken_hall_tests rpg_assets)
add_test(NAME sunken_hall COMMAND rpg_sunken_hall_tests)
add_executable(rpg_trade_board_tests tests/test_trade_board.cpp)
target_link_libraries(rpg_trade_board_tests PRIVATE rpg_rules rpg_story_stubs)
add_dependencies(rpg_trade_board_tests rpg_assets)
add_test(NAME trade_board COMMAND rpg_trade_board_tests)
add_executable(rpg_march_board_tests tests/test_march_board.cpp)
target_link_libraries(rpg_march_board_tests PRIVATE rpg_rules rpg_story_stubs)
add_dependencies(rpg_march_board_tests rpg_assets)
add_test(NAME march_board COMMAND rpg_march_board_tests)
add_executable(rpg_lock_board_tests tests/test_lock_board.cpp)
target_link_libraries(rpg_lock_board_tests PRIVATE rpg_rules rpg_story_stubs)
add_dependencies(rpg_lock_board_tests rpg_assets)
add_test(NAME lock_board COMMAND rpg_lock_board_tests)

# Synthetic boards exercise classes beyond the authored encounters.
add_library(rpg_battle_fixture_enemies OBJECT src/battle_enemies.cpp)
target_include_directories(rpg_battle_fixture_enemies PRIVATE src generated)
target_compile_definitions(rpg_battle_fixture_enemies PRIVATE RPG_BATTLE_FIXTURES=1)
add_dependencies(rpg_battle_fixture_enemies rpg_assets)
add_executable(rpg_battle_tests tests/test_battle.cpp tests/battle_game.cpp)
target_link_libraries(rpg_battle_tests PRIVATE rpg_battle_fixture_enemies rpg_rules rpg_story_stubs)
target_include_directories(rpg_battle_tests PRIVATE generated)
add_dependencies(rpg_battle_tests rpg_assets)
add_test(NAME battle COMMAND rpg_battle_tests)
add_executable(rpg_battle_bench tests/battle_bench.cpp tests/battle_game.cpp)
target_link_libraries(rpg_battle_bench PRIVATE rpg_battle_fixture_enemies rpg_rules rpg_story_stubs)
target_include_directories(rpg_battle_bench PRIVATE generated)
add_dependencies(rpg_battle_bench rpg_assets)
add_test(NAME battle_bench COMMAND rpg_battle_bench)
add_executable(rpg_battle_sim tests/battle_simulation.cpp tests/battle_game.cpp)
target_link_libraries(rpg_battle_sim PRIVATE rpg_battle_fixture_enemies rpg_rules rpg_story_stubs)
target_include_directories(rpg_battle_sim PRIVATE generated)
add_dependencies(rpg_battle_sim rpg_assets)
add_test(NAME battle_simulation COMMAND rpg_battle_sim)
# Encounter balance, run by hand through tools/simulate_balance.py: it takes minutes, so it is no test.
add_executable(rpg_balance_sim tests/balance_sim.cpp tests/battle_game.cpp)
target_link_libraries(rpg_balance_sim PRIVATE rpg_rules rpg_story_stubs rpg_rules)
target_include_directories(rpg_balance_sim PRIVATE generated)
add_dependencies(rpg_balance_sim rpg_assets)
add_test(NAME tiled_pipeline COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_pipeline.py)
add_test(NAME generated_assets COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_assets.py --check)
add_test(NAME content COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_content.py)
add_test(NAME dialog_pipeline COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_dialog.py
    ${CMAKE_CXX_COMPILER} ${CMAKE_CURRENT_BINARY_DIR})
add_test(NAME generated_dialog COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/compile_dialog.py --check)
file(GLOB_RECURSE ASSET_INPUTS CONFIGURE_DEPENDS assets/*.tmx assets/*.tsx assets/*.png)
list(APPEND ASSET_INPUTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/images/faces32.json")
set(ASSET_OUTPUTS)
foreach(asset area_ids.h world_assets.h map_positions.h tile_ids.h handler_defaults.h map_assets.cpp map_handler_catalog.h music_paint.h npc_routes.h npc_routes.cpp sprites.cpp)
    list(APPEND ASSET_OUTPUTS "${CMAKE_CURRENT_SOURCE_DIR}/generated/${asset}")
endforeach()
add_custom_command(OUTPUT ${ASSET_OUTPUTS}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_assets.py
    DEPENDS tools/generate_assets.py ${ASSET_INPUTS}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} VERBATIM)

file(GLOB DIALOG_SCRIPTS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/dialog/*.md")
# A changed file list must regenerate the dialog even when a script was removed.
set(DIALOG_MANIFEST "${CMAKE_CURRENT_BINARY_DIR}/dialog_sources.txt")
file(GENERATE OUTPUT "${DIALOG_MANIFEST}" CONTENT "${DIALOG_SCRIPTS}\n")
set(DIALOG_OUTPUTS
    "${CMAKE_CURRENT_SOURCE_DIR}/generated/dialog.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/generated/dialog.cpp")
add_custom_command(OUTPUT ${DIALOG_OUTPUTS}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/compile_dialog.py
    DEPENDS tools/compile_dialog.py src/npc_ids.h "${DIALOG_MANIFEST}" ${DIALOG_SCRIPTS}
    VERBATIM)
list(APPEND ASSET_OUTPUTS ${DIALOG_OUTPUTS})
add_custom_target(rpg_assets DEPENDS ${ASSET_OUTPUTS})
add_dependencies(rpg_rules rpg_assets)
add_dependencies(rpg_world_tests rpg_assets)

file(GLOB MUSIC_SCORES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/music/*.avms")
# A changed file list must regenerate the catalog even when a score was removed.
set(MUSIC_MANIFEST "${CMAKE_CURRENT_BINARY_DIR}/music_sources.txt")
file(GENERATE OUTPUT "${MUSIC_MANIFEST}" CONTENT "${MUSIC_SCORES}\n")
set(MUSIC_CATALOG_OUTPUTS
    "${CMAKE_CURRENT_SOURCE_DIR}/generated/music_ids.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/generated/music_tracks.h")
add_custom_command(OUTPUT ${MUSIC_CATALOG_OUTPUTS}
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_music_catalog.py"
        --source-dir "${CMAKE_CURRENT_SOURCE_DIR}/assets/music"
        --output-dir "${CMAKE_CURRENT_SOURCE_DIR}/generated"
    DEPENDS tools/generate_music_catalog.py "${MUSIC_MANIFEST}" ${MUSIC_SCORES}
    VERBATIM)
add_custom_target(rpg_music_catalog ALL DEPENDS ${MUSIC_CATALOG_OUTPUTS})
add_dependencies(rpg_world_tests rpg_music_catalog)
add_dependencies(rpg_story_tests rpg_music_catalog)
add_dependencies(rpg_crystal_cave_tests rpg_music_catalog)
add_dependencies(rpg_supplies_tests rpg_music_catalog)

# Compile exported dispatch with new, unimplemented named/unnamed handlers.
# Keep the fixture unlinked so its generated Handler definition is independent.
set(HANDLER_FIXTURE_DIR "${CMAKE_CURRENT_BINARY_DIR}/handler-fixture")
set(HANDLER_FIXTURE_OUTPUTS)
foreach(asset area_ids.h world_assets.h map_positions.h tile_ids.h handler_defaults.h map_assets.cpp map_handler_catalog.h music_paint.h)
    list(APPEND HANDLER_FIXTURE_OUTPUTS "${HANDLER_FIXTURE_DIR}/${asset}")
endforeach()
add_custom_command(OUTPUT ${HANDLER_FIXTURE_OUTPUTS}
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_pipeline.py"
        --write-handler-fixture "${HANDLER_FIXTURE_DIR}"
    DEPENDS tests/test_pipeline.py tools/generate_assets.py ${ASSET_INPUTS}
    VERBATIM)
add_custom_target(rpg_handler_fixture_assets DEPENDS ${HANDLER_FIXTURE_OUTPUTS})
add_library(rpg_handler_fixture OBJECT src/chunk_dispatch.cpp)
add_dependencies(rpg_handler_fixture rpg_handler_fixture_assets)
# The fixture's own generated headers come first. The sound catalog is shared, so it comes last.
target_include_directories(rpg_handler_fixture PRIVATE src "${HANDLER_FIXTURE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/generated")
add_dependencies(rpg_world_tests rpg_handler_fixture)

if(TARGET rpg_device_tests)
    add_dependencies(rpg_device_tests rpg_assets)
    add_dependencies(rpg_device_tests rpg_music_catalog)
    add_dependencies(rpg_audio_timing_tests rpg_assets)
endif()

if(RPG_BUILD_GUEST)
    if(NOT AVM_SDK_ROOT)
        find_program(RPG_AVM_CLANG NAMES avm-clang REQUIRED)
        get_filename_component(AVM_SDK_ROOT "${RPG_AVM_CLANG}/../.." ABSOLUTE)
    endif()
    if(CMAKE_HOST_WIN32)
        set(EXE .exe)
    endif()
    set(AVM_CLANG "${AVM_SDK_ROOT}/bin/avm-clang${EXE}")
    set(AVM_LD "${AVM_SDK_ROOT}/bin/avm-ld${EXE}")
    set(AVM_IMAGE "${AVM_SDK_ROOT}/bin/avm-image${EXE}")
    set(AVM_LLDB "${AVM_SDK_ROOT}/bin/avm-lldb${EXE}")
    set(AVM_FXC_INTERPRETER "${AVM_SDK_ROOT}/bin/avm/interp.fxc.hex")
    set(RPG_SCREENSHOT "${CMAKE_CURRENT_SOURCE_DIR}/assets/images/screenshot.png")
    foreach(required IN ITEMS "${AVM_CLANG}" "${AVM_LD}" "${AVM_IMAGE}"
            "${AVM_SDK_ROOT}/sysroot/include/avm.h" "${AVM_SDK_ROOT}/bin/avm/interp.hex" "${AVM_FXC_INTERPRETER}")
        if(NOT EXISTS "${required}")
            message(FATAL_ERROR "Missing SDK prerequisite: ${required}")
        endif()
    endforeach()
    file(GLOB_RECURSE SDK_LIBS CONFIGURE_DEPENDS "${AVM_SDK_ROOT}/sysroot/lib/*")
    set(RPG_MUSIC_COMPILER "${AVM_SDK_ROOT}/bin/avm_music.py")
    if(NOT EXISTS "${RPG_MUSIC_COMPILER}")
        set(RPG_MUSIC_COMPILER "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/avm_music.py")
    endif()
    set(MUSIC_OUTPUTS)
    foreach(score IN LISTS MUSIC_SCORES)
        get_filename_component(song "${score}" NAME_WLE)
        string(REGEX REPLACE "[^A-Za-z0-9_]" "_" symbol "${song}")
        string(TOUPPER "MUSIC_${symbol}" symbol)
        set(output "${CMAKE_CURRENT_SOURCE_DIR}/generated/music_${song}.h")
        add_custom_command(OUTPUT "${output}"
            COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/compile_music.py"
                --compiler "${RPG_MUSIC_COMPILER}" "${score}" "${output}" --name "${symbol}_DATA"
            DEPENDS "${score}" "${RPG_MUSIC_COMPILER}" tools/compile_music.py
            VERBATIM)
        list(APPEND MUSIC_OUTPUTS "${output}")
    endforeach()
    # Every assets/sfx/*.avms effect compiles into one header, with its ID in another.
    file(GLOB SFX_SCORES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/sfx/*.avms")
    # A changed file list must regenerate the effects even when a score was removed.
    set(SFX_MANIFEST "${CMAKE_CURRENT_BINARY_DIR}/sfx_sources.txt")
    file(GENERATE OUTPUT "${SFX_MANIFEST}" CONTENT "${SFX_SCORES}\n")
    set(SFX_OUTPUTS
        "${CMAKE_CURRENT_SOURCE_DIR}/generated/sfx_ids.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/generated/sfx_data.h")
    add_custom_command(OUTPUT ${SFX_OUTPUTS}
        COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/compile_sfx.py"
            --compiler "${RPG_MUSIC_COMPILER}"
            --source-dir "${CMAKE_CURRENT_SOURCE_DIR}/assets/sfx"
            --output-dir "${CMAKE_CURRENT_SOURCE_DIR}/generated"
        DEPENDS tools/compile_sfx.py "${RPG_MUSIC_COMPILER}" "${SFX_MANIFEST}" ${SFX_SCORES}
        VERBATIM)
    add_custom_target(rpg_sfx DEPENDS ${SFX_OUTPUTS})
    add_custom_target(rpg_music DEPENDS ${MUSIC_OUTPUTS})
    add_dependencies(rpg_music rpg_music_catalog rpg_sfx)
    if(TARGET rpg_device_tests)
        add_dependencies(rpg_device_tests rpg_music)
        add_dependencies(rpg_audio_timing_tests rpg_music)
    endif()
    # The world and NPC probes run the engine scenarios, so they compile against the fixtures that
    # the host engine tests use, with the fixture maps installed on the device.
    set(FIXTURE_GUESTS m15_probe m16_probe)
    set(GUEST_FIXTURE_RULES ${FIXTURE_RULES} tests/fixtures/routes.cpp tests/fixtures/field.cpp
        tests/fixtures/stubs.cpp)
    set(GUEST_FIXTURE_OPTIONS -DRPG_FIXTURE_MAPS -I "${CMAKE_CURRENT_SOURCE_DIR}/tests"
        -I "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
    foreach(definition IN LISTS FIXTURE_DEFINITIONS ITEMS RPG_NPC_POLICY_HEADER="fixtures/policies.h"
            RPG_QUEST_REGISTRY_HEADER="fixtures/quests.h")
        list(APPEND GUEST_FIXTURE_OPTIONS "-D${definition}")
    endforeach()
    if(CMAKE_GENERATOR MATCHES "Ninja|Makefiles" OR
            (CMAKE_VERSION VERSION_GREATER_EQUAL 3.21 AND CMAKE_GENERATOR MATCHES "Visual Studio|Xcode"))
        set(GUEST_DEPFILES ON)
    else()
        # Custom-command depfiles are unavailable with some generators in CMake 3.20.
        file(GLOB_RECURSE GUEST_HEADERS CONFIGURE_DEPENDS src/*.h src/*.inc src/*.def tests/*.h)
        file(GLOB_RECURSE SDK_HEADERS CONFIGURE_DEPENDS "${AVM_SDK_ROOT}/sysroot/include/*")
        set(GUEST_FALLBACK_DEPS ${GUEST_HEADERS} ${SDK_HEADERS}
            ${ASSET_OUTPUTS} ${MUSIC_CATALOG_OUTPUTS} ${SFX_OUTPUTS})
    endif()

    function(guest_compile source object)
        set(input "${CMAKE_CURRENT_SOURCE_DIR}/${source}")
        get_filename_component(object_dir "${object}" DIRECTORY)
        if(GUEST_DEPFILES)
            set(depfile_flags -MD -MF "${object}.d" -MQ "${object}")
            set(depfile_option DEPFILE "${object}.d")
        elseif(source STREQUAL "src/platform_avm.cpp")
            list(APPEND GUEST_FALLBACK_DEPS ${MUSIC_OUTPUTS})
        endif()
        add_custom_command(OUTPUT "${object}"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${object_dir}"
            COMMAND "${AVM_CLANG}" -std=c++20 -O2 -g -flto=full -Wall -Wextra -Werror
                ${ARGN} -I "${CMAKE_CURRENT_SOURCE_DIR}/src" -I "${CMAKE_CURRENT_SOURCE_DIR}/generated"
                ${depfile_flags} -c "${input}" -o "${object}"
            DEPENDS "${input}" "${AVM_CLANG}" ${GUEST_FALLBACK_DEPS}
            ${depfile_option}
            VERBATIM)
    endfunction()

    function(guest_object name source object)
        set(defines -DRPG_AVM=1)
        if(name STREQUAL "rpg_journal_probe")
            list(APPEND defines -DRPG_DEVICE_QA=1 -DRPG_QUEST_ID_LIMIT=201
                -I "${CMAKE_CURRENT_SOURCE_DIR}/tests"
                -DRPG_QUEST_REGISTRY_HEADER=\"journal_probe_registry.h\")
        endif()
        if(name STREQUAL "rpg.debug")
            list(APPEND defines -DRPG_ENABLE_DEBUG_START=1)
        endif()
        if(name STREQUAL "rpg_qa")
            list(APPEND defines -DRPG_DEVICE_QA=1)
        endif()
        # The battle probe reads the search's work counters; other guests compile them out.
        if(name STREQUAL "m17_battle_probe")
            list(APPEND defines -DRPG_BATTLE_STATS=1)
        endif()
        if(source STREQUAL "src/battle_enemies.cpp" AND
                (name STREQUAL "m17_battle_probe" OR name STREQUAL "rpg_qa"))
            list(APPEND defines -DRPG_BATTLE_FIXTURES=1)
        endif()
        if(name IN_LIST FIXTURE_GUESTS)
            list(APPEND defines ${GUEST_FIXTURE_OPTIONS})
        endif()
        guest_compile("${source}" "${object}" -fno-discard-value-names ${defines})
    endfunction()

    # Dispatch is identical across shipping, debug, QA and battle guests. World and NPC probes
    # share a second object compiled against the fixture policies and maps.
    set(GUEST_DISPATCH_OBJECT "${CMAKE_CURRENT_BINARY_DIR}/guest_dispatch/chunk_dispatch.o")
    set(FIXTURE_DISPATCH_OBJECT "${CMAKE_CURRENT_BINARY_DIR}/guest_fixture_dispatch/chunk_dispatch.o")
    guest_object(rpg src/chunk_dispatch.cpp "${GUEST_DISPATCH_OBJECT}")
    guest_object(m15_probe src/chunk_dispatch.cpp "${FIXTURE_DISPATCH_OBJECT}")
    add_custom_target(rpg_guest_dispatch DEPENDS "${GUEST_DISPATCH_OBJECT}")
    add_custom_target(rpg_guest_fixture_dispatch DEPENDS "${FIXTURE_DISPATCH_OBJECT}")
    set(GUEST_ASSET_TARGETS rpg_assets rpg_music_catalog rpg_sfx)
    add_dependencies(rpg_guest_dispatch ${GUEST_ASSET_TARGETS})
    add_dependencies(rpg_guest_fixture_dispatch ${GUEST_ASSET_TARGETS})

    function(guest_link name package fxc_package)
        set(elf "${CMAKE_CURRENT_BINARY_DIR}/artifacts/${name}.elf")
        set(bin "${CMAKE_CURRENT_BINARY_DIR}/artifacts/${name}.bin")
        set(fxc_options)
        set(fxc_dependencies)
        if(fxc_package)
            set(fxc_options --fxc-interpreter "${AVM_FXC_INTERPRETER}")
            set(fxc_dependencies "${AVM_FXC_INTERPRETER}")
        endif()
        add_custom_command(OUTPUT "${elf}" "${bin}" "${package}" ${fxc_package} "${elf}.resources.json" "${elf}.lto.json"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/artifacts"
            COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/link_guest.py"
                --compiler "${AVM_CLANG}" --image "${AVM_IMAGE}" --output "${elf}"
                --screenshot "${RPG_SCREENSHOT}" ${fxc_options} ${ARGN}
            DEPENDS ${ARGN} tools/link_guest.py tools/resources.py tools/check_lto.py
                "${AVM_CLANG}" "${AVM_LD}" "${AVM_IMAGE}" "${AVM_SDK_ROOT}/bin/avm/interp.hex"
                "${RPG_SCREENSHOT}" ${SDK_LIBS} ${fxc_dependencies}
            VERBATIM)
    endfunction()

    function(guest name)
        set(objects)
        set(dispatch_target)
        foreach(source IN LISTS ARGN)
            if(source STREQUAL "src/chunk_dispatch.cpp" AND NOT name STREQUAL "rpg_journal_probe")
                if(name IN_LIST FIXTURE_GUESTS)
                    set(object "${FIXTURE_DISPATCH_OBJECT}")
                    set(dispatch_target rpg_guest_fixture_dispatch)
                else()
                    set(object "${GUEST_DISPATCH_OBJECT}")
                    set(dispatch_target rpg_guest_dispatch)
                endif()
            else()
                get_filename_component(stem "${source}" NAME_WE)
                set(object "${CMAKE_CURRENT_BINARY_DIR}/${name}/${stem}.o")
                guest_object("${name}" "${source}" "${object}")
            endif()
            list(APPEND objects "${object}")
        endforeach()

        set(artifacts "${CMAKE_CURRENT_BINARY_DIR}/artifacts")
        set(package "${artifacts}/${name}.arduboy")
        set(fxc_package)
        if(name STREQUAL "rpg" OR name STREQUAL "rpg_qa" OR name STREQUAL "rpg_journal_probe")
            set(fxc_package "${artifacts}/${name}.fxc.arduboy")
        endif()
        guest_link("${name}" "${package}" "${fxc_package}" ${objects})

        if(name STREQUAL "rpg")
            # The title screen and focused dragon starts depend on the debug selection.
            set(debug_objects ${objects})
            list(REMOVE_ITEM debug_objects "${CMAKE_CURRENT_BINARY_DIR}/rpg/screens.o")
            set(debug_screen "${CMAKE_CURRENT_BINARY_DIR}/rpg.debug/screens.o")
            guest_object(rpg.debug src/screens.cpp "${debug_screen}")
            list(REMOVE_ITEM debug_objects "${CMAKE_CURRENT_BINARY_DIR}/rpg/battle_dragon.o")
            set(debug_dragon "${CMAKE_CURRENT_BINARY_DIR}/rpg.debug/battle_dragon.o")
            guest_object(rpg.debug src/battle_dragon.cpp "${debug_dragon}")
            list(APPEND debug_objects "${debug_dragon}")
            set(debug_package "${artifacts}/rpg.debug.arduboy")
            guest_link(rpg.debug "${debug_package}" "" ${debug_objects} "${debug_screen}")

            # Copy rather than declare outputs: CMake clean preserves the playable packages.
            add_custom_target(${name} ALL
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${package}" "${CMAKE_CURRENT_SOURCE_DIR}/rpg.arduboy"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${fxc_package}" "${CMAKE_CURRENT_SOURCE_DIR}/rpg.fxc.arduboy"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${debug_package}" "${CMAKE_CURRENT_SOURCE_DIR}/rpg.debug.arduboy"
                DEPENDS "${package}" "${fxc_package}" "${debug_package}"
                    "${artifacts}/rpg.elf.resources.json" "${artifacts}/rpg.debug.elf.resources.json"
                VERBATIM)
        else()
            add_custom_target(${name} ALL DEPENDS "${package}" ${fxc_package} "${artifacts}/${name}.elf.resources.json")
        endif()
        # Generate headers before the first compile. Depfiles track subsequent changes to includes.
        add_dependencies(${name} ${GUEST_ASSET_TARGETS} ${dispatch_target})
    endfunction()
    # Verify that identity growth needs neither portrait rows nor a Party name array.
    set(SCALING_UI_OBJECTS)
    foreach(source IN ITEMS src/render.cpp src/dialog_overlay.cpp generated/sprites.cpp)
        get_filename_component(stem "${source}" NAME_WE)
        set(object "${CMAKE_CURRENT_BINARY_DIR}/scaling-ui/${stem}.o")
        guest_compile("${source}" "${object}"
            -DRPG_AVM=1 -DRPG_NPC_ID_LIMIT=77 -DRPG_DISABLE_ENEMY_SPAWNS)
        list(APPEND SCALING_UI_OBJECTS "${object}")
    endforeach()
    add_custom_target(rpg_scaling_ui_fixture ALL DEPENDS ${SCALING_UI_OBJECTS})
    add_dependencies(rpg_scaling_ui_fixture ${GUEST_ASSET_TARGETS})

    guest(m0_proof src/proof.cpp)
    guest(m15_probe ${GUEST_FIXTURE_RULES} tests/world_probe.cpp)
    guest(m16_probe ${GUEST_FIXTURE_RULES} tests/npc_probe.cpp)
    guest(m17_battle_probe ${RULES} src/battle_thinking.cpp tests/battle_probe.cpp)
    set(PLATFORM src/supplies_ui.cpp src/shop_ui.cpp src/input.cpp src/screens.cpp src/dialog_overlay.cpp src/battle_screen.cpp src/battle_thinking.cpp src/render.cpp src/party_ui.cpp src/class_choice.cpp src/cutscene.cpp src/logic/cutscene_opening.cpp src/logic/cutscene_slime.cpp src/logic/cutscene_bridge.cpp src/logic/cutscene_hollow.cpp src/logic/cutscene_crossing.cpp src/logic/cutscene_madness.cpp src/logic/cutscene_mark.cpp src/logic/cutscene_rubbing.cpp src/logic/cutscene_forging.cpp src/logic/cutscene_copies.cpp src/logic/cutscene_chains.cpp src/logic/cutscene_mirror.cpp src/logic/cutscene_moon.cpp src/logic/cutscene_ford.cpp src/logic/cutscene_briar.cpp src/logic/cutscene_bell.cpp src/logic/cutscene_knight.cpp src/logic/cutscene_hour.cpp src/logic/cutscene_ship.cpp src/logic/cutscene_familiar.cpp src/logic/cutscene_practice.cpp src/logic/cutscene_vanishing.cpp src/logic/cutscene_unbeatable.cpp src/logic/cutscene_burglar.cpp src/logic/stone_guardian_scene.cpp src/platform_avm.cpp generated/sprites.cpp)
    guest(rpg ${RULES} ${PLATFORM})
    add_dependencies(rpg rpg_music)
    # The shipping guest has no markers. Device QA reads this same logic with markers enabled.
    guest(rpg_qa ${RULES} ${PLATFORM})
    add_dependencies(rpg_qa rpg_music)
    if(TARGET rpg_device_tests)
        guest(rpg_journal_probe ${RULES} ${PLATFORM})
        add_dependencies(rpg_journal_probe rpg_music)
    endif()
    if(TARGET rpg_audio_timing_tests)
        add_custom_target(rpg_audio_timing
            COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/measure_audio_timing.py"
                --device "$<TARGET_FILE:rpg_audio_timing_tests>"
                --build "${CMAKE_CURRENT_BINARY_DIR}"
                --interpreter-build "${AVM_BUILD_ROOT}/interp"
                --fxc-interpreter-build "${AVM_BUILD_ROOT}/interp/fxc"
                --seconds 40 --fxc-seconds 8
            DEPENDS rpg_qa rpg_audio_timing_tests VERBATIM)
    endif()
    if(EXISTS "${AVM_LLDB}")
        add_custom_target(rpg_integration
            COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tests/guest_integration.py"
                --sdk "${AVM_SDK_ROOT}" --build "${CMAKE_CURRENT_BINARY_DIR}"
            DEPENDS rpg rpg_qa m0_proof m15_probe m16_probe USES_TERMINAL VERBATIM)
        if(TARGET rpg_device_tests)
            add_dependencies(rpg_integration rpg_device_tests rpg_journal_probe)
        endif()
    endif()
endif()
