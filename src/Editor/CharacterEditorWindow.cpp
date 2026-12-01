// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "PCH.h"
#include "Editor/CharacterEditorWindow.h"

#include <QtWidgets/QInputDialog>
#include <QtWidgets/QStatusBar>
#include "CharacterRig/PathRules.h"
#include "ui_CharacterEditorWindow.h"
#include "CharacterControlCore/Messaging.h"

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

	connect(QtUi->actionOpenCharacter, &QAction::triggered, this, &CharacterEditorWindow::OpenCharacter);
	connect(QtUi->actionSaveCharacter, &QAction::triggered, this, &CharacterEditorWindow::SaveCharacter);
	connect(QtUi->actionNewCharacter, &QAction::triggered, this, &CharacterEditorWindow::NewCharacter);

}

CharacterEditorWindow::~CharacterEditorWindow() = default;

void CharacterEditorWindow::OpenCharacter()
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
		EditorCharacter = CharacterEditorObj::Open(ToStr(OpenedCharacter));
		setWindowTitle("Character Editor - " + OpenedCharacter);
		statusBar()->showMessage(QString("Opened %1").arg(OpenedCharacter));
	}
}

void CharacterEditorWindow::NewCharacter()
{
	bool Accepted = false;
	const QString CharacterQName = QInputDialog::getText(this, "New Character", "CharacterName: ", QLineEdit::Normal, "", &Accepted);
	
	if(!Accepted)
	{
		return;
	}
	
	Str CharacterName = ToStr(CharacterQName.trimmed());
	if(CharacterName.empty())
	{
		const QString ErrorStr("Failed to make new character, character name empty");
		ERROR_("%s", ToStr(ErrorStr).c_str());
		statusBar()->showMessage(ErrorStr);
		return;
	}
	
	std::optional<FilePath> Folder = GetCharacterFolder(CharacterName);
	if(!Folder.has_value())
	{
		const auto ErrorStr = QString("Failed to make new character, Character name %1 is invalid").arg(CharacterName);
		ERROR_("%s", ToStr(ErrorStr).c_str());
		statusBar()->showMessage(ErrorStr);
		return;
	}
	
	if(HasCharacterFile(*Folder))
	{
		const auto ErrorStr = QString("Failed to make new character, Character name %1 already exists").arg(CharacterName);
		ERROR_("%s", ToStr(ErrorStr).c_str());
		statusBar()->showMessage(ErrorStr);
		return;
	}
	
	EditorCharacter = CharacterEditorObj::New(CharacterName);
	
	
	setWindowTitle("Character Editor - " + ToQString(CharacterName));
	
	statusBar()->showMessage(QString("Created character %1").arg(CharacterName));
}

void CharacterEditorWindow::SaveCharacter() const
{
	if(EditorCharacter)
	{
		if(EditorCharacter->Save())
		{
			statusBar()->showMessage("Saved " + ToQString(EditorCharacter->Name));
		} 
		else
		{
			statusBar()->showMessage(QString("Save failed, check the OBS log"));
		}
	}
}
