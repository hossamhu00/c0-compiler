#include <iostream>
#include <string>
#include <fstream>
#include <cctype>
#include <cstdlib>
#include "Token.h"
#include "Lexer.h"
#include "ErrorHandler.h"
using namespace std;



Lexer::Lexer(string fileName, ErrorHandler &_errorHandler): errorHandler(_errorHandler)
{
    curIndex = -1;
    lineNum = 0;
    file.open(fileName.c_str(), ios::in);
    fileEmpty = !NewLine();
    NewChar();
    MapInit();
}


bool Lexer::NewLine()
{
    // return false means EOF
    if(file.eof())
        return false;
    do { //Get a newline and lineNum++
        getline(file, buffer);
        lineNum++;
    } while(buffer.empty()&&!file.eof());
    buffer.append(1, '\n');
    return true;
}



void Lexer::NewChar()
{
    //'\0' means EOF
    if(file.eof())
    {
        curChar = '\0';
    }
    else if(curIndex == -1 || curIndex < int(buffer.size()-1))
    {//get a new character to curChar and set curIndex
        curIndex++;
        curChar = buffer[curIndex];
    }
    else
    {
        if(!NewLine())
        {
            curChar = '\0';
        }
        else
        {
            curIndex = 0;
            curChar = buffer[curIndex];
        }
    }
}


void Lexer::Skip()
{
    while(!(isspace(curChar) || curChar == ';' || curChar == '\0' ||
            curChar == '}' || curChar == ']' || curChar == ')'))
    {
        NewChar();
    }
}


//Get Token
Token Lexer::GetToken()
{
    // skip space ch, if end, return END
    while(isspace(curChar))
    {
        NewChar();
    }

    if(curChar == '\0')
    {
        return Token(END,lineNum, "EOF");
    }
    string token(1, curChar);

    //Identifiers
    if(isalpha(curChar) || curChar == '_')
    {
        while(true)
        {
            NewChar();
            if(isalnum(curChar) || curChar == '_')
            {
                token.append(1, curChar);
            }
            else
            {
                break;
            }
        }
        // got smth like [sum]
        map<string, TokenType>::iterator it = symTypeMap.find(token);
        if(it == symTypeMap.end())
        {
            return Token(IDENT, lineNum, token);
        }
        else
        {
            return Token(it->second, lineNum, token);
        }
    }
    // Number: 0--9
    else if(isdigit(curChar))
    {
        while(true)
        {
            NewChar();
            if(isdigit(curChar))
            {
                token.append(1, curChar);
            }
            else
            {
                break;
            }
        }
        //  [0, 012, 235, 124]
        int val = atoi(token.c_str());
        if(token.size() != 1 && token[0] == '0')
        {
            errorHandler.SetError(lineNum, 1, token); // NO.1: num like 012
            return Token(ERR, lineNum, token, val);
        }
        else
        {
            return Token(NUM, lineNum, token, val);
        }
    }
        // Character: 'a', '2'
        // <character> :: = '<addition operator>' | '<multiplication operator>' | '<letter>' | '<number>'
        // <number> :: = 0 | <non-zero number>
        // <letter> :: = _ | a | ... | z | A | ... | Z
    else if(curChar == '\'')
    {
        NewChar();
        if(curChar == '+' || curChar == '-' || curChar == '*' ||
            curChar == '/' || curChar == '_' || isalnum(curChar))
        {
            token.append(1, curChar);
            NewChar();
            if(curChar == '\'')
            {   // we got sth like 'a'
                token.append(1, curChar);
                NewChar();
                //Here using int() to get the ASCII value of the character
                return Token(constch, lineNum, token, int(token[1]));
            }
        }
        // got error here;
        errorHandler.SetError(lineNum, 2, token);
        Skip();
        return Token(ERR, lineNum, token);
    }

    //<string> :: = "{ASCII characters of 32,33,35-126 in decimal encoding}"
    else if(curChar == '\"')
    {
        bool gotInvalidCh = false;
        while(true)
        {
            NewChar();
            token.append(1, curChar);
            if(!(curChar != '\"' && curChar != '\n' && curChar != '\0'))
                break;
            if(!(curChar == 32 || curChar == 33 || (curChar >= 35 && curChar <= 126)))
            {
                gotInvalidCh = true;

            }
        }
        // token here maybe "hamza", "hamza\n, "hamza, "hamza<backspace>"
        if(curChar == '\n' || curChar == '\0')
        {
            errorHandler.SetError(lineNum, 4, token);
            Skip();
            return Token(ERR, lineNum);
        }
        else if(gotInvalidCh)
        {
            errorHandler.SetError(lineNum, 3, token);
            Skip();
            return Token(ERR, lineNum);
        }
        else
        {
            NewChar();
            return Token(conststr, lineNum, token);
        }
    }
    // ==, !=, >=, <=, =, >, <
    else if(curChar == '=')
    {
        NewChar();
        if(curChar == '=')
        {
            token.append(1, curChar);
            NewChar();
            return Token(EQ, lineNum, token);
        }
        else
        {
            return Token(GIVEN, lineNum, token);
        }
    }
    else if(curChar == '!')
    {
        NewChar();
        if(curChar == '=')
        {
            token.append(1, curChar);
            NewChar();
            return Token(NEQ, lineNum, token);
        }
        else{
            errorHandler.SetError(lineNum, 5, token);
            Skip();
            return Token(ERR, lineNum);
        }
    }
    else if(curChar == '<')
    {
        NewChar();
        if(curChar == '=')
        {
            token.append(1, curChar);
            NewChar();
            return Token(LEQ, lineNum, token);
        }
        else
        {
            return Token(LES, lineNum, token);
        }
    }
    else if(curChar == '>')
    {
        NewChar();
        if(curChar == '=')
        {
            token.append(1, curChar);
            NewChar();
            return Token(GEQ, lineNum, token);
        }
        else
        {
            return Token(GRT, lineNum, token);
        }
    }
    // +-*/()[]{},:;
    else
    {
        map<string, TokenType>::iterator it = symTypeMap.find(token);
        if(it != symTypeMap.end())
        {
            NewChar();
            return Token(it->second, lineNum, token);
        }
        else
        {
            errorHandler.SetError(lineNum, 6, token);
            Skip();
            return Token(ERR, lineNum);
        }
    }
}


