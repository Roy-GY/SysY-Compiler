//
// Created by 14265 on 25-10-11.
//

#include "Parser.h"
#include "../Lexer/Lexer.h"

#include <cassert>
#include <iostream>

Parser::Parser(Lexer& lexer, std::ofstream& output1, std::ofstream& output2): output1(output1), output2(output2) {
    this->tokens = lexer.getTokens();
    curPos = -1;
    root = nullptr;
}

void Parser::parse() {
    this->nextToken();
    this->parseCompUnit();
}

void Parser::nextToken() {
    if (curPos < (int)tokens.size()) {
        curPos++;
    }
}

//CompUnit → {Decl} {FuncDef} MainFuncDef
//FIRST(Decl) = {const int IDENFER, static int IDENFER, int IDENFER}
//FIRST(FuncDef) = {void IDENFER(, int IDENFER(}
//FIRST(MainFuncDef) = {int main(}
void Parser::parseCompUnit() {
    this->root = new Node(GrammarItemType::CompUnit);
    this->root->setParent(nullptr);
    Node *child = nullptr;
    //Decl
    while (this->tokens[curPos + 2]->getType() != TokenType::LPARENT) { //Decl
        child = this->parseDecl();
        this->root->addChild(child);
        child->setParent(root);
    }
    //FuncDef
    while (this->tokens[curPos + 1]->getType() != TokenType::MAINTK) { //FuncDecl
        child = this->parseFuncDef();
        this->root->addChild(child);
        child->setParent(root);
    }
    //MainFuncDef
    child = this->parseMainFuncDef();
    this->root->addChild(child);
    child->setParent(root);
}

//Decl → ConstDecl | VarDecl
//FIRST(ConstDecl) = {const}
//FIRST(VarDecl) = {static, int}
Node* Parser::parseDecl() {
    Node *decl = new Node(GrammarItemType::Decl);
    Node *child = nullptr;
    if (this->tokens[curPos]->getType() == TokenType::CONSTTK) { //ConstDecl
        child = this->parseConstDecl();
        decl->addChild(child);
        child->setParent(decl);
    }
    else { //VarDecl
        child = this->parseVarDecl();
        decl->addChild(child);
        child->setParent(decl);
    }
    return decl;
}

//ConstDecl → 'const' BType ConstDef { ',' ConstDef } ';' // i
Node *Parser::parseConstDecl() {
    Node *constDecl = new Node(GrammarItemType::ConstDecl);
    Node *child = nullptr;
    //const
    assert(this->tokens[curPos]->getType() == TokenType::CONSTTK);
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    constDecl->addChild(child);
    child->setParent(constDecl);
    //BType
    child = this->parseBType();
    constDecl->addChild(child);
    child->setParent(constDecl);
    //ConstDef { ',' ConstDef}
    while (true) {
        child = this->parseConstDef();
        constDecl->addChild(child);
        child->setParent(constDecl);
        if (this->tokens[curPos]->getType() == TokenType::COMMA) {
            child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
            this->nextToken();
            constDecl->addChild(child);
            child->setParent(constDecl);
        }
        else {
            break;
        }
    }
    //';'
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    if (this->tokens[curPos]->getType() != TokenType::SEMICN) {
        this->wrongReason.push_back('i');
        this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
    }
    else {
        this->nextToken();
    }
    constDecl->addChild(child);
    child->setParent(constDecl);

    return constDecl;
}

//BType → 'int'
Node *Parser::parseBType() {
    Node *bType = new Node(GrammarItemType::BType);
    Node *child = nullptr;
    //'int'
    assert(this->tokens[curPos]->getType() == TokenType::INTTK);
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    bType->addChild(child);
    child->setParent(bType);
    return bType;
}

//ConstDef → Ident [ '[' ConstExp ']' ] '=' ConstInitVal // k
Node *Parser::parseConstDef() {
    Node *constDef = new Node(GrammarItemType::ConstDef);
    Node *child = nullptr;
    //Ident
    assert(this->tokens[curPos]->getType() == TokenType::IDENFR);
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    constDef->addChild(child);
    child->setParent(constDef);
    //[ '[' ConstExp ']' ]
    if (this->tokens[curPos]->getType() == TokenType::LBRACK) {
        //'['
        assert(this->tokens[curPos]->getType() == TokenType::LBRACK);
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        constDef->addChild(child);
        child->setParent(constDef);
        //ConstExp
        child = this->parseConstExp();
        constDef->addChild(child);
        child->setParent(constDef);
        //']'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        if (this->tokens[curPos]->getType() != TokenType::RBRACK) {
            this->wrongReason.push_back('k');
            this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
        }
        else {
            this->nextToken();
        }
        constDef->addChild(child);
        child->setParent(constDef);

    }
    //'='
    assert(this->tokens[curPos]->getType() == TokenType::ASSIGN);
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    constDef->addChild(child);
    child->setParent(constDef);
    //ConstInitVal
    child = this->parseConstInitVal();
    constDef->addChild(child);
    child->setParent(constDef);

    return constDef;
}

