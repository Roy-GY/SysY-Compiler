#ifndef ICITEMTYPE_H
#define ICITEMTYPE_H

enum class ICItemType {
    Number,
    Tmp,
    Identifier,
    ConstIdentifier,
    String,
    Array,
    ConstArray,
    Pointer,
    Bool,
    BasicBlock
};

#endif // ICITEMTYPE_H
