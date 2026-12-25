// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "PCH.h"
#include "Editor/ScreenRenderWidget.h"

#include "Characters/ActiveCharacters.h"

using namespace CharacterControlEditor;

ScreenRenderWidget::ScreenRenderWidget(QWidget* Parent) : QWidget(Parent)
{
	// Setup this window so openGL can paint to it
	setAttribute(Qt::WA_NativeWindow);
	setAttribute(Qt::WA_DontCreateNativeAncestors);
	setAttribute(Qt::WA_PaintOnScreen);
	setAttribute(Qt::WA_NoSystemBackground);
}

QPaintEngine* ScreenRenderWidget::paintEngine() const
{
	return nullptr;
}

CharacterControlOBS::Seat& ScreenRenderWidget::GetSeat()
{
	return PreviewSeat;
}

void ScreenRenderWidget::paintEvent(QPaintEvent* Event)
{
	if(!Display)
	{
		constexpr uint32_t GreyBackground = 0xFF2C2C2C;
		
		const QSize PixelSize = size() * devicePixelRatioF();
		gs_init_data Info = {};
		Info.cx = static_cast<uint32_t>(PixelSize.width());
		Info.cy = static_cast<uint32_t>(PixelSize.height());
		Info.format = GS_BGRA;
		Info.zsformat = GS_ZS_NONE;
		Info.window.hwnd = reinterpret_cast<void*>(winId());
		Display = obs_display_create(&Info, GreyBackground);
		
		// Hook up our render call to this display
		obs_display_add_draw_callback(Display, Render, this);
	}
	QWidget::paintEvent(Event);
}

void ScreenRenderWidget::resizeEvent(QResizeEvent* Event)
{
	QWidget::resizeEvent(Event);
	if(Display)
	{
		const QSize PixelSize = size() * devicePixelRatioF();
		obs_display_resize(Display, static_cast<uint32_t>(PixelSize.width()), static_cast<uint32_t>(PixelSize.height()));
	}
}

void ScreenRenderWidget::hideEvent(QHideEvent* Event)
{
	Display = nullptr;
	QWidget::hideEvent(Event);
}

void ScreenRenderWidget::Render(void* Data, uint32_t Width, uint32_t Height)
{
	if(Data == nullptr)
	{
		return;
	}
	
	auto This = static_cast<ScreenRenderWidget*>(Data);
	gs_effect_t* Effect = obs_get_base_effect(OBS_EFFECT_DEFAULT);

	while(gs_effect_loop(Effect, "Draw"))
	{
		This->GetSeat().Render(Effect, b2Vec2{static_cast<float>(Width), static_cast<float>(Height)});
	}
}
