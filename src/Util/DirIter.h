#pragma once
#include "common.h"

#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>

class DirIter
{
public:
    struct File
    {
        std::string m_name;
        bool m_isDir;
    };

    DirIter()
        : m_dirent(nullptr)
    {
        m_dir = opendir("./");
        if (m_dir)
            m_dirent = readdir(m_dir);
    }

    ~DirIter()
    {
        if (m_dir)
            closedir(m_dir);
    }

    bool Next(File& file)
    {
        if (m_dirent == nullptr)
            return false;

        file.m_name = m_dirent->d_name;
        file.m_isDir = (m_dirent->d_type == DT_DIR);

        m_dirent = readdir(m_dir);

        return true;
    }

private:
    DIR* m_dir;
    dirent* m_dirent;
};
