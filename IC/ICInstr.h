//
// Created by 14265 on 25-11-16.
//

#include "ICInstrType.h"
#include "ICItem.h"

#include <vector>

class ICInstr{

private:

    ICInstrType instrType;

    ICItem* operator1, * operator2, * operator3;
    ICItem* funcCalled;
    std::vector<ICItem*> funcParams;
    std::vector<ICItem*> initVals;

    const int opNum;

public:

    ICInstr(ICInstrType instrType);
    ICInstr(ICInstrType instrType, ICItem* op1);
    ICInstr(ICInstrType instrType, ICItem* op1, ICItem* op2);
    ICInstr(ICInstrType instrType, ICItem* op1, ICItem* op2, ICItem* op3);
    ICInstr(ICInstrType instrType, ICItem* op1, ICItem* funcCalled, std::vector<ICItem*> params);
    ICInstr(ICInstrType instrType, ICItem* op1, std::vector<ICItem*> initVals);

    void output(std::ofstream& outputFile) const;

    ICInstrType getInstrType() const;

    void setIndex();

    ICInstr* translateMips(std::ofstream& outputFile) const;
};