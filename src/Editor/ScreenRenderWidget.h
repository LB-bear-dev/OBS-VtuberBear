// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <obs.hpp>
#include <QtWidgets/QWidget>

namespace CharacterControlEditor
{
class ScreenRenderWidget final : public QWidget
{
	Q_OBJECT

public:
	explicit ScreenRenderWidget(QWidget* Parent = nullptr);

	QPaintEngine* paintEngine() const override;

protected:
	void paintEvent(QPaintEvent* Event) override;
	void resizeEvent(QResizeEvent* Event) override;
	void hideEvent(QHideEvent* Event) override;

private:
	OBSDisplay Display;
};
}
