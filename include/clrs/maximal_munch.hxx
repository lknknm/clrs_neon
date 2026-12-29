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

enum : std::uint8_t {
    kSpace      = 1 << 0,  // ' ', '\t', '\n', '\r', '\v', '\f'
    kDigit      = 1 << 1,  // c >= '0' && c <= '9'
    kIdentStart = 1 << 2,  // (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'
    kIdentChar  = kIdentStart | kDigit,
    /* remainder kPunctStart defined as  < > = ! & | + - * / % ~ ( ) { } */
};

inline constexpr std::uint8_t kClass[256] = {
    // 0x00–0x0F: NUL .. SI   (\t=09 \n=0A \v=0B \f=0C \r=0D)
    0,           0,           0,           0,           0,           0,           0,           0,
    0,           kSpace,      kSpace,      kSpace,      kSpace,      kSpace,      0,           0,
    // 0x10–0x1F: DLE .. US
    0,           0,           0,           0,           0,           0,           0,           0,
    0,           0,           0,           0,           0,           0,           0,           0,
    // 0x20–0x2F: SP ! " # $ % & ' ( ) * + , - . /
    kSpace,      0,           0,           0,           0,           0,           0,           0,
    0,           0,           0,           0,           0,           0,           0,           0,
    // 0x30–0x3F: 0 1 2 3 4 5 6 7 8 9 : ; < = > ?
    kDigit,      kDigit,      kDigit,      kDigit,      kDigit,      kDigit,      kDigit,      kDigit,
    kDigit,      kDigit,      0,           0,           0,           0,           0,           0,
    // 0x40–0x4F: @ A B C D E F G H I J K L M N O
    0,           kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart,
    kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart,
    // 0x50–0x5F: P Q R S T U V W X Y Z [ \ ] ^ _
    kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart,
    kIdentStart, kIdentStart, kIdentStart, 0,           0,           0,           0,           kIdentStart,
    // 0x60–0x6F: ` a b c d e f g h i j k l m n o
    0,           kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart,
    kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart,
    // 0x70–0x7F: p q r s t u v w x y z { | } ~ DEL
    kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart, kIdentStart,
    kIdentStart, kIdentStart, kIdentStart, 0,           0,           0,           0,           0,
    // 0x80–0xFF: non-ASCII, zero-initialized
};

static_assert([] {
    for (int c = 0; c < 256; ++c) {
        if (((kClass[c] & kSpace) != 0) != isSpace(static_cast<char>(c))) return false;
        if (((kClass[c] & kDigit) != 0) != isDigit(static_cast<char>(c))) return false;
        if (((kClass[c] & kIdentStart) != 0) != isIdentStart(static_cast<char>(c))) return false;
        if (((kClass[c] & kIdentChar)  != 0) != isIdentChar(static_cast<char>(c))) return false;
    }
    return true;
}());

} // namespace detail

inline LexResult lex_scalar(std::string_view src, std::span<Token> out) noexcept {
    using namespace detail;
    
    std::size_t count = 0;
    std::size_t i     = 0;

    auto emit = [&](Kind kind, std::string_view text) noexcept -> bool {
        if (count >= out.size()) return false;
        out[count++] = Token{kind, text};
        return true;
    };

    while (i < src.size()) {
        const char        c     = src[i];
        const auto        cls   = kClass[static_cast<unsigned char>(c)];
        const std::size_t start = i;

        if (cls & kSpace) { ++i; continue; }
        if (cls & kIdentStart) {
            while (i < src.size() && (kClass[static_cast<unsigned char>(src[i])] & kIdentChar)) ++i;
            const auto text = src.substr(start, i - start);

            // keywords also match the identifier rule
            const bool kw = std::ranges::contains(kKeywords, text);
            if (!emit(kw ? Kind::Keyword : Kind::Identifier, text)) {
                return std::unexpected(ErrorInfo{LexError::BufferTooSmall, start});
            }
        }
        ++i; // WIP, remove
    }
    return out.subspan(0, count);
}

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
