//
// Created by 14265 on 25-10-11.
//

#ifndef GRAMMARITEM_H
#define GRAMMARITEM_H

#include <unordered_map>
#include <string>

enum class GrammarItemType {
    //
    BlockItem,
    Decl,
    BType,
    //
    CompUnit,
    FuncDef,
    MainFuncDef,
    ConstDecl,
    VarDecl,
    ConstDef,
    ConstExp,
    ConstInitVal,
    VarDef,
    InitVal,
    Exp,
    FuncType,
    FuncFParams,
    Block,
    FuncFParam,
    FuncRParams,
    Stmt,
    LVal,
    Cond,
    ForStmt,
    PrimaryExp,
    Number,
    UnaryExp,
    UnaryOp,
    AddExp,
    MulExp,
    RelExp,
    EqExp,
    LAndExp,
    LOrExp,
};

const std::unordered_map<GrammarItemType, std::string> GrammarItemTypeString = {
    {GrammarItemType::CompUnit, "<CompUnit>"},
    {GrammarItemType::FuncDef, "<FuncDef>"},
    {GrammarItemType::MainFuncDef, "<MainFuncDef>"},
    {GrammarItemType::ConstDecl, "<ConstDecl>"},
    {GrammarItemType::VarDecl, "<VarDecl>"},
    {GrammarItemType::ConstDef, "<ConstDef>"},
    {GrammarItemType::ConstExp, "<ConstExp>"},
    {GrammarItemType::ConstInitVal, "<ConstInitVal>"},
    {GrammarItemType::VarDef, "<VarDef>"},
    {GrammarItemType::InitVal, "<InitVal>"},
    {GrammarItemType::Exp, "<Exp>"},
    {GrammarItemType::FuncType, "<FuncType>"},
    {GrammarItemType::FuncFParams, "<FuncFParams>"},
    {GrammarItemType::Block, "<Block>"},
    {GrammarItemType::FuncFParam, "<FuncFParam>"},
    {GrammarItemType::FuncRParams, "<FuncRParams>"},
    {GrammarItemType::Stmt, "<Stmt>"},
    {GrammarItemType::LVal, "<LVal>"},
    {GrammarItemType::Cond, "<Cond>"},
    {GrammarItemType::ForStmt, "<ForStmt>"},
    {GrammarItemType::PrimaryExp, "<PrimaryExp>"},
    {GrammarItemType::Number, "<Number>"},
    {GrammarItemType::UnaryExp, "<UnaryExp>"},
    {GrammarItemType::UnaryOp, "<UnaryOp>"},
    {GrammarItemType::AddExp, "<AddExp>"},
    {GrammarItemType::MulExp, "<MulExp>"},
    {GrammarItemType::RelExp, "<RelExp>"},
    {GrammarItemType::EqExp, "<EqExp>"},
    {GrammarItemType::LAndExp, "<LAndExp>"},
    {GrammarItemType::LOrExp, "<LOrExp>"},
};



#endif //GRAMMARITEM_H
