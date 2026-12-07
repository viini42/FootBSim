---
name: new-test
description: Write or extend GoogleTest/GoogleMock unit tests for existing C++ code, covering happy paths, error paths and edge cases. Use when the user asks to add tests, increase coverage, write a regression test for a bug, or test a class or function.
argument-hint: "<class, function or file to test> [specific behaviour or bug]"
---

# New test

Write tests for `$ARGUMENTS` with GoogleTest (fetched through CMake `FetchContent`; never
install it system-wide or vendor it).

## Steps

1. **Read the code under test** and its header doc comments. List its observable behaviours:
   return values, error cases (`std::expected` errors, thrown exceptions), state changes,
   and calls to collaborators.

2. **Plan the cases** before writing code. For each behaviour, cover:
   - the happy path
   - every error enumerator and exception path
   - boundaries: `0`, `-1`, `std::numeric_limits<T>::min()/max()`, empty
     containers/strings, a single element, very large inputs
   - invariants after a failed operation (did the state stay unchanged?)

3. **Pick the file**: `tests/footbsim/<sub>/<stem>_test.cpp` for `lib/footbsim/src/<sub>/<stem>.cpp`,
   or `tests/<app>/<stem>_test.cpp` for `apps/<app>/src/<stem>.cpp`. If you create it, add it,
   sorted, to the `add_executable(...)` in that folder's `CMakeLists.txt`
   (`footbsim_lib_tests` or `footbsim_<app>_tests`).

4. **Write the tests** using this structure:
   ```cpp
   #include "fbs/<path>/<stem>.hpp" // own header first

   #include <gmock/gmock.h> // only if matchers or mocks are used
   #include <gtest/gtest.h>
   // No STL includes here: add them to tests/<target>/pch.hpp.

   namespace // anonymous only: never reopen fbs in tests
   {
     class <Unit>Test : public ::testing::Test
     {
     protected:
       fbs::<Unit> m_sut{};
     };

     TEST_F(<Unit>Test, <BehaviourAsSentence>)
     {
       // Arrange

       // Act
       const fbs::<Unit>::Result result{ m_sut.DoThing(42) };

       // Assert
       ASSERT_TRUE(result.has_value());
       EXPECT_EQ(*result, 84);
     }
   } // namespace
   ```
   - Use `TEST` for free functions and `TEST_F` when you need shared setup.
     Use `TEST_P` + `INSTANTIATE_TEST_SUITE_P` for tables of inputs.
   - Use `ASSERT_*` before anything that would crash if it failed (dereferencing
     `expected`/`optional`/pointers), `EXPECT_*` otherwise.
   - Use gmock matchers (`ElementsAre`, `HasSubstr`, `Field`, ...) for readable
     container/struct assertions.
   - Mock interfaces with `MOCK_METHOD(ret, name, (args), (const, override));`. Put
     reusable mocks in `tests/<target>/mocks/mock_<stem>.hpp`.
   - Use `EXPECT_THROW`/`EXPECT_NO_THROW` only for APIs documented to throw.
   - Tests that need files write them in a folder of their own under `testing::TempDir()`,
     named after the test, created in `SetUp` and removed in `TearDown`.
   - Use death tests (`EXPECT_DEATH`) for `FBS_ASSERT` contract violations, in a
     `<Unit>DeathTest` suite guarded by `#ifdef FBS_DEBUG` (asserts are compiled out
     in release).
   - Test code follows the C++ rules too: spelled types (no `auto` for call results), brace
     init, `const` locals, at most 4 nesting levels.

5. **Rules**: tests are deterministic (no sleeps, network, wall clock, random seeds without
   fixing them, or shared mutable globals) and independent of execution order. Don't
   discard `[[nodiscard]]` results; assert on them. Don't put logic (loops/ifs) in test
   bodies; parameterise instead.

6. **For a bug fix:** write the test first, run it, and **show that it fails**. Then fix the
   code and show that it passes.

7. **Run** the tests: `cmake --build --preset clang-debug && ctest --preset clang-debug -R <Unit>Test`,
   then the `verify` skill. Don't run a formatter, since formatting happens at commit time. Report what each new test covers.
