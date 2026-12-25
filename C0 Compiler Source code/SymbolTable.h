#ifndef SYMBOLTABLE_H_INCLUDED
#define SYMBOLTABLE_H_INCLUDED
#include <iostream>
#include <map>
#include <string>
#include "global.h"
#include "TableItem.h"
using namespace std;

class TableItem;

class SymbolTable {

private:
    int returnsth;
    int returnnth;


public:

    //constructor
    SymbolTable();
    //deconstructor
    ~SymbolTable();

    //Inserts a table item to the symbol table
    TableItem* Insert(string name, TableItemType type, int value);

    //Finds a table item in the symbol table
    TableItem* GetItem(string name);

    //stores the temporary variables needed in the three address code
    vector<TableItem*> temp;

    //The symbol table is implemented using a map data structure
    map<string, TableItem*> table;

    void HasReturnedSth(){returnsth++;} // got: return sth;
    void HasReturnedNth(){returnnth++;} // got: return;

    bool funcWithRetValid(){return returnsth && !returnnth;}
    bool funcWithoutRetValid(){return !returnsth;}

};

#endif // SYMBOLTABLE_H_INCLUDED
