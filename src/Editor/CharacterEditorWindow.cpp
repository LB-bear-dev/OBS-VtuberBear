// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "PCH.h"
#include "Editor/CharacterEditorWindow.h"
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QStatusBar>
#include "CharacterRig/PathRules.h"
#include "ui_CharacterEditorWindow.h"

using namespace CharacterControlEditor;
using namespace CharacterControlOBS;

namespace
{
QString ToQString(StrRef Text)
{
	return QString::fromUtf8(reinterpret_cast<const char*>(Text.data()), static_cast<qsizetype>(Text.size()));
}

Str ToStr(const QString& Text)
{
	const QByteArray Utf8 = Text.toUtf8();
	return Str(reinterpret_cast<const char8_t*>(Utf8.constData()), static_cast<size_t>(Utf8.size()));
}
}

CharacterEditorWindow::CharacterEditorWindow(QWidget* Parent)
	: QMainWindow(Parent), QtUi(std::make_unique<Ui::CharacterEditorWindow>())
{
	QtUi->setupUi(this);

	connect(QtUi->actionOpenCharacter, &QAction::triggered, this, &CharacterEditorWindow::ChooseCharacter);
	connect(QtUi->actionSave, &QAction::triggered, this, &CharacterEditorWindow::SaveCharacter);
}

CharacterEditorWindow::~CharacterEditorWindow() = default;

void CharacterEditorWindow::ChooseCharacter()
{
	QStringList Items;
	for(StrRef Name : FindCharacterNames())
	{
		Items.append(ToQString(Name));
	}

	bool Accepted = false;
	const QString OpenedCharacter = QInputDialog::getItem(this, "Open Character", "Character:", Items, 0, false, &Accepted);
	if(Accepted && !OpenedCharacter.isEmpty())
	{
		Document = CharacterEditorObj::Open(ToStr(OpenedCharacter));
		setWindowTitle("Character Editor - " + OpenedCharacter);
		statusBar()->showMessage(QString("Opened %1").arg(OpenedCharacter));
	}
}

void CharacterEditorWindow::SaveCharacter() const
{
	if(Document)
	{
		statusBar()->showMessage(Document->Save() ? "Saved " + ToQString(Document->Name) : QString("Save failed, check the OBS log"));
	}
}
