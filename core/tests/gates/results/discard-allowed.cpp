// Corpus of gate.discard: the correct forms of "no result discarded through std::ignore".
//
// Documented in: docs/engineering/gates-and-effectiveness.md
//
// The rules are in docs/engineering/cpp23-rules.md, section "Errors". No line of this file may
// receive the diagnostic. The lines marked with "accept:" are the forms the gate must accept,
// including the hard ones: std::ignore inside std::tie, an assignment operator of the standard
// library or of an own class, an own variable named ignore, text, comment and the suppression
// with its reason.
#include <expected>
#include <optional>
#include <string>
#include <tuple>
#include <utility>

namespace corpus {

struct ParseError
{
    int code{};
};

class Setting
{
public:
    Setting& operator=(int value);
};

std::expected<int, ParseError> parse();
std::pair<int, std::string> entry();
[[nodiscard]] int count();

int a01() { int key{}; std::tie(key, std::ignore) = entry(); return key; } // accept: std::ignore inside std::tie
int a02() { const auto [key, name] = entry(); return key + static_cast<int>(name.size()); } // accept: structured binding
int a03() { if (const auto result = parse()) { return *result; } return 0; } // accept: result checked
int a04() { return parse().value_or(0); } // accept: result consumed
std::expected<int, ParseError> a05() { return parse(); } // accept: result returned to the caller
void a06(std::expected<int, ParseError>& result) { result = parse(); } // accept: assignment of std::expected
void a07(std::string& text) { text = "ignore"; } // accept: assignment of std::string
void a08(std::optional<int>& value) { value = 1; } // accept: assignment of std::optional
void a09(Setting& setting) { setting = 1; } // accept: assignment operator of an own class
int a10() { int ignore = 0; ignore = 1; return ignore; } // accept: own variable named ignore
const char* a11() { return "std::ignore = parse();"; } // accept: string literal
void a12() { /* std::ignore = parse(); */ } // accept: comment
void a13([[maybe_unused]] int unused) {} // accept: unused parameter, without std::ignore
void a14() { std::ignore = count(); } // NOLINT(bugprone-unsafe-functions): corpus form of a deliberate discard // accept: suppression of a nodiscard int, never of a std::expected

} // namespace corpus
