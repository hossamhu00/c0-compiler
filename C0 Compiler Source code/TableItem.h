#ifndef TABLEITEM_H_INCLUDED
#define TABLEITEM_H_INCLUDED
#include <string>
#include <vector>
#include <iostream>
#include "global.h"
#include "SymbolTable.h"
using namespace std;

class SymbolTable;

class TableItem {


private:
    //String name of the table item
    string _name;
    //Table item type
    TableItemType _type;
    //Table item numerical value
    int _value;
    //stores the array size
    int _arrayLen;
    // array content(Characters are stored as ASCII values)
    int *_array;
    //A function will have a dedicated sub symbol table
    SymbolTable *_funcField;
    int _paramCount;




public:
    TableItem(string name, TableItemType type, int value = 0);


    string name();
    TableItemType type();
    int value();
    int paramCount();
    SymbolTable* funcField();
    int length();
    int *array();

    void SetValue(int value);
    void SetParamCount(int cot);
    void SetLength(int len);
    void SetField(SymbolTable *f);

    //Store how many times the table item was used in the middle code
    int useCount;

    //Stores the parameters names of a function entry item
    vector<string> paraName; //For string constants, the first position of the container is stored

};


#endif // TABLEITEM_H_INCLUDED
