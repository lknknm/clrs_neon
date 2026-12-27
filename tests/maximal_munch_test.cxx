#include <gtest/gtest.h>
#include <clrs/maximal_munch.hxx>
#include <string_view>
#include <utility>
#include <vector>

using clrs::Kind;
using clrs::LexError;
using Tokens = std::vector<std::pair<Kind, std::string_view>>;

static Tokens lex(std::string_view src) {
    std::vector<clrs::Token> buf(src.size());
    auto r = clrs::lex_scalar_base(src, buf);
    EXPECT_TRUE(r.has_value()) << "src=" << src;
    Tokens got;
    if (r) for (const auto& t : *r) got.emplace_back(t.kind, t.text);
    return got;
}

static void expect_error(std::string_view src, std::size_t slots, LexError code, std::size_t offset) {
    std::vector<clrs::Token> buf(slots);
    auto r = clrs::lex_scalar_base(src, buf);
    EXPECT_FALSE(r) << "src=" << src;
    EXPECT_EQ(r.error().code, code) << "src=" << src;
    EXPECT_EQ(r.error().offset, offset) << "src=" << src;
}

TEST(LexScalarBase, Punctuators) {
    EXPECT_EQ(lex("+++"),  (Tokens{{Kind::Punctuator, "++"}, {Kind::Punctuator, "+"}}));
    EXPECT_EQ(lex("---"),  (Tokens{{Kind::Punctuator, "--"}, {Kind::Punctuator, "-"}}));

    EXPECT_EQ(lex("<<<="), (Tokens{{Kind::Punctuator, "<<"}, {Kind::Punctuator, "<="}}));
    EXPECT_EQ(lex(">>>="), (Tokens{{Kind::Punctuator, ">>"}, {Kind::Punctuator, ">="}}));
    EXPECT_EQ(lex("--->"), (Tokens{{Kind::Punctuator, "--"}, {Kind::Punctuator, "->"}}));
    EXPECT_EQ(lex("<---"), (Tokens{{Kind::Punctuator, "<"}, {Kind::Punctuator, "--"}, {Kind::Punctuator, "-"}}));
    EXPECT_EQ(lex("!==="), (Tokens{{Kind::Punctuator, "!="}, {Kind::Punctuator, "=="}}));
    EXPECT_EQ(lex("==="),  (Tokens{{Kind::Punctuator, "=="}, {Kind::Punctuator, "="}}));

    EXPECT_EQ(lex("a<<=b"), (Tokens{{Kind::Identifier, "a"}, {Kind::Punctuator, "<<="}, {Kind::Identifier, "b"}}));
    EXPECT_EQ(lex("a>>=b"), (Tokens{{Kind::Identifier, "a"}, {Kind::Punctuator, ">>="}, {Kind::Identifier, "b"}}));
}

TEST(LexScalarBase, Words) {
    EXPECT_EQ(lex("123abc"), (Tokens{{Kind::Constant, "123"}, {Kind::Identifier, "abc"}}));
    EXPECT_EQ(lex("abc123"), (Tokens{{Kind::Identifier, "abc123"}}));

    EXPECT_EQ(lex("integer"),     (Tokens{{Kind::Identifier, "integer"}}));
    EXPECT_EQ(lex("in"),          (Tokens{{Kind::Identifier, "in"}}));
    EXPECT_EQ(lex("int x"),       (Tokens{{Kind::Keyword, "int"}, {Kind::Identifier, "x"}}));
    EXPECT_EQ(lex("int integer"), (Tokens{{Kind::Keyword, "int"}, {Kind::Identifier, "integer"}}));
    EXPECT_EQ(lex("int x = 10;"), (Tokens{{Kind::Keyword, "int"}, {Kind::Identifier, "x"},
                                          {Kind::Punctuator, "="}, {Kind::Constant, "10"}, {Kind::Punctuator, ";"}}));
}

TEST(LexScalarBase, Empty) {
    EXPECT_EQ(lex(""),     (Tokens{}));
    EXPECT_EQ(lex("\t\n"), (Tokens{}));
}

TEST(LexScalarBase, UnexpectedCharOffset) {
    expect_error("x @ y", 8, LexError::UnexpectedChar, 2);
    expect_error("x & y", 8, LexError::UnexpectedChar, 2);  // lone & is not a punctuator
    expect_error("x@",    3, LexError::UnexpectedChar, 1);  // last byte
    expect_error("@x",    3, LexError::UnexpectedChar, 0);  // first byte
    expect_error("x = \xC3\xA9;", 8, LexError::UnexpectedChar, 4);  // "x = é;", non-ASCII
}

TEST(LexScalarBase, BufferTooSmallOffset) {
    expect_error("a b c", 2, LexError::BufferTooSmall, 4);
}
