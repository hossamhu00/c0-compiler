//#define DEBUG

#include <vector>
#include <cstdlib>
#include "Token.h"
#include "Parser.h"
using namespace std;

Parser::Parser(Lexer &_lex, ErrorHandler &_eh, MiddleCode &_mc, SymbolTable &_rt):
    lex(_lex), eh(_eh), mc(_mc), rootTable(_rt), curItem(NULL), curTbl(NULL), tempIndex(-1), curIndex(0)
{
    constZero = new TableItem("constZero", CONST_INT, 0);
}




Parser::~Parser()
{
    for(vector<TableItem*>::iterator p = TempTable.begin(); p != TempTable.end(); p++)
        delete *p;
    for(vector<Token*>::iterator p = tokens.begin(); p !=tokens.end(); p++)
        delete *p;
    delete constZero;
}

void Parser::NextToken()
{
    if( curToken->type() == END){return;}

    if(tokens.empty() || curIndex == tokens.size()-1)
    {
        Token* tmp = new Token(lex.GetToken());
        tokens.push_back(tmp);
        if(tokens.size() == 1)
        {
            curIndex = 0;
        }
        else
        {
            curIndex++;
        }
    }
    else
    {
        curIndex++;
    }
    curToken = tokens[curIndex];
    //cout<<curToken->name()<<endl;
}

void Parser::BackToken(int n)
{
    curIndex = curIndex - n;
    curToken = tokens[curIndex];
}

void Parser::SkipUntil(TokenType tp)
{
    while(curToken->type() != tp && curToken->type() != END)
    {
        NextToken();
    }
    NextToken();
}

void Parser::SkipUntil(TokenType tp1, TokenType tp2)
{
    while(curToken->type() != tp1 && curToken->type() != tp2 && curToken->type() != END)
    {
        NextToken();
    }
    NextToken();
}

bool Parser::SkipInlineUntil(TokenType tp)
{
    while(curToken->type() != tp && curToken->type() != END )
    {
        int pr = curToken->lineNum();
        NextToken();
        if(curToken->lineNum() != pr)
        {
            return false;
        }
    }
    NextToken();
    return true;
}

void Parser::StartParsing()
{
    #ifdef DEBUG
        cout<<"Start Parsing!"<<endl;
    #endif
    curTbl = &rootTable;
    NextToken();
    //cout<<curToken->name()<<endl;
    Program();
    return;
}

//tries to insert a table item and returns true if success, otherwise it returns false
bool Parser::InsertTable(string name, TableItemType type, int value)
{
    curItem = curTbl->Insert(name, type, value);
    if(!curItem)
        return false;
    else
    {
         // if it is a function make a sub symbol table and set curTbl to this new symbol table
        if(type == INT_FUNC || type == CHAR_FUNC || type == VOID_FUNC)
        {
            SymbolTable *t = new SymbolTable();
            curItem->SetField(t);
            curTbl = t;
        }
        return true;
    }
}







//---------------------------------------------------------Grammar implementation----------------------------------------------------


//<Program>::= ［<ConstantDes>］［<VariableDes>］{<FuncRetDef>|<FuncNoRetDef>}<MainFunc>
void Parser::Program()
{

    #ifdef DEBUG
    cout<<"<Program>"<<endl;
    #endif // DEBUG


    if(curToken->type() == symconst)
    {
        ConstantDes();
    }

    if(curToken->type() == symint || curToken->type() == symchar)
    {
        NextToken(); NextToken(); //read two tokens
        if(curToken->type() != Lpar)
        {
            BackToken(2);
            VariableDes();
        }
        else
        {
            BackToken(2);
        }
    }

    //Declare error if there is no function definition (including main function)
    while(!(curToken->type() == symint || curToken->type() == symchar || curToken->type() == symvoid))
    {
        SetError(7);
        SkipUntil(SEMICOLON, Rbrac); // skip to ; or }
    }

    // Here token may be int, char, void function.Read one token in advance to see it is it the main function
    bool mainExists = false;
    while(curToken->type() == symint || curToken->type() == symchar || curToken->type() == symvoid)
    {
        if(curToken->type() == symvoid)
        {
            NextToken();
            if(curToken->type() == symmain)
            {
                BackToken(1);
                MainFunc();
                mainExists = true;
            }
            else
            {
                BackToken(1);
                FuncNoRetDef();
            }
        }
        else
        {
            FuncRetDef();
        }
    }

    if(!mainExists)
    {
        SetError(8);
    }
    else if(curToken->type() != END)
    {
        SetError(9);
    }
    return;
}


