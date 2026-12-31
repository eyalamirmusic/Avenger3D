find_package(NanoTest REQUIRED)

# New .cpp files anywhere under Tests/ are picked up by themselves.
file(GLOB_RECURSE test_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

nano_add_executable(Avenger3DTests
        SOURCES ${test_sources}
        TARGETS avenger-film)
target_compile_definitions(Avenger3DTests PRIVATE
        AVENGER3D_ASSETS_DIR="${PROJECT_SOURCE_DIR}/Assets")
set_default_target_setting(Avenger3DTests)
