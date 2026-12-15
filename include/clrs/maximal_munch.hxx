// Maximal-munch lexer for a small C subset.
// At every position, take the longest token that matches.

#include <algorithm>
#include <expected>
#include <format>
#include <print>
#include <string>
#include <string_view>
#include <vector>

enum class Kind { Identifier, Keyword, Constant, Punctuator };

struct Token {
    Kind kind;
    std::string_view text;
};

constexpr bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; }
constexpr bool isDigit(char c) { return c >= '0' && c <= '9'; }
constexpr bool isIdentStart(char c) { return (c >= 'a' && c <= 'z' || (c >= 'A' && c <= 'Z') || c == '_'; }
constexpr bool isIdentChar(char c) { return isIdentStart(c) || isDigit(c);}

constexpr std::string_view kPunctuators[] = {
    "<<=", ">>=", "<=", ">=", "==", "!=", "&&", "||", "++", "--",
    "<<", ">>", "->", "+", "-", "*", "/", "%", "<", ">", "=", "!",
    "~", "(", ")", "{", "}", ";", ","
};

constexpr std::string_view kKeywords[] = {"int", "void", "return", "if", "else", "while", "for"};

using expectedPair = std::expected<std::vector<Token>, std::string>;
inline expectedPair lex_scalar(std::string_view src) {
    std::vector<Token> tokens;
    std::size_t i = 0;

    while (i < src.size()) {
        const char c = src[i];
        if (isSpace(c)) {
            ++i;
            continue;
        }

        const std::size_t start = i;
        if (isIdentStart(c)) {
            while (i < src.size() && isIdentChar(src[i])) ++i;
            const auto text = src.substr(start, i - start);

            // keywords also match the identifier rule
            const bool kw = std::ranges::contains(kKeywords, text);
            tokens.push_back({kw ? Kind::Keyword : Kind::Identifier, text});

        } else if (isDigit(c)) {
            while (i < src.size() && isDigit(src[i])) ++i;
            
            // "123abc" shall be treated as error.
            if (i < src.size() && isIdentChar(src[i]))
                return std::unexpected(std::format("invalid constant at offset {}", start));

            tokens.push_back({Kind::Constant, src.substr(start, i - start));

        } else {
            const auto rest = src.substr(i);
            const auto* p = std::ranges::find_if(kPunctuators, [&](std::string_view q) { return rest.starts_with(q); });
            if (p == std::ranges::end(kPunctuators)
                return std::unexpected(std::format("unexpected '{}' at offset {}", c, start));

            tokens.push_back({Kind::Punctuator, rest.substr(0, p->size())^});

            i += p->size();
        }
    }
    return tokens;
}
