// Maximal-munch lexer for a small C subset.
// At every position, take the longest token that matches.

#pragma once

#include <algorithm>
#include <cstddef>
#include <expected>
#include <span>
#include <string_view>

namespace clrs {

enum class Kind { Identifier, Keyword, Constant, Punctuator };

struct Token {
    Kind             kind;
    std::string_view text;
};

enum class LexError { UnexpectedChar, BufferTooSmall };

struct ErrorInfo {
    LexError    code;
    std::size_t offset;
};

using LexResult = std::expected<std::span<Token>, ErrorInfo>;

namespace detail {
constexpr bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; }
constexpr bool isDigit(char c) { return c >= '0' && c <= '9'; }
constexpr bool isIdentStart(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
constexpr bool isIdentChar(char c) { return isIdentStart(c) || isDigit(c);}

constexpr std::string_view kPunctuators[] = {
    "<<=", ">>=", "<=", ">=", "==", "!=", "&&", "||", "++", "--",
    "<<", ">>", "->", "+", "-", "*", "/", "%", "<", ">", "=", "!",
    "~", "(", ")", "{", "}", ";", ","
};

constexpr std::string_view kKeywords[] = {"int", "void", "return", "if", "else", "while", "for"};
} // namespace detail

// WIP
inline LexResult lex_scalar_base(std::string_view src, std::span<Token> out) noexcept {
    using namespace detail;

    std::size_t count = 0;
    std::size_t i     = 0;

    auto emit = [&](Kind kind, std::string_view text) noexcept -> bool {
        if (count >= out.size()) return false;
        out[count++] = Token{kind, text};
        return true;
    };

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
            if (!emit(kw ? Kind::Keyword : Kind::Identifier, text)) {
                return std::unexpected(ErrorInfo{LexError::BufferTooSmall, start});
            }
        } else if (isDigit(c)) {
            while (i < src.size() && isDigit(src[i])) ++i;
             if (!emit(Kind::Constant, src.substr(start, i - start))) {
                return std::unexpected(ErrorInfo{LexError::BufferTooSmall, start});
            }
        } else {
            const auto rest = src.substr(i);
            const auto* it  = std::ranges::find_if(kPunctuators, [&](std::string_view q) { 
                return rest.starts_with(q); 
            });

            if (it == std::ranges::end(kPunctuators)) {
                return std::unexpected(ErrorInfo{LexError::UnexpectedChar, i});
            }
            if (!emit(Kind::Punctuator, *it)) {
                return std::unexpected(ErrorInfo{LexError::BufferTooSmall, i});
            }
            i += it->size();
        }
    }
    return out.subspan(0, count);
}
} // namespace clrs
