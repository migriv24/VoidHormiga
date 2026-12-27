cmake_minimum_required(VERSION 3.20)
# THE VERSION IS DECLARED HERE AND IN `void.json`, AND `mago doctor` CHECKS
# THAT THEY AGREE. Void Core shipped 0.2.14 with a manifest still reading
# 0.2.12 and nothing noticed, because nothing read the two against each other;
# every verdict about a project is arithmetic over that number, so a stale one
# does not produce a missing answer, it produces a confident wrong one. It is
# also what the running binary reports to the update client, which is the other
# reason it cannot be a literal typed into a third place.
project(voidhormiga VERSION 0.9.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ── THE STATIC RUNTIME FLAGS, IN ONE PLACE (2026-09-10) ─────────────────────
#
# `-static-libstdc++ -static-libgcc` has been in this file since 2026-07-19 and
# had spread to nine call sites, which is eight places to forget. **clang
# rejects `-static-libgcc` outright**, so every one of those sites failed the
# first macOS build — and fixing them one at a time meant finding them one at a
# time, which is how `hormiga_civic_smoke` survived the first pass and failed
# the second.
#
# The flags are a GNU/MinGW concern to begin with: they exist because a stale
# runtime on PATH gives 0xc0000139 with no message, and because Void Mago found
# `libwinpthread-1.dll` in the PE import directory of both binaries. Neither is
# a thing on macOS, where the platform ships its libc++.
set(HORMIGA_STATIC_RUNTIME "")
if(NOT MSVC AND NOT APPLE)
  set(HORMIGA_STATIC_RUNTIME -static-libstdc++ -static-libgcc)
endif()

# Void Maiz (which itself locates Void Core via its VOIDCORE_ROOT).
#
# ── X11 ONLY ON LINUX, AND IT IS NOT A PREFERENCE (2026-09-10) ──────────────
#
# GLFW 3.4 builds an X11 AND a Wayland backend by default, and the Wayland one
# generates client headers from protocol XML in `vendor/glfw/deps/wayland/`.
# **That directory is not in Void Maiz's vendored drop** — not on GitHub and not
# in the local checkout — so a Linux configure succeeds and the build then stops
# with `No rule to make target '…/deps/wayland/xdg-shell.xml'`. Found on the
# first Linux build anybody has ever run (our release workflow, 2026-09-10),
# which is the whole argument for running one.
#
# Turning the backend off is the right fix here rather than a workaround: an X11
# build runs on a Wayland desktop through XWayland, so nothing is lost that a
# person would notice, and the alternative is vendoring files into somebody
# else's repository, which ground rule 4 forbids. A cache variable set by the
# superproject before `add_subdirectory` is the ordinary CMake way to say this
# and touches nothing upstream.
#
# Reported to Void Maiz; if they complete the drop this can go.
if(UNIX AND NOT APPLE)
  set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "Void Maiz's GLFW drop has no Wayland protocol XML" FORCE)
  set(GLFW_BUILD_X11 ON CACHE BOOL "" FORCE)
endif()
set(VOIDMAIZ_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../VoidMaiz" CACHE PATH
    "Path to the Void Maiz repo")
add_subdirectory("${VOIDMAIZ_ROOT}" voidmaiz)

