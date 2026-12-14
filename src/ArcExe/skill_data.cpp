// skill_data.cpp - the skill table.
//
// diary/skill.txt is read once at start-up into an array of 0x8C-byte
// SkillTypeInfo records, which the battle and menu code then read by
// index. The file is the twin of magic_data.cpp: the same loader with
// other tags, and Exists in place of IsCooperative.
//


#include "Common.h"
#include <strstream>
#include <string.h>
#include "App.h"
#include "Tokenizer.h"
#include "DataFile.h"
#include "Skill.h"

CSkillMgr g_skillTable;

// Bug: the error box does not stop the lookup; the caller gets
// a pointer outside the array.
SkillTypeInfo* CSkillMgr::GetSkillTypeInfo(int index)
{
    if (index < 0 || index >= m_count)
        ShowError("Error In SkillTypeInfo CSkillMgr :: GetSkillTypeInfo(int index)");
    return &m_records[index];
}

void CSkillMgr::Free()
{
    if (m_records)
    {
        delete[] m_records;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family leaves the pointer as it is after the delete[].
        m_records = 0;
#endif
    }
}

// The name is compared with the first #skill group (the Korean name).
int CSkillMgr::Exists(const char* name)
{
    for (int i = 0; i < m_count; i++)
    {
        if (m_records[i].name == name)
            return 1;
    }
    return 0;
}

// The name is compared with the first #skill group (the Korean name).
int CSkillMgr::Find(const char* name)
{
    for (int i = 0; i < m_count; i++)
    {
        if (m_records[i].name == name)
            return i;
    }
    ShowError("Skill Not Found");
    ShowError(name);
    return -1;
}

#if !defined(ARC_FAMILY_2001)
// The two lists are walked in step, so line k of skill.kr pairs with
// line k of skill.jp. The search stops at the end of the shorter list.
void CSkillMgr::Translate(const char* text, std::vector<std::string>& kr,
                            std::vector<std::string>& jp)
{
    std::vector<std::string>::iterator korean = kr.begin();
    std::vector<std::string>::iterator japanese = jp.begin();
    for (; korean != kr.end() && japanese != jp.end(); korean++, japanese++)
    {
        if (korean->compare(text) == 0)
        {
            m_text = *japanese;
            return;
        }
    }
    m_text = std::string(text);
}
#endif

