// Tokenize.h - the line splitter used by every script reader.
#ifndef TRIAL_TOKENIZE_H
#define TRIAL_TOKENIZE_H

// Beta: the tokenize unit does not include Common.h (it is the one unit where VC6 folds
// std::string::npos to -1; see Common.h).
#pragma warning(disable : 4786)
#include <string>
#include <vector>

// Beta (inferred layout; name from the later game's CTokenizer): the word list is a class
// over the vector, and the splitter and the lower-casing are its members (0040AB40 and
// 0040AEC0 take the list in ecx; every caller builds it with the vector constructor
// 00408E10 and calls Tokenize with one argument).
class CTokenizer : public std::vector<std::string>
{
public:
    // 00408E10: out of line (resmgr.cpp); every caller passes the default allocator.
    CTokenizer(const std::allocator<std::string>& alloc = std::allocator<std::string>());
    // 0040AB40 (trial 0040A920): split `line` into words. Words are separated by white
    // space; a word may be quoted with "...", in which case it may contain spaces and the
    // quotes are dropped. "//" starts a comment, but only where a word would otherwise
    // start or continue (see the note in the body).
    void Tokenize(const std::string& line);
    // 0040AEC0 (trial 0040ACA0): lower case every word.
    void ToLowerAll();
};

#endif
