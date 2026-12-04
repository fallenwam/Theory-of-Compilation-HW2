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
Program     -> Funcs

Funcs       ->

# TODO: the rest of the grammar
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
