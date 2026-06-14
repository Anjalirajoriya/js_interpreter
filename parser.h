#pragma once
#include "lexer.h"
#include "ast.h"
#include <stdexcept>

class Parser {
    std::vector<Token> tokens;
    size_t pos;

    Token& cur() { return tokens[pos]; }
    Token& peek(int offset=1) { return tokens[std::min(pos+offset, tokens.size()-1)]; }

    bool check(TokenType t) { return cur().type == t; }

    Token consume() { return tokens[pos++]; }

    Token expect(TokenType t, const std::string& msg="") {
        if (!check(t)) throw std::runtime_error("Parse error: expected " + msg + " but got '" + cur().value + "'");
        return consume();
    }

    bool match(TokenType t) { if (check(t)) { pos++; return true; } return false; }

public:
    Parser(std::vector<Token> toks) : tokens(toks), pos(0) {}

    NodePtr parse() {
        auto prog = std::make_shared<Program>();
        while (!check(TokenType::EOF_TOKEN)) {
            prog->body.push_back(parseStatement());
        }
        return prog;
    }

private:
    NodePtr parseStatement() {
        // Function declaration
        if (check(TokenType::FUNCTION)) return parseFuncDecl();
        // Variable declaration
        if (check(TokenType::LET) || check(TokenType::CONST) || check(TokenType::VAR))
            return parseVarDecl();
        // If statement
        if (check(TokenType::IF)) return parseIf();
        // While
        if (check(TokenType::WHILE)) return parseWhile();
        // Do-while
        if (check(TokenType::DO)) return parseDoWhile();
        // For
        if (check(TokenType::FOR)) return parseFor();
        // Return
        if (check(TokenType::RETURN)) return parseReturn();
        // Break
        if (check(TokenType::BREAK)) { consume(); match(TokenType::SEMICOLON); return std::make_shared<BreakStmt>(); }
        // Continue
        if (check(TokenType::CONTINUE)) { consume(); match(TokenType::SEMICOLON); return std::make_shared<ContinueStmt>(); }
        // Block
        if (check(TokenType::LBRACE)) return parseBlock();
        // Switch
        if (check(TokenType::SWITCH)) return parseSwitch();
        // Expression statement
        auto expr = parseExpression();
        match(TokenType::SEMICOLON);
        auto stmt = std::make_shared<ExprStmt>();
        stmt->expr = expr;
        return stmt;
    }

    NodePtr parseFuncDecl() {
        expect(TokenType::FUNCTION);
        auto node = std::make_shared<FuncDecl>();
        node->name = expect(TokenType::IDENTIFIER, "function name").value;
        expect(TokenType::LPAREN);
        node->params = parseParams();
        expect(TokenType::RPAREN);
        node->body = parseBlock();
        return node;
    }

    std::vector<std::string> parseParams() {
        std::vector<std::string> params;
        while (!check(TokenType::RPAREN) && !check(TokenType::EOF_TOKEN)) {
            bool isRest = false;
            if (check(TokenType::SPREAD)) { consume(); isRest = true; }
            std::string p = expect(TokenType::IDENTIFIER, "parameter").value;
            params.push_back(isRest ? "..." + p : p);
            if (!match(TokenType::COMMA)) break;
        }
        return params;
    }

    NodePtr parseVarDecl() {
        auto node = std::make_shared<VarDecl>();
        node->kind = consume().value;
        node->name = expect(TokenType::IDENTIFIER, "variable name").value;
        if (match(TokenType::ASSIGN)) {
            node->init = parseExpression();
        }
        match(TokenType::SEMICOLON);
        return node;
    }

    NodePtr parseBlock() {
        expect(TokenType::LBRACE);
        auto block = std::make_shared<BlockStmt>();
        while (!check(TokenType::RBRACE) && !check(TokenType::EOF_TOKEN)) {
            block->body.push_back(parseStatement());
        }
        expect(TokenType::RBRACE);
        return block;
    }

