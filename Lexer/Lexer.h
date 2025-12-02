//
// Created by 14265 on 25-9-25.
//

#ifndef LEXER_H
#define LEXER_H

#include <fstream>
#include <vector>

#include "Token.h"


class Lexer {

private:
    std::ifstream& input;
    std::ofstream& output2;
    std::vector<Token*> tokens;
    std::vector<char> wrongReason;
    std::vector<int> wrongLine;
    bool multiLineAnnotation = false;

public:
    Lexer(std::ifstream& input, std::ofstream& output2);

    void processInput();

    void processLine(const std::string& line, int lineNumber);

    std::vector<Token *>& getTokens();

    bool detectError();

    std::vector<char>& getWrongReason();

    std::vector<int>& getWrongLine();

};



#endif //LEXER_H
