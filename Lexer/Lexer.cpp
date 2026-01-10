//
// Created by 14265 on 25-9-25.
//

#include "Lexer.h"
#include "Token.h"

Lexer::Lexer(std::ifstream& input, std::ofstream& output2): input(input), output2(output2) {
}

void Lexer::processInput() {
    std::string line;
    int lineNumber = 1;

    // 逐行读取
    while (std::getline(input, line)) {

        this->processLine(line, lineNumber);

        lineNumber++;
    }
}

void Lexer::processLine(const std::string& line, const int lineNumber) {
    for (int i = 0; i < line.length(); i++) {
        //多行注释
        if (this->multiLineAnnotation) {
            while (i < line.length() - 1 && !( line[i] == '*' && line[i + 1] == '/') ){
                i++;
            }
            if (i == line.length() - 1 && !( line[i] == '*' && line[i + 1] == '/') ) {
                return;
            }
            this->multiLineAnnotation = false;
            i++;
            continue;
        }
        //
        const char curChar = line[i];
        if (isspace(curChar)) {
            continue;
        }
        //保留字和标识符
        else if (isalpha(curChar) || curChar == '_') {
            std::string token;
            while (i < line.length() && (isalpha(line[i]) || isdigit(line[i]) || line[i] == '_')) {
                token += line[i++];
            }
            i--;
            //保留字
            if (string2ReservedWord.find(token) != string2ReservedWord.end()) {
                this->tokens.push_back(new Token(string2ReservedWord.find(token)->second, token, lineNumber));
            }
            //标识符
            else {
                this->tokens.push_back(new Token(TokenType::IDENFR, token, lineNumber));
            }
        }
        //数字
        else if (isdigit(curChar)) {
            std::string token;
            while (i < line.length() && (isdigit(line[i]))) {
                token += line[i++];
            }
            i--;
            this->tokens.push_back(new Token(TokenType::INTCON, token, lineNumber));
        }
        //字符串常量
        else if (curChar == '\"') {
            std::string token;
            token += curChar;
            i++;
            while (i < line.length() && line[i] != '\"') {
                token += line[i++];
            }
            token += line[i];
            this->tokens.push_back(new Token(TokenType::STRCON, token, lineNumber));
        }
        //注释
        else if (curChar == '/') {
            //单行注释
            if (line[i + 1] == '/') {
                return;
            }
            //多行注释
            else if (line[i + 1] == '*') {
                this->multiLineAnnotation = true;
                i++;
                continue;
            }
            //除号
            else {
                this->tokens.push_back(new Token(TokenType::DIV, "/", lineNumber));
            }
        }
        else if (curChar == '!') {
            if (line[i + 1] == '=') {
                this->tokens.push_back(new Token(TokenType::NEQ, "!=", lineNumber));
                i++;
            }
            else {
                this->tokens.push_back(new Token(TokenType::NOT, "!", lineNumber));
            }
        }
        else if (curChar == '&') {
            if (line[i + 1] == '&') {
                this->tokens.push_back(new Token(TokenType::AND, "&&", lineNumber));
                i++;
            }
            else {
                this->wrongReason.push_back('a');
                this->wrongLine.push_back(lineNumber);
                this->tokens.push_back(new Token(TokenType::AND, "&", lineNumber));
            }
        }
        else if (curChar == '|') {
            if (line[i + 1] == '|') {
                this->tokens.push_back(new Token(TokenType::OR, "||", lineNumber));
                i++;
            }
            else {
                this->wrongReason.push_back('a');
                this->wrongLine.push_back(lineNumber);
                this->tokens.push_back(new Token(TokenType::OR, "|", lineNumber));
            }
        }
        else if (curChar == '+') {
            this->tokens.push_back(new Token(TokenType::PLUS, "+", lineNumber));
        }
        else if (curChar == '-') {
            this->tokens.push_back(new Token(TokenType::MINU, "-", lineNumber));
        }
        else if (curChar == '*') {
            this->tokens.push_back(new Token(TokenType::MULT, "*", lineNumber));
        }
        else if (curChar == '%') {
            this->tokens.push_back(new Token(TokenType::MOD, "%", lineNumber));
        }
        else if (curChar == '<') {
            if (line[i + 1] == '=') {
                this->tokens.push_back(new Token(TokenType::LEQ, "<=", lineNumber));
                i++;
            }
            else {
                this->tokens.push_back(new Token(TokenType::LSS, "<", lineNumber));
            }
        }
        else if (curChar == '>') {
            if (line[i + 1] == '=') {
                this->tokens.push_back(new Token(TokenType::GEQ, ">=", lineNumber));
                i++;
            }
            else {
                this->tokens.push_back(new Token(TokenType::GRE, ">", lineNumber));
            }
        }
        else if (curChar == '=') {
            if (line[i + 1] == '=') {
                this->tokens.push_back(new Token(TokenType::EQL, "==", lineNumber));
                i++;
            }
            else {
                this->tokens.push_back(new Token(TokenType::ASSIGN, "=", lineNumber));
            }
        }
        else if (curChar == ';') {
            this->tokens.push_back(new Token(TokenType::SEMICN, ";", lineNumber));
        }
        else if (curChar == ',') {
            this->tokens.push_back(new Token(TokenType::COMMA, ",", lineNumber));
        }
        else if (curChar == '(') {
            this->tokens.push_back(new Token(TokenType::LPARENT, "(", lineNumber));
        }
        else if (curChar == ')') {
            this->tokens.push_back(new Token(TokenType::RPARENT, ")", lineNumber));
        }
        else if (curChar == '[') {
            this->tokens.push_back(new Token(TokenType::LBRACK, "[", lineNumber));
        }
        else if (curChar == ']') {
            this->tokens.push_back(new Token(TokenType::RBRACK, "]", lineNumber));
        }
        else if (curChar == '{') {
            this->tokens.push_back(new Token(TokenType::LBRACE, "{", lineNumber));
        }
        else if (curChar == '}') {
            this->tokens.push_back(new Token(TokenType::RBRACE, "}", lineNumber));
        }
    }
}

std::vector<Token *>& Lexer::getTokens() {
    return tokens;
}

bool Lexer::detectError() {
    return !this->wrongReason.empty();
}

std::vector<char>& Lexer::getWrongReason() {
    return this->wrongReason;
}

std::vector<int>& Lexer::getWrongLine() {
    return this->wrongLine;
}