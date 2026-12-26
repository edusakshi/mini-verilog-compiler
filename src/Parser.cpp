#include "Parser.h"
#include <cctype>
#include <stdexcept>

namespace {

using ExprPtr = std::unique_ptr<Expr>;

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens) : tokens_(tokens) {}

    Module module() {
        Module m;
        expect("module");
        m.name = identifier();
        if (accept("(")) {
            portList(m);
            expect(")");
        }
        expect(";");
        while (!accept("endmodule")) item(m);
        if (current().type != TokenType::End)
            fail("only one module per file is supported");
        return m;
    }

private:
    const Token& current() const { return tokens_[pos_]; }

    void fail(const std::string& message) const {
        throw std::runtime_error("line " + std::to_string(current().line) + ": " + message);
    }

    bool accept(const std::string& text) {
        if (current().type == TokenType::End || current().text != text) return false;
        ++pos_;
        return true;
    }

    void expect(const std::string& text) {
        if (!accept(text))
            fail("expected '" + text + "' but found '" + current().text + "'");
    }

    std::string identifier() {
        if (current().type != TokenType::Identifier)
            fail("expected a name but found '" + current().text + "'");
        return tokens_[pos_++].text;
    }

    bool isDirection() const {
        return current().text == "input" || current().text == "output";
    }

    // Supports both (a, b, y) and (input a, input b, output y).
    void portList(Module& m) {
        std::string direction;
        do {
            if (isDirection()) {
                direction = tokens_[pos_++].text;
                accept("wire");
            }
            const int line = current().line;
            const std::string name = identifier();
            m.ports.push_back(name);
            if (!direction.empty()) m.declarations.push_back({direction, name, line});
        } while (accept(","));
    }

    void item(Module& m) {
        const std::string word = current().text;
        const int line = current().line;
        if (current().type != TokenType::Keyword || word == "module")
            fail("expected a declaration, assign or gate but found '" + word + "'");
        ++pos_;

        if (word == "input" || word == "output" || word == "wire") {
            do {
                const int at = current().line;
                m.declarations.push_back({word, identifier(), at});
            } while (accept(","));
        } else if (word == "assign") {
            const std::string target = identifier();
            expect("=");
            m.assigns.push_back(Assign{target, orExpr(), line});
        } else {
            gate(m, word, line);
        }
        expect(";");
    }

    void gate(Module& m, const std::string& word, int line) {
        GateInstance g;
        for (char c : word)
            g.type += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        g.line = line;
        if (current().type == TokenType::Identifier) ++pos_;  // optional instance name
        expect("(");
        g.output = identifier();
        while (accept(",")) g.inputs.push_back(identifier());
        expect(")");

        const bool single = g.type == "NOT" || g.type == "BUF";
        if (single ? g.inputs.size() != 1 : g.inputs.size() < 2)
            fail("wrong number of inputs for '" + word + "' gate");
        m.gates.push_back(g);
    }

    ExprPtr node(const std::string& op, int line) {
        ExprPtr e(new Expr());
        e->op = op;
        e->line = line;
        return e;
    }

    ExprPtr binary(const std::string& op, ExprPtr left, ExprPtr right, int line) {
        ExprPtr e = node(op, line);
        e->args.push_back(std::move(left));
        e->args.push_back(std::move(right));
        return e;
    }

    // Precedence from lowest to highest: |  then ^ ~^  then &  then ~
    ExprPtr orExpr() {
        ExprPtr left = xorExpr();
        while (current().text == "|") {
            const int line = tokens_[pos_++].line;
            ExprPtr right = xorExpr();
            left = binary("OR", std::move(left), std::move(right), line);
        }
        return left;
    }

    ExprPtr xorExpr() {
        ExprPtr left = andExpr();
        while (current().text == "^" || current().text == "~^") {
            const std::string op = current().text == "^" ? "XOR" : "XNOR";
            const int line = tokens_[pos_++].line;
            ExprPtr right = andExpr();
            left = binary(op, std::move(left), std::move(right), line);
        }
        return left;
    }

    ExprPtr andExpr() {
        ExprPtr left = unary();
        while (current().text == "&") {
            const int line = tokens_[pos_++].line;
            ExprPtr right = unary();
            left = binary("AND", std::move(left), std::move(right), line);
        }
        return left;
    }

    ExprPtr unary() {
        const int line = current().line;
        if (++depth_ > 200) fail("expression is nested too deeply");
        ExprPtr result;
        if (accept("~")) {
            result = node("NOT", line);
            result->args.push_back(unary());
        } else if (accept("(")) {
            result = orExpr();
            expect(")");
        } else {
            result = node("id", line);
            result->name = identifier();
        }
        --depth_;
        return result;
    }

    const std::vector<Token>& tokens_;
    size_t pos_ = 0;
    int depth_ = 0;
};

}  // namespace

Module parse(const std::vector<Token>& tokens) {
    return Parser(tokens).module();
}
