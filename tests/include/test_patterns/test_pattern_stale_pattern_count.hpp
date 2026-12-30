#pragma once

#include "test_pattern.hpp"

namespace pl::test {

    class TestPatternStalePatternCount : public TestPattern {
    public:
        TestPatternStalePatternCount(core::Evaluator *evaluator) : TestPattern(evaluator, "StalePatternCount") {
        }
        ~TestPatternStalePatternCount() override = default;

        void setup() override {
            m_capturedPattern.reset();

            // Destroys the pattern kept from the previous run after the evaluator already reset its pattern count
            m_runtime->addFunction({ "test" }, "release_previous", api::FunctionParameterCount::none(), [this](core::Evaluator *, const auto &) -> std::optional<core::Token::Literal> {
                m_capturedPattern.reset();

                return std::nullopt;
            });

            m_runtime->addFunction({ "test" }, "keep", api::FunctionParameterCount::exactly(1), [this](core::Evaluator *, const auto &params) -> std::optional<core::Token::Literal> {
                m_capturedPattern = params[0].toPattern();

                return std::nullopt;
            });
        }

        [[nodiscard]] std::string getSourceCode() const override {
            return R"(
                struct Value {
                    u8 a;
                };

                test::release_previous();

                Value value @ 0x00;
                test::keep(value);
            )";
        }

        [[nodiscard]] size_t repeatTimes() const override {
            return 3;
        }

        [[nodiscard]] bool runChecks(const std::vector<std::shared_ptr<ptrn::Pattern>> &patterns) const override {
            wolv::util::unused(patterns);

            if (m_capturedPattern == nullptr)
                return false;

            m_capturedPattern.reset();

            return m_runtime->getCreatedPatternCount() < 16;
        }

    private:
        mutable std::shared_ptr<ptrn::Pattern> m_capturedPattern;
    };

}
