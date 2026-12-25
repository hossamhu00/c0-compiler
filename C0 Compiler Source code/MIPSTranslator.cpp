#define DEBUG

#include <algorithm>
#include <cstdlib>
#include "MIPSTranslator.h"

//Constructor
MIPSTranslator::MIPSTranslator(MiddleCode &_mc, SymbolTable &_tbl, vector<TableItem*> &_tmptbl, TableItem* Zero):
mc(_mc), tbl(_tbl), tmptbl(_tmptbl), constZero(Zero){
    for(int i = 0; i<10; i++)
        TempRegs[i] = NULL;
}


//Check if the table item is a function
bool MIPSTranslator::IsFunc(TableItem* t)
{
    return t->type()==VOID_FUNC || t->type()==INT_FUNC || t->type()==CHAR_FUNC;
}
//Check if the table item is an array
bool MIPSTranslator::IsArray(TableItem *t)
{
    return t->type()==INT_ARR || t->type()==CHAR_ARR;
}
//Check if the table item is a variable
bool MIPSTranslator::IsVar(TableItem* t)
{
    return t->type()==INT || t->type()==CHAR;
}
//Check if the table item is a constant
bool MIPSTranslator::IsConst(TableItem* t)
{
    return t->type()==CONST_INT || t->type()==CONST_CHAR;
}


//scan SymbolTable To:
//Allocate registers to local variables
//Assign a Global pointer ($gp) offset to global variables
//Assign a Frame pointer ($fp) offset to local variables
//Calculate the needed stack size for functions
//This is done by filling RegMap
void MIPSTranslator::Initialize()
{
    int gp_offset = 0;
    RegMap[constZero] = new RegRecord();
    RegMap[constZero]->rg = ZERO;

    for(map<string, TableItem*>::iterator p = tbl.table.begin(); p != tbl.table.end(); p++)
    {
        TableItem* cur = p->second;

        if(IsVar(cur)) //Global variable address allocation
        {
            RegMap[cur] = new RegRecord(NONE, true, gp_offset);
            gp_offset += 4;

        }
        else if(IsArray(cur))  //Global array address allocation
        {
            RegMap[cur] = new RegRecord(NONE, true, gp_offset);
            gp_offset += 4*cur->length();

        }
        else if(IsConst(cur))
        {
            //constants do not allocate addresses, registers may be allocated for calculation when generating code
            RegMap[cur] = new RegRecord();
        }
        else if(IsFunc(cur))  //function
        {
            RegRecord *rcd = new RegRecord(NONE, true);
            RegMap[cur] = rcd;
            if(cur->name() != "main")
            {
                rcd->stackSize += 8;   // store $ra & $fp
            }
            else
                rcd->stackSize += 4;  //store $ra only

            // Traverse local variables of the function sub-symbol table, allocate addresses, and calculate stack space
            // At the same time, global register allocation through reference counting
            int fp_offset = 0; // The address is offset from fp

            TableItem* Alloc[8]; // s0-s7 allocation array
            for(int i = 0; i < 8; i++)
                Alloc[i] = NULL;

            for(map<string, TableItem*>::iterator pp = cur->funcField()->table.begin(); pp != cur->funcField()->table.end(); pp++)
            {
                TableItem* cc = pp->second;
                // If cc is a parameter, its position is at the top of the stack (because PUSH is performed before the function call)
                // The address can not be allocated until the stack space is calculated
                vector<string>::iterator it = find(cur->paraName.begin(), cur->paraName.end(), cc->name());
                if(it != cur->paraName.end())
                {
                    rcd->stackSize += 4;
                    RegMap[cc] = new RegRecord();
                    continue;
                }
                if(IsVar(cc))// Local variables, global register allocation is required
                {
                    RegRecord* child = new RegRecord();
                    child->offsetByFp = fp_offset;
                    fp_offset += 4;
                    RegMap[cc] = child;
                    rcd->stackSize += 4; // Increased function stack space
                    // Try to allocate registers for cc, traverse the allocation array to find free registers
                    bool finded = false;
                    for(int i = 0; i < 8; i++)
                    {
                        if(Alloc[i] == NULL)
                        {
                            finded = true;
                            Alloc[i] = cc;
                            child->rg = Reg(s0 + i);
                            break;
                        }
                    }
                    if(!finded) // If it is not found, try to kick off a lesser citation
                    {
                        for(int i = 0; i < 8; i++)
                        {
                            if(Alloc[i]->useCount < cc->useCount)
                            {
                                RegMap[Alloc[i]]->rg = NONE;
                                Alloc[i] = cc;
                                child->rg = Reg(s0 + i);
                                break;
                            }
                        }//can't find it
                    }
                }
                else if(IsArray(cc))// local array
                {

                    RegRecord* child = new RegRecord();
                    rcd->stackSize += 4 * cc->length(); // Allocate array space
                    child->offsetByFp = fp_offset;
                    RegMap[cc] = child;
                    fp_offset += 4 * cc->length(); // The array space is occupied alone
                }
                else if(IsConst(cc))
                {
                    RegMap[cc] = new RegRecord();
                }
            }


            // Traverse the temporary variable table inside the function, allocate stack space and addressese, and record string information at the same time
            for(vector<TableItem*>::iterator it = cur->funcField()->temp.begin();
                it != cur->funcField()->temp.end(); it++)
            {
                if((*it)->type() == TMP || (*it)->type() == CHAR)
                {
                    rcd->stackSize += 4;
                    RegMap[*it] = new RegRecord(NONE, false, 0, fp_offset);
                    fp_offset += 4;
                }
                else if((*it)->type() == CONST_STR)
                {
                    ConstStrs.push_back(*it);
                }
                else if(IsConst(*it))
                {
                    RegMap[*it] = new RegRecord();
                }
            }



            // The stack space now contains ra, all temporary and local variables that need to be saved
            // The following calculates the global register to be saved, that is, the global register used in the function
            for(int i = 0; i < 8; i++)
            {
                if(Alloc[i])
                {
                    rcd->stackSize += 4; // Space needed to save global registers
                    rcd->funcUsed.push_back(Reg(s0+i)); // Record the global registers used
                }
            }


            //Now assign addresses to the parameters of the function
            for(vector<string>::iterator it = cur->paraName.begin();
                it != cur->paraName.end(); it++)
            {
                TableItem* para = cur->funcField()->GetItem(*it);
               // The parameters are pushed onto the stack from left to right, at the top of the stack
                RegMap[para]->offsetByFp = rcd->stackSize - 4 * (it - cur->paraName.begin() + 1);
            }


        }
    }
}




