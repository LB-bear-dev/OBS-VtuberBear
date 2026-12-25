// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#pragma once
#include <obs.hpp>
#include <QtWidgets/QWidget>
#include "Characters/Seat.h"

namespace CharacterControlEditor
{
class ScreenRenderWidget final : public QWidget
{
	Q_OBJECT

public:
	explicit ScreenRenderWidget(QWidget* Parent = nullptr);

	QPaintEngine* paintEngine() const override;

	CharacterControlOBS::Seat& GetSeat();

protected:
	void paintEvent(QPaintEvent* Event) override;
	void resizeEvent(QResizeEvent* Event) override;
	void hideEvent(QHideEvent* Event) override;

private:
	static void Render(void* Data, uint32_t Width, uint32_t Height);

	CharacterControlOBS::Seat PreviewSeat;
	OBSDisplay Display;
};
}
