#include "gokturk/welcome/ProjectMessages.hpp"

namespace Gokturk::Welcome::ProjectMessages
{
    QString emptyName()
    {
        return QStringLiteral("Proje adı girilmelidir.");
    }

    QString invalidName()
    {
        return QStringLiteral("Proje adı geçersiz. Geçerli bir ad girin.");
    }

    QString existingDirectory()
    {
        return QStringLiteral("Bu konumda aynı isimde bir klasör zaten var.");
    }

    QString languageUnavailable()
    {
        return QStringLiteral("Programlama dili seçimi şu anda kullanılamıyor.");
    }

    QString creating()
    {
        return QStringLiteral("Proje oluşturuluyor...");
    }

    QString created()
    {
        return QStringLiteral("Proje başarıyla oluşturuldu.");
    }

    QString creationFailed()
    {
        return QStringLiteral("Proje oluşturulamadı. Konumu ve izinleri kontrol edin.");
    }
}