    NodePtr parseIf() {
        expect(TokenType::IF);
        expect(TokenType::LPAREN);
        auto cond = parseExpression();
        expect(TokenType::RPAREN);
        auto cons = parseStatement();
        NodePtr alt = nullptr;
        if (check(TokenType::ELSE)) {
            consume();
            alt = parseStatement();
        }
        auto node = std::make_shared<IfStmt>();
        node->condition = cond; node->consequent = cons; node->alternate = alt;
        return node;
    }

    NodePtr parseWhile() {
        expect(TokenType::WHILE);
        expect(TokenType::LPAREN);
        auto cond = parseExpression();
        expect(TokenType::RPAREN);
        auto body = parseStatement();
        auto node = std::make_shared<WhileStmt>();
        node->condition = cond; node->body = body;
        return node;
    }

    NodePtr parseDoWhile() {
        expect(TokenType::DO);
        auto body = parseStatement();
        expect(TokenType::WHILE);
        expect(TokenType::LPAREN);
        auto cond = parseExpression();
        expect(TokenType::RPAREN);
        match(TokenType::SEMICOLON);
        auto node = std::make_shared<DoWhileStmt>();
        node->body = body; node->condition = cond;
        return node;
    }

    NodePtr parseFor() {
        expect(TokenType::FOR);
        expect(TokenType::LPAREN);

        // Peek for for-of / for-in
        // Check: "let/const/var <id> of/in"
        if ((check(TokenType::LET) || check(TokenType::CONST) || check(TokenType::VAR))) {
            size_t savedPos = pos;
            std::string kind = consume().value;
            if (check(TokenType::IDENTIFIER)) {
                std::string varName = consume().value;
                if (check(TokenType::OF)) {
                    consume(); // 'of'
                    auto iter = parseExpression();
                    expect(TokenType::RPAREN);
                    auto body = parseStatement();
                    auto node = std::make_shared<ForOfStmt>();
                    node->varKind = kind; node->varName = varName;
                    node->iterable = iter; node->body = body;
                    return node;
                } else if (check(TokenType::IN)) {
                    consume(); // 'in'
                    auto obj = parseExpression();
                    expect(TokenType::RPAREN);
                    auto body = parseStatement();
                    auto node = std::make_shared<ForInStmt>();
                    node->varKind = kind; node->varName = varName;
                    node->object = obj; node->body = body;
                    return node;
                }
                pos = savedPos; // restore
            } else {
                pos = savedPos;
            }
        }

        // Normal for loop
        NodePtr init = nullptr;
        if (!check(TokenType::SEMICOLON)) {
            if (check(TokenType::LET) || check(TokenType::CONST) || check(TokenType::VAR)) {
                auto vd = std::make_shared<VarDecl>();
                vd->kind = consume().value;
                vd->name = expect(TokenType::IDENTIFIER).value;
                if (match(TokenType::ASSIGN)) vd->init = parseExpression();
                init = vd;
            } else {
                init = parseExpression();
            }
        }
        expect(TokenType::SEMICOLON);
        NodePtr cond = nullptr;
        if (!check(TokenType::SEMICOLON)) cond = parseExpression();
        expect(TokenType::SEMICOLON);
        NodePtr update = nullptr;
        if (!check(TokenType::RPAREN)) update = parseExpression();
        expect(TokenType::RPAREN);
        auto body = parseStatement();
        auto node = std::make_shared<ForStmt>();
        node->init = init; node->condition = cond; node->update = update; node->body = body;
        return node;
    }

    NodePtr parseReturn() {
        expect(TokenType::RETURN);
        auto node = std::make_shared<ReturnStmt>();
        if (!check(TokenType::SEMICOLON) && !check(TokenType::RBRACE) && !check(TokenType::EOF_TOKEN)) {
            node->value = parseExpression();
        }
        match(TokenType::SEMICOLON);
        return node;
    }

