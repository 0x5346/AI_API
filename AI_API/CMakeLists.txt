# CMakeList.txt: projekt CMake dla elementu AI_API, dołącz źródło i zdefiniuj
# tutaj logikę specyficzną dla projektu.
#

# Dodaj źródło do pliku wykonywalnego tego projektu.
add_executable (AI_API "AI_API.cpp" "AI_API.h"  "dron_driver.cpp" "dron_driver.h" "httplib.h")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET AI_API PROPERTY CXX_STANDARD 20)
endif()

# TODO: Dodaj testy i zainstaluj elementy docelowe w razie potrzeby.
