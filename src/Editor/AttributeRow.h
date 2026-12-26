// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once

#include <memory>
#include <QtWidgets/QWidget>
#include "CharacterRig/Attribute.h"

namespace Ui
{
class AttributeRow;
}

namespace CharacterControlEditor
{
class AttributeRow final : public QWidget
{
	Q_OBJECT
public:
	explicit AttributeRow(const CharacterControlOBS::Attribute& Source, QWidget* Parent = nullptr);
	~AttributeRow() override;

	void ShowName(StrIdRef Name) const;
	void ShowValue(const CharacterControlOBS::Attribute::Value& Value) const;
	void FocusName() const;

Q_SIGNALS:
	void NameEdited(const QString& NewName);
	void TypeChanged(int TypeIndex);
	void ValueChanged(const CharacterControlOBS::Attribute::Value& NewValue);
	void RemoveClicked();

private:

	void TypePicked(int TypeIndex);

	std::unique_ptr<Ui::AttributeRow> QtUi;
};
}
