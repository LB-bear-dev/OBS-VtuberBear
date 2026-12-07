// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <memory>
#include <QtWidgets/QWidget>
#include "CharacterControlCore/CoreTypes.h"

class QTreeWidgetItem;

namespace Ui
{
class StylesPanel;
}

namespace CharacterControlEditor
{
struct CharacterEditorObj;

class StylesPanel final : public QWidget
{
	Q_OBJECT

public:
	explicit StylesPanel(QWidget* Parent = nullptr);
	~StylesPanel() override;

	void SetCharacter(CharacterEditorObj* NewCharacter);

Q_SIGNALS:
	void StyleSelected(StrIdRef StyleName);

private:
	// re-adds all the styles from the character
	void RefreshStyleTree();
	void StyleItemChanged(QTreeWidgetItem* Current);

	std::unique_ptr<Ui::StylesPanel> QtUi;
	CharacterEditorObj* EditorCharacter = nullptr;
	StrId SelectedStyleName;
};
}
