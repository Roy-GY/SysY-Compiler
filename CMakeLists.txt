cmake_minimum_required(VERSION 3.10)
project(Compiler)

set(CMAKE_CXX_STANDARD 17)

add_executable(Compiler
        main.cpp
        Lexer/Lexer.cpp
        Lexer/Lexer.h
        Lexer/Token.cpp
        Lexer/Token.h
        Parser/Parser.cpp
        Parser/Parser.h
        Parser/Node.cpp
        Parser/Node.h
        Parser/GrammarItem.h
        SemanticAnalyzer/SymbolTable.cpp
        SemanticAnalyzer/SymbolTable.h
        SemanticAnalyzer/Type.h
        SemanticAnalyzer/Type.cpp
        SemanticAnalyzer/SemanticAnalyzer.cpp
        SemanticAnalyzer/SemanticAnalyzer.h
        IC/ICItem.cpp
        IC/ICItem.h
        IC/ICInstr.cpp
        IC/ICInstr.h
        IC/ICInstrType.h
)