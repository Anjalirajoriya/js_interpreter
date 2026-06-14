#pragma once
#include <string>
#include <vector>
#include <stdexcept>
#include <cctype>

enum class TokenType {
    // Literals
    NUMBER, STRING, BOOLEAN, NULL_VAL, UNDEFINED,
    // Identifiers & Keywords
    IDENTIFIER,
    LET, CONST, VAR, FUNCTION, RETURN, IF, ELSE, WHILE, FOR, DO,
    SWITCH, CASE, DEFAULT, BREAK, CONTINUE, NEW, TYPEOF, IN, OF,
    // Operators
    PLUS, MINUS, STAR, SLASH, PERCENT, POWER,
    EQ, NEQ, STRICT_EQ, STRICT_NEQ,
    LT, GT, LTE, GTE,
    AND, OR, NOT,
    ASSIGN, PLUS_ASSIGN, MINUS_ASSIGN, STAR_ASSIGN, SLASH_ASSIGN, PERCENT_ASSIGN,
    INCREMENT, DECREMENT,
    QUESTION, COLON,
    SPREAD,
    // Punctuation
    LPAREN, RPAREN, LBRACE, RBRACE, LBRACKET, RBRACKET,
    SEMICOLON, COMMA, DOT, ARROW,
    // Special
    EOF_TOKEN
};

struct Token {
    TokenType type;
    std::string value;
    int line;
    Token(TokenType t, std::string v, int l = 0) : type(t), value(v), line(l) {}
};

class Lexer {
public:
    std::string src;
    size_t pos;
    int line;

    Lexer(const std::string& source) : src(source), pos(0), line(1) {}

