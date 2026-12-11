# Pure C game core (no ESP-IDF headers): sensors, cave, run, menus, sound,
# save and rendering. Also built on the laptop by tests/ and host/.
file(GLOB CORE_SRCS "src/*.c" "assets/*.c")
idf_component_register(SRCS ${CORE_SRCS}
                       INCLUDE_DIRS "include")
