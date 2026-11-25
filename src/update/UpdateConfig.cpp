#include "UpdateConfig.h"

#include "UpdateFeedSignature.h"

#include <QCoreApplication>

namespace fourclip {

QUrl UpdateConfig::signatureUrl() const
{
    QUrl url = feedUrl;
    url.setPath(url.path() + SignatureSuffix);
    return url;
}

UpdateConfig UpdateConfig::forThisBuild()
{
    UpdateConfig config;
    config.feedUrl = QUrl(StableFeedUrl);
    config.keys = UpdateFeedSignature::trustedKeysFrom(embeddedUpdateKeys());
    config.platform = thisPlatform();
    config.currentVersion = QVersionNumber::fromString(QCoreApplication::applicationVersion());
    return config;
}

QString UpdateConfig::thisPlatform()
{
#if defined(Q_OS_MACOS) && defined(Q_PROCESSOR_ARM_64)
    return QStringLiteral("macos-arm64");
#elif defined(Q_OS_WIN) && defined(Q_PROCESSOR_X86_64)
    return QStringLiteral("windows-x64");
#elif defined(Q_OS_LINUX) && defined(Q_PROCESSOR_X86_64)
    return QStringLiteral("linux-x86_64");
#else
    return {};
#endif
}

} // namespace fourclip