//<ConstantDes> ::=  const<ConstantDef>;{ const<ConstantDef>;}
//<ConstantDef> ::=  int<Identifier>＝<Integer> { ,<Identifier>＝<Integer>} | char<Identifier>＝<Char>{ ,<Identifier>＝<Char> }
void Parser::ConstantDes()
{


    #ifdef DEBUG
    cout<<"<ConstantDes>"<<endl;
    #endif // DEBUG

    while(curToken->type() == symconst)
    {
        NextToken();

        if(!(curToken->type() == symint || curToken->type() == symchar))
        {
            SetError(10);
            SkipUntil(SEMICOLON);
            continue;
        }
        // const int statement
        if(curToken->type() == symint)
        {
            cout<<"<ConstantDef>"<<endl;

            NextToken();
            if(curToken->type() != IDENT)
            {
                SetError(11);
                SkipUntil(SEMICOLON);
                continue;
            }
            while(curToken->type() == IDENT)
            {
                string name = curToken->name();   //remember the indentifier
                NextToken();

                if(curToken->type() != GIVEN)
                {
                    SetError(6);
                    SkipUntil(SEMICOLON, COMMA); // skip until , or ;
                    continue;
                }
                NextToken();

                //number format: +1 or -1 or simply 1
                int num; // to record the value of the constant
                if(curToken->type() == NUM)
                {
                    num = curToken->numVal();  //record the numerical value
                }
                else if(curToken->type() == PLUS || curToken->type() == MINUS)
                {

                    bool plus = curToken->type() == PLUS;
                    NextToken();
                    if(curToken->type() != NUM)
                    {
                        SetError(12);
                        SkipUntil(SEMICOLON, COMMA);
                        continue;
                    }

                    //record the numerical value  and consider the sign when a sign exists
                    num = plus ? curToken->numVal() : -curToken->numVal();
                }
                else
                {
                    SetError(12);
                    SkipUntil(SEMICOLON, COMMA);
                    continue;
                }

                //Insert it as table item
                if(!InsertTable(name, CONST_INT, num))
                {
                    SetError(13, name);  //item already exists in the table
                }
                else //Insertion succeeded
                {
                    // generate the corresponding middle code
                    //opcode = STR , dst= curItem (CONST_INT table item)
                    mc.Generate(STR, curItem);
                }
                NextToken();
                if(curToken->type() == COMMA)
                {
                    NextToken();
                    continue;
                }
                else if(curToken->type() == SEMICOLON)
                {
                    NextToken();
                    break;
                }
                else
                {
                    SetError(14);
                    SkipUntil(SEMICOLON);
                    break;
                }
            }
        }
        // const char statement
        else
        {
            cout<<"<ConstantDef>"<<endl;

            NextToken();
            if(curToken->type() != IDENT)
            {
                SetError(11);
                SkipUntil(SEMICOLON);
                continue;
            }
            while(curToken->type() == IDENT)
            {
                string name = curToken->name();   //remember the identifier
                NextToken();
                if(curToken->type() != GIVEN)
                {
                    SetError(6);
                    SkipUntil(SEMICOLON, COMMA); // skip until , or ;
                    continue;
                }
                NextToken();
                if(curToken->type() != constch)
                {
                    SetError(15);
                    SkipUntil(SEMICOLON, COMMA);
                    continue;
                }

                //Insert it as table item
                if(!InsertTable(name, CONST_CHAR, curToken->numVal()))
                {
                    SetError(13, name);
                }
                else

                {
                    // generate the corresponding middle code
                    //opcode = STR , dst= curItem (CONST_INT table item)
                    mc.Generate(STR, curItem);
                }
                NextToken();
                if(curToken->type() == COMMA)
                {
                    NextToken();
                    continue;
                }
                else if(curToken->type() == SEMICOLON)
                {
                    NextToken();
                    break;
                }
                else
                {
                    SetError(14);
                    SkipUntil(SEMICOLON);
                    break;
                }
            }
        }
    }
    return;
}


//<VariableDes>  ::= <VariableDef>;{<VariableDef>;}
//<VariableDef>  ::= <TypeIdentifier>(<Identifier>|<Identifier>‘[’<UnsignedInteger>‘]’){,<Identifier>|<Identifier>‘[’<UnsignedInteger>‘]’ }
void Parser::VariableDes()
{

    #ifdef DEBUG
    cout<<"<VariableDes>"<<endl;
    #endif // DEBUG

    while(curToken->type() == symint || curToken->type() == symchar)
    {
        // Read tokens in advance to Distinguish between function and variable declarations
        NextToken(); NextToken();
        if(curToken->type() == Lpar)
        {
            BackToken(2);
            break;
        }
        BackToken(2);
        TokenType headtype = curToken->type(); // int or char
        NextToken();
        if(curToken->type() != IDENT)
        {
            SetError(11);
            SkipUntil(SEMICOLON);
            continue;
        }
        while(curToken->type() == IDENT)
        {
            //record the identifier
            string name = curToken->name();
            NextToken();
            if(curToken->type() == COMMA)
            {
                //Insert the declaration to the symbol table
                //As there is a comma, it means that the variable was not initialized, so we set the numerical value to 0 for both int and char
                if(!InsertTable(name, headtype==symint ? INT : CHAR, 0))
                {
                    SetError(13);
                }
                //Generate the middle code instruction
                mc.Generate(STR, curItem);
                NextToken();
                continue;
            }
            else if(curToken->type() == SEMICOLON)
            {
                if(!InsertTable(name, headtype==symint ? INT : CHAR, 0))
                {
                    SetError(13);
                }
                //Generate the middle code instruction
                mc.Generate(STR, curItem);
                NextToken();
                break;
            }
            else if(curToken->type() == Lspar) // int/char a[10] ,/;
            {
                NextToken();
                if(curToken->type() != NUM)
                {
                    SetError(16);
                    if(!SkipInlineUntil(Rspar))// can't find a ] in line
                    {
                        break;
                    }
                    // if find a ] in line, now may be a , or ;
                }
                else
                {
                    int arraysize = curToken->numVal();
                    if(arraysize == 0)
                    {
                        SetError(16);
                    }
                    else
                    {
                        if(!InsertTable(name, headtype==symint ? INT_ARR : CHAR_ARR))
                        {
                            SetError(13);
                        }
                        else
                        {
                            curItem->SetLength(arraysize);
                            // Generate middle code instruction
                            mc.Generate(STR, curItem);

                        }
                    }
                    NextToken();
                    if(curToken->type() != Rspar)
                    {
                        SetError(17);
                        if(!SkipInlineUntil(COMMA))
                        {
                            break;
                        }
                        continue;
                    }
                    NextToken();
                }
                // may get a , or ;
                if(curToken->type() == COMMA)
                {
                    NextToken();
                    continue;
                }
                else if(curToken->type() == SEMICOLON)
                {
                    NextToken();
                    break;
                }
                else
                {
                    SetError(6);
                    SkipUntil(SEMICOLON);
                    break;
                }
            }
            else{

               SetError(22);
               break;
            }
        }
    }
    return;
}


