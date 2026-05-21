cmake_minimum_required(VERSION 3.14)
project(lru VERSION 1.0.0 LANGUAGES CXX)

# C++ 표준 설정
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# compile_commands.json 자동 생성 (clangd, IDE용)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 옵션: examples와 tests를 끌 수 있게
option(LRU_BUILD_EXAMPLES "Build examples" ON)
option(LRU_BUILD_TESTS "Build tests" ON)

# ---------------------------------------------------------------------------
# 1. 라이브러리 타겟 (헤더-온리)
# ---------------------------------------------------------------------------
add_library(lru INTERFACE)
add_library(lru::lru ALIAS lru)  # 외부에서 lru::lru로 쓸 수 있게

target_include_directories(lru INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(lru INTERFACE cxx_std_17)

# ---------------------------------------------------------------------------
# 2. Examples
# ---------------------------------------------------------------------------
if(LRU_BUILD_EXAMPLES)
    add_executable(basic examples/basic.cpp)
    target_link_libraries(basic PRIVATE lru::lru)
endif()

# ---------------------------------------------------------------------------
# 3. Tests (GoogleTest)
# ---------------------------------------------------------------------------
if(LRU_BUILD_TESTS)
    enable_testing()

    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.14.0
    )
    # Windows에서 런타임 라이브러리 충돌 방지
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(test_lru tests/test_lru.cpp)
    target_link_libraries(test_lru PRIVATE lru::lru GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(test_lru)
endif()

# ---------------------------------------------------------------------------
# 4. Install
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# 헤더 설치
install(DIRECTORY include/lru
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# 타겟 설치
install(TARGETS lru
    EXPORT lruTargets
)

# Export 설정
install(EXPORT lruTargets
    FILE lruTargets.cmake
    NAMESPACE lru::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/lru
)

# Config 파일 생성
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/lruConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/lruConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/lru
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/lruConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/lruConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/lruConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/lru
)
.cache
