#ifndef GLOBAL_H_INCLUDED
#define GLOBAL_H_INCLUDED

enum TokenType {

    noone,  // belong to nothing
    END,    // end of code
    ERR,    //illegal symbol

    IDENT,      //identifier
    constch,    // Character
    conststr,   //String
    NUM,        //number

    PLUS,   // +
    MINUS,  // -
    TIMES,  // *
    DIVIDE, // /


    EQ,  // ==
    LEQ, // <=
    GEQ, // >=
    GRT, // >
    LES, // <
    NEQ, // !=

    Lpar,   // (
    Rpar,   // )
    Lspar,  // [
    Rspar,  // ]
    Lbrac,  // {
    Rbrac,  // }


    QUO,             // '
    DQUO,            // "
    COMMA,           // ,
    SEMICOLON,       // ;
    COLON,           // :
    GIVEN,           // =


    symconst,
    symint,
    symchar,
    symvoid,
    symmain,
    symif,
    symelse,
    symfor,
    symswitch,
    symcase,
    symdefault,
    symprintf,
    symscanf,
    symreturn
};

enum TableItemType {

    CONST_INT = 150,   //constant integer
    CONST_CHAR,        //constant character
    CONST_STR,         //string literal
    INT,               //integer variable
    CHAR,              //character variable

    INT_ARR,           // integer array
    CHAR_ARR,          //character array

    VOID_FUNC,         //void fucntion
    INT_FUNC,          //function with integer return type
    CHAR_FUNC,         //function with character return type

    TMP,                //temporary variable

    LABEL               //label
};

enum OpCode {

    STR,        // STR a D  Declares an int/char variable/array

    ADD = 100,  // ADD t a b(t = a + b)
    SUB,
    MUL,
    DIV,

    ASSIGN,        // ASSIGN a b does a = b
    NEG,        // NEG a b opcode does a=-b
    ASSIGN_ARR,    // []= a k n    a[k]=n
    GET_ARR,    // ARR_GIV n a k  does   n=a[k]  (stores array element in a temp variable)


    FUNC,       // Function declaration
    PARA,       // PARA a (function parameter definition)
    PUSH,       // PUSH a (Function parameters are pushed onto the stack)
    CALL,       // CALL FUNC (call function FUNC)
    RET,        // RET a does return a
    GET_RET,    //GET_RET a does  a = return value
    END_FUNC,   // End of function



    SETL,       //SET Label: It labels a line (example: Label_t9: )
    JMP,        //JMP LABEL (Unconditional Jump)

    BEQ,        // Branch on Equal
    BNE,        // Branch on Not equal
    BGEZ,       // Branch on Greater than or Equal zero
    BGTZ,       // Branch on Greater than zero
    BLEZ,       // Branch on less than or equal zero
    BLTZ,       // Branch on less than equal

    WRITE,      // WRITE t(printf(t) or printf("string")) const string should be inserted into Symbol table too!
    READ,       // READ t(scanf(t))

    END_PROC,   // End of program


};

enum Reg {
     ZERO = 50,                                 //The zero register, hard-wired to 0
     v0,                                        //Return value register
     a0, a1, a2, a3,                            //Arguments registers
     t0, t1, t2, t3, t4, t5, t6, t7, t8, t9,    //Temporary data registers - not preserved by sybprograms
     s0, s1, s2, s3, s4, s5, s6, s7,            //Saved registers - preserved by sybprograms
     gp,                                        //Global area Pointer
     sp,                                        //Stack pointer
     ra,                                        //Return address
     NONE
};

#endif // GLOBAL_H_INCLUDED

