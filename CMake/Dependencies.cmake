include(FetchContent)
set(LUMEN_DEPENDENCY_CACHE "" CACHE PATH "Optional directory of checksum-verified source archives")

function(lumen_dependency name archive url hash)
  if(LUMEN_DEPENDENCY_CACHE AND EXISTS "${LUMEN_DEPENDENCY_CACHE}/${archive}")
    set(url "${LUMEN_DEPENDENCY_CACHE}/${archive}")
  endif()
  FetchContent_Declare(${name} URL "${url}" URL_HASH "SHA256=${hash}" DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
endfunction()

set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_LIBRARY OFF CACHE BOOL "" FORCE)
set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
lumen_dependency(glm glm-1.0.1.tar.gz
  https://codeload.github.com/g-truc/glm/tar.gz/refs/tags/1.0.1
  9f3174561fd26904b23f0db5e560971cbf9b3cbda0b280f04d5c379d03bf234c)
lumen_dependency(nlohmann_json json-3.11.3.tar.gz
  https://codeload.github.com/nlohmann/json/tar.gz/refs/tags/v3.11.3
  0d8ef5af7f9794e3263480193c491549b2ba6cc74bb018906202ada498a79406)
lumen_dependency(lua lua-5.4.8.tar.gz https://www.lua.org/ftp/lua-5.4.8.tar.gz
  4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae)
FetchContent_MakeAvailable(glm nlohmann_json lua)

# Compile Lua as C++ so its protected errors unwind C++ bindings safely.
set(luaFiles lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo ldump
  lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes loslib
  lparser lstate lstring lstrlib ltable ltablib ltm lundump lutf8lib lvm lzio)
set(luaSources)
foreach(file IN LISTS luaFiles)
  list(APPEND luaSources "${lua_SOURCE_DIR}/src/${file}.c")
endforeach()
set_source_files_properties(${luaSources} PROPERTIES LANGUAGE CXX)
add_library(LumenLua STATIC ${luaSources})
target_include_directories(LumenLua SYSTEM PUBLIC "${lua_SOURCE_DIR}/src")
if(LUMEN_SANITIZERS AND NOT WIN32)
  target_compile_options(LumenLua PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
endif()
