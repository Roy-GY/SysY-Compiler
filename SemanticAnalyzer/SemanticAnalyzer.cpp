//
// Created by 14265 on 25-10-27.
//

#include "SemanticAnalyzer.h"

#include <algorithm>
#include <cassert>

SemanticAnalyzer::SemanticAnalyzer(Parser &parser, std::ofstream &output1, std::ofstream &output2, std::ofstream &output3): output1(output1), output2(output2), output3(output3) {
    this->root = parser.getRoot();
    level = 0;
    rootSymbolTable = new SymbolTable(++level, nullptr);
    Type* getInt = new Type("getint", TypeKind::IntFunc, 0);
    ICItem* getIntItem = new ICItem("getint", true);
    rootSymbolTable->addIdentifier(getInt, getIntItem);
    currSymbolTable = rootSymbolTable;
    // 初始化循环控制流相关变量
    this->continueTarget = nullptr;
    this->breakTarget = nullptr;
    this->blockTerminated = false;
    this->staticCount = 0;
}

//CompUnit → {Decl} {FuncDef} MainFuncDef
void SemanticAnalyzer::checkCompUnit() {
    for (Node* n: root->getChildren()) {
        if (n->getGrammarItemType() == GrammarItemType::Decl) {
            checkDecl(n);
        }
        else if (n->getGrammarItemType() == GrammarItemType::FuncDef) {
            checkFuncDef(n);
        }
        else {
            checkMainFuncDef(n);
        }
    }
    for (int i = 0; i < this->wrongLine.size(); i++) {
        this->wrongMessage.emplace(this->wrongLine[i], this->wrongReason[i]);
    }
}

//Decl → ConstDecl | VarDecl
void SemanticAnalyzer::checkDecl(Node *decl) {
    if (decl->getChildren()[0]->getGrammarItemType() == GrammarItemType::ConstDecl) {
        checkConstDecl(decl->getChildren()[0]);
    }
    else {
        checkVarDecl(decl->getChildren()[0]);
    }
}

//ConstDecl → 'const' BType ConstDef { ',' ConstDef } ';'
void SemanticAnalyzer::checkConstDecl(Node *constDecl) {
    int childIndex = 2;
    do {
        Node* n = constDecl->getChildren()[childIndex];
        checkConstDef(n);
        childIndex += 2;
    } while (childIndex < constDecl->getChildren().size());
}

//ConstDef → Ident [ '[' ConstExp ']' ] '=' ConstInitVal // b
//仅包含普通变量和一维数组
void SemanticAnalyzer::checkConstDef(Node *constDef) {
    ICItem* initValItem = nullptr;
    ICItem* constItem = nullptr;
    const std::string name = constDef->getChildren()[0]->getName();
    if (this->currSymbolTable->containsInCurrTable(name) != nullptr) {
        this->wrongReason.push_back('b');
        this->wrongLine.push_back(constDef->getChildren()[0]->getLineNumber());
    }
    else if (constDef->getChildren()[1]->isLeafNode() && constDef->getChildren()[1]->getTokenType() == TokenType::LBRACK) {
        // 为常量数组创建ICItem对象
        auto [isConstant, value] = evaluateConstantExpression(constDef->getChildren()[2]);

        Node* constInitVal = constDef->getChildren()[constDef->getChildren().size() - 1];
        std::vector<ICItem*> initVals;
        for(auto i: constInitVal->getChildren()) {
            if (!i->isLeafNode()) {
                auto [isConstant, value] = evaluateConstantExpression(i);
                if (isConstant) {
                    // printf("Constant Expression Result: %d\n", value);
                    initValItem = new ICItem(std::to_string(value));
                }
                else {
                    initValItem = checkConstExp(i);
                }
                initVals.push_back(initValItem);
            }
        }

        if (this->currSymbolTable->getParent() == nullptr) {
            constItem = new ICItem(name, true, isConstant ? value : -1, initVals);
        } else {
            constItem = new ICItem(name, false, isConstant ? value : -1, initVals);
            this->icInstrs.push_back(new ICInstr(ICInstrType::ArrayDefine, constItem));
        }
        if (!isConstant) {
            checkConstExp(constDef->getChildren()[2]);
        }
        this->currSymbolTable->addIdentifier(new Type(name, TypeKind::ConstIntArray, 1), constItem);

        if (this->currSymbolTable->getParent() == nullptr) {
            this->globalInstrs.push_back(new ICInstr(ICInstrType::GlobalArrayDefine, constItem, initVals));
        }
        else {
            for (int i = 0; i < value; i++) {
                ICItem* tmp = new ICItem();
                ICItem* arrayNum = new ICItem(std::to_string(i));
                this->icInstrs.push_back(new ICInstr(ICInstrType::ArrayGet, tmp, constItem, arrayNum));
                if (i < initVals.size()) {
                    this->icInstrs.push_back(new ICInstr(ICInstrType::Store, tmp, initVals[i]));
                }
                else {
                    this->icInstrs.push_back(new ICInstr(ICInstrType::Store, tmp, new ICItem(std::string("0"))));
                }
            }
        }
        return;
    }
    else {

        // 检查InitVal是否包含常量表达式
        Node* constInitVal = constDef->getChildren()[constDef->getChildren().size() - 1];
        auto [isConstant, value] = evaluateConstantExpression(constInitVal->getChildren()[0]);
        if (isConstant) {
            initValItem = new ICItem(std::to_string(value));
        }
        else {
            initValItem = checkConstInitVal(constInitVal);
        }

        // 为常量变量创建ICItem对象
        bool isGlobal = (this->currSymbolTable->getParent() == nullptr);
        constItem = new ICItem(name, std::to_string(value), isGlobal);
        this->currSymbolTable->addIdentifier(new Type(name, TypeKind::ConstInt, 0), constItem);
        if (!isGlobal) {
            this->icInstrs.push_back(new ICInstr(ICInstrType::VarDefine, constItem));
        }
    }
    
    //全局变量
    if (this->currSymbolTable->getParent() == nullptr) {
        if (initValItem == nullptr) {
            initValItem = new ICItem(std::string("0"));
        }
        this->globalInstrs.push_back(new ICInstr(ICInstrType::GlobalVarDefine, constItem, initValItem));
    }
    else {
        this->icInstrs.push_back(new ICInstr(ICInstrType::Store, constItem, initValItem));
    }
}

//ConstInitVal → ConstExp | '{' [ ConstExp { ',' ConstExp } ] '}'
ICItem* SemanticAnalyzer::checkConstInitVal(Node *constInitVal) {
    //ConstExp
    if (!constInitVal->getChildren()[0]->isLeafNode()) {
        return checkConstExp(constInitVal->getChildren()[0]);
    }
    //'{' [ ConstExp { ',' ConstExp } ] '}'
    else if (!constInitVal->getChildren()[1]->isLeafNode()) {
        int childIndex = 1;
        do {
            checkConstExp(constInitVal->getChildren()[childIndex]);
            childIndex += 2;
        } while (childIndex < constInitVal->getChildren().size());
    }
    return nullptr;
}

//VarDecl → [ 'static' ] BType VarDef { ',' VarDef } ';'
void SemanticAnalyzer::checkVarDecl(Node* varDecl) {
    const bool isStatic = varDecl->getChildren()[0]->isLeafNode();
    int childIndex = isStatic ? 2 : 1;
    do {
        checkVarDef(varDecl->getChildren()[childIndex], isStatic);
        childIndex += 2;
    } while (childIndex < varDecl->getChildren().size());
}