# ── VOID RANCHO — where the database lives (2026-11-02) ─────────────────────
#
# The store Hormiga built on 2026-10-27 (okf/concepts/platform/store.md) became
# the family's database library, Void Rancho (../VoidRancho), on 2026-10-30:
# the same API under `rancho::`, its tests ported, and more (queries by tag
# expression, typed ranges, NAS-safe opening, the matrix view). Hormiga uses it
# and keeps no copy. Its Leiden is Void Maiz's (voidmaiz_graph), its Core the
# one Void Maiz already defines, and its SQLite is the program's only SQLite
# (below). Rancho is public (github.com/migriv24/VoidRancho, 2026-11-02), so it
# is REQUIRED: a checkout without it is told to clone it, rather than building
# a Hormiga with a different SQLite and no store.
set(VOIDRANCHO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../VoidRancho" CACHE PATH "Path to the Void Rancho repo")
if(NOT TARGET voidrancho AND EXISTS "${VOIDRANCHO_ROOT}/CMakeLists.txt")
  add_subdirectory("${VOIDRANCHO_ROOT}" voidrancho)
endif()
if(TARGET voidrancho)
  message(STATUS "Void Rancho found: the store is Rancho's")
else()
  message(FATAL_ERROR "Void Rancho not found at ${VOIDRANCHO_ROOT}. Clone it beside this checkout: "
    "git clone https://github.com/migriv24/VoidRancho.git ../VoidRancho  (or set VOIDRANCHO_ROOT)")
endif()

# ── VOID PALABRA — the merge (Q40, answered by the author 2026-08-27) ───────
#
# okf/concepts/platform/collaboration.md §2. We adopt the MERGE and not (yet)
# the save path: `enrich` / `join` / `conflicts` / `flatten` / `version_name`,
# behind one thin adapter in src/sync/. A join over bare Core state is
# impossible — two peers holding {a} and {} cannot tell "never had it" from
# "removed it" — which is why this is a library and not fifty lines here.
#
# AS A TARGET, NOT A COPIED SOURCE LIST (2026-09-19). This block used to
# compile Palabra's sources by hand, because their CMakeLists registered tests
# unguarded and, as a subdirectory, ran them against OUR source root. Two things
# ended that. Palabra now guards its tests behind `VOIDPALABRA_TOP_LEVEL`, so a
# consumer gets the library and none of the suite. And Void Maiz's networking
# module embeds Palabra as a target itself, so a copied list would put a SECOND
# `voidpalabra` in the same build -- which is the configure error that found
# this.
#
# The copied list also had the failure it was always going to have: Palabra
# added `src/crdt/validate.cpp`, nobody updated the list, and the 0.1.3 release
# build broke on a missing file.
#
# So: if Void Maiz already brought Palabra in, use that target; otherwise bring
# it in ourselves. Their cJSON stays off either way -- Void Maiz's copy is
# already in every one of our links, and their public header only
# forward-declares the type ("a consumer that already vendors cJSON should link
# its own copy and drop ours").
set(VOIDPALABRA_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../VoidPalabra" CACHE PATH
    "Path to the Void Palabra repo")
if(NOT TARGET voidpalabra)
  set(VOIDPALABRA_VENDOR_CJSON OFF CACHE BOOL "" FORCE)
  add_subdirectory("${VOIDPALABRA_ROOT}" voidpalabra)
endif()
# cJSON's header comes from Void Maiz's vendor/ (the one copy in the binary).
target_include_directories(voidpalabra PUBLIC ${VOIDMAIZ_ROOT}/vendor)
# Their tree, their warnings: we do not police a sibling's source, and turning
# -Wall -Wextra on someone else's code produces noise we cannot act on without
# breaking ground rule 4.
# mldsa-native v2.0.0 (vendor/mldsa-native, Apache-2.0 OR ISC OR MIT): the
# post-quantum signature, ML-DSA-65, the author's Q191 (2026-12-09: "yeah that
# should be fine"), never liboqs. Portable C, its randomness and wiping from
# libsodium, its symbols prefixed hz_mldsa65_ (src/sync/mldsa_config.h).
# sync/sign.cpp pairs it with Ed25519; both halves must verify.
add_library(hormiga_mldsa STATIC vendor/mldsa-native/mldsa/mldsa_native.c)
target_include_directories(hormiga_mldsa PUBLIC vendor/mldsa-native/mldsa src/sync)
target_compile_definitions(hormiga_mldsa PUBLIC MLD_CONFIG_FILE="mldsa_config.h")
target_link_libraries(hormiga_mldsa PUBLIC sodium)

add_library(hormiga_sync STATIC src/sync/merge.cpp src/sync/peer.cpp src/sync/handshake.cpp src/sync/replica.cpp
  src/sync/plaza_token.cpp src/sync/sign.cpp src/sync/pin_words.cpp)
target_include_directories(hormiga_sync PUBLIC src PRIVATE ${VOIDMAIZ_ROOT}/vendor)
target_link_libraries(hormiga_sync PUBLIC voidpalabra sodium hormiga_mldsa)
# the beacon goes out on every LAN interface, and Void Maiz knows which they are
target_link_libraries(hormiga_sync PRIVATE voidmaiz_lan)

# ── STAGE C: Void Maiz's networking module (2026-09-19) ──────────────────────
# `voidmaiz_net` is the ONLY target that links Void Palabra's session, and Void
# Maiz builds it only when ../VoidPalabra is checked out. An application that
# never networks links none of it -- which is the shape the author asked for, so
# we consume it the same way: if it is there we use it, and if it is not, the
# 0.1.4 whole-document sync still compiles and runs.
if(TARGET voidmaiz_net)
  message(STATUS "Void Maiz networking (voidmaiz_net) found: stage C is in")
else()
  message(WARNING "voidmaiz_net not built (is ../VoidPalabra/include/voidpalabra/sync.hpp there?) -- members sync the 0.1.4 way")
endif()
if(WIN32)
  target_link_libraries(hormiga_sync PUBLIC ws2_32 iphlpapi) # the LAN beacon + stream; the gateways
endif()
if(NOT MSVC)
  target_compile_options(hormiga_sync PRIVATE -Wall -Wextra)
endif()

# Vendored SQLite (public domain — vendor/sqlite/LICENSE.md): the default
# Data holiday, compiled as one C file into a static lib. ONE SQLite per
# program: with Void Rancho beside us, its build of the same amalgamation and
# the same options is ours too, so two static copies never meet at the link.
if(TARGET rancho_sqlite3)
  add_library(sqlite3 ALIAS rancho_sqlite3)
else()
  add_library(sqlite3 STATIC vendor/sqlite/sqlite3.c)
  target_include_directories(sqlite3 PUBLIC vendor/sqlite)
  target_compile_definitions(sqlite3 PRIVATE
    SQLITE_OMIT_LOAD_EXTENSION # no runtime extension loading (and no libdl)
    SQLITE_DQS=0               # reject double-quoted string literals (hygiene)
  )
endif()

# Vendored libsodium (ISC, vendor/libsodium/README.md): the one crypto
# dependency, BUILT FROM ITS SOURCE ON EVERY PLATFORM since 2026-12-08 (Q67).
#
# Until then vendor/ held a prebuilt Windows .a (and one per Android ABI), and
# Linux used the system's libsodium: 1.0.18 on Ubuntu 22.04. A vendored binary
# was "a dependency on one toolchain wearing a vendor's clothes" (the comment
# that stood here since 2026-09-10 said so, and said the real fix was the
# source). The fix came due with post-quantum: libsodium 1.0.22 is the first
# with crypto_kem_* (X-Wing, ML-KEM-768), and the desktop, a station and a
# phone must all have the same one. vendor/libsodium/CMakeLists.txt is
# libsodium's own build.zig translated, and the signed tarball it came from is
# recorded in the README.
if(NOT TARGET sodium)
  add_subdirectory(vendor/libsodium)
endif()

# Hormiga's DOMAIN Allomone (src/domain/hormiga_allomone.hpp): the small library the
# Void Maiz host protocol asks every adopter to supply — subjects, properties +
# merge laws, domain predicates, the glyphs our storage and upstream's commands
# name. UI-free and view-free on purpose: it links `voidmaiz_allomone` only, so
# the whole derivation is provable headless (tests/allomone_smoke.cpp).
# THE .miga v4 BUNDLE (src/store/bundle.*): the store, packed with its pictures.
# The store itself is Void Rancho's (above); the bundle format is Hormiga's.
if(TARGET voidrancho)
  add_library(hormiga_bundle STATIC src/store/bundle.cpp)
  target_include_directories(hormiga_bundle PUBLIC src)
  target_link_libraries(hormiga_bundle PUBLIC voidrancho voidmaiz)
  if(NOT MSVC)
    target_compile_options(hormiga_bundle PRIVATE -Wall -Wextra)
  endif()
endif()

add_library(hormiga_allomone STATIC src/domain/hormiga_allomone.cpp)
target_include_directories(hormiga_allomone PUBLIC src)
target_link_libraries(hormiga_allomone PUBLIC voidmaiz_allomone)
if(NOT MSVC)
  target_compile_options(hormiga_allomone PRIVATE -Wall -Wextra)
endif()

# The app: platform-free app.cpp + the GLFW desktop shell.
# ── WEB ASSETS: real files, embedded at build time ──────────────────────────
#
# `style.css` and `app.js` used to be 816 lines of CSS and JavaScript inside C++
# raw-string literals — no highlighting, no linter, no formatter, and escaping
# hazards in two languages that need tools to get right. They are now real files
# under `src/render/web/`, generated into headers here.
#
# THE BINARY IS EXACTLY AS SELF-CONTAINED AS BEFORE. Nothing is read at runtime
# and nothing is fetched from a network; the generated header is compiled in.
# The only thing that changed is which program can understand the source.
set(HORMIGA_GEN ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${HORMIGA_GEN})
find_package(Python3 COMPONENTS Interpreter QUIET)
if(NOT Python3_Interpreter_FOUND)
  message(FATAL_ERROR "Python 3 is required to embed src/render/web assets")
endif()
function(hormiga_embed_asset SRC OUT SYMBOL)
  add_custom_command(
    OUTPUT ${HORMIGA_GEN}/${OUT}
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_asset.py
            ${CMAKE_CURRENT_SOURCE_DIR}/${SRC} ${HORMIGA_GEN}/${OUT} ${SYMBOL}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${SRC}
            ${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_asset.py
    COMMENT "Embedding ${SRC}"
    VERBATIM)
endfunction()
hormiga_embed_asset(src/render/web/style.css site_css_data.hpp kSiteCssStatic)
hormiga_embed_asset(src/render/web/app.js    site_js_data.hpp  kSiteJs)
add_custom_target(hormiga_web_assets
  DEPENDS ${HORMIGA_GEN}/site_css_data.hpp ${HORMIGA_GEN}/site_js_data.hpp)

# app.cpp is the SHELL (lifecycle, host seams, projection, persistence, frame);
# each section is its own translation unit (Q30a, 2026-08-17 — src/app/app_internal.hpp
# explains the boundary). They share one HormigaApp struct declared in app.hpp:
# the split is of TEXT, not of design.
#
# `src/publish/publish.cpp src/publish/cloudflare.cpp src/publish/aws.cpp src/publish/push.cpp src/publish/panel.cpp` IS IN BOTH TARGETS ON PURPOSE, and the bug it fixes is the
# reason to keep it that way: `deploy_site` used to live in `headless_main.cpp`,
# which only the CLI compiles, so the desktop application could not publish a
# website at all — not "had no button", had no code. The person who owns the
# site had to ask an agent to run a command. Founding commitment 1 says the GUI,
# the command bar and an agent are three callers of ONE set of verbs; a verb
# that reaches one of them is a broken surface.
# ── ONE SOURCE LIST FOR EVERY FRONT-END (2026-09-24) ────────────────────────
#
# The desktop, the CLI and (since 2026-09-24) the Android library compile the
# same application. They used to carry three copies of this list, and a copied
# list is how the 0.1.3 release broke (Palabra's, above: a file added, a copy
# not updated). So it is written once; each target adds only its entry point.
# WHERE THIS PROJECT TAKES ISSUES (2026-10-23), from void.json's `repository`,
# so the report (CLI, desktop, phone) points wherever the manifest says the project
# lives rather than wherever it was compiled. okf/concepts/contributing/.
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/void.json HORMIGA_MANIFEST_JSON)
string(JSON HORMIGA_REPOSITORY GET "${HORMIGA_MANIFEST_JSON}" repository)
# ── Void Buzz's locate (2026-12-20): where people are, relative to me ────────
# The open plaza places who is around from Bluetooth strengths through Void
# Buzz's engine (voidbuzz/locate.hpp). OPTIONAL, like Void Palabra: CI clones
# it as ../VoidBuzz, a working copy may call it "../Void Buzz"; without it the
# plaza places each person at the distance its own reading says.
if(NOT VOIDBUZZ_ROOT)
  foreach(cand "${CMAKE_CURRENT_SOURCE_DIR}/../VoidBuzz" "${CMAKE_CURRENT_SOURCE_DIR}/../Void Buzz")
    if(NOT VOIDBUZZ_ROOT AND EXISTS "${cand}/locate/CMakeLists.txt")
      set(VOIDBUZZ_ROOT "${cand}")
    endif()
  endforeach()
endif()
if(VOIDBUZZ_ROOT AND NOT TARGET voidbuzz_locate)
  add_subdirectory("${VOIDBUZZ_ROOT}/locate" voidbuzz_locate)
endif()
function(hormiga_link_locate tgt)
  if(TARGET voidbuzz_locate)
    target_link_libraries(${tgt} PRIVATE voidbuzz_locate)
    target_compile_definitions(${tgt} PRIVATE HORMIGA_HAVE_LOCATE=1)
  endif()
endfunction()

set(HORMIGA_APP_SOURCES src/app/app.cpp src/app/app_shared.cpp src/app/paths.cpp
  src/app/plaza_live.cpp
  src/ui/data.cpp src/ui/notes_tab.cpp src/ui/pagina_tab.cpp src/ui/pagina_site.cpp src/ui/documents.cpp src/render/site.cpp
    src/render/index.cpp src/render/email.cpp
    src/render/web_common.cpp src/render/web_directory.cpp src/render/web_events.cpp
    src/render/web_gallery.cpp src/render/web_extra.cpp src/render/web_layers.cpp vendor/icons/lucide_icons.cpp
  src/render/theme.cpp src/render/assets.cpp src/ui/allomone.cpp
  src/ui/builder.cpp src/ui/antfarm.cpp src/ui/map.cpp src/ui/map_panels.cpp src/ui/map_shapes.cpp src/ui/map_draft.cpp src/ui/map_image.cpp src/app/shell_app.cpp src/app/working_copy.cpp src/ui/screens.cpp src/platform/device_link.cpp src/ui/inspector.cpp src/ui/calendar.cpp src/ui/calendar_panels.cpp
  src/ui/calendar_export.cpp src/ui/calendar_toolbar.cpp src/ui/builder_ext.cpp src/ui/builder_motion.cpp
  src/ui/tags.cpp src/ui/store_strip.cpp src/ui/connections.cpp src/domain/connections.cpp src/ui/niche_tools.cpp vendor/qrcodegen/qrcodegen.cpp
  src/ui/style.cpp src/ui/settings.cpp src/ui/widgets.cpp src/ui/many_selected.cpp src/ui/updates.cpp
  src/app/database.cpp src/app/notes_app.cpp src/app/tasks_app.cpp src/app/working_store.cpp src/app/store_check.cpp src/app/verbs.cpp src/app/sync_ops.cpp src/app/folder_sync.cpp src/render/map_png.cpp
  src/app/translate.cpp src/app/busy.cpp src/app/save_writer.cpp src/app/reliability_log.cpp src/domain/reliability.cpp src/report/report.cpp src/update/update.cpp src/update/cli.cpp
  src/app/plaza_device.cpp src/app/plaza_search.cpp src/server/station.cpp src/server/station_cli.cpp src/server/station_windows.cpp src/server/doctor.cpp src/server/device_probe.cpp src/server/transit.cpp
  src/publish/publish.cpp src/publish/cloudflare.cpp src/publish/aws.cpp src/publish/push.cpp src/publish/panel.cpp
  src/publish/github.cpp
  src/platform/storage.cpp src/platform/vault.cpp src/platform/backup.cpp
  src/platform/miga.cpp src/platform/preview_server.cpp
  src/platform/profile.cpp src/platform/device_paths.cpp src/platform/app_settings.cpp src/app/lan_wire.cpp src/app/lan_share.cpp
  src/app/lan_threads.cpp src/app/lan_presence.cpp src/app/lan_cli.cpp src/app/lan_sync.cpp
  src/app/lan_net.cpp src/app/lan_radio.cpp src/sync/rns_tcp.cpp src/sync/meter.cpp src/sync/ingress.cpp
  src/ui/share.cpp src/ui/profile_window.cpp src/ui/console.cpp
  src/ui/databases.cpp
  src/phone/phone.cpp src/phone/nav.cpp src/phone/phone_data.cpp src/phone/phone_more.cpp src/phone/phone_notes.cpp src/phone/phone_tasks.cpp
  src/phone/calapp.cpp src/phone/calapp_views.cpp src/phone/calapp_edit.cpp src/phone/calapp_add.cpp
  src/phone/phone_plaza.cpp src/phone/phone_square.cpp src/phone/calapp_layers.cpp src/phone/calapp_tasks.cpp src/phone/calapp_tags.cpp src/ui/calendar_index.cpp
  src/desk/deskcal.cpp src/desk/deskcal_views.cpp src/desk/deskcal_tasks.cpp src/desk/deskpagina.cpp src/desk/deskmaps.cpp src/phone/phone_pagina.cpp
  src/phone/phone_migos.cpp src/phone/phone_migas.cpp src/phone/phone_folders.cpp src/phone/phone_farm.cpp src/phone/phone_map.cpp
  src/phone/phone_map_sheet.cpp src/phone/phone_map_ground.cpp src/ui/kinds.cpp
  src/antfarm/farm_kinds.cpp src/antfarm/farm_graph.cpp src/antfarm/farm_eval.cpp
  src/antfarm/farm_face.cpp src/antfarm/farm_verbs.cpp
  src/app/farm_host.cpp src/app/farm_app.cpp src/app/farm_effects.cpp src/ui/farm.cpp)

# ── ANDROID: the same application as a NativeActivity library (2026-09-24) ──
# android/hormiga_android.cmake builds libvoidhormiga.so from HORMIGA_APP_SOURCES
# and the Android shell; android/build_apk.ps1 packages it. Everything below
# this point (the desktop and CLI executables, Void Core's DLL staging, the
# tests) is desktop-only, so an Android configure stops here.
if(ANDROID)
  include(android/hormiga_android.cmake)
  return()
endif()

add_executable(voidhormiga ${HORMIGA_APP_SOURCES} src/main/desktop.cpp src/main/phone_harness.cpp)
# Void Core's C ABI header, for the SPEC 6.1 command codec exported in 0.2.7
# (vc_arg_quote / vc_argv_split_json / vc_transcript_split_json). The library
# itself already arrives transitively through Void Maiz; only the header is new.
# We call these rather than reimplementing 6.1, which is the entire point of
# their shipping it as code -- five implementations of that section have been
# wrong, including ours and including the reference core's own script reader.
target_include_directories(voidhormiga PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../VoidCore/core/include)
# The running binary reports its own version to the update client, and it comes
# from `project(... VERSION)` at the top of this file -- which `mago doctor`
# checks against `void.json`. Three places that must agree, reduced to one that
# is read and one that is checked.
# ── WHICH COMPUTER THIS BINARY IS FOR (2026-09-08) ──────────────────────────
#
# `HORMIGA_PLATFORM` is the key the update client looks itself up under in
# `void-updates.json`: the feed's `artifacts` object is keyed by exactly these
# strings, Mago writes those keys from `void.json`'s `platforms` array, and a
# release with no entry for our key is reported as "there is a newer version and
# it has no build for your computer" rather than offered.
#
# It was previously left undefined and `update.cpp` fell back to a `_WIN32`
# test that produced "windows-x64" or the literal "unknown". On Windows that was right by accident. Anywhere
# else it was a binary that would ask a feed for a platform no feed will ever
# describe -- and would say "up to date" forever, because a release whose
# artifacts it cannot match still parses fine.
#
# THESE STRINGS MUST STAY IN STEP WITH `void.json`'s `platforms` ARRAY, which
# today lists `windows-x64` alone. Defining the other two here does not make a
# Linux or macOS build exist; it makes one that is attempted say something true
# about itself instead of "unknown". See okf/concepts/platform/distribution.md.
if(WIN32)
  set(HORMIGA_PLATFORM_TAG "windows-x64")
elseif(APPLE)
  # PER-ARCH, not `macos-universal`. Void Core's manifest says `macos-universal`
  # and we followed it until 2026-09-09, when the release workflow made the
  # difference matter: a runner produces a binary for ONE architecture, and an
  # Apple Silicon build calling itself "universal" is a claim an Intel Mac would
  # believe and then fail to execute. The release publishes both, from a
  # `macos-14` leg and a `macos-13` leg, under the names below.
  if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
    set(HORMIGA_PLATFORM_TAG "macos-arm64")
  else()
    set(HORMIGA_PLATFORM_TAG "macos-x64")
  endif()
elseif(UNIX)
  set(HORMIGA_PLATFORM_TAG "linux-x64")
else()
  set(HORMIGA_PLATFORM_TAG "unknown")
endif()
target_compile_definitions(voidhormiga PRIVATE HORMIGA_VERSION="${PROJECT_VERSION}"
  HORMIGA_PLATFORM="${HORMIGA_PLATFORM_TAG}" HORMIGA_REPOSITORY="${HORMIGA_REPOSITORY}")
if(TARGET voidmaiz_net)
  target_link_libraries(voidhormiga PRIVATE voidmaiz_net)
  target_compile_definitions(voidhormiga PRIVATE HORMIGA_HAVE_NET=1)
endif()
hormiga_link_locate(voidhormiga)
target_include_directories(voidhormiga PRIVATE src vendor/stb vendor/json vendor/fonts
  vendor/icons vendor/blake3 vendor/qrcodegen ${HORMIGA_GEN})
add_dependencies(voidhormiga hormiga_web_assets)
target_link_libraries(voidhormiga PRIVATE
  voidmaiz_view # canvas, inspector, widgets, faces (brings voidmaiz + imgui)
  voidmaiz_headless # Session, for the Human floor claim (a person outranks an agent)
  hormiga_allomone # the rules engine (brings voidmaiz_allomone)
  sqlite3
  sodium
  hormiga_sync # the merge (Void Palabra) + the LAN transport
  hormiga_bundle # the store (Void Rancho) and the .miga v4 bundle: stage 5
)
if(WIN32)
  # ws2_32: the live-preview localhost server (B2; winsock). It was linked
  # unconditionally until 2026-09-08, which made the very first thing a
  # non-Windows build hit a missing library rather than the real obstacle --
  # `src/platform/preview_server.cpp` is winsock with no POSIX branch, and that
  # is the port somebody has to write. The guard does not create a Linux build;
  # it makes the failure name the right file.
  target_link_libraries(voidhormiga PRIVATE ws2_32)
  target_link_libraries(voidhormiga PRIVATE comdlg32) # the OS open-file dialog
  target_link_libraries(voidhormiga PRIVATE shell32 ole32) # ...and the folder one
endif()
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
target_link_libraries(voidhormiga PRIVATE Threads::Threads) # background jobs
if(NOT MSVC)
  target_compile_options(voidhormiga PRIVATE -Wall -Wextra)
  # ---- SELF-CONTAINED BINARIES, and the third runtime that got away --------
  #
  # `${HORMIGA_STATIC_RUNTIME}` has been here since 2026-07-19 (a stale
  # runtime on PATH = 0xc0000139, no message, okf/log.md). It was not enough,
  # and nothing in this repository could have told us: Void Mago's first
  # staging run read the PE import directory of the built executables and found
  # **libwinpthread-1.dll**, imported by both, present in the ucrt64 toolchain
  # directory and on no other machine in the world.
  #
  # Nothing in any manifest mentioned it, because no manifest could -- it is a
  # fact about how the binary was linked, not about what the project declares.
  # Left alone, the installer compiles cleanly, the files land cleanly, and
  # Hormiga fails to open on the first device it is tested on, with a dialog
  # naming a DLL nobody has heard of.
  #
  # `-static` covers all three. Shipping the DLL beside the binary instead also
  # works and is worse: it is a file from a toolchain directory that has to be
  # found again on every machine that ever builds a release.
  if(MINGW)
    target_link_options(voidhormiga PRIVATE -static)
  else()
    target_link_options(voidhormiga PRIVATE ${HORMIGA_STATIC_RUNTIME})
  endif()
endif()

# ── THE SIBLING APPS (2026-11-30): Calendar, Maps and Notes; Plaza (2026-12-10); Pagina (2026-12-18)
#
# Each is the SAME application as `voidhormiga` — the same binary, byte for
# byte, under another name. The phone front-end reads which app it is from the
# name it was started as (`voidhormiga-calendar` → Calendar; phone/flavor.hpp),
# and `--app calendar|maps|notes|plaza|pagina|full` overrides that. They were first written
# as three more executables compiled from HORMIGA_APP_SOURCES with a define,
# which compiled the whole application four times for one string; a copy costs
# nothing and cannot drift from the full app. (Android builds one APK at a time
# and keeps the define: android/hormiga_android.cmake.)
add_custom_target(hormiga_sibling_apps ALL
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:voidhormiga>"
          "$<TARGET_FILE_DIR:voidhormiga>/voidhormiga-calendar${CMAKE_EXECUTABLE_SUFFIX}"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:voidhormiga>"
          "$<TARGET_FILE_DIR:voidhormiga>/voidhormiga-maps${CMAKE_EXECUTABLE_SUFFIX}"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:voidhormiga>"
          "$<TARGET_FILE_DIR:voidhormiga>/voidhormiga-notes${CMAKE_EXECUTABLE_SUFFIX}"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:voidhormiga>"
          "$<TARGET_FILE_DIR:voidhormiga>/voidhormiga-plaza${CMAKE_EXECUTABLE_SUFFIX}"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:voidhormiga>"
          "$<TARGET_FILE_DIR:voidhormiga>/voidhormiga-pagina${CMAKE_EXECUTABLE_SUFFIX}"
  DEPENDS voidhormiga
  COMMENT "Staging Hormiga Calendar, Maps, Notes, Plaza and Pagina (the same binary, five names)")

# ── the HEADLESS front-end (Void Maiz's voidmaiz_headless, adopted 2026-08-18) ──
#
# The same application with no window attached, so an agent in a real terminal —
# anywhere, in any language — can update the database and build a newsletter, and
# a person reviews the result when they next open the GUI. There is no sync
# because there is nothing to sync: both front-ends are over ONE state document.
#
# It links the section units and `voidmaiz_view` even though it opens no window,
# because `render_preview`/`render_site` are `HormigaApp::` methods and the struct
# is one struct. The Output domain itself is view-free (section_web.cpp has zero
# ImGui references), so nothing here ever needs a context — the cost is binary
# size, and the alternative was a second renderer.
add_executable(voidhormiga-cli src/main/headless.cpp src/main/farm_cli.cpp src/main/server_verbs.cpp src/main/plaza_verbs.cpp src/main/miga_cli.cpp src/main/miga_read.cpp src/main/site_cli.cpp src/platform/stb_impl.cpp ${HORMIGA_APP_SOURCES})
target_include_directories(voidhormiga-cli PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../VoidCore/core/include)
target_compile_definitions(voidhormiga-cli PRIVATE HORMIGA_VERSION="${PROJECT_VERSION}"
  HORMIGA_PLATFORM="${HORMIGA_PLATFORM_TAG}" HORMIGA_REPOSITORY="${HORMIGA_REPOSITORY}")
if(TARGET voidmaiz_net)
  target_link_libraries(voidhormiga-cli PRIVATE voidmaiz_net)
  target_compile_definitions(voidhormiga-cli PRIVATE HORMIGA_HAVE_NET=1)
endif()
hormiga_link_locate(voidhormiga-cli)
target_include_directories(voidhormiga-cli PRIVATE src vendor/stb vendor/json vendor/fonts
  vendor/icons vendor/blake3 vendor/qrcodegen ${HORMIGA_GEN})

# ── STAGE VOID CORE'S RUNTIME DLL BESIDE OUR BINARIES ──────────────────────
#
# Nothing did this. `build/bin/libvoidcore.dll` was a manual copy from July, and
# it went stale the moment Core shipped 0.2.7 — so linking against the new
# import library produced binaries that failed to START (exit 127, no output,
# no message, because the loader gives none). That is a maddening failure to
# diagnose: the build is green and the program does nothing at all.
#
# We link Core through Void Maiz, and Maiz stages the DLL only next to its own
# smoke test. Staging a dependency's runtime artifact beside OUR binary is our
# job, so it happens here, every build, from wherever Core actually built it.
#
# ── AND THE SAME TRAP ON THE PLATFORMS NOBODY HAD BUILT (2026-09-08) ─────────
#
# The name list above was `libvoidcore.dll voidcore.dll` and the staging was
# `if(WIN32)`, which is the paragraph above describing a bug and then leaving it
# in place for two of the three platforms. `add_library(voidcore SHARED ...)`
# produces `libvoidcore.so` on Linux and `libvoidcore.dylib` on macOS, and a
# binary that cannot find it fails in exactly the way described above -- the
# build is green and the program does nothing, with the loader saying at most
# `error while loading shared libraries`.
#
# THE COPY IS NOT ENOUGH ON ITS OWN, which is the part that differs from
# Windows. Windows looks for a DLL beside the executable; ELF and Mach-O do not,
# unless the binary carries an rpath saying so. `$ORIGIN` (Linux) and
# `@loader_path` (macOS) both mean "the directory this executable is in", so the
# staged copy beside the binary is the one that gets loaded, and the binary stays
# movable -- which is what an installer, a tarball or somebody's Downloads folder
# all need.
#
# This is Void Maiz's `journal.c` lesson applied to our own tree: a code path no
# build exercises is a claim, not a behaviour. Written the day the author said
# they had a Linux machine to test on, so it is about to stop being unexercised.
find_file(HORMIGA_VOIDCORE_LIB
          NAMES libvoidcore.dll voidcore.dll libvoidcore.so libvoidcore.dylib
          PATHS "${CMAKE_CURRENT_SOURCE_DIR}/../VoidCore/core/build/bin"
                "${CMAKE_CURRENT_SOURCE_DIR}/../VoidCore/core/build"
          NO_DEFAULT_PATH)
if(HORMIGA_VOIDCORE_LIB)
  foreach(t voidhormiga voidhormiga-cli)
    add_custom_command(TARGET ${t} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
              "${HORMIGA_VOIDCORE_LIB}" "$<TARGET_FILE_DIR:${t}>"
      COMMENT "Staging Void Core's shared library beside ${t}")
  endforeach()
else()
  message(WARNING "Void Core's shared library was not found - binaries will not "
                  "start. Build Void Core first: cmake -S ../VoidCore/core "
                  "-B ../VoidCore/core/build && cmake --build ../VoidCore/core/build")
endif()
if(NOT WIN32)
  # See above: the staged copy is only reachable if the binary says to look
  # beside itself. Appended to the build rpath rather than replacing it, so
  # running straight out of the build tree keeps working too.
  if(APPLE)
    set(HORMIGA_ORIGIN_RPATH "@loader_path")
  else()
    set(HORMIGA_ORIGIN_RPATH "$ORIGIN")
  endif()
  foreach(t voidhormiga voidhormiga-cli)
    set_property(TARGET ${t} APPEND PROPERTY BUILD_RPATH "${HORMIGA_ORIGIN_RPATH}")
    set_property(TARGET ${t} APPEND PROPERTY INSTALL_RPATH "${HORMIGA_ORIGIN_RPATH}")
  endforeach()
endif()

add_dependencies(voidhormiga-cli hormiga_web_assets)
target_link_libraries(voidhormiga-cli PRIVATE
  voidmaiz_headless # session, lock, journal, effect gate, briefing
  voidmaiz_view     # HormigaApp's other methods live here; never called headless
  hormiga_allomone sqlite3 sodium hormiga_sync hormiga_bundle Threads::Threads)
if(WIN32)
  target_link_libraries(voidhormiga-cli PRIVATE ws2_32) # see the note above
  target_link_libraries(voidhormiga-cli PRIVATE comdlg32)
endif()
# What an agent needs, staged BESIDE THE BINARY. A real caller runs this in the
# folder holding somebody's database — not a checkout — so the guide and the OKF
# bundle have to travel with the executable or they are dead pointers. (The
# briefing's `okf_root` was exactly that on first contact.)
#
# A TARGET, NOT A POST_BUILD, and that is a lesson borrowed from upstream's
# mistake this week: Void Maiz staged their runtime DLLs on one target's
# POST_BUILD, so a consumer who built a different target got none of them and
# their fix looked broken. A POST_BUILD also only fires when the binary
# RELINKS — so editing AGENT-GUIDE.md alone would leave a stale copy beside the
# binary, which is the worst possible failure for a file whose whole job is to
# be current. `ALL` plus `copy_if_different` runs every build and costs nothing.
#
# THE WEBFONTS TRAVEL TOO (2026-08-19). `render_site` staged them from
# `current_path()/vendor/fonts/web` — the DATA folder, which for a real caller
# is somebody's org folder and has no `vendor/`. The guard stepped over it in
# silence and every headless deploy shipped an empty `site/fonts/` behind
# `@font-face` rules pointing at nothing: "the deployed site carries its own
# fonts, no CDN" broken invisibly, into a fallback that looks fine on the
# developer's machine because there the two paths are the same folder. The
# renderer now resolves them from `ship_dir`; this is what puts them there.
#
# ---- AND THE UI FACES TOO, UNDER THEIR OWN NAME (2026-09-04) ---------------
#
# This staged `vendor/fonts/web` to `bin/fonts/web`, which was wrong in two
# ways that only show up on somebody else's machine.
#
# 1. The DESKTOP shell's typefaces were never staged at all. `desktop.cpp` read
#    Lato, JetBrains Mono and Font Awesome from `current_path()/vendor/fonts`,
#    so an installed copy -- which has no `vendor/` and is not launched from a
#    checkout -- fell through every `if (exists)` to `AddFontDefault()`. The
#    application would have opened on the first test device with a pixelated
#    bitmap face and NO ICONS: every map marker, section tab and toolbar button
#    is a Font Awesome codepoint, and a missing merge draws them as blanks.
#    Silent, per the same guard pattern that cost us the webfonts in August.
#
# 2. `fonts/` beside the binary collides with `fonts/` beside the DATABASE,
#    which `void.json` declares as an organization's own folder and the site
#    renderer already reads as "the org's own faces". Two different folders
#    with one name, distinguishable only when `ship_dir != base_dir`.
#
# So the whole vendored family is staged under the name it actually has. That
# also fixes Void Mago's second blocker: `ships_beside_binary` resolves against
# the CHECKOUT, so it named `fonts/`, staging refused to build a package with a
# hole in it, and it was right to -- there is no `fonts/` in this repository
# and there never was. The manifest now says `vendor/fonts/`, which exists,
# and the dev build tree and the install tree finally have the same shape.
add_custom_target(hormiga_agent_files ALL
  COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          ${CMAKE_CURRENT_SOURCE_DIR}/AGENT-GUIDE.md ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_CURRENT_SOURCE_DIR}/okf ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/okf
  # okf/reports/ never ships (okf/concepts/foundation/what-may-be-public.md):
  # it is gitignored, but copy_directory copies what is on disk, and it never
  # deletes, so a report removed from the tree lived on in bin/okf/ and went out
  # in every installer staged from here.
  COMMAND ${CMAKE_COMMAND} -E rm -rf ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/okf/reports
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_CURRENT_SOURCE_DIR}/vendor/fonts
          ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/vendor/fonts
  # the Cat Colony's photos (2026-09-15): the seed names them demo-assets/, and
  # an installation had none, so the default database opened with no pictures
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          ${CMAKE_CURRENT_SOURCE_DIR}/demo-assets
          ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/demo-assets
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/AGENT-GUIDE.md
  COMMENT "Staging AGENT-GUIDE.md, the OKF bundle, vendor/fonts and demo-assets beside the binaries")
