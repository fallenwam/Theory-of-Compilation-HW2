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
𝑃𝑟𝑜𝑔𝑟𝑎𝑚 -> 𝐹𝑢𝑛𝑐𝑠
𝐹𝑢𝑛𝑐𝑠 ->
𝐹𝑢𝑛𝑐𝑠 -> 𝐹𝑢𝑛𝑐𝐷𝑒𝑐𝑙 𝐹𝑢𝑛𝑐𝑠
𝐹𝑢𝑛𝑐𝐷𝑒𝑐𝑙 -> 𝑅𝑒𝑡𝑇𝑦𝑝𝑒 𝐼𝐷 𝐿𝑃𝐴𝑅𝐸𝑁 𝐹𝑜𝑟𝑚𝑎𝑙𝑠 𝑅𝑃𝐴𝑅𝐸𝑁 𝐿𝐵𝑅𝐴𝐶𝐸 𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡𝑠 𝑅𝐵𝑅𝐴𝐶𝐸
𝑅𝑒𝑡𝑇𝑦𝑝𝑒 -> 𝑇𝑦𝑝𝑒
𝑅𝑒𝑡𝑇𝑦𝑝𝑒 -> 𝑉𝑂𝐼𝐷
𝐹𝑜𝑟𝑚𝑎𝑙𝑠 ->
𝐹𝑜𝑟𝑚𝑎𝑙𝑠 -> 𝐹𝑜𝑟𝑚𝑎𝑙𝑠𝐿𝑖𝑠𝑡
𝐹𝑜𝑟𝑚𝑎𝑙𝑠𝐿𝑖𝑠𝑡 -> 𝐹𝑜𝑟𝑚𝑎𝑙𝐷𝑒𝑐𝑙
𝐹𝑜𝑟𝑚𝑎𝑙𝑠𝐿𝑖𝑠𝑡 -> 𝐹𝑜𝑟𝑚𝑎𝑙𝐷𝑒𝑐𝑙 𝐶𝑂𝑀𝑀𝐴 𝐹𝑜𝑟𝑚𝑎𝑙𝑠𝐿𝑖𝑠𝑡
𝐹𝑜𝑟𝑚𝑎𝑙𝐷𝑒𝑐𝑙 -> 𝑇𝑦𝑝𝑒 𝐼𝐷
𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡𝑠 -> 𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡
𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡𝑠 -> 𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡𝑠 𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡
Statement -> closed_Statement
Statement -> open_Statement
closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝐿𝐵𝑅𝐴𝐶𝐸 𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡𝑠 𝑅𝐵𝑅𝐴𝐶𝐸
closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝑇𝑦𝑝𝑒 𝐼𝐷 𝑆𝐶
closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝑇𝑦𝑝𝑒 𝐼𝐷 𝐴𝑆𝑆𝐼𝐺𝑁 𝐸𝑥𝑝 𝑆𝐶
closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝐼𝐷 𝐴𝑆𝑆𝐼𝐺𝑁 𝐸𝑥𝑝 𝑆𝐶
closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝐼𝐷 𝐿𝐵𝑅𝐴𝐶𝐾 𝐸𝑥𝑝 𝑅𝐵𝑅𝐴𝐶𝐾 𝐴𝑆𝑆𝐼𝐺𝑁 𝐸𝑥𝑝 𝑆𝐶
closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝑇𝑦𝑝𝑒 𝐼𝐷 𝐿𝐵𝑅𝐴𝐶𝐾 𝐸𝑥𝑝 𝑅𝐵𝑅𝐴𝐶𝐾 𝑆𝐶
closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝐶𝑎𝑙𝑙 𝑆𝐶
closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝑅𝐸𝑇𝑈𝑅𝑁 𝑆𝐶
closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝑅𝐸𝑇𝑈𝑅𝑁 𝐸𝑥𝑝 𝑆𝐶
closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝐼𝐹 𝐿𝑃𝐴𝑅𝐸𝑁 𝐸𝑥𝑝 𝑅𝑃𝐴𝑅𝐸𝑁 closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 ELSE closed_statement
open_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝐼𝐹 𝐿𝑃𝐴𝑅𝐸𝑁 𝐸𝑥𝑝 𝑅𝑃𝐴𝑅𝐸𝑁 𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡
open_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝐼𝐹 𝐿𝑃𝐴𝑅𝐸𝑁 𝐸𝑥𝑝 𝑅𝑃𝐴𝑅𝐸𝑁 closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 𝐸𝐿𝑆𝐸 open_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡
closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝑊𝐻𝐼𝐿𝐸 𝐿𝑃𝐴𝑅𝐸𝑁 𝐸𝑥𝑝 𝑅𝑃𝐴𝑅𝐸𝑁 𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡
closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝐵𝑅𝐸𝐴𝐾 𝑆𝐶
closed_𝑆𝑡𝑎𝑡𝑒𝑚𝑒𝑛𝑡 -> 𝐶𝑂𝑁𝑇𝐼𝑁𝑈𝐸 𝑆𝐶
𝐶𝑎𝑙𝑙 -> 𝐼𝐷 𝐿𝑃𝐴𝑅𝐸𝑁 𝐸𝑥𝑝𝐿𝑖𝑠𝑡 𝑅𝑃𝐴𝑅𝐸𝑁
𝐶𝑎𝑙𝑙 -> 𝐼𝐷 𝐿𝑃𝐴𝑅𝐸𝑁 𝑅𝑃𝐴𝑅𝐸𝑁
𝐸𝑥𝑝𝐿𝑖𝑠𝑡 -> 𝐸𝑥𝑝
𝐸𝑥𝑝𝐿𝑖𝑠𝑡 -> 𝐸𝑥𝑝 𝐶𝑂𝑀𝑀𝐴 𝐸𝑥𝑝𝐿𝑖𝑠𝑡
𝑇𝑦𝑝𝑒 -> 𝐼𝑁𝑇
𝑇𝑦𝑝𝑒 -> 𝐵𝑌𝑇𝐸
𝑇𝑦𝑝𝑒 -> 𝐵𝑂𝑂𝐿
𝐸𝑥𝑝 -> 𝐿𝑃𝐴𝑅𝐸𝑁 𝐸𝑥𝑝 𝑅𝑃𝐴𝑅𝐸𝑁
𝐸𝑥𝑝 -> 𝐼𝐷 𝐿𝐵𝑅𝐴𝐶𝐾 𝐸𝑥𝑝 𝑅𝐵𝑅𝐴𝐶𝐾