//VarDef → Ident [ '[' ConstExp ']' ] | Ident [ '[' ConstExp ']' ] '=' InitVal // b
void SemanticAnalyzer::checkVarDef(Node* varDef, const bool isStatic) {
    ICItem *varItem, *initValItem = nullptr;
    std::string name = varDef->getChildren()[0]->getName();
    if (this->currSymbolTable->containsInCurrTable(name) != nullptr) {
        this->wrongReason.push_back('b');
        this->wrongLine.push_back(varDef->getChildren()[0]->getLineNumber());
    }
    //Ident '[' ConstExp ']'
    int arraySize = 0;
    if (varDef->getChildren().size() > 1 && varDef->getChildren()[1]->getTokenType() == TokenType::LBRACK) {
        // 为数组变量创建ICItem对象
        auto [isConstant, value] = evaluateConstantExpression(varDef->getChildren()[2]);
        arraySize = value;
        // 静态数组无论在全局还是局部，都应设置为全局存储
        if (this->currSymbolTable->getParent() == nullptr) {
            varItem = new ICItem(name, true, isConstant ? value : -1);
        } 
        else if (isStatic) {
            varItem = new ICItem(name + std::to_string(this->staticCount++), true, isConstant ? value : -1);
        } 
        else {
            varItem = new ICItem(name, false, isConstant ? value : -1);
        }
        if (isStatic) {
            this->currSymbolTable->addIdentifier(new Type(name, TypeKind::StaticIntArray, 1), varItem);
        }
        else {
            this->currSymbolTable->addIdentifier(new Type(name, TypeKind::IntArray, 1), varItem);
        }
        if (!isConstant) {
            checkConstExp(varDef->getChildren()[2]);
        }
    }
    //Ident
    else {
        // 静态变量无论在全局还是局部，都应设置为全局存储
        if (this->currSymbolTable->getParent() == nullptr) {
            varItem = new ICItem(name, true);
        } 
        else if (isStatic) {
            varItem = new ICItem(name + std::to_string(this->staticCount++), true);
        } 
        else {
            varItem = new ICItem(name, false);
        }
        if (isStatic) {
            this->currSymbolTable->addIdentifier(new Type(name, TypeKind::StaticInt, 0), varItem);
        }
        else {
            this->currSymbolTable->addIdentifier(new Type(name, TypeKind::Int, 0), varItem);
        }
    }
    //先alloc - 只有非静态的局部变量才在函数内部分配
    if (this->currSymbolTable->getParent() != nullptr && !isStatic) {
        if(varDef->getChildren().size() > 1 && varDef->getChildren()[1]->getTokenType() == TokenType::LBRACK) {
            this->icInstrs.push_back(new ICInstr(ICInstrType::ArrayDefine, varItem));
        }
        else {
            this->icInstrs.push_back(new ICInstr(ICInstrType::VarDefine, varItem));
        }
    }

    //InitVal
    if (!varDef->getChildren()[varDef->getChildren().size() - 1]->isLeafNode()
        && varDef->getChildren()[varDef->getChildren().size() - 1]->getGrammarItemType() == GrammarItemType::InitVal) {
        Node* initVal = varDef->getChildren()[varDef->getChildren().size() - 1];

        //变量
        if (initVal->getChildren().size() == 1) {
            // 检查InitVal是否包含常量表达式
            auto [isConstant, value] = evaluateConstantExpression(initVal->getChildren()[0]);
            if (isConstant) {
                // printf("Constant Expression Result: %d\n", value);
                initValItem = new ICItem(std::to_string(value));
            }
            else {
                initValItem = checkInitVal(initVal);
            }
        }
        //数组
        else{
            std::vector<ICItem*> initVals;
            for(auto i: initVal->getChildren()) {
                if (!i->isLeafNode()) {
                    auto [isConstant, value] = evaluateConstantExpression(i);
                    if (isConstant) {
                        // printf("Constant Expression Result: %d\n", value);
                        initValItem = new ICItem(std::to_string(value));
                    }
                    else {
                        initValItem = checkExp(i);
                    }
                    initVals.push_back(initValItem);
                }
            }
            // 全局数组或静态局部数组在全局区域初始化，非静态局部数组在函数内部分别初始化
            if (this->currSymbolTable->getParent() == nullptr || isStatic) {
                this->globalInstrs.push_back(new ICInstr(ICInstrType::GlobalArrayDefine, varItem, initVals));
            }
            else {
                for (int i = 0; i < arraySize; i++) {
                    ICItem* tmp = new ICItem();
                    ICItem* arrayNum = new ICItem(std::to_string(i));
                    this->icInstrs.push_back(new ICInstr(ICInstrType::ArrayGet, tmp, varItem, arrayNum));
                    if (i < initVals.size()) {
                        this->icInstrs.push_back(new ICInstr(ICInstrType::Store, tmp, initVals[i]));
                    }
                    else {
                        this->icInstrs.push_back(new ICInstr(ICInstrType::Store, tmp, new ICItem(std::string("0"))));
                    }
                }
            }
            return;
        }

    }
    //数组
    if(varDef->getChildren().size() > 1 && varDef->getChildren()[1]->getTokenType() == TokenType::LBRACK) {
        //数组初始化 - 全局数组或静态局部数组都在全局区域初始化
        if (this->currSymbolTable->getParent() == nullptr || isStatic) {
            this->globalInstrs.push_back(new ICInstr(ICInstrType::GlobalArrayDefine, varItem, std::vector<ICItem*>()));
        }
    }
    //变量
    else{
        //全局变量或静态局部变量
        if (this->currSymbolTable->getParent() == nullptr || isStatic) {
            if (initValItem == nullptr) {
                initValItem = new ICItem(std::string("0"));
            }
            this->globalInstrs.push_back(new ICInstr(ICInstrType::GlobalVarDefine, varItem, initValItem));
        }
        //非静态局部变量
        else {
            if (initValItem != nullptr) {
                this->icInstrs.push_back(new ICInstr(ICInstrType::Store, varItem, initValItem));
            }
        }
    }

}

//InitVal → Exp | '{' [ Exp { ',' Exp } ] '}'
//TODO：数组初始化
ICItem* SemanticAnalyzer::checkInitVal(Node* initVal) {
    //Exp
    for (const auto& i: initVal->getChildren()) {
        if (!i->isLeafNode()) {
            return checkExp(i);
        }
    }
    return nullptr;
}

//FuncDef → FuncType Ident '(' [FuncFParams] ')' Block // b g
//进入Block之前就要把currSymbolTable设置为更深的一层，后续Stmt也是
void SemanticAnalyzer::checkFuncDef(Node* funcDef) {
    //FuncType
    const TokenType funcType = funcDef->getChildren()[0]->getChildren()[0]->getTokenType();

    //Ident
    std::string name = funcDef->getChildren()[1]->getName();
    name += "_func";
    if (this->currSymbolTable->containsInCurrTable(name) != nullptr) {
        this->wrongReason.push_back('b');
        this->wrongLine.push_back(funcDef->getChildren()[1]->getLineNumber());
    }
    if (funcType == TokenType::VOIDTK) {
        ICItem* funcItem = new ICItem(name, true);
        this->currSymbolTable->addIdentifier(new Type(name, TypeKind::VoidFunc, 0), funcItem);
    }
    else {
        ICItem* funcItem = new ICItem(name, true);
        this->currSymbolTable->addIdentifier(new Type(name, TypeKind::IntFunc, 0), funcItem);
    }
    auto* newTable = new SymbolTable(++level, currSymbolTable);
    currSymbolTable->addChild(newTable);
    currSymbolTable = newTable;
    std::vector<ICItem*> params;

    for (const auto& i: funcDef->getChildren()) {
        if (!i->isLeafNode()) {
            if (i->getGrammarItemType() == GrammarItemType::FuncFParams) {
                params = checkFuncFParams(i, name);
            }
            else if (i->getGrammarItemType() == GrammarItemType::Block) {
                //NOTE: Handling Error "g"
                if (funcType == TokenType::INTTK) {
                    bool flag = false;
                    const int lastBlockItem = static_cast<int>(i->getChildren().size()) - 2;
                    if (!i->getChildren()[lastBlockItem]->isLeafNode()) {
                        Node* blockItem = i->getChildren()[lastBlockItem];
                        if (blockItem->getChildren()[0]->getGrammarItemType() == GrammarItemType::Stmt) {
                            Node* stmt = blockItem->getChildren()[0];
                            if (stmt->getChildren()[0]->isLeafNode() && stmt->getChildren()[0]->getTokenType() == TokenType::RETURNTK) {
                                flag = true;
                            }
                        }
                    }
                    if (!flag) {
                        this->wrongReason.push_back('g');
                        this->wrongLine.push_back(i->getChildren()[lastBlockItem + 1]->getLineNumber());
                    }
                }
                if (funcType == TokenType::VOIDTK) {
                    this->icInstrs.push_back(new ICInstr(ICInstrType::FuncVoidDefineStart, nullptr, new ICItem(name, false), params));
                }
                else {
                    this->icInstrs.push_back(new ICInstr(ICInstrType::FuncDefineStart, nullptr, new ICItem(name, false), params)); //消耗index
                }
                //TODO：把传入的参数重新声明一遍，从而当作局部变量
                //？？？？？？？？？？？
                Type* func = this->currSymbolTable->contains(name);
                for (int i = 0 ; i < params.size(); i++) {
                    auto param = params[i];
                    if (func->getParams()[i] == TypeKind::Int) {
                        ICItem* paramNew = new ICItem(param->getIdentifier(), false);
                        this->icInstrs.push_back(new ICInstr(ICInstrType::VarDefine, paramNew));
                        this->icInstrs.push_back(new ICInstr(ICInstrType::Store, paramNew, param));
                        this->currSymbolTable->addIdentifier(new Type(param->getIdentifier(), TypeKind::Int, 0), paramNew);
                    }
                    else {
                        ICItem* paramNew = new ICItem(param->getIdentifier(), false, true);
                        this->icInstrs.push_back(new ICInstr(ICInstrType::VarDefine, paramNew));
                        this->icInstrs.push_back(new ICInstr(ICInstrType::Store, paramNew, param));
                        this->currSymbolTable->addIdentifier(new Type(param->getIdentifier(), TypeKind::IntArray, 0), paramNew);
                    }
                }
                this->blockTerminated = false;
                checkBlock(i, funcType == TokenType::VOIDTK ? 0 : 1, false);
                this->blockTerminated = false;
                this->icInstrs.push_back(new ICInstr(ICInstrType::FuncDefineEnd));
            }
        }
    }

    currSymbolTable = currSymbolTable->getParent();

}

