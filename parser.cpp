#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

#include "nodes.hpp"
#include "output.hpp"
#include "parser.hpp"

using earley::ParseTreeNode;

extern int yylineno;

// ===========================================================================
// 1. the grammar
// ===========================================================================

const char *const LANGUAGE_GRAMMAR = R"GRAMMAR(
Program -> Funcs
Funcs ->
Funcs -> FuncDecl Funcs
FuncDecl -> RetType 'ID' 'LPAREN' Formals 'RPAREN' 'LBRACE' Statements 'RBRACE'
RetType -> Type
RetType -> 'VOID'
Formals ->
Formals -> FormalsList
FormalsList -> FormalDecl
FormalsList -> FormalDecl 'COMMA' FormalsList
FormalDecl -> Type 'ID'
Statements -> Statement
Statements -> Statements Statement

Statement -> closed_Statement
Statement -> open_Statement

closed_Statement -> 'LBRACE' Statements 'RBRACE'
closed_Statement -> Type 'ID' 'SC'
closed_Statement -> Type 'ID' 'ASSIGN' Exp 'SC'
closed_Statement -> 'ID' 'ASSIGN' Exp 'SC'
closed_Statement -> 'ID' 'LBRACK' Exp 'RBRACK' 'ASSIGN' Exp 'SC'
closed_Statement -> Type 'ID' 'LBRACK' Exp 'RBRACK' 'SC'
closed_Statement -> Call 'SC'
closed_Statement -> 'RETURN' 'SC'
closed_Statement -> 'RETURN' Exp 'SC'
closed_Statement -> 'IF' 'LPAREN' Exp 'RPAREN' closed_Statement 'ELSE' closed_Statement
closed_Statement -> 'WHILE' 'LPAREN' Exp 'RPAREN' closed_Statement
closed_Statement -> 'BREAK' 'SC'
closed_Statement -> 'CONTINUE' 'SC'

open_Statement -> 'IF' 'LPAREN' Exp 'RPAREN' Statement
open_Statement -> 'IF' 'LPAREN' Exp 'RPAREN' closed_Statement 'ELSE' open_Statement
open_Statement -> 'WHILE' 'LPAREN' Exp 'RPAREN' open_Statement

Call -> 'ID' 'LPAREN' ExpList 'RPAREN'
Call -> 'ID' 'LPAREN' 'RPAREN'
ExpList -> Exp
ExpList -> Exp 'COMMA' ExpList
Type -> 'INT'
Type -> 'BYTE'
Type -> 'BOOL'

# OR has lower precedence than AND
Exp -> Exp 'OR' AndExp
Exp -> AndExp

# AND has lower precedence than Relops
AndExp -> AndExp 'AND' Relop2
AndExp -> Relop2

# EQ/NE (Relop2) have lower precedence than LT/GT/LE/GE (Relop1)
Relop2 -> Relop2 'EQ' Relop1
Relop2 -> Relop2 'NE' Relop1
Relop2 -> Relop1

# Relops have lower precedence than Binops
Relop1 -> Relop1 'LT' Binop2
Relop1 -> Relop1 'GT' Binop2
Relop1 -> Relop1 'LE' Binop2
Relop1 -> Relop1 'GE' Binop2
Relop1 -> Binop2

# ADD/SUB (Binop2) have lower precedence than MUL/DIV (Binop1)
Binop2 -> Binop2 'ADD' Binop1
Binop2 -> Binop2 'SUB' Binop1
Binop2 -> Binop1

# Binops have lower precedence than NOT / Cast (Unop)
Binop1 -> Binop1 'MUL' Unop
Binop1 -> Binop1 'DIV' Unop
Binop1 -> Unop

# Unops are NOT and type casting. Unops have lower precedence than Factor
Unop -> 'NOT' Unop
Unop -> 'LPAREN' Type 'RPAREN' Unop
Unop -> Factor

Factor -> 'LPAREN' Exp 'RPAREN'
Factor -> 'ID' 'LBRACK' Exp 'RBRACK'
Factor -> 'ID'
Factor -> Call
Factor -> 'NUM'
Factor -> 'NUM_B'
Factor -> 'STRING'
Factor -> 'TRUE'
Factor -> 'FALSE'
)GRAMMAR";