//ConstExp → AddExp
Node *Parser::parseConstExp() {
    Node *constExp = new Node(GrammarItemType::ConstExp);
    Node *child = nullptr;
    //AddExp
    child = this->parseAddExp();
    constExp->addChild(child);
    child->setParent(constExp);
    return constExp;
}

//AddExp → MulExp | AddExp ('+' | '−') MulExp ！！！解析时还是应该按照这行！！！
//AddExp → MulExp { ('+' | '−') MulExp }
Node *Parser::parseAddExp() {
    Node *addExp = new Node(GrammarItemType::AddExp);
    Node *child = nullptr;
    //MulExp { ('+' | '−') MulExp }
    while (true) {
        child = this->parseMulExp();
        addExp->addChild(child);
        child->setParent(addExp);
        if (this->tokens[curPos]->getType() == TokenType::PLUS ||
            this->tokens[curPos]->getType() == TokenType::MINU) {
            //如果右侧还有，将左侧UnaryExp向上升级
            Node *tmp = new Node(GrammarItemType::AddExp);
            tmp->addChild(addExp);
            addExp->setParent(tmp);
            addExp = tmp;
            //'+' | '−'
            child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
            this->nextToken();
            addExp->addChild(child);
            child->setParent(addExp);
        }
        else {
            break;
        }
    }
    return addExp;
}

//MulExp → UnaryExp | MulExp ('*' | '/' | '%') UnaryExp ！！！解析时还是应该按照这行！！！
//MulExp → UnaryExp { ('*' | '/' | '%') UnaryExp }
Node *Parser::parseMulExp() {
    Node *mulExp = new Node(GrammarItemType::MulExp);
    Node *child = nullptr;
    while (true) {
        child = this->parseUnaryExp();
        mulExp->addChild(child);
        child->setParent(mulExp);
        if (this->tokens[curPos]->getType() == TokenType::MULT ||
            this->tokens[curPos]->getType() == TokenType::DIV ||
            this->tokens[curPos]->getType() == TokenType::MOD) {
            //如果右侧还有，将左侧UnaryExp向上升级
            Node *tmp = new Node(GrammarItemType::MulExp);
            tmp->addChild(mulExp);
            mulExp->setParent(tmp);
            mulExp = tmp;
            //'*' | '/' | '%'
            child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
            this->nextToken();
            mulExp->addChild(child);
            child->setParent(mulExp);
        }
        else {
            break;
        }
    }
    return mulExp;
}

//UnaryExp → PrimaryExp | Ident '(' [FuncRParams] ')' | UnaryOp UnaryExp | getint() // j
//FIRST(PrimaryExp) = { '(', Ident, Number }
//FIRST(Ident) = { Ident }
//FIRST(UnaryOp) = {'+', '-', '!'}
Node *Parser::parseUnaryExp() {
    Node *unaryExp = new Node(GrammarItemType::UnaryExp);
    Node *child = nullptr;
    //UnaryOp UnaryExp
    if (this->tokens[curPos]->getType() == TokenType::PLUS ||
        this->tokens[curPos]->getType() == TokenType::MINU ||
        this->tokens[curPos]->getType() == TokenType::NOT) {
        //UnaryOp
        child = this->parseUnaryOp();
        unaryExp->addChild(child);
        child->setParent(unaryExp);
        //UnaryExp
        child = this->parseUnaryExp();
        unaryExp->addChild(child);
        child->setParent(unaryExp);
    }
    //Ident '(' [FuncRParams] ')'
    else if (this->tokens[curPos]->getType() == TokenType::IDENFR &&
             this->tokens[curPos + 1]->getType() == TokenType::LPARENT) {
        //Ident
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        unaryExp->addChild(child);
        child->setParent(unaryExp);
        //'('
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        unaryExp->addChild(child);
        child->setParent(unaryExp);
        //[FuncRParams]
        //sum()+5; sum()*5;
        //sum(+5; sum(*5;
        if (this->tokens[curPos]->getType() == TokenType::LPARENT ||
            this->tokens[curPos]->getType() == TokenType::IDENFR ||
            this->tokens[curPos]->getType() == TokenType::INTCON ||
            this->tokens[curPos]->getType() == TokenType::PLUS ||
            this->tokens[curPos]->getType() == TokenType::MINU ||
            this->tokens[curPos]->getType() == TokenType::NOT) {
            child = this->parseFuncRParams();
            unaryExp->addChild(child);
            child->setParent(unaryExp);
        }
        //')'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        if (this->tokens[curPos]->getType() != TokenType::RPARENT) {
            this->wrongReason.push_back('j');
            this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
        }
        else {
            this->nextToken();
        }
        unaryExp->addChild(child);
        child->setParent(unaryExp);
    }
    //PrimaryExp
    else {
        child = this->parsePrimaryExp();
        unaryExp->addChild(child);
        child->setParent(unaryExp);
    }
    return unaryExp;
}

