#ifndef MIPSTRANSLATOR_H_INCLUDED
#define MIPSTRANSLATOR_H_INCLUDED
#include "MiddleCode.h"
#include "SymbolTable.h"
#include <queue>


struct RegRecord {
    Reg rg;
    bool isGlobal;
    int offsetByGp;
    int offsetByFp;
    int stackSize;
    vector<Reg> funcUsed;

    RegRecord(Reg _rg = NONE, bool ig = false, int og = 0, int of = 0, int ss = 0):
    rg(_rg), isGlobal(ig), offsetByGp(og), offsetByFp(of), stackSize(ss){}
};


class MIPSTranslator {

private:

    MiddleCode &mc;
    SymbolTable &tbl;
    vector<TableItem*> &tmptbl;
    TableItem* constZero;

    vector<TableItem*> ConstStrs;
    map<TableItem*, RegRecord*> RegMap;

    void Initialize();

    inline bool IsFunc(TableItem* t);           //Check if the table item is a function
    inline bool IsArray(TableItem* t);          //Check if the table item is an array
    inline bool IsVar(TableItem* t);            //Check if the table item is a variable
    inline bool IsConst(TableItem* t);          //Check if the table item is a constant

    string GetRegName(Reg rg);                  //Get the register name - MIPS conventional name
    string itos(int n);                         //Convert integer to string
    string address(TableItem *t);               //Finds the GP or FP offset of a table item

    TableItem* TempRegs[10];
    Reg TempAlloc(TableItem* t);
    queue<int> usedRegs;
    void TempRefresh(bool tostore = true);
    void Refresh(Reg rg);

public:
    //Constructor
    MIPSTranslator(MiddleCode &_mc, SymbolTable &_tbl, vector<TableItem*> &_tmptbl, TableItem* Zero);
    //Scan MiddleCode to generate MIPS code
    void translate();
    //Stores the MIPS instructions
    vector<string> codes;
};

#endif // MIPSTRANSLATOR_H_INCLUDED



