#ifndef DBWORKER_H
#define DBWORKER_H

#include <QDebug>
#include <QThread>
#include <libpq-fe.h>

class DBWorker 
{
public:
    ~DBWorker()
    {
        if (db)
        {
            PQfinish(db);
        }
    }

    bool connect(const QString &host, int port, const QString &dbName,
                 const QString &user, const QString &pwd)
    {
        if (db)
        {
            PQfinish(db);
            db = nullptr;
        }

        QString connInfo = QString("host=%1 port=%2 dbname=%3 user=%4 password=%5")
                               .arg(host, QString::number(port), dbName, user, pwd);

        // db = PQconnectdb(connInfo.toStdString().c_str());
        db = PQconnectStart(connInfo.toStdString().c_str());
        QThread::sleep(1);

        if (!db || PQstatus(db) != CONNECTION_OK)
        {
            setLastError("Connection to database failed: " + QString(PQerrorMessage(db)));
            if (db)
            {
                PQfinish(db);
                db = nullptr;
            }
            return false;
        }

        return true;
    }

    PGresult *executeQuery(const QString &sql)
    {
        qDebug() << sql << __FUNCTION__;
        if (!checkConnection())
        {
            return nullptr;
        }

        PGresult *res = PQexec(db, sql.toStdString().c_str());
        ExecStatusType status = PQresultStatus(res);

        if (status != PGRES_TUPLES_OK && status != PGRES_COMMAND_OK)
        {
            setLastError("Query failed: " + QString(PQerrorMessage(db)));
            PQclear(res);
            return nullptr;
        }
        return res;
    }

    bool startTransaction()
    {
        auto query = executeQuery("BEGIN");
        if (query != nullptr)
        {
            PQclear(query);
            return true;
        }
        return false;
    }
    bool endTransaction()
    {
        auto query = executeQuery("COMMIT");
        if (query != nullptr)
        {
            PQclear(query);
            return true;
        }
        return false;
    }
    bool rollbackTransaction()
    {
        auto query = executeQuery("ROLLBACK");
        if (query != nullptr)
        {
            PQclear(query);
            return true;
        }
        return false;
    }

    QString getLastError() { return lastError; }

    ConnStatusType getStatus() { return PQstatus(db); }

    bool isConnected()
    {
        return db && PQstatus(db) == CONNECTION_OK;
    }

private:
    PGconn *db{nullptr};
    QString lastError;

    void setLastError(const QString &err)
    {
        qDebug() << err << __FUNCTION__;
        lastError = err;
    }

    bool checkConnection()
    {
        if (!db)
        {
            setLastError("No database connection.");
            return false;
        }
        // Проверяем активность соединения
        if (PQstatus(db) != CONNECTION_OK)
        {
            setLastError("Connection lost and reconnection failed.");
            return false;
        }
        return true;
    }
};

#endif // DBWORKER_H
