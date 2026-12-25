#pragma once

#include "test_pattern.hpp"

namespace pl::test {

    class TestPatternInclude : public TestPattern {
    public:
        TestPatternInclude(core::Evaluator *evaluator) : TestPattern(evaluator, "Include") {
        }
        ~TestPatternInclude() override = default;

        [[nodiscard]] std::string getSourceCode() const override {
            return R"(
                #include <A>
                #include <Guarded>

                fn main() {
                    a();
                    b();
                    c();
                    guarded();
                };
            )";
        }
    };

    class TestPatternIncludeRecursion : public TestPattern {
    public:
        TestPatternIncludeRecursion(core::Evaluator *evaluator) : TestPattern(evaluator, "IncludeRecursion", Mode::Failing) {
        }
        ~TestPatternIncludeRecursion() override = default;

        [[nodiscard]] std::string getSourceCode() const override {
            return R"(
                #include <Loop>
            )";
        }
    };

}