//UnaryOp → '+' | '−' | '!'
Node *Parser::parseUnaryOp() {
    Node *unaryExp = new Node(GrammarItemType::UnaryOp);
    Node *child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    unaryExp->addChild(child);
    child->setParent(unaryExp);
    return unaryExp;
}

//FuncRParams → Exp { ',' Exp }
Node *Parser::parseFuncRParams() {
    Node *funcRParams = new Node(GrammarItemType::FuncRParams);
    Node *child = nullptr;
    while (true) {
        child = this->parseExp();
        funcRParams->addChild(child);
        child->setParent(funcRParams);
        if (this->tokens[curPos]->getType() == TokenType::COMMA) {
            child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
            this->nextToken();
            funcRParams->addChild(child);
            child->setParent(funcRParams);
        }
        else {
            break;
        }
    }
    return funcRParams;
}

//Exp → AddExp
Node *Parser::parseExp() {
    Node *exp = new Node(GrammarItemType::Exp);
    Node *child = this->parseAddExp();
    exp->addChild(child);
    child->setParent(exp);
    return exp;
}

//PrimaryExp → '(' Exp ')' | LVal | Number // j
//FIRST('(' Exp ')') = { '(' }
//FIRST(Lval) = { Ident }
//FIRST(Number) = { Number }
Node *Parser::parsePrimaryExp() {
    Node *primaryExp = new Node(GrammarItemType::PrimaryExp);
    Node *child = nullptr;
    //'(' Exp ')'
    if (this->tokens[curPos]->getType() == TokenType::LPARENT) {
        //'('
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        primaryExp->addChild(child);
        child->setParent(primaryExp);
        //Exp
        child = this->parseExp();
        primaryExp->addChild(child);
        child->setParent(primaryExp);
        //')'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        if (this->tokens[curPos]->getType() != TokenType::RPARENT) {
            this->wrongReason.push_back('j');
            this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
        }
        else {
            this->nextToken();
        }
        primaryExp->addChild(child);
        child->setParent(primaryExp);
    }
    //LVal
    else if (this->tokens[curPos]->getType() == TokenType::IDENFR) {
        child = this->parseLVal();
        primaryExp->addChild(child);
        child->setParent(primaryExp);
    }
    //Number
    else {
        child = this->parseNumber();
        primaryExp->addChild(child);
        child->setParent(primaryExp);
    }
    return primaryExp;
}

//LVal → Ident ['[' Exp ']'] // k
Node *Parser::parseLVal() {
    Node *lval = new Node(GrammarItemType::LVal);
    Node *child = nullptr;
    //Ident
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    lval->addChild(child);
    child->setParent(lval);
    if (this->tokens[curPos]->getType() == TokenType::LBRACK) {
        //'['
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        lval->addChild(child);
        child->setParent(lval);
        //Exp
        child = this->parseExp();
        lval->addChild(child);
        child->setParent(lval);
        //']'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        if (this->tokens[curPos]->getType() != TokenType::RBRACK) {
            this->wrongReason.push_back('k');
            this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
        }
        else {
            this->nextToken();
        }
        lval->addChild(child);
        child->setParent(lval);
    }
    return lval;
}

//Number → IntConst
Node *Parser::parseNumber() {
    Node *number = new Node(GrammarItemType::Number);
    Node *child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    number->addChild(child);
    child->setParent(number);
    return number;
}

//ConstInitVal → ConstExp | '{' [ ConstExp { ',' ConstExp } ] '}'
Node *Parser::parseConstInitVal() {
    Node *initVal = new Node(GrammarItemType::ConstInitVal);
    Node *child = nullptr;
    //'{' [ ConstExp { ',' ConstExp } ] '}'
    if (this->tokens[curPos]->getType() == TokenType::LBRACE) {
        //'{'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        initVal->addChild(child);
        child->setParent(initVal);
        //[ ConstExp { ',' ConstExp } ]
        if (this->tokens[curPos]->getType() != TokenType::RBRACE) {
            while (true) {
                child = this->parseConstExp();
                initVal->addChild(child);
                child->setParent(initVal);
                if (this->tokens[curPos]->getType() == TokenType::COMMA) {
                    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
                    this->nextToken();
                    initVal->addChild(child);
                    child->setParent(initVal);
                }
                else {
                    break;
                }
            }
        }
        //'}'
        assert(this->tokens[curPos]->getType() == TokenType::RBRACE);
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        initVal->addChild(child);
        child->setParent(initVal);
    }
    //ConstExp
    else {
        child = this->parseConstExp();
        initVal->addChild(child);
        child->setParent(initVal);
    }
    return initVal;
}