//<FuncRetDef>  ::=  <DeclarationHeader>‘(’<ParameterList>‘)’ ‘{’<CompositeStatement>‘}’
//<DeclarationHeader>   ::=  int<Identifier> |char<Identifier>
//<Parameter>    ::= <ParameterList>
//<ParameterList>    ::=  <TypeIdentifier><Identifier>{,<TypeIdentifier><Identifier>}|<Empty>
void Parser::FuncRetDef()
{
    #ifdef DEBUG
    cout<<"<FuncRetDef>"<<endl;
    #endif // DEBUG

    //current token is function type
    TableItemType funcType = curToken->type() == symint ? INT_FUNC : CHAR_FUNC;

    NextToken();
    if(curToken->type() != IDENT)
    {
        SetError(11);
        SkipUntil(Rbrac);
        return;
    }
    string name = curToken->name();
    if(!InsertTable(name, funcType))
    {
        SetError(13);
        SkipUntil(Rbrac);
        return;
    }

    //InsertTable() creates a sub symbol table for the fucntion (function field) and curTbl points to it
    //curItem points to the function in the parent symbol table
    NextToken();
    if(curToken->type() != Lpar)
    {
        SetError(18);
        SkipUntil(Rbrac);
        curTbl = &rootTable; // restore curTbl
        return;
    }
    NextToken();

    // Generate middle code instruction: "int/char idetifier()"
    mc.Generate(FUNC, curItem);
    curFunc = curItem;

    ParameterList(curItem);

    if(curToken->type() != Rpar)
    {
        SetError(19);
        SkipUntil(Lbrac);
    }
    else
    {
        NextToken();
        if(curToken->type() != Lbrac)
        {
            SetError(20);
            SkipUntil(Rbrac);
            curTbl = &rootTable;
            return;
        }
        NextToken();
    }
    CompoundStatement();
    if(curToken->type() != Rbrac)
    {
        SetError(21);
        curTbl = &rootTable;
        return;
    }

    NextToken();

    //Judge if this function has returned sth
    if(!curTbl->funcWithRetValid())
    {
        SetError(23, name); // just set an error
    }
    mc.Generate(END_FUNC, curFunc);
    curTbl = &rootTable;
    return;
}


//<FuncNoRetDef>  ::= void<Identifier>‘(’<Parameter>‘)’‘{’<CompositeStatement>‘}’
void Parser::FuncNoRetDef()
{
    #ifdef DEBUG
    cout<<"<FuncNoRetDef>"<<endl;
    #endif // DEBUG

    TableItemType funcType = VOID_FUNC;
    NextToken();
    if(curToken->type() != IDENT)
    {
        SetError(11);
        SkipUntil(Rbrac);
        return;
    }
    string name = curToken->name();
    if(!InsertTable(name, funcType))
    {
        SetError(13);
        SkipUntil(Rbrac);
        return;
    }
    //InsertTable() creates a sub symbol table for the fucntion (function field) and curTbl points to it
    //curItem points to the function in the parent symbol table
    NextToken();
    if(curToken->type() != Lpar)
    {
        SetError(18);
        SkipUntil(Rbrac);
        curTbl = &rootTable; // restore curTbl
        return;
    }
    NextToken();
    // Generate middle code instruction: "int/char idetifier()"
    mc.Generate(FUNC, curItem);
    curFunc = curItem;

    ParameterList(curItem);

    if(curToken->type() != Rpar)
    {
        SetError(19);
        SkipUntil(Lbrac);
    }
    else
    {
        NextToken();
        if(curToken->type() != Lbrac)
        {
            SetError(20);
            SkipUntil(Rbrac);
            curTbl = &rootTable;
            return;
        }
        NextToken();
    }

    CompoundStatement();

    if(curToken->type() != Rbrac)
    {
        SetError(21);
        curTbl = &rootTable;  //restore root table
        return;
    }

    NextToken();

    //Judge if this function has returned void
    if(!curTbl->funcWithoutRetValid())
    {
        SetError(24, name); // just set an error
    }
    mc.Generate(END_FUNC, curFunc);
    curTbl = &rootTable;
    return;
}


//<ParameterList>    ::=  <TypeIdentifier><Identifier>{,<TypeIdentifier><Identifier>}|<Empty>
void Parser::ParameterList(TableItem* funcItem)
{
    //fucnItem is the function entry in the symbol table

    #ifdef DEBUG
    cout<<"<ParameterList>"<<endl;
    #endif // DEBUG

    //counting the number of parameters
    int paraCount = 0;

    if(curToken->type() == Rpar)
    {
        funcItem->SetParamCount(paraCount); // no parameters
        return;
    }
    else
    {
        while(true)// int a, char b, int c)
        {
            if(curToken->type() != symint && curToken->type() != symchar)
            {
                SetError(10);
                if(!SkipInlineUntil(COMMA))
                {
                    break;
                }
                else
                {
                    continue;
                }
            }
            TableItemType tp = curToken->type() == symint ? INT : CHAR;
            NextToken();
            if(curToken->type() != IDENT)
            {
                SetError(11);
                SkipUntil(Rpar);
                break;
            }
            string name = curToken->name();
            (funcItem->paraName).push_back(name); // store para name in func item
            paraCount++;
            if(!InsertTable(name, tp))
            {
                SetError(13);
            }
            else
            {// gen middle code: para name(curItem)
                mc.Generate(PARA, curItem);
            }
            NextToken();
            if(curToken->type() == COMMA)
            {
                NextToken();
                continue;
            }
            else
            {
                break;
            }
        }
    }
    funcItem->SetParamCount(paraCount);
    return;
}


//<MainFunc>    ::= void main‘(’‘)’ ‘{’<CompositeStatement>‘}’
void Parser::MainFunc()
{

    #ifdef DEBUG
    cout<<"<MainFunc> "<<endl;
    #endif // DEBUG

    curTbl = &rootTable;
    NextToken();
    NextToken();

    if(curToken->type() != Lpar)
    {
        SetError(18);
        SkipUntil(Lbrac);
    }
    else
    {
        NextToken();
        if(curToken->type() != Rpar)
        {
            SetError(19);
            SkipUntil(Lbrac);
        }
        else
        {
            NextToken();
            if(curToken->type() != Lbrac)
            {
                SetError(20);
            }
            else
            {
                NextToken();
            }
        }
    }
    //Insert in the root symbol table
    if(!InsertTable("main", VOID_FUNC))
    {
        SetError(13, "main");
    }
    else
    {
        curItem->SetParamCount(0);

        // Generate middle code instruction
        mc.Generate(FUNC, curItem);
    }

    //Set main as the current fucntion
    curFunc = curItem;
    CompoundStatement();
    if(curToken->type() != Rbrac)
    {
        SetError(21);
    }
    else if(!curTbl->funcWithoutRetValid())
    {
        SetError(24, "main");
    }
    else
    {// gen middle code: end of program
        mc.Generate(END_PROC, curFunc);
    }
    NextToken();
}


