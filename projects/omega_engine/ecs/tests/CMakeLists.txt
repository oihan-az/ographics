add_executable(omega_ecs_tests ecs_tests.cpp)

target_compile_features(omega_ecs_tests PRIVATE cxx_std_20)
target_link_libraries(omega_ecs_tests PRIVATE omega_ecs::omega_ecs)

add_test(NAME omega_ecs_tests COMMAND omega_ecs_tests)
