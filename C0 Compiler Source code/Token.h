#ifndef SYMBOL_H_INCLUDED
#define SYMBOL_H_INCLUDED
#include <iostream>
#include <string>
#include "global.h"
using namespace std;


string GetTypeName(TokenType t);

class Token{

private:
    TokenType _type;  // Token types
    string _name;   //Token name
    int _numVal;    //numerical value of token
    int _lineNum;   //line number where the token exists


public:
    Token(TokenType type, int lineNum = -1, string name = "", int numVal = -1);
    Token();
    TokenType type();     //get token type
    string name();      //get token name
    int numVal();       //get numerical value if exists
    int lineNum();      //get line number of token

};

#endif // SYMBOL_H_INCLUDED
