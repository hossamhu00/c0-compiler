#ifndef LEXER_H_INCLUDED
#define LEXER_H_INCLUDED
#include <iostream>
#include <string>
#include <fstream>
#include <map>
#include "Token.h"
#include "ErrorHandler.h"

class Lexer{

private:

    map<string, TokenType> symTypeMap;
// Initialize the map
    void MapInit();
// Read one line
    string buffer;
// record line number
    int lineNum;
// record the current character
    char curChar;
// Record the position of the current character
    int curIndex;
// source file stream
    fstream file;
    bool fileEmpty;
// Get the next line
    bool NewLine();
// Get the next character
    void NewChar();
// Skip until a null character is encountered
    void Skip();
// Reference to error handler
    ErrorHandler &errorHandler;

public:
//Get token
    Token GetToken();
//constructor
    Lexer(string fileName, ErrorHandler &_errorHandler);

};

#endif // LEXER_H_INCLUDED
