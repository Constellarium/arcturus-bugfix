// Tokenize.h - the line splitter used by every script reader.
#ifndef TRIAL_TOKENIZE_H
#define TRIAL_TOKENIZE_H

#include "Common.h"

// 0040A920: split `line` into words. Words are separated by white space; a
// word may be quoted with "...", in which case it may contain spaces and
// the quotes are dropped. "//" starts a comment, but only where a word
// would otherwise start or continue (see the note in the body).
void Tokenize(std::vector<std::string>& words, const std::string& line);
// 0040ACA0: lower case every word.
void ToLowerAll(std::vector<std::string>& words);

#endif