//MainFuncDef → 'int' 'main' '(' ')' Block // g
//TODO: Error Handling "g"
void SemanticAnalyzer::checkMainFuncDef(Node* mainFuncDef) {
    auto* newTable = new SymbolTable(++level, currSymbolTable);
    currSymbolTable->addChild(newTable);
    currSymbolTable = newTable;

    //NOTE: Handling Error "g"
    bool flag = false;
    const int lastBlockItem = static_cast<int>(mainFuncDef->getChildren()[4]->getChildren().size()) - 2;
    if (!mainFuncDef->getChildren()[4]->getChildren()[lastBlockItem]->isLeafNode()) {
        Node* blockItem = mainFuncDef->getChildren()[4]->getChildren()[lastBlockItem];
        if (blockItem->getChildren()[0]->getGrammarItemType() == GrammarItemType::Stmt) {
            Node* stmt = blockItem->getChildren()[0];
            if (stmt->getChildren()[0]->isLeafNode() && stmt->getChildren()[0]->getTokenType() == TokenType::RETURNTK) {
                flag = true;
            }
        }
    }
    if (!flag) {
        this->wrongReason.push_back('g');
        this->wrongLine.push_back(mainFuncDef->getChildren()[4]->getChildren()[lastBlockItem + 1]->getLineNumber());
    }
    //Block
    this->icInstrs.push_back(new ICInstr(ICInstrType::MainFuncStart, nullptr, new ICItem("main", false), std::vector<ICItem*>()));
    this->blockTerminated = false;
    checkBlock(mainFuncDef->getChildren()[4], 1, false);
    this->blockTerminated = false;
    this->icInstrs.push_back(new ICInstr(ICInstrType::MainFuncEnd));
    //退出Block
    currSymbolTable = currSymbolTable->getParent();
}

//FuncFParams → FuncFParam { ',' FuncFParam }
std::vector<ICItem*> SemanticAnalyzer::checkFuncFParams(Node* funcFParams, const std::string& funcName) {
    int childIndex = 0;
    std::vector<ICItem*> params;
    do {
        params.push_back(checkFuncFParam(funcFParams->getChildren()[childIndex], funcName));
        childIndex += 2;
    } while (childIndex < funcFParams->getChildren().size());
    return params;
}

//FuncFParam → BType Ident ['[' ']'] // b
ICItem* SemanticAnalyzer::checkFuncFParam(Node* funcFParam, const std::string& funcName) {
    std::string name = funcFParam->getChildren()[1]->getName();
    if (this->currSymbolTable->containsInCurrTable(name) != nullptr) {
        this->wrongReason.push_back('b');
        this->wrongLine.push_back(funcFParam->getChildren()[1]->getLineNumber());
    }
    if (funcFParam->getChildren().size() > 2) {
        ICItem* param = new ICItem(name, false, true);
        // this->currSymbolTable->addIdentifier(new Type(name, TypeKind::IntArray, 1), nullptr);
        Type* func = this->currSymbolTable->contains(funcName);
        func->addParams(TypeKind::IntArray);
        return param;
    }
    else {
        ICItem* param = new ICItem(name, false);
        // this->currSymbolTable->addIdentifier(new Type(name, TypeKind::Int, 0), param);
        Type* func = this->currSymbolTable->contains(funcName);
        func->addParams(TypeKind::Int);
        return param;
    }
}

//Block → '{' { BlockItem } '}'
void SemanticAnalyzer::checkBlock(Node* block, int returnType, bool inFor) {
    int childIndex = 1;
    while (!block->getChildren()[childIndex]->isLeafNode()) {
        checkBlockItem(block->getChildren()[childIndex++], returnType, inFor);
    }
}

//BlockItem → Decl | Stmt
void SemanticAnalyzer::checkBlockItem(Node* blockItem, int returnType, bool inFor) {
    if (blockItem->getChildren()[0]->getGrammarItemType() == GrammarItemType::Decl) {
        checkDecl(blockItem->getChildren()[0]);
    }
    else {
        checkStmt(blockItem->getChildren()[0], returnType, inFor);
    }
}

