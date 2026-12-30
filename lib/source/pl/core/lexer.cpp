#include <pl/core/lexer.hpp>
#include <pl/core/tokens.hpp>
#include <pl/helpers/utils.hpp>
#include <pl/api.hpp>

#include <optional>
#include <wolv/utils/charconv.hpp>
#include <wolv/utils/string.hpp>

namespace pl::core {
    using namespace tkn;

    static constexpr char integerSeparator = '\'';

    static bool isIdentifierCharacter(const char c) {
        return std::isalnum(c) || c == '_';
    }

    static bool isIntegerCharacter(const char c, const int base) {
        switch (base) {
            case 16:
                return std::isxdigit(c);
            case 10:
                return std::isdigit(c);
            case 8:
                return c >= '0' && c <= '7';
            case 2:
                return c == '0' || c == '1';
            default:
                return false;
        }
    }

    static int characterValue(const char c) {
        if (c >= '0' && c <= '9') {
            return c - '0';
        }
        if (c >= 'a' && c <= 'f') {
            return c - 'a' + 10;
        }
        if (c >= 'A' && c <= 'F') {
            return c - 'A' + 10;
        }

        return 0;
    }

    static size_t getIntegerLiteralLength(const std::string_view& literal) {
        const auto count = literal.find_first_not_of("0123456789ABCDEFabcdef'xXoOpP.uU+-");
        const std::string_view intLiteral = count == std::string_view::npos ? literal : literal.substr(0, count);
        if (const auto signPos = intLiteral.find_first_of("+-"); signPos != std::string_view::npos && ((literal.at(signPos-1) != 'e' && literal.at(signPos-1) != 'E')  || literal.starts_with("0x")))
            return signPos;
        return intLiteral.size();
    }


    // Reads `count` hexadecimal digits. Fails on any other character, which
    // includes the end of the source.
    std::optional<u32> Lexer::parseHexDigits(size_t count) {
        u32 value = 0;

        for (size_t i = 0; i < count; i += 1) {
            const char digit = m_sourceCode[m_cursor];
            if (std::isxdigit(static_cast<unsigned char>(digit)) == 0) {
                m_errorLength = count;
                error("Invalid hex digit in escape sequence: {}", digit);
                return std::nullopt;
            }

            const u32 nibble = std::isdigit(static_cast<unsigned char>(digit)) != 0
                             ? u32(digit - '0')
                             : u32(std::tolower(static_cast<unsigned char>(digit)) - 'a' + 10);
            value = (value << 4) | nibble;
            m_cursor += 1;
        }

        return value;
    }

    // Encodes one code point as UTF-8. A surrogate and a value above U+10FFFF
    // are not code points, so both fail.
    std::optional<std::string> Lexer::encodeCodepoint(u32 codepoint) {
        if (codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
            error("Not a Unicode code point: U+{:04X}", codepoint);
            return std::nullopt;
        }

        auto utf8 = wolv::util::utf32ToUtf8(std::u32string(1, char32_t(codepoint)));
        if (!utf8.has_value()) {
            error("Could not encode U+{:04X} as UTF-8", codepoint);
            return std::nullopt;
        }

        return *utf8;
    }

    std::optional<std::string> Lexer::parseCharacter() {
        if (m_cursor >= m_sourceCode.size()) {
            m_errorLength = 1;
            error("Unexpected end of file");
            return std::nullopt;
        }

        const char& c = m_sourceCode[m_cursor++];
        if (c == '\\') {
            switch (m_sourceCode[m_cursor++]) {
                case 'a':
                    return "\a";
                case 'b':
                    return "\b";
                case 'f':
                    return "\f";
                case 'n':
                    return "\n";
                case 't':
                    return "\t";
                case 'r':
                    return "\r";
                case '0':
                    return std::string(1, '\0');
                case '\'':
                    return "'";
                case '"':
                    return "\"";
                case '\\':
                    return "\\";
                // One byte, whatever the encoding. Not a code point.
                case 'x': {
                    const auto value = parseHexDigits(2);
                    if (!value.has_value())
                        return std::nullopt;

                    return std::string(1, char(*value));
                }
                // One code point, encoded as UTF-8.
                case 'u':
                    if (const auto codepoint = parseHexDigits(4); codepoint.has_value())
                        return encodeCodepoint(*codepoint);
                    return std::nullopt;
                case 'U':
                    if (const auto codepoint = parseHexDigits(8); codepoint.has_value())
                        return encodeCodepoint(*codepoint);
                    return std::nullopt;
                default:
                    m_errorLength = 1;
                    error("Unknown escape sequence: {}", m_sourceCode[m_cursor-1]);
                return std::nullopt;
            }
        }
        return std::string(1, c);
    }

