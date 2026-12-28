# Control plugin: the VISE SDK's own sdk-consumer example (plugin.cpp),
# copied verbatim from the SDK zip (examples/sdk-consumer/). It only
# registers a tick and logs. If vise-sdk-host.exe crashes on THIS plugin
# too (same exit -1073740791), the offline host itself is broken as a
# gate and the crash is not caused by MuseSound3DBox code.
cmake_minimum_required(VERSION 3.24)
project(VISEControl LANGUAGES CXX)
find_package(VISE CONFIG REQUIRED)
add_library(control MODULE plugin.cpp)
target_link_libraries(control PRIVATE vise::sdk_cpp)
target_compile_features(control PRIVATE cxx_std_20)
set_target_properties(control PROPERTIES PREFIX "" SUFFIX ".asi" OUTPUT_NAME "control")
