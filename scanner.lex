%{
#include "tokens.hpp"
#include "output.hpp"

char string_buf[1025];
%}

%option yylineno
%option noyywrap

whitespace          [\t\n\r ]

escape              \\([\\\"nrt0]|x(09|0[aA]|0[dD]|[2-6][0-9a-fA-F]|7[0-9a-eA-E]))
str_char            [\x20-\x21\x23-\x5B\x5D-\x7E\t]

%%

"void"                      return VOID;
"int"                       return INT;
"byte"                      return BYTE;
"bool"                      return BOOL;
"and"                       return AND;
"or"                        return OR;
"not"                       return NOT;
"true"                      return TRUE;
"false"                     return FALSE;
"return"                    return RETURN;
"if"                        return IF;
"else"                      return ELSE;
"while"                     return WHILE;
"break"                     return BREAK;
"continue"                  return CONTINUE;
";"                         return SC;
","                         return COMMA;
"("                         return LPAREN;
")"                         return RPAREN;
"{"                         return LBRACE;
"}"                         return RBRACE;

"["                         return LBRACK;//start added
"]"                         return RBRACK;

"=="                        return EQ;
"!="                        return NE;
"<"                         return LT;
">"                         return GT;
"<="                        return LE;
">="                        return GE;//end added

"="                         return ASSIGN;

"+"                         return ADD;//start added 2
"-"                         return SUB;
"*"                         return MUL;
"/"                         return DIV;//end added 2

\/\/[^\r\n]*                {}
[a-zA-Z][a-zA-Z0-9]*        return ID;
0|[1-9][0-9]*               return NUM;
(0|[1-9][0-9]*)b            return NUM_B;

\"({str_char}|{escape})*\"  return STRING;//start added 3 - why is the regex different?

 \"                          output::errorLex(yylineno); //what is this?
{whitespace}+               {}

.                           output::errorLex(yylineno);//end added 3

%%