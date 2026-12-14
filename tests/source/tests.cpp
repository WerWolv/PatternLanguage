#include <array>

#include "test_patterns/test_pattern_placement.hpp"
#include "test_patterns/test_pattern_structs.hpp"
#include "test_patterns/test_pattern_unions.hpp"
#include "test_patterns/test_pattern_enums.hpp"
#include "test_patterns/test_pattern_literals.hpp"
#include "test_patterns/test_pattern_padding.hpp"
#include "test_patterns/test_pattern_succeeding_assert.hpp"
#include "test_patterns/test_pattern_failing_assert.hpp"
#include "test_patterns/test_pattern_bitfields.hpp"
#include "test_patterns/test_pattern_math.hpp"
#include "test_patterns/test_pattern_match.hpp"
#include "test_patterns/test_pattern_rvalues.hpp"
#include "test_patterns/test_pattern_namespaces.hpp"
#include "test_patterns/test_pattern_extra_semicolon.hpp"
#include "test_patterns/test_pattern_pointers.hpp"
#include "test_patterns/test_pattern_arrays.hpp"
#include "test_patterns/test_pattern_nested_structs.hpp"
#include "test_patterns/test_pattern_attributes.hpp"
#include "test_patterns/test_pattern_struct_inheritance.hpp"
#include "test_patterns/test_pattern_doc_comments.hpp"
#include "test_patterns/test_pattern_strings.hpp"
#include "test_patterns/test_pattern_unicode_escapes.hpp"
#include "test_patterns/test_pattern_include.hpp"
#include "test_patterns/test_pattern_import.hpp"
#include "test_patterns/test_pattern_pragmas.hpp"
#include "test_patterns/test_pattern_pragmas_pr249.hpp"
#include "test_patterns/test_pattern_pragmas_fail.hpp"
#include "test_patterns/test_pattern_format.hpp"
#include "test_patterns/test_pattern_rvalues_assignment_in_struct.hpp"
#include "test_patterns/test_pattern_template_parameters_scope.hpp"
#include "test_patterns/test_pattern_typenameof.hpp"
#include "test_patterns/test_pattern_custom_builtin_type.hpp"
#include "test_patterns/test_pattern_using.hpp"
#include "test_patterns/test_pattern_heap_lifetime.hpp"
#include "test_patterns/test_pattern_flattening.hpp"
#include "test_patterns/test_pattern_language_semantics.hpp"
#include "test_patterns/test_pattern_extended_semantics.hpp"
#include "test_patterns/test_pattern_error_semantics.hpp"
#include "test_patterns/test_pattern_dollar.hpp"
#include "test_patterns/test_pattern_section_statements.hpp"
#include "test_patterns/test_pattern_in_variable_defaults.hpp"
#include "test_patterns/test_pattern_set_entries_sorted_consistency.hpp"
#include "test_patterns/test_pattern_allowed_redefinitions.hpp"
#include "test_patterns/test_pattern_read_string.hpp"
#include "test_patterns/test_pattern_out_variables.hpp"

static pl::core::Evaluator s_evaluator;

std::array Tests = {
    TEST(Placement),
    TEST(Structs),
    TEST(Unions),
    TEST(Enums),
    TEST(Literals),
    TEST(Padding),
    TEST(DocComments),
    TEST(Strings),
    TEST(UnicodeEscapes),
    TEST(UnicodeEscapeSurrogateFail),
    TEST(UnicodeEscapeOutOfRangeFail),
    TEST(UnicodeEscapeBadDigitFail),
    TEST(UnicodeEscapeShortFail),
    TEST(UnicodeEscapeInCharFail),
    TEST(HexEscapeBadDigitFail),
    TEST(HexEscapeShortFail),
    TEST(UnknownEscapeFail),
    TEST(SucceedingAssert),
    TEST(FailingAssert),
    TEST(Bitfields),
    TEST(ReversedBitfields),
    TEST(Math),
    TEST(Matching),
    TEST(RValues),
    TEST(Namespaces),
    TEST(Include),
    TEST(Import),
    TEST(ExtraSemicolon),
    TEST(Pointers),
    TEST(Arrays),
    TEST(NestedStructs),
    TEST(Attributes),
    TEST(StructInheritance),
    TEST(Pragmas),
    TEST(PragmasIssue249),
    TEST(PragmasFail),
    TEST(Format),
    TEST(RValuesAssignmentInStruct),
    TEST(TemplateParametersScope),
    TEST(TypeNameOf),
    TEST(CustomBuiltinType),
    TEST(Using),
    TEST(HeapLifetime),
    TEST(Flattening),
    TEST(ExpressionSemantics),
    TEST(ControlFlowSemantics),
    TEST(FunctionSemantics),
    TEST(LocalStorageSemantics),
    TEST(StringSemantics),
    TEST(TypeOperatorSemantics),
    TEST(EnumSemantics),
    TEST(NamespaceSemantics),
    TEST(ArrayAlgorithmSemantics),
    TEST(AliasAggregateSemantics),
    TEST(DivisionByZeroFail),
    TEST(ModuloByZeroFail),
    TEST(ArrayOutOfBoundsFail),
    TEST(ConstAssignmentFail),
    TEST(AmbiguousMatchFail),
    TEST(NegativeStringRepeatFail),
    TEST(InvalidStringOperandFail),
    TEST(TooFewArgumentsFail),
    TEST(UndefinedFunctionFail),
    TEST(DuplicateVariableFail),
    TEST(StaticArrayRangeOverflowFail),
    TEST(Dollar),
    TEST(SectionStatements),
    TEST(InVariableDefault),
    TEST(InVariableOverride),
    TEST(SetEntriesSortedConsistency),
    TEST(VarRedeclarationFail),
//    TEST(VarRedeclarationInFuncFail),
    TEST(ArrayVarRedeclarationFail),
    TEST(PointerVarRedeclarationFail),
    TEST(MultiVarRedeclarationFail),
//    TEST(MultiVarMixRedeclarationFail),
    TEST(StructMemberRedeclarationFail),
    TEST(UnionMemberRedeclarationFail),
//    TEST(EnumMemberRedeclarationFail),
    TEST(BitfieldMemberRedeclarationFail),
//    TEST(BitfieldArrayMemberRedeclarationFail),
    TEST(TemplateParamRedeclarationFail),
    TEST(NonTypeTemplateParamRedeclarationFail),
    TEST(FuncRedeclarationFail),
    TEST(FuncParamRedeclarationFail),
//    TEST(RedeclarationInFuncBodyFail),
//    TEST(FuncParamAndBodyRedeclarationFail),
    TEST(AllowedRedefinitions),
    TEST(ReadStringNoPragma),
    TEST(ReadStringDecoded),
    TEST(ReadStringNoCodec),
    TEST(ReadStringUndecodableFail),
    TEST(OutVariableEncoding),
    TEST(OutVariableError),
    // TEST(GlobalContinueFail),
    // TEST(FunctionContinueFail),
    // TEST(GlobalBreakFail),
    // TEST(FunctionBreakFail),
};
