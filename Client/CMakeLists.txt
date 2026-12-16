# Copyright (C) 2024 Paul Johnson
# Copyright (C) 2024-2025 Maxim Nesterov

# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU Affero General Public License as
# published by the Free Software Foundation, either version 3 of the
# License, or (at your option) any later version.

# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU Affero General Public License for more details.

# You should have received a copy of the GNU Affero General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

set(CMAKE_SYSTEM_NAME Generic)

cmake_minimum_required(VERSION 3.16)

project(rrolf-client)
include_directories(..)

set(SRCS
    Assets/MapFeature/Fern3.c
    Assets/MapFeature/Moss.c
    Assets/MapFeature/WaterLettuce.c
    Assets/Mob/Ankylosaurus.c
    Assets/Mob/Ant.c
    Assets/Mob/Garden.c
    Assets/Mob/Beehive.c
    Assets/Mob/Dakotaraptor.c
    Assets/Mob/Dragonfly.c
    Assets/Mob/Edmontosaurus.c
    Assets/Mob/Honeybee.c
    Assets/Mob/FighterBee.c
    Assets/Mob/QueenBee.c
    Assets/Mob/BeehiveCore.c
    Assets/Mob/BeehivePost.c
    Assets/Mob/HouseCentipede.c
    Assets/Mob/Lanternfly.c
    Assets/Mob/Beetle.c
    Assets/Mob/Mantis.c
    Assets/Mob/Ornithomimus.c
    Assets/Mob/Pachycephalosaurus.c
    Assets/Mob/Pteranodon.c
    Assets/Mob/Quetzalcoatlus.c
    Assets/Mob/Rex.c
    Assets/Mob/Spider.c
    Assets/Mob/Triceratops.c
    Assets/Mob/Fern.c
    Assets/Mob/Meteor.c
    Assets/Mob/Tree.c
    Assets/Tile/AntHole.c
    Assets/Tile/Beehive.c
    Assets/Tile/Garden.c
    Assets/Tile/HellCreek.c
    Assets/Tile/Ocean.c
    Assets/Init.c
    Assets/RenderMisc.c
    Assets/RenderMobs.c
    Assets/RenderPetals.c
    Assets/RenderRarityBackground.c
    Assets/RenderText.c
    Auth.c
    DOM.c
    Filter.c
    Particle.c
    Renderer/Common.c
    Renderer/RenderArena.c
    Renderer/RenderDrop.c
    Renderer/RenderFlower.c
    Renderer/RenderHealth.c
    Renderer/RenderMob.c
    Renderer/RenderNest.c
    Renderer/RenderPetal.c
    Renderer/RenderWeb.c
    Storage.c
    System/DeletionAnimation.c
    System/Interpolation.c
    System/ParticleRender.c
    Ui/Button.c
    Ui/ChooseElement.c
    Ui/CloseButton.c
    Ui/Container.c
    Ui/Element.c
    Ui/Engine.c
    Ui/InGame/AntiAfk.c
    Ui/InGame/Chat.c
    Ui/InGame/Deathscreen.c
    Ui/InGame/Loadout.c
    Ui/InGame/Leaderboard.c
    Ui/InGame/Minimap.c
    Ui/InGame/PetalsCollected.c
    Ui/InGame/Squad.c
    Ui/InGame/Tutorial.c
    Ui/ScrollContainer.c
    Ui/TitleScreen/Account.c
    Ui/TitleScreen/Auth.c
    Ui/TitleScreen/BiomeButton.c
    Ui/TitleScreen/Crafting.c
    Ui/TitleScreen/CrazyGames.c
    Ui/TitleScreen/DevSquadPanel.c
    Ui/TitleScreen/GivePetals.c
    Ui/TitleScreen/CtfHost.c
    Ui/InGame/CtfHud.c
    Ui/InGame/SnailHud.c
    Ui/TitleScreen/Discord.c
    Ui/TitleScreen/Fullscreen.c
    Ui/TitleScreen/Gardn.c
    Ui/TitleScreen/Github.c
    Ui/TitleScreen/Inventory.c
    Ui/TitleScreen/Changelog.c
    Ui/TitleScreen/Legal.c
    Ui/TitleScreen/LevelBar.c
    Ui/TitleScreen/MobGallery.c
    Ui/TitleScreen/Settings.c
    Ui/TitleScreen/Squad.c
    Ui/Slider.c
    Ui/Text.c
    Ui/TextInput.c
    Ui/ToggleBox.c
    Ui/Tooltip/Petal.c
    Ui/Tooltip/Mob.c
    Ui/Tooltip/Squad.c
    Game.c
    Ctf.c
    Snail.c
    InputData.c
    Main.c
    Mobile.c
    Oauth2.c
    Platform.c
    Simulation.c
    Socket.c
    Storage.c
    ../Shared/Api.c
    ../Shared/Binary.c
    ../Shared/Component/Ai.c
    ../Shared/Component/Arena.c
    ../Shared/Component/Centipede.c
    ../Shared/Component/Drop.c
    ../Shared/Component/Flower.c
    ../Shared/Component/Health.c
    ../Shared/Component/Mob.c
    ../Shared/Component/Nest.c
    ../Shared/Component/Petal.c
    ../Shared/Component/Physical.c
    ../Shared/Component/PlayerInfo.c
    ../Shared/Component/Relations.c
    ../Shared/Component/Web.c
    ../Shared/Bitset.c
    # ../Shared/cJSON.c
    ../Shared/Crypto.c
    ../Shared/pb.c
    # ../Shared/Rivet.c
    ../Shared/SimulationCommon.c
    ../Shared/StaticData.c
    ../Shared/Ctf.c
    ../Shared/Utilities.c
    ../Shared/Vector.c
)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DRR_CLIENT")
set(CMAKE_C_COMPILER "clang")

