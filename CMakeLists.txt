cmake_minimum_required(VERSION 3.16)
project(BitboardEngine
    VERSION 1.0.0
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

option(CHESS_BUILD_GUI "Build the Raylib graphical application" OFF)
option(CHESS_BUILD_TESTS "Build engine validation tests" ON)
option(CHESS_ENABLE_ASAN "Build with AddressSanitizer" OFF)

if(CHESS_ENABLE_ASAN)
  if(MSVC)
    add_compile_options(/fsanitize=address)
    add_link_options(/fsanitize=address)
  else()
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
  endif()
endif()

function(add_engine_module targetName moduleFolder)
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

add_engine_module(utils Utils)
add_engine_module(exceptions Exceptions)
add_engine_module(attacks Attacks)
add_engine_module(board Board)
add_engine_module(movegen MoveGen)
add_engine_module(makemove MakeMove)
add_engine_module(eval Eval)
add_engine_module(search Search)
add_engine_module(uci UCI)
add_engine_module(lichess LichessCommunicator)
add_engine_module(players Players)
add_engine_module(game Game)
add_engine_module(serialization Serialization)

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

add_executable(perft tests/perft.cpp)
target_link_libraries(perft PRIVATE movegen makemove board attacks)

add_executable(foundation_tests tests/foundation.cpp)
target_link_libraries(foundation_tests PRIVATE game players board movegen makemove attacks serialization)

add_executable(lazy_smp_benchmark benchmarks/lazy_smp.cpp)
target_link_libraries(lazy_smp_benchmark PRIVATE search board attacks)

if(CHESS_BUILD_TESTS)
  include(CTest)
  add_test(NAME perft_start_position_depth_5 COMMAND perft 5)
  add_test(NAME project_foundations COMMAND foundation_tests)
endif()

if(CHESS_BUILD_GUI)
  find_package(raylib CONFIG REQUIRED)

  add_executable(chess_gui
    main.cpp
    Gui/local_screen.cpp
    Gui/lichess_screen.cpp
  )

  if(TARGET raylib)
    target_link_libraries(chess_gui PRIVATE raylib)
  elseif(TARGET raylib::raylib)
    target_link_libraries(chess_gui PRIVATE raylib::raylib)
  else()
    message(FATAL_ERROR "The Raylib package did not provide a raylib target.")
  endif()

  target_link_libraries(chess_gui PRIVATE
    game
    lichess
    search
    uci
    board
    attacks
  )

  add_custom_command(TARGET chess_gui POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${CMAKE_CURRENT_SOURCE_DIR}/assets"
      "$<TARGET_FILE_DIR:chess_gui>/assets"
  )
endif()