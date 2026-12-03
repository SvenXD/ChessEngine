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
addEngineModule(players Players)
addEngineModule(game Game)
addEngineModule(serialization Serialization)

target_link_libraries(board PUBLIC attacks utils)
target_link_libraries(movegen PUBLIC board attacks)
target_link_libraries(makemove PUBLIC board utils)
target_link_libraries(eval PUBLIC board utils)
target_link_libraries(search PUBLIC eval movegen makemove board attacks serialization Threads::Threads)
target_link_libraries(uci PUBLIC search movegen makemove board attacks)
target_link_libraries(lichess PUBLIC uci search exceptions)
target_link_libraries(players PUBLIC board lichess)
target_link_libraries(serialization PUBLIC exceptions)
target_link_libraries(game PUBLIC players board movegen makemove)

add_executable(chess_uci Apps/uci_main.cpp)
target_link_libraries(chess_uci PRIVATE uci search)

add_executable(perft benchmarks/perft.cpp)
target_link_libraries(perft PRIVATE movegen makemove board attacks)

add_executable(lazy_smp_benchmark benchmarks/lazy_smp.cpp)
target_link_libraries(lazy_smp_benchmark PRIVATE search board attacks)

add_executable(chess_gui
  main.cpp
  Gui/local_screen.cpp
  Gui/lichess_screen.cpp
)

target_compile_options(chess_gui PRIVATE "-IC:/raylib/raylib/src")
target_link_options(chess_gui PRIVATE "-LC:/raylib/raylib/src")

target_link_libraries(chess_gui PRIVATE
  game
  lichess
  search
  uci
  board
  attacks
  raylib
  opengl32
  gdi32
  winmm
)

add_custom_command(TARGET chess_gui POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    "$<TARGET_FILE_DIR:chess_gui>/assets"
)