    std::optional<Token> Lexer::parseDirectiveName(const std::string_view &identifier) {
        const auto &directives = Token::Directives();
        if (const auto directiveToken = directives.find(identifier); directiveToken != directives.end()) {
            return makeToken(directiveToken->second, identifier.length());
        }
        m_errorLength = identifier.length();
        error("Unknown directive: {}", identifier);
        return std::nullopt;
    }

    std::optional<Token> Lexer::parseDirectiveValue() {
        std::string result;

        m_cursor++; // Skip space
        auto location = this->location();

        while (!std::isblank(m_sourceCode[m_cursor]) && !std::isspace(m_sourceCode[m_cursor]) && m_sourceCode[m_cursor] != '\0' ) {

            auto character = parseCharacter();
            if (!character.has_value()) {
                return std::nullopt;
            }

            result += character.value();
        }

        if (isEndOfLine(m_sourceCode[m_cursor]))
            m_cursor++;

        return makeTokenAt(Literal::makeString(result), location, result.size());
    }

    std::optional<Token> Lexer::parseDirectiveArgument() {
        std::string result;

        m_cursor++; // Skip space
        auto location = this->location();

        while (m_sourceCode[m_cursor] != '\n' && m_sourceCode[m_cursor] != '\r' && m_sourceCode[m_cursor] != '\0') {

            auto character = parseCharacter();
            if (!character.has_value()) {
                return std::nullopt;
            }

            result += character.value();
        }

        if (isEndOfLine(m_sourceCode[m_cursor]))
            m_cursor++;

        return makeTokenAt(Literal::makeString(result), location, result.size());
    }

    std::optional<Token> Lexer::parseStringLiteral() {
        std::string result;
        auto location = this->location();

        m_cursor++; // Skip opening "

        while (true) {
            const auto start = m_cursor;
            char c = m_sourceCode[m_cursor];
            while (c != '"' && c != '\\' && c != '\n' && c != '\r' && c != '\0')
                c = m_sourceCode[++m_cursor];
            result.append(m_sourceCode, start, m_cursor - start);

            if (c == '"')
                break;

            if (c == '\n' || c == '\r') {
                m_errorLength = 1;
                error("Unexpected newline in string literal");
                m_line++;
                m_lineBegin = m_cursor;
                return std::nullopt;
            }

            if (c == '\0') {
                m_errorLength = 1;
                error("Unexpected end of file in string literal");
                return std::nullopt;
            }

            const auto character = parseCharacter(); // Escape sequence
            if (!character.has_value())
                return std::nullopt;

            result += *character;
        }

        m_cursor++; // Skip closing "

        location.length = result.size() + 2;
        return Token(Token::Type::String, Token::Literal(std::move(result)), location);
    }

    std::optional<u128> Lexer::parseInteger(std::string_view literal) {
        u8 base = 10;

        u128 value = 0;
        if (literal[0] == '0') {
            if (literal.size() == 1) {
                return 0;
            }
            bool hasPrefix = true;
            switch (literal[1]) {
                case 'x':
                case 'X':
                    base = 16;
                break;
                case 'o':
                case 'O':
                    base = 8;
                break;
                case 'b':
                case 'B':
                    base = 2;
                break;
                default:
                    hasPrefix = false;
                break;
            }
            if (hasPrefix) {
                literal = literal.substr(2);
            }
        }

        for (const char c : literal) {
            if (c == integerSeparator) continue;

            if (!isIntegerCharacter(c, base)) {
                m_errorLength = literal.size();
                error("Invalid integer literal: {}", literal);
                return std::nullopt;
            }
            value = value * base + characterValue(c);
        }

        return value;
    }

    std::optional<double> Lexer::parseFloatingPoint(std::string_view literal, const char suffix) {
        const auto value = wolv::util::from_chars<double>(literal);

        if (!value.has_value()) {
            m_errorLength = literal.size();
            error("Invalid float literal: {}", literal);
            return std::nullopt;
        }

        switch (suffix) {
            case 'f':
            case 'F':
                return float(*value);
            case 'd':
            case 'D':
            default:
                return *value;
        }
    }

