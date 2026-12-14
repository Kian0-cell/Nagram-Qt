/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "ui/unread_counter_format.h"

QString FormatUnreadCounter(
		int unreadCounter,
		bool hasMentionOrReaction,
		bool narrow) {
	if (unreadCounter <= 0) {
		return QString();
	}
	if (!narrow) {
		if (unreadCounter < 1'000) {
			return QString::number(unreadCounter);
		} else if (unreadCounter < 10'000) {
			const auto tenths = unreadCounter / 100;
			return (tenths % 10)
				? (QString::number(tenths / 10)
					+ '.'
					+ QString::number(tenths % 10)
					+ 'K')
				: (QString::number(tenths / 10) + 'K');
		}
		return FormatUnreadCounterShort(unreadCounter);
	}
	if (hasMentionOrReaction && (unreadCounter > 999)) {
		return u"99+"_q;
	}
	if (unreadCounter > 999999) {
		return u"99999+"_q;
	}
	return QString::number(unreadCounter);
}

QString FormatUnreadCounterShort(int unreadCounter) {
	return (unreadCounter < 1'000)
		? QString::number(unreadCounter)
		: (unreadCounter < 1'000'000)
		? (QString::number(unreadCounter / 1'000) + 'K')
		: (unreadCounter < 1'000'000'000)
		? (QString::number(unreadCounter / 1'000'000) + 'M')
		: (QString::number(unreadCounter / 1'000'000'000) + 'B');
}