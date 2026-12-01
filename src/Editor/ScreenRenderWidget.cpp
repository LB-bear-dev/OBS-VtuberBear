// Copyright (C) 2026 LB-bear-dev <lb_burr@outlook.com>
#include "PCH.h"
#include "Editor/ScreenRenderWidget.h"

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
