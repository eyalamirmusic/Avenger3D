# Everything the film is made of, apart from the app's window and command line.
# New .cpp files anywhere under Film/ are picked up by themselves.
file(GLOB_RECURSE film_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

# Stages and takes register themselves from static objects that nothing refers
# to. A linker leaves such files out of a static library, so this is an object
# library: whatever links it directly gets every file.
add_library(avenger-film OBJECT ${film_sources})

target_include_directories(avenger-film PUBLIC "${PROJECT_SOURCE_DIR}")
target_link_libraries(avenger-film PUBLIC
        eacp-models
        eacp-models-render
        MakeASound::Devices
        MakeASound::Files
        MakeASound::MSampler
        MakeASoundDSP)
set_default_target_setting(avenger-film)