//VarDecl → [ 'static' ] BType VarDef { ',' VarDef } ';' // i
Node *Parser::parseVarDecl() {
    Node *varDecl = new Node(GrammarItemType::VarDecl);
    Node *child = nullptr;
    //'static'
    if (this->tokens[curPos]->getType() == TokenType::STATICTK) {
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        varDecl->addChild(child);
        child->setParent(varDecl);
        this->nextToken();
    }
    //BType
    assert(this->tokens[curPos]->getType() == TokenType::INTTK);
    child = this->parseBType();
    varDecl->addChild(child);
    child->setParent(varDecl);
    //VarDef { ',' VarDef }
    while (true) {
        child = this->parseVarDef();
        varDecl->addChild(child);
        child->setParent(varDecl);
        if (this->tokens[curPos]->getType() == TokenType::COMMA) {
            child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
            varDecl->addChild(child);
            child->setParent(varDecl);
            this->nextToken();
        }
        else {
            break;
        }
    }
    //';'
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    if (this->tokens[curPos]->getType() != TokenType::SEMICN) {
        this->wrongReason.push_back('i');
        this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
    }
    else {
        this->nextToken();
    }
    varDecl->addChild(child);
    child->setParent(varDecl);
    return varDecl;
}

//VarDef → Ident [ '[' ConstExp ']' ] | Ident [ '[' ConstExp ']' ] '=' InitVal // k
Node *Parser::parseVarDef() {
    Node *varDef = new Node(GrammarItemType::VarDef);
    Node *child = nullptr;
    //Ident
    assert(this->tokens[curPos]->getType() == TokenType::IDENFR);
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    varDef->addChild(child);
    child->setParent(varDef);
    //[ '[' ConstExp ']' ]
    if (this->tokens[curPos]->getType() == TokenType::LBRACK) {
        //'['
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        varDef->addChild(child);
        child->setParent(varDef);
        //ConstExp
        child = this->parseConstExp();
        varDef->addChild(child);
        child->setParent(varDef);
        //']'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        if (this->tokens[curPos]->getType() != TokenType::RBRACK) {
            this->wrongReason.push_back('k');
            this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
        }
        else {
            this->nextToken();
        }
        varDef->addChild(child);
        child->setParent(varDef);
    }
    //'=' InitVal
    if (this->tokens[curPos]->getType() == TokenType::ASSIGN) {
        //'='
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        varDef->addChild(child);
        child->setParent(varDef);
        //InitVal
        child = this->parseInitVal();
        varDef->addChild(child);
        child->setParent(varDef);
    }
    return varDef;
}

//InitVal → Exp | '{' [ Exp { ',' Exp } ] '}'
Node *Parser::parseInitVal() {
    Node *initVal = new Node(GrammarItemType::InitVal);
    Node *child = nullptr;
    //'{' [ Exp { ',' Exp } ] '}'
    if (this->tokens[curPos]->getType() == TokenType::LBRACE) {
        //'{'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        initVal->addChild(child);
        child->setParent(initVal);
        //[ Exp { ',' Exp } ]
        if (this->tokens[curPos]->getType() != TokenType::RBRACE) {
            while (true) {
                child = this->parseExp();
                initVal->addChild(child);
                child->setParent(initVal);
                if (this->tokens[curPos]->getType() == TokenType::COMMA) {
                    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
                    this->nextToken();
                    initVal->addChild(child);
                    child->setParent(initVal);
                }
                else {
                    break;
                }
            }
        }
        //'}'
        assert(this->tokens[curPos]->getType() == TokenType::RBRACE);
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        initVal->addChild(child);
        child->setParent(initVal);
    }
    //Exp
    else {
        child = this->parseExp();
        initVal->addChild(child);
        child->setParent(initVal);
    }
    return initVal;
}

//FuncDef → FuncType Ident '(' [FuncFParams] ')' Block // j
Node *Parser::parseFuncDef() {
    Node* funcDef = new Node(GrammarItemType::FuncDef);
    Node *child = nullptr;
    //FuncType
    child = this->parseFuncType();
    funcDef->addChild(child);
    child->setParent(funcDef);
    //Ident
    assert(this->tokens[curPos]->getType() == TokenType::IDENFR);
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    funcDef->addChild(child);
    child->setParent(funcDef);
    //'('
    assert(this->tokens[curPos]->getType() == TokenType::LPARENT);
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    funcDef->addChild(child);
    child->setParent(funcDef);
    //[FuncFParams]
    if (this->tokens[curPos]->getType() == TokenType::INTTK) {
        child = this->parseFuncFParams();
        funcDef->addChild(child);
        child->setParent(funcDef);
    }
    //')'
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    if (this->tokens[curPos]->getType() != TokenType::RPARENT) {
        this->wrongReason.push_back('j');
        this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
    }
    else {
        this->nextToken();
    }
    funcDef->addChild(child);
    child->setParent(funcDef);
    //Block
    child = this->parseBlock();
    funcDef->addChild(child);
    child->setParent(funcDef);

    return funcDef;
}

