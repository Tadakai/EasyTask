#pragma once

#include "core/step.h"

#include <QJsonObject>

#include <optional>

namespace easytask {

QJsonObject stepToJson(const Step& step);

/// Returns nothing when the object is not a valid step.
std::optional<Step> stepFromJson(const QJsonObject& object);

} // namespace easytask
