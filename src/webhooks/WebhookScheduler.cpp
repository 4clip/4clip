#include "WebhookScheduler.h"

#include <QTimer>

#include <utility>

namespace fourclip {

void QtWebhookScheduler::schedule(int delayMs, QObject *context, std::function<void()> task)
{
    QTimer::singleShot(delayMs, context, std::move(task));
}

} // namespace fourclip
