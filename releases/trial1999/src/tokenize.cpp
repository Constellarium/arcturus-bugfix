// tokenize.cpp - Tokenize (0040A920-0040AC8F), the word splitter that
// CResMgr::RunScript, CScript::Load and CMacroScript::Load all call.

#include "Common.h"
#include <ctype.h>
#include "Tokenize.h"

enum { IN_QUOTE = 0, IN_WORD = 1, BETWEEN = 2 };

void Tokenize(std::vector<std::string>& words, const std::string& line)
{
    char buf[1024];
    int len = 0;
    int state = IN_WORD;
    int length = (int)line.size();
    int i = 0;

    words.erase(words.begin(), words.end());

    for (i = 0; i < length; i++)
    {
        char c = line.c_str()[i];

        if (state == IN_QUOTE)
        {
            if (c == '"')
            {
                buf[len] = 0;
                words.push_back(std::string(buf));
                state = BETWEEN;
                len = 0;
            }
            else
            {
                buf[len++] = c;
            }
        }
        else if (state == IN_WORD)
        {
            // A comment ends the line. A word that is still being read
            // is dropped with it ("go 5//x" gives "go" only).
            if (c == '/' && line.c_str()[i + 1] == '/')
                return;
            if (isspace((unsigned char)c) && c >= 0)
            {
                if (i != 0)
                {
                    buf[len] = 0;
                    words.push_back(std::string(buf));
                    len = 0;
                }
                state = BETWEEN;
                continue;
            }
            if (c == '"')
            {
                len = 0;
                state = IN_QUOTE;
            }
            else
            {
                buf[len++] = c;
            }
        }
        else
        {
            // BETWEEN: skip white space; anything else starts a word and
            // is looked at again in that state.
            if (isspace((unsigned char)c) && c >= 0)
                continue;
            state = IN_WORD;
            i--;
        }
    }

    // A word that runs to the end of the line.
    if (state != BETWEEN && i != 0)
    {
        buf[len] = 0;
        words.push_back(std::string(buf));
    }
}

// 0040ACA0: lower case every upper case letter of every word.
void ToLowerAll(std::vector<std::string>& words)
{
    for (unsigned int i = 0; i < words.size(); i++)
    {
        std::string& word = words[i];
        for (unsigned int j = 0; j < word.size(); j++)
        {
            if (isupper((unsigned char)word[j]))
                word[j] = (char)(word[j] + ' ');
        }
    }
}
