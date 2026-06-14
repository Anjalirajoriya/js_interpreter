#pragma once
#include "value.h"
#include "ast.h"
#include <cmath>
#include <algorithm>
#include <iostream>
#include <sstream>
#include <ctime>
#include <random>

// Value::getProperty and setProperty implementation
inline ValuePtr Value::getProperty(const std::string& key) const {
    // Array properties
    if (vtype == ValueType::Array && arr) {
        if (key == "length") return Value::number(arr->elements.size());
        try {
            size_t idx = std::stoul(key);
            if (idx < arr->elements.size()) return arr->elements[idx];
            return Value::undefined();
        } catch (...) {}
        // Array methods are returned as nullptr here, handled in interpreter
    }
    if (vtype == ValueType::String) {
        if (key == "length") return Value::number(sval.size());
        try {
            size_t idx = std::stoul(key);
            if (idx < sval.size()) return Value::string(std::string(1, sval[idx]));
            return Value::undefined();
        } catch (...) {}
    }
    if (vtype == ValueType::Object && obj) {
        auto it = obj->props.find(key);
        if (it != obj->props.end()) return it->second;
        return Value::undefined();
    }
    return Value::undefined();
}

inline void Value::setProperty(const std::string& key, ValuePtr val) {
    if (vtype == ValueType::Array && arr) {
        try {
            size_t idx = std::stoul(key);
            if (idx >= arr->elements.size()) arr->elements.resize(idx+1, Value::undefined());
            arr->elements[idx] = val;
            return;
        } catch (...) {}
        if (key == "length") {
            size_t newLen = (size_t)val->toNumber();
            arr->elements.resize(newLen, Value::undefined());
            return;
        }
    }
    if (vtype == ValueType::Object && obj) {
        obj->props[key] = val;
    }
}

class Interpreter {
    EnvPtr globalEnv;
    std::mt19937 rng;

public:
    Interpreter() : rng(std::random_device{}()) {
        globalEnv = std::make_shared<Environment>();
        setupGlobals();
    }

    ValuePtr run(NodePtr node) {
    return eval(node, globalEnv);
}

private:
    void setupGlobals() {
        // console.log
        auto consoleObj = Value::object();
        consoleObj->obj->props["log"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            for (size_t i = 0; i < args.size(); i++) {
                if (i > 0) std::cout << " ";
                std::cout << args[i]->toString();
            }
            std::cout << "\n";
            return Value::undefined();
        });
        globalEnv->define("console", consoleObj);