add_dependencies(voidhormiga-cli hormiga_agent_files)
add_dependencies(voidhormiga hormiga_agent_files) # same renderer, same fonts

if(NOT MSVC)
  target_compile_options(voidhormiga-cli PRIVATE -Wall -Wextra)
  if(MINGW)
    target_link_options(voidhormiga-cli PRIVATE -static) # see voidhormiga above
  else()
    target_link_options(voidhormiga-cli PRIVATE ${HORMIGA_STATIC_RUNTIME})
  endif()
endif()

enable_testing()

# The headless front-end, end to end (tests/headless_smoke.sh). Drives the real
# BINARY, because what broke during adoption was the argument surface — the
# state-file default, the effect gate, the exit codes — none of which a C++ test
# linking the same objects would touch.
# ── THE TOOLS RUN IN CI, which is the only thing that keeps them honest ─────
#
# A linter nobody runs is a comment. Four of these exist because a bug shipped
# that they would have caught, so they run beside the tests: a structural
# regression fails the build the same way a behavioural one does.
#
# `--strict` turns a report into an exit code. `find_long` is a ratchet — the
# budgets in it are the current worst cases and only ever go down.
if(Python3_Interpreter_FOUND)
  add_test(NAME hormiga_layering
           COMMAND ${Python3_EXECUTABLE}
                   ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layering.py
           WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
  # A test source CMake never names is never compiled: pagina_smoke shipped
  # broken that way in 0.6.0 (okf/discussion/2026-12-18-the-test-nothing-ran.md).
  add_test(NAME hormiga_tests_registered
           COMMAND ${Python3_EXECUTABLE}
                   ${CMAKE_CURRENT_SOURCE_DIR}/tools/lint_tests_registered.py
           WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
  add_test(NAME hormiga_glyph_fields
           COMMAND ${Python3_EXECUTABLE}
                   ${CMAKE_CURRENT_SOURCE_DIR}/tools/lint_glyph_fields.py --strict
           WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
  # A vendored library's licence named in the notices but never shipped: the
  # BIP39 list nearly went out that way in 0.8.0 (tools/lint_shipped_licences.py).
  add_test(NAME hormiga_shipped_licences
           COMMAND ${Python3_EXECUTABLE}
                   ${CMAKE_CURRENT_SOURCE_DIR}/tools/lint_shipped_licences.py
           WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
  add_test(NAME hormiga_i18n
           COMMAND ${Python3_EXECUTABLE}
                   ${CMAKE_CURRENT_SOURCE_DIR}/tools/lint_i18n.py --strict
           WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
  # Replacing the app's core drops the effect handler AND the log sink with it,
  # so the app half-works and cannot say why (2026-09-16). Strict: the failure
  # is invisible to every behavioural test we have, which is the whole reason
  # this is a linter and not a test case.
  add_test(NAME hormiga_host_seams
           COMMAND ${Python3_EXECUTABLE}
                   ${CMAKE_CURRENT_SOURCE_DIR}/tools/lint_host_seams.py --strict
           WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
  # The NFC precondition is the CALLER's to hold (Void Palabra SPEC 6.1,
  # normative 2026-08-21, at Hormiga's own proposal). With no argument this
  # checks the working database if one is present and passes trivially if not,
  # so a fresh checkout is not failed for having no data. Not --strict here:
  # failing somebody's BUILD over the contents of their organization's database
  # is the wrong lever. `python tools/lint_nfc.py --strict <doc>` is the lever.
  add_test(NAME hormiga_nfc
           COMMAND ${Python3_EXECUTABLE}
                   ${CMAKE_CURRENT_SOURCE_DIR}/tools/lint_nfc.py
           WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
  add_test(NAME hormiga_file_length
           COMMAND ${Python3_EXECUTABLE}
                   ${CMAKE_CURRENT_SOURCE_DIR}/tools/find_long.py --strict
           WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
  # Nothing from a real database, a client or this machine is committed
  # (okf/concepts/foundation/what-may-be-public.md). Strict: twice a folder of
  # field reports reached this public repository and its releases, and both times
  # the rule was only prose. The names themselves come from the gitignored
  # .private-terms when it is present; CI runs the pattern checks without it.
  add_test(NAME hormiga_public
           COMMAND ${Python3_EXECUTABLE}
                   ${CMAKE_CURRENT_SOURCE_DIR}/tools/lint_public.py --strict
           WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
endif()

find_program(BASH_EXE NAMES bash)
if(BASH_EXE)
  add_test(NAME hormiga_golden_render
           COMMAND ${BASH_EXE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/golden_render.sh
                   $<TARGET_FILE:voidhormiga-cli> check)
  add_test(NAME hormiga_headless_smoke
           COMMAND ${BASH_EXE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/headless_smoke.sh
                   $<TARGET_FILE:voidhormiga-cli>)
endif()

# The phase B exit test: the demo-org transcript replays headless to an
# identical projected scene (UI-free — links only the embed layer).
# A MEASUREMENT, NOT A TEST: what one edit costs at N runes, phase by phase
# (okf/concepts/platform/scale.md). Built on demand only:
#   cmake --build build --target hormiga_scale_bench
add_executable(hormiga_scale_bench EXCLUDE_FROM_ALL tests/scale_bench.cpp)
if(TARGET voidrancho)
  add_executable(hormiga_store_bench EXCLUDE_FROM_ALL tests/store_bench.cpp)
  target_link_libraries(hormiga_store_bench PRIVATE hormiga_bundle)
endif()
add_executable(hormiga_miga_bench EXCLUDE_FROM_ALL tests/miga_bench.cpp src/platform/miga.cpp)
# The stress database generator (tools/datasets/README.md): not part of Hormiga,
# built on demand. Real organizations from public records, synthetic people and
# events, Void Maiz's Leiden clusters as tags.
add_executable(hormiga_stressgen EXCLUDE_FROM_ALL tools/datasets/stressgen.cpp)
target_link_libraries(hormiga_stressgen PRIVATE hormiga_allomone)
target_include_directories(hormiga_stressgen PRIVATE vendor/json)
target_link_libraries(hormiga_miga_bench PRIVATE sodium)
target_include_directories(hormiga_miga_bench PRIVATE src vendor/json)
target_link_libraries(hormiga_scale_bench PRIVATE hormiga_allomone)
add_executable(hormiga_replay_smoke tests/replay_smoke.cpp)
target_link_libraries(hormiga_replay_smoke PRIVATE hormiga_allomone) # seed.hpp registers the allo glyphs
target_include_directories(hormiga_replay_smoke PRIVATE src vendor/json) # seed.hpp
add_test(NAME hormiga_replay_smoke COMMAND hormiga_replay_smoke)

# The connections view's model, no window (domain/connections.hpp): mojones counted,
# the tree within its bounds at a loaded part's size (6x10^4 runes).
add_executable(hormiga_connections_smoke tests/connections_smoke.cpp src/domain/connections.cpp)
target_link_libraries(hormiga_connections_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_connections_smoke PRIVATE src)
add_test(NAME hormiga_connections_smoke COMMAND hormiga_connections_smoke)

# The phase C spine test: SQLite round-trip (save → reload → identical
# projection) + the CSV import compiler landing as one replayable batch.
# The application as data, no window (domain/actions.hpp, domain/shell.hpp): an action's
# values go through a real Void Core and come back exactly as typed; the shell's tabs.
# Sending to a device (platform/device_link.hpp), against a loopback listener standing in for one.
add_executable(hormiga_device_smoke tests/device_smoke.cpp src/platform/device_link.cpp)
target_link_libraries(hormiga_device_smoke PRIVATE voidmaiz_lan)
target_include_directories(hormiga_device_smoke PRIVATE src)
if(WIN32)
  target_link_libraries(hormiga_device_smoke PRIVATE ws2_32)
endif()
add_test(NAME hormiga_device_smoke COMMAND hormiga_device_smoke)

add_executable(hormiga_screen_smoke tests/screen_smoke.cpp)
target_link_libraries(hormiga_screen_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_screen_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_screen_smoke COMMAND hormiga_screen_smoke)

add_executable(hormiga_spine_smoke tests/spine_smoke.cpp src/platform/storage.cpp)
target_link_libraries(hormiga_spine_smoke PRIVATE hormiga_allomone sqlite3)
target_include_directories(hormiga_spine_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_spine_smoke COMMAND hormiga_spine_smoke)

# The vault crypto test: create → set → save → reload → unlock (right pass
# recovers the secret; wrong pass fails; tamper fails) — headless.
add_executable(hormiga_vault_smoke tests/vault_smoke.cpp src/platform/vault.cpp)

# The ENCRYPTED BACKUP: a whole `.miga` as a blob a store cannot read
# (okf/concepts/data-planes.md §3). Crypto that guards the organization's entire
# database, so the suite is written against the ways it can fail QUIETLY -- a
# wrong passphrase that returns garbage, a tampered file that opens anyway, a
# truncated file that restores a plausible prefix. The last one is why this uses
# libsodium's secretstream rather than a single-shot seal.
# THE SUBMISSION GATE: what stands between a stranger's text and the database.
# Every case is a real injection that worked against Void Core 0.2.6, or the
# property that stops it. Two of the three routes were found by Core, not by us,
# which is the argument for the gate calling THEIR decoder rather than a parser
# we wrote -- we did not think of routes 2 and 3.
# AWS SIGNATURE V4: the piece every AWS capability bottoms out in -- the index
# push, the encrypted backup upload, and later a visitor's file all reduce to
# one signed request. Built and tested BEFORE anything that needs an account,
# because the primitives are checkable against published vectors and the order
# is checkable against the spec; only "does AWS agree" needs a credential, and
# that is the operator's first call, the same play that found the Cloudflare
# upload-token bug in a minute.
add_executable(hormiga_aws_smoke tests/aws_smoke.cpp src/publish/aws.cpp)
target_link_libraries(hormiga_aws_smoke PRIVATE sodium)
target_include_directories(hormiga_aws_smoke PRIVATE src)
add_test(NAME hormiga_aws_smoke COMMAND hormiga_aws_smoke)

add_executable(hormiga_submission_smoke tests/submission_smoke.cpp)
target_include_directories(hormiga_submission_smoke PRIVATE
  src vendor/json ${CMAKE_CURRENT_SOURCE_DIR}/../VoidCore/core/include)
target_link_libraries(hormiga_submission_smoke PRIVATE voidmaiz_headless)
add_test(NAME hormiga_submission_smoke COMMAND hormiga_submission_smoke)
if(WIN32 AND HORMIGA_VOIDCORE_LIB)
  add_custom_command(TARGET hormiga_submission_smoke POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${HORMIGA_VOIDCORE_LIB}" "$<TARGET_FILE_DIR:hormiga_submission_smoke>")
endif()

# THE PHASE F SUITE (okf/concepts/platform/data-planes.md §7): the merge, on one
# machine, with no network and no second computer -- "if the merge is wrong,
# that is where it is cheapest to find out." The author's stated fear was
# duplicated data, so most of this suite is about that, and the KNOWN
# limitation (a deletion does not propagate) is pinned as a passing assertion
# rather than left implicit: when somebody fixes it, this test fails and says so.
#
# The socket half runs on loopback in one process. It proves the handshake, the
# key agreement, the SAS agreement and the framing. It does NOT prove two
# machines on one Wi-Fi, and nothing here claims otherwise.
add_executable(hormiga_sync_smoke tests/sync_smoke.cpp)
target_link_libraries(hormiga_sync_smoke PRIVATE hormiga_sync voidmaiz_headless Threads::Threads)
target_include_directories(hormiga_sync_smoke PRIVATE src)
add_test(NAME hormiga_sync_smoke COMMAND hormiga_sync_smoke)
if(WIN32 AND HORMIGA_VOIDCORE_LIB)
  add_custom_command(TARGET hormiga_sync_smoke POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${HORMIGA_VOIDCORE_LIB}" "$<TARGET_FILE_DIR:hormiga_sync_smoke>")
endif()

# LAN sharing without a network (okf/concepts/platform/lan-sharing.md): refused
# file names, presence sealed to the room key, the beacon's size, unique colours.
add_executable(hormiga_lan_smoke tests/lan_smoke.cpp src/app/lan_wire.cpp)
target_link_libraries(hormiga_lan_smoke PRIVATE hormiga_sync voidmaiz_headless Threads::Threads)
target_include_directories(hormiga_lan_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_lan_smoke COMMAND hormiga_lan_smoke)
if(WIN32 AND HORMIGA_VOIDCORE_LIB)
  add_custom_command(TARGET hormiga_lan_smoke POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${HORMIGA_VOIDCORE_LIB}" "$<TARGET_FILE_DIR:hormiga_lan_smoke>")
endif()

add_executable(hormiga_backup_smoke tests/backup_smoke.cpp src/platform/backup.cpp)
target_link_libraries(hormiga_backup_smoke PRIVATE sodium)
target_include_directories(hormiga_backup_smoke PRIVATE src)
add_test(NAME hormiga_backup_smoke COMMAND hormiga_backup_smoke)
target_include_directories(hormiga_vault_smoke PRIVATE src)
target_link_libraries(hormiga_vault_smoke PRIVATE sodium)
add_test(NAME hormiga_vault_smoke COMMAND hormiga_vault_smoke)

# The station (`voidhormiga-cli server`, okf/concepts/platform/station.md):
# configuration, the install plan, site releases, the swap and rollback, the
# doctor -- all under a temporary --root, so no root and no Linux needed.
add_executable(hormiga_station_smoke tests/station_smoke.cpp src/server/station.cpp src/server/station_cli.cpp src/server/station_windows.cpp src/server/doctor.cpp src/server/device_probe.cpp src/domain/reliability.cpp)
target_include_directories(hormiga_station_smoke PRIVATE src vendor/json)
target_compile_definitions(hormiga_station_smoke PRIVATE HORMIGA_VERSION="${PROJECT_VERSION}")
add_test(NAME hormiga_station_smoke COMMAND hormiga_station_smoke)

# The wizard's device probe and the relay's meter (plans/reticulum-everywhere-2026-12-07.md R3, R4)
add_executable(hormiga_device_probe_smoke tests/device_probe_smoke.cpp src/server/device_probe.cpp)
target_include_directories(hormiga_device_probe_smoke PRIVATE src)
add_test(NAME hormiga_device_probe_smoke COMMAND hormiga_device_probe_smoke)
add_executable(hormiga_meter_smoke tests/meter_smoke.cpp src/sync/meter.cpp)
target_include_directories(hormiga_meter_smoke PRIVATE src)
add_test(NAME hormiga_meter_smoke COMMAND hormiga_meter_smoke)
add_executable(hormiga_ingress_smoke tests/ingress_smoke.cpp src/sync/ingress.cpp)
target_include_directories(hormiga_ingress_smoke PRIVATE src)
add_test(NAME hormiga_ingress_smoke COMMAND hormiga_ingress_smoke)
# Reachability (R6): router mapping and the ladder. Built as tests until the
# server's network page uses them.
add_executable(hormiga_natpmp_smoke tests/natpmp_smoke.cpp src/reach/natpmp.cpp)
target_include_directories(hormiga_natpmp_smoke PRIVATE src)
if(WIN32)
  target_link_libraries(hormiga_natpmp_smoke PRIVATE ws2_32)
endif()
add_test(NAME hormiga_natpmp_smoke COMMAND hormiga_natpmp_smoke)
add_executable(hormiga_igd_smoke tests/igd_smoke.cpp src/reach/igd.cpp)
target_include_directories(hormiga_igd_smoke PRIVATE src)
add_test(NAME hormiga_igd_smoke COMMAND hormiga_igd_smoke)
add_executable(hormiga_reach_address_smoke tests/reach_address_smoke.cpp src/reach/address.cpp)
target_include_directories(hormiga_reach_address_smoke PRIVATE src)
add_test(NAME hormiga_reach_address_smoke COMMAND hormiga_reach_address_smoke)

# Reticulum over TCP (plans/reticulum-everywhere-2026-12-07.md, R1): our interface
# against the reference (when `pip install rns` is in the Python that runs it) and
# through our own transport node. Every node is its own process.
if(TARGET voidpalabra_reticulum)
  add_executable(hormiga_rns_tcp_peer tests/rns_tcp_peer.cpp src/sync/rns_tcp.cpp src/sync/meter.cpp src/sync/ingress.cpp)
  target_include_directories(hormiga_rns_tcp_peer PRIVATE src)
  target_link_libraries(hormiga_rns_tcp_peer PRIVATE voidpalabra_reticulum hormiga_sync)  # sender_group
  if(WIN32)
    target_link_libraries(hormiga_rns_tcp_peer PRIVATE ws2_32)
  endif()
  # Run by scripts with no compiler on PATH: the runtime goes inside, like the CLI's.
  if(MINGW)
    target_link_options(hormiga_rns_tcp_peer PRIVATE -static)
  elseif(NOT MSVC)
    target_link_options(hormiga_rns_tcp_peer PRIVATE ${HORMIGA_STATIC_RUNTIME})
  endif()
  if(Python3_Interpreter_FOUND)
    add_test(NAME hormiga_rns_tcp
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/rns_tcp_interop.py
                     $<TARGET_FILE:hormiga_rns_tcp_peer>)
    set_tests_properties(hormiga_rns_tcp PROPERTIES TIMEOUT 600 LABELS network)
  endif()
  # R2's exit: two members sync only through a Reticulum entry point, and (with
  # Python's rns) an observer sees no name in any announce.
  if(BASH_EXE)
    set(_hormiga_py python3)
    if(Python3_Interpreter_FOUND)
      set(_hormiga_py ${Python3_EXECUTABLE})
    endif()
    add_test(NAME hormiga_rns_members
             COMMAND ${BASH_EXE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/rns_members_e2e.sh
                     $<TARGET_FILE_DIR:voidhormiga-cli> ${_hormiga_py})
    set_tests_properties(hormiga_rns_members PROPERTIES TIMEOUT 300 LABELS network)
    # R3's exit: a station's organization and a member sync only through the
    # station's transit (server transit), LAN presence off on both sides.
    add_test(NAME hormiga_station_rns
             COMMAND ${BASH_EXE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/station_rns_e2e.sh
                     $<TARGET_FILE_DIR:voidhormiga-cli>)
    set_tests_properties(hormiga_station_rns PROPERTIES TIMEOUT 300 LABELS network)
    # Plaza's book decides a join (2026-12-09): a tag that opens the database
    # with view gives view on both sides, and the viewer's device refuses to
    # host it again.
    add_test(NAME hormiga_plaza_join
             COMMAND ${BASH_EXE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/plaza_join_e2e.sh
                     $<TARGET_FILE_DIR:voidhormiga-cli>)
    set_tests_properties(hormiga_plaza_join PROPERTIES TIMEOUT 300 LABELS network)
    # Reliability, phase 2 (2026-12-19): a member's view of a station that is
    # down, then back; the view stays on the member's device.
    add_test(NAME hormiga_station_seen
             COMMAND ${BASH_EXE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/station_seen_e2e.sh
                     $<TARGET_FILE_DIR:voidhormiga-cli>)
    set_tests_properties(hormiga_station_seen PROPERTIES TIMEOUT 300 LABELS network)
    # The open plaza (2026-12-20): three CLIs beacon over loopback UDP stand-ins
    # for BLE and see each other by name, kind, look and distance; no pin crosses.
    add_test(NAME hormiga_plaza_near
             COMMAND ${BASH_EXE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/plaza_near_e2e.sh
                     $<TARGET_FILE_DIR:voidhormiga-cli>)
    set_tests_properties(hormiga_plaza_near PROPERTIES TIMEOUT 120 LABELS network)
    # An agent on a .miga, and `plaza search` across databases (main/miga_cli.hpp).
    add_test(NAME hormiga_miga_cli
             COMMAND ${BASH_EXE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/miga_cli_e2e.sh
                     $<TARGET_FILE_DIR:voidhormiga-cli>)
    # An agent builds a website and sends it through the Antfarm (main/site_cli.hpp).
    add_test(NAME hormiga_site_cli
             COMMAND ${BASH_EXE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/site_cli_e2e.sh
                     $<TARGET_FILE_DIR:voidhormiga-cli>)
    # All four join on port 47733 and sync on 479xx: never at the same time
    # (under ctest -j they failed each other, 2026-12-09).
    set_tests_properties(hormiga_rns_members hormiga_station_rns hormiga_plaza_join hormiga_station_seen
                         PROPERTIES RESOURCE_LOCK hormiga_lan_join_port)
  endif()
endif()

# The .miga v3 database bundle test: pack → unpack round-trips state + assets.
add_executable(hormiga_miga_smoke tests/miga_smoke.cpp src/platform/miga.cpp)
target_link_libraries(hormiga_miga_smoke PRIVATE sodium)
target_include_directories(hormiga_miga_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_miga_smoke COMMAND hormiga_miga_smoke)

# Void Reyna's PHASE-0 EXIT TEST, run here because the gate is Hormiga's model:
# hand-build one council meeting and see whether it survives. Synthetic people,
# structure modelled on a real Springfield document. Links no view module.
add_executable(hormiga_civic_smoke tests/civic_smoke.cpp)
target_link_libraries(hormiga_civic_smoke PRIVATE hormiga_allomone) # seed.hpp
target_include_directories(hormiga_civic_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_civic_smoke COMMAND hormiga_civic_smoke)

# The SEAM test: a real Void Reyna transcript (produced from Springfield's
# genuine Operating Policies PDF) must replay into a valid civic model. Neither
# repo can check this alone, and a seam nobody tests is a seam that drifts.
add_executable(hormiga_reyna_import_smoke tests/reyna_import_smoke.cpp)
target_include_directories(hormiga_reyna_import_smoke PRIVATE src vendor/json)
target_link_libraries(hormiga_reyna_import_smoke PRIVATE voidmaiz)
target_compile_definitions(hormiga_reyna_import_smoke PRIVATE
  TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/data")
add_test(NAME hormiga_reyna_import_smoke COMMAND hormiga_reyna_import_smoke)

# The Allomone adoption test: the whole Void Maiz loop over HORMIGA's domain,
# headless — glyphs, subjects from a real projection, our merge laws, our
# predicates, two disagreeing scripts producing a ⊤, and settling it through the
# dispatcher. Links no view module, which is the claim worth pinning: the
# derivation is correct without a window, or it is not correct.
add_executable(hormiga_allomone_smoke tests/allomone_smoke.cpp)
target_link_libraries(hormiga_allomone_smoke PRIVATE hormiga_allomone)
target_include_directories(hormiga_allomone_smoke PRIVATE src vendor/json) # seed.hpp
add_test(NAME hormiga_allomone_smoke COMMAND hormiga_allomone_smoke)

# The 2026-08-28 field report's three asks, pinned with `today` held fixed:
# the `date:` predicates in the block grammar (including the two rules a naive
# implementation gets wrong -- a recurring event is not in the past, and a flier
# borrows its event's date through the edge), the video URL parser (every shape
# a volunteer can paste, and every shape that must NOT parse), and the flier
# date-mismatch check. Links no renderer and no view, which is the claim: all
# three are pure functions over a projection.
# The Calendar's two PURE grammars: the shared time parser (the grid and the
# .ics export used to disagree about what time an event was) and the C1f
# quick-add line. Links no view and no Void Core -- which is the point of
# `domain/quick_add.hpp` existing as a header rather than as a lambda in the
# middle of a 1,300-line ImGui file.
add_executable(hormiga_calendar_smoke tests/calendar_smoke.cpp)
target_include_directories(hormiga_calendar_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_calendar_smoke COMMAND hormiga_calendar_smoke)

# The ONE icon vocabulary (render/icon_set.hpp) against the vendored Lucide set.
# `icons::svg` renders nothing for a name it does not carry -- deliberately, so a
# missing icon costs a page decoration, not a broken box -- which is exactly what
# would let a typo look fine in the app and vanish from a page. Links nothing.
add_executable(hormiga_icon_smoke tests/icon_smoke.cpp vendor/icons/lucide_icons.cpp)
target_include_directories(hormiga_icon_smoke PRIVATE src vendor/icons)
add_test(NAME hormiga_icon_smoke COMMAND hormiga_icon_smoke)

# The pure halves of the niche-tools pass: the QR raster over the vendored Nayuki
# encoder (an empty or oversized input must be REFUSED, never turned into a code
# that scans to nothing) and the tag kinds that colour each chip.
add_executable(hormiga_niche_smoke tests/niche_smoke.cpp vendor/qrcodegen/qrcodegen.cpp)
target_include_directories(hormiga_niche_smoke PRIVATE src vendor/qrcodegen)
add_test(NAME hormiga_niche_smoke COMMAND hormiga_niche_smoke)

# The bulk-operation engine (plan §6, §12): Scene in, commands out, the
# compatibility partition and its laws, checked headless. Links voidmaiz for
# maiz::arg and the scene structs; the decision procedure itself is pure.
add_executable(hormiga_bulk_smoke tests/bulk_smoke.cpp)
target_link_libraries(hormiga_bulk_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_bulk_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_bulk_smoke COMMAND hormiga_bulk_smoke)

# The store's own unit tests (the reader, the round trip, the model-based
# working-set walk, the plan) moved to Void Rancho with the code (its
# tests/store_test, working_set_test, plan_test). What stays is Hormiga's: the
# bundle format, and the 2 GB device on this machine (tools/lowmem caps a
# process's memory; open_probe opens a database the way Hormiga does).
if(TARGET voidrancho)
  add_executable(hormiga_bundle_test tests/bundle_test.cpp)
  target_link_libraries(hormiga_bundle_test PRIVATE hormiga_bundle)
  target_include_directories(hormiga_bundle_test PRIVATE src vendor/json)
  add_test(NAME hormiga_bundle_test COMMAND hormiga_bundle_test)

  add_executable(hormiga_lowmem tools/lowmem/lowmem.cpp)
  add_executable(hormiga_open_probe tests/open_probe.cpp)
  target_link_libraries(hormiga_open_probe PRIVATE hormiga_bundle)
  add_test(NAME hormiga_open_on_a_2gb_machine
           COMMAND hormiga_lowmem 384 $<TARGET_FILE:hormiga_open_probe> --synthetic 100000 --machine-mb 2048)
  # THE APP'S OWN OPEN PATH on the store (stage 5, src/app/store_check.cpp): a
  # database larger than the machine opens, takes an edit, saves as v4 and boots
  # again from the store, planned for a 256 MB machine and capped for real.
  add_test(NAME hormiga_store_check
           COMMAND hormiga_lowmem 512 $<TARGET_FILE:voidhormiga-cli> store-check --synthetic 20000
                   ${CMAKE_CURRENT_BINARY_DIR}/store-check)
  set_tests_properties(hormiga_store_check PROPERTIES ENVIRONMENT "HORMIGA_MACHINE_MB=256")
endif()

add_executable(hormiga_dates_smoke tests/dates_smoke.cpp)
target_link_libraries(hormiga_dates_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_dates_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_dates_smoke COMMAND hormiga_dates_smoke)

# What a note's text means (2026-11-30, Hormiga Notes): [[links]] and the edges
# they keep in step by difference, to-dos, templates, days. domain/notes.hpp.
add_executable(hormiga_notes_smoke tests/notes_smoke.cpp)
target_link_libraries(hormiga_notes_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_notes_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_notes_smoke COMMAND hormiga_notes_smoke)

# What a Pagina document IS (2026-12-08, domain/pagina.hpp, page_templates.hpp):
# runs and their edit form, chips kept as edges by difference, the order key,
# the templates, a note read as paragraphs. Written with the model; registered
# 2026-12-10, when it was found never to have run in a build.
add_executable(hormiga_pagina_smoke tests/pagina_smoke.cpp)
target_link_libraries(hormiga_pagina_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_pagina_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_pagina_smoke COMMAND hormiga_pagina_smoke)

# A Pagina document in Void Maiz's prose editor (2026-12-10,
# domain/pagina_prose.hpp): load, edit in the editor's model, commit as
# commands, apply to a real Void Core, read back the same page. A random walk.
add_executable(hormiga_pagina_prose_smoke tests/pagina_prose_smoke.cpp)
target_link_libraries(hormiga_pagina_prose_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_pagina_prose_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_pagina_prose_smoke COMMAND hormiga_pagina_prose_smoke)

# A Pagina chip per modality, through one gate (2026-12-08, render/chips.hpp):
# no withheld target's title or name reaches a public output, whatever the
# filter; a private export names everything. And a whole document exported
# (render/pagina_html.hpp): HTML to print, or plain text, chips as snapshots.
add_executable(hormiga_chips_smoke tests/chips_smoke.cpp)
target_link_libraries(hormiga_chips_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_chips_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_chips_smoke COMMAND hormiga_chips_smoke)
add_executable(hormiga_pagina_html_smoke tests/pagina_html_smoke.cpp)
target_link_libraries(hormiga_pagina_html_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_pagina_html_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_pagina_html_smoke COMMAND hormiga_pagina_html_smoke)

# A priority as a rune and weighted edges (2026-12-18, domain/priority.hpp):
# one edge per move between ordered neighbours, renumbered only when it must.
add_executable(hormiga_reliability_smoke tests/reliability_smoke.cpp src/domain/reliability.cpp)
target_include_directories(hormiga_reliability_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_reliability_smoke COMMAND hormiga_reliability_smoke)
add_executable(hormiga_reliability_graph_smoke tests/reliability_graph_smoke.cpp src/domain/reliability.cpp)
target_link_libraries(hormiga_reliability_graph_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_reliability_graph_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_reliability_graph_smoke COMMAND hormiga_reliability_graph_smoke)
add_executable(hormiga_priority_smoke tests/priority_smoke.cpp)
target_link_libraries(hormiga_priority_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_priority_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_priority_smoke COMMAND hormiga_priority_smoke)
# The drawn avatars (render/avatar.hpp, 2026-12-18): an ant per person grown from a seed,
# a box per station; pure, inside their square, and different for different people.
add_executable(hormiga_avatar_smoke tests/avatar_smoke.cpp)
target_include_directories(hormiga_avatar_smoke PRIVATE src)
add_test(NAME hormiga_avatar_smoke COMMAND hormiga_avatar_smoke)

# Tasks as facets (2026-12-03, domain/tasks.hpp): a task, done, on the calendar,
# and the private kind; ticking a recurring task; converting without loss.
add_executable(hormiga_tasks_smoke tests/tasks_smoke.cpp)
target_link_libraries(hormiga_tasks_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_tasks_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_tasks_smoke COMMAND hormiga_tasks_smoke)

# Periods of time laid out (2026-12-04, domain/timeline.hpp): spans in lanes,
# hours in columns, the month grid, finding a month, and a task's phases.
add_executable(hormiga_timeline_smoke tests/timeline_smoke.cpp)
target_link_libraries(hormiga_timeline_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_timeline_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_timeline_smoke COMMAND hormiga_timeline_smoke)

# The trash and a task's history (2026-12-04, domain/trash.hpp): trashed and
# restored byte for byte through a real Void Core; evolving in one batch.
add_executable(hormiga_trash_smoke tests/trash_smoke.cpp)
target_link_libraries(hormiga_trash_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_trash_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_trash_smoke COMMAND hormiga_trash_smoke)

# A Pagina document as a giver (2026-12-08, domain/bestow.hpp): by role, along
# its own edges; a colour live; a layer's colour over a document's.
# Hormiga Plaza's book and tokens (2026-12-09, okf/concepts/sections/plaza.md):
# the author's example policy resolved, every change a dispatcher command, and
# a bestowal token bound to its tag, its person, its epoch and its giver.
# The post-quantum signature (Q191): mldsa-native's ML-DSA-65 known answers,
# then the hybrid with Ed25519 (sync/sign.hpp).
add_executable(hormiga_sign_smoke tests/sign_smoke.cpp)
target_link_libraries(hormiga_sign_smoke PRIVATE hormiga_sync)
target_include_directories(hormiga_sign_smoke PRIVATE src tests)
add_test(NAME hormiga_sign_smoke COMMAND hormiga_sign_smoke)

add_executable(hormiga_plaza_smoke tests/plaza_smoke.cpp)
target_link_libraries(hormiga_plaza_smoke PRIVATE hormiga_sync voidmaiz)
target_include_directories(hormiga_plaza_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_plaza_smoke COMMAND hormiga_plaza_smoke)
# the open plaza's pure parts: pins as words, a look, the beacon's pages (2026-12-20)
add_executable(hormiga_plaza_square_smoke tests/plaza_square_smoke.cpp)
target_link_libraries(hormiga_plaza_square_smoke PRIVATE hormiga_sync voidmaiz)
target_include_directories(hormiga_plaza_square_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_plaza_square_smoke COMMAND hormiga_plaza_square_smoke)

add_executable(hormiga_doc_giver_smoke tests/doc_giver_smoke.cpp)
target_link_libraries(hormiga_doc_giver_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_doc_giver_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_doc_giver_smoke COMMAND hormiga_doc_giver_smoke)

# The website's pure pieces (2026-11-18): short links, monogram initials, "is it
# free", and EXIF — read for the gallery, and the GPS position stripped from
# every published JPEG. Pure headers only (render/web_text.hpp, exif.hpp).
add_executable(hormiga_web_smoke tests/web_smoke.cpp vendor/icons/lucide_icons.cpp)
target_link_libraries(hormiga_web_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_web_smoke PRIVATE src vendor/json vendor/icons)
add_test(NAME hormiga_web_smoke COMMAND hormiga_web_smoke)

# Antfarm v2's core, ALONE (okf/concepts/platform/antfarm/v2/): src/antfarm/ plus
# Void Maiz and nothing of Hormiga's, which is the test that the layer is
# separable (Q92) as well as correct.
add_executable(hormiga_farm_smoke tests/farm_smoke.cpp src/antfarm/farm_kinds.cpp
  src/antfarm/farm_graph.cpp src/antfarm/farm_eval.cpp src/antfarm/farm_face.cpp src/antfarm/farm_verbs.cpp)
target_link_libraries(hormiga_farm_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_farm_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_farm_smoke COMMAND hormiga_farm_smoke)

# The chambers (Antfarm v2): Assets, Network and Documents as real mantles.
add_executable(hormiga_chambers_smoke tests/chambers_smoke.cpp)
target_link_libraries(hormiga_chambers_smoke PRIVATE voidmaiz)
target_include_directories(hormiga_chambers_smoke PRIVATE src vendor/json)
add_test(NAME hormiga_chambers_smoke COMMAND hormiga_chambers_smoke)

# The Cat Dataset generator (tools/catgen.cpp): a synthetic, PUBLIC test colony
# built through the real dispatcher, saved as a loadable state snapshot. Not a
# test — a build-time tool. Links only the embed layer, like the replay smoke.
# The vendored BLAKE3 against its own published vectors. A hand port of a hash
# function is exactly the kind of code where "it compiles" means nothing:
# Cloudflare keys every uploaded asset by this digest, and a wrong one does not
# fail loudly — it stores the file under a name the manifest does not reference.
add_executable(hormiga_blake3_smoke tests/blake3_smoke.cpp)
add_test(NAME hormiga_blake3_smoke COMMAND hormiga_blake3_smoke)

# The map ENGINE (src/gis/), and specifically the two settings no caller in the
# tree reaches yet: ProjectionKind::Flat and a non-wrapping world. The golden
# render proves the MOVE changed nothing; it says nothing at all about the
# widening, because the three built-in Earth sources never take those branches.
# The author is building a non-Earth map builder, so leaving its half of the
# abstraction unrun would be exactly the wrong economy.
add_executable(hormiga_gis_smoke tests/gis_smoke.cpp)
target_include_directories(hormiga_gis_smoke PRIVATE src)
add_test(NAME hormiga_gis_smoke COMMAND hormiga_gis_smoke)
# The map as a drafting table, its pure parts: the box's catch, labels that
# turn, lengths in a unit (okf/concepts/sections/gis/drafting.md).
add_executable(hormiga_map_draft_smoke tests/map_draft_smoke.cpp)
target_include_directories(hormiga_map_draft_smoke PRIVATE src)
add_test(NAME hormiga_map_draft_smoke COMMAND hormiga_map_draft_smoke)

# THE UPDATE CLIENT, with no network (tests/update_smoke.cpp). Everything it
# checks is a decision -- version ordering, what the feed says, whether the
# person was asked, whether a digest matches -- and every one of them is a
# decision that, made wrong, is invisible until it is on somebody else's
# machine. A version compare that reports 0.1.10 as older than 0.1.9 does not
# error; it just means nobody is ever told there is an update.
#
# It links `sodium` for the digest and NOTHING ELSE: no Void Core, no view, no
# database. That is the claim the file makes about itself -- the one machine you
# cannot attach a debugger to is the one an update broke.
add_executable(hormiga_update_smoke tests/update_smoke.cpp src/update/update.cpp)
target_compile_definitions(hormiga_update_smoke PRIVATE HORMIGA_VERSION="${PROJECT_VERSION}"
  HORMIGA_PLATFORM="${HORMIGA_PLATFORM_TAG}")
target_include_directories(hormiga_update_smoke PRIVATE src vendor/json)
target_link_libraries(hormiga_update_smoke PRIVATE sodium)
add_test(NAME hormiga_update_smoke COMMAND hormiga_update_smoke)

# Each application's launcher icon (tools/app_icons.cpp, render/app_icon.hpp):
# writes android/res/<flavor>/mipmap-*/ic_launcher.png. Not part of ALL: the
# PNGs are committed, and this is run only when the shapes change.
add_executable(app_icons EXCLUDE_FROM_ALL tools/app_icons.cpp tools/app_icons_stb.c)
target_include_directories(app_icons PRIVATE src vendor/stb)

add_executable(catgen tools/catgen.cpp)
target_link_libraries(catgen PRIVATE hormiga_allomone)
target_include_directories(catgen PRIVATE src vendor/json) # seed.hpp uses nlohmann

if(NOT MSVC)
  target_link_options(hormiga_replay_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
  target_link_options(hormiga_spine_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
  target_link_options(hormiga_vault_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
  target_link_options(hormiga_miga_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
  target_link_options(hormiga_allomone_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
  target_link_options(hormiga_civic_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
  target_link_options(hormiga_reyna_import_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
  target_link_options(hormiga_station_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
  target_link_options(hormiga_device_probe_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
  target_link_options(hormiga_meter_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
  target_link_options(hormiga_ingress_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
  target_link_options(hormiga_natpmp_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
  target_link_options(hormiga_igd_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
  target_link_options(hormiga_reach_address_smoke PRIVATE ${HORMIGA_STATIC_RUNTIME})
endif()


# Every test fails after 10 minutes instead of hanging, ours and the siblings'
# built beside them. ctest has no default limit, so on 2026-11-13 one Linux test
# held CI's runner for over half an hour (0.2.6) with no name in the log. The
# slowest here takes 80 s. Another directory's tests need CMake 3.28.
function(hormiga_test_timeout dir)
  get_property(_tests DIRECTORY "${dir}" PROPERTY TESTS)
  if(_tests)
    if(dir STREQUAL CMAKE_CURRENT_SOURCE_DIR)
      set_tests_properties(${_tests} PROPERTIES TIMEOUT 600)
    elseif(CMAKE_VERSION VERSION_GREATER_EQUAL 3.28)
      set_tests_properties(${_tests} DIRECTORY "${dir}" PROPERTIES TIMEOUT 600)
    endif()
  endif()
  get_property(_subs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
  foreach(_sub IN LISTS _subs)
    hormiga_test_timeout("${_sub}")
  endforeach()
endfunction()
hormiga_test_timeout("${CMAKE_CURRENT_SOURCE_DIR}")

# Every test of ours gets its own per-user data folder (settings.json and the
# list of known databases). Without it, `hormiga_store_check` opened its test
# database through the app's own path and added it to the person's real list,
# once per build folder (2026-12-21; platform/device_paths.hpp).
get_property(_hormiga_tests DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" PROPERTY TESTS)
foreach(_t IN LISTS _hormiga_tests)
  # and Void Rancho's caches and keepsakes (working copies, backups), which
  # are per user too
  set_property(TEST ${_t} APPEND PROPERTY ENVIRONMENT
               "HORMIGA_DATA_DIR=${CMAKE_CURRENT_BINARY_DIR}/test-data/${_t}"
               "RANCHO_CACHE_DIR=${CMAKE_CURRENT_BINARY_DIR}/test-data/${_t}/cache"
               "RANCHO_KEEP_DIR=${CMAKE_CURRENT_BINARY_DIR}/test-data/${_t}/keep")
endforeach()
