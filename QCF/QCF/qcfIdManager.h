#pragma once

class qcfIdManager
{
public:
    static qcfIdManager& Instance()
    {
        static qcfIdManager instance;
        return instance;
    }

    int GenerateId()
    {
        return ++m_currentId;
    }

private:
    qcfIdManager() = default;
    ~qcfIdManager() = default;

    qcfIdManager(const qcfIdManager&) = delete;
    qcfIdManager& operator=(const qcfIdManager&) = delete;

    int m_currentId = 0;
};