    std::vector<Token> tokenize() {
        std::vector<Token> tokens;
        while (true) {
            skipWhitespaceAndComments();
            if (pos >= src.size()) break;

            char c = src[pos];
            if (c == '`') {
                readTemplateLiteral(tokens);
            } else {
                tokens.push_back(nextToken());
            }
        }
        tokens.push_back({TokenType::EOF_TOKEN, "", line});
        return tokens;
    }

private:
    // Reads a single token starting at pos. Skips whitespace/comments first.
    Token nextToken() {
        skipWhitespaceAndComments();
        if (pos >= src.size()) return {TokenType::EOF_TOKEN, "", line};

        char c = src[pos];

        // Numbers
        if (isdigit((unsigned char)c) || (c == '.' && pos+1 < src.size() && isdigit((unsigned char)src[pos+1]))) {
            return readNumber();
        }
        // Regular strings
        else if (c == '"' || c == '\'') {
            return readString();
        }
        // A backtick reached here means it's nested inside a ${...} expression.
        // Fall back to a plain (non-interpolated) string.
        else if (c == '`') {
            return readString();
        }
        // Identifiers / keywords
        else if (isalpha((unsigned char)c) || c == '_' || c == '$') {
            return readIdentifier();
        }
        // Spread / rest
        else if (c == '.' && pos+2 < src.size() && src[pos+1] == '.' && src[pos+2] == '.') {
            pos += 3; return {TokenType::SPREAD, "...", line};
        }
        // Arrow =>
        else if (c == '=' && pos+1 < src.size() && src[pos+1] == '>') {
            pos += 2; return {TokenType::ARROW, "=>", line};
        }
        // Operators
        else if (c == '+') {
            if (pos+1 < src.size() && src[pos+1] == '+') { pos+=2; return {TokenType::INCREMENT,"++",line}; }
            else if (pos+1 < src.size() && src[pos+1] == '=') { pos+=2; return {TokenType::PLUS_ASSIGN,"+=",line}; }
            else { pos++; return {TokenType::PLUS,"+",line}; }
        }
        else if (c == '-') {
            if (pos+1 < src.size() && src[pos+1] == '-') { pos+=2; return {TokenType::DECREMENT,"--",line}; }
            else if (pos+1 < src.size() && src[pos+1] == '=') { pos+=2; return {TokenType::MINUS_ASSIGN,"-=",line}; }
            else { pos++; return {TokenType::MINUS,"-",line}; }
        }
        else if (c == '*') {
            if (pos+1 < src.size() && src[pos+1] == '*') { pos+=2; return {TokenType::POWER,"**",line}; }
            else if (pos+1 < src.size() && src[pos+1] == '=') { pos+=2; return {TokenType::STAR_ASSIGN,"*=",line}; }
            else { pos++; return {TokenType::STAR,"*",line}; }
        }
        else if (c == '/') {
            if (pos+1 < src.size() && src[pos+1] == '=') { pos+=2; return {TokenType::SLASH_ASSIGN,"/=",line}; }
            else { pos++; return {TokenType::SLASH,"/",line}; }
        }
        else if (c == '%') {
            if (pos+1 < src.size() && src[pos+1] == '=') { pos+=2; return {TokenType::PERCENT_ASSIGN,"%=",line}; }
            else { pos++; return {TokenType::PERCENT,"%",line}; }
        }
        else if (c == '=') {
            if (pos+1 < src.size() && src[pos+1] == '=' && pos+2 < src.size() && src[pos+2] == '=') { pos+=3; return {TokenType::STRICT_EQ,"===",line}; }
            else if (pos+1 < src.size() && src[pos+1] == '=') { pos+=2; return {TokenType::EQ,"==",line}; }
            else { pos++; return {TokenType::ASSIGN,"=",line}; }
        }
        else if (c == '!') {
            if (pos+1 < src.size() && src[pos+1] == '=' && pos+2 < src.size() && src[pos+2] == '=') { pos+=3; return {TokenType::STRICT_NEQ,"!==",line}; }
            else if (pos+1 < src.size() && src[pos+1] == '=') { pos+=2; return {TokenType::NEQ,"!=",line}; }
            else { pos++; return {TokenType::NOT,"!",line}; }
        }
        else if (c == '<') { if (pos+1<src.size()&&src[pos+1]=='='){pos+=2; return {TokenType::LTE,"<=",line};} else {pos++; return {TokenType::LT,"<",line};} }
        else if (c == '>') { if (pos+1<src.size()&&src[pos+1]=='='){pos+=2; return {TokenType::GTE,">=",line};} else {pos++; return {TokenType::GT,">",line};} }
        else if (c == '&' && pos+1<src.size()&&src[pos+1]=='&') { pos+=2; return {TokenType::AND,"&&",line}; }
        else if (c == '|' && pos+1<src.size()&&src[pos+1]=='|') { pos+=2; return {TokenType::OR,"||",line}; }
        else if (c == '(') { pos++; return {TokenType::LPAREN,"(",line}; }
        else if (c == ')') { pos++; return {TokenType::RPAREN,")",line}; }
        else if (c == '{') { pos++; return {TokenType::LBRACE,"{",line}; }
        else if (c == '}') { pos++; return {TokenType::RBRACE,"}",line}; }
        else if (c == '[') { pos++; return {TokenType::LBRACKET,"[",line}; }
        else if (c == ']') { pos++; return {TokenType::RBRACKET,"]",line}; }
        else if (c == ';') { pos++; return {TokenType::SEMICOLON,";",line}; }
        else if (c == ',') { pos++; return {TokenType::COMMA,",",line}; }
        else if (c == '.') { pos++; return {TokenType::DOT,".",line}; }
        else if (c == '?') { pos++; return {TokenType::QUESTION,"?",line}; }
        else if (c == ':') { pos++; return {TokenType::COLON,":",line}; }
        else { pos++; return nextToken(); } // skip unknown char, try again
    }

    void skipWhitespaceAndComments() {
        while (pos < src.size()) {
            if (src[pos] == '\n') { line++; pos++; }
            else if (isspace((unsigned char)src[pos])) { pos++; }
            else if (pos+1 < src.size() && src[pos] == '/' && src[pos+1] == '/') {
                while (pos < src.size() && src[pos] != '\n') pos++;
            }
            else if (pos+1 < src.size() && src[pos] == '/' && src[pos+1] == '*') {
                pos += 2;
                while (pos+1 < src.size() && !(src[pos] == '*' && src[pos+1] == '/')) {
                    if (src[pos] == '\n') line++;
                    pos++;
                }
                pos += 2;
            }
            else break;
        }
    }

    Token readNumber() {
        size_t start = pos;
        while (pos < src.size() && (isdigit((unsigned char)src[pos]) || src[pos] == '.')) pos++;
        if (pos < src.size() && (src[pos] == 'e' || src[pos] == 'E')) {
            pos++;
            if (pos < src.size() && (src[pos] == '+' || src[pos] == '-')) pos++;
            while (pos < src.size() && isdigit((unsigned char)src[pos])) pos++;
        }
        return {TokenType::NUMBER, src.substr(start, pos-start), line};
    }

