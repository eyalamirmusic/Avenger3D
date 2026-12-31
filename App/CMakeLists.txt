# New .cpp files anywhere under App/ are picked up by themselves.
file(GLOB_RECURSE app_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

eacp_add_app(Avenger3D
        ${app_sources}
        BUNDLE_ID com.eyalamir.avenger3d
        DISPLAY_NAME "Avenger 3D"
        DESCRIPTION "A music video, remade in 3D."
        THREADS)

target_link_libraries(Avenger3D PRIVATE
        avenger-film
        MakeASound::MSamplerPlayer)
set_target_properties(Avenger3D PROPERTIES MACOSX_BUNDLE TRUE)

# Every file under Assets/ travels inside the app, read back by its name without
# folders (so names must be unique) with EACPModels::bundledAssetBytes.
file(GLOB_RECURSE assets CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/Assets/*")
list(FILTER assets EXCLUDE REGEX "/\\.[^/]*$")

if (assets)
    eacp_models_bundle_assets(Avenger3D ALL_PLATFORMS FILES ${assets})
endif ()

eacp_set_gui_subsystem(Avenger3D)
set_default_target_setting(Avenger3D)
