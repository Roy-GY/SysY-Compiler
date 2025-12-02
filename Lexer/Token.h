//
// Created by Roy on 25-9-25.
//

#ifndef TOKEN_H
#define TOKEN_H

#include <string>
#include <unordered_map>

#include "Token.h"

enum class TokenType;

class Token {

private:
    const TokenType type;
    const std::string value;
    const int lineNumber;

public:
    Token(TokenType type, const std::string& value, int lineNumber);

    TokenType getType() const;

    std::string getValue() const;

    int getLineNumber() const;
};

enum class TokenType {
    IDENFR,
    INTCON,
    STRCON,
    CONSTTK,
    INTTK,
    STATICTK,
    BREAKTK,
    CONTINUETK,
    IFTK,
    MAINTK,
    ELSETK,
    NOT,
    AND,
    OR,
    FORTK,
    RETURNTK,
    VOIDTK,
    PLUS,
    MINU,
    PRINTFTK,
    MULT,
    DIV,
    MOD,
    LSS,
    LEQ,
    GRE,
    GEQ,
    EQL,
    NEQ,
    SEMICN,
    COMMA,
    LPARENT,
    RPARENT,
    LBRACK,
    RBRACK,
    LBRACE,
    RBRACE,
    ASSIGN,
};

enum class ReservedWord {  // 保留字码
    MAINTK, // main
    CONSTTK, // const
    INTTK, // int
    BREAKTK, // break
    CONTINUETK, // continue
    IFTK, // if
    ELSETK, // else
    STATICTK, // static
    PRINTFTK, // printf
    RETURNTK, // return
    VOIDTK, // void
    FORTK // for
};

const std::unordered_map<std::string, TokenType> string2ReservedWord = {
    {"main",     TokenType::MAINTK},
    {"const",    TokenType::CONSTTK},
    {"int",      TokenType::INTTK},
    {"break",    TokenType::BREAKTK},
    {"if",       TokenType::IFTK},
    {"continue", TokenType::CONTINUETK},
    {"else",     TokenType::ELSETK},
    {"printf",   TokenType::PRINTFTK},
    {"return",   TokenType::RETURNTK},
    {"void",     TokenType::VOIDTK},
    {"static", TokenType::STATICTK},
    {"for", TokenType::FORTK}
};


const std::unordered_map<TokenType, std::string> token2Output = {
    {TokenType::IDENFR, "IDENFR"},
    {TokenType::INTCON, "INTCON"},
    {TokenType::STRCON, "STRCON"},
    {TokenType::CONSTTK, "CONSTTK"},
    {TokenType::INTTK, "INTTK"},
    {TokenType::STATICTK, "STATICTK"},
    {TokenType::BREAKTK, "BREAKTK"},
    {TokenType::CONTINUETK, "CONTINUETK"},
    {TokenType::IFTK, "IFTK"},
    {TokenType::MAINTK, "MAINTK"},
    {TokenType::ELSETK, "ELSETK"},
    {TokenType::NOT, "NOT"},
    {TokenType::AND, "AND"},
    {TokenType::OR, "OR"},
    {TokenType::FORTK, "FORTK"},
    {TokenType::RETURNTK, "RETURNTK"},
    {TokenType::VOIDTK, "VOIDTK"},
    {TokenType::PLUS, "PLUS"},
    {TokenType::MINU, "MINU"},
    {TokenType::PRINTFTK, "PRINTFTK"},
    {TokenType::MULT, "MULT"},
    {TokenType::DIV, "DIV"},
    {TokenType::MOD, "MOD"},
    {TokenType::LSS, "LSS"},
    {TokenType::LEQ, "LEQ"},
    {TokenType::GRE, "GRE"},
    {TokenType::GEQ, "GEQ"},
    {TokenType::EQL, "EQL"},
    {TokenType::NEQ, "NEQ"},
    {TokenType::SEMICN, "SEMICN"},
    {TokenType::COMMA, "COMMA"},
    {TokenType::LPARENT, "LPARENT"},
    {TokenType::RPARENT, "RPARENT"},
    {TokenType::LBRACK, "LBRACK"},
    {TokenType::RBRACK, "RBRACK"},
    {TokenType::LBRACE, "LBRACE"},
    {TokenType::RBRACE, "RBRACE"},
    {TokenType::ASSIGN, "ASSIGN"}
};


#endif //TOKEN_H
