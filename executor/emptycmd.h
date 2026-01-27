#ifndef EMPTYCMD_H
#define EMPTYCMD_H

#include "basecommand.h"

class EmptyCmd : public BaseCommand
{
public:
    EmptyCmd(CommandData::CMD_TYPE_t type) : type_(type)
    {

    }

    virtual CommandData::CMD_TYPE_t getType() const override {
        return type_;
    }

    virtual bool execute(const QJsonObject &data,
                         const std::vector<CommandData> &prg,
                         int &currNumCmd) override
    {
        qDebug() << "Executing EmptyCmd" << __FUNCTION__ << data << currNumCmd;
        
        return true;
    }
    private:
    CommandData::CMD_TYPE_t type_;
};

#endif // EMPTYCMD_H