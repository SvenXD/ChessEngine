cmake_minimum_required(VERSION 3.16)
project(BitboardEngine
    VERSION 1.0.0
)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

function(addEngineModule targetName moduleFolder)
  file(GLOB MODULE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/${moduleFolder}/*.cpp"
  )

  if(MODULE_SOURCES)
    add_library(${targetName} STATIC ${MODULE_SOURCES})
    target_include_directories(${targetName} PUBLIC
      "${CMAKE_CURRENT_SOURCE_DIR}"
      "${CMAKE_CURRENT_SOURCE_DIR}/${moduleFolder}"
    )
  else()
    add_library(${targetName} INTERFACE)
    target_include_directories(${targetName} INTERFACE
      "${CMAKE_CURRENT_SOURCE_DIR}"
      "${CMAKE_CURRENT_SOURCE_DIR}/${moduleFolder}"
    )
  endif()
endfunction()

addEngineModule(utils Utils)
addEngineModule(exceptions Exceptions)
addEngineModule(attacks Attacks)
addEngineModule(board Board)
addEngineModule(movegen MoveGen)
addEngineModule(makemove MakeMove)
addEngineModule(eval Eval)
addEngineModule(search Search)
addEngineModule(uci UCI)
addEngineModule(lichess LichessCommunicator)

target_link_libraries(board PUBLIC attacks utils)
target_link_libraries(movegen PUBLIC board attacks)
target_link_libraries(makemove PUBLIC board utils)
target_link_libraries(eval PUBLIC board utils)
target_link_libraries(search PUBLIC eval movegen makemove board attacks Threads::Threads)
target_link_libraries(uci PUBLIC search movegen makemove board attacks)
target_link_libraries(lichess PUBLIC uci search exceptions)

add_executable(maintest maintest.cpp)
target_link_libraries(maintest PRIVATE lichess exceptions attacks search)