// Read skill.txt. The file is read twice from memory: a first pass
// counts the "#skill" lines to size the array, the second pass fills
// the records. Each skill is a block of "#tag words..." lines:
//   #skill < Korean name > < English name >
//   #desc  words...          (looked up in skill.kr / skill.jp)
//   #cost, #power, ... one or more numbers
//   #end                     (moves on to the next record)
// The open of skill.txt is not checked. Always returns 1.
//
// Local names: VC6 /Od orders the stack slots by a hash of each local's
// name, so some names below (listOk, tz, fname, k, nameNo, which,
// suffix, bytes, tables, joined) were picked to reproduce the
// original slot order. The hidden count copy that new[] makes takes
// part in the same ordering.
int CSkillMgr::Load(const char* name)
{
    if (m_records)
    {
        ShowError("Skill Already loaded");
        delete[] m_records;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family leaves the pointer as it is after the delete[].
        m_records = 0;
#endif
    }

#if !defined(ARC_FAMILY_2001)
    // The 2001 family reads no skill.kr / skill.jp lists.
    int listOk = 1;                 // set but never read
    std::vector<std::string> tables[2];  // the skill.kr and skill.jp lines
#endif
    CTokenizer tz;
    CDataFile file;
    int cur = 0;                    // the record being filled

    file.Open(name, 0);
    int bytes = file.Size();
    char* contents = new char[bytes + 1];
    file.Read(contents, bytes);
    file.Close();
    contents[bytes] = 0;

#if !defined(ARC_FAMILY_2001)
    // The list file names: cut after the first '.' and append "kr" and "jp",
    // so diary/skill.txt gives diary/skill.kr and diary/skill.jp.
    char fname[2][256];
    strcpy(fname[0], name);
    strcpy(fname[1], name);
    char* suffix = strchr(name, '.');
    if (suffix)
    {
        fname[0][suffix - name + 1] = 0;
        fname[1][suffix - name + 1] = 0;
        strcat(fname[0], "kr");
#if defined(ARC_RELEASE_CHINA)
        // China uses "ch".
        strcat(fname[1], "ch");
#else
        strcat(fname[1], "jp");
#endif
    }

    int which;
    for (which = 0; which < 2; which++)
    {
        if (file.Open(fname[which], 0))
        {
            bytes = file.Size();
            char* textBuf = new char[bytes + 1];
            file.Read(textBuf, bytes);
            file.Close();
            textBuf[bytes] = 0;

            std::istrstream in(textBuf);
            tables[which].clear();
            while (in)
            {
                char line[1000];
                in.getline(line, 1000);
                // Cut the line at a carriage return (a '\r' in the first
                // column is kept, as in CTextRes). Empty lines are kept too,
                // so the two files stay in step line by line.
                char* p = line;
                while (*p++)
                {
                    if (*p == '\r')
                        *p = 0;
                }
                tables[which].push_back(std::string(line));
            }
            delete textBuf;
            textBuf = 0;
        }
        else
        {
            listOk = 0;
        }
    }
#endif

    std::istrstream src(contents);
    std::istrstream counter(contents);
    int k = 1;
    int nameNo = 0;

    // Pass 1: count the skills.
    m_count = 0;
    while (counter)
    {
        tz.ReadLine(counter);
        if (tz.size())
            m_count = tz[0] == "#skill" ? m_count + 1 : m_count;
    }

    // Bug: tags after the last #end write the record past the
    // end of this array.
    m_records = new SkillTypeInfo[m_count];

    // Pass 2: fill the records.
    // Bug: this pass reads lines of at most 255 characters,
    // pass 1 up to 1023; a longer line ends the load early.
    // Bug: the tags read their words without checking how many
    // the line has.
    while (src)
    {
        std::string kname;
        std::string ename;
        char text[256];
        src.getline(text, 256);
        tz.Split(std::string(text));
        if (tz.size())
        {
            if (tz[0] == "#skill")
            {
                // The words between the first "<" and ">" make the name,
                // the words of the second pair the English name. A
                // missing ">" reads past the words (bug).
                k = 1;
                nameNo = 0;
                while (tz.size() > k)
                {
                    if (tz[k] == "<")
                    {
                        k++;
                        while (tz[k] != ">")
                        {
                            if (nameNo == 0)
                            {
                                if (kname != "")
                                    kname += " ";
                                kname += tz[k];
                            }
                            else
                            {
                                if (ename != "")
                                    ename += " ";
                                ename += tz[k];
                            }
                            k++;
                        }
                        if (tz[k] == ">")
                            nameNo++;
                    }
                    k++;
                }
                m_records[cur].name = kname;
                m_records[cur].engName = ename;
            }
            else if (tz[0] == "#end")
            {
                cur++;
            }
            else if (tz[0] == "#desc")
            {
                // Join the words with single spaces, blank the last
                // space (the string keeps its length), then swap in the
                // Japanese line if skill.kr has this one.
                std::string joined("");
                for (int i = 1; i < tz.size(); i++)
#if defined(ARC_FAMILY_2001)
                    // In the 2001 family the space goes in front of each
                    // word, and the string(" ") is built in the caller
                    // before the call to operator+(string, string).
                    joined += std::string(" ") + tz[i];
#else
                    joined += tz[i] + " ";
#endif
#if defined(ARC_FAMILY_2001)
                // The 2001 family keeps the joined text as it is (it
                // starts with a space; nothing is cut and there is no lookup).
                m_records[cur].desc = joined;
#else
                bytes = joined.size();
                if (bytes > 0)
                    joined[bytes - 1] = 0;
                Translate(joined.c_str(), tables[0], tables[1]);
                m_records[cur].desc = m_text;
#endif
            }
            else if (tz[0] == "#usetype")
            {
                if (tz.size() < 2)
                    m_records[cur].useType = 0;
                else
                    m_records[cur].useType = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#cost")
            {
                if (tz.size() < 2)
                {
                    m_records[cur].cost[0] = 0;
                    m_records[cur].cost[1] = 0;
                    m_records[cur].cost[2] = 0;
                }
                else
                {
                    m_records[cur].cost[0] = atoi(tz[1].c_str());
                    m_records[cur].cost[1] = atoi(tz[2].c_str());
                    m_records[cur].cost[2] = atoi(tz[3].c_str());
                }
            }
            else if (tz[0] == "#power")
            {
                if (tz[1][0] == '+')
                    m_records[cur].powerSign = 0;
                else
                    m_records[cur].powerSign = 1;
                m_records[cur].power = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#targettype")
            {
                m_records[cur].targetType = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#effect")
            {
                m_records[cur].effect[0] = atoi(tz[1].c_str());
                m_records[cur].effect[1] = atoi(tz[2].c_str());
                m_records[cur].effect[2] = atoi(tz[3].c_str());
                m_records[cur].effect[3] = atoi(tz[4].c_str());
                m_records[cur].effect[4] = atoi(tz[5].c_str());
                m_records[cur].effect[5] = atoi(tz[6].c_str());
            }
            else if (tz[0] == "#key")
            {
                // Bug: no length check on the 4-byte field.
                strcpy(m_records[cur].key, tz[1].c_str());
            }
            else if (tz[0] == "#stateid")
            {
                // Eight 0/1 words, the first is bit 0.
                m_records[cur].stateBits = atoi(tz[1].c_str())
                    + atoi(tz[2].c_str()) * 2
                    + atoi(tz[3].c_str()) * 4
                    + atoi(tz[4].c_str()) * 8
                    + atoi(tz[5].c_str()) * 16
                    + atoi(tz[6].c_str()) * 32
                    + atoi(tz[7].c_str()) * 64
                    + atoi(tz[8].c_str()) * 128;
            }
            else if (tz[0] == "#restorestateid")
            {
                m_records[cur].restoreBits = atoi(tz[1].c_str())
                    + atoi(tz[2].c_str()) * 2
                    + atoi(tz[3].c_str()) * 4
                    + atoi(tz[4].c_str()) * 8
                    + atoi(tz[5].c_str()) * 16
                    + atoi(tz[6].c_str()) * 32
                    + atoi(tz[7].c_str()) * 64
                    + atoi(tz[8].c_str()) * 128;
            }
            else if (tz[0] == "#level")
            {
                m_records[cur].level = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#classtype")
            {
                m_records[cur].classType = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#duration")
            {
                m_records[cur].range = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#splash")
            {
                m_records[cur].splash = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#enlevel")
            {
                m_records[cur].minLevel = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#probability")
            {
                m_records[cur].probability = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#attr")
            {
                m_records[cur].attr = atoi(tz[1].c_str());
            }
            else
            {
                // Any other first word is shown as an error.
                ShowError(tz[0].c_str());
            }
        }
    }

    delete contents;
    contents = 0;
#if !defined(ARC_FAMILY_2001)
    tables[0].erase(tables[0].begin(), tables[0].end());
    tables[1].erase(tables[1].begin(), tables[1].end());
#endif
    return 1;
}