void Lexer::MapInit()
{
    symTypeMap["+"] = PLUS;
    symTypeMap["-"] = MINUS;
    symTypeMap["*"] = TIMES;
    symTypeMap["/"] = DIVIDE;

    symTypeMap["=="] = EQ;
    symTypeMap["<="] = LEQ;
    symTypeMap[">="] = GEQ;
    symTypeMap[">"] = GRT;
    symTypeMap["<"] = LES;
    symTypeMap["!="] = NEQ;

    symTypeMap["("] = Lpar;
    symTypeMap[")"] = Rpar;
    symTypeMap["["] = Lspar;
    symTypeMap["]"] = Rspar;
    symTypeMap["{"] = Lbrac;
    symTypeMap["}"] = Rbrac;

    symTypeMap[","] = COMMA;
    symTypeMap[";"] = SEMICOLON;
    symTypeMap[":"] = COLON;
    symTypeMap["="] = GIVEN;

    symTypeMap["const"] = symconst;
    symTypeMap["int"] = symint;
    symTypeMap["char"] = symchar;
    symTypeMap["void"] = symvoid;
    symTypeMap["main"] = symmain;
    symTypeMap["if"] = symif;
    symTypeMap["else"] = symelse;
    symTypeMap["for"] = symfor;
    symTypeMap["switch"] = symswitch;
    symTypeMap["case"] = symcase;
    symTypeMap["default"] = symdefault;
    symTypeMap["printf"] = symprintf;
    symTypeMap["scanf"] = symscanf;
    symTypeMap["return"] = symreturn;
}






