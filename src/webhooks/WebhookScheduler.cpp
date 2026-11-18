#include "WebhookScheduler.h"

#include <QTimer>

#include <utility>

namespace take {

void QtWebhookScheduler::schedule(int delayMs, QObject *context, std::function<void()> task)
{
    QTimer::singleShot(delayMs, context, std::move(task));
}

} // namespace take
