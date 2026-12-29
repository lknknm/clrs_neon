#include <gtest/gtest.h>
#include <clrs/maximal_munch.hxx>
#include <string_view>
#include <utility>
#include <vector>

using clrs::Kind;
using clrs::LexError;
using Tokens = std::vector<std::pair<Kind, std::string_view>>;

template <typename T>
struct LexerTest : public ::testing::Test {};
struct ScalarBase {};
struct Scalar {};

using Backends = ::testing::Types<ScalarBase, Scalar>;

template <typename BackendT = ScalarBase>
static Tokens lex(std::string_view src) {
    std::vector<clrs::Token> buf(src.size());

    const auto r = [&]() {
       if constexpr (std::is_same_v<BackendT, ScalarBase>) { return clrs::lex_scalar_base(src, buf); }
       if constexpr (std::is_same_v<BackendT, Scalar>)     { return clrs::lex_scalar(src, buf); }
    }();
    EXPECT_TRUE(r.has_value()) << "src=" << src;

    Tokens got;
    if (r) for (const auto& t : *r) got.emplace_back(t.kind, t.text);
    return got;
}

template <typename BackendT = ScalarBase>
static void expect_error(std::string_view src, std::size_t slots, LexError code, std::size_t offset) {
    std::vector<clrs::Token> buf(slots);

    const auto r = [&]() {
       if constexpr (std::is_same_v<BackendT, ScalarBase>) { return clrs::lex_scalar_base(src, buf); }
       if constexpr (std::is_same_v<BackendT, Scalar>)     { return clrs::lex_scalar(src, buf); }
    }();
    ASSERT_FALSE(r) << "src=" << src;

    EXPECT_EQ(r.error().code, code) << "src=" << src;
    EXPECT_EQ(r.error().offset, offset) << "src=" << src;
}

struct BackendNames {
  template <typename T>
  static std::string GetName(int) {
    if constexpr (std::is_same_v<T, ScalarBase>) return "ScalarBase";
    if constexpr (std::is_same_v<T, Scalar>)     return "Scalar";
  }
};

TYPED_TEST_SUITE(LexerTest, Backends, BackendNames);

TYPED_TEST(LexerTest, Punctuators) {
    constexpr auto& lex = ::lex<TypeParam>;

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

TYPED_TEST(LexerTest, Words) {
    constexpr auto& lex = ::lex<TypeParam>;

    EXPECT_EQ(lex("123abc"), (Tokens{{Kind::Constant, "123"}, {Kind::Identifier, "abc"}}));
    EXPECT_EQ(lex("abc123"), (Tokens{{Kind::Identifier, "abc123"}}));

    EXPECT_EQ(lex("integer"),     (Tokens{{Kind::Identifier, "integer"}}));
    EXPECT_EQ(lex("in"),          (Tokens{{Kind::Identifier, "in"}}));
    EXPECT_EQ(lex("int x"),       (Tokens{{Kind::Keyword, "int"}, {Kind::Identifier, "x"}}));
    EXPECT_EQ(lex("int integer"), (Tokens{{Kind::Keyword, "int"}, {Kind::Identifier, "integer"}}));
    EXPECT_EQ(lex("int x = 10;"), (Tokens{{Kind::Keyword, "int"}, {Kind::Identifier, "x"},
                                          {Kind::Punctuator, "="}, {Kind::Constant, "10"}, {Kind::Punctuator, ";"}}));
}

TYPED_TEST(LexerTest, Empty) {
    constexpr auto& lex = ::lex<TypeParam>;

    EXPECT_EQ(lex(""),     (Tokens{}));
    EXPECT_EQ(lex("\t\n"), (Tokens{}));
}

TYPED_TEST(LexerTest, UnexpectedCharOffset) {
    constexpr auto& expect_error = ::expect_error<TypeParam>;

    expect_error("x @ y", 8, LexError::UnexpectedChar, 2);
    expect_error("x & y", 8, LexError::UnexpectedChar, 2);  // lone & is not a punctuator
    expect_error("x@",    3, LexError::UnexpectedChar, 1);  // last byte
    expect_error("@x",    3, LexError::UnexpectedChar, 0);  // first byte
    expect_error("x = \xC3\xA9;", 8, LexError::UnexpectedChar, 4);  // "x = é;", non-ASCII
}

TYPED_TEST(LexerTest, BufferTooSmallOffset) {
    constexpr auto& expect_error = ::expect_error<TypeParam>;
    expect_error("a b c", 2, LexError::BufferTooSmall, 4);
}