// ===========================================================================
// 2. building the AST
// ===========================================================================

namespace {

    const ParseTreeNode &child(const ParseTreeNode &n, size_t i) {
        return *n.children[i];
    }

    void setLine(const ParseTreeNode &tok) {
        yylineno = tok.token.location.start.line;
    }

    std::shared_ptr<ast::ID> makeID(const ParseTreeNode &leaf) {
        setLine(leaf);
        return std::make_shared<ast::ID>(leaf.token.value.c_str());
    }

    // Forward declarations
    std::shared_ptr<ast::Exp> buildExp(const ParseTreeNode &n);
    std::shared_ptr<ast::Statement> buildStatement(const ParseTreeNode &n);

    std::shared_ptr<ast::PrimitiveType> buildType(const ParseTreeNode &n) {
        const ParseTreeNode &tok = child(n, 0);
        setLine(tok);
        if (tok.label == "INT") {
            return std::make_shared<ast::PrimitiveType>(ast::BuiltInType::INT);
        }
        if (tok.label == "BYTE") {
            return std::make_shared<ast::PrimitiveType>(ast::BuiltInType::BYTE);
        }
        return std::make_shared<ast::PrimitiveType>(ast::BuiltInType::BOOL);
    }

    std::shared_ptr<ast::Type> buildRetType(const ParseTreeNode &n) {
        const ParseTreeNode &c0 = child(n, 0);
        if (c0.isLeaf) { // 'VOID'
            setLine(c0);
            return std::make_shared<ast::PrimitiveType>(ast::BuiltInType::VOID);
        }
        return buildType(c0);
    }

    std::shared_ptr<ast::ExpList> buildExpList(const ParseTreeNode &n) {
        if (n.children.size() == 1) {
            return std::make_shared<ast::ExpList>(buildExp(child(n, 0)));
        }
        // ExpList -> Exp 'COMMA' ExpList
        auto list = buildExpList(child(n, 2));
        list->push_front(buildExp(child(n, 0)));
        return list;
    }

    std::shared_ptr<ast::Call> buildCall(const ParseTreeNode &n) {
        auto id = makeID(child(n, 0));
        if (n.children.size() == 3) {
            setLine(child(n, 0));
            return std::make_shared<ast::Call>(id);
        }
        auto args = buildExpList(child(n, 2));
        setLine(child(n, 0));
        return std::make_shared<ast::Call>(id, args);
    }

    std::shared_ptr<ast::Exp> buildFactor(const ParseTreeNode &n) {
        if (n.children.size() == 3) {
            // Factor -> 'LPAREN' Exp 'RPAREN'
            return buildExp(child(n, 1));
        }
        if (n.children.size() == 4) {
            // Factor -> 'ID' 'LBRACK' Exp 'RBRACK'
            auto id = makeID(child(n, 0));
            auto index = buildExp(child(n, 2));
            setLine(child(n, 0));
            return std::make_shared<ast::ArrayDereference>(id, index);
        }

        const ParseTreeNode &c0 = child(n, 0);
        if (!c0.isLeaf) { // Call
            return buildCall(c0);
        }
        if (c0.label == "ID") {
            return makeID(c0);
        }
        setLine(c0);
        if (c0.label == "NUM") {
            return std::make_shared<ast::Num>(c0.token.value.c_str());
        }
        if (c0.label == "NUM_B") {
            return std::make_shared<ast::NumB>(c0.token.value.c_str());
        }
        if (c0.label == "STRING") {
            return std::make_shared<ast::String>(c0.token.value.c_str());
        }
        if (c0.label == "TRUE") {
            return std::make_shared<ast::Bool>(true);
        }
        return std::make_shared<ast::Bool>(false);
    }

