// Corpus of gate.discard: the planted defects of "no result discarded through std::ignore".
//
// Documented in: docs/engineering/gates-and-effectiveness.md
//
// The rules are in docs/engineering/cpp23-rules.md, section "Errors". Each line marked with
// "reject:" is a defect. clang-tidy, with the bugprone-unsafe-functions.CustomFunctions option
// of core/.clang-tidy, must flag exactly these lines and no other.
#include <expected>
#include <functional>
#include <tuple>

namespace corpus {

struct ParseError
{
    int code{};
};

struct [[nodiscard]] Token
{
    int value{};
};

class Session
{
public:
    std::expected<int, ParseError> save();
};

std::expected<int, ParseError> parse();
[[nodiscard]] int count();
Token next_token();

template <typename Source>
void discard_from(Source& source)
{
    std::ignore = source.save(); // reject: discard inside a template
}

#define KINEIN_CORPUS_DISCARD(expression) std::ignore = (expression)

void d01() { std::ignore = parse(); } // reject: std::expected discarded
void d02() { std::ignore = count(); } // reject: result of a nodiscard function
void d03() { std::ignore = next_token(); } // reject: value of a nodiscard type
void d04(Session& session) { std::ignore = session.save(); } // reject: member function result
void d05() { using std::ignore; ignore = parse(); } // reject: through a using declaration
void d06() { const auto& sink = std::ignore; sink = parse(); } // reject: through a reference
void d07() { [] { std::ignore = parse(); }(); } // reject: inside a lambda
void d08(Session& session) { discard_from(session); }
void d09() { KINEIN_CORPUS_DISCARD(parse()); } // reject: inside a macro
void d10() { std::ignore.operator=(parse()); } // reject: explicit call of the operator
void d11() { std::ignore = std::invoke(parse); } // reject: result of std::invoke

} // namespace corpus
