// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <memory>
#include <QtWidgets/QMainWindow>

namespace Ui
{
class CharacterEditorWindow;
}

namespace CharacterControlEditor
{
class CharacterEditorWindow final : public QMainWindow
{
	Q_OBJECT

public:
	explicit CharacterEditorWindow(QWidget* Parent);
	~CharacterEditorWindow() override;

private:
	std::unique_ptr<Ui::CharacterEditorWindow> QtUi;
};
}
