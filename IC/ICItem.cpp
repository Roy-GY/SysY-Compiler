#include "ICItem.h"
//数字
ICItem::ICItem(const std::string& value): isNum(true), value(value), identifier(""), isGlobal(false), type(ICItemType::Number), length(0), isPointer(false), index(-1), mipsIndex(-1), isBool(false), initVals(std::vector<ICItem*>({})), blockIndex(-1) {}
//临时中间量 需要分配index
ICItem::ICItem(): isNum(false), value(""), identifier(""), isGlobal(false), type(ICItemType::Tmp), length(0), isPointer(false), index(-1), mipsIndex(-1), isBool(false), initVals(std::vector<ICItem*>({})), blockIndex(-1) {}
//标识符 非全局时需要分配index
ICItem::ICItem(const std::string& identifier, bool isGlobal): isNum(false), value(""), identifier(identifier), isGlobal(isGlobal), type(ICItemType::Identifier), length(0), isPointer(false), index(-1), mipsIndex(-1), isBool(false), initVals(std::vector<ICItem*>({})), blockIndex(-1) {}
//常量
ICItem::ICItem(const std::string& identifier, const std::string& value, bool isGlobal): isNum(false), value(value), identifier(identifier), isGlobal(isGlobal), type(ICItemType::ConstIdentifier), length(0), isPointer(false), index(-1), mipsIndex(-1), isBool(false), initVals(std::vector<ICItem*>({})), blockIndex(-1) {}
//字符串 全局时需要分配index
ICItem::ICItem(bool isStr, const std::string& str): isNum(false), value(str), identifier(""), isGlobal(false), index(generateStringIndex()), mipsIndex(-1), type(ICItemType::String), length(0), isPointer(false), isBool(false), initVals(std::vector<ICItem*>({})), blockIndex(-1) {}    
//数组
ICItem::ICItem(const std::string& identifier, bool isGlobal, int length): isNum(false), value(""), identifier(identifier), isGlobal(isGlobal), type(ICItemType::Array), length(length), isPointer(false), index(-1), mipsIndex(-1), isBool(false), initVals(std::vector<ICItem*>({})), blockIndex(-1) {}
//常量数组 非全局时需要分配index
ICItem::ICItem(const std::string& identifier, bool isGlobal, int length, std::vector<ICItem*>& initVals): isNum(false), value(""), identifier(identifier), isGlobal(isGlobal), type(ICItemType::ConstArray), length(length), isPointer(false), index(-1), mipsIndex(-1), isBool(false), initVals(initVals), blockIndex(-1) {}
//指针（函数参数数组）非全局时需要分配index
ICItem::ICItem(const std::string& identifier, bool isGlobal, bool isPointer): isNum(false), value(""), identifier(identifier), isGlobal(isGlobal), type(ICItemType::Pointer), length(0), isPointer(isPointer), index(-1), mipsIndex(-1), isBool(false), initVals(std::vector<ICItem*>({})), blockIndex(-1) {}
//i1 需要分配index
ICItem::ICItem(bool isBool): isNum(false), value(""), identifier(""), isGlobal(false), type(ICItemType::Bool), length(0), isPointer(false), index(-1), mipsIndex(-1), isBool(isBool), initVals(std::vector<ICItem*>({})), blockIndex(-1) {}
//基本块索引
ICItem::ICItem(ICItemType t): isNum(false), value(""), identifier(""), isGlobal(false), type(t), length(0), isPointer(false), index(-1), mipsIndex(-1), isBool(false), initVals(std::vector<ICItem*>({})), blockIndex(-1) {}


// 获取数组长度
int ICItem::getLength() const {
    return length;
}

bool ICItem::isPtr() const {
    return isPointer;
}


// 静态索引计数器，移到函数外部以便可以被重置
static int indexCounter = 0;
static int stringIndexCounter = 0;
static int mipsIndexCounter = 1;
static int blcokIndexCounter = 0;

void ICItem::generateBlockIndex() {
    blockIndex = blcokIndexCounter++;
}

int ICItem::getBlockIndex() const {
    return blockIndex;
}


void ICItem::generateIndex() {
    index = indexCounter++;
}

int ICItem::generateStringIndex() const{
    return stringIndexCounter++;
}

bool ICItem::isNumber() const {
    return isNum;
}

std::string ICItem::getValue() const {
    return value;
}

bool ICItem::isGlobalVar() const {
    return isGlobal;
}

int ICItem::getIndex() const {
    return index;
}

std::string ICItem::getIdentifier() const {
    return identifier;
}

std::string ICItem::getOutputFormat() const {
    if (isGlobal) {
        return "@" + identifier;
    }
    else if (isNum) {
        return value;
    }
    else {
        return "%" + std::to_string(index);
    }
}

// 实现重置索引计数器的静态函数
void ICItem::resetIndexCounter() {
    indexCounter = 0;
    blcokIndexCounter = 0;
}

int ICItem::getMipsIndex() {
    if (mipsIndex == -1) {
        setMipsIndex();
    }
    return mipsIndex;
}

void ICItem::setMipsIndex() {
    if (mipsIndex == -1 && (this->type == ICItemType::Identifier || this->type == ICItemType::Pointer || this->type == ICItemType::ConstIdentifier)) {
        this->mipsIndex = mipsIndexCounter + 1;
        mipsIndexCounter += 2;
    }
    else {
        this->mipsIndex = mipsIndexCounter++;
    }
}

void ICItem::setParamMipsIndex() {
    this->mipsIndex = mipsIndexCounter++;
}

int ICItem::getCurrMipsIndex() const {
    return mipsIndexCounter;
}

void ICItem::resetMipsIndex(int n) {
    mipsIndexCounter = n;
}

void ICItem::setIndex() {
    if ((this->type == ICItemType::Tmp || this->type == ICItemType::Bool) && index == -1) {
        generateIndex();
    }
    else if ((this->type == ICItemType::Identifier || this->type == ICItemType::Array || this->type == ICItemType::Pointer || this->type == ICItemType::ConstIdentifier || this->type == ICItemType::ConstArray) && !isGlobal && index == -1) {
        generateIndex();
    }
    else if (this->type == ICItemType::BasicBlock && blockIndex == -1) {
        generateBlockIndex();
        generateIndex();
    }
}

bool ICItem::isBoolType() const {
    return isBool;
}

ICItemType ICItem::getICItemType() const {
    return type;
}

std::vector<ICItem*> ICItem::getInitVals() const {
    return initVals;
}