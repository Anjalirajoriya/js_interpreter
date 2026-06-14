#pragma once
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <variant>
#include <stdexcept>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <unordered_set>

struct Value;
using ValuePtr = std::shared_ptr<Value>;

// Forward decl
struct ASTNode;
using NodePtr = std::shared_ptr<ASTNode>;
struct Environment;
using EnvPtr = std::shared_ptr<Environment>;

// JS array
struct JSArray {
    std::vector<ValuePtr> elements;
};

// JS object
struct JSObject {
    std::map<std::string, ValuePtr> props;
};

// JS function (user-defined)
struct JSFunction {
    std::string name;
    std::vector<std::string> params;
    NodePtr body;
    EnvPtr closure;
    bool isArrow = false;
};

// Native C++ function
using NativeFn = std::function<ValuePtr(std::vector<ValuePtr>)>;

enum class ValueType {
    Undefined, Null, Boolean, Number, String,
    Array, Object, Function, NativeFunction
};

struct Value {
    ValueType vtype;
    bool bval = false;
    double nval = 0;
    std::string sval;
    std::shared_ptr<JSArray> arr;
    std::shared_ptr<JSObject> obj;
    std::shared_ptr<JSFunction> fn;
    NativeFn nfn;

    // Constructors
    static ValuePtr undefined() { auto v = std::make_shared<Value>(); v->vtype = ValueType::Undefined; return v; }
    static ValuePtr null() { auto v = std::make_shared<Value>(); v->vtype = ValueType::Null; return v; }
    static ValuePtr boolean(bool b) { auto v = std::make_shared<Value>(); v->vtype = ValueType::Boolean; v->bval = b; return v; }
    static ValuePtr number(double n) { auto v = std::make_shared<Value>(); v->vtype = ValueType::Number; v->nval = n; return v; }
    static ValuePtr string(const std::string& s) { auto v = std::make_shared<Value>(); v->vtype = ValueType::String; v->sval = s; return v; }
    static ValuePtr array() { auto v = std::make_shared<Value>(); v->vtype = ValueType::Array; v->arr = std::make_shared<JSArray>(); return v; }
    static ValuePtr object() { auto v = std::make_shared<Value>(); v->vtype = ValueType::Object; v->obj = std::make_shared<JSObject>(); return v; }
    static ValuePtr function(std::shared_ptr<JSFunction> f) { auto v = std::make_shared<Value>(); v->vtype = ValueType::Function; v->fn = f; return v; }
    static ValuePtr native(NativeFn f) { auto v = std::make_shared<Value>(); v->vtype = ValueType::NativeFunction; v->nfn = f; return v; }

    // Truthiness (JS rules)
    bool isTruthy() const {
        switch (vtype) {
            case ValueType::Undefined: return false;
            case ValueType::Null: return false;
            case ValueType::Boolean: return bval;
            case ValueType::Number: return nval != 0 && !std::isnan(nval);
            case ValueType::String: return !sval.empty();
            default: return true;
        }
    }

    // Convert to number (JS rules)
    double toNumber() const {
        switch (vtype) {
            case ValueType::Number: return nval;
            case ValueType::Boolean: return bval ? 1.0 : 0.0;
            case ValueType::String: {
                std::string trimmed = sval;
                // trim
                size_t s = trimmed.find_first_not_of(" \t\n\r");
                size_t e = trimmed.find_last_not_of(" \t\n\r");
                if (s == std::string::npos) return 0;
                trimmed = trimmed.substr(s, e-s+1);
                if (trimmed.empty()) return 0;
                try { return std::stod(trimmed); } catch (...) { return std::numeric_limits<double>::quiet_NaN(); }
            }
            case ValueType::Null: return 0;
            default: return std::numeric_limits<double>::quiet_NaN();
        }
    }