// Stmt → LVal '=' Exp ';' // h
// | [Exp] ';'
// | Block
// | 'if' '(' Cond ')' Stmt [ 'else' Stmt ]
// | 'for' '(' [ForStmt] ';' [Cond] ';' [ForStmt] ')' Stmt // h
// | 'break' ';' | 'continue' ';' // m
// | 'return' [Exp] ';' // f
// | 'printf''('StringConst {','Exp}')'';' // l
//returnType:
//-1表示此Stmt为普通Stmt，不需要检查return
//0表示此Stmt为void类型函数，需要检查每一个return是否有返回值
//1表示此Stmt为int类型函数，需要检查最后一句是否为return
//TODO:会不会在函数定义里嵌套的Block中有return语句？
void SemanticAnalyzer::checkStmt(Node* stmt, int returnType, bool inFor) {
    if (this->blockTerminated) return;
    if (stmt->getChildren()[0]->isLeafNode()) {
        //'if' '(' Cond ')' Stmt [ 'else' Stmt ]
        if (stmt->getChildren()[0]->getTokenType() == TokenType::IFTK) {
            if (stmt->getChildren().size() == 5) {
                ICItem* thenBlock = new ICItem(ICItemType::BasicBlock);
                ICItem* followBlock = new ICItem(ICItemType::BasicBlock);
                checkCond(stmt->getChildren()[2], thenBlock, followBlock);
                //then
                this->blockTerminated = false;
                icInstrs.push_back(new ICInstr(ICInstrType::DeclareBasicBlock, thenBlock));
                checkStmt(stmt->getChildren()[4], returnType, inFor);
                if (!this->blockTerminated) {
                    icInstrs.push_back(new ICInstr(ICInstrType::Br, followBlock));
                }
                //follow
                this->blockTerminated = false;
                icInstrs.push_back(new ICInstr(ICInstrType::DeclareBasicBlock, followBlock));
            }
            else {
                assert(stmt->getChildren().size() == 7);
                ICItem* thenBlock = new ICItem(ICItemType::BasicBlock);
                ICItem* elseBlock = new ICItem(ICItemType::BasicBlock);
                ICItem* followBlock = new ICItem(ICItemType::BasicBlock);
                checkCond(stmt->getChildren()[2], thenBlock, elseBlock);
                //then
                this->blockTerminated = false;
                icInstrs.push_back(new ICInstr(ICInstrType::DeclareBasicBlock, thenBlock));
                checkStmt(stmt->getChildren()[4], returnType, inFor);
                if (!this->blockTerminated) {
                    icInstrs.push_back(new ICInstr(ICInstrType::Br, followBlock));
                }
                //else
                this->blockTerminated = false;
                icInstrs.push_back(new ICInstr(ICInstrType::DeclareBasicBlock, elseBlock));
                checkStmt(stmt->getChildren()[6], returnType, inFor);
                if (!this->blockTerminated) {
                    icInstrs.push_back(new ICInstr(ICInstrType::Br, followBlock));
                }
                //follow
                this->blockTerminated = false;
                icInstrs.push_back(new ICInstr(ICInstrType::DeclareBasicBlock, followBlock));
            }
        }
        //'for' '(' [ForStmt] ';' [Cond] ';' [ForStmt] ')' Stmt // h
        else if (stmt->getChildren()[0]->getTokenType() == TokenType::FORTK) {
            // 创建for循环所需的基本块
            ICItem* condBlock = new ICItem(ICItemType::BasicBlock);
            ICItem* loopBodyBlock = new ICItem(ICItemType::BasicBlock);
            ICItem* updateBlock = new ICItem(ICItemType::BasicBlock);
            ICItem* exitBlock = new ICItem(ICItemType::BasicBlock);


            // 按顺序处理for循环的各个部分，根据语法结构区分初始化语句、条件和更新语句
            bool foundFirstSemicolon = false;  // 是否已找到第一个分号
            bool foundInitStmt = false;        // 是否已处理初始化语句
            bool foundCond = false;            // 是否已处理条件判断
            bool foundUpdateStmt = false;      // 是否已处理更新语句

            // 处理初始化语句
            for (const auto &i : stmt->getChildren()) {
                // 跳过叶子节点（如关键字、括号、分号等）
                if (i->isLeafNode()) {
                    // 标记第一个分号
                    if (i->getTokenType() == TokenType::SEMICN && !foundFirstSemicolon) {
                        foundFirstSemicolon = true;
                    }
                    continue;
                }

                // 根据在语法树中的位置和分号标记来判断是初始化语句还是更新语句
                if (i->getGrammarItemType() == GrammarItemType::ForStmt && !foundFirstSemicolon && !foundInitStmt) {
                    // 第一个分号之前的ForStmt是初始化语句
                    checkForStmt(i);
                    foundInitStmt = true;
                }
            }

            // 无条件跳转到条件判断块
            icInstrs.push_back(new ICInstr(ICInstrType::Br, condBlock));

            // 声明条件判断块
            icInstrs.push_back(new ICInstr(ICInstrType::DeclareBasicBlock, condBlock));

            // 处理条件判断
            for (const auto &i : stmt->getChildren()) {
                if (!i->isLeafNode() && i->getGrammarItemType() == GrammarItemType::Cond && !foundCond) {
                    checkCond(i, loopBodyBlock, exitBlock);
                    foundCond = true;
                    break;
                }
            }

            // 如果没有条件，则默认为true，直接跳转到循环体
            if (!foundCond) {
                icInstrs.push_back(new ICInstr(ICInstrType::Br, loopBodyBlock));
            }

            // 声明循环体块
            this->blockTerminated = false;
            icInstrs.push_back(new ICInstr(ICInstrType::DeclareBasicBlock, loopBodyBlock));

            // 保存当前的continue和break目标块，以便支持嵌套循环
            ICItem* oldContinueTarget = continueTarget;
            ICItem* oldBreakTarget = breakTarget;

            // 设置新的continue和break目标块
            // continue应该跳转到更新语句块
            continueTarget = updateBlock;
            // break应该跳转到退出块
            breakTarget = exitBlock;

            // 处理循环体语句
            for (const auto &i : stmt->getChildren()) {
                if (!i->isLeafNode() && i->getGrammarItemType() == GrammarItemType::Stmt) {
                    checkStmt(i, returnType, true);
                    break;
                }
            }

            // 循环体执行完后跳转到更新块
            if (!this->blockTerminated) {
                icInstrs.push_back(new ICInstr(ICInstrType::Br, updateBlock));
            }
            this->blockTerminated = false;
            // 恢复之前的continue和break目标块，支持嵌套循环
            continueTarget = oldContinueTarget;
            breakTarget = oldBreakTarget;

            // 声明更新块
            icInstrs.push_back(new ICInstr(ICInstrType::DeclareBasicBlock, updateBlock));

            // 处理更新语句
            int semicolonCount = 0;
            for (const auto &i : stmt->getChildren()) {
                // 统计分号数量
                if (i->isLeafNode() && i->getTokenType() == TokenType::SEMICN) {
                    semicolonCount++;
                }
                // 第二个分号之后的ForStmt是更新语句
                if (!i->isLeafNode() && i->getGrammarItemType() == GrammarItemType::ForStmt && semicolonCount >= 2 && !foundUpdateStmt) {
                    checkForStmt(i);
                    foundUpdateStmt = true;
                }
            }

            // 更新完后跳回条件判断块
            icInstrs.push_back(new ICInstr(ICInstrType::Br, condBlock));

            // 声明退出块
            icInstrs.push_back(new ICInstr(ICInstrType::DeclareBasicBlock, exitBlock));
        }
        //'return' [Exp] ';' //f
        //NOTE: Error Handling "f"
        else if (stmt->getChildren()[0]->getTokenType() == TokenType::RETURNTK) {
            this->blockTerminated = true;
            if (returnType == 0) {
                if (stmt->getChildren().size() > 2) {
                    this->wrongReason.push_back('f');
                    this->wrongLine.push_back(stmt->getChildren()[0]->getLineNumber());
                }
            }
            //TODO:完成return without value
            if (stmt->getChildren().size() == 2) {
                this->icInstrs.push_back(new ICInstr(ICInstrType::FuncReturnWithoutValue));
            }
            else {
                Node* exp = stmt->getChildren()[1];
                ICItem* icItem = checkExp(exp);
                this->icInstrs.push_back(new ICInstr(ICInstrType::FuncReturnWithValue, icItem));
            }
        }
        //'printf''('StringConst {','Exp}')'';' // l
        //NOTE: Error Handling "l"
        else if (stmt->getChildren()[0]->getTokenType() == TokenType::PRINTFTK) {
            int num1 = 0, num2 = 0;
            std::vector<ICInstrType> icInstrTypes;
            std::vector<std::string> strings;
            std::vector<ICItem*> nums;
            std::string formatStr;

            for (const auto & i : stmt->getChildren()) {
                if (i->isLeafNode() && i->getTokenType() == TokenType::STRCON) {
                    formatStr = i->getName();
                    // 删除首尾的引号字符
                    if (formatStr.size() >= 2 && formatStr[0] == '"' && formatStr.back() == '"') {
                        formatStr = formatStr.substr(1, formatStr.size() - 2);
                    }

                    // 解析字符串中的转义字符
                    std::string parsedStr;
                    for (size_t i = 0; i < formatStr.size(); ++i) {
                        if (formatStr[i] == '\\' && i + 1 < formatStr.size()) {
                            // 处理转义字符
                            switch (formatStr[i + 1]) {
                                case 'n':
                                    parsedStr += '\n'; // 将\n转换为实际的换行符
                                    i++; // 跳过下一个字符
                                    break;
                                default:
                                    parsedStr += formatStr[i]; // 其他情况下保留\
                                    break;
                            }
                        } else {
                            parsedStr += formatStr[i];
                        }
                    }
                    formatStr = parsedStr;
                    // 清空之前可能存在的数据
                    strings.clear();
                    icInstrTypes.clear();
                    num1 = 0;

                    // 处理字符串，提取普通字符串部分和%d格式说明符
                    size_t pos = 0;
                    while (pos < formatStr.size()) {
                        size_t percentPos = formatStr.find("%d", pos);
                        if (percentPos == std::string::npos) {
                            // 没有更多%d，添加剩余的字符串
                            if (pos < formatStr.size()) {
                                strings.push_back(formatStr.substr(pos));
                                icInstrTypes.push_back(ICInstrType::PrintStr);
                            }
                            break;
                        }

                        // 添加%d前的字符串（如果有）
                        if (percentPos > pos) {
                            strings.push_back(formatStr.substr(pos, percentPos - pos));
                            icInstrTypes.push_back(ICInstrType::PrintStr);
                        }

                        // 记录%d位置需要输出数字
                        icInstrTypes.push_back(ICInstrType::PrintInt);
                        num1++;

                        pos = percentPos + 2; // 跳过%d
                    }
                }
                else if (i->getGrammarItemType() == GrammarItemType::Exp) {
                    nums.push_back(checkExp(i));
                    num2++;
                }
            }

            if (num1 != num2) {
                this->wrongReason.push_back('l');
                this->wrongLine.push_back(stmt->getChildren()[0]->getLineNumber());
            }
            else {
                // 按照icInstrTypes指定的顺序生成输出指令
                int numIndex = 0; // 用于跟踪nums数组中的当前位置
                int strIndex = 0; // 用于跟踪strings数组中的当前位置

                for (const auto& type : icInstrTypes) {
                    if (type == ICInstrType::PrintInt) {
                        // 输出整数
                        if (numIndex < nums.size()) {
                            this->icInstrs.push_back(new ICInstr(ICInstrType::PrintInt, nums[numIndex]));
                            numIndex++;
                        }
                    }
                    else if (type == ICInstrType::PrintStr) {
                        // 输出字符串
                        if (strIndex < strings.size()) {
                            ICItem* strItem = new ICItem(true, strings[strIndex]);
                            this->strInstrs.push_back(new ICInstr(ICInstrType::DeclareStr, strItem));
                            this->icInstrs.push_back(new ICInstr(ICInstrType::PrintStr, strItem));
                            strIndex++;
                        }
                    }
                }
            }
        }
        //'break' ';' | 'continue' ';' // m
        //NOTE: Error Handling "m"
        else if (stmt->getChildren()[0]->getTokenType() == TokenType::BREAKTK) {
            if (!inFor) {
                this->wrongReason.push_back('m');
                this->wrongLine.push_back(stmt->getChildren()[0]->getLineNumber());
            } else {
                this->blockTerminated = true;
                // 生成break跳转指令，跳转到breakTarget
                icInstrs.push_back(new ICInstr(ICInstrType::Br, breakTarget));
            }
        }
        else if (stmt->getChildren()[0]->getTokenType() == TokenType::CONTINUETK) {
            if (!inFor) {
                this->wrongReason.push_back('m');
                this->wrongLine.push_back(stmt->getChildren()[0]->getLineNumber());
            } else {
                this->blockTerminated = true;
                // 生成continue跳转指令，跳转到continueTarget
                icInstrs.push_back(new ICInstr(ICInstrType::Br, continueTarget));
            }
        }
    }
    else {
        //LVal '=' Exp ';' // h
        //NOTE: Error Handling "h"
        if (stmt->getChildren()[0]->getGrammarItemType() == GrammarItemType::LVal) {
            const std::string& name = stmt->getChildren()[0]->getChildren()[0]->getName();
            Type* ident = this->currSymbolTable->contains(name);
            if (ident != nullptr && (ident->getKind() == TypeKind::ConstInt || ident->getKind() == TypeKind::ConstIntArray)) {
                this->wrongReason.push_back('h');
                this->wrongLine.push_back(stmt->getChildren()[0]->getChildren()[0]->getLineNumber());
            }
            ICItem* icItem1 = checkLVal(stmt->getChildren()[0], true);
            ICItem* icItem2 = checkExp(stmt->getChildren()[2]);
            this->icInstrs.push_back(new ICInstr(ICInstrType::Store, icItem1, icItem2));
        }
        //Exp ';'
        else if (stmt->getChildren()[0]->getGrammarItemType() == GrammarItemType::Exp) {
            checkExp(stmt->getChildren()[0]);
        }
        //Block
        else {
            auto* newTable = new SymbolTable(++level, currSymbolTable);
            currSymbolTable->addChild(newTable);
            currSymbolTable = newTable;
            checkBlock(stmt->getChildren()[0], returnType, inFor);
            currSymbolTable = currSymbolTable->getParent();
        }
    }
}

