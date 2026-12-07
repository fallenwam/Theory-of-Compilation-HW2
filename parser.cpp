/* parser.cpp -- the file you write in this exercise (besides scanner.lex).
 *
 * It holds two things:
 *
 *   1. the grammar of the language, as text
 *   2. the code that builds the AST from the parse tree of a program
 *
 * The Earley library itself (Earley/) and the code that runs it
 * (parser_driver.cpp) are supplied; you do not need to change them.
 */

#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

#include "nodes.hpp"
#include "output.hpp"
#include "parser.hpp"

using earley::ParseTreeNode;

// ast::Node's constructor records the current value of yylineno as the node's
// line. Set it before constructing a node (see the tutorial slides).
extern int yylineno;

// ===========================================================================
// 1. the grammar
// ===========================================================================
//
// One rule per line:  Lhs -> Rhs1 'TERMINAL' Rhs2
// Terminals are written in single quotes, and their names are the ones in the
// KIND_NAMES table of parser_driver.cpp. The start symbol is the left-hand
// side of the first rule. '#' starts a comment.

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
open_Statement -> 'IF' 'LPAREN' Exp 'RPAREN' Statement
open_Statement -> 'IF' 'LPAREN' Exp 'RPAREN' closed_Statement 'ELSE' open_Statement
closed_Statement -> 'WHILE' 'LPAREN' Exp 'RPAREN' closed_Statement
open_Statement -> 'WHILE' 'LPAREN' Exp 'RPAREN' open_Statement
closed_Statement -> 'BREAK' 'SC'
closed_Statement -> 'CONTINUE' 'SC'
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

# EQ\NE (Relop2) have lower precedence than LT\GT\LE\GE (Relop1)
Relop2 -> Relop2 'EQ' Relop1
Relop2 -> Relop2 'NE' Relop1
Relop2 -> Relop1

# Relops have lower precedence than Binops
Relop1 -> Relop1 'LT' Binop2
Relop1 -> Relop1 'GT' Binop2
Relop1 -> Relop1 'LE' Binop2
Relop1 -> Relop1 'GE' Binop2
Relop1 -> Binop2

# ADD\SUB (Binop2) have lower precedence than MUL\DIV (Binop1)
Binop2 -> Binop2 'ADD' Binop1
Binop2 -> Binop2 'SUB' Binop1
Binop2 -> Binop1

# Binops have lower precedence than NOT Unop
Binop1 -> Binop1 'MUL' Factor
Binop1 -> Binop1 'DIV' Factor
Binop1 -> Unop

# Unops are NOT and type casting. Unops have lower precedence than parenthesis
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

    // The i-th symbol (counting from 0) of the right-hand side of the rule that
    // produced `n`.
    const ParseTreeNode &child(const ParseTreeNode &n, size_t i) {
        return *n.children[i];
    }

    // Funcs -> <epsilon>
    std::shared_ptr<ast::Funcs> buildFuncs(const ParseTreeNode &n) {
        if (n.children.empty()) {
            return std::make_shared<ast::Funcs>();
        }

        // TODO: the other rules of Funcs
        std::cerr << "buildFuncs: rule not handled yet" << std::endl;
        std::exit(1);
    }

    // TODO: one build function per non-terminal (or group of similar ones)

} // namespace

// Program -> Funcs
std::shared_ptr<ast::Node> buildProgram(const ParseTreeNode &root) {
    return buildFuncs(child(root, 0));
}


/*
 * WHAT TO DO:
 * 1. FIX GRAMMAR TO BE WELL DEFINED
 *
 */