    // Convert to string (JS rules)
    std::string toString() const {
        switch (vtype) {
            case ValueType::Undefined: return "undefined";
            case ValueType::Null: return "null";
            case ValueType::Boolean: return bval ? "true" : "false";
            case ValueType::Number: {
                if (std::isnan(nval)) return "NaN";
                if (std::isinf(nval)) return nval > 0 ? "Infinity" : "-Infinity";
                // Remove trailing zeros
                if (nval == (long long)nval && std::abs(nval) < 1e15)
                    return std::to_string((long long)nval);
                std::ostringstream oss;
                oss << std::setprecision(15) << nval;
                std::string s = oss.str();
                // Remove trailing zeros after decimal point
                if (s.find('.') != std::string::npos) {
                    s.erase(s.find_last_not_of('0') + 1);
                    if (s.back() == '.') s.pop_back();
                }
                return s;
            }
            case ValueType::String: return sval;
            case ValueType::Array: {
                if (!arr) return "";
                std::string result;
                for (size_t i = 0; i < arr->elements.size(); i++) {
                    if (i > 0) result += ",";
                    auto& e = arr->elements[i];
                    if (e && e->vtype != ValueType::Undefined && e->vtype != ValueType::Null)
                        result += e->toString();
                }
                return result;
            }
            case ValueType::Object: return "[object Object]";
            case ValueType::Function:
            case ValueType::NativeFunction: return "[Function]";
            default: return "";
        }
    }

    std::string typeString() const {
        switch (vtype) {
            case ValueType::Undefined: return "undefined";
            case ValueType::Null: return "object"; // JS quirk
            case ValueType::Boolean: return "boolean";
            case ValueType::Number: return "number";
            case ValueType::String: return "string";
            case ValueType::Array: return "object";
            case ValueType::Object: return "object";
            case ValueType::Function:
            case ValueType::NativeFunction: return "function";
            default: return "undefined";
        }
    }

    bool strictEquals(const Value& other) const {
        if (vtype != other.vtype) return false;
        switch (vtype) {
            case ValueType::Undefined: return true;
            case ValueType::Null: return true;
            case ValueType::Boolean: return bval == other.bval;
            case ValueType::Number: return nval == other.nval;
            case ValueType::String: return sval == other.sval;
            default: return this == &other; // reference equality
        }
    }

    bool looseEquals(const Value& other) const {
        // Same type: use strict
        if (vtype == other.vtype) return strictEquals(other);
        // null == undefined
        if ((vtype == ValueType::Null && other.vtype == ValueType::Undefined) ||
            (vtype == ValueType::Undefined && other.vtype == ValueType::Null)) return true;
        // number & string
        if (vtype == ValueType::Number && other.vtype == ValueType::String)
            return nval == other.toNumber();
        if (vtype == ValueType::String && other.vtype == ValueType::Number)
            return toNumber() == other.nval;
        // bool -> number
        if (vtype == ValueType::Boolean)
            return Value(*this).toNumber() == other.toNumber();
        if (other.vtype == ValueType::Boolean)
            return toNumber() == Value(other).toNumber();
        return false;
    }

    // Get property
    ValuePtr getProperty(const std::string& key) const;
    // Set property
    void setProperty(const std::string& key, ValuePtr val);
};

// ---- Environment ----
// ---- Environment ----
// ---- Environment ----
struct Environment {
    std::map<std::string, ValuePtr> vars;
    std::unordered_set<std::string> constants;
    std::shared_ptr<Environment> parent;

    Environment(std::shared_ptr<Environment> p = nullptr) : parent(p) {}

    void define(const std::string& name, ValuePtr val, bool isConst = false) {
        vars[name] = val;
        if (isConst) constants.insert(name);
        else constants.erase(name);
    }

    ValuePtr get(const std::string& name) {
        if (vars.count(name)) return vars[name];
        if (parent) return parent->get(name);
        throw std::runtime_error("ReferenceError: " + name + " is not defined");
    }

    bool set(const std::string& name, ValuePtr val) {
        if (vars.count(name)) {
            if (constants.count(name)) {
                throw std::runtime_error("TypeError: Assignment to constant variable '" + name + "'");
            }
            vars[name] = val;
            return true;
        }
        if (parent) return parent->set(name, val);
        throw std::runtime_error("ReferenceError: " + name + " is not defined");
    }

    bool has(const std::string& name) {
        if (vars.count(name)) return true;
        if (parent) return parent->has(name);
        return false;
    }
};

// Exceptions for control flow
struct ReturnException { ValuePtr value; };
struct BreakException {};
struct ContinueException {};