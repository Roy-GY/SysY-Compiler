//
// Created by 14265 on 25-10-11.
//

#ifndef PARSER_H
#define PARSER_H

#include <vector>

#include "../Lexer/Lexer.h"
#include "Node.h"
#include "../Lexer/Token.h"


class Parser {

private:
    std::vector<Token*> tokens;
    std::ofstream& output1;
    std::ofstream& output2;
    int curPos;
    Node* root;
    std::vector<char> wrongReason;
    std::vector<int> wrongLine;

public:
    Parser(Lexer& lexer, std::ofstream& output1, std::ofstream& output2);

    void nextToken();

    void parse();

    void parseCompUnit();

    Node* parseDecl();

    Node * parseFuncDef();

    Node * parseMainFuncDef();

    Node * parseConstDecl();

    Node * parseVarDecl();

    Node * parseBType();

    Node * parseConstDef();

    Node * parseConstExp();

    Node * parseConstInitVal();

    Node * parseAddExp();

    Node * parseMulExp();

    Node * parseUnaryExp();

    Node * parseUnaryOp();

    Node * parseFuncRParams();

    Node * parsePrimaryExp();

    Node * parseExp();

    Node * parseLVal();

    Node * parseNumber();

    Node * parseVarDef();

    Node * parseInitVal();

    Node * parseFuncType();

    Node * parseFuncFParams();

    Node * parseBlock();

    Node * parseFuncFParam();

    Node * parseBlockItem();

    Node * parseStmt();

    Node * parseForStmt();

    Node * parseCond();

    bool assignEarlierThanSemicn();

    Node * parseLOrExp();

    Node * parseLAndExp();

    Node * parseEqExp();

    Node * parseRelExp();

    bool detectError();

    std::vector<char>& getWrongReason();

    std::vector<int>& getWrongLine();

    void output();

    Node* getRoot();
};



#endif //PARSER_H