//FuncType → 'void' | 'int'
Node *Parser::parseFuncType() {
    Node *funcType = new Node(GrammarItemType::FuncType);
    Node *child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    funcType->addChild(child);
    child->setParent(funcType);
    return funcType;
}

// FuncFParams → FuncFParam { ',' FuncFParam }
Node *Parser::parseFuncFParams() {
    Node *funcFParams = new Node(GrammarItemType::FuncFParams);
    Node *child = nullptr;
    while (true) {
        child = this->parseFuncFParam();
        funcFParams->addChild(child);
        child->setParent(funcFParams);
        if (this->tokens[curPos]->getType() == TokenType::COMMA) {
            child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
            this->nextToken();
            funcFParams->addChild(child);
            child->setParent(funcFParams);
        }
        else {
            break;
        }
    }
    return funcFParams;
}

//FuncFParam → BType Ident ['[' ']'] // k
Node *Parser::parseFuncFParam() {
    Node *funcFParam = new Node(GrammarItemType::FuncFParam);
    Node *child = nullptr;
    //BType
    child = this->parseBType();
    funcFParam->addChild(child);
    child->setParent(funcFParam);
    //Ident
    assert(this->tokens[curPos]->getType() == TokenType::IDENFR);
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    funcFParam->addChild(child);
    child->setParent(funcFParam);
    //['[' ']']
    if (this->tokens[curPos]->getType() == TokenType::LBRACK) {
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        funcFParam->addChild(child);
        child->setParent(funcFParam);
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        if (this->tokens[curPos]->getType() != TokenType::RBRACK) {
            this->wrongReason.push_back('k');
            this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
        }
        else {
            this->nextToken();
        }
        funcFParam->addChild(child);
        child->setParent(funcFParam);
    }
    return funcFParam;
}

// Block → '{' { BlockItem } '}'
Node *Parser::parseBlock() {
    Node *block = new Node(GrammarItemType::Block);
    Node *child = nullptr;
    //'{'
    assert(this->tokens[curPos]->getType() == TokenType::LBRACE);
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    block->addChild(child);
    child->setParent(block);
    //{ BlockItem }
    while (this->tokens[curPos]->getType() != TokenType::RBRACE) {
        child = this->parseBlockItem();
        block->addChild(child);
        child->setParent(block);
    }
    //'}'
    assert(this->tokens[curPos]->getType() == TokenType::RBRACE);
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    block->addChild(child);
    child->setParent(block);
    return block;
}

//BlockItem → Decl | Stmt
//FIRST(Decl) = {const int IDENFER, static int IDENFER, int IDENFER}
//FIRST(Stmt) = {IDENFER '=', '(', '+', '-', '!', '{', if, for, break, continue, return, printf}
Node *Parser::parseBlockItem() {
    Node *blockItem = new Node(GrammarItemType::BlockItem);
    Node *child = nullptr;
    //Decl
    if (this->tokens[curPos]->getType() == TokenType::CONSTTK ||
        this->tokens[curPos]->getType() == TokenType::STATICTK ||
        this->tokens[curPos]->getType() == TokenType::INTTK) {
        child = this->parseDecl();
        blockItem->addChild(child);
        child->setParent(blockItem);
    }
    //Stmt
    else {
        child = this->parseStmt();
        blockItem->addChild(child);
        child->setParent(blockItem);
    }
    return blockItem;
}