//<CompoundStatement>   ::=  ［<ConstantDes>］［<VariableDes>］<StatementList>
void Parser::CompoundStatement()
{

    #ifdef DEBUG
    cout<<"<CompoundStatement>"<<endl;
    #endif // DEBUG

    if(curToken->type() == symconst)
    {
        ConstantDes();
    }
    if(curToken->type() == symint || curToken->type() == symchar)
    {
        NextToken(); NextToken(); // pre-read two tokens
        if(curToken->type() != Lpar)
        {
            BackToken(2);
            VariableDes();
        }
        else
        {
            BackToken(2);
        }
    }
    StatementList();
    return;
}


//<StatementList>   ::= ｛<Statement>｝
void Parser::StatementList()
{
    while(curToken->type() == symif || curToken->type() == symfor || curToken->type() == Lbrac
        ||curToken->type() == IDENT || curToken->type() == symprintf || curToken->type() == symscanf
        || curToken->type() == symswitch || curToken->type() == symreturn || curToken->type() == SEMICOLON)
    {
        Statement();
    }
    return;
}


//<Statement>    ::= <IfStatement>｜<ForStatement>| ‘{’<StatementList>‘}’｜<FunctionCallStatementWithReturnValue>;
// | <FunctionReturnStatementWithoutReturnValue>;｜<Assignment>;｜<Empty>;|<SwtichStatement>｜<ReturnStatement>;
void Parser::Statement()
{

    // Those with semicolons are handled outside the switch, and those without semicolons return directly
    switch(curToken->type())
    {
        case symif:
        {
            IfStatement();
            return;
        }
        case symfor:
        {
            ForStatement();
            return;
        }
        case Lbrac:
        {

            NextToken();
            StatementList();

            if(curToken->type() != Rbrac)
            {

                SetError(21);
                SkipInlineUntil(Rbrac);
            }
            else
            {
                NextToken();
            }

            return;
        }
        case IDENT:
        { // May be a function call or assignment, read ahead

            NextToken();
            if(curToken->type() == Lpar)
            {
                BackToken(1);
                FuncCall();
            }
            else
            {
                BackToken(1);
                Assignment();
            }
            break;
        }
        case symprintf:
        {
            PrintStatement();
            break;
        }
        case symscanf:
        {
            ScanfStatement();
            break;
        }
        case symswitch:
        {
            SwitchStatement();
            return;
        }
        case symreturn:
        {
            ReturnStatement();
            break;
        }
        case SEMICOLON:
        {
            break;
        }
        default:
        {

            SetError(6);
            SkipUntil(SEMICOLON, Rbrac);
            return;
        }
    }
    if(curToken->type() == SEMICOLON)
    {
        NextToken();

    }
    else
    {
        SetError(22);
        SkipUntil(SEMICOLON);
    }

    return;
}


//<IfStatement>  ::=  if ‘(’<Condition>‘)’<Statement>［else<Statement>］
void Parser::IfStatement()
{
    #ifdef DEBUG
    cout<<"<IfStatement>"<<endl;
    #endif // DEBUG

    NextToken();
    if(curToken->type() != Lpar)
    {
        SetError(18);
        SkipUntil(SEMICOLON, Rbrac);
        return;
    }
    NextToken();

    //Conditional jump three address code
    // if (<condition>) goto label
    TableItem* label = GenLabel();
    MiddleCode* cdt = Condition(label, true);
    mc.Concat(cdt);

    if(curToken->type() != Rpar)
    {
        SetError(19);
        SkipUntil(SEMICOLON, Rbrac);
        return;
    }

    NextToken();
    Statement();

    //label to jump if the condition is not satisfied
    TableItem* end = GenLabel();
    mc.Generate(JMP, end);
    //label to jump Case if the condition was satisfied
    mc.Generate(SETL, label);

    //these is else part
    if(curToken->type() == symelse)
    {
        NextToken();
        Statement();
        mc.Generate(SETL, end);
        return;
    }
    else //no else part
    {
        mc.Generate(SETL, end);
        return;
    }
}


//<Condition>    ::=  <Expression><RelationOp><Expression>｜<Expression>
MiddleCode* Parser::Condition(TableItem* label, bool isIf)
{

    #ifdef DEBUG
    cout<<"<Condition>"<<endl;
    #endif // DEBUG

    //holds the condition middle code instructions
    MiddleCode* ret = new MiddleCode();
    //first operand
    TableItem* src1 = Expression();

    if(curToken->type() == EQ || curToken->type() == LEQ || curToken->type() == GEQ
    || curToken->type() == GRT || curToken->type() == LES || curToken->type() == NEQ)
    {
        TokenType tp = curToken->type();
        NextToken();
        //second operand
        TableItem* src2 = Expression();
        switch(tp)
        {
            case EQ:{ // src1 == src2
                if(isIf)
                    ret->Generate(BNE, label, src1, src2); // if src1 != src2, jump to label
                else
                    ret->Generate(BEQ, label, src1, src2); // if src1 == src2, jump to label
                return ret;
            }
            case LEQ:{ // src1<=src2
                TableItem* dst = NewTmpVal();
                ret->Generate(SUB, dst, src1, src2); // dst = src1 - src2
                if(isIf)
                    ret->Generate(BGTZ, label, dst); // if dst > 0, jump to label
                else
                    ret->Generate(BLEZ, label, dst); // if dst <= 0, jump to label
                return ret;
            }
            case GEQ:{ // src1>=src2
                TableItem* dst = NewTmpVal();
                ret->Generate(SUB, dst, src1, src2); // dst = src1 - src2
                if(isIf)
                    ret->Generate(BLTZ, label, dst); // if dst < 0, jump to label
                else
                    ret->Generate(BGEZ, label, dst); // if dst >=0, jump to label
                return ret;
            }
            case GRT:{// src1>src2
                TableItem* dst = NewTmpVal();
                ret->Generate(SUB, dst, src1, src2); // dst = src1 - src2
                if(isIf)
                    ret->Generate(BLEZ, label, dst); // if dst <= 0, jump to label
                else
                    ret->Generate(BGTZ, label, dst); // if dst >0, jump to label
                return ret;
            }
            case LES:{// src1<src2
                TableItem* dst = NewTmpVal();
                ret->Generate(SUB, dst, src1, src2); // dst = src1 - src2
                if(isIf)
                    ret->Generate(BGEZ, label, dst); // if dst >= 0, jump to label
                else
                    ret->Generate(BLTZ, label, dst); // if dst < 0, jump to label
                return ret;
            }
            case NEQ:{ //src1!=src2
                if(isIf)
                    ret->Generate(BEQ, label, src1, src2);  // if src1== src2, jump to label
                else
                    ret->Generate(BNE, label, src1, src2); // if src1 != src2, jump to label
                return ret;
            }
        }
    }
    else
    {
        if(isIf) // if src1 == 0, jump to label
            ret->Generate(BEQ, label, src1, constZero);
        else// if src1 != 0, jump to label
            ret->Generate(BNE, label, src1, constZero);
        return ret;
    }
}


