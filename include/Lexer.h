#pragma once
#include <string>
#include <vector>

enum class TokenType { Identifier, Keyword, Symbol, End };

struct Token {
    TokenType type;
    std::string text;
    int line;
};

// Splits Verilog source into tokens, skipping spaces and comments.
// Throws std::runtime_error on characters outside the supported subset.
std::vector<Token> tokenize(const std::string& source);
