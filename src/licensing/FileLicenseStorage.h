#pragma once

#include "LicenseStorage.h"

#include <QString>

namespace airo {

// license.json na pasta de dados do Airo (AppPaths "licensing").
class FileLicenseStorage final : public LicenseStorage
{
public:
    explicit FileLicenseStorage(QString path);

    StoredLicense load() const override;
    void save(const StoredLicense &license) override;
    void clear() override;

private:
    QString m_path;
};

} // namespace airo
