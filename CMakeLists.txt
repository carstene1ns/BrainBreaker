cmake_minimum_required(VERSION 3.18...4.0)

project(BrainBreaker VERSION 1.0.0
	HOMEPAGE_URL https://github.com/carstene1ns/brainbreaker
	DESCRIPTION "Simple match game reimplementation"
	LANGUAGES C)

include(GNUInstallDirs)

option(WITH_SANITIZERS "Build with enabled sanitizers (default is OFF)" OFF)
if(WITH_SANITIZERS)
	add_definitions(-fsanitize=undefined -fsanitize=address)
	add_link_options(-fsanitize=undefined -fsanitize=address)
endif()

option(DEBUG "Turn on debugging (default is OFF)" OFF)
if(DEBUG)
	add_compile_definitions(DEBUG)
	add_compile_options(-Wall)
else()
	add_compile_definitions(NDEBUG)
endif()

find_package(SDL3 3.2.0 REQUIRED CONFIG REQUIRED COMPONENTS SDL3)

set(SOURCES src/main.c)
add_executable(bb ${SOURCES})
target_include_directories(bb PRIVATE src)
target_compile_features(bb PRIVATE c_std_23)
target_compile_definitions(bb PRIVATE
	PROJECT_NAME="${PROJECT_NAME}" PROJECT_DESCRIPTION="${PROJECT_DESCRIPTION}"
	PROJECT_VERSION="${PROJECT_VERSION}" PROJECT_HOMEPAGE="${PROJECT_HOMEPAGE_URL}"
	$<$<BOOL:${DEBUG_LOG}>:DEBUG_LOG>)
target_link_libraries(bb PRIVATE SDL3::SDL3)

install(TARGETS bb
	RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

add_custom_target(source-format
	COMMAND astyle -v --options=none --suffix=none --style=attach --max-code-length=100
		--break-after-logical --indent=tab=4 --indent-namespaces --indent-switches
		--unpad-paren --pad-oper --pad-header --pad-comma --align-pointer=name
		--keep-one-line-statements --keep-one-line-blocks --squeeze-lines=2 ${SOURCES}
	WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
	COMMENT "Applying source code format..." VERBATIM)
