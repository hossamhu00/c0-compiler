#include "ErrorHandler.h"
using namespace std;

ErrorHandler::ErrorHandler()
{
    MapInit();
}

bool ErrorHandler::IsSuccessful()
{
    return errors.empty();
}


void ErrorHandler::MapInit()
{
    // lexical error
    errorMap[1] = "Invalid integer beginning with [0]: ";
    errorMap[2] = "Invalid character in [const char] statement: ";
    errorMap[3] = "Invalid string with illegal character: ";
    errorMap[4] = "Missing [\"] when analyzing a string: ";
    errorMap[5] = "Unexpected single \'!\' : ";
    errorMap[6] = "Unrecognized token: ";

    // syntax error
    errorMap[7] = "Expected function definition here, Unexpected token: ";
    errorMap[8] = "Missing main function, or your definition is invalid!";
    errorMap[9] = "Unexpected token after main definition: ";
    errorMap[10] = "Expected type(int/char) statement, got: ";
    errorMap[11] = "Unexpected illegal identifier: ";
    errorMap[12] = "Expected a number here, got: ";
    errorMap[13] = "Duplicate definition of identifier: ";
    errorMap[14] = "Expected \',\' or \';\', got: ";
    errorMap[15] = "Expected a character here, got: ";
    errorMap[16] = "Invalid array size: ";
    errorMap[17] = "Expected \']\', got: ";
    errorMap[18] = "Expected \'(\', got: ";
    errorMap[19] = "Expected \')\', got: ";
    errorMap[20] = "Expected \'{\', got: ";
    errorMap[21] = "Expected \'}\', got: ";
    errorMap[22] = "Expected \';\', got: ";
    errorMap[23] = "Should return something in a non-void function: ";
    errorMap[24] = "Should not return anything in a void function: ";
    errorMap[25] = "Undefined identifier: ";
    errorMap[26] = "Invalid reference to: ";
    errorMap[27] = "Parameter count or type mismatches when call function: ";
    errorMap[28] = "Illegal assignment, can't assign this object: ";
    errorMap[29] = "Expected \'=\', got: ";
    errorMap[30] = "Expected \'[\', got: ";
    errorMap[31] = "Expected \'case\', got: ";
    errorMap[32] = "Invalid identifier after \'case\': ";
    errorMap[33] = "The const value after \'case\' must be in same type!";
    errorMap[34] = "Expected \':\', got: ";
    errorMap[35] = "Missing default in \'switch\', got: ";
    errorMap[36] = "Step length of for should not be 0!";
}


//Print Errors
void ErrorHandler::PrintError()
{
    cout<<"\nBuild failed! Errors following:"<<endl;

    for(vector<Error>::iterator p = errors.begin(); p != errors.end(); p++)
    {
        cout<<"line ["<<(*p)._lineNum<<"] "<<(*p).errMsg<<endl;
    }
}


//Record an error
void ErrorHandler::SetError(int lineNum, int errNum, string _errToken)
{
    Error *err = new Error;
    err->_lineNum = lineNum;
    err->errMsg = errorMap[errNum]+_errToken;
    err->errToken = _errToken;
    errors.push_back(*err);
    delete err;
}
