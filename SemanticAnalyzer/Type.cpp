//
// Created by 14265 on 25-10-27.
//
#include "Type.h"
#include "SymbolTable.h"

#include <string>

Type::Type(const std::string& name ,const TypeKind kind, const int dimension): name(name), kind(kind), dimension(dimension), params({}) {}

std::string Type::getName() {
    return name;
}

TypeKind Type::getKind() {
    return kind;
}

int Type::getDimension() {
    return dimension;
}

void Type::addParams(TypeKind t) {
    params.push_back(t);
}

int Type::getParamsSize() {
    return params.size();
}

std::vector<TypeKind>& Type::getParams() {
    return params;
}