    NodePtr parseSwitch() {
        expect(TokenType::SWITCH);
        expect(TokenType::LPAREN);
        auto disc = parseExpression();
        expect(TokenType::RPAREN);
        expect(TokenType::LBRACE);
        auto node = std::make_shared<SwitchStmt>();
        node->discriminant = disc;
        while (!check(TokenType::RBRACE) && !check(TokenType::EOF_TOKEN)) {
            SwitchCase sc;
            if (check(TokenType::CASE)) {
                consume();
                sc.test = parseExpression();
                expect(TokenType::COLON);
            } else {
                expect(TokenType::DEFAULT);
                expect(TokenType::COLON);
            }
            while (!check(TokenType::CASE) && !check(TokenType::DEFAULT) && !check(TokenType::RBRACE) && !check(TokenType::EOF_TOKEN)) {
                sc.body.push_back(parseStatement());
            }
            node->cases.push_back(sc);
        }
        expect(TokenType::RBRACE);
        return node;
    }

    // ---- Expression parsing (Pratt / precedence climbing) ----
    NodePtr parseExpression() { return parseAssign(); }

    NodePtr parseAssign() {
        auto left = parseTernary();
        if (check(TokenType::ASSIGN) || check(TokenType::PLUS_ASSIGN) ||
            check(TokenType::MINUS_ASSIGN) || check(TokenType::STAR_ASSIGN) ||
            check(TokenType::SLASH_ASSIGN) || check(TokenType::PERCENT_ASSIGN)) {
            std::string op = consume().value;
            auto right = parseAssign();
            auto node = std::make_shared<AssignExpr>();
            node->op = op; node->left = left; node->right = right;
            return node;
        }
        return left;
    }

    NodePtr parseTernary() {
        auto cond = parseOr();
        if (match(TokenType::QUESTION)) {
            auto cons = parseExpression();
            expect(TokenType::COLON);
            auto alt = parseExpression();
            auto node = std::make_shared<TernaryExpr>();
            node->condition = cond; node->consequent = cons; node->alternate = alt;
            return node;
        }
        return cond;
    }

    NodePtr parseOr() {
        auto left = parseAnd();
        while (check(TokenType::OR)) {
            std::string op = consume().value;
            auto right = parseAnd();
            auto node = std::make_shared<BinaryExpr>();
            node->op = op; node->left = left; node->right = right;
            left = node;
        }
        return left;
    }

    NodePtr parseAnd() {
        auto left = parseEquality();
        while (check(TokenType::AND)) {
            std::string op = consume().value;
            auto right = parseEquality();
            auto node = std::make_shared<BinaryExpr>();
            node->op = op; node->left = left; node->right = right;
            left = node;
        }
        return left;
    }

    NodePtr parseEquality() {
        auto left = parseRelational();
        while (check(TokenType::EQ)||check(TokenType::NEQ)||check(TokenType::STRICT_EQ)||check(TokenType::STRICT_NEQ)) {
            std::string op = consume().value;
            auto right = parseRelational();
            auto node = std::make_shared<BinaryExpr>();
            node->op = op; node->left = left; node->right = right;
            left = node;
        }
        return left;
    }

    NodePtr parseRelational() {
        auto left = parseAdditive();
        while (check(TokenType::LT)||check(TokenType::GT)||check(TokenType::LTE)||check(TokenType::GTE)) {
            std::string op = consume().value;
            auto right = parseAdditive();
            auto node = std::make_shared<BinaryExpr>();
            node->op = op; node->left = left; node->right = right;
            left = node;
        }
        return left;
    }

    NodePtr parseAdditive() {
        auto left = parseMultiplicative();
        while (check(TokenType::PLUS)||check(TokenType::MINUS)) {
            std::string op = consume().value;
            auto right = parseMultiplicative();
            auto node = std::make_shared<BinaryExpr>();
            node->op = op; node->left = left; node->right = right;
            left = node;
        }
        return left;
    }

    NodePtr parseMultiplicative() {
        auto left = parsePower();
        while (check(TokenType::STAR)||check(TokenType::SLASH)||check(TokenType::PERCENT)) {
            std::string op = consume().value;
            auto right = parsePower();
            auto node = std::make_shared<BinaryExpr>();
            node->op = op; node->left = left; node->right = right;
            left = node;
        }
        return left;
    }

    NodePtr parsePower() {
        auto left = parseUnary();
        if (check(TokenType::POWER)) {
            consume();
            auto right = parsePower(); // right-assoc
            auto node = std::make_shared<BinaryExpr>();
            node->op = "**"; node->left = left; node->right = right;
            return node;
        }
        return left;
    }

