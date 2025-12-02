//
// Created by 14265 on 25-10-11.
//

#include "Node.h"
#include "GrammarItem.h"
#include "../Lexer/Token.h"

Node::Node(GrammarItemType grammarItemType): tokenValue("") {
    this->grammarItemType = grammarItemType;
    this->isLeaf = false;
}

Node::Node(TokenType tokenType, const std::string& tokenValue, const int lineNumber): tokenValue(tokenValue) {
    this->tokenType = tokenType;
    this->isLeaf = true;
    this->lineNumber = lineNumber;
}

void Node::addChild(Node* child) {
    this->children.push_back(child);
}

void Node::setParent(Node* parent) {
    this->parent = parent;
}

void Node::dfs(std::vector<std::pair<std::string, std::string>> & vector) {
    if (this->isLeaf) {
        vector.emplace_back(token2Output.find(this->tokenType)->second, this->tokenValue);
    }
    else {
        for (Node* child : this->children) {
            if (child != nullptr) {
                child->dfs(vector);
            }
        }
        if (this->grammarItemType != GrammarItemType::BlockItem &&
            this->grammarItemType != GrammarItemType::Decl &&
            this->grammarItemType != GrammarItemType::BType) {
            vector.emplace_back(GrammarItemTypeString.find(this->grammarItemType)->second, "");
        }
    }
}

std::vector<Node*>& Node::getChildren() {
    return this->children;
}

GrammarItemType Node::getGrammarItemType() {
    return this->grammarItemType;
}

std::string Node::getName() {
    if (isLeafNode()) {
        return this->tokenValue;
    }
    std::string res;
    for (const auto& i: children) {
        res += i->getName();
    }
    return res;
}

TokenType Node::getTokenType() {
    return this->tokenType;
}

int Node::getLineNumber() {
    return this->lineNumber;
}

bool Node::isLeafNode() {
    return isLeaf;
}