    std::shared_ptr<ast::Exp> buildUnop(const ParseTreeNode &n) {
        if (n.children.size() == 1) {
            return buildFactor(child(n, 0));
        }
        if (n.children.size() == 2) {
            // Unop -> 'NOT' Unop
            auto exp = buildUnop(child(n, 1));
            setLine(child(n, 0));
            return std::make_shared<ast::Not>(exp);
        }
        // Unop -> 'LPAREN' Type 'RPAREN' Unop
        auto targetType = buildType(child(n, 1));
        auto exp = buildUnop(child(n, 3));
        setLine(child(n, 0));
        return std::make_shared<ast::Cast>(exp, targetType);
    }

    std::shared_ptr<ast::Exp> buildExp(const ParseTreeNode &n) {
        if (n.label == "Factor") {
            return buildFactor(n);
        }
        if (n.label == "Unop") {
            return buildUnop(n);
        }
        if (n.children.size() == 1) {
            return buildExp(child(n, 0));
        }

        // Binary operators: LHS -> LHS 'OP' RHS
        auto left = buildExp(child(n, 0));
        const ParseTreeNode &opTok = child(n, 1);
        auto right = buildExp(child(n, 2));
        setLine(opTok);

        const std::string &op = opTok.label;
        if (op == "OR") {
            return std::make_shared<ast::Or>(left, right);
        }
        if (op == "AND") {
            return std::make_shared<ast::And>(left, right);
        }
        if (op == "ADD") {
            return std::make_shared<ast::BinOp>(left, right, ast::BinOpType::ADD);
        }
        if (op == "SUB") {
            return std::make_shared<ast::BinOp>(left, right, ast::BinOpType::SUB);
        }
        if (op == "MUL") {
            return std::make_shared<ast::BinOp>(left, right, ast::BinOpType::MUL);
        }
        if (op == "DIV") {
            return std::make_shared<ast::BinOp>(left, right, ast::BinOpType::DIV);
        }
        if (op == "EQ") {
            return std::make_shared<ast::RelOp>(left, right, ast::RelOpType::EQ);
        }
        if (op == "NE") {
            return std::make_shared<ast::RelOp>(left, right, ast::RelOpType::NE);
        }
        if (op == "LT") {
            return std::make_shared<ast::RelOp>(left, right, ast::RelOpType::LT);
        }
        if (op == "GT") {
            return std::make_shared<ast::RelOp>(left, right, ast::RelOpType::GT);
        }
        if (op == "LE") {
            return std::make_shared<ast::RelOp>(left, right, ast::RelOpType::LE);
        }
        return std::make_shared<ast::RelOp>(left, right, ast::RelOpType::GE);
    }

    std::shared_ptr<ast::Statements> buildStatements(const ParseTreeNode &n) {
        if (n.children.size() == 1) {
            return std::make_shared<ast::Statements>(buildStatement(child(n, 0)));
        }
        // Statements -> Statements Statement (left-recursive)
        auto stmts = buildStatements(child(n, 0));
        stmts->push_back(buildStatement(child(n, 1)));
        return stmts;
    }