//Stmt → LVal '=' Exp ';' // i
//| [Exp] ';' // i
//| Block
//| 'if' '(' Cond ')' Stmt [ 'else' Stmt ] // j
//| 'for' '(' [ForStmt] ';' [Cond] ';' [ForStmt] ')' Stmt
//| 'break' ';' | 'continue' ';' // i
//| 'return' [Exp] ';' // i
//| 'printf''('StringConst {','Exp}')'';' // i j
Node* Parser::parseStmt() {
    Node *stmt = new Node(GrammarItemType::Stmt);
    Node *child = nullptr;
    //'printf''('StringConst {','Exp}')'';' // i j
    if (this->tokens[curPos]->getType() == TokenType::PRINTFTK) {
        //'printf'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        stmt->addChild(child);
        child->setParent(stmt);
        //'('
        assert(this->tokens[curPos]->getType() == TokenType::LPARENT);
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        stmt->addChild(child);
        child->setParent(stmt);
        //StringConst
        assert(this->tokens[curPos]->getType() == TokenType::STRCON);
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        stmt->addChild(child);
        child->setParent(stmt);
        //{','Exp}
        if (this->tokens[curPos]->getType() == TokenType::COMMA) {
            while (true) {
                //','
                child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
                this->nextToken();
                stmt->addChild(child);
                child->setParent(stmt);
                //Exp
                child = this->parseExp();
                stmt->addChild(child);
                child->setParent(stmt);
                if (this->tokens[curPos]->getType() != TokenType::COMMA) {
                    break;
                }
            }
        }
        //')'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        if (this->tokens[curPos]->getType() != TokenType::RPARENT) {
            this->wrongReason.push_back('j');
            this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
        }
        else {
            this->nextToken();
        }
        stmt->addChild(child);
        child->setParent(stmt);
        //';'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        if (this->tokens[curPos]->getType() != TokenType::SEMICN) {
            this->wrongReason.push_back('i');
            this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
        }
        else {
            this->nextToken();
        }
        stmt->addChild(child);
        child->setParent(stmt);
    }
    //'return' [Exp] ';' // i
    else if (this->tokens[curPos]->getType() == TokenType::RETURNTK) {
        //'return'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        stmt->addChild(child);
        child->setParent(stmt);
        //[Exp]
        if (this->tokens[curPos]->getType() == TokenType::LPARENT ||
            this->tokens[curPos]->getType() == TokenType::IDENFR ||
            this->tokens[curPos]->getType() == TokenType::PLUS ||
            this->tokens[curPos]->getType() == TokenType::MINU ||
            this->tokens[curPos]->getType() == TokenType::MULT ||
            this->tokens[curPos]->getType() == TokenType::INTCON) {
            child = this->parseExp();
            stmt->addChild(child);
            child->setParent(stmt);
        }
        //';'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        if (this->tokens[curPos]->getType() != TokenType::SEMICN) {
            this->wrongReason.push_back('i');
            this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
        }
        else {
            this->nextToken();
        }
        stmt->addChild(child);
        child->setParent(stmt);
    }
    //'break' ';' | 'continue' ';' // i
    else if (this->tokens[curPos]->getType() == TokenType::BREAKTK ||
             this->tokens[curPos]->getType() == TokenType::CONTINUETK) {
        //'break' | 'continue'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        stmt->addChild(child);
        child->setParent(stmt);
        //';'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        if (this->tokens[curPos]->getType() != TokenType::SEMICN) {
            this->wrongReason.push_back('i');
            this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
        }
        else {
            this->nextToken();
        }
        stmt->addChild(child);
        child->setParent(stmt);
    }
    //'for' '(' [ForStmt] ';' [Cond] ';' [ForStmt] ')' Stmt
    else if (this->tokens[curPos]->getType() == TokenType::FORTK) {
        //'for'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        stmt->addChild(child);
        child->setParent(stmt);
        //'('
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        stmt->addChild(child);
        child->setParent(stmt);
        //[ForStmt]
        if (this->tokens[curPos]->getType() != TokenType::SEMICN) {
            child = this->parseForStmt();
            stmt->addChild(child);
            child->setParent(stmt);
        }
        //';'
        assert(this->tokens[curPos]->getType() == TokenType::SEMICN);
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        stmt->addChild(child);
        child->setParent(stmt);
        //[Cond]
        if (this->tokens[curPos]->getType() != TokenType::SEMICN) {
            child = this->parseCond();
            stmt->addChild(child);
            child->setParent(stmt);
        }
        //';'
        assert(this->tokens[curPos]->getType() == TokenType::SEMICN);
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        stmt->addChild(child);
        child->setParent(stmt);
        //[ForStmt]
        if (this->tokens[curPos]->getType() != TokenType::RPARENT) {
            child = this->parseForStmt();
            stmt->addChild(child);
            child->setParent(stmt);
        }
        //')'
        assert(this->tokens[curPos]->getType() == TokenType::RPARENT);
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        stmt->addChild(child);
        child->setParent(stmt);
        //Stmt
        child = this->parseStmt();
        stmt->addChild(child);
        child->setParent(stmt);
    }
    //'if' '(' Cond ')' Stmt [ 'else' Stmt ] // j
    else if (this->tokens[curPos]->getType() == TokenType::IFTK) {
        //'if'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        stmt->addChild(child);
        child->setParent(stmt);
        //'('
        assert(this->tokens[curPos]->getType() == TokenType::LPARENT);
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        stmt->addChild(child);
        child->setParent(stmt);
        //Cond
        child = this->parseCond();
        stmt->addChild(child);
        child->setParent(stmt);
        //')'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        if (this->tokens[curPos]->getType() != TokenType::RPARENT) {
            this->wrongReason.push_back('j');
            this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
        }
        else {
            this->nextToken();
        }
        stmt->addChild(child);
        child->setParent(stmt);
        //Stmt
        child = this->parseStmt();
        stmt->addChild(child);
        child->setParent(stmt);
        //[ 'else' Stmt ]
        if (this->tokens[curPos]->getType() == TokenType::ELSETK) {
            //'else'
            child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
            this->nextToken();
            stmt->addChild(child);
            child->setParent(stmt);
            //Stmt
            child = this->parseStmt();
            stmt->addChild(child);
            child->setParent(stmt);
        }
    }
    //Block
    else if (this->tokens[curPos]->getType() == TokenType::LBRACE) {
        child = this->parseBlock();
        stmt->addChild(child);
        child->setParent(stmt);
    }
    //LVal '=' Exp ';' // i
    else if (assignEarlierThanSemicn()) {
        //LVal
        child = this->parseLVal();
        stmt->addChild(child);
        child->setParent(stmt);
        //'='
        assert(this->tokens[curPos]->getType() == TokenType::ASSIGN);
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        stmt->addChild(child);
        child->setParent(stmt);
        //Exp
        child = this->parseExp();
        stmt->addChild(child);
        child->setParent(stmt);
        //';'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        if (this->tokens[curPos]->getType() != TokenType::SEMICN) {
            this->wrongReason.push_back('i');
            this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
        }
        else {
            this->nextToken();
        }
        stmt->addChild(child);
        child->setParent(stmt);
    }
    //[Exp] ';' // i
    else {
        //[Exp]
        if (this->tokens[curPos]->getType() != TokenType::SEMICN) {
            child = this->parseExp();
            stmt->addChild(child);
            child->setParent(stmt);
        }
        //';'
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        if (this->tokens[curPos]->getType() != TokenType::SEMICN) {
            this->wrongReason.push_back('i');
            this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
        }
        else {
            this->nextToken();
        }
        stmt->addChild(child);
        child->setParent(stmt);
    }

    return stmt;
}

