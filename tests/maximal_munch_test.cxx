#include <gtest/gtest.h>
#include <clrs/maximal_munch.hxx>
#include <string_view>
#include <utility>
#include <vector>

using clrs::Kind;
using Tokens = std::vector<std::pair<Kind, std::string_view>>;

static Tokens lex(std::string_view src) {
    std::vector<clrs::Token> buf(src.size());
    auto r = clrs::lex_scalar_base(src, buf);
    EXPECT_TRUE(r.has_value()) << "src=" << src;
    Tokens got;
    if (r) for (const auto& t : *r) got.emplace_back(t.kind, t.text);
    return got;
}

TEST(LexScalarBase, MaximalMunch) {
    EXPECT_EQ(lex("+++"),  (Tokens{{Kind::Punctuator, "++"}, {Kind::Punctuator, "+"}}));
    EXPECT_EQ(lex("<<<="), (Tokens{{Kind::Punctuator, "<<"}, {Kind::Punctuator, "<="}}));
    EXPECT_EQ(lex(">>>="), (Tokens{{Kind::Punctuator, ">>"}, {Kind::Punctuator, ">="}}));
    EXPECT_EQ(lex("--->"), (Tokens{{Kind::Punctuator, "--"}, {Kind::Punctuator, "->"}}));

    EXPECT_EQ(lex("123abc"), (Tokens{{Kind::Constant, "123"}, {Kind::Identifier, "abc"}}));

    EXPECT_EQ(lex("int x"),  (Tokens{{Kind::Keyword, "int"}, {Kind::Identifier, "x"}}));
    EXPECT_EQ(lex("int x = 10;"), (Tokens{{Kind::Keyword, "int"}, {Kind::Identifier, "x"}, {Kind::Punctuator, "="}, {Kind::Constant, "10"}, {Kind::Punctuator, ";"}}));

    EXPECT_EQ(lex(""),     (Tokens{}));
    EXPECT_EQ(lex("\t\n"), (Tokens{}));
}

TEST(LexScalarBase, UnexpectedCharOffset) {
    std::vector<clrs::Token> buf(8);
    auto r = clrs::lex_scalar_base("x @ y", buf);
    ASSERT_FALSE(r);
    EXPECT_EQ(r.error().code, clrs::LexError::UnexpectedChar);
    EXPECT_EQ(r.error().offset, 2u);
}

TEST(LexScalarBase, BufferTooSmallOffset) {
    std::vector<clrs::Token> buf(2);
    auto r = clrs::lex_scalar_base("a b c", buf);
    ASSERT_FALSE(r);
    EXPECT_EQ(r.error().code, clrs::LexError::BufferTooSmall);
    EXPECT_EQ(r.error().offset, 4u);
}