//ForStmt → LVal '=' Exp { ',' LVal '=' Exp } // h
void SemanticAnalyzer::checkForStmt(Node* forStmt) {
    Node* currentLVal = nullptr;

    for (const auto& i: forStmt->getChildren()) {
        if (!i->isLeafNode()) {
            if (i->getGrammarItemType() == GrammarItemType::LVal) {
                //NOTE: Error Handling "h"
                const std::string& name = i->getChildren()[0]->getName();
                Type* ident = this->currSymbolTable->contains(name);
                if (ident != nullptr && (ident->getKind() == TypeKind::ConstInt || ident->getKind() == TypeKind::ConstIntArray)) {
                    this->wrongReason.push_back('h');
                    this->wrongLine.push_back(i->getChildren()[0]->getLineNumber());
                }

                // 保存当前LVal，等待匹配的Exp
                currentLVal = i;
            }
            else if (i->getGrammarItemType() == GrammarItemType::Exp && currentLVal != nullptr) {
                // 当找到Exp并且有对应的LVal时，生成赋值的中间代码
                ICItem* lvalItem = checkLVal(currentLVal, true);
                ICItem* expItem = checkExp(i);

                // 生成Store指令进行赋值
                this->icInstrs.push_back(new ICInstr(ICInstrType::Store, lvalItem, expItem));

                // 重置currentLVal，准备处理下一个赋值表达式（如果有）
                currentLVal = nullptr;
            }
            else {
                // 其他情况（可能是多余的Exp或不符合语法的情况）
                checkExp(i);
            }
        }
    }
}

//Exp → AddExp
ICItem* SemanticAnalyzer::checkExp(Node* exp) {
    return checkAddExp(exp->getChildren()[0]);
}

//Cond → LOrExp
void SemanticAnalyzer::checkCond(Node* cond, ICItem* thenBlock, ICItem* followBlock) {
    checkLOrExp(cond->getChildren()[0], thenBlock, followBlock);
}

//LVal → Ident ['[' Exp ']'] // c
ICItem* SemanticAnalyzer::checkLVal(Node* lVal, bool assign) {
    std::string name = lVal->getChildren()[0]->getName();
    Type* type = this->currSymbolTable->contains(name);
    //NOTE: Error Handling "c"
    if (type == nullptr) {
        this->wrongReason.push_back('c');
        this->wrongLine.push_back(lVal->getChildren()[0]->getLineNumber());
    }
    if (lVal->getChildren().size() > 1) {
        if (!assign) {
            ICItem* arrayNum = checkExp(lVal->getChildren()[2]);

            ICItem* arrayItem = this->currSymbolTable->findICItems(name);
            if (arrayItem->isPtr()) {
                ICItem* arrayItemTmp = new ICItem();
                ICItem* tmp = new ICItem();
                ICItem* ret = new ICItem();
                this->icInstrs.push_back(new ICInstr(ICInstrType::Load, arrayItemTmp, arrayItem));
                this->icInstrs.push_back(new ICInstr(ICInstrType::ArrayGet, tmp, arrayItemTmp, arrayNum));
                this->icInstrs.push_back(new ICInstr(ICInstrType::Load, ret, tmp));
                return ret;
            }
            else {
                ICItem* tmp = new ICItem();
                ICItem* ret = new ICItem();
                this->icInstrs.push_back(new ICInstr(ICInstrType::ArrayGet, tmp, arrayItem, arrayNum));
                this->icInstrs.push_back(new ICInstr(ICInstrType::Load, ret, tmp));
                return ret;
            }
        }
        else {
            ICItem* arrayNum = checkExp(lVal->getChildren()[2]);
            ICItem* ret = new ICItem();
            ICItem* arrayItem = this->currSymbolTable->findICItems(name);
            if (arrayItem->isPtr()) {
                ICItem* tmp = new ICItem();
                this->icInstrs.push_back(new ICInstr(ICInstrType::Load, tmp, arrayItem));
                this->icInstrs.push_back(new ICInstr(ICInstrType::ArrayGet, ret, tmp, arrayNum));
            }
            else {
                this->icInstrs.push_back(new ICInstr(ICInstrType::ArrayGet, ret, arrayItem, arrayNum));
            }
            return ret;
        }
    }
    if (!assign) {

        if (type->getKind() == TypeKind::IntArray || type->getKind() == TypeKind::ConstIntArray || type->getKind() == TypeKind::StaticIntArray) {
            ICItem* ret = new ICItem(type->getName(), false, true);
            ICItem* arrayItem = this->currSymbolTable->findICItems(name);
            if (arrayItem->isPtr()) {
                ICItem* tmp = new ICItem();
                this->icInstrs.push_back(new ICInstr(ICInstrType::Load, tmp, arrayItem));
                this->icInstrs.push_back(new ICInstr(ICInstrType::ArrayGet, ret, tmp, new ICItem(std::string("0"))));
            }
            else {
                this->icInstrs.push_back(new ICInstr(ICInstrType::ArrayGet, ret, arrayItem, new ICItem(std::string("0"))));
            }
            return ret;
        }
        else {
            ICItem* ret = new ICItem();
            ICItem* loadItem = this->currSymbolTable->findICItems(name);
            this->icInstrs.push_back(new ICInstr(ICInstrType::Load, ret, loadItem));
            return ret;
        }
    }
    else {
        return this->currSymbolTable->findICItems(name);
    }
}