//<Expression> ::=［＋｜－］<Term>{＜AddOp＞<Term>}
TableItem* Parser::Expression()
{
    #ifdef DEBUG
    cout<<"<Expression>"<<endl;
    #endif // DEBUG

    //Handle the sign
    bool hasminus = false;
    if(curToken->type() == PLUS)
    {
        NextToken();
    }
    else if(curToken->type() == MINUS)
    {
        hasminus = true;
        NextToken();
    }



    TableItem* tmp1 = Term();

    if(hasminus)
    {
        //store the negative number in a temporary variable
        TableItem* tmp2 = NewTmpVal();
        mc.Generate(NEG, tmp2, tmp1);
    }
    while(curToken->type() == PLUS || curToken->type() == MINUS)
    {
        OpCode op = curToken->type() == PLUS ? ADD : SUB;
        TableItem* src1 = TempTable[tempIndex];
        NextToken();
        TableItem* src2 = Term();
        if(!src2)
            return NULL;
        TableItem* dst = NewTmpVal();
        mc.Generate(op, dst, src1, src2);
    }
    if(tempIndex < 0){return NULL;}
    return TempTable[tempIndex];
}


//<Term> ::= <Factor>{<MultOp><Factor>}
TableItem* Parser::Term()
{
    Factor();
    if(!(curToken->type() == TIMES || curToken->type() == DIVIDE)){
        if(tempIndex<0){return NULL;}
        return TempTable[tempIndex];
    }


    while(curToken->type() == TIMES || curToken->type() == DIVIDE)
    {
        OpCode op = curToken->type() == TIMES ? MUL : DIV;
        TableItem* src1 = TempTable[tempIndex];
        NextToken();
        TableItem* src2 = Factor();
        if(!src2)
            return NULL;
        TableItem* dst = NewTmpVal();
        mc.Generate(op, dst, src1, src2);
    }
    return TempTable[tempIndex];
}


//<Factor>   ::= <Identifier>｜<Identifier>‘[’<Expression>‘]’｜<Integer>|<Char>|‘(’<Expression>‘)’  | <FunctionCallStatementWithReturnValue>
TableItem* Parser::Factor()
{
    if(curToken->type() == IDENT) // a, a[10], sum(a, b)
    {
        string name = curToken->name();
        NextToken();
        if(curToken->type() == Lspar) // a[10*2]
        {
            TableItem* src1 = GetItemByName(name);
            if(!src1)
            {
                SetError(25, name);
                return NULL;
            }
            else if(src1->type() != INT_ARR && src1->type() != CHAR_ARR)
            {
                SetError(26, name);
                return NULL;
            }
            NextToken();
            TableItem* src2 = Expression();
            if(!src2)
                return NULL;

            //store the array element in the temporary variable
            TableItemType tp = src1->type() == CHAR_ARR ? CHAR : TMP;
            TableItem* dst = NewTmpVal(tp);
            mc.Generate(GET_ARR, dst, src1, src2);

            if(curToken->type() != Rspar)
            {
                SetError(17);
                return NULL;
            }
            NextToken();
            return dst;
        }
        else if(curToken->type() == Lpar) // sum()
        {
            BackToken(1);

            //Get function from function table
            TableItem* t = GetItemByName(curToken->name());

            if(!t)
            {
                SetError(25);
                return NULL;
            }
            else if(t->type() != INT_FUNC && t->type() != CHAR_FUNC)
            {
                SetError(26);
                return NULL;
            }
            // FuncCall() will set temporary variables internally and generate the returned intermediate code
            return FuncCall();
        }
        else // a
        {
            //Get variable from the symbol table
            TableItem* t = GetItemByName(name);
            if(!t)
            {
                SetError(25, name);
                return NULL;
            }
            else if(t->type() == CONST_INT || t->type() == CONST_CHAR ||
                    t->type() == INT || t->type() == CHAR)
            {
                //store the variable in a temporary varibale
                TableItemType tp = t->type() == CHAR || t->type() == CONST_CHAR ? CHAR : TMP;
                TableItem* dst = NewTmpVal(tp);
                mc.Generate(ASSIGN, dst, t);
                return dst;
            }
            else
            {
                SetError(26, name);
                return NULL;
            }
        }
    }
    else if(curToken->type() == constch)
    {
        TableItem* t = NewTmpVal(char(curToken->numVal()));
        NextToken();
        return t;
    }
    else if(curToken->type() == NUM || curToken->type() == PLUS || curToken->type() == MINUS)
    {
        bool isminus = curToken->type() == MINUS;
        if(curToken->type() == NUM)
        {
            TableItem* t = NewTmpVal(curToken->numVal());
            NextToken();
            return t;
        }
        else
        {
            NextToken();
            if(curToken->type() != NUM)
            {
                SetError(12);
                NextToken();
                return NULL;
            }
            TableItem* t = NewTmpVal(isminus?-curToken->numVal():curToken->numVal());
            NextToken();
            return t;
        }
    }
    else if(curToken->type() == Lpar)
    {
        NextToken();
        TableItem* t = Expression();
        if(curToken->type() != Rpar)
        {
            SetError(19);
            return NULL;
        }
        NextToken();
        return t;
    }
    else
    {
        SetError(11);
        return NULL;
    }
}


