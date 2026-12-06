// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <QtCore/QString>
#include "CharacterControlCore/CoreTypes.h"

inline QString ToQString(StrRef Text)
{
	return QString::fromUtf8(reinterpret_cast<const char*>(Text.data()), static_cast<qsizetype>(Text.size()));
}

inline Str ToStr(const QString& Text)
{
	const QByteArray Utf8 = Text.toUtf8();
	return Str(reinterpret_cast<const char8_t*>(Utf8.constData()), static_cast<size_t>(Utf8.size()));
}