//PrimaryExp → '(' Exp ')' | LVal | Number
//TODO:完成Exp和LVal
ICItem* SemanticAnalyzer::checkPrimaryExp(Node* primaryExp) {
    for (auto* i: primaryExp->getChildren()) {
        if (!i->isLeafNode()) {
            switch (i->getGrammarItemType()) {
                case GrammarItemType::Exp:
                    return checkExp(i);
                case GrammarItemType::LVal:
                    return checkLVal(i, false);
                case GrammarItemType::Number:
                    return new ICItem(i->getName());
                default:
                    continue;
            }
        }
    }
    return nullptr;
}

//UnaryExp → PrimaryExp | Ident '(' [FuncRParams] ')' | UnaryOp UnaryExp // c d e
//TODO: 完成函数调用和UnaryOp
ICItem* SemanticAnalyzer::checkUnaryExp(Node* unaryExp) {
    if (!unaryExp->getChildren()[0]->isLeafNode() && unaryExp->getChildren()[0]->getGrammarItemType() == GrammarItemType::PrimaryExp) {
        return checkPrimaryExp(unaryExp->getChildren()[0]);
    }
    else if (!unaryExp->getChildren()[0]->isLeafNode() && unaryExp->getChildren()[0]->getGrammarItemType() == GrammarItemType::UnaryOp) {
        ICItem* icItem1 = new ICItem(std::string("0"));
        ICItem* icItem2 = checkUnaryExp(unaryExp->getChildren()[1]);
        ICItem* ret = new ICItem();
        if (unaryExp->getChildren()[0]->getName() == "-") {
            this->icInstrs.push_back(new ICInstr(ICInstrType::Sub, ret, icItem1, icItem2));
        }
        else if (unaryExp->getChildren()[0]->getName() == "+") {
            this->icInstrs.push_back(new ICInstr(ICInstrType::Add, ret, icItem1, icItem2));
        }
        else {
            ICItem* tmp = new ICItem();
            this->icInstrs.push_back(new ICInstr(ICInstrType::CmpEq, tmp, icItem1, icItem2));
            this->icInstrs.push_back(new ICInstr(ICInstrType::Zext, ret, tmp));
        }
        return ret;
    }
    else {
        std::string name = unaryExp->getChildren()[0]->getName();
        if (name != "getint" && name != "putint" && name != "putstr") {
            name += "_func";
        }
        Type* type = this->currSymbolTable->contains(name);
        //NOTE: Error Handling "c"
        if (type == nullptr) {
            this->wrongReason.push_back('c');
            this->wrongLine.push_back(unaryExp->getChildren()[0]->getLineNumber());
            return nullptr;
        }
        else {
            std::vector<TypeKind>& fparams = type->getParams();
            std::vector<TypeKind> rparams;
            std::vector<ICItem*> rparamsItems;
            if (!unaryExp->getChildren()[2]->isLeafNode()) {
                for (const auto& i: unaryExp->getChildren()[2]->getChildren()) {
                    if (!i->isLeafNode()) {
                        ICItem* paramItem = checkExp(i);
                        rparamsItems.push_back(paramItem);
                        std::string paramName = i->getName();
                        Type* paramType = this->currSymbolTable->contains(paramName);
                        if (paramType == nullptr) {
                            rparams.push_back(TypeKind::Int);
                        }
                        else {
                            rparams.push_back(paramType->getKind());
                        }
                    }
                }
            }

            //NOTE: Error Handling "d"
            if (fparams.size() != rparams.size() && std::find(wrongLine.begin(), wrongLine.end(), unaryExp->getChildren()[0]->getLineNumber()) == wrongLine.end()) {
                this->wrongReason.push_back('d');
                this->wrongLine.push_back(unaryExp->getChildren()[0]->getLineNumber());
            }
            //NOTE: Error Handling "e"
            else {
                for (int i = 0; i < fparams.size(); i++) {
                    if (fparams[i] == TypeKind::Int) {
                        if (rparams[i] != TypeKind::Int &&
                            rparams[i] != TypeKind::ConstInt &&
                            rparams[i] != TypeKind::StaticInt &&
                            rparams[i] != TypeKind::IntFunc &&
                            std::find(wrongLine.begin(), wrongLine.end(), unaryExp->getChildren()[0]->getLineNumber()) == wrongLine.end()) {
                            this->wrongReason.push_back('e');
                            this->wrongLine.push_back(unaryExp->getChildren()[0]->getLineNumber());
                            break;
                        }
                    }
                    else {
                        if (rparams[i] != TypeKind::IntArray &&
                            rparams[i] != TypeKind::ConstIntArray &&
                            rparams[i] != TypeKind::StaticIntArray &&
                            std::find(wrongLine.begin(), wrongLine.end(), unaryExp->getChildren()[0]->getLineNumber()) == wrongLine.end()) {
                            this->wrongReason.push_back('e');
                            this->wrongLine.push_back(unaryExp->getChildren()[0]->getLineNumber());
                            break;
                        }
                    }
                }
            }

            ICItem* funcItem = this->currSymbolTable->findICItems(name);
            if (type->getKind() == TypeKind::VoidFunc) {
                this->icInstrs.push_back(new ICInstr(ICInstrType::FuncCallVoid, nullptr, funcItem, rparamsItems));
                return nullptr;
            }
            else {
                ICItem* ret = new ICItem();
                this->icInstrs.push_back(new ICInstr(ICInstrType::FuncCall, ret, funcItem, rparamsItems));
                return ret;
            }
        }
    }
}

//MulExp → UnaryExp | MulExp ('*' | '/' | '%') UnaryExp
ICItem* SemanticAnalyzer::checkMulExp(Node* mulExp) {
    //Code Generation I
    if(mulExp->getChildren().size() == 1) {
        return checkUnaryExp(mulExp->getChildren()[0]);
    }
    else {
        ICItem *icItem1, *icItem2;
        for (const auto& i: mulExp->getChildren()) {
            if (!i->isLeafNode()) {
                switch (i->getGrammarItemType()) {
                    case GrammarItemType::MulExp:
                        icItem1 = checkMulExp(i);
                    break;
                    case GrammarItemType::UnaryExp:
                        icItem2 = checkUnaryExp(i);
                    break;
                    default: ;
                }
            }
        }
        ICInstrType t;
        switch (mulExp->getChildren()[1]->getTokenType()) {
            case TokenType::MULT:
                t = ICInstrType::Mul;
                break;
            case TokenType::DIV:
                t = ICInstrType::Div;
                break;
            case TokenType::MOD:
                t = ICInstrType::Mod;
                break;
            default:
                t = ICInstrType::Mul;
                break;
        }
        ICItem *ret = new ICItem();
        this->icInstrs.push_back(new ICInstr(t , ret, icItem1, icItem2));
        return ret;
    }
}

