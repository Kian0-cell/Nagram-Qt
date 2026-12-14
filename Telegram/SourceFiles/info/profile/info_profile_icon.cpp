/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "info/profile/info_profile_icon.h"

#include "ui/painter.h"
#include "styles/palette.h"
#include "styles/style_widgets.h"

namespace Info {
namespace Profile {

FloatingIcon::FloatingIcon(
	RpWidget *parent,
	const style::icon &icon,
	QPoint position)
: FloatingIcon(parent, icon, position, Tag{}) {
}

FloatingIcon::FloatingIcon(
	RpWidget *parent,
	const style::icon &icon,
	QPoint position,
	const Tag &)
: RpWidget(parent)
, _icon(&icon)
, _point(position) {
	const auto pad = style::ConvertScale(4);
	setGeometry(QRect(
		QPoint(0, 0),
		QSize(
			_point.x() + _icon->width() + pad,
			_point.y() + _icon->height() + pad)));
	setAttribute(Qt::WA_TransparentForMouseEvents);
}

void FloatingIcon::paintEvent(QPaintEvent *e) {
	auto p = QPainter(this);
	{
		auto hq = PainterHighQualityEnabler(p);
		const auto pad = style::ConvertScale(3);
		const auto badgeRect = QRect(
			std::max(0, _point.x() - pad),
			std::max(0, _point.y() - pad),
			_icon->width() + 2 * pad,
			_icon->height() + 2 * pad);
		const auto radius = style::ConvertScale(8);
		auto fill = st::windowBgActive->c;
		fill.setAlpha(24);
		auto border = st::windowBgActive->c;
		border.setAlpha(56);
		p.setPen(QPen(border, st::lineWidth));
		p.setBrush(fill);
		p.drawRoundedRect(
			QRectF(badgeRect).adjusted(0.5, 0.5, -0.5, -0.5),
			radius,
			radius);
	}
	_icon->paint(p, _point, width());
}

} // namespace Profile
} // namespace Info
