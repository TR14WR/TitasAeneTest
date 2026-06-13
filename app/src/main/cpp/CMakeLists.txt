cmake_minimum_required(VERSION 3.22.1)

project("titasaene")

add_library(titasaene SHARED
        main.cpp
        JniBridge.cpp
        JniUi.cpp
        UiCommands.cpp
        AndroidOut.cpp
        NativeConfig.cpp
        RendererCore.cpp
        RendererDraw.cpp
        RendererWorld.cpp
        RendererPlayer.cpp
        RendererCombat.cpp
        GameInput.cpp
        HexGrid.cpp
        Items.cpp
        RoomTree.cpp
        Shader.cpp
        TextureAsset.cpp
        Utility.cpp)

find_package(game-activity REQUIRED CONFIG)

set(CMAKE_SHARED_LINKER_FLAGS
        "${CMAKE_SHARED_LINKER_FLAGS} -u Java_com_google_androidgamesdk_GameActivity_initializeNativeCode")

target_link_libraries(titasaene
        game-activity::game-activity_static
        EGL
        GLESv3
        jnigraphics
        android
        log)
