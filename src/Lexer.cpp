#include "Lexer.h"
#include <cctype>
#include <set>
#include <stdexcept>

std::vector<Token> tokenize(const std::string& src) {
    static const std::set<std::string> keywords = {
        "module", "endmodule", "input", "output", "wire", "assign",
        "and", "or", "not", "nand", "nor", "xor", "xnor", "buf"};

    std::vector<Token> tokens;
    int line = 1;
    size_t i = 0;

    auto fail = [&](const std::string& message) {
        throw std::runtime_error("line " + std::to_string(line) + ": " + message);
    };
    auto peek = [&](size_t ahead) {
        return i + ahead < src.size() ? src[i + ahead] : '\0';
    };

    while (i < src.size()) {
        const char c = src[i];
        if (c == '\n') {
            ++line;
            ++i;
        } else if (std::isspace(static_cast<unsigned char>(c))) {
            ++i;
        } else if (c == '/' && peek(1) == '/') {
            while (i < src.size() && src[i] != '\n') ++i;
        } else if (c == '/' && peek(1) == '*') {
            const size_t end = src.find("*/", i + 2);
            if (end == std::string::npos) fail("comment is not closed");
            for (; i < end; ++i)
                if (src[i] == '\n') ++line;
            i = end + 2;
        } else if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            std::string word;
            while (std::isalnum(static_cast<unsigned char>(peek(0))) ||
                   peek(0) == '_' || peek(0) == '$')
                word += src[i++];
            const TokenType type =
                keywords.count(word) ? TokenType::Keyword : TokenType::Identifier;
            tokens.push_back({type, word, line});
        } else if ((c == '~' && peek(1) == '^') || (c == '^' && peek(1) == '~')) {
            tokens.push_back({TokenType::Symbol, "~^", line});  // XNOR
            i += 2;
        } else if (std::string("(),;=&|^~").find(c) != std::string::npos) {
            tokens.push_back({TokenType::Symbol, std::string(1, c), line});
            ++i;
        } else {
            fail(std::string("unsupported character '") + c + "'");
        }
    }
    tokens.push_back({TokenType::End, "end of file", line});
    return tokens;
}
