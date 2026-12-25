#ifndef PARSER_H_INCLUDED
#define PARSER_H_INCLUDED
#include "Lexer.h"
#include "MiddleCode.h"
#include "SymbolTable.h"
#include "global.h"
//#define DEBUG
class Parser {

private:

    int curIndex;
    Token* curToken;                // current token
    void NextToken();               // Get next Token
    inline void BackToken(int n);   // step Back with n token


    //skip functions
    void SkipUntil(TokenType type);
    void SkipUntil(TokenType type1, TokenType type2);
    bool SkipInlineUntil(TokenType type); // Skip in line, if no skip unit is found, skip to the beginning of the next line and return false

    //setting errors
    void SetError(int errnum){eh.SetError(curToken->lineNum(), errnum, curToken->name());}
    void SetError(int errnum, string name){eh.SetError(curToken->lineNum(), errnum, name);}



    Lexer &lex;                 // Lexical analyzer
    ErrorHandler &eh;           // Error handler
    MiddleCode &mc;             //Middle code generator
    SymbolTable &rootTable;     //The root symbol table

    TableItem *curItem;         //Points to the current symbol table item entry
    TableItem *curFunc;         //Points to the current function
    SymbolTable *curTbl;        //points to the current symbol table (root symbol table or sub symbol table)


    //The next available index for temporary variable
    int tempIndex;
    //Returns a temporary variable of tp as symbol table item type
    TableItem* NewTmpVal(TableItemType tp = TMP);
    //Returns a temporary variable corresponding to a constant integer
    TableItem* NewTmpVal(int constval);
    //Returns a temporary variable corresponding to a constant character
    TableItem* NewTmpVal(char constchar);
    //Returns a temporary variable corresponding to a constant string
    TableItem* NewTmpVal(string conststr);
    //Returns a three address code label as table item
    TableItem* GenLabel();



    //Tries to insert a table item and returns true if success, otherwise it returns false
    bool InsertTable(string name, TableItemType type, int value = 0);

    //Gets a table item from the current Table, if it does not exist it checks the root symbol table
    TableItem* GetItemByName(string name);

    // Returns the next available temporary variable name (t0, t1...) for the three address code
    string GetTempName();



    void Program();

    void ConstantDes();
    void VariableDes();
    void FuncRetDef();
    void FuncNoRetDef();
    void MainFunc();

    void ParameterList(TableItem* funcitem);

    void CompoundStatement();
    void StatementList();
    void Statement();


    void IfStatement();
    void ForStatement();
    void Assignment();
    TableItem* FuncCall();
    void SwitchStatement();
    void ReturnStatement();
    void PrintStatement();
    void ScanfStatement();

    MiddleCode* Condition(TableItem* label, bool isIf = false);  //returns the condition three address code
    void CaseList(TableItem* exp, TableItem* end_label);
    void DefaultStatement();

    TableItem* Expression();
    TableItem* Term();
    TableItem* Factor();

public:

    //Constructor
    Parser(Lexer &lex, ErrorHandler &eh, MiddleCode &mc, SymbolTable &rt);

    //Deconstructor
    ~Parser();

    // start parsing
    void StartParsing();

    // Save all tokens
    vector<Token*> tokens;

    //stores temporary variables
    vector<TableItem*> TempTable;

    //Constant integer set to zero (Same as the zero register in MIPS to do comparison)
    TableItem* constZero;
};

#endif // PARSER_H_INCLUDED
