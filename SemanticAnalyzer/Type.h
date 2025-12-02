//
// Created by 14265 on 25-10-27.
//

#ifndef TYPE_H
#define TYPE_H
#include <string>
#include <unordered_map>
#include <vector>
enum class TypeKind {
    ConstInt,
    ConstIntArray,
    StaticInt,
    Int,
    IntArray,
    StaticIntArray,
    VoidFunc,
    IntFunc
};

const std::unordered_map<TypeKind, std::string> TypeKind2String = {
    {TypeKind::ConstInt, "ConstInt"},
    {TypeKind::ConstIntArray, "ConstIntArray"},
    {TypeKind::StaticInt, "StaticInt"},
    {TypeKind::Int, "Int"},
    {TypeKind::IntArray, "IntArray"},
    {TypeKind::StaticIntArray, "StaticIntArray"},
    {TypeKind::VoidFunc, "VoidFunc"},
    {TypeKind::IntFunc, "IntFunc"}
};

class Type {

private:
    const std::string name;
    const TypeKind kind;
    const int dimension;
    std::vector<TypeKind> params;

public:
    Type(const std::string& name, TypeKind kind, int dimension);

    std::string getName();

    TypeKind getKind();

    int getDimension();

    void addParams(TypeKind t);

    int getParamsSize();

    std::vector<TypeKind>& getParams();
};

#endif //TYPE_H
