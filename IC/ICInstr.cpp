#include "ICInstr.h"
#include <fstream>
#include <string>

// 字符串转义函数：将特殊字符转换为LLVM IR中的转义形式
std::string escapeString(const std::string& str) {
    std::string result;
    for (char c : str) {
        switch (c) {
            case '\n':
                result += "\\0A"; // 换行符转义为\0A
                break;
            default:
                result += c;
                break;
        }
    }
    return result;
}

std::string escapeStringMips(const std::string& str) {
    std::string result;
    for (char c : str) {
        switch (c) {
            case '\n':
                result += "\\n"; // 换行符转义为\n
                break;
            default:
                result += c;
                break;
        }
    }
    return result;
}

ICInstr::ICInstr(ICInstrType instrType): instrType(instrType), opNum(0) {
    this->operator1 = nullptr;
    this->operator2 = nullptr;
    this->operator3 = nullptr;
    this->funcCalled = nullptr;
}

ICInstr::ICInstr(ICInstrType instrType, ICItem *op1): instrType(instrType), opNum(1) {
    this->operator1 = op1;
    this->operator2 = nullptr;
    this->operator3 = nullptr;
    this->funcCalled = nullptr;
}

ICInstr::ICInstr(ICInstrType instrType, ICItem *op1, ICItem *op2): instrType(instrType), opNum(2) {
    this->operator1 = op1;
    this->operator2 = op2;
    this->operator3 = nullptr;
    this->funcCalled = nullptr;
}

ICInstr::ICInstr(ICInstrType instrType, ICItem *op1, ICItem *op2, ICItem *op3): instrType(instrType), opNum(3) {
    this->operator1 = op1;
    this->operator2 = op2;
    this->operator3 = op3;
    this->funcCalled = nullptr;
}

ICInstr::ICInstr(ICInstrType instrType, ICItem* op1, ICItem *funcCalled, std::vector<ICItem*> params): instrType(instrType), opNum(0) {
    this->operator1 = op1;
    this->operator2 = nullptr;
    this->operator3 = nullptr;
    this->funcCalled = funcCalled;
    this->funcParams = params;
}

ICInstr::ICInstr(ICInstrType instrType, ICItem *op1, std::vector<ICItem *> initVals): instrType(instrType), opNum(4) {
    this->operator1 = op1;
    this->operator2 = nullptr;
    this->operator3 = nullptr;
    this->funcCalled = nullptr;
    this->initVals = initVals;
}

