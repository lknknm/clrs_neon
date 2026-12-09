// Maximal-munch lexer for a small C subset.
// At every position, take the longest token that matches.

#include <algorithm>
#include <cassert>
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
inline expectedPair lex_scalar(std::string_view src) noexcept {
    std::vector<Token> tokens;
    std::size_t i = 0;
    return tokens;
}