Exp -> Term
Term -> Factor
𝐸𝑥𝑝 -> 𝐸𝑥𝑝 BINOP1 Term
𝐸𝑥𝑝 -> 𝐸𝑥𝑝 BINOP2 Term
BINOP1 -> MUL | DIV #CHECK THIS PLS
BINOP2 -> ADD | SUB
𝐸𝑥𝑝 -> 𝑁𝑈𝑀

# check in piazza about whether num_b can also be used in binop

𝐸𝑥𝑝 -> 𝐼𝐷
𝐸𝑥𝑝 -> 𝐶𝑎𝑙𝑙
𝐸𝑥𝑝 -> 𝑁𝑈𝑀_𝐵
𝐸𝑥𝑝 -> 𝑆𝑇𝑅𝐼𝑁𝐺
𝐸𝑥𝑝 -> 𝑇𝑅𝑈𝐸
𝐸𝑥𝑝 -> 𝐹𝐴𝐿𝑆𝐸
𝐸𝑥𝑝 -> 𝑁𝑂𝑇 𝐸𝑥𝑝
𝐸𝑥𝑝 -> 𝐸𝑥𝑝 𝐴𝑁𝐷 𝐸𝑥𝑝
𝐸𝑥𝑝 -> 𝐸𝑥𝑝 𝑂𝑅 𝐸𝑥𝑝
𝐸𝑥𝑝 -> 𝐸𝑥𝑝 𝑅𝐸𝐿𝑂𝑃 𝐸𝑥𝑝
𝐸𝑥𝑝 -> 𝐿𝑃𝐴𝑅𝐸𝑁 𝑇𝑦𝑝𝑒 𝑅𝑃𝐴𝑅𝐸 Exp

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