//AddExp → MulExp | AddExp ('+' | '−') MulExp
ICItem* SemanticAnalyzer::checkAddExp(Node* addExp) {
    //Code Generation I
    if(addExp->getChildren().size() == 1) {
        return checkMulExp(addExp->getChildren()[0]);
    }
    else {
        ICItem *icItem1, *icItem2;
        for (const auto& i: addExp->getChildren()) {
            if (!i->isLeafNode()) {
                switch (i->getGrammarItemType()) {
                    case GrammarItemType::MulExp:
                        icItem2 = checkMulExp(i);
                        break;
                    case GrammarItemType::AddExp:
                        icItem1 = checkAddExp(i);
                        break;
                    default: ;
                }
            }
        }
        ICInstrType t = addExp->getChildren()[1]->getTokenType() == TokenType::PLUS ? ICInstrType::Add : ICInstrType::Sub;
        ICItem *ret = new ICItem();
        this->icInstrs.push_back(new ICInstr(t , ret, icItem1, icItem2));
        return ret;
    }
}

//RelExp → AddExp | RelExp ('<' | '>' | '<=' | '>=') AddExp
//返回值既可能是i32，也可能是i1
ICItem* SemanticAnalyzer::checkRelExp(Node* relExp) {
    if (relExp->getChildren().size() == 1) {
        return checkAddExp(relExp->getChildren()[0]);
    }
    else {
        assert(relExp->getChildren().size() == 3);
        ICItem* relExpItem = checkRelExp(relExp->getChildren()[0]);
        ICItem* addExpItem = checkAddExp(relExp->getChildren()[2]);
        ICItem* tmp = new ICItem(true);
        ICInstrType t;
        switch (relExp->getChildren()[1]->getTokenType()) {
            case TokenType::LSS:
                t = ICInstrType::CmpSlt;
                break;
            case TokenType::GRE:
                t = ICInstrType::CmpSgt;
                break;
            case TokenType::LEQ:
                t = ICInstrType::CmpSle;
                break;
            case TokenType::GEQ:
                t = ICInstrType::CmpSge;
                break;
            default:
                t = ICInstrType::CmpNe;
                break;
        }
        this->icInstrs.push_back(new ICInstr(t, tmp, relExpItem, addExpItem));
        return tmp;
    }
}

//EqExp → RelExp | EqExp ('==' | '!=') RelExp
ICItem* SemanticAnalyzer::checkEqExp(Node* eqExp) {
    if (eqExp->getChildren().size() == 1) {
        return checkRelExp(eqExp->getChildren()[0]);
    }
    else {
        assert(eqExp->getChildren().size() == 3);
        ICItem* eqExpItem = checkEqExp(eqExp->getChildren()[0]);
        ICItem* relExpItem = checkRelExp(eqExp->getChildren()[2]);
        ICItem* tmp1 = new ICItem(), *tmp2 = new ICItem();
        if (eqExpItem->isBoolType()) {
            this->icInstrs.push_back(new ICInstr(ICInstrType::Zext, tmp1, eqExpItem));
        }
        else {
            tmp1 = eqExpItem;
        }
        if (relExpItem->isBoolType()) {
            this->icInstrs.push_back(new ICInstr(ICInstrType::Zext, tmp2, relExpItem));
        }
        else {
            tmp2 = relExpItem;
        }
        if (eqExp->getChildren()[1]->getTokenType() == TokenType::EQL) {
            ICItem* tmp = new ICItem(true);
            this->icInstrs.push_back(new ICInstr(ICInstrType::CmpEq, tmp, tmp1, tmp2));
            return tmp;
        }
        else {
            ICItem* tmp = new ICItem(true);
            this->icInstrs.push_back(new ICInstr(ICInstrType::CmpNe, tmp, tmp1, tmp2));
            return tmp;
        }
    }
}

//LAndExp → EqExp | LAndExp '&&' EqExp
void SemanticAnalyzer::checkLAndExp(Node* lAndExp, ICItem* trueBlock, ICItem* falseBlock) {
    if (lAndExp->getChildren().size() == 1) {
        ICItem* cmp = checkEqExp(lAndExp->getChildren()[0]);
        //i32 与0作比较
        if (cmp->isNumber() && cmp->getValue() == "0") {
            this->icInstrs.push_back(new ICInstr(ICInstrType::Br, falseBlock));
        }
        else if (cmp->isNumber()) {
            this->icInstrs.push_back(new ICInstr(ICInstrType::Br, trueBlock));
        }
        //i1
        else if (cmp->isBoolType()) {
            this->icInstrs.push_back(new ICInstr(ICInstrType::Br, cmp, trueBlock, falseBlock));
        }
        //i32 与0作比较
        else {
            ICItem* tmp = new ICItem(true);
            this->icInstrs.push_back(new ICInstr(ICInstrType::CmpNe, tmp, cmp, new ICItem(std::string("0"))));
            this->icInstrs.push_back(new ICInstr(ICInstrType::Br, tmp, trueBlock, falseBlock));
        }
    }
    else {
        assert(lAndExp->getChildren().size() == 3);
        ICItem* eqExpBlock = new ICItem(ICItemType::BasicBlock);
        checkLAndExp(lAndExp->getChildren()[0], eqExpBlock, falseBlock);
        this->icInstrs.push_back(new ICInstr(ICInstrType::DeclareBasicBlock, eqExpBlock));
        ICItem* cmp = checkEqExp(lAndExp->getChildren()[2]);
        //i32 与0作比较
        if (cmp->isNumber() && cmp->getValue() == "0") {
            this->icInstrs.push_back(new ICInstr(ICInstrType::Br, falseBlock));
        }
        else if (cmp->isNumber()) {
            this->icInstrs.push_back(new ICInstr(ICInstrType::Br, trueBlock));
        }
        //i1
        else if (cmp->isBoolType()) {
            this->icInstrs.push_back(new ICInstr(ICInstrType::Br, cmp, trueBlock, falseBlock));
        }
        //i32 与0作比较
        else {
            ICItem* tmp = new ICItem(true);
            this->icInstrs.push_back(new ICInstr(ICInstrType::CmpNe, tmp, cmp, new ICItem(std::string("0"))));
            this->icInstrs.push_back(new ICInstr(ICInstrType::Br, tmp, trueBlock, falseBlock));
        }
    }
}

//LOrExp → LAndExp | LOrExp '||' LAndExp
void SemanticAnalyzer::checkLOrExp(Node* lOrExp, ICItem* trueBlock, ICItem* falseBlock) {
    if (lOrExp->getChildren().size() == 1) {
        checkLAndExp(lOrExp->getChildren()[0], trueBlock, falseBlock);
    }
    else {
        assert(lOrExp->getChildren().size() == 3);
        ICItem* lAndExpBlock = new ICItem(ICItemType::BasicBlock);
        checkLOrExp(lOrExp->getChildren()[0], trueBlock, lAndExpBlock);
        this->icInstrs.push_back(new ICInstr(ICInstrType::DeclareBasicBlock, lAndExpBlock));
        checkLAndExp(lOrExp->getChildren()[2], trueBlock, falseBlock);
    }
}

