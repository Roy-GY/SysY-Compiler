//
// Created by 14265 on 25-11-16.
//

#ifndef ICITEM_H
#define ICITEM_H

#include <string>
#include <vector>
#include "ICItemType.h"

class ICItem{

private:
    const bool isNum;
    const std::string value;
    const std::string identifier;
    const bool isGlobal;
    int index;
    const int length;
    const bool isPointer;
    const ICItemType type;
    const bool isBool;
    const std::vector<ICItem*> initVals;

    int generateStringIndex() const;
    
    void generateIndex();

public:
    ICItem();

    ICItem(const std::string& value);

    ICItem(const std::string& identifier, bool isGlobal);

    ICItem(const std::string& identifier, const std::string& value, bool isGlobal);

    ICItem(bool isStr, const std::string& str);

    ICItem(const std::string& identifier, bool isGlobal, int length);

    ICItem(const std::string& identifier, bool isGlobal, int length, std::vector<ICItem*>& initVals);

    ICItem(const std::string& identifier, bool isGlobal, bool isPointer);

    ICItem(bool isBool);

    bool isNumber() const;

    std::string getValue() const;

    bool isGlobalVar() const;

    int getIndex() const;

    std::string getIdentifier() const;

    std::string getOutputFormat() const;

    ICItemType getICItemType() const;

    // 重置索引计数器
    static void resetIndexCounter();

    int getLength() const;

    bool isPtr() const;
    
    void setIndex();

    bool isBoolType() const;

    std::vector<ICItem*> getInitVals() const;
};

#endif // ICITEM_H