# EXECUTABLE PROJECT - SortNetSAT

# === Create Executable ===
add_executable(SortNetSAT "main.cpp"   "Timer.h"   "Prefixes/prefixes.h" "Prefixes/prefixes.cpp"   "Prefixes/WindowMinimizer.h" "Prefixes/WindowMinimizer.cpp" "FormulaGenerator.h" "FormulaGenerator.cpp" "Solvers/Expression.h" "Solvers/Expression.cpp" "Solvers/clause.h" "Solvers/clause.cpp" "SimpleExtender.h" "SimpleExtender.cpp" "Extender.h" "Extender.cpp"   "IncrementalExtender.h" "IncrementalExtender.cpp" "Prefixes/PrefixGenerator.h" "Prefixes/PrefixGenerator.cpp" "Prefixes/PrefixDescriptor.h" "Prefixes/PrefixDescriptor.cpp" "Prefixes/IsomorphicOutputSet.cpp" "Prefixes/IsomorphicOutputSet.h" "Prefixes/fastcanonize.cpp" "Prefixes/fastcanonize.h" "Prefixes/gicanonize.cpp" "Prefixes/gicanonize.h" "BulkChecker.h" "BulkChecker.cpp" "Prefixes/IntersectionMaximizer.h" "Prefixes/IntersectionMaximizer.cpp" "MoietyBuilder.h" "MoietyBuilder.cpp" "MoietyPruner.cpp" "MoietyPruner.h"   "PrefixSet.cpp" "PrefixSet.h" "VariableFamily.cpp" "VariableFamily.h"   "SimpleMoietyPruner.h" "SimpleMoietyPruner.cpp"     "BuilderTester.h" "BuilderTester.cpp" "Solvers/SatSolver.h" "Solvers/SatSolver.cpp" "Solvers/MinisatSolver.h" "Solvers/MinisatSolver.cpp" "Solvers/solverconfig.h" "Solvers/CadicalSolver.h" "Solvers/CadicalSolver.cpp")

# === Libraries ===
find_package(sortnetutils REQUIRED)
target_link_libraries(SortNetSAT PUBLIC sortnetutils::sortnetutils)

find_package(subsumption REQUIRED)
target_link_libraries(SortNetSAT PUBLIC subsumption::subsumption)

find_package(minisat REQUIRED)
target_link_libraries(SortNetSAT PUBLIC minisat::minisat)

find_package(bliss REQUIRED)
target_link_libraries(SortNetSAT PUBLIC bliss::bliss)

find_package(Threads REQUIRED)
target_link_libraries(SortNetSAT PUBLIC Threads::Threads)

target_link_libraries(SortNetSAT PUBLIC cadical)

# === Feature Enables ===
target_include_directories(SortNetSAT PRIVATE ".")
if (SNS_MSVC_STATIC_RUNTIME)
    set_property(TARGET SortNetSAT PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
target_compile_features(SortNetSAT PRIVATE cxx_std_23)
enable_ipo(SortNetSAT)
set_arch(SortNetSAT)

set(HAMILTON OFF CACHE BOOL "Link dynamically against the standard library on Hamilton")
if (UNIX)
    set_target_properties(SortNetSAT PROPERTIES
		BUILD_RPATH "/apps/developers/compilers/llvm/20.1.8/1/default/lib/x86_64-unknown-linux-gnu"
	)
endif()