    NodePtr parseUnary() {
        if (check(TokenType::NOT)) {
            consume();
            auto node = std::make_shared<UnaryExpr>();
            node->op = "!"; node->operand = parseUnary(); node->prefix = true;
            return node;
        }
        if (check(TokenType::MINUS)) {
            consume();
            auto node = std::make_shared<UnaryExpr>();
            node->op = "-"; node->operand = parseUnary(); node->prefix = true;
            return node;
        }
        if (check(TokenType::PLUS)) {
            consume();
            auto node = std::make_shared<UnaryExpr>();
            node->op = "+"; node->operand = parseUnary(); node->prefix = true;
            return node;
        }
        if (check(TokenType::TYPEOF)) {
            consume();
            auto node = std::make_shared<TypeofExpr>();
            node->operand = parseUnary();
            return node;
        }
        // prefix ++ --
        if (check(TokenType::INCREMENT) || check(TokenType::DECREMENT)) {
            std::string op = consume().value;
            auto arg = parsePostfix();
            auto node = std::make_shared<UpdateExpr>();
            node->op = op; node->argument = arg; node->prefix = true;
            return node;
        }
        return parsePostfix();
    }

    NodePtr parsePostfix() {
        auto node = parseCallMember();
        if (check(TokenType::INCREMENT) || check(TokenType::DECREMENT)) {
            std::string op = consume().value;
            auto upd = std::make_shared<UpdateExpr>();
            upd->op = op; upd->argument = node; upd->prefix = false;
            return upd;
        }
        return node;
    }

    NodePtr parseCallMember() {
        auto node = parsePrimary();
        while (true) {
            if (check(TokenType::DOT)) {
                consume();
                std::string prop = cur().value; consume();
                auto mem = std::make_shared<MemberExpr>();
                mem->object = node;
                auto propNode = std::make_shared<StringLit>();
                propNode->value = prop;
                mem->property = propNode;
                mem->computed = false;
                node = mem;
            } else if (check(TokenType::LBRACKET)) {
                consume();
                auto propExpr = parseExpression();
                expect(TokenType::RBRACKET);
                auto mem = std::make_shared<MemberExpr>();
                mem->object = node; mem->property = propExpr; mem->computed = true;
                node = mem;
            } else if (check(TokenType::LPAREN)) {
                consume();
                std::vector<NodePtr> args;
                while (!check(TokenType::RPAREN) && !check(TokenType::EOF_TOKEN)) {
                    if (check(TokenType::SPREAD)) {
                        consume();
                        auto sp = std::make_shared<SpreadExpr>();
                        sp->argument = parseExpression();
                        args.push_back(sp);
                    } else {
                        args.push_back(parseExpression());
                    }
                    if (!match(TokenType::COMMA)) break;
                }
                expect(TokenType::RPAREN);
                auto call = std::make_shared<CallExpr>();
                call->callee = node; call->args = args;
                node = call;
            } else break;
        }
        return node;
    }

