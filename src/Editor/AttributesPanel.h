// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once

#include <memory>
#include <vector>
#include <QtWidgets/QWidget>
#include "CharacterRig/Attribute.h"

namespace Ui
{
class AttributesPanel;
}

namespace CharacterControlEditor
{
class AttributeRow;

class AttributesPanel final : public QWidget
{
	Q_OBJECT
public:
	explicit AttributesPanel(QWidget* Parent = nullptr);
	~AttributesPanel() override;
	
	const CharacterControlOBS::AttributeList& GetAttributes() const;

Q_SIGNALS:
	void AttributesChanged();
	void StatusMessage(const QString& Message);

private:
	void RefreshAttributeRows();
	
	// Adds an attribute to our attribute list
	void AddAttributeClicked();

	// Removes an attribute from the attribute list
	void RemoveAttributeClicked(int Index);

	// Changes an attribute's name
	void SetAttributeName(int Index, const QString& NewName);

	// Chooses the attribute's value type, which dictates what kind of UI widget shows up and what type of
	// values are acceptable for this attribute's values
	void SetAttributeType(int Index, int TypeIndex);

	// Sets an attribute's value
	void SetAttributeValue(int Index, const CharacterControlOBS::Attribute::Value& NewValue);

	std::unique_ptr<Ui::AttributesPanel> QtUi;
	CharacterControlOBS::AttributeList EditorAttributes;
	std::vector<AttributeRow*> Rows;
};
}
