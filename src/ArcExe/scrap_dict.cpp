// scrap_dict.cpp - the diary's scrap dictionary g_scrapDict and its
// loader for diary/scraps.txt.

#include "Common.h"
#include <strstream>
#include "DataFile.h"
#include "Tokenizer.h"
#include "Scrap.h"

CScrapDict g_scrapDict;

// The game-data loader calls this with "diary/".
int CScrapDict::Load(const char* folder)
{
    Parse((std::string(folder) + std::string("scraps.txt")).c_str());
    return 1;
}

// The format (one entry):
//
//   #scrap < Some Place > 1
//   #1
//   text lines of level 1
//   #2
//   text lines of level 2
//   #end
//
// Only "#1" and "#2" start a page; "#3" would be read as a text line.
int CScrapDict::Parse(const char* path)
{
    CTokenizer tokens;
    CDataFile file;
    // The result of Open is not checked: a missing file gives size 0
    // and an empty dictionary.
    file.Open(path, 0);
    int sz = file.Size();
    char* contents = new char[sz + 1];
    file.Read(contents, sz);
    file.Close();
    contents[sz] = 0;

    std::istrstream lines(contents);
    std::string page;
    int i = 1;
    int closeCount = 0;
    int level = 0;
    int n = 0;
    page = "";
    while (lines)
    {
        char line[0x400];
        lines.getline(line, 0x400);
        tokens.Split(line);
        if (tokens.size())
        {
            if (tokens[0] == "#scrap")
            {
                m_scraps[n].name = "";
                m_scraps[n].category = 0;
                i = 1;
                closeCount = 0;
                while (tokens.size() > i)
                {
                    // Every word after the > is a category; the last wins.
                    if (closeCount > 0)
                        m_scraps[n].category = atoi(tokens[i].c_str());
                    if (tokens[i] == "<")
                    {
                        i++;
                        // Bug: a name without a closing ">" runs past the
                        // last word (bug).
                        while (tokens[i] != ">")
                        {
                            if (m_scraps[n].name != "")
                                m_scraps[n].name += " ";
                            m_scraps[n].name += tokens[i];
                            i++;
                        }
                        if (tokens[i] == ">")
                            closeCount++;
                    }
                    i++;
                }
            }
            else if (tokens[0] == "#end")
            {
                m_pages[n].insert(std::pair<int, std::string>(level, std::string(page)));
                page = "";
                level = 0;
                n++;
            }
            else if (tokens[0] == "#1" || tokens[0] == "#2")
            {
                // "#2" stores the level 1 page and starts a new one. "#1"
                // keeps the page, so text between "#scrap" and "#1" opens
                // the level 1 page.
                if (tokens[0] != "#1")
                {
                    m_pages[n].insert(std::pair<int, std::string>(level, std::string(page)));
                    page = "";
                }
                level = atoi(&tokens[0][1]);
            }
            else
            {
                // A text line. The raw line is used, not the words. Its
                // last character, the '\r' of a CR LF file, becomes the
                // space between lines.
                // Bug: with LF line ends the last letter of each line is
                // replaced instead (bug).
                page = page + std::string(line);
                page.replace(page.length() - 1, 1, " ");
            }
        }
    }
    m_count = n;
    delete[] contents;
    contents = 0;
    return 1;
}

// A linear search by name; the diary's <%keyword%> tags use it.
int CScrapDict::Find(std::string name)
{
    std::map<int, CScrap>::iterator it = m_scraps.begin();
    while (it != m_scraps.end())
    {
        int id = it->first;
        CScrap& scrap = it->second;
        if (scrap.name == name)
            return id;
        it++;
    }
    return -1;
}