//<FunctionCallStatementWithReturnValue> ::= <Identifier>‘(’<Value parameter table>‘)’
//<FunctionReturnStatementWithoutReturnValue> ::= <Identifier>‘(’<Value parameter table>‘)’
TableItem* Parser::FuncCall()
{
    #ifdef DEBUG
    cout<<"<FuncCall>"<<endl;
    #endif // DEBUG

    // Get the symbol table entry of the function
    TableItem* func = GetItemByName(curToken->name());
    if(!func)
    {
        SetError(25);
        SkipUntil(Rpar);
        return NULL;
    }
    else if(func->type() != VOID_FUNC && func->type() != INT_FUNC && func->type() != CHAR_FUNC)
    {
        SetError(26);
        SkipUntil(Rpar);
        return NULL;
    }
    NextToken();
    if(curToken->type() != Lpar)
    {
        SetError(18);
        return NULL;
    }
    NextToken();
    int pcount = 0;
    while(true)
    {
        if(curToken->type() == Rpar)
        {
            break;
        }
        TableItem *para = Expression();
        mc.Generate(PUSH, para);
        pcount++;
        // now , or )
        if(curToken->type() == COMMA)
        {
            NextToken();
            continue;
        }
    }
    if(curToken->type() != Rpar)
    {
        SetError(19);
        return NULL;
    }
    if(pcount != func->paramCount())
    {
        SetError(27, func->name());
        return NULL;
    }
    mc.Generate(CALL, func);
    NextToken();
    if(func->type() == VOID_FUNC)
        return NULL;
    TableItemType tp = func->type() == CHAR_FUNC ? CHAR : TMP;
    TableItem* result = NewTmpVal(tp);
    mc.Generate(GET_RET, result);
    return result;
}


//<Assignment>::= <Identifier>＝<Expression>|<Identifier>‘[’<Expression>‘]’=<Expression>
void Parser::Assignment()
{
    #ifdef DEBUG
    cout<<"<Assignment>"<<endl;
    #endif // DEBUG

    //Get entry from symbol table
    TableItem* dst = GetItemByName(curToken->name());
    if(!dst)
    {
        SetError(25);
        SkipUntil(SEMICOLON);
        BackToken(1);
        return;
    }
    if(dst->type() == INT || dst->type() == CHAR)
    {
        NextToken();
        if(curToken->type() != GIVEN)
        {
            SetError(29);
            SkipUntil(SEMICOLON);
            BackToken(1);
            return;
        }
        NextToken();
        TableItem* src = Expression();
        mc.Generate(ASSIGN, dst, src);
        return;
    }
    else if(dst->type() == INT_ARR || dst->type() == CHAR_ARR)
    {
        NextToken();
        if(curToken->type() != Lspar)
        {
            SetError(30);
            SkipUntil(SEMICOLON);
            BackToken(1);
            return;
        }
        NextToken();
        TableItem* src1 = Expression();
        if(curToken->type() != Rspar)
        {
            SetError(17);
            SkipUntil(SEMICOLON);
            BackToken(1);
            return;
        }
        NextToken();
        if(curToken->type() != GIVEN)
        {
            SetError(29);
            SkipUntil(SEMICOLON);
            BackToken(1);
            return;
        }
        NextToken();
        TableItem* src2 = Expression();
        mc.Generate(ASSIGN_ARR, dst, src1, src2); //dst[src1] = src2
        return;
    }
    else
    {
        SetError(28);
        SkipUntil(SEMICOLON);
        BackToken(1);
        return;
    }
}


//<ReturnStatement>::= return[‘(’<Expression>‘)’]
// return (2*3) or return
void Parser::ReturnStatement()
{

    #ifdef DEBUG
    cout<<"<ReturnStatement>"<<endl;
    #endif // DEBUG

    NextToken();
    if(curToken->type() != Lpar)
    {
        mc.Generate(RET);
        mc.Generate(END_FUNC, curFunc);
        curTbl->HasReturnedNth();
        return;
    }
    NextToken();
    TableItem* dst = Expression();
    if(curToken->type() != Rpar)
    {
        SetError(19);
        SkipUntil(SEMICOLON);
        BackToken(1);
        return;
    }
    mc.Generate(RET, dst);
    mc.Generate(END_FUNC, curFunc);
    curTbl->HasReturnedSth();
    NextToken();
    return;
}


//<ForStatement>   ::=  for‘(’<Identifier>＝<Expression>;<Condition>;<Identifier>＝<Identifier>(+|-)<StepSize>‘)’<Statement>
//<StepSize>    ::=  <Numberdiff0>｛<Number>｝
void Parser::ForStatement()
{
    #ifdef DEBUG
    cout<<"<ForStatement>"<<endl;
    #endif // DEBUG

    TableItem* end = GenLabel();

   NextToken();
    if(curToken->type() != Lpar)
    {
        SetError(18);
        SkipUntil(SEMICOLON);
    }
    else
    {
        NextToken();
        if(curToken->type() != IDENT)
        {
            SetError(11);
            SkipUntil(SEMICOLON);
        }
        else
        {
            NextToken();
            if(curToken->type() != GIVEN)
            {
                SetError(29);
                SkipUntil(SEMICOLON);
            }
            else
            {
                BackToken(1);
                //The loop initialization is handled by Assignment()
                Assignment();
                if(curToken->type() != SEMICOLON)
                {
                    SetError(22);
                    SkipUntil(SEMICOLON);
                }
                NextToken();
            }
        }
    }
    TableItem* loop = GenLabel();
    mc.Generate(SETL, loop);

    //Generate the condition checking instructions
    MiddleCode* cdt = Condition(end,true);
    mc.Concat(cdt);


    OpCode op;
    TableItem* dst;
    TableItem* src1;
    TableItem* src2;
    if(curToken->type() != SEMICOLON)
    {
        SetError(22);
        SkipUntil(Rpar);
    }
    else
    {
        NextToken();
        //Record information about the loop step size
        // i = i +/- 1 is dst = src1 +|- src2
        if(curToken->type() != IDENT)
        {
            SetError(11);
            SkipUntil(Rpar);
        }
        else
        {
            dst = GetItemByName(curToken->name());
            if(!dst)
            {
                SetError(25);
                SkipUntil(Rpar);
            }
            else if(dst->type() != INT && dst->type() != CHAR)
            {
                SetError(26);
                SkipUntil(Rpar);
            }
            else
            {
                NextToken();
                if(curToken->type() != GIVEN)
                {
                    SetError(29);
                    SkipUntil(Rpar);
                }
                else
                {
                    NextToken();
                    if(curToken->type() != IDENT)
                    {
                        SetError(11);
                        SkipUntil(Rpar);
                    }
                    else
                    {
                        src1 = GetItemByName(curToken->name());
                        if(!src1)
                        {
                            SetError(25);
                            SkipUntil(Rpar);
                        }
                        else if(src1->type() != INT && src1->type() != CHAR && src1->type() != CONST_INT && src1->type() != CONST_CHAR)
                        {
                            SetError(26);
                            SkipUntil(Rpar);
                        }
                        else
                        {
                            NextToken();
                            op = curToken->type() == PLUS ? ADD :
                                 curToken->type() == MINUS ? SUB : END_FUNC;
                            if(op == END_FUNC)
                            {
                                SetError(11);
                                SkipUntil(Rpar);
                            }
                            NextToken();
                            if(curToken->type() != NUM)
                            {
                                SetError(12);
                                SkipUntil(Rpar);
                            }
                            else
                            {
                                if(curToken->numVal() == 0)
                                    SetError(36, "");
                                src2 = NewTmpVal(curToken->numVal());
                                NextToken();
                                if(curToken->type() != Rpar)
                                {
                                    SetError(19);
                                    SkipUntil(Rpar);
                                }
                                else
                                    NextToken();
                            }
                        }
                    }
                }
            }
        }
    }
    //Generate the loop body three address code
    Statement();

    //Generate the loop expression instruction for the step size  dst = src1 +|- src 2
    mc.Generate(op, dst, src1, src2);
    //Generate instruction of an unconditional jump to go back to the condition checking
    mc.Generate(JMP, loop);

    //Generate an end label to jump when the condition is not satisfied
    mc.Generate(SETL, end);

}


