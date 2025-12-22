#include "Lexer/Lexer.h"
#include "Parser/Parser.h"
#include "SemanticAnalyzer/SemanticAnalyzer.h"

#include <climits>

int main() {
    std::ifstream input("testfile.txt");
    if (!input.is_open())
        throw std::runtime_error("ERROR IN OPENING FILE 'testfile.txt'!");
    std::ofstream output1("llvm_ir.txt");
    std::ofstream output2("error.txt");
    std::ofstream output3("mips.txt");
    Lexer lexer(input, output2);
    lexer.processInput();

    Parser parser(lexer, output1, output2);
    parser.parse();

    SemanticAnalyzer semantic_analyzer(parser, output1, output2, output3);
    semantic_analyzer.checkCompUnit();

    //ERROR
    if (lexer.detectError() || parser.detectError() || semantic_analyzer.detectError()) {
        std::vector<char> wrongReason1, wrongReason2, wrongReason3;
        std::vector<int> wrongLine1, wrongLine2, wrongLine3;
        wrongLine1 = lexer.getWrongLine();
        wrongLine2 = parser.getWrongLine();
        wrongLine3 = semantic_analyzer.getWrongLine();
        wrongReason1 = lexer.getWrongReason();
        wrongReason2 = parser.getWrongReason();
        wrongReason3 = semantic_analyzer.getWrongReason();
        int i = 0, j = 0, k = 0;
        while (i < wrongLine1.size() || j < wrongLine2.size() || k < wrongLine3.size()) {
            int minLine = INT_MAX;
            int source = -1; // 记录最小值来自哪个数组: 1,2,3

            // 找出当前三个指针中的最小行号
            if (i < wrongLine1.size() && wrongLine1[i] < minLine) {
                minLine = wrongLine1[i];
                source = 1;
            }
            if (j < wrongLine2.size() && wrongLine2[j] < minLine) {
                minLine = wrongLine2[j];
                source = 2;
            }
            if (k < wrongLine3.size() && wrongLine3[k] < minLine) {
                minLine = wrongLine3[k];
                source = 3;
            }

            // 根据来源输出对应的错误信息
            switch (source) {
                case 1:
                    output2 << wrongLine1[i] << " " << wrongReason1[i] << std::endl;
                i++;
                break;
                case 2:
                    output2 << wrongLine2[j] << " " << wrongReason2[j] << std::endl;
                j++;
                break;
                case 3:
                    output2 << wrongLine3[k] << " " << wrongReason3[k] << std::endl;
                k++;
                break;
                default: ;
            }
        }
    }
    //NORMAL
    else {
        //semantic_analyzer.output();
        semantic_analyzer.outputIC();
        semantic_analyzer.outputMips();
    }

    return 0;
}