//ForStmt → LVal '=' Exp { ',' LVal '=' Exp }
Node *Parser::parseForStmt() {
    Node *forStmt = new Node(GrammarItemType::ForStmt);
    Node *child = nullptr;
    while (true) {
        //LVal
        child = this->parseLVal();
        forStmt->addChild(child);
        child->setParent(forStmt);
        //'='
        child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
        this->nextToken();
        forStmt->addChild(child);
        child->setParent(forStmt);
        //Exp
        child = this->parseExp();
        forStmt->addChild(child);
        child->setParent(forStmt);
        if (this->tokens[curPos]->getType() == TokenType::COMMA) {
            child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
            this->nextToken();
            forStmt->addChild(child);
            child->setParent(forStmt);
        }
        else {
            break;
        }
    }
    return forStmt;
}

//Cond → LOrExp
Node *Parser::parseCond() {
    Node *cond = new Node(GrammarItemType::Cond);
    Node *child = this->parseLOrExp();
    cond->addChild(child);
    child->setParent(cond);
    return cond;
}

bool Parser::assignEarlierThanSemicn() {
    int curPos = this->curPos;
    while (this->tokens[curPos]->getType() != TokenType::ASSIGN &&
        this->tokens[curPos]->getType() != TokenType::SEMICN &&
        curPos < tokens.size()) {
        curPos++;
    }
    if (this->tokens[curPos]->getType() == TokenType::ASSIGN) return true;
    return false;
}

//LOrExp → LAndExp | LOrExp '||' LAndExp ！！！解析时还是应该按照这行！！！
//LOrExp → LAndExp { '||' LAndExp }
Node *Parser::parseLOrExp() {
    Node *lOrExp = new Node(GrammarItemType::LOrExp);
    Node *child = nullptr;
    while (true) {
        child = this->parseLAndExp();
        lOrExp->addChild(child);
        child->setParent(lOrExp);
        if (this->tokens[curPos]->getType() == TokenType::OR) {
            //如果右侧还有，将左侧LAndExp向上升级
            Node *tmp = new Node(GrammarItemType::LOrExp);
            tmp->addChild(lOrExp);
            lOrExp->setParent(tmp);
            lOrExp = tmp;
            //'||'
            child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
            this->nextToken();
            lOrExp->addChild(child);
            child->setParent(lOrExp);
        }
        else {
            break;
        }
    }
    return lOrExp;
}

