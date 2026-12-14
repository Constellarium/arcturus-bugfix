// tokenize.cpp - Tokenize (0040AB40 (trial 0040A920)-0040AC8F), the word splitter that
// CResMgr::RunScript, CScript::Load and CMacroScript::Load all call.

#include <ctype.h>             // Beta: no Common.h here (see Tokenize.h)
#include "Tokenize.h"

// adapted from src/ArcExe ui_rsa.cpp (evidence: 0040AB40) CTokenizer::Tokenize: the same switch on
// the state (cases in the order 0, 2, 1) over the Beta's vector-derived CTokenizer
// (`words` is *this, not m_words). 357 -> 23 differences at 0040AB40; what is left is the
// first push_back (case 1): the Beta calls insert(end, x) out of line (0040B130), this build
// inlines it to insert(end, 1, x) - inline budget; insert() spellings move the budget to
// the erase instead (findings.md).
void CTokenizer::Tokenize(const std::string& line)
{
    std::vector<std::string>& words = *this;
    int len = line.size();
    int quoted = 0;                 // set, never read
    char buffer[1024];
    int count = 0;                  // bytes in `buffer`
    int state = 1;

    words.erase(words.begin(), words.end());

    // BUG-RSA-010: `buffer` has 1024 bytes and nothing checks `count`.
    for (int i = 0; i < len; i++)
    {
        switch (state)
        {
        case 0:     // inside quotes: only a closing quote ends the word
            if (line[i] == '"')
            {
                buffer[count] = 0;
                words.push_back(std::string(buffer));
                state = 2;
                count = 0;
            }
            else
            {
                buffer[count] = line[i];
                count++;
            }
            break;

        case 2:     // between words: the first non-space starts a word,
                    // and is read again in state 1
            if (!isspace(line[i]) || line[i] < 0)
            {
                state = 1;
                i--;
            }
            break;

        case 1:     // inside a word
            // BUG-RSA-012: the comment check runs at every position, so
            // "//" in the middle of a word also ends the line. It also
            // returns at once, so the word before the "//" is dropped.
            if (line[i] == '/' && line[i + 1] == '/')
                return;
            if (isspace(line[i]) && line[i] >= 0)
            {
                // The test is on the position, not on the word length;
                // it only skips the store for a space at the very start.
                if (i != 0)
                {
                    buffer[count] = 0;
                    words.push_back(std::string(buffer));
                    count = 0;
                }
                state = 2;
            }
            else if (line[i] == '"')
            {
                // BUG-RSA-011: a quote inside a word throws away the
                // bytes collected so far instead of storing them.
                count = 0;
                state = 0;
            }
            else
            {
                buffer[count] = line[i];
                count++;
            }
            break;
        }
    }

    // The last word, unless the line ended between words.
    if (state != 2 && i != 0)
    {
        buffer[count] = 0;
        words.push_back(std::string(buffer));
    }
}

// 0040AEC0 (trial 0040ACA0): lower case every upper case letter of every word.
void CTokenizer::ToLowerAll()
{
    std::vector<std::string>& words = *this;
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
