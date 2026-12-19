cmake_minimum_required(VERSION 3.20)
# La versión del launcher vive aquí (y en CHANGELOG.md). El workflow de release exige que coincida con la etiqueta.
project(wii_launcher VERSION 1.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Ejecutables más pequeños en Release: sin símbolos y sin código no usado (el exe pasa de ~9,8 a ~6 MB).
if(MINGW AND CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_options(-ffunction-sections -fdata-sections)
    add_link_options(-s -Wl,--gc-sections)
endif()

# Núcleo sin UI: catálogo, manifests, adaptadores y procesos. No depende de ningún juego.
add_library(wl_core STATIC
    core/src/manifest.cpp
    core/src/catalog.cpp
    core/src/process.cpp
    core/src/install.cpp
    adapters/mp9_adapter.cpp
    adapters/mp9/room/online.cpp
    adapters/wiiparty/room/lobby.cpp
    adapters/wiiparty/room/sha256.cpp
    adapters/wiiparty_adapter.cpp
    adapters/mkwii_adapter.cpp)
target_include_directories(wl_core PUBLIC core/include PRIVATE adapters adapters/mp9/room)
if(WIN32)
    target_link_libraries(wl_core PUBLIC ws2_32)
endif()
target_compile_options(wl_core PRIVATE -Wall -Wextra)
target_compile_definitions(wl_core PUBLIC WL_MANIFEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}/manifests")

add_executable(wlaunch tools/wlaunch.cpp)
target_link_libraries(wlaunch PRIVATE wl_core)

# ---- Autoactualización del launcher (docs/updater/02-adr-arquitectura.md). Solo Windows: WinHTTP + CNG.
set(WL_VERSION_SUFFIX "" CACHE STRING "Sufijo SemVer de pre-release, p. ej. beta.1 (vacío = estable)")
set(WL_UPDATE_REPO "hernandezmarkel/wii-launcher" CACHE STRING "Repositorio GitHub (dueño/repo) de las Releases del launcher")
# Clave pública de firma de releases (P-256, X||Y en hex). La privada NUNCA está en el repo.
# Generada el 18/11/2026 con `wl_release keygen`; rotación en docs/updater/seguridad-y-recuperacion.md.
set(WL_UPDATE_PUBKEY "21087616d80cdb02bc0d82cdf71e4bdda9317d2c9531bf4b9f2dfbe6dd3e3a55222cee1b2266dddeaf1368bc3357a5d818c02dbde4925657aed177bf50557186" CACHE STRING "Clave pública anclada para verificar actualizaciones")
option(WL_UPDATER_TESTING "Build de pruebas: feed por http://127.0.0.1 y fallos simulados. Nunca en releases" OFF)
set(WL_VERSION_FULL "${PROJECT_VERSION}")
if(WL_VERSION_SUFFIX)
    set(WL_VERSION_FULL "${PROJECT_VERSION}-${WL_VERSION_SUFFIX}")
endif()
# Solo para el feed de staging (simular v1.0.0 -> v1.0.1 sin tocar project()). El release lo rechaza.
set(WL_VERSION_OVERRIDE "" CACHE STRING "Versión completa forzada (solo pruebas)")
if(WL_VERSION_OVERRIDE)
    set(WL_VERSION_FULL "${WL_VERSION_OVERRIDE}")
endif()
configure_file(updater/update_config.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/wl_update_config.h)
# Para los scripts de empaquetado y release (comprueban versión, modo de pruebas y clave).
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/version.txt "${WL_VERSION_FULL}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/updater-build.txt "testing=${WL_UPDATER_TESTING}\noverride=${WL_VERSION_OVERRIDE}\nrepo=${WL_UPDATE_REPO}\npubkey=${WL_UPDATE_PUBKEY}\n")
add_library(wl_updater STATIC
    updater/src/common.cpp
    updater/src/update_manifest.cpp
    updater/src/http_win.cpp
    updater/src/feed.cpp
    updater/src/apply.cpp
    updater/src/installers.cpp
    updater/src/legacy.cpp)
target_include_directories(wl_updater PUBLIC updater/include PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_link_libraries(wl_updater PUBLIC wl_core winhttp bcrypt ole32 uuid shell32)
target_compile_options(wl_updater PRIVATE -Wall -Wextra)
target_compile_definitions(wl_updater PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

add_executable(wl_release tools/wl_release.cpp)
target_link_libraries(wl_release PRIVATE wl_updater)
if(MINGW)
    target_link_options(wl_release PRIVATE -static -static-libgcc -static-libstdc++)
endif()

# ---- Mods (docs/mods/01-arquitectura.md). Subsistema aparte del updater: solo usa su SHA-256 y su HttpClient.
# zlib: en MSYS2 viene con gcc; con el MinGW de nuwen, exportar ZLIB_ROOT=<MinGW> (tools/entorno-mods.ps1).
set(ZLIB_USE_STATIC_LIBS ON)
find_package(ZLIB REQUIRED)
add_library(wl_mods STATIC
    mods/src/json.cpp
    mods/src/safe_path.cpp
    mods/src/zip.cpp
    mods/src/fst.cpp
    mods/src/xml.cpp
    mods/src/package.cpp
    mods/src/store.cpp
    mods/src/launch.cpp
    mods/src/reference.cpp
    mods/src/profile_catalog.cpp
    mods/src/provider.cpp
    mods/src/gamebanana.cpp
    mods/src/session.cpp
    mods/src/lobby_mods.cpp)
target_include_directories(wl_mods PUBLIC mods/include)
target_link_libraries(wl_mods PUBLIC wl_core wl_updater ZLIB::ZLIB)
target_compile_options(wl_mods PRIVATE -Wall -Wextra)
target_compile_definitions(wl_mods PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
add_executable(wlmods tools/wlmods.cpp)
target_link_libraries(wlmods PRIVATE wl_mods)
if(MINGW)
    target_link_options(wlmods PRIVATE -static -static-libgcc -static-libstdc++)
endif()

add_library(wl_account STATIC
    account/src/auth.cpp account/src/vault_win.cpp account/src/service.cpp
    account/src/save_win.cpp account/src/cloud.cpp account/src/queue_win.cpp account/src/location_win.cpp)
target_include_directories(wl_account PUBLIC account/include)
target_link_libraries(wl_account PUBLIC wl_mods crypt32)
target_compile_options(wl_account PRIVATE -Wall -Wextra)
target_compile_definitions(wl_account PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
# Proyecto de cuentas integrado en el launcher: solo la URL y la clave PUBLICABLE (sb_publishable_… o anon), que son
# públicas por diseño y van protegidas por RLS. Nunca una clave secreta ni service_role: Config::valid() las rechaza.
set(WL_SUPABASE_URL "" CACHE STRING "URL del proyecto Supabase de cuentas (https://<ref>.supabase.co)")
set(WL_SUPABASE_PUBLISHABLE_KEY "" CACHE STRING "Clave publicable del proyecto de cuentas")
if(WL_SUPABASE_PUBLISHABLE_KEY MATCHES "secret|service_role")
    message(FATAL_ERROR "WL_SUPABASE_PUBLISHABLE_KEY debe ser la clave publicable, nunca una secreta.")
endif()
if(WL_SUPABASE_URL AND WL_SUPABASE_PUBLISHABLE_KEY)
    target_compile_definitions(wl_account PRIVATE WL_SUPABASE_URL_BUILTIN="${WL_SUPABASE_URL}"
                                                  WL_SUPABASE_KEY_BUILTIN="${WL_SUPABASE_PUBLISHABLE_KEY}")
endif()

add_library(wl_pokemon STATIC pokemon/src/model.cpp pokemon/src/random.cpp pokemon/src/gen5.cpp pokemon/src/slots.cpp pokemon/src/toolchain.cpp pokemon/src/zx_import.cpp)
target_include_directories(wl_pokemon PUBLIC pokemon/include)
target_link_libraries(wl_pokemon PRIVATE wl_mods)
if(WIN32)
    target_link_libraries(wl_pokemon PRIVATE bcrypt)
endif()
target_compile_options(wl_pokemon PRIVATE -Wall -Wextra)

# Randomizador: núcleo compartido (NDS, NARC, textos, parches) y adaptadores por familia de juegos.
add_library(wl_pokemon_rand STATIC pokemon/random/src/nds.cpp pokemon/random/src/core.cpp pokemon/random/src/gen5.cpp pokemon/random/src/gen5_zx.cpp pokemon/random/src/trainer_moves.cpp pokemon/random/src/run_migration.cpp pokemon/random/src/expansion_delta.cpp pokemon/random/src/run_recipe.cpp pokemon/random/src/expansion_package.cpp pokemon/random/src/gen5_code.cpp pokemon/random/src/catalog.cpp pokemon/random/src/expansion.cpp pokemon/random/src/boundless.cpp pokemon/random/src/boundless_install.cpp pokemon/random/src/wonder_trade.cpp)
target_sources(wl_pokemon_rand PRIVATE pokemon/random/src/boundless_anim.cpp)
target_include_directories(wl_pokemon_rand PUBLIC pokemon/random/include)
target_link_libraries(wl_pokemon_rand PUBLIC wl_pokemon PRIVATE wl_mods)
if(WIN32)
    target_link_libraries(wl_pokemon_rand PRIVATE bcrypt)
endif()
target_compile_options(wl_pokemon_rand PRIVATE -Wall -Wextra)
add_executable(wl_pokemon_rand_tool tools/wl_pokemon_rand.cpp)
target_link_libraries(wl_pokemon_rand_tool PRIVATE wl_pokemon_rand wl_mods wl_updater)
set_target_properties(wl_pokemon_rand_tool PROPERTIES OUTPUT_NAME wl_pokemon_rand)
# Editor de partidas (PKHeX integrado): implementación nativa propia, sin código de PKHeX.
add_library(wl_pokemon_savedit STATIC pokemon/savedit/src/sav5.cpp pokemon/savedit/src/pk5.cpp pokemon/savedit/src/catalog.cpp pokemon/savedit/src/editor.cpp)
target_include_directories(wl_pokemon_savedit PUBLIC pokemon/savedit/include)
target_link_libraries(wl_pokemon_savedit PUBLIC wl_pokemon_rand PRIVATE bcrypt ntdll)
target_compile_options(wl_pokemon_savedit PRIVATE -Wall -Wextra)
target_compile_definitions(wl_pokemon_savedit PRIVATE UNICODE _UNICODE NOMINMAX)
add_executable(wl_pokemon_savedit_tool tools/wl_pokemon_savedit.cpp)
target_link_libraries(wl_pokemon_savedit_tool PRIVATE wl_pokemon_savedit)
set_target_properties(wl_pokemon_savedit_tool PROPERTIES OUTPUT_NAME wl_pokemon_savedit)
if(MINGW)
    target_link_options(wl_pokemon_savedit_tool PRIVATE -static -static-libgcc -static-libstdc++)
endif()
# Partidas de Pokémon en la nube de la cuenta (docs/account-sync/POKEMON_NUBE.md).
add_library(wl_pokemon_cloud STATIC pokemon/cloud/src/cloud_bundle.cpp pokemon/cloud/src/cloud_sync.cpp)
target_include_directories(wl_pokemon_cloud PUBLIC pokemon/cloud/include)
target_link_libraries(wl_pokemon_cloud PUBLIC wl_account wl_pokemon wl_pokemon_rand wl_pokemon_savedit ZLIB::ZLIB)
target_compile_options(wl_pokemon_cloud PRIVATE -Wall -Wextra)
target_compile_definitions(wl_pokemon_cloud PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
add_executable(wl_pokemon_rand_tests tests/pokemon_rand_tests.cpp)
target_link_libraries(wl_pokemon_rand_tests PRIVATE wl_pokemon_rand)

option(WL_POKEMON_DEV "Habilitar fixtures locales del módulo Pokémon. Solo para QA" OFF)

enable_testing()
add_executable(wl_pokemon_tests tests/pokemon_tests.cpp pokemon/dev/mock.cpp)
target_include_directories(wl_pokemon_tests PRIVATE pokemon/dev)
target_link_libraries(wl_pokemon_tests PRIVATE wl_pokemon)
add_test(NAME wl_pokemon_tests COMMAND wl_pokemon_tests)
add_executable(fake_gen5 tests/fake_gen5.cpp)
if(WIN32)
    target_link_libraries(fake_gen5 PRIVATE shell32)
endif()
add_executable(wl_pokemon_gen5_tests tests/pokemon_gen5_tests.cpp)
target_link_libraries(wl_pokemon_gen5_tests PRIVATE wl_pokemon)
add_test(NAME wl_pokemon_rand_tests COMMAND wl_pokemon_rand_tests)
add_executable(wl_pokemon_boundless_anim_tests tests/pokemon_boundless_anim_tests.cpp)
target_link_libraries(wl_pokemon_boundless_anim_tests PRIVATE wl_pokemon_rand)
add_test(NAME wl_pokemon_boundless_anim_tests COMMAND wl_pokemon_boundless_anim_tests)
add_test(NAME wl_pokemon_gen5_tests COMMAND wl_pokemon_gen5_tests $<TARGET_FILE:fake_gen5>)
add_executable(fake_toolchain tests/fake_toolchain.cpp)
add_executable(wl_pokemon_toolchain_tests tests/pokemon_toolchain_tests.cpp)
target_link_libraries(wl_pokemon_toolchain_tests PRIVATE wl_pokemon)
add_test(NAME wl_pokemon_toolchain_tests COMMAND wl_pokemon_toolchain_tests $<TARGET_FILE:fake_toolchain>)
add_executable(wl_pokemon_toolchain_tool tools/wl_pokemon_toolchain.cpp)
target_link_libraries(wl_pokemon_toolchain_tool PRIVATE wl_pokemon wl_updater)
set_target_properties(wl_pokemon_toolchain_tool PROPERTIES OUTPUT_NAME wl_pokemon_toolchain)
add_executable(wl_account_tests tests/account_tests.cpp)
target_link_libraries(wl_account_tests PRIVATE wl_account)
add_test(NAME wl_account_tests COMMAND wl_account_tests)
add_executable(wl_pokemon_cloud_tests tests/pokemon_cloud_tests.cpp)
target_link_libraries(wl_pokemon_cloud_tests PRIVATE wl_pokemon_cloud)
add_test(NAME wl_pokemon_cloud_tests COMMAND wl_pokemon_cloud_tests)
add_executable(wl_tests tests/tests.cpp tests/updater_tests.cpp tests/mods_tests.cpp app/mods_service.cpp)
target_include_directories(wl_tests PRIVATE app)
target_link_libraries(wl_tests PRIVATE wl_core wl_updater wl_mods)
add_test(NAME wl_tests COMMAND wl_tests WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

# ---- Interfaz (opcional: -DWL_BUILD_APP=OFF compila solo el núcleo y los tests)
option(WL_BUILD_APP "Compilar la interfaz SDL3 + Dear ImGui" ON)
if(WL_BUILD_APP)
    include(FetchContent)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    set(SDL_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
    foreach(WL_SDL_OFF SDL_AUDIO SDL_CAMERA SDL_HAPTIC SDL_SENSOR SDL_POWER SDL_TRAY SDL_GPU SDL_RENDER_GPU SDL_VULKAN SDL_RENDER_VULKAN SDL_RENDER_D3D12)
        set(${WL_SDL_OFF} OFF CACHE BOOL "" FORCE)
    endforeach()
    # Misma versión y hash que los launchers actuales. Para no descargar: -DFETCHCONTENT_SOURCE_DIR_SDL3=<carpeta>
    FetchContent_Declare(sdl3
        URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.16/SDL3-3.4.16.tar.gz
        URL_HASH SHA256=7322236cd12090c3eb40b9728be4d49c76f66ad17d04369584d4ecad5cf77c68
        DOWNLOAD_EXTRACT_TIMESTAMP ON)
    FetchContent_MakeAvailable(sdl3)

    set(IMGUI third_party/imgui)  # Dear ImGui 1.92.9b (MIT), copiado de la misma versión que usan los launchers
    add_library(wl_imgui STATIC ${IMGUI}/imgui.cpp ${IMGUI}/imgui_draw.cpp ${IMGUI}/imgui_tables.cpp ${IMGUI}/imgui_widgets.cpp
        ${IMGUI}/backends/imgui_impl_sdl3.cpp ${IMGUI}/backends/imgui_impl_sdlrenderer3.cpp)
    target_include_directories(wl_imgui PUBLIC ${IMGUI} ${IMGUI}/backends)
    target_compile_definitions(wl_imgui PUBLIC IMGUI_DEFINE_MATH_OPERATORS IMGUI_DISABLE_OBSOLETE_FUNCTIONS IMGUI_DISABLE_DEMO_WINDOWS IMGUI_DISABLE_DEBUG_TOOLS)
    target_link_libraries(wl_imgui PUBLIC SDL3::SDL3-static)

    add_executable(wii_launcher WIN32 app/main.cpp app/ui_species.cpp app/prefs.cpp app/update_service.cpp app/mods_service.cpp app/pokemon_ui.cpp app/pokemon_library.cpp app/pokemon_random.cpp app/pokemon_dual.cpp app/pokemon_profile.cpp app/pokemon_randomizer.cpp app/pokemon_boundless.cpp app/pokemon_toolchain.cpp app/pokemon_expansion.cpp app/pokemon_pkhex.cpp app/pokemon_cloud.cpp app/ui_assets.cpp)
    # Manifiesto de identidades de Boundless incrustado en el ejecutable (solo índices y hashes).
    set(BOUNDLESS_SPRITES "${CMAKE_CURRENT_SOURCE_DIR}/pokemon/random/data/boundless-v104-identidades.jsonl")
    set(BOUNDLESS_ITEMS "${CMAKE_CURRENT_SOURCE_DIR}/pokemon/random/data/boundless-v104-iconos.jsonl")
    target_compile_definitions(wii_launcher PRIVATE WL_BOUNDLESS_MANIFEST="${BOUNDLESS_SPRITES}" WL_BOUNDLESS_ITEMS="${BOUNDLESS_ITEMS}")
    set_property(SOURCE app/pokemon_boundless.cpp APPEND PROPERTY OBJECT_DEPENDS "${BOUNDLESS_SPRITES}" "${BOUNDLESS_ITEMS}")
target_link_libraries(wii_launcher PRIVATE wl_core wl_updater wl_mods wl_imgui wl_account wl_pokemon wl_pokemon_rand wl_pokemon_savedit wl_pokemon_cloud winmm)
    if(WL_POKEMON_DEV)
        target_sources(wii_launcher PRIVATE pokemon/dev/mock.cpp)
        target_include_directories(wii_launcher PRIVATE pokemon/dev)
        target_compile_definitions(wii_launcher PRIVATE WL_POKEMON_DEV)
    endif()
    target_compile_options(wii_launcher PRIVATE -Wall -Wextra)
    # Erronka Ports: un solo ejecutable para el usuario (docs/pokemon/bw2/ARQUITECTURA_ERRONKA_PORTS.md).
    set_target_properties(wii_launcher PROPERTIES OUTPUT_NAME "erronka-ports")

    # Runtime Gen5 Recomp enlazado: libgen5.a de `cargo rustc --release --lib --crate-type staticlib` en gen5-recomp
    # (tools/compilar-gen5-embebido.ps1). El juego corre como `erronka-ports.exe --runtime gen5 ...` en otro proceso.
    set(WL_GEN5_STATICLIB "" CACHE FILEPATH "libgen5.a de gen5-recomp; vacío = sin Gen5 enlazado (solo WL_GEN5_EXE)")
    set(WL_GEN5_WINDOWS_LIBDIR "" CACHE PATH "Carpeta con libwindows.0.52.0.a (crate windows_x86_64_gnu del registro de Cargo)")
    set(WL_GEN5_DESCRIPTION "sin enlazar" CACHE STRING "Versión y capacidad de Gen5 para los metadatos de Windows")
    if(WL_GEN5_STATICLIB)
        if(NOT WL_GEN5_WINDOWS_LIBDIR)
            file(GLOB WL_GEN5_WINDOWS_CANDIDATES "$ENV{CARGO_HOME}/registry/src/*/windows_x86_64_gnu-0.52.*/lib")
            list(GET WL_GEN5_WINDOWS_CANDIDATES 0 WL_GEN5_WINDOWS_LIBDIR)
        endif()
        target_link_directories(wii_launcher PRIVATE "${WL_GEN5_WINDOWS_LIBDIR}")
        # Lista de `--print native-static-libs` de gen5 (wgpu, cpal, gilrs, winit).
        target_link_libraries(wii_launcher PRIVATE "${WL_GEN5_STATICLIB}" opengl32 windows.0.52.0 kernel32 ntdll userenv ws2_32 dbghelp synchronization)
        target_compile_definitions(wii_launcher PRIVATE WL_EMBED_GEN5)
        set_property(TARGET wii_launcher APPEND PROPERTY LINK_DEPENDS "${WL_GEN5_STATICLIB}")
    endif()
    enable_language(RC)
    configure_file(app/erronka-ports.rc.in ${CMAKE_CURRENT_BINARY_DIR}/generated/erronka-ports.rc @ONLY)
    target_sources(wii_launcher PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated/erronka-ports.rc)
    # Recursos gráficos del diseño (app/assets/*.png) incrustados como RCDATA con el nombre del archivo sin extensión.
    file(GLOB WL_UI_ASSETS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/app/assets/*.png)
    set(WL_ASSETS_RC "")
    foreach(asset IN LISTS WL_UI_ASSETS)
        get_filename_component(asset_name "${asset}" NAME_WE)
        string(APPEND WL_ASSETS_RC "${asset_name} RCDATA \"${asset}\"\n")
    endforeach()
    file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/assets.rc CONTENT "${WL_ASSETS_RC}")
    target_sources(wii_launcher PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated/assets.rc)
    set_property(TARGET wii_launcher APPEND PROPERTY LINK_DEPENDS ${WL_UI_ASSETS})
    if(MINGW)
        target_link_options(wii_launcher PRIVATE -static -static-libgcc -static-libstdc++)
    endif()

    # Fuente Inter (OFL). -DWL_INTER_DIR=<carpeta con Inter-Regular.ttf e Inter-SemiBold.ttf>
    set(WL_INTER_DIR "" CACHE PATH "Carpeta con las TTF de Inter")
    if(WL_INTER_DIR)
        add_custom_command(TARGET wii_launcher POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:wii_launcher>/fonts
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${WL_INTER_DIR}/Inter-Regular.ttf ${WL_INTER_DIR}/Inter-SemiBold.ttf $<TARGET_FILE_DIR:wii_launcher>/fonts/)
    endif()
endif()
