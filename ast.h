#pragma once
#include <string>
#include <vector>
#include <memory>

struct ASTNode {
    virtual ~ASTNode() = default;
    virtual std::string type() const = 0;
};
using NodePtr = std::shared_ptr<ASTNode>;

// ---- Statements ----
struct Program : ASTNode {
    std::vector<NodePtr> body;
    std::string type() const override { return "Program"; }
};

struct VarDecl : ASTNode {
    std::string kind; // let / const / var
    std::string name;
    NodePtr init; // can be null
    std::string type() const override { return "VarDecl"; }
};

struct ExprStmt : ASTNode {
    NodePtr expr;
    std::string type() const override { return "ExprStmt"; }
};

struct BlockStmt : ASTNode {
    std::vector<NodePtr> body;
    std::string type() const override { return "BlockStmt"; }
};

struct IfStmt : ASTNode {
    NodePtr condition;
    NodePtr consequent;
    NodePtr alternate; // can be null
    std::string type() const override { return "IfStmt"; }
};

struct WhileStmt : ASTNode {
    NodePtr condition;
    NodePtr body;
    std::string type() const override { return "WhileStmt"; }
};

struct DoWhileStmt : ASTNode {
    NodePtr body;
    NodePtr condition;
    std::string type() const override { return "DoWhileStmt"; }
};

struct ForStmt : ASTNode {
    NodePtr init;       // can be null
    NodePtr condition;  // can be null
    NodePtr update;     // can be null
    NodePtr body;
    std::string type() const override { return "ForStmt"; }
};

struct ForOfStmt : ASTNode {
    std::string varKind;
    std::string varName;
    NodePtr iterable;
    NodePtr body;
    std::string type() const override { return "ForOfStmt"; }
};

struct ForInStmt : ASTNode {
    std::string varKind;
    std::string varName;
    NodePtr object;
    NodePtr body;
    std::string type() const override { return "ForInStmt"; }
};

struct ReturnStmt : ASTNode {
    NodePtr value; // can be null
    std::string type() const override { return "ReturnStmt"; }
};

struct BreakStmt : ASTNode {
    std::string type() const override { return "BreakStmt"; }
};

struct ContinueStmt : ASTNode {
    std::string type() const override { return "ContinueStmt"; }
};

struct FuncDecl : ASTNode {
    std::string name;
    std::vector<std::string> params;
    NodePtr body;
    std::string type() const override { return "FuncDecl"; }
};

struct SwitchCase {
    NodePtr test; // null = default
    std::vector<NodePtr> body;
};

struct SwitchStmt : ASTNode {
    NodePtr discriminant;
    std::vector<SwitchCase> cases;
    std::string type() const override { return "SwitchStmt"; }
};

// ---- Expressions ----
struct NumberLit : ASTNode {
    double value;
    std::string type() const override { return "NumberLit"; }
};

struct StringLit : ASTNode {
    std::string value;
    std::string type() const override { return "StringLit"; }
};

struct BoolLit : ASTNode {
    bool value;
    std::string type() const override { return "BoolLit"; }
};

struct NullLit : ASTNode {
    std::string type() const override { return "NullLit"; }
};

struct UndefinedLit : ASTNode {
    std::string type() const override { return "UndefinedLit"; }
};

struct Identifier : ASTNode {
    std::string name;
    std::string type() const override { return "Identifier"; }
};

struct BinaryExpr : ASTNode {
    std::string op;
    NodePtr left, right;
    std::string type() const override { return "BinaryExpr"; }
};

struct UnaryExpr : ASTNode {
    std::string op;
    NodePtr operand;
    bool prefix;
    std::string type() const override { return "UnaryExpr"; }
};

struct AssignExpr : ASTNode {
    std::string op;
    NodePtr left, right;
    std::string type() const override { return "AssignExpr"; }
};

struct CallExpr : ASTNode {
    NodePtr callee;
    std::vector<NodePtr> args;
    std::string type() const override { return "CallExpr"; }
};

struct MemberExpr : ASTNode {
    NodePtr object;
    NodePtr property;
    bool computed; // obj[x] vs obj.x
    std::string type() const override { return "MemberExpr"; }
};

struct ArrayExpr : ASTNode {
    std::vector<NodePtr> elements;
    bool hasSpread;
    std::string type() const override { return "ArrayExpr"; }
};

struct ObjectExpr : ASTNode {
    std::vector<std::pair<std::string, NodePtr>> props;
    std::string type() const override { return "ObjectExpr"; }
};

struct ArrowFunc : ASTNode {
    std::vector<std::string> params;
    NodePtr body; // BlockStmt or expression
    std::string type() const override { return "ArrowFunc"; }
};

struct FuncExpr : ASTNode {
    std::string name;
    std::vector<std::string> params;
    NodePtr body;
    std::string type() const override { return "FuncExpr"; }
};

struct TernaryExpr : ASTNode {
    NodePtr condition, consequent, alternate;
    std::string type() const override { return "TernaryExpr"; }
};

struct NewExpr : ASTNode {
    NodePtr callee;
    std::vector<NodePtr> args;
    std::string type() const override { return "NewExpr"; }
};

struct TypeofExpr : ASTNode {
    NodePtr operand;
    std::string type() const override { return "TypeofExpr"; }
};

struct SpreadExpr : ASTNode {
    NodePtr argument;
    std::string type() const override { return "SpreadExpr"; }
};

struct UpdateExpr : ASTNode {
    std::string op; // ++ or --
    NodePtr argument;
    bool prefix;
    std::string type() const override { return "UpdateExpr"; }
};