    // Regular '...' / "..." strings (and a fallback for stray nested `...`)
    Token readString() {
        char quote = src[pos++];
        std::string result;
        while (pos < src.size() && src[pos] != quote) {
            if (src[pos] == '\\') {
                pos++;
                if (pos < src.size()) {
                    char esc = src[pos++];
                    if (esc == 'n') result += '\n';
                    else if (esc == 't') result += '\t';
                    else if (esc == 'r') result += '\r';
                    else result += esc;
                }
            } else {
                if (src[pos] == '\n') line++;
                result += src[pos++];
            }
        }
        if (pos < src.size()) pos++; // closing quote
        return {TokenType::STRING, result, line};
    }

    // Reads a `...` template literal and expands ${...} into
    // ( "literal" + (expr) + "literal" + ... )
    void readTemplateLiteral(std::vector<Token>& tokens) {
        pos++; // skip opening `
        std::string current;
        bool wrotePart = false;

        tokens.push_back({TokenType::LPAREN, "(", line});

        auto flushLiteral = [&]() {
            if (wrotePart) tokens.push_back({TokenType::PLUS, "+", line});
            tokens.push_back({TokenType::STRING, current, line});
            wrotePart = true;
            current.clear();
        };

        while (pos < src.size() && src[pos] != '`') {
            if (src[pos] == '\\') {
                pos++;
                if (pos < src.size()) {
                    char esc = src[pos++];
                    if (esc == 'n') current += '\n';
                    else if (esc == 't') current += '\t';
                    else if (esc == 'r') current += '\r';
                    else if (esc == '`') current += '`';
                    else if (esc == '$') current += '$';
                    else current += esc;
                }
            }
            else if (src[pos] == '$' && pos+1 < src.size() && src[pos+1] == '{') {
                flushLiteral();
                pos += 2; // skip ${

                tokens.push_back({TokenType::PLUS, "+", line});
                tokens.push_back({TokenType::LPAREN, "(", line});

                int braceDepth = 1;
                while (pos < src.size()) {
                    Token t = nextToken();
                    if (t.type == TokenType::EOF_TOKEN) break; // unterminated ${ ... }
                    if (t.type == TokenType::LBRACE) braceDepth++;
                    if (t.type == TokenType::RBRACE) {
                        braceDepth--;
                        if (braceDepth == 0) break; // matching '}' for ${ - don't emit it
                    }
                    tokens.push_back(t);
                }

                tokens.push_back({TokenType::RPAREN, ")", line});
            }
            else {
                if (src[pos] == '\n') line++;
                current += src[pos++];
            }
        }
        if (pos < src.size()) pos++; // closing `

        flushLiteral();
        tokens.push_back({TokenType::RPAREN, ")", line});
    }

    Token readIdentifier() {
        size_t start = pos;
        while (pos < src.size() && (isalnum((unsigned char)src[pos]) || src[pos] == '_' || src[pos] == '$')) pos++;
        std::string word = src.substr(start, pos-start);
        if (word == "let")       return {TokenType::LET, word, line};
        if (word == "const")     return {TokenType::CONST, word, line};
        if (word == "var")       return {TokenType::VAR, word, line};
        if (word == "function")  return {TokenType::FUNCTION, word, line};
        if (word == "return")    return {TokenType::RETURN, word, line};
        if (word == "if")        return {TokenType::IF, word, line};
        if (word == "else")      return {TokenType::ELSE, word, line};
        if (word == "while")     return {TokenType::WHILE, word, line};
        if (word == "for")       return {TokenType::FOR, word, line};
        if (word == "do")        return {TokenType::DO, word, line};
        if (word == "switch")    return {TokenType::SWITCH, word, line};
        if (word == "case")      return {TokenType::CASE, word, line};
        if (word == "default")   return {TokenType::DEFAULT, word, line};
        if (word == "break")     return {TokenType::BREAK, word, line};
        if (word == "continue")  return {TokenType::CONTINUE, word, line};
        if (word == "new")       return {TokenType::NEW, word, line};
        if (word == "typeof")    return {TokenType::TYPEOF, word, line};
        if (word == "in")        return {TokenType::IN, word, line};
        if (word == "of")        return {TokenType::OF, word, line};
        if (word == "true")      return {TokenType::BOOLEAN, "true", line};
        if (word == "false")     return {TokenType::BOOLEAN, "false", line};
        if (word == "null")      return {TokenType::NULL_VAL, "null", line};
        if (word == "undefined") return {TokenType::UNDEFINED, "undefined", line};
        return {TokenType::IDENTIFIER, word, line};
    }
};