if(DEBUG_BUILD)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -gdwarf-4")
    # add_compile_options(-fsanitize=address)
    # add_link_options(-fsanitize=address)
elseif(CALLGRIND_BUILD)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DNDEBUG -gdwarf-4 -DHSHG_NDEBUG -march=native")
else()
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O3 -ffast-math -DNDEBUG")
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
endif()

# The native build (iOS, macOS): the same game code as a static library, with CoreGraphics for
# the drawing and the app (Native/Host.h) for everything the browser did. -DRR_NATIVE=1
if (RR_NATIVE)
    list(REMOVE_ITEM SRCS DOM.c)
    list(APPEND SRCS Native/DomNative.c Native/Core.c Renderer/CoreGraphics.c)
    add_compile_definitions(RR_NATIVE=1)
    if(RR_API_URL)
        add_compile_definitions(RR_BASE_API_URL="${RR_API_URL}")
    endif()
    add_library(rrolf-core STATIC ${SRCS})
    target_include_directories(rrolf-core PUBLIC ..)
    if (RR_NATIVE_HARNESS)
        # a program that draws frames to PNG files without a window or a network, to see the
        # game without a phone: harness <out dir> <frames> <width> <height>
        add_executable(rrolf-harness Native/harness.c)
        target_link_libraries(rrolf-harness rrolf-core m "-framework CoreGraphics" "-framework CoreText" "-framework CoreFoundation" "-framework ImageIO")
    endif()
    return()
endif()

if (WASM_BUILD)
    set(CMAKE_C_COMPILER "emcc")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DWASM_BUILD")
    add_link_options(--closure=1 -sINITIAL_MEMORY=33554432 -sNO_EXIT_RUNTIME=1 -sEXPORTED_FUNCTIONS=_malloc,_free,_rr_discord_oauth2_on_log_in,_rr_crazygames_on_link,_rr_rivet_lobby_on_find,_rr_renderer_main_loop,_main,_rr_key_event,_rr_mouse_event,_rr_touch_event,_rr_wheel_event,_rr_paste_event,_rr_context_event,_rr_focus_event,_rr_on_socket_event_emscripten,_rr_on_play_reply,_rr_auth_on_response)
    set(SRCS ${SRCS} Renderer/Wasm.c)
else()
    set(SRCS ${SRCS} Renderer/Native.cc)
endif()

if(RIVET_BUILD)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DRIVET_BUILD")
endif()

if(PDEV)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DPDEV")
endif()

# a test site (test-server.sh): players log in on the real site, which hands a test
# login over to this one. TEST_LOGIN_URL is the page that does it
if(TEST_SITE)
    if(NOT TEST_LOGIN_URL)
        set(TEST_LOGIN_URL "https://game.parshwa.blog/link.html")
    endif()
    add_compile_definitions(RR_TEST_SITE RR_TEST_LOGIN_URL="${TEST_LOGIN_URL}")
endif()

# where the master server lives (see Shared/Api.h), e.g. https://api-game.example.com/
if(RR_API_URL)
    add_compile_definitions(RR_BASE_API_URL="${RR_API_URL}")
endif()

add_executable(rrolf-client ${SRCS})
set(CMAKE_EXECUTABLE_SUFFIX ".js")

if(NOT WASM_BUILD)
    target_link_libraries(rrolf-client websockets cairo curl)
endif()

target_link_libraries(rrolf-client m)
