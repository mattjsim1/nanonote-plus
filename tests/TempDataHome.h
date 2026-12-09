#ifndef TEMPDATAHOME_H
#define TEMPDATAHOME_H

#include <QString>
#include <QTemporaryDir>

/**
 * Points Nanonote's data and settings at a temporary folder for the lifetime of
 * the object, so that tests never touch the real notes.
 */
class TempDataHome {
public:
    TempDataHome();
    ~TempDataHome();

    /// A folder outside of Nanonote's data folder, for "external" files
    QString externalDir() const;

private:
    QTemporaryDir mDir;
    QByteArray mOldDataHome;
    QString mOldOrganizationName;
    QString mOldApplicationName;
};

#endif // TEMPDATAHOME_H
