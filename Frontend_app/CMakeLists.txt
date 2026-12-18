add_executable(Frontend_app WIN32 app.cpp "httplib.h")

target_compile_definitions(Frontend_app PRIVATE UNICODE _UNICODE)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET Frontend_app PROPERTY CXX_STANDARD 20)
endif()

if(MSVC)
    target_compile_options(Frontend_app PRIVATE /utf-8)
endif()