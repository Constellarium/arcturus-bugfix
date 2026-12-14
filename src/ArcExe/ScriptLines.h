// ScriptLines.h - CIfStack, a script runner's if/else nesting stack.

#ifndef ARC_SCRIPTLINES_H
#define ARC_SCRIPTLINES_H

#include <stack>

// Every scripted object keeps one of these. RunScript pushes each `if` or
// `elseif` result, reads it back with top(), and pops it on `endif`.
// The name of this header is misleading: the stack holds branch results,
// not the object's script lines.
typedef std::stack<int> CIfStack;

#endif // ARC_SCRIPTLINES_H
