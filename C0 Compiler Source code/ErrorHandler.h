#ifndef ERRORHANDLER_H_INCLUDED
#define ERRORHANDLER_H_INCLUDED
#include <iostream>
#include <string>
#include <vector>
#include <map>
using namespace std;

//Error struct
typedef struct _Error {
    int _lineNum;
    string errMsg;
    string errToken;
} Error;


class ErrorHandler {

private:
    vector<Error> errors;
    map<unsigned int, string> errorMap;
    void MapInit();

public:
    bool IsSuccessful();
    void SetError(int lineNum, int errNum, string _errToken);
    void PrintError();
    ErrorHandler();

};

#endif // ERRORHANDLER_H_INCLUDED
