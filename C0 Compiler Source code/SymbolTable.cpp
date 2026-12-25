#include "SymbolTable.h"

SymbolTable::SymbolTable(): returnsth(0), returnnth(0){}

SymbolTable::~SymbolTable()
{
    for(map<string, TableItem*>::iterator p = table.begin(); p!=table.end(); p++)
    {
        if(p->second->funcField())
            delete p->second->funcField();
        delete p->second;
    }
}



//Tries to inserts a table item <name, type, value> to the symbol table
// If the item name is there already it returns NULL otherwise it returns a reference to the table item
TableItem* SymbolTable::Insert(string name, TableItemType type, int value)
{
    //map find() returns an iterator to the element, if an element with specified key is found, or map::end otherwise.
    if(table.find(name) != table.end())
        return NULL;
    TableItem* newItem = new TableItem(name, type, value);
    //add the table item to the map (to the symbol table)
    table[name] = newItem;
    return newItem;
}


//Tries to find a table item in the symbol table
//Returns a pointer to the table item if found, if not found it returns NULL
TableItem* SymbolTable::GetItem(string name)
{
    map<string, TableItem*>::iterator it = table.find(name);
    return it == table.end() ? NULL : it->second;  //it->second gives the value related to the key in the map when found
}

