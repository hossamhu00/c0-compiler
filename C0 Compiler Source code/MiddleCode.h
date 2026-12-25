#ifndef MIDDLECODE_H_INCLUDED
#define MIDDLECODE_H_INCLUDED
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include "global.h"
#include "TableItem.h"
using namespace std;
// Three address code generation uses the symbol table to get needed information

//A middle code instruction
struct midInstr {

    midInstr(){}
    midInstr(OpCode a, TableItem* b, TableItem* c = NULL, TableItem* d = NULL):
    op(a), dst(b), src1(c), src2(d){}

    OpCode op;
    TableItem* dst;
    TableItem* src1;
    TableItem* src2;


};


class MiddleCode {

public:
    //Generate a middle code instruction and adds it to the middle code
    void Generate(OpCode op, TableItem *dst = NULL, TableItem *src1 = NULL, TableItem *src2 = NULL);
    //Stores the middle code instructions
    vector<midInstr> code;
    //Adds the middle code representation md to the end of this middle code representation
    void Concat(MiddleCode* md);

};


string GetOpString(OpCode op);

#endif // MIDDLECODE_H_INCLUDED
