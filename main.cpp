#include "lexer.h"
#include "parser.h"
#include "interpreter.h"
#include <iostream>
#include <fstream>
#include <sstream>


std::string inspectValue(const ValuePtr& v) {
    if (!v) return "undefined";
    switch (v->vtype) {
        case ValueType::Undefined: return "undefined";
        case ValueType::Null: return "null";
        case ValueType::Boolean: return v->bval ? "true" : "false";
        case ValueType::Number: return v->toString();
        case ValueType::String: {
            std::string out = "'";
            for (char c : v->sval) {
                if (c == '\'' || c == '\\') out += '\\';
                if (c == '\n') { out += "\\n"; continue; }
                out += c;
            }
            out += "'";
            return out;
        }
        case ValueType::Array: {
            if (!v->arr || v->arr->elements.empty()) return "[]";
            std::string out = "[ ";
            for (size_t i = 0; i < v->arr->elements.size(); i++) {
                if (i > 0) out += ", ";
                out += inspectValue(v->arr->elements[i]);
            }
            out += " ]";
            return out;
        }
        case ValueType::Object: {
            if (!v->obj || v->obj->props.empty()) return "{}";
            std::string out = "{ ";
            bool first = true;
            for (auto& kv : v->obj->props) {
                if (!first) out += ", ";
                first = false;
                out += kv.first + ": " + inspectValue(kv.second);
            }
            out += " }";
            return out;
        }
        case ValueType::Function:
            return (v->fn && !v->fn->name.empty()) ? "[Function: " + v->fn->name + "]" : "[Function (anonymous)]";
        case ValueType::NativeFunction:
            return "[Function (native)]";
    }
    return "undefined";
}


// Count open braces/parens to know if input is complete
bool isComplete(const std::string& code) {
    int braces = 0, parens = 0, brackets = 0;
    bool inString = false;
    char strChar = 0;

    for (size_t i = 0; i < code.size(); i++) {
        char c = code[i];

        // Handle strings — don't count braces inside strings
        if (!inString && (c == '"' || c == '\'' || c == '`')) {
            inString = true; strChar = c;
        } else if (inString && c == strChar && (i == 0 || code[i-1] != '\\')) {
            inString = false;
        }
        if (inString) continue;

        // Skip single-line comments
        if (c == '/' && i+1 < code.size() && code[i+1] == '/') {
            while (i < code.size() && code[i] != '\n') i++;
            continue;
        }

        if (c == '{') braces++;
        else if (c == '}') braces--;
        else if (c == '(') parens++;
        else if (c == ')') parens--;
        else if (c == '[') brackets++;
        else if (c == ']') brackets--;
    }

    return braces <= 0 && parens <= 0 && brackets <= 0;
}



void runCode(const std::string& code, Interpreter& interp) {
    if (code.empty()) return;
    try {
        Lexer lexer(code);
        Parser parser(lexer.tokenize());
        interp.run(parser.parse());
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
    } catch (...) {
        std::cerr << "Error: 'return' is not valid outside of a function\n";
    }
}

int main(int argc, char* argv[]) {

    // Run a file if provided
    if (argc > 1) {
        std::ifstream file(argv[1]);
        if (!file.is_open()) { std::cerr << "Cannot open file: " << argv[1] << "\n"; return 1; }
        std::ostringstream oss; oss << file.rdbuf();
        try {
            Lexer lexer(oss.str());
            Parser parser(lexer.tokenize());
            Interpreter interp;
            interp.run(parser.parse());
        } catch (const std::exception& e) { std::cerr << "Error: " << e.what() << "\n"; }
        return 0;
    }

    // REPL mode
    Interpreter interp;
    std::string line, buffer;

    std::cout << "JS Interpreter  (type 'exit' to quit)\n";
    std::cout << "> ";

    while (std::getline(std::cin, line)) {
        if (line == "exit" || line == "quit") break;

        // Accumulate lines into buffer
        if (!buffer.empty()) buffer += "\n";
        buffer += line;

        // Only run when braces/parens are balanced
        if (isComplete(buffer)) {
            runCode(buffer, interp);
            buffer.clear();
            std::cout << "> ";
        } else {
            // Still waiting for closing braces — show ... prompt
            std::cout << "... ";
        }
    }

    return 0;
}