    std::shared_ptr<ast::Statement> buildStatement(const ParseTreeNode &n) {
        if (n.label == "Statement") {
            return buildStatement(child(n, 0));
        }

        const ParseTreeNode &c0 = child(n, 0);
        const size_t len = n.children.size();

        if (len == 2) {
            if (c0.label == "Call") {
                return buildCall(c0);
            }
            setLine(c0);
            if (c0.label == "RETURN") {
                return std::make_shared<ast::Return>();
            }
            if (c0.label == "BREAK") {
                return std::make_shared<ast::Break>();
            }
            return std::make_shared<ast::Continue>();
        }

        if (len == 3) {
            if (c0.label == "LBRACE") {
                return buildStatements(child(n, 1));
            }
            if (c0.label == "RETURN") {
                auto exp = buildExp(child(n, 1));
                setLine(c0);
                return std::make_shared<ast::Return>(exp);
            }
            // Type 'ID' 'SC'
            auto type = buildType(c0);
            auto id = makeID(child(n, 1));
            setLine(child(n, 1));
            return std::make_shared<ast::VarDecl>(id, type);
        }

        if (len == 4) {
            // 'ID' 'ASSIGN' Exp 'SC'
            auto id = makeID(c0);
            auto exp = buildExp(child(n, 2));
            setLine(c0);
            return std::make_shared<ast::Assign>(id, exp);
        }

        if (len == 5) {
            if (c0.label == "IF") {
                auto cond = buildExp(child(n, 2));
                auto thenStmt = buildStatement(child(n, 4));
                setLine(c0);
                return std::make_shared<ast::If>(cond, thenStmt);
            }
            if (c0.label == "WHILE") {
                auto cond = buildExp(child(n, 2));
                auto body = buildStatement(child(n, 4));
                setLine(c0);
                return std::make_shared<ast::While>(cond, body);
            }
            // Type 'ID' 'ASSIGN' Exp 'SC'
            auto type = buildType(c0);
            auto id = makeID(child(n, 1));
            auto exp = buildExp(child(n, 3));
            setLine(child(n, 1));
            return std::make_shared<ast::VarDecl>(id, type, exp);
        }

        if (len == 6) {
            // Type 'ID' 'LBRACK' Exp 'RBRACK' 'SC'
            auto primType = buildType(c0);
            auto id = makeID(child(n, 1));
            auto lengthExp = buildExp(child(n, 3));
            setLine(child(n, 1));
            auto arrType = std::make_shared<ast::ArrayType>(primType->type, lengthExp);
            return std::make_shared<ast::VarDecl>(id, arrType);
        }

        // len == 7
        if (c0.label == "IF") {
            auto cond = buildExp(child(n, 2));
            auto thenStmt = buildStatement(child(n, 4));
            auto elseStmt = buildStatement(child(n, 6));
            setLine(c0);
            return std::make_shared<ast::If>(cond, thenStmt, elseStmt);
        }

        // 'ID' 'LBRACK' Exp 'RBRACK' 'ASSIGN' Exp 'SC'
        // Note: ArrayAssign constructor expects (id, exp, index)
        auto id = makeID(c0);
        auto index = buildExp(child(n, 2));
        auto exp = buildExp(child(n, 5));
        setLine(c0);
        return std::make_shared<ast::ArrayAssign>(id, exp, index);
    }

    std::shared_ptr<ast::Formal> buildFormalDecl(const ParseTreeNode &n) {
        auto type = buildType(child(n, 0));
        auto id = makeID(child(n, 1));
        setLine(child(n, 1));
        return std::make_shared<ast::Formal>(id, type);
    }

    std::shared_ptr<ast::Formals> buildFormalsList(const ParseTreeNode &n) {
        if (n.children.size() == 1) {
            return std::make_shared<ast::Formals>(buildFormalDecl(child(n, 0)));
        }
        // FormalsList -> FormalDecl 'COMMA' FormalsList
        auto formals = buildFormalsList(child(n, 2));
        formals->push_front(buildFormalDecl(child(n, 0)));
        return formals;
    }

    std::shared_ptr<ast::Formals> buildFormals(const ParseTreeNode &n) {
        if (n.children.empty()) {
            return std::make_shared<ast::Formals>();
        }
        return buildFormalsList(child(n, 0));
    }

    std::shared_ptr<ast::FuncDecl> buildFuncDecl(const ParseTreeNode &n) {
        auto retType = buildRetType(child(n, 0));
        auto id = makeID(child(n, 1));
        auto formals = buildFormals(child(n, 3));
        auto body = buildStatements(child(n, 6));
        setLine(child(n, 1));
        return std::make_shared<ast::FuncDecl>(id, retType, formals, body);
    }

    std::shared_ptr<ast::Funcs> buildFuncs(const ParseTreeNode &n) {
        if (n.children.empty()) {
            return std::make_shared<ast::Funcs>();
        }
        // Funcs -> FuncDecl Funcs (right-recursive, printed forward)
        auto funcs = buildFuncs(child(n, 1));
        funcs->push_front(buildFuncDecl(child(n, 0)));
        return funcs;
    }

} // namespace

// Program -> Funcs
std::shared_ptr<ast::Node> buildProgram(const ParseTreeNode &root) {
    return buildFuncs(child(root, 0));
}