    NodePtr parsePrimary() {
        if (check(TokenType::NUMBER)) {
            double v = std::stod(cur().value); consume();
            auto n = std::make_shared<NumberLit>(); n->value = v; return n;
        }
        if (check(TokenType::STRING)) {
            std::string v = cur().value; consume();
            auto n = std::make_shared<StringLit>(); n->value = v; return n;
        }
        if (check(TokenType::BOOLEAN)) {
            bool v = (cur().value == "true"); consume();
            auto n = std::make_shared<BoolLit>(); n->value = v; return n;
        }
        if (check(TokenType::NULL_VAL)) { consume(); return std::make_shared<NullLit>(); }
        if (check(TokenType::UNDEFINED)) { consume(); return std::make_shared<UndefinedLit>(); }
        if (check(TokenType::IDENTIFIER)) {
            // Check for arrow function: "id =>"
            if (peek().type == TokenType::ARROW) {
                std::string param = consume().value; consume(); // consume =>
                auto node = std::make_shared<ArrowFunc>();
                node->params = {param};
                if (check(TokenType::LBRACE)) node->body = parseBlock();
                else node->body = parseExpression();
                return node;
            }
            std::string name = consume().value;
            auto n = std::make_shared<Identifier>(); n->name = name; return n;
        }
        if (check(TokenType::FUNCTION)) {
            consume();
            auto node = std::make_shared<FuncExpr>();
            if (check(TokenType::IDENTIFIER)) node->name = consume().value;
            expect(TokenType::LPAREN);
            node->params = parseParams();
            expect(TokenType::RPAREN);
            node->body = parseBlock();
            return node;
        }
        if (check(TokenType::LPAREN)) {
            consume();
            // Could be arrow func with multiple params
            // Try to detect: (a, b) =>
            size_t savedPos = pos;
            std::vector<std::string> arrowParams;
            bool isArrow = false;
            try {
                while (!check(TokenType::RPAREN) && !check(TokenType::EOF_TOKEN)) {
                    bool isRest = false;
                    if (check(TokenType::SPREAD)) { consume(); isRest = true; }
                    if (!check(TokenType::IDENTIFIER)) throw std::runtime_error("");
                    arrowParams.push_back((isRest ? "..." : "") + consume().value);
                    if (!match(TokenType::COMMA)) break;
                }
                if (check(TokenType::RPAREN)) {
                    consume();
                    if (check(TokenType::ARROW)) { consume(); isArrow = true; }
                    else { pos = savedPos; arrowParams.clear(); }
                } else { pos = savedPos; arrowParams.clear(); }
            } catch (...) { pos = savedPos; arrowParams.clear(); }

            if (isArrow) {
                auto node = std::make_shared<ArrowFunc>();
                node->params = arrowParams;
                if (check(TokenType::LBRACE)) node->body = parseBlock();
                else node->body = parseExpression();
                return node;
            }

            auto expr = parseExpression();
            expect(TokenType::RPAREN);
            return expr;
        }
        if (check(TokenType::LBRACKET)) {
            consume();
            auto node = std::make_shared<ArrayExpr>();
            node->hasSpread = false;
            while (!check(TokenType::RBRACKET) && !check(TokenType::EOF_TOKEN)) {
                if (check(TokenType::SPREAD)) {
                    consume();
                    auto sp = std::make_shared<SpreadExpr>();
                    sp->argument = parseExpression();
                    node->elements.push_back(sp);
                    node->hasSpread = true;
                } else {
                    node->elements.push_back(parseExpression());
                }
                if (!match(TokenType::COMMA)) break;
            }
            expect(TokenType::RBRACKET);
            return node;
        }
        if (check(TokenType::LBRACE)) {
            // Object literal
            consume();
            auto node = std::make_shared<ObjectExpr>();
            while (!check(TokenType::RBRACE) && !check(TokenType::EOF_TOKEN)) {
                std::string key;
                if (check(TokenType::STRING)) key = consume().value;
                else if (check(TokenType::NUMBER)) key = consume().value;
                else if (check(TokenType::IDENTIFIER)) key = consume().value;
                else key = consume().value;

                // Shorthand property: { x } = { x: x }
                if (!check(TokenType::COLON)) {
                    auto id = std::make_shared<Identifier>(); id->name = key;
                    node->props.push_back({key, id});
                } else {
                    expect(TokenType::COLON);
                    auto val = parseExpression();
                    node->props.push_back({key, val});
                }
                if (!match(TokenType::COMMA)) break;
            }
            expect(TokenType::RBRACE);
            return node;
        }
        if (check(TokenType::NEW)) {
            consume();
            auto callee = parseCallMember();
            auto node = std::make_shared<NewExpr>();
            node->callee = callee;
            if (check(TokenType::LPAREN)) {
                consume();
                while (!check(TokenType::RPAREN) && !check(TokenType::EOF_TOKEN)) {
                    node->args.push_back(parseExpression());
                    if (!match(TokenType::COMMA)) break;
                }
                expect(TokenType::RPAREN);
            }
            return node;
        }
        throw std::runtime_error("Unexpected token: '" + cur().value + "'");
    }
};