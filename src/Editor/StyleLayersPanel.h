// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <memory>
#include <QtWidgets/QWidget>
#include "CharacterControlCore/CoreTypes.h"

namespace Ui
{
class StyleLayersPanel;
}

namespace CharacterControlEditor
{
struct CharacterEditorObj;

class StyleLayersPanel final : public QWidget
{
	Q_OBJECT

public:
	explicit StyleLayersPanel(QWidget* Parent = nullptr);
	~StyleLayersPanel() override;

	void SetCharacter(CharacterEditorObj* NewCharacter);

private:


	std::unique_ptr<Ui::StyleLayersPanel> QtUi;
	CharacterEditorObj* EditorCharacter = nullptr;
	StrId SelectedStyleLayerName;
};
}
