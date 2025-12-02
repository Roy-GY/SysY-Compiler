//
// Created by 14265 on 25-10-27.
//

#ifndef SYMBOLTABLE_H
#define SYMBOLTABLE_H

#include <string>
#include <unordered_map>
#include <vector>

#include "Type.h"
#include "../IC/ICItem.h"

class SymbolTable {

private:

    std::vector<SymbolTable*> children;
    SymbolTable *parent;
    int level;
    std::unordered_map<std::string, Type*> identifierList;
    std::unordered_map<std::string, ICItem*> icItems;
    std::vector<std::string> insertionOrder;

public:

    SymbolTable(int level, SymbolTable *parent);

    int getLevel();

    void addChild(SymbolTable *child);

    SymbolTable *getParent();

    Type* contains(const std::string& name);

    Type* containsInCurrTable(const std::string& name);

    void addIdentifier(Type* identifier, ICItem* item);

    void output(std::ofstream & output1);

    ICItem* findICItems(const std::string& name);
};

#endif //SYMBOLTABLE_H
