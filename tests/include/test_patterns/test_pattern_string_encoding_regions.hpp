#pragma once

#include "test_pattern.hpp"

#include <pl/pattern_language.hpp>

namespace pl::test {

    /**
     * @brief Checks the string encoding snapshot that PatternLanguage publishes after a run
     */
    class TestPatternStringEncodingRegions : public TestPattern {
    public:
        TestPatternStringEncodingRegions(core::Evaluator *evaluator) : TestPattern(evaluator, "StringEncodingRegions") {
        }
        ~TestPatternStringEncodingRegions() override = default;

        [[nodiscard]] std::string getSourceCode() const override {
            return R"(
                #pragma encoding ascii

                union Names {
                    char shortName[4];
                    char longName[8];
                };

                struct Entry {
                    u8 id;
                    char name[3];
                };

                struct StaticEntry {
                    u8 id;
                    char name[3];
                } [[static]];

                Names names @ 0x00;
                Entry entries[3] @ 0x10;
                StaticEntry staticEntries[3] @ 0x30;
                char marked[4] @ 0x20 [[encoding("latin1")]];
            )";
        }

        [[nodiscard]] bool runChecks(const std::vector<std::shared_ptr<ptrn::Pattern>> &patterns) const override {
            wolv::util::unused(patterns);

            const auto expect = [this](u64 address, u64 size, const std::optional<std::string> &encoding) {
                const auto result = m_runtime->findStringEncoding(address, size);
                if (result == encoding)
                    return true;

                fmt::print("findStringEncoding(0x{:02X}, {}) returned {}\n", address, size, result.value_or("nothing"));
                return false;
            };

            // Two union members share an address, so the size picks one.
            bool result = expect(0x00, 4, "ascii") && expect(0x00, 8, "ascii") && expect(0x00, 5, std::nullopt);

            // Every entry of an array of structs has its own string, also for a static array.
            result = result && expect(0x11, 3, "ascii") && expect(0x15, 3, "ascii") && expect(0x19, 3, "ascii");
            result = result && expect(0x31, 3, "ascii") && expect(0x35, 3, "ascii") && expect(0x39, 3, "ascii");

            result = result && expect(0x20, 4, "latin1");

            return result && m_runtime->getStringEncodingRegions()->size() == 9;
        }
    };

}
