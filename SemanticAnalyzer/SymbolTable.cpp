//
// Created by 14265 on 25-10-27.
//

#include "SymbolTable.h"
#include <fstream>
#include <string>

SymbolTable::SymbolTable(const int level, SymbolTable *parent) {
    this->level = level;
    this->parent = parent;
}

int SymbolTable::getLevel(){
    return level;
}

void SymbolTable::addChild(SymbolTable *child) {
    this->children.push_back(child);
}

SymbolTable *SymbolTable::getParent() {
    return this->parent;
}

Type* SymbolTable::contains(const std::string& name) {
    if (this->identifierList.find(name) != this->identifierList.end()) {
        return this->identifierList[name];
    }
    if (this->parent != nullptr) {
        return this->parent->contains(name);
    }
    return nullptr;
}

Type* SymbolTable::containsInCurrTable(const std::string& name) {
    if (this->identifierList.find(name) != this->identifierList.end()) {
        return this->identifierList[name];
    }
    return nullptr;
}

void SymbolTable::addIdentifier(Type* identifier, ICItem* item) {
    this->identifierList[identifier->getName()] = identifier;
    this->icItems[identifier->getName()] = item;
    this->insertionOrder.push_back(identifier->getName());
}

void SymbolTable::output(std::ofstream & output1) {
    for (const auto& name : insertionOrder) {
        if (name == "getint") continue;
        auto it = identifierList.find(name);
        if (it != identifierList.end()) {
            output1 << level << " " << name << " "
                    << TypeKind2String.at(it->second->getKind()) << std::endl;
        }
    }
    for (const auto& i: children) {
        i->output(output1);
    }
}

ICItem *SymbolTable::findICItems(const std::string &name) {
    if (this->icItems.find(name) != this->icItems.end()) {
        return this->icItems[name];
    }
    // 递归在父符号表中查找，类似于contains方法
    if (this->parent != nullptr) {
        return this->parent->findICItems(name);
    }
    return nullptr;
}