void ICInstr::output(std::ofstream& outputFile) const {
    //printf("instrType: %d\n", this->instrType);

    //MainFuncStart, MainFuncEnd
    if (this->instrType == ICInstrType::MainFuncStart) {
        outputFile << "define dso_local i32 @main() {" << std::endl;
    }
    else if (this->instrType == ICInstrType::MainFuncEnd) {
        outputFile << "}" << std::endl;
    }
    //FuncReturnWithValue， FuncReturn
    else if (this->instrType == ICInstrType::FuncReturnWithValue) {
        if (this->operator1->isNumber()) {
            outputFile << "\t" << "ret i32 " << this->operator1->getOutputFormat() << std::endl;
        }
        else {
            outputFile << "\t" << "ret i32 " << this->operator1->getOutputFormat() << std::endl;
        }
    }
    else if (this->instrType == ICInstrType::FuncReturnWithoutValue) {
        outputFile << "\t" << "ret void" << std::endl;
    }
    //GlobalVarDef, VarDef
    else if (this->instrType == ICInstrType::GlobalVarDefine) {
        outputFile << this->operator1->getOutputFormat() << " = dso_local global i32 " << this->operator2->getOutputFormat() << std::endl;
    }
    else if (this->instrType == ICInstrType::VarDefine) {
        if (this->operator1->isPtr()) {
            outputFile << "\t" << this->operator1->getOutputFormat() << " = alloca i32*" << std::endl;
        }
        else {
            outputFile << "\t" << this->operator1->getOutputFormat() << " = alloca i32" << std::endl;
        }
    }
    //Load, Store
    else if (this->instrType == ICInstrType::Load) {
        if (this->operator2->isPtr()) {
            outputFile << "\t" << this->operator1->getOutputFormat() << " = load i32*, i32** " << this->operator2->getOutputFormat() << std::endl;
        }
        else {
            outputFile << "\t" << this->operator1->getOutputFormat() << " = load i32, i32* " << this->operator2->getOutputFormat() << std::endl;
        }
    }
    else if (this->instrType == ICInstrType::Store) {
        if (this->operator1->isPtr()) {
            outputFile << "\t" << "store i32* " << this->operator2->getOutputFormat() << ", i32** " << this->operator1->getOutputFormat() << std::endl;
        }
        else {
            outputFile << "\t" << "store i32 " << this->operator2->getOutputFormat() << ", i32* " << this->operator1->getOutputFormat() << std::endl;
        }    
    }
    //Add, Sub
    else if (this->instrType == ICInstrType::Add) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = add nsw i32 " << this->operator2->getOutputFormat() << ", " << this->operator3->getOutputFormat() << std::endl;
    }
    else if (this->instrType == ICInstrType::Sub) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = sub nsw i32 " << this->operator2->getOutputFormat() << ", " << this->operator3->getOutputFormat() << std::endl;
    }
    //Mul, Div, Mod
    else if (this->instrType == ICInstrType::Mul) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = mul nsw i32 " << this->operator2->getOutputFormat() << ", " << this->operator3->getOutputFormat() << std::endl;
    }
    else if (this->instrType == ICInstrType::Div) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = sdiv i32 " << this->operator2->getOutputFormat() << ", " << this->operator3->getOutputFormat() << std::endl;
    }
    else if (this->instrType == ICInstrType::Mod) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = srem i32 " << this->operator2->getOutputFormat() << ", " << this->operator3->getOutputFormat() << std::endl;
    }
    //FuncDefineStart, FuncVoidDefineStart, FuncDefineEnd
    else if (this->instrType == ICInstrType::FuncDefineStart) {
        outputFile << "define dso_local i32 @" << this->funcCalled->getIdentifier() << "(";
        for (int i = 0; i < this->funcParams.size(); i++) {
            if (this->funcParams[i]->isPtr()) {
                outputFile << "i32* " << this->funcParams[i]->getOutputFormat();
            }
            else {
                outputFile << "i32 " << this->funcParams[i]->getOutputFormat();
            }
            if (i != this->funcParams.size() - 1) {
                outputFile << ", ";
            }
        }
        outputFile << ") {" << std::endl;
    }
    else if (this->instrType == ICInstrType::FuncVoidDefineStart) {
        outputFile << "define dso_local void @" << this->funcCalled->getIdentifier() << "(";
        for (int i = 0; i < this->funcParams.size(); i++) {
            if (this->funcParams[i]->isPtr()) {
                outputFile << "i32* " << this->funcParams[i]->getOutputFormat();
            }
            else {
                outputFile << "i32 " << this->funcParams[i]->getOutputFormat();
            }
            if (i != this->funcParams.size() - 1) {
                outputFile << ", ";
            }
        }
        outputFile << ") {" << std::endl;
    }
    else if (this->instrType == ICInstrType::FuncDefineEnd) {
        outputFile << "}" << std::endl;
    }
    //FuncCall, FuncCallVoid
    else if (this->instrType == ICInstrType::FuncCall) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = call i32 @" << this->funcCalled->getIdentifier() << "(";
        for (int i = 0; i < this->funcParams.size(); i++) {
            if( this->funcParams[i]->isPtr()) {
                outputFile << "i32* " << this->funcParams[i]->getOutputFormat();
            }
            else {
                outputFile << "i32 " << this->funcParams[i]->getOutputFormat();
            }
            if (i != this->funcParams.size() - 1) {
                outputFile << ", ";
            }
        }
        outputFile << ")" << std::endl;
    }
    else if (this->instrType == ICInstrType::FuncCallVoid) {
        outputFile << "\t" << "call void @" << this->funcCalled->getIdentifier() << "(";
        for (int i = 0; i < this->funcParams.size(); i++) {
            if( this->funcParams[i]->isPtr()) {
                outputFile << "i32* " << this->funcParams[i]->getOutputFormat();
            }
            else {
                outputFile << "i32 " << this->funcParams[i]->getOutputFormat();
            }
            if (i != this->funcParams.size() - 1) {
                outputFile << ", ";
            }
        }
        outputFile << ")" << std::endl;
    }
    //DeclareStr
    else if (this->instrType == ICInstrType::DeclareStr) {
        std::string originalStr = this->operator1->getValue();
        //printf("%s, %d\n", originalStr.c_str(), originalStr.size());
        std::string escapedStr = escapeString(originalStr);
        size_t length = originalStr.size();
        
        outputFile << "@.str" << (this->operator1->getIndex() == 0 ? "" : "." + std::to_string(this->operator1->getIndex())) << " = private unnamed_addr constant [" << length + 1 << " x i8] c\"" << escapedStr << "\\00\", align 1" << std::endl;
    }
    //PrintStr, PrintInt
    else if (this->instrType == ICInstrType::PrintStr) {
        size_t length = this->operator1->getValue().size();
        outputFile << "\t" << "call void @putstr(i8* getelementptr inbounds ([" << length + 1 << " x i8], [" << length + 1 << " x i8]* @.str" << (this->operator1->getIndex() == 0 ? "" : "." + std::to_string(this->operator1->getIndex())) << ", i64 0, i64 0))" << std::endl;
    }
    else if (this->instrType == ICInstrType::PrintInt) {
        outputFile << "\t" << "call void @putint(i32 "  << this->operator1->getOutputFormat() << ")" << std::endl;
    }    
    //GlobalArrayDefine, ArrayDefine
    else if (this->instrType == ICInstrType::GlobalArrayDefine) {
        outputFile << this->operator1->getOutputFormat() << " = dso_local global [" << this->operator1->getLength() << " x i32]";
        if (this->initVals.empty()) {
            outputFile << " zeroinitializer" << std::endl;
        }
        else {
            outputFile << " [";
            for (int i = 0; i < this->operator1->getLength(); i++) {
                if (i < this->initVals.size()) {
                    outputFile << "i32 " << this->initVals[i]->getOutputFormat();
                }
                else {
                    outputFile << "i32 0";
                }
                if (i != this->operator1->getLength() - 1) {
                    outputFile << ", ";
                }
            }
            outputFile << "]" << std::endl;
        }
    }
    else if (this->instrType == ICInstrType::ArrayDefine) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = alloca [" << this->operator1->getLength() << " x i32]" << std::endl;
    }
    else if (this->instrType == ICInstrType::StoreArray){
        outputFile << std::endl;
    }
    //ArrayGet
    else if (this->instrType == ICInstrType::ArrayGet) {
        if (this->operator2->getLength() == 0) {
            outputFile << "\t" << this->operator1->getOutputFormat() << " = getelementptr inbounds i32, i32* " << this->operator2->getOutputFormat() << " , i32 " << this->operator3->getOutputFormat() << std::endl;
        }
        else {
            outputFile << "\t" << this->operator1->getOutputFormat() << " = getelementptr inbounds [" << this->operator2->getLength() << " x i32], [" << this->operator2->getLength() << " x i32]* " << this->operator2->getOutputFormat() << ", i32 0, i32 " << this->operator3->getOutputFormat() << std::endl;
        }
    }
    //DeclareBasicBlock
    else if (this->instrType == ICInstrType::DeclareBasicBlock) {
        outputFile << this->operator1->getIndex() << ":" << std::endl;
    }
    //CmpNe
    else if (this->instrType == ICInstrType::CmpNe) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = icmp ne i32 " << this->operator2->getOutputFormat() << ", " << this->operator3->getOutputFormat() << std::endl;
    }
    //CmpEq
    else if (this->instrType == ICInstrType::CmpEq) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = icmp eq i32 " << this->operator2->getOutputFormat() << ", " << this->operator3->getOutputFormat() << std::endl;
    }
    //CmpSlt, CmpSle, CmpSgt, CmpSge
    else if (this->instrType == ICInstrType::CmpSlt) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = icmp slt i32 " << this->operator2->getOutputFormat() << ", " << this->operator3->getOutputFormat() << std::endl;
    }
    else if (this->instrType == ICInstrType::CmpSle) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = icmp sle i32 " << this->operator2->getOutputFormat() << ", " << this->operator3->getOutputFormat() << std::endl;
    }
    else if (this->instrType == ICInstrType::CmpSgt) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = icmp sgt i32 " << this->operator2->getOutputFormat() << ", " << this->operator3->getOutputFormat() << std::endl;
    }
    else if (this->instrType == ICInstrType::CmpSge) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = icmp sge i32 " << this->operator2->getOutputFormat() << ", " << this->operator3->getOutputFormat() << std::endl;
    }
    //Br
    else if (this->instrType == ICInstrType::Br) {
        if (this->operator2 == nullptr && this->operator3 == nullptr) {
            outputFile << "\t" << "br label " << this->operator1->getOutputFormat() << std::endl;
        }
        else {       
            outputFile << "\t" << "br i1 " << this->operator1->getOutputFormat() << ", label " << this->operator2->getOutputFormat() << ", label " << this->operator3->getOutputFormat() << std::endl;
        }
    }
    //Zext
    else if (this->instrType == ICInstrType::Zext) {
        outputFile << "\t" << this->operator1->getOutputFormat() << " = zext i1 " << this->operator2->getOutputFormat() << " to i32" << std::endl;
    }
}

