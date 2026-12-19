#include "appcontext.h"

std::unique_ptr<AppContext> AppContext::create(const QString &language)
{
    auto ctx = std::make_unique<AppContext>();
    ctx->distro = DistroInfo::detect();
    ctx->pm = PackageManager::create(ctx->distro);
    ctx->language = language;
    return ctx;
}
