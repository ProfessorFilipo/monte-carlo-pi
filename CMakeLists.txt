cmake_minimum_required(VERSION 3.16)
project(monte_carlo_pi C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_compile_options(-Wall -Wextra -O2)

# V0 - serial
add_executable(v0_serial src/v0_serial.c)

# V1 - processos (fork + pipe)
add_executable(v1_fork_pipe src/v1_fork_pipe.c)

# V2 - threads com slots privados
add_executable(v2_threads src/v2_threads.c)
target_link_libraries(v2_threads PRIVATE Threads::Threads)

# V3a - threads SEM protecao (race condition).
# Compilado com -O0 de proposito: mantem o foco didatico na
# intercalacao entre threads, nao em otimizacoes do compilador.
add_executable(v3a_race_condition src/v3a_race_condition.c)
target_link_libraries(v3a_race_condition PRIVATE Threads::Threads)
target_compile_options(v3a_race_condition PRIVATE -O0)

# V3b - threads COM mutex (corrigida)
add_executable(v3b_mutex_fixed src/v3b_mutex_fixed.c)
target_link_libraries(v3b_mutex_fixed PRIVATE Threads::Threads)