//<SwitchStatement>  ::=  switch ‘(’<Expression>‘)’ ‘{’<CaseList><Default>‘}’
void Parser::SwitchStatement()
{
    #ifdef DEBUG
    cout<<"<SwitchStatement>"<<endl;
    #endif // DEBUG

    NextToken();

    TableItem* ex;
    TableItem* end = GenLabel();

    if(curToken->type() != Lpar)
    {
        SetError(18);
        SkipUntil(Lbrac);
    }
    else
    {
        NextToken();
        ex = Expression();
        if(curToken->type() != Rpar)
        {
            SetError(19);
            SkipUntil(Lbrac);
        }
        else
        {
            NextToken();
            if(curToken->type() != Lbrac)
            {
                SetError(20);
                SkipUntil(Lbrac);
            }
            else
                NextToken();
        }
    }

    CaseList(ex, end);
    DefaultStatement();
    mc.Generate(SETL, end);

    if(curToken->type() != Rbrac)
    {
        SetError(21);
        SkipUntil(SEMICOLON, Rbrac);
        return;
    }

    NextToken();
}


//<CaseList>   ::=  <Case substatement>{<Case substatement>}
//<Case substatement>  ::=  case<Constant>：<Statement>
//<Constant>   ::=  <Integer>|<Char>
void Parser::CaseList(TableItem* ex, TableItem* end_label)
{
    #ifdef DEBUG
     cout<<"<CaseList>"<<endl;
     #endif // DEBUG

    if(curToken->type() != symcase)
    {
        SetError(31);
        SkipUntil(symdefault);
        BackToken(1);
        return;
    }
    TokenType constTp = noone;
    while(curToken->type() == symcase)
    {
        NextToken();
        bool isminus = false;
        if(curToken->type() == MINUS || curToken->type() == PLUS)
        {
            isminus = curToken->type() == MINUS;
            NextToken();
        }
        if(curToken->type() != NUM && curToken->type() != constch)
        {
            SetError(32);
            SkipUntil(symcase, symdefault);
            BackToken(1);
            return;
        }
        if(constTp == noone)
            constTp = curToken->type();
        else if(curToken->type() != constTp)
            SetError(33, "");

        //Generate a BNE (branch not equal) to compare the constant char or int (src )with the switch expression (ex) and jump to the next case if they are not equal.
        TableItem* src1 = NewTmpVal(isminus?-curToken->numVal():curToken->numVal());
        TableItem* label = GenLabel();
        mc.Generate(BNE, label, src1, ex);

        NextToken();
        if(curToken->type() != COLON)
        {
            SetError(34);
            SkipUntil(symcase, symdefault);
            BackToken(1);
            return;
        }
        NextToken();
        //The case body three address code is generated by <Statement>
        Statement();
        //Generate an unconditional jump to the end label in to jump when the case body is executed.
        mc.Generate(JMP, end_label);
        //Generate the label to mark the next case
        mc.Generate(SETL, label);
    }
}


//default : <Statement>
void Parser::DefaultStatement()
{
    #ifdef DEBUG
    cout<<"<default>"<<endl;
    #endif // DEBUG

    if(curToken->type() != symdefault)
    {
        SetError(35);
        SkipUntil(Rbrac);
        BackToken(1);
        return;
    }
    NextToken();
    if(curToken->type() != COLON)
    {
        SetError(34);
        SkipUntil(Rbrac);
        BackToken(1);
        return;
    }
    NextToken();
    Statement();
}


//<ScanfStatement> :: = scanf ‘(’ <identifier> {, <identifier>} ‘)’
void Parser::ScanfStatement()
{

    #ifdef DEBUG
    cout<<"<ScanfStatement>"<<endl;
    #endif

    NextToken();
    if(curToken->type() != Lpar)
    {
        SetError(18);
        SkipUntil(Rpar);
        return;
    }
    NextToken();
    while(true)
    {
        if(curToken->type() != IDENT)
        {
            SetError(27, "scanf");
            SkipUntil(Rpar);
            return;
        }
        TableItem* dst = GetItemByName(curToken->name());
        if(!dst)
        {
            SetError(25);
            SkipUntil(Rpar);
            return;
        }
        if(dst->type() != INT && dst->type() != CHAR)
        {
            SetError(27, "scanf");
            SkipUntil(Rpar);
            return;
        }
        mc.Generate(READ, dst);
        NextToken();// , or )
        if(curToken->type() == Rpar)
            break;
        else if(curToken->type() == COMMA)
        {
            NextToken();
            continue;
        }
        else
        {
            SetError(11);
            SkipUntil(Rpar);
            return;
        }
    }
    NextToken();
    return;
}