        // Math object
        auto mathObj = Value::object();
        mathObj->obj->props["PI"] = Value::number(M_PI);
        mathObj->obj->props["E"] = Value::number(M_E);
        mathObj->obj->props["floor"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(std::numeric_limits<double>::quiet_NaN());
            return Value::number(std::floor(args[0]->toNumber()));
        });
        mathObj->obj->props["ceil"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(std::numeric_limits<double>::quiet_NaN());
            return Value::number(std::ceil(args[0]->toNumber()));
        });
        mathObj->obj->props["round"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(std::numeric_limits<double>::quiet_NaN());
            return Value::number(std::round(args[0]->toNumber()));
        });
        mathObj->obj->props["abs"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(std::numeric_limits<double>::quiet_NaN());
            return Value::number(std::abs(args[0]->toNumber()));
        });
        mathObj->obj->props["sqrt"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(std::numeric_limits<double>::quiet_NaN());
            return Value::number(std::sqrt(args[0]->toNumber()));
        });
        mathObj->obj->props["pow"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::number(std::numeric_limits<double>::quiet_NaN());
            return Value::number(std::pow(args[0]->toNumber(), args[1]->toNumber()));
        });
        mathObj->obj->props["max"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(-std::numeric_limits<double>::infinity());
            double m = args[0]->toNumber();
            for (auto& a : args) m = std::max(m, a->toNumber());
            return Value::number(m);
        });
        mathObj->obj->props["min"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(std::numeric_limits<double>::infinity());
            double m = args[0]->toNumber();
            for (auto& a : args) m = std::min(m, a->toNumber());
            return Value::number(m);
        });
        mathObj->obj->props["log"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(std::numeric_limits<double>::quiet_NaN());
            return Value::number(std::log(args[0]->toNumber()));
        });
        mathObj->obj->props["sin"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::number(args.empty() ? 0 : std::sin(args[0]->toNumber()));
        });
        mathObj->obj->props["cos"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::number(args.empty() ? 0 : std::cos(args[0]->toNumber()));
        });
        mathObj->obj->props["trunc"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            return Value::number(args.empty() ? 0 : std::trunc(args[0]->toNumber()));
        });
        auto& rngRef = rng;
        mathObj->obj->props["random"] = Value::native([&rngRef](std::vector<ValuePtr>) -> ValuePtr {
            std::uniform_real_distribution<double> dist(0.0, 1.0);
            return Value::number(dist(const_cast<std::mt19937&>(rngRef)));
        });
        globalEnv->define("Math", mathObj);

        // parseInt, parseFloat
        globalEnv->define("parseInt", Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(std::numeric_limits<double>::quiet_NaN());
            std::string s = args[0]->toString();
            // trim
            size_t i = 0;
            while (i < s.size() && isspace(s[i])) i++;
            if (i == s.size()) return Value::number(std::numeric_limits<double>::quiet_NaN());
            int base = 10;
            if (args.size() > 1) base = (int)args[1]->toNumber();
            if (base == 0) base = 10;
            try {
                size_t idx;
                long long v = std::stoll(s.substr(i), &idx, base);
                return Value::number((double)v);
            } catch (...) { return Value::number(std::numeric_limits<double>::quiet_NaN()); }
        }));

        globalEnv->define("parseFloat", Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(std::numeric_limits<double>::quiet_NaN());
            try { return Value::number(std::stod(args[0]->toString())); }
            catch (...) { return Value::number(std::numeric_limits<double>::quiet_NaN()); }
        }));

        globalEnv->define("isNaN", Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::boolean(true);
            return Value::boolean(std::isnan(args[0]->toNumber()));
        }));

        globalEnv->define("isFinite", Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::boolean(false);
            return Value::boolean(std::isfinite(args[0]->toNumber()));
        }));

        globalEnv->define("String", Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::string("");
            return Value::string(args[0]->toString());
        }));

        globalEnv->define("Number", Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(0);
            return Value::number(args[0]->toNumber());
        }));

        globalEnv->define("Boolean", Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::boolean(false);
            return Value::boolean(args[0]->isTruthy());
        }));

        globalEnv->define("Array", Value::native([this](std::vector<ValuePtr> args) -> ValuePtr {
            auto arr = Value::array();
            if (args.size() == 1 && args[0]->vtype == ValueType::Number) {
                arr->arr->elements.resize((size_t)args[0]->nval, Value::undefined());
            } else {
                arr->arr->elements = args;
            }
            return arr;
        }));

        // Date object (basic)
        globalEnv->define("Date", Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            auto obj = Value::object();
            auto now = std::time(nullptr);
            obj->obj->props["getTime"] = Value::native([now](std::vector<ValuePtr>) -> ValuePtr {
                return Value::number((double)now * 1000);
            });
            return obj;
        }));

        // console.error
        consoleObj->obj->props["error"] = Value::native([](std::vector<ValuePtr> args) -> ValuePtr {
            for (size_t i = 0; i < args.size(); i++) {
                if (i > 0) std::cerr << " ";
                std::cerr << args[i]->toString();
            }
            std::cerr << "\n";
            return Value::undefined();
        });
    }

    // ---- Eval ----
    ValuePtr eval(NodePtr node, EnvPtr env) {
        if (!node) return Value::undefined();
        const std::string t = node->type();

        if (t == "Program") {
            auto* prog = static_cast<Program*>(node.get());
            // Hoist function declarations first
            for (auto& stmt : prog->body) {
                if (stmt->type() == "FuncDecl") hoistFunction(stmt, env);
            }
            ValuePtr last = Value::undefined();
            for (auto& stmt : prog->body) {
                if (stmt->type() != "FuncDecl") last = eval(stmt, env);
                else last = Value::undefined();
            }
            return last;
        }
        if (t == "BlockStmt") {
            auto* block = static_cast<BlockStmt*>(node.get());
            auto localEnv = std::make_shared<Environment>(env);
            // Hoist functions in block
            for (auto& s : block->body) if (s->type() == "FuncDecl") hoistFunction(s, localEnv);
            ValuePtr last = Value::undefined();
            for (auto& s : block->body) {
                if (s->type() != "FuncDecl") last = eval(s, localEnv);
            }
            return last;
        }
        if (t == "VarDecl") {
    auto* vd = static_cast<VarDecl*>(node.get());
    if ((vd->kind == "let" || vd->kind == "const") && env->vars.count(vd->name)) {
        throw std::runtime_error("SyntaxError: Identifier '" + vd->name + "' has already been declared");
    }
    ValuePtr val = vd->init ? eval(vd->init, env) : Value::undefined();
    env->define(vd->name, val, vd->kind == "const");
    return val;
}
        if (t == "FuncDecl") {
            return Value::undefined(); // already hoisted
        }
        if (t == "ExprStmt") {
            return eval(static_cast<ExprStmt*>(node.get())->expr, env);
        }
        if (t == "IfStmt") {
            auto* n = static_cast<IfStmt*>(node.get());
            if (eval(n->condition, env)->isTruthy()) return eval(n->consequent, env);
            else if (n->alternate) return eval(n->alternate, env);
            return Value::undefined();
        }
        if (t == "WhileStmt") {
            auto* n = static_cast<WhileStmt*>(node.get());
            while (eval(n->condition, env)->isTruthy()) {
                try { eval(n->body, env); }
                catch (BreakException&) { break; }
                catch (ContinueException&) { continue; }
            }
            return Value::undefined();
        }
        if (t == "DoWhileStmt") {
            auto* n = static_cast<DoWhileStmt*>(node.get());
            do {
                try { eval(n->body, env); }
                catch (BreakException&) { break; }
                catch (ContinueException&) {}
            } while (eval(n->condition, env)->isTruthy());
            return Value::undefined();
        }
        if (t == "ForStmt") {
            auto* n = static_cast<ForStmt*>(node.get());
            auto loopEnv = std::make_shared<Environment>(env);
            if (n->init) eval(n->init, loopEnv);
            while (!n->condition || eval(n->condition, loopEnv)->isTruthy()) {
                try { eval(n->body, loopEnv); }
                catch (BreakException&) { break; }
                catch (ContinueException&) {}
                if (n->update) eval(n->update, loopEnv);
            }
            return Value::undefined();
        }
        if (t == "ForOfStmt") {
            auto* n = static_cast<ForOfStmt*>(node.get());
            auto iterVal = eval(n->iterable, env);
            auto loopEnv = std::make_shared<Environment>(env);
            if (iterVal->vtype == ValueType::Array && iterVal->arr) {
                for (auto& elem : iterVal->arr->elements) {
                    loopEnv->define(n->varName, elem ? elem : Value::undefined());
                    try { eval(n->body, loopEnv); }
                    catch (BreakException&) { break; }
                    catch (ContinueException&) {}
                }
            } else if (iterVal->vtype == ValueType::String) {
                for (char c : iterVal->sval) {
                    loopEnv->define(n->varName, Value::string(std::string(1, c)));
                    try { eval(n->body, loopEnv); }
                    catch (BreakException&) { break; }
                    catch (ContinueException&) {}
                }
            }
            return Value::undefined();
        }
        if (t == "ForInStmt") {
            auto* n = static_cast<ForInStmt*>(node.get());
            auto obj = eval(n->object, env);
            auto loopEnv = std::make_shared<Environment>(env);
            if (obj->vtype == ValueType::Object && obj->obj) {
                for (auto& kv : obj->obj->props) {
                    loopEnv->define(n->varName, Value::string(kv.first));
                    try { eval(n->body, loopEnv); }
                    catch (BreakException&) { break; }
                    catch (ContinueException&) {}
                }
            } else if (obj->vtype == ValueType::Array && obj->arr) {
                for (size_t i = 0; i < obj->arr->elements.size(); i++) {
                    loopEnv->define(n->varName, Value::string(std::to_string(i)));
                    try { eval(n->body, loopEnv); }
                    catch (BreakException&) { break; }
                    catch (ContinueException&) {}
                }
            }
            return Value::undefined();
        }
        if (t == "ReturnStmt") {
            auto* n = static_cast<ReturnStmt*>(node.get());
            ValuePtr val = n->value ? eval(n->value, env) : Value::undefined();
            throw ReturnException{val};
        }
        if (t == "BreakStmt") { throw BreakException{}; }
        if (t == "ContinueStmt") { throw ContinueException{}; }
        if (t == "SwitchStmt") { return evalSwitch(node, env); }

        // Expressions
        if (t == "NumberLit") return Value::number(static_cast<NumberLit*>(node.get())->value);
        if (t == "StringLit") return Value::string(static_cast<StringLit*>(node.get())->value);
        if (t == "BoolLit") return Value::boolean(static_cast<BoolLit*>(node.get())->value);
        if (t == "NullLit") return Value::null();
        if (t == "UndefinedLit") return Value::undefined();
        if (t == "Identifier") {
            return env->get(static_cast<Identifier*>(node.get())->name);
        }
        if (t == "BinaryExpr") return evalBinary(node, env);
        if (t == "UnaryExpr") return evalUnary(node, env);
        if (t == "AssignExpr") return evalAssign(node, env);
        if (t == "UpdateExpr") return evalUpdate(node, env);
        if (t == "CallExpr") return evalCall(node, env);
        if (t == "MemberExpr") return evalMember(node, env);
        if (t == "ArrayExpr") return evalArray(node, env);
        if (t == "ObjectExpr") return evalObject(node, env);
        if (t == "TernaryExpr") {
            auto* n = static_cast<TernaryExpr*>(node.get());
            return eval(n->condition, env)->isTruthy() ? eval(n->consequent, env) : eval(n->alternate, env);
        }
        if (t == "ArrowFunc") {
            auto* n = static_cast<ArrowFunc*>(node.get());
            auto fn = std::make_shared<JSFunction>();
            fn->params = n->params; fn->body = n->body; fn->closure = env; fn->isArrow = true;
            return Value::function(fn);
        }
        if (t == "FuncExpr") {
            auto* n = static_cast<FuncExpr*>(node.get());
            auto fn = std::make_shared<JSFunction>();
            fn->name = n->name; fn->params = n->params; fn->body = n->body; fn->closure = env;
            return Value::function(fn);
        }
        if (t == "TypeofExpr") {
            auto* n = static_cast<TypeofExpr*>(node.get());
            try { return Value::string(eval(n->operand, env)->typeString()); }
            catch (...) { return Value::string("undefined"); }
        }
        if (t == "NewExpr") return evalNew(node, env);
        if (t == "SpreadExpr") return eval(static_cast<SpreadExpr*>(node.get())->argument, env);

        return Value::undefined();
    }

    void hoistFunction(NodePtr node, EnvPtr env) {
        auto* fn = static_cast<FuncDecl*>(node.get());
        auto fnVal = std::make_shared<JSFunction>();
        fnVal->name = fn->name; fnVal->params = fn->params; fnVal->body = fn->body; fnVal->closure = env;
        env->define(fn->name, Value::function(fnVal));
    }

    ValuePtr evalBinary(NodePtr node, EnvPtr env) {
        auto* n = static_cast<BinaryExpr*>(node.get());
        // Short-circuit
        if (n->op == "&&") {
            auto left = eval(n->left, env);
            if (!left->isTruthy()) return left;
            return eval(n->right, env);
        }
        if (n->op == "||") {
            auto left = eval(n->left, env);
            if (left->isTruthy()) return left;
            return eval(n->right, env);
        }

        auto left = eval(n->left, env);
        auto right = eval(n->right, env);
        const std::string& op = n->op;

        if (op == "+") {
            // String coercion
            if (left->vtype == ValueType::String || right->vtype == ValueType::String) {
                return Value::string(left->toString() + right->toString());
            }
            return Value::number(left->toNumber() + right->toNumber());
        }
        if (op == "-") return Value::number(left->toNumber() - right->toNumber());
        if (op == "*") return Value::number(left->toNumber() * right->toNumber());
        if (op == "/") return Value::number(left->toNumber() / right->toNumber());
        if (op == "%") {
            double l = left->toNumber(), r = right->toNumber();
            return Value::number(std::fmod(l, r));
        }
        if (op == "**") return Value::number(std::pow(left->toNumber(), right->toNumber()));
        if (op == "===") return Value::boolean(left->strictEquals(*right));
        if (op == "!==") return Value::boolean(!left->strictEquals(*right));
        if (op == "==") return Value::boolean(left->looseEquals(*right));
        if (op == "!=") return Value::boolean(!left->looseEquals(*right));
        if (op == "<") {
            if (left->vtype == ValueType::String && right->vtype == ValueType::String)
                return Value::boolean(left->sval < right->sval);
            return Value::boolean(left->toNumber() < right->toNumber());
        }
        if (op == ">") {
            if (left->vtype == ValueType::String && right->vtype == ValueType::String)
                return Value::boolean(left->sval > right->sval);
            return Value::boolean(left->toNumber() > right->toNumber());
        }
        if (op == "<=") {
            if (left->vtype == ValueType::String && right->vtype == ValueType::String)
                return Value::boolean(left->sval <= right->sval);
            return Value::boolean(left->toNumber() <= right->toNumber());
        }
        if (op == ">=") {
            if (left->vtype == ValueType::String && right->vtype == ValueType::String)
                return Value::boolean(left->sval >= right->sval);
            return Value::boolean(left->toNumber() >= right->toNumber());
        }
        return Value::undefined();
    }

    ValuePtr evalUnary(NodePtr node, EnvPtr env) {
        auto* n = static_cast<UnaryExpr*>(node.get());
        auto val = eval(n->operand, env);
        if (n->op == "!") return Value::boolean(!val->isTruthy());
        if (n->op == "-") return Value::number(-val->toNumber());
        if (n->op == "+") return Value::number(val->toNumber());
        return Value::undefined();
    }

    ValuePtr evalUpdate(NodePtr node, EnvPtr env) {
        auto* n = static_cast<UpdateExpr*>(node.get());
        double old = eval(n->argument, env)->toNumber();
        double nval = (n->op == "++") ? old + 1 : old - 1;
        auto newVal = Value::number(nval);
        // Write back
        assignTo(n->argument, newVal, env);
        return n->prefix ? newVal : Value::number(old);
    }

    void assignTo(NodePtr target, ValuePtr val, EnvPtr env) {
        if (target->type() == "Identifier") {
            env->set(static_cast<Identifier*>(target.get())->name, val);
        } else if (target->type() == "MemberExpr") {
            auto* mem = static_cast<MemberExpr*>(target.get());
            auto obj = eval(mem->object, env);
            std::string key;
            if (mem->computed) key = eval(mem->property, env)->toString();
            else key = static_cast<StringLit*>(mem->property.get())->value;
            obj->setProperty(key, val);
        }
    }

    ValuePtr evalAssign(NodePtr node, EnvPtr env) {
        auto* n = static_cast<AssignExpr*>(node.get());
        ValuePtr right = eval(n->right, env);
        if (n->op == "=") {
            assignTo(n->left, right, env);
            return right;
        }
        // Compound assignment
        auto left = eval(n->left, env);
        ValuePtr result;
        if (n->op == "+=") {
            if (left->vtype == ValueType::String || right->vtype == ValueType::String)
                result = Value::string(left->toString() + right->toString());
            else result = Value::number(left->toNumber() + right->toNumber());
        }
        else if (n->op == "-=") result = Value::number(left->toNumber() - right->toNumber());
        else if (n->op == "*=") result = Value::number(left->toNumber() * right->toNumber());
        else if (n->op == "/=") result = Value::number(left->toNumber() / right->toNumber());
        else if (n->op == "%=") result = Value::number(std::fmod(left->toNumber(), right->toNumber()));
        else result = right;
        assignTo(n->left, result, env);
        return result;
    }

    ValuePtr evalMember(NodePtr node, EnvPtr env) {
        auto* n = static_cast<MemberExpr*>(node.get());
        auto obj = eval(n->object, env);
        std::string key;
        if (n->computed) key = eval(n->property, env)->toString();
        else key = static_cast<StringLit*>(n->property.get())->value;
        auto prop = obj->getProperty(key);
        // Return methods bound to obj
        if (prop->vtype == ValueType::Undefined) {
            // Check for built-in methods
            return getBuiltinMethod(obj, key);
        }
        return prop;
    }

    ValuePtr getBuiltinMethod(ValuePtr obj, const std::string& key) {
        // Array methods
        if (obj->vtype == ValueType::Array) {
            return getArrayMethod(obj, key);
        }
        // String methods
        if (obj->vtype == ValueType::String) {
            return getStringMethod(obj, key);
        }
        // Number methods
        if (obj->vtype == ValueType::Number) {
            if (key == "toFixed") {
                return Value::native([obj](std::vector<ValuePtr> args) -> ValuePtr {
                    int digits = args.empty() ? 0 : (int)args[0]->toNumber();
                    std::ostringstream oss;
                    oss << std::fixed << std::setprecision(digits) << obj->nval;
                    return Value::string(oss.str());
                });
            }
            if (key == "toString") {
                return Value::native([obj](std::vector<ValuePtr> args) -> ValuePtr {
                    int base = args.empty() ? 10 : (int)args[0]->toNumber();
                    if (base == 10) return Value::string(obj->toString());
                    // Handle other bases
                    long long ival = (long long)obj->nval;
                    std::string result;
                    bool neg = ival < 0; if (neg) ival = -ival;
                    do { result = "0123456789abcdef"[ival % base] + result; ival /= base; } while (ival);
                    if (neg) result = "-" + result;
                    return Value::string(result);
                });
            }
        }
        return Value::undefined();
    }

    ValuePtr getArrayMethod(ValuePtr arr, const std::string& key) {
        if (key == "push") return Value::native([arr](std::vector<ValuePtr> args) -> ValuePtr {
            for (auto& a : args) arr->arr->elements.push_back(a);
            return Value::number(arr->arr->elements.size());
        });
        if (key == "pop") return Value::native([arr](std::vector<ValuePtr>) -> ValuePtr {
            if (arr->arr->elements.empty()) return Value::undefined();
            auto v = arr->arr->elements.back();
            arr->arr->elements.pop_back();
            return v;
        });
        if (key == "shift") return Value::native([arr](std::vector<ValuePtr>) -> ValuePtr {
            if (arr->arr->elements.empty()) return Value::undefined();
            auto v = arr->arr->elements.front();
            arr->arr->elements.erase(arr->arr->elements.begin());
            return v;
        });
        if (key == "unshift") return Value::native([arr](std::vector<ValuePtr> args) -> ValuePtr {
            arr->arr->elements.insert(arr->arr->elements.begin(), args.begin(), args.end());
            return Value::number(arr->arr->elements.size());
        });
        if (key == "reverse") return Value::native([arr](std::vector<ValuePtr>) -> ValuePtr {
            std::reverse(arr->arr->elements.begin(), arr->arr->elements.end());
            return arr;
        });
        if (key == "join") return Value::native([arr](std::vector<ValuePtr> args) -> ValuePtr {
            std::string sep = args.empty() ? "," : args[0]->toString();
            std::string result;
            for (size_t i = 0; i < arr->arr->elements.size(); i++) {
                if (i > 0) result += sep;
                auto& e = arr->arr->elements[i];
                if (e && e->vtype != ValueType::Undefined && e->vtype != ValueType::Null)
                    result += e->toString();
            }
            return Value::string(result);
        });
        if (key == "indexOf") return Value::native([arr](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(-1);
            for (size_t i = 0; i < arr->arr->elements.size(); i++) {
                if (arr->arr->elements[i]->strictEquals(*args[0])) return Value::number(i);
            }
            return Value::number(-1);
        });
        if (key == "includes") return Value::native([arr](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::boolean(false);
            for (auto& e : arr->arr->elements) if (e->strictEquals(*args[0])) return Value::boolean(true);
            return Value::boolean(false);
        });
        if (key == "slice") return Value::native([arr](std::vector<ValuePtr> args) -> ValuePtr {
            int len = arr->arr->elements.size();
            int start = args.empty() ? 0 : (int)args[0]->toNumber();
            int end = args.size() > 1 ? (int)args[1]->toNumber() : len;
            if (start < 0) start = std::max(0, len + start);
            if (end < 0) end = std::max(0, len + end);
            start = std::min(start, len); end = std::min(end, len);
            auto result = Value::array();
            for (int i = start; i < end; i++) result->arr->elements.push_back(arr->arr->elements[i]);
            return result;
        });
        if (key == "splice") return Value::native([arr](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::array();
            int len = arr->arr->elements.size();
            int start = (int)args[0]->toNumber();
            if (start < 0) start = std::max(0, len + start);
            start = std::min(start, len);
            int deleteCount = args.size() > 1 ? (int)args[1]->toNumber() : len - start;
            deleteCount = std::min(std::max(0, deleteCount), len - start);
            auto removed = Value::array();
            for (int i = start; i < start + deleteCount; i++) removed->arr->elements.push_back(arr->arr->elements[i]);
            arr->arr->elements.erase(arr->arr->elements.begin()+start, arr->arr->elements.begin()+start+deleteCount);
            for (size_t i = 2; i < args.size(); i++)
                arr->arr->elements.insert(arr->arr->elements.begin()+start+(i-2), args[i]);
            return removed;
        });
        if (key == "concat") return Value::native([arr](std::vector<ValuePtr> args) -> ValuePtr {
            auto result = Value::array();
            result->arr->elements = arr->arr->elements;
            for (auto& a : args) {
                if (a->vtype == ValueType::Array) for (auto& e : a->arr->elements) result->arr->elements.push_back(e);
                else result->arr->elements.push_back(a);
            }
            return result;
        });
        if (key == "sort") return Value::native([this, arr](std::vector<ValuePtr> args) -> ValuePtr {
            if (!args.empty() && (args[0]->vtype == ValueType::Function || args[0]->vtype == ValueType::NativeFunction)) {
                auto cmp = args[0];
                std::stable_sort(arr->arr->elements.begin(), arr->arr->elements.end(), [&](ValuePtr a, ValuePtr b) {
                    auto r = callFunction(cmp, {a, b});
                    return r->toNumber() < 0;
                });
            } else {
                std::stable_sort(arr->arr->elements.begin(), arr->arr->elements.end(), [](ValuePtr a, ValuePtr b) {
                    return a->toString() < b->toString();
                });
            }
            return arr;
        });
        if (key == "forEach") return Value::native([this, arr](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::undefined();
            auto cb = args[0];
            for (size_t i = 0; i < arr->arr->elements.size(); i++)
                callFunction(cb, {arr->arr->elements[i], Value::number(i), arr});
            return Value::undefined();
        });
        if (key == "map") return Value::native([this, arr](std::vector<ValuePtr> args) -> ValuePtr {
            auto result = Value::array();
            if (args.empty()) return result;
            auto cb = args[0];
            for (size_t i = 0; i < arr->arr->elements.size(); i++)
                result->arr->elements.push_back(callFunction(cb, {arr->arr->elements[i], Value::number(i), arr}));
            return result;
        });
        if (key == "filter") return Value::native([this, arr](std::vector<ValuePtr> args) -> ValuePtr {
            auto result = Value::array();
            if (args.empty()) return result;
            auto cb = args[0];
            for (size_t i = 0; i < arr->arr->elements.size(); i++) {
                if (callFunction(cb, {arr->arr->elements[i], Value::number(i), arr})->isTruthy())
                    result->arr->elements.push_back(arr->arr->elements[i]);
            }
            return result;
        });
        if (key == "reduce") return Value::native([this, arr](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::undefined();
            auto cb = args[0];
            size_t start = 0;
            ValuePtr acc;
            if (args.size() > 1) { acc = args[1]; }
            else { if (arr->arr->elements.empty()) throw std::runtime_error("reduce of empty array"); acc = arr->arr->elements[start++]; }
            for (size_t i = start; i < arr->arr->elements.size(); i++)
                acc = callFunction(cb, {acc, arr->arr->elements[i], Value::number(i), arr});
            return acc;
        });
        if (key == "find") return Value::native([this, arr](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::undefined();
            auto cb = args[0];
            for (size_t i = 0; i < arr->arr->elements.size(); i++)
                if (callFunction(cb, {arr->arr->elements[i], Value::number(i)})->isTruthy()) return arr->arr->elements[i];
            return Value::undefined();
        });
        if (key == "findIndex") return Value::native([this, arr](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(-1);
            auto cb = args[0];
            for (size_t i = 0; i < arr->arr->elements.size(); i++)
                if (callFunction(cb, {arr->arr->elements[i], Value::number(i)})->isTruthy()) return Value::number(i);
            return Value::number(-1);
        });
        if (key == "some") return Value::native([this, arr](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::boolean(false);
            auto cb = args[0];
            for (size_t i = 0; i < arr->arr->elements.size(); i++)
                if (callFunction(cb, {arr->arr->elements[i], Value::number(i)})->isTruthy()) return Value::boolean(true);
            return Value::boolean(false);
        });
        if (key == "every") return Value::native([this, arr](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::boolean(true);
            auto cb = args[0];
            for (size_t i = 0; i < arr->arr->elements.size(); i++)
                if (!callFunction(cb, {arr->arr->elements[i], Value::number(i)})->isTruthy()) return Value::boolean(false);
            return Value::boolean(true);
        });
        if (key == "flat") return Value::native([arr](std::vector<ValuePtr> args) -> ValuePtr {
            int depth = args.empty() ? 1 : (int)args[0]->toNumber();
            auto result = Value::array();
            std::function<void(std::vector<ValuePtr>&, int)> flatten = [&](std::vector<ValuePtr>& elems, int d) {
                for (auto& e : elems) {
                    if (d > 0 && e->vtype == ValueType::Array) flatten(e->arr->elements, d-1);
                    else result->arr->elements.push_back(e);
                }
            };
            flatten(arr->arr->elements, depth);
            return result;
        });
        if (key == "toString") return Value::native([arr](std::vector<ValuePtr>) -> ValuePtr {
            return Value::string(arr->toString());
        });
        if (key == "fill") return Value::native([arr](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return arr;
            ValuePtr fillVal = args[0];
            int len = arr->arr->elements.size();
            int start = args.size() > 1 ? (int)args[1]->toNumber() : 0;
            int end = args.size() > 2 ? (int)args[2]->toNumber() : len;
            if (start < 0) start = std::max(0, len+start);
            if (end < 0) end = std::max(0, len+end);
            for (int i = start; i < end && i < len; i++) arr->arr->elements[i] = fillVal;
            return arr;
        });
        return Value::undefined();
    }

    ValuePtr getStringMethod(ValuePtr str, const std::string& key) {
        if (key == "toUpperCase" || key == "toLocaleUpperCase") return Value::native([str](std::vector<ValuePtr>) -> ValuePtr {
            std::string s = str->sval; for (auto& c : s) c = toupper(c);
            return Value::string(s);
        });
        if (key == "toLowerCase" || key == "toLocaleLowerCase") return Value::native([str](std::vector<ValuePtr>) -> ValuePtr {
            std::string s = str->sval; for (auto& c : s) c = tolower(c);
            return Value::string(s);
        });
        if (key == "trim") return Value::native([str](std::vector<ValuePtr>) -> ValuePtr {
            std::string s = str->sval;
            size_t a = s.find_first_not_of(" \t\n\r"), b = s.find_last_not_of(" \t\n\r");
            if (a == std::string::npos) return Value::string("");
            return Value::string(s.substr(a, b-a+1));
        });
        if (key == "trimStart" || key == "trimLeft") return Value::native([str](std::vector<ValuePtr>) -> ValuePtr {
            std::string s = str->sval;
            size_t a = s.find_first_not_of(" \t\n\r");
            return Value::string(a == std::string::npos ? "" : s.substr(a));
        });
        if (key == "trimEnd" || key == "trimRight") return Value::native([str](std::vector<ValuePtr>) -> ValuePtr {
            std::string s = str->sval;
            size_t b = s.find_last_not_of(" \t\n\r");
            return Value::string(b == std::string::npos ? "" : s.substr(0, b+1));
        });
        if (key == "split") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            auto result = Value::array();
            if (args.empty() || args[0]->vtype == ValueType::Undefined) {
                result->arr->elements.push_back(Value::string(str->sval));
                return result;
            }
            std::string sep = args[0]->toString();
            if (sep.empty()) {
                for (char c : str->sval) result->arr->elements.push_back(Value::string(std::string(1, c)));
                return result;
            }
            std::string s = str->sval;
            size_t pos = 0, found;
            while ((found = s.find(sep, pos)) != std::string::npos) {
                result->arr->elements.push_back(Value::string(s.substr(pos, found-pos)));
                pos = found + sep.size();
            }
            result->arr->elements.push_back(Value::string(s.substr(pos)));
            return result;
        });
        if (key == "slice") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            int len = str->sval.size();
            int start = args.empty() ? 0 : (int)args[0]->toNumber();
            int end = args.size() > 1 ? (int)args[1]->toNumber() : len;
            if (start < 0) start = std::max(0, len+start);
            if (end < 0) end = std::max(0, len+end);
            start = std::min(start, len); end = std::min(end, len);
            return Value::string(str->sval.substr(start, std::max(0, end-start)));
        });
        if (key == "substring") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            int len = str->sval.size();
            int start = args.empty() ? 0 : std::max(0, (int)args[0]->toNumber());
            int end = args.size() > 1 ? std::max(0, (int)args[1]->toNumber()) : len;
            if (start > end) std::swap(start, end);
            start = std::min(start, len); end = std::min(end, len);
            return Value::string(str->sval.substr(start, end-start));
        });
        if (key == "indexOf") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(-1);
            size_t found = str->sval.find(args[0]->toString());
            return Value::number(found == std::string::npos ? -1 : (int)found);
        });
        if (key == "lastIndexOf") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(-1);
            size_t found = str->sval.rfind(args[0]->toString());
            return Value::number(found == std::string::npos ? -1 : (int)found);
        });
        if (key == "includes") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::boolean(false);
            return Value::boolean(str->sval.find(args[0]->toString()) != std::string::npos);
        });
        if (key == "startsWith") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::boolean(false);
            std::string sub = args[0]->toString();
            return Value::boolean(str->sval.substr(0, sub.size()) == sub);
        });
        if (key == "endsWith") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::boolean(false);
            std::string sub = args[0]->toString();
            if (sub.size() > str->sval.size()) return Value::boolean(false);
            return Value::boolean(str->sval.substr(str->sval.size()-sub.size()) == sub);
        });
        if (key == "replace") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::string(str->sval);
            std::string s = str->sval, pat = args[0]->toString(), rep = args[1]->toString();
            size_t pos = s.find(pat);
            if (pos != std::string::npos) s.replace(pos, pat.size(), rep);
            return Value::string(s);
        });
        if (key == "replaceAll") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.size() < 2) return Value::string(str->sval);
            std::string s = str->sval, pat = args[0]->toString(), rep = args[1]->toString();
            size_t pos = 0;
            while ((pos = s.find(pat, pos)) != std::string::npos) {
                s.replace(pos, pat.size(), rep);
                pos += rep.size();
            }
            return Value::string(s);
        });
        if (key == "repeat") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::string(str->sval);
            int n = (int)args[0]->toNumber();
            std::string result; for (int i = 0; i < n; i++) result += str->sval;
            return Value::string(result);
        });
        if (key == "padStart") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            int len = args.empty() ? 0 : (int)args[0]->toNumber();
            std::string pad = args.size() > 1 ? args[1]->toString() : " ";
            std::string s = str->sval;
            while ((int)s.size() < len) s = pad + s;
            return Value::string(s.substr(s.size() - std::max((int)s.size(), len)));
        });
        if (key == "padEnd") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            int len = args.empty() ? 0 : (int)args[0]->toNumber();
            std::string pad = args.size() > 1 ? args[1]->toString() : " ";
            std::string s = str->sval;
            while ((int)s.size() < len) s += pad;
            return Value::string(s.substr(0, len));
        });
        if (key == "charAt") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::string("");
            int i = (int)args[0]->toNumber();
            if (i < 0 || i >= (int)str->sval.size()) return Value::string("");
            return Value::string(std::string(1, str->sval[i]));
        });
        if (key == "charCodeAt") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::number(std::numeric_limits<double>::quiet_NaN());
            int i = (int)args[0]->toNumber();
            if (i < 0 || i >= (int)str->sval.size()) return Value::number(std::numeric_limits<double>::quiet_NaN());
            return Value::number((unsigned char)str->sval[i]);
        });
        if (key == "toString" || key == "valueOf") return Value::native([str](std::vector<ValuePtr>) -> ValuePtr {
            return Value::string(str->sval);
        });
        if (key == "at") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            if (args.empty()) return Value::undefined();
            int i = (int)args[0]->toNumber();
            if (i < 0) i = str->sval.size() + i;
            if (i < 0 || i >= (int)str->sval.size()) return Value::undefined();
            return Value::string(std::string(1, str->sval[i]));
        });
        if (key == "concat") return Value::native([str](std::vector<ValuePtr> args) -> ValuePtr {
            std::string s = str->sval;
            for (auto& a : args) s += a->toString();
            return Value::string(s);
        });
        return Value::undefined();
    }

    ValuePtr evalCall(NodePtr node, EnvPtr env) {
        auto* n = static_cast<CallExpr*>(node.get());

        // Resolve arguments
        std::vector<ValuePtr> args;
        for (auto& arg : n->args) {
            if (arg->type() == "SpreadExpr") {
                auto val = eval(static_cast<SpreadExpr*>(arg.get())->argument, env);
                if (val->vtype == ValueType::Array) for (auto& e : val->arr->elements) args.push_back(e);
                else args.push_back(val);
            } else {
                args.push_back(eval(arg, env));
            }
        }

        // Special case: member call (for 'this' context)
        if (n->callee->type() == "MemberExpr") {
            auto* mem = static_cast<MemberExpr*>(n->callee.get());
            auto obj = eval(mem->object, env);
            std::string key;
            if (mem->computed) key = eval(mem->property, env)->toString();
            else key = static_cast<StringLit*>(mem->property.get())->value;

            // Check own property first
            auto method = obj->getProperty(key);
            if (method->vtype == ValueType::Undefined) method = getBuiltinMethod(obj, key);
            if (method->vtype == ValueType::NativeFunction) return method->nfn(args);
            if (method->vtype == ValueType::Function) return callFunction(method, args);
            return Value::undefined();
        }

        auto callee = eval(n->callee, env);
        return callFunction(callee, args);
    }

    ValuePtr callFunction(ValuePtr fn, std::vector<ValuePtr> args) {
        if (fn->vtype == ValueType::NativeFunction) return fn->nfn(args);
        if (fn->vtype == ValueType::Function) {
            auto& f = fn->fn;
            auto fnEnv = std::make_shared<Environment>(f->closure);
            // Bind params
            for (size_t i = 0; i < f->params.size(); i++) {
                std::string pname = f->params[i];
                if (pname.substr(0,3) == "...") {
                    // Rest param
                    pname = pname.substr(3);
                    auto restArr = Value::array();
                    for (size_t j = i; j < args.size(); j++) restArr->arr->elements.push_back(args[j]);
                    fnEnv->define(pname, restArr);
                    break;
                } else {
                    fnEnv->define(pname, i < args.size() ? args[i] : Value::undefined());
                }
            }
            // Hoist functions in body
            if (f->body->type() == "BlockStmt") {
                auto* block = static_cast<BlockStmt*>(f->body.get());
                for (auto& s : block->body) if (s->type() == "FuncDecl") hoistFunction(s, fnEnv);
            }
            try {
                if (f->body->type() == "BlockStmt") {
                    auto* block = static_cast<BlockStmt*>(f->body.get());
                    for (auto& s : block->body) if (s->type() != "FuncDecl") eval(s, fnEnv);
                } else {
                    return eval(f->body, fnEnv);
                }
            } catch (ReturnException& ret) { return ret.value; }
            return Value::undefined();
        }
        throw std::runtime_error("TypeError: value is not a function");
    }

    ValuePtr evalArray(NodePtr node, EnvPtr env) {
        auto* n = static_cast<ArrayExpr*>(node.get());
        auto result = Value::array();
        for (auto& elem : n->elements) {
            if (elem->type() == "SpreadExpr") {
                auto val = eval(static_cast<SpreadExpr*>(elem.get())->argument, env);
                if (val->vtype == ValueType::Array) for (auto& e : val->arr->elements) result->arr->elements.push_back(e);
                else result->arr->elements.push_back(val);
            } else {
                result->arr->elements.push_back(eval(elem, env));
            }
        }
        return result;
    }

    ValuePtr evalObject(NodePtr node, EnvPtr env) {
        auto* n = static_cast<ObjectExpr*>(node.get());
        auto result = Value::object();
        for (auto& [key, valNode] : n->props) {
            result->obj->props[key] = eval(valNode, env);
        }
        return result;
    }

    ValuePtr evalSwitch(NodePtr node, EnvPtr env) {
        auto* n = static_cast<SwitchStmt*>(node.get());
        auto disc = eval(n->discriminant, env);
        bool matched = false;
        auto switchEnv = std::make_shared<Environment>(env);
        try {
            for (auto& sc : n->cases) {
                if (!matched) {
                    if (!sc.test) matched = true; // default
                    else if (eval(sc.test, env)->strictEquals(*disc)) matched = true;
                }
                if (matched) {
                    for (auto& stmt : sc.body) eval(stmt, switchEnv);
                }
            }
        } catch (BreakException&) {}
        return Value::undefined();
    }

    ValuePtr evalNew(NodePtr node, EnvPtr env) {
        auto* n = static_cast<NewExpr*>(node.get());
        std::vector<ValuePtr> args;
        for (auto& a : n->args) args.push_back(eval(a, env));

        // Check for built-in constructors by name
        if (n->callee->type() == "Identifier") {
            std::string name = static_cast<Identifier*>(n->callee.get())->name;
            if (name == "Array") {
                auto arr = Value::array();
                if (args.size() == 1 && args[0]->vtype == ValueType::Number)
                    arr->arr->elements.resize((size_t)args[0]->nval, Value::undefined());
                else arr->arr->elements = args;
                return arr;
            }
            if (name == "Date") {
                // Return basic date object
                auto obj = Value::object();
                obj->obj->props["getTime"] = Value::native([](std::vector<ValuePtr>) -> ValuePtr {
                    return Value::number((double)std::time(nullptr) * 1000);
                });
                return obj;
            }
        }

        auto callee = eval(n->callee, env);
        if (callee->vtype == ValueType::Function) {
            auto thisObj = Value::object();
            // Call as constructor
            auto& f = callee->fn;
            auto fnEnv = std::make_shared<Environment>(f->closure);
            fnEnv->define("this", thisObj);
            for (size_t i = 0; i < f->params.size(); i++)
                fnEnv->define(f->params[i], i < args.size() ? args[i] : Value::undefined());
            try {
                if (f->body->type() == "BlockStmt") {
                    auto* block = static_cast<BlockStmt*>(f->body.get());
                    for (auto& s : block->body) eval(s, fnEnv);
                }
            } catch (ReturnException& ret) {
                if (ret.value->vtype == ValueType::Object) return ret.value;
            }
            return thisObj;
        }
        return Value::object();
    }
};