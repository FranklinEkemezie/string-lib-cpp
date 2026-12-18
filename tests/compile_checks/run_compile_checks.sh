#!/bin/sh
CXX="${CXX:-g++}"
CXXFLAGS="-I src -std=c++23 -Wall -Wextra -Wpedantic -fsyntax-only"

echo "=== Compile-Time Specification & Header Checks ==="
failed=0

run_expect_compile() {
    name="$1"
    file="$2"
    if $CXX $CXXFLAGS "$file" 2>/dev/null; then
        echo "  [PASS] $name (compiled as expected)"
    else
        echo "  [FAIL] $name (failed to compile - see diagnostic below)"
        $CXX $CXXFLAGS "$file" 2>&1 | head -n 8 | sed 's/^/    /'
        failed=1
    fi
}

run_expect_reject() {
    name="$1"
    file="$2"
    if $CXX $CXXFLAGS "$file" 2>/dev/null; then
        echo "  [FAIL] $name (compiled when it should have been rejected by the interface!)"
        failed=1
    else
        echo "  [PASS] $name (properly rejected at compile time)"
    fi
}

run_expect_compile "Header double-include guard (String.cppm)" "tests/compile_checks/double_include_check.cpp"
run_expect_compile "Ordering comparison operator<=> / < (TRS 4.7)" "tests/compile_checks/ordering_spaceship_check.cpp"
run_expect_compile "Stream output operator<< (TRS 4.7)" "tests/compile_checks/stream_output_check.cpp"
run_expect_reject  "Const String operator[] prevents mutation (TRS 6)" "tests/compile_checks/const_subscript_mutation_check.cpp"
run_expect_reject  "Ownership-taking String(char*) constructor is private (TRS 4.1)" "tests/compile_checks/ownership_constructor_private_check.cpp"

exit $failed