ICInstrType ICInstr::getInstrType() const {
    return this->instrType;
}

void ICInstr::setIndex() {
    if (this->instrType == ICInstrType::Br) return;
    if (this->operator1 != nullptr) {
        this->operator1->setIndex();
    }
    if (this->operator2 != nullptr) {
        this->operator2->setIndex();
    }
    if (this->operator3 != nullptr) {
        this->operator3->setIndex();
    }
    for (int i = 0; i < this->funcParams.size(); i++) {
        this->funcParams[i]->setIndex();
    }
    if (this->funcCalled != nullptr) {
        this->funcCalled->setIndex();
    }    
}

static std::string currFunc = "";

ICInstr* ICInstr::translateMips(std::ofstream& outputFile) const {
    outputFile << "#";
    this->output(outputFile);
    if (this->instrType == ICInstrType::MainFuncStart) {
        outputFile << "main:" << std::endl;
        this->funcCalled->resetMipsIndex(1);
        currFunc = "main";
    }
    else if (this->instrType == ICInstrType::MainFuncEnd) {
        
    }
    else if (this->instrType == ICInstrType::FuncReturnWithValue) {
        if (this->operator1->getICItemType() == ICItemType::Number) {
            outputFile << "\t" << "li $v0 " << this->operator1->getValue() << std::endl;
            outputFile << "\t" << "jr $ra" << std::endl;
        }
        else {
            outputFile << "\tlw $v0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
            outputFile << "\t" << "jr $ra" << std::endl;
        }
    }
    else if (this->instrType == ICInstrType::FuncReturnWithoutValue) {
        outputFile << "\t" << "jr $ra" << std::endl;
    }
    else if (this->instrType == ICInstrType::GlobalVarDefine) {
        outputFile << "\t" << this->operator1->getIdentifier() << ": .word " << this->operator2->getValue() << std::endl;
    }
    else if (this->instrType == ICInstrType::VarDefine) {
        int pos = this->operator1->getMipsIndex();
        outputFile << "\t" << "addi $k0 $sp -" <<  (pos - 1) * 4 << std::endl;
        outputFile << "\t" << "sw $k0 -" << pos * 4 << "($sp)" << std::endl;
    }
    //Load, Store
    else if (this->instrType == ICInstrType::Load) {
        if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\tlw $k0 0($k0)" << std::endl;
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    else if (this->instrType == ICInstrType::Store) { 
        if (this->operator2->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k0 " << this->operator2->getValue() << std::endl;
        }
        else if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        if (this->operator1->isGlobalVar()) {
            outputFile << "\tla $k1 " << this->operator1->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k1 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\tsw $k0 0($k1)" << std::endl;
    }
    //Add, Sub
    else if (this->instrType == ICInstrType::Add) {
        if (this->operator2->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k0 " << this->operator2->getValue() << std::endl;
        }
        else if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        if (this->operator3->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k1 " << this->operator3->getValue() << std::endl;
        }
        else if (this->operator3->isGlobalVar()) {
            outputFile << "\tla $k1 " << this->operator3->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k1 -" << this->operator3->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\taddu $k0 $k0 $k1" << std::endl;
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    else if (this->instrType == ICInstrType::Sub) {
        if (this->operator2->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k0 " << this->operator2->getValue() << std::endl;
        }
        else if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        if (this->operator3->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k1 " << this->operator3->getValue() << std::endl;
        }
        else if (this->operator3->isGlobalVar()) {
            outputFile << "\tla $k1 " << this->operator3->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k1 -" << this->operator3->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\tsubu $k0 $k0 $k1" << std::endl;
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    //Mul, Div, Mod
    else if (this->instrType == ICInstrType::Mul) {
        if (this->operator2->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k0 " << this->operator2->getValue() << std::endl;
        }
        else if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        if (this->operator3->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k1 " << this->operator3->getValue() << std::endl;
        }
        else if (this->operator3->isGlobalVar()) {
            outputFile << "\tla $k1 " << this->operator3->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k1 -" << this->operator3->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\tmult $k0 $k1" << std::endl;
        outputFile << "\tmflo $k0" << std::endl;
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    else if (this->instrType == ICInstrType::Div) {
        if (this->operator2->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k0 " << this->operator2->getValue() << std::endl;
        }
        else if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        if (this->operator3->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k1 " << this->operator3->getValue() << std::endl;
        }
        else if (this->operator3->isGlobalVar()) {
            outputFile << "\tla $k1 " << this->operator3->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k1 -" << this->operator3->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\tdiv $k0 $k1" << std::endl;
        outputFile << "\tmflo $k0" << std::endl;
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    else if (this->instrType == ICInstrType::Mod) {
        if (this->operator2->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k0 " << this->operator2->getValue() << std::endl;
        }
        else if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        if (this->operator3->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k1 " << this->operator3->getValue() << std::endl;
        }
        else if (this->operator3->isGlobalVar()) {
            outputFile << "\tla $k1 " << this->operator3->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k1 -" << this->operator3->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\tdiv $k0 $k1" << std::endl;
        outputFile << "\tmfhi $k0" << std::endl;
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    //FuncDefineStart, FuncVoidDefineStart, FuncDefineEnd
    else if (this->instrType == ICInstrType::FuncDefineStart || this->instrType == ICInstrType::FuncVoidDefineStart) {
        outputFile << this->funcCalled->getIdentifier() << ":" << std::endl;
        currFunc = this->funcCalled->getIdentifier();
        this->funcCalled->resetMipsIndex(1);
        for (int i = 0; i < this->funcParams.size(); i++) {
            funcParams[i]->setParamMipsIndex();
        }
    }
    else if (this->instrType == ICInstrType::FuncDefineEnd) {

    }
    //FuncCall, FuncCallVoid
    else if (this->instrType == ICInstrType::FuncCall) {
        if (this->funcCalled->getIdentifier() == "getint") {
            outputFile << "\tli $v0 5" << std::endl;
            outputFile << "\tsyscall" << std::endl;
            outputFile << "\tsw $v0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        else {
            int index = this->operator1->getMipsIndex();
            outputFile << "\tsw $sp -" << index * 4 << "($sp)" << std::endl;
            outputFile << "\tsw $ra -" << (index + 1) * 4 << "($sp)" << std::endl;
            for (int i = 0; i < this->funcParams.size(); i++) {
                if (this->funcParams[i]->getICItemType() == ICItemType::Number) {
                    outputFile << "\tli $k0 " << this->funcParams[i]->getValue() << std::endl;
                }
                else if (this->funcParams[i]->isGlobalVar()) {
                    outputFile << "\tla $k0 " << this->funcParams[i]->getIdentifier() << std::endl;
                }
                else {
                    outputFile << "\tlw $k0 -" << this->funcParams[i]->getMipsIndex() * 4 << "($sp)" << std::endl;
                }
                outputFile << "\tsw $k0 -" << (index + 2 + i) * 4 << "($sp)" << std::endl;
            }
            outputFile << "\taddi $sp $sp -" << (index + 1) * 4 << std::endl;
            outputFile << "\tjal " << this->funcCalled->getIdentifier() << std::endl;
            outputFile << "\tlw $ra 0($sp)" << std::endl;            
            outputFile << "\tlw $sp 4($sp)" << std::endl;
            outputFile << "\tsw $v0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
    }
    else if (this->instrType == ICInstrType::FuncCallVoid) {
        int index = this->funcCalled->getCurrMipsIndex();
        outputFile << "\tsw $sp -" << index * 4 << "($sp)" << std::endl;
        outputFile << "\tsw $ra -" << (index + 1) * 4 << "($sp)" << std::endl;
        for (int i = 0; i < this->funcParams.size(); i++) {
            if (this->funcParams[i]->getICItemType() == ICItemType::Number) {
                outputFile << "\tli $k0 " << this->funcParams[i]->getValue() << std::endl;
            }
            else if (this->funcParams[i]->isGlobalVar()) {
                outputFile << "\tla $k0 " << this->funcParams[i]->getIdentifier() << std::endl;
            }
            else {
                outputFile << "\tlw $k0 -" << this->funcParams[i]->getMipsIndex() * 4 << "($sp)" << std::endl;
            }
            outputFile << "\tsw $k0 -" << (index + 2 + i) * 4 << "($sp)" << std::endl;
        }
        outputFile << "\taddi $sp $sp -" << (index + 1) * 4 << std::endl;
        outputFile << "\tjal " << this->funcCalled->getIdentifier() << std::endl;
        outputFile << "\tlw $ra 0($sp)" << std::endl;            
        outputFile << "\tlw $sp 4($sp)" << std::endl;
    }
    //DeclareStr
    else if (this->instrType == ICInstrType::DeclareStr) {
        std::string originalStr = this->operator1->getValue();
        std::string escapedStr = escapeStringMips(originalStr);

        outputFile << "\tstr" << (this->operator1->getIndex() == 0 ? "" : std::to_string(this->operator1->getIndex())) << ": .asciiz \"" << escapedStr << "\"" << std::endl;
    }
    //PrintInt, PrintStr
    else if (this->instrType == ICInstrType::PrintInt) {
        if (this->operator1->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $a0 " << this->operator1->getValue() << std::endl;
        }
        else if (this->operator1->isGlobalVar()) {
            outputFile << "\tla $a0 " << this->operator1->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $a0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\tli $v0 1" << std::endl;
        outputFile << "\tsyscall" << std::endl;
    }
    else if (this->instrType == ICInstrType::PrintStr) {
        outputFile << "\tla $a0 str" << (this->operator1->getIndex() == 0 ? "" : std::to_string(this->operator1->getIndex())) << std::endl;
        outputFile << "\tli $v0 4" << std::endl;
        outputFile << "\tsyscall" << std::endl;
    }
    //GlobalArrayDefine, ArrayDefine, StoreArray
    else if (this->instrType == ICInstrType::GlobalArrayDefine) {
        outputFile << "\t" << this->operator1->getIdentifier() << ": .space " << this->operator1->getLength() * 4 << std::endl;
        return new ICInstr(ICInstrType::StoreArray, this->operator1, this->initVals);
    }
    else if (this->instrType == ICInstrType::ArrayDefine) {
        outputFile << "\taddi $k0 $sp -" << (this->operator1->getCurrMipsIndex() + this->operator1->getLength() - 1) * 4 << std::endl;
        this->operator1->resetMipsIndex(this->operator1->getCurrMipsIndex() + this->operator1->getLength());
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    else if (this->instrType == ICInstrType::StoreArray) {
        outputFile << "\tla $t1 " << this->operator1->getIdentifier() << std::endl;
        for (int i = 0; i < this->operator1->getLength(); i++) {
            if (i < this->initVals.size()) {
                outputFile << "\tli $t0 " << this->initVals[i]->getValue() << std::endl;
            }
            else {
                outputFile << "\tli $t0 0" << std::endl;
            }
            outputFile << "\tsw $t0 " << i * 4 << "($t1)" << std::endl;
        }
    }
    //ArrayGet
    else if (this->instrType == ICInstrType::ArrayGet) {
        if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        if (this->operator3->getICItemType() == ICItemType::Number) {
            outputFile << "\taddiu $k1 $k0 " << std::stoi(this->operator3->getValue()) * 4 << std::endl;
        }
        else if (this->operator3->isGlobalVar()) {
            outputFile << "\tla $k1 " << this->operator3->getIdentifier() << std::endl;
            outputFile << "\tsll $k1 $k1 2" << std::endl;
            outputFile << "\taddu $k1 $k0 $k1" << std::endl;
        }
        else {
            outputFile << "\tlw $k1 -" << this->operator3->getMipsIndex() * 4 << "($sp)" << std::endl;
            outputFile << "\tsll $k1 $k1 2" << std::endl;
            outputFile << "\taddu $k1 $k0 $k1" << std::endl;
        }
        outputFile << "\tsw $k1 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    //DeclareBasicBlock
    else if (this->instrType == ICInstrType::DeclareBasicBlock) {
        outputFile << currFunc << "_" << this->operator1->getBlockIndex() << ":" << std::endl;
    }
    //CmpEq
    else if (this->instrType == ICInstrType::CmpEq) {
        if (this->operator2->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k0 " << this->operator2->getValue() << std::endl;
        }
        else if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        if (this->operator3->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k1 " << this->operator3->getValue() << std::endl;
        }
        else if (this->operator3->isGlobalVar()) {
            outputFile << "\tla $k1 " << this->operator3->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k1 -" << this->operator3->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\tseq $k0 $k0 $k1" << std::endl;
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    //CmpNe
    else if (this->instrType == ICInstrType::CmpNe) {
        if (this->operator2->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k0 " << this->operator2->getValue() << std::endl;
        }
        else if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        if (this->operator3->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k1 " << this->operator3->getValue() << std::endl;
        }
        else if (this->operator3->isGlobalVar()) {
            outputFile << "\tla $k1 " << this->operator3->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k1 -" << this->operator3->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\tsne $k0 $k0 $k1" << std::endl;
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    //CmpSlt, CmpSle, CmpSgt, CmpSge
    else if (this->instrType == ICInstrType::CmpSlt) {
        if (this->operator2->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k0 " << this->operator2->getValue() << std::endl;
        }
        else if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        if (this->operator3->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k1 " << this->operator3->getValue() << std::endl;
        }
        else if (this->operator3->isGlobalVar()) {
            outputFile << "\tla $k1 " << this->operator3->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k1 -" << this->operator3->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\tslt $k0 $k0 $k1" << std::endl;
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    else if (this->instrType == ICInstrType::CmpSle) {
        if (this->operator2->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k0 " << this->operator2->getValue() << std::endl;
        }
        else if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        if (this->operator3->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k1 " << this->operator3->getValue() << std::endl;
        }
        else if (this->operator3->isGlobalVar()) {
            outputFile << "\tla $k1 " << this->operator3->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k1 -" << this->operator3->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\tsle $k0 $k0 $k1" << std::endl;
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    //CmpSgt
    else if (this->instrType == ICInstrType::CmpSgt) {
        if (this->operator2->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k0 " << this->operator2->getValue() << std::endl;
        }
        else if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        if (this->operator3->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k1 " << this->operator3->getValue() << std::endl;
        }
        else if (this->operator3->isGlobalVar()) {
            outputFile << "\tla $k1 " << this->operator3->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k1 -" << this->operator3->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\tsgt $k0 $k0 $k1" << std::endl;
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    //CmpSge
    else if (this->instrType == ICInstrType::CmpSge) {
        if (this->operator2->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k0 " << this->operator2->getValue() << std::endl;
        }
        else if (this->operator2->isGlobalVar()) {
            outputFile << "\tla $k0 " << this->operator2->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        if (this->operator3->getICItemType() == ICItemType::Number) {
            outputFile << "\tli $k1 " << this->operator3->getValue() << std::endl;
        }
        else if (this->operator3->isGlobalVar()) {
            outputFile << "\tla $k1 " << this->operator3->getIdentifier() << std::endl;
        }
        else {
            outputFile << "\tlw $k1 -" << this->operator3->getMipsIndex() * 4 << "($sp)" << std::endl;
        }
        outputFile << "\tsge $k0 $k0 $k1" << std::endl;
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }
    //Br
    else if (this->instrType == ICInstrType::Br) {
        if (this->operator2 == nullptr && this->operator3 == nullptr) {
            outputFile << "\t" << "j " << currFunc << "_" << this->operator1->getBlockIndex() << std::endl;
        }
        else {       
            outputFile << "\tlw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
            outputFile << "\tbne $k0 $zero " << currFunc << "_" << this->operator2->getBlockIndex() << std::endl;
            outputFile << "\t" << "j " << currFunc << "_" << this->operator3->getBlockIndex() << std::endl;
        }
    }
    //Zext
    else if (this->instrType == ICInstrType::Zext) {
        outputFile << "\tlw $k0 -" << this->operator2->getMipsIndex() * 4 << "($sp)" << std::endl;
        outputFile << "\tsw $k0 -" << this->operator1->getMipsIndex() * 4 << "($sp)" << std::endl;
    }

    outputFile << std::endl;
    return nullptr;
}
