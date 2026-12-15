#pragma once

#include "test_pattern.hpp"

namespace pl::test {

    class TestPatternFindSequence : public TestPattern {
    public:
        TestPatternFindSequence(core::Evaluator *evaluator) : TestPattern(evaluator, "FindSequence") {
        }
        ~TestPatternFindSequence() override = default;

        [[nodiscard]] std::string getSourceCode() const override {
            return R"(
                // The test data starts with 89 50 4E 47 0D 0A 1A 0A
                std::assert(builtin::std::mem::find_sequence_in_range(0, 0, 4, 0x47) == 3, "Last byte of the range not found");
                std::assert(builtin::std::mem::find_sequence_in_range(0, 0, 5, 0x47, 0x0D) == 3, "Sequence ending at the end of the range not found");

                // Bytes past the end of the range were never read and must not match
                std::assert(builtin::std::mem::find_sequence_in_range(0, 0, 4, 0x00) == -1, "Matched a byte past the end of the range");
                std::assert(builtin::std::mem::find_sequence_in_range(0, 0, 4, 0x47, 0x00) == -1, "Matched a sequence running past the end of the range");

                // 0x50 occurs 7 times below 0x1004. The last 4 bytes of that range are read as a second, short block,
                // which must not be searched past what was read into it
                std::assert(builtin::std::mem::find_sequence_in_range(6, 0, 0x1004, 0x50) == 0xD83, "Last occurrence in the range not found");
                std::assert(builtin::std::mem::find_sequence_in_range(7, 0, 0x1004, 0x50) == -1, "Matched leftover bytes of the previous block");

                // Sequences crossing a block boundary and ending at the end of the data
                std::assert(builtin::std::mem::find_sequence_in_range(0, 0, 0x2000, 0x68, 0xB6, 0x31, 0x53, 0xEB, 0x96, 0xE8, 0x1C) == 0xFFC, "Sequence crossing a block boundary not found");
                std::assert(builtin::std::mem::find_sequence_in_range(0, 0, builtin::std::mem::size(), 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82) == builtin::std::mem::size() - 8, "Sequence at the end of the data not found");
            )";
        }
    };

}
