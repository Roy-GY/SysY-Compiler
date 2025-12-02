#ifndef ICINSTRTYPE_H
#define ICINSTRTYPE_H

enum class ICInstrType {
    GlobalVarDefine,
    VarDefine,
    ConstVarDefine,

    GlobalArrayDefine,
    ArrayDefine,
    ConstArrayDefine,

    FuncDefineStart,
    FuncVoidDefineStart,
    FuncArrayDefine,
    FuncArrayStore,
    FuncCall,
    FuncCallVoid,
    FuncReturnWithValue,
    FuncReturnWithoutValue,
    FuncDefineEnd,

    MainFuncStart,
    MainFuncEnd,

    Getint,
    PrintInt,
    PrintStr,
    DeclareStr,
    Add,
    Sub,
    Mul,
    Div,
    Mod,
    Not,
    Neg,
    Store,
    Load,
    ArrayGet,

    DeclareBasicBlock,
    CmpNe,
    CmpEq,
    CmpSlt,
    CmpSle,
    CmpSgt,
    CmpSge,
    Br,
    Zext,
};

#endif //ICINSTRTYPE_H
