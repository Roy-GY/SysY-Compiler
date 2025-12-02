//
// Created by 14265 on 25-10-11.
//

#ifndef NODE_H
#define NODE_H

#include <vector>

#include "GrammarItem.h"
#include "../Lexer/Token.h"

class Node {

private:
    std::vector<Node*> children;
    Node* parent;
    bool isLeaf;
    GrammarItemType grammarItemType;
    TokenType tokenType;
    std::string tokenValue;
    int lineNumber;

public:
    Node(GrammarItemType grammarItemType);

    Node(TokenType tokenType, const std::string& tokenValue, int lineNumber);

    void addChild(Node* child);

    void setParent(Node* parent);

    void dfs(std::vector<std::pair<std::string, std::string>> & vector);

    std::vector<Node*>& getChildren();

    GrammarItemType getGrammarItemType();

    std::string getName();

    TokenType getTokenType();

    int getLineNumber();

    bool isLeafNode();

};



#endif //NODE_H