    std::optional<Token::Literal> Lexer::parseIntegerLiteral(std::string_view literal) {
        // parse a c like numeric literal
        const bool floatSuffix = hlp::stringEndsWithOneOf(literal, { "f", "F", "d", "D" });
        const bool unsignedSuffix = hlp::stringEndsWithOneOf(literal, { "u", "U" });
        const bool isFloat = literal.find('.') != std::string_view::npos
                       || (!literal.starts_with("0x") && floatSuffix);
        const bool isUnsigned = unsignedSuffix;

        if (isFloat) {

            char suffix = 0;
            if (floatSuffix) {
                // remove suffix
                suffix = literal.back();
                literal = literal.substr(0, literal.size() - 1);
            }

            auto floatingPoint = parseFloatingPoint(literal, suffix);

            if (!floatingPoint.has_value()) return std::nullopt;

            return floatingPoint.value();

        }

        if (unsignedSuffix) {
            // remove suffix
            literal = literal.substr(0, literal.size() - 1);
        }

        const auto integer = parseInteger(literal);

        if (!integer.has_value()) return std::nullopt;

        u128 value = integer.value();
        if (isUnsigned) {
            return value;
        }

        return i128(value);
    }

    std::optional<Token> Lexer::parseOneLineComment() {
        auto location = this->location();
        const auto begin = m_cursor;
        m_cursor += 2;

        std::string result;
        while (m_sourceCode[m_cursor] != '\n' && m_sourceCode[m_cursor] != '\r' && m_sourceCode[m_cursor] != '\0') {
            result += m_sourceCode[m_cursor];
            m_cursor++;
        }
        auto len = m_cursor - begin;

        if (isEndOfLine(m_sourceCode[m_cursor]))
            m_cursor++;

        return makeTokenAt(Literal::makeComment(true, result), location, len);
    }

    std::optional<Token> Lexer::parseOneLineDocComment() {
        auto location = this->location();
        const auto begin = m_cursor;
        m_cursor += 3;

        std::string result;
        while (m_sourceCode[m_cursor] != '\n' && m_sourceCode[m_cursor] != '\r' && m_sourceCode[m_cursor] != '\0') {
            result += m_sourceCode[m_cursor];
            m_cursor++;
        }
        auto len = m_cursor - begin;

        if (isEndOfLine(m_sourceCode[m_cursor]))
            m_cursor++;

        return makeTokenAt(Literal::makeDocComment(false, true, result), location, len);
    }

    std::optional<Token> Lexer::parseMultiLineDocComment() {
        auto location = this->location();
        const auto begin = m_cursor;
        const bool global = peek(2) == '!';
        std::string result;

        m_cursor += 3;
        while (true) {
            isEndOfLine(peek(0));

            if (peek(1) == '\x00') {
                m_errorLength = 1;
                error("Unexpected end of file while parsing multi line doc comment");
                return std::nullopt;
            }

            if (peek(0) == '*' && peek(1) == '/') {
                m_cursor += 2;
                break;
            }

            result += m_sourceCode[m_cursor++];
        }

        return makeTokenAt(Literal::makeDocComment(global, false, result), location, m_cursor - begin);
    }

    std::optional<Token> Lexer::parseMultiLineComment() {
        auto location = this->location();
        const auto begin = m_cursor;
        std::string result;

        m_cursor += 2;
        while (true) {
            isEndOfLine(peek(0));

            if (peek(1) == '\x00') {
                m_errorLength = 2;
                error("Unexpected end of file while parsing multi line doc comment");
                return std::nullopt;
            }

            if (peek(0) == '*' && peek(1) == '/') {
                m_cursor += 2;
                break;
            }

            result += m_sourceCode[m_cursor++];
        }

        return makeTokenAt(Literal::makeComment(false, result), location, m_cursor - begin);
    }

    std::optional<Token> Lexer::parseOperator() {
        const auto &operators = Token::Operators();
        const auto rest = std::string_view(m_sourceCode).substr(m_cursor);

        for (size_t length = std::min<size_t>(Operator::maxOperatorLength, rest.size()); length > 0; length--) {
            if (const auto it = operators.find(rest.substr(0, length)); it != operators.end()) {
                auto location = this->location();
                m_cursor += length;
                return makeTokenAt(it->second, location, length);
            }
        }

        return std::nullopt;
    }

