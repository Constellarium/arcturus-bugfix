// FieldScript.h - the variables and the expression reader of the map script
// (CArcturusFrame::RunScript, field_script.cpp).

#ifndef TRIAL_FIELDSCRIPT_H
#define TRIAL_FIELDSCRIPT_H

#include "Common.h"

// trial 00461320: the value of a script variable. "#gold" is the party's money,
// "#<item>" the count of that item; any other name is looked up in
// g_gameData.m_vars (0 when it was never set).
int __cdecl FieldGetVar(std::string name);
void __cdecl FieldSetVar(std::string name, int value);      // 004675F0 (trial 00461250)
void __cdecl FieldIncVar(std::string name);                 // 00467310 (trial 00460F70)
void __cdecl FieldDecVar(std::string name);                 // 004673C0 (trial 00461020)
void __cdecl FieldAddVar(std::string name, int value);      // 00467470 (trial 004610D0)
void __cdecl FieldSubVar(std::string name, int value);      // 00467530 (trial 00461190)

// 004679A0 (trial 00461530): the next token of an "if" line, from text[*pos]. The codes:
// 0 '>', 1 '=', 2 '<', 3 '!', 4 '&', 5 '|', 6 '(', 7 ')', 8 '+', 9 '-',
// 10 "party", 11 "item", 12 a variable (its value in the token value),
// 13 "!=", 14 a number (in the token value), 15 "if", 16 "elseif",
// 17 end of the line.
int __cdecl FieldGetToken(const char* text, int* pos);
// 00467D10 (trial 004618A0): operand [op operand] with op one of > = < != & |.
int __cdecl FieldParseCompare(const char* text, int* pos);
// 00467E30 (trial 004619D0): !operand, (expression), a number or a variable, and then
// optionally + or - and one more term.
int __cdecl FieldParseOperand(const char* text, int* pos);

#endif // TRIAL_FIELDSCRIPT_H
