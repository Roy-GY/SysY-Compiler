//
// Created by 14265 on 25-10-11.
//

#include "Token.h"

Token::Token(const TokenType type, const std::string& value, const int lineNumber): type(type), value(value), lineNumber(lineNumber) {}

TokenType Token::getType() const {
    return type;
}

std::string Token::getValue() const {
    return value;
}

int Token::getLineNumber() const {
    return lineNumber;
}