// 辅助函数：判断并计算常量表达式
std::pair<bool, int> SemanticAnalyzer::evaluateConstantExpression(Node* expr) {
    // 如果节点是数字，直接返回其值
    if (expr->isLeafNode() && expr->getTokenType() == TokenType::INTCON) {
        return {true, std::stoi(expr->getName())};
    }

    //处理LVal
    if (expr->getGrammarItemType() == GrammarItemType::LVal) {
        ICItem* item = this->currSymbolTable->findICItems(expr->getChildren()[0]->getName());
        if (item != nullptr && item->getICItemType() == ICItemType::ConstIdentifier) {
            return {true, std::stoi(item->getValue())};
        }
        else if (item != nullptr && item->getICItemType() == ICItemType::ConstArray) {
            auto [isConst, val] = evaluateConstantExpression(expr->getChildren()[2]);
            return {true, std::stoi(item->getInitVals()[val]->getValue())};
        }
        else {
            return {false, 0};
        }
    }

    // 处理PrimaryExp
    if (expr->getGrammarItemType() == GrammarItemType::PrimaryExp) {
        for (auto* child : expr->getChildren()) {
            if (!child->isLeafNode()) {
                // 括号表达式
                if (child->getGrammarItemType() == GrammarItemType::Exp) {
                    return evaluateConstantExpression(child);
                }
                // 数字
                else if (child->getGrammarItemType() == GrammarItemType::Number) {
                    return {true, std::stoi(child->getName())};
                }
                // 变量引用 - 不是常量
                else if (child->getGrammarItemType() == GrammarItemType::LVal) {
                    return evaluateConstantExpression(child);
                }
            }
        }
    }

    // 处理UnaryExp
    else if (expr->getGrammarItemType() == GrammarItemType::UnaryExp) {
        // 一元运算符
        if (expr->getChildren().size() > 1) {
            if (!expr->getChildren()[0]->isLeafNode()) {
                if (expr->getChildren()[0]->getChildren()[0]->isLeafNode()) {
                    auto result = evaluateConstantExpression(expr->getChildren()[1]);
                    if (result.first) {
                        if (expr->getChildren()[0]->getChildren()[0]->getTokenType() == TokenType::MINU) {
                            return {true, -result.second};
                        } else if (expr->getChildren()[0]->getChildren()[0]->getTokenType() == TokenType::PLUS) {
                            return {true, result.second};
                        }
                    }
                    return {false, 0};
                }
            }
        }
        // 普通一元表达式
        for (auto* child : expr->getChildren()) {
            if (!child->isLeafNode()) {
                return evaluateConstantExpression(child);
            }
        }
    }

    // 处理MulExp
    else if (expr->getGrammarItemType() == GrammarItemType::MulExp) {
        if (expr->getChildren().size() == 1) {
            // 单个UnaryExp
            return evaluateConstantExpression(expr->getChildren()[0]);
        } else {
            // MulExp op UnaryExp
            auto leftResult = evaluateConstantExpression(expr->getChildren()[0]);
            auto rightResult = evaluateConstantExpression(expr->getChildren()[2]);

            if (leftResult.first && rightResult.first) {
                TokenType op = expr->getChildren()[1]->getTokenType();
                switch (op) {
                    case TokenType::MULT:
                        return {true, leftResult.second * rightResult.second};
                    case TokenType::DIV:
                        // 避免除零错误
                        if (rightResult.second != 0) {
                            return {true, leftResult.second / rightResult.second};
                        }
                        break;
                    case TokenType::MOD:
                        // 避免取模零错误
                        if (rightResult.second != 0) {
                            return {true, leftResult.second % rightResult.second};
                        }
                        break;
                    default:
                        break;
                }
            }
            return {false, 0};
        }
    }

    // 处理AddExp
    else if (expr->getGrammarItemType() == GrammarItemType::AddExp) {
        if (expr->getChildren().size() == 1) {
            // 单个MulExp
            return evaluateConstantExpression(expr->getChildren()[0]);
        } else {
            // AddExp op MulExp
            auto leftResult = evaluateConstantExpression(expr->getChildren()[0]);
            auto rightResult = evaluateConstantExpression(expr->getChildren()[2]);

            if (leftResult.first && rightResult.first) {
                TokenType op = expr->getChildren()[1]->getTokenType();
                switch (op) {
                    case TokenType::PLUS:
                        return {true, leftResult.second + rightResult.second};
                    case TokenType::MINU:
                        return {true, leftResult.second - rightResult.second};
                    default:
                        break;
                }
            }
            return {false, 0};
        }
    }

    // 处理Exp
    else if (expr->getGrammarItemType() == GrammarItemType::Exp) {
        return evaluateConstantExpression(expr->getChildren()[0]);
    }

    // 处理ConstExp
    else if (expr->getGrammarItemType() == GrammarItemType::ConstExp) {
        return evaluateConstantExpression(expr->getChildren()[0]);
    }

    // 其他类型，不是常量表达式
    return {false, 0};
}

//ConstExp → AddExp
ICItem* SemanticAnalyzer::checkConstExp(Node* constExp) {
    return checkAddExp(constExp->getChildren()[0]);
}

bool SemanticAnalyzer::detectError() {
    return !this->wrongReason.empty();
}

void SemanticAnalyzer::output() {
    this->rootSymbolTable->output(output1);
}

std::vector<int> &SemanticAnalyzer::getWrongLine() {
    int j = 0;
    for (const auto&i :wrongMessage) {
        this->wrongLine.at(j++) = i.first;
    }
    return this->wrongLine;
}

std::vector<char> &SemanticAnalyzer::getWrongReason() {
    int j = 0;
    for (const auto&i :wrongMessage) {
        this->wrongReason.at(j++) = i.second;
    }
    return this->wrongReason;
}

void SemanticAnalyzer::outputIC() {
    this->allocIndex();

    this->output1 << "declare i32 @getint()" << std::endl;
    this->output1 << "declare void @putstr(i8*)" << std::endl;
    this->output1 << "declare void @putint(i32)" << std::endl;
    this->output1 << std::endl;

    for (const auto& i: this->globalInstrs) {
        i->output(this->output1);
    }
    this->output1 << std::endl;
    for (const auto& i: this->strInstrs) {
        i->output(this->output1);
    }
    this->output1 << std::endl;
    for (int a = 0; a < this->icInstrs.size(); a++) {
        const auto& i = this->icInstrs[a];
        if (a > 0 && i->getInstrType() == ICInstrType::FuncDefineEnd &&
            this->icInstrs[a - 1]->getInstrType() != ICInstrType::FuncReturnWithoutValue && this->icInstrs[a - 1]->getInstrType() != ICInstrType::FuncReturnWithValue) {
            this->output1 << "\tret void" << std::endl;
            i->output(this->output1);
        }
        else {
            i->output(this->output1);
        }
    }
}

void SemanticAnalyzer::outputMips() {
    this->output3 << ".data" << std::endl;

    for (const auto& i: this->globalInstrs) {
        ICInstr* instr = i->translateMips(this->output3);
        if (instr != nullptr) {
            this->arrayInstrs.push_back(instr);
        }
    }
    for (const auto& i: this->strInstrs) {
        i->translateMips(this->output3);
    }

    this->output3 << std::endl;
    this->output3 << ".text" << std::endl;
    this->output3 << std::endl;
    for (const auto& i: this->arrayInstrs) {
        i->translateMips(this->output3);
    }
    this->output3 << std::endl;
    this->output3 << "\tjal main" << std::endl;
    this->output3 << "\tj end" << std::endl;
    this->output3 << std::endl;

    for (int a = 0; a < this->icInstrs.size(); a++) {
        const auto& i = this->icInstrs[a];
        if (a > 0 && i->getInstrType() == ICInstrType::FuncDefineEnd &&
            this->icInstrs[a - 1]->getInstrType() != ICInstrType::FuncReturnWithoutValue && this->icInstrs[a - 1]->getInstrType() != ICInstrType::FuncReturnWithValue) {
            i->translateMips(this->output3);
            this->output3 << "\tjr $ra" << std::endl;
        }
        else {
            i->translateMips(this->output3);
        }
    }
    this->output3 << std::endl;
    this->output3 << "end:" << std::endl;
    this->output3 << "\tli $v0 10" << std::endl;
    this->output3 << "\tsyscall" << std::endl;
}

void SemanticAnalyzer::allocIndex() {
    for (int i = 0; i < this->icInstrs.size(); i++) {
        while (this->icInstrs[i]->getInstrType() != ICInstrType::FuncDefineStart
                && this->icInstrs[i]->getInstrType() != ICInstrType::MainFuncStart
                && this->icInstrs[i]->getInstrType() != ICInstrType::FuncVoidDefineStart) i++;
        (new ICItem())->resetIndexCounter();
        while (this->icInstrs[i]->getInstrType() != ICInstrType::FuncDefineEnd && this->icInstrs[i]->getInstrType() != ICInstrType::MainFuncEnd) {
            ICInstr* instr = this->icInstrs[i];
            instr->setIndex();
            i++;
        }
    }
}