//<PrintStatement> :: = printf ‘(’ <string>, <expression> ‘)’ | printf ‘(’ <string> ‘)’ | printf ‘(’ <expression> ’)’
void Parser::PrintStatement()
{
    #ifdef DEBUG
    cout<<"<PrintStatement>"<<endl;
    #endif // DEBUG

    NextToken();
    if(curToken->type() != Lpar)
    {
        SetError(18);
        SkipUntil(Rpar);
        return;
    }
    NextToken();
    if(curToken->type() == conststr)
    {
        TableItem* dst1 = NewTmpVal(curToken->name());

        NextToken();
        if(curToken->type() == Rpar)
        {
            mc.Generate(WRITE, dst1);
            NextToken();
            return;
        }
        else if(curToken->type() == COMMA)
        {
            NextToken();
            NextToken();
            if(curToken->type() == Rpar) // print("hamza", 'h') or print("hamza", 20) or print("hamza", a)
            {
                mc.Generate(WRITE, dst1);
                BackToken(1);
                if(curToken->type() == NUM)
                {
                    TableItem* dst = NewTmpVal(curToken->numVal());
                    mc.Generate(WRITE, dst);
                }
                else if(curToken->type() == constch)
                {
                    TableItem* dst = NewTmpVal(char(curToken->numVal()));
                    mc.Generate(WRITE, dst);
                }
                else if(curToken->type() == IDENT)
                {
                    TableItem* dst = GetItemByName(curToken->name());
                    if(!dst)
                    {
                        SetError(25);
                    }
                    else if(dst->type() != INT && dst->type() != CHAR &&
                            dst->type() != CONST_INT && dst->type() != CONST_CHAR &&
                            dst->type() != INT_ARR && dst->type() != CHAR_ARR)
                    {
                        SetError(27);
                    }
                    mc.Generate(WRITE, dst);
                }
                else
                {
                    SetError(11);
                }
                NextToken(); // now )
            }
            else          // print("hello", 'a'+2)
            {
                BackToken(1);
                TableItem* dst = Expression();
                mc.Generate(WRITE, dst1);
                mc.Generate(WRITE, dst); // now )
            }
            NextToken();
            return;
        }
        else
        {
            SetError(11);
            SkipUntil(SEMICOLON);
            BackToken(1);
            return;
        }
    }
    else // print('h'+2) print('h')
    {
        NextToken();
        if(curToken->type() == Rpar) // print('h') or print(20) or print(a)
        {
            BackToken(1);
            if(curToken->type() == NUM)
            {
                TableItem* dst = NewTmpVal(curToken->numVal());
                mc.Generate(WRITE, dst);
            }
            else if(curToken->type() == constch)
            {
                TableItem* dst = NewTmpVal(char(curToken->numVal()));
                mc.Generate(WRITE, dst);
            }
            else if(curToken->type() == IDENT)
            {
                TableItem* dst = GetItemByName(curToken->name());
                if(!dst)
                {
                    SetError(25);
                }
                else if(dst->type() != INT && dst->type() != CHAR &&
                        dst->type() != CONST_INT && dst->type() != CONST_CHAR &&
                        dst->type() != INT_ARR && dst->type() != CHAR_ARR)
                {
                    SetError(27);
                }
                mc.Generate(WRITE, dst);
            }
            else
            {
                SetError(11);
            }
            NextToken(); // now )
        }
        else          // print('h'+2)
        {
            BackToken(1);
            TableItem* dst = Expression();
            mc.Generate(WRITE, dst); // now )
            if(curToken->type() != Rpar)
            {
                SetError(19);
            }
        }
        NextToken();
        return;
    }
}




//--------------------------------------------------------------------------------------------------------------





// Returns the next available temporary variable name (t0, t1...) for the three address code
string Parser::GetTempName()
{
    tempIndex++;
    char buffer[10];
    //convert tempindex to string and store it in buffer
    itoa(tempIndex, buffer, 10);
    //return an available temp variable name in the form of t0, t1, t2,.....
    return string("t") + string(buffer);
}

//Returns a temporary variable of tp as symbol table item type
TableItem* Parser::NewTmpVal(TableItemType tp)
{
    string tmpname = GetTempName();
    TableItem* tmp = new TableItem(tmpname, tp);
    curTbl->temp.push_back(tmp);
    TempTable.push_back(tmp);
    return tmp;
}

//Returns a temporary variable corresponding to a constant integer
TableItem* Parser::NewTmpVal(int constval)
{
    string tmpname = GetTempName();
    TableItem* tmp = new TableItem(tmpname, CONST_INT, constval);
    curTbl->temp.push_back(tmp);
    TempTable.push_back(tmp);
    return tmp;
}

//Returns a temporary variable corresponding to a constant character
TableItem* Parser::NewTmpVal(char constchar)
{
    string tmpname = GetTempName();
    TableItem* tmp = new TableItem(tmpname, CONST_CHAR, constchar);
    curTbl->temp.push_back(tmp);
    TempTable.push_back(tmp);
    return tmp;
}

//Returns a temporary variable corresponding to a constant string
TableItem* Parser::NewTmpVal(string conststr)
{
    string tmpname = GetTempName();
    TableItem* tmp = new TableItem(tmpname, CONST_STR);// String constant
    // Remove the double quotes at the beginning and end of the string
    conststr.erase(conststr.end()-1);
    conststr.erase(conststr.begin());
    tmp->paraName.push_back(conststr);
    curTbl->temp.push_back(tmp);
    TempTable.push_back(tmp);
    return tmp;
}

//Returns a three address code label as table item
TableItem* Parser::GenLabel()
{
    string tmpname = GetTempName();  //Get a temp var name
    TableItem* tmp = new TableItem(tmpname, LABEL);
    curTbl->temp.push_back(tmp);
    TempTable.push_back(tmp);
    return tmp;
}

//Gets a table item from the current Table, if it does not exist it checks the root symbol table
TableItem* Parser::GetItemByName(string name)
{
    if(curTbl == &rootTable)
        return curTbl->GetItem(name);
    else
    {
        TableItem* t = curTbl->GetItem(name);
        return t?t:rootTable.GetItem(name);
    }
}

