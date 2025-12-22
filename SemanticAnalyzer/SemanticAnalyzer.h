//
// Created by 14265 on 25-10-27.
//

#ifndef SEMANTICANALYZER_H
#define SEMANTICANALYZER_H

#include <fstream>
#include <string>
#include <map>

#include "SymbolTable.h"
#include "../Parser/Node.h"
#include "../Parser/Parser.h"
#include "../IC/ICInstr.h"

class SemanticAnalyzer {

private:
    std::ofstream& output1;
    std::ofstream& output2;
    std::ofstream& output3;
    Node* root;
    std::vector<char> wrongReason;
    std::vector<int> wrongLine;
    std::map<int, char> wrongMessage;
    SymbolTable* rootSymbolTable;
    SymbolTable* currSymbolTable;
    int level;
    std::vector<ICInstr*> icInstrs;
    std::vector<ICInstr*> globalInstrs;
    std::vector<ICInstr*> arrayInstrs;
    std::vector<ICInstr*> strInstrs;
    
    // 循环控制流相关变量
    ICItem* continueTarget;  // continue跳转目标块
    ICItem* breakTarget;     // break跳转目标块

    bool blockTerminated;

    int staticCount;

    void checkDecl(Node* decl);

    void checkConstDecl(Node* constDecl);

    void checkConstDef(Node* constDef);

    ICItem* checkConstInitVal(Node* constInitVal);

    void checkVarDecl(Node *varDecl);

    void checkVarDef(Node *varDef, bool isStatic);

    ICItem* checkInitVal(Node *initVal);

    void checkFuncDef(Node *funcDef);

    void checkMainFuncDef(Node *mainFuncDef);

    std::vector<ICItem*> checkFuncFParams(Node *funcFParams, const std::string& funcName);

    ICItem* checkFuncFParam(Node *funcFParam, const std::string& funcName);

    void checkBlock(Node *block, int returnType, bool inFor);

    void checkBlockItem(Node *blockItem, int returnType, bool inFor);

    void checkStmt(Node *stmt, int returnType, bool inFor);

    void checkForStmt(Node *forStmt);

    ICItem* checkExp(Node *exp);

    void checkCond(Node *cond, ICItem* thenBlock, ICItem* followBlock);

    ICItem* checkLVal(Node *lVal, bool assign);

    ICItem* checkPrimaryExp(Node *primaryExp);

    ICItem* checkUnaryExp(Node *unaryExp);

    ICItem* checkMulExp(Node *mulExp);

    ICItem* checkAddExp(Node *addExp);

    ICItem* checkRelExp(Node *relExp);

    ICItem* checkEqExp(Node *eqExp);

    void checkLAndExp(Node *lAndExp, ICItem* thenBlock, ICItem* followBlock);

    void checkLOrExp(Node *lOrExp, ICItem* thenBlock, ICItem* followBlock);

    ICItem* checkConstExp(Node *constExp);
    
    // 辅助函数：判断并计算常量表达式
    std::pair<bool, int> evaluateConstantExpression(Node* expr);

public:
    SemanticAnalyzer(Parser &parser, std::ofstream& output1, std::ofstream& output2, std::ofstream& output3);

    void checkCompUnit();

    bool detectError();

    void output();

    void outputIC();

    void outputMips();

    void allocIndex();

    std::vector<int>& getWrongLine();

    std::vector<char>& getWrongReason();
};



#endif //SEMANTICANALYZER_H