//LAndExp → EqExp | LAndExp '&&' EqExp ！！！解析时还是应该按照这行！！！
//LAndExp → EqExp { '&&' EqExp }
Node *Parser::parseLAndExp() {
    Node *lAndExp = new Node(GrammarItemType::LAndExp);
    Node *child = nullptr;
    while (true) {
        child = this->parseEqExp();
        lAndExp->addChild(child);
        child->setParent(lAndExp);
        if (this->tokens[curPos]->getType() == TokenType::AND) {
            //如果右侧还有，将左侧EqExp向上升级
            Node *tmp = new Node(GrammarItemType::LAndExp);
            tmp->addChild(lAndExp);
            lAndExp->setParent(tmp);
            lAndExp = tmp;
            //'&&'
            child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
            this->nextToken();
            lAndExp->addChild(child);
            child->setParent(lAndExp);
        }
        else {
            break;
        }
    }
    return lAndExp;
}

//EqExp → RelExp | EqExp ('==' | '!=') RelExp ！！！解析时还是应该按照这行！！！
//EqExp → RelExp { ('==' | '!=') RelExp }
Node *Parser::parseEqExp() {
    Node *eqExp = new Node(GrammarItemType::EqExp);
    Node *child = nullptr;
    while (true) {
        child = this->parseRelExp();
        eqExp->addChild(child);
        child->setParent(eqExp);
        if (this->tokens[curPos]->getType() == TokenType::EQL ||
            this->tokens[curPos]->getType() == TokenType::NEQ) {
            //如果右侧还有，将左侧RelExp向上升级
            Node *tmp = new Node(GrammarItemType::EqExp);
            tmp->addChild(eqExp);
            eqExp->setParent(tmp);
            eqExp = tmp;
            //'==' || '!='
            child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
            this->nextToken();
            eqExp->addChild(child);
            child->setParent(eqExp);
        }
        else {
            break;
        }
    }
    return eqExp;
}

//RelExp → AddExp | RelExp ('<' | '>' | '<=' | '>=') AddExp ！！！解析时还是应该按照这行！！！
//RelExp → AddExp { ('<' | '>' | '<=' | '>=') AddExp }
Node *Parser::parseRelExp() {
    Node *relExp = new Node(GrammarItemType::RelExp);
    Node *child = nullptr;
    while (true) {
        child = this->parseAddExp();
        relExp->addChild(child);
        child->setParent(relExp);
        if (this->tokens[curPos]->getType() == TokenType::LEQ ||
            this->tokens[curPos]->getType() == TokenType::GEQ ||
            this->tokens[curPos]->getType() == TokenType::LSS ||
            this->tokens[curPos]->getType() == TokenType::GRE) {
            //如果右侧还有，将左侧AddExp向上升级
            Node *tmp = new Node(GrammarItemType::RelExp);
            tmp->addChild(relExp);
            relExp->setParent(tmp);
            relExp = tmp;
            //'<' | '>' | '<=' | '>='
            child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
            this->nextToken();
            relExp->addChild(child);
            child->setParent(relExp);
        }
        else {
            break;
        }
    }
    return relExp;
}

//MainFuncDef → 'int' 'main' '(' ')' Block // j
Node *Parser::parseMainFuncDef() {
    Node *mainFuncDef = new Node(GrammarItemType::MainFuncDef);
    Node *child = nullptr;
    //'int'
    assert(this->tokens[curPos]->getType() == TokenType::INTTK);
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    mainFuncDef->addChild(child);
    child->setParent(mainFuncDef);
    //'main'
    assert(this->tokens[curPos]->getType() == TokenType::MAINTK);
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    mainFuncDef->addChild(child);
    child->setParent(mainFuncDef);
    //'('
    assert(this->tokens[curPos]->getType() == TokenType::LPARENT);
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    this->nextToken();
    mainFuncDef->addChild(child);
    child->setParent(mainFuncDef);
    //')'
    child = new Node(this->tokens[curPos]->getType(), this->tokens[curPos]->getValue(), this->tokens[curPos]->getLineNumber());
    if (this->tokens[curPos]->getType() != TokenType::RPARENT) {
        this->wrongReason.push_back('j');
        this->wrongLine.push_back(this->tokens[curPos - 1]->getLineNumber());
    }
    else {
        this->nextToken();
    }
    mainFuncDef->addChild(child);
    child->setParent(mainFuncDef);
    //Block
    child = this->parseBlock();
    mainFuncDef->addChild(child);
    child->setParent(mainFuncDef);


    return mainFuncDef;
}

bool Parser::detectError() {
    return !this->wrongReason.empty();
}

std::vector<char>& Parser::getWrongReason() {
    return this->wrongReason;
}

std::vector<int>& Parser::getWrongLine() {
    return this->wrongLine;
}

void Parser::output() {
    std::vector<std::pair<std::string, std::string>> result;
    this->root->dfs(result);
    for (int i = 0; i < result.size(); i++) {
        if (result[i].first[0] != '<') {
            output1 <<  result[i].first << " " << result[i].second << std::endl;
        }
        else {
            output1 <<  result[i].first << std::endl;
        }
    }
}

Node* Parser::getRoot() {
    return this->root;
}