//Get the register name - MIPS conventional name
string MIPSTranslator::GetRegName(Reg rg)
{
    if(rg >= t0 && rg <= t9)
    {
        string ret("$t");
        ret.append(1, char('0'+rg-t0));
        return ret;
    }
    if(rg >= s0 && rg <= s7)
    {
        string ret("$s");
        ret.append(1, char('0'+rg-s0));
        return ret;
    }
    if(rg == ZERO)
        return string("$0");
}



//Convert integer to string
string MIPSTranslator::itos(int n)
{
    char buffer[20];
    itoa(n, buffer, 10);
    return string(buffer);
}



//Allocate temp register to the given table item
//return the reg allocated to it
//and do the store work if someone's kicked
Reg MIPSTranslator::TempAlloc(TableItem* t)
{
    for(int i = 0; i < 10; i++)
    {
        if(TempRegs[i] == NULL)
        {
            TempRegs[i] = t;
            RegMap[t]->rg = Reg(t0 + i);
            usedRegs.push(i);
            return Reg(t0 + i);
        }
    }
    // fail to find a reg, choose a longest-used reg
    int regIndex = usedRegs.front();
    usedRegs.pop();
    usedRegs.push(regIndex);

    TableItem* tokick = TempRegs[regIndex];
    if(!IsConst(tokick)) //constants are not given an address, so there is no need allocate
    {
        codes.push_back(string("sw ")+ GetRegName(Reg(t0+regIndex)) +", " + address(tokick));
    }
    RegMap[t]->rg = RegMap[tokick]->rg;
    RegMap[tokick]->rg = NONE;
    TempRegs[regIndex] = t;
    return Reg(t0 + regIndex);
}




//Refresh all temp registers and store their values into RAM(when stepping into a new block)
void MIPSTranslator::TempRefresh(bool tostore)
{
    for(int i = 0; i < 10; i++)
    {
        if(TempRegs[i] != NULL)
        {
            if(!IsConst(TempRegs[i]) && tostore)
                codes.push_back(string("sw ")+ GetRegName(Reg(t0+i)) +", " + address(TempRegs[i]));
            RegMap[TempRegs[i]]->rg = NONE;
            TempRegs[i] = NULL;
        }
    }
    usedRegs = queue<int>();
}



//Refresh one register after pushing into next function's stack
void MIPSTranslator::Refresh(Reg rg)
{
    if(rg >= t0 && rg <= t9)
    {
        RegMap[TempRegs[rg - t0]]->rg = NONE;
        TempRegs[rg - t0] = NULL;
    }
}

//Finds the GP or FP offset of a table item
string MIPSTranslator::address(TableItem *t)
{
    if(RegMap[t]->isGlobal)
        return itos(RegMap[t]->offsetByGp) + "($gp)";
    else
        return itos(RegMap[t]->offsetByFp) + "($fp)";
}


//Scan MiddleCode to generate MIPS code
void MIPSTranslator::translate()
{
    Initialize();

    #ifdef DEBUG
    codes.push_back(string("#Data section"));
    #endif // DEBUG

    //Data section
    codes.push_back(".data");
    //Strings declations
    for(vector<TableItem*>::iterator it = ConstStrs.begin(); it != ConstStrs.end(); it++)
    {
        codes.push_back((*it)->name()+": .asciiz \""+(*it)->paraName[0]+"\"");
    }

    #ifdef DEBUG
    codes.push_back(string(""));
    codes.push_back(string("#Instructions Section"));
    #endif // DEBUG

    //Instructions section
    codes.push_back(".text");

    #ifdef DEBUG
    codes.push_back(string(""));
    codes.push_back(string("#Jump to Main"));
    #endif // DEBUG

    // Generate instructions to jump to the main fucntion
    codes.push_back("jal main");
    //Generate the program exit instructions
    codes.push_back("li $v0, 10");
    codes.push_back("syscall");

    // Generate MIPS instructions for Three address code instruction
    for(vector<midInstr>::iterator it = mc.code.begin(); it != mc.code.end(); it++)
    {

        midInstr t = *it;

        switch(t.op)
        {

            case ADD: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#ADD"));
                #endif // DEBUG

                //constant operands (immediate values)
                if(IsConst(t.src1) && IsConst(t.src2))
                {
                    int tmp = t.src1->value() + t.src2->value();
                    if(RegMap[t.dst]->rg == NONE)
                        TempAlloc(t.dst);

                    // li $xx, 5
                    codes.push_back(string("li ")+GetRegName(RegMap[t.dst]->rg)+", "+itos(tmp));
                }
                //one variable one immediate value
                else if(IsConst(t.src1) || IsConst(t.src2))// addi $xx, $xx, 100
                {
                    int val = IsConst(t.src1) ? t.src1->value() : t.src2->value();
                    TableItem* tsrc = IsConst(t.src1) ? t.src2 : t.src1;
                    if(RegMap[tsrc]->rg == NONE)
                    {
                        Reg r = TempAlloc(tsrc);
                        codes.push_back(string("lw ") + GetRegName(r) + ", " + address(tsrc));
                    }
                    if(RegMap[t.dst]->rg == NONE)
                    {
                        TempAlloc(t.dst);
                        if(RegMap[tsrc]->rg == NONE) // May kick off allocated registers
                        {
                            Reg r = TempAlloc(tsrc);
                            codes.push_back(string("lw ") + GetRegName(r) + ", " + address(tsrc));
                        }
                    }
                    codes.push_back(string("addi " + GetRegName(RegMap[t.dst]->rg) +
                            ", " + GetRegName(RegMap[tsrc]->rg) + ", " + itos(val)));
                }
                //Both operands are variables
                else// add $xx, $xx, $xx
                {
                   //allocate temporary registers for the two source operands and take values from memory
                    if(RegMap[t.src1]->rg == NONE)
                    {
                        Reg r = TempAlloc(t.src1);
                        codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src1));
                    }
                    if(RegMap[t.src2]->rg == NONE)
                    {
                        Reg r = TempAlloc(t.src2);
                        codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src2));
                    }
                    // Allocate a register for the target operand (because it is written directly, lw is not needed)

                    if(RegMap[t.dst]->rg == NONE)
                    {
                        TempAlloc(t.dst);
                        if(RegMap[t.src1]->rg == NONE)
                        {
                            Reg r = TempAlloc(t.src1);
                            codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src1));
                        }
                        if(RegMap[t.src2]->rg == NONE)
                        {
                            Reg r = TempAlloc(t.src2);
                            codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src2));
                            if(RegMap[t.src1]->rg == NONE)
                            {
                                Reg r = TempAlloc(t.src1);
                                codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src1));
                            }
                        }
                    }
                    codes.push_back(string("add ")+GetRegName(RegMap[t.dst]->rg)+", "+
                                GetRegName(RegMap[t.src1]->rg)+", "+GetRegName(RegMap[t.src2]->rg));
                }
                break;
            }

            case SUB: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#SUB"));
                #endif // DEBUG

                if(IsConst(t.src1) && IsConst(t.src2))// t=2-3
                {
                    int tmp = t.src1->value() - t.src2->value();
                    if(RegMap[t.dst]->rg == NONE)
                        TempAlloc(t.dst);
                    // li $xx, 5
                    codes.push_back(string("li ")+GetRegName(RegMap[t.dst]->rg)+", "+itos(tmp));
                }
                else if(IsConst(t.src2))// t = a-2
                {
                    int val = t.src2->value();
                    TableItem* tsrc = t.src1;
                    if(RegMap[tsrc]->rg == NONE)
                    {
                        Reg r = TempAlloc(tsrc);
                        codes.push_back(string("lw ") + GetRegName(r) + ", " + address(tsrc));
                    }
                    if(RegMap[t.dst]->rg == NONE)
                    {
                        TempAlloc(t.dst);
                        if(RegMap[tsrc]->rg == NONE)
                        {
                            Reg r = TempAlloc(tsrc);
                            codes.push_back(string("lw ") + GetRegName(r) + ", " + address(tsrc));
                        }
                    }
                    codes.push_back(string("subi " + GetRegName(RegMap[t.dst]->rg) + ", " + GetRegName(RegMap[tsrc]->rg) + ", " + itos(val)));
                }
                else// sub $xx, $xx, $xx  t = 2 - a or b - a
                {
                    if(RegMap[t.src1]->rg == NONE)
                    {
                        Reg r = TempAlloc(t.src1);
                        if(RegMap[t.src1]->isGlobal)
                            codes.push_back(string("lw ") + GetRegName(r) + ", " + itos(RegMap[t.src1]->offsetByGp) + "($gp)");
                        else
                        {
                            if(IsConst(t.src1))
                                codes.push_back(string("li ") + GetRegName(r) + ", " + itos(t.src1->value())); // li $t0, 2
                            else
                                codes.push_back(string("lw ") + GetRegName(r) + ", " + itos(RegMap[t.src1]->offsetByFp) + "($fp)");
                        }
                    }
                    if(RegMap[t.src2]->rg == NONE)
                    {
                        Reg r = TempAlloc(t.src2);
                        codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src2));
                    }
                    if(RegMap[t.dst]->rg == NONE)
                    {
                        TempAlloc(t.dst);
                        if(RegMap[t.src2]->rg == NONE)
                        {
                            Reg r = TempAlloc(t.src2);
                            codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src2));
                        }
                        if(RegMap[t.src1]->rg == NONE)
                        {
                            Reg r = TempAlloc(t.src1);
                            if(RegMap[t.src1]->isGlobal)
                                codes.push_back(string("lw ") + GetRegName(r) + ", " + itos(RegMap[t.src1]->offsetByGp) + "($gp)");
                            else
                            {
                                if(IsConst(t.src1))
                                    codes.push_back(string("li ") + GetRegName(r) + ", " + itos(t.src1->value())); // li $t0, 2
                                else
                                    codes.push_back(string("lw ") + GetRegName(r) + ", " + itos(RegMap[t.src1]->offsetByFp) + "($fp)");
                            }
                            if(RegMap[t.src2]->rg == NONE)
                            {
                                Reg r = TempAlloc(t.src2);
                                codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src2));
                            }
                        }
                    }
                    codes.push_back(string("sub ")+GetRegName(RegMap[t.dst]->rg)+", "+
                                GetRegName(RegMap[t.src1]->rg)+", "+GetRegName(RegMap[t.src2]->rg));
                }
                break;
            }

            case MUL: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#MUL"));
                #endif // DEBUG

                if(IsConst(t.src1) && IsConst(t.src2))// t=2*3
                {
                    int tmp = t.src1->value() * t.src2->value();
                    if(RegMap[t.dst]->rg == NONE)
                        TempAlloc(t.dst);
                    // li $xx, 6
                    codes.push_back(string("li ")+GetRegName(RegMap[t.dst]->rg)+", "+itos(tmp));
                }
                else if(IsConst(t.src1) || IsConst(t.src2))
                {
                    int val = IsConst(t.src1) ? t.src1->value() : t.src2->value();
                    TableItem* tsrc = IsConst(t.src1) ? t.src2 : t.src1;
                    if(RegMap[tsrc]->rg == NONE)
                    {
                        Reg r = TempAlloc(tsrc);
                        codes.push_back(string("lw ") + GetRegName(r) + ", " + address(tsrc));
                    }
                    if(RegMap[t.dst]->rg == NONE)
                    {
                        TempAlloc(t.dst);
                        if(RegMap[tsrc]->rg == NONE)
                        {
                            Reg r = TempAlloc(tsrc);
                            codes.push_back(string("lw ") + GetRegName(r) + ", " + address(tsrc));
                        }
                    }
                    codes.push_back(string("mulo ") + GetRegName(RegMap[t.dst]->rg) + ", " +
                                    GetRegName(RegMap[tsrc]->rg) + ", " + itos(val));
                }
                else
                {
                    if(RegMap[t.src1]->rg == NONE)
                    {
                        Reg r = TempAlloc(t.src1);
                        codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src1));
                    }
                    if(RegMap[t.src2]->rg == NONE)
                    {
                        Reg r = TempAlloc(t.src2);
                        codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src2));
                    }
                    if(RegMap[t.dst]->rg == NONE)
                    {
                        TempAlloc(t.dst);
                        if(RegMap[t.src1]->rg == NONE)
                        {
                            Reg r = TempAlloc(t.src1);
                            codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src1));
                        }
                        if(RegMap[t.src2]->rg == NONE)
                        {
                            Reg r = TempAlloc(t.src2);
                            codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src2));
                            if(RegMap[t.src1]->rg == NONE)
                            {
                                Reg r = TempAlloc(t.src1);
                                codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src1));
                            }
                        }
                    }
                    codes.push_back(string("mulo ")+GetRegName(RegMap[t.dst]->rg)+", "+
                            GetRegName(RegMap[t.src1]->rg)+", "+GetRegName(RegMap[t.src2]->rg));
                }
                break;
            }

            case DIV: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#DIV"));
                #endif // DEBUG

                if(IsConst(t.src1) && IsConst(t.src2))// t=2/3
                {
                    int tmp = t.src1->value() / t.src2->value();
                    if(RegMap[t.dst]->rg == NONE)
                        TempAlloc(t.dst);
                    // li $xx, 0
                    codes.push_back(string("li ")+GetRegName(RegMap[t.dst]->rg)+", "+itos(tmp));
                }
                else if(IsConst(t.src2))// t = a/2
                {
                    int val = t.src2->value();
                    TableItem* tsrc = t.src1;
                    if(RegMap[tsrc]->rg == NONE)
                    {
                        Reg r = TempAlloc(tsrc);
                        codes.push_back(string("lw ") + GetRegName(r) + ", " + address(tsrc));
                    }
                    if(RegMap[t.dst]->rg == NONE)
                    {
                        TempAlloc(t.dst);
                        if(RegMap[tsrc]->rg == NONE)
                        {
                            Reg r = TempAlloc(tsrc);
                            codes.push_back(string("lw ") + GetRegName(r) + ", " + address(tsrc));
                        }
                    }
                    codes.push_back(string("div ") + GetRegName(RegMap[t.dst]->rg) + ", " +
                                GetRegName(RegMap[tsrc]->rg) + ", " + itos(val));
                }
                else// t = 2 / a or b / a
                {
                    if(RegMap[t.src1]->rg == NONE)
                    {
                        Reg r = TempAlloc(t.src1);
                        if(RegMap[t.src1]->isGlobal)
                            codes.push_back(string("lw ") + GetRegName(r) + ", " + itos(RegMap[t.src1]->offsetByGp) + "($gp)");
                        else
                        {
                            if(IsConst(t.src1))
                                codes.push_back(string("li ") + GetRegName(r)+", "+itos(t.src1->value())); // li $t0, 2
                            else
                                codes.push_back(string("lw ") + GetRegName(r) + ", " + itos(RegMap[t.src1]->offsetByFp) + "($fp)");
                        }
                    }
                    if(RegMap[t.src2]->rg == NONE)
                    {
                        Reg r = TempAlloc(t.src2);
                        codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src2));
                    }
                    if(RegMap[t.dst]->rg == NONE)
                    {
                        TempAlloc(t.dst);
                        if(RegMap[t.src2]->rg == NONE)
                        {
                            Reg r = TempAlloc(t.src2);
                            codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src2));
                        }
                        if(RegMap[t.src1]->rg == NONE)
                        {
                            Reg r = TempAlloc(t.src1);
                            if(RegMap[t.src1]->isGlobal)
                                codes.push_back(string("lw ") + GetRegName(r) + ", " + itos(RegMap[t.src1]->offsetByGp) + "($gp)");
                            else
                            {
                                if(IsConst(t.src1))
                                    codes.push_back(string("li ") + GetRegName(r)+", "+itos(t.src1->value())); // li $t0, 2
                                else
                                    codes.push_back(string("lw ") + GetRegName(r) + ", " + itos(RegMap[t.src1]->offsetByFp) + "($fp)");
                            }
                            if(RegMap[t.src2]->rg == NONE)
                            {
                                Reg r = TempAlloc(t.src2);
                                codes.push_back(string("lw ") + GetRegName(r) + ", " + address(t.src2));
                            }
                        }
                    }
                    codes.push_back(string("div ")+GetRegName(RegMap[t.dst]->rg)+", "+
                        GetRegName(RegMap[t.src1]->rg)+", "+GetRegName(RegMap[t.src2]->rg));
                }
                break;
            }



            case ASSIGN: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#ASSIGN"));
                #endif // DEBUG

                if(RegMap[t.dst]->rg == NONE)
                    TempAlloc(t.dst);
                if(IsConst(t.src1))// li $t0, 5   t = 5
                    codes.push_back(string("li ")+GetRegName(RegMap[t.dst]->rg)+", "+itos(t.src1->value()));
                else // move $t0, $t1 or lw $t0, xx($xp)
                {
                    if(RegMap[t.src1]->rg == NONE)
                        codes.push_back(string("lw ")+GetRegName(RegMap[t.dst]->rg)+", "+address(t.src1));
                    else
                        codes.push_back(string("move ")+GetRegName(RegMap[t.dst]->rg)+", "+GetRegName(RegMap[t.src1]->rg));
                }
                break;
            }

            case NEG: {// NEG t1 t2

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#NEG"));
                #endif // DEBUG

                if(IsConst(t.src1))
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("li ")+GetRegName(RegMap[t.src1]->rg)+", "+itos(t.src1->value()));
                }
                else if(RegMap[t.src1]->rg == NONE)
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src1]->rg)+", "+address(t.src1));
                }
                if(RegMap[t.dst]->rg == NONE)
                {
                    TempAlloc(t.dst);
                    if(!IsConst(t.src1) && RegMap[t.src1]->rg == NONE)
                    {
                        TempAlloc(t.src1);
                        codes.push_back(string("lw ")+GetRegName(RegMap[t.src1]->rg)+", "+address(t.src1));
                    }
                }
                codes.push_back(string("neg ")+GetRegName(RegMap[t.dst]->rg)+", "+GetRegName(RegMap[t.src1]->rg));
                break;
            }

            case ASSIGN_ARR: { // a[2] = t


                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#ASSIGN_ARR"));
                #endif // DEBUG

                if(IsConst(t.src2))
                {
                    TempAlloc(t.src2);
                    codes.push_back(string("li ")+GetRegName(RegMap[t.src2]->rg)+", "+itos(t.src2->value()));
                }
                else if(RegMap[t.src2]->rg == NONE)
                {
                    TempAlloc(t.src2);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src2]->rg)+", "+address(t.src2));
                }


                if(IsConst(t.src1))
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("li ")+GetRegName(RegMap[t.src1]->rg)+", "+itos(t.src1->value()));
                }
                else if(RegMap[t.src1]->rg == NONE)
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src1]->rg)+", "+address(t.src1));
                }


                if(!IsConst(t.src2) && RegMap[t.src2]->rg == NONE)
                {
                    TempAlloc(t.src2);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src2]->rg)+", "+address(t.src2));
                }
                codes.push_back(string("sll $at, ") + GetRegName(RegMap[t.src1]->rg) + ", 2");

                if(RegMap[t.dst]->isGlobal)
                {
                    codes.push_back(string("add $at, $at, $gp"));
                    codes.push_back(string("sw ") + GetRegName(RegMap[t.src2]->rg) + ", " +
                    itos(RegMap[t.dst]->offsetByGp)+"($at)");
                }
                else
                {
                    codes.push_back(string("add $at, $at, $fp"));
                    codes.push_back(string("sw ") + GetRegName(RegMap[t.src2]->rg) + ", " +
                    itos(RegMap[t.dst]->offsetByFp)+"($at)");
                }
                break;
            }

            case GET_ARR: {//t = a[x]

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#GET_ARR"));
                #endif // DEBUG

                if(RegMap[t.dst]->rg == NONE)
                    TempAlloc(t.dst);
                if(IsConst(t.src2))
                {
                    TempAlloc(t.src2);
                    codes.push_back(string("li ")+GetRegName(RegMap[t.src2]->rg)+", "+itos(t.src2->value()));
                }
                else if(RegMap[t.src2]->rg == NONE)
                {
                    TempAlloc(t.src2);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src2]->rg)+", "+address(t.src2));
                }
                if(RegMap[t.dst]->rg == NONE)
                    TempAlloc(t.dst);
                codes.push_back(string("sll $at, ") + GetRegName(RegMap[t.src2]->rg) + ", 2");
                if(RegMap[t.src1]->isGlobal)
                {
                    codes.push_back(string("add $at, $at, $gp"));// + GetRegName(RegMap[t.src2]->rg) + ", " + GetRegName(RegMap[t.src2]->rg) + ", $gp");
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.dst]->rg)+", "+
                    itos(RegMap[t.src1]->offsetByGp)+"($at)");//+GetRegName(RegMap[t.src2]->rg)+")");
                }
                else
                {
                    codes.push_back(string("add $at, $at, $fp"));// + GetRegName(RegMap[t.src2]->rg) + ", " + GetRegName(RegMap[t.src2]->rg) + ", $fp");
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.dst]->rg)+", "+
                    itos(RegMap[t.src1]->offsetByFp)+"($at)");//+GetRegName(RegMap[t.src2]->rg)+")");
                }
                break;
            }


            case FUNC: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#FUNC"));
                #endif // DEBUG

                codes.push_back(t.dst->name()+":");   // The function entry
                // The stack space of the parameter part is developed by the caller, so the stack space developed here does not include parameters
                int tosub = RegMap[t.dst]->stackSize - 4*t.dst->paramCount();
                codes.push_back(string("subi $sp, $sp, ")+itos(tosub));
                if(t.dst->name()!="main")
                {
                    // store $ra and $fp
                    codes.push_back(string("sw $ra, ")+itos(tosub-4)+"($sp)");
                    codes.push_back(string("sw $fp, ")+itos(tosub-8)+"($sp)");
                    codes.push_back(string("move $fp, $sp"));
                    // store $s0-$s7 if necessary
                    for(vector<Reg>::iterator it = RegMap[t.dst]->funcUsed.begin(); it != RegMap[t.dst]->funcUsed.end(); it++)
                    {
                        codes.push_back(string("sw ") + GetRegName(*it) + ", " +
                        itos(tosub - 4 * (3 + it - RegMap[t.dst]->funcUsed.begin())) + "($fp)");
                    }
                }
                else
                {
                    codes.push_back(string("sw $ra, ")+itos(tosub-4)+"($sp)");
                    codes.push_back(string("move $fp, $sp"));
                }
                break;
            }

            case PARA: {
                break; // Temporary parameters are passed through the stack, without register allocation, so there is no need to do anything
            }

            case PUSH: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#PUSH"));
                #endif // DEBUG

                codes.push_back(string("subi $sp, $sp, 4"));
                if(IsConst(t.dst))// PUSH 2
                {
                    TempAlloc(t.dst);
                    codes.push_back(string("li ") + GetRegName(RegMap[t.dst]->rg) + ", " + itos(t.dst->value()));
                    codes.push_back(string("sw ") + GetRegName(RegMap[t.dst]->rg) + ", " + "0($sp)");
                    Refresh(RegMap[t.dst]->rg);
                }
                else// push t1
                {
                    if(RegMap[t.dst]->rg == NONE)
                    {
                        TempAlloc(t.dst);
                        codes.push_back(string("lw ")+GetRegName(RegMap[t.dst]->rg)+", "+address(t.dst));
                        codes.push_back(string("sw ")+GetRegName(RegMap[t.dst]->rg)+", 0($sp)");
                        Refresh(RegMap[t.dst]->rg);
                    }
                    else
                    {
                        codes.push_back(string("sw ")+GetRegName(RegMap[t.dst]->rg)+", 0($sp)");
                    }
                }
                break;
            }

            case CALL: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#CALL"));
                #endif // DEBUG

                TempRefresh();
                codes.push_back(string("jal ")+t.dst->name());
                break;
            }

            case RET: {// RET t; or RET;

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#RET"));
                #endif // DEBUG

                if(t.dst != NULL)
                {
                    if(IsConst(t.dst))
                        codes.push_back(string("li $v0, ")+itos(t.dst->value()));
                    else if(RegMap[t.dst]->rg == NONE)
                        codes.push_back(string("lw $v0, ")+address(t.dst));
                    else
                        codes.push_back(string("move $v0, ")+GetRegName(RegMap[t.dst]->rg));
                }
                break;
            }

            case GET_RET: {//GET_RET t means t gets $v0

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#GET_RET"));
                #endif // DEBUG

                if(RegMap[t.dst]->rg == NONE)
                    codes.push_back(string("sw $v0, ")+address(t.dst));
                else
                    codes.push_back(string("move ")+GetRegName(RegMap[t.dst]->rg)+", $v0");
                break;
            }

            case END_FUNC: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#END_FUNC"));
                #endif // DEBUG

                int tosub = RegMap[t.dst]->stackSize - 4*t.dst->paramCount();
                codes.push_back(string("lw $ra, ")+itos(tosub-4)+"($sp)");
                if(t.dst->name()!="main")
                {
                    TempRefresh();
                    // restore $ra and $fp
                    codes.push_back(string("lw $fp, ")+itos(tosub-8)+"($sp)");
                    // restore $s0-$s7 if necessary
                    for(vector<Reg>::iterator it = RegMap[t.dst]->funcUsed.begin(); it != RegMap[t.dst]->funcUsed.end(); it++)
                    {
                        codes.push_back(string("lw ") + GetRegName(*it) + ", " +
                        itos(tosub - 4 * (3 + it - RegMap[t.dst]->funcUsed.begin())) + "($sp)");
                    }
                }
                codes.push_back(string("addi $sp, $sp, ")+itos(RegMap[t.dst]->stackSize));
                codes.push_back(string("jr $ra"));
                break;
            }



            case SETL: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#SETL"));
                #endif // DEBUG

                TempRefresh();
                codes.push_back(string("Label_")+t.dst->name()+":"); // The label name is Label_txx
                break;
            }

            case JMP: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#JMP"));
                #endif // DEBUG

                TempRefresh();
                codes.push_back(string("j ")+"Label_"+t.dst->name());// j Label_txx
                break;
            }



            case BEQ: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#BEQ"));
                #endif // DEBUG

                if(IsConst(t.src1))
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("li ")+GetRegName(RegMap[t.src1]->rg)+", "+itos(t.src1->value()));
                }
                else if(RegMap[t.src1]->rg == NONE)
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src1]->rg)+", "+address(t.src1));
                }
                if(IsConst(t.src2))
                {
                    TempAlloc(t.src2);
                    codes.push_back(string("li ")+GetRegName(RegMap[t.src2]->rg)+", "+itos(t.src2->value()));
                }
                else if(RegMap[t.src2]->rg == NONE)
                {
                    TempAlloc(t.src2);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src2]->rg)+", "+address(t.src2));
                }
                if(!IsConst(t.src1) && RegMap[t.src1]->rg == NONE)
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src1]->rg)+", "+address(t.src1));
                }
                Reg t1 = RegMap[t.src1]->rg;
                Reg t2 = RegMap[t.src2]->rg;
                TempRefresh();
                codes.push_back(string("beq ")+GetRegName(t1)+", "+GetRegName(t2)+", Label_"+t.dst->name());
                break;
            }

            case BNE: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#BNE"));
                #endif // DEBUG

                if(IsConst(t.src1))
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("li ")+GetRegName(RegMap[t.src1]->rg)+", "+itos(t.src1->value()));
                }
                else if(RegMap[t.src1]->rg == NONE)
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src1]->rg)+", "+address(t.src1));
                }
                if(IsConst(t.src2))
                {
                    TempAlloc(t.src2);
                    codes.push_back(string("li ")+GetRegName(RegMap[t.src2]->rg)+", "+itos(t.src2->value()));
                }
                else if(RegMap[t.src2]->rg == NONE)
                {
                    TempAlloc(t.src2);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src2]->rg)+", "+address(t.src2));
                }
                if(!IsConst(t.src1) && RegMap[t.src1]->rg == NONE)
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src1]->rg)+", "+address(t.src1));
                }
                Reg t1 = RegMap[t.src1]->rg;
                Reg t2 = RegMap[t.src2]->rg;
                TempRefresh();
                codes.push_back(string("bne ")+GetRegName(t1)+", "+GetRegName(t2)+", Label_"+t.dst->name());
                break;
            }

            case BGEZ: { // BGEZ LABEL src1  bgez $s0, label

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#BGEZ"));
                #endif // DEBUG

                if(IsConst(t.src1))
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("li ")+GetRegName(RegMap[t.src1]->rg)+", "+itos(t.src1->value()));
                }
                else if(RegMap[t.src1]->rg == NONE)
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src1]->rg)+", "+address(t.src1));
                }
                Reg t1 = RegMap[t.src1]->rg;
                TempRefresh();
                codes.push_back(string("bgez ")+GetRegName(t1)+", Label_"+t.dst->name());
                break;
            }

            case BGTZ: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#BGTZ"));
                #endif // DEBUG

                if(IsConst(t.src1))
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("li ")+GetRegName(RegMap[t.src1]->rg)+", "+itos(t.src1->value()));
                }
                else if(RegMap[t.src1]->rg == NONE)
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src1]->rg)+", "+address(t.src1));
                }
                Reg t1 = RegMap[t.src1]->rg;
                TempRefresh();
                codes.push_back(string("bgtz ")+GetRegName(t1)+", Label_"+t.dst->name());
                break;
            }

            case BLEZ: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#BLEZ"));
                #endif // DEBUG

                if(IsConst(t.src1))
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("li ")+GetRegName(RegMap[t.src1]->rg)+", "+itos(t.src1->value()));
                }
                else if(RegMap[t.src1]->rg == NONE)
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src1]->rg)+", "+address(t.src1));
                }
                Reg t1 = RegMap[t.src1]->rg;
                TempRefresh();
                codes.push_back(string("blez ")+GetRegName(t1)+", Label_"+t.dst->name());
                break;
            }

            case BLTZ: {

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#BLTZ"));
                #endif // DEBUG

                if(IsConst(t.src1))
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("li ")+GetRegName(RegMap[t.src1]->rg)+", "+itos(t.src1->value()));
                }
                else if(RegMap[t.src1]->rg == NONE)
                {
                    TempAlloc(t.src1);
                    codes.push_back(string("lw ")+GetRegName(RegMap[t.src1]->rg)+", "+address(t.src1));
                }
                Reg t1 = RegMap[t.src1]->rg;
                TempRefresh();
                codes.push_back(string("bltz ")+GetRegName(t1)+", Label_"+t.dst->name());
                break;
            }



            case WRITE: {// WRITE dst

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#WRITE"));
                #endif // DEBUG

                if(IsConst(t.dst))
                {
                    codes.push_back(string("li $a0, ")+itos(t.dst->value()));
                    if(t.dst->type() == CONST_INT)
                        codes.push_back(string("li $v0, 1"));//write 2
                    else
                        codes.push_back(string("li $v0, 11"));//write 'a'
                    codes.push_back(string("syscall"));
                }
                else if(t.dst->type() == CONST_STR)  // write "hello world"
                {
                    codes.push_back(string("la $a0, ")+t.dst->name());
                    codes.push_back(string("li $v0, 4"));
                    codes.push_back(string("syscall"));
                }
                else if(t.dst->type() == CHAR) // char a = 'a' + 2; write a (it's 'c')
                {
                    if(RegMap[t.dst]->rg == NONE)
                        codes.push_back(string("lw $a0, ")+address(t.dst));
                    else
                        codes.push_back(string("move $a0, ")+GetRegName(RegMap[t.dst]->rg));
                    codes.push_back(string("li $v0, 11"));
                    codes.push_back(string("syscall"));
                }
                else if(IsArray(t.dst))  // The output of the array
                {

                    if(RegMap[t.dst]->isGlobal)
                        codes.push_back(string("addi $a1, $fp, ")+itos(RegMap[t.dst]->offsetByGp));
                    else
                        codes.push_back(string("addi $a1, $fp, ")+itos(RegMap[t.dst]->offsetByFp));

                    codes.push_back(string("addi $a2, $a1, ")+itos(4*t.dst->length()));
                    codes.push_back(string("Array_Print_")+t.dst->name()+":");
                    codes.push_back(string("lw $a0, 0($a1)"));

                    if(t.dst->type() == INT_ARR)
                        codes.push_back(string("li $v0, 1"));
                    else
                        codes.push_back(string("li $v0, 11"));

                    codes.push_back(string("syscall"));
                    codes.push_back(string("addi $a1, $a1, 4"));
                    codes.push_back(string("bne $a1, $a2, Array_Print_")+t.dst->name());
                }
                else //The rest of the output is treated as integers
                {
                    if(RegMap[t.dst]->rg == NONE)
                        codes.push_back(string("lw $a0, ")+address(t.dst));
                    else
                        codes.push_back(string("move $a0, ")+GetRegName(RegMap[t.dst]->rg));
                    codes.push_back(string("li $v0, 1"));
                    codes.push_back(string("syscall"));
                }
                break;
            }

            case READ: {//READ dst

                #ifdef DEBUG
                codes.push_back(string(""));
                codes.push_back(string("#READ"));
                #endif // DEBUG

                if(t.dst->type() == INT)
                {
                    codes.push_back(string("li $v0, 5"));
                    codes.push_back(string("syscall"));
                    if(RegMap[t.dst]->rg == NONE)
                        codes.push_back(string("sw $v0, ")+address(t.dst));
                    else
                        codes.push_back(string("move ")+GetRegName(RegMap[t.dst]->rg)+", $v0");
                }
                else if(t.dst->type() == CHAR)
                {
                    codes.push_back(string("li $v0, 12"));
                    codes.push_back(string("syscall"));
                    if(RegMap[t.dst]->rg == NONE)
                        codes.push_back(string("sw $v0, ")+address(t.dst));
                    else
                        codes.push_back(string("move ")+GetRegName(RegMap[t.dst]->rg)+", $v0");
                }
                break;
            }


            case END_PROC: {

                 #ifdef DEBUG
                 codes.push_back(string(""));
                 codes.push_back(string("#END_PROC"));
                 #endif // DEBUG

                codes.push_back(string("lw $ra, ")+itos(RegMap[t.dst]->stackSize-4)+"($sp)");
                codes.push_back(string("addi $sp, $sp, ")+itos(RegMap[t.dst]->stackSize));
                codes.push_back(string("jr $ra"));
                break;
            }

            default: break;
        }
    }
}



