#include "nagram/interface/roundness.h"

#include "nagram/interface/options.h"
#include "data/data_peer.h"
#include "media/streaming/media_streaming_instance.h"
#include "ui/image/image_prepare.h"
#include "ui/layers/box_layer_widget.h"
#include "ui/painter.h"
#include "ui/rp_widget.h"
#include "ui/style/style_core.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/menu/menu.h"
#include "ui/widgets/menu/menu_item_base.h"
#include "ui/widgets/popup_menu.h"
#include "styles/style_dialogs.h"
#include "styles/style_layers.h"
#include "styles/style_widgets.h"

#include <QtCore/QEvent>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtWidgets/QApplication>

#include <algorithm>

namespace Nagram::Interface {
namespace {

constexpr auto kModernPopupProp = "nagramModernPopup";
constexpr auto kModernMenuItemProp = "nagramModernMenuItem";
constexpr auto kModernBoxProp = "nagramModernBox";
constexpr auto kModernBoxButtonProp = "nagramModernBoxButton";

void DecoratePopupMenuItems(not_null<Ui::PopupMenu*> popup) {
	for (const auto &item : popup->items()) {
		if (item->isSeparator()
			|| item->property(kModernMenuItemProp).toBool()) {
			continue;
		}
		item->setProperty(kModernMenuItemProp, true);
		const auto pill = Ui::CreateChild<Ui::RpWidget>(item.get());
		pill->setAttribute(Qt::WA_TransparentForMouseEvents);
		const auto selected = pill->lifetime().make_state<bool>(false);
		item->sizeValue() | rpl::on_next([=](QSize size) {
			pill->setGeometry(QRect(QPoint(), size));
		}, pill->lifetime());
		item->selects() | rpl::on_next([=](const Ui::Menu::CallbackData &data) {
			if (*selected != data.selected) {
				*selected = data.selected;
				pill->update();
			}
		}, pill->lifetime());
		pill->paintRequest() | rpl::on_next([=] {
			if (!*selected) {
				return;
			}
			auto p = QPainter(pill);
			auto hq = PainterHighQualityEnabler(p);
			const auto insetH = style::ConvertScale(6);
			const auto insetV = style::ConvertScale(2);
			const auto radius = style::ConvertScale(8);
			const auto r = pill->rect().marginsRemoved(
				QMargins(insetH, insetV, insetH, insetV));
			if (r.width() <= 0 || r.height() <= 0) {
				return;
			}
			auto fill = st::windowBgActive->c;
			fill.setAlpha(28);
			auto border = st::windowBgActive->c;
			border.setAlpha(96);
			p.setPen(QPen(border, st::lineWidth));
			p.setBrush(fill);
			p.drawRoundedRect(
				QRectF(r).adjusted(0.5, 0.5, -0.5, -0.5),
				radius,
				radius);
		}, pill->lifetime());
		pill->show();
	}
}

void DecoratePopupMenu(not_null<Ui::PopupMenu*> popup) {
	DecoratePopupMenuItems(popup);
	if (popup->property(kModernPopupProp).toBool()) {
		return;
	}
	popup->setProperty(kModernPopupProp, true);

	auto *box = popup->menu()->parentWidget();
	if (box && box->parentWidget() && box->parentWidget() != popup.get()) {
		box = box->parentWidget();
	}
	QPointer<QWidget> target = (box && box->parentWidget() == popup.get())
		? box
		: popup->menu().get();

	const auto frame = Ui::CreateChild<Ui::RpWidget>(popup.get());
	frame->setAttribute(Qt::WA_TransparentForMouseEvents);
	const auto syncFrame = [=] {
		if (!target) {
			return;
		}
		const auto origin = target->mapTo(popup.get(), QPoint());
		frame->setGeometry(QRect(origin, target->size()));
		frame->raise();
	};
	popup->sizeValue() | rpl::on_next([=](QSize) {
		syncFrame();
	}, frame->lifetime());
	crl::on_main(frame, syncFrame);
	frame->paintRequest() | rpl::on_next([=] {
		auto p = QPainter(frame);
		auto hq = PainterHighQualityEnabler(p);
		const auto radius = style::ConvertScale(10);
		auto border = st::windowSubTextFg->c;
		border.setAlpha(72);
		p.setPen(QPen(border, st::lineWidth));
		p.setBrush(Qt::NoBrush);
		p.drawRoundedRect(
			QRectF(frame->rect()).adjusted(0.5, 0.5, -0.5, -0.5),
			radius,
			radius);
	}, frame->lifetime());
	syncFrame();
	frame->show();
}

void DecorateBoxFooterButton(not_null<Ui::RoundButton*> button) {
	if (button->property(kModernBoxButtonProp).toBool()) {
		return;
	}
	button->setProperty(kModernBoxButtonProp, true);
	const auto pill = Ui::CreateChild<Ui::RpWidget>(button.get());
	pill->setAttribute(Qt::WA_TransparentForMouseEvents);
	button->sizeValue() | rpl::on_next([=](QSize size) {
		pill->setGeometry(QRect(QPoint(), size));
	}, pill->lifetime());
	pill->paintRequest() | rpl::on_next([=] {
		auto p = QPainter(pill);
		auto hq = PainterHighQualityEnabler(p);
		const auto inset = style::ConvertScale(2);
		const auto radius = style::ConvertScale(10);
		const auto r = pill->rect().marginsRemoved(
			QMargins(inset, inset, inset, inset));
		if (r.width() <= 0 || r.height() <= 0) {
			return;
		}
		const auto over = button->isOver();
		auto fill = st::windowBgActive->c;
		fill.setAlpha(over ? 34 : 16);
		auto border = st::windowBgActive->c;
		border.setAlpha(over ? 116 : 56);
		p.setPen(QPen(border, st::lineWidth));
		p.setBrush(fill);
		p.drawRoundedRect(
			QRectF(r).adjusted(0.5, 0.5, -0.5, -0.5),
			radius,
			radius);
	}, pill->lifetime());
	pill->show();
}

void DecorateBoxLayer(not_null<Ui::BoxLayerWidget*> layer) {
	for (const auto child : layer->children()) {
		if (const auto button = dynamic_cast<Ui::RoundButton*>(child)) {
			DecorateBoxFooterButton(button);
		}
	}
	if (layer->property(kModernBoxProp).toBool()) {
		return;
	}
	layer->setProperty(kModernBoxProp, true);

	const auto frame = Ui::CreateChild<Ui::RpWidget>(layer.get());
	frame->setAttribute(Qt::WA_TransparentForMouseEvents);
	const auto syncFrame = [=] {
		frame->setGeometry(QRect(QPoint(), layer->size()));
		frame->raise();
	};
	layer->sizeValue() | rpl::on_next([=](QSize) {
		syncFrame();
	}, frame->lifetime());
	crl::on_main(frame, syncFrame);
	frame->paintRequest() | rpl::on_next([=] {
		auto p = QPainter(frame);
		auto hq = PainterHighQualityEnabler(p);
		const auto r = frame->rect();
		if (r.width() <= 0 || r.height() <= 0) {
			return;
		}
		const auto radius = st::boxRadius;
		auto border = st::windowSubTextFg->c;
		border.setAlpha(76);
		p.setPen(QPen(border, st::lineWidth));
		p.setBrush(Qt::NoBrush);
		p.drawRoundedRect(
			QRectF(r).adjusted(0.5, 0.5, -0.5, -0.5),
			radius,
			radius);
		auto gloss = st::windowFg->c;
		gloss.setAlpha(20);
		p.setPen(QPen(gloss, st::lineWidth));
		p.drawLine(
			QPointF(r.left() + radius, r.top() + 1.5),
			QPointF(r.right() - radius, r.top() + 1.5));
	}, frame->lifetime());
	syncFrame();
	frame->show();
}

class UiModernizer final : public QObject {
public:
	explicit UiModernizer(QObject *parent) : QObject(parent) {
	}

protected:
	bool eventFilter(QObject *watched, QEvent *event) override {
		if (event->type() == QEvent::Show) {
			if (const auto popup = dynamic_cast<Ui::PopupMenu*>(watched)) {
				DecoratePopupMenu(popup);
			} else if (const auto layer = dynamic_cast<Ui::BoxLayerWidget*>(watched)) {
				DecorateBoxLayer(layer);
			} else if (const auto button = dynamic_cast<Ui::RoundButton*>(watched)) {
				if (dynamic_cast<Ui::BoxLayerWidget*>(button->parentWidget())) {
					DecorateBoxFooterButton(button);
				}
			}
		}
		return QObject::eventFilter(watched, event);
	}
};

void InstallUiModernizer() {
	static auto Installed = false;
	if (!Installed && qApp) {
		Installed = true;
		qApp->installEventFilter(new UiModernizer(qApp));
	}
}

int BubbleRoundness = kRoundnessUnchanged;
int AvatarRoundness = kRoundnessUnchanged;
int SearchRoundness = kRoundnessUnchanged;
bool UniformAvatarShapes = false;

} // namespace

void StartRoundness() {
	BubbleRoundness = ForDevice().Get(kBubbleRoundness);
	AvatarRoundness = ForDevice().Get(kAvatarRoundness);
	SearchRoundness = ForDevice().Get(kSearchRoundness);
	UniformAvatarShapes = ForDevice().Get(kUniformAvatarShapes);
	InstallUiModernizer();
}

bool CustomBubbleRadius() {
	return BubbleRoundness != kRoundnessUnchanged;
}

// Corner masks need at least one pixel, which still looks square at 0%.
int AdjustBubbleRadius(int radius) {
	return CustomBubbleRadius()
		? std::max(1, radius * BubbleRoundness / 100)
		: radius;
}

const style::InputField &SearchFieldStyle() {
	if (SearchRoundness == kRoundnessUnchanged) {
		return st::dialogsFilter;
	}
	static const auto result = [] {
		auto copy = st::dialogsFilter;
		copy.borderRadius = std::max(
			1,
			copy.borderRadius * SearchRoundness / 100);
		return copy;
	}();
	return result;
}

std::optional<int> AvatarRadius(int size, Ui::PeerUserpicShape shape) {
	if (AvatarRoundness == kRoundnessUnchanged
		|| (!UniformAvatarShapes
			&& (shape == Ui::PeerUserpicShape::Forum
				|| shape == Ui::PeerUserpicShape::Monoforum))) {
		return std::nullopt;
	}
	return std::max(1, size * AvatarRoundness / 200);
}

Ui::PeerUserpicShape ResolvedAvatarShape(
		Ui::PeerUserpicShape shape,
		PeerData *peer) {
	return (shape == Ui::PeerUserpicShape::Auto && peer)
		? peer->userpicShape() : shape;
}

QImage RoundedAvatarFrame(
		Media::Streaming::Instance &stream,
		int size,
		int radius,
		std::array<QImage, 4> &corners) {
	const auto ratio = style::DevicePixelRatio();
	auto request = Media::Streaming::FrameRequest();
	request.outer = request.resize = QSize(size, size) * ratio;
	if (corners[0].width() != radius * ratio) {
		corners = Images::CornersMask(radius);
	}
	request.rounding = Images::CornersMaskRef(corners);
	return stream.frame(request);
}

} // namespace Nagram::Interface