    std::optional<Token> Lexer::parseSeparator() {
        auto location = this->location();
        const auto begin = m_cursor;

        if (const auto separatorToken = Token::Separators().find(m_sourceCode[m_cursor]);
            separatorToken != Token::Separators().end()) {
            m_cursor++;
            return makeTokenAt(separatorToken->second, location, m_cursor - begin);
            }

        return std::nullopt;
    }

    std::optional<Token> Lexer::parseKeyword(const std::string_view &identifier) {
        const auto &keywords = Token::Keywords();
        if (const auto keywordToken = keywords.find(identifier); keywordToken != keywords.end()) {
            return makeToken(keywordToken->second, identifier.length());
        }
        return std::nullopt;
    }

    std::optional<Token> Lexer::parseType(const std::string_view &identifier) {
        const auto &types = Token::Types();
        if (const auto typeToken = types.find(identifier); typeToken != types.end()) {
            return makeToken(typeToken->second, identifier.length());
        }
        return std::nullopt;
    }

    std::optional<Token> Lexer::parseNamedOperator(const std::string_view &identifier) {
        const auto &operators = Token::Operators();
        if (const auto operatorToken = operators.find(identifier); operatorToken != operators.end()) {
            return makeToken(operatorToken->second, identifier.length());
        }
        return std::nullopt;
    }

    std::optional<Token> Lexer::parseConstant(const std::string_view &identifier) {
        if (const auto constantToken = constants.find(identifier); constantToken != constants.end()) {
            return makeToken(Literal::makeNumeric(constantToken->second), identifier.length());
        }
        return std::nullopt;
    }

    Token Lexer::makeToken(const Token &token, const size_t length) {
        auto location = this->location();
        location.length = length;
        return { token.type, token.value, location };
    }

    Token Lexer::makeTokenAt(const Token &token, Location& location, const size_t length) {
        location.length = length;
        return { token.type, token.value, location };
    }

    void Lexer::addToken(Token token) {
        m_tokens.emplace_back(std::move(token));
    }

    bool Lexer::isEndOfLine(char c) {
        if (c == '\n') {
            m_longestLineLength = std::max(m_longestLineLength, m_cursor - m_lineBegin);
            m_line++;
            m_lineBegin = m_cursor;
            return true;
        }
        return false;
    }

    hlp::CompileResult<std::vector<Token>> Lexer::lex(const api::Source *source) {
        this->m_sourceCode = source->content;
        this->m_source = source;

        this->reset();
        this->m_tokens.reserve(this->m_sourceCode.size() / 8);

        const size_t end = this->m_sourceCode.size();

        while (this->m_cursor < end) {
            const char& c = this->m_sourceCode[this->m_cursor];

            if (c == '\x00') {
                m_longestLineLength = std::max(m_longestLineLength, m_cursor - m_lineBegin);
                break; // end of string
            }

            if (std::isblank(c) || std::isspace(c)) {
                isEndOfLine(c);
                m_cursor++;
                continue;
            }

            if (isIdentifierCharacter(c) && !std::isdigit(c)) {
                size_t length = 0;
                while (isIdentifierCharacter(peek(length))) {
                    length++;
                }

                auto identifier = std::string_view { &m_sourceCode[m_cursor], length };

                // process keywords, named operators and types
                if (processToken(&Lexer::parseKeyword, identifier) ||
                    processToken(&Lexer::parseNamedOperator, identifier) ||
                    processToken(&Lexer::parseType, identifier) ||
                    processToken(&Lexer::parseConstant, identifier)) {
                    continue;
                }

                // not a predefined token, so it must be an identifier
                addToken(makeToken(Literal::makeIdentifier(std::string(identifier)), length));
                this->m_cursor += length;

                continue;
            }

            if (std::isdigit(c)) {
                auto literal = std::string_view(m_sourceCode).substr(m_cursor);
                size_t size = getIntegerLiteralLength(literal);

                const auto integer = parseIntegerLiteral(literal.substr(0, size));

                if (integer.has_value()) {
                    addToken(makeToken(Literal::makeNumeric(integer.value()), size));
                    this->m_cursor += size;
                    continue;
                }

                this->m_cursor += size;
                continue;
            }

            // Comment cases
            if (c == '/') {
                const char category = peek(1);
                const char type = peek(2);
                if (category == '/') {
                    if (type == '/') {
                        if (auto token = parseOneLineDocComment(); token.has_value()) {
                            addToken(std::move(token.value()));
                        }
                    } else {
                        if (auto token = parseOneLineComment(); token.has_value()) {
                            addToken(std::move(token.value()));
                        }
                    }
                    continue;
                }
                if (category == '*') {
                    if (type != '!' && (type != '*' || peek(3) == '/' )) {
                        if (auto token = parseMultiLineComment(); token.has_value()) {
                            addToken(std::move(token.value()));
                        }

                        continue;
                    }

                    if (auto token = parseMultiLineDocComment(); token.has_value()) {
                        addToken(std::move(token.value()));
                    }
                    continue;
                }
            }

            if (auto separatorToken = parseSeparator(); separatorToken.has_value()) {
                addToken(std::move(separatorToken.value()));
                continue;
            }

            if (c == '#' && (m_tokens.empty() ||  m_tokens.back().location.line < m_line)) {
                size_t length = 1;
                u32 line = m_line;
                while (isIdentifierCharacter(peek(length)))
                    length++;
                auto directiveName = std::string_view{&m_sourceCode[m_cursor], length};

                if (processToken(&Lexer::parseDirectiveName, directiveName)) {
                    Token::Directive directive = get<Token::Directive>(m_tokens.back().value);
                    if (m_line != line || directive == Token::Directive::Define || directive == Token::Directive::Undef ||
                        peek(0) == 0  || directive == Token::Directive::IfDef  || directive == Token::Directive::IfNDef ||
                        directive == Token::Directive::EndIf)
                    {
                        continue;
                    }

                    if (isEndOfLine(peek(0))) {
                        m_cursor++;
                        continue;
                    }

                    auto directiveValue = parseDirectiveValue();
                    if (directiveValue.has_value()) {
                        addToken(std::move(directiveValue.value()));

                        if (m_line != line || peek(0) == 0)
                            continue;
                        if (isEndOfLine(peek(0))) {
                            m_cursor++;
                            continue;
                        }

                        directiveValue = parseDirectiveArgument();

                        if (directiveValue.has_value()) {
                            addToken(std::move(directiveValue.value()));
                        }
                    }
                    continue;
                }
            }

            // literals
            if (c == '"') {
                auto string = parseStringLiteral();

                if (string.has_value()) {
                    addToken(std::move(string.value()));
                    continue;
                }
            } else if (c == '\'') {
                auto location = this->location();
                const auto begin = m_cursor;
                m_cursor++; // skip opening '

                const auto character = parseCharacter();

                if (character.has_value()) {
                    // A char holds one byte. \u and \U can give more.
                    if (character->size() != 1) {
                        m_errorLength = m_cursor - begin;
                        error("A char holds one byte. Use a string for this code point");
                        continue;
                    }

                    if (m_sourceCode[m_cursor] != '\'') {
                        m_errorLength = 1;
                        error("Expected closing '");
                        continue;
                    }

                    m_cursor++; // skip closing '

                    addToken(makeTokenAt(Literal::makeNumeric(character->front()), location, m_cursor - begin));
                    continue;
                }
            } else {
                if (auto operatorToken = parseOperator(); operatorToken.has_value()) {
                    addToken(std::move(operatorToken.value()));
                    continue;
                }

                m_errorLength = 1;
                error("Unexpected character: {}", c);
                m_cursor++;

                break;
            }

            m_cursor++;
        }
        m_longestLineLength = std::max(m_longestLineLength, m_cursor - m_lineBegin);
        addToken(makeToken(Separator::EndOfProgram, 0));

        return { std::move(m_tokens), collectErrors() };
    }

    void Lexer::reset() {
        this->m_cursor = 0;
        this->m_line = 1;
        this->m_lineBegin = 0;
        this->m_longestLineLength = 0;
        this->m_tokens.clear();
    }


    inline char Lexer::peek(const size_t p) const {
        return m_cursor + p < m_sourceCode.size() ? m_sourceCode[m_cursor + p] : '\0';
    }

    bool Lexer::processToken(auto parserFunction, const std::string_view& identifier) {
        auto token = (this->*parserFunction)(identifier);
        if (token.has_value()) {
            m_tokens.emplace_back(std::move(token.value()));
            m_cursor += identifier.size();
            return true;
        }
        return false;
    }

    Location Lexer::location() {
        u32 column = m_cursor - m_lineBegin;
        // There is no newline before the first line so add 1 to the column
        if (m_line == 1) {
            column += 1;
        }

        return Location { m_source, m_line, column, m_errorLength };
    }
}
