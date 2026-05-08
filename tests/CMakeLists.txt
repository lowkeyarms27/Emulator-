add_executable(gb_tests
    test_cpu.cpp
    test_mmu.cpp
    test_ppu.cpp
    test_cartridge.cpp
)
target_link_libraries(gb_tests PRIVATE gb_core Catch2::Catch2WithMain)
include(CTest)
include(Catch)
catch_